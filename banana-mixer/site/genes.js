// ---------- Gènes : /visxeur/genes, /visxeur/genetics en anglais (public, sans compte ni cookie) ----------
// Quels plants de Rust mettre ensemble pour obtenir la plante voulue. La règle du jeu, colonne par colonne : chaque voisin vote pour son gène,
// 0,6 pour un vert (G, Y, H), 1 pour un rouge (W, X). Le plus lourd remplace celui du milieu s'il pèse strictement plus que lui. Égalité entre voisins : au hasard.

// Le texte de cette fonction est recopié dans la page.
function vxGenes() {
  const LETTRES = "GYHWX", POIDS = [6, 6, 6, 10, 10], AUTOUR = 8, TOUS = 15625, RANG = [3125, 625, 125, 25, 5, 1], MAX = 40;  // poids en dixièmes ; TOUS : 5 puissance 6
  const code = g => g.reduce((s, x, i) => s + x * RANG[i], 0), mot = c => RANG.map(r => LETTRES[Math.floor(c / r) % 5]).join(""), genes = c => RANG.map(r => Math.floor(c / r) % 5);
  // « GYXHWG yygxxh », « G Y X H W G » : les plants écrits dans un texte, sans doublon
  function lire(texte) {
    const bouts = String(texte || "").toUpperCase().split(/[^A-Z]+/).filter(Boolean), mots = bouts.every(b => b.length === 1) ? bouts.join("").match(/.{6}/g) || [] : bouts;
    return [...new Set(mots.filter(m => /^[GYHWX]{6}$/.test(m)))].slice(0, MAX);
  }
  const compter = g => { const n = [0, 0, 0, 0, 0]; for (const x of g) n[x]++; return n; };
  // Sur 6 : combien de gènes comptent pour le but, peu importe leur place
  const note = (c, but) => { const n = compter(genes(c)); return but.reduce((s, b, i) => s + Math.min(b, n[i]), 0); };
  // Ce que donne un croisement : pour chaque colonne, les gènes possibles
  function croiser(milieu, autour) {
    return milieu.map((m, i) => {
      const p = [0, 0, 0, 0, 0]; for (const a of autour) p[a[i]] += POIDS[a[i]];
      const haut = Math.max(...p); return haut > POIDS[m] ? p.flatMap((x, k) => x === haut ? [k] : []) : [m];
    });
  }
  // Toutes les façons d'entourer chaque plant du bassin avec les autres (un plant peut servir plusieurs fois : une bouture ne coûte rien).
  // cout[c] : tours de jardinière qu'il faut en moyenne pour avoir le plant c ; recette[c] : comment
  function* essayer(bassin, cout, recette) {
    const n = bassin.length, G = bassin.map(b => genes(b)), P = bassin.map(b => cout[b]), w = new Uint8Array(30), choix = [], pris = [], multi = [];
    let places = 2; for (let c = n * (n + 1) / 2; places < AUTOUR && c * (n + places) / (places + 1) < 3e5; places++) c *= (n + places) / (places + 1);
    const fixe = new Int32Array(6), haut = new Uint8Array(6);
    function noter(avant) {
      let egal = 0;
      for (let i = 0; i < 6; i++) {
        let h = 0, k = 0, m = 0;
        for (let g = 0; g < 5; g++) { const p = w[i * 5 + g]; if (p > h) { h = p; k = g; m = 1; } else if (p === h && p) m++; }
        haut[i] = h; fixe[i] = m > 1 ? -1 : k * RANG[i]; if (m > 1) egal++;
      }
      for (let c = 0; c < n; c++) {
        const g = G[c]; let s = 0, libre = 0;
        for (let i = 0; i < 6; i++) if (haut[i] <= POIDS[g[i]]) s += g[i] * RANG[i]; else if (fixe[i] < 0) { multi[libre++] = i; } else s += fixe[i];
        if (libre > 3) continue;
        const t = Math.max(avant, P[c]) + 0.01 * choix.length;
        if (!libre) { if (t + 1 < cout[s]) { cout[s] = t + 1; recette[s] = { milieu: bassin[c], autour: choix.map(x => bassin[x]) }; } continue; }
        let combien = 1; for (let k = 0; k < libre; k++) { pris[k] = []; for (let x = 0; x < 5; x++) if (w[multi[k] * 5 + x] === haut[multi[k]]) pris[k].push(x * RANG[multi[k]]); combien *= pris[k].length; }
        if (combien > 8) continue;
        for (let z = 0; z < combien; z++) {
          let r = s, q = z; for (let k = 0; k < libre; k++) { r += pris[k][q % pris[k].length]; q = Math.floor(q / pris[k].length); }
          if (t + combien < cout[r]) { cout[r] = t + combien; recette[r] = { milieu: bassin[c], autour: choix.map(x => bassin[x]) }; }
        }
      }
    }
    function plus(d, avant) {
      for (let x = d; x < n; x++) {
        const g = G[x], a = Math.max(avant, P[x]); for (let i = 0; i < 6; i++) w[i * 5 + g[i]] += POIDS[g[i]];
        choix.push(x); noter(a); if (choix.length < places) plus(x, a); choix.pop();
        for (let i = 0; i < 6; i++) w[i * 5 + g[i]] -= POIDS[g[i]];
      }
    }
    const poser = (x, signe) => { for (let i = 0; i < 6; i++) w[i * 5 + G[x][i]] += signe * POIDS[G[x][i]]; if (signe > 0) choix.push(x); else choix.pop(); };
    for (let a = 0; a < n; a++) {
      poser(a, 1); noter(P[a]);
      for (let b = a; b < n; b++) { poser(b, 1); noter(Math.max(P[a], P[b])); if (places > 2) plus(b, Math.max(P[a], P[b])); poser(b, -1); yield; }
      poser(a, -1);
    }
  }
  // Les chemins vers le but : le meilleur en 3 tours au plus, puis, s'il en faut plusieurs, le meilleur avec une seule jardinière.
  // Un chemin : { resultat, note, etapes: [{ tour, milieu, autour, resultat, chance }] }. À parcourir par petits bouts : la page reste fluide
  function* chercher(mots, but) {
    const depart = mots.map(m => code([...m].map(l => LETTRES.indexOf(l)))), cout = new Float64Array(TOUS).fill(Infinity), recette = [], N = new Uint8Array(TOUS), V = new Int8Array(TOUS);
    for (let c = 0; c < TOUS; c++) { const n = compter(genes(c)); N[c] = note(c, but); V[c] = 2 * N[c] - n[3] - n[4]; }  // à but égal, le moins de rouges
    for (const d of depart) cout[d] = 0;
    let bassin = depart, mieux = -1, simple = null;
    const meilleur = (a, b) => V[b] - V[a] || cout[a] - cout[b];
    for (let tour = 1; tour <= 3 && depart.length; tour++) {
      yield* essayer(bassin, cout, recette);
      const vus = []; for (let c = 0; c < TOUS; c++) if (cout[c] < Infinity) vus.push(c);
      vus.sort(meilleur); mieux = vus[0]; if (tour === 1) simple = batir(mieux);
      if (N[mieux] === 6 && cout[mieux] < tour + 1.2) break;  // un tour de plus ne peut pas faire mieux
      bassin = depart.concat(vus.filter(c => cout[c] && !depart.includes(c)).slice(0, 14));
    }
    if (mieux < 0) return [];
    const tout = batir(mieux);
    return tout.etapes.length > 1 && simple.etapes.length === 1 ? [tout, simple] : [tout];
    function batir(but) {
      const etapes = [], fait = {};
      const tourDe = c => {
        if (!recette[c] || !cout[c]) return 0;
        if (fait[c]) return fait[c];
        const r = recette[c], tour = 1 + Math.max(tourDe(r.milieu), ...r.autour.map(tourDe));
        etapes.push({ tour, milieu: mot(r.milieu), autour: r.autour.map(mot), resultat: mot(c), chance: croiser(genes(r.milieu), r.autour.map(genes)).reduce((p, k) => p * k.length, 1) });
        return fait[c] = tour;
      };
      tourDe(but);
      return { resultat: mot(but), note: N[but], etapes: etapes.sort((a, b) => a.tour - b.tour) };
    }
  }
  const viser = m => /^[GYH]{6}$/.test(m) ? compter([...m].map(l => LETTRES.indexOf(l))) : null;
  return { LETTRES, lire, croiser, chercher, viser, compter };
}

