// ---------- Best-of : /visxeur/bestof, /visxeur/montage en anglais (public, sans compte ni cookie) ----------
// Déposer ses clips de jeu et recevoir une vidéo verticale montée sur le rythme : le cerveau de VX Optic (montage.cpp), dans le navigateur. Rien n'est envoyé.
const VX_MONTAGE_WASM = { adresse: "https://raw.githubusercontent.com/" + VX_DEPOT + "/ed837ab3fcf1044e8d612e8461547254dcfa2a70/banana-mixer/site/montage.wasm", empreinte: "sha256-3lWFBrhtIei0MDypxKDnh1sz4RQMSWk+doX1DqGIRZ4=" };

// Chaque texte en français puis en anglais
const VX_MONTAGE_DIT = {
  titre: ["Monter un best-of de ses clips de jeu, en ligne et gratuit · Visxeur", "Gaming montage maker: your best clips, cut on the beat · Visxeur"],
  resume: ["Dépose tes clips : la page trouve l'action, coupe sur le rythme et te rend une vidéo prête pour TikTok. Gratuit, sans compte, rien n'est envoyé.", "Drop your clips: the page finds the action, cuts on the beat and hands you a video ready for TikTok. Free, no account, nothing is uploaded."],
  telecharger: ["Télécharger", "Download"], voix: ["Voix", "Voice"], langue: ["English", "Français"],
  h1: ["Tes clips. Un best-of. Monté tout seul.", "Your clips. One montage. It makes itself."],
  intro: ["La page trouve l'action, coupe sur le rythme et ralentit le plus beau moment.", "This page finds the action, cuts on the beat and slows down the best moment."],
  depose: ["Dépose tes clips ici", "Drop your clips here"], depose2: ["De 1 à 12 clips, 2 minutes chacun au plus", "1 to 12 clips, 2 minutes each at most"], choisir: ["Choisir mes clips", "Choose my clips"],
  ajouter: ["Ajouter", "Add"], enlever: ["Enlever %s", "Remove %s"], action: ["Action à %s", "Action at %s"], lecture: ["Je regarde tes clips : %s sur %s…", "Looking at your clips: %s of %s…"],
  duree: ["Durée", "Length"], durees: [["15 s", "30 s", "1 min"], ["15 s", "30 s", "1 min"]],
  forme: ["Écran", "Screen"], formes: [["Plein écran", "Bandes floues"], ["Full screen", "Blurred bands"]],
  musique: ["Musique", "Music"], musiques: [["Visxeur", "La tienne", "Sans"], ["Visxeur", "Yours", "None"]],
  notes: [["Faite par Visxeur : pas de droits d'auteur, tu peux la poster.", "Choisis ta musique : les coupes tomberont sur son rythme.", "Seulement le son du jeu : pour mettre un son TikTok après."], ["Made by Visxeur: no copyright, you can post it.", "Pick your music: the cuts will land on its beat.", "Only the game's sound: for adding a TikTok sound afterwards."]],
  mot: ["Titre au début", "Title at the start"], best: ["BEST-OF", "BEST OF"], monter: ["Monter mon best-of", "Make my montage"], arreter: ["Arrêter", "Stop"],
  prepare: ["Je choisis les moments…", "Picking the moments…"], creation: ["Montage : encore %s s. Garde cette page ouverte.", "Making it: %s s left. Keep this page open."],
  garder: ["Garder la vidéo", "Save the video"], refaire: ["Changer quelque chose", "Change something"], signe: ["Monté tout seul par VX Optic", "Made by itself with VX Optic"],
  courte: ["%s s : ajoute des clips pour une vidéo plus longue.", "%s s: add clips for a longer video."],
  quitte: ["Tu as quitté la page, le montage s'est arrêté. Relance-le et reste dessus jusqu'à la fin.", "You left the page, so it stopped. Start again and stay on it until the end."],
  illisible: ["%s ne se lit pas dans ce navigateur. Un clip en MP4 passe presque toujours.", "%s can't be read in this browser. An MP4 clip almost always works."],
  long: ["%s est trop long : 2 minutes au plus.", "%s is too long: 2 minutes at most."], trop: ["12 clips au plus : les autres sont laissés de côté.", "12 clips at most: the others were left out."],
  bref: ["Aucun clip assez long : il faut au moins 2 secondes d'action.", "No clip is long enough: it takes at least 2 seconds of action."],
  son: ["Cette musique ne se lit pas ici. Essaie un MP3 ou un WAV.", "This music can't be read here. Try an MP3 or a WAV."],
  reseau: ["La page n'a pas pu charger son moteur. Vérifie ta connexion, puis réessaie.", "The page couldn't load its engine. Check your connection, then try again."],
  vieux: ["Ce navigateur ne sait pas créer de vidéo. Essaie avec Chrome, Edge ou Safari.", "This browser can't create videos. Try Chrome, Edge or Safari."],
  sans: ["Pas encore de clips ?", "No clips yet?"],
  appli: ["Avec VX Optic, les dernières secondes de ton jeu sont toujours prêtes : une touche, ou un mot dans ton micro, et le clip est gardé. Le même best-of se monte dans l'appli, sans page à garder ouverte.", "With VX Optic, the last seconds of your game are always ready: press a key, or say a word into your mic, and the clip is saved. The app makes the same montage, with no page to keep open."],
  prendre: ["Voir VX Optic", "See VX Optic"],
  prive: ["Mes clips sont envoyés quelque part ?", "Are my clips sent anywhere?"],
  prive2: ["Non. Tout se passe dans ton navigateur : tes clips ne sont ni envoyés ni gardés, et la vidéo n'existe que chez toi.", "No. Everything happens in your browser: your clips are never uploaded or stored, and the video exists only on your device."],
  comment: ["Comment la page trouve l'action ?", "How does it find the action?"],
  comment2: ["Au son. Un combat, une explosion ou un cri dépassent nettement le bruit habituel de ta partie. Elle garde les passages les plus forts, et ne montre pas deux fois la même scène.", "By the sound. A fight, an explosion or a shout stands out from what your game usually sounds like. It keeps the strongest parts, and never shows the same scene twice."],
};

