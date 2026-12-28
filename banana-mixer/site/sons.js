// ---------- Soundboard : /visxeur/sons, /visxeur/soundboard en anglais (public, sans compte ni cookie) ----------
// Les bruitages de Visxeur Audio et huit répliques dites par ses voix, tous fabriqués par nous. « Piège » : l'écran devient noir et le son part tout seul.
const VX_SONS_BANDE = { adresse: "https://raw.githubusercontent.com/" + VX_DEPOT + "/8af8983f117548885d6e898379a848953c762ad5/banana-mixer/site/sons.mp3", empreinte: "sha256-WtTria7fXtg0K7leGQoLmnqj3iNUASBUMm+5LmVD2gw=" };
// Le même son en fichier (OGG, moins de 5,2 s et de 512 Ko) : ce que Discord demande pour la soundboard d'un serveur
const VX_SONS_FICHIERS = "https://raw.githubusercontent.com/" + VX_DEPOT + "/0e856016f98240b2199dd11fa749f05277443bc9/banana-mixer/";
const vxSonFichier = (s, en) => s[3] ? "native/assets/sons/" + s[0] + ".ogg" : "site/sons/" + s[0] + (s[5] ? ["-fr", "-en"][en] : "") + ".ogg";
// [clé, nom FR, nom EN, rangée, [début, durée, dessin]] ; une réplique a un deuxième morceau, en anglais. Écrit par sons-bande.py
const VX_SONS = [
  ["derriere", "Il est derrière toi !", "Behind you!", 0, [64.908, 0.934, "7769865866677310257531"], [63.668, 1.09, "1975588740732677634322"]],
  ["talent", "Skill issue", "Skill issue", 0, [88.7, 0.788, "1218988777633577654221"]],
  ["porte", "Ouvre la porte.", "Open the door.", 0, [79.053, 2.361, "6777938713204555537673"], [76.524, 2.379, "3968776400089878696432"]],
  ["lag", "C'est le lag !", "It was the lag!", 0, [70.045, 1.35, "3485799994388888653342"], [68.41, 1.485, "7596748874045635653321"]],
  ["venir", "Pas dû venir ici.", "Wrong place.", 0, [91.459, 2.075, "6998777877777544311111"], [89.638, 1.671, "6668984788776432211111"]],
  ["mission", "Mission échouée", "Mission failed", 0, [73.868, 2.507, "3493473178492327335133"], [71.544, 2.173, "3445985762324322663134"]],
  ["encore", "Encore raté", "Missed again", 0, [67.206, 1.054, "8936976569632344321100"], [65.992, 1.064, "2447953364498753221100"]],
  ["respire", "Respire.", "Breathe.", 0, [85.217, 3.333, "7878769987654433222111"], [81.564, 3.503, "8977988886544332211111"]],
  ["corne", "Corne de stade", "Stadium horn", 1, [18.151, 1.91, "9688694987898889888611"]],
  ["prout", "Prout", "Fart", 1, [37.529, 1.042, "7999888888887776554321"]],
  ["triste", "Trombone triste", "Sad trombone", 1, [56.951, 2.871, "9979787686899877654331"]],
  ["badum", "Ba dum tss", "Ba dum tss", 1, [7.201, 1.903, "5374986433222111110000"]],
  ["violon", "Violon triste", "Sad violin", 1, [59.972, 3.546, "7997889956665666665211"]],
  ["grillons", "Grillons", "Crickets", 1, [29.261, 3.702, "9467835872690488008830"]],
  ["canard", "Canard", "Duck", 1, [13.828, 0.75, "8999940189985048889983"]],
  ["boing", "Boing", "Boing", 1, [12.845, 0.832, "9987544554432222221111"]],
  ["scratch", "Scratch", "Record scratch", 1, [42.575, 0.614, "5787356743678899786552"]],
  ["bip", "Bip censure", "Censor beep", 1, [11.794, 0.902, "9999999999999999999998"]],
  ["basse", "Grosse basse", "Big bass", 2, [9.255, 2.389, "9999999999999988765432"]],
  ["suspense", "Suspense", "Suspense", 2, [47.658, 3.456, "7657559988887777763210"]],
  ["roulement", "Roulement", "Drum roll", 2, [38.721, 3.704, "2232333444455984321110"]],
  ["tada", "Tada", "Ta-da", 2, [51.263, 2.095, "7666988877777788752110"]],
  ["applaudir", "Applaudissements", "Applause", 2, [3.446, 3.605, "4788888879888776644321"]],
  ["coeur", "Battement de cœur", "Heartbeat", 2, [14.728, 3.273, "9651009562009562009472"]],
  ["gong", "Gong", "Gong", 2, [25.076, 4.035, "9987655443332222211111"]],
  ["telephone", "Vieux téléphone", "Old phone", 2, [53.509, 3.292, "9999999841169999999731"]],
  ["souffle", "Whoosh", "Whoosh", 2, [46.813, 0.694, "1123456789998876543211"]],
  ["gameover", "Game over", "Game over", 3, [23.462, 1.464, "9879788697978879877665"]],
  ["niveau", "Niveau supérieur", "Level up", 3, [35.481, 1.126, "8899889889876655443320"]],
  ["piece", "Pièce", "Coin", 3, [36.757, 0.622, "9988765544332222211111"]],
  ["juste", "Bonne réponse", "Right answer", 3, [33.113, 1.429, "9697654332222111111100"]],
  ["faux", "Mauvaise réponse", "Wrong answer", 3, [22.508, 0.804, "8746898657997568986574"]],
  ["explosion", "Explosion", "Explosion", 3, [20.21, 2.148, "9765443222211111111000"]],
  ["laser", "Laser", "Laser", 3, [34.692, 0.639, "9754359654369654322100"]],
  ["alarme", "Alarme", "Alarm", 3, [0.15, 3.146, "6778855786963677884210"]],
  ["sirene", "Sirène", "Siren", 3, [43.338, 3.325, "7989898988989989898841"]],
];