const VX_G = vxGenes();

// Chaque texte en français puis en anglais
const VX_GENES = {
  titre: ["Calculateur de gènes Rust : quel croisement pour un clone GGYYYY · Visxeur", "Rust genetics calculator: crossbreed your way to a GGYYYY clone · Visxeur"],
  apercu: ["Le clone parfait, sans te prendre la tête", "The perfect clone, without the headache"], apercu2: ["Mes plants : %s", "My plants: %s"],
  resume: ["Tape les gènes de tes plants : tu vois lesquels mettre ensemble, à quelle place, et ce que ça donne. Gratuit, sans compte.", "Type your plants' genes: see which ones to put together, where, and what you get. Free, no account."],
  langue: ["English", "Français"], raid: ["Raid", "Raid"], telecharger: ["Télécharger", "Download"],
  h1: ["Le clone parfait, sans te prendre la tête.", "The perfect clone, without the headache."], intro: ["Tape les gènes de tes plants Rust. On te dit lesquels mettre ensemble, et où.", "Type your Rust plants' genes. We tell you which ones to put together, and where."],
  tes: ["Tes plants", "Your plants"], exemple: ["Voici un exemple. Tape les tiens, il s'efface.", "This is an example. Type yours and it goes away."], clavier: ["Tu peux aussi taper au clavier, ou coller une liste.", "You can also use your keyboard, or paste a list."],
  gene: ["Gène %s", "Gene %s"], effacer: ["Effacer le dernier gène", "Delete the last gene"], enlever: ["Enlever le plant %s", "Remove plant %s"], vider: ["Tout effacer", "Clear all"], deja: ["Tu l'as déjà mis.", "Already in your list."], plein: ["40 plants au maximum.", "40 plants at most."],
  but: ["Ce que tu veux", "What you want"], buts: [["Le plus de récolte", "Récolte et vitesse", "Le plus rapide"], ["Most yield", "Yield and speed", "Fastest"]], autre: ["Autre", "Other"],
  cherche: ["On essaie toutes les combinaisons…", "Trying every combination…"], vide: ["Tape les six gènes d'un premier plant.", "Type the six genes of your first plant."],
  parfait1: ["Parfait, en une seule jardinière.", "Perfect, with a single planter."], parfait: ["Parfait, en %s tours.", "Perfect, in %s rounds."], presque: ["%s bons gènes sur 6 : le mieux possible avec ces plants.", "%s good genes out of 6: the best these plants can do."], prends: ["Tu l'as déjà, pas besoin de croiser.", "You already have it, no crossing needed."],
  manque: ["Pour finir, cherche un plant avec %g en position %p.", "To finish, look for a plant with %g in slot %p."], encore: ["Ajoute d'autres plants : plus tu en as, plus c'est facile.", "Add more plants: the more you have, the easier it gets."], ou: [" ou ", " or "], et: [" et ", " and "],
  choix: ["Quel plan ?", "Which plan?"], meilleur: ["Le meilleur : %s jardinières", "The best: %s planters"], simple: ["Une seule jardinière", "A single planter"], chance: [", 1 chance sur %s", ", 1 chance in %s"],
  tour: ["Tour %s", "Round %s"], bac: [", jardinière %s", ", planter %s"], milieu: ["Milieu", "Centre"], clone: ["Clone %s", "Clone %s"], donne: ["Ça donne", "You get"],
  hasard: ["1 chance sur %s. Raté ? Recommence avec les mêmes boutures.", "1 chance in %s. Missed? Try again with the same clones."],
  ordre: ["Dans quel ordre planter ?", "What order do you plant in?"],
  ordres: [["Plante celui du milieu d'abord.", "Dès que le jeu affiche « Sapling », plante les autres autour. Laisse les cases vides vides.", "Quand il passe à « Crossbreed », ses gènes changent. Prends tes boutures sur celui du milieu."], ["Plant the centre one first.", "As soon as the game says “Sapling”, plant the others around it. Keep the empty slots empty.", "When it reaches “Crossbreed”, its genes change. Take your clones from the centre one."]],
  envoyer: ["Envoyer à mon équipe", "Send to my team"], copie: ["Lien copié", "Link copied"], message: ["Voilà ce qu'il faut planter pour avoir %s", "Here's what to plant to get %s"],
  direct: ["On vient voler tes plants la nuit ?", "Someone steals your plants at night?"], appli: ["VX Optic éclaire la nuit de Rust, garde tes clips et règle ton réticule. La version gratuite suffit, pour Windows.", "VX Optic brightens Rust nights, keeps your clips and sets your crosshair. The free version is enough, for Windows."], voir: ["Voir VX Optic", "See VX Optic"],
  questions: [[
    ["Que veulent dire G, Y, H, W et X ?", "G : la plante pousse plus vite. Y : elle donne plus. H : elle tient mieux quand le froid ou le sol ne vont pas. W : elle boit plus d'eau. X : rien du tout. Les trois premiers sont verts dans le jeu, les deux autres sont rouges."],
    ["Comment marche un croisement dans Rust ?", "Le jeu regarde les six colonnes une par une. Chaque voisin vote pour son gène : un vert pèse 0,6 et un rouge pèse 1. Le gène le plus lourd remplace celui du milieu, s'il pèse plus que lui. Il faut donc deux verts pareils pour battre un rouge, ou un autre vert."],
    ["Et si deux gènes pèsent pareil ?", "Entre deux voisins, le jeu tire au sort. Contre celui du milieu, c'est le milieu qui gagne. La page compte ce hasard et te donne tes chances."],
    ["Quel est le meilleur clone ?", "Pour récolter le plus, les joueurs visent GGYYYY. GGGYYY pousse un peu plus vite. L'ordre des lettres ne change rien : seul le nombre compte."],
    ["Ça marche avec quelles plantes ?", "Toutes : chanvre, baies, maïs, citrouilles, pommes de terre, blé, fleurs. Mais seulement en jardinière, et une seule sorte à la fois : le chanvre ne se croise pas avec les baies."],
    ["D'où viennent ces règles ?", "Du journal de Facepunch d'avril 2020 pour le principe, et des guides de la communauté pour les poids exacts. Un serveur moddé peut avoir les siens."],
  ], [
    ["What do G, Y, H, W and X mean?", "G: the plant grows faster. Y: it gives more. H: it copes better when the cold or the soil is wrong. W: it drinks more water. X: nothing at all. The first three are green in the game, the other two are red."],
    ["How does crossbreeding work in Rust?", "The game looks at the six slots one by one. Every neighbour votes for its gene: a green one weighs 0.6 and a red one weighs 1. The heaviest gene replaces the centre one if it weighs more. So it takes two matching greens to beat a red, or another green."],
    ["What if two genes weigh the same?", "Between two neighbours, the game flips a coin. Against the centre plant, the centre wins. This page counts that luck and gives you your odds."],
    ["What is the best clone?", "For the biggest harvest, players aim for GGYYYY. GGGYYY grows a bit faster. The order of the letters doesn't matter: only how many of each."],
    ["Which plants does it work with?", "All of them: hemp, berries, corn, pumpkins, potatoes, wheat, flowers. But only in planters, and one kind at a time: hemp doesn't cross with berries."],
    ["Where do these rules come from?", "From Facepunch's April 2020 devblog for the principle, and from community guides for the exact weights. A modded server can have its own."],
  ]],
  mention: ["Images : Facepunch Studios. Visxeur n'est pas affilié à Facepunch.", "Images: Facepunch Studios. Visxeur isn't affiliated with Facepunch."],
};
const VX_GENES_BUTS = ["GGYYYY", "GGGYYY", "GGGGYY"], VX_GENES_EXEMPLE = "HYGGWY-YYHGGY-YWYWYY-WYWGXW-WXYWXH";

