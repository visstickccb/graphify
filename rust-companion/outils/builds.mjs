// Fabrique app/data/builds.json. Les plans sont dessinés pour l'appli ; les coûts sont calculés dans l'appli à partir des données du jeu.
// Lancer : node outils/builds.mjs
import { writeFileSync } from 'fs';
import { compter, voisins } from '../app/plan.js';

const S = 0, E = 1, N = 2, O = 3, R = v => Math.round(v * 1000) / 1000 + 0;
function plan() {
  const C = {};
  const carre = (n, x, y) => { C[n] = [[-1.5, -1.5], [1.5, -1.5], [1.5, 1.5], [-1.5, 1.5]].map(([a, b]) => [x * 3 + a, y * 3 + b]); return n; };
  const colle = (n, k, parent, c) => {
    const p = C[parent], a = p[(c + 1) % p.length], b = p[c], nx = a[1] - b[1], ny = b[0] - a[0];
    C[n] = (k === 't' ? [a, b, [(a[0] + b[0]) / 2 + nx * Math.sqrt(.75), (a[1] + b[1]) / 2 + ny * Math.sqrt(.75)]] : [a, b, [b[0] + nx, b[1] + ny], [a[0] + nx, a[1] + ny]]).map(q => q.map(R));
    return n;
  };
  const parmi = (l, n, i) => { const v = voisins(Object.fromEntries(l.map(x => [x, C[x]]))); return v.de(n, i); };
  const ext = l => l.flatMap(n => C[n].map((_, i) => [n, i]).filter(([a, i]) => !parmi(l, a, i)));
  const entre = (x, y) => { const i = C[x].findIndex((_, k) => voisins(C).de(x, k)?.[0] === y); if (i < 0) throw new Error(`${x} et ${y} ne se touchent pas`); return [x, i]; };
  // Anneau de triangles autour d'un groupe de pièces ; les creux de 60° sont comblés.
  const anneau = (p, l) => {
    const tri = ext(l).map(([n, i], k) => colle(`${p}${k}`, 't', n, i)), r = [...tri];
    for (const t of tri) { const x = colle(`${p}x`, 't', t, 2), s = C[x][2]; delete C.x; const autre = tri.find(u => u !== t && Math.hypot(C[u][2][0] - s[0], C[u][2][1] - s[1]) < .05); if (autre) { C[`${t}c`] = C[x]; r.push(`${t}c`); } delete C[x]; }
    return r;
  };
  return { C, carre, colle, ext, entre, anneau };
}
const moins = (l, ...x) => l.filter(([n, i]) => !x.some(y => y[0] === n && y[1] === i));
const builds = [];
const build = (o, P) => { const b = { ...o, cellules: P.C }; b.compte = compter(b); builds.push(b); };

/* 1. Le 2×1 de départ */
{
  const P = plan(), a = P.carre('a', 0, 0), b = P.carre('b', 1, 0), entree = [b, E], dedans = P.entre(a, b);
  build({
    id: 'depart-2x1', nom: 'Le 2×1 de départ', joueurs: [1, 2], tags: ['Solo', 'Économique', 'Compact'], resume: 'Debout en dix minutes le jour du wipe, avec un vrai sas.',
    texte: "La première base à poser quand tu viens d'arriver. Deux fondations, deux portes, et la place d'agrandir en 2×2 sans rien casser.",
    etapes: [
      { t: 'Deux fondations', d: "Pose-les côte à côte, à plat, dos à un rocher si tu peux. Garde de la place autour pour l'agrandissement.", p: [['fondation', 'pierre', 0, [a, b]]] },
      { t: 'Les murs et les deux encadrements', d: "Un encadrement dehors, un autre entre les deux pièces. C'est le sas : on n'ouvre jamais les deux portes en même temps.", p: [['mur', 'pierre', 0, moins(P.ext([a, b]), entree)], ['porte', 'pierre', 0, [entree, dedans]]] },
      { t: "L'armoire et les portes", d: "Pose l'armoire en premier, tout au fond. Mets une serrure sur chaque porte avant de sortir.", p: [['tc', null, 0, [[a, -.95, 1.05, 0]]], ['tole', null, 0, [entree, dedans]]] },
      { t: 'Le toit', d: 'Deux sols en pierre. Sans toit, on entre avec une échelle.', p: [['sol', 'pierre', 1, [a, b]]] },
      { t: 'Le mobilier', d: "Un grand coffre contre le mur, ton sac de couchage, et le four près de l'armoire.", p: [['coffre', null, 0, [[a, -1.0, -.55, 90]]], ['sac', null, 0, [[a, .85, .35, 0]]], ['four', null, 0, [[a, .3, -.9, 0]]]] },
    ],
    forces: ['Très peu de ressources', 'Un sas dès le départ', "S'agrandit en 2×2"], faiblesses: ["Un seul mur sépare l'armoire du dehors", 'Peu de place pour les coffres'],
    ameliorations: ["Passe les deux pièces en métal en commençant par celle de l'armoire", 'Ajoute deux carrés pour obtenir le 2×2 compact', 'Entoure de triangles en pierre dès que tu peux'],
  }, P);
}

