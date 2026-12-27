// « 5 secondes pour trouver l'armoire » : filme une base en vertical, avec la voix et le son, prête pour TikTok. Tout se passe dans le navigateur.
import { lisible, milieu } from './construire.js';
import { voisins } from './plan.js';
import { creerVue } from './plan3d.js';
import { base, creerPartie } from './raid-regles.js';
import { son } from './son.js';
import { poste, tirer } from './tir.js';

const EN = document.documentElement.lang === 'en', VERT = '#b9f34a', TC = [.73, .95, .29], L = 1080, H = 1920, CX = 516;   // un peu à gauche : les boutons de TikTok sont à droite
const T = EN ? {
  titre: 'TikTok video', filmer: 'Film it', filme: s => `Filming, ${s} s so far. Keep this page in front of you.`, pret: 'About 25 seconds, with voice and sound. A different base every time.', sienne: 'About 25 seconds, with voice and sound.', autre: 'Another base', fermer: 'Close', garder: 'Save the video', envoyer: 'Send the video', copier: 'Copy the caption', copie: 'Copied',
  fini: 'Done. Watch it, then post it.', coupe: 'The recording stopped because you left the page. Film it again.', vieux: 'This browser can’t make videos. Open this page in Chrome or Edge.', petite: 'This base is too small for the game: it needs at least three rooms on the cupboard’s floor.',
  accroches: [['5 seconds', 'to find', 'the cupboard'], ['5 seconds', 'where’s the', 'tool cupboard?'], ['5 seconds', 'to plan', 'this raid'], ['5 seconds', 'find my', 'tool cupboard']], ou: 'Where is it?', ecris: 'Write your answer', cetait: x => `It was ${x}`, soufre: 'sulfur', nouvelle: ['A new base', 'every day'],
  texte: '5 seconds to find the tool cupboard 🧱 A, B or C? #rust #rustgame #gaming #fyp', voix: [[.1, 2.34], [2.74, 2.06], [5.1, 2.27], [7.67, 2.59], [10.55, 1], [11.85, .74], [12.89, .63], [13.82, .74], [14.86, .71], [15.87, 2.69]],
} : {
  titre: 'Vidéo TikTok', filmer: 'Filmer', filme: s => `Ça tourne depuis ${s} s. Garde cette page devant toi.`, pret: 'Environ 25 secondes, avec la voix et le son. Une base différente à chaque fois.', sienne: 'Environ 25 secondes, avec la voix et le son.', autre: 'Une autre base', fermer: 'Fermer', garder: 'Enregistrer la vidéo', envoyer: 'Envoyer la vidéo', copier: 'Copier le texte', copie: 'Copié',
  fini: 'C’est prêt. Regarde-la, puis poste-la.', coupe: 'Le film s’est arrêté parce que tu as quitté la page. Refais-le.', vieux: 'Ce navigateur ne sait pas créer de vidéo. Ouvre cette page avec Chrome ou Edge.', petite: 'Cette base est trop petite pour le jeu : il faut au moins trois pièces à l’étage de l’armoire.',
  accroches: [['5 secondes', 'pour trouver', 'l’armoire'], ['5 secondes', 'elle est où,', 'l’armoire ?'], ['5 secondes', 'pour préparer', 'ce raid'], ['5 secondes', 'trouve', 'mon armoire']], ou: 'Elle est où ?', ecris: 'Écris ta réponse', cetait: x => `C’était la ${x}`, soufre: 'soufre', nouvelle: ['Une nouvelle base', 'chaque jour'],
  texte: '5 secondes pour trouver l’armoire 🧱 A, B ou C ? #rust #rustfr #rustgame #gaming', voix: [[.1, 1.7], [2.1, 1.65], [4.04, 1.99], [6.33, 1.92], [8.55, .93], [9.78, .78], [10.86, .81], [11.98, .83], [13.11, .9], [14.32, 2.99]],
};
const nb = n => Math.round(n).toLocaleString(EN ? 'en-GB' : 'fr-FR').replace(/\s/g, ' '), borne = x => Math.max(0, Math.min(1, x)), rebond = k => 1 + 2.4 * (k - 1) ** 3 + 1.4 * (k - 1) ** 2, police = t => `condensed 740 ${t}px Archivo, sans-serif`;
const tourner = (de, a) => a + 2 * Math.PI * Math.round((de - a) / (2 * Math.PI));