const VX_SONS_DIT = {
  titre: ["Soundboard en ligne : 36 sons à lancer ou à mettre sur Discord · Visxeur", "Online soundboard: 36 sounds to play or add to Discord · Visxeur"],
  resume: ["Corne de stade, trombone triste, « skill issue »… Appuie, ça part. Mets-les sur ton serveur Discord, enregistre les tiens, ou piège un pote : l'écran devient noir et le son part tout seul.", "Stadium horn, sad trombone, “skill issue”… Press and it plays. Put them on your Discord server, record your own, or prank a friend: the screen goes black and the sound plays by itself."],
  apercu: ["Soundboard : 36 sons", "Soundboard: 36 sounds"], recuApercu: ["Un pote t'a envoyé un son", "A friend sent you a sound"], recuResume: ["Monte le volume, puis ouvre.", "Turn the volume up, then open."],
  langue: ["English", "Français"], voix: ["Changeur de voix", "Voice changer"], telecharger: ["Télécharger", "Download"],
  h1: ["Appuie. Ça part.", "Press. It plays."], intro: ["36 sons, et les tiens.", "36 sounds, plus your own."],
  recu: ["Un pote t'a envoyé un son.", "A friend sent you a sound."], ecouter: ["Monte le volume et appuie.", "Turn it up and press."], cetait: ["C'était : %s. À ton tour.", "That was: %s. Your turn."], encore: ["Encore", "Again"],
  rangs: [["Répliques", "Lines"], ["Pour rire", "For laughs"], ["Ambiance", "Mood"], ["Jeu", "Game"]],
  miens: ["Les tiens", "Your own"], enregistrer: ["Enregistrer un son", "Record a sound"], arreter: ["Arrêter", "Stop"], fichier: ["Choisir un fichier", "Choose a file"], nom: ["Mon son %n", "My sound %n"], restent: ["Ils restent sur ton appareil.", "They stay on your device."],
  envoyer: ["L'envoyer à un pote", "Send to a friend"], discord: ["Pour mon Discord", "For my Discord"], discordDit: ["Fichier prêt. Sur Discord : Paramètres du serveur, Soundboard.", "File ready. In Discord: Server Settings, Soundboard."], pieger: ["Piéger quelqu'un", "Prank someone"], silence: ["Silence", "Silence"], supprimer: ["Supprimer", "Delete"], sur: ["Vraiment supprimer ?", "Really delete?"], lien: ["Lien copié", "Link copied"], message: ["Monte le volume et ouvre ça", "Turn the volume up and open this"],
  reseau: ["Les sons n'ont pas pu se charger. Vérifie ta connexion, puis recharge la page.", "The sounds could not load. Check your connection, then reload the page."], refus: ["Le micro est bloqué. Autorise-le dans ton navigateur, puis réessaie.", "The microphone is blocked. Allow it in your browser, then try again."], sans: ["Aucun micro trouvé.", "No microphone found."], vide: ["Je n'ai rien entendu. Réessaie plus près du micro.", "I heard nothing. Try again closer to the mic."], illisible: ["Ce fichier ne se lit pas ici. Essaie un MP3, un WAV ou un MP4.", "This file does not open here. Try an MP3, a WAV or an MP4."], plein: ["12 sons au maximum. Supprimes-en un d'abord.", "12 sounds at most. Delete one first."],
  piegeTitre: ["Piège : %s", "Prank: %s"], piegeDit: ["L'écran devient noir. Le son part tout seul. Monte le volume et garde cette page ouverte.", "The screen goes black. The sound plays by itself. Turn the volume up and keep this page open."],
  quand: [["bouge", "Quand on prend le téléphone", "When someone picks the phone up"], ["1", "Dans 1 minute", "In 1 minute"], ["5", "Dans 5 minutes", "In 5 minutes"], ["hasard", "Au hasard, encore et encore", "At random, again and again"]],
  armer: ["Armer le piège", "Set the trap"], fermer: ["Annuler", "Cancel"], pose: ["Pose-le et va-t'en", "Put it down and walk away"], pris: ["Piégé !", "Gotcha!"], sansMouvement: ["Ton téléphone ne laisse pas la page sentir ses mouvements. Choisis un autre moment.", "Your phone does not let this page feel movement. Pick another moment."],
  questions: [[
    ["Comment les lancer dans Discord ou en jeu ?", 'Avec <a href="/visxeur/telecharger#audio">Visxeur Audio</a>, gratuit sur Windows : tes potes entendent le son dans ton micro, et chaque son a sa touche.'],
    ["Comment les mettre sur mon serveur Discord ?", "Appuie sur un son, puis sur « Pour mon Discord » : le fichier se télécharge, déjà au bon format. Sur Discord, ouvre Paramètres du serveur, Soundboard, et importe-le. Tout le monde peut alors le lancer en vocal."],
    ["Je n'entends rien.", "Monte le volume pendant qu'un son joue. Sur téléphone, déconnecte aussi tes écouteurs Bluetooth."],
    ["Mes sons partent sur Internet ?", "Non. Ceux que tu ajoutes restent dans ton navigateur. Vide ses données et ils disparaissent."],
  ], [
    ["How do I play them in Discord or in game?", 'With <a href="/visxeur/download#audio">Visxeur Audio</a>, free on Windows: your friends hear the sound through your mic, and every sound has its own key.'],
    ["How do I put them on my Discord server?", "Press a sound, then “For my Discord”: the file downloads, already in the right format. In Discord, open Server Settings, Soundboard, and upload it. Everyone can then play it in voice."],
    ["I hear nothing.", "Turn the volume up while a sound is playing. On a phone, disconnect your Bluetooth earbuds too."],
    ["Do my sounds go online?", "No. The ones you add stay in your browser. Clear its data and they are gone."],
  ]],
};

