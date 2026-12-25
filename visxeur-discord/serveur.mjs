// Écrit les fichiers de « travaux » lus par le bot (worker visstick-communaute) : identité, émojis, salons, messages. Lancer : node serveur.mjs
import { readFileSync, writeFileSync } from 'node:fs';
const G = '1578928497005568204', PAGE = 'https://visstick-communaute.visstickcb.workers.dev/visxeur/telecharger', DEMO = 'https://claude.ai/artifact/KjCkpwvqf6Bk5MXK9YkJS3', CREATEUR = '<@805183404056379463>', INVITATION = 'https://discord.gg/G4hnhakaYt';
const R = { creator: '1578930906968887299', cocreator: '1586103986556117012', investisseur: '1586103987860676698', staff: '1578930907983777853', commande: '1579967073109418035', acheteur: '1578937198676541520', premium: '1579610610432217209', streamer: '1585084756213637315', booster: '1580993369331470487', client: '1578930908805726341' };
const lecture = [{ id: R.staff, type: 0, allow: '2048', deny: '0' }, { id: G, type: 0, allow: '0', deny: '309237647360' }];
const g = '/guilds/' + G, pourquoi = 'Nouvelle identité Visxeur', ecrire = (n, l) => { writeFileSync(new URL(n + '.json', import.meta.url), JSON.stringify(l, null, 1) + '\n'); console.log(n, l.length, 'appels'); };

// Les mêmes couleurs que les grades des applis (ui::gradeOf dans Theme.h) ; Acheteur en rose pour ne pas être confondu avec Premium
const couleurs = [[R.creator, { name: 'Creator', color: 0xff4d5e }], [R.cocreator, { name: 'Co-Creator', color: 0x6f7dff }], [R.staff, { name: 'Staff', color: 0x7fd0ff }], [R.investisseur, { name: 'Investisseur', color: 0x2bff5b }], [R.streamer, { name: 'Streamer', color: 0xff8a3d }], [R.premium, { color: 0xffc857 }], [R.booster, { color: 0xb44cff }], [R.acheteur, { color: 0xff7ac0 }], [R.commande, { color: 0x969ca8 }], [R.client, { color: 0x5ee6a8 }]].map(([id, c]) => ['PATCH', `${g}/roles/${id}`, c, pourquoi]);

ecrire('1-identite', [
  ['PATCH', g, { name: 'Visxeur', icon: 'image:images/serveur.gif', splash: 'image:images/invitation.jpg', description: 'VX Optic et Visxeur Audio : deux applis Windows gratuites pour jouer mieux. Et des bots Discord sur mesure.' }, pourquoi],
  ...couleurs,
  ['PATCH', '/users/@me', { avatar: 'image:images/bot.gif', banner: 'image:images/bot-banniere.jpg' }],
  ['PATCH', '/users/@me', { username: 'VX' }],
  ['PATCH', '/applications/@me', { icon: 'image:images/bot.png', description: 'Le bot du Discord Visxeur : arrivées, nouveautés, clips et sécurité.' }],
  ...[['1581360976945742010', 'Liens'], ['1581360978258567288', 'Invitations'], ['1581360979579502693', 'Mentions'], ['1581360980707774615', 'Spam'], ['1581360981999882374', 'Contenu interdit']].map(([id, n]) => ['PATCH', `${g}/auto-moderation/rules/${id}`, { name: 'VX · ' + n }, pourquoi]),
]);

ecrire('2-emojis', [['visxeur', 'visxeur'], ['vxoptic', 'optic'], ['vxaudio', 'audio'], ['vxfiltre', 'filtre'], ['vxreticule', 'reticule'], ['vxclips', 'clips'], ['vxecran', 'ecran'], ['vxperf', 'perf'], ['vxtouches', 'touches'], ['vxmicro', 'micro'], ['vxvoix', 'voix'], ['vxsons', 'sons'], ['vxbot', 'bot'], ['vxetoile', 'etoile'], ['vxcoche', 'coche']].map(([n, f]) => ['POST', g + '/emojis', { name: n, image: `image:images/e-${f}.png`, roles: [] }, pourquoi]));

