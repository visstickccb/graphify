// Page « Teste ton setup » : /visxeur/setup et /visxeur/setup-test. Les vrais Hz de l'écran, la vraie vitesse de la souris, le temps de réaction

// Les calculs, sans page : testés dans Node, utilisés dans le navigateur
function vxSetup() {
  const ECRANS = [30, 50, 60, 75, 90, 100, 120, 144, 165, 170, 175, 180, 200, 240, 280, 300, 360, 390, 480, 500, 540], SOURIS = [125, 250, 500, 1000];
  const proche = (v, l, marge) => { const p = l.reduce((a, b) => Math.abs(b - v) < Math.abs(a - v) ? b : a); return Math.abs(p - v) <= p * marge ? p : Math.round(v); };
  // Les attentes entre deux images, en ms : une attente double est une image sautée, pas un écran deux fois plus lent
  function ecran(attentes) {
    const l = attentes.filter(a => a > 0), m = l.slice().sort((a, b) => a - b)[l.length >> 1], n = l.reduce((s, a) => s + Math.max(1, Math.round(a / m)), 0);
    return { hz: proche(1000 * n / l.reduce((s, a) => s + a, 0), ECRANS, .03), sautees: n - l.length, images: n };
  }
  // L'heure de chaque message de la souris : le meilleur cinquième de seconde, car une souris lente à bouger parle moins souvent
  function souris(heures) {
    let mieux = 0;
    for (let i = 0, j = 0; j < heures.length; j++) { while (heures[j] - heures[i] >= 200) i++; mieux = Math.max(mieux, j - i + 1); }
    const v = mieux * 5; return v > 1000 ? 1000 : proche(v, SOURIS, .2);
  }
  // Ce que le matériel fait attendre en moyenne : la moitié du temps entre deux images, et entre deux messages de la souris
  const attente = (hz, s) => 500 / hz + (s ? 500 / s : 0);
  const milieu = l => l.slice().sort((a, b) => a - b)[l.length >> 1];
  return { ecran, souris, attente, milieu };
}

