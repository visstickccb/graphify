// Transforme une carte lue en image et en calques. Pur calcul : pas de DOM.

const SEL = 32766;                                  // hauteur 16 bits : -500 m à +500 m
export const TOPO = { route: 2048, foret: 32, ocean: 128, lac: 65536, riviere: 16384, falaise: 2, rail: 524288, monument: 1024, tier0: 67108864, tier1: 134217728, tier2: 268435456 };
export const BIOMES = ['Aride', 'Tempéré', 'Toundra', 'Arctique', 'Jungle'];

export const cote = (n, canaux, octets = 1) => Math.round(Math.sqrt(n / canaux / octets));
export const i16 = b => b.byteOffset % 2 ? new Int16Array(b.slice().buffer) : new Int16Array(b.buffer, b.byteOffset, b.length >> 1);
export const i32 = b => b.byteOffset % 4 ? new Int32Array(b.slice().buffer) : new Int32Array(b.buffer, b.byteOffset, b.length >> 2);
export const canauxBiome = n => [5, 4].find(c => Number.isInteger(Math.sqrt(n / c))) || 4;

const melange = (a, b, t) => { a[0] += (b[0] - a[0]) * t; a[1] += (b[1] - a[1]) * t; a[2] += (b[2] - a[2]) * t; };

// Couleurs du rendu officiel de la carte en jeu, dans l'ordre où le jeu les empile.
const JEU = [[7, [64, 62, 56], 1], [6, [35, 71, 70], 1], [3, [102, 100, 96], 1], [0, [153, 122, 84], 1], [4, [90, 94, 52], 1], [5, [63, 77, 18], 1], [2, [179, 168, 135], 1], [1, [220, 237, 240], 1]];
const SOLEIL = [0.247, 0.746, 0.616];

const NUIT_BIOME = [[66, 60, 47], [44, 50, 42], [57, 58, 51], [92, 97, 98], [33, 47, 36]];

export function rendre(carte, style = 'nuit', res = 2048) {
  const H = i16(carte.couches.height || carte.couches.terrain), hr = cote(H.length, 1);
  const S = carte.couches.splat, sr = S ? cote(S.length, 8) : 0;
  const B = carte.couches.biome, bc = B ? canauxBiome(B.length) : 0, br = B ? cote(B.length, bc) : 0;
  const T = carte.couches.topology && i32(carte.couches.topology), tr = T ? cote(T.length, 1) : 0;
  const W = carte.couches.water && i16(carte.couches.water);
  const px = new Uint8ClampedArray(res * res * 4), pas = carte.taille / res;
  const alt = (x, z) => {
    const i = Math.min(hr - 1, Math.max(0, Math.round((x + .5) / res * (hr - 1)))), j = Math.min(hr - 1, Math.max(0, Math.round((z + .5) / res * (hr - 1))));
    return H[j * hr + i] / SEL * 1000 - 500;
  };
  const c = [0, 0, 0];
  let bas = new Float32Array(res + 2), mid = new Float32Array(res + 2), haut = new Float32Array(res + 2);
  const rang = (a, z) => { for (let x = -1; x <= res; x++) a[x + 1] = alt(x, z); return a; };
  rang(bas, -1); rang(mid, 0);
  for (let z = 0; z < res; z++) {
    rang(haut, z + 1);
    for (let x = 0; x < res; x++) {
      const h = mid[x + 1], dx = (mid[x + 2] - mid[x]) / (2 * pas), dz = (haut[x + 1] - bas[x + 1]) / (2 * pas);
      const l = 1 / Math.hypot(dx, 1, dz), t = T ? T[Math.floor(z / res * tr) * tr + Math.floor(x / res * tr)] : 0;
      const eauDouce = t & (TOPO.riviere | TOPO.lac) && W && W[Math.floor((z + .5) / res * (hr - 1)) * hr + Math.floor((x + .5) / res * (hr - 1))] / SEL * 1000 - 500 > h;
      if (style === 'jeu') {
        let lum = Math.max(0, (-dx * SOLEIL[0] + SOLEIL[1] - dz * SOLEIL[2]) * l);
        c[0] = 73; c[1] = 69; c[2] = 63;
        if (S) { const k = Math.floor(z / res * sr) * sr + Math.floor(x / res * sr); for (const [n, col] of JEU) melange(c, col, S[n * sr * sr + k] / 255); }
        const p = eauDouce ? 2 : -h;
        if (p > 0) { melange(c, [43, 81, 92], Math.min(1, .5 + p / 5)); if (!eauDouce) melange(c, [10, 56, 70], Math.min(1, p / 50)); lum = .5; }
        for (let k = 0; k < 3; k++) c[k] = ((c[k] * (1 + (lum - .5) * .65) - 127.5) * .94 + 127.5) * 1.05;
      } else if (h < 0) {
        const p = Math.min(1, -h / 60);
        c[0] = 22 - 11 * p; c[1] = 31 - 15 * p; c[2] = 34 - 15 * p;
        if (h > -1.2) melange(c, [70, 86, 84], .55);
      } else {
        c[0] = c[1] = c[2] = 0;
        if (B) { const k = Math.floor(z / res * br) * br + Math.floor(x / res * br); let s = 0; for (let n = 0; n < bc; n++) { const w = B[n * br * br + k]; s += w; for (let q = 0; q < 3; q++) c[q] += NUIT_BIOME[n][q] * w; } if (s) for (let q = 0; q < 3; q++) c[q] /= s; else c[0] = c[1] = c[2] = 52; }
        else c[0] = c[1] = c[2] = 52;
        if (t & TOPO.foret) melange(c, [26, 40, 27], .55);
        const lum = (dx * .62 - dz * .62 + .55) * l;                 // lumière venant du nord-ouest
        for (let q = 0; q < 3; q++) c[q] *= .62 + lum * .78;
        const n = Math.floor(h / 10), v = Math.min(Math.floor(mid[x] / 10), Math.floor(bas[x + 1] / 10));
        if (v !== n && h > 3) melange(c, [214, 220, 208], n % 5 ? .07 : .2);   // courbes de niveau tous les 10 m
        if (eauDouce) { c[0] = 34; c[1] = 58; c[2] = 64; }
      }
      const o = ((res - 1 - z) * res + x) * 4;                        // le nord en haut
      px[o] = c[0]; px[o + 1] = c[1]; px[o + 2] = c[2]; px[o + 3] = 255;
    }
    [bas, mid, haut] = [mid, haut, bas];
  }
  return px;
}

