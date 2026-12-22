// Relief pour la vue 3D, tiré du même fichier de carte : hauteurs, eau douce, matières du sol, rochers, pylônes et métro.
// Pur calcul, puis un paquet compressé que garde l'appareil. Rien n'est inventé : ce que le fichier ne dit pas est noté « approximatif ».
import { TOPO, canauxBiome, cote, i16, i32 } from './carte-rendu.js';

export const SANS_EAU = -32768;
export const metres = v => v / 32766 * 1000 - 500;

// Identifiant d'un décor = début du MD5 de son chemin dans le jeu. [sorte, demi-largeur, demi-hauteur] en mètres, d'après la zone que le jeu peint autour.
const ROCS = {
  4113380464: [0, 2.7, 2.4], 1566143374: [0, 2.5, 2.2], 3144323269: [0, 2.6, 2.1], 121155790: [0, 2.6, 2.3], 294411668: [0, 3, 2.4], 1080971455: [0, 3.1, 2.5], 1257367415: [0, 2.8, 2.5],
  3460557017: [1, 6, 7.5], 2108701271: [1, 7, 9], 1606325609: [1, 9, 12], 2766539350: [1, 8, 14], 3024342991: [1, 9, 12], 3156217868: [1, 7, 11], 3529635362: [1, 6, 12], 1657861052: [1, 7, 11],
  2183677438: [2, 13, 9], 2313356593: [2, 14, 10], 2215511226: [2, 7, 6], 4025698377: [2, 12, 9], 438446188: [2, 11, 8],
  2663389168: [3, 26, 20], 1507700658: [3, 26, 20], 3185742535: [3, 26, 20], 84019840: [3, 22, 16], 4034610259: [3, 22, 16],
};
// Pièces du métro, par côtés ouverts (n, e, s, w). « g » = gare.
const METRO = {
  sn: [2628217885, 626113559, 3177809809, 1061410903, 3753216020, 1009971023, 213564974, 2321891632, 2568694130, 2026416552, 133691957, 4062638924], gsn: [3416362504, 1478703246, 3434330386, 2180033732, 2642671381, 1156307649, 3867346092, 333819831],
  we: [3539287062, 4200767658, 3156137921, 866105611, 2917628895, 2030337798, 3820114071, 1299134297, 3331561141, 4128228896, 129866822, 2913818168], gwe: [1139994616, 1864856553, 1815893139, 1170148118, 2006855815, 3121559747, 2059636130, 3348590832],
  ne: [274170605, 3873623575, 1085568059, 1180127233], nw: [17640452, 2646125547, 2518603763, 698486774], se: [3392143458, 4203134727, 3254632906, 597442963], sw: [317150081, 3912278019, 1777570219, 70858282],
  nesw: [4114395726], new: [3148149100], nes: [257155568], esw: [3827042622], nsw: [2241316446],
};
const COTE = { n: [0, 1, 's'], s: [0, -1, 'n'], e: [1, 0, 'w'], w: [-1, 0, 'e'] }, CELLULE = 108;

// Le réseau : { voies: [[x1, z1, x2, z2]], gares: [[x, z]] }. Une pièce inconnue prend la forme que ses voisines lui imposent.
export function metro(carte) {
  const forme = {}, G = new Map(), voies = [], gares = [];
  for (const [k, l] of Object.entries(METRO)) for (const id of l) forme[id] = k;
  for (const p of carte.prefabs) if (p.cat === 'Dungeon') { const x = p.pos[0] / CELLULE, z = p.pos[2] / CELLULE; if (Math.hypot(x - Math.round(x), z - Math.round(z)) < .03 && (forme[p.id] || p.pos[1] < -40)) G.set(`${Math.round(x)},${Math.round(z)}`, { x: Math.round(x), z: Math.round(z), f: forme[p.id] || '' }); }
  const voisine = (c, d) => G.get(`${c.x + COTE[d][0]},${c.z + COTE[d][1]}`) || G.get(`${c.x + 2 * COTE[d][0]},${c.z + 2 * COTE[d][1]}`);
  for (const c of G.values()) for (const d of c.f.replace('g', '')) { const v = voisine(c, d); if (v && !v.f.replace('?', '')) v.f = '?' + (v.f.slice(1) + COTE[d][2]); else if (v?.f[0] === '?' && !v.f.includes(COTE[d][2])) v.f += COTE[d][2]; }
  for (const c of G.values()) {
    if (c.f[0] === 'g') gares.push([c.x * CELLULE, c.z * CELLULE]);
    for (const d of 'nesw') { const v = c.f.includes(d) && voisine(c, d); if (v && (d === 'n' || d === 'e' || !v.f.includes(COTE[d][2]))) voies.push([c.x * CELLULE, c.z * CELLULE, v.x * CELLULE, v.z * CELLULE]); }
  }
  return { voies, gares };
}
export const pylones = carte => carte.prefabs.filter(p => p.cat.startsWith('Powerline')).map(p => [Math.round(p.pos[0] * 10) / 10, Math.round(p.pos[1] * 10) / 10, Math.round(p.pos[2] * 10) / 10, Math.round(p.rot[1])]);