/* 2. Hexagone économique */
{
  const P = plan(); P.C.t0 = [[0, 0], [3, 0], [1.5, 2.598]];
  for (let i = 1; i < 6; i++) P.colle(`t${i}`, 't', `t${i - 1}`, i === 1 ? 2 : 1);
  const T = [...Array(6)].map((_, i) => `t${i}`), dehors = P.ext(T), entree = dehors.find(([n]) => n === 't0'), p1 = P.entre('t0', 't1'), p2 = P.entre('t1', 't2'), p5 = P.entre('t0', 't5'), p4 = P.entre('t5', 't4');
  build({
    id: 'hexagone', nom: "L'hexagone", joueurs: [1, 2], tags: ['Solo', 'Économique', 'Compact'], resume: 'Six triangles, trois portes avant l’armoire, presque rien à entretenir.',
    texte: "Les triangles coûtent moitié moins qu'un carré. En les tournant autour d'un point, tu obtiens six petites pièces pour le prix de trois.",
    etapes: [
      { t: 'Six triangles en rond', d: 'Pose le premier, puis colle chaque triangle au précédent. Le sixième ferme le cercle.', p: [['fondation', 'pierre', 0, T]] },
      { t: 'Le tour', d: "Cinq murs et un encadrement de porte. Tourne l'entrée du côté le moins visible.", p: [['mur', 'pierre', 0, moins(dehors, entree)], ['porte', 'pierre', 0, [entree]]] },
      { t: 'Les cloisons', d: "D'un côté, le chemin vers l'armoire. De l'autre, la réserve. Au milieu, deux murs pleins.", p: [['porte', 'pierre', 0, [p1, p2, p5, p4]], ['mur', 'pierre', 0, [P.entre('t2', 't3'), P.entre('t3', 't4')]]] },
      { t: 'Portes et armoire', d: "L'armoire va dans la troisième pièce. Une serrure par porte.", p: [['tole', null, 0, [entree, p1, p2, p5, p4]], ['tc', null, 0, [['t2', 0, 0, 30]]]] },
      { t: 'Le toit', d: 'Six sols triangulaires.', p: [['sol', 'pierre', 1, T]] },
      { t: 'La pièce cachée', d: "La sixième pièce n'a pas de porte : c'est une épaisseur de plus derrière l'armoire. Mets les coffres et le four de l'autre côté.", p: [['coffre', null, 0, [['t4', 0, .1, 0]]], ['four', null, 0, [['t5', 0, 0, 0]]]] },
    ],
    forces: ['La moins chère à construire et à entretenir', "Trois portes jusqu'à l'armoire", 'Aucun coin à l’abri pour celui qui raide'], faiblesses: ['Pièces étroites : un gros meuble chacune', 'Les établis 2 et 3 passent mal'],
    ameliorations: ["Passe la pièce de l'armoire et ses voisines en métal", 'Ajoute un anneau de six triangles autour', 'Monte un étage pour les fours'],
  }, P);
}