async function vxSonsPage(env, request, url) {
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "sons");
  const adresses = ["/visxeur/sons", "/visxeur/soundboard"].map(p => env.URL_BOT + p), en = url.pathname === "/visxeur/sons" ? 0 : 1, x = {}, recu = VX_SONS.find(s => s[0] === url.searchParams.get("s")), suite = recu ? "?s=" + recu[0] : "";
  for (const k in VX_SONS_DIT) x[k] = VX_SONS_DIT[k][en];
  const touches = ["azertyuiopqsdfghjklmwxcvbn", "qwertyuiopasdfghjklzxcvbnm"][en] + "1234567890";
  const liste = VX_SONS.map((s, i) => { const m = s[4 + en] || s[4]; return { n: s[0], nom: s[1 + en], rang: s[3], de: m[0], dure: m[1], dessin: m[2], touche: touches[i], fichier: vxSonFichier(s, en) }; });
  const pave = s => '<button type="button" class="pave r' + s.rang + '" data-n="' + s.n + '" style="--dure:' + s.dure + 's">' + vxOnde(s.dessin) + "<b>" + s.nom + "</b><kbd>" + s.touche.toUpperCase() + "</kbd></button>";
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">' +
    "<title>" + x.titre + "</title>" + vxApercu(recu ? x.recuApercu : x.apercu, recu ? x.recuResume : x.resume, adresses[en] + suite) + '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700;800&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_SONS + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + suite + '" hreflang="' + ["en", "fr"][en] + '">' + x.langue + '</a><a href="/visxeur/' + ["voix", "voice"][en] + '">' + x.voix + '</a><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + x.telecharger + "</a></nav></header><main>" +
    (recu ? '<section id="recu"><h1>' + x.recu + '</h1><button type="button" aria-labelledby="recu-dit">' + VX_SONS_BOUTON + '</button><p id="recu-dit">' + x.ecouter + "</p></section>" : "<h1>" + x.h1 + '</h1><p class="intro">' + x.intro + "</p>") + '<p id="dit" aria-live="polite"></p>' +
    VX_SONS_DIT.rangs.map((r, i) => "<h2>" + r[en] + '</h2><div class="paves">' + liste.filter(s => s.rang === i).map(pave).join("") + "</div>").join("") +
    "<h2>" + x.miens + '</h2><div class="paves" id="miens"></div><div class="ajout"><button type="button" id="enregistrer">' + x.enregistrer + '</button><label class="bouton">' + x.fichier + '<input type="file" accept="audio/*,video/*"></label><span>' + x.restent + "</span></div>" +
    '<section class="questions">' + x.questions.map(q => "<h3>" + q[0] + "</h3><p>" + q[1] + "</p>").join("") + "</section>" + vxAutres(en, "sons") + "</main>" +
    '<div id="barre" hidden><b></b><button type="button" id="envoyer">' + x.envoyer + '</button><button type="button" id="discord">' + x.discord + '</button><button type="button" id="supprimer" hidden>' + x.supprimer + '</button><button type="button" id="pieger">' + x.pieger + '</button><button type="button" id="silence">' + x.silence + "</button></div>" +
    '<dialog id="piege" aria-labelledby="piege-t"><form method="dialog"><h2 id="piege-t"></h2><p>' + x.piegeDit + "</p>" + VX_SONS_DIT.quand.map((q, i) => '<label data-q="' + q[0] + '"><input type="radio" name="quand" value="' + q[0] + '"' + (i === 1 ? " checked" : "") + "> " + q[1 + en] + "</label>").join("") + '<p id="piege-dit" aria-live="polite"></p><div><button type="button" id="armer">' + x.armer + "</button><button>" + x.fermer + "</button></div></form></dialog>" +
    '<div id="noir" hidden><p></p><button type="button" hidden>' + x.arreter + "</button></div>" +
    "<script>(" + vxSonsJeu + ")(" + vxOnde + "," + vxPrise + "," + JSON.stringify({ liste, recu: recu ? recu[0] : null, bande: VX_SONS_BANDE, fichiers: VX_SONS_FICHIERS, adresse: adresses[en], ...Object.fromEntries(["cetait", "encore", "enregistrer", "arreter", "nom", "envoyer", "discordDit", "supprimer", "sur", "lien", "message", "reseau", "refus", "sans", "vide", "illisible", "plein", "piegeTitre", "pose", "pris", "sansMouvement"].map(k => [k, x[k]])) }) + ")</script></body></html>",
  { headers: Object.assign({}, VX_ENTETES_DL, { "Content-Security-Policy": VX_ENTETES_DL["Content-Security-Policy"].replace("connect-src", "connect-src https://raw.githubusercontent.com") }) });
}

