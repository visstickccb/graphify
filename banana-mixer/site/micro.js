// ---------- Test micro : /visxeur/micro, /visxeur/mic en anglais (public, sans compte ni cookie) ----------
// Parler cinq secondes, s'entendre comme les autres nous entendent, puis réglé par Visxeur Audio : le moteur de l'appli (micro.cpp), dans le navigateur. Rien n'est envoyé.
const VX_MICRO_WASM = { adresse: "https://raw.githubusercontent.com/" + VX_DEPOT + "/4aed4256808df58705174099df65e6def59bba99/banana-mixer/site/micro.wasm", empreinte: "sha256-n+vqKdPZHVrSOglYLzRRemga9/UcObcaSomfAZDk61s=" };

// Ce que valent les mesures de micro.cpp, du plus gênant au moins gênant. Le texte de cette fonction est recopié dans la page.
function vxMicro() {
  // m : { voix (dB), bruit (dB sous la voix), ecrase (part d'échantillons), aigus (dB) }. Rend le verdict et l'état de chaque ligne, 0 : rien à dire
  function juger(m) {
    const volume = m.voix < -38 ? "peine" : m.voix < -27 ? "bas" : m.voix > -9 ? "fort" : 0, bruit = m.bruit < 18 ? "couvre" : m.bruit < 28 ? "piece" : m.bruit < 40 ? "peu" : 0;
    const ecrase = m.ecrase > 0.0005 ? "ecrase" : 0, aigus = m.aigus < -45 ? "telephone" : 0;
    return { volume, bruit, ecrase, aigus, verdict: ecrase || aigus || (volume === "peine" ? volume : 0) || (bruit === "couvre" || bruit === "piece" ? bruit : 0) || volume || "bon" };
  }
  return { juger };
}