/* 3. 2×2 compact */
const deuxDeux = P => ['a', 'b', 'c', 'd'].map((n, i) => P.carre(n, [0, 1, 1, 0][i], [0, 0, 1, 1][i]));
{
  const P = plan(), Q = deuxDeux(P), [a, b, c, d] = Q, entree = [a, S], ab = P.entre(a, b), bc = P.entre(b, c), cd = P.entre(c, d), da = P.entre(d, a), X = moins(P.ext(Q), entree), murD = X.filter(([n]) => n === d);
  build({
    id: 'compact-2x2', nom: 'Le 2×2 compact', joueurs: [1, 2], tags: ['Solo', 'Duo', 'Compact'], resume: 'Quatre pièces en escargot, un étage, et l’armoire tout au bout.',
    texte: "Le classique qui marche. On traverse trois pièces avant d'arriver à l'armoire, et l'étage laisse de la place pour les fours et l'établi.",
    etapes: [
      { t: 'Quatre fondations', d: 'Un carré de deux sur deux. Vérifie que tu peux encore coller des triangles tout autour.', p: [['fondation', 'pierre', 0, Q]] },
      { t: 'Les murs du bas', d: "La pièce de l'armoire part directement en métal. Le reste peut attendre en pierre.", p: [['mur', 'pierre', 0, X.filter(([n]) => n !== d)], ['mur', 'metal', 0, [...murD, da]], ['porte', 'pierre', 0, [entree, bc]], ['cadre', 'pierre', 0, [ab]], ['porte', 'metal', 0, [cd]]] },
      { t: 'Armoire et portes', d: "Porte en tôle dehors, porte de garage pour la première cloison, tôle ensuite. L'armoire au fond.", p: [['tc', null, 0, [[d, -.9, 1.05, 0]]], ['tole', null, 0, [entree, bc, cd]], ['garage', null, 0, [ab]]] },
      { t: "Le plancher de l'étage", d: "Métal au-dessus de l'armoire. Laisse une trappe au-dessus de la deuxième pièce.", p: [['sol', 'pierre', 1, [a, c]], ['sol', 'metal', 1, [d]], ['trappe', 'pierre', 1, [b]], ['echelle', null, 1, [b]]] },
      { t: "L'étage", d: 'Des murs pleins, et deux fenêtres à barreaux pour voir venir.', p: [['mur', 'pierre', 1, P.ext(Q).filter(([n, i]) => !((n === a && i === S) || (n === c && i === N)))], ['fenetre', 'pierre', 1, [[a, S], [c, N]]], ['barreaux', null, 1, [[a, S], [c, N]]]] },
      { t: 'Le toit et le mobilier', d: "Coffres en bas, fours, établi et sacs de couchage à l'étage.", p: [['sol', 'pierre', 2, Q], ['coffre', null, 0, [[d, .45, -.95, 0], [c, .95, .2, 90], [c, -.3, .98, 0]]], ['four', null, 1, [[d, -.8, .7, 0], [d, .5, .7, 0]]], ['etabli1', null, 1, [[a, -.9, .1, 90]]], ['sac', null, 1, [[c, .9, -.2, 0]]]] },
    ],
    forces: ['Bon rapport place, prix et sécurité', "Quatre portes jusqu'à l'armoire", 'Facile à agrandir'], faiblesses: ["L'armoire touche le mur extérieur", 'Un trou dans le toit donne sur l’étage'],
    ameliorations: ['Ajoute la ruche en triangles : elle double le coût du raid', "Passe l'étage en métal", 'Pose une tourelle à la fenêtre du haut'],
  }, P);
}

/* 4. 2×2 en ruche */
{
  const P = plan(), Q = deuxDeux(P), [a, b, c, d] = Q, T = P.anneau('r', Q), tout = [...Q, ...T], versDehors = P.ext(Q), sas = T.find(t => { try { return P.entre(t, a)[0] === t && P.C[t][2][1] < -2; } catch { return false; } }), dedans = P.entre(sas, a), entree = P.ext(tout).find(([n]) => n === sas), ab = P.entre(a, b), bc = P.entre(b, c), cd = P.entre(c, d), da = P.entre(d, a);
  const memeCote = ([n, i], [m, j]) => { const f = (x, k) => P.C[x][k].map((v, q) => (v + P.C[x][(k + 1) % P.C[x].length][q]) / 2); const u = f(n, i), v = f(m, j); return Math.hypot(u[0] - v[0], u[1] - v[1]) < .05; };
  const coeur = versDehors.filter(x => !memeCote(x, dedans)), voisinSas = P.C[sas].map((_, i) => [sas, i]).filter(x => !memeCote(x, entree) && !memeCote(x, dedans));
  build({
    id: 'ruche-2x2', nom: 'Le 2×2 en ruche', joueurs: [2, 3], tags: ['Duo', 'Trio', 'Anti-offline'], resume: 'Le 2×2 enfermé dans douze triangles : deux murs à casser partout.',
    texte: "Le même cœur que le 2×2, entouré de petites pièces vides. Où qu'on tape, on casse un mur pour rien avant d'atteindre le vrai.",
    etapes: [
      { t: 'Le cœur', d: 'Quatre carrés au centre.', p: [['fondation', 'pierre', 0, Q]] },
      { t: 'La ruche', d: 'Trois triangles par côté : deux collés au cœur, un retourné entre les deux.', p: [['fondation', 'pierre', 0, T]] },
      { t: 'Les murs du cœur', d: "Tout le cœur en métal, avec un encadrement vers le triangle d'entrée.", p: [['mur', 'metal', 0, [...coeur, da]], ['porte', 'metal', 0, [dedans, bc, cd]], ['cadre', 'metal', 0, [ab]]] },
      { t: 'Le mur extérieur', d: "En pierre. Isole le triangle d'entrée des autres pour qu'une porte cassée n'ouvre pas toute la ruche.", p: [['mur', 'pierre', 0, [...moins(P.ext(tout), entree), ...voisinSas]], ['porte', 'pierre', 0, [entree]]] },
      { t: 'Armoire et portes', d: 'Cinq portes de dehors à l’armoire.', p: [['tc', null, 0, [[d, -.9, 1.05, 0]]], ['tole', null, 0, [entree, dedans, bc, cd]], ['garage', null, 0, [ab]]] },
      { t: 'Le plafond', d: "Couvre aussi les triangles, sinon on descend dedans avec une échelle. Métal sur le cœur.", p: [['sol', 'metal', 1, [a, c, d]], ['trappe', 'metal', 1, [b]], ['echelle', null, 1, [b]], ['sol', 'pierre', 1, T]] },
      { t: "L'étage et le toit", d: 'Fours, établis et sacs en haut. Les triangles servent de balcon pour surveiller.', p: [['mur', 'metal', 1, versDehors.filter(([n, i]) => !((n === a && i === S) || (n === c && i === N)))], ['fenetre', 'metal', 1, [[a, S], [c, N]]], ['barreaux', null, 1, [[a, S], [c, N]]], ['sol', 'metal', 2, Q], ['coffre', null, 0, [[d, .45, -.95, 0], [c, .95, .2, 90], [c, -.3, .98, 0]]], ['four', null, 1, [[d, -.8, .7, 0], [d, .5, .7, 0], [c, .8, .7, 0]]], ['etabli2', null, 1, [[a, -.85, .1, 90]]], ['sac', null, 1, [[c, -.5, -.2, 0], [d, -.9, -.4, 0]]]] },
    ],
    forces: ['Deux épaisseurs partout au rez-de-chaussée', "L'entrée est isolée du reste de la ruche", 'Se construit en deux fois'], faiblesses: ["L'étage n'a qu'une épaisseur", 'Demande un terrain plat et large'],
    ameliorations: ['Monte la ruche sur l’étage aussi', 'Passe les murs extérieurs en métal', "Remplace les portes du cœur par des portes blindées"],
  }, P);
}

