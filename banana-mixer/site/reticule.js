// ---------- Créateur de réticule : /visxeur/reticule, /visxeur/crosshair en anglais (public, sans compte ni cookie) ----------
// Lire et écrire les codes de Valorant, de CS2 et de VX Optic, et dessiner le réticule. Mêmes règles que Crosshair.h et CrossDisplay.cpp.
// Dans la page (son texte y est recopié) comme ici, pour l'image de l'aperçu.
function vxMire() {
  const F = 0, T = 1, E = 2, G = 3, P = 4, O = 5, H = 6, S = 7, L = 8, C = 9, CO = 10,  // forme, taille, épaisseur, écart, point, opacité, couleur (3), contour (2)
    TH = 18, DT = 19, DH = 20, DE = 21, DG = 22, DO = 23;  // taille en haut et en bas (-1 : pareil) ; traits du dehors : taille, en haut et en bas, épaisseur, écart, opacité
  const BORNES = [[0, 8, 0], [1, 120, 12], [1, 16, 2], [0, 60, 4], [0, 24, 0], [10, 100, 100], [0, 360, 130], [0, 100, 100], [10, 100, 100], [0, 6, 1], [0, 100, 80], [-300, 300, 0], [-300, 300, 0], [0, 1, 0], [0, 40, 0], [0, 1, 1], [0, 1, 1], [1, 10, 5],
    [-1, 120, -1], [0, 40, 0], [-1, 40, -1], [1, 16, 2], [0, 60, 10], [0, 100, 35]];
  const ALPHABET = "ABCDEFGHJKLMNOPQRSTUVWXYZabcdefhijkmnopqrstuvwxyz23456789";
  const VALORANT = [[255, 255, 255], [0, 255, 0], [127, 255, 0], [223, 255, 0], [255, 255, 0], [0, 255, 255], [255, 0, 255], [255, 0, 0]];
  const ANCIEN = [[250, 50, 50], [50, 250, 50], [250, 250, 50], [50, 50, 250], [50, 250, 250]];
  const base = () => BORNES.map(b => b[2]);
  const debout = (v, l, h) => v[h] < 0 ? v[l] : v[h], dehors = v => (v[F] === 0 || v[F] === 3) && (v[DT] > 0 || v[DH] > 0);
  const borner = v => v.map((n, i) => Math.min(BORNES[i][1], Math.max(BORNES[i][0], Math.round(n))));

  function teinter(v, r, g, b) {
    const haut = Math.max(r, g, b), d = haut - Math.min(r, g, b);
    let h = d <= 0 ? 0 : haut === r ? (g - b) / d : haut === g ? 2 + (b - r) / d : 4 + (r - g) / d;
    if (h < 0) h += 6;
    v[H] = Math.round(h * 60); v[S] = haut > 0 ? Math.round(d / haut * 100) : 0; v[L] = Math.round(haut / 2.55);
  }
  function rvb(v) {
    const s = v[S] / 100, l = v[L] / 100, k = n => (n + v[H] / 60) % 6;
    return [5, 3, 1].map(n => Math.round(255 * (l - l * s * Math.max(0, Math.min(k(n), 4 - k(n), 1)))));
  }

  function deVX(code) {
    if (!/^VXC1-(-?\d{1,5})(\.-?\d{1,5}){0,23}$/.test(code)) return null;
    const n = code.slice(5).split(".").map(Number);
    return borner(base().map((d, i) => i < n.length ? n[i] : d));
  }
  // Les traits du dehors ne sont écrits que s'il y en a : les anciennes versions de VX Optic lisent alors le code
  const versVX = v => { let n = v.length; while (n > TH && v[n - 1] === BORNES[n - 1][2]) n--; return "VXC1-" + v.slice(0, n).join("."); };

  // Valorant : « 0;P;c;5;h;0;0l;4… », des paires nom et valeur, seulement ce qui diffère du réglage d'origine
  function deValorant(code) {
    const t = code.split(";");
    if (t.length < 4 || t[0] !== "0") return null;
    const x = { c: 0, h: 1, t: 1, o: 0.5, d: 0, z: 2, a: 1, "0b": 1, "0t": 2, "0l": 6, "0v": 6, "0g": 0, "0o": 3, "0a": 0.8, "1b": 1, "1t": 2, "1l": 2, "1v": 2, "1g": 0, "1o": 10, "1a": 0.35 };
    let u = "FFFFFF", ici = false, vu = false;
    for (let i = 1; i < t.length; i++) {
      if (/^[A-Z]$/.test(t[i])) { ici = t[i] === "P"; vu = vu || ici; continue; }
      const k = t[i++];
      if (i >= t.length) break;
      if (!ici) continue;
      if (k === "u") { u = t[i]; continue; }
      const n = Number(t[i]);
      if (!Number.isFinite(n)) return null;
      if (Object.prototype.hasOwnProperty.call(x, k)) x[k] = n;
    }
    const visible = k => x[k + "b"] > 0 && x[k + "t"] > 0 && (x[k + "l"] > 0 || (x[k + "g"] > 0 && x[k + "v"] > 0)) && x[k + "a"] > 0, separe = k => x[k + "g"] > 0 && x[k + "v"] !== x[k + "l"] ? x[k + "v"] : -1;
    const k = visible("0") ? "0" : visible("1") ? "1" : "";
    if (!vu || (!k && x.d <= 0)) return null;
    const v = base(), propre = /^[0-9a-f]{6}/i.test(u) ? parseInt(u.slice(0, 6), 16) : 0xffffff;
    teinter(v, ...(VALORANT[Math.trunc(x.c)] || [propre >> 16 & 255, propre >> 8 & 255, propre & 255]));
    v[C] = x.h > 0 ? x.t : 0; v[CO] = x.o * 100;
    if (k) { v[T] = x[k + "l"]; v[E] = x[k + "t"]; v[G] = x[k + "o"]; v[O] = x[k + "a"] * 100; v[P] = x.d > 0 ? x.z : 0; v[TH] = separe(k); }
    else { v[F] = 1; v[T] = x.z * 2; v[O] = x.a * 100; }  // le diamètre du point vaut la moitié de sa taille
    if (k === "0" && visible("1")) { v[DT] = x["1l"]; v[DH] = separe("1"); v[DE] = x["1t"]; v[DG] = x["1o"]; v[DO] = x["1a"] * 100; }
    return borner(v);
  }
  // null : Valorant ne connaît que la croix et le point. reduit : une taille dépassait le plus grand réglage du jeu
  function versValorant(v) {
    if (v[F] > 1) return null;
    let reduit = false;
    const max = (n, m) => { if (n > m) reduit = true; return Math.min(n, m); };
    const [r, g, b] = rvb(v), c = VALORANT.findIndex(x => x[0] === r && x[1] === g && x[2] === b), r2 = n => String(Math.round(n) / 100), t = ["0", "P"];
    const dire = (k, n, dorigine) => { if (String(n) !== String(dorigine)) t.push(k, String(n)); };
    if (c >= 0) dire("c", c, 0); else t.push("c", "8", "u", [r, g, b].map(n => n.toString(16).padStart(2, "0")).join("").toUpperCase() + "FF");
    dire("h", v[C] > 0 && v[CO] > 0 ? 1 : 0, 1);
    if (v[C] > 0 && v[CO] > 0) { dire("t", v[C], 1); dire("o", r2(v[CO]), 0.5); }
    const rond = v[F] === 1 ? Math.max(1, Math.round(v[T] / 2)) : v[P];
    if (rond > 0) t.push("d", "1");
    if (c < 0) t.push("b", "1");
    if (rond > 0) { dire("z", max(rond, 6), 2); dire("a", r2(v[O]), 1); }
    // l, h, e, g, o : taille, taille en haut et en bas, épaisseur, écart, opacité ; dit : les réglages d'origine du jeu
    const traits = (s, l, h, e, g, o, long, loin, dit) => {
      dire(s + "t", max(e, 10), 2); dire(s + "l", max(l, long), dit[0]);
      if (h >= 0 && h !== l) { dire(s + "v", max(h, long), dit[0]); t.push(s + "g", "1"); }
      dire(s + "o", max(g, loin), dit[1]); dire(s + "a", r2(o), dit[2]);
    };
    if (v[F] === 1) t.push("0b", "0");
    else { traits("0", v[T], v[TH], v[E], v[G], v[O], 20, 20, [6, 3, 0.8]); t.push("0f", "0"); }
    if (dehors(v)) { traits("1", v[DT], v[DH], v[DE], v[DG], v[DO], 10, 40, [2, 10, 0.35]); t.push("1m", "0", "1f", "0"); }
    else t.push("1b", "0");
    return { code: t.join(";"), reduit };
  }

  // Les codes de Counter-Strike sont un nombre en base 57, le plus petit chiffre d'abord ; son premier octet est la somme des autres
  function octets(chiffres, longueur) {
    const b = new Array(longueur).fill(0);
    for (let i = chiffres.length; i-- > 0;) {
      let r = ALPHABET.indexOf(chiffres[i]);
      if (r < 0) return null;
      for (let k = longueur; k-- > 0; r >>= 8) { r += b[k] * 57; b[k] = r & 255; }
      if (r) return null;
    }
    return (b.slice(1).reduce((a, n) => a + n, 0) & 255) === b[0] ? b : null;
  }
  // CS2 depuis le 1er octobre 2026 (« CS » et 44 signes, en pixels pour la hauteur d'écran écrite dedans), et les anciens « CSGO-… » que le jeu refuse maintenant
  function deCS2(code, ecran) {
    const v = base();
    v[CO] = 100;
    if (code.startsWith("CSGO-")) {
      const chiffres = code.slice(5).replace(/-/g, ""), b = chiffres.length === 25 ? octets(chiffres, 18) : null;
      if (!b || b[1] !== 1) return null;
      const k = ecran / 480, trait = Math.max(1, Math.floor(b[12] / 10 * k));
      teinter(v, ...(ANCIEN[b[10] & 7] || b.slice(4, 7)));
      v[O] = b[13] & 0x40 ? b[7] / 2.55 : 100;
      v[T] = Math.floor(b[14] / 10 * k); v[E] = trait; v[G] = 4 + (b[2] << 24 >> 24) / 10;
      v[C] = b[10] & 8 ? Math.max(1, b[3] / 2) : 0;
      v[F] = b[13] & 0x80 ? 3 : 0;
      if (b[13] & 0x10) v[P] = trait;
      if (b[14] === 0) { if (!v[P]) return null; v[F] = 1; v[T] = trait * 2; v[P] = 0; }
      return borner(v);
    }
    const b = /^CS.{44}$/.test(code) ? octets(code.slice(2), 32) : null, hauteur = b ? b[2] | b[3] << 8 : 0;
    if (!hauteur || b[1] !== 1) return null;
    const k = ecran / Math.max(240, hauteur), px = n => n > 0 ? Math.max(1, Math.round(n * k)) : 0, style = b[4] & 31, trait = px(b[13] & 63);
    const ouvert = Math.max(0, Math.round(((b[14] | b[15] << 8) << 16 >> 16) * k));
    teinter(v, b[5], b[6], b[7]);
    v[O] = b[8] / 2.55; v[T] = px(b[16]); v[E] = trait; v[G] = ouvert;
    v[C] = b[13] >> 6 ? 1 : 0; v[CO] = b[12] / 2.55;
    v[F] = b[4] & 0x80 ? 3 : 0;
    if (b[4] & 0x40) v[P] = trait;
    if (style === 6) { v[F] = 1; v[T] = trait * 2; v[P] = 0; }
    else if (style === 1 || style === 3 || style === 9 || style === 8) { v[F] = style === 8 ? 6 : 2; v[T] = ouvert + trait / 2; }  // l'intérieur du rond est son écart
    else if (b[16] === 0) return null;
    return borner(v);
  }
  // null : CS2 n'a ni X, ni chevron, ni losange, ni traits du dehors
  function versCS2(v, ecran) {
    const style = { 0: 4, 1: 6, 2: 3, 3: 4, 6: 8 }[v[F]], rond = v[F] === 2 || v[F] === 6;
    if (style === undefined || dehors(v) || (v[TH] >= 0 && style === 4)) return null;
    const trait = v[F] === 1 ? Math.max(1, Math.round(v[T] / 2)) : v[E], ecart = v[F] === 1 ? 0 : rond ? Math.max(0, Math.floor(v[T] - v[E] / 2)) : v[G];
    // Ce que ces styles n'utilisent pas (octets 17 à 22) : comme un code sorti du jeu
    const b = [0, 1, ecran & 255, ecran >> 8, style | (v[P] > 0 && v[F] !== 1 ? 0x40 : 0) | (v[F] === 3 ? 0x80 : 0), ...rvb(v), Math.round(v[O] * 2.55), 0, 0, 0, Math.round(v[CO] * 2.55),
      trait | (v[C] > 0 ? 0x40 : 0), ecart & 255, ecart >> 8, v[T], 255, 3, 128, 145, 12, 90].concat(new Array(9).fill(0));
    if (v[F] === 1) b[16] = 1;
    b[0] = b.reduce((a, n) => a + n, 0) & 255;
    let code = "CS";
    for (let i = 0; i < 44; i++) {
      let r = 0;
      for (let k = 0; k < 32; k++) { r = r << 8 | b[k]; b[k] = Math.floor(r / 57); r %= 57; }
      code += ALPHABET[r];
    }
    return code;
  }

  // Ce que le joueur a copié, d'où que ça vienne
  function lire(colle, ecran) {
    const code = String(colle).replace(/[\s"\x60]/g, "").replace(/^.*\?c=([^&#>)]*).*$/, "$1");
    if (code.length > 400) return null;
    for (const [jeu, v] of [["VX Optic", () => deVX(code)], ["Valorant", () => deValorant(code)], [code.startsWith("CSGO-") ? "CS:GO" : "CS2", () => deCS2(code, ecran)]]) { const r = v(); if (r) return { jeu, v: r }; }
    return null;
  }

  // Demi-côté, en pixels, du carré qui contient tout le réticule
  const rayon = v => Math.ceil(Math.max([2, 6, 7].includes(v[F]) ? v[T] + v[E] : v[F] === 1 ? v[T] / 4 + 1 : v[G] + Math.max(v[T], v[TH]) + v[E], dehors(v) ? v[DG] + Math.max(v[DT], v[DH]) + v[DE] : 0, v[P] / 2) + v[C] + 3);
  // Pour chaque pixel : l'opacité du trait (a), et ce que le contour ajoute autour (e)
  function dessiner(v, zoom) {
    const R = Math.ceil(rayon(v) * zoom), cote = 2 * R + 1, t = Math.max(1, Math.round(v[E] * zoom)), long = v[T] * zoom, ecart = v[G] * zoom, c = t % 2 ? R + 0.5 : R, R2 = Math.SQRT2, un = n => Math.min(1, Math.max(0, n));
    // Les rectangles d'un jeu de branches, au pixel près : [x, y, x de fin, y de fin]
    const branches = (e, l, h, g) => {
      const w = Math.max(1, Math.round(e * zoom)), a = R - (w >> 1), m = w % 2 ? R + 0.5 : R, o = g * zoom, bas = Math.floor(m - o), haut = o <= 0 ? bas : Math.ceil(m + o), r = [], bouts = n => [Math.floor(m - o - n * zoom), Math.ceil(m + o + n * zoom)];
      if (l > 0) r.push([bouts(l)[0], a, bas, a + w], [haut, a, bouts(l)[1], a + w]);
      if (h > 0) { r.push([a, haut, a + w, bouts(h)[1]]); if (v[F] === 0) r.push([a, bouts(h)[0], a + w, bas]); }
      return r;
    };
    const dedans = v[F] === 0 || v[F] === 3 ? branches(v[E], v[T], debout(v, T, TH), v[G]) : [], loin = dehors(v) ? branches(v[DE], v[DT], debout(v, DT, DH), v[DG]) : [];
    const couche = (plus, bras, coeur) => {
      const o = new Float32Array(cote * cote), w = t / 2 + plus, forme = v[F];
      const rond = !coeur ? 0 : forme === 1 ? Math.max(2, long / 2) / 2 + plus : v[P] > 0 ? Math.max(1, v[P] * zoom) / 2 + plus : 0;
      for (let y = 0, i = 0; y < cote; y++) for (let x = 0; x < cote; x++, i++) {
        const dx = Math.abs(x + 0.5 - c), dy = y + 0.5 - c, d = Math.hypot(dx, dy);
        let n = 0;
        if (forme === 0 || forme === 3) n = bras.some(b => x >= b[0] - plus && x < b[2] + plus && y >= b[1] - plus && y < b[3] + plus) ? 1 : 0;
        else if (forme === 2) n = un(w - Math.abs(d - long) + 0.5);
        else if (forme === 6) n = un(w - Math.abs(Math.max(dx, Math.abs(dy)) - long) + 0.5);
        else if (forme === 7) n = un(w - Math.abs(dx + Math.abs(dy) - long) / R2 + 0.5);
        else if (forme === 4) { const s = (dx + Math.abs(dy)) / R2; n = un(w - Math.abs(dx - Math.abs(dy)) / R2 + 0.5) * un(s - ecart + 0.5) * un(ecart + long - s + 0.5); }
        else if (forme === 5) { const z = dy + long / 2; n = un(w - Math.abs(dx - z) / R2 + 0.5) * un(0.8 * long * R2 - (dx + z) / R2 + 0.5); }
        o[i] = rond ? Math.max(n, un(rond - d + 0.5)) : n;
      }
      return o;
    };
    const m = couche(0, dedans, true), l = loin.length ? couche(0, loin, false) : null, e = couche(Math.round(v[C] * zoom), dedans.concat(loin), true);
    for (let i = 0; i < m.length; i++) { const p = l ? l[i] : 0; e[i] = Math.max(0, e[i] - Math.max(m[i], p)); m[i] = Math.max(m[i] * v[O], p * v[DO]) / 100; }
    return { cote, a: m, e };
  }
  return { base, borner, teinter, rvb, lire, versVX, versValorant, versCS2, dehors, rayon, dessiner };
}

// L'image qui s'affiche quand on colle le lien d'un réticule sur Discord : 16 niveaux de trait par 16 de contour, une palette, un PNG
async function vxMireImage(v) {
  const M = vxMire(), l = 600, h = 315, zoom = Math.max(1, Math.min(9, Math.floor(130 / M.rayon(v)))), d = M.dessiner(v, zoom), fond = [38, 43, 54], c = M.rvb(v);
  const pixels = new Uint8Array((l + 1) * h), palette = new Uint8Array(768), x0 = (l - d.cote) >> 1, y0 = (h - d.cote) >> 1;
  for (let i = 0; i < 256; i++) {
    const a = (i >> 4) / 15, b = (i & 15) / 15 * (v[9] > 0 ? v[10] / 100 : 0);
    for (let k = 0; k < 3; k++) palette[i * 3 + k] = Math.round(c[k] * a + fond[k] * Math.max(0, 1 - a - b));
  }
  for (let y = Math.max(0, -y0); y < d.cote && y + y0 < h; y++) for (let x = Math.max(0, -x0); x < d.cote && x + x0 < l; x++) {
    const i = y * d.cote + x;
    pixels[(y + y0) * (l + 1) + 1 + x + x0] = Math.round(d.a[i] * 15) << 4 | Math.round(d.e[i] * 15);
  }
  const crc = u => { let r = -1; for (const n of u) { r ^= n; for (let k = 0; k < 8; k++) r = r & 1 ? r >>> 1 ^ 0xedb88320 : r >>> 1; } return ~r >>> 0; };
  const bloc = (nom, corps) => {
    const o = new Uint8Array(corps.length + 12), vue = new DataView(o.buffer);
    vue.setUint32(0, corps.length);
    o.set(new TextEncoder().encode(nom), 4); o.set(corps, 8);
    vue.setUint32(corps.length + 8, crc(o.subarray(4, corps.length + 8)));
    return o;
  };
  const entete = new Uint8Array(13), vue = new DataView(entete.buffer);
  vue.setUint32(0, l); vue.setUint32(4, h); entete.set([8, 3], 8);
  const serre = new Uint8Array(await new Response(new Blob([pixels]).stream().pipeThrough(new CompressionStream("deflate"))).arrayBuffer());
  return new Blob([new Uint8Array([137, 80, 78, 71, 13, 10, 26, 10]), bloc("IHDR", entete), bloc("PLTE", palette), bloc("IDAT", serre), bloc("IEND", new Uint8Array(0))]);
}

// Chaque texte en français puis en anglais
const VX_RETICULE = {
  titre: ["Réticule Valorant et CS2 : convertir un code, créer le tien · Visxeur", "Valorant and CS2 crosshair converter, old CSGO codes included · Visxeur"],
  apercu: ["Ton réticule, dans tous tes jeux", "Your crosshair, in every game"],
  recu: ["Je te passe mon réticule", "Here's my crosshair"],
  resume: ["Colle un code Valorant ou CS2, même un vieux code CSGO-, et prends-le pour l'autre jeu. Gratuit, sans compte.", "Paste a Valorant or CS2 code, even an old CSGO- one, and take it to the other game. Free, no account."],
  telecharger: ["Télécharger", "Download"], sensi: ["Sensi", "Sens"], langue: ["English", "Français"],
  h1: ["Ton réticule, dans tous tes jeux.", "Your crosshair, in every game."],
  intro: ["Colle le code d'un jeu, prends celui de l'autre.", "Paste one game's code, take the other's."],
  colle: ["Un code Valorant, CS2, ou un vieux CSGO-…", "A Valorant or CS2 code, or an old CSGO-…"],
  lire: ["Coller", "Paste"],
  fonds: [["Nuit", "Neige", "Désert", "Forêt"], ["Night", "Snow", "Desert", "Forest"]],
  reelle: ["Taille réelle", "Real size"], perdu: ["On le voit mal ici", "Hard to see here"],
  formes: [["Croix", "Point", "Cercle", "T", "X", "Chevron", "Carré", "Losange"], ["Cross", "Dot", "Circle", "T", "X", "Chevron", "Square", "Diamond"]],
  reglages: [["Taille", "Épaisseur", "Écart", "Point central", "Opacité", "Contour"], ["Size", "Thickness", "Gap", "Centre dot", "Opacity", "Outline"]], dehors: ["Traits du dehors", "Outer lines"],
  couleur: ["Couleur", "Colour"], ecran: ["Hauteur de ton écran", "Your screen's height"],
  prends: ["Prends ton code", "Take your code"], copier: ["Copier", "Copy"], copie: ["Copié", "Copied"],
  ou: [["Paramètres, Réticule, Importer le code de profil", "Paramètres, Jeu, Réticule, Partager ou importer", "Page Réticule, Coller un code. Pour tous tes autres jeux"], ["Settings, Crosshair, Import profile code", "Settings, Game, Crosshair, Share or import", "Crosshair page, Paste a code. For all your other games"]],
  sansValorant: ["Valorant n'a que la croix et le point", "Valorant only has the cross and the dot"],
  rang: ["Carré et losange : réservés aux Boosters et aux Premium dans VX Optic", "Square and diamond: for Boosters and Premium in VX Optic"],
  sansCS2: ["CS2 n'a pas cette forme", "CS2 doesn't have this shape"],
  reduit: ["Réduit au plus grand réglage de Valorant", "Cut down to Valorant's largest setting"],
  partager: ["Partager mon réticule", "Share my crosshair"], lien: ["Lien copié", "Link copied"],
  lu: ["Réticule %s repris", "%s crosshair read"], refus: ["Ce n'est pas un code de réticule. Copie-le en entier depuis le jeu.", "That's not a crosshair code. Copy all of it from the game."],
  questions: [[
    ["Mon vieux code CSGO- ne marche plus dans CS2 ?", "Normal : CS2 a changé ses codes le 1er octobre 2026 et refuse les anciens. Colle le tien ici, puis prends le nouveau."],
    ["C'est exactement le même réticule ?", "La taille, l'écart, l'épaisseur et la couleur sont repris au pixel près. Ce qui bouge quand tu tires ou marches ne l'est pas : le réticule reste fixe."],
    ["Et dans mes autres jeux ?", "VX Optic, gratuit sur Windows, pose ton réticule au centre de l'écran, par-dessus le jeu. Certains anti-triche n'aiment pas ça : à tes risques."],
  ], [
    ["My old CSGO- code stopped working in CS2?", "CS2 changed its codes on 1 October 2026 and refuses the old ones. Paste yours here, then take the new one."],
    ["Is it exactly the same crosshair?", "Size, gap, thickness and colour are kept to the pixel. What moves when you shoot or walk is not: the crosshair stays still."],
    ["What about my other games?", "VX Optic, free on Windows, puts your crosshair in the middle of the screen, over the game. Some anti-cheats don't like that: at your own risk."],
  ]],
};

async function vxReticule(env, request, url) {
  const partage = url.searchParams.get("c"), lu = partage ? vxMire().lire(partage, 1080) : null, code = lu ? vxMire().versVX(lu.v) : "";
  if (url.pathname === "/visxeur/reticule.png") return lu ? new Response(await vxMireImage(lu.v), { headers: { "Content-Type": "image/png", "Cache-Control": "public, max-age=31536000, immutable", "X-Content-Type-Options": "nosniff" } }) : new Response("Introuvable", { status: 404 });
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "reticule");
  const en = url.pathname === "/visxeur/crosshair" ? 1 : 0, x = {}, adresses = ["/visxeur/reticule", "/visxeur/crosshair"].map(p => env.URL_BOT + p), suite = code ? "?c=" + code : "";
  for (const k in VX_RETICULE) x[k] = VX_RETICULE[k][en];
  let apercu = vxApercu(code ? x.recu : x.apercu, x.resume, adresses[en] + suite);
  if (code) apercu = apercu.replace(vxAffiche(adresses[en]), env.URL_BOT + "/visxeur/reticule.png?c=" + code).replace('"1200"', '"600"').replace('"630"', '"315"');
  const curseur = (nom, i, haut) => '<label class="reglage"><span>' + nom + '</span><output id="o' + i + '"></output><input type="range" data-i="' + i + '" max="' + haut + '" min="' + ({ 1: 1, 2: 1, 5: 10, 21: 1 }[i] || 0) + '"></label>';
  const sortie = (id, nom, ou) => '<div class="sortie" id="' + id + '"><div><b>' + nom + "</b><small>" + ou + '</small></div><code></code><button type="button">' + x.copier + "</button></div>";
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">' +
    "<title>" + x.titre + "</title>" + apercu + '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a id="langue" href="' + adresses[1 - en] + suite + '" hreflang="' + ["en", "fr"][en] + '">' + x.langue + '</a><a href="/visxeur/' + ["sensi", "sens"][en] + '">' + x.sensi + '</a><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + x.telecharger + "</a></nav></header>" +
    "<main><h1>" + x.h1 + '</h1><p class="intro">' + x.intro + "</p>" +
    '<form id="coller"><input id="code" aria-label="' + x.colle + '" placeholder="' + x.colle + '" autocomplete="off" autocapitalize="off" spellcheck="false" maxlength="600"><button>' + x.lire + '</button></form><p id="dit" role="status"></p>' +
    '<div class="atelier"><div><div class="scene" id="scene"><canvas id="grand" role="img" aria-label="' + x.apercu + '"></canvas></div><p class="legende">' + x.reelle + '</p><div class="fonds" id="fonds">' +
    x.fonds.map((f, i) => '<button type="button" data-fond="' + i + '"><span class="f' + i + '"><canvas></canvas></span>' + f + "<small></small></button>").join("") + "</div></div>" +
    '<div class="reglages"><div class="formes" id="formes">' + x.formes.map((f, i) => '<button type="button" data-forme="' + i + '" aria-label="' + f + '" title="' + f + '"><canvas></canvas></button>').join("") + "</div>" +
    '<div class="couleurs" id="couleurs">' + [["#00ffff", "cyan"], ["#00ff00", "vert"], ["#ffff00", "jaune"], ["#ff00ff", "rose"], ["#ff0000", "rouge"], ["#ffffff", "blanc"]].map(c => '<button type="button" data-couleur="' + c[0] + '" style="background:' + c[0] + '" aria-label="' + c[0] + '"></button>').join("") + '<input type="color" id="couleur" aria-label="' + x.couleur + '"></div>' +
    [[1, 60], [2, 16], [3, 60], [4, 24], [5, 100], [9, 6]].map((r, i) => curseur(x.reglages[i], r[0], r[1])).join("") +
    '<h3 id="dehors">' + x.dehors + "</h3>" + [[19, 40, 0], [21, 16, 1], [22, 60, 2], [23, 100, 4]].map(r => curseur(x.reglages[r[2]], r[0], r[1])).join("") +
    '<label class="ecran"><span>' + x.ecran + '</span><select id="ecran">' + [720, 768, 900, 960, 1050, 1080, 1200, 1440, 1600, 2160].map(n => "<option" + (n === 1080 ? " selected" : "") + ">" + n + "</option>").join("") + "</select></label></div></div>" +
    "<h2>" + x.prends + "</h2>" + sortie("valorant", "Valorant", x.ou[0]) + sortie("cs2", "Counter-Strike 2", x.ou[1]) + sortie("optic", '<a href="/visxeur/' + ["telecharger", "download"][en] + '#optic">VX Optic</a>', x.ou[2]) +
    '<button type="button" id="partager">' + x.partager + "</button>" +
    '<section class="questions">' + x.questions.map(q => "<h3>" + q[0] + "</h3><p>" + q[1] + "</p>").join("") + "</section>" + vxAutres(en, "reticule") + "</main>" +
    "<script>(" + vxReticulePage + ")((" + vxMire + ")()," + JSON.stringify({ code, adresse: adresses[en], copie: x.copie, copier: x.copier, lien: x.lien, lu: x.lu, refus: x.refus, perdu: x.perdu, sansValorant: x.sansValorant, sansCS2: x.sansCS2, rang: x.rang, reduit: x.reduit, ou: x.ou, partager: x.partager, recu: x.recu }) + ")</script></body></html>",
  { headers: VX_ENTETES_DL });
}

