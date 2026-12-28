#pragma once
#include "Skins.h"
#include "Filter.h"

// The app in plain words: what a page is for and how to use it in three steps ("?" at the top), and what each slider does (its help bubble)
namespace ui
{
inline const Explained& explained(int tab)
{
    static const Explained all[] {
        { 0, "Filtre", "Change la lumière et les couleurs de ton écran, même en jeu. VX Optic règle l'écran, il ne touche pas au jeu.",
          { "Choisis un profil en haut : Rust nuit, Vif, Jeu…", "Clique sur « Activer le filtre ». Ton écran change tout de suite.", "Envie d'ajuster ? Bouge un curseur à droite. Ctrl + Z revient en arrière." },
          "Vision auto s'occupe de tout : plus de lumière dans le noir, rien en plein jour." },
        { 10, "Jeux", "Tes jeux, et ce que VX Optic met en place tout seul pour chacun.",
          { "Clique sur un jeu dans la liste.", "Choisis son filtre, son réticule et sa résolution.", "Lance ton jeu : tout se met en place. Ferme-le : tout revient comme avant." },
          "« Comme dans un autre jeu… » te donne la même visée partout. Le mode potato allège les graphismes. Dans CS2, tes gros rounds se gardent tout seuls et ta mort passe en killcam." },
        { 5, "Réticule", "Affiche un viseur au centre de ton écran, par-dessus le jeu.",
          { "Choisis un modèle, ou colle ton code Valorant ou CS2.", "Règle sa taille, son épaisseur et sa couleur.", "Clique sur « Afficher le réticule »." },
          "Tu ne le vois pas en jeu ? Mets le jeu en « fenêtré sans bordure »." },
        { 9, "Curseur", "Change ta flèche de souris partout dans Windows.",
          { "Choisis une forme.", "Règle sa taille, sa couleur et son contour.", "Clique sur « Mettre ce curseur »." },
          "« Remettre celui d'avant » te rend ta flèche d'origine quand tu veux. « Souris » : le DPI, la fréquence et la batterie de ta Razer ou de ta Logitech, trouvée toute seule." },
        { 6, "Clips", "Garde les dernières secondes de ta partie. Quand il se passe un truc, tu les enregistres.",
          { "Allume « Enregistrement des clips ».", "Joue normalement.", "Une belle action ? Appuie sur ta touche de clip, ou sur « Sauver le clip »." },
          "« Killcam » : tes dernières secondes repassent au ralenti, par-dessus le jeu. « Mot magique » : dis ton mot, et le clip est sauvé. « Monter un best-of » : l'appli coupe tes clips sur le rythme d'une musique, toute seule." },
        { 8, "Live", "Montre ton filtre à tes viewers. Sans ça, un logiciel de live filme le jeu sans tes couleurs.",
          { "Clique sur « Ouvrir VX Live ».", "Dans ton logiciel de live, ajoute une « Capture de fenêtre » et choisis « VX Live ».", "Retire l'ancienne capture du jeu. C'est tout." },
          "L'image se fige en live ? Mets ton jeu en « plein écran fenêtré »." },
        { 3, "Résolution", "Change la vraie résolution de ton écran, pour jouer en étiré par exemple.",
          { "Choisis ton écran.", "Clique sur une résolution : 4/3, 16/10, 16/9…", "Confirme. Sans réponse, tout revient comme avant." },
          "« Revenir à la normale » remet ton écran comme au départ." },
        { 4, "Performance", "Règle Windows et ta carte graphique pour gagner en fluidité.",
          { "Dans « Bilan », regarde ce qui freine ton PC. Après une partie, « Coupable » dit ce qui a gêné ton jeu.", "Dans « PC », clique sur « Tout optimiser ».", "Lance un « Test FPS » avant et après : tu vois ce que tu as vraiment gagné." },
          "Tout s'annule d'un clic : « Tout remettre comme avant »." },
        { 7, "Macros", "Une touche en envoie plusieurs autres à ta place.",
          { "Clique sur « Nouvelle macro ».", "Choisis ta touche, puis celles qu'elle doit envoyer.", "Règle combien de fois, et à quelle vitesse. Échap arrête tout." },
          "Certains jeux peuvent bannir pour ça : VX Optic les coupe tout seul dans ces jeux-là." },
        { 2, "Raccourcis", "Commande VX Optic au clavier ou à la souris, sans quitter ton jeu.",
          { "Clique sur une action.", "Appuie sur la touche que tu veux. Échap la retire.", "En jeu, garde la touche de la roue enfoncée, pousse la souris, relâche." },
          "Clique sur une part de la roue pour changer ce qu'elle fait." },
        { 1, "Forum", "Les profils et les clips de la communauté.",
          { "Choisis « Profils », « Réticules » ou « Clips ».", "Un profil te plaît ? Clique sur « Installer ».", "Mets un cœur à ceux que tu aimes." },
          "Les profils officiels sont gratuits pour tout le monde." } };
    return explainedIn(all, tab);
}

// What a slider does, by its place in vv::params
inline juce::String helpOf(int id)
{
    static const std::array<const char*, vv::count> said {
        "Éclaircit ou assombrit toute l'image.", "Creuse l'écart entre le clair et le sombre.", "Comme ouvrir les yeux plus grand : multiplie la lumière.", "Plus haut, on voit mieux dans le sombre sans trop toucher au reste.",
        "Fait tourner toutes les couleurs. 0 : normal.", "Des couleurs plus fortes, toutes ensemble.", "Renforce surtout les couleurs pâles : plus doux que la saturation.",
        "Fait ressortir ce qui se cache dans l'ombre.", "Éclaircit seulement ce qui est presque noir.", "Calme ou renforce les zones très claires : neige, ciel, lampes.", "Enlève l'effet de brume.", "Des formes plus nettes à l'œil.",
        "Relève ou enfonce le noir.", "La lumière du milieu : ni le noir, ni le blanc.", "La force du blanc.", "À gauche plus bleu, à droite plus orange.", "À gauche plus vert, à droite plus rose.",
        "Ajoute ou retire du rouge.", "Ajoute ou retire du vert.", "Ajoute ou retire du bleu." };
    return tx(said[(size_t) id]);
}
}