// Une base qui se filme bien : un seul étage, assez de pièces pour hésiter, un raid ni trop court ni trop long.
const pieces = P => Object.keys(P.b.cellules).filter(c => P.couverte(`${c}@${P.b.p[P.tc].niv}`)), filmable = P => P.parfait && !P.b.p[P.tc].niv && P.b.p.every(p => p.niv < 1 || ['sol', 'trappe', 'echelle'].includes(p.t)) && pieces(P).length > 5 && P.parfait.pas.length > 2 && P.parfait.pas.length < 6 && P.parfait.pas.reduce((s, x) => s + x.n, 0) < 15;
export function baseAFilmer(structures, hasard = Math.random) {
  let P; for (let k = 0; k < 60; k++) { const n = 100000 + Math.floor(hasard() * 899999), o = base(n, structures); P = creerPartie(o.b, o.sac, structures); P.n = n; if (filmable(P)) break; } return P;
}
// L'armoire et deux autres pièces, les plus écartées possible à l'image pour que les lettres ne se touchent pas. De gauche à droite : A, B, C.
export function choisir(P, projeter) {
  const n = P.b.p[P.tc].niv, tc = P.b.p[P.tc].r[0], l = pieces(P).map(c => { const g = milieu(P.b.cellules[c]), [x, y] = projeter([g[0], n * 3 + 3.2, -g[1]]); return { c, g, x, y }; }), t = l.find(o => o.c === tc), d = (a, b) => Math.hypot(a.x - b.x, a.y - b.y); let mieux = null, m = -1;
  if (t) for (const a of l) for (const b of l) if (a !== t && b !== t && a.c < b.c) { const e = Math.min(d(a, b), d(a, t), d(b, t)); if (e > m) { m = e; mieux = [t, a, b]; } }
  return mieux?.sort((a, b) => a.x - b.x).map(o => ({ ...o, bonne: o === t, ecart: m }));
}

