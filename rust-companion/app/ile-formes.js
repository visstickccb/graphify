// Formes de l'île : arbres, rochers, herbe, pylônes, fabriqués par calcul. Un sommet = x, y, z, ombrage, normale, matière (0 tronc, 1 feuillage).
const alea = g => () => (g = Math.imul(g ^ g >>> 15, 0x2c1b3c6d) + 0x9e3779b9 | 0, ((g ^ g >>> 13) >>> 0) / 4294967296);
const nor = v => { const l = Math.hypot(...v) || 1; return v.map(x => x / l); };
const tri = (T, a, b, c, m) => { const n = nor([(b[1] - a[1]) * (c[2] - a[2]) - (b[2] - a[2]) * (c[1] - a[1]), (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2]), (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])]); for (const p of [a, b, c]) T.push(p[0], p[1], p[2], p[3] ?? 1, ...(p[4] || n), m); };

function sphere(sub) {
  const t = (1 + Math.sqrt(5)) / 2;
  let v = [[-1, t, 0], [1, t, 0], [-1, -t, 0], [1, -t, 0], [0, -1, t], [0, 1, t], [0, -1, -t], [0, 1, -t], [t, 0, -1], [t, 0, 1], [-t, 0, -1], [-t, 0, 1]].map(nor), f = [[0, 11, 5], [0, 5, 1], [0, 1, 7], [0, 7, 10], [0, 10, 11], [1, 5, 9], [5, 11, 4], [11, 10, 2], [10, 7, 6], [7, 1, 8], [3, 9, 4], [3, 4, 2], [3, 2, 6], [3, 6, 8], [3, 8, 9], [4, 9, 5], [2, 4, 11], [6, 2, 10], [8, 6, 7], [9, 8, 1]].map(x => x.map(i => v[i]));
  for (; sub > 0; sub--) f = f.flatMap(([a, b, c]) => { const m = (p, q) => nor(p.map((x, i) => x + q[i])), d = m(a, b), e = m(b, c), g = m(c, a); return [[a, d, g], [b, e, d], [c, g, e], [d, e, g]]; });
  return f;
}
const tronc = (T, h, r0, r1, n = 5, pente = 0) => { for (let i = 0; i < n; i++) { const p = k => [Math.cos(k / n * 6.2832), Math.sin(k / n * 6.2832)], a = p(i), b = p(i + 1), P = (q, y, r) => [q[0] * r + y * pente, y, q[1] * r, .55 + .45 * y / h, [q[0], 0, q[1]]]; tri(T, P(a, 0, r0), P(b, 0, r0), P(b, h, r1), 0); tri(T, P(a, 0, r0), P(b, h, r1), P(a, h, r1), 0); } };
const boule = (T, [x, y, z], [rx, ry, rz], sub, g) => { const memo = {}, k = v => memo[v.map(q => q.toFixed(2))] ??= .82 + g() * .36; for (const f of sphere(sub)) tri(T, ...f.map(v => { const e = k(v); return [x + v[0] * rx * e, y + v[1] * ry * e, z + v[2] * rz * e, .5 + .5 * Math.max(0, v[1] * .5 + .5), nor([v[0], v[1] * 1.2 + .25, v[2]])]; }), 1); };
const etage = (T, y0, y1, r, n, g, ao) => { const bord = [...Array(n)].map((_, i) => { const a = i / n * 6.2832, q = r * (i % 2 ? .66 : 1) * (.88 + g() * .24); return [Math.cos(a) * q, y0 + (i % 2 ? .28 : 0) + g() * .16, Math.sin(a) * q, 1, nor([Math.cos(a), .75, Math.sin(a)])]; }); for (let i = 0; i < n; i++) tri(T, bord[i], bord[(i + 1) % n], [0, y1, 0, ao, [0, 1, 0]], 1); };