/* 5. Coffre-fort scellé */
{
  const P = plan(), a = P.carre('a', 0, 0), b = P.carre('b', 1, 0), T = P.anneau('r', [a, b]), tout = [a, b, ...T], ab = P.entre(a, b), versEst = T.find(t => { try { P.entre(t, b); return P.C[t][2][0] > 5; } catch { return false; } }), dedans = P.entre(b, versEst), entree = P.ext(tout).find(([n]) => n === versEst), coeur = P.ext([a, b]);
  build({
    id: 'coffre-fort', nom: 'Le coffre-fort', joueurs: [1, 3], tags: ['Solo', 'Duo', 'Trio', 'Bunker', 'Anti-offline'], resume: 'Avant de te déconnecter, tu mures l’armoire. Plus aucune porte n’y mène.',
    texte: "Une base se fait raider par les portes, parce qu'elles sont moins solides que les murs. Ici, la dernière porte n'existe pas : tu poses un mur chaque soir, et tu le casses de l'intérieur en revenant.",
    etapes: [
      { t: 'Le cœur et son anneau', d: "Deux carrés au centre, des triangles autour. Le carré de gauche sera le coffre-fort, celui de droite l'antichambre.", p: [['fondation', 'pierre', 0, [a, b, ...T]]] },
      { t: 'Le cœur en métal', d: "Laisse grand ouvert entre les deux carrés : ni encadrement, ni cadre. C'est là que viendra le mur du soir.", p: [['mur', 'metal', 0, moins(coeur, dedans)], ['porte', 'metal', 0, [dedans]]] },
      { t: 'Le tour en pierre', d: 'Des murs pleins, une seule entrée.', p: [['mur', 'pierre', 0, moins(P.ext(tout), entree)], ['porte', 'pierre', 0, [entree]]] },
      { t: 'Armoire, coffres, portes', d: "Tout ce qui a de la valeur va dans le coffre-fort, avec un sac de couchage pour réapparaître dedans.", p: [['tc', null, 0, [[a, -.95, 1.05, 0]]], ['coffre', null, 0, [[a, -1.0, -.4, 90], [a, .2, -1.0, 0]]], ['sac', null, 0, [[a, .75, .55, 90]]], ['tole', null, 0, [entree, dedans]], ['four', null, 0, [[b, .7, .8, 0], [b, -.4, .8, 0]]]] },
      { t: 'Le plafond', d: "Métal sur les deux carrés, pierre sur l'anneau.", p: [['sol', 'metal', 1, [a, b]], ['sol', 'pierre', 1, T]] },
      { t: 'Le mur du soir', d: "Depuis le coffre-fort, pose un mur en pierre entre les deux carrés, face faible tournée vers toi, puis déconnecte-toi. À ton retour, casse-le de ton côté à la pioche ou au marteau-piqueur.", p: [['mur', 'pierre', 0, [ab]]] },
    ],
    forces: ['Fermée, aucune porte ne mène à l’armoire', 'Aucune astuce de placement : ça marche partout', 'Petite surface à entretenir'], faiblesses: ['Un mur à refaire à chaque déconnexion', "Ne protège que lorsqu'elle est fermée", 'Il faut dormir dedans'],
    ameliorations: ['Passe le mur du soir en métal pour les longues absences', "Ajoute une deuxième armoire dans l'anneau", 'Blinde le coffre-fort'],
  }, P);
}