const VX_SETUP = {
  titre: ["Teste ton setup : vrais Hz de l'écran, souris et réflexes · Visxeur", "Test your setup: real screen Hz, mouse rate and reaction time · Visxeur"],
  resume: ["Ton écran 144 Hz tourne-t-il vraiment à 144 ? Mesure tes Hz, la vitesse de ta souris et ton temps de réaction. Gratuit, sans rien installer.", "Is your 144 Hz screen really running at 144? Measure your Hz, your mouse polling rate and your reaction time. Free, nothing to install."],
  h1: ["Teste ton setup", "Test your setup"], intro: ["Un écran 144 Hz peut tourner à 60 sans que rien ne te prévienne. Regarde le tien.", "A 144 Hz screen can run at 60 and nothing warns you. Check yours."],
  pote: ["Ton pote a réagi en %s ms. Fais mieux.", "Your friend reacted in %s ms. Beat that."], poteTitre: ["%s ms de réaction. Et toi ?", "%s ms reaction time. What about you?"],
  ecran: ["Ton écran", "Your screen"], mesure: ["Mesure en cours, ne touche à rien", "Measuring, hands off"], refaire: ["Refaire", "Test again"], toi: ["Toi", "You"], images: ["%s images par seconde", "%s frames per second"],
  boite: ["Sur la boîte de ton écran, c'est écrit", "The box of your screen says"], choisis: ["Choisis", "Choose"],
  dit: [{ juste: "Parfait : il tourne à fond.", perdu: "Il te manque %s images par seconde. La solution est plus bas.", saute: "Ton PC a sauté %s images pendant le test. Ferme ce qui tourne derrière et refais-le.", plus: "Il fait même mieux que prévu.", tel: "Sur un téléphone, le navigateur bloque souvent à 60. Pour ton écran de jeu, ouvre cette page sur le PC.", mieux: "Mets cette fenêtre sur l'écran où tu joues, puis dis-nous ce qui est écrit sur sa boîte." },
    { juste: "Perfect: it runs at full speed.", perdu: "You're missing %s frames per second. The fix is below.", saute: "Your PC skipped %s frames during the test. Close what runs behind and try again.", plus: "It even beats the box.", tel: "On a phone, the browser often stops at 60. For your gaming screen, open this page on the PC.", mieux: "Put this window on the screen you play on, then tell us what its box says." }],
  souris: ["Ta souris", "Your mouse"], bouge: ["Fais des cercles rapides ici", "Draw fast circles here"], points: ["Un point = un message de ta souris", "One dot = one message from your mouse"], pasSouris: ["Ouvre cette page sur ton PC pour tester ta souris.", "Open this page on your PC to test your mouse."],
  ditSouris: [{ 1000: "1000 fois par seconde, ou plus : rien à changer.", 500: "C'est bien. Si le logiciel de ta souris propose 1000, prends-le.", 0: "C'est lent. Monte-la à 1000 : la solution est plus bas." }, { 1000: "1000 times a second, or more: nothing to change.", 500: "That's good. If your mouse software offers 1000, take it.", 0: "That's slow. Set it to 1000: the fix is below." }],
  reflexe: ["Tes réflexes", "Your reflexes"], pret: ["Clique pour commencer", "Click to start"], attends: ["Attends le joueur", "Wait for the player"], tot: ["Trop tôt ! Clique pour recommencer", "Too soon! Click to try again"], tire: ["TIRE", "SHOOT"], encore: ["Encore %s. Clique", "%s to go. Click"], fini: ["Clique pour refaire", "Click to play again"],
  rangs: [["Éclair", "Rapide", "Dans le coup", "Encore au lit"], ["Lightning", "Fast", "In the game", "Still in bed"]],
  cout: ["Ton matériel t'ajoute environ %s ms.", "Your gear adds about %s ms."], battu: ["Tu bats ton pote de %s ms.", "You beat your friend by %s ms."], perdu: ["Il te manque %s ms pour battre ton pote.", "You need %s ms to beat your friend."], egal: ["Pile comme ton pote.", "Exactly like your friend."],
  montre: ["Montre ton setup", "Show your setup"], montre2: ["Une image avec tes trois résultats, ou un lien pour défier un pote sur les réflexes.", "A picture with your three results, or a link to challenge a friend on reflexes."], image: ["Avoir l'image", "Get the picture"], defier: ["Défier un pote", "Challenge a friend"], copie: ["Lien copié", "Link copied"], defi: ["J'ai réagi en %s ms. Et toi ?", "I reacted in %s ms. What about you?"],
  carte: ["Mon setup", "My setup"], tien: ["Teste le tien", "Test yours"],
  regler: ["Remettre ton écran à fond", "Get your screen back to full speed"],
  etapes: [["Dans Windows : Paramètres, Système, Affichage, puis Affichage avancé.", "Choisis ton écran, puis la fréquence d'actualisation la plus haute.", "Elle n'y est pas ? Branche l'écran en DisplayPort, sur la carte graphique et pas sur la carte mère.", "Refais le test ici."], ["In Windows: Settings, System, Display, then Advanced display.", "Choose your screen, then the highest refresh rate.", "It isn't there? Plug the screen in with DisplayPort, into the graphics card and not the motherboard.", "Run the test here again."]],
  regler2: ["Monter ta souris à 1000", "Set your mouse to 1000"],
  etapes2: [["Ouvre le logiciel de sa marque : G HUB, Synapse, SteelSeries GG…", "Cherche « polling rate » ou « fréquence d'interrogation », et choisis 1000 Hz.", "Pas de logiciel ? Regarde dessous : certaines souris ont un bouton pour ça.", "Branche-la directement au PC, pas sur un hub."], ["Open its brand's software: G HUB, Synapse, SteelSeries GG…", "Look for “polling rate” and choose 1000 Hz.", "No software? Look underneath: some mice have a button for it.", "Plug it straight into the PC, not into a hub."]],
  optic: ["VX Optic remet ton écran à fond", "VX Optic gets your screen back"], optic2: ["Il voit qu'il est bridé, te le dit, et le règle en un clic. Gratuit, pour Windows.", "It sees that it's held back, tells you, and fixes it in one click. Free, for Windows."], avoir: ["Télécharger VX Optic", "Download VX Optic"],
  questions: [[
    ["Comment savoir si mon écran est bien en 144 Hz ?", "Regarde le grand chiffre en haut de cette page. S'il affiche 60 alors que ta boîte dit 144, Windows est resté sur le réglage de base : ça arrive souvent quand on branche un écran neuf ou qu'on réinstalle le PC."],
    ["Pourquoi le test affiche 30 ou 60 sur un PC portable ?", "Sur batterie, Windows et le navigateur ralentissent l'écran pour économiser. Branche le chargeur, coupe l'économiseur de batterie, et refais le test."],
    ["Ma souris à 1000 Hz affiche moins, c'est grave ?", "Bouge-la plus vite : une souris qui avance doucement a moins de choses à dire. En sans-fil, vérifie aussi sa batterie."],
    ["Et une souris à 4000 ou 8000 Hz ?", "Un navigateur ne sait pas compter aussi vite. Ici elle s'affichera à 1000."],
    ["Mes résultats sont envoyés quelque part ?", "Non. Tout est mesuré dans ton navigateur, et rien ne part sauf si tu partages."],
  ], [
    ["How do I know if my monitor is really at 144 Hz?", "Look at the big number at the top of this page. If it says 60 while the box says 144, Windows stayed on its basic setting: that often happens when you plug in a new screen or reinstall the PC."],
    ["Why does a laptop show 30 or 60?", "On battery, Windows and the browser slow the screen down to save power. Plug in the charger, turn battery saver off, and test again."],
    ["My 1000 Hz mouse shows less, is that bad?", "Move it faster: a mouse that moves slowly has less to say. If it's wireless, check its battery too."],
    ["What about a 4000 or 8000 Hz mouse?", "A browser can't count that fast. It will show as 1000 here."],
    ["Are my results sent anywhere?", "No. Everything is measured in your browser, and nothing leaves it unless you share."],
  ]],
};
const VX_SETUP_ADRESSES = ["/visxeur/setup", "/visxeur/setup-test"];

