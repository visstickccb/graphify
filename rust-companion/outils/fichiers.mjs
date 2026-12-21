// Écrit app/fichiers.json : la liste des fichiers à mettre en ligne et à garder hors ligne. node outils/fichiers.mjs
import { readdirSync, writeFileSync } from 'fs';
const app = new URL('../app/', import.meta.url);
const l = readdirSync(app, { recursive: true, withFileTypes: true }).filter(f => f.isFile()).map(f => `${f.parentPath ?? f.path}/${f.name}`.replaceAll('\\', '/').split('/app/').pop().replace(/^\/+/, '')).filter(f => f !== 'fichiers.json').sort();
writeFileSync(new URL('fichiers.json', app), JSON.stringify(l, null, 1) + '\n');
console.log(`${l.length} fichiers`);
