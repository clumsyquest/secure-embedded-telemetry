# J3 — Service systemd + dashboard web

## Objectif

Faire tourner la passerelle en service système robuste (démarre au boot, redémarre
seul en cas de crash) plutôt qu'en exécutant le binaire à la main dans un terminal,
et offrir une visibilité simple sur la télémétrie reçue via un petit dashboard web.

## Ce qui a été fait

- Le serveur UDP (`udp_server`) est packagé en service systemd : `secure-telemetry-gw.service`.
  Il démarre automatiquement au boot et redémarre seul s'il crashe.
- Un dashboard web minimal a été ajouté avec Flask (volontairement simple : pas
  l'objectif de ce projet de construire une interface web sophistiquée, l'effort
  est allé vers ce qui construit une compétence Linux embarqué réelle — systemd,
  journald — plutôt que du développement front-end). Packagé en service systemd
  séparé : `flask_project.service`.
- Journalisation propre via `journalctl`, avec un bug de persistance résolu
  (voir ci-dessous).

## Bug rencontré : les logs ne survivaient pas aux redémarrages

Root cause : Raspberry Pi OS livre un drop-in vendor
`/usr/lib/systemd/journald.conf.d/40-rpi-volatile-storage.conf` qui force
`Storage=volatile` — pensé à l'origine pour ménager l'usure de la carte SD — et
qui écrase silencieusement le `#Storage=auto` (commenté, donc inactif) du fichier
principal `/etc/systemd/journald.conf`. Sans comprendre ce mécanisme de
superposition des drop-ins, modifier le fichier principal n'aurait servi à rien.

Correction : un drop-in local dédié, `/etc/systemd/journald.conf.d/override.conf`,
contenant `Storage=persistent` — qui prend le dessus car chargé après le drop-in
vendor par ordre alphabétique. (Premier essai raté à cause d'un `storage=` en
minuscule, non reconnu par systemd — la casse compte.)

Validation : `journalctl --list-boots` accumule bien plusieurs boots après
plusieurs redémarrages, et `secure-telemetry-gw.service` redémarre seul après un
crash provoqué volontairement.

## Livrable

- Système qui survit à un redémarrage (service + logs)
- Dashboard accessible sur le réseau local (port 5000)