// Catégories dans l'ordre, chacune avec ses salons : [id, nom, sujet]
const S = [
  ['1578930909946581002', '◉ ACCUEIL', [['1578930911041294438', '👋・bienvenue', 'Commence ici.'], ['1578930911926550752', '📜・règlement', 'Les six règles du serveur.'], ['1578930913088110693', '📣・annonces', 'Les grandes annonces Visxeur.'], ['1578930916229906613', '✨・nouveautés', 'Les nouvelles versions des applis et des bots.'], ['1585042227338551296', '🎁・gw', 'Les giveaways Visxeur. Clique sur Participer.'], ['1585084763759190089', '📨・invitations', 'Invite tes amis et gagne du Premium. Le classement se met à jour tout seul.'], ['1585084760559063063', '🎥・content-média', 'Chaque nouveau TikTok de @vssstick arrive ici.']]],
  ['1578930913901940836', '◉ BOTS', [['1578930914132496491', '💎・présentation', 'Ce que fait Visstick Bot.'], ['1578930915353305158', '💶・tarifs', 'Visstick Bot et bots sur mesure.'], ['1579076668742443088', '🎮・démo', 'Essaie Visstick Bot sur un faux serveur.'], ['1578930917093806191', '🏆・avis-clients', 'Les avis sur les bots.']]],
  ['1578930917865431200', '◉ COMMUNAUTÉ', [['1578930918461018296', '💬・discussion', 'Parle de tout, dans le respect.'], ['1578930922185687271', '🎬・clips', 'Tes clips et tes images. Ceux partagés depuis VX Optic arrivent ici.'], ['1578930919891411055', '🖥️・montre-ton-serveur', 'Présente ton serveur.'], ['1578930921510539296', '💡・idées-et-suggestions', 'Une idée pour une appli ou un bot ? Pose-la ici.']]],
  ['1578930923829727457', '◉ SUPPORT', [['1578930924823777320', '🎫・support', 'Une question, un bug ? On te répond ici.'], ['1578930925545463941', '🔒・espace-clients', 'Réservé aux acheteurs de Visstick Bot.']]],
  ['1578930926245781735', '◉ VOCAL', [['1578930927084769280', '🔊・Vocal'], ['1578930928577814590', '🎥・Démo en direct']]],
  ['1578930929110618276', '◉ STAFF', [['1578930930448597022', '🧭・staff', 'Entre nous.'], ['1581360975410630811', '🛡️・sécurité', 'Alertes AutoMod et sanctions automatiques du bot.'], ['1578947058788864090', '📋・logs', 'Arrivées, bans, mutes et rôles donnés par le bot.'], ['1578930931824337018', '👥・Réunion']]],
];
const APPLIS = ['NOUVELLE', '◉ APPLIS', [['1581094400451285182', '📥・téléchargement', 'VX Optic et Visxeur Audio : gratuit, pour Windows 10 et 11.', lecture], ['1581029739085176944', '🛠️・patch-notes', 'Tout ce qui change, version par version.', lecture], ['1581349642166341712', '⭐・avis-appli', 'Les avis sur VX Optic et Visxeur Audio, avec ceux donnés depuis les applis.']]];
const salon = ([id, name, topic, permission_overwrites]) => ['PATCH', '/channels/' + id, { name, ...(topic && { topic }), ...(permission_overwrites && { permission_overwrites }) }, pourquoi];
ecrire('3-salons', [['POST', g + '/channels', { name: APPLIS[1], type: 4 }, pourquoi], ...S.map(([id, name]) => ['PATCH', '/channels/' + id, { name }, pourquoi]), ...[...S.slice(0, 1), APPLIS, ...S.slice(1)].flatMap(c => c[2]).map(salon)]);
// L'ordre : le numéro de la nouvelle catégorie n'est connu qu'après sa création
export const ordre = nouvelle => { let p = 0; return [S[0], [nouvelle, APPLIS[1], APPLIS[2]], ...S.slice(1)].flatMap(([id, , l], i) => [{ id, position: i + 1 }, ...l.map(([x]) => ({ id: x, position: p++, parent_id: id, lock_permissions: false }))]); };