/* 6. Trio : 3×3 à cœur central */
const grille3 = P => { const G = {}; for (let y = 0; y < 3; y++) for (let x = 0; x < 3; x++) G[`${x}${y}`] = P.carre(`g${x}${y}`, x, y); return G; };
const chemin3 = (P, G) => ({ entree: [G['10'], S], portes: [P.entre(G['10'], G['00']), P.entre(G['01'], G['02']), P.entre(G['12'], G['11'])], garages: [P.entre(G['00'], G['01']), P.entre(G['02'], G['12']), P.entre(G['10'], G['20']), P.entre(G['21'], G['22'])], pleins: [P.entre(G['11'], G['10']), P.entre(G['11'], G['01']), P.entre(G['11'], G['21']), P.entre(G['22'], G['12'])], libre: [P.entre(G['20'], G['21'])] });
{
  const P = plan(), G = grille3(P), Q = Object.values(G), k = chemin3(P, G), c = G['11'], X = P.ext(Q);
  build({
    id: 'coeur-3x3', nom: 'Le 3×3 à cœur central', joueurs: [3, 4], tags: ['Trio', '4 à 8 joueurs', 'Anti-offline'], resume: "L'armoire au centre, huit pièces autour, un étage pour vivre.",
    texte: "Ici, pas de triangles : les pièces elles-mêmes protègent l'armoire. On tourne autour du centre avant d'y entrer, et chaque pièce a un rôle.",
    etapes: [
      { t: 'Neuf fondations', d: 'Un grand carré de trois sur trois.', p: [['fondation', 'pierre', 0, Q]] },
      { t: 'Le cœur', d: 'La pièce centrale en métal, une seule ouverture au nord.', p: [['mur', 'metal', 0, k.pleins.slice(0, 3)], ['porte', 'metal', 0, [k.portes[2]]], ['tc', null, 0, [[c, -.9, -1.0, 0]]], ['coffre', null, 0, [[c, .95, -.3, 90]]]] },
      { t: 'Le tour', d: "L'entrée au milieu du côté sud.", p: [['mur', 'pierre', 0, moins(X, k.entree)], ['porte', 'pierre', 0, [k.entree]]] },
      { t: 'Le parcours', d: "À gauche, le long chemin vers l'armoire. À droite, l'atelier et la réserve. Une cloison pleine entre les deux.", p: [['porte', 'pierre', 0, k.portes.slice(0, 2)], ['cadre', 'pierre', 0, k.garages], ['mur', 'pierre', 0, [k.pleins[3]]]] },
      { t: 'Les portes', d: "Six portes de dehors à l'armoire.", p: [['tole', null, 0, [k.entree, ...k.portes]], ['garage', null, 0, k.garages]] },
      { t: "Le plancher de l'étage", d: "Métal au-dessus de l'armoire, trappe au-dessus de la réserve.", p: [['sol', 'pierre', 1, Q.filter(n => n !== c && n !== G['22'])], ['sol', 'metal', 1, [c]], ['trappe', 'pierre', 1, [G['22']]], ['echelle', null, 1, [G['22']]]] },
      { t: "L'étage", d: "Fours, établis et lits. Une fenêtre à barreaux au milieu de chaque côté pour défendre.", p: [['mur', 'pierre', 1, X.filter(([n]) => !['g10', 'g01', 'g21', 'g12'].includes(n))], ['fenetre', 'pierre', 1, X.filter(([n]) => ['g10', 'g01', 'g21', 'g12'].includes(n))], ['barreaux', null, 1, X.filter(([n]) => ['g10', 'g01', 'g21', 'g12'].includes(n))], ['mur', 'pierre', 1, [P.entre(c, G['01']), P.entre(c, G['21'])]]] },
      { t: 'Le toit et le mobilier', d: 'Répartis les coffres dans plusieurs pièces : on ne perd pas tout d’un coup.', p: [['sol', 'pierre', 2, Q], ['coffre', null, 0, [[G['20'], .95, -.2, 90], [G['20'], 0, -1.0, 0], [G['02'], -1.0, .3, 90], [G['02'], .1, 1.0, 0]]], ['etabli1', null, 0, [[G['21'], .9, 0, 90]]], ['four', null, 1, [[G['00'], -.8, -.8, 0], [G['00'], .4, -.8, 0], [G['00'], -.8, .4, 0]]], ['etabli2', null, 1, [[G['20'], .85, -.2, 90]]], ['lit', null, 1, [[G['02'], -.9, .3, 0], [G['02'], .3, .3, 0], [G['12'], 0, .3, 90]]]] },
    ],
    forces: ["Deux murs entre dehors et l'armoire", 'Vraie place de vie pour une équipe', 'Réserve séparée du chemin principal'], faiblesses: ["Beaucoup de portes à verrouiller", 'Les pièces du tour restent exposées'],
    ameliorations: ['Passe tout le rez-de-chaussée en métal', 'Entoure de triangles et de remparts : tu obtiens la forteresse', "Mets des portes blindées sur les deux dernières"],
  }, P);
}