// Cinq essences, chacune de près puis de loin.
export function arbres() {
  const g = alea(7), M = [], debut = [], faire = fn => { const T = []; fn(T); debut.push([M.length / 8, T.length / 8]); M.push(...T); };
  faire(T => { tronc(T, 2.6, .2, .13); for (let k = 0; k < 6; k++) etage(T, 1.3 + k * 1.28, 3.7 + k * 1.3, 2.15 - k * .3, 12, g, k === 5 ? 1 : .42); });                        // conifère
  faire(T => { etage(T, 1.1, 5.4, 2, 5, g, .6); etage(T, 4, 10.2, 1.35, 5, g, 1); });
  faire(T => { tronc(T, 3.4, .24, .15); boule(T, [0, 5.4, 0], [2.5, 2.35, 2.4], 1, g); boule(T, [1.25, 4.3, .7], [1.5, 1.2, 1.4], 1, g); boule(T, [-1.1, 4.6, -.9], [1.45, 1.25, 1.5], 0, g); });   // feuillu
  faire(T => { tronc(T, 3.6, .22, .2, 3); boule(T, [0, 5.1, 0], [2.6, 2.6, 2.6], 0, g); });
  faire(T => { tronc(T, 9.6, .3, .17); boule(T, [0, 10.6, 0], [3.7, 1.35, 3.5], 1, g); boule(T, [1.8, 8.9, 1], [1.9, .8, 1.8], 0, g); boule(T, [-1.6, 8.2, -.8], [1.6, .75, 1.7], 0, g); boule(T, [.3, .7, .6], [1.3, .9, 1.2], 0, g); });   // jungle
  faire(T => { tronc(T, 9.8, .3, .2, 3); boule(T, [0, 10.4, 0], [3.7, 1.5, 3.5], 0, g); });
  faire(T => { tronc(T, 2.9, .17, .1, 5, .16); boule(T, [.6, 3.5, 0], [2.3, .62, 2.1], 1, g); boule(T, [-.5, 2.7, .6], [1.1, .4, 1], 0, g); });              // acacia sec
  faire(T => { tronc(T, 3, .16, .12, 3); boule(T, [.4, 3.4, 0], [2.3, .75, 2.1], 0, g); });
  faire(T => { const C = (x, y0, y1, r) => { for (let i = 0; i < 7; i++) { const p = k => [Math.cos(k / 7 * 6.2832), Math.sin(k / 7 * 6.2832)], a = p(i), b = p(i + 1), P = (q, y, e = 1) => [x + q[0] * r * e, y, q[1] * r * e, .6 + .4 * y / 4, [q[0], e < 1 ? .8 : .1, q[1]]]; tri(T, P(a, y0), P(b, y0), P(b, y1), 1); tri(T, P(a, y0), P(b, y1), P(a, y1), 1); tri(T, P(a, y1), P(b, y1), [x, y1 + r * .8, 0, 1, [0, 1, 0]], 1); } }; C(0, 0, 3.6, .3); C(.75, 1.5, 2.9, .2); C(-.7, 1.1, 2.3, .19); C(.4, 1.4, 1.75, .17); C(-.35, 1, 1.35, .16); });   // cactus
  faire(T => { tronc(T, 3.7, .32, .3, 3); for (let i = 0; i < T.length; i += 8) T[i + 7] = 1; });
  return { sommets: new Float32Array(M), debut };
}
// Rochers à facettes : une boule coupée par des plans au hasard.
export function rochers() {
  const M = [], debut = [];
  for (const [graine, plans, creux] of [[3, 13, .1], [11, 20, .26]]) for (const sub of [3, 1]) {
    const g = alea(graine), P = [...Array(plans)].map(() => [nor([g() - .5, g() - .5, g() - .5]), .66 + g() * .3]), T = [];
    const pos = v => { let r = 1; for (const [n, d] of P) { const k = v[0] * n[0] + v[1] * n[1] + v[2] * n[2]; if (k > .05) r = Math.min(r, d / k); } r *= 1 - creux * (.5 + .5 * Math.sin(v[0] * 5.1 + 1) * Math.cos(v[2] * 4.3 + v[1] * 3.7)); return [v[0] * r, v[1] * r, v[2] * r, 1]; };
    for (const f of sphere(sub)) tri(T, ...f.map(pos), 1);
    // La facette doit regarder dehors ; un peu de rondeur évite l'effet « tente » de loin.
    for (let i = 0; i < T.length; i += 24) if (T[i] * T[i + 4] + T[i + 1] * T[i + 5] + T[i + 2] * T[i + 6] < 0) for (let k = 0; k < 3; k++) for (const o of [4, 5, 6]) T[i + k * 8 + o] *= -1;
    for (let i = 0; i < T.length; i += 8) { const n = nor([T[i + 4] + T[i] * .75, T[i + 5] + T[i + 1] * .75, T[i + 6] + T[i + 2] * .75]); T[i + 4] = n[0]; T[i + 5] = n[1]; T[i + 6] = n[2]; }
    debut.push([M.length / 8, T.length / 8]); M.push(...T);
  }
  return { sommets: new Float32Array(M), debut };
}
// Une touffe : x en travers du brin, y sa hauteur, z son numéro, w son décalage.
export function herbe(brins, simple) { const T = []; for (let b = 0; b < brins; b++) { const w = (b / brins - .5) * 2, P = (x, y) => [x, y, b, w]; simple ? T.push(...P(-1, 0), ...P(1, 0), ...P(0, 1)) : T.push(...P(-1, 0), ...P(1, 0), ...P(.7, .5), ...P(-1, 0), ...P(.7, .5), ...P(-.7, .5), ...P(-.7, .5), ...P(.7, .5), ...P(0, 1)); } return new Float32Array(T); }

