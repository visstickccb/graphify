// Page « Qui fait laguer ton jeu ? » : /visxeur/coupable et /visxeur/culprit. De vraies mesures dans le navigateur, six suspects, un coupable

// Les calculs, sans page : testés dans Node, utilisés dans le navigateur
function vxCoupable() {
  const NET = 0, PROG = 1, PUCE = 2, PILE = 3, ECRAN = 4, CHAUD = 5;
  // Les allers-retours vers le serveur, en ms (null : pas revenu). Une coupure : une attente assez longue pour se voir en jeu
  function reseau(l) {
    const v = l.filter(x => x !== null).sort((a, b) => a - b); if (v.length < 10) return null;
    const m = v[v.length >> 1];
    return { milieu: Math.round(m), coupures: l.filter(x => x === null || x > Math.max(m * 2.5, m + 80)).length };
  }
  // Le même petit calcul, refait des centaines de fois : quand un autre programme prend sa place, il dure bien plus longtemps. charges : ce que le navigateur dit du processeur, s'il le dit
  function processeur(durees, charges) {
    const v = durees.slice().sort((a, b) => a - b), base = v[Math.floor(v.length * .2)], c = charges.filter(x => x === "serious" || x === "critical").length;
    return { bloque: durees.filter(d => d > base * 2.5 + 1).length / durees.length || 0, charge: charges.length > 3 ? c / charges.length : 0 };
  }
  // Le nom que le navigateur donne à la carte graphique : soft (aucune), petite (celle du processeur), vraie
  function puce(s) {
    if (!s) return null;
    const nom = s.replace(/^ANGLE \([^,]*, /, "").replace(/,? ?(or similar|Direct3D|OpenGL|\(0x).*$/, "").replace(/\((R|TM)\)/gi, "").replace(/\s+/g, " ").trim();
    const type = /swiftshader|llvmpipe|softpipe|basic render|software/i.test(s) ? "soft" : /nvidia|geforce|apple/i.test(nom) ? "vraie" : /radeon/i.test(nom) ? (/graphics|\b\d{3}m\b/i.test(nom) ? "petite" : "vraie") : /intel/i.test(nom) ? (/\b[ab]\d{3}/i.test(nom) ? "vraie" : "petite") : null;
    return type && { type, nom };
  }
  // r : quoi (0 se fige, 1 se téléporte, 2 lent tout le temps, 3 devient lent), fil (0 Wi-Fi, 1 câble), ou (0 fixe, 1 portable). m : les mesures, null quand il n'y en a pas
  // Ce qui a été vu passe devant ce qu'on devine, sauf quand ça n'explique pas ce que le joueur décrit
  function juger(r, m) {
    const l = [0, 0, 0, 0, 0, 0].map((_, i) => ({ i, note: 0, vu: false, net: null })), q = r.quoi;
    const doute = (i, v) => { l[i].note = Math.max(l[i].note, v); }, vu = (i, v) => { l[i].vu = true; doute(i, v + .5); }, propre = (i, v) => { l[i].net = v; if (v) l[i].note *= .7; };
    doute(NET, [.35, .7, .1, .1][q] + (r.fil ? 0 : .15)); doute(PROG, [.55, .1, .4, .4][q]); doute(CHAUD, [.2, 0, .25, .8][q] + r.ou * .1);
    if (m.net) { const mal = m.net.coupures > 2 || m.net.milieu > 90; propre(NET, !m.net.coupures && !mal); if (mal) vu(NET, [.9, 1, .1, .1][q]); }
    if (m.cpu) { const mal = m.cpu.bloque > .12 || m.cpu.charge > .5; propre(PROG, m.cpu.bloque < .04 && m.cpu.charge < .2); if (mal) vu(PROG, [1, .3, .9, .9][q]); }
    if (m.puce) { propre(PUCE, m.puce.type === "vraie"); if (m.puce.type === "soft") vu(PUCE, [.7, .3, 1.1, .7][q]); if (m.puce.type === "petite") doute(PUCE, [.4, 0, r.ou ? .6 : .8, .35][q]); }
    if (m.pile !== null) { propre(PILE, !m.pile); if (m.pile) vu(PILE, [.6, .1, 1, .95][q]); }
    if (m.hz) { propre(ECRAN, m.hz > 66); if (m.hz <= 66) doute(ECRAN, [.1, .05, .5, .05][q]); }
    return l.sort((a, b) => b.note - a.note);
  }
  return { reseau, processeur, puce, juger };
}

const VX_COUPABLE = {
  titre: ["Pourquoi mon jeu lague ? Trouve le coupable en 30 secondes · Visxeur", "Why is my game lagging? Find the culprit in 30 seconds · Visxeur"],
  resume: ["Six suspects, 3 questions et un vrai test de ta connexion, de ton processeur et de ta carte graphique. Gratuit, sans rien installer.", "Six suspects, 3 questions and a real test of your connection, processor and graphics card. Free, nothing to install."],
  h1: ["Qui fait laguer ton jeu ?", "Who’s making your game lag?"], intro: ["Six suspects, 3 questions, 20 secondes de test. Ferme ton jeu et laisse le reste ouvert : c'est là qu'il se cache.", "Six suspects, 3 questions, a 20-second test. Close your game and leave everything else open: that’s where it hides."],
  apercu: [["C'est le Wi-Fi qui fait laguer mon jeu. Et toi ?", "Un programme caché fait laguer mon jeu. Et toi ?", "Ma puce graphique fait laguer mon jeu. Et toi ?", "Ma batterie fait laguer mon jeu. Et toi ?", "Mon écran bride mon jeu. Et toi ?", "C'est la chaleur qui fait laguer mon jeu. Et toi ?"], ["My Wi-Fi is making my game lag. What about you?", "A hidden program is making my game lag. What about you?", "My graphics chip is making my game lag. What about you?", "My battery is making my game lag. What about you?", "My screen is holding my game back. What about you?", "Heat is making my game lag. What about you?"]],
  scene: ["Six suspects alignés contre un mur : la box, un programme masqué, une carte graphique, une batterie, un écran et une flamme", "Six suspects lined up against a wall: the router, a masked program, a graphics card, a battery, a screen and a flame"],
  questions: [[["Que fait ton jeu ?", ["Il se fige, puis repart", "Je me téléporte, mes tirs ne comptent pas", "Il est lent tout le temps", "Il va bien, puis il devient lent"]], ["Ton PC est relié à la box…", ["En Wi-Fi", "Avec un câble"]], ["Tu joues sur…", ["Un PC fixe", "Un PC portable"]]],
    [["What does your game do?", ["It freezes, then carries on", "I teleport, my shots don’t count", "It’s slow all the time", "It’s fine, then it gets slow"]], ["Your PC is connected to the router…", ["By Wi-Fi", "With a cable"]], ["You play on…", ["A desktop PC", "A laptop"]]]],
  noms: [[["Le Wi-Fi", "La connexion"], "Le programme caché", "La petite puce", "La batterie", "L'écran à 60", "La chaleur"], [["The Wi-Fi", "The connection"], "The hidden program", "The tiny chip", "The battery", "The 60 Hz screen", "The heat"]],
  interroge: ["On interroge %s", "Questioning %s"],
  dire: [{ ms: "%s ms pour l'aller-retour", coupures: "%s ms, %c coupures", calme: "le processeur est calme", bloque: "le processeur est bloqué par moments", puce: "ton navigateur utilise %s", aucune: "ton navigateur ne trouve aucune carte graphique", pile: "tu joues sur batterie", secteur: "le courant arrive bien", hz: "%s images par seconde", chaud: "elle ne se mesure pas d'ici, on verra avec tes réponses", rien: "ton navigateur ne veut rien dire" },
    { ms: "%s ms there and back", coupures: "%s ms, %c drops", calme: "the processor is calm", bloque: "the processor gets blocked now and then", puce: "your browser uses %s", aucune: "your browser can’t find a graphics card", pile: "you’re running on battery", secteur: "plugged in, all good", hz: "%s frames per second", chaud: "it can’t be measured from here, your answers will tell", rien: "your browser won’t say" }],
  fait: ["Pris sur le fait", "Caught red-handed"], doute: ["Suspect numéro 1", "Prime suspect"],
  preuves: [{ coupures: "Ta connexion a coupé %s fois en 20 secondes.", loin: "%s ms pour faire l'aller-retour : tout arrive trop tard.", net: ["On ne l'a pas vu couper en 20 secondes. En Wi-Fi, ça arrive souvent en pleine partie.", "On ne l'a pas vue couper en 20 secondes. Elle peut le faire quand quelqu'un télécharge chez toi."], bloque: "Tu ne joues même pas, et un programme bloque déjà ton processeur.", prog: "Rien vu en 20 secondes. Celui-là sort quand tu joues : un antivirus, une mise à jour, un enregistrement.", soft: "Ton navigateur n'a trouvé aucune carte graphique : son pilote manque sûrement.", petite: "Ton navigateur tourne sur %s, la puce du processeur. Ton jeu aussi, peut-être.", pile: "Ton PC n'est pas branché : il se bride pour économiser.", hz: "Ton écran affiche %s images par seconde, pas une de plus.", chaud: "On ne peut pas la mesurer d'ici. Mais un jeu qui ralentit au bout d'un moment, c'est presque toujours elle." },
    { coupures: "Your connection dropped %s times in 20 seconds.", loin: "%s ms there and back: everything arrives too late.", net: ["We didn’t see it drop in 20 seconds. On Wi-Fi, it often happens mid-game.", "We didn’t see it drop in 20 seconds. It can when someone at home is downloading."], bloque: "You’re not even playing, and a program is already blocking your processor.", prog: "Nothing in 20 seconds. This one comes out when you play: an antivirus, an update, a recording.", soft: "Your browser found no graphics card: its driver is probably missing.", petite: "Your browser runs on %s, the processor’s own chip. Your game might too.", pile: "Your PC isn’t plugged in: it slows itself down to save power.", hz: "Your screen shows %s frames per second, not one more.", chaud: "It can’t be measured from here. But a game that slows down after a while is almost always heat." }],
  quoi: ["Quoi faire", "What to do"],
  gestes: [{
    net: [["Branche ton PC à la box avec un câble. C'est ce qui change le plus.", "Pas possible ? Prends le Wi-Fi 5 GHz et rapproche la box.", "Coupe les téléchargements de la maison pendant que tu joues."], ["Débranche la box 30 secondes, puis rebranche-la.", "Coupe les téléchargements de la maison pendant que tu joues.", "Essaie un autre câble, et une autre prise derrière la box."]],
    prog: ["Appuie sur Ctrl + Maj + Échap, puis clique sur « Processeur » pour trier.", "Ferme ce qui est en haut de la liste et qui ne te sert pas.", "Onglet « Démarrage » : désactive ce qui s'ouvre tout seul avec le PC."],
    soft: ["Installe le pilote de ta carte depuis le site de NVIDIA, d'AMD ou d'Intel.", "Dans ton navigateur : Paramètres, Système, active l'accélération graphique.", "Redémarre le PC et refais ce test."],
    petite: [["Tu as une carte NVIDIA ou AMD ? Branche l'écran dessus, pas sur la carte mère.", "Dans Windows : Paramètres, Système, Affichage, Graphiques. Prends ton jeu, puis « Hautes performances ».", "Pas de carte ? Baisse la résolution du jeu : c'est ce qui soulage le plus."], ["Dans Windows : Paramètres, Système, Affichage, Graphiques. Prends ton jeu, puis « Hautes performances ».", "Laisse le chargeur branché quand tu joues.", "Pas d'autre carte ? Baisse la résolution du jeu : c'est ce qui soulage le plus."]],
    pile: ["Branche le chargeur du PC, pas un petit chargeur de téléphone.", "Dans Windows : Paramètres, Système, Alimentation, puis « Meilleures performances ».", "Coupe l'économiseur de batterie."],
    ecran: ["La boîte de ton écran dit plus ? Windows est sûrement resté à 60.", "Dans Windows : Paramètres, Système, Affichage, Affichage avancé. Prends le plus grand chiffre.", "Refais ce test."],
    chaud: [["PC éteint, dépoussière les grilles et les ventilateurs.", "Laisse de la place autour du boîtier.", "Dans le jeu, limite les images par seconde à ce que ton écran affiche."], ["Pose-le sur une table, jamais sur le lit.", "PC éteint, dépoussière les grilles.", "Dans le jeu, limite les images par seconde à ce que ton écran affiche."]] },
  { net: [["Connect your PC to the router with a cable. Nothing changes more.", "Can’t? Use 5 GHz Wi-Fi and move the router closer.", "Stop the downloads at home while you play."], ["Unplug the router for 30 seconds, then plug it back in.", "Stop the downloads at home while you play.", "Try another cable, and another port on the router."]],
    prog: ["Press Ctrl + Shift + Esc, then click “CPU” to sort.", "Close whatever is at the top of the list that you don’t need.", "“Startup” tab: disable what opens by itself with the PC."],
    soft: ["Install your card’s driver from the NVIDIA, AMD or Intel website.", "In your browser: Settings, System, turn graphics acceleration on.", "Restart the PC and run this test again."],
    petite: [["Got an NVIDIA or AMD card? Plug the screen into it, not into the motherboard.", "In Windows: Settings, System, Display, Graphics. Pick your game, then “High performance”.", "No card? Lower the game’s resolution: nothing helps more."], ["In Windows: Settings, System, Display, Graphics. Pick your game, then “High performance”.", "Keep the charger plugged in when you play.", "No other card? Lower the game’s resolution: nothing helps more."]],
    pile: ["Plug in the PC’s charger, not a small phone charger.", "In Windows: Settings, System, Power, then “Best performance”.", "Turn battery saver off."],
    ecran: ["Your screen’s box says more? Windows probably stayed at 60.", "In Windows: Settings, System, Display, Advanced display. Take the highest number.", "Run this test again."],
    chaud: [["With the PC off, clean the dust from the grilles and fans.", "Leave some space around the case.", "In the game, cap the frames per second to what your screen shows."], ["Put it on a table, never on the bed.", "With the PC off, clean the dust from the grilles.", "In the game, cap the frames per second to what your screen shows."]] }],
  autres: ["Les cinq autres", "The other five"], innocent: ["Innocent", "Innocent"], surveiller: ["À surveiller", "Keep an eye on it"], silence: ["Pas testé", "Not tested"],
  image: ["Avoir l'image", "Get the picture"], envoyer: ["Envoyer à un pote", "Send to a friend"], refaire: ["Refaire", "Start over"], copie: ["Lien copié", "Link copied"], tien: ["Et le tien, c'est qui ?", "Who’s making yours lag?"],
  tel: ["Sur un téléphone, on ne peut interroger que ta connexion. Pour les six, ouvre cette page sur le PC où tu joues.", "On a phone, only your connection can be questioned. For all six, open this page on the PC you play on."], telEnvoi: ["M'envoyer le lien", "Send me the link"],
  optic: ["Il se cache pendant la partie ?", "Hiding while you play?"], optic2: ["VX Optic surveille ton PC pendant que tu joues. À la fin, il te donne le nom du programme ou de la coupure. Gratuit, pour Windows.", "VX Optic watches your PC while you play. At the end, it names the program or the drop. Free, for Windows."], avoir: ["Télécharger VX Optic", "Download VX Optic"],
  aide: [[
    ["Mon jeu lague alors que j'ai un bon PC, pourquoi ?", "Un bon PC ne protège ni d'une connexion qui coupe, ni d'une mise à jour qui part en pleine partie, ni d'un écran branché au mauvais endroit. C'est ce que ce test regarde."],
    ["C'est mon PC ou ma connexion ?", "Si l'image se fige ou saccade, c'est plutôt le PC. Si l'image reste fluide mais que les joueurs se téléportent et que tes tirs ne comptent pas, c'est la connexion."],
    ["Que fait le test sur mon PC ?", "Il envoie une petite question à notre serveur cinq fois par seconde, refait le même calcul pour voir si on lui prend sa place, et lit ce que ton navigateur dit de ta carte et de ton écran. Rien n'est enregistré ni envoyé."],
    ["Il n'a rien trouvé, et maintenant ?", "Un navigateur ne voit pas les noms de tes programmes, et il ne voit rien pendant que tu joues. Commence par le suspect numéro 1, puis passe au suivant de la liste."],
  ], [
    ["Why does my game lag when I have a good PC?", "A good PC won’t save you from a connection that drops, an update that starts mid-game, or a screen plugged into the wrong port. That’s what this test looks at."],
    ["Is it my PC or my connection?", "If the picture freezes or stutters, it’s probably the PC. If the picture stays smooth but players teleport and your shots don’t count, it’s the connection."],
    ["What does the test do on my PC?", "It sends our server a tiny question five times a second, repeats the same calculation to see if something takes its place, and reads what your browser says about your card and screen. Nothing is saved or sent."],
    ["It found nothing. Now what?", "A browser can’t see the names of your programs, and it sees nothing while you play. Start with the prime suspect, then move down the list."],
  ]],
};
const VX_COUPABLE_ADRESSES = ["/visxeur/coupable", "/visxeur/culprit"];

async function vxCoupablePage(env, request, url) {
  const en = url.pathname === VX_COUPABLE_ADRESSES[0] ? 0 : 1, x = {}, c = url.searchParams.get("c");
  for (const k in VX_COUPABLE) x[k] = JSON.parse(JSON.stringify(VX_COUPABLE[k][en]).replace(/ ([?!:;»])/g, "\u00a0$1").replace(/« /g, "«\u00a0")); // jamais un « ? » seul au début d'une ligne
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "coupable");
  const adresses = VX_COUPABLE_ADRESSES.map(p => env.URL_BOT + p);
  const dit = Object.fromEntries(["questions", "noms", "interroge", "dire", "fait", "doute", "preuves", "gestes", "innocent", "surveiller", "silence", "copie", "tien", "apercu"].map(k => [k, x[k]]));
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">' +
    "<title>" + x.titre + "</title>" + vxApercu(/^[0-5]$/.test(c || "") ? x.apercu[c] : x.h1, x.resume, adresses[en]) +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700;900&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_COUPABLE + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + '" hreflang="' + ["en", "fr"][en] + '">' + VX_RAID.langue[en] + '</a><a href="/visxeur/' + ["setup", "setup-test"][en] + '">Setup</a><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + VX_RAID.telecharger[en] + "</a></nav></header>" +
    "<main><h1>" + x.h1 + '</h1><p class="intro">' + x.intro + '</p><p id="tel" hidden>' + x.tel + ' <button type="button" id="telenvoi">' + x.telEnvoi + "</button></p>" +
    '<div id="affaire"><canvas id="scene" width="1080" height="610" role="img" aria-label="' + x.scene + '"></canvas><div id="barre" hidden><i></i></div><section id="question" aria-live="polite"><h2></h2><p id="lu"></p><div></div></section>' +
    '<section id="verdict" hidden tabindex="-1"><div><p id="comment"></p><h2 id="nom"></h2><p id="preuve"></p><div class="liens"><button type="button" id="image">' + x.image + '</button><button type="button" id="envoyer">' + x.envoyer + '</button><button type="button" id="refaire">' + x.refaire + "</button></div></div><div><h3>" + x.quoi + '</h3><ol id="gestes"></ol></div></section></div>' +
    '<section id="autres" hidden><h2>' + x.autres + "</h2><ul></ul></section>" +
    '<section class="optic"><div><h2>' + x.optic + "</h2><p>" + x.optic2 + '</p></div><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + x.avoir + "</a></section>" +
    '<section class="aide">' + x.aide.map(q => "<h3>" + q[0] + "</h3><p>" + q[1] + "</p>").join("") + "</section>" + vxAutres(en, "coupable") + "</main>" +
    "<script>(" + vxCoupableJeu + ")((" + vxCoupable + ")(),(" + vxSetup + ")()," + JSON.stringify({ dit, page: adresses[en], court: VX_COURT }).replace(/</g, "\\u003c") + ")</script></body></html>",
  { headers: Object.assign({}, VX_ENTETES_DL, { "Content-Security-Policy": VX_ENTETES_DL["Content-Security-Policy"] + "; worker-src blob:" }) });
}

