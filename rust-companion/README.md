# VX Roam

Appli web (PC et téléphone, installable, utilisable hors ligne) pour les joueurs de Rust : carte du serveur en 3D, escouade en direct, atelier de base et simulation de raid, entretien, fabrication, recyclage, farm, électricité, builds, wiki, monuments, événements, commandes.

- `app/` : l'appli, sans étape de compilation. `app/data/*.json` : toutes les données du jeu, avec leur source et leur date dans `sources.json`.
- `app/raid-du-jour.*`, `app/daily-raid.html` : le jeu quotidien (`/raid-du-jour`, `/daily-raid`), une page à part qui réutilise le moteur 3D. Ses règles et ses bases sont dans `app/raid-regles.js`.
- `worker.js` : le Worker Cloudflare qui sert l'appli et relaie Steam (ou BattleMetrics), RustMaps et le flux officiel des mises à jour. Il tient aussi les escouades : une par objet durable `Escouade`, effacée 14 jours après sa dernière modification.
- `outils/` : génération des données. `tests/` : vérifications.

```sh
node outils/local.mjs                                  # http://localhost:8788
for t in tests/*.mjs; do node $t; done                 # tests
```

## Mettre à jour les données après une mise à jour du jeu

1. `node outils/wiki.mjs /tmp/wiki` copie le wiki officiel, puis `node outils/import.mjs /tmp/wiki` refait `app/data/`.
2. Ce que le wiki n'a pas encore se corrige dans `outils/jeu.mjs` (`CORRECTIONS`, prix des blocs, raid) et `outils/fiches.mjs` (monuments, événements, commandes). Les noms français sont dans `outils/noms.txt`, les plans de bases dans `outils/builds.mjs`.
3. Changer les dates des sources dans `outils/jeu.mjs`, puis `node outils/fichiers.mjs` et les tests.
4. Mettre en ligne (étapes ci-dessous).

## Mettre en ligne

Le site est le Worker Cloudflare `vx-roam` (espace KV `rust-companion-fichiers`, l'ancien nom de l'appli, comme ce dossier). L'ancienne adresse, le Worker `rust-companion`, ne sert plus que `outils/ancien.js` : elle renvoie vers la nouvelle avec les données du joueur. Rien ne se recopie à la main, tout vient du commit poussé sur GitHub :

1. Pousser le commit, écrire son identifiant complet dans KV, clé `voulu`, et remettre le réveil `* * * * *` du Worker.
2. Quand la clé `actif` vaut ce commit (un quart d'heure au plus, le temps que le réveil démarre), lancer `outils/assets.js` avec l'outil Cloudflare : il met le code à jour, sert les fichiers en direct, sans limite de visites, et coupe le réveil.

## Secrets du Worker (tableau de bord Cloudflare, Paramètres, Variables et secrets)

| Nom | À quoi il sert | Où l'obtenir |
|---|---|---|
| `STEAM_KEY` | Recherche des serveurs par adresse ou par nom, joueurs en ligne, wipe | Gratuit : https://steamcommunity.com/dev/apikey |
| `RUSTMAPS_KEY` | Facultatif. Carte automatique d'après la taille et la graine | https://rustmaps.com/dashboard |
| `BATTLEMETRICS_TOKEN` | Facultatif, remplace Steam. Donne aussi la carte et les taux | Abonnement BattleMetrics |

Sans clé, tout marche sauf la recherche : on saisit son serveur à la main et on ouvre le fichier `.map` du jeu.

Projet de joueur, ni affilié à Facepunch Studios, ni approuvé par eux.