// Le gros bouton rouge du son reçu, le même que sur l'affiche
const VX_SONS_BOUTON = '<svg viewBox="560 120 580 440" aria-hidden="true"><defs><radialGradient id="bt" cx=".4" cy=".28" r=".85"><stop offset="0" stop-color="#ff8078"/><stop offset=".45" stop-color="#f2362f"/><stop offset="1" stop-color="#b3110f"/></radialGradient></defs><ellipse cx="850" cy="452" rx="290" ry="104" fill="#c9578c"/><path d="M590 378V430A260 92 0 0 0 1110 430V378Z" fill="#0f1220"/><ellipse cx="850" cy="378" rx="260" ry="92" fill="#262b40"/><g><path d="M652 250V368A198 70 0 0 0 1048 368V250Z" fill="#8f0c0b"/><ellipse cx="850" cy="250" rx="198" ry="96" fill="url(#bt)"/><path d="M700 222A160 66 0 0 1 880 172" stroke="#ffd9d6" stroke-width="13" stroke-linecap="round" fill="none" opacity=".85"/></g></svg>';

// Le dessin d'un son : 22 traits, d'après sa force
const vxOnde = d => '<svg viewBox="0 0 88 40" preserveAspectRatio="none" aria-hidden="true"><path d="' + [...d].map((c, i) => "M" + (i * 4 + 2) + " " + (18.5 - c * 1.9) + "V" + (21.5 + c * 1.9)).join("") + '"/></svg>';

// Le micro, noté tel quel : passer par un fichier (MediaRecorder) dépend de ce que chaque navigateur sait écrire puis relire. Rend de quoi arrêter ; fini reçoit le son, ou rien
function vxPrise(c, flux, max, fini) {
  const x = new Float32Array(Math.round(max * c.sampleRate)), source = c.createMediaStreamSource(flux), prise = c.createScriptProcessor(2048, 1, 1), muet = c.createGain(); let ou = 0;
  const finir = () => {
    if (!prise.onaudioprocess) return;
    prise.onaudioprocess = null; source.disconnect(prise); prise.disconnect(); flux.getTracks().forEach(p => p.stop());
    const b = ou ? c.createBuffer(1, ou, c.sampleRate) : null; if (b) b.getChannelData(0).set(x.subarray(0, ou)); fini(b);
  };
  prise.onaudioprocess = e => { const d = e.inputBuffer.getChannelData(0), k = Math.min(d.length, x.length - ou); x.set(d.subarray(0, k), ou); ou += k; if (ou === x.length) finir(); };
  muet.gain.value = 0; source.connect(prise); prise.connect(muet); muet.connect(c.destination); return finir;
}

