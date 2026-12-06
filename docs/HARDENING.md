# J4 — Durcissement de la passerelle

Voir [`THREAT_MODEL_J4.md`](./THREAT_MODEL_J4.md) pour le raisonnement complet
(actifs, threat actors, points d'entrée, impact) qui justifie chacune des
mesures ci-dessous. Ce document se concentre sur la mise en œuvre.

## 1. SSH par clé uniquement

Déjà en place avant ce jalon (vérifié, pas modifié) :

```
passwordauthentication no
kbdinteractiveauthentication no
permitrootlogin without-password
pubkeyauthentication yes
```

Vérifié avec `sudo sshd -T | grep -iE "passwordauthentication|permitrootlogin|kbdinteractiveauthentication|pubkeyauthentication"`
plutôt que de lire `sshd_config` directement, pour voir la configuration
**effective** après fusion de tous les includes.

## 2. Services inutiles désactivés

Découverts via `sudo ss -tulpn` (pas supposés — observés) :

- `rpcbind` (port 111, TCP+UDP) : service RPC lié à NFS, jamais utilisé sur ce
  projet. Désactivé et masqué pour empêcher toute réactivation par dépendance :
  ```
  sudo systemctl stop rpcbind.socket rpcbind.service
  sudo systemctl mask rpcbind.socket rpcbind.service
  ```
- `avahi-daemon` (mDNS, port 5353) : permettait la résolution `tth.local`, mais
  annonce aussi la machine à qui écoute sur le réseau local — reconnaissance
  gratuite pour un attaquant. Désactivé :
  ```
  sudo systemctl stop avahi-daemon.socket avahi-daemon.service
  sudo systemctl mask avahi-daemon.socket avahi-daemon.service
  ```
  Conséquence : `tth.local` ne résout plus, connexion par IP directe ou entrée
  statique dans le fichier hosts du poste client.

## 3. Pare-feu nftables (deny-by-default)

Ports strictement nécessaires identifiés après le nettoyage des services
ci-dessus : SSH (22), télémétrie UDP (3333), dashboard Flask (5000).

Ruleset (`/etc/nftables.conf`) :

```
#!/usr/sbin/nft -f

flush ruleset

table inet filter {
    chain input {
        type filter hook input priority 0; policy drop;

        iif lo accept
        ct state established,related accept
        ct state invalid drop

        ip protocol icmp accept
        meta l4proto ipv6-icmp accept

        tcp dport 22 accept
        udp dport 3333 accept
        tcp dport 5000 accept
    }

    chain forward {
        type filter hook forward priority 0; policy drop;
    }

    chain output {
        type filter hook output priority 0; policy accept;
    }
}
```

Appliqué avec un filet de sécurité pour éviter un auto-lockout sur une machine
headless (annule tout automatiquement si une règle casse l'accès) :

```
sudo systemd-run --on-active=180 --unit=fw-revert -- nft flush ruleset
sudo nft -f /etc/nftables.conf
# test SSH + dashboard + télémétrie dans une session séparée
sudo systemctl stop fw-revert.timer   # si tout fonctionne
```

Rendu persistant au boot avec `sudo systemctl enable nftables`, testé après un
redémarrage réel (pas juste activé sur le papier).

## 4. Rootfs en lecture seule (overlay)

Activé via `raspi-config nonint do_overlayfs 0`. Mécanisme : le noyau superpose
une couche basse en lecture seule (la carte SD figée) et une couche haute en
RAM — toute écriture après le boot est redirigée vers la RAM et disparaît au
redémarrage suivant, empêchant la persistance d'une modification malveillante.

**Bug rencontré** : la fonction `enable_overlayfs()` de `raspi-config` tente
`apt-get install -y overlayroot` mais ne vérifie jamais si l'installation
réussit — elle modifie `cmdline.txt` (ajout de `overlayroot=tmpfs`) et rapporte
un succès même si le paquet n'a pas pu s'installer. Dans notre cas, la Pi
n'avait pas de DNS fonctionnel (`resolv.conf` vide, sous-réseau du partage de
connexion Windows), donc l'installation avait échoué silencieusement.

Diagnostic : `mount | grep overlay` vide après reboot malgré le paramètre de
boot présent → vérifier `/etc/overlayroot.conf` et `dpkg -l | grep overlayroot`
pour confirmer que le paquet est réellement installé, pas seulement supposé.

Correction :
```
# fix DNS d'abord (resolv.conf vide)
sudo nmcli con mod <connexion> ipv4.dns "8.8.8.8 1.1.1.1"
sudo nmcli con mod <connexion> ipv4.ignore-auto-dns yes
sudo nmcli con up <connexion>

sudo apt-get update
sudo apt-get install -y overlayroot
```

Autre piège : `/boot/firmware` est monté `ro` par défaut (`/etc/fstab`). Si une
install de paquet doit y écrire (ex. hook post-install d'`initramfs-tools`) sans
le remonter en écriture d'abord, ça échoue :
```
sudo mount -o remount,rw /boot/firmware
sudo dpkg --configure -a
sudo mount -o remount,ro /boot/firmware
```

Validé concrètement (pas juste en théorie) :
```
sudo touch /etc/preuve.txt   # présent
sudo reboot
ls /etc/preuve.txt           # No such file or directory
```

## Choix de scope assumé

Overlay appliqué à l'ensemble du rootfs, sans exception persistante pour le
dossier de travail du projet ni pour les logs — ce jalon vise à démontrer le
mécanisme d'overlay, pas à construire un système de partitions sur mesure
(réservé au jalon Buildroot). Conséquence : toute modification du code ou des
logs faite après activation de l'overlay ne survit pas à un redémarrage tant
que l'overlay reste actif.
