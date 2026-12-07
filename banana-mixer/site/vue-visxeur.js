function vueVisxeur() {
  $("#vue").innerHTML = '<h2>Visxeur Audio</h2><div id="vx-chiffres" class="chiffres" style="margin-top:18px"><p class="chargement">Chargement…</p></div>' +
    '<section class="bloc" style="margin-top:16px"><div class="bloc-tete"><h3>Comptes</h3><span id="vx-lien" style="color:var(--doux);font-size:13.5px"></span></div><ul class="liste membres" id="vx-comptes"></ul></section>';
  api("/api/visxeur").then(function (d) {
    function tuile(lib, val, sous) { return '<div class="chiffre"><div class="lib">' + lib + '</div><div class="val">' + val + '</div><div class="sous">' + sous + "</div></div>"; }
    $("#vx-chiffres").innerHTML = tuile("Comptes", d.total, d.nouveaux + " cette semaine") + tuile("Premium", d.premium, d.total ? Math.round(d.premium / d.total * 100) + " % des comptes" : "—") +
      tuile("Discord lié", d.discord, "rôle Premium vérifié par le bot") + tuile("Actifs sur 7 jours", d.actifs, d.google ? "Google + Discord" : "Discord (Google à configurer)");
    $("#vx-lien").textContent = d.lien;
    $("#vx-comptes").innerHTML = d.comptes.length ? d.comptes.map(function (c) {
      var infos = [c.premium ? "Premium" : "Gratuit", c.email, c.discord ? "Discord : " + c.discord_nom : "Discord non lié", c.vu ? "vu " + ilYa(c.vu) : "créé " + ilYa(c.cree)];
      return '<li><div class="membre"><b>' + e(c.nom || c.email || "Compte") + "</b><span>" + infos.filter(Boolean).map(e).join(" · ") + "</span></div></li>";
    }).join("") : '<li class="vide-court">Aucun compte pour l\'instant.</li>';
  }).catch(function (err) { toast(err.message, true); });
}
