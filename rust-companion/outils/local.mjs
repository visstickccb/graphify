// Lance l'appli sur http://localhost:8788 avec le vrai Worker, les fichiers venant du disque. node outils/local.mjs
// STEAM_KEY=… node outils/local.mjs pour essayer la recherche de serveurs.
import { createServer } from 'http';
import { existsSync, readFileSync } from 'fs';
import worker from '../worker.js';

const V = '0'.repeat(40), app = new URL('../app/', import.meta.url), port = +process.env.PORT || 8788;
export const FICHIERS = { async get(k, o) { if (k === 'actif') return V; const f = new URL(k.slice(41), app); if (!existsSync(f)) return null; const b = readFileSync(f); return o?.type === 'stream' ? b : b.toString(); } };
createServer(async (q, r) => {
  const x = await worker.fetch(new Request(`http://localhost:${port}${q.url}`, { method: q.method }), { ...process.env, FICHIERS }, { waitUntil() {} });
  const h = Object.fromEntries(x.headers); delete h['strict-transport-security']; h['cache-control'] = 'no-store';
  r.writeHead(x.status, h); r.end(Buffer.from(await x.arrayBuffer()));
}).listen(port, () => console.log(`http://localhost:${port}`));
