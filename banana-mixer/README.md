# Visxeur Audio

Mixeur de bureau : entrée micro avec anti-bruit, onglet Effets (EQ 6 bandes avec courbe, autotune,
écho, delay), volume, pan, mute, VU-mètres, soundboard (MP4, MP3, WAV… la piste audio est extraite),
sortie master et écoute casque.
Interface sombre en verre, servie en local (127.0.0.1).

## Version à télécharger (sans Python)

1. Télécharge `VisxeurAudio-windows.zip` et décompresse-le où tu veux (Clic droit > Extraire tout).
2. Installe VB-Audio CABLE (voir plus bas) si tu veux router vers Discord ou OBS.
3. Double-clique sur `VisxeurAudio.exe`. Le mixeur s'ouvre dans ton navigateur.

Les clips du soundboard sont gardés dans le dossier `clips` à côté de l'exe.

Pour la fabriquer toi-même : sur Windows, lance `build_windows.bat` depuis le dossier du projet.
Le résultat est dans `dist\VisxeurAudio-windows.zip`.

## Installation (Windows)

```
py -m pip install -r requirements.txt
py app.py --list-devices
py app.py --input "<entrée multicanal ou micro>" --output "CABLE Input" --monitor "<casque>" --strips 2
```

## Blue Yeti

Par défaut, l'entrée est le **micro par défaut de Windows** (Paramètres > Système > Son > Entrée) : n'importe quel micro
ou casque avec micro. Un micro mono donne un canal, un micro stéréo (comme le Yeti) donne deux canaux, détectés tout seuls.
Pour choisir un autre micro sans changer Windows : `py app.py --input "nom du micro"`.

Réglages à faire sur le Yeti lui-même, car le logiciel ne les pilote pas :
- **Gain** : le molette à l'arrière. Vise des pics autour de -12 dB dans Windows.
- **Motif** : cardioïde pour une voix seule, stéréo pour deux sources.
- **Écoute directe** : le casque branché sur le Yeti a une latence nulle. « Écouter » du logiciel ajoute la latence.

Non vérifié : le réglage de l'anti-bruit et de la porte pour le Yeti n'a pas été calibré sur un vrai micro.

## Routage pour Discord, OBS, etc.

1. Installe VB-Audio Virtual Cable.
2. `--output "CABLE Input"` : le mix (micro + soundboard) part dans le câble.
3. Dans Discord ou OBS, choisis **CABLE Output** comme micro.
4. `--monitor "<casque>"` : tu entends exactement ce que les autres entendent. Active « Écouter » dans l'interface.

## Tests

```
py -m unittest discover -s tests -v
```

Les tests couvrent le DSP, la réduction de bruit, le décodage des fichiers, la soundboard et l'API HTTP.
Ils ne lisent aucun périphérique audio.

## Chaîne d'un canal

anti-bruit (RNNoise) → porte → compresseur → autotune → EQ 6 bandes → plugins VST3 → écho → delay → volume → pan → master.
Le soundboard entre dans le master. Le limiteur du master est le dernier étage.

Les **bus** (`--buses N`) sont des sorties stéréo supplémentaires. Chaque canal a des boutons « Bus k » qui envoient
une copie de son signal (après volume et pan) vers ce bus. Chaque bus a son volume et son muet.
Sortie : master en premières voies, puis une paire de voies par bus. Il faut un périphérique de sortie
à 2 + 2×N canaux.

- **Plugins VST3** : par canal, « Scanner » liste les VST3 du dossier système, « Ajouter » charge un fichier `.vst3`
  (chemin libre). Chaque plugin a Actif/Off, ✕ et ses paramètres en curseurs. Un plugin qui plante est coupé
  et son erreur s'affiche. Hébergement par `pedalboard` : Windows et macOS seulement.

## Fonctions

- **Porte** : coupe le signal sous un seuil, avec temps de relâche réglable.
- **Compresseur** : seuil, ratio et gain de sortie par canal.
- **Limiteur** sur le master, avec plafond réglable, et voyant CLIP quand le signal sature.
- **Analyseur** de spectre de la sortie, 48 bandes.
- **Presets** : « Sauver » télécharge un JSON de tous les réglages, « Charger » le réapplique.
- **Test micro 5 s** : enregistre le canal 1 après effets, puis le joue dans le soundboard.
- **Clips gardés** : les sons importés sont sauvegardés dans le dossier `clips/` et retrouvés au redémarrage.
- **Latence et coupures** affichées dans l'en-tête (coupure = dépassement de tampon audio signalé par le pilote).
- **Raccourcis** : Alt+1/2/3 changent d'onglet, Espace arrête tout, F active l'écoute, 1–9 jouent les pads.

## Autotune

Détection de hauteur par autocorrélation, puis correction vers la note la plus proche de la
tonalité et de la gamme choisies. Le « Force » règle la proportion de correction (0 = aucune).
Latence d'environ 25 ms. Le résultat est correct sur une voix, mais une correction de plus de
quelques demi-tons sonne artificiel : c'est la limite d'une méthode simple.

## Limites connues

- Un seul périphérique d'entrée : chaque canal = un canal de ce périphérique. Un câble stéréo donne un seul canal.
- Les bus demandent un périphérique de sortie multicanal. Le VB-CABLE stéréo ne suffit pas pour plus d'un bus.
- Les plugins VST3 ajoutent leur latence, qui n'est pas compensée. Le scan ne regarde que le dossier système.
- Pas de driver audio virtuel maison : on reste sur VB-Audio CABLE pour le routage vers les autres applications.
- Presets : un seul fichier, pas de bibliothèque de profils nommés.
- Réduction de bruit : RNNoise, 48 kHz uniquement, environ 15 ms de latence.
- Écoute casque sur un second périphérique : deux horloges audio qui dérivent peuvent produire des clics ou des coupures à la longue.
- Q fixe sur les bandes EQ, fréquences fixes (80 Hz à 12 kHz).
- Autotune : monophonique (une seule voix), pas de polyphonie.
- Rien de cela n'a encore été testé sur un vrai périphérique audio : à valider sur ta machine.
