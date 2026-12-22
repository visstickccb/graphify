# Rust Companion

Appli web (PC et téléphone, installable, utilisable hors ligne) pour les joueurs de Rust : carte du serveur, raid, entretien, fabrication, recyclage, farm, électricité, builds en 3D, wiki, monuments, événements, commandes.

- `app/` : l'appli, sans étape de compilation. `app/data/*.json` : toutes les données du jeu, avec leur source et leur date dans `sources.json`.
- `worker.js` : le Worker Cloudflare qui sert l'appli et relaie Steam (ou BattleMetrics), RustMaps et le flux officiel des mises à jour.
- `outils/` : génération des données. `tests/` : vérifications.

```sh
node outils/local.mjs                                  # http://localhost:8788
for t in tests/*.mjs; do node $t; done                 # tests
```

## Mettre à jour les données après une mise à jour du jeu

1. `node outils/wiki.mjs /tmp/wiki` copie le wiki officiel, puis `node outils/import.mjs /tmp/wiki` refait `app/data/`.
2. Ce que le wiki n'a pas encore se corrige dans `outils/jeu.mjs` (`CORRECTIONS`, prix des blocs, raid) et `outils/fiches.mjs` (monuments, événements, commandes). Les noms français sont dans `outils/noms.txt`, les plans de bases dans `outils/builds.mjs`.
3. Changer les dates des sources dans `outils/jeu.mjs`, puis `node outils/fichiers.mjs` et les tests.
4. Pousser le commit et écrire son identifiant complet dans KV, clé `voulu` : le Worker bascule tout seul en une à deux minutes.

## Secrets du Worker (tableau de bord Cloudflare, Paramètres, Variables et secrets)

| Nom | À quoi il sert | Où l'obtenir |
|---|---|---|
| `STEAM_KEY` | Recherche des serveurs par adresse ou par nom, joueurs en ligne, wipe | Gratuit : https://steamcommunity.com/dev/apikey |
| `RUSTMAPS_KEY` | Facultatif. Carte automatique d'après la taille et la graine | https://rustmaps.com/dashboard |
| `BATTLEMETRICS_TOKEN` | Facultatif, remplace Steam. Donne aussi la carte et les taux | Abonnement BattleMetrics |

Sans clé, tout marche sauf la recherche : on saisit son serveur à la main et on ouvre le fichier `.map` du jeu.

Projet de joueur, ni affilié à Facepunch Studios, ni approuvé par eux.