// ---------- Messages (composants V2 de Discord) ----------
const id = n => [...S, APPLIS].flatMap(c => c[2]).find(c => c[1].endsWith('・' + n))[0], s = n => `<#${id(n)}>`;
const t = content => ({ type: 10, content }), image = n => ({ type: 12, items: [{ media: { url: 'attachment://' + n + '.jpg' } }] }), ligne = { type: 14, divider: true, spacing: 2 }, vide = { type: 14, divider: false, spacing: 1 };
const vignette = (texte, n) => ({ type: 9, components: [t(texte)], accessory: { type: 11, media: { url: 'attachment://' + n + '.png' } } }), boutons = (...l) => ({ type: 1, components: l.map(([label, url, emoji]) => ({ type: 2, style: 5, label, url, ...(emoji && { emoji: { name: emoji } }) })) });
const message = (n, mid, images, ...c) => ['PATCH', `/channels/${id(n)}/messages/${mid}`, { flags: 32768, content: '', embeds: [], allowed_mentions: { parse: [] }, components: [{ type: 17, accent_color: 0x8ea6ff, components: c }] }, undefined, images.map(x => x + (x.startsWith('logo-') ? '.png' : '.jpg'))];

ecrire('4-messages', [
  message('bienvenue', '1578947060915376160', ['bienvenue', 'logo-optic', 'logo-audio', 'logo-vx'], image('bienvenue'),
    t('Deux applis Windows gratuites pour jouer mieux, avec un seul compte. Et des bots Discord faits pour ton serveur.'), ligne,
    vignette('### VX Optic\nTon écran, prêt pour jouer.\n:vxfiltre: Filtre de lumière et de couleurs\n:vxreticule: Réticule à ton goût\n:vxclips: Clips avec une seule touche\n:vxecran: Résolution étirée et performance', 'logo-optic'), vide,
    vignette('### Visxeur Audio\nTa voix, propre et à ta façon.\n:vxmicro: Clavier et ventilo effacés\n:vxvoix: Voix modifiées en direct\n:vxsons: Soundboard en jeu et sur Discord', 'logo-audio'), vide,
    vignette(`### Visstick Bot\nLe bot Discord et le site qui rangent tout ton staff FiveM au même endroit.\n:vxbot: Tout est dans ${s('présentation')}`, 'logo-vx'), ligne,
    t(`Lis ${s('règlement')}, puis viens dire bonjour dans ${s('discussion')}. Une question ? ${s('support')}`), boutons(['Télécharger les applis', PAGE, '📥'])),
  message('règlement', '1578947073040973904', ['reglement'], image('reglement'),
    t(`**1.** Respect pour tout le monde : pas d'insultes, de harcèlement ni de propos discriminatoires.\n**2.** Pas de spam ni de pub sans autorisation (sauf dans ${s('montre-ton-serveur')} pour présenter ton serveur).\n**3.** Pas de contenu NSFW, choquant ou illégal.\n**4.** Pas de leak, de revente ni de partage des fichiers Visstick Bot.\n**5.** Les demandes d'aide vont dans ${s('support')}, pas en DM au Staff.\n**6.** Le Staff a le dernier mot sur la modération.`), ligne, t('-# En restant sur le serveur, tu acceptes ces règles.')),
  message('téléchargement', '1581371789500747920', ['telechargement', 'logo-optic', 'logo-audio'], image('telechargement'),
    vignette('### VX Optic\n:vxfiltre: Filtre de lumière et de couleurs, avec des profils prêts à jouer\n:vxreticule: Réticule au centre de l\'écran\n:vxclips: Tes dernières secondes de jeu gardées avec une touche\n:vxecran: Résolution étirée\n:vxtouches: Macros et raccourcis\n:vxperf: Réglages Windows, NVIDIA et AMD', 'logo-optic'), vide,
    vignette('### Visxeur Audio\n:vxmicro: Antibruit : clavier, ventilo et souffle disparaissent\n:vxvoix: Voix Grave, Monstre, Aigu, Chipmunk ou UHQ\n:vxsons: Tes sons sur la touche de ton choix, en jeu et sur Discord', 'logo-audio'), boutons(['Télécharger', PAGE, '📥']), ligne,
    t('### Les rangs\n**Basic** : gratuit. 3 sons, voix Grave, couleurs jusqu\'à 50, réticule, clips, résolution et performance.\n**Booster** : 5 sons, voix UHQ, compresseur, couleurs jusqu\'à 62, clips de 3 minutes, thème Galaxie et curseur Étoile.\n**Premium** : tout, couleurs jusqu\'à 150, résolution étirée automatique par jeu, thème Or, curseur Éclair, plus le forum pour publier tes configs, soundboards et profils.\n**Streamer** : comme Premium, couleurs jusqu\'à 120, pour ceux qui créent du contenu.\n:vxcoche: Même compte et même rang dans les deux applis. Connecte-toi avec Discord et ton rôle est reconnu.'), ligne,
    t('### Installation\n**1.** Lance le fichier téléchargé.\n**2.** Visxeur Audio : clique sur « Installer VB-CABLE automatiquement », redémarre, puis choisis ton micro et ton casque dans l\'onglet **Sortie**.\n**3.** VX Optic : choisis un profil, puis **Activer le filtre**.'),
    t(`-# Si Windows affiche « Windows a protégé votre ordinateur » : Informations complémentaires, puis Exécuter quand même.\n-# Réticule : mets ton jeu en fenêtré sans bordure. Certains anti-triche n'aiment pas les fenêtres par-dessus le jeu : à tes risques.\n-# C'est la seule page officielle, ne télécharge pas ailleurs. Un bug, une idée ? ${s('support')}`)),
  ['PATCH', `/channels/${id('annonces')}/messages/1578947075549429872`, { content: `🎉 **Le Discord Visxeur est ouvert !**\nTu connais des joueurs, ou des staffs FiveM ? Envoie-leur le lien 👇\n${INVITATION}`, allowed_mentions: { parse: [] } }],
]);
ecrire('5-messages', [
  message('présentation', '1578947077210374225', ['visstick-bot'], image('visstick-bot'),
    t('### Le site de gestion du staff\nTableau de bord en direct (mode Dashboard ou classique), dossiers joueurs, barème de jail qui calcule tout seul, service du staff avec les heures, candidatures avec votes, absences, réunions, agenda, promotions, discussion et appels entre staffs.'), ligne,
    t('### Le bot Discord\nTickets légal, illégal et général (un seul rôle pingé), candidatures, /ban sur tous tes Discord d\'un coup, rôles automatiques, logs, statut de ton serveur FiveM en direct.'), ligne,
    t('### Partout\nSur PC, en plein écran sur la télé du staff, et sur téléphone comme une appli.'), ligne,
    t('### Chez toi\nHébergé sur ton propre compte Cloudflare, gratuitement : tes données restent à toi. Installation guidée pas à pas.'), ligne, t(`:vxbot: Essaie-le dans ${s('démo')} · Les prix sont dans ${s('tarifs')}`)),
  message('tarifs', '1578947078976045147', ['tarifs'], image('tarifs'),
    t('## Visstick Bot : 9 € / mois\n:vxcoche: Le bot Discord et le site de gestion du staff\n:vxcoche: Toutes les mises à jour incluses\n:vxcoche: Installation guidée\n:vxcoche: Support sur ce Discord'), ligne,
    t('## Bot perso : sur devis\nUn bot Discord fait rien que pour ton serveur, FiveM ou pas : tickets, modération, économie, jeux, commandes sur mesure… Tu m\'expliques ton idée, je te fais un prix.'), ligne, t(`Essaie Visstick Bot dans ${s('démo')}. Pour commander : écris en DM à ${CREATEUR} ou passe par ${s('support')}.`)),
  message('démo', '1579076676707684413', ['demo'], image('demo'),
    t(`Clique sur le bouton : c'est le vrai site de gestion, sur un faux serveur FiveM.\n\nOuvre tout ce que tu veux : tableau de bord, candidatures, tickets, jails, service du staff, agenda… Rien n'est enregistré.`), boutons(['Ouvrir la démo', DEMO, '🎮']), ligne, t(`Ça te plaît ? Les prix sont dans ${s('tarifs')}. Pour un bot fait sur mesure, écris à ${CREATEUR}.`)),
  message('avis-clients', '1578947083132739615', ['avis'], image('avis'), t('Tu as acheté Visstick Bot pour ton serveur ? Laisse ton avis ici : ce qui t\'aide le plus, ce qui manque.\n-# Seuls les membres avec le rôle Acheteur peuvent écrire ici.')),
  message('support', '1578947085254922353', ['support'], image('support'), t(`Pose ta question ici, avec une capture d'écran si tu peux. Le Staff te répond dès que possible.\n\n:vxbot: Pour acheter ou voir une démo : DM ${CREATEUR}\n:vxcoche: Tu as acheté Visstick Bot ? Ton espace privé : ${s('espace-clients')}`)),
  message('espace-clients', '1578947088316899329', ['clients'], image('clients'), t('Salon réservé aux acheteurs de Visstick Bot (rôle Acheteur) : aide à l\'installation, questions sur ton serveur, idées d\'amélioration.\n\n**Ne partage jamais tes clés, ton token ou tes mots de passe ici, même avec le Staff.**')),
]);
// Grades aux couleurs des applis, et les avis des applis dans leur salon (celui du 22 décembre était arrivé chez les bots)
const relire = (n, x) => JSON.parse(readFileSync(new URL(n + '.json', import.meta.url))).filter(l => l[1].startsWith('/channels/' + x));
ecrire('6-grades', [...couleurs, ...relire('3-salons', id('avis-appli')), ...relire('3-salons', id('avis-clients')), ...relire('5-messages', id('avis-clients')),
  ['POST', `/channels/${id('avis-appli')}/messages`, { allowed_mentions: { parse: [] }, embeds: [{ color: 0x2ee6a8, title: '⭐⭐⭐⭐⭐  5/5', description: "machallah quelle banger dommage que sa ne soit pas connue ;')\n\n— <@1179161342972805160>", footer: { text: 'VX Optic 0.11.0' }, timestamp: new Date(1797936951803).toISOString() }] }]]);