async function vxSetupPage(env, request, url) {
  const en = url.pathname === VX_SETUP_ADRESSES[0] ? 0 : 1, x = {}, r = url.searchParams.get("r"), pote = /^[1-9]\d\d$/.test(r || "") ? Number(r) : 0;
  for (const k in VX_SETUP) x[k] = VX_SETUP[k][en];
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "setup");
  const adresses = VX_SETUP_ADRESSES.map(p => env.URL_BOT + p);
  const page = Object.fromEntries(["mesure", "toi", "images", "dit", "ditSouris", "bouge", "pret", "attends", "tot", "tire", "encore", "fini", "rangs", "cout", "battu", "perdu", "egal", "copie", "defi", "carte", "tien", "ecran", "souris", "reflexe"].map(k => [k, x[k]]));
  const ecran = '<section id="ecran"><div class="lu"><h2>' + x.ecran + '</h2><p class="gros"><output id="hz">–</output><small>Hz</small></p><p id="dit" role="status">' + x.mesure + '</p><p class="boite"><label for="boite">' + x.boite + '</label><select id="boite"><option value="">' + x.choisis + "</option>" + [60, 75, 100, 120, 144, 165, 180, 240, 280, 360].map(h => '<option value="' + h + '">' + h + " Hz</option>").join("") + '</select><button type="button" id="refaire">' + x.refaire + '</button></p></div><canvas id="pistes" aria-hidden="true"></canvas></section>';
  const deux = '<div class="deux' + (pote ? " defi" : "") + '"><section id="souris"><h2>' + x.souris + '</h2><p class="gros"><output id="msg">–</output><small>Hz</small></p><p id="ditsouris" role="status">' + x.points + '</p><div class="zone"><canvas id="points" aria-hidden="true"></canvas><span id="bouge">' + x.bouge + '</span></div><p id="passouris" hidden>' + x.pasSouris + "</p></section>" +
    '<section id="reflexe"><h2>' + x.reflexe + '</h2><p class="gros"><output id="ms">–</output><small>ms</small></p><p id="ditreflexe" role="status">' + (pote ? x.pote.replace("%s", pote) : "") + '</p><button type="button" class="zone" id="cible"><canvas id="scene" aria-hidden="true"></canvas><span id="ordre">' + x.pret + "</span></button></section></div>";
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">' +
    "<title>" + x.titre + "</title>" + vxApercu(pote ? x.poteTitre.replace("%s", pote) : x.h1, x.resume, adresses[en]) +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_SETUP + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + '" hreflang="' + ["en", "fr"][en] + '">' + VX_RAID.langue[en] + '</a><a href="/visxeur/' + ["sensi", "sens"][en] + '">' + VX_RAID.sensi[en] + '</a><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + VX_RAID.telecharger[en] + "</a></nav></header>" +
    "<main><h1>" + x.h1 + '</h1><p class="intro">' + (pote ? x.pote.replace("%s", pote) : x.intro) + "</p>" +
    (pote ? deux + ecran : ecran + deux) +
    '<section class="montre"><div><h2>' + x.montre + "</h2><p>" + x.montre2 + '</p></div><div class="liens"><button type="button" id="image">' + x.image + '</button><button type="button" id="defier">' + x.defier + "</button></div></section>" +
    '<div class="regler"><section><h2>' + x.regler + "</h2><ol>" + x.etapes.map(e => "<li>" + e + "</li>").join("") + "</ol></section><section><h2>" + x.regler2 + "</h2><ol>" + x.etapes2.map(e => "<li>" + e + "</li>").join("") + '</ol></section></div><section class="montre optic"><div><h2>' + x.optic + "</h2><p>" + x.optic2 + '</p></div><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + x.avoir + "</a></section>" +
    '<section class="questions">' + x.questions.map(q => "<h3>" + q[0] + "</h3><p>" + q[1] + "</p>").join("") + "</section>" + vxAutres(en, "setup") + "</main>" +
    "<script>(" + vxSetupJeu + ")((" + vxSetup + ")()," + JSON.stringify({ dit: page, langue: ["fr", "en"][en], page: adresses[en], court: VX_COURT, pote }).replace(/</g, "\\u003c") + ")</script></body></html>",
  { headers: VX_ENTETES_DL });
}