let numero = Math.floor(Math.random() * 3);
// sienne : { b, sac } pour filmer la base d'un joueur, null pour une base au hasard.
export async function ouvrir({ structures, sienne, fermer }) {
  const D = document.createElement('dialog'); D.id = 'film'; D.setAttribute('aria-labelledby', 'film-titre');
  D.innerHTML = `<h2 id="film-titre">${T.titre}</h2><canvas width="${L}" height="${H}"></canvas><video controls playsinline hidden></video><p role="status"></p><button type="button" class="p">${T.filmer}</button><a class="p" hidden></a><div class="deux"><button type="button">${sienne ? T.copier : T.autre}</button><button type="button">${T.fermer}</button></div>`;
  const q = s => D.querySelector(s), toile = q('canvas'), g = toile.getContext('2d'), film = q('video'), dit = q('p'), bouton = q('button.p'), lien = q('a'), [autre, sortir] = D.querySelectorAll('.deux button'), scene = document.createElement('canvas'); Object.assign(scene.style, { position: 'fixed', left: '-9999px', width: L / 2 + 'px', height: H / 2 + 'px' });
  document.body.append(scene, D); D.showModal(); const taille = [L, H], W = creerVue(scene, { taille }), type = ['video/mp4;codecs=avc1.640028,mp4a.40.2', 'video/mp4;codecs=avc1.42E028,mp4a.40.2', 'video/webm;codecs=vp9,opus', 'video/webm', 'video/mp4'].find(x => window.MediaRecorder && MediaRecorder.isTypeSupported(x));
  await document.fonts.load(police(100)).catch(() => {});

  /* ---------- L'image : la 3D, puis les mots par-dessus ---------- */
  let P, plan, V, cam = null, arret = false, enCours = false, url = null, fichier, lettres = [], avant = 0, ecarts = [], boucle = 0; const mots = new Set(), anims = new Set(), t = () => performance.now() / 1000;
  const vivre = () => { if (arret) throw new Error('arret'); }, pause = async s => { await new Promise(ok => setTimeout(ok, s * 1000)); vivre(); }, jouer = (d, f) => new Promise(ok => { const z = t(); anims.add(() => { const k = borne((t() - z) / d); f(k); if (k === 1) ok(); return k === 1; }); });
  // Un mot est peint une fois sur sa petite image, puis seulement déplacé : l'ombre coûte cher.
  const mot = (lignes, y, o = {}) => { const m = { y, a: 0, s: 1, ...o, ecrire(l) { const c = m.c = document.createElement('canvas'); c.width = 1000; c.height = l.reduce((s, x) => s + x.t * .98, 0) + 80; const x = c.getContext('2d'); x.textAlign = 'center'; x.shadowColor = '#000d'; x.shadowBlur = 40; x.shadowOffsetY = 5; let h = 30; for (const { m: txt, t: gros, c: teinte = '#fff' } of l) { let z = gros; do x.font = police(z--); while (x.measureText(txt).width > 940); h += gros * .98; x.fillStyle = teinte; x.fillText(txt, 500, h - gros * .2); } } }; m.ecrire(lignes); mots.add(m); return m; };
  const pastille = (y, dessin, o) => { const m = { y, a: 0, s: 1, dessin, ...o }; mots.add(m); return m; }, entre = (m, d = .28) => jouer(d, k => { m.a = Math.min(1, k * 4); m.s = .5 + .5 * rebond(k); }), sort = (m, d = .16) => jouer(d, k => { m.a = 1 - k; }).then(() => mots.delete(m));
  let eclair = 0; const flash = () => jouer(.28, k => { eclair = .85 * (1 - k); });
  function peindre(ms) {
    if (avant && !enCours && ecarts.push(ms - avant) > 24) { ecarts.sort((a, b) => a - b); if (ecarts[12] > 27) [taille[0], taille[1]] = [720, 1280]; ecarts = []; }   // une carte graphique lente : l'image 3D est plus petite, les mots restent nets
    const dt = Math.min(.1, (ms - avant) / 1000); avant = ms; for (const a of [...anims]) if (a()) anims.delete(a);
    if (cam) for (const k in cam) W.v[k] += (cam[k] - W.v[k]) * (1 - Math.exp(-dt * 5.6));
    W.dessiner(ms); const f = g.createRadialGradient(L / 2, H * .56, 0, L / 2, H * .56, H * .62); f.addColorStop(0, '#2a3125'); f.addColorStop(1, '#0c0e0c'); g.globalAlpha = 1; g.fillStyle = f; g.fillRect(0, 0, L, H); g.drawImage(scene, 0, 0, L, H);
    for (const o of lettres) { const [x, y] = W.projeter([o.g[0], P.b.p[P.tc].niv * 3 + 3.2, -o.g[1]]); o.m.x = x * 2; o.m.y = y * 2; }
    for (const m of mots) { if (!m.a) continue; g.save(); g.globalAlpha = m.a; g.translate(m.x ?? CX, m.y); g.scale(m.s, m.s); m.dessin ? m.dessin() : g.drawImage(m.c, -500, 0); g.restore(); }
    if (eclair > .01) { g.globalAlpha = eclair; g.fillStyle = '#fff'; g.fillRect(0, 0, L, H); }
  }
  const tourne = ms => { peindre(ms); boucle = requestAnimationFrame(tourne); }, bulle = (texte, y, l, h, r, gros) => pastille(y, () => { g.shadowColor = '#000b'; g.shadowBlur = 40; g.fillStyle = VERT; g.beginPath(); g.roundRect(-l / 2, -h / 2, l, h, r); g.fill(); g.shadowColor = 'transparent'; g.fillStyle = '#10150a'; g.font = police(gros); g.textAlign = 'center'; g.fillText(texte, 0, gros * .35); });

  /* ---------- Le son : les bruits du jeu, la voix, un battement ---------- */
  let c, fx, tempo, sortie, voix; const muet = son.muet;
  async function preparerSon() {
    if (c) return; son.muet = false; c = son.contexte(); if (!c) return; const mix = c.createDynamicsCompressor(), fort = c.createGain(); sortie = c.createMediaStreamDestination(); fx = c.createGain(); mix.threshold.value = -16; mix.ratio.value = 5; fort.gain.value = 1.35; fx.connect(mix).connect(fort); fort.connect(sortie); fort.connect(c.destination); fx.mix = mix; son.vers = fx;
    try { voix = await c.decodeAudioData(await (await fetch(new URL(`./voix/film-${EN ? 'en' : 'fr'}.mp3`, import.meta.url))).arrayBuffer()); } catch { voix = null; }   // sans la voix, le film se fait quand même
  }
  const ton = (de, a, d, v, dans = 0, forme = 'sine', vers = fx) => { if (!c) return; const z = c.currentTime + dans, o = c.createOscillator(), n = c.createGain(); o.type = forme; o.frequency.setValueAtTime(de, z); o.frequency.exponentialRampToValueAtTime(a, z + d); n.gain.setValueAtTime(v, z); n.gain.exponentialRampToValueAtTime(.0008, z + d); o.connect(n).connect(vers); o.start(z); o.stop(z + d); };
  const dire = i => { if (!voix) return; const [de, d] = T.voix[i], s = c.createBufferSource(), n = c.createGain(), z = c.currentTime; s.buffer = voix; n.gain.value = 1.15; s.connect(n).connect(fx.mix); s.start(z, de - .02, d + .1); fx.gain.cancelScheduledValues(z); fx.gain.setTargetAtTime(.3, z, .02); fx.gain.setTargetAtTime(1, z + d, .12); };
  const coup = () => ton(118, 34, .6, .5);

  /* ---------- Le film ---------- */
  const voir = (sans, cadrer = false) => W.charger(plan, { cadrer, sans });
  function poser() {
    P = sienne ? creerPartie(sienne.b, sienne.sac, structures) : baseAFilmer(structures); plan = lisible(P.b); V = voisins(P.b.cellules); const [, ox, oy] = P.b.p[P.tc].r; P.tour = Math.atan2(-ox, oy) + 2 * Math.PI;
    anims.clear(); mots.clear(); lettres = []; cam = null; eclair = 0; W.calmer(); W.marges(0, 0, 250, 150); voir(new Set(), true); Object.assign(W.v, { niv: 99, haut: .5, zoom: 1.02, tour: P.tour - 1.5 }); P.accroche = sienne ? 3 : numero++ % 3;
    const [a, ...r] = T.accroches[P.accroche]; P.titre = mot([{ m: a, t: 224, c: VERT }, ...r.map(m => ({ m, t: 170 }))], 210, { a: 1 }); film.hidden = lien.hidden = true; toile.hidden = bouton.hidden = false; dit.textContent = sienne ? T.sienne : T.pret; if (url) URL.revokeObjectURL(url); url = null;
  }
  async function scenario() {
    const n = P.b.p[P.tc].niv, haut = { x: 0, y: 0, z: 0, zoom: .97, haut: 1.12, tour: P.tour }, cote = z0 => { const z = t(); W.animer(() => t() - z < z0 ? (W.v.tour = P.tour - 1.5 + (t() - z) * .42, true) : false); };
    if (sienne) { const l = pieces(P).map(c => milieu(P.b.cellules[c])), [x, y] = milieu(l), garde = { ...W.v }; W.cadrer([x, n * 3 + 1, -y], 3.5 * (2.2 + Math.max(...l.map(g => Math.hypot(g[0] - x, g[1] - y))))); if (W.v.zoom > haut.zoom) for (const k of ['x', 'y', 'z', 'zoom']) haut[k] = W.v[k]; Object.assign(W.v, garde); }   // une base derrière une enceinte : on filme la maison, pas le mur
    // 1. La base fermée tourne : l'accroche.
    cote(2.2); coup(); entre(P.titre, .22); dire(P.accroche); await pause(Math.max(1.75, T.voix[P.accroche][1] - .25)); cam = { ...haut }; await pause(.6);
    // 2. Le toit s'ouvre : cinq secondes, sans rien montrer.
    sort(P.titre, .1); son.depart(); coup(); flash(); voir(P.caches(n, 'tous')); const s = mot([{ m: '5', t: 380, c: VERT }], 180, { a: 1 }); let der = 0;
    await jouer(5, k => { const r = 5 - k * 5, x = Math.ceil(r) || 1; if (x !== der) { der = x; s.ecrire([{ m: String(x), t: 380, c: x < 3 ? '#ff6a4d' : VERT }]); if (r > 0) { ton(x > 2 ? 660 : 880, x > 2 ? 655 : 875, .4, .22); ton(300, 150, .1, .2); if (x < 3) ton(1320, 1310, .25, .09, .5); } } s.s = 1 + .22 * Math.max(0, r % 1 - .75) * 4; }); vivre();
    // 3. Le toit se referme : A, B ou C ?
    mots.delete(s); son.boum(.5); flash(); voir(new Set()); const choix = choisir(P, W.projeter), ou = mot([{ m: T.ou, t: 190 }], 250), rep = mot([{ m: T.ecris, t: 92 }], 460); entre(ou, .24); await pause(.25); dire(4);
    for (const [i, o] of choix.entries()) { const l = Math.min(160, o.ecart * 1.8); o.m = bulle('ABC'[i], 0, l, l, l / 2, l * .72); lettres.push(o); ton(420, 250, .13, .4); entre(o.m, .3); await pause(.27); } entre(rep); await pause(2.05);
    // 4. On vérifie : le raid le moins cher.
    sort(ou); sort(rep); for (const o of lettres) sort(o.m, .2); await pause(.12); dire(5); for (let k = 0; k < 75; k++) { ton(112, 46, .24, .26, k * .4, 'sine', tempo); ton(5200, 3800, .03, .02, k * .4 + .2, 'square', tempo); }
    let soufre = 0; const cpt = mot([{ m: '0', t: 156 }, { m: T.soufre, t: 62, c: '#c9cfc2' }], 230), ecrire = x => cpt.ecrire([{ m: nb(x), t: 156 }, { m: T.soufre, t: 62, c: '#c9cfc2' }]); entre(cpt);
    for (const pas of P.parfait.pas) {
      const dehors = pas.de === 'dehors', m = W.milieu(pas.i), de = poste(P.b, V, pas, m), [ici, h] = pas.de.split('@'), z = dehors ? null : milieu(P.b.cellules[ici]), garde = { ...W.v }; W.cadrer(dehors ? m : [(z[0] + m[0]) / 2, h * 3 + 1, (m[2] - z[1]) / 2], dehors ? 17 : 14);
      const but = { x: W.v.x, y: W.v.y, z: W.v.z, zoom: W.v.zoom, haut: dehors ? .42 : .92, tour: tourner(garde.tour, dehors ? Math.atan2(de[0] - m[0], de[2] - m[2]) + .5 : garde.tour + .22) }; Object.assign(W.v, garde); cam = but; await pause(dehors ? .62 : .3);
      const fois = Math.ceil(pas.n / 6); while (!P.a.tombees.has(pas.i)) { const a = P.a.soufre(); if (!await tirer(W, P.a, { i: pas.i, x: pas.x, de, fois, vers: m.map((x, k) => x + (Math.random() - .5) * (k === 1 ? 1.2 : .8)), vite: () => 5, vivant: () => !arret })) vivre(); soufre = P.a.soufre(); jouer(.16, k => { ecrire(a + (soufre - a) * k); cpt.s = 1 + .14 * (1 - k); }); if (!P.a.tombees.has(pas.i)) await pause(.05); }
      voir(P.caches(+pas.vers.split('@')[1] || 0)); await pause(.3);
    }
    // 5. L'armoire.
    const g0 = milieu(P.b.cellules[P.b.p[P.tc].r[0]]), garde = { ...W.v }, bon = choix.findIndex(o => o.bonne); voir(P.caches(n)); W.cadrer([g0[0], n * 3 + 1, -g0[1]], 12); cam = { x: W.v.x, y: W.v.y, z: W.v.z, zoom: W.v.zoom, haut: .9, tour: garde.tour + .5 }; Object.assign(W.v, garde);
    if (!P.a.tombees.has(P.tc)) { const m = W.milieu(P.tc); W.marquer(P.tc, TC, .5); for (let k = 0; k < 60; k++) W.fumer(m, { v: [Math.random() * 5 - 2.5, 3 + Math.random() * 4, Math.random() * 5 - 2.5], vie: 1.6, t0: .11, t1: .03, a: 1, c: [1.4, 2.6, .5], feu: 1, monte: -4 }); }
    [0, 4, 7, 12, 16].forEach((x, i) => { const f = 392 * 2 ** (x / 12); ton(f, f, .9, .1, i * .055); }); tempo?.gain.setTargetAtTime(.4, c.currentTime, .05); coup(); dire(6 + bon); const rev = mot([{ m: T.cetait('ABC'[bon]), t: 200, c: VERT }], 1400); entre(rev, .26); await pause(1.9);
    // 6. À toi.
    sort(rev); sort(cpt); W.marquer(null); cam = { ...haut, haut: .72, zoom: .96, tour: W.v.tour + .7 }; await pause(.15); dire(9); entre(mot([{ m: T.nouvelle[0], t: 150 }, { m: T.nouvelle[1], t: 150, c: VERT }], 220), .24); for (let k = 0; k < 24; k++) { const f = [49, 49, 58.27, 65.41][k >> 2 & 3]; ton(f * 2, f * 2, .18, .11, k * .2, 'sawtooth'); } coup(); await pause(1);
    ton(420, 250, .13, .4); entre(bulle('vx.visstickcb.workers.dev/base', 1440, 880, 124, 16, 72)); await pause(3.2);
  }
  async function filmer() {
    if (!type || !toile.captureStream) { dit.textContent = T.vieux; return; }
    bouton.hidden = true; autre.disabled = true; await preparerSon(); enCours = true; const flux = toile.captureStream(30), bouts = []; if (sortie) flux.addTrack(sortie.stream.getAudioTracks()[0]);
    const mag = new MediaRecorder(flux, { mimeType: type, videoBitsPerSecond: 12e6, audioBitsPerSecond: 192e3 }), t0 = t(), sec = setInterval(() => { dit.textContent = T.filme(Math.round(t() - t0)); }, 500), quitte = () => { if (document.hidden) arret = 'coupe'; }; document.addEventListener('visibilitychange', quitte); mag.ondataavailable = e => { if (e.data.size) bouts.push(e.data); }; const fin = new Promise(ok => { mag.onstop = ok; });
    P.titre.a = 0; if (c) { tempo = c.createGain(); tempo.connect(fx); } mag.start(); let bon = true; try { await scenario(); } catch (e) { bon = false; if (!arret) console.error(e); } mag.stop(); tempo?.disconnect(); await fin; clearInterval(sec); document.removeEventListener('visibilitychange', quitte); flux.getTracks()[0].stop(); enCours = false; if (!D.isConnected) return; autre.disabled = false;
    if (!bon) { arret = false; if (!sienne) numero--; poser(); dit.textContent = T.coupe; return; }
    const ext = type.includes('mp4') ? 'mp4' : 'webm'; fichier = new File(bouts, `raid-${P.n || 'base'}.${ext}`, { type: type.split(';')[0] }); url = URL.createObjectURL(fichier); film.src = lien.href = url; lien.download = fichier.name; const envoi = matchMedia('(pointer: coarse)').matches && navigator.canShare?.({ files: [fichier] });
    lien.textContent = envoi ? T.envoyer : T.garder; lien.onclick = e => { if (envoi) { e.preventDefault(); navigator.share({ files: [fichier], text: T.texte }).catch(() => {}); } }; toile.hidden = true; film.hidden = lien.hidden = false; dit.replaceChildren(T.fini + ' '); const b = document.createElement('button'); b.type = 'button'; b.className = 'copier'; b.textContent = T.copier; b.onclick = copier; dit.append(b);
  }
  const copier = async e => { const b = e.currentTarget, x = b.textContent; try { await navigator.clipboard.writeText(T.texte); b.textContent = T.copie; } catch { prompt('', T.texte); } setTimeout(() => { b.textContent = x; }, 2000); };
  const partir = () => { arret = 'ferme'; cancelAnimationFrame(boucle); D.remove(); W?.detruire(); scene.remove(); if (url) URL.revokeObjectURL(url); son.muet = muet; son.vers = null; fx?.disconnect(); fermer(); };
  sortir.onclick = () => D.close(); D.addEventListener('close', partir); autre.onclick = sienne ? copier : poser; bouton.onclick = filmer;
  if (!W) { bouton.hidden = autre.hidden = true; dit.textContent = T.vieux; return; }
  poser(); boucle = requestAnimationFrame(tourne); peindre(performance.now()); if (sienne && !choisir(P, W.projeter)) { bouton.hidden = autre.hidden = true; dit.textContent = T.petite; }
  if (location.hostname === 'localhost') window.FILM = { get P() { return P; }, get fichier() { return fichier; }, W, taille };
}
