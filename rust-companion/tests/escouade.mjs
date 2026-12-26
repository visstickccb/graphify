// Vérifie la salle d'escouade et ce que l'appli accepte des autres, avec de fausses connexions. node tests/escouade.mjs
import assert from 'assert';

let dernier;
class Prise { recu = []; accept() {} send(s) { this.recu.push(JSON.parse(s)); } close(c) { this.ferme = c; } serializeAttachment(x) { this.a = structuredClone(x); } deserializeAttachment() { return structuredClone(this.a); } get fin() { return this.recu.at(-1); } }
globalThis.WebSocketPair = class { constructor() { this[0] = {}; this[1] = dernier = new Prise(); } };
globalThis.WebSocketRequestResponsePair = class {};
const Vraie = Response; globalThis.Response = class extends Vraie { constructor(b, o) { super(b, o?.status === 101 ? {} : o); } };   // Node refuse le statut 101
globalThis.addEventListener = () => {};
const { Escouade } = await import('../worker.js'), { lireCode, propre } = await import('../app/escouade.js');

const m = new Map(), prises = [], ctx = { acceptWebSocket: w => prises.push(w), getWebSockets: () => [...prises], setWebSocketAutoResponse() {}, blockConcurrencyWhile: f => f(), storage: { list: async () => new Map(m), put: (k, v) => m.set(k, v), delete: k => m.delete(k), setAlarm() {}, deleteAll: async () => m.clear() } };
let salle = new Escouade(ctx); await 0;
const entrer = async neuf => { await salle.fetch(new Request(`https://x.test/api/escouade/ABCDEFGH${neuf ? '?neuf' : ''}`)); return dernier; }, dire = (w, x) => salle.webSocketMessage(w, typeof x === 'string' ? x : JSON.stringify(x));

assert.equal((await entrer()).ferme, 4004, 'code inconnu');
const a = await entrer(1); assert.equal(a.fin.t, 'tout'); assert.deepEqual(a.fin.doc, {}); assert.equal((await entrer(1)).ferme, 4009, 'code déjà pris');
dire(a, { t: 'moi', nom: '  Léo  ', c: 11 }); assert.deepEqual([a.fin.gens[0].nom, a.fin.gens[0].c], ['Léo', 3]);
dire(a, { t: 'met', k: 'm:1', v: { t: 'base', x: 1, z: 2 } }); dire(a, { t: 'met', k: 'o:1', v: { id: 'sulfur', but: 1000, fait: 0 } });
for (const faux of ['{oups', 'null', { t: 'met', k: '__proto__', v: {} }, { t: 'met', k: 'm:2', v: [1] }, { t: 'met', k: 'm:3', v: { c: 'x'.repeat(7000) } }, { t: 'plus', k: 'm:1', n: 5 }, { t: 'plus', k: 'o:1', n: 'Infinity' }]) dire(a, faux);
const b = await entrer(); assert.deepEqual(Object.keys(b.fin.doc), ['m:1', 'o:1']); assert.equal(b.fin.gens.length, 2);
dire(a, { t: 'plus', k: 'o:1', n: 300 }); dire(b, { t: 'plus', k: 'o:1', n: 200 }); assert.equal(a.fin.v.fait, 500); assert.equal(b.fin.v.fait, 500);
dire(b, { t: 'vu', k: 'carte', x: 1.4, z: 9 }); assert.deepEqual([a.fin.t, a.fin.x, b.fin.t], ['vu', 1, 'met'], 'le pointeur ne revient pas à son auteur');
for (let i = 0; i < 500; i++) dire(b, { t: 'met', k: 'f:' + i, v: { n: 'x' } }); assert.ok(m.size < 60, 'un joueur ne peut pas inonder la salle');
// La salle se réveille avec tout son contenu, puis s'efface.
salle = new Escouade(ctx); await 0; assert.equal((await entrer()).fin.doc['o:1'].fait, 500);
for (let i = prises.length; i < 12; i++) await entrer(); assert.equal((await entrer()).ferme, 4001, 'douze joueurs au plus');
await salle.alarm(); assert.ok(m.size, 'jamais effacée quand quelqu’un est là'); prises.length = 0; await salle.alarm(); assert.equal(m.size, 0); assert.equal((await entrer()).ferme, 4004);

assert.deepEqual(['abcd-2345', ' https://x.test/#/escouade/ABCD2345 ', 'ABCD234', 'ABCDEFG0', ''].map(lireCode), ['ABCD2345', 'ABCD2345', null, null, null]);
assert.equal(propre('m:1', { t: 'pirate', x: 1, z: 1 }), null); assert.equal(propre('m:1', { t: 'base', x: 1e9, z: 1 }), null); assert.equal(propre('x:1', {}), null);
assert.deepEqual(propre('m:1', { t: 'base', x: 1, z: 2, n: 7, b: '<script>', plus: 1 }), { t: 'base', x: 1, z: 2, n: '7', c: '', k: '', q: '', r: 0 });
assert.equal(propre('s:1', { id: '1.2.3.4:28015', carte: { fichier: 'javascript:alert(1)' } }).carte, null);
console.log('escouade ok');
