// ---------- Sous-titres : /visxeur/soustitres, /visxeur/captions en anglais (public, sans compte ni cookie) ----------
// Déposer un clip et recevoir ses sous-titres animés, mot par mot. L'écoute se fait dans le navigateur (soustitres.cpp, whisper.cpp) : rien n'est envoyé.
const VX_ST_BASE = "https://raw.githubusercontent.com/" + VX_DEPOT + "/6836cd4916af2d1b46ac46b7c40985d20bba2f40/banana-mixer/site/";
const VX_ST_MOTEUR = {
  js: [VX_ST_BASE + "soustitres-moteur.js", "sha256-dUWF4qbrP+nCzeECpKbpBV9fz/qveb/eYRYGrnZBFAA="], wasm: [VX_ST_BASE + "soustitres.wasm", "sha256-tnlDx2PNqwai5ANujZZWALtyR7pUU12rk/oJ1/+9pP0="],
  // Le modèle « base » d'OpenAI (MIT), à l'adresse que donne whisper.cpp. Vérifié avant d'être ouvert, puis gardé par le navigateur
  oreille: { adresse: "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-base-q5_1.bin", octets: 59707625, empreinte: "422f1ae452ade6f30a004d7e5c6a43195e4433bc370bf23fac9cc591f01a8898" },
};

// Chaque texte en français puis en anglais
const VX_ST_DIT = {
  titre: ["Sous-titres TikTok automatiques pour tes clips, gratuits · Visxeur", "Automatic TikTok captions for your clips, free and private · Visxeur"],
  resume: ["Dépose ton clip : les sous-titres animés se font tout seuls, mot par mot, et les gros mots sont bipés. Gratuit, sans compte, ton clip ne quitte pas ton navigateur.", "Drop your clip: animated captions write themselves, word by word, and swear words get bleeped. Free, no account, your clip never leaves your browser."],
  telecharger: ["Télécharger", "Download"], bestof: ["Best-of", "Montage"], langue: ["English", "Français"],
  h1: ["Tu cries. Le texte crie avec toi.", "You shout. The captions shout too."],
  intro: ["Dépose un clip : les sous-titres façon TikTok se font tout seuls.", "Drop a clip: TikTok-style captions write themselves."],
  depose: ["Dépose ton clip ici", "Drop your clip here"], depose2: ["Un clip où ça parle, 3 minutes au plus", "A clip with someone talking, 3 minutes at most"], choisir: ["Choisir mon clip", "Choose my clip"], changer: ["Changer de clip", "Change clip"],
  style: ["Style", "Style"], styles: [["Flash", "Boîte", "BD", "Calme"], ["Flash", "Box", "Comic", "Calm"]],
  couleur: ["Couleur", "Colour"], couleurs: [["Jaune", "Vert", "Rouge", "Bleu", "Rose"], ["Yellow", "Green", "Red", "Blue", "Pink"]],
  place: ["Place", "Position"], places: [["Haut", "Milieu", "Bas"], ["Top", "Middle", "Bottom"]],
  forme: ["Écran", "Screen"], formes: [["Plein écran", "Bandes", "D'origine"], ["Full screen", "Bands", "Original"]],
  parle: ["Langue parlée", "Spoken language"], parles: [["Français", "Anglais", "Une autre"], ["French", "English", "Another"]],
  biper: ["Biper les gros mots", "Bleep swear words"], emojis: ["Ajouter des emojis", "Add emojis"],
  texte: ["Le texte", "The text"], texte2: ["Un mot mal compris ? Corrige-le ici, le clip se met à jour.", "A word it got wrong? Fix it here, the clip updates."], verifier: ["À vérifier : %s", "Check: %s"], cite: ["« %s »", "“%s”"], aller: ["Écouter à %s", "Play from %s"],
  jouer: ["Lire", "Play"], pause: ["Pause", "Pause"], avancer: ["Avancer dans le clip", "Seek in the clip"],
  essai: ["Tes mots vont venir ici, tout seuls. Choisis déjà ton style !", "Your words will show up here, on their own. Pick your style now!"],
  demo: ["Attends, y en a un sur le toit ! Putain, il m'a mis une tête ! Vas-y, pose le C4, je te couvre. Oh, regarde tout ce loot les gars !", "Wait, there's one on the roof! Holy shit, he got me in the head! Go, plant the C4, I'll cover you. Oh, look at all this loot guys!"],
  lecture: ["J'ouvre ton clip…", "Opening your clip…"], charge: ["Première fois : j'apprends à écouter, %s sur %s Mo. Ensuite, c'est gardé.", "First time: learning to listen, %s of %s MB. After that, it's kept."],
  ecoute: ["J'écoute ton clip… Choisis ton style en attendant.", "Listening to your clip… Pick your style meanwhile."], ecoute2: ["J'écoute ton clip… %s %. Choisis ton style en attendant.", "Listening to your clip… %s%. Pick your style meanwhile."],
  pret: ["C'est prêt. Relis le texte, puis garde ta vidéo.", "Ready. Check the text, then save your video."], muet: ["Je n'entends personne parler dans ce clip. Essaie-en un où la voix est plus forte, ou change la langue.", "I can't hear anyone talking in this clip. Try one with a louder voice, or change the language."],
  creer: ["Créer ma vidéo", "Make my video"], arreter: ["Arrêter", "Stop"], creation: ["Création : encore %s s. Garde cette page ouverte.", "Making it: %s s left. Keep this page open."],
  garder: ["Garder la vidéo", "Save the video"], refaire: ["Changer quelque chose", "Change something"], signe: ["Sous-titré tout seul par Visxeur", "Captions made themselves with Visxeur"],
  quitte: ["Tu as quitté la page, la création s'est arrêtée. Relance-la et reste dessus jusqu'à la fin.", "You left the page, so it stopped. Start again and stay on it until the end."],
  illisible: ["%s ne se lit pas dans ce navigateur. Un clip en MP4 passe presque toujours.", "%s can't be read in this browser. An MP4 clip almost always works."], silence: ["%s n'a pas de son : rien à sous-titrer.", "%s has no sound: nothing to caption."],
  long: ["%s est trop long : 3 minutes au plus.", "%s is too long: 3 minutes at most."],
  reseau: ["Je n'ai pas pu télécharger de quoi écouter ton clip. Vérifie ta connexion, puis réessaie.", "I couldn't download what I need to listen. Check your connection, then try again."],
  rate: ["Cet appareil n'a pas assez de mémoire pour écouter ton clip. Ferme d'autres onglets, ou essaie sur un PC.", "This device doesn't have enough memory to listen. Close other tabs, or try on a PC."],
  vieux: ["Ce navigateur ne sait pas le faire. Ouvre cette page dans Chrome, Edge, Firefox ou Safari, pas depuis une autre appli.", "This browser can't do it. Open this page in Chrome, Edge, Firefox or Safari, not inside another app."], encore: ["Réessayer", "Try again"],
  sans: ["Pas encore de clip ?", "No clip yet?"],
  appli: ["Avec VX Optic, les dernières secondes de ton jeu sont toujours prêtes, avec ta voix : une touche, ou un mot dans ton micro, et le clip est gardé.", "With VX Optic, the last seconds of your game are always ready, with your voice: press a key, or say a word into your mic, and the clip is saved."], prendre: ["Voir VX Optic", "See VX Optic"],
  questions: [
    [["Mon clip est envoyé quelque part ?", "Non. Ton navigateur écoute ton clip lui-même : ni la vidéo, ni le son, ni le texte ne partent d'ici."], ["Pourquoi 60 Mo la première fois ?", "C'est ce qui sert à reconnaître la voix. Ton navigateur le garde : la fois suivante, ça part tout de suite."], ["Il se trompe de mot, c'est normal ?", "Ça arrive, surtout quand le jeu couvre la voix ou qu'on parle vite. Les mots dont il n'est pas sûr sont signalés sous chaque phrase, et tout se corrige."], ["Comment le texte sait que je crie ?", "Au volume : un mot dit plus fort que les autres s'affiche plus gros. Plus tu cries, plus il grossit."]],
    [["Is my clip sent anywhere?", "No. Your browser listens to your clip by itself: the video, the sound and the text never leave this page."], ["Why 60 MB the first time?", "It's what recognises the voice. Your browser keeps it: next time, it starts right away."], ["It gets words wrong, is that normal?", "It happens, mostly when the game covers the voice or people talk fast. Words it isn't sure about are listed under each sentence, and everything can be fixed."], ["How does it know I'm shouting?", "By loudness: a word louder than the others is drawn bigger. The more you shout, the bigger it gets."]],
  ],
};