// Chaque texte en français puis en anglais
const VX_MICRO = {
  titre: ["Test micro en ligne : écoute-toi, et trouve ce qui cloche · Visxeur", "Mic test online: hear yourself and find what's wrong · Visxeur"],
  apercu: ["Tes potes t'entendent comment ?", "How do your friends hear you?"],
  resume: ["Parle cinq secondes : tu entends ton micro comme les autres l'entendent, et tu sais quoi corriger. Gratuit, sans compte, rien n'est envoyé.", "Speak for five seconds: hear your mic the way others do, and learn what to fix. Free, no account, nothing is uploaded."],
  langue: ["English", "Français"], voix: ["Voix", "Voice"], telecharger: ["Télécharger", "Download"],
  h1: ["Tes potes t'entendent comment ?", "How do your friends hear you?"],
  intro: ["Parle cinq secondes. Tu t'entends, et tu sais ce qui cloche.", "Speak for five seconds. Hear yourself, and know what's wrong."],
  tester: ["Tester mon micro", "Test my mic"], avant: ["Trois secondes de silence, puis tu parles.", "Three seconds of silence, then you speak."],
  chut: ["Chut…", "Shh…"], chut2: ["Ne dis rien : j'écoute le bruit de ta pièce.", "Don't say anything: I'm listening to your room."],
  parle: ["Parle !", "Speak!"], parle2: ["Normalement, comme à tes potes. Raconte ta dernière partie.", "Normally, like with your friends. Tell me about your last game."],
  calcul: ["J'écoute…", "Listening…"],
  refus: ["Micro refusé. Autorise-le dans les réglages de cette page, puis réessaie.", "Microphone blocked. Allow it in this page's settings, then try again."],
  sans: ["Aucun micro ici. Branche-le, ou ouvre cette page dans Chrome, Edge ou Safari.", "No microphone here. Plug one in, or open this page in Chrome, Edge or Safari."],
  reseau: ["Le test n'a pas pu se charger. Vérifie ta connexion, puis réessaie.", "The test couldn't load. Check your connection, then try again."],
  muet: ["Ton micro n'envoie rien.", "Your mic sends nothing."], muet2: ["Regarde s'il y a un bouton muet sur ton casque, ou choisis un autre micro.", "Look for a mute button on your headset, or choose another mic."],
  silence: ["Je ne t'ai presque pas entendu.", "I barely heard you."], silence2: ["Rapproche-toi du micro, monte-le dans Windows, ou choisis-en un autre.", "Get closer to the mic, raise it in Windows, or choose another one."],
  verdicts: [
    { bon: "Ton micro est bon.", ecrase: "Ta voix sature.", telephone: "Ton micro sonne comme un téléphone.", peine: "On t'entend à peine.", bas: "Ta voix est un peu basse.", fort: "Ta voix est très forte.", couvre: "Le bruit couvre presque ta voix.", piece: "On entend trop ta pièce." },
    { bon: "Your mic is good.", ecrase: "Your voice is clipping.", telephone: "Your mic sounds like a phone call.", peine: "People can barely hear you.", bas: "Your voice is a bit low.", fort: "Your voice is very loud.", couvre: "Noise almost covers your voice.", piece: "Your room is too loud." },
  ],
  brut: ["Ton micro, tel quel", "Your mic, as it is"], regle: ["Avec Visxeur Audio", "With Visxeur Audio"], ecouter: ["Écouter", "Listen"], comparer: ["Compare avec l'autre", "Now try the other one"],
  // Chaque ligne : son nom, puis pour chaque état ce qu'on entend et quoi faire
  lignes: [{
    volume: ["Volume", { 0: ["Bien réglé"], peine: ["Beaucoup trop bas", "Monte le micro dans Windows : Paramètres, Système, Son, Entrée. Et parle à une main de lui."], bas: ["Un peu bas", "Monte le micro dans Windows : Paramètres, Système, Son, Entrée."], fort: ["Très fort", "Baisse le micro dans Windows, ou recule un peu."] }],
    bruit: ["Bruit", { 0: ["Silencieux"], peu: ["Un peu, rien de gênant"], piece: ["On entend ta pièce", "Éloigne le micro du ventilateur et du clavier, et rapproche-le de ta bouche."], couvre: ["Presque aussi fort que toi", "Éloigne le micro du ventilateur et du clavier, et rapproche-le de ta bouche."] }],
    ecrase: ["Saturation", { 0: ["Aucune"], ecrase: ["Le son s'écrase quand tu parles", "Baisse le micro dans Windows jusqu'à ce que ça disparaisse. Aucun logiciel ne le répare après coup."] }],
    aigus: ["Clarté", { 0: ["Toutes les fréquences de ta voix"], telephone: ["Qualité d'appel téléphonique", "Un casque Bluetooth fait ça dès que son micro s'allume. Prends un autre micro, et garde le casque pour écouter."] }],
  }, {
    volume: ["Volume", { 0: ["Just right"], peine: ["Far too low", "Raise the mic in Windows: Settings, System, Sound, Input. And speak a hand away from it."], bas: ["A bit low", "Raise the mic in Windows: Settings, System, Sound, Input."], fort: ["Very loud", "Lower the mic in Windows, or move back a little."] }],
    bruit: ["Noise", { 0: ["Quiet"], peu: ["A little, nothing annoying"], piece: ["Your room can be heard", "Move the mic away from the fan and the keyboard, and closer to your mouth."], couvre: ["Almost as loud as you", "Move the mic away from the fan and the keyboard, and closer to your mouth."] }],
    ecrase: ["Clipping", { 0: ["None"], ecrase: ["The sound breaks up when you speak", "Lower the mic in Windows until it stops. No software repairs it afterwards."] }],
    aigus: ["Clarity", { 0: ["The full range of your voice"], telephone: ["Phone call quality", "A Bluetooth headset does this as soon as its mic turns on. Use another mic, and keep the headset for listening."] }],
  }],
  bas2: ["Même réglé, ton micro reste trop bas : monte-le d'abord dans Windows.", "Even tuned, your mic stays too low: raise it in Windows first."],
  micro: ["Micro testé", "Mic tested"], numero: ["Micro %s", "Mic %s"], refaire: ["Refaire le test", "Test again"],
  direct: ["Ce son, en direct sur Discord et en jeu", "This sound, live on Discord and in games"],
  appli: ["Visxeur Audio règle le volume, le bruit et le timbre de ton micro tout seul, avec le même test. C'est dans la version gratuite, pour Windows.", "Visxeur Audio tunes your mic's volume, noise and tone by itself, with this same test. It's in the free version, for Windows."],
  prendre: ["Voir Visxeur Audio", "See Visxeur Audio"],
  questions: [[
    ["Mes potes ne m'entendent pas sur Discord, alors que le test marche ?", "Ton micro va bien. Dans Discord, ouvre Paramètres, Voix et vidéo, et choisis le même micro en périphérique d'entrée. En jeu, c'est pareil : le jeu écoute souvent un autre micro."],
    ["Le test ne reçoit rien ?", "Cherche le bouton muet du casque. Ensuite, dans Windows : Paramètres, Confidentialité et sécurité, Microphone, et autorise les applications à y accéder."],
    ["Pourquoi ma voix est étouffée avec un casque Bluetooth ?", "La plupart des casques Bluetooth n'envoient pas un bon son et une bonne voix en même temps. Dès que le micro s'allume, la voix passe en qualité d'appel, et souvent le son du jeu aussi."],
    ["Ma voix est envoyée quelque part ?", "Non. Tout se passe dans ton navigateur : rien n'est envoyé ni gardé, et l'enregistrement disparaît quand tu fermes la page."],
  ], [
    ["My friends can't hear me on Discord, but the test works?", "Your mic is fine. In Discord, open Settings, Voice & Video, and pick the same mic as input device. Same in games: they often listen to another mic."],
    ["The test receives nothing?", "Look for the mute button on your headset. Then in Windows: Settings, Privacy & security, Microphone, and let apps access it."],
    ["Why is my voice muffled with a Bluetooth headset?", "Most Bluetooth headsets can't send good sound and a good voice at the same time. As soon as the mic turns on, your voice drops to call quality, and often the game's sound does too."],
    ["Is my voice sent anywhere?", "No. Everything happens in your browser: nothing is uploaded or stored, and the recording is gone when you close the page."],
  ]],
};