function vxReticulePage(M, X) {
  "use strict";
  const un = s => document.querySelector(s), tous = s => Array.from(document.querySelectorAll(s)), dpr = Math.min(3, window.devicePixelRatio || 1);
  const FONDS = [[24, 29, 44], [222, 230, 238], [201, 171, 122], [66, 92, 58]], TELEPHONE = matchMedia("(pointer: coarse)").matches;
  let v = M.lire(X.code, 1080), attend = false;
  if (v) v = v.v; else { v = M.base(); v[1] = 7; v[3] = 3; v[6] = 180; }
  if (!TELEPHONE) { const h = String(Math.round(screen.height * (window.devicePixelRatio || 1))); if (tous("#ecran option").some(o => o.textContent === h)) un("#ecran").value = h; }
  const ecran = () => Number(un("#ecran").value);

  function peindre(toile, w, zoom) {
    const d = M.dessiner(w, zoom), g = toile.getContext("2d"), [r, v2, b] = M.rvb(w), bord = w[9] > 0 ? w[10] / 100 : 0;
    toile.width = toile.height = d.cote;
    toile.style.width = toile.style.height = d.cote / dpr + "px";
    const i = g.createImageData(d.cote, d.cote), p = i.data;
    for (let n = 0, k = 0; n < d.a.length; n++, k += 4) {
      const a = d.a[n], t = a + d.e[n] * bord;
      if (t <= 0) continue;
      p[k] = r * a / t; p[k + 1] = v2 * a / t; p[k + 2] = b * a / t; p[k + 3] = Math.min(1, t) * 255;
    }
    g.putImageData(i, 0, 0);
  }
  // À quel point deux couleurs se distinguent, pour l'œil (redmean)
  const ecartDe = (a, b) => { const r = (a[0] + b[0]) / 2; return Math.sqrt((2 + r / 256) * (a[0] - b[0]) ** 2 + 4 * (a[1] - b[1]) ** 2 + (2 + (255 - r) / 256) * (a[2] - b[2]) ** 2); };

  function sortir(id, code, dit) {
    const s = un("#" + id), i = ["valorant", "cs2", "optic"].indexOf(id);
    s.querySelector("code").textContent = code || "";
    s.querySelector("small").textContent = dit || X.ou[i];
    s.querySelector("button").disabled = !code;
    s.classList.toggle("sans", !code);
  }
  function montrer() {
    attend = false;
    const boite = un("#scene"), demi = Math.min(boite.clientWidth, boite.clientHeight) / 2 * dpr;
    peindre(un("#grand"), v, Math.max(1, Math.min(10 * dpr, Math.floor(demi * 0.86 / M.rayon(v)))));
    const couleur = M.rvb(v), hex = "#" + couleur.map(n => n.toString(16).padStart(2, "0")).join("");
    tous("[data-fond]").forEach((b, i) => {
      peindre(b.querySelector("canvas"), v, dpr);
      const vu = ecartDe(couleur, FONDS[i]) * v[5] / 100, bord = v[9] > 0 ? ecartDe([0, 0, 0], FONDS[i]) * v[10] / 100 : 0;
      b.querySelector("small").textContent = Math.max(vu, bord) < 190 ? X.perdu : "";
    });
    tous("[data-forme]").forEach((b, i) => { const w = M.base(); w[0] = i; w[1] = [6, 14, 7, 6, 8, 11, 6, 8][i]; w[3] = 2; w[9] = 0; w[7] = 0; w[8] = 100; peindre(b.querySelector("canvas"), w, Math.round(1.5 * dpr)); b.setAttribute("aria-pressed", v[0] === i); });
    tous("[data-couleur]").forEach(b => b.setAttribute("aria-pressed", b.dataset.couleur === hex));
    un("#couleur").value = hex;
    tous("[data-i]").forEach(r => { const i = Number(r.dataset.i); r.value = v[i]; un("#o" + i).textContent = v[i]; });
    const bras = v[0] === 0 || v[0] === 3;
    un("#dehors").hidden = !bras;
    // Un point n'a ni épaisseur, ni écart ; un rond, un carré, un losange et un chevron n'ont pas d'écart
    [[2, v[0] !== 1], [3, v[0] === 0 || v[0] === 3 || v[0] === 4], [4, v[0] !== 1], [19, bras], [21, M.dehors(v)], [22, M.dehors(v)], [23, M.dehors(v)]].forEach(r => { un('[data-i="' + r[0] + '"]').closest("label").hidden = !r[1]; });
    const val = M.versValorant(v), cs = M.versCS2(v, ecran());
    sortir("valorant", val && val.code, !val ? X.sansValorant : val.reduit ? X.reduit : "");
    sortir("cs2", cs, cs ? "" : X.sansCS2);
    // Avec des traits du dehors, le code de Valorant : les anciennes versions de VX Optic le lisent aussi
    sortir("optic", v[18] >= 0 || M.dehors(v) ? (val && val.code) || M.versVX(v) : M.versVX(v), v[0] >= 6 ? X.rang : "");
    un("#langue").href = un("#langue").href.split("?")[0] + "?c=" + M.versVX(v);
  }
  const bientot = () => { if (!attend) { attend = true; requestAnimationFrame(montrer); } };
  const dire = (t, mal) => { const d = un("#dit"); d.textContent = t; d.className = mal ? "mal" : ""; };
  function prendre(texte) {
    const r = M.lire(texte, ecran());
    if (!r) { dire(texte.trim() ? X.refus : "", true); return; }
    v = r.v;
    dire(X.lu.replace("%s", r.jeu));
    bientot();
  }
  async function copier(texte, bouton, avant, apres) {
    try { await navigator.clipboard.writeText(texte); } catch (e) { prompt(avant, texte); return; }
    bouton.textContent = apres;
    setTimeout(() => { bouton.textContent = avant; }, 1500);
  }

  const champ = un("#code");
  champ.addEventListener("input", () => { if (champ.value.trim().length > 6) prendre(champ.value); else dire(""); });
  un("#coller").addEventListener("submit", async ev => {
    ev.preventDefault();
    if (!champ.value.trim()) { try { champ.value = await navigator.clipboard.readText(); } catch (e) { champ.focus(); return; } }
    prendre(champ.value);
  });
  tous("[data-forme]").forEach((b, i) => b.addEventListener("click", () => { v[0] = i; bientot(); }));
  tous("[data-couleur]").forEach(b => b.addEventListener("click", () => { teindre(b.dataset.couleur); }));
  const teindre = h => { M.teinter(v, ...[1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16))); v = M.borner(v); bientot(); };
  un("#couleur").addEventListener("input", ev => teindre(ev.target.value));
  tous("[data-i]").forEach(r => r.addEventListener("input", () => { v[Number(r.dataset.i)] = Number(r.value); bientot(); }));
  un("#ecran").addEventListener("change", () => { if (champ.value.trim() && M.lire(champ.value, ecran())) prendre(champ.value); else bientot(); });
  const choisir = i => { un("#scene").className = "scene f" + i; tous("[data-fond]").forEach((b, n) => b.setAttribute("aria-pressed", n === i)); };
  tous("[data-fond]").forEach((b, i) => b.addEventListener("click", () => choisir(i)));
  tous(".sortie").forEach(s => s.querySelector("button").addEventListener("click", ev => copier(s.querySelector("code").textContent, ev.target, X.copier, X.copie)));
  un("#partager").addEventListener("click", ev => {
    const lien = X.adresse + "?c=" + M.versVX(v);
    if (TELEPHONE && navigator.share) navigator.share({ text: X.recu, url: lien }).catch(() => {});
    else copier(lien, ev.target, X.partager, X.lien);
  });
  addEventListener("resize", bientot);
  choisir(0);
  montrer();
}

