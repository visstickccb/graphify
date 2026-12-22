// Textes des monuments, des événements et des commandes. Sources : voir SOURCES dans jeu.mjs.
// recycleur ou radiation : '' = il n'y en a pas, absent = aucune source fiable, l'appli affiche « À vérifier ».
const e = (titre, cartes, fusibles, gain, ...etapes) => ({ titre, cartes, fusibles, gain, etapes });
const guide = s => `https://rusthelp.com/monument/${s}`;
const reseau = (n, quoi) => `${n} gros fusible${n > 1 ? 's' : ''} à la Centrale : ${quoi}`;
const SELLES = ["Achète une selle à l'écurie, 75 ferraille la simple ou 90 la double, puis maintiens E sur un cheval du box pour le réclamer.", 'Les races ne courent pas toutes à la même vitesse : regarde chaque cheval avant de choisir.'];
const FUSIBLE_DOUTE = "Les guides ne sont pas d'accord sur le fusible : prends-en un au cas où.";

export const REGLE_ENIGMES = 'La minuterie de 30 minutes part au premier coffre ouvert, même si des joueurs restent sur place. Une radiation mortelle arrive 10 minutes avant la remise à zéro, et il faut 5 minutes en tout sans joueur.';

export const CARTES_ACCES = [
  { id: 'verte', trouver: ['Au sol ou sur une table : Casse automobile, Station-service, Supermarché abandonné, Phare, Terminal de ferry, Centrale électrique', 'Sur des scientifiques, environ 1 fois sur 3 aux Tunnels militaires et 1 fois sur 4 au bord des routes', 'Au Camp des bandits, pour environ 15 ferraille'] },
  { id: 'bleue', trouver: ['Derrière les portes vertes : Port, Terminal de ferry, Radtown, Antennes satellites, Station d’égouts, Le Dôme', 'Au Camp des bandits, pour environ 40 ferraille'] },
  { id: 'rouge', trouver: ['Derrière les portes bleues : Aérodrome, Centrale électrique, Gare de triage, Station d’épuration, Base de recherche arctique', 'Au Camp des bandits, pour environ 80 ferraille ou plus'] },
];