async function vxTestMicro(env, request, url) {
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "micro");
  const en = url.pathname === "/visxeur/mic" ? 1 : 0, x = {}, adresses = ["/visxeur/micro", "/visxeur/mic"].map(p => env.URL_BOT + p);
  for (const k in VX_MICRO) x[k] = VX_MICRO[k][en];
  const piste = (id, nom) => '<button type="button" class="piste" id="' + id + '" aria-pressed="false"><b>' + nom + "</b><small>" + x.ecouter + '</small><canvas aria-hidden="true"></canvas></button>';
  const page = Object.fromEntries(Object.entries(x).filter(([k]) => !["titre", "apercu", "resume", "langue", "voix", "telecharger", "h1", "intro", "direct", "appli", "prendre", "questions", "brut", "regle", "refaire", "micro"].includes(k)));
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">' +
    "<title>" + x.titre + "</title>" + vxApercu(x.apercu, x.resume, adresses[en]) +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_VOIX + VX_CSS_MICRO + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + '" hreflang="' + ["en", "fr"][en] + '">' + x.langue + '</a><a href="/visxeur/' + ["voix", "voice"][en] + '">' + x.voix + '</a><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + x.telecharger + "</a></nav></header>" +
    "<main><h1>" + x.h1 + '</h1><p class="intro">' + x.intro + "</p>" +
    '<div class="banc"><div id="ecoute"><button type="button" id="rond" aria-label="' + x.tester + '"><svg viewBox="0 0 100 100" aria-hidden="true"><circle cx="50" cy="50" r="46"/><circle id="fait" cx="50" cy="50" r="46" pathLength="100"/></svg><svg id="dessin" viewBox="0 0 24 24" aria-hidden="true"><path d="' + VX_VOIX[0][5] + '"/></svg><span id="reste" aria-hidden="true"></span></button>' +
    '<div role="status"><b id="etat">' + x.tester + '</b><p id="suite2">' + x.avant + "</p></div></div>" +
    '<div id="bilan" hidden><h2 id="verdict" tabindex="-1"></h2><div class="deux"><div>' + piste("brut", x.brut) + piste("regle", x.regle) + '<p id="faible" hidden>' + x.bas2 + '</p></div><dl id="lignes"></dl></div></div>' +
    '<div class="pied" id="pied" hidden><label>' + x.micro + '<select id="lequel"></select></label><button type="button" id="refaire">' + x.refaire + "</button></div></div>" +
    '<section class="direct"><div><h2>' + x.direct + "</h2><p>" + x.appli + '</p></div><a href="/visxeur/' + ["telecharger", "download"][en] + '#audio">' + x.prendre + "</a></section>" +
    '<section class="questions">' + x.questions.map(q => "<h3>" + q[0] + "</h3><p>" + q[1] + "</p>").join("") + "</section>" + vxAutres(en, "micro") + "</main>" +
    "<script>(" + vxMicroPage + ")((" + vxMicro + ")()," + JSON.stringify({ wasm: VX_MICRO_WASM, dit: page }).replace(/</g, "\\u003c") + ")</script></body></html>",
  { headers: Object.assign({}, VX_ENTETES_DL, { "Content-Security-Policy": VX_ENTETES_DL["Content-Security-Policy"].replace("script-src", "script-src 'wasm-unsafe-eval'").replace("connect-src", "connect-src https://raw.githubusercontent.com") }) });
}