/* 7. Forteresse d'équipe */
{
  const P = plan(), G = grille3(P), Q = Object.values(G), k = chemin3(P, G), c = G['11'], X = P.ext(Q), T = P.anneau('r', Q), tout = [...Q, ...T], sas = T.find(t => { try { P.entre(t, G['10']); return P.C[t][2][1] < -3; } catch { return false; } }), dedans = P.entre(G['10'], sas), entree = P.ext(tout).find(([n]) => n === sas) || null;
  const milieu = ([n, i]) => P.C[n][i].map((v, q) => (v + P.C[n][(i + 1) % P.C[n].length][q]) / 2), pareil = (x, y) => Math.hypot(...milieu(x).map((v, q) => v - milieu(y)[q])) < .05;
  // Le triangle collé au milieu n'a pas de côté dehors : on entre par le triangle retourné voisin.
  const vers = P.C[sas].map((_, i) => [sas, i]).filter(x => !pareil(x, dedans)), porteSas = entree || vers[0], voisin = entree ? null : voisins(P.C).de(...vers[0])[0], dehors = entree || P.ext(tout).find(([n]) => n === voisin);
  const isoles = [...vers.filter(x => !pareil(x, porteSas)), ...(voisin ? P.C[voisin].map((_, i) => [voisin, i]).filter(x => !pareil(x, vers[0]) && !pareil(x, dehors)) : [])];
  const n = 16, r = 3 / Math.sin(Math.PI / n); P.C.enceinte = [...Array(n)].map((_, i) => { const a = -Math.PI / 2 - Math.PI / n + i * 2 * Math.PI / n; return [R(3 + r * Math.cos(a)), R(3 + r * Math.sin(a))]; });
  const mil = X.filter(([m]) => ['g10', 'g01', 'g21', 'g12'].includes(m));
  build({
    id: 'forteresse', nom: 'La forteresse', joueurs: [5, 8], tags: ['4 à 8 joueurs', 'Défense', 'Anti-offline'], resume: 'Cœur 3×3, ruche complète, étage de tir et remparts.',
    texte: "Pour une équipe qui reste jusqu'au bout du wipe. Le cœur du 3×3, un anneau de vingt triangles, un étage de tir et un mur d'enceinte pour garder les attaquants à distance.",
    etapes: [
      { t: 'Le socle', d: 'Neuf carrés, puis vingt triangles autour. Prends un terrain plat.', p: [['fondation', 'pierre', 0, tout]] },
      { t: 'Le cœur en métal', d: 'Tout le 3×3 monte en métal, armoire au centre.', p: [['mur', 'metal', 0, [...X.filter(x => !pareil(x, dedans)), ...k.pleins]], ['porte', 'metal', 0, [dedans, ...k.portes]], ['cadre', 'metal', 0, k.garages], ['tc', null, 0, [[c, -.9, -1.0, 0]]]] },
      { t: 'La ruche', d: "Mur extérieur en pierre. Le sas d'entrée est fermé des deux côtés.", p: [['mur', 'pierre', 0, [...moins(P.ext(tout), dehors), ...isoles]], ['porte', 'pierre', 0, entree ? [entree] : [dehors, vers[0]]]] },
      { t: 'Les portes', d: "Porte blindée pour l'armoire, tôle et garage ailleurs.", p: [['tole', null, 0, [...(entree ? [entree] : [dehors, vers[0]]), dedans, ...k.portes.slice(0, 2)]], ['blindee', null, 0, [k.portes[2]]], ['garage', null, 0, k.garages]] },
      { t: "Le plancher de l'étage", d: "Métal sur le cœur, pierre sur la ruche : elle devient un chemin de ronde.", p: [['sol', 'metal', 1, Q.filter(m => m !== G['22'])], ['trappe', 'metal', 1, [G['22']]], ['echelle', null, 1, [G['22']]], ['sol', 'pierre', 1, T]] },
      { t: "L'étage", d: 'Fours, établis, lits. Une fenêtre au milieu de chaque face.', p: [['mur', 'metal', 1, X.filter(([m]) => !['g10', 'g01', 'g21', 'g12'].includes(m))], ['fenetre', 'metal', 1, mil], ['barreaux', null, 1, mil], ['sol', 'metal', 2, Q.filter(m => m !== G['00'])], ['trappe', 'metal', 2, [G['00']]], ['echelle', null, 2, [G['00']]]] },
      { t: 'Le toit de tir', d: 'Un parapet de demi-murs, et une tourelle à chaque angle.', p: [['demi', 'metal', 2, X], ['tourelle', null, 2, [[G['20'], .6, -.6, 0], [G['02'], -.6, .6, 0], [G['22'], .6, .6, 0], [G['00'], -.9, -.9, 0]]]] },
      { t: 'Les remparts', d: "Seize pans de mur haut en pierre, dont un portail. Laisse assez d'espace pour circuler autour.", p: [['rempart', null, 0, [...Array(n - 1)].map((_, i) => ['enceinte', i + 1])], ['portail', null, 0, [['enceinte', 0]]]] },
      { t: 'Le mobilier', d: 'Coffres triés par pièce, établi 3 au chaud, fours à l’étage.', p: [['coffre', null, 0, [[c, .95, -.3, 90], [G['20'], .95, -.2, 90], [G['20'], 0, -1.0, 0], [G['02'], -1.0, .3, 90], [G['02'], .1, 1.0, 0], [G['01'], -1.0, 0, 90]]], ['etabli3', null, 0, [[G['21'], .8, 0, 90]]], ['four', null, 1, [[G['20'], .8, -.8, 0], [G['20'], -.4, -.8, 0], [G['20'], .8, .4, 0], [G['10'], 0, -.5, 0]]], ['etabli1', null, 1, [[G['01'], -.5, .5, 90]]], ['etabli2', null, 1, [[G['11'], 0, 0, 0]]], ['lit', null, 1, [[G['02'], -.9, .3, 0], [G['02'], .3, .3, 0], [G['12'], 0, .3, 90], [G['21'], .5, 0, 0]]]] },
    ],
    forces: ['Deux épaisseurs partout, trois au centre', 'Étage de tir protégé', "L'enceinte éloigne les roquettes"], faiblesses: ['La trappe du toit est le passage le moins cher à casser', 'Très chère à monter et à entretenir', 'Visible de loin'],
    ameliorations: ["Passe en blindé le sol au-dessus de l'armoire", 'Ajoute une deuxième armoire cachée', 'Monte la ruche sur deux étages'],
  }, P);
}