function vxSetupJeu(calcul, R) {
  "use strict";
  const un = s => document.querySelector(s), X = R.dit, calme = matchMedia("(prefers-reduced-motion: reduce)").matches, doigt = !matchMedia("(any-pointer: fine)").matches;
  const ecrire = (s, t) => { const e = un(s); if (e.textContent !== t) e.textContent = t; }, nombre = v => v.toLocaleString(R.langue, { maximumFractionDigits: 1 });
  const moi = { hz: 0, souris: 0, ms: 0 };
  // Une toile nette sur tous les écrans, à la taille de sa place dans la page
  function toile(s) {
    const t = un(s), c = t.getContext("2d");
    const o = { c, L: 0, H: 0 }, taille = () => { const d = Math.min(2, devicePixelRatio || 1); o.L = t.clientWidth; o.H = t.clientHeight; t.width = o.L * d; t.height = o.H * d; c.setTransform(d, 0, 0, d, 0, 0); if (o.apres) o.apres(); };
    new ResizeObserver(taille).observe(t); taille(); return o;
  }
  // Un joueur de profil, h de haut, pieds en (x, y). p : où il en est de sa foulée
  function joueur(c, x, y, h, p, couleur) {
    const u = h / 10, a = Math.sin(p), hanche = [x, y - 4.6 * u], epaule = [x + .7 * u, y - 7.6 * u];
    c.strokeStyle = c.fillStyle = couleur; c.lineCap = c.lineJoin = "round";
    const membre = (de, l1, a1, l2, a2, e) => { const g = [de[0] + Math.sin(a1) * l1, de[1] + Math.cos(a1) * l1]; c.lineWidth = e; c.beginPath(); c.moveTo(de[0], de[1]); c.lineTo(g[0], g[1]); c.lineTo(g[0] + Math.sin(a2) * l2, g[1] + Math.cos(a2) * l2); c.stroke(); };
    for (const s of [1, -1]) membre(hanche, 2.4 * u, .85 * a * s, 2.3 * u, .85 * a * s - .75 - .5 * Math.cos(p) * s, 1.15 * u);
    c.lineWidth = 2 * u; c.beginPath(); c.moveTo(hanche[0], hanche[1]); c.lineTo(epaule[0], epaule[1]); c.stroke();
    c.beginPath(); c.arc(x + 1.1 * u, y - 9.2 * u, 1.05 * u, 0, 7); c.fill();
    c.lineWidth = .5 * u; c.beginPath(); c.moveTo(epaule[0] - .4 * u, epaule[1] + 1.1 * u); c.lineTo(epaule[0] + 4.2 * u, epaule[1] + .5 * u); c.stroke();
    membre(epaule, 1.6 * u, .5, 1.6 * u, 1.75, .9 * u);
  }

  // ---- L'écran. Trois coureurs à la même vitesse : l'un change de place 30 fois par seconde, l'autre 60, le dernier à chaque image de l'écran
  const P = toile("#pistes"), couleurs = ["#5c6270", "#969ca8", "#8ea6ff"];
  let attentes = null, avant = 0, pistes = [30, 60, 0], vu = true;
  new IntersectionObserver(l => { vu = l[0].isIntersecting; }).observe(un("#pistes"));
  function image(t) {
    requestAnimationFrame(image);
    if (attentes) { if (avant) attentes.push(t - avant); avant = t; }
    if (!vu) return;
    const { c, L, H } = P, h = H / pistes.length; c.clearRect(0, 0, L, H);
    pistes.forEach((hz, i) => {
      const s = (hz ? Math.floor(t / 1000 * hz) / hz : t / 1000) + i * .13, vitesse = Math.max(420, L * .85), large = L + 160, bas = h * (i + 1) - 12;
      c.fillStyle = "#ffffff14"; c.fillRect(0, bas, L, 1); for (const d of calme ? [.5] : [0, large / 2]) joueur(c, calme ? L * d : (s * vitesse + d) % large - 80, bas, h * .68, calme ? 1 : s * 13, hz ? couleurs[i] : couleurs[2]);
      c.fillStyle = hz ? "#969ca8" : "#f4f5f7"; c.font = "600 15px Inter,system-ui,sans-serif"; c.fillText(hz ? hz + " Hz" : X.toi + (moi.hz ? " : " + moi.hz + " Hz" : ""), 0, h * i + 20);
    });
  }
  requestAnimationFrame(image);
  function mesurer() {
    un("#refaire").disabled = true; ecrire("#dit", X.mesure); un("#dit").className = ""; ecrire("#hz", "–");
    // Les premières images d'une page servent encore à la dessiner : on les laisse passer
    setTimeout(() => {
      attentes = []; avant = 0;
      setTimeout(() => {
        const l = attentes; attentes = null; un("#refaire").disabled = false;
        if (document.hidden || l.length < 20) return document.addEventListener("visibilitychange", mesurer, { once: true });
        const e = calcul.ecran(l); moi.hz = e.hz; moi.sautees = e.sautees > e.images * .04 ? e.sautees : 0;
        ecrire("#hz", String(e.hz)); pistes = e.hz > 66 ? [30, 60, 0] : [30, 0]; verdict();
      }, 2500);
    }, 700);
  }
  function verdict() {
    if (!moi.hz) return;
    const boite = Number(un("#boite").value), manque = boite - moi.hz, D = X.dit, mal = boite && manque > boite * .04;
    ecrire("#dit", mal ? D.perdu.replace("%s", manque) : moi.sautees ? D.saute.replace("%s", moi.sautees) : boite ? (manque < -boite * .04 ? D.plus : D.juste) : doigt ? D.tel : moi.hz > 66 ? X.images.replace("%s", moi.hz) + ". " + D.mieux : D.mieux);
    un("#dit").className = mal ? "mal" : ""; un("#hz").parentNode.classList.toggle("mal", !!mal); cout();
  }
  un("#boite").onchange = verdict; un("#refaire").onclick = mesurer;
  if (document.hidden) document.addEventListener("visibilitychange", mesurer, { once: true }); else mesurer();

  // ---- La souris : chaque message reçu est un point, donc on voit les trous d'une souris lente
  if (doigt) { un("#souris .zone").hidden = un("#souris .gros").hidden = un("#ditsouris").hidden = true; un("#passouris").hidden = false; }
  else {
    const S = toile("#points"), zone = un("#souris .zone"), brut = "onpointerrawupdate" in window ? "pointerrawupdate" : "pointermove"; let heures = [], bouge = 0, dernier = 0, attend = [], sale = false;
    zone.addEventListener(brut, e => {
      if (e.pointerType !== "mouse") return;
      const l = e.getCoalescedEvents ? e.getCoalescedEvents() : []; for (const p of l.length ? l : [e]) { if (p.timeStamp - dernier > 200) heures = []; else if (p.timeStamp - dernier < 50) bouge += p.timeStamp - dernier; dernier = p.timeStamp; heures.push(dernier); attend.push([p.offsetX, p.offsetY]); }
      if (heures.length > 3000) heures.splice(0, 1000);
    });
    setInterval(() => {
      const c = S.c; if (!attend.length && performance.now() - dernier > 1500) { if (sale) { sale = false; c.clearRect(0, 0, S.L, S.H); } return; }
      c.globalCompositeOperation = "destination-out"; c.fillStyle = "rgba(0,0,0,.05)"; c.fillRect(0, 0, S.L, S.H); c.globalCompositeOperation = "source-over";
      c.fillStyle = "#ffc857"; for (const [x, y] of attend) { c.beginPath(); c.arc(x, y, 1.7, 0, 7); c.fill(); }
      if (!attend.length) return; attend = []; sale = true; un("#bouge").hidden = true;
      if (bouge < 600) return; // le temps de prendre de la vitesse
      const v = calcul.souris(heures); if (v <= moi.souris) return;
      moi.souris = v; ecrire("#msg", v >= 1000 ? "1000" : String(v)); ecrire("#ditsouris", X.ditSouris[v >= 900 ? 1000 : v >= 400 ? 500 : 0]); un("#msg").parentNode.classList.toggle("mal", v < 400); cout();
    }, 33);
  }

  // ---- Les réflexes : cinq essais, on garde celui du milieu
  const Q = toile("#scene"), cible = un("#cible"); let etat = "pret", depart = 0, essais = [], minuteur = 0, ou = [.5, 1];
  function scene() {
    const { c, L, H } = Q; c.clearRect(0, 0, L, H);
    if (etat === "tire") joueur(c, L * ou[0], H - 12, H * .72 * ou[1], 1.2, "#101114");
  }
  Q.apres = scene;
  function passe(e, ordre) { etat = e; cible.className = "zone " + e; ecrire("#ordre", ordre); scene(); }
  function attendre() {
    passe("attends", X.attends);
    minuteur = setTimeout(() => requestAnimationFrame(() => { ou = [.2 + .6 * Math.random(), .6 + .4 * Math.random()]; passe("tire", X.tire); depart = performance.now(); }), 1300 + Math.random() * 2600);
  }
  function appui(e) {
    if (etat === "attends") { clearTimeout(minuteur); return passe("tot", X.tot); }
    if (etat !== "tire") { if (etat === "fini") essais = []; return attendre(); }
    const ms = Math.round(e.timeStamp - depart);
    if (ms < 90) return passe("tot", X.tot); // personne ne réagit aussi vite : le clic était déjà parti
    essais.push(ms); ecrire("#ms", String(ms));
    if (essais.length < 5) return passe("pret", X.encore.replace("%s", 5 - essais.length));
    moi.ms = calcul.milieu(essais); ecrire("#ms", String(moi.ms)); passe("fini", X.fini); cout();
  }
  cible.addEventListener("pointerdown", appui);
  cible.addEventListener("keydown", e => { if ((e.key === " " || e.key === "Enter") && !e.repeat) { e.preventDefault(); appui(e); } });
  const rang = () => X.rangs[moi.ms < 190 ? 0 : moi.ms < 240 ? 1 : moi.ms < 320 ? 2 : 3];
  function cout() {
    if (!moi.ms) return;
    const d = R.pote - moi.ms, face = !R.pote ? "" : " " + (d ? X[d > 0 ? "battu" : "perdu"].replace("%s", Math.abs(d)) : X.egal);
    ecrire("#ditreflexe", rang() + "." + face + (moi.hz ? " " + X.cout.replace("%s", nombre(calcul.attente(moi.hz, moi.souris))) : ""));
  }

  // ---- L'image à poster, et le lien qui défie un pote
  un("#image").onclick = async () => {
    await document.fonts.load("700 100px Inter").catch(() => 0);
    const t = document.createElement("canvas"), c = t.getContext("2d"), lignes = [[X.ecran, moi.hz, "Hz", "#8ea6ff"], [X.souris, moi.souris, "Hz", "#ffc857"], [X.reflexe, moi.ms, "ms", "#7be3b0"]].filter(l => l[1]), H = 420 + lignes.length * 310; t.width = 1080; t.height = H;
    const police = (g, p) => { c.font = g + " " + p + "px Inter,system-ui,sans-serif"; };
    c.fillStyle = "#0e0f12"; c.fillRect(0, 0, 1080, H); c.fillStyle = "#f4f5f7"; police(700, 76); c.fillText(X.carte, 80, 150);
    lignes.forEach(([nom, v, unite, couleur], i) => {
      const y = 230 + i * 310; c.fillStyle = "#17191e"; c.beginPath(); c.roundRect(60, y, 960, 280, 40); c.fill();
      c.fillStyle = "#969ca8"; police(600, 38); c.fillText(nom, 110, y + 70); c.fillStyle = couleur; police(700, 180); c.fillText(String(v), 102, y + 232); const l = c.measureText(String(v)).width; c.fillStyle = "#f4f5f7"; police(700, 60); c.fillText(unite, 122 + l, y + 232);
      if (unite === "ms") { c.textAlign = "right"; police(700, 52); c.fillText(rang(), 970, y + 232); c.textAlign = "left"; }
      else if (i === 0) for (let k = 0; k < 3; k++) { c.globalAlpha = .25 + k * .3; joueur(c, 720 + k * 105, y + 240, 170, 1 + k * 1.1, couleur); c.globalAlpha = 1; }
      else for (let k = 0, n = Math.max(8, v / 16); k < n; k++) { const a = k / n * 6.28; c.fillStyle = couleur; c.beginPath(); c.arc(845 + Math.cos(a) * 85, y + 140 + Math.sin(a) * 85, 4, 0, 7); c.fill(); }
    });
    c.fillStyle = "#969ca8"; police(600, 38); c.fillText(X.tien, 80, H - 114); c.fillStyle = "#f4f5f7"; police(600, 34); c.fillText(R.court + R.page.split("/").pop(), 80, H - 62);
    const f = new File([await new Promise(ok => t.toBlob(ok, "image/png"))], "setup.png", { type: "image/png" });
    if (doigt && navigator.canShare && navigator.canShare({ files: [f] })) return navigator.share({ files: [f] }).catch(() => 0);
    const a = document.createElement("a"); a.href = URL.createObjectURL(f); a.download = "setup.png"; a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 9000);
  };
  un("#defier").onclick = async () => {
    const url = R.page + (moi.ms > 99 && moi.ms < 1000 ? "?r=" + moi.ms : ""), text = moi.ms ? X.defi.replace("%s", moi.ms) : X.tien, b = un("#defier"), nom = b.textContent;
    if (doigt && navigator.share) return navigator.share({ text, url }).catch(() => 0);
    try { await navigator.clipboard.writeText(text + " " + url); } catch (e) { return prompt("", url); }
    b.textContent = X.copie; b.disabled = true; setTimeout(() => { b.textContent = nom; b.disabled = false; }, 2500);
  };
}