async function vxGenesPage(env, request, url) {
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "genes");
  const en = url.pathname === "/visxeur/genes" ? 0 : 1, x = {}, adresses = ["/visxeur/genes", "/visxeur/genetics"].map(p => env.URL_BOT + p);
  for (const k in VX_GENES) x[k] = VX_GENES[k][en];
  const recu = VX_G.lire(url.searchParams.get("p"));
  const apercu = recu.length ? vxApercu(x.apercu2.replace("%s", recu.slice(0, 3).join(", ") + (recu.length > 3 ? "…" : "")), x.resume, adresses[en] + "?p=" + recu.join("-")) : vxApercu(x.apercu, x.resume, adresses[en]);
  const page = Object.fromEntries(["exemple", "clavier", "enlever", "deja", "plein", "cherche", "vide", "parfait1", "parfait", "presque", "prends", "manque", "encore", "ou", "et", "choix", "meilleur", "simple", "chance", "tour", "bac", "milieu", "clone", "donne", "hasard", "copie", "message"].map(k => [k, x[k]]));
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">' +
    "<title>" + x.titre + "</title>" + apercu +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_GENES + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + '" hreflang="' + ["en", "fr"][en] + '">' + x.langue + '</a><a href="/visxeur/' + ["raid", "raid-calculator"][en] + '">' + x.raid + '</a><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + x.telecharger + "</a></nav></header>" +
    "<main><h1>" + x.h1 + '</h1><p class="intro">' + x.intro + "</p>" +
    '<div class="ferme"><section id="mes"><h2>' + x.tes + '</h2><div id="saisie" aria-hidden="true">' + "<i></i>".repeat(6) + '</div><div class="touches">' +
    [...VX_G.LETTRES].map((l, i) => '<button type="button" class="g' + (i > 2 ? " r" : "") + '" data-g="' + l + '" aria-label="' + x.gene.replace("%s", l) + '">' + l + "</button>").join("") + '<button type="button" id="retour" aria-label="' + x.effacer + '">⌫</button></div>' +
    '<p id="dit" role="status"></p><ol id="plants"></ol><button type="button" id="vider">' + x.vider + "</button></section>" +
    '<section id="plan"><h2>' + x.but + '</h2><div class="buts">' + VX_GENES_BUTS.map((b, i) => '<button type="button" data-but="' + b + '"><b>' + b + "</b>" + x.buts[i] + "</button>").join("") + '<label><input id="autre" maxlength="6" placeholder="GYYYHH" autocomplete="off" autocapitalize="characters" spellcheck="false">' + x.autre + "</label></div>" +
    '<div id="fin" aria-live="polite"></div><div id="etapes"></div>' +
    '<div id="ordre"><h3>' + x.ordre + "</h3><ol>" + x.ordres.map(o => "<li>" + o + "</li>").join("") + '</ol><button type="button" id="envoyer">' + x.envoyer + "</button></div></section></div>" +
    '<section class="direct"><div><h2>' + x.direct + "</h2><p>" + x.appli + '</p></div><a href="/visxeur/' + ["telecharger", "download"][en] + '#optic">' + x.voir + "</a></section>" +
    '<section class="questions">' + x.questions.map(q => "<h3>" + q[0] + "</h3><p>" + q[1] + "</p>").join("") + '<p class="mention">' + x.mention + "</p></section>" + vxAutres(en, "genes") + "</main>" +
    "<script>(" + vxGenesJeu + ")((" + vxGenes + ")()," + JSON.stringify({ exemple: VX_GENES_EXEMPLE, but: VX_GENES_BUTS[0], dit: page }).replace(/</g, "\\u003c") + ")</script></body></html>",
  { headers: Object.assign({}, VX_ENTETES_DL, { "Content-Security-Policy": VX_ENTETES_DL["Content-Security-Policy"].replace("img-src", "img-src https://files.facepunch.com") }) });
}

