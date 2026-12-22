// Lit un fichier .map de Rust (WorldSerialization) : en-tête, blocs LZ4, puis protobuf.
// Aucun accès au DOM : le même code tourne dans le navigateur (worker) et dans les tests Node.

const varint = (b, p) => {
  let v = 0, m = 1, c;
  do {
    if (p.i >= b.length) throw new Error('Fichier de carte incomplet');
    c = b[p.i++]; v += (c & 127) * m; m *= 128;
  } while (c & 128);
  return v;
};

function lz4(src, i, end, dst, o) {
  while (i < end) {
    const t = src[i++];
    let n = t >> 4;
    if (n === 15) { let c; do { c = src[i++]; n += c; } while (c === 255); }
    if (o + n > dst.length || i + n > end) throw new Error('Fichier de carte abîmé');
    dst.set(src.subarray(i, i + n), o); i += n; o += n;
    if (i >= end) break;
    const off = src[i] | src[i + 1] << 8; i += 2;
    let len = (t & 15) + 4;
    if ((t & 15) === 15) { let c; do { c = src[i++]; len += c; } while (c === 255); }
    let from = o - off;
    if (!off || from < 0 || o + len > dst.length) throw new Error('Fichier de carte abîmé');
    if (off >= len) { dst.copyWithin(o, from, from + len); o += len; }
    else while (len--) dst[o++] = dst[from++];
  }
  return o;
}

// Chaque bloc est indépendant : drapeaux, taille réelle, taille compressée, données.
function decompresser(b, start) {
  const blocs = [], p = { i: start };
  let total = 0;
  while (p.i < b.length) {
    const f = varint(b, p), brut = varint(b, p), comp = f & 1 ? varint(b, p) : brut;
    if (comp > brut || p.i + comp > b.length || brut > 1 << 26) throw new Error("Ce fichier n'est pas une carte Rust");
    blocs.push([f & 1, p.i, comp, total, brut]); total += brut; p.i += comp;
    if (total > 1 << 30) throw new Error('Carte trop grosse');
  }
  const out = new Uint8Array(total);
  for (const [c, i, n, o, brut] of blocs) {
    if (!c) out.set(b.subarray(i, i + n), o);
    else if (lz4(b, i, i + n, out.subarray(o, o + brut), 0) !== brut) throw new Error('Fichier de carte abîmé');
  }
  return out;
}

function* champs(b, i = 0, end = b.length) {
  const p = { i }, dv = new DataView(b.buffer, b.byteOffset, b.byteLength);
  while (p.i < end) {
    const k = varint(b, p), w = k & 7, n = k >>> 3;
    if (w === 0) yield [n, varint(b, p)];
    else if (w === 5) { yield [n, dv.getFloat32(p.i, true)]; p.i += 4; }
    else if (w === 1) { yield [n, dv.getFloat64(p.i, true)]; p.i += 8; }
    else if (w === 2) { const l = varint(b, p); yield [n, b.subarray(p.i, p.i + l)]; p.i += l; }
    else throw new Error("Ce fichier n'est pas une carte Rust");
  }
}
const texte = b => new TextDecoder().decode(b);
const vec = (b, v = [0, 0, 0]) => { for (const [n, x] of champs(b)) if (n <= 3) v[n - 1] = x; return v; };

export function lireCarte(buffer) {
  const b = new Uint8Array(buffer);
  if (b.length < 16) throw new Error("Ce fichier n'est pas une carte Rust");
  const version = new DataView(b.buffer, b.byteOffset).getUint32(0, true);
  if (version < 8 || version > 40) throw new Error("Ce fichier n'est pas une carte Rust");
  // La version 10 ajoute la date (8 octets) avant les données.
  const monde = decompresser(b, version >= 10 ? 12 : 4);
  const r = { version, taille: 0, couches: {}, prefabs: [], chemins: [] };
  for (const [n, v] of champs(monde)) {
    if (n === 1) r.taille = v;
    else if (n === 2) { let nom = '', data; for (const [k, x] of champs(v)) k === 1 ? nom = texte(x) : data = x; r.couches[nom] = data; }
    else if (n === 3) {
      const o = { cat: '', id: 0, pos: [0, 0, 0], rot: [0, 0, 0], ech: [1, 1, 1] };
      for (const [k, x] of champs(v)) { if (k === 1) o.cat = texte(x); else if (k === 2) o.id = x; else if (k === 3) o.pos = vec(x); else if (k === 4) o.rot = vec(x); else if (k === 5) o.ech = vec(x, [1, 1, 1]); }
      r.prefabs.push(o);
    } else if (n === 4) {
      const o = { nom: '', largeur: 0, points: [] };
      for (const [k, x] of champs(v)) { if (k === 1) o.nom = texte(x); else if (k === 5) o.largeur = x; else if (k === 15) o.points.push(vec(x)); }
      r.chemins.push(o);
    }
  }
  if (!r.taille || !r.couches.height && !r.couches.terrain) throw new Error("Ce fichier n'est pas une carte Rust");
  return r;
}