export const MONUMENTS = {
  'launch-site': {
    resume: "Le plus gros butin de l'île, gardé par le char Bradley.", difficulte: 'Très difficile', cartes: ['verte', 'rouge'], fusibles: 2, recycleur: '1 vert', radiation: 'Niveau 11, jusqu’à 52 par endroits', metro: true, reseau: reseau(10, '8 caisses en deux salles'),
    butin: ['Caisses élite', 'Livres de plans', 'Caisses du Bradley'], caisses: { Caisses: 85, Barils: 64, Scientifiques: 8 },
    enigmes: [
      e('Grand bâtiment', ['verte', 'rouge'], 2, '3 caisses élite, 20 caisses, 2 livres de plans', "Petit bâtiment près des trois réservoirs de carburant : passe la carte verte, pose le premier fusible et bascule l'interrupteur.", "Porte entre les deux conteneurs bleus : pose le deuxième fusible et bascule l'interrupteur.", 'Cours au grand bâtiment et passe la carte rouge tant que les fusibles tiennent, environ 3 minutes.'),
      e('Passerelle de la fusée, sans carte', [], 0, '4 caisses', "Bascule l'interrupteur minuté à côté de l'échafaudage de la fusée.", 'Traverse la passerelle.', 'Appuie sur le bouton tout au bout, avant la fin du temps.'),
    ],
    conseils: ['Le Bradley tourne dans la cour : longe les bâtiments et ne reste pas à découvert.', 'Le terminal qui fait tomber un satellite demande un module de visée du MLRS et 18 gros fusibles à la Centrale.'], page: guide('launch-site'),
  },
  'military-tunnel': {
    resume: 'Un labyrinthe plein de scientifiques, qui demande les trois cartes.', difficulte: 'Très difficile', cartes: ['verte', 'bleue', 'rouge'], fusibles: 1, recycleur: '1 vert, dehors', radiation: 'Niveau 11, jusqu’à 26', metro: true, reseau: reseau(10, '4 caisses'),
    butin: ['Caisses élite', 'Livres de plans', 'Baril de diesel'], caisses: { Caisses: 22, Barils: 14, Scientifiques: 33 },
    enigmes: [e('Laboratoire', ['verte', 'bleue', 'rouge'], 1, '3 caisses élite, 5 caisses, 2 livres de plans, 2 barils de diesel', "Pose le fusible près de l'entrée et bascule l'interrupteur minuté juste à côté.", 'Traverse les rails et passe la carte verte à la porte Storage.', 'Plus loin, passe la carte bleue à la porte Laboratory.', 'Passe la carte rouge à la dernière porte.')],
    conseils: ["Les lecteurs ne restent allumés que peu de temps : nettoie le chemin avant de lancer l'interrupteur.", 'Le recycleur est dans un abri en tôle, près de la sortie de Shelter 4.'], page: guide('military-tunnel'),
  },
  airfield: {
    resume: 'Une grande piste, deux recycleurs et une carte rouge à gagner.', difficulte: 'Moyen', cartes: ['verte', 'bleue'], fusibles: 2, recycleur: '2 verts', radiation: 'Moyenne', metro: true, reseau: reseau(4, '3 caisses'),
    butin: ['Carte rouge', 'Pages de plan', 'Baril de diesel'], caisses: { Caisses: 29, Barils: 11 },
    enigmes: [e('Tunnel sous la piste', ['verte', 'bleue'], 2, 'Carte rouge, 2 pages de plan, 3 barils de diesel, 7 caisses', "Premier étage du bâtiment de bureaux, vers le milieu de la piste : pose un fusible et bascule l'interrupteur minuté.", "Descends dans le tunnel entre les hangars 2 et 3. À gauche de l'échelle, passe la carte verte.", "Pose le deuxième fusible dans le boîtier près de l'armurerie (Armory).", 'Passe la carte bleue : la carte rouge est dans la salle, gardée par 3 scientifiques.')],
    conseils: ['Tour de contrôle, deuxième étage : le petit terminal double la fréquence des largages sur toute la carte.', 'Le grand terminal appelle un Chinook au-dessus de la piste. Il demande 18 gros fusibles à la Centrale.'], page: guide('airfield'),
  },
  'power-plant': {
    resume: "Une carte rouge à gagner, et le courant de toute l'île à rallumer.", difficulte: 'Moyen', cartes: ['verte', 'bleue'], fusibles: 1, recycleur: '2 verts et 1 rouge à 75 %', radiation: 'Jusqu’à 52, mais presque partout sans danger', metro: true, reseau: '4 gros fusibles sur place : une salle de butin',
    butin: ['Carte rouge', 'Pages de plan', 'Baril de diesel'], caisses: { Caisses: 31, Barils: 15 },
    enigmes: [e('Bâtiment principal', ['verte', 'bleue'], 1, 'Carte rouge, 3 pages de plan, 3 barils de diesel, 8 caisses', "Bâtiment de trois étages face à la tour de refroidissement cassée : sur le balcon, sous le deuxième escalier, bascule l'interrupteur du générateur.", "Traverse en diagonale jusqu'à l'abri au toit penché, au nord-ouest, et bascule le deuxième interrupteur. La porte verte ne reste active qu'une minute environ.", 'Premier étage du bâtiment principal : passe la carte verte, puis bascule le dernier interrupteur derrière les machines.', 'Troisième étage, zone de stockage : pose le fusible dans le boîtier du coin droit.', "Passe la carte bleue à la porte près de l'escalier.")],
    conseils: ['Une carte verte se trouve sur place.', 'Les gros fusibles sont à part de cette énigme. Ils servent au réseau : 1 allume les poteaux, 4 remontent les recycleurs verts à 60 %, 10 lancent les pompes à pétrole, 18 ouvrent le recycleur rouge, le Chinook et le satellite.'], page: guide('power-plant'),
  },
  'water-treatment': {
    resume: 'Une carte bleue contre la carte rouge, et une salle gratuite derrière une vanne.', difficulte: 'Moyen', cartes: ['bleue'], fusibles: 1, recycleur: '1 vert', radiation: 'Moyenne', metro: true, reseau: reseau(4, '4 caisses et la roue de pression'),
    butin: ['Carte rouge', 'Pages de plan', 'Baril de diesel'], caisses: { Caisses: 30, Barils: 13 },
    enigmes: [
      e('Porte bleue', ['bleue'], 1, 'Carte rouge, 2 pages de plan, 3 barils de diesel, 6 caisses', "Salle du banc de réparation, à l'étage : pose le fusible dans le boîtier.", "Cours par le balcon jusqu'au bâtiment du recycleur.", 'Deuxième étage : passe la carte bleue.'),
      e('Salle de la vanne, sans carte', [], 0, '4 caisses', 'Entrepôt central : maintiens E sur la vanne pour lever la porte blindée.', 'Entre et vide les caisses.'),
    ],
    conseils: ["Quand le réseau est allumé, mets un engrenage dans chaque mécanisme de vanne pour remplir la cuve : les tuyaux au bord des routes redonnent alors de l'eau."], page: guide('water-treatment-plant'),
  },
  'train-yard': {
    resume: 'Une carte bleue et un fusible contre la carte rouge.', difficulte: 'Moyen', cartes: ['bleue'], fusibles: 1, recycleur: '1 vert', radiation: 'Moyenne', metro: true, reseau: reseau(4, '4 caisses'),
    butin: ['Carte rouge', 'Pages de plan'], caisses: { Caisses: 30, Barils: 15, Scientifiques: 4 },
    enigmes: [e('Bureau', ['bleue'], 1, 'Carte rouge, 2 pages de plan, 9 caisses', "Bâtiment du recycleur : bascule l'interrupteur du générateur. Le temps commence à tourner.", "Monte en haut de la tour d'aiguillage et bascule l'interrupteur.", 'Bâtiment principal, vers le milieu : pose le fusible.', 'Passe la carte bleue. La carte rouge est sur le bureau.')],
    conseils: ['Si le temps est écoulé, recommence depuis le générateur.'], page: guide('train-yard'),
  },
  excavator: {
    resume: 'Une machine géante qui mine pour toi contre du diesel.', difficulte: 'Difficile', recycleur: '1 vert', radiation: 'Faible à moyenne', metro: true,
    butin: ['Pierre', 'Fragments de métal', 'Soufre', 'Métal haute qualité'], caisses: { Caisses: 18, Scientifiques: 18 },
    conseils: ['1 baril de diesel fait tourner la machine 2 minutes.', 'En 2 minutes, au choix : 10 000 pierres, 5 000 fragments de métal, 2 000 minerai de soufre ou 100 minerai de métal haute qualité.'], page: guide('giant-excavator-pit'),
  },
  'missile-silo': {
    resume: 'Un complexe souterrain derrière une carte rouge, avec 4 caisses élite.', difficulte: 'Très difficile', cartes: ['rouge'], fusibles: 0, recycleur: '', radiation: 'Niveau 26, jusqu’à 81', reseau: reseau(10, '4 caisses'),
    butin: ['Caisses élite', 'Livres de plans', 'Baril de diesel'], caisses: { Caisses: 39, Scientifiques: 27 },
    enigmes: [e('Entrée du silo', ['rouge'], 0, '4 caisses élite, 20 caisses, 2 livres de plans, 3 barils de diesel', "Dans la tour, passe la carte rouge et appuie sur le bouton rouge à côté : la trappe s'ouvre une vingtaine de secondes.", 'Descends. Tu ne pourras pas ressortir par là.', 'Ascenseur, niveau 1 : nettoie le hall et la salle de contrôle.', 'Poste de sécurité : le bouton rouge ouvre les portes blindées de la sortie.')],
    conseils: ["Au début du wipe, un mur barre le chemin. Il se casse à l'explosif, ou s'abîme tout seul après 24 heures.", 'Prévois une vraie protection contre la radiation, comme la combinaison hazmat.', FUSIBLE_DOUTE], page: guide('missile-silo'),
  },
  'desert-base': {
    resume: 'Une petite base dans le désert, avec le camion lance-roquettes MLRS.', difficulte: 'Moyen', recycleur: '', radiation: '',
    butin: ['Caisses militaires'], caisses: { Caisses: 7, Barils: 2, Scientifiques: 7 }, conseils: ['Le MLRS a besoin de ses roquettes et de son module de visée. Après un tir, il attend 20 minutes.'], page: guide('abandoned-military-base'),
  },
  'arctic-base': {
    resume: "Deux garages à carte bleue dans la neige : une carte rouge d'un côté, une motoneige de l'autre.", difficulte: 'Moyen', cartes: ['bleue'], fusibles: 0, recycleur: '1 vert', radiation: 'Niveau 3, jusqu’à 11',
    butin: ['Carte rouge', 'Pages de plan', 'Motoneige'], caisses: { Caisses: 23, Barils: 24, Scientifiques: 10 },
    enigmes: [e('Garage de la carte rouge', ['bleue'], 0, 'Carte rouge, 2 pages de plan, 4 caisses', 'Élimine les scientifiques autour.', 'Passe la carte bleue au lecteur du garage.', 'La carte rouge est posée sur une caisse, au fond.'), e('Garage de la motoneige', ['bleue'], 0, '1 motoneige', "Passe la carte bleue au lecteur de l'autre garage.")],
    conseils: ['Couvre-toi bien : il fait froid.', 'Aucun fusible à emporter.'], page: guide('arctic-research-base'),
  },
  'sewer-branch': {
    resume: 'Petit monument avec deux recycleurs et une carte bleue à gagner.', difficulte: 'Facile', cartes: ['verte'], fusibles: 1, recycleur: '2 verts', radiation: 'Niveau 3, jusqu’à 11', reseau: reseau(4, '3 caisses'),
    butin: ['Carte bleue', 'Page de plan'], caisses: { Caisses: 20, Barils: 4 },
    enigmes: [e('Égouts', ['verte'], 1, 'Carte bleue, 1 page de plan, 9 caisses', 'Casse la porte du petit bâtiment rouge, en surface.', "À l'intérieur, pose le fusible et bascule l'interrupteur.", 'Descends dans le tunnel et passe la carte verte.')],
    conseils: ['Une petite raffinerie est sur place.'], page: guide('sewer-branch'),
  },
  junkyard: {
    resume: 'Sans garde ni radiation : parfait pour les premières caisses.', difficulte: 'Facile', recycleur: '1 vert', radiation: '', reseau: reseau(1, "jusqu'à 3 caisses"),
    butin: ['Carte verte'], caisses: { Caisses: 20, Barils: 10 }, conseils: ['Une carte verte se trouve au sol.'], page: guide('junkyard'),
  },
  satellite: {
    resume: 'Petit et rapide : une carte verte contre une carte bleue.', difficulte: 'Facile', cartes: ['verte'], fusibles: 1, recycleur: '1 vert', radiation: 'Jusqu’à 11',
    butin: ['Carte bleue', 'Page de plan'], caisses: { Caisses: 9, Barils: 18 },
    enigmes: [e('Les deux cabanes', ['verte'], 1, 'Carte bleue, 1 page de plan, 2 caisses', 'Cabane sans lecteur de carte : pose le fusible.', "Bascule l'interrupteur dehors.", 'Passe la carte verte à la deuxième cabane.')], page: guide('satellite-dish'),
  },
  dome: {
    resume: 'La grande sphère radioactive, avec son pétrole et une carte bleue.', difficulte: 'Moyen', cartes: ['verte'], fusibles: 1, recycleur: "1 vert, dans la salle de l'énigme", radiation: 'Oui, niveau non confirmé',
    butin: ['Carte bleue', 'Page de plan', 'Baril de diesel', 'Pétrole brut'], caisses: { Caisses: 15, Barils: 20 },
    enigmes: [e('Au pied du Dôme', ['verte'], 1, 'Carte bleue, 1 page de plan, 2 barils de diesel, 2 caisses', 'Pose le fusible dans le boîtier, à la base.', 'Passe la carte verte.')],
    conseils: [FUSIBLE_DOUTE, 'Deux petites raffineries sont sur place.', 'Quand les plateformes pétrolières pompent, le pétrole arrive ici. Il se récupère avec un module citerne.'], page: guide('the-dome'),
  },
  apartments: {
    resume: 'Des chambres et des boutiques à louer, pour commencer un wipe sans base.', recycleur: '', metro: true,
    conseils: ['Parle à la réceptionniste dans le hall. La chambre du sous-sol coûte 25 ferraille, puis au moins 10 par jour.', 'Mets de la ferraille dans la fente près de ta porte. Sans loyer, tu perds la chambre et tout ce qui est dedans. La réserve est limitée à 72 heures.', "Une clé passe-partout, cachée sur l'île, ouvre n'importe quelle chambre pendant 5 minutes : n'y laisse rien de précieux.", 'Boutique : 12 heures de loyer d’avance au minimum. Après 6 heures, un autre joueur peut la reprendre en payant le double.'], page: guide('apartment-complex'),
  },
  ziggurat: {
    resume: 'Un temple de la jungle, sans garde ni radiation.', difficulte: 'Facile', recycleur: '1 vert', radiation: '',
    butin: ['Sarbacane', 'Fléchettes'], caisses: { Caisses: 8, Barils: 6 }, conseils: ['La sarbacane et ses fléchettes se trouvent surtout ici.', 'Caisses et barils reviennent toutes les 30 à 36 minutes.'], page: guide('jungle-ziggurat'),
  },
  outpost: {
    resume: 'Zone sûre : 7 boutiques et 3 recycleurs.', recycleur: '3 jaunes, à 40 %', radiation: '', metro: true,
    conseils: ['Exemples de prix : 250 fragments de métal pour 25 ferraille, un poste informatique pour 300, une tourelle automatique pour 400.', 'Les recycleurs rendent moins ici que dans les monuments, mais personne ne peut te tirer dessus.'], page: guide('outpost'),
  },
  'bandit-camp': {
    resume: "Zone sûre : hélicoptères, cartes d'accès et jeux d'argent.", recycleur: '2 jaunes, à 40 %', radiation: '',
    conseils: ["Air Wolf vend le minicoptère 750 ferraille, l'hélicoptère de transport 1 250 et l'hélicoptère d'attaque 2 250.", "Cartes d'accès : environ 15 ferraille la verte, 40 la bleue, 80 la rouge. Le prix peut monter."], page: guide('bandit-camp'),
  },
  'fishing-village': {
    resume: "Zone sûre au bord de l'eau : bateaux, sous-marins et achat de poisson.", recycleur: '', radiation: '',
    conseils: ['Prix des bateaux : barque 125 ferraille, RHIB 300, sous-marin solo 200, sous-marin duo 300.', 'Le poissonnier échange tes poissons.'], page: guide('large-fishing-village'),
  },
  ranch: { resume: "Zone sûre : chevaux, selles et animaux d'élevage.", recycleur: '', radiation: '', conseils: [...SELLES, 'Le marchand vend des veaux à 300 ferraille et des agneaux à 150.'], page: guide('ranch') },
  barn: { resume: "Zone sûre : écurie, animaux d'élevage et missions du chasseur.", recycleur: '', radiation: '', conseils: SELLES, page: guide('large-barn') },
  'gas-station': {
    resume: 'Arrêt rapide au bord de la route, avec recycleur et carte verte garantie.', difficulte: 'Facile', recycleur: '1 vert', radiation: '',
    butin: ['Carte verte', 'Pièces de voiture'], caisses: { Caisses: 16 }, conseils: ["Allume le générateur sur le côté du garage : le pont élévateur marche, et la fosse en dessous peut cacher de bonnes pièces de voiture. Le réseau de la Centrale l'alimente aussi."], page: guide('oxums-gas-station'),
  },
  supermarket: {
    resume: 'Arrêt rapide au bord de la route, sans garde ni radiation.', difficulte: 'Facile', recycleur: '1 vert', radiation: '',
    butin: ['Carte verte', 'Nourriture'], caisses: { Caisses: 13, Barils: 3 }, conseils: ['Une carte verte se trouve sur place.', 'Le congélateur donne de la nourriture tant que la Centrale tourne.'], page: guide('abandoned-supermarket'),
  },
  'mining-outpost': {
    resume: 'Un petit entrepôt au bord de la route, sans garde ni radiation.', difficulte: 'Facile', recycleur: '1 vert', radiation: '',
    caisses: { Caisses: 8 }, conseils: ['Un banc de réparation est sur place.', 'Une moto ou un vélo peut apparaître ici.'], page: guide('mining-outpost'),
  },
  radtown: {
    resume: 'La vieille ville radioactive : une carte verte contre une carte bleue.', difficulte: 'Moyen', cartes: ['verte'], fusibles: 1, recycleur: '1 vert', radiation: 'Par endroits, jusqu’à 26', reseau: reseau(4, 'une salle de butin'),
    butin: ['Carte bleue', 'Page de plan', 'Caisses militaires'], caisses: { Caisses: 32, Barils: 15 },
    enigmes: [e('Garage', ['verte'], 1, 'Carte bleue, 1 page de plan, 2 caisses militaires', "Côté gauche du garage : pose le fusible et bascule l'interrupteur.", "Monte l'escalier jusqu'à la salle du haut.", 'Passe la carte verte à la porte de droite.')], page: guide('radtown'),
  },
  'sulfur-quarry': { resume: '1 baril de diesel donne 1 000 minerai de soufre.', recycleur: '', butin: ['Minerai de soufre'], conseils: ['Un baril dure un peu plus de 2 minutes.'], page: guide('sulfur-quarry') },
  'stone-quarry': { resume: '1 baril de diesel donne 5 000 pierres et 1 000 minerai de métal.', recycleur: '', butin: ['Pierre', 'Minerai de métal'], conseils: ['Un baril dure un peu plus de 2 minutes.'], page: guide('stone-quarry') },
  'hqm-quarry': { resume: '1 baril de diesel donne 50 minerai de métal haute qualité.', recycleur: '', butin: ['Minerai de métal haute qualité'], conseils: ['Un baril dure un peu plus de 2 minutes.'], page: guide('hqm-quarry') },
  harbor: {
    resume: 'Grand ou petit, sans garde ni radiation. Une carte verte contre une carte bleue.', difficulte: 'Facile', cartes: ['verte'], fusibles: 1, recycleur: '1 vert', radiation: '', metro: true, reseau: reseau(1, 'une salle de butin'),
    butin: ['Carte bleue', 'Page de plan'], caisses: { 'Caisses, grand port': 11, 'Barils, grand port': 45, 'Caisses, petit port': 14, 'Barils, petit port': 40 },
    enigmes: [
      e('Port avec bâtiment à étage', ['verte'], 1, 'Carte bleue, 1 page de plan', "Pose le fusible et bascule l'interrupteur dans le bâtiment à deux étages.", "Monte et passe la carte verte à l'étage."),
      e('Port avec hangar', ['verte'], 1, 'Carte bleue, 1 page de plan', "Bascule d'abord l'interrupteur dehors.", "Pose le fusible à l'intérieur.", 'Passe la carte verte à la porte du fond, à droite.'),
    ],
    conseils: ['Le Cargo peut y accoster une dizaine de minutes, avec ses scientifiques.'], page: guide('harbor-large'),
  },
  'ferry-terminal': {
    resume: 'Sans garde ni radiation, avec une carte verte gratuite sur place.', difficulte: 'Facile', cartes: ['verte'], fusibles: 1, recycleur: '1 vert', radiation: '', metro: true, reseau: reseau(1, 'une salle de butin'),
    butin: ['Carte bleue', 'Page de plan'], caisses: { Caisses: 14, Barils: 32 },
    enigmes: [e('Les deux cabanes', ['verte'], 1, 'Carte bleue, 1 page de plan, 2 caisses', "Cabane de gauche : pose le fusible, puis bascule l'interrupteur juste derrière.", "Cours à la cabane d'en face et passe la carte verte. Le temps est compté : pille au retour.")],
    conseils: ['La carte verte est sur une table, dans le bâtiment en face du recycleur extérieur.', FUSIBLE_DOUTE], page: guide('ferry-terminal'),
  },
  lighthouse: {
    resume: 'Une carte verte gratuite, un recycleur, et la réparation qui ouvre la Haute mer.', difficulte: 'Facile', recycleur: '1 vert', radiation: '',
    butin: ['Carte verte'], caisses: { Caisses: 10, Barils: 10 }, conseils: ['Réparer le phare ouvre la Haute mer pour tout le serveur. Une seule réparation compte pour tous les phares.', "Ce n'est pas une zone sûre."], page: guide('lighthouse'),
  },
  'oil-rig': {
    resume: 'En mer, bien gardée, avec une caisse verrouillée.', difficulte: 'Difficile', cartes: ['verte', 'bleue'], fusibles: 1, recycleur: '', radiation: '',
    butin: ['Caisse verrouillée', 'Livres de plans', 'Caisses militaires'], caisses: { Caisses: 25, Barils: 15, Scientifiques: 15 },
    enigmes: [e('Salle verte', ['verte'], 0, 'Environ 3 caisses', 'Niveau 3 : passe la carte verte.'), e('Salle bleue', ['bleue'], 0, undefined, 'Niveau 4, bâtiment administratif : passe la carte bleue.'), e('Salle au fusible', [], 1, '2 caisses militaires', 'Pose le fusible.', 'Appuie sur le bouton pour ouvrir.')],
    conseils: ["La caisse verrouillée n'a pas besoin de carte : 15 minutes de piratage. Un Chinook amène 6 scientifiques lourds.", "Avec 10 gros fusibles à la Centrale, l'interrupteur envoie du pétrole au Dôme, deux fois moins que la grande plateforme."], page: guide('oil-rig'),
  },
  'large-oil-rig': {
    resume: 'La plus dure des deux : trois salles à carte et une caisse verrouillée.', difficulte: 'Très difficile', cartes: ['verte', 'bleue', 'rouge'], fusibles: 0, recycleur: '', radiation: '',
    butin: ['Caisse verrouillée', 'Caisses élite', 'Livres de plans', 'Baril de diesel'], caisses: { Caisses: 26, Barils: 33, Scientifiques: 27 },
    enigmes: [e('Salle verte', ['verte'], 0, undefined, 'Niveau 3 : passe la carte verte.'), e('Salle bleue', ['bleue'], 0, '4 caisses militaires', 'Niveau 4 : passe la carte bleue.'), e('Salle rouge', ['rouge'], 0, 'Environ 7 caisses', 'Au début du wipe, un mur barre le chemin : casse-le au C4 ou au sac explosif.', "Niveau 6, près de l'héliport : passe la carte rouge.")],
    conseils: ["La caisse verrouillée n'a pas besoin de carte : 15 minutes de piratage. Un Chinook amène une dizaine de scientifiques lourds.", 'Une carte verte et 4 barils de diesel sont sur la plateforme.', "Avec 10 gros fusibles à la Centrale, l'interrupteur envoie du pétrole au Dôme pendant 20 minutes."], page: guide('large-oil-rig'),
  },
  'underwater-lab': {
    resume: 'Sous la mer, un plan différent à chaque carte.', difficulte: 'Difficile', cartes: ['verte', 'bleue', 'rouge'], fusibles: 2, recycleur: '', radiation: 'Oui, niveau non confirmé',
    butin: ['Caisses élite', 'Livres de plans'], caisses: { Caisses: 25, Barils: 2, Scientifiques: 4 },
    enigmes: [e('Entrer', [], 0, undefined, "En sous-marin par le bassin, ou à la nage avec une bouteille de plongée.", 'Repère les portes : leur place change à chaque carte.'), e('Salles vertes', ['verte'], 0, undefined, 'Passe simplement la carte verte.'), e('Salles bleues', ['bleue'], 1, undefined, "Pose le fusible et bascule l'interrupteur minuté.", 'Passe la carte bleue avant la fin du temps.'), e('Salles rouges', ['rouge'], 2, 'Caisses élite et livres de plans', 'Pose les fusibles et bascule les interrupteurs.', 'Passe la carte rouge. Une des salles demande aussi une carte bleue.')],
    conseils: ['Emporte une carte rouge et 2 fusibles : ce sont les meilleures salles.', 'Des cartes vertes traînent au sol.', 'Sous-marin au Village de pêcheurs : 200 ferraille le solo, 300 le duo.'], page: guide('underwater-lab'),
  },
  'tunnel-entrance': {
    resume: "Elle descend au métro, qui relie les grands monuments sous l'île.", difficulte: 'Moyen',
    conseils: ["L'ascenseur est plus rapide que l'escalier, mais moins sûr.", 'En bas et sur chaque quai, des habitants du métro armés gardent les caisses. Ils ont 125 points de vie.', 'Les draisines roulent au carburant de basse qualité. Elles attendent derrière les portes marquées Maintenance Room.', 'Au volant, les touches gauche et droite choisissent la voie aux aiguillages.'], page: 'https://rust.facepunch.com/news/freight-transit-line',
  },
};