/* 8. Base de raid */
{
  const P = plan(), a = P.carre('a', 0, 0), b = P.carre('b', 1, 0), Q = [a, b], face = [b, E], ab = P.entre(a, b), X = P.ext(Q);
  build({
    id: 'base-raid', nom: 'La base avancée', joueurs: [2, 8], tags: ['Raid', 'Économique', 'Duo', 'Trio', '4 à 8 joueurs'], resume: "Posée face à la cible en quelques minutes : réapparition, coffres et fenêtre de tir.",
    texte: "Une petite base jetable, à portée de tir de celle que tu attaques. Tu y réapparais, tu y vides ton sac, et la fenêtre du haut couvre ceux qui posent les explosifs.",
    etapes: [
      { t: 'Deux fondations face à la cible', d: "Tourne le côté court vers l'ennemi. Pose l'armoire tout de suite pour bloquer le terrain.", p: [['fondation', 'pierre', 0, Q], ['tc', null, 0, [[a, -.95, 1.05, 0]]]] },
      { t: 'Murs et portes', d: "Une porte de garage sur le côté, à l'abri des tirs de face, pour sortir vite à plusieurs. Une deuxième porte protège l'armoire.", p: [['mur', 'pierre', 0, moins(X, [b, S])], ['cadre', 'pierre', 0, [[b, S]]], ['garage', null, 0, [[b, S]]], ['porte', 'pierre', 0, [ab]], ['tole', null, 0, [ab]]] },
      { t: 'Le plancher', d: "Trappe au-dessus de la pièce avant.", p: [['sol', 'pierre', 1, [a]], ['trappe', 'pierre', 1, [b]], ['echelle', null, 1, [b]]] },
      { t: 'Le poste de tir', d: "Une fenêtre face à la cible, des murs pleins partout ailleurs.", p: [['fenetre', 'pierre', 1, [face]], ['mur', 'pierre', 1, moins(X, face)], ['sol', 'pierre', 2, Q]] },
      { t: 'De quoi tenir', d: 'Un sac de couchage par joueur, des coffres vides pour le butin.', p: [['sac', null, 0, [[a, .9, .3, 0]]], ['sac', null, 1, [[a, -.9, 0, 0], [a, 0, 0, 0]]], ['coffre', null, 0, [[a, -.3, -1.0, 0]]], ['coffre', null, 1, [[a, 0, 1.05, 0]]]] },
    ],
    forces: ['Rapide à poser', "Bloque la reconstruction ennemie si elle est assez proche", 'Réapparition au plus près'], faiblesses: ['Pas faite pour durer', "Une roquette par la fenêtre fait mal"],
    ameliorations: ['Ajoute des volets ou une vitre blindée à la fenêtre', "Monte d'un étage pour dominer la cible", 'Passe le mur avant en métal'],
  }, P);
}