// n mailles de relief par côté, m cases d'eau et de matières. Ligne 0 = sud.
export function relief(carte, n = 2048, m = 1024) {
  const C = carte.couches, H = i16(C.height || C.terrain), hr = cote(H.length, 1), h = new Int16Array((n + 1) ** 2);
  const lire = (x, z) => { const i = Math.min(hr - 2, x | 0), j = Math.min(hr - 2, z | 0), u = x - i, v = z - j, k = j * hr + i; return (H[k] * (1 - u) + H[k + 1] * u) * (1 - v) + (H[k + hr] * (1 - u) + H[k + hr + 1] * u) * v; };
  for (let j = 0, k = 0; j <= n; j++) for (let i = 0; i <= n; i++) h[k++] = Math.round(lire(i / n * (hr - 1), j / n * (hr - 1)));
  const S = C.splat, sr = S ? cote(S.length, 8) : 0, B = C.biome, bc = B ? canauxBiome(B.length) : 0, br = B ? cote(B.length, bc) : 0, T = C.topology && i32(C.topology), tr = T ? cote(T.length, 1) : 0, W = C.water && i16(C.water), wr = W ? cote(W.length, 1) : 0;
  const mat = new Uint8Array(m * m * 4), eau = new Int16Array(m * m).fill(SANS_EAU);
  for (let j = 0, k = 0; j < m; j++) for (let i = 0; i < m; i++, k++) {
    const u = (i + .5) / m, v = (j + .5) / m, ks = Math.floor(v * sr) * sr + Math.floor(u * sr), s = q => S ? S[q * sr * sr + ks] : 0, t = T ? T[Math.floor(v * tr) * tr + Math.floor(u * tr)] : 0;
    let biome = 1, fort = 0;
    if (B) for (let q = 0, kb = Math.floor(v * br) * br + Math.floor(u * br); q < bc; q++) if (B[q * br * br + kb] > fort) { fort = B[q * br * br + kb]; biome = q; }
    mat[k * 4] = t & (TOPO.route | TOPO.rail) ? 0 : Math.min(255, s(4) + s(5));
    mat[k * 4 + 1] = Math.min(255, s(3) + s(6) + s(7) / 2);
    mat[k * 4 + 2] = t & TOPO.foret ? 255 : 0;
    mat[k * 4 + 3] = biome | (t & TOPO.monument ? 128 : 0) | (t & (TOPO.route | TOPO.rail) ? 64 : 0) | (t & TOPO.falaise ? 32 : 0);
    if (W && t & (TOPO.riviere | TOPO.lac)) { const w = W[Math.round(v * (wr - 1)) * wr + Math.round(u * (wr - 1))]; if (w > lire(u * (hr - 1), v * (hr - 1))) eau[k] = w; }
  }
  // La surface de l'eau passe un peu sous la berge : sinon un liseré vide apparaît au bord.
  for (let tour = 0; tour < 2; tour++) {
    const a = eau.slice();
    for (let j = 1; j < m - 1; j++) for (let i = 1; i < m - 1; i++) { const k = j * m + i; if (a[k] === SANS_EAU) { let bas = 32767; for (const d of [-1, 1, -m, m]) if (a[k + d] !== SANS_EAU) bas = Math.min(bas, a[k + d]); if (bas < 32767) eau[k] = bas; } }
  }
  const rocs = [];
  for (const p of carte.prefabs) { const r = p.cat === 'Decor' && ROCS[p.id]; if (r && Math.max(Math.abs(p.pos[0]), Math.abs(p.pos[2])) < 3270) rocs.push(...p.pos.map(x => Math.round(x * 10)), ...p.rot.map(x => Math.round((x % 360) * 90)), Math.round(r[1] * p.ech[0] * 100), Math.round(r[2] * p.ech[1] * 100) * 4 + r[0]); }
  return { n, m, taille: carte.taille, h, eau, mat, rocs: Int16Array.from(rocs) };
}