function vxMicroPage(M, R) {
  "use strict";
  const un = s => document.querySelector(s), X = R.dit, CALME = 3, TOUT = 8.5, DEBUT = 2.4;  // DEBUT : on s'écoute à partir de là, la pièce d'abord, puis la voix
  let c = null, moteur = null, enCours = false, joue = null, sons = [], pics = [], sommet = 1, voulu = "";

  const sortie = type => { if (navigator.audioSession) try { navigator.audioSession.type = type; } catch (e) { /* iPhone seulement */ } };
  const dire = (titre, dessous, mal) => { un("#etat").textContent = titre; un("#suite2").textContent = dessous || ""; un("#ecoute").classList.toggle("mal", !!mal); };
  function charger() {
    if (!moteur) {
      moteur = fetch(R.wasm.adresse, { integrity: R.wasm.empreinte }).then(r => r.arrayBuffer()).then(b => WebAssembly.instantiate(b, new Proxy({}, { get: () => new Proxy({}, { get: () => () => 0 }) }))).then(m => { m.instance.exports._initialize(); return m.instance.exports; });
      moteur.catch(() => { moteur = null; });
    }
    return moteur;
  }

  // ---- Le test : trois secondes de silence, puis la voix
  function repos(mal) {
    enCours = false; un("#rond").disabled = false; un("#ecoute").className = mal ? "mal" : ""; un("#reste").textContent = ""; un("#fait").style.strokeDashoffset = 100; un("#rond").style.setProperty("--fort", 0);
  }
  async function tester() {
    if (enCours) return;
    enCours = true; taire(); charger().catch(() => {}); un("#bilan").hidden = un("#pied").hidden = true; un("#ecoute").hidden = false; un("#rond").disabled = true; dire(X.tester, "");
    const echec = (titre, dessous) => { repos(true); dire(titre, dessous, true); un("#rond").focus(); };
    if (!navigator.mediaDevices) return echec(X.sans);
    c = c || new (window.AudioContext || window.webkitAudioContext)(); c.resume(); sortie("play-and-record");
    let flux;
    try { flux = await navigator.mediaDevices.getUserMedia({ audio: Object.assign({ echoCancellation: false, noiseSuppression: false, autoGainControl: false }, voulu ? { deviceId: { exact: voulu } } : {}) }); }
    catch (e) { voulu = ""; return echec(e.name === "NotAllowedError" ? X.refus : X.sans); }
    lister(flux.getAudioTracks()[0]);
    const f = c.sampleRate, n = Math.round(TOUT * f), x = new Float32Array(n), source = c.createMediaStreamSource(flux), prise = c.createScriptProcessor(2048, 1, 1), muet = c.createGain();
    let ou = 0, dit = "";
    muet.gain.value = 0; source.connect(prise); prise.connect(muet); muet.connect(c.destination); un("#ecoute").classList.add("ecoute");
    prise.onaudioprocess = e => {
      const d = e.inputBuffer.getChannelData(0), k = Math.min(d.length, n - ou); if (!k) return;
      x.set(d.subarray(0, k), ou); ou += k;
      let s = 0; for (const v of d) s += v * v;
      const t = ou / f, parle = t >= CALME, etat = parle ? "parle" : "chut";
      un("#rond").style.setProperty("--fort", Math.min(1, Math.sqrt(s / d.length) * 6).toFixed(3)); un("#fait").style.strokeDashoffset = 100 - 100 * t / TOUT;
      un("#reste").textContent = Math.max(1, Math.ceil((parle ? TOUT : CALME) - t));
      if (dit !== etat) { dit = etat; dire(X[etat], X[etat + "2"]); un("#ecoute").classList.toggle("parle", parle); }
      if (ou === n) { prise.onaudioprocess = null; source.disconnect(); prise.disconnect(); flux.getTracks().forEach(p => p.stop()); finir(x, f, echec); }
    };
  }
  async function finir(x, f, echec) {
    un("#ecoute").className = "calcul"; un("#reste").textContent = ""; un("#rond").style.setProperty("--fort", 0); dire(X.calcul, ""); sortie("playback");
    let haut = 0; for (const v of x) haut = Math.max(haut, Math.abs(v));
    if (haut < 0.0003) return un("#pied").hidden = false, echec(X.muet, X.muet2);
    let m; try { m = await charger(); } catch (e) { return echec(X.reseau); }
    await new Promise(r => setTimeout(r, 60));  // le temps d'afficher « J'écoute » : le calcul prend la main une demi-seconde
    const ici = m.place(x.length); new Float32Array(m.memory.buffer, ici, x.length).set(x);
    const dit = m.regler(f, CALME), r = [...new Float64Array(m.memory.buffer, dit, 8)];  // l'adresse d'abord : la mémoire peut avoir grandi
    if (!r[0]) return un("#pied").hidden = false, echec(X.silence, X.silence2);
    sons = [x, new Float32Array(m.memory.buffer, m.apres(), x.length)].map(d => { const p = d.slice(Math.round(DEBUT * f)), b = c.createBuffer(1, p.length, f); b.getChannelData(0).set(p); return b; });
    montrer(M.juger({ voix: r[1], bruit: r[2], ecrase: r[5], aigus: r[6] }), r[7]);
  }

  // ---- Le bilan
  function montrer(j, faible) {
    repos(); un("#ecoute").hidden = true; un("#bilan").hidden = un("#pied").hidden = false; un("#faible").hidden = !faible;
    un("#verdict").textContent = X.verdicts[j.verdict];
    un("#lignes").replaceChildren(...["volume", "bruit", "ecrase", "aigus"].map(k => {
      const [nom, etats] = X.lignes[k], e = etats[j[k]], ligne = document.createElement("div"), dt = document.createElement("dt"), dd = document.createElement("dd"), b = document.createElement("b");
      dt.textContent = nom; b.textContent = e[0]; dd.append(b); if (e[1]) { const p = document.createElement("p"); p.textContent = e[1]; dd.append(p); ligne.className = "mal"; }
      ligne.append(dt, dd); return ligne;
    }));
    const N = 90; sommet = 0;
    pics = sons.map(b => { const d = b.getChannelData(0), p = d.length / N; return Array.from({ length: N }, (_, i) => { let h = 0; for (let k = Math.floor(i * p); k < (i + 1) * p && k < d.length; k += 3) h = Math.max(h, Math.abs(d[k])); sommet = Math.max(sommet, h); return h; }); });
    dessiner(); un("#verdict").focus({ preventScroll: true }); un(".banc").scrollIntoView({ block: "nearest" });
  }
  const pistes = [un("#brut"), un("#regle")];
  function dessiner() {
    pistes.forEach((p, i) => {
      const t = p.querySelector("canvas"), r = t.getBoundingClientRect(), k = Math.min(2, devicePixelRatio || 1), g = t.getContext("2d"), ici = joue && joue.i === i ? (c.currentTime - joue.t0) / sons[0].duration : 2;
      if (!r.width || !pics[i]) return;
      t.width = r.width * k; t.height = r.height * k; g.fillStyle = getComputedStyle(p).getPropertyValue("--c");
      const e = t.width / pics[i].length, l = e * 0.55;
      pics[i].forEach((h, n) => { const y = Math.max(l, h / sommet * t.height); g.globalAlpha = n / pics[i].length <= ici ? 1 : 0.3; g.beginPath(); g.roundRect(n * e, (t.height - y) / 2, l, y, l / 2); g.fill(); });
    });
    if (joue) requestAnimationFrame(dessiner);
  }
  function taire() { if (joue) { joue.s.onended = null; joue.s.stop(); joue = null; } pistes.forEach(p => { p.setAttribute("aria-pressed", false); p.querySelector("small").textContent = X.ecouter; }); }
  // D'une piste à l'autre au milieu d'un mot : la même seconde, l'autre son
  function ecouter(i) {
    const ou = joue && joue.i !== i ? Math.max(0, c.currentTime - joue.t0) : 0, encore = !joue || joue.i !== i;
    taire(); if (!encore) return dessiner();
    c.resume(); const s = c.createBufferSource(); s.buffer = sons[i]; s.connect(c.destination); s.start(0, ou); joue = { i, s, t0: c.currentTime - ou };
    s.onended = () => { taire(); dessiner(); };
    pistes[i].setAttribute("aria-pressed", true); pistes[i].querySelector("small").textContent = X.comparer; dessiner();
  }
  pistes.forEach((p, i) => { p.onclick = () => ecouter(i); });

  // ---- Quel micro : la liste n'a de noms qu'une fois l'accord donné
  async function lister(piste) {
    const l = (await navigator.mediaDevices.enumerateDevices()).filter(d => d.kind === "audioinput" && d.deviceId !== "communications"), ici = piste.getSettings().deviceId;
    un("#lequel").replaceChildren(...l.map((d, i) => new Option(d.label || X.numero.replace("%s", i + 1), d.deviceId, false, d.deviceId === ici)));
  }
  un("#lequel").onchange = e => { voulu = e.target.value; tester(); };
  un("#rond").onclick = un("#refaire").onclick = tester;
  addEventListener("resize", () => { if (!joue) dessiner(); });
}