// Patch-notes : VX Optic 1.0 (jamais annoncé) et 1.1, Visxeur Audio 1.0.2, les grades. Seul Client est notifié
ecrire('7-patch-notes', [['POST', `/channels/${id('patch-notes')}/messages`, { flags: 32768, allowed_mentions: { roles: [R.client] }, components: [t(`<@&${R.client}>`), { type: 17, accent_color: 0x8ea6ff, components: [image('patch-notes'),
  vignette('## VX Optic 1.1\n**Plus vivant**\n- Ajout d\'animations légères : les pages glissent, les profils, les boutons et l\'aperçu changent en douceur\n- Ajout de petits sons quand tu actives, désactives ou te balades dans les menus\n- Bouton :vxsons: en haut pour couper les sons. Rien ne joue pendant ta partie', 'logo-optic'),
  image('patch-optic'),
  t('**En jeu**\n- Ajout de **Vision auto** : le filtre s\'ouvre dans le noir et se retire en plein jour\n- Ajout du **test de vision** : une minute, et la force se règle pour tes yeux\n- Ajout de la **roue rapide** : garde ta touche, pousse la souris, relâche. Tout change sans quitter la partie\n- Ajout de l\'onglet **Macros** : une touche en envoie d\'autres, le nombre de fois que tu veux\n- Ajout des boutons de souris dans les raccourcis, et d\'une touche pour comparer avec et sans filtre'),
  t('**Clips**\n- Ajout de la **vidéo TikTok** : un clip devient une vidéo verticale, sans le filtre en haut, avec en bas\n- Copie d\'un clip avec le filtre dans l\'image\n- L\'enregistrement reprend tout seul quand tu relances l\'appli'),
  ligne,
  vignette('## Visxeur Audio 1.0.2\n- Nouvelle fenêtre de compte\n- Boutons plus doux, comme dans VX Optic', 'logo-audio'),
  ligne,
  t(`## Les grades\n- Nouveau grade **Staff**, et CEO devient **Creator**\n- Une couleur chacun, la même dans les applis, sur le site et ici : <@&${R.creator}> <@&${R.staff}> <@&${R.premium}> <@&${R.booster}>\n\n**Corrigé**\n- Les avis envoyés depuis l\'appli arrivent maintenant dans ${s('avis-appli')}`),
  ligne,
  t(`**Déjà installé ?** Clique sur **↻** en haut de l\'appli.\n**Nouveau ?** C\'est par ici : ${s('téléchargement')}\n-# Macros et réticule : certains anti-triche ne les aiment pas, à tes risques.`)] }] }, undefined, ['patch-notes.jpg', 'patch-optic.jpg', 'logo-optic.png', 'logo-audio.png']]]);

// Le grade Streamer dans la liste des rangs, sous la page de téléchargement
ecrire('8-streamer', relire('4-messages', id('téléchargement')));
