/* Français: the Community page (community/index.html, with the texts community/community.js reads
   from it). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad automation community | Tapir': 'Communauté de l\'automatisation d\'Archicad | Tapir',
    'Ask on Discord, report a bug, test a fix in your Archicad: how Tapir\'s community and its bots turn a report into a release, and how the project grew.':
        'Posez vos questions sur Discord, signalez un bug, testez un correctif dans votre Archicad : comment la communauté de Tapir et ses bots transforment un signalement en nouvelle version, et comment le projet a grandi.',
    '<a href="../">Tapir</a> / Community': '<a href="../">Tapir</a> / Communauté',
    'Ask. Report. <em>Test.</em>': 'Demander. Signaler. <em>Tester.</em>',
    'Architects, developers and the maintainers in one place. Bugs and ideas become fixes that someone with your Archicad version tests before they ship.':
        'Architectes, développeurs et mainteneurs au même endroit. Les bugs et les idées deviennent des correctifs que quelqu\'un ayant votre version d\'Archicad teste avant leur publication.',

    // Where to find us
    'Where to find us': 'Où nous trouver',
    'Ask anything': 'Posez toutes vos questions',
    'Architects, developers and the maintainers, in one server. Show what you made and talk with the people who build Tapir.':
        'Architectes, développeurs et mainteneurs, sur un seul serveur. Montrez ce que vous avez réalisé et discutez avec les personnes qui développent Tapir.',
    'Join Discord': 'Rejoindre Discord',
    'Learn the API': 'Apprendre l\'API',
    'A video series from the first command to full workflows.': 'Une série de vidéos, de la première commande aux workflows complets.',
    'Watch the tutorials': 'Voir les tutoriels',
    'AI assistants': 'Assistants IA',
    'Talk to your model': 'Parlez à votre maquette',
    'MCP servers let Claude and other assistants read and change a project through Tapir.':
        'Les serveurs MCP permettent à Claude et à d\'autres assistants de lire et de modifier un projet via Tapir.',

    // How the bots work
    'From report to release': 'Du signalement à la version',
    'How the bots <em>work.</em>': 'Comment travaillent <em>les bots.</em>',
    'Most fixes are written by bots and checked by people. The maintainers set the rules and can stop any change; you decide whether a fix works in your Archicad.':
        'La plupart des correctifs sont écrits par des bots et vérifiés par des personnes. Les mainteneurs fixent les règles et peuvent arrêter toute modification ; c\'est vous qui décidez si un correctif fonctionne dans votre Archicad.',
    '<b aria-hidden="true">1</b><strong>Post it</strong><span>Describe the bug or idea on Discord or GitHub. A GitHub account is not needed on Discord.</span>':
        '<b aria-hidden="true">1</b><strong>Publiez-le</strong><span>Décrivez le bug ou l\'idée sur Discord ou GitHub. Sur Discord, aucun compte GitHub n\'est nécessaire.</span>',
    '<b aria-hidden="true">2</b><strong>An issue</strong><span>Every half hour, Discord posts that read like a bug report or a feature request become GitHub issues, and the bot replies with the link.</span>':
        '<b aria-hidden="true">2</b><strong>Une issue</strong><span>Toutes les demi-heures, les messages Discord qui ressemblent à un signalement de bug ou à une demande de fonctionnalité deviennent des issues GitHub, et le bot répond avec le lien.</span>',
    '<b aria-hidden="true">3</b><strong>A draft fix</strong><span>The issue bot answers, asks for what it is missing, or writes the fix and opens a pull request. It is built for every Archicad version and reviewed.</span>':
        '<b aria-hidden="true">3</b><strong>Un projet de correctif</strong><span>Le bot des issues répond, demande ce qui lui manque, ou écrit le correctif et ouvre une pull request. Celle-ci est compilée pour chaque version d\'Archicad et relue.</span>',
    '<b aria-hidden="true">5</b><strong>Released</strong><span>Green and reviewed, it is merged three days later unless a maintainer stops it, and ships in Monday\'s <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases">release</a>.</span>':
        '<b aria-hidden="true">5</b><strong>Publié</strong><span>Au vert et relue, elle est fusionnée trois jours plus tard, sauf si un mainteneur l\'arrête, et sort dans la <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases">version</a> du lundi.</span>',

    // Report and test
    'Report and test': 'Signaler et tester',
    'Report': 'Signaler',
    'How to report a bug': 'Comment signaler un bug',
    'Post it on Discord or open an issue on GitHub; both reach the same place. A report that can be fixed in one go says:':
        'Publiez-le sur Discord ou ouvrez une issue sur GitHub ; les deux arrivent au même endroit. Un signalement qui peut être corrigé d\'un coup indique :',
    'your Archicad version and build, and its language (for example 29.0.0 (3100) INT);':
        'votre version et votre build d\'Archicad, ainsi que sa langue (par exemple 29.0.0 (3100) INT) ;',
    'your Tapir version (the <em>About Tapir</em> dialog shows it);':
        'votre version de Tapir (la boîte de dialogue <em>About Tapir</em> l\'affiche) ;',
    'what you did: the script or Grasshopper definition, or the command and the JSON you sent;':
        'ce que vous avez fait : le script ou la définition Grasshopper, ou la commande et le JSON envoyés ;',
    'what you expected and what happened instead, with the error message;':
        'ce que vous attendiez et ce qui s\'est passé à la place, avec le message d\'erreur ;',
    'whether the project is a Teamwork project, and which libraries are loaded, when it matters.':
        'si le projet est un projet Teamwork, et quelles bibliothèques sont chargées, quand cela compte.',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Public</strong> Issues and Discord channels are public. Leave out client names, project names and file paths you don\'t want to share.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> Public</strong> Les issues et les salons Discord sont publics. N\'y mettez pas les noms de clients, les noms de projets ni les chemins de fichiers que vous ne voulez pas partager.',
    'Open an issue on GitHub': 'Ouvrir une issue sur GitHub',
    'Post on Discord': 'Publier sur Discord',
    'Test': 'Tester',
    'How to test a fix': 'Comment tester un correctif',
    'A fix is only known to work once someone has run it in Archicad. The bots can build Tapir but cannot run Archicad, so your test is what matters most.':
        'On ne sait qu\'un correctif fonctionne qu\'une fois que quelqu\'un l\'a lancé dans Archicad. Les bots peuvent compiler Tapir mais pas lancer Archicad : votre test est donc ce qui compte le plus.',
    'Open the pull request linked from your issue. A comment on it lists the downloads, one per Archicad version and platform. Downloading needs a GitHub login.':
        'Ouvrez la pull request liée à votre issue. Un commentaire y liste les téléchargements, un par version d\'Archicad et par plateforme. Le téléchargement nécessite une connexion à GitHub.',
    'Unzip the download for your Archicad version. On macOS it holds another zip with the <code>.bundle</code>.':
        'Décompressez le téléchargement pour votre version d\'Archicad. Sur macOS, il contient un autre zip avec le <code>.bundle</code>.',
    'In Archicad, open <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, remove or disable the installed Tapir, then <em>Add</em> the <code>.apx</code> (Windows) or <code>.bundle</code> (macOS) and click OK.':
        'Dans Archicad, ouvrez <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, retirez ou désactivez le Tapir installé, puis ajoutez avec <em>Add</em> le <code>.apx</code> (Windows) ou le <code>.bundle</code> (macOS) et cliquez sur OK.',
    'Do what went wrong before, in a copy of your project.':
        'Refaites ce qui ne fonctionnait pas, dans une copie de votre projet.',
    'Say on the pull request whether it works and fixes your case. Afterwards, put your installed Tapir back the same way.':
        'Dites sur la pull request si cela fonctionne et corrige votre cas. Ensuite, remettez votre Tapir installé de la même façon.',

    // Momentum (community.js fills in the numbers)
    '{sign}{diff} in {days} days': '{sign}{diff} en {days} jours',
    'Momentum': 'Dynamique',
    'Commits': 'Commits',
    'Discord messages': 'Messages Discord',
    'Discord members <span class="change"></span>': 'Membres Discord <span class="change"></span>',
    'People taking part, last 12 months': 'Personnes participantes, 12 derniers mois',
    'Top contributors': 'Principaux contributeurs',
    'Counted: commits (co-authors included), issues they reported that a merged fix closed, and pull requests they tested in Archicad (passed or failed). Tap a name to see what their work brought to Tapir. Much of Tapir is written with AI assistants, and each profile says how much of a person\'s work one wrote.':
        'Sont comptés : les commits (co-auteurs compris), les issues signalées qu\'un correctif fusionné a fermées, et les pull requests testées dans Archicad (réussies ou non). Touchez un nom pour voir ce que son travail a apporté à Tapir. Une grande partie de Tapir est écrite avec des assistants IA, et chaque profil dit quelle part du travail d\'une personne un assistant a écrite.',
    '{count} commit': '{count} commit',
    '{count} commits': '{count} commits',
    '{count} report': '{count} signalement',
    '{count} reports': '{count} signalements',
    '{count} test': '{count} test',
    '{count} tests': '{count} tests',
    'Contributing since {month}': 'Contribue depuis {month}',
    'Maintainer': 'Mainteneur',
    'Contributor': 'Contributeur',
    'Member': 'Membre',
    'Maintainer: reviews and merges changes': 'Mainteneur : relit et fusionne les modifications',
    'Contributor: work merged into Tapir': 'Contributeur : travail fusionné dans Tapir',
    'Member: reports problems and tests changes': 'Membre : signale des problèmes et teste les modifications',
    'Maintainer since {month}.': 'Mainteneur depuis {month}.',
    'GitHub profile': 'Profil GitHub',
    'Their pull requests': 'Ses pull requests',
    'Support on GitHub Sponsors': 'Soutenir sur GitHub Sponsors',
    'Support the people behind Tapir': 'Soutenez les personnes derrière Tapir',
    'Tapir is free and open source. These contributors and script authors take support on GitHub Sponsors: it goes to them directly, not to the project.':
        'Tapir est gratuit et open source. Ces contributeurs et auteurs de scripts acceptent un soutien sur GitHub Sponsors : il leur revient directement, et non au projet.',
    'shipped in {count} release': 'livré dans {count} version',
    'shipped in {count} releases': 'livré dans {count} versions',
    'Added {count} Archicad automation command, covering {areas}.': 'A ajouté {count} commande d\'automatisation d\'Archicad, pour {areas}.',
    'Added {count} Archicad automation commands, covering {areas}.': 'A ajouté {count} commandes d\'automatisation d\'Archicad, pour {areas}.',
    'Added {count} Archicad automation command.': 'A ajouté {count} commande d\'automatisation d\'Archicad.',
    'Added {count} Archicad automation commands.': 'A ajouté {count} commandes d\'automatisation d\'Archicad.',
    'Asked for {count} Archicad automation command, covering {areas}, which Tapir\'s issue bot then built.': 'A demandé {count} commande d\'automatisation d\'Archicad, pour {areas}, que le bot des issues de Tapir a ensuite créée.',
    'Asked for {count} Archicad automation commands, covering {areas}, which Tapir\'s issue bot then built.': 'A demandé {count} commandes d\'automatisation d\'Archicad, pour {areas}, que le bot des issues de Tapir a ensuite créées.',
    'Asked for {count} Archicad automation command, which Tapir\'s issue bot then built.': 'A demandé {count} commande d\'automatisation d\'Archicad, que le bot des issues de Tapir a ensuite créée.',
    'Asked for {count} Archicad automation commands, which Tapir\'s issue bot then built.': 'A demandé {count} commandes d\'automatisation d\'Archicad, que le bot des issues de Tapir a ensuite créées.',
    'Added {count} Grasshopper component, so designers can drive Archicad from Rhino without code.': 'A ajouté {count} composant Grasshopper, pour piloter Archicad depuis Rhino sans code.',
    'Added {count} Grasshopper components, so designers can drive Archicad from Rhino without code.': 'A ajouté {count} composants Grasshopper, pour piloter Archicad depuis Rhino sans code.',
    'Asked for {count} Grasshopper component, which the issue bot then built.': 'A demandé {count} composant Grasshopper, que le bot des issues a ensuite créé.',
    'Asked for {count} Grasshopper components, which the issue bot then built.': 'A demandé {count} composants Grasshopper, que le bot des issues a ensuite créés.',
    'Shared the automation script {names} with every Tapir user.': 'A partagé le script d\'automatisation {names} avec tous les utilisateurs de Tapir.',
    'Shared {count} automation scripts with every Tapir user: {names}.': 'A partagé {count} scripts d\'automatisation avec tous les utilisateurs de Tapir : {names}.',
    '{count} more': '{count} autres',
    'Tested {count} change in their own Archicad before it was released.': 'A testé {count} modification dans son propre Archicad avant sa sortie.',
    'Tested {count} changes in their own Archicad before they were released.': 'A testé {count} modifications dans son propre Archicad avant leur sortie.',
    'Raised {count} issue that a merged change then resolved.': 'A ouvert {count} issue, résolue ensuite par une modification fusionnée.',
    'Raised {count} issues that merged changes then resolved.': 'A ouvert {count} issues, résolues ensuite par des modifications fusionnées.',
    'Opened {count} pull request that was merged into Tapir.': 'A ouvert {count} pull request, fusionnée dans Tapir.',
    'Opened {count} pull requests that were merged into Tapir.': 'A ouvert {count} pull requests, fusionnées dans Tapir.',
    'Largest pull requests': 'Plus grandes pull requests',
    '{percent}% of their commits were written with an AI assistant such as Claude Code.': '{percent} % de ses commits ont été écrits avec un assistant IA comme Claude Code.',
    'Release highlight: {text}': 'Temps fort de la version : {text}',
    'Worked on': 'A travaillé sur',
    'Archicad and the add-on': 'Archicad et l\'add-on',
    'projects': 'les projets',
    'custom data': 'les données personnalisées',
    'elements': 'les éléments',
    'groups': 'les groupes',
    'favorites': 'les favoris',
    'properties': 'les propriétés',
    'classifications': 'les classifications',
    'attributes': 'les attributs',
    'library parts': 'les éléments de bibliothèque',
    'views, layouts and the Navigator': 'les vues, les mises en page et le Navigateur',
    'graphic overrides': 'les remplacements graphiques',
    'issues and BCF': 'les issues et BCF',
    'revisions': 'les révisions',
    'design options': 'les options de conception',
    'keynotes': 'les notes clés',
    'project data': 'les données du projet',
    'structural analysis': 'l\'analyse structurelle',
    'solid element operations': 'les opérations sur éléments solides',
    'script dialogs': 'les boîtes de dialogue des scripts',
    'developer tools': 'les outils de développement',
    'Archicad Add-On': 'Add-on Archicad',
    'Grasshopper plugin': 'Plugin Grasshopper',
    'Scripts': 'Scripts',
    'Installer': 'Installateur',
    'Tests in Archicad': 'Tests dans Archicad',
    'Build and bots': 'Compilation et bots',
    'Website': 'Site web',

    // Growth
    'Commits, issues and pull requests, and Discord messages per month, stacked, with the number of Discord members as a line, {first} to {last}. The table below lists every number.':
        'Commits, issues et pull requests, et messages Discord par mois, empilés, avec le nombre de membres Discord en ligne, de {first} à {last}. Le tableau ci-dessous donne tous les chiffres.',
    'Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec': 'janv. févr. mars avr. mai juin juil. août sept. oct. nov. déc.',
    '{month} {year}': '{month} {year}',
    'Growth': 'Croissance',
    'Total': 'Total',
    'Growth chart. Left and Right arrow keys read the numbers month by month, Home and End jump to the first and last month, Esc hides them.':
        'Graphique de croissance. Les flèches gauche et droite lisent les chiffres mois par mois, Début et Fin vont au premier et au dernier mois, Échap les masque.',
    'Growth since <em>2022.</em>': 'La croissance depuis <em>2022.</em>',
    'Everything that happens around Tapir each month, from the first commit at Enzyme to today. Only numbers are collected, never the text of a message.':
        'Tout ce qui se passe autour de Tapir chaque mois, du premier commit chez Enzyme à aujourd\'hui. Seuls des chiffres sont collectés, jamais le texte d\'un message.',
    '<i class="swatch layer-commits"></i>Commits': '<i class="swatch layer-commits"></i>Commits',
    '<i class="swatch layer-github"></i>Issues and pull requests': '<i class="swatch layer-github"></i>Issues et pull requests',
    '<i class="swatch layer-discordMessages"></i>Discord messages': '<i class="swatch layer-discordMessages"></i>Messages Discord',
    '<i class="swatch swatch-line"></i>Discord members, right scale': '<i class="swatch swatch-line"></i>Membres Discord, échelle de droite',
    'Per month, stacked, on a square-root scale so the early years stay visible. Commits by people, without merges and bots; Discord messages include threads and forum posts. Discord members are the people in the server at the end of each month, counted by when they joined; people who later left are not included.':
        'Par mois, empilés, sur une échelle en racine carrée pour que les premières années restent visibles. Les commits faits par des personnes, sans les merges ni les bots ; les messages Discord comprennent les fils et les publications de forum. Les membres Discord sont les personnes présentes sur le serveur à la fin de chaque mois, comptées selon leur date d\'arrivée ; celles qui sont parties depuis ne sont pas comptées.',
    'Show the numbers as a table': 'Afficher les chiffres sous forme de tableau',
    'Month': 'Mois',
    'Issues opened': 'Issues ouvertes',
    'Pull requests merged': 'Pull requests fusionnées',
    'Discord members': 'Membres Discord',

    // Help build it
    'Help build it': 'Participez',
    'Made a script your office uses? Share it, and any office can install it from the palette.':
        'Vous avez écrit un script que votre agence utilise ? Partagez-le, et toute agence pourra l\'installer depuis la palette.',
    'How to share': 'Comment partager',
    'Ask for a feature': 'Demander une fonctionnalité',
    'How features are requested, and what is being asked for now.': 'Comment les fonctionnalités sont demandées, et ce qui est demandé en ce moment.',
    'See the roadmap': 'Voir la feuille de route',
    'Code': 'Code',
    'Write a command': 'Écrire une commande',
    'Get involved': 'Engagez-vous',
    'We\'re building a motivated, diverse community around Archicad automation.':
        'Nous construisons une communauté motivée et diverse autour de l\'automatisation d\'Archicad.',
    'Say hello on Discord, and tell us what you automate in Archicad.':
        'Venez dire bonjour sur Discord, et racontez-nous ce que vous automatisez dans Archicad.',
    'Join the Discord': 'Rejoindre le Discord',

    // On the map (user-map.js)
    "On the map": "Sur la carte",
    "Where Tapir is <em>used.</em>": "Où Tapir est <em>utilisé.</em>",
    "The towns people named on Discord, counted per town: never a name or a message. Type <code>/where</code> and your town in any Discord channel to put it on the map.": "Les villes que les gens ont indiquées sur Discord, comptées par ville : jamais un nom ni un message. Tapez <code>/where</code> et votre ville dans n'importe quel salon Discord pour la mettre sur la carte.",
    "People on the map": "Personnes sur la carte",
    "Countries": "Pays",
    "Towns": "Villes",
    "Continents": "Continents",
    "A dot per town, larger where more people are. Land: Natural Earth.": "Un point par ville, plus grand là où il y a plus de monde. Terres : Natural Earth.",
    "Add your town on Discord": "Ajoutez votre ville sur Discord",
    "Show the countries": "Afficher les pays",
    "Hide the countries": "Masquer les pays",
    "{place}, {country}: {count} person": "{place}, {country} : {count} personne",
    "{place}, {country}: {count} people": "{place}, {country} : {count} personnes",
    "{count} person": "{count} personne",
    "{count} people": "{count} personnes",
    "World map of where people use Tapir: {people} people in {countries} countries. The list below names every country.": "Carte du monde des utilisateurs de Tapir : {people} personnes dans {countries} pays. La liste ci-dessous nomme chaque pays.",

    // The community test runner, easier to find
    '<b aria-hidden="true">4</b><strong>You test</strong><span>A comment on the pull request links the built add-on and asks the person who reported it to try it. Testers\' <a href="../test/">community test runners</a> try it in Archicad too, and post the result.</span>':
        '<b aria-hidden="true">4</b><strong>Vous testez</strong><span>Un commentaire sur la pull request donne le lien vers l\'add-on compilé et demande à la personne qui a signalé le problème de l\'essayer. Les <a href="../test/">community test runners</a> des testeurs l\'essaient aussi dans Archicad et publient le résultat.</span>',
    'Testing often? The <a href="../test/">community test runner</a> tests open pull requests on your own Archicad while it is closed, leaves your Tapir in place and posts the result. It runs on Windows and macOS and needs Python and a GitHub account.':
        'Vous testez souvent ? Le <a href="../test/">community test runner</a> teste les pull requests ouvertes sur votre propre Archicad pendant qu\'il est fermé, laisse votre Tapir en place et publie le résultat. Il fonctionne sous Windows et macOS et nécessite Python et un compte GitHub.',
    'Test on your computer': 'Tester sur votre ordinateur',
    'Lend your Archicad while you are away from it: the test runner tries new fixes in it and posts what it finds.':
        'Prêtez votre Archicad quand vous ne l\'utilisez pas : le test runner y essaie les nouvelles corrections et publie ce qu\'il trouve.',
    'Set up the runner': 'Installer le runner',
    // Drawings
    'The About Tapir dialog':
        'La boîte de dialogue About Tapir',
    '<strong>Tapir &gt; About Tapir...</strong> shows the version to put in the report.':
        '<strong>Tapir &gt; About Tapir...</strong> affiche la version à indiquer dans le signalement.',
    'The comment with the downloads':
        'Le commentaire avec les téléchargements',
    '<strong>The comment with the downloads.</strong> Pick the one for your Archicad version and system, here Archicad 29 on Windows.':
        '<strong>Le commentaire avec les téléchargements.</strong> Choisissez celui de votre version d\'Archicad et de votre système, ici Archicad 29 sous Windows.',
    // links between the pages (website link map)
    'The project': 'Le projet',
    'Coming next': 'Bientôt',
    'What ships on Monday, what people are asking for, and how to ask for a feature.':
        'Ce qui sort lundi, ce que les gens demandent et comment demander une fonctionnalité.',
    'Every download': 'Tous les téléchargements',
    'The installers, and how often each release, file and Archicad version is downloaded.':
        'Les installateurs, et combien de fois chaque version, chaque fichier et chaque version d\'Archicad sont téléchargés.',
    'See the downloads': 'Voir les téléchargements',
    'Where Tapir came from': 'D\'où vient Tapir',
    'Why it exists, how it started, the people behind it and how to support it.':
        'Pourquoi il existe, comment il a commencé, les personnes derrière lui et comment le soutenir.',
    'Read the story': 'Lire l\'histoire',
    // Links to How Tapir works (dev/), the page for developers
    'The add-on is C++ on the Archicad API. How Tapir works shows where its code lives, how to build it and how to add a command.':
        'L\'add-on est du C++ sur l\'API d\'Archicad. Comment fonctionne Tapir montre où se trouve son code, comment le compiler et comment ajouter une commande.',
    'For developers':
        'Pour les développeurs',
});