function vxGenesJeu(M, R) {
  "use strict";
  const un = s => document.querySelector(s), tous = s => [...document.querySelectorAll(s)], X = R.dit, CLE = "visxeur-genes", CASES = [1, 3, 5, 7, 0, 2, 6, 8];  // CASES : autour du milieu, les côtés d'abord
  const calme = matchMedia("(prefers-reduced-motion:reduce)").matches, adresse = new URLSearchParams(location.search);
  const boite = (tag, classe, texte) => { const b = document.createElement(tag); if (classe) b.className = classe; if (texte != null) b.textContent = texte; return b; };
  const pastille = (l, plus) => boite("span", "g" + ("WX".includes(l) ? " r" : "") + (plus || ""), l);
  let garde = null; try { garde = JSON.parse(localStorage.getItem(CLE)); } catch (e) { }
  let plants = M.lire(adresse.get("p") || (garde && garde.p)), but = [adresse.get("b"), garde && garde.b, R.but].map(b => String(b || "").toUpperCase()).find(M.viser), exemple = !plants.length, saisie = "", travail = 0, chemins = [], choisi = 0;
  if (exemple) plants = M.lire(R.exemple);

  function retenir() {
    const l = exemple ? "" : plants.join("-");
    history.replaceState(null, "", location.pathname + (l ? "?p=" + l + (but === R.but ? "" : "&b=" + but) : ""));
    try { l ? localStorage.setItem(CLE, JSON.stringify({ p: l, b: but })) : localStorage.removeItem(CLE); } catch (e) { }
  }
  function saisir() { tous("#saisie i").forEach((c, i) => { c.className = saisie[i] ? "g" + ("WX".includes(saisie[i]) ? " r" : "") : i === saisie.length ? "ici" : ""; c.textContent = saisie[i] || ""; }); }
  function lister() {
    un("#plants").replaceChildren(...plants.map((p, i) => {
      const li = boite("li"), b = boite("button", "", "×"); b.type = "button"; b.setAttribute("aria-label", X.enlever.replace("%s", i + 1)); b.onclick = () => { plants.splice(i, 1); exemple = false; changer(); };
      li.append(boite("b", "", i + 1), ...[...p].map(l => pastille(l)), b); return li;
    }));
    un("#mes").classList.toggle("exemple", exemple); un("#vider").hidden = exemple || !plants.length;
    tous("[data-but]").forEach(b => b.setAttribute("aria-pressed", b.dataset.but === but)); un("#autre").parentNode.classList.toggle("on", !un("[data-but=" + but + "]"));
  }
  function changer(texte) { un("#dit").textContent = texte || (exemple ? X.exemple : X.clavier); lister(); retenir(); calculer(); }
  function ajouter(mots) {
    if (exemple) { exemple = false; plants = []; }
    const neufs = mots.filter(m => !plants.includes(m)), place = neufs.slice(0, 40 - plants.length); plants.push(...place);
    changer(mots.length && !neufs.length ? X.deja : place.length < neufs.length ? X.plein : "");
  }
  function touche(l) {
    if (l) saisie += l; else saisie = saisie.slice(0, -1);
    if (exemple) { exemple = false; plants = []; changer(); }
    if (saisie.length === 6) { const m = saisie; saisie = ""; ajouter([m]); }
    saisir();
  }

  // Le calcul avance par petits bouts : la page répond toujours
  function calculer() {
    const n = ++travail, it = M.chercher(plants.slice(), M.viser(but));
    un("#plan").classList.add("cherche");
    const attente = setTimeout(() => { if (n === travail) un("#fin").replaceChildren(boite("p", "", X.cherche)); }, 350);
    (function tour() {
      if (n !== travail) return clearTimeout(attente);
      const t = performance.now(); let r; do r = it.next(); while (!r.done && performance.now() - t < 14);
      if (!r.done) return setTimeout(tour);
      clearTimeout(attente); chemins = r.value; choisi = 0; montrer();
    })();
  }
  function nom(mot, crees) { const i = plants.indexOf(mot); return i >= 0 ? boite("b", "n", i + 1) : boite("b", "n cree", "ABCDEFGHIJKLMNOPQRSTUVWXYZ"[crees.indexOf(mot)] || "+"); }
  // La lettre du milieu se retourne et devient la nouvelle
  function retourner(p, avant, l, i) {
    if (avant === l || calme) return;
    p.textContent = avant; p.classList.toggle("r", "WX".includes(avant));
    p.animate([{ transform: "none" }, { transform: "rotateX(90deg)" }], { duration: 160, delay: 350 + i * 110, easing: "ease-in", fill: "forwards" }).onfinish = () => {
      p.textContent = l; p.classList.toggle("r", "WX".includes(l)); p.getAnimations().forEach(a => a.cancel()); p.animate([{ transform: "rotateX(-90deg)" }, { transform: "none" }], { duration: 260, easing: "cubic-bezier(.2,1.7,.4,1)" });
    };
  }
  function etape(e, titre, crees) {
    const a = boite("article"), bac = boite("div", "bac"), compte = {}, table = boite("table"), corps = boite("tbody");
    const plante = (mot, milieu) => { const c = boite("span", milieu ? "p milieu" : "p"), i = new Image(64, 64); i.src = "https://files.facepunch.com/rust/item/clone.hemp_64.png"; i.alt = ""; c.append(i, nom(mot, crees)); return c; };
    const cases = Array.from({ length: 9 }, () => boite("span", "p vide")); cases[4] = plante(e.milieu, true); e.autour.forEach((m, i) => { cases[CASES[i]] = plante(m); compte[m] = (compte[m] || 0) + 1; });
    bac.append(...cases); bac.setAttribute("aria-hidden", "true");
    const pese = [0, 1, 2, 3, 4, 5].map(i => { const l = e.resultat[i], p = e.autour.filter(m => m[i] === l).length * ("WX".includes(l) ? 10 : 6); return p > ("WX".includes(e.milieu[i]) ? 10 : 6); });  // vrai : ce sont les voisins qui l'ont donné
    const ligne = (mot, tete, classe, vif) => { const tr = boite("tr", classe), th = boite("th"); th.scope = "row"; th.append(...tete); tr.append(th, ...[...mot].map((l, i) => { const td = boite("td"); td.append(pastille(l, vif(l, i) ? "" : " pale")); return td; })); return tr; };
    corps.append(ligne(e.milieu, [nom(e.milieu, crees), X.milieu], "", (l, i) => !pese[i]));
    for (const m in compte) corps.append(ligne(m, [nom(m, crees), compte[m] > 1 ? "× " + compte[m] : ""], "", (l, i) => pese[i] && l === e.resultat[i]));
    const der = ligne(e.resultat, [nom(e.resultat, crees), X.donne], "donne", () => true); corps.append(der); table.append(corps);
    [...der.querySelectorAll(".g")].forEach((p, i) => retourner(p, e.milieu[i], e.resultat[i], i));
    const d = boite("div"); d.append(table); if (e.chance > 1) d.append(boite("p", "hasard", X.hasard.replace("%s", e.chance)));
    a.append(boite("h3", "", titre), bac, d); return a;
  }
  function montrer() {
    const r = chemins[choisi], fin = un("#fin"); un("#plan").classList.remove("cherche"); un("#ordre").hidden = !r || !r.etapes.length;
    if (!r) { un("#etapes").replaceChildren(); return fin.replaceChildren(boite("p", "", X.vide)); }
    const tours = Math.max(0, ...r.etapes.map(e => e.tour)), crees = r.etapes.map(e => e.resultat).filter(m => !plants.includes(m)), gros = boite("div", "gros"), dit = [];
    gros.append(...[...r.resultat].map(l => pastille(l))); gros.setAttribute("aria-label", r.resultat); gros.setAttribute("role", "img");
    dit.push(boite("p", "verdict", r.note < 6 ? X.presque.replace("%s", r.note) : !tours ? X.prends : r.etapes.length === 1 ? X.parfait1 : X.parfait.replace("%s", tours)));
    if (r.note < 6) {
      const b = M.viser(but), l = [..."GYH"].filter((_, i) => b[i]), trous = [0, 1, 2, 3, 4, 5].filter(i => !l.includes(r.resultat[i]));
      dit.push(boite("p", "", trous.length ? X.manque.replace("%g", l.join(X.ou)).replace("%p", trous.map(i => i + 1).join(X.et)) : X.encore));
    }
    if (chemins.length > 1) {
      const c = boite("div", "chemins"); c.setAttribute("role", "group"); c.setAttribute("aria-label", X.choix);
      c.append(...chemins.map((h, i) => { const b = boite("button", "", i ? X.simple + (h.etapes[0].chance > 1 ? X.chance.replace("%s", h.etapes[0].chance) : "") : X.meilleur.replace("%s", h.etapes.length)); b.type = "button"; b.setAttribute("aria-pressed", i === choisi); b.onclick = () => { choisi = i; montrer(); un(".chemins [aria-pressed=true]").focus(); }; return b; })); dit.push(c);
    }
    fin.replaceChildren(gros, ...dit);
    const parTour = {}; r.etapes.forEach(e => { parTour[e.tour] = (parTour[e.tour] || 0) + 1; }); const vu = {};
    un("#etapes").replaceChildren(...r.etapes.map(e => { vu[e.tour] = (vu[e.tour] || 0) + 1; return etape(e, X.tour.replace("%s", e.tour) + (parTour[e.tour] > 1 ? X.bac.replace("%s", vu[e.tour]) : ""), crees); }));
  }

  tous("[data-g]").forEach(b => { b.onclick = () => touche(b.dataset.g); });
  un("#retour").onclick = () => touche("");
  un("#vider").onclick = () => { plants = []; saisie = ""; saisir(); changer(); };
  tous("[data-but]").forEach(b => { b.onclick = () => { but = b.dataset.but; un("#autre").value = ""; changer(); }; });
  un("#autre").oninput = e => { const v = e.target.value.toUpperCase().replace(/[^GYH]/g, ""); e.target.value = v; if (M.viser(v)) { but = v; changer(); } };
  document.addEventListener("keydown", e => {
    if (e.ctrlKey || e.metaKey || e.altKey || e.target.tagName === "INPUT") return;
    const l = e.key.toUpperCase(); if (l.length === 1 && M.LETTRES.includes(l)) touche(l); else if (e.key === "Backspace") touche("");
  });
  document.addEventListener("paste", e => { if (e.target.tagName === "INPUT") return; const m = M.lire(e.clipboardData.getData("text")); if (m.length) { e.preventDefault(); ajouter(m); } });
  un("#envoyer").onclick = async e => {
    const lien = location.origin + location.pathname + "?p=" + plants.join("-") + (but === R.but ? "" : "&b=" + but), b = e.target, avant = b.textContent;
    if (matchMedia("(pointer:coarse)").matches && navigator.share) return navigator.share({ text: X.message.replace("%s", chemins[choisi].resultat), url: lien }).catch(() => { });
    try { await navigator.clipboard.writeText(lien); } catch (x) { return prompt(avant, lien); }
    b.textContent = X.copie; setTimeout(() => { b.textContent = avant; }, 1600);
  };
  if (but !== R.but && !un("[data-but=" + but + "]")) un("#autre").value = but;
  saisir(); changer();
}

