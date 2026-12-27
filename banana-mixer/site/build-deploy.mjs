// Prints the code for the Cloudflare deploy call: patches the live worker with the Visxeur tab and module
import { readFileSync } from "node:fs";
const L = (s) => JSON.stringify(s) + ",";            // one line of the PAGE_PANEL array, as it is written in the source
const inner = (s) => JSON.stringify(s).slice(1, -1); // a fragment inside such a line
const icon = '    <symbol id="i-visxeur" viewBox="0 0 24 24"><g fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"><path d="M6 4v16M12 4v16M18 4v16"/><circle cx="6" cy="14.5" r="2.3" fill="currentColor"/><circle cx="12" cy="8.5" r="2.3" fill="currentColor"/><circle cx="18" cy="12" r="2.3" fill="currentColor"/></g></symbol>';
const navOld = inner('<a href="#reglages" data-onglet="reglages">');
const navNew = inner('<a href="#visxeur" data-onglet="visxeur"><svg class="ic"><use href="#i-visxeur"/></svg><span>Application</span></a><a href="#reglages" data-onglet="reglages">');
const afficherOld = L('  else if (h === "#reglages") vueReglages();');
const hookOld = L('if (location.pathname === "/connexion" || /access_token=|error=/.test(location.hash)) { if (!retourDiscord()) demarrer(); }');
const hookNew = L('if (/[#&]state=vx/.test(location.hash)) location.replace("/visxeur" + location.hash); // connexion Discord de la page Visxeur') + "\n" +
  L('else if (location.pathname === "/connexion" || /access_token=|error=/.test(location.hash)) { if (!retourDiscord()) demarrer(); }');
const vue = readFileSync("vue-visxeur.js", "utf8").trimEnd().split("\n").map(L).join("\n");
const patches = [
  { old: L('    <symbol id="discord"').slice(0, -2), count: 1, mode: "before", add: L(icon) + "\n" },
  { old: navOld, count: 2, mode: "replace", add: navNew },
  { old: afficherOld, count: 1, mode: "after", add: "\n" + L('  else if (h === "#visxeur") vueVisxeur();') },
  { old: L("function vueReglages() {"), count: 1, mode: "before", add: vue + "\n" },
  { old: hookOld, count: 1, mode: "replace", add: hookNew },
  { old: '  if (p === "/api/communaute" && m === "GET")', count: 1, mode: "before", add: '  if (p === "/api/visxeur" && m === "GET") return json(await vxPanel(env));\n' },
  { old: '    const url = new URL(request.url);\n    if (url.pathname.startsWith("/api/"))', count: 1, mode: "replace",
    add: '    const url = new URL(request.url);\n    if (url.pathname === "/robots.txt" || url.pathname === "/visxeur" || url.pathname.startsWith("/visxeur/")) return visxeur(env, request, url).catch(err => json({ erreur: "Erreur : " + texte(err && err.message || err, 200) }, 500));\n    if (url.pathname.startsWith("/api/"))' },
  { old: "export default {", count: 1, mode: "before", add: readFileSync("visxeur-worker.js", "utf8") + "\n" + readFileSync("defi.js", "utf8") + "\n" + readFileSync("reticule.js", "utf8") + "\n" + readFileSync("sensi.js", "utf8") + "\n" + readFileSync("voix.js", "utf8") + "\n" + readFileSync("tube.js", "utf8") + "\n" + readFileSync("sons.js", "utf8") + "\n" + readFileSync("montage.js", "utf8") + "\n" + readFileSync("soustitres.js", "utf8") + "\n" + readFileSync("micro.js", "utf8") + "\n" + readFileSync("raid.js", "utf8") + "\n" + readFileSync("wipe.js", "utf8") + "\n" + readFileSync("setup.js", "utf8") + "\n" + readFileSync("duo.js", "utf8") + "\n" + readFileSync("coupable.js", "utf8") + "\n" + readFileSync("generique.js", "utf8") + "\n" + readFileSync("heures.js", "utf8") + "\n" + readFileSync("voler.js", "utf8") + "\n" + readFileSync("genes.js", "utf8") + "\n" + readFileSync("base.js", "utf8") + "\n" },
];
console.log(`async () => {
  const name = "visstick-communaute";
  const raw = await cloudflare.request({ method: "GET", path: \`/accounts/\${accountId}/workers/scripts/\${name}/content/v2\` });
  const multipart = typeof raw === "string" ? raw : new TextDecoder().decode(raw);
  const start = multipart.indexOf("\\r\\n\\r\\n") + 4;
  const boundary = multipart.slice(0, multipart.indexOf("\\r\\n"));
  let src = multipart.slice(start, multipart.lastIndexOf("\\r\\n" + boundary));
  if (src.includes("vxPanel")) return "deja installe";
  const patches = ${JSON.stringify(patches)};
  for (const p of patches) {
    const n = src.split(p.old).length - 1;
    if (n !== p.count) throw new Error("ancre trouvee " + n + " fois au lieu de " + p.count + " : " + p.old.slice(0, 80));
    src = src.split(p.old).join(p.mode === "replace" ? p.add : p.mode === "before" ? p.add + p.old : p.old + p.add);
  }
  const s = (await cloudflare.request({ method: "GET", path: \`/accounts/\${accountId}/workers/scripts/\${name}/settings\` })).result;
  const bindings = s.bindings.filter(b => b.type !== "secret_text").map(b => b.type === "d1" ? { type: "d1", name: b.name, id: b.id } : { type: b.type, name: b.name, text: b.text });
  const metadata = { main_module: "worker.js", compatibility_date: s.compatibility_date, compatibility_flags: s.compatibility_flags, bindings, keep_bindings: ["secret_text"], observability: s.observability, logpush: s.logpush };
  const form = new FormData();
  form.append("metadata", new Blob([JSON.stringify(metadata)], { type: "application/json" }));
  form.append("worker.js", new Blob([src], { type: "application/javascript+module" }), "worker.js");
  const r = await cloudflare.request({ method: "PUT", path: \`/accounts/\${accountId}/workers/scripts/\${name}\`, body: form });
  return { ok: r.success, taille: src.length, secrets: (await cloudflare.request({ method: "GET", path: \`/accounts/\${accountId}/workers/scripts/\${name}/settings\` })).result.bindings.filter(b => b.type === "secret_text").map(b => b.name) };
}`);