/* ---------- Paquet compressé ---------- */
// Chaque valeur devient son écart avec ce que ses voisines annoncent : presque des zéros, que gzip réduit très bien.
function serrer(a, l) {
  const k = a.length, o = new Uint8Array(k * 2);
  for (let i = 0; i < k; i++) { const g = i % l ? a[i - 1] : 0, b = i >= l ? a[i - l] : 0, d = i % l && i >= l ? a[i - l - 1] : 0; let e = (a[i] - g - b + d) << 16 >> 16; e = e << 1 ^ e >> 15; o[i] = e; o[k + i] = e >> 8; }
  return o;
}
function desserrer(o, l) {
  const k = o.length / 2, a = new Int16Array(k);
  for (let i = 0; i < k; i++) { const v = o[i] | o[k + i] << 8, e = v >> 1 ^ -(v & 1); a[i] = e + (i % l ? a[i - 1] : 0) + (i >= l ? a[i - l] : 0) - (i % l && i >= l ? a[i - l - 1] : 0); }
  return a;
}
const plans = (a, c) => { const n = a.length / c, o = new Uint8Array(a.length); for (let i = 0; i < n; i++) for (let k = 0; k < c; k++) o[k * n + i] = a[i * c + k]; return o; };
const deplans = (a, c) => { const n = a.length / c, o = new Uint8Array(a.length); for (let i = 0; i < n; i++) for (let k = 0; k < c; k++) o[i * c + k] = a[k * n + i]; return o; };

export const emballer = r => new Response(new Blob([Uint32Array.of(r.n, r.m, r.taille, r.rocs.length), serrer(r.h, r.n + 1), serrer(r.eau, r.m), plans(r.mat, 4), serrer(r.rocs, 8)]).stream().pipeThrough(new CompressionStream('gzip'))).blob();
export async function deballer(blob) {
  const b = new Uint8Array(await new Response(blob.stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer()), [n, m, taille, k] = new Uint32Array(b.buffer, 0, 4);
  let o = 16; const prendre = l => b.subarray(o, o += l);
  return { n, m, taille, h: desserrer(prendre((n + 1) ** 2 * 2), n + 1), eau: desserrer(prendre(m * m * 2), m), mat: deplans(prendre(m * m * 4), 4), rocs: desserrer(prendre(k * 2), 8) };
}

/* ---------- Couleur du sol, sans lumière ---------- */
// Terre, neige, sable, roche, herbe, forêt, cailloux, gravier : une teinte par climat (aride, tempéré, toundra, arctique, jungle).
const SOL = [
  [[150, 118, 82], [101, 82, 60], [106, 87, 65], [124, 116, 108], [88, 67, 45]], [[232, 240, 246], [232, 240, 246], [228, 236, 242], [236, 243, 249], [232, 240, 246]],
  [[208, 178, 130], [196, 178, 138], [184, 166, 130], [204, 208, 210], [212, 193, 147]], [[150, 118, 90], [116, 112, 106], [116, 108, 100], [142, 148, 154], [98, 96, 88]],
  [[156, 142, 82], [98, 114, 50], [140, 120, 64], [158, 166, 150], [76, 108, 40]], [[122, 112, 66], [64, 80, 36], [102, 90, 50], [124, 134, 124], [50, 74, 30]],
  [[142, 122, 100], [122, 120, 114], [120, 114, 106], [150, 156, 160], [108, 106, 96]], [[138, 128, 112], [128, 122, 112], [126, 118, 106], [160, 164, 166], [120, 114, 100]],
];
export function sol(carte, res = 2048) {
  const S = carte.couches.splat, sr = S ? cote(S.length, 8) : 0, B = carte.couches.biome, bc = B ? canauxBiome(B.length) : 0, br = B ? cote(B.length, bc) : 0, px = new Uint8ClampedArray(res * res * 4), w = [0, 1, 0, 0, 0], c = [0, 0, 0];
  for (let z = 0; z < res; z++) for (let x = 0; x < res; x++) {
    const ks = Math.floor((z + .5) / res * sr) * sr + Math.floor((x + .5) / res * sr), kb = Math.floor((z + .5) / res * br) * br + Math.floor((x + .5) / res * br);
    let sb = 0; for (let q = 0; q < bc; q++) sb += w[q] = B[q * br * br + kb];
    if (!sb) { w.fill(0); w[1] = sb = 1; }
    c[0] = c[1] = c[2] = 0; let t = 0;
    if (S) for (let k = 0; k < 8; k++) { const s = S[k * sr * sr + ks]; if (!s) continue; t += s; for (let q = 0; q < 5; q++) if (w[q]) { const f = s * w[q] / sb, d = SOL[k][q]; c[0] += d[0] * f; c[1] += d[1] * f; c[2] += d[2] * f; } }
    const o = ((res - 1 - z) * res + x) * 4;
    for (let k = 0; k < 3; k++) px[o + k] = t ? c[k] / t : 110;
    px[o + 3] = 255;
  }
  return px;
}