async function vxSousTitres(env, request, url) {
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "soustitres");
  const en = url.pathname === "/visxeur/captions" ? 1 : 0, x = {}, adresses = ["/visxeur/soustitres", "/visxeur/captions"].map(p => env.URL_BOT + p), ici = (fr, an) => "/visxeur/" + [fr, an][en];
  for (const k in VX_ST_DIT) x[k] = VX_ST_DIT[k][en];
  const choix = (nom, dit, l, pris, couleurs) => '<fieldset' + (couleurs ? ' class="teintes"' : "") + "><legend>" + dit + "</legend><div>" + l.map((t, i) => '<label><input type="radio" name="' + nom + '" value="' + i + '"' + (i === pris ? " checked" : "") + (couleurs ? ' aria-label="' + t + '" data-c="' + couleurs[i] + '"' : "") + "><span" + (couleurs ? ' style="--c:' + couleurs[i] + '"' : "") + ">" + (couleurs ? "" : t) + "</span></label>").join("") + "</div></fieldset>";
  const oui = (nom, dit) => '<label class="oui"><input type="checkbox" id="' + nom + '" checked><span>' + dit + "</span></label>";
  const politique = VX_ENTETES_DL["Content-Security-Policy"].replace("script-src", "script-src 'wasm-unsafe-eval'").replace("connect-src", "connect-src https://raw.githubusercontent.com https://huggingface.co https://*.huggingface.co https://*.hf.co") + "; media-src blob:; worker-src blob:";
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">' +
    "<title>" + x.titre + "</title>" + vxApercu(x.h1.slice(0, -1), x.resume, adresses[en]) +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Bangers&family=Inter:wght@400;500;600;700;900&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_MONTAGE + VX_CSS_ST + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + '" hreflang="' + ["en", "fr"][en] + '">' + x.langue + '</a><a href="' + ici("bestof", "montage") + '">' + x.bestof + '</a><a href="' + ici("telecharger", "download") + '">' + x.telecharger + "</a></nav></header>" +
    "<main><h1>" + x.h1 + '</h1><p class="intro">' + x.intro + "</p>" +
    '<div class="table"><div class="moniteur"><div class="scene"><canvas id="scene" width="1080" height="1920" aria-hidden="true"></canvas><video id="lecteur" controls playsinline hidden></video></div>' +
    '<div class="barre" id="barre" hidden><button type="button" id="jouer">' + x.jouer + '</button><input type="range" id="temps" min="0" max="1000" value="0" aria-label="' + x.avancer + '"></div>' +
    '<p id="dit" role="status"></p><button type="button" id="encore" hidden>' + x.encore + '</button><progress id="avance" max="100" hidden></progress>' +
    '<div class="suite" id="suite" hidden><button type="button" id="monter" disabled>' + x.creer + '</button><a id="garder" hidden>' + x.garder + '</a><button type="button" id="refaire" hidden>' + x.refaire + '</button><button type="button" id="changer">' + x.changer + "</button></div></div>" +
    '<div class="cote"><label id="depot"><b>' + x.depose + "</b><span>" + x.depose2 + "</span><i>" + x.choisir + '</i><input type="file" id="fichiers" accept="video/*"></label>' +
    '<div id="reglages">' + choix("style", x.style, x.styles, 0) + choix("couleur", x.couleur, x.couleurs, 0, ["#ffe14d", "#52f58a", "#ff4d5e", "#4dc3ff", "#ff7ac0"]) + choix("place", x.place, x.places, 2) + choix("forme", x.forme, x.formes, 0) + choix("parle", x.parle, x.parles, en) +
    '<div class="ouis">' + oui("biper", x.biper) + oui("emojis", x.emojis) + "</div>" +
    '<section id="texte" hidden><h2>' + x.texte + '</h2><p class="note">' + x.texte2 + '</p><div id="phrases"></div></section></div></div></div>' +
    '<section class="direct"><div><h2>' + x.sans + "</h2><p>" + x.appli + '</p></div><a href="' + ici("telecharger", "download") + '#optic">' + x.prendre + "</a></section>" +
    '<section class="questions">' + x.questions.map(q => "<h3>" + q[0] + "</h3><p>" + q[1] + "</p>").join("") + "</section>" + vxAutres(en, "soustitres") + "</main>" +
    "<script>(" + vxSousTitresPage + ")(" + JSON.stringify({ moteur: VX_ST_MOTEUR, ouvrier: "(" + vxSousTitresOuvrier + ")()", dit: x }).replace(/</g, "\\u003c") + ",(" + vxStOutils + ")())</script></body></html>",
  // Écouter vite demande plusieurs cœurs : le navigateur ne les prête qu'à une page isolée des autres
  { headers: Object.assign({}, VX_ENTETES_DL, { "Content-Security-Policy": politique, "Cross-Origin-Opener-Policy": "same-origin", "Cross-Origin-Embedder-Policy": "require-corp" }) });
}