const VX_CSS_RETICULE = [
  ":root{--fond:#0e0f12;--carte:#17191e;--creux:#22252c;--t:#f4f5f7;--d:#969ca8;--a:#8ea6ff}",
  "*{box-sizing:border-box}html{background:var(--fond)}[hidden]{display:none!important}",
  "body{margin:0;color:var(--t);font:16px/1.5 Inter,system-ui,Segoe UI,sans-serif}",
  "header,main{max-width:1080px;margin:0 auto;padding:0 24px}",
  "header{display:flex;justify-content:space-between;align-items:center;height:72px}header b{font-size:18px}",
  "nav{display:flex;gap:24px}nav a{color:var(--d);text-decoration:none;font-weight:500}nav a:hover{color:var(--t)}",
  "h1{margin:40px 0 8px;font-size:clamp(32px,5.4vw,54px);line-height:1.08;font-weight:700;letter-spacing:-.03em}",
  ".intro{margin:0 0 28px;font-size:19px;color:var(--d)}h2{margin:44px 0 14px;font-size:24px;letter-spacing:-.02em}",
  "button,input,select{font:inherit;color:inherit}button{cursor:pointer;border:0}",
  ":focus-visible{outline:2px solid var(--t);outline-offset:2px}",
  "#coller{display:flex;gap:10px}#code{flex:1;min-width:0;height:60px;padding:0 20px;border:0;border-radius:16px;background:var(--creux);font:500 16px ui-monospace,Consolas,monospace}#code::placeholder{color:var(--d);font-family:Inter,system-ui,sans-serif}",
  "#coller button,.sortie button,#partager{padding:0 26px;border-radius:14px;background:var(--a);color:#101114;font-weight:700}",
  "#dit{min-height:24px;margin:8px 4px 16px;color:var(--a);font-weight:500}#dit.mal{color:#ff9a8c}",
  ".atelier{display:grid;grid-template-columns:minmax(0,1fr) 380px;gap:20px}",
  ".scene{display:grid;place-items:center;height:400px;border-radius:22px;overflow:hidden}.scene canvas{image-rendering:pixelated}",
  ".f0{background:radial-gradient(90% 60% at 70% 12%,#34405f 0,transparent 70%),linear-gradient(#1f2740 0 56%,#10141f 56%)}",
  ".f1{background:linear-gradient(#c3d4e6 0 48%,#eef3f8 48%)}.f2{background:linear-gradient(#a9c4d6 0 34%,#d2b283 34%,#bd9a68)}.f3{background:linear-gradient(#5d7f55,#3c5735 60%,#2f4429)}",
  ".legende{margin:16px 0 8px;font-size:14px;color:var(--d)}.fonds{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px}",
  ".fonds button{padding:0;background:none;text-align:left;font-size:14px;font-weight:600}.fonds span{display:grid;place-items:center;height:86px;margin-bottom:6px;border-radius:14px;overflow:hidden}.fonds [aria-pressed=true] span{box-shadow:0 0 0 2px var(--fond),0 0 0 4px var(--a)}",
  ".fonds small{display:block;color:#ffc857;font-weight:500;line-height:1.3}",
  ".reglages{padding:22px;border-radius:22px;background:var(--carte)}.formes{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:8px}",
  ".formes button{display:grid;place-items:center;height:56px;border-radius:12px;background:var(--creux)}.formes canvas{opacity:.7}.formes [aria-pressed=true]{background:#343a52}.formes [aria-pressed=true] canvas{opacity:1}",
  ".couleurs{display:flex;flex-wrap:wrap;gap:10px;align-items:center;margin:18px 0}.couleurs button{width:32px;height:32px;border-radius:50%}.couleurs [aria-pressed=true]{box-shadow:0 0 0 3px var(--carte),0 0 0 5px var(--t)}.couleurs input{flex:1;min-width:48px;height:34px;padding:0;border:0;background:none;cursor:pointer}",
  ".reglage{display:grid;grid-template-columns:1fr auto;padding:5px 0;font-size:15px}.reglage output{color:var(--d);font-variant-numeric:tabular-nums}.reglage input{grid-column:1/3;width:100%;height:24px;margin:0;accent-color:var(--a);cursor:pointer}",
  ".ecran{display:flex;justify-content:space-between;align-items:center;margin-top:12px;font-size:15px}select{height:38px;padding:0 34px 0 12px;border:0;border-radius:10px;appearance:none;-webkit-appearance:none;background:linear-gradient(45deg,#0000 50%,currentColor 50%) right 18px center/5px 5px no-repeat,linear-gradient(135deg,currentColor 50%,#0000 50%) right 13px center/5px 5px no-repeat,var(--creux)}",
  ".sortie{display:grid;grid-template-columns:270px minmax(0,1fr) auto;gap:20px;align-items:center;padding:16px 20px;margin-bottom:10px;border-radius:18px;background:var(--carte)}",
  ".sortie a{color:var(--t);text-underline-offset:3px}.sortie small{display:block;color:var(--d);font-size:13px;line-height:1.35}.sortie code{overflow:hidden;text-overflow:ellipsis;white-space:nowrap;color:var(--d);font:14px ui-monospace,Consolas,monospace}.sortie button{height:44px}.sans code,.sans button{visibility:hidden}",
  "#partager{height:52px;margin-top:8px;background:var(--creux);color:var(--t)}button:hover{filter:brightness(1.1)}",
  ".questions{max-width:680px;margin:56px 0 72px}h3{margin:26px 0 4px;font-size:18px}.questions p{margin:0;color:var(--d)}",
  "@media(max-width:900px){.atelier{grid-template-columns:minmax(0,1fr)}.scene{height:300px}}",
  "@media(max-width:620px){header,main{padding:0 16px}nav{gap:16px;font-size:15px}h1{margin-top:20px}.fonds{gap:8px}.fonds span{height:68px}.sortie{grid-template-columns:minmax(0,1fr) auto;gap:6px 12px}.sortie code{grid-column:1/3;grid-row:2}#coller button{padding:0 18px}}@media(max-width:380px){nav{gap:12px;font-size:14px}}",
].join("");