const VX_CSS_GENES = [
  ".g{display:inline-grid;place-items:center;width:32px;height:32px;border-radius:50%;background:#3f7d25;color:#fff;font-weight:700;font-style:normal;line-height:1}.g.r{background:#b3392a}.pale{opacity:.26}",
  ".ferme{display:grid;grid-template-columns:348px minmax(0,1fr);gap:20px;align-items:start}#mes,#plan{padding:26px;border-radius:24px;background:var(--carte)}#mes{position:sticky;top:20px}.ferme h2{margin:0 0 16px;font-size:20px}",
  "#saisie{display:grid;grid-template-columns:repeat(6,minmax(0,1fr));gap:7px;margin-bottom:12px}#saisie i{display:grid;width:auto;height:auto;aspect-ratio:1;border-radius:50%;font-size:20px}#saisie i:not(.g){background:var(--creux)}#saisie .ici{box-shadow:inset 0 0 0 2px var(--a)}",
  ".touches{display:grid;grid-template-columns:repeat(6,minmax(0,1fr));gap:7px}.touches button{width:auto;height:52px;border-radius:13px;font-size:20px}.touches button:active{transform:translateY(2px)}#retour{background:var(--creux);font-size:18px}",
  "#mes #dit{min-height:0;margin:14px 0;color:var(--d);font-size:15px;font-weight:400}#plants{display:grid;gap:2px;margin:0;padding:0;list-style:none;max-height:52vh;overflow-y:auto}#plants li{display:flex;align-items:center;gap:5px;min-height:42px}#plants .g{width:28px;height:28px;font-size:14px}#plants button{width:40px;height:40px;margin-left:auto;border-radius:11px;background:none;color:var(--d);font-size:22px}#plants button:hover{background:var(--creux);color:var(--t)}#plants li>b{width:24px;color:var(--d);font-weight:600;font-variant-numeric:tabular-nums}",
  ".exemple #plants{opacity:.62}#vider{height:44px;margin-top:10px;padding:0 16px;border-radius:12px;background:var(--creux);font-weight:600}",
  ".buts{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:8px}.buts button,.buts label{display:block;padding:12px 14px;border-radius:14px;background:var(--creux);color:#b9bfcd;font-size:14px;line-height:1.35;text-align:left}.buts b,.buts input{display:block;width:100%;height:24px;margin:0 0 2px;padding:0;border:0;background:none;color:var(--t);font-size:17px;font-weight:700;letter-spacing:.04em}.buts input{outline:0;text-transform:uppercase}.buts input::placeholder{color:#6f7683}.buts label:focus-within{box-shadow:0 0 0 2px var(--a)}.buts [aria-pressed=true],.buts .on{background:#343a52;color:var(--t)}",
  "#fin{padding:34px 0 8px;transition:opacity .15s}.cherche #fin,.cherche #etapes{opacity:.45}#fin p{margin:0;color:var(--d)}#fin .verdict{color:var(--t);font-size:22px;font-weight:600;letter-spacing:-.01em}.chemins{display:flex;flex-wrap:wrap;gap:8px;margin-top:18px}.chemins button{height:44px;padding:0 18px;border-radius:13px;background:var(--creux);font-weight:600}.chemins [aria-pressed=true]{background:#343a52}.gros{display:flex;gap:10px;margin-bottom:16px}.gros .g{width:clamp(44px,8vw,72px);height:clamp(44px,8vw,72px);font-size:clamp(22px,4vw,36px)}",
  "#etapes article{display:grid;grid-template-columns:216px minmax(0,1fr);gap:0 30px;align-items:center;padding:26px 0;border-top:1px solid #ffffff12}#etapes article:first-child{margin-top:26px}#etapes h3{grid-column:1/3;margin:0 0 14px;font-size:18px}",
  ".bac{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;padding:12px;border-radius:12px;background:#33251b;box-shadow:inset 0 0 0 5px #6d5138}.p{position:relative;display:grid;place-items:center;aspect-ratio:1;border-radius:50%;background:#241912}.p img{width:86%;height:86%}.p .n{position:absolute;right:-3px;bottom:-3px}.p.milieu{box-shadow:0 0 0 3px var(--a)}",
  ".n{display:inline-grid;place-items:center;min-width:24px;height:24px;padding:0 5px;border-radius:8px;background:var(--t);color:#101114;font-size:14px;line-height:1;font-variant-numeric:tabular-nums}.n.cree{background:var(--a)}",
  "#etapes table{border-collapse:collapse}#etapes th{padding:3px 16px 3px 0;color:var(--d);font-size:14px;font-weight:500;text-align:left;white-space:nowrap}#etapes th .n{margin-right:8px}#etapes td{padding:3px}.donne th,.donne td{padding-top:14px!important}#etapes .donne th{color:var(--t);font-weight:700}.donne .g{box-shadow:0 0 0 2px var(--carte),0 0 0 4px var(--t)}.hasard{margin:14px 0 0;color:#ffc857;font-size:15px}",
  "#ordre{padding-top:24px;border-top:1px solid #ffffff12}#ordre h3{margin:0 0 8px}#ordre ol{max-width:560px;margin:0 0 20px;padding-left:22px}#ordre li{padding:3px 0}#ordre li::marker{color:var(--a);font-weight:700}#envoyer{height:52px;padding:0 26px;border-radius:14px;background:var(--a);color:#101114;font-weight:700}",
  ".direct{display:flex;justify-content:space-between;align-items:center;gap:32px;margin-top:20px;padding:32px 36px;border-radius:26px;background:#1d2130}.direct h2{margin:0 0 6px}.direct p{max-width:560px;margin:0;color:#b9bfcd}.direct a{flex:none;padding:14px 24px;border-radius:14px;background:var(--a);color:#101114;font-weight:700;text-decoration:none}.questions .mention{margin-top:32px;font-size:14px}",
  "@media(max-width:940px){.ferme{grid-template-columns:minmax(0,1fr)}#mes{position:static}#plants{max-height:none}}",
  "@media(max-width:620px){#mes,#plan{padding:20px 16px}.buts{grid-template-columns:repeat(2,minmax(0,1fr))}.touches button{height:58px}#etapes article{display:block}.bac{max-width:230px;margin-bottom:18px}#etapes td{padding:3px 2px}#etapes th{padding-right:10px}.gros{gap:6px}.direct{display:grid;gap:20px;padding:24px 22px}.direct a{text-align:center}}@media(max-width:360px){#etapes td .g{width:27px;height:27px;font-size:14px}#etapes th{padding-right:6px;font-size:13px}.gros .g{width:40px;height:40px}}",
].join("");