const CAISSE = { nom: 'Caisse verrouillée', s: 900 };
export const EVENEMENTS = [
  { id: 'wipe', nom: 'Wipe mensuel', en: 'Force Wipe', ic: 'temps', texte: 'Une fois par mois, la mise à jour du jeu efface la carte et les bases de tous les serveurs. La date est annoncée par Facepunch.', faits: { Rythme: 'Premier jeudi du mois, 19 h à Londres', 'Plans appris': 'Gardés, sauf si le serveur les efface', 'Entre deux': 'Certains serveurs wipent aussi chaque semaine' } },
  { id: 'cargo', nom: 'Cargo', en: 'Cargo Ship', ic: 'bateau', danger: 'Élevé', texte: "Un grand navire fait le tour de l'île avec ses scientifiques. Il porte jusqu'à trois caisses verrouillées, et peut accoster au port.", faits: { Fréquence: 'Toutes les 2 h 30 à 4 h 20', Durée: '50 min, puis 10 min pour partir', 'Autres caisses': '3 vagues, à 10 min d’écart', Piratage: '15 min par caisse' }, minuteries: [{ nom: 'Cargo : départ', s: 3000 }, CAISSE] },
  { id: 'helicoptere', nom: 'Hélicoptère de patrouille', en: 'Patrol Helicopter', ic: 'avion', danger: 'Élevé', texte: 'Il survole les monuments et attaque les joueurs bien équipés. Abattu, il laisse des caisses en feu : attends que les flammes tombent.', faits: { Fréquence: 'Toutes les 2 à 3 h', Durée: '30 min', 'Points de vie': '10 000, et 900 par rotor', Butin: '4 caisses' }, minuteries: [{ nom: 'Hélicoptère : départ', s: 1800 }] },
  { id: 'chinook', nom: 'Chinook', en: 'CH-47 Chinook', ic: 'avion', danger: 'Élevé', texte: 'Il choisit un monument au hasard et y dépose une caisse verrouillée.', faits: { Fréquence: 'Toutes les 1 h 30 à 3 h', Piratage: '15 min', Butin: 'Toujours 2 livres de plans', 'Sans pirate': 'La caisse part après 2 h' }, minuteries: [CAISSE] },
  { id: 'bradley', nom: 'Char Bradley', en: 'Bradley APC', ic: 'char', danger: 'Élevé', texte: 'Le char qui garde la cour du Site de lancement. Détruit, il laisse des caisses qui brûlent quelques minutes.', faits: { Retour: "Environ 1 h après l'avoir détruit", 'Points de vie': '1 000', Butin: '3 caisses' }, minuteries: [{ nom: 'Bradley : retour', s: 3600 }, { nom: 'Bradley : caisses éteintes', s: 240 }] },
  { id: 'plateformes', nom: 'Caisse des plateformes', en: 'Oil Rig Locked Crate', ic: 'derrick', danger: 'Élevé', texte: "Lancer le piratage fait venir un Chinook plein de scientifiques lourds. Aucune carte d'accès à prévoir.", faits: { Piratage: '15 min', 'Petite plateforme': '6 scientifiques lourds', 'Grande plateforme': 'Une dizaine', Butin: 'Toujours 2 livres de plans' }, minuteries: [{ nom: 'Caisse de la plateforme', s: 900 }] },
  { id: 'largage', nom: 'Largage', en: 'Airdrop', ic: 'cible', danger: 'Moyen', texte: "Un avion lâche une caisse en parachute, et tout le monde la voit tomber. Un signal de ravitaillement en appelle une où tu veux.", faits: { Fréquence: 'Toutes les 30 à 60 min', 'Deux fois plus souvent': "Quand le petit terminal de l'Aérodrome est chargé" } },
  { id: 'satellite', nom: 'Chute de satellite', en: 'Satellite Crash', ic: 'fusee', danger: 'Élevé', texte: "Depuis un terminal du Site de lancement, un joueur choisit un satellite et l'endroit où il tombe. Tout le serveur le voit descendre.", faits: { Condition: '18 gros fusibles à la Centrale et un module de visée du MLRS', Chute: 'Environ 10 min', 'Entre deux chutes': 'Environ 1 h, selon les guides', Butin: 'Des caisses à laisser refroidir' }, minuteries: [{ nom: 'Satellite : impact', s: 600 }] },
  { id: 'haute-mer', nom: 'Haute mer', en: 'Deep Sea', ic: 'ancre', danger: 'Élevé', texte: 'Une zone au large : des îles, quatre bateaux fantômes et une ville flottante sans combat. Il faut un bateau construit par un joueur, les RHIB ne passent plus.', faits: { Ouverture: '3 h, puis fermée 1 h 30', Condition: "Un phare réparé, si l'île en a un", 'Avant la fermeture': 'Tempête à 30 min, radiation à 5 min', Recycleurs: '3 dans la ville flottante, à 40 %' }, minuteries: [{ nom: 'Haute mer : fermeture', s: 10800 }, { nom: 'Haute mer : réouverture', s: 5400 }] },
  { id: 'patrouille-mer', nom: 'Bateaux de scientifiques', en: 'Mainland Scientist Boats', ic: 'bateau', danger: 'Moyen', texte: "Un ou deux groupes patrouillent autour de l'île. Ils n'attaquent que les joueurs bien équipés.", faits: { Durée: "Jusqu'à 1 h", 'Sur la carte': 'Aucun marqueur, aucune annonce' } },
  { id: 'marchand', nom: 'Marchand ambulant', en: 'Travelling Vendor', ic: 'voiture', danger: 'Faible', texte: "Un véhicule fait le tour des routes et vend de l'équipement.", faits: { Fréquence: 'Toutes les 2 h 30 à 4 h 20', Durée: "Jusqu'à 30 min" }, minuteries: [{ nom: 'Marchand : départ', s: 1800 }] },
  { id: 'reseau', nom: 'Réseau électrique', en: 'Power Grid', ic: 'electricite', danger: 'Moyen', texte: "Des gros fusibles posés à la Centrale rallument l'île pour tout le monde. Ils s'usent, 4 fois moins vite quand il y a 10 joueurs ou moins.", faits: { '1 gros fusible': 'Courant sur les poteaux de route, congélateur du supermarché', '4 gros fusibles': 'Recycleurs verts à 60 %, salles de plusieurs monuments', '10 gros fusibles': 'Pompes à pétrole, salles des grands monuments', '18 gros fusibles': 'Recycleur rouge à 75 %, Chinook et satellite' } },
  { id: 'petrole', nom: 'Pétrole du Dôme', en: 'Dome Pumping', ic: 'goutte', danger: 'Moyen', texte: 'Un interrupteur sur chaque plateforme pétrolière envoie du brut au Dôme. Il faut un module citerne pour le prendre, puis un pont élévateur pour le vider.', faits: { Durée: '20 min', Condition: '10 gros fusibles à la Centrale', 'Petite plateforme': 'Moitié moins', 'Les deux ensemble': '1,5 fois plus' }, minuteries: [{ nom: 'Pétrole du Dôme', s: 1200 }] },
  { id: 'enigmes', nom: 'Retour des énigmes', en: 'Puzzle Reset', ic: 'acces', danger: 'Moyen', texte: REGLE_ENIGMES, faits: { Retour: '30 min', Radiation: '10 min avant' }, minuteries: [{ nom: 'Énigme : retour', s: 1800 }, { nom: 'Énigme : radiation', s: 1200 }] },
  { id: 'fenetre-raid', nom: 'Fenêtre de raid', en: 'Softcore Raid Window', ic: 'raid', texte: "Sur les serveurs Softcore, les murs et les portes protégés par une armoire ne se cassent qu'à certaines heures. Les autres serveurs n'ont pas cette règle.", faits: { Horaire: '18 h à 21 h, heure du serveur', Exception: "Une armoire posée depuis moins d'une heure ne protège pas" } },
];