// Dans un ouvrier à part : un seul clip, puis il est arrêté et rend sa mémoire
function vxSousTitresOuvrier() {
  onmessage = async e => {
    const d = e.data, dire = (q, t) => postMessage([q, t]);
    try {
      const M = await self.Moteur({ fils: d.fils, wasmBinary: d.wasm, mainScriptUrlOrBlob: d.js, dire }), p = M._place(d.oreille.byteLength);
      M.HEAPU8.set(new Uint8Array(d.oreille), p); d.oreille = null;
      if (!M._ouvrir(p, 59707625)) throw new Error("ouvrir");
      const s = M._place(d.son.length * 4); M.HEAPF32.set(d.son, s / 4);
      M._ecrire(s, d.son.length, M.stringToNewUTF8(d.langue), M.stringToNewUTF8(d.souffle), d.fils);
    } catch (x) { dire(-1, String(x)); }
  };
}

// Ce qui se calcule sans écran : vérifié par test-visxeur.mjs
function vxStOutils() {
  const nu = t => t.toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "").replace(/\u0153/g, "oe").replace(/^[^a-z0-9]+|[^a-z0-9]+$/g, "").replace(/^(?:[cdjlmnst]|qu)['\u2019]/, "");
  const GROS = {
    fr: /^(putain|ptn|merd\w*|connar\w*|connass\w*|encul\w*|putes?|salop\w*|chi(?:er|e|ant)|niqu\w*|niker|fdp|batard\w*|couill\w*|foutre|con(?:s|nes?|neries?)?|bites?|pd|pedes?|tg|gueule|bordel|negr\w*|bougnoul\w*)$/,
    en: /^((?:mother)?fuck\w*|(?:bull)?shit\w*|bitch\w*|ass|asshole\w*|dick\w*|cunt\w*|bastard\w*|puss(?:y|ies)|cocks?|whore\w*|slut\w*|n[i1]gg\w*|fag\w*|retard\w*)$/,
  };
  const gros = (t, langue) => (GROS[langue] ? [GROS[langue]] : Object.values(GROS)).some(r => r.test(nu(t)));
  const etoiles = t => t.replace(/[\p{L}\p{N}]{2,}(?=[^\p{L}\p{N}]*$)/u, m => m[0] + "*".repeat(Math.max(1, m.length - 2)) + (m.length > 2 ? m[m.length - 1] : ""));
  const EMOJIS = [[/^(c4|explos\w*|bomb\w*|grenades?|boom)$/, "💣"], [/^(roquettes?|rockets?|raid\w*)$/, "🚀"], [/^(headshots?|tete|sniper?s?|awp|snipe)$/, "🎯"], [/^(loot\w*|stuff|coffres?|chests?)$/, "💰"], [/^(helico\w*|heli|helicopters?|chopper)$/, "🚁"], [/^(morte?s?|mourir|dead|died|dies|tue[rs]?|kill(?:ed|s)?)$/, "💀"],
    [/^(gg|win|gagn\w*|victoire|victory|won)$/, "🏆"], [/^(peur|omg|scared|horreur)$/, "😱"], [/^(mdr|ptdr|lol|haha\w*|rire)$/, "😂"], [/^(feu|fire|incroyable|insane|malade|dingue|crazy)$/, "🔥"], [/^(argent|thunes?|money|riche|rich)$/, "🤑"], [/^(cours|courez|run|fuis|fuyez|casse|rush\w*)$/, "🏃"], [/^(voitures?|cars?|truck|camion)$/, "🚗"], [/^(police|flics?|keufs?|cops?)$/, "🚨"], [/^(chut|silence|shh+)$/, "🤫"], [/^(attends?|attendez|wait|stop)$/, "✋"], [/^(merci|thanks|bro|frere|frr)$/, "🤝"], [/^(love|aime|adore)$/, "❤️"]];
  const emoji = t => (EMOJIS.find(e => e[0].test(nu(t))) || [])[1] || "";
  const coller = t => t.replace(/\s+(?=[!?:;…»]+(?:\s|$))/g, "\u00a0"), mots = t => coller(t).split(/[ \t\n]+/).filter(Boolean);  // « toit ! » reste un seul mot
  // La réponse du moteur : « #langue », puis « sûreté;début;fin;mot ». Dans le silence, il récite ce qu'il a trop lu : ces phrases-là ne viennent jamais du clip
  const RECITE = /amara\s?\.?\s?org|sous-?titr\w* (?:r[ée]alis|par|st)|merci d.avoir regard|abonnez-vous|n.oubliez pas de vous abonner|thanks? (?:you )?for watching|subtitles? by|please subscribe/i;
  function lire(rendu) {
    const l = rendu.split("\n"), langue = l[0].slice(1), mots = l.slice(1).filter(Boolean).map(z => { const m = z.match(/^(-?\d+);(-?\d+);(-?\d+);(.*)$/); return m && { p: Number(m[1]), d: m[2] / 100, f: Math.max(m[3] / 100, m[2] / 100 + 0.08), t: coller(m[4].trim()) }; }).filter(m => m && /[\p{L}\p{N}]/u.test(m.t));
    const parler = phrases(mots).filter(p => !RECITE.test(p.map(m => m.t).join(" "))).flat();
    return { langue, mots: parler };
  }
  // Coupe une suite de mots : à la ponctuation, à un silence, ou quand c'est plein
  function couper(mots, max, signes, virgule) {  // virgule : à partir de combien de mots elle coupe aussi
    const l = []; let k = null, n = 0;
    for (const m of mots) {
      const a = k && k[k.length - 1];
      if (!k || k.length >= max || n + m.t.length + 1 > signes || m.d - a.f > 0.6 || (k.length >= virgule ? /[.!?…,;:]$/ : /[.!?…]$/).test(a.t)) { l.push(k = []); k.suit = a && !/[.!?…,;:]$/.test(a.t) && m.d - a.f <= 0.6; n = 0; }
      k.push(m); n += m.t.length + 1;
    }
    l.forEach((z, i) => { if (z.suit && z.length === 1 && l[i - 1].length > 2 && !(l[i + 1] && l[i + 1].suit)) z.unshift(l[i - 1].pop()); });  // pas de mot tout seul en fin de phrase
    return l;
  }
  const phrases = mots => couper(mots, 16, 84, 4);
  // Quelqu'un corrige une phrase : le même nombre de mots garde ses moments, sinon le temps se partage selon la longueur des mots
  function corriger(p, texte) {
    const t = mots(texte);
    if (t.length === p.length) return p.map((m, i) => Object.assign({}, m, { t: t[i], p: 100 }));
    const d = p[0].d, dure = p[p.length - 1].f - d, tout = t.reduce((a, m) => a + m.length + 1, 0); let n = 0;
    return t.map(m => { const a = d + dure * n / tout; n += m.length + 1; return { p: 100, d: a, f: d + dure * n / tout, t: m, fort: Math.max(...p.map(z => z.fort || 0)) }; });
  }
  // Un mot dit plus fort que les autres grossit : 0 en dessous de 3 dB au-dessus du mot habituel, 1 à partir de 11
  function crier(mots, son, F) {
    const v = mots.map(m => { let s = 0, a = Math.floor(m.d * F), b = Math.min(son.length, Math.ceil(m.f * F)); for (let i = a; i < b; i++) s += son[i] * son[i]; return 10 * Math.log10(s / Math.max(1, b - a) + 1e-9); }), milieu = [...v].sort((a, b) => a - b)[v.length >> 1];
    mots.forEach((m, i) => { m.fort = Math.max(0, Math.min(1, (v[i] - milieu - 3) / 8)); });
  }
  // « Non, non, NON ! » : le moteur se perd dans un mot répété et met les trois au même endroit. Le son, lui, montre où chacun est dit
  function caler(mots, son, F) {
    const T = 0.02, n = Math.floor(F * T), fin = son.length / F, meme = i => mots[i + 1] && nu(mots[i].t) === nu(mots[i + 1].t);
    for (let i = 0; i < mots.length; i++) {
      if (!meme(i)) continue;
      let j = i + 1; while (meme(j)) j++;
      const de = Math.floor((i ? mots[i - 1].f : Math.max(0, mots[i].d - 4)) / T), a = Math.floor((mots[j + 1] ? mots[j + 1].d : Math.min(fin, mots[j].f + 4)) / T), dB = [];
      for (let k = de; k < a; k++) { let s = 0; for (let z = Math.max(1, k * n); z < (k + 1) * n; z++) { const x = son[z] - 0.9 * son[z - 1]; s += x * x; } dB.push(10 * Math.log10(s / n + 1e-9)); }
      const tri = [...dB].sort((x, y) => x - y), bas = tri[Math.floor(tri.length * 0.1)], haut = tri[Math.floor(tri.length * 0.98)], cris = []; let muet = 9;
      if (haut - bas > 12) dB.forEach((v, k) => { if (v < bas + 0.4 * (haut - bas)) { muet++; return; } if (muet > 4) cris.push([k, k]); cris[cris.length - 1][1] = k + 1; muet = 0; });
      let N = j - i + 1; const bons = cris.filter(c => c[1] - c[0] > 4), z = bons[bons.length - 1]; if (z && mots[j + 1] && z[1] >= dB.length - 2 && (bons.length > N || dB.length - z[0] < 12)) bons.pop();  // celui-là est déjà le mot d'après
      while (bons.length > N) bons.splice(bons.reduce((m, c, k) => c[1] - c[0] < bons[m][1] - bons[m][0] ? k : m, 0), 1);
      for (let k = j; k > i && bons.length > 1 && N > bons.length; k--) if (mots[k].d === mots[k - 1].d) { mots.splice(k, 1); N--; j--; }  // entassé sur le précédent : personne ne l'a dit
      if (bons.length === N) bons.forEach((c, k) => { mots[i + k].d = (de + c[0]) * T; mots[i + k].f = (de + c[1]) * T; });
      i = j;
    }
  }
  return { mots, gros, etoiles, emoji, lire, couper, phrases, corriger, crier, caler };
}

function vxSousTitresPage(R, O) {
  "use strict";
  const un = s => document.querySelector(s), X = R.dit, toile = un("#scene"), g = toile.getContext("2d"), calme = matchMedia("(prefers-reduced-motion:reduce)").matches;
  const pris = nom => Number(un('input[name="' + nom + '"]:checked').value), horloge = s => Math.floor(s / 60) + ":" + String(Math.floor(s % 60)).padStart(2, "0"), couleur = () => un('input[name="couleur"]:checked').dataset.c;
  const STYLES = [
    { police: "900 %spx Inter,system-ui,sans-serif", px: 104, haut: 1, mots: 4, signes: 17, trait: 0.2 },
    { police: "900 %spx Inter,system-ui,sans-serif", px: 94, haut: 1, mots: 4, signes: 18, trait: 0.12, boite: 1 },
    { police: "400 %spx Bangers,Impact,sans-serif", px: 176, haut: 1, mots: 2, signes: 13, trait: 0.17, penche: 1 },
    { police: "600 %spx Inter,system-ui,sans-serif", px: 60, mots: 9, signes: 40, trait: 0, calme: 1 },
  ];
  let L = 1080, H = 1920, c = null, prise = null, voix = null, bip = null, clip = null, blocs = [], film = null, ouvrier = null, sale = true, essai = 0;
  const faux = t => { let d = 0.2; return O.mots(t).map(m => { const a = d; d += 0.14 + m.length * 0.045; const f = d; if (/[.!?]$/.test(m)) d += 0.45; return { p: 100, d: a, f, t: m, fort: /!$/.test(m) ? 0.7 : 0 }; }); };
  const demo = faux(X.demo), attente = faux(X.essai), langue = () => ["fr", "en", ""][pris("parle")];

  const dire = (t, mal) => { un("#dit").textContent = t || ""; un("#dit").className = mal ? "mal" : ""; if (mal) avancer(null); };
  const avancer = n => { const a = un("#avance"); a.hidden = n === null; if (n >= 0 && n !== null) a.value = n; else a.removeAttribute("value"); };
  const compter = quoi => fetch("/visxeur/telecharger/clic", { method: "POST", headers: { "X-Visxeur": "1", "Content-Type": "application/json" }, body: JSON.stringify({ app: quoi }) }).catch(() => {});

  // ---- Le clip : une vidéo cachée joue, la toile la dessine avec le texte, et son son passe par ici pour que le bip le remplace
  const v = document.createElement("video"); v.playsInline = true; v.preload = "auto"; v.className = "loin"; v.tabIndex = -1; v.setAttribute("aria-hidden", "true"); document.body.append(v);
  function brancher() {
    if (!c) {
      c = new (window.AudioContext || window.webkitAudioContext)(); if (navigator.audioSession) try { navigator.audioSession.type = "playback"; } catch (e) { /* iPhone seulement */ }
      prise = c.createGain(); voix = c.createGain(); bip = c.createGain(); bip.gain.value = 0; const o = c.createOscillator(); o.frequency.value = 1000; o.start();
      c.createMediaElementSource(v).connect(voix).connect(prise); o.connect(bip).connect(prise); prise.connect(c.destination);
    }
    c.resume();
  }
  const quand = (bon, delai) => new Promise((ok, non) => {
    const fini = r => { clearTimeout(minute); v.removeEventListener(bon, oui); v.removeEventListener("error", rate); r ? ok() : non(new Error(bon)); }, oui = () => fini(true), rate = () => fini(false), minute = setTimeout(rate, delai || 8000);
    v.addEventListener(bon, oui); v.addEventListener("error", rate);
  });
  const aller = async t => { const vu = quand("seeked"); v.currentTime = Math.max(0.001, t); await vu; };  // un iPhone ne montre pas d'image sans déplacement
  async function ouvrir(f) {
    if (film || !f) return;
    if (!/^video\//.test(f.type) && !/\.(mp4|mov|webm|mkv|m4v)$/i.test(f.name)) return dire(X.illisible.replace("%s", f.name), 1);
    if (!window.crossOriginIsolated || !window.WebAssembly || !toile.captureStream) return dire(X.vieux, 1);
    brancher(); taire(); v.pause(); dire(X.lecture); avancer(-1); un("#encore").hidden = true;
    const url = URL.createObjectURL(f), avant = clip; let son;
    try {
      const lu = quand("loadedmetadata"); v.src = url; v.load(); await lu; await aller(0);
      if (!v.videoWidth) throw new Error("image");
      if (!(v.duration <= 181) || f.size > 6e8) { rendre(url, avant); return dire(X.long.replace("%s", f.name), 1); }
    } catch (e) { rendre(url, avant); return dire(X.illisible.replace("%s", f.name), 1); }
    try { const b = await new OfflineAudioContext(1, 1, 16000).decodeAudioData(await f.arrayBuffer()), n = b.numberOfChannels; son = new Float32Array(b.length); for (let k = 0; k < n; k++) { const z = b.getChannelData(k); for (let i = 0; i < z.length; i++) son[i] += z[i] / n; } } catch (e) { son = null; }
    if (!son || !son.some(z => Math.abs(z) > 0.002)) { rendre(url, avant); return dire(X.silence.replace("%s", f.name), 1); }
    if (avant) URL.revokeObjectURL(avant.url);
    clip = { url, nom: f.name, son, mots: null, langue: "" };
    if (v.videoHeight > v.videoWidth) un('input[name="forme"][value="2"]').checked = true;
    un("#depot").hidden = true; un("#barre").hidden = un("#suite").hidden = false; un("#texte").hidden = true; un("#monter").disabled = true; former(); decouper();
    ecouter();
  }
  function rendre(url, avant) { URL.revokeObjectURL(url); if (avant) { v.src = avant.url; aller(0).catch(() => {}); } else { v.removeAttribute("src"); v.load(); } }

  // ---- L'écoute
  const chercher = async ([adresse, empreinte]) => { const r = await fetch(adresse, { integrity: empreinte }); if (!r.ok) throw new Error("reseau"); return r.arrayBuffer(); };
  async function oreille() {
    const o = R.moteur.oreille, boite = window.caches ? await caches.open("visxeur-oreille").catch(() => null) : null, deja = boite && await boite.match(o.adresse);
    if (deja) return deja.arrayBuffer();
    const r = await fetch(o.adresse); if (!r.ok) throw new Error("reseau");
    const tout = new Uint8Array(o.octets), l = r.body.getReader(); let n = 0;
    for (;;) { const { done, value } = await l.read(); if (done) break; tout.set(value, n); n += value.length; dire(X.charge.replace("%s", Math.round(n / 1e6)).replace("%s", Math.round(o.octets / 1e6))); avancer(n / o.octets * 100); }
    if ([...new Uint8Array(await crypto.subtle.digest("SHA-256", tout))].map(b => b.toString(16).padStart(2, "0")).join("") !== o.empreinte) throw new Error("reseau");
    if (boite) await boite.put(o.adresse, new Response(tout)).catch(() => {});  // pas de place : elle se retélécharge la fois d'après
    return tout.buffer;
  }
  const taire = () => { essai++; if (ouvrier) { ouvrier.terminate(); URL.revokeObjectURL(ouvrier.js); ouvrier = null; } };
  async function ecouter() {
    taire(); const moi = essai, k = clip; k.mots = null; decouper(); un("#texte").hidden = true; un("#monter").disabled = true; un("#encore").hidden = true; dire(X.ecoute); avancer(-1);
    let pieces;
    try { pieces = await Promise.all([chercher(R.moteur.js), chercher(R.moteur.wasm), oreille()]); }
    catch (e) { if (moi === essai) { compter("st-reseau"); dire(X.reseau, 1); un("#encore").hidden = false; } return; }
    if (moi !== essai) return;
    dire(X.ecoute); avancer(-1);
    const js = URL.createObjectURL(new Blob([pieces[0]], { type: "text/javascript" })), tout = URL.createObjectURL(new Blob([pieces[0], "\n;", R.ouvrier], { type: "text/javascript" })), l = langue();
    const rate = t => { if (moi !== essai) return; taire(); compter("st-rate"); console.warn(t); dire(X.rate, 1); un("#encore").hidden = false; };
    ouvrier = new Worker(tout); ouvrier.js = js; URL.revokeObjectURL(tout); ouvrier.onerror = e => rate(e.message);
    ouvrier.onmessage = e => {
      if (moi !== essai) return;
      const [q, t] = e.data;
      if (q === -1) return rate(t);
      if (!t) { if (k.son.length > 480000) { dire(X.ecoute2.replace("%s", Math.min(99, q))); avancer(q); } return; }  // l'avance dépasse 100 sur un clip court
      taire(); avancer(null);
      const r = O.lire(t); k.langue = r.langue; O.caler(r.mots, k.son, 16000); O.crier(r.mots, k.son, 16000); k.mots = r.mots; compter("st-ok");
      if (!r.mots.length) return dire(X.muet, 1);
      dire(X.pret); un("#texte").hidden = false; un("#monter").disabled = false; decouper(); ecrire(); if (v.paused) aller(0).catch(() => {});
    };
    const souffle = { fr: "Un clip de jeu entre potes. Vas-y les gars, regarde tout ce loot ! Un C4, une roquette, un headshot, l'hélico, un raid, je l'ai one tap, il est low, push, rush, gg.", en: "A gaming clip with friends. Go go go, look at all this loot, guys! C4, rocket, headshot, heli, raid, one tap, he's low, push, rush, GG." }[l] || "";
    // Le mètre du son : le modèle entend mieux une voix ni trop basse ni saturée
    let haut = 0; for (const z of k.son) haut = Math.max(haut, Math.abs(z)); const son = k.son.map(z => z * 0.9 / haut);
    ouvrier.postMessage({ js, wasm: pieces[1], oreille: pieces[2], son, langue: l || "auto", souffle, fils: Math.max(2, Math.min(6, (navigator.hardwareConcurrency || 4) - 1)) }, [pieces[1], pieces[2], son.buffer]);
  }

  // ---- Le texte à corriger
  function ecrire() {
    let l = O.phrases(clip.mots);
    un("#phrases").replaceChildren(...l.map((p, i) => {
      const d = document.createElement("div"), b = document.createElement("button"), e = document.createElement("input"), s = document.createElement("small"), t = p[0].d;
      const doute = () => { const z = l[i].filter(m => m.p < 40 && m.t.length > 3).map(m => X.cite.replace("%s", m.t.replace(/[.,!?…]+$/, ""))); s.textContent = z.length ? X.verifier.replace("%s", z.join(", ")) : ""; s.hidden = !z.length; };
      b.type = "button"; b.textContent = horloge(t); b.setAttribute("aria-label", X.aller.replace("%s", horloge(t))); b.onclick = () => { brancher(); aller(Math.max(0, t - 0.2)).then(() => v.play()).catch(() => {}); };
      e.value = p.map(m => m.t).join(" "); e.setAttribute("aria-label", X.texte + " " + horloge(t)); e.autocomplete = "off"; e.onfocus = () => { if (v.paused) aller(t + 0.15).catch(() => {}); };
      const p0 = p; e.oninput = () => { l[i] = O.corriger(p0, e.value); clip.mots = l.flat(); doute(); decouper(); };
      doute(); d.append(b, e, s); return d;
    }));
  }
  function decouper() {
    const S = STYLES[pris("style")], mots = clip ? clip.mots || attente : demo, l = O.couper(mots, S.mots, S.signes, S.calme ? 4 : 1);
    blocs = l.map((m, i) => ({ m, d: m[0].d - 0.04, f: Math.min(l[i + 1] ? l[i + 1][0].d - 0.04 : Infinity, m[m.length - 1].f + 0.45), i })); marquer();
  }
  let bipes = [];
  const marquer = () => { bipes = un("#biper").checked && clip && clip.mots ? clip.mots.filter(m => O.gros(m.t, clip.langue)) : []; sale = true; };

  // ---- Une image
  const brume = document.createElement("canvas"); brume.width = 27; brume.height = 48;
  const couvrir = (G, w, h, l, h2, y) => { const k = Math.max(l / w, h2 / h), sl = l / k, sh = h2 / k; G.drawImage(v, (w - sl) / 2, (h - sh) / 2, sl, sh, 0, y, l, h2); };
  function former() {
    const w = v.videoWidth, h = v.videoHeight, z = clip && pris("forme") === 2 ? Math.min(1, 1920 / Math.max(w, h)) : 0;
    const a = z ? Math.round(w * z / 2) * 2 : 1080, b = z ? Math.round(h * z / 2) * 2 : 1920;
    if (a !== toile.width || b !== toile.height) { toile.width = a; toile.height = b; }
    L = a; H = b; un(".scene").style.aspectRatio = L + "/" + H; un(".scene").classList.toggle("large", L > H); sale = true;
  }
  function peindre(t) {
    const w = v.videoWidth, h = v.videoHeight;
    if (!clip || !w) {
      const d = g.createLinearGradient(0, 0, 0, H); [["#141a3c", 0], ["#5b3a78", 0.34], ["#e27a6a", 0.52], ["#ffc27d", 0.6]].forEach(z => d.addColorStop(z[1], z[0])); g.fillStyle = d; g.fillRect(0, 0, L, H);
      g.fillStyle = "#ffe9bd"; g.beginPath(); g.arc(L * 0.66, H * 0.5, 92, 0, 7); g.fill();
      [["#8a4f74", 0.52, 90, 18], ["#4b3159", 0.58, 120, 46], ["#1c1a30", 0.68, 90, 110]].forEach(([teinte, y, haut, vite], i) => {  // un paysage de jeu dessiné : trois rangs de collines qui défilent
        g.fillStyle = teinte; g.beginPath(); g.moveTo(0, H); for (let x = 0; x <= L; x += 20) { const z = (x + t * vite) / 170 + i * 9; g.lineTo(x, H * y - haut * (Math.sin(z) * 0.5 + Math.sin(z * 2.3) * 0.3 + Math.sin(z * 0.41))); } g.lineTo(L, H); g.fill();
      });
      g.fillStyle = "#fff"; for (const [x, y, a, b] of [[-3, -34, 6, 22], [-3, 12, 6, 22], [-34, -3, 22, 6], [12, -3, 22, 6]]) g.fillRect(L / 2 + x, H * 0.42 + y, a, b);
    } else if (pris("forme") === 1) {
      const B = brume.getContext("2d"), haut = Math.round(H * 0.44); couvrir(B, w, h, 27, 48, 0); g.imageSmoothingQuality = "high"; g.drawImage(brume, 0, 0, L, H); g.fillStyle = "rgba(0,0,0,.5)"; g.fillRect(0, 0, L, H); couvrir(g, w, h, L, haut, (H - haut) / 2);
    } else couvrir(g, w, h, L, H, 0);
    texte(t);
    if (film && t > v.duration - 1.6) signer();
  }
  const bond = (e, fort) => calme ? 1 : 1 + fort * Math.exp(-Math.max(0, e) * 16) * Math.cos(Math.max(0, e) * 24);  // arrive trop gros, rebondit, se pose
  function texte(t) {
    const S = STYLES[pris("style")], k = blocs.find(b => t >= b.d && t < b.f); if (!k) return;
    const u = L < H ? L / 1080 : H / 1080 * 0.8, teinte = couleur(), dernier = k.m.reduce((a, m, i) => m.d <= t + 0.04 ? i : a, 0), cacher = un("#biper").checked, parle = clip ? clip.langue : langue();
    const lignes = [[]]; let x = 0, large = 0;
    k.m.forEach((m, i) => {
      let dit = cacher && O.gros(m.t, parle) ? O.etoiles(m.t) : m.t; if (S.haut) dit = dit.replace(/[.,;:]+$/, "").toLocaleUpperCase();
      const fort = m.fort || 0; let px = S.px * u * (S.calme ? 1 : 1 + 0.6 * fort + 0.9 * fort * fort), w; g.font = S.police.replace("%s", px); w = g.measureText(dit).width;
      if (w > L * 0.8) { px *= L * 0.8 / w; w = L * 0.8; }
      if (x && x + w > L * 0.86) { lignes.push([]); x = 0; }
      lignes[lignes.length - 1].push({ m, i, dit, px, w, x }); x += w + px * (S.boite ? 0.42 : S.calme ? 0.27 : 0.33); large = Math.max(large, lignes[lignes.length - 1].reduce((a, z) => Math.max(a, z.x + z.w), 0));
    });
    const z = Math.min(1, L * 0.88 / large), pas = lignes.map(l => Math.max(...l.map(m => m.px)) * (S.boite ? 1.34 : 1.14)), tout = pas.reduce((a, b) => a + b, 0), milieu = H * [0.2, 0.5, L < H ? 0.7 : 0.84][pris("place")];
    g.save(); g.translate(L / 2, Math.max(tout * z / 2 + 20 * u, Math.min(H - tout * z / 2 - 20 * u, milieu)));
    if (S.penche) g.rotate((k.i % 2 ? 1 : -1) * 0.05);
    const s = z * (S.calme ? 1 : bond(t - k.d, 0.18)); g.scale(s, s); g.textAlign = "center"; g.textBaseline = "middle"; g.lineJoin = "round";
    if (S.calme) { g.fillStyle = "rgba(10,11,14,.72)"; g.beginPath(); g.roundRect(-large / 2 - 34 * u, -tout / 2 - 20 * u, large + 68 * u, tout + 40 * u, 26 * u); g.fill(); }
    let y = -tout / 2;
    lignes.forEach((l, n) => {
      const bout = l[l.length - 1], de = -(bout.x + bout.w) / 2;
      for (const m of l) {
        const actif = m.i === dernier, fort = m.m.fort || 0;
        g.save(); g.translate(de + m.x + m.w / 2, y + pas[n] / 2); g.font = S.police.replace("%s", m.px);
        if (!S.calme && actif) { const e = t - m.m.d, b = bond(e, 0.14 + 0.25 * fort); g.scale(b, b); const tenu = 0.35 + (m.m.f - m.m.d) * 0.7; if (fort > 0.3 && e < tenu && !calme) g.rotate(Math.sin(e * 70) * 0.05 * fort * (1 - e / tenu)); }
        if (S.boite && actif) { g.fillStyle = teinte; g.beginPath(); g.roundRect(-m.w / 2 - m.px * 0.2, -m.px * 0.6, m.w + m.px * 0.4, m.px * 1.2, m.px * 0.22); g.fill(); }
        else if (S.trait) { g.lineWidth = m.px * S.trait; g.strokeStyle = "#0a0b0e"; g.strokeText(m.dit, 0, m.px * 0.04); }
        g.fillStyle = S.calme ? (m.i <= dernier ? (actif ? teinte : "#fff") : "rgba(255,255,255,.55)") : S.boite ? (actif ? "#0e0f12" : "#fff") : S.penche ? (actif ? teinte : "#fff") : actif ? teinte : "#fff";
        g.fillText(m.dit, 0, m.px * 0.04); g.restore();
      }
      y += pas[n];
    });
    if (un("#emojis").checked && !S.calme) {
      const m = k.m.slice(0, dernier + 1).reverse().find(q => O.emoji(q.t));
      if (m) { const b = bond(t - m.d, 0.5); g.translate(0, -tout / 2 - 95 * u); g.scale(b, b); g.font = 130 * u + "px 'Apple Color Emoji','Segoe UI Emoji','Noto Color Emoji',sans-serif"; g.fillStyle = "#fff"; g.shadowColor = "rgba(255,255,255,.85)"; g.shadowBlur = 16 * u; g.fillText(O.emoji(m.t), 0, 0); }
    }
    g.restore();
  }
  function signer() {
    const u = L < H ? L / 1080 : H / 1080 * 0.8; g.font = "700 " + 38 * u + "px Inter,system-ui,sans-serif"; g.textAlign = "center"; g.textBaseline = "middle";
    const w = g.measureText(X.signe).width + 64 * u, y = H * (pris("place") === 0 ? 0.86 : 0.08); g.fillStyle = "rgba(14,15,18,.82)"; g.beginPath(); g.roundRect((L - w) / 2, y - 42 * u, w, 84 * u, 42 * u); g.fill(); g.fillStyle = "#fff"; g.fillText(X.signe, L / 2, y + 2 * u);
  }

  // ---- La boucle : dessine quand ça joue ou quand quelque chose change, rien sinon
  let depart = performance.now();
  (function battre(la) {
    const vit = clip && !v.paused, t = clip && clip.mots ? v.currentTime : (la - depart) / 1000 % ((clip ? attente : demo)[(clip ? attente : demo).length - 1].f + 1);
    if (voix) { const b = clip && clip.mots && bipes.some(m => v.currentTime > m.d - 0.09 && v.currentTime < m.f + 0.07); voix.gain.value = b ? 0 : 1; bip.gain.value = b && vit ? 0.16 : 0; }
    if (!un("#lecteur").hidden || document.hidden) { /* la vidéo finie est à l'écran, ou personne ne regarde */ }
    else if (vit || sale || !clip || !clip.mots) { sale = false; if (!calme || clip || !battre.fait) peindre(calme && !clip ? 0.5 : t); battre.fait = 1; if (vit) un("#temps").value = v.currentTime / v.duration * 1000; }
    if (film && film.pas) film.pas();
    requestAnimationFrame(battre);
  })(depart);
  v.onseeked = () => { sale = true; un("#temps").value = v.currentTime / v.duration * 1000; };
  v.onplay = v.onpause = () => { un("#jouer").textContent = v.paused ? X.jouer : X.pause; sale = true; };
  v.onended = () => { if (!film) aller(0).catch(() => {}); };
  const jouer = () => { if (!clip || film) return; brancher(); if (v.paused) v.play().catch(() => {}); else v.pause(); };
  un("#jouer").onclick = jouer; toile.onclick = jouer;
  un("#temps").oninput = e => { v.currentTime = e.target.value / 1000 * v.duration; };

  // ---- La vidéo : le clip est joué une fois d'un bout à l'autre et filmé en direct
  async function creer() {
    if (film) { film.fini = "stop"; return; }
    const type = ["video/mp4;codecs=avc1.640028,mp4a.40.2", "video/mp4;codecs=avc1.42E028,mp4a.40.2", "video/webm;codecs=vp9,opus", "video/webm", "video/mp4"].find(z => window.MediaRecorder && MediaRecorder.isTypeSupported(z));
    if (!type) return dire(X.vieux, 1);
    brancher(); v.pause(); const moi = film = { fini: "" }; let veille = null;
    un("#reglages").inert = un("#barre").inert = true; un("#changer").hidden = true; un("#monter").textContent = X.arreter; dire(X.lecture);
    try {
      await document.fonts.ready; await aller(0); peindre(0);
      if (navigator.wakeLock) veille = await navigator.wakeLock.request("screen").catch(() => null);
      const vers = c.createMediaStreamDestination(), flux = toile.captureStream(30), bouts = []; prise.connect(vers); flux.addTrack(vers.stream.getAudioTracks()[0]);
      const mag = new MediaRecorder(flux, { mimeType: type, videoBitsPerSecond: 1e7, audioBitsPerSecond: 192e3 }); mag.ondataavailable = e => { if (e.data.size) bouts.push(e.data); };
      const pose = new Promise(ok => { mag.onstop = ok; }); un(".scene").scrollIntoView({ block: "center", behavior: "smooth" });
      try {
        mag.start(); await v.play();
        await new Promise((ok, non) => { let vu = v.currentTime, la = performance.now(); moi.pas = () => {
          if (moi.fini) return non(new Error(moi.fini)); if (v.ended) return ok();
          if (v.currentTime !== vu) { vu = v.currentTime; la = performance.now(); } else if (performance.now() - la > 10000) return non(new Error("bloque"));
          dire(X.creation.replace("%s", Math.ceil(v.duration - v.currentTime))); avancer(v.currentTime / v.duration * 100);
        }; });
      } finally { moi.pas = null; if (mag.state !== "inactive") mag.stop(); await pose; prise.disconnect(vers); flux.getTracks().forEach(z => z.stop()); v.pause(); }
      moi.fait = new Blob(bouts, { type: type.split(";")[0] }); const l = un("#lecteur"), a = un("#garder");
      l.src = a.href = URL.createObjectURL(moi.fait); a.download = "visxeur-" + (location.pathname.includes("captions") ? "captions" : "sous-titres") + (type.includes("mp4") ? ".mp4" : ".webm");
      l.hidden = false; toile.hidden = un("#monter").hidden = un("#barre").hidden = true; a.hidden = un("#refaire").hidden = false; dire(""); avancer(null); a.focus(); compter("st-video");
    } catch (e) { film = null; un("#reglages").inert = un("#barre").inert = false; un("#changer").hidden = false; dire({ stop: "", quitte: X.quitte }[e.message] ?? X.vieux, e.message !== "stop"); avancer(null); sale = true; }
    un("#monter").textContent = X.creer; if (veille) veille.release();
  }
  un("#monter").onclick = creer;
  document.addEventListener("visibilitychange", () => { if (document.hidden && film && !film.fait) film.fini = "quitte"; });
  un("#refaire").onclick = () => {
    const l = un("#lecteur"); l.pause(); URL.revokeObjectURL(l.src); l.removeAttribute("src"); l.hidden = true; toile.hidden = false; film = null;
    un("#reglages").inert = un("#barre").inert = false; un("#garder").hidden = un("#refaire").hidden = true; un("#monter").hidden = un("#barre").hidden = un("#changer").hidden = false; dire(X.pret); aller(0).catch(() => {});
  };
  un("#garder").onclick = async e => {  // sur un téléphone, la feuille de partage ; sur un PC, le fichier
    const f = new File([film.fait], un("#garder").download, { type: film.fait.type });
    if (!matchMedia("(pointer: coarse)").matches || !navigator.canShare || !navigator.canShare({ files: [f] })) return;
    e.preventDefault(); try { await navigator.share({ files: [f] }); } catch (x) { if (x.name !== "AbortError") { const a = document.createElement("a"); a.href = un("#garder").href; a.download = f.name; a.click(); } }
  };

  // ---- Les réglages
  for (const nom of ["style", "couleur", "place", "forme", "parle"]) document.querySelectorAll('input[name="' + nom + '"]').forEach(i => { i.onchange = () => { if (nom === "forme") former(); if (nom === "parle" && clip) return ecouter(); decouper(); }; });
  un("#biper").onchange = un("#emojis").onchange = marquer;
  un("#fichiers").onchange = e => { ouvrir(e.target.files[0]); e.target.value = ""; };
  un("#changer").onclick = () => { brancher(); un("#fichiers").click(); }; un("#encore").onclick = () => { if (clip) ecouter(); };
  addEventListener("dragover", e => { e.preventDefault(); un("#depot").classList.add("dessus"); });
  addEventListener("dragleave", e => { if (!e.relatedTarget) un("#depot").classList.remove("dessus"); });
  addEventListener("drop", e => { e.preventDefault(); un("#depot").classList.remove("dessus"); ouvrir(e.dataTransfer.files[0]); });
  decouper(); document.fonts.load("900 40px Inter").then(() => { sale = true; }); document.fonts.load("400 40px Bangers").then(() => { sale = true; });
  window.vxSousTitresTest = { etat: () => ({ clip, film, essai, blocs, bipes, dit: un("#dit").textContent, t: v.currentTime }), aller: async t => { await aller(t); peindre(t); } };  // pour les essais
}

const VX_CSS_ST = [
  ".table .scene{margin:0 auto;width:auto;max-width:100%;height:min(640px,calc(100vh - 220px));aspect-ratio:9/16;cursor:pointer}.table .scene.large{width:100%;height:auto}.moniteur .suite{margin-top:14px}.moniteur #changer{flex:1 0 100%}.moniteur{position:sticky;top:20px}.table:has(.large){grid-template-columns:minmax(0,1fr)}.table:has(.large) .moniteur{position:static;max-width:860px}",
  ".barre{display:flex;gap:14px;align-items:center;margin-top:12px}.barre button{min-width:88px;height:44px;border-radius:12px;background:var(--creux);font-weight:600}.barre input{flex:1;min-width:0;height:44px;margin:0;accent-color:var(--a)}.barre[inert]{opacity:.4}",
  "#depot{min-height:250px;margin-bottom:28px}#dit{margin:14px 0 0;min-height:0;font-weight:600}#dit:empty{display:none}#encore{height:48px;margin-top:14px;padding:0 24px;border-radius:14px;background:var(--a);color:#101114;font-weight:700}progress{display:block;width:100%;height:8px;margin-top:12px;border:0;border-radius:8px;overflow:hidden;background:var(--creux);accent-color:var(--a)}progress::-webkit-progress-bar{background:var(--creux)}progress::-webkit-progress-value{background:var(--a);transition:width .3s}progress::-moz-progress-bar{background:var(--a)}",
  "#reglages{grid-template-columns:repeat(2,minmax(0,1fr));gap:20px 24px}#reglages>:is(:first-child,section,.ouis){grid-column:1/-1}",
  ".teintes label span{height:44px}.teintes label span:before{content:\"\";width:22px;height:22px;border-radius:50%;background:var(--c)}.teintes input:checked+span{background:#3a3f4a}",
  ".ouis{display:flex;flex-wrap:wrap;gap:12px 28px}.oui{display:flex;align-items:center;gap:10px;min-height:44px;font-weight:600;cursor:pointer}.oui input{width:22px;height:22px;margin:0;accent-color:var(--a)}",
  "#texte h2{margin:14px 0 4px}#texte .note{margin:0 0 14px}#phrases{display:grid;gap:8px}#phrases div{display:grid;grid-template-columns:64px minmax(0,1fr);gap:0 8px}#phrases button{height:48px;border-radius:12px;background:var(--creux);color:var(--d);font-weight:600;font-variant-numeric:tabular-nums}#phrases button:hover{color:var(--t)}#phrases input{height:48px;min-width:0;padding:0 16px;border:0;border-radius:12px;background:var(--creux);font-weight:500}#phrases small{grid-column:2;padding:4px 16px 6px;color:#ffc857;font-size:14px}",
  ".suite{flex-wrap:wrap}#monter,#garder{flex:1 0 auto}",
  "@media(max-width:860px){.moniteur{display:contents}.barre,#dit,#encore,progress{margin:-10px 0 0}.moniteur .suite{order:1;position:sticky;bottom:12px;z-index:2;margin:0}.moniteur .suite:has(#monter:disabled){position:static}.moniteur #changer{flex:1 0 auto}.table .scene{height:min(50vh,480px);width:auto;max-width:100%}.table:has(#depot:not([hidden])) .scene{height:30vh}.table .scene.large{height:auto;width:100%}#depot{min-height:220px}main:has(#depot[hidden]) h1,main:has(#depot[hidden]) .intro{display:none}}@media(max-width:560px){#reglages{grid-template-columns:minmax(0,1fr)}#reglages[inert]{display:none}}",
].join("");
