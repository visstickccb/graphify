# Rust Companion

Appli web (PC et téléphone, installable, utilisable hors ligne) pour les joueurs de Rust : carte du serveur, raid, entretien, fabrication, recyclage, farm, électricité, builds en 3D, wiki, monuments, événements, commandes.

- `app/` : l'appli, sans étape de compilation. `app/data/*.json` : toutes les données du jeu, avec leur source et leur date dans `sources.json`.
- `worker.js` : le Worker Cloudflare qui sert l'appli et relaie BattleMetrics, RustMaps et le flux officiel des mises à jour.
- `outils/` : génération des données. `tests/` : vérifications.

```sh
node outils/local.mjs                                  # http://localhost:8788
for t in tests/*.mjs; do node $t; done                 # tests
```

## Mettre à jour les données après une mise à jour du jeu

1. Corriger `outils/` ou relancer l'import, puis changer la date dans `sources.json`.
2. `node outils/fichiers.mjs`, lancer les tests, pousser le commit.
3. Écrire l'identifiant du commit dans KV, clé `voulu` : le Worker bascule tout seul en une à deux minutes.

## Secrets facultatifs du Worker

`RUSTMAPS_KEY` : carte automatique des serveurs par taille et graine. `BATTLEMETRICS_TOKEN` : plus de demandes par minute.

Projet de joueur, ni affilié à Facepunch Studios, ni approuvé par eux.