/* 9. Tour de défense */
{
  const P = plan(), a = P.carre('a', 0, 0), T = [S, E, N, O].map((c, i) => P.colle(`t${i}`, 't', a, c)), X = [S, E, N, O].map(i => [a, i]), ext = P.ext([a, ...T]), entree = ext.find(([n]) => n === 't0'), dedans = P.entre(a, 't0');
  build({
    id: 'tour', nom: 'La tour de défense', joueurs: [1, 4], tags: ['Défense', 'Solo', 'Duo', 'Trio'], resume: 'Quatre étages sur un seul carré, pour voir et tirer plus loin que les autres.',
    texte: "À poser à côté de ta base ou au-dessus d'une route de farm. L'armoire est au premier, hors de portée d'une charge posée au sol.",
    etapes: [
      { t: 'Le pied', d: "Un carré, quatre triangles autour pour l'épaissir.", p: [['fondation', 'pierre', 0, [a, ...T]]] },
      { t: 'Le bas', d: 'Une entrée par un triangle, puis une deuxième porte vers le carré.', p: [['mur', 'pierre', 0, [...moins(ext, entree), ...X.filter(([, i]) => i !== S)]], ['porte', 'pierre', 0, [entree, dedans]], ['tole', null, 0, [entree, dedans]], ['sol', 'pierre', 1, T]] },
      { t: 'Premier étage : l’armoire', d: 'Métal, sans aucune ouverture.', p: [['trappe', 'metal', 1, [a]], ['echelle', null, 1, [a]], ['mur', 'metal', 1, X], ['tc', null, 1, [[a, -.95, 1.05, 0]]]] },
      { t: 'Deuxième étage : la réserve', d: 'Munitions, soins et sacs de couchage.', p: [['trappe', 'metal', 2, [a]], ['echelle', null, 2, [a]], ['mur', 'pierre', 2, X], ['coffre', null, 2, [[a, -1.0, 0, 90]]], ['sac', null, 2, [[a, .9, .3, 0]]]] },
      { t: 'Troisième étage : le poste de tir', d: 'Une fenêtre à barreaux sur chaque face.', p: [['trappe', 'pierre', 3, [a]], ['echelle', null, 3, [a]], ['fenetre', 'pierre', 3, X], ['barreaux', null, 3, X]] },
      { t: 'Le sommet', d: 'Un toit pour ne pas être pris d’en haut. Avec du courant, une tourelle couvre les abords.', p: [['sol', 'pierre', 4, [a]], ['tourelle', null, 4, [[a, 0, 0, 0]]]] },
    ],
    forces: ['Vue dégagée dans les quatre directions', "Armoire à l'étage", 'Faible emprise au sol'], faiblesses: ['On peut faire tomber la tour en cassant le bas', 'Très visible', 'Peu de rangement'],
    ameliorations: ['Passe le pied en métal en priorité', 'Relie-la à ta base avec un passage', 'Ajoute un deuxième anneau au sol'],
  }, P);
}

writeFileSync(new URL('../app/data/builds.json', import.meta.url), JSON.stringify({ builds }));
console.log(builds.map(b => `${b.nom} : ${Object.keys(b.cellules).length} cellules, ${Object.values(b.compte).reduce((a, c) => a + c, 0)} pièces`).join('\n'));