function vxSonsJeu(onde, prise, X) {
  "use strict";
  const un = s => document.querySelector(s), dire = (t, mal) => { un("#dit").textContent = t || ""; un("#dit").classList.toggle("mal", !!mal); }, MAX = 10;
  const sons = Object.fromEntries(X.liste.map(s => [s.n, s])), jouent = new Set();
  let c = null, sortie = null, choisi = null, bande = null, micro = null;

  // ---- Le son : la bande est lue avant le premier appui, pour partir tout de suite
  const charge = fetch(X.bande.adresse, { integrity: X.bande.empreinte }).then(r => r.arrayBuffer()).then(b => new Promise((ok, non) => new (window.OfflineAudioContext || window.webkitOfflineAudioContext)(1, 1, 44100).decodeAudioData(b, ok, non))).then(b => { bande = b; });
  charge.catch(() => dire(X.reseau, 1));
  function eveiller() {
    if (navigator.audioSession) navigator.audioSession.type = "playback";  // iPhone : joue même avec le bouton silencieux
    if (!c) { c = new (window.AudioContext || window.webkitAudioContext)(); sortie = c.createDynamicsCompressor(); sortie.connect(c.destination); }
    if (c.state !== "running") c.resume();
  }
  async function jouer(s) {
    eveiller();
    if (!s.son) { try { await charge; } catch (e) { return; } }
    const p = c.createBufferSource(); p.buffer = s.son || bande; p.connect(sortie); jouent.add(p);
    const b = s.bouton; b.classList.remove("joue"); void b.offsetWidth; b.classList.add("joue"); s.joue = p;
    p.onended = () => { jouent.delete(p); if (s.joue === p) b.classList.remove("joue"); };
    s.son ? p.start() : p.start(0, s.de, s.dure);
  }
  const taire = () => jouent.forEach(p => p.stop());
  function choisir(s) {
    choisi = s; un("#barre").hidden = false; un("#barre b").textContent = s.nom; un("#envoyer").textContent = X.envoyer; un("#envoyer").hidden = un("#discord").hidden = !!s.son; un("#supprimer").hidden = !s.son; un("#supprimer").textContent = X.supprimer;
    document.querySelectorAll(".pave").forEach(b => b.setAttribute("aria-pressed", b === s.bouton));
  }
  const brancher = s => { s.bouton.onclick = () => { dire(); jouer(s); choisir(s); }; };
  X.liste.forEach(s => { s.bouton = un('[data-n="' + s.n + '"]'); brancher(s); });
  if (X.recu) un("#recu button").onclick = () => { const s = sons[X.recu]; jouer(s); un("#recu h1").textContent = X.cetait.replace("%s", s.nom); un("#recu-dit").textContent = X.encore; choisir(s); };
  addEventListener("keydown", e => {
    if (e.ctrlKey || e.metaKey || e.altKey || e.repeat || un("#piege").open || !un("#noir").hidden) return;
    if (e.key === "Escape") return taire();
    const t = /^Digit\d$/.test(e.code) ? e.code[5] : e.key.toLowerCase(), s = X.liste.find(k => k.touche === t);
    if (s) s.bouton.click();
  });

  // ---- La barre du bas
  un("#silence").onclick = taire;
  un("#envoyer").onclick = async () => {
    const lien = X.adresse + "?s=" + choisi.n;
    if (matchMedia("(pointer: coarse)").matches && navigator.share) return navigator.share({ text: X.message, url: lien }).catch(() => {});
    try { await navigator.clipboard.writeText(lien); un("#envoyer").textContent = X.lien; } catch (e) { prompt("", lien); }
  };

  un("#discord").onclick = async () => {
    const s = choisi, b = un("#discord"); b.disabled = true;
    try {
      const r = await fetch(X.fichiers + s.fichier); if (!r.ok) throw r.status;
      const a = document.createElement("a"); a.href = URL.createObjectURL(await r.blob()); a.download = s.nom.replace(/[^\p{L}\p{N}' -]/gu, "").trim() + ".ogg"; a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 60000);
      if (choisi === s) un("#barre b").textContent = X.discordDit;
    } catch (e) { dire(X.reseau, 1); } finally { b.disabled = false; }
  };

  // ---- Les sons du joueur, gardés dans son navigateur
  const base = new Promise((ok, non) => { const o = indexedDB.open("visxeur-sons", 1); o.onupgradeneeded = () => o.result.createObjectStore("sons", { keyPath: "id" }); o.onsuccess = () => ok(o.result); o.onerror = () => non(o.error); });
  const ranger = f => base.then(b => f(b.transaction("sons", "readwrite").objectStore("sons"))).catch(() => {});  // navigation privée : le son marche, il n'est juste pas gardé
  const miens = [];
  function poser(e) {
    const pas = e.d.length / 22, h = Array.from({ length: 22 }, (_, i) => { let v = 0; for (let k = Math.floor(i * pas); k < (i + 1) * pas && k < e.d.length; k++) v = Math.max(v, Math.abs(e.d[k])); return v; }), haut = Math.max(...h) || 1;
    const s = { id: e.id, nom: e.nom, son: new AudioBuffer({ length: e.d.length, sampleRate: e.f }), bouton: document.createElement("button") };
    s.son.getChannelData(0).set(e.d); s.bouton.type = "button"; s.bouton.className = "pave r4"; s.bouton.style.setProperty("--dure", s.son.duration + "s");
    s.bouton.innerHTML = onde(h.map(v => Math.round(9 * v / haut)).join("")) + "<b></b>"; s.bouton.lastChild.textContent = e.nom;
    un("#miens").append(s.bouton); miens.push(s); brancher(s); return s;
  }
  base.then(b => { const r = b.transaction("sons").objectStore("sons").getAll(); r.onsuccess = () => r.result.forEach(poser); }).catch(() => {});
  // Une seule piste, sans les blancs des deux bouts, au même volume que les autres
  function ajouter(b, nom) {
    const f = b.sampleRate, n = Math.min(b.length, f * 600), d = new Float32Array(n);
    for (let k = 0; k < b.numberOfChannels; k++) { const p = b.getChannelData(k); for (let i = 0; i < n; i++) d[i] += p[i] / b.numberOfChannels; }
    let haut = 0; for (const v of d) haut = Math.max(haut, Math.abs(v));
    if (haut < 0.01) return dire(X.vide, 1);
    const de = Math.max(0, d.findIndex(v => Math.abs(v) > haut * 0.06) - Math.round(f * 0.03)); let a = Math.min(n, de + MAX * f); while (Math.abs(d[a - 1]) < haut * 0.03) a--;
    const t = d.slice(de, Math.min(n, a + Math.round(f * 0.05))); for (let i = 0; i < t.length; i++) t[i] *= 0.7 / haut;
    const e = { id: Date.now(), nom, f, d: t }; ranger(o => o.put(e)); const s = poser(e); dire(); jouer(s); choisir(s); s.bouton.scrollIntoView({ block: "nearest" });
  }
  const lire = o => new Promise((ok, non) => c.decodeAudioData(o, ok, non)), plein = () => miens.length > 11 && (dire(X.plein, 1), true);
  un("#supprimer").onclick = e => { if (e.target.textContent !== X.sur) { e.target.textContent = X.sur; return; } taire(); choisi.bouton.remove(); miens.splice(miens.indexOf(choisi), 1); const id = choisi.id; ranger(o => o.delete(id)); un("#barre").hidden = true; };
  un("input[type=file]").onchange = async e => {
    const f = e.target.files[0]; e.target.value = ""; if (!f || plein()) return; eveiller();
    let b; try { b = await lire(await f.arrayBuffer()); } catch (x) { return dire(X.illisible, 1); }
    ajouter(b, f.name.replace(/\.[^.]+$/, "").slice(0, 40));
  };
  un("#enregistrer").onclick = async () => {
    if (micro) return micro();
    if (plein()) return; dire(); eveiller();
    if (!navigator.mediaDevices) return dire(X.sans, 1);
    if (navigator.audioSession) navigator.audioSession.type = "play-and-record";
    taire(); const b = un("#enregistrer"); b.disabled = true; let flux;
    try { flux = await navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: false, noiseSuppression: true, autoGainControl: true } }); } catch (e) { return dire(e.name === "NotAllowedError" ? X.refus : X.sans, 1); } finally { b.disabled = false; }
    micro = prise(c, flux, MAX, r => {
      micro = null; b.textContent = X.enregistrer; b.classList.remove("rouge"); eveiller();
      if (!r) return dire(X.vide, 1);
      ajouter(r, X.nom.replace("%n", 1 + Math.max(0, ...miens.map(m => Number((m.nom.match(/\d+$/) || [0])[0])))));
    });
    b.textContent = X.arreter; b.classList.add("rouge");
  };

  // ---- Le piège : écran noir, le son part quand on prend le téléphone, à l'heure dite, ou au hasard sans arrêt
  const noir = un("#noir"), mot = un("#noir p"), stop = un("#noir button"), PAR_MOUVEMENT = matchMedia("(pointer: coarse)").matches && "DeviceMotionEvent" in window;
  let MIN = 60000, minuterie = 0, veille = null, repos = null, arme = false, boutonParti = 0;
  un('[data-q="bouge"]').hidden = !PAR_MOUVEMENT; if (PAR_MOUVEMENT) un('[value="bouge"]').checked = true;
  un("#pieger").onclick = () => { un("#piege-t").textContent = X.piegeTitre.replace("%s", choisi.nom); un("#piege-dit").textContent = ""; un("#piege").showModal(); };
  const rester = async () => { if (navigator.wakeLock && !noir.hidden) veille = await navigator.wakeLock.request("screen").catch(() => null); };
  document.addEventListener("visibilitychange", () => { if (!document.hidden && !noir.hidden) { rester(); eveiller(); } });
  function partir(encore) {
    jouer(choisi);
    if (encore) minuterie = setTimeout(() => partir(true), (1 + 3 * Math.random()) * MIN); else { arme = false; mot.textContent = X.pris; noir.classList.add("pris"); }
  }
  // Téléphone posé : on retient d'où vient la pesanteur. Pris en main, elle change de sens ou de force
  const bouger = e => {
    const g = e.accelerationIncludingGravity; if (!g || g.x === null) return;
    const v = [g.x, g.y, g.z]; if (!arme) { repos = v; return; }
    if (Math.hypot(...v.map((a, i) => a - repos[i])) > 1.8) partir();
  };
  un("#armer").onclick = async () => {
    const quand = un("[name=quand]:checked").value; eveiller();
    if (quand === "bouge") {
      if (DeviceMotionEvent.requestPermission && await DeviceMotionEvent.requestPermission().catch(() => "") !== "granted") { un("#piege-dit").textContent = X.sansMouvement; return; }
      repos = null; addEventListener("devicemotion", bouger);
    }
    taire(); un("#piege").close(); noir.hidden = false; noir.classList.remove("pris"); mot.textContent = X.pose; stop.hidden = true; rester();
    if (document.documentElement.requestFullscreen) document.documentElement.requestFullscreen().catch(() => {});
    minuterie = setTimeout(() => {
      mot.textContent = "";
      if (quand === "bouge") { if (repos) arme = true; else { desarmer(); un("#piege").showModal(); un("#piege-dit").textContent = X.sansMouvement; } }
      else minuterie = setTimeout(() => partir(quand === "hasard"), quand === "hasard" ? (1 + 3 * Math.random()) * MIN : quand * MIN);
    }, 5000);
  };
  function desarmer() { clearTimeout(minuterie); clearTimeout(boutonParti); arme = false; removeEventListener("devicemotion", bouger); noir.hidden = true; taire(); if (veille) veille.release(); veille = null; if (document.fullscreenElement) document.exitFullscreen(); }
  stop.onclick = desarmer;
  noir.onclick = e => { if (e.target === stop) return; stop.hidden = false; stop.focus(); clearTimeout(boutonParti); boutonParti = setTimeout(() => { stop.hidden = true; }, 4000); };
  addEventListener("keydown", e => { if (e.key === "Escape" && !noir.hidden) desarmer(); });
  window.vxSonsTest = { etat: () => ({ pret: !!bande, joue: jouent.size, contexte: c && c.state, choisi: choisi && choisi.nom, miens: miens.map(m => [m.nom, Math.round(m.son.duration * 100) / 100]), arme }), vite: n => { MIN = n; }, sortie: () => [c, sortie] };  // pour les essais
}