const VX_CSS_MICRO = [
  ".banc{padding:44px 40px;border-radius:26px;background:var(--carte)}",
  "#ecoute{display:grid;justify-items:center;gap:30px;padding:16px 0;text-align:center}#etat{font-size:28px;letter-spacing:-.02em}#suite2{min-height:24px;margin:4px 0 0;color:var(--d)}#ecoute.mal #etat{color:#ff9a8c}",
  "#rond{--fort:0;position:relative;display:grid;padding:0;place-items:center;width:216px;height:216px;border-radius:50%;background:var(--creux);color:var(--a)}#rond:hover{filter:none;background:#282c35}#rond:disabled{cursor:default;background:var(--creux)}#rond>*{grid-area:1/1}",
  "#rond::before{content:'';position:absolute;inset:0;z-index:-1;border-radius:50%;background:var(--a);opacity:.14;transform:scale(calc(1 + var(--fort)*.5));transition:transform .09s linear}#ecoute{position:relative;z-index:0}",
  "#rond svg:first-child{width:216px;height:216px;transform:rotate(-90deg)}#rond circle{fill:none;stroke:#ffffff12;stroke-width:3}#rond #fait{stroke:var(--d);stroke-dasharray:100;stroke-dashoffset:100;stroke-linecap:round;opacity:0;transition:stroke-dashoffset .09s linear}.ecoute #fait,.calcul #fait{opacity:1!important}.parle #fait,.calcul #fait{stroke:var(--a)!important}",
  "#dessin{width:84px;height:84px}.ecoute #dessin{display:none}#reste{font-size:76px;font-weight:700;letter-spacing:-.04em;color:var(--t);font-variant-numeric:tabular-nums}.calcul #fait{stroke-dashoffset:75!important}.calcul #rond svg:first-child{animation:tourne 1s linear infinite}@keyframes tourne{to{transform:rotate(270deg)}}",
  "#verdict{margin:0 0 26px;font-size:clamp(28px,4vw,40px);line-height:1.15;letter-spacing:-.03em}#verdict:focus{outline:0}.deux{display:grid;grid-template-columns:minmax(0,1.15fr) minmax(0,1fr);gap:36px;align-items:start}.deux>div{display:grid;gap:12px}",
  ".piste{--c:#c3c8d2;display:grid;grid-template-columns:1fr auto;gap:12px 16px;align-items:baseline;padding:18px 20px;border-radius:18px;background:var(--creux);text-align:left}#regle{--c:#8ea6ff}.piste b{font-size:17px;color:var(--c)}.piste small{color:var(--d);font-size:14px}.piste canvas{grid-column:1/3;width:100%;height:76px}.piste[aria-pressed=true]{box-shadow:inset 0 0 0 2px var(--c)}",
  "#faible{margin:0;color:var(--d);font-size:15px}dl{display:grid;gap:18px;margin:0}dl div{display:grid;grid-template-columns:104px minmax(0,1fr);gap:0 14px}dt{color:var(--d)}dd{margin:0}dd b{font-weight:600}dd p{margin:3px 0 0;color:var(--d);font-size:15px}dl .mal b{color:#ff9a8c}",
  ".pied{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:14px 24px;margin-top:32px}.pied label{display:flex;align-items:center;gap:12px;min-width:0;color:var(--d)}.pied select{min-width:0;max-width:340px;color:var(--t)}#refaire{height:48px;padding:0 24px;border-radius:14px;background:var(--creux);font-weight:600}",
  "@media(max-width:820px){.banc{padding:28px 20px}.deux{grid-template-columns:minmax(0,1fr);gap:28px}}@media(max-width:480px){#rond,#rond svg:first-child{width:184px;height:184px}.pied label{display:grid;gap:6px;width:100%}.pied select{width:100%;max-width:none;height:44px}#refaire{width:100%}dl div{grid-template-columns:88px minmax(0,1fr)}}",
  "@media(prefers-reduced-motion:reduce){#rond::before,#fait{transition:none!important}.calcul #rond svg:first-child{animation:none}}",
].join("");