// Pylône en treillis. Vraie position et vraie orientation, silhouette simplifiée.
export function pylone(T, x0, y0, z0, angle) {
  const c = Math.cos(angle), s = Math.sin(angle), C = [.42, .43, .42], W = ([x, y, z]) => [x0 + x * c + z * s, y0 + y, z0 - x * s + z * c];
  const barre = (a, b, e) => { const d = nor(b.map((v, i) => v - a[i])), u = nor(Math.abs(d[1]) > .9 ? [1, 0, 0] : [d[2], 0, -d[0]]), v = [d[1] * u[2] - d[2] * u[1], d[2] * u[0] - d[0] * u[2], d[0] * u[1] - d[1] * u[0]], K = [[1, 1], [-1, 1], [-1, -1], [1, -1]];
    for (let i = 0; i < 4; i++) { const p = (q, k) => W(q.map((o, m) => o + (u[m] * K[k % 4][0] + v[m] * K[k % 4][1]) * e)), n = [0, 1, 2].map(m => u[m] * (K[i][0] + K[(i + 1) % 4][0]) / 2 + v[m] * (K[i][1] + K[(i + 1) % 4][1]) / 2), N = [n[0] * c + n[2] * s, n[1], -n[0] * s + n[2] * c]; for (const q of [p(a, i), p(a, i + 1), p(b, i + 1), p(a, i), p(b, i + 1), p(b, i)]) T.push(...q, ...N, ...C); } };
  const L = (y, k) => [[1, 1], [-1, 1], [-1, -1], [1, -1]].map(([a, b]) => [a * k, y, b * k]), E = [[-1, 2.6], [9, 1.7], [18, .9], [26, .5], [29, .12]].map(e => L(...e));
  for (let k = 0; k < 4; k++) for (let i = 0; i < 4; i++) { barre(E[k][i], E[k + 1][i], .11); if (k < 3) { barre(E[k][i], E[k + 1][(i + 1) % 4], .06); barre(E[k + 1][i], E[k + 1][(i + 1) % 4], .06); } }
  for (const y of [20.5, 25]) for (const k of [-1, 1]) { barre([0, y + 1, 0], [k * 6, y, 0], .09); barre([0, y - .4, 0], [k * 6, y, 0], .07); }
  return [[-6, 20.2, 0], [6, 20.2, 0], [-6, 24.7, 0], [6, 24.7, 0]].map(W);
}

// Bruit qui se répète sans couture : quatre motifs différents dans une image de 256.
export function bruit() {
  const n = 256, o = new Uint8Array(n * n * 4), g = alea(41);
  for (let c = 0; c < 4; c++) {
    const f = new Float32Array(n * n); let amp = 1, tot = 0;
    for (let p = c === 3 ? 256 : 8; p <= 256; p *= 2, amp *= .62) {
      const G = Float32Array.from({ length: p * p }, () => g()), e = n / p; tot += amp;
      for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) { const X = x / e, Y = y / e, i = Math.floor(X), j = Math.floor(Y), l = t => t * t * (3 - 2 * t), u = l(X - i), v = l(Y - j), q = (a, b) => G[b % p * p + a % p]; f[y * n + x] += amp * ((q(i, j) * (1 - u) + q(i + 1, j) * u) * (1 - v) + (q(i, j + 1) * (1 - u) + q(i + 1, j + 1) * u) * v); }
    }
    let lo = 1e9, hi = -1e9; for (const v of f) { lo = Math.min(lo, v); hi = Math.max(hi, v); }
    for (let i = 0; i < n * n; i++) o[i * 4 + c] = (f[i] - lo) / (hi - lo) * 255;
  }
  return o;
}