const VX_CSS_SONS = [
  ".paves{display:grid;grid-template-columns:repeat(auto-fill,minmax(168px,1fr));gap:12px}h2{margin:36px 0 12px}",
  ".pave{position:relative;display:flex;flex-direction:column;justify-content:space-between;gap:12px;height:116px;padding:14px 16px;border-radius:18px;overflow:hidden;background:var(--carte);text-align:left;touch-action:manipulation;user-select:none;-webkit-user-select:none}.pave:hover{background:#20232a}.pave:active{transform:scale(.97)}",
  ".pave svg{flex:0 1 46px;min-height:0;width:100%;overflow:visible}.pave path{fill:none;stroke:var(--c);stroke-width:2.4;stroke-linecap:round;vector-effect:non-scaling-stroke}.pave b{position:relative;font-size:16px;line-height:1.2}.pave kbd{position:absolute;right:14px;bottom:14px;color:var(--d);font:600 13px Inter,system-ui,sans-serif}",
  ".r0{--c:#ff8fc4}.r1{--c:#ffd45e}.r2{--c:#8ea6ff}.r3{--c:#57e0a5}.r4{--c:#f4f5f7}",
  ".joue{background:var(--c)!important;color:#101114}.joue path{stroke:#101114}.joue kbd{color:#101114}.joue::before{content:'';position:absolute;inset:0;background:#fff;opacity:.35;transform-origin:left;animation:lire var(--dure) linear both}@keyframes lire{from{transform:scaleX(0)}}",
  ".ajout{display:flex;flex-wrap:wrap;align-items:center;gap:12px;margin-top:12px}.ajout button,.bouton{display:inline-flex;align-items:center;height:52px;padding:0 24px;border-radius:14px;background:var(--creux);font-weight:700;cursor:pointer}.ajout .rouge{background:#ff5d5d;color:#101114}.ajout span{color:var(--d)}.bouton input{position:absolute;width:1px;height:1px;opacity:0}.bouton:focus-within{outline:2px solid var(--t);outline-offset:2px}#miens:empty{display:none}",
  "#barre{position:fixed;z-index:2;left:50%;bottom:16px;transform:translateX(-50%);display:flex;align-items:center;gap:8px;width:max-content;max-width:calc(100% - 24px);padding:10px;border-radius:20px;background:#2a2e37;box-shadow:0 12px 40px #000a}#barre b{max-width:300px;padding:0 14px;line-height:1.25;overflow-wrap:anywhere}#barre button{height:46px;padding:0 18px;border-radius:12px;background:#3a3f4b;font-weight:700;white-space:nowrap}#barre #envoyer{background:var(--a);color:#101114}main{padding-bottom:120px!important}",
  "#dit{min-height:0;margin:0}#dit:not(:empty){margin:8px 0}#recu{margin:24px 0 8px;padding:clamp(24px,4vw,44px) 24px;border-radius:26px;background:#ff8fc4;color:#101114;text-align:center}#recu h1{margin:0}#recu button{display:block;width:min(420px,100%);margin:12px auto;padding:0;background:none;touch-action:manipulation;user-select:none;-webkit-user-select:none}#recu svg{display:block;width:100%}#recu g{transition:transform .12s ease-out}#recu button:active g{transform:translateY(62px);transition-duration:.03s}#recu p{margin:0;font-size:20px;font-weight:700}",
  "dialog{width:min(440px,calc(100% - 32px));padding:26px;border:0;border-radius:24px;background:var(--carte);color:var(--t)}dialog::backdrop{background:#000a}dialog h2{margin:0 0 6px}dialog p{margin:0 0 16px;color:var(--d)}dialog label{display:flex;align-items:center;gap:12px;height:52px;padding:0 16px;margin-bottom:8px;border-radius:14px;background:var(--creux);font-weight:600;cursor:pointer}dialog input{width:20px;height:20px;margin:0;accent-color:var(--a)}dialog #piege-dit{margin:8px 0;color:#ff9a8c}dialog form>div{display:flex;gap:8px}dialog button{flex:1;height:52px;border-radius:14px;background:var(--creux);font-weight:700}#armer{background:var(--a);color:#101114}",
  "#noir{position:fixed;z-index:9;inset:0;display:grid;place-content:center;justify-items:center;gap:20px;background:#000;color:#5b6070;text-align:center;user-select:none;-webkit-user-select:none}#noir p{margin:0;font-size:22px;font-weight:700}#noir button{height:56px;padding:0 34px;border-radius:16px;background:#22252c;color:#fff;font-weight:700}.pris#noir{background:#ff8fc4;color:#101114}.pris#noir p{font-size:clamp(56px,16vw,160px);font-weight:800;letter-spacing:-.04em}",
  ".questions a{color:var(--t)}@media(pointer:coarse){.pave kbd{display:none}}@media(max-width:620px){.paves{grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}.pave{height:104px}#barre{left:12px;right:12px;width:auto;max-width:none;transform:none;flex-wrap:wrap}#barre b{flex:1 1 50%;max-width:none;padding:4px 8px}#barre button{order:2;flex:1 1 auto;padding:0 12px;font-size:15px}#barre #silence{order:1;flex:0 0 auto}nav a:nth-child(2){display:none}}@media(prefers-reduced-motion:reduce){.pave:active{transform:none}.joue::before{animation:none;opacity:0}}",
].join("");
