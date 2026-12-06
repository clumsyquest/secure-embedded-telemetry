# Modèle de menace — Durcissement (J4)

## Objectif de ce document

Ce modèle de menace ne vise pas seulement à protéger ce projet de télémétrie précis.
Il sert de méthode générique pour raisonner sur la sécurité de n'importe quel système
Linux embarqué : identifier ce qu'on protège, contre qui, par où, et avec quel impact —
puis justifier chaque mesure de durcissement par une menace précise qu'elle couvre.

Hypothèse de travail retenue : on considère la passerelle (Raspberry Pi) comme
**atteignable depuis un réseau qu'on ne contrôle pas entièrement** (autres machines,
éventuellement un attaquant distant si un service venait à être exposé publiquement),
indépendamment de la topologie réseau réelle actuelle du projet. Objectif : que le
raisonnement reste valable pour un vrai déploiement futur.

## 1. Actifs à protéger

- Le secret de session dérivé de l'ECDH (clé AES-GCM) une fois chargé en mémoire sur la Pi
- Les données de télémétrie (accéléro/gyro/température), en transit et une fois déchiffrées sur la Pi
- La disponibilité du service `secure-telemetry-gw.service`
- L'intégrité de l'OS de la Pi (binaires système, configuration, unités systemd)
- La Pi en tant que point d'entrée potentiel vers le reste du réseau

## 2. Threat actors — qui, et depuis où

- Un autre appareil sur le même réseau local, compromis ou hostile, qui scanne et sonde les services ouverts
- Un attaquant distant, dans l'hypothèse où un service serait un jour exposé sur internet (port forwarding, tunnel, VPN mal configuré) — pas le cas aujourd'hui, mais une hypothèse à couvrir pour que la méthode reste transférable
- Un attaquant avec accès physique à l'appareil (vol de la Pi ou de la carte SD, lecture hors-ligne du contenu)

## 3. Points d'entrée (surface d'attaque)

- Le service SSH (port 22) — identifiants faibles ou devinables, attaque par force brute
- Les services réseau de l'application : port UDP télémétrie (3333), dashboard web Flask (port 5000, service `flask_project.service`), et tout autre port qu'un `ss -tulpn` révélerait sans qu'on l'ait identifié
- Des services activés par défaut sur Raspberry Pi OS mais inutilisés dans ce projet (avahi/bonjour, bluetooth, etc.) — chaque service actif est une porte supplémentaire, utile ou non
- L'accès physique à la carte SD — lecture directe du contenu sur une autre machine si rien n'est protégé au repos

## 3bis. Scénarios concrets par point d'entrée

- **SSH (port 22)** : un attaquant scanne la plage réseau à la recherche du port 22 ouvert (pas une cible précise), puis tente une liste de mots de passe courants — classique sur Raspberry Pi à cause de l'historique `pi`/`raspberry` jamais changé sur des millions d'installations. S'il devine ou vole le mot de passe, il obtient un shell, souvent avec des droits sudo. Gain typique : recrutement de la machine dans un botnet (minage, DDoS), pas une attaque ciblée contre toi personnellement.
- **UDP télémétrie (3333)** : UDP est sans connexion ; un flood de paquets malformés force la Pi à tenter un déchiffrement/vérification GCM à chaque paquet avant d'échouer — déni de service bon marché, sans avoir besoin de casser le chiffrement.
- **Dashboard Flask (5000)** : si le serveur de dev Werkzeug tourne en `debug=True`, une exception applicative ouvre une console Python interactive dans le navigateur de l'attaquant — exécution de code à distance sans identifiants. Sans authentification sur le dashboard, n'importe qui atteignant le port voit les données en clair en ouvrant simplement l'URL.
- **Avahi/mDNS** : annonce automatiquement le hostname et les services de la Pi sur le réseau local — reconnaissance gratuite pour un attaquant, sans scan nécessaire.
- **Bluetooth découvrable** : surface d'attaque physique séparée du réseau Wi-Fi, exploitable à quelques mètres sans jamais toucher au réseau.
- **Accès physique à la carte SD** : un montage externe de la carte sur une autre machine contourne entièrement le login de l'OS — lecture des clés SSH, identifiants Wi-Fi, secrets, logs ; et modification possible (implant persistant) sans trace visible au redémarrage suivant ("evil maid").

## 4. Impact en cas de compromission

- Lecture des données de télémétrie en clair : le chiffrement protège le **transport**, pas ce qui se passe une fois la donnée déchiffrée et traitée sur la Pi
- Perte de disponibilité : arrêt ou perturbation du service
- **Persistance** : modification de fichiers système, implantation de quelque chose qui survit à un redémarrage
- Rebond : utilisation de la Pi comme point de pivot vers d'autres machines du réseau

## 5. Mesures de durcissement retenues et menace couverte

| Mesure | Menace couverte |
|---|---|
| SSH par clé uniquement (`PasswordAuthentication no`) | Force brute / vol de mot de passe sur le point d'entrée SSH |
| Pare-feu nftables, politique par défaut deny, n'autorisant que les ports réellement utilisés (SSH, UDP 3333, dashboard Flask 5000) | Réduction de la surface d'attaque réseau : empêche la découverte et l'exploitation de services non identifiés |
| Désactivation des services non utilisés (avahi, bluetooth, etc.) | Réduction du nombre de points d'entrée possibles, y compris ceux qu'on n'a pas pensé à fermer au niveau du pare-feu |
| Rootfs en lecture seule (overlay) | Limite l'impact d'une compromission : même si un attaquant obtient l'exécution de code, il ne peut pas modifier durablement le système ni persister après un redémarrage |

## 6. Hors périmètre pour ce jalon (noté pour plus tard)

- Authentification de l'échange ECDH (MITM actif toujours possible, déjà identifié lors du J2)
- Chiffrement au repos des données de télémétrie une fois déchiffrées sur la Pi
- Protection contre l'accès physique au-delà du chiffrement de la carte SD (hors scope J4)