async function vxMontage(env, request, url) {
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "bestof");
  const en = url.pathname === "/visxeur/montage" ? 1 : 0, x = {}, adresses = ["/visxeur/bestof", "/visxeur/montage"].map(p => env.URL_BOT + p), ici = (fr, an) => "/visxeur/" + [fr, an][en];
  for (const k in VX_MONTAGE_DIT) x[k] = VX_MONTAGE_DIT[k][en];
  const choix = (nom, dit, l, pris) => '<fieldset><legend>' + dit + "</legend><div>" + l.map((t, i) => '<label><input type="radio" name="' + nom + '" value="' + i + '"' + (i === pris ? " checked" : "") + "><span>" + t + "</span></label>").join("") + "</div></fieldset>";
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">' +
    "<title>" + x.titre + "</title>" + vxApercu(x.h1.slice(0, -1), x.resume, adresses[en]) +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_MONTAGE + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + '" hreflang="' + ["en", "fr"][en] + '">' + x.langue + '</a><a href="' + ici("voix", "voice") + '">' + x.voix + '</a><a href="' + ici("telecharger", "download") + '">' + x.telecharger + "</a></nav></header>" +
    "<main><h1>" + x.h1 + '</h1><p class="intro">' + x.intro + '</p><p id="dit" role="status"></p>' +
    '<label id="depot"><b>' + x.depose + "</b><span>" + x.depose2 + "</span><i>" + x.choisir + '</i><input type="file" id="fichiers" accept="video/*" multiple></label>' +
    '<div class="table" id="table" hidden><div class="scene"><canvas id="scene" width="1080" height="1920" aria-hidden="true"></canvas><video id="lecteur" controls playsinline hidden></video></div>' +
    '<div class="cote"><div id="reglages"><div class="clips" id="clips"></div>' +
    '<label class="mot"><span>' + x.mot + '</span><input id="mot" maxlength="30" value="' + x.best + '" autocomplete="off"></label>' +
    choix("duree", x.duree, x.durees, 1) + choix("forme", x.forme, x.formes, 0) + choix("musique", x.musique, x.musiques, 0) + '<p class="note" id="note">' + x.notes[0] + '</p><input type="file" id="son" accept="audio/*,video/*" hidden></div>' +
    '<div class="suite"><button type="button" id="monter">' + x.monter + '</button><a id="garder" hidden>' + x.garder + '</a><button type="button" id="refaire" hidden>' + x.refaire + "</button></div></div></div>" +
    '<section class="direct"><div><h2>' + x.sans + "</h2><p>" + x.appli + '</p></div><a href="' + ici("telecharger", "download") + '#optic">' + x.prendre + "</a></section>" +
    '<section class="questions"><h3>' + x.prive + "</h3><p>" + x.prive2 + "</p><h3>" + x.comment + "</h3><p>" + x.comment2 + "</p></section>" + vxAutres(en, "bestof") + "</main>" +
    "<script>(" + vxMontagePage + ")(" + JSON.stringify({ wasm: VX_MONTAGE_WASM, dit: x }).replace(/</g, "\\u003c") + ")</script></body></html>",
  { headers: Object.assign({}, VX_ENTETES_DL, { "Content-Security-Policy": VX_ENTETES_DL["Content-Security-Policy"].replace("script-src", "script-src 'wasm-unsafe-eval'").replace("connect-src", "connect-src https://raw.githubusercontent.com") + "; media-src blob:" }) });
}