// [groupe, commande, ce qu'elle fait, action pour créer un raccourci]
const PERF = 'Affichage et images par seconde', JEU = 'En jeu', RACCOURCIS = 'Raccourcis tout prêts', CONSOLE = 'Console et connexion', ADMIN = 'Pour les admins';
export const COMMANDES = [
  [PERF, 'perf 1', "Affiche tes images par seconde. De 0 (rien) à 6 : s'ajoutent la latence, la mémoire, le ping…", '~perf 1;perf 0'],
  [PERF, 'fps.limit 144', "Limite les images par seconde. Mets la fréquence de ton écran."],
  [PERF, 'graphics.fov 90', 'Change le champ de vision, de 70 à 90.', '~graphics.fov 70;graphics.fov 80;graphics.fov 90'],
  [PERF, 'graphics.vm_horizontal_flip 1', "Passe l'arme dans la main gauche. 0 pour revenir à droite.", '~graphics.vm_horizontal_flip 1;graphics.vm_horizontal_flip 0'],
  [PERF, 'headlerp_inertia false', 'La vue revient tout de suite devant après un regard libre (Alt).'],
  [PERF, 'netgraph.enabled true', 'Affiche le trafic réseau en haut de l’écran. false pour l’enlever.'],
  [PERF, 'benchmark', 'Lance un test de performance de ton PC.'],
  [JEU, 'combatlog', 'Montre tes derniers dégâts donnés et reçus.', 'consoletoggle;combatlog'],
  [JEU, 'kill', 'Tue ton personnage pour réapparaître.', 'kill'],
  [JEU, 'ping', 'Donne ton temps de réponse avec le serveur.'],
  [JEU, 'printpos', 'Donne ta position exacte sur la carte.'],
  [JEU, 'world.rendermap', 'Enregistre une image de la carte. Tu peux ensuite la charger dans Rust Companion.'],
  [JEU, 'gesture wave', 'Salue de la main. Marche aussi avec victory, shrug, thumbsup, chicken, hurry et whoa.', 'gesture wave'],
  [JEU, 'mute NomDuJoueur', "Cache les messages d'un joueur. unmute pour les revoir, mutelist pour la liste."],
  [RACCOURCIS, 'bind x forward;sprint', "Course automatique, jusqu'à ce que tu appuies sur avancer.", 'forward;sprint'],
  [RACCOURCIS, 'bind z duck', "Reste accroupi, jusqu'à ce que tu t'accroupisses à la main.", 'duck'],
  [RACCOURCIS, 'bind [leftshift+f11] attack', "Frappe ou mine sans s'arrêter, jusqu'au prochain clic.", 'attack'],
  [RACCOURCIS, 'bind mouse1 +lighttoggle;+attack2', 'Allume la lampe ou le laser quand tu vises.', '+lighttoggle;+attack2'],
  [RACCOURCIS, 'bind mousewheelup "craft.add -2072273936 2"', 'Fabrique 2 bandages.', 'craft.add -2072273936 2'],
  [RACCOURCIS, 'bind 8 chat.teamsay "On y va"', "Envoie un message à l'équipe.", 'chat.teamsay "On y va"'],
  [RACCOURCIS, 'bind f10 client.disconnect', 'Quitte le serveur.', 'client.disconnect'],
  [CONSOLE, 'client.connect 127.0.0.1:28015', "Rejoint un serveur avec son adresse. Rust Companion te donne celle de tes favoris."],
  [CONSOLE, 'find fps', 'Cherche une commande. Remplace fps par ton mot.'],
  [CONSOLE, 'console.clear', 'Vide la console.'], [CONSOLE, 'console.copy', 'Copie tout le texte de la console.'],
  [CONSOLE, 'writecfg', 'Enregistre tes raccourcis dans keys.cfg.'], [CONSOLE, 'version', 'Donne la version du jeu.'], [CONSOLE, 'quit', 'Ferme le jeu.'],
  [ADMIN, 'env.time 12', "Change l'heure pour tout le serveur, de 1 à 24."], [ADMIN, 'admintime 12', "Change l'heure pour toi seul. -1 pour revenir à la normale."],
  [ADMIN, 'noclip', 'Vole à travers les murs.', 'noclip'], [ADMIN, 'god true', "Plus aucun dégât, ni faim ni soif. false pour l'enlever."], [ADMIN, 'debugcamera', 'Caméra libre.', 'debugcamera'],
  [ADMIN, 'teleport2marker', 'Va au dernier marqueur posé sur ta carte.', 'teleport2marker'], [ADMIN, 'teleport2me NomDuJoueur', 'Fait venir un joueur.'],
  [ADMIN, 'ent kill', "Supprime l'objet que tu regardes.", 'ent kill'], [ADMIN, 'ent who', "Dit qui a posé l'objet que tu regardes."],
  [ADMIN, 'heal', 'Te soigne.', 'heal'], [ADMIN, 'weather.load clear', 'Remet le beau temps.'], [ADMIN, 'heli.call', "Fait venir l'hélicoptère de patrouille."], [ADMIN, 'bradley.quickrespawn', 'Fait revenir le Bradley.'],
  [ADMIN, 'players', 'Liste les joueurs connectés avec leur ping.'], [ADMIN, 'kick NomDuJoueur "raison"', 'Expulse un joueur. Il peut revenir.'], [ADMIN, 'ban SteamID64 Nom "raison"', 'Bannit un joueur.'],
  [ADMIN, 'decay.scale 1', 'Vitesse du decay. 0 le coupe, 1 est la valeur normale.'], [ADMIN, 'hackablelockedcrate.requiredhackseconds 900', 'Temps de piratage des caisses verrouillées, en secondes.'], [ADMIN, 'server.writecfg', 'Enregistre les réglages du serveur.'],
];
