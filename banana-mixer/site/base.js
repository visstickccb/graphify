// Raid du jour : la bande, c'est-à-dire tous ceux qui jouent par le même lien, et /base sur Discord. Le jeu est dans rust-companion/app/raid-du-jour.js.
// Le score vient du navigateur, sans vérification : il ne doit jamais rien faire gagner.
const VX_BASE = {
  titre: ["Raid du jour n° %s", "Daily raid no. %s"], vide: ["Une base Rust en 3D, la même pour tout le monde. Le drone te la montre 5 secondes, puis trouve l'armoire avec le moins de soufre.\n\nPersonne n'a encore joué ici.", "A 3D Rust base, the same for everyone. The drone shows it for 5 seconds, then reach the tool cupboard with as little sulfur as you can.\n\nNobody here has played yet."],
  soufre: ["%s soufre", "%s sulfur"], rate: ["plus de soufre", "ran out of sulfur"], jouer: ["Raider la base", "Raid the base"], classement: ["Classement", "Ranking"], partout: ["Avoir /base partout", "Get /base everywhere"], pied: ["Nouvelle base chaque jour, gratuit, sans compte", "New base every day, free, no account"],
};
const vxBaseJour = () => Math.floor((Date.now() - Date.UTC(2026, 11, 27)) / VX_JOUR_MS) + 1; // le jour du joueur peut être celui d'avant ou d'après
const vxBaseBande = async (env, g, jour) => (await env.DB.prepare("SELECT qui, nom, d, e FROM vx_bases WHERE g = ? AND jour = ? ORDER BY e = 0, d, cree LIMIT 50").bind(g, jour).all()).results;

async function vxBaseApi(env, request) {
  const rep = (o, statut) => { const r = json(o, statut); r.headers.set("Access-Control-Allow-Origin", "https://vx-roam.visstickcb.workers.dev"); return r; };
  const d = await request.json().catch(() => null) || {}, entre = (x, a, b) => Number.isInteger(x) && x >= a && x <= b, n = vxBaseJour();
  if (!/^[A-Z2-9]{8}$/.test(d.g) || !/^[a-z\d]{16}$/.test(d.qui) || !entre(d.jour, n - 1, n + 1)) return rep({ erreur: "Lien abîmé." }, 400);
  await vxTables(env);
  if (entre(d.d, 1, 200000) && entre(d.e, 0, 3)) {
    const nom = texte(String(d.nom || "").replace(/[^\p{L}\p{N} _.-]/gu, ""), 16);
    // Le premier score du jour reste, seul le pseudo peut changer. shortcut: 3000 scores gardés en tout, à relever si le jeu prend
    await env.DB.batch([
      env.DB.prepare("DELETE FROM vx_bases WHERE jour < ?").bind(n - 7),
      env.DB.prepare("INSERT INTO vx_bases (g, jour, qui, nom, d, e, cree) SELECT ?, ?, ?, ?, ?, ?, ? WHERE (SELECT COUNT(*) FROM vx_bases) < 3000 ON CONFLICT(g, jour, qui) DO UPDATE SET nom = excluded.nom").bind(d.g, d.jour, d.qui, nom, d.d, d.e, Date.now()),
    ]);
  }
  return rep({ joueurs: (await vxBaseBande(env, d.g, d.jour)).map(j => ({ nom: j.nom, d: j.d, e: j.e, moi: j.qui === d.qui })) });
}

// Un salon = une bande : son code vient de son numéro
async function vxBaseMessage(env, en, jour, g) {
  const x = k => VX_BASE[k][en], l = await vxBaseBande(env, g, jour), adresse = "https://" + VX_COURT + "base?g=" + g;
  return { allowed_mentions: { parse: [] }, embeds: [{ color: 0xB9F34A, title: x("titre").replace("%s", jour), image: { url: "https://raw.githubusercontent.com/visstickccb/graphify/d1914ba88c94bba59342643e0426ad98f306df63/rust-companion/app/images/raid-du-jour-" + ["fr", "en"][en] + ".jpg" }, footer: { text: x("pied") },
    description: l.slice(0, 15).map((j, i) => (j.e ? ["🥇", "🥈", "🥉"][i] || "**" + (i + 1) + ".**" : "💥") + " " + (j.nom || ["Un raideur", "A raider"][en]).replace(/([_.-])/g, "\\$1") + " · " + (j.e ? x("soufre").replace("%s", j.d.toLocaleString(["fr", "en"][en])) + " " + "⭐".repeat(j.e) : x("rate"))).join("\n") || x("vide") }],
    components: [{ type: 1, components: [{ type: 2, style: 5, label: x("jouer"), url: adresse }, { type: 2, style: 2, label: x("classement"), custom_id: "base:" + en + ":" + jour + ":" + g }, { type: 2, style: 5, label: x("partout"), url: env.URL_BOT + "/visxeur/bot" }] }] };
}
const vxBaseSalon = async id => Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode("base " + id))).slice(0, 8), b => VX_LETTRES[b % VX_LETTRES.length]).join("");