const VX_CSS_SETUP = [
  "section>h2,.lu>h2{margin:0;font-size:20px;color:var(--d);font-weight:600;letter-spacing:0}.gros{display:flex;align-items:baseline;gap:10px;margin:0;font-weight:700;letter-spacing:-.05em;line-height:1;font-variant-numeric:tabular-nums}.gros small{font-size:.28em;letter-spacing:-.02em;color:var(--d)}.gros.mal output{color:#ff9a8c}",
  "#ecran{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1.15fr);gap:20px 48px;align-items:center;padding:36px 40px;border-radius:26px;background:var(--carte)}#ecran .gros{margin:6px 0 10px;font-size:clamp(110px,17vw,196px);color:var(--a)}#pistes{display:block;width:100%;height:300px}#dit{min-height:48px;margin:0 0 18px;font-size:18px;color:var(--t)}",
  ".boite{display:flex;flex-wrap:wrap;align-items:center;gap:10px 12px;margin:0;color:var(--d)}select{height:44px;padding:0 34px 0 12px;border:0;border-radius:12px;background-color:var(--creux);color:var(--t);font-weight:600}#refaire{height:44px;padding:0 18px;border-radius:12px;background:var(--creux);color:var(--t);font-weight:600}#refaire:disabled{opacity:.45;cursor:default}",
  ".deux{display:grid;grid-template-columns:1fr 1fr;gap:20px;margin-top:20px}.deux section{display:flex;flex-direction:column;padding:30px 32px 32px;border-radius:26px;background:var(--carte)}.deux .gros{margin:4px 0 6px;font-size:clamp(68px,8vw,96px)}#souris .gros{color:#ffc857}#reflexe .gros{color:#7be3b0}.deux [role=status]{min-height:48px;margin:0 0 16px;color:var(--t)}",
  ".zone{position:relative;display:block;width:100%;height:260px;margin-top:auto;border-radius:18px;background:var(--creux);overflow:hidden;touch-action:manipulation;user-select:none;-webkit-user-select:none}.zone canvas{position:absolute;inset:0;width:100%;height:100%;pointer-events:none}.zone span{position:absolute;inset:0;display:grid;place-items:center;padding:20px;text-align:center;font-size:20px;font-weight:600;pointer-events:none}#souris .zone{cursor:crosshair}",
  "#cible.attends{background:#12151b}#cible.attends span{color:var(--d)}#cible.tire{background:#7be3b0;color:#101114}#cible.tire span{place-items:start center;font-size:44px;font-weight:700}#cible.tot{background:#4a2320}#passouris{margin:14px 0 0;color:var(--d)}",
  ".montre{display:flex;justify-content:space-between;align-items:center;gap:20px 32px;margin-top:20px;padding:30px 36px;border-radius:26px;background:#1d2130}.montre h2,.regler h2{margin:0 0 6px;font-size:24px;font-weight:700;color:var(--t);letter-spacing:-.02em}.montre p{margin:0;max-width:520px;color:#b9bfcd}.liens{display:flex;flex:none;gap:10px}.liens button,.optic a{display:inline-flex;align-items:center;justify-content:center;height:50px;padding:0 22px;border-radius:14px;background:var(--a);color:#101114;font-weight:700;text-decoration:none}.liens button+button{background:#ffffff14;color:var(--t)}",
  ".regler{display:grid;grid-template-columns:1fr 1fr;gap:40px 56px;margin:64px 0 40px}.regler ol{display:grid;gap:12px;margin:16px 0 0;padding-left:24px;color:#c9cdd6}.regler li::marker{color:var(--a);font-weight:700}.optic{background:var(--carte)}.defi{margin:0 0 20px}.defi #reflexe{order:-1}.questions{margin-top:64px}.questions h3{margin:26px 0 6px;font-size:18px}.questions p{max-width:720px;margin:0;color:var(--d)}main{padding-bottom:72px}",
  "@media(max-width:800px){#ecran{grid-template-columns:minmax(0,1fr);padding:26px 22px}#pistes{height:210px}.deux,.regler{grid-template-columns:minmax(0,1fr)}.deux section{padding:24px 22px}.montre{flex-direction:column;align-items:flex-start;padding:24px 22px}.liens{width:100%;flex-wrap:wrap}.liens button{flex:1 1 200px}}",
].join("");