// Calques colorés transparents : biomes, paliers de butin, forêts.
const BUTIN = [[TOPO.tier0, [105, 194, 113]], [TOPO.tier1, [240, 165, 58]], [TOPO.tier2, [240, 104, 79]]];
const COUL_BIOME = [[222, 184, 108], [142, 176, 84], [176, 150, 118], [214, 232, 240], [44, 150, 92]];
export function calque(carte, type, res = 768) {
  const T = i32(carte.couches.topology), tr = cote(T.length, 1), B = carte.couches.biome, bc = canauxBiome(B.length), br = cote(B.length, bc), px = new Uint8ClampedArray(res * res * 4);
  for (let z = 0; z < res; z++) for (let x = 0; x < res; x++) {
    const t = T[Math.floor((z + .5) / res * tr) * tr + Math.floor((x + .5) / res * tr)];
    if (t & TOPO.ocean) continue;
    let c = null;
    if (type === 'butin') c = BUTIN.find(b => t & b[0])?.[1];
    else if (type === 'foret') c = t & TOPO.foret && [105, 194, 113];
    else { let m = 0; const k = Math.floor((z + .5) / res * br) * br + Math.floor((x + .5) / res * br); for (let n = 0; n < bc; n++) if (B[n * br * br + k] > m) { m = B[n * br * br + k]; c = COUL_BIOME[n]; } }
    if (c) px.set([...c, type === 'foret' ? 150 : 105], ((res - 1 - z) * res + x) * 4);
  }
  return px;
}

// Garde la forme des tracés à 1 m près avec beaucoup moins de points (Ramer-Douglas-Peucker).
export function simplifier(pts, tol = 1) {
  if (pts.length < 3) return pts;
  const garde = new Uint8Array(pts.length), pile = [[0, pts.length - 1]];
  garde[0] = garde[pts.length - 1] = 1;
  while (pile.length) {
    const [a, b] = pile.pop(), [ax, ay] = pts[a], dx = pts[b][0] - ax, dy = pts[b][1] - ay, l = Math.hypot(dx, dy) || 1;
    let m = 0, k = -1;
    for (let i = a + 1; i < b; i++) { const d = dx || dy ? Math.abs(dy * (pts[i][0] - ax) - dx * (pts[i][1] - ay)) / l : Math.hypot(pts[i][0] - ax, pts[i][1] - ay); if (d > m) { m = d; k = i; } }
    if (m > tol) { garde[k] = 1; pile.push([a, k], [k, b]); }
  }
  return pts.filter((_, i) => garde[i]);
}

const TRACES = { Road: 'route', Rail: 'rail', River: 'riviere', Powerline: 'ligne' };
export function traces(carte) {
  const r = { route: [], rail: [], riviere: [], ligne: [] };
  for (const c of carte.chemins) {
    const k = TRACES[c.nom.split(' ')[0]];
    if (k && c.points.length > 1) r[k].push([Math.round(c.largeur), simplifier(c.points.map(p => [Math.round(p[0] * 10) / 10, Math.round(p[2] * 10) / 10]))]);
  }
  return r;
}
export const lieux = carte => carte.prefabs.filter(p => p.cat === 'Monument').map(p => [p.id, Math.round(p.pos[0]), Math.round(p.pos[2])]);