function vxCoupableJeu(calcul, ecran, R) {
  "use strict";
  const un = s => document.querySelector(s), ecrire = (s, t) => { const e = un(s); if (e.textContent !== t) e.textContent = t; }, X = R.dit, toile = un("#scene"), calme = matchMedia("(prefers-reduced-motion: reduce)").matches, doigt = !matchMedia("(any-pointer: fine)").matches, tel = doigt && Math.min(screen.width, screen.height) < 600;
  const NOIR = "#14151a", MUR = "#ffd23f", TAU = 2 * Math.PI, W = 1080, DUREE = 20000; let G = toile.getContext("2d");
  const seuil = (v, a, b) => Math.max(0, Math.min(1, (v - a) / (b - a))), doux = x => x * x * (3 - 2 * x), sort = x => 1 - (1 - x) ** 3;
  const boite = (x, y, l, h, r, f, e) => { G.beginPath(); G.roundRect(x, y, l, h, r); G.fillStyle = f; G.fill(); if (e) { G.lineWidth = e; G.strokeStyle = NOIR; G.stroke(); } };
  const rond = (x, y, r, f, e) => { G.beginPath(); G.arc(x, y, r, 0, TAU); G.fillStyle = f; G.fill(); if (e) { G.lineWidth = e; G.strokeStyle = NOIR; G.stroke(); } };
  const trait = (p, e, f) => { G.beginPath(); p.forEach((a, i) => i ? G.lineTo(a[0], a[1]) : G.moveTo(a[0], a[1])); G.lineCap = G.lineJoin = "round"; G.lineWidth = e; G.strokeStyle = f; G.stroke(); };
  const texte = (s, x, y, t, f, max, gras, al) => { G.textAlign = al || "center"; G.fillStyle = f; const p = v => { G.font = (gras || 900) + " " + v + "px Inter,system-ui,sans-serif"; }; p(t); const l = G.measureText(s).width; if (l > max) p(t * max / l); G.fillText(s, x, y); };

  // Une police trop petite puis agrandie a des lettres mal espacées dans Safari : on fait l'inverse
  const petit = (s, x, y, t, max) => { G.save(); G.translate(x, y); G.scale(.05, .05); texte(s, 0, 0, t * 20, "#fff", max * 20); G.restore(); };

  // ---- Les six : pieds en (x, y), dessinés sur 100 de haut puis agrandis
  const TAILLE = [222, 252, 226, 268, 252, 264], COULEUR = ["#ffffff", "#8b5cff", "#19b36b", "#ff5a4f", "#3d7bff", "#ff6a2b"], YEUX = [[11, -58, 7.5], [12, -61, 7], [18, -57, 8], [9, -70, 7], [13, -66, 7.5], [10, -48, 7.5]], EPAULE = [30, 30, 36, 22, 36, 24];
  function suspect(i, x, y, k, o) {
    const t = o.t + i * 1.7, pas = o.marche ? Math.sin(t * 11) : 0, [rx, ry] = o.regard || [0, 0], c = COULEUR[i], cligne = o.dort ? .12 : (t * .37 + i * .31) % 1 < .035 ? .1 : 1;
    G.save(); G.translate(x, y); G.scale(k / 100, k / 100);
    G.fillStyle = "rgba(0,0,0,.28)"; G.beginPath(); G.ellipse(0, 0, 30, 4, 0, 0, TAU); G.fill();
    const membre = p => { trait(p, 8.6, NOIR); trait(p, 5, c); };
    for (const s of [-1, 1]) { const a = s * pas; membre([[s * 10, -34], [s * 11 + a * 5, -4 - Math.max(0, a) * 7]]); boite(s * 11 + a * 5 - 7 + s * 1.5, -7 - Math.max(0, a) * 7, 14, 7, 3, NOIR); }
    G.translate(0, o.marche ? -Math.abs(Math.cos(t * 11)) * 3 : calme ? 0 : Math.sin(t * 2.3) * .8); G.rotate((o.marche ? pas * .05 : 0) + (o.penche || 0));
    const bras = o.pancarte ? null : o.marche ? [pas * 9, -pas * 9] : [0, 0];
    if (bras) [-1, 1].forEach((s, j) => membre([[s * EPAULE[i], -50], [s * (EPAULE[i] + 7), -40 + Math.abs(bras[j]) * .3], [s * (EPAULE[i] + 4) + bras[j] * .6, -29]]));
    if (i === 0) {
      for (const s of [-1, 1]) { trait([[s * 18, -76], [s * 25, -101]], 6.6, NOIR); trait([[s * 18, -76], [s * 25, -101]], 3, "#b9bfcd"); rond(s * 25, -102, 3.6, "#ff5a4f", 2.2); }
      for (let j = 0; j < 3; j++) { G.globalAlpha = (t * 2.2 % 4) > j + 1 ? 1 : .18; G.beginPath(); G.arc(0, -84, 5 + j * 6, -2.3, -.84); G.lineWidth = 3; G.strokeStyle = NOIR; G.stroke(); } G.globalAlpha = 1;
      boite(-31, -80, 62, 49, 10, c, 3); for (let j = 0; j < 4; j++) rond(-12 + j * 8, -37, 1.9, (t * 3 + j * 1.3) % 2 < 1.1 ? ["#19b36b", "#19b36b", "#ffb02e", "#ff5a4f"][j] : "#cfd4e0");
    }
    if (i === 1) { boite(-31, -88, 62, 57, 6, c, 3); G.save(); G.beginPath(); G.roundRect(-29.5, -86.5, 59, 54, 5); G.clip(); G.fillStyle = "#4a2bb0"; G.fillRect(-31, -88, 62, 13); G.restore(); trait([[-29, -75], [29, -75]], 2, NOIR); for (const [a, f] of [[24, "#ff5a4f"], [16.5, "#fff"], [9, "#fff"]]) rond(a, -81, 2.3, f); trait([[31, -61], [40, -66 + Math.sin(t * 4) * 2]], 4, NOIR); trait([[31, -61], [40, -57 + Math.sin(t * 4 + 1) * 2]], 4, NOIR); boite(-31, -69, 62, 16, 3, NOIR); }
    if (i === 2) { boite(-43, -84, 6, 60, 1.5, "#b9bfcd", 2.6); boite(-38, -80, 78, 47, 5, c, 3); boite(-22, -33, 30, 6, 1, "#ffb02e", 2.2); trait([[34, -74], [34, -40]], 2, "#0d7a48"); }
    if (i === 3) { boite(-9, -101, 18, 9, 2.5, "#b9bfcd", 2.8); boite(-23, -94, 46, 64, 8, "#fff", 3); G.save(); G.beginPath(); G.roundRect(-21, -92, 42, 60, 6.5); G.clip(); const n = 13 + Math.sin(t * 3) * 1.2; G.fillStyle = c; G.fillRect(-23, -32 - n, 46, n + 4); G.restore(); }
    if (i === 4) { boite(-5, -46, 10, 14, 1, "#3a3e4b", 2.6); boite(-18, -36, 36, 6, 3, "#3a3e4b", 2.6); boite(-38, -91, 76, 50, 6, NOIR, 3); boite(-33, -86, 66, 40, 2.5, c); petit("60", 24, -74, 9, 30); }
    if (i === 5) {
      const f = (e, l, h, d) => { G.beginPath(); G.moveTo(0, -30); G.bezierCurveTo(-l * 1.5, -30, -l * 1.35, -58, -l * .62, -72); G.quadraticCurveTo(-l * .55, -62, -l * .3, -61); G.quadraticCurveTo(-l * .35, -86, d + l * .1, -h); G.quadraticCurveTo(l * .1, -80, l * .55, -70); G.quadraticCurveTo(l * .7, -76, l * .62, -84); G.bezierCurveTo(l * 1.45, -62, l * 1.5, -30, 0, -30); G.fillStyle = e; G.fill(); };
      const d = Math.sin(t * 5) * 3; f(c, 23, 108, d); G.lineWidth = 3; G.strokeStyle = NOIR; G.lineJoin = "round"; G.stroke(); G.save(); G.translate(0, -31); G.scale(.6, .55); G.translate(0, 31); f("#ffc93c", 23, 104, -d); G.restore();
    }
    const [e, ye, r] = YEUX[i];
    for (const s of [-1, 1]) {
      const cx = s * e;
      if (i === 2) { rond(cx, ye, 15, "#0d7a48", 2.6); G.save(); G.translate(cx, ye); G.rotate(t * (o.pancarte ? 9 : 3) * s); for (let j = 0; j < 7; j++) { G.rotate(TAU / 7); trait([[4, 0], [11, 3.5]], 3, "#7be3b0"); } G.restore(); }
      G.beginPath(); G.ellipse(cx, ye, r, r * cligne, 0, 0, TAU); G.fillStyle = "#fff"; G.fill(); G.lineWidth = 2.4; G.strokeStyle = NOIR; G.stroke();
      if (cligne > .5) rond(cx + rx * r * .45, ye + ry * r * .45, r * .46, NOIR);
      if (i === 3 && cligne > .5) { G.save(); G.beginPath(); G.ellipse(cx, ye, r + .6, r + .6, 0, 0, TAU); G.clip(); G.fillStyle = "#cfd4e0"; G.fillRect(cx - r - 1, ye - r - 1, 2 * r + 2, r * .95); G.restore(); trait([[cx - r, ye - 1], [cx + r, ye - 1]], 2, NOIR); }
      if (o.fache) trait([[cx - s * r * .9, ye - r * .75], [cx + s * r * .95, ye - r * 1.5]], 3.4, NOIR);
    }
    const yb = ye + [14, 21, 0, 15, 14, 12][i], h = o.humeur || 0;
    if (i !== 2) { G.beginPath(); if (h < 0) G.arc(0, yb + 5, 5.5, Math.PI + .45, -.45); else if (h > 0) G.arc(0, yb - 4, 5.5, .45, Math.PI - .45); else { G.moveTo(-4.5, yb); G.lineTo(4.5, yb); } G.lineWidth = 2.6; G.lineCap = "round"; G.strokeStyle = NOIR; G.stroke(); }
    if (o.sueur) for (let j = 0; j < 2; j++) { const q = (t * .8 + j * .5) % 1, a = (EPAULE[i] - 2) * (j ? 1 : -1); G.globalAlpha = 1 - q; G.beginPath(); G.moveTo(a, -88 + q * 26); G.quadraticCurveTo(a + 5, -80 + q * 26, a, -78 + q * 26); G.quadraticCurveTo(a - 5, -80 + q * 26, a, -88 + q * 26); G.fillStyle = "#4db8ff"; G.fill(); G.lineWidth = 1.6; G.strokeStyle = NOIR; G.stroke(); G.globalAlpha = 1; }
    if (o.pancarte) { boite(-36, -36, 72, 25, 3, NOIR); boite(-34.4, -34.4, 68.8, 21.8, 2, "#fff"); boite(-33, -33, 66, 19, 1.5, NOIR); petit(o.pancarte, 0, -19.6, 10, 60); for (const s of [-1, 1]) { membre([[s * (EPAULE[i] + 1), -50], [s * 38, -40], [s * 35, -26]]); rond(s * 35, -24, 4.4, c, 2.4); } }
    G.restore();
  }

  // ---- Le mur du commissariat
  function mur(H, sol) {
    G.fillStyle = MUR; G.fillRect(0, 0, W, H); const pas = 96;
    for (let j = 0, y = sol - 70; y > -20; j++, y -= pas) { G.fillStyle = NOIR; G.globalAlpha = j % 2 ? .28 : .9; G.fillRect(0, y, W, j % 2 ? 3 : 5); G.globalAlpha = 1; if (j > 1 && j % 2 === 0) for (const s of [0, 1]) texte(String(80 + j * 20), s ? W - 18 : 18, y - 12, 30, NOIR, 90, 900, s ? "right" : "left"); }
    G.fillStyle = "#23252d"; G.fillRect(0, sol - 26, W, H); G.fillStyle = NOIR; G.fillRect(0, sol - 26, W, 6);
  }
  const place = i => 105 + i * 174, SOL = 552, H = 610, vise = [540, 250];
  toile.addEventListener("pointermove", e => { const b = toile.getBoundingClientRect(); vise[0] = (e.clientX - b.left) / b.width * W; vise[1] = (e.clientY - b.top) / b.height * H; });
  const vers = (x, y) => { const a = vise[0] - x, b = vise[1] - y, d = Math.max(140, Math.hypot(a, b)); return [a / d, b / d]; };
  let etat = "ligne", debut = performance.now(), lampe = 0, cible = 0, res = null, vu = true, fige = false;
  new IntersectionObserver(l => { vu = l[0].isIntersecting; }).observe(toile);
  function dessiner(t) {
    G.setTransform(toile.width / W, 0, 0, toile.width / W, 0, 0); mur(H, SOL); const s = (t - debut) / 1000, T = t / 1000;
    if (etat !== "verdict") {
      for (let i = 0; i < 6; i++) { const l = etat === "test" && i === cible; suspect(i, place(i), SOL, TAILLE[i], { t: calme ? 0 : T, regard: l ? [0, -.6] : vers(place(i), SOL - 145), sueur: l, humeur: l ? -1 : [0, 0, 0, -1, 0, -1][i], fache: i === 5 }); }
      if (etat === "test") {
        lampe += (place(cible) - lampe) * (calme ? 1 : .09); G.save(); G.beginPath(); G.rect(0, 0, W, H); G.moveTo(lampe - 40, 0); G.lineTo(lampe - 116, SOL - 4); G.ellipse(lampe, SOL - 4, 116, 24, 0, Math.PI, 0, true); G.lineTo(lampe + 40, 0); G.closePath(); G.fillStyle = "rgba(12,13,18,.74)"; G.fill("evenodd"); G.restore();
      }
      return;
    }
    const a = calme ? 9 : s, p = doux(seuil(a, .5, 1.7));
    for (let i = 0; i < 6; i++) if (i !== res.i && a < 2.6) { const d = i < res.i ? -1 : 1; suspect(i, place(i) + d * sort(seuil(a, .15, 2.6)) * 1300, SOL, TAILLE[i], { t: T, marche: 1, humeur: 1, regard: [d, 0] }); }
    suspect(res.i, place(res.i) + (540 - place(res.i)) * p, SOL + 26 * p, TAILLE[res.i] + (490 - TAILLE[res.i]) * p, { t: calme ? 0 : T, regard: a > 1.8 ? vers(540, 260) : [0, 0], humeur: -1, fache: res.i === 5, marche: a > .5 && a < 1.7, pancarte: a > 1.7 ? res.nom : "", sueur: a > 2 && !calme });
    const eclair = seuil(a, 1.68, 1.74) * (1 - seuil(a, 1.78, 2.3)); if (eclair) { G.globalAlpha = eclair; G.fillStyle = "#fff"; G.fillRect(0, 0, W, H); G.globalAlpha = 1; }
  }
  // Une toile nette sans jamais dessiner plus de pixels qu'il n'en faut
  new ResizeObserver(() => { const l = Math.round(Math.min(1620, toile.clientWidth * Math.min(2, devicePixelRatio || 1))); if (l && l !== toile.width) { toile.width = l; toile.height = Math.round(l * H / W); dessiner(performance.now()); } }).observe(toile);
  (function image(t) { requestAnimationFrame(image); if (hzs) { if (avant) hzs.push(t - avant); avant = t; } if (vu && !fige) { dessiner(t); fige = calme && etat !== "test"; } })(performance.now());
  var hzs, avant;

  // ---- Les questions
  let rep = {}, rang = 0; const CLES = ["quoi", "fil", "ou"];
  function poser(n) {
    rang = n; const [q, l] = X.questions[n], d = un("#question>div"); un("#question>h2").textContent = q;
    d.replaceChildren(...l.map((s, i) => { const b = document.createElement("button"); b.type = "button"; b.textContent = s; b.onclick = () => { rep[CLES[n]] = i; if (n < 2) { poser(n + 1); un("#question button").focus({ preventScroll: true }); } else tester(); }; return b; }));
  }
  const changer = e => { etat = e; debut = performance.now(); fige = false; };

  // ---- Le test : tout se mesure à part, pour que le dessin ne fausse rien
  function ouvrier(adresse, tel) {
    const pings = [], durees = []; let n = 2e4, bouche = 0, x = 1; const calcul = () => { const t = performance.now(); for (let i = 0; i < n; i++) x = Math.imul(x ^ i, 1664525) + 1013904223 | 0; return performance.now() - t; };
    for (let i = 0; i < 40; i++) calcul(); while (n < 5e7 && calcul() < 3) n *= 2; // le temps que le navigateur accélère ce calcul, puis une durée assez longue pour être mesurée
    let base = 1e9; if (!tel) setInterval(() => { const d = calcul(); durees.push(d); base = Math.min(base, d); if (d > base * 2.5 + 1) bouche = performance.now(); }, 16);
    (async () => {
      for (let i = 0; ; i++) {
        const t = performance.now(), a = new AbortController(), fin = setTimeout(() => a.abort(), 2000); let d = null;
        try { await fetch(adresse + "?" + i, { cache: "no-store", signal: a.signal, credentials: "omit" }); d = performance.now() - t; } catch (e) { d = null; }
        clearTimeout(fin); if (i > 3 && bouche < t) pings.push(d); // un processeur bloqué pendant la question fausse la réponse : elle ne compte pas
        postMessage({ pings, durees }); await new Promise(ok => setTimeout(ok, Math.max(20, 200 - (performance.now() - t))));
      }
    })();
  }
  function carte() { try { const g = document.createElement("canvas").getContext("webgl"), e = g.getExtension("WEBGL_debug_renderer_info"), s = g.getParameter(e ? e.UNMASKED_RENDERER_WEBGL : g.RENDERER); const p = g.getExtension("WEBGL_lose_context"); if (p) p.loseContext(); return calcul.puce(s); } catch (e) { return null; } }
  const nom = i => i ? X.noms[i] : X.noms[0][rep.fil || 0];
  async function tester() {
    un("#question>div").replaceChildren(); un("#barre").hidden = false; un("#affaire").scrollIntoView({ block: "start", behavior: calme ? "auto" : "smooth" }); changer("test"); lampe = place(0); cible = 0;
    const lu = { pings: [], durees: [] }, charges = [], m = { net: null, cpu: null, puce: tel ? null : carte(), pile: null, hz: 0 }; let o = null, garde = null, veille = 0;
    try { const u = URL.createObjectURL(new Blob(["(" + ouvrier + ")(" + JSON.stringify(location.origin + "/cdn-cgi/trace") + "," + tel + ")"], { type: "text/javascript" })); o = new Worker(u); URL.revokeObjectURL(u); o.onmessage = e => Object.assign(lu, e.data); } catch (e) { o = null; }
    if (!tel && navigator.getBattery) navigator.getBattery().then(b => { m.pile = !b.charging; }).catch(() => 0);
    if (!tel && "PressureObserver" in window) try { garde = new PressureObserver(l => { for (const e of l) charges.push(e.state); }); garde.observe("cpu", { sampleInterval: 1000 }).catch(() => 0); } catch (e) { garde = null; }
    hzs = []; avant = 0;
    const depart = performance.now(), D = X.dire, dire = i => {
      const n = calcul.reseau(lu.pings), c = lu.durees.length > 60 && calcul.processeur(lu.durees.slice(60), charges.slice(2));
      if (i === 0) return n ? (n.coupures ? D.coupures.replace("%c", n.coupures) : D.ms).replace("%s", n.milieu) : "";
      return [0, c ? (c.bloque > .04 || c.charge > .2 ? D.bloque : D.calme) : "", m.puce ? (m.puce.type === "soft" ? D.aucune : D.puce.replace("%s", m.puce.nom)) : D.rien, m.pile === null ? D.rien : m.pile ? D.pile : D.secteur, m.hz ? D.hz.replace("%s", m.hz) : "", D.chaud][i];
    };
    await new Promise(fini => { const h = setInterval(() => {
      const p = (performance.now() - depart - veille) / DUREE; if (document.hidden) { veille += 100; return; } // un onglet caché est ralenti par le navigateur
      if (!tel && hzs && p > .3) { const l = hzs; hzs = null; if (l.length > 60) m.hz = ecran.ecran(l.slice(20)).hz; }
      cible = tel ? 0 : Math.min(5, Math.floor(p * 6)); un("#barre i").style.transform = "scaleX(" + Math.min(1, p) + ")"; ecrire("#question>h2", X.interroge.replace("%s", nom(cible).replace(/^./, c => c.toLowerCase()))); ecrire("#lu", dire(cible));
      if (p >= 1) { clearInterval(h); fini(); }
    }, 100); });
    if (o) o.terminate(); if (garde) garde.disconnect();
    m.net = calcul.reseau(lu.pings); if (!tel && lu.durees.length > 160) m.cpu = calcul.processeur(lu.durees.slice(60), charges.slice(2));
    conclure(m);
  }

  // ---- Le coupable, et les cinq autres
  function preuve(j, m) {
    const P = X.preuves, i = j.i;
    if (i === 0) return j.vu ? (m.net.coupures > 2 ? P.coupures.replace("%s", m.net.coupures) : P.loin.replace("%s", m.net.milieu)) : P.net[rep.fil];
    if (i === 1) return j.vu ? P.bloque : P.prog; if (i === 2) return j.vu ? P.soft : P.petite.replace("%s", m.puce ? m.puce.nom : "?"); return i === 3 ? P.pile : i === 4 ? P.hz.replace("%s", m.hz) : P.chaud;
  }
  function conclure(m) {
    const l = calcul.juger(rep, m), j = l[0], A = X.gestes; res = { i: j.i, nom: nom(j.i), vu: j.vu, preuve: preuve(j, m) };
    const gestes = [A.net[rep.fil], A.prog, j.vu ? A.soft : A.petite[rep.ou], A.pile, A.ecran, A.chaud[rep.ou]][j.i];
    un("#question").hidden = un("#barre").hidden = true; un("#verdict").hidden = un("#autres").hidden = false; un("#comment").textContent = j.vu ? X.fait : X.doute; un("#nom").textContent = res.nom; un("#preuve").textContent = res.preuve;
    un("#gestes").replaceChildren(...gestes.map(s => { const e = document.createElement("li"); e.textContent = s; return e; }));
    un("#autres ul").replaceChildren(...l.slice(1).map(k => { const e = document.createElement("li"), b = document.createElement("b"), s = document.createElement("span"), d = k.vu || (k.net === false) || (k.net === null && k.note > .3); b.textContent = nom(k.i); s.textContent = k.net ? X.innocent : d ? X.surveiller : X.silence; s.className = k.net ? "ok" : d ? "mal" : ""; e.append(b, s); return e; }));
    changer("verdict"); toile.setAttribute("aria-label", (j.vu ? X.fait : X.doute) + " : " + res.nom); un("#verdict").focus({ preventScroll: true });
  }
  un("#refaire").onclick = () => { rep = {}; un("#verdict").hidden = un("#autres").hidden = true; un("#question").hidden = false; ecrire("#lu", ""); changer("ligne"); poser(0); };

  // ---- L'affiche à poster, et le lien
  function lignes(s, x, y, t, f, max, gras) { G.font = gras + " " + t + "px Inter,system-ui,sans-serif"; const l = [""]; for (const m of s.split(" ")) { const e = l[l.length - 1], v = e ? e + " " + m : m; if (G.measureText(v).width > max) l.push(m); else l[l.length - 1] = v; } l.forEach((v, i) => texte(v, x, y + i * t * 1.25, t, f, max, gras)); }
  un("#image").onclick = async () => {
    await Promise.all(["900 90px Inter", "600 40px Inter"].map(f => document.fonts.load(f))).catch(() => 0);
    const c = document.createElement("canvas"), g = G; c.width = 1080; c.height = 1920; G = c.getContext("2d"); mur(1920, 1400);
    boite(60, 90, 960, 190, 24, NOIR); texte((res.vu ? X.fait : X.doute).toUpperCase(), 540, 222, 104, MUR, 860); suspect(res.i, 540, 1420, 980, { t: 1.2, humeur: -1, fache: res.i === 5, pancarte: res.nom, sueur: 1 });
    lignes(res.preuve, 540, 1520, 46, "#fff", 900, 600); texte(X.tien, 540, 1790, 40, "#b9bfcd", 900, 600); texte(R.court + R.page.split("/").pop(), 540, 1850, 42, MUR, 960, 700); G = g;
    const f = new File([await new Promise(ok => c.toBlob(ok, "image/png"))], "coupable.png", { type: "image/png" });
    if (doigt && navigator.canShare && navigator.canShare({ files: [f] })) return navigator.share({ files: [f] }).catch(() => 0);
    const a = document.createElement("a"); a.href = URL.createObjectURL(f); a.download = "coupable.png"; a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 9000);
  };
  async function partager(b, text, url) {
    if (doigt && navigator.share) return navigator.share({ text, url }).catch(() => 0); const n = b.textContent;
    try { await navigator.clipboard.writeText((text ? text + " " : "") + url); } catch (e) { return prompt("", url); } b.textContent = X.copie; b.disabled = true; setTimeout(() => { b.textContent = n; b.disabled = false; }, 2500);
  }
  un("#envoyer").onclick = e => partager(e.currentTarget, X.apercu[res.i], R.page + "?c=" + res.i); un("#telenvoi").onclick = e => partager(e.currentTarget, "", R.page);
  un("#tel").hidden = !tel; poser(0);
}