function vxMontagePage(R) {
  "use strict";
  const un = s => document.querySelector(s), X = R.dit, L = 1080, H = 1920, F = 48000, toile = un("#scene"), g = toile.getContext("2d");
  const pris = nom => Number(un('input[name="' + nom + '"]:checked').value), horloge = s => Math.floor(s / 60) + ":" + String(Math.floor(s % 60)).padStart(2, "0");
  let c = null, moteur = null, clips = [], musique = null, film = null, occupe = false;

  const dire = (t, mal) => { un("#dit").textContent = t || ""; un("#dit").className = mal ? "mal" : ""; };
  const son = () => { c = c || new (window.AudioContext || window.webkitAudioContext)({ sampleRate: F }); c.resume(); if (navigator.audioSession) try { navigator.audioSession.type = "playback"; } catch (e) { /* iPhone seulement */ } return c; };
  function charger() {
    if (!moteur) {
      moteur = fetch(R.wasm.adresse, { integrity: R.wasm.empreinte }).then(r => r.arrayBuffer()).then(b => WebAssembly.instantiate(b, new Proxy({}, { get: () => new Proxy({}, { get: () => () => 0 }) }))).then(m => { m.instance.exports._initialize(); return m.instance.exports; });
      moteur.catch(() => { moteur = null; });
    }
    return moteur;
  }
  const poser = (m, pcm) => { const ou = m.place(pcm.length / 2); new Int16Array(m.memory.buffer, ou, pcm.length).set(pcm); };

  // Le son d'un fichier : gauche et droite l'un après l'autre, en 48 kHz
  async function decoder(f) {
    const b = await son().decodeAudioData(await f.arrayBuffer()), a = b.getChannelData(0), z = b.getChannelData(b.numberOfChannels > 1 ? 1 : 0), p = new Int16Array(a.length * 2);
    for (let i = 0; i < a.length; i++) { p[i * 2] = Math.max(-1, Math.min(1, a[i])) * 32767; p[i * 2 + 1] = Math.max(-1, Math.min(1, z[i])) * 32767; }
    return p;
  }
  const quand = (e, bon, delai) => new Promise((ok, non) => {
    const fini = v => { clearTimeout(minute); e.removeEventListener(bon, oui); e.removeEventListener("error", rate); v ? ok() : non(new Error(bon)); }, oui = () => fini(true), rate = () => fini(false), minute = setTimeout(rate, delai || 8000);
    e.addEventListener(bon, oui); e.addEventListener("error", rate);
  });
  function lecteur() {  // dans la page mais invisible : un iPhone ne lit pas une vidéo qui n'y est pas
    const v = document.createElement("video"); v.muted = v.playsInline = true; v.preload = "auto"; v.className = "loin"; v.setAttribute("aria-hidden", "true"); v.tabIndex = -1; document.body.append(v); return v;
  }
  async function caler(v, url, t) {  // toujours un déplacement, même minuscule : un iPhone ne charge pas d'image sans lui
    if (v.dataset.url !== url) { v.dataset.url = url; const lu = quand(v, "loadedmetadata"); v.src = url; v.load(); await lu; }
    const vu = quand(v, "seeked"); v.currentTime = Math.max(0.001, t); await vu;
  }

  // ---- Les clips : le son dit où est l'action, l'image à cet instant sert de vignette
  async function ajouter(liste) {
    if (occupe || film) return;
    const tous = [...liste].filter(f => /^video\//.test(f.type) || /\.(mp4|mov|webm|mkv|m4v)$/i.test(f.name)).sort((a, b) => a.lastModified - b.lastModified), place = 12 - clips.length;
    let probleme = tous.length > place ? X.trop : "", m;
    if (!tous.length) return;
    son(); occupe = true; un("#monter").disabled = true;
    dire(X.lecture.replace("%s", 1).replace("%s", Math.min(tous.length, place)));
    try { m = await charger(); } catch (e) { occupe = false; un("#monter").disabled = !clips.length; return dire(X.reseau, 1); }
    const v = lecteur();
    for (const [i, f] of tous.slice(0, place).entries()) {
      dire(X.lecture.replace("%s", i + 1).replace("%s", Math.min(tous.length, place)));
      const url = URL.createObjectURL(f);
      try {
        await caler(v, url, 0);
        if (!v.videoWidth) throw new Error("image");  // seul le son se lit
        if (!(v.duration <= 121) || f.size > 6e8) { probleme = X.long.replace("%s", f.name); URL.revokeObjectURL(url); continue; }
        const pcm = await decoder(f).catch(() => new Int16Array(0));  // un clip sans son : ses dernières secondes
        poser(m, pcm);
        const t = m.clip(0, v.duration), photo = document.createElement("canvas");
        await caler(v, url, Math.min(t + 0.3, v.duration - 0.1));
        photo.width = Math.min(1920, v.videoWidth); photo.height = Math.round(photo.width * v.videoHeight / v.videoWidth); photo.getContext("2d").drawImage(v, 0, 0, photo.width, photo.height);
        clips.push({ f, url, pcm, duree: v.duration, photo, t });
      } catch (e) { probleme = X.illisible.replace("%s", f.name); URL.revokeObjectURL(url); }
    }
    v.remove(); occupe = false; clips.sort((a, b) => a.f.lastModified - b.f.lastModified);
    dire(probleme, 1); montrer();
  }
  function montrer() {
    un("#depot").hidden = !!clips.length; un("#table").hidden = !clips.length; un("#monter").disabled = !clips.length;
    un("#clips").replaceChildren(...clips.map(k => {
      const d = document.createElement("div"), p = document.createElement("canvas"), t = document.createElement("span"), b = document.createElement("button");
      p.width = 320; p.height = 180; { const G = p.getContext("2d"), z = Math.max(320 / k.photo.width, 180 / k.photo.height); G.drawImage(k.photo, 160 - k.photo.width * z / 2, 90 - k.photo.height * z / 2, k.photo.width * z, k.photo.height * z); }
      t.textContent = X.action.replace("%s", horloge(k.t)); b.type = "button"; b.textContent = "×"; b.setAttribute("aria-label", X.enlever.replace("%s", k.f.name));
      b.onclick = () => { URL.revokeObjectURL(k.url); clips = clips.filter(z => z !== k); dire(); montrer(); };
      d.append(p, t, b); return d;
    }), ...(clips.length < 12 ? [un("#plus") || plus()] : []));
    apercu();
  }
  function plus() { const l = document.createElement("label"), i = document.createElement("input"); l.id = "plus"; l.textContent = X.ajouter; i.type = "file"; i.accept = "video/*"; i.multiple = true; i.onchange = () => { ajouter(i.files); i.value = ""; }; l.append(i); return l; }

  // ---- Une image du film : comme dans l'appli (Montage.h), un pas en avant à chaque coupe, un souffle à chaque temps, un éclair blanc
  const brume = document.createElement("canvas"); brume.width = 27; brume.height = 48;
  function couvrir(G, v, w, h, l, h2, y, zoom) {
    const k = Math.max(l / w, h2 / h) * zoom, sl = l / k, sh = h2 / k; G.drawImage(v, (w - sl) / 2, (h - sh) / 2, sl, sh, 0, y, l, h2);
  }
  function peindre(v, w, h, bandes, coupe, temps, titre, signe) {
    const zoom = 1 + 0.12 * Math.exp(-coupe * 9) + 0.025 * Math.exp(-temps * 11);
    if (bandes) {
      const B = brume.getContext("2d"), haut = Math.round(H * 0.44);
      couvrir(B, v, w, h, 27, 48, 0, 1); g.imageSmoothingQuality = "high"; g.drawImage(brume, 0, 0, L, H); g.fillStyle = "rgba(0,0,0,.5)"; g.fillRect(0, 0, L, H);
      couvrir(g, v, w, h, L, haut, (H - haut) / 2, zoom);
    } else couvrir(g, v, w, h, L, H, 0, zoom);
    const eclair = 0.55 * (1 - coupe / 0.12); if (eclair > 0) { g.fillStyle = "rgba(255,255,255," + eclair + ")"; g.fillRect(0, 0, L, H); }
    if (titre) etiquette(titre, H * 0.15);
    if (signe) signature();
  }
  function etiquette(t, y) {
    g.font = "700 67px Inter,system-ui,sans-serif"; g.textAlign = "center"; g.textBaseline = "middle";
    const l = [[]]; for (const m of t.split(/\s+/)) { if (l[l.length - 1].length && g.measureText([...l[l.length - 1], m].join(" ")).width > L * 0.8) l.push([]); l[l.length - 1].push(m); }
    const lignes = l.slice(0, 3).map(z => z.join(" ")), w = Math.min(L * 0.94, Math.max(...lignes.map(z => g.measureText(z).width)) + 74), h = lignes.length * 82 + 50;
    g.fillStyle = "#fff"; g.beginPath(); g.roundRect((L - w) / 2, y, w, h, 27); g.fill(); g.fillStyle = "#101114"; lignes.forEach((z, i) => g.fillText(z, L / 2, y + 25 + 82 * (i + 0.5) + 3, L * 0.86));
  }
  function signature() {
    g.font = "700 42px Inter,system-ui,sans-serif"; g.textAlign = "left"; g.textBaseline = "middle";
    const w = g.measureText(X.signe).width + 156, x = (L - w) / 2, y = H * 0.82, h = 106;
    g.fillStyle = "rgba(14,15,18,.86)"; g.beginPath(); g.roundRect(x, y, w, h, h / 2); g.fill();
    g.strokeStyle = "#5ec8ff"; g.lineWidth = 10; g.lineCap = "round"; g.beginPath(); g.arc(x + 66, y + h / 2, 25, 0.62, 5.98); g.stroke(); g.fillStyle = "#fff"; g.beginPath(); g.arc(x + 66, y + h / 2, 8, 0, 7); g.fill();
    g.fillText(X.signe, x + 116, y + h / 2 + 3);
  }
  const titre = () => un("#mot").value.trim();
  function apercu() { if (!film && clips.length) { const k = clips[0]; peindre(k.photo, k.photo.width, k.photo.height, pris("forme") === 1, 9, 9, titre(), false); } }

  // ---- Le film : le plan et la bande-son viennent du moteur, les images sont jouées et filmées en direct
  async function monter() {
    if (film) return arreter();
    const type = ["video/mp4;codecs=avc1.640028,mp4a.40.2", "video/mp4;codecs=avc1.42E028,mp4a.40.2", "video/webm;codecs=vp9,opus", "video/webm", "video/mp4"].find(z => window.MediaRecorder && MediaRecorder.isTypeSupported(z));
    if (!type || !toile.captureStream) return dire(X.vieux, 1);
    const quelle = pris("musique"), voulue = [15, 30, 60][pris("duree")], bandes = pris("forme") === 1, mot = titre();
    if (quelle === 1 && !musique) return un("#son").click();
    son(); film = { fini: false }; const moi = film;
    un("#reglages").inert = true; un("#monter").textContent = X.arreter; dire(X.prepare);
    const pool = [lecteur(), lecteur(), lecteur()], ranger = () => { pool.forEach(v => { v.pause(); v.removeAttribute("src"); v.load(); v.remove(); }); };
    let veille = null;
    try {
      const m = await charger(); await new Promise(ok => setTimeout(ok, 30));  // le temps que le message se dessine
      clips.forEach((k, i) => { poser(m, k.pcm); m.clip(i, k.duree); });
      if (quelle === 1) poser(m, musique);
      const n = m.planifier(quelle, voulue), battement = m.temps(), plan = Array.from({ length: n }, (_, i) => { const [k, de, a, v, lent, lent2, d] = new Float64Array(m.memory.buffer, m.plan() + i * 56, 7); return { k: clips[k], de, a, v, lent, lent2, d }; });
      if (!n) throw new Error("bref");
      let total = 0; for (const p of plan) { p.t = total; total += p.d; }
      let pose = null; for (const i of plan.map((_, i) => i).sort((a, b) => plan[a].de - plan[b].de).sort((a, b) => clips.indexOf(plan[a].k) - clips.indexOf(plan[b].k))) { if (pose !== plan[i].k) { pose = plan[i].k; poser(m, pose.pcm); } m.part(i); }
      const N = m.mixer(), pcm = new Int16Array(m.memory.buffer, m.mixe(), N * 2), bande = c.createBuffer(2, N, F);
      for (let z = 0; z < 2; z++) { const d = bande.getChannelData(z); for (let i = 0; i < N; i++) d[i] = pcm[i * 2 + z] / 32768; }
      // Chaque prise démarre un peu avant sa coupe, cachée : un lecteur met parfois un dixième de seconde à partir
      const avance = p => Math.min(0.25, p.de), preparer = i => { if (plan[i]) { plan[i].v0 = pool[i % 3]; plan[i].pret = caler(pool[i % 3], plan[i].k.url, plan[i].de - avance(plan[i])).catch(() => {}); } };
      [0, 1, 2].forEach(preparer); await Promise.all(plan.slice(0, 3).map(p => p.pret));
      if (moi.fini) throw new Error(moi.pourquoi || "stop");
      if (navigator.wakeLock) veille = await navigator.wakeLock.request("screen").catch(() => null);
      const vers = c.createMediaStreamDestination(), flux = toile.captureStream(30), bouts = [], s = c.createBufferSource(); flux.addTrack(vers.stream.getAudioTracks()[0]);
      s.buffer = bande; s.connect(vers); s.connect(c.destination);
      const mag = new MediaRecorder(flux, { mimeType: type, videoBitsPerSecond: 1e7, audioBitsPerSecond: 192e3 }), t0 = c.currentTime + 0.4;
      const p0 = plan[0]; peindre(p0.v0, p0.v0.videoWidth, p0.v0.videoHeight, bandes, 9, 9, mot, false);
      mag.ondataavailable = e => { if (e.data.size) bouts.push(e.data); };
      const pose2 = new Promise(ok => { mag.onstop = ok; });
      un(".scene").scrollIntoView({ block: "center", behavior: "smooth" });
      s.start(t0); let i = 0, vues = 0;
      await new Promise((ok, non) => (function battre() {
        if (moi.fini) { s.stop(); if (mag.state !== "inactive") mag.stop(); return non(new Error(moi.pourquoi || "stop")); }
        const t = c.currentTime - t0;
        if (t >= 0 && mag.state === "inactive") mag.start();
        if (t >= total) return ok();
        while (plan[i + 1] && t >= plan[i + 1].t) { plan[i].v0.pause(); preparer(i + 3); i++; }
        for (const p of [plan[i], plan[i + 1]]) if (p && !p.parti && t >= p.t - avance(p)) { p.parti = true; p.pret.then(() => p.v0.play()).catch(() => {}); }
        const p = plan[i], e = t - p.t, lente = p.v < 1 && e >= p.lent - p.de && e < p.lent - p.de + (p.lent2 - p.lent) / p.v, v = p.v0;
        if (v.playbackRate !== (lente ? p.v : 1)) v.playbackRate = lente ? p.v : 1;
        if (v.readyState >= 2 && t >= 0) { peindre(v, v.videoWidth, v.videoHeight, bandes, i ? e : 9, quelle === 2 ? 9 : t % battement, t < battement * 4 ? mot : "", t > total - battement * 4); vues++; }
        dire(X.creation.replace("%s", Math.ceil(total - t))); requestAnimationFrame(battre);
      })());
      mag.stop(); await pose2; flux.getTracks().forEach(z => z.stop());
      const blob = new Blob(bouts, { type: type.split(";")[0] }), v = un("#lecteur");
      moi.fait = { blob, total, vues, plan: plan.map(p => [clips.indexOf(p.k), p.de, p.a, p.t]) };
      v.poster = toile.toDataURL("image/jpeg", 0.8); v.src = URL.createObjectURL(blob); v.hidden = false; toile.hidden = true;  // sans affiche, un iPhone montre un rectangle vide
      un("#monter").hidden = true; un("#garder").hidden = un("#refaire").hidden = false; un("#garder").href = v.src; un("#garder").download = "visxeur-best-of" + (type.includes("mp4") ? ".mp4" : ".webm");
      dire(total < voulue * 0.8 ? X.courte.replace("%s", Math.round(total)) : ""); un("#garder").focus();
    } catch (e) {
      film = null; un("#reglages").inert = false; apercu();
      dire({ bref: X.bref, stop: "", quitte: X.quitte }[e.message] ?? X.reseau, 1);
    }
    un("#monter").textContent = X.monter; ranger(); if (veille) veille.release();
  }
  function arreter(pourquoi) { if (film && !film.fait) { film.fini = true; film.pourquoi = pourquoi; } }
  un("#monter").onclick = monter;
  document.addEventListener("visibilitychange", () => { if (document.hidden) arreter("quitte"); });
  un("#refaire").onclick = () => {
    const v = un("#lecteur"); v.pause(); URL.revokeObjectURL(v.src); v.removeAttribute("src"); v.hidden = true; toile.hidden = false;
    film = null; un("#reglages").inert = false; un("#garder").hidden = un("#refaire").hidden = true; un("#monter").hidden = false; dire(); apercu();
  };
  un("#garder").onclick = async e => {  // sur un téléphone, la feuille de partage ; sur un PC, le fichier
    const f = new File([film.fait.blob], un("#garder").download, { type: film.fait.blob.type });
    if (!matchMedia("(pointer: coarse)").matches || !navigator.canShare || !navigator.canShare({ files: [f] })) return;
    e.preventDefault(); try { await navigator.share({ files: [f] }); } catch (x) { if (x.name !== "AbortError") { const a = document.createElement("a"); a.href = un("#garder").href; a.download = f.name; a.click(); } }
  };

  un("#fichiers").onchange = e => { ajouter(e.target.files); e.target.value = ""; };
  document.querySelectorAll('input[name="musique"]').forEach(i => { i.onchange = () => { un("#note").textContent = i.value === "1" && musique ? musique.nom : X.notes[i.value]; if (i.value === "1" && !musique) un("#son").click(); }; });
  document.querySelectorAll('input[name="forme"]').forEach(i => { i.onchange = apercu; });
  un("#mot").oninput = apercu;
  un("#son").onchange = async e => {
    const f = e.target.files[0]; e.target.value = ""; if (!f) return;
    try { musique = await decoder(f); musique.nom = f.name; dire(); if (pris("musique") === 1) un("#note").textContent = f.name; } catch (x) { dire(X.son, 1); }
  };
  document.querySelector('input[name="musique"][value="1"]').onclick = () => { if (musique) un("#son").click(); };  // déjà choisie : en changer
  addEventListener("dragover", e => { e.preventDefault(); un("#depot").classList.add("dessus"); });
  addEventListener("dragleave", e => { if (!e.relatedTarget) un("#depot").classList.remove("dessus"); });
  addEventListener("drop", e => { e.preventDefault(); un("#depot").classList.remove("dessus"); ajouter(e.dataTransfer.files); });
  document.fonts.ready.then(apercu);
  window.vxMontageTest = { ajouter, etat: () => ({ clips: clips.map(k => [k.f.name, k.duree, k.t, k.pcm.length / 96000]), occupe, film: film && film.fait }) };  // pour les essais
}

const VX_CSS_MONTAGE = [
  ".loin{position:fixed;left:0;top:0;width:2px;height:2px;opacity:.01;pointer-events:none}",
  "#depot{position:relative;display:grid;place-content:center;justify-items:center;gap:6px;min-height:380px;border-radius:24px;background:var(--carte);outline:2px dashed #3a3f4a;outline-offset:-14px;cursor:pointer;text-align:center;transition:background .15s,outline-color .15s}#depot b{font-size:26px;letter-spacing:-.02em}#depot span{color:var(--d)}",
  "#depot i{display:grid;place-items:center;height:58px;margin-top:20px;padding:0 30px;border-radius:16px;background:var(--a);color:#101114;font-style:normal;font-weight:700}#depot input,#plus input{position:absolute;inset:0;opacity:0;cursor:pointer;font-size:0}#depot:hover,#depot.dessus{background:var(--creux);outline-color:var(--a)}#depot:focus-within,#plus:focus-within{outline:2px solid var(--t)}",
  ".table{display:grid;grid-template-columns:360px minmax(0,1fr);gap:36px;align-items:start}.table .scene{display:block;height:640px;width:360px;background:var(--carte);border-radius:24px}.table .scene canvas,.table .scene video{display:block;width:100%;height:100%;image-rendering:auto}",
  "#reglages{display:grid;gap:22px;transition:opacity .15s}#reglages[inert]{opacity:.4}",
  ".clips{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px}.clips div{position:relative;aspect-ratio:16/9;border-radius:14px;overflow:hidden;background:var(--creux)}.clips canvas{display:block;width:100%;height:100%}.clips span{position:absolute;left:6px;bottom:6px;padding:2px 8px;border-radius:8px;background:#0e0f12d9;font-size:12px;font-weight:600}",
  ".clips button{position:absolute;right:0;top:0;width:40px;height:40px;background:none;font-size:22px;line-height:1;text-shadow:0 0 6px #000,0 0 2px #000}#plus{position:relative;display:grid;place-items:center;aspect-ratio:16/9;border-radius:14px;background:var(--carte);color:var(--d);font-weight:600;cursor:pointer}#plus:hover{color:var(--t)}",
  ".mot{display:grid;gap:8px}.mot span,legend{color:var(--d);font-weight:500}#mot{height:52px;padding:0 18px;border:0;border-radius:14px;background:var(--creux);font-weight:600}",
  "fieldset{margin:0;padding:0;border:0;min-width:0}legend{padding:0;margin-bottom:8px}fieldset div{display:flex;gap:4px;padding:4px;border-radius:14px;background:var(--creux)}fieldset label{position:relative;flex:1;cursor:pointer}fieldset input{position:absolute;inset:0;opacity:0;cursor:pointer}fieldset label span{display:grid;place-items:center;height:44px;border-radius:11px;color:var(--d);font-weight:600;transition:background .12s,color .12s}fieldset input:checked+span{background:var(--t);color:#101114}fieldset input:focus-visible+span{outline:2px solid var(--a);outline-offset:2px}",
  ".note{margin:-10px 0 0;color:var(--d);font-size:15px;overflow-wrap:anywhere}.suite{display:flex;flex-wrap:wrap;gap:10px;margin-top:26px}.suite button,.suite a,.direct a{display:grid;place-items:center;height:58px;padding:0 28px;border-radius:16px;background:var(--creux);font-weight:700;text-decoration:none;color:var(--t)}.suite #monter,.suite #garder,.direct a{background:var(--a);color:#101114}#monter,#garder{flex:1 0 auto}#monter:disabled{opacity:.45;cursor:default}",
  ".direct{display:flex;justify-content:space-between;align-items:center;gap:32px;margin-top:56px;padding:28px 32px;border-radius:24px;background:var(--carte)}.direct h2{margin:0 0 6px}.direct p{max-width:680px;margin:0;color:var(--d)}.direct a{flex:none}",
  "@media(max-width:860px){.table{grid-template-columns:minmax(0,1fr);gap:22px}.table .scene{height:min(66vh,560px);width:auto;aspect-ratio:9/16;margin:0 auto}#depot{min-height:300px;padding:0 20px}.direct{display:block;padding:22px 20px}.direct a{margin-top:18px}}@media(max-width:560px){.clips{grid-template-columns:repeat(2,minmax(0,1fr))}.suite{position:sticky;bottom:12px;margin-top:0}.suite button,.suite a{flex:1 0 auto;padding:0 18px}#reglages{margin-bottom:26px}#reglages[inert]{display:none}}",
  "@media(prefers-reduced-motion:reduce){#depot,#reglages,fieldset label span{transition:none}}",
].join("");
