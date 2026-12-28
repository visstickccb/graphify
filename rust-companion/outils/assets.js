// Dernière étape de la mise en ligne, quand la clé KV « actif » vaut le nouveau commit. À lancer avec l'outil « execute » du connecteur Cloudflare.
// Les fichiers passent en « static assets », gratuits et illimités : les requêtes au Worker, elles, partagent 100 000 par jour avec les autres sites du compte.
async () => {
  const NS = '17c0f44cf5114d3b98d1306c466b5c62', script = '/workers/scripts/vx-roam', texte = o => new TextDecoder().decode(o);
  const appel = (method, path, plus) => cloudflare.request({ method, path: `/accounts/${accountId}${path}`, ...plus });
  const lire = async cle => { const v = await appel('GET', `/storage/kv/namespaces/${NS}/values/${encodeURIComponent(cle)}`); return typeof v === 'string' ? new TextEncoder().encode(v) : ArrayBuffer.isView(v) || v instanceof ArrayBuffer ? new Uint8Array(v) : new TextEncoder().encode(JSON.stringify(v)); };
  const TYPES = { js: 'text/javascript; charset=utf-8', css: 'text/css; charset=utf-8', json: 'application/json; charset=utf-8', svg: 'image/svg+xml', png: 'image/png', webp: 'image/webp', jpg: 'image/jpeg', mp3: 'audio/mpeg', woff2: 'font/woff2', bin: 'application/octet-stream' };
  const base64 = o => { let s = ''; for (let i = 0; i < o.length; i += 32768) s += String.fromCharCode(...o.subarray(i, i + 32768)); return btoa(s); };

  const actif = texte(await lire('actif')), manifest = {}, contenus = {};
  // Ceux-là sont réécrits par le Worker à chaque visite.
  const liste = JSON.parse(texte(await lire(`${actif}/fichiers.json`))).filter(f => !f.endsWith('.html') && !['sw.js', 'manifest.webmanifest'].includes(f));
  for (let i = 0; i < liste.length; i += 8) await Promise.all(liste.slice(i, i + 8).map(async f => {
    const o = await lire(`${actif}/${f}`), b = base64(o), x = f.split('.').pop(), h = new Uint8Array(await crypto.subtle.digest('SHA-256', new TextEncoder().encode(b + x)));
    const hash = [...h.slice(0, 16)].map(n => n.toString(16).padStart(2, '0')).join('');
    manifest[`/v/${actif}/${f}`] = { hash, size: o.length }; contenus[hash] = new Blob([b], { type: TYPES[x] });
  }));
  let { jwt, buckets } = (await appel('POST', `${script}/assets-upload-session`, { body: { manifest } })).result;
  const session = jwt;
  for (const lot of buckets) {
    const f = new FormData(); for (const h of lot) f.append(h, contenus[h], h);
    jwt = (await appel('POST', '/workers/assets/upload', { query: { base64: true }, headers: { Authorization: `Bearer ${session}` }, body: f })).result?.jwt || jwt;
  }
  if (buckets.length && jwt === session) throw new Error('Envoi incomplet : rien n\'a changé en ligne.');
  // La classe des escouades ne se déclare qu'une fois, au tout premier envoi.
  const salles = (await appel('GET', '/workers/durable_objects/namespaces', { query: { per_page: 1000 } })).result.some(x => x.script === 'vx-roam' && x.class === 'Escouade');
  const f = new FormData();
  f.append('metadata', new Blob([JSON.stringify({
    main_module: 'worker.js', compatibility_date: '2026-12-01', keep_bindings: ['secret_text'], bindings: [{ type: 'kv_namespace', name: 'FICHIERS', namespace_id: NS }, { type: 'durable_object_namespace', name: 'ESCOUADES', class_name: 'Escouade' }],
    ...(!salles && { migrations: { new_tag: 'v1', new_sqlite_classes: ['Escouade'] } }),
    assets: { jwt, config: { html_handling: 'none', not_found_handling: 'none', _headers: '/v/*\n  Cache-Control: public, max-age=31536000, immutable\n  X-Content-Type-Options: nosniff\n  Referrer-Policy: no-referrer\n' } },
  })], { type: 'application/json' }));
  f.append('worker.js', new Blob([await lire(`${actif}/worker.js`)], { type: 'application/javascript+module' }), 'worker.js');
  await appel('PUT', script, { body: f });
  await appel('POST', `${script}/subdomain`, { body: { enabled: true, previews_enabled: false } });
  // Le réveil ne sert qu'à copier les fichiers : le compte gratuit n'en a que cinq.
  await appel('PUT', `${script}/schedules`, { body: [] });
  return { actif, fichiers: Object.keys(manifest).length, envoyes: buckets.flat().length };
}