const VX_CSS_COUPABLE = [
  ":root{--a:#ffd23f}main{padding-bottom:72px}#tel{margin:0 0 24px;padding:16px 20px;border-radius:16px;background:var(--carte);color:#c9cdd6}#tel button{margin-left:6px;padding:0;background:none;color:var(--a);font-weight:600;text-decoration:underline;text-underline-offset:3px}",
  "#affaire{overflow:hidden;border-radius:26px;background:var(--carte)}#scene{display:block;width:100%;aspect-ratio:108/61;background:#ffd23f}#barre{height:6px;background:#ffffff14}#barre i{display:block;height:100%;background:var(--a);transform:scaleX(0);transform-origin:0 0;transition:transform .12s linear}",
  "#question{padding:30px 36px 36px}#question h2{margin:0;font-size:26px;font-weight:700;letter-spacing:-.02em;text-wrap:balance}#question>div{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-top:20px}#question>div:empty,#lu:empty{display:none}#lu{margin:8px 0 0;font-size:19px;color:var(--a)}#affaire{scroll-margin-top:16px}#question button{min-height:64px;padding:12px 20px;border-radius:16px;background:var(--creux);color:var(--t);font-size:17px;font-weight:600;text-align:left}#question button:hover{background:var(--a);color:#14151a}",
  "#verdict{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);gap:32px 56px;padding:36px 40px 40px;outline:0}#verdict[hidden],#question[hidden],#barre[hidden],#autres[hidden]{display:none}#comment{margin:0 0 6px;color:var(--a);font-weight:600}#nom{margin:0;font-size:clamp(36px,5vw,54px);font-weight:700;line-height:1.05;letter-spacing:-.035em}#preuve{margin:14px 0 26px;font-size:18px;color:#c9cdd6}#verdict h3{margin:4px 0 0;font-size:20px}#gestes{display:grid;gap:14px;margin:16px 0 0;padding-left:24px;color:#c9cdd6}#gestes li::marker{color:var(--a);font-weight:700}",
  ".liens{display:flex;flex-wrap:wrap;gap:10px}.liens button,.optic a{display:inline-flex;align-items:center;justify-content:center;height:50px;padding:0 20px;border-radius:14px;background:#ffffff14;color:var(--t);font-weight:700;text-decoration:none}.liens button:first-child,.optic a{background:var(--a);color:#14151a}",
  "#autres{margin-top:40px}#autres h2{margin:0;font-size:24px}#autres ul{display:grid;margin:12px 0 0;padding:0;list-style:none}#autres li{display:flex;justify-content:space-between;gap:20px;padding:15px 0;border-bottom:1px solid #ffffff14}#autres b{font-weight:600}#autres span{color:var(--d)}#autres .ok{color:#7be3b0}#autres .mal{color:#ffb86b}",
  ".optic{display:flex;justify-content:space-between;align-items:center;gap:20px 32px;margin-top:40px;padding:30px 36px;border-radius:26px;background:var(--carte)}.optic h2{margin:0 0 6px;font-size:24px;font-weight:700;letter-spacing:-.02em}.optic p{margin:0;max-width:560px;color:#b9bfcd}.optic a{flex:none}.aide{margin-top:64px}.aide h3{margin:26px 0 6px;font-size:18px}.aide p{max-width:720px;margin:0;color:var(--d)}",
  "@media(max-width:800px){#question{padding:24px 20px}#question h2{font-size:22px}#question>div{grid-template-columns:minmax(0,1fr)}#verdict{grid-template-columns:minmax(0,1fr);padding:26px 20px}.optic{flex-direction:column;align-items:flex-start;padding:24px 22px}}",
].join("");
