/* Français: the home page (index.html and the texts home.js shows). See ../README.md.
   The labels of the floor plan sit in boxes of a fixed width: keep them as short as the English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Tapir – free Archicad add-on: Python scripts, AI and Grasshopper': 'Tapir – add-on gratuit pour Archicad : scripts Python, IA et Grasshopper',
    'Tapir is a free, open-source Archicad add-on: hundreds of extra JSON commands, a palette that runs scripts in one click, and a Grasshopper plugin.':
        'Tapir est un add-on Archicad gratuit et open source : des centaines de commandes JSON supplémentaires, une palette qui lance des scripts en un clic et un plugin Grasshopper.',

    // The hero
    'Automation for Archicad': 'L\'automatisation pour Archicad',
    'Archicad, on <em>autopilot.</em>': 'Archicad, en <em>pilote automatique.</em>',
    'Number every door along a line. Colour the model by any property. Check a project before it goes out. Tapir adds hundreds of commands to Archicad and a palette that runs scripts in one click, and lets AI assistants such as Claude work in your model.':
        'Numérotez toutes les portes le long d\'une ligne. Colorez le modèle selon n\'importe quelle propriété. Vérifiez un projet avant qu\'il ne parte. Tapir ajoute des centaines de commandes à Archicad et une palette qui lance des scripts en un clic. Et il permet à des assistants IA comme Claude de travailler dans votre modèle.',
    'Download the Tapir Installer': 'Télécharger le Tapir Installer',
    'Download <span class="os">Windows</span>': 'Télécharger <span class="os">Windows</span>',
    'Download <span class="os">macOS</span>': 'Télécharger <span class="os">macOS</span>',
    '100% free': '100 % gratuit',
    'Open source (MIT)': 'Open source (MIT)',
    'Watch the tutorials': 'Voir les tutoriels',
    'Then run the installer, start Archicad and follow <a href="start/">Get started</a> to your first script, in about ten minutes.':
        'Lancez ensuite l’installateur, démarrez Archicad et suivez <a href="start/">Démarrer</a> jusqu’à votre premier script, en dix minutes environ.',
    'All downloads': 'Tous les téléchargements',

    // The floor-plan demo (the script names stay English, as in the palette)
    'running…': 'en cours…',
    'Ground Floor · 1:100': 'Rez-de-chaussée · 1:100',
    'Try a built-in script': 'Essayer un script intégré',
    'Script': 'Script',
    'Run': 'Exécuter',
    '6 doors numbered D01–D06': '6 portes numérotées D01–D06',
    '6 zones coloured by area': '6 zones colorées par surface',
    '3 problems found': '3 problèmes trouvés',
    '<b>Automatic Numbering Based on Polyline</b> · 6 doors numbered D01–D06':
        '<b>Automatic Numbering Based on Polyline</b> · 6 portes numérotées D01–D06',
    'A floor plan of six rooms on which a script numbers the doors, colours the rooms by area or marks problems':
        'Un plan de six pièces sur lequel un script numérote les portes, colore les pièces par surface ou signale les problèmes',
    'Studio · 24 m²': 'Atelier · 24 m²',
    'Office · 18 m²': 'Bureau · 18 m²',
    'Meeting · 32 m²': 'Réunion · 32 m²',
    'WC · 9 m²': 'WC · 9 m²',
    'Store · 14 m²': 'Stock · 14 m²',
    'Kitchen · 28 m²': 'Cuisine · 28 m²',
    'Corridor': 'Couloir',
    'Studio': 'Atelier',
    'Office': 'Bureau',
    'Meeting': 'Réunion',
    'WC': 'WC',
    'Store': 'Stock',
    'Kitchen': 'Cuisine',
    'Zone number used twice': 'N° de zone en double',
    'Door without an ID': 'Porte sans ID',
    'Unclassified object': 'Objet non classé',
    'Zone area': 'Surface de zone',
    'under 15 m²': 'moins de 15 m²',
    '15 to 25 m²': '15 à 25 m²',
    'over 25 m²': 'plus de 25 m²',

    // The figures
    'Tapir in figures': 'Tapir en chiffres',
    'JSON commands': 'Commandes JSON',
    'Archicad versions, <span data-live-value="archicad-range"></span>': 'Versions d\'Archicad, <span data-live-value="archicad-range"></span>',
    'Of the Archicad API': 'De l\'API Archicad',
    'Of element settings a command can set': 'Des réglages d\'éléments qu\'une commande peut modifier',
    'Scripts to install': 'Scripts à installer',
    'Weekly': 'Hebdo',
    'Yearly|Monthly|Biweekly': 'Annuel|Mensuel|Bimensuel',
    'A new release every Monday': 'Une nouvelle version chaque lundi',

    // How it works (the same drawing as on the Docs page)
    'How it works': 'Comment ça marche',
    'How it <em>works.</em>': 'Comment ça <em>marche.</em>',
    'Tapir is an add-on that runs inside Archicad. Grasshopper, Python scripts and AI assistants send it commands, and it carries them out in the open project.':
        'Tapir est un add-on qui tourne dans Archicad. Grasshopper, les scripts Python et les assistants IA lui envoient des commandes, et il les exécute dans le projet ouvert.',
    'Grasshopper, Python scripts and AI tools send JSON over HTTP to the Tapir Add-On, which calls Archicad\'s C++ API on the BIM model.':
        'Grasshopper, les scripts Python et les outils d\'IA envoient du JSON par HTTP à l\'add-on Tapir, qui appelle l\'API C++ d\'Archicad sur la maquette BIM.',
    '<strong>Grasshopper</strong><span>The tapir components</span>': '<strong>Grasshopper</strong><span>Les composants tapir</span>',
    '<strong>Python scripts</strong><span>The palette, or your own</span>': '<strong>Scripts Python</strong><span>Ceux de la palette, ou les vôtres</span>',
    '<strong>AI and MCP</strong><span>Assistants and MCP servers</span>': '<strong>IA et MCP</strong><span>Assistants et serveurs MCP</span>',
    '↓ JSON over HTTP ↓': '↓ JSON par HTTP ↓',
    '<strong>Tapir Add-On</strong><span>A stateless JSON layer: one command per request</span>':
        '<strong>Add-on Tapir</strong><span>Une couche JSON sans état : une commande par requête</span>',
    '<strong>Archicad</strong><span>The BIM model and its C++ API</span>': '<strong>Archicad</strong><span>La maquette BIM et son API C++</span>',

    // Four ways in
    'Four ways in': 'Quatre façons de commencer',
    'Start where you <em>already work.</em>': 'Commencez là où vous <em>travaillez déjà.</em>',
    'Three of the four need no programming. All of them use the same commands.':
        'Trois des quatre ne demandent aucune programmation. Toutes utilisent les mêmes commandes.',
    'For architects': 'Pour les architectes',
    'Scripts in the palette': 'Des scripts dans la palette',
    'Open the Tapir palette, pick a script and press Run Script. The built-in scripts are there from the start, and more are shared by the community.':
        'Ouvrez la palette Tapir, choisissez un script et cliquez sur Run Script. Les scripts intégrés sont là dès le départ, et la communauté en partage d\'autres.',
    'Browse scripts': 'Parcourir les scripts',
    'For everyone': 'Pour tous',
    'An AI assistant': 'Un assistant IA',
    'Connect Claude, Codex, Antigravity or a local model through the Tapir MCP server, then ask in plain words: list the walls, fill in properties, check the model.':
        'Connectez Claude, Codex, Antigravity ou un modèle local via le serveur MCP de Tapir, puis demandez en mots simples : lister les murs, remplir des propriétés, vérifier le modèle.',
    'Connect an AI assistant': 'Connecter un assistant IA',
    'For computational designers': 'Pour les designers computationnels',
    'The <span class="mono">tapir</span> package in Rhino\'s Package Manager. Walls, doors, windows and more as components that read and change the model, with the names of Archicad\'s settings dialogs.':
        'Le paquet <span class="mono">tapir</span> dans le Package Manager de Rhino. Murs, portes, fenêtres et plus encore sous forme de composants qui lisent et modifient le modèle, avec les noms des dialogues de paramètres d\'Archicad.',
    'Grasshopper guide': 'Guide Grasshopper',
    'For developers': 'Pour les développeurs',
    'Python and the JSON API': 'Python et l\'API JSON',
    'Every command answers on port 19723, each with a schema and an example. Python\'s standard library is enough.':
        'Chaque commande répond sur le port 19723, chacune avec un schéma et un exemple. La bibliothèque standard de Python suffit.',
    'Command reference': 'Référence des commandes',

    // What it does
    'What it does': 'Ce qu\'il fait',
    'Six jobs it <em>already does.</em>': 'Six tâches qu\'il <em>fait déjà.</em>',
    'Five built-in scripts of the Tapir palette and one workflow script, each a short Python file you can read and change.':
        'Cinq scripts intégrés à la palette Tapir et un script de workflow, chacun un court fichier Python que vous pouvez lire et modifier.',
    'Built-in script': 'Script intégré',
    'Workflow': 'Workflow',
    'Changes the model': 'Modifie le modèle',
    'In the palette:': 'Dans la palette :',
    'How to run it': 'Comment le lancer',
    'Its code': 'Son code',
    'Read only': 'Lecture seule',
    'Writes files': 'Écrit des fichiers',
    'Number elements along a line': 'Numéroter des éléments le long d\'une ligne',
    'Select a polyline and the doors, zones or objects to number. Each one gets its Element ID in the order the polyline passes it.':
        'Sélectionnez une polyligne et les portes, zones ou objets à numéroter. Chacun reçoit son Element ID dans l\'ordre où la polyligne le croise.',
    'Colour the model by a property': 'Colorer le modèle selon une propriété',
    'Pick a property; every element gets a colour for its value, with a legend of the values and how many elements have each. Number values can be grouped into ranges.':
        'Choisissez une propriété : chaque élément reçoit une couleur selon sa valeur, avec une légende des valeurs et du nombre d\'éléments pour chacune. Les valeurs numériques peuvent être regroupées en plages.',
    'Check a project before it goes out': 'Vérifier un projet avant qu\'il ne parte',
    'Lists elements without an ID, zones with the same number, unclassified and duplicate elements, empty stories and unused layers. Export the list to Excel or turn it into Issues.':
        'Liste les éléments sans ID, les zones de même numéro, les éléments non classés et en double, les étages vides et les calques inutilisés. Exportez la liste vers Excel ou transformez-la en Issues.',
    'Publish on a schedule': 'Publier selon un planning',
    'Publishes the chosen Publisher Sets now or on a schedule, every few hours or daily at a set time. It can receive the Teamwork changes and update the drawings first, and logs every run.':
        'Publie les Publisher Sets choisis tout de suite ou selon un planning, toutes les quelques heures ou chaque jour à heure fixe. Il peut d\'abord recevoir les modifications Teamwork et mettre à jour les dessins, et consigne chaque exécution.',
    'Tidy up the View Map': 'Ranger la View Map',
    'Finds the views that are neither placed on a layout nor published, and moves the ones you choose into a separate folder that keeps their folder structure.':
        'Trouve les vues qui ne sont ni placées sur une mise en page ni publiées, et déplace celles que vous choisissez dans un dossier à part qui garde leur arborescence.',
    'Export the model to OBJ': 'Exporter le modèle en OBJ',
    'Writes the 3D model, or only the selected elements, to a Wavefront OBJ file, one object per element, for Blender and other tools.':
        'Écrit le modèle 3D, ou seulement les éléments sélectionnés, dans un fichier Wavefront OBJ, un objet par élément, pour Blender et d\'autres outils.',

    // What you can do today
    'What you can do today': 'Ce que vous pouvez faire aujourd\'hui',
    'What you can do <em>today.</em>': 'Ce que vous pouvez faire <em>aujourd\'hui.</em>',
    'Twelve kinds of work offices automate with Tapir, from a palette script to a Grasshopper definition. Each leads to its tutorial, script or guide.':
        'Douze types de travaux que les agences automatisent avec Tapir, du script de palette à la définition Grasshopper. Chacun mène à son tutoriel, son script ou son guide.',
    'Property management': 'Gestion des propriétés',
    'Read and update the properties of hundreds of elements in seconds.': 'Lisez et mettez à jour les propriétés de centaines d\'éléments en quelques secondes.',
    'Geometry generation': 'Génération de géométrie',
    'Create walls, slabs and beams from Python, with the settings you choose.': 'Créez murs, dalles et poutres depuis Python, avec les paramètres de votre choix.',
    'Quantity take-offs': 'Métrés',
    'Material and element quantities for reports, straight from the model.': 'Quantités de matériaux et d\'éléments pour les rapports, directement depuis le modèle.',
    'AI assistants (MCP)': 'Assistants IA (MCP)',
    'Let an AI assistant read and change your model through a Tapir MCP server.': 'Laissez un assistant IA lire et modifier votre modèle via un serveur MCP Tapir.',
    'BCF issue tracking': 'Suivi des issues BCF',
    'Create and track issues and exchange them as BCF files from Python.': 'Créez et suivez des issues et échangez-les en fichiers BCF depuis Python.',
    'Classification mapping': 'Correspondance des classifications',
    'Classify elements by naming conventions or by rules on their geometry.': 'Classez les éléments selon des conventions de nommage ou des règles sur leur géométrie.',
    'Views and layouts': 'Vues et mises en page',
    'Script views, sections and the Layout Book.': 'Pilotez par script les vues, les coupes et le Layout Book.',
    'Model checking': 'Contrôle du modèle',
    'Find missing values and elements that break the office\'s standards.': 'Trouvez les valeurs manquantes et les éléments qui enfreignent les standards de l\'agence.',
    'Office workflows': 'Workflows d\'agence',
    'Python scripts made for your office\'s standards, run from the palette.': 'Des scripts Python faits pour les standards de votre agence, lancés depuis la palette.',
    'Grasshopper links': 'Liens Grasshopper',
    'Connect Rhino and Grasshopper definitions to native Archicad elements.': 'Reliez des définitions Rhino et Grasshopper à des éléments Archicad natifs.',
    'Element filtering': 'Filtrage des éléments',
    'Select elements by type, layer, classification or nested properties.': 'Sélectionnez des éléments par type, calque, classification ou propriétés imbriquées.',
    'Bulk renaming': 'Renommage en masse',
    'Rename views, layouts and Publisher Sets to match the project\'s standards.': 'Renommez vues, mises en page et Publisher Sets selon les standards du projet.',

    // Your first script
    'Your first script': 'Votre premier script',
    'One file, <em>run from the palette.</em>': 'Un fichier, <em>lancé depuis la palette.</em>',
    'Save this as <code>CountWalls.py</code> in <code>Documents/Tapir/custom-scripts</code>, pick it in the Tapir palette and click <em>Run Script</em>. It uses <code>multiconn_archicad</code>, Tapir\'s official Python client, which the palette installs for you on the first run.':
        'Enregistrez ceci sous <code>CountWalls.py</code> dans <code>Documents/Tapir/custom-scripts</code>, sélectionnez-le dans la palette Tapir et cliquez sur <em>Run Script</em>. Il utilise <code>multiconn_archicad</code>, le client Python officiel de Tapir, que la palette installe pour vous au premier lancement.',
    'No package, or another language? Every command is plain JSON on <code>http://127.0.0.1:19723</code>: <a href="start/#without-packages">Get started</a> shows how.':
        'Sans paquet, ou dans un autre langage ? Chaque commande est du simple JSON sur <code>http://127.0.0.1:19723</code> : <a href="start/#without-packages">Démarrer</a> montre comment.',
    'Your first Python script, step by step': 'Votre premier script Python, pas à pas',

    // More
    'More': 'Plus',
    'Try it on <em>your project.</em>': 'Essayez-le sur <em>votre projet.</em>',
    'Ask an AI, run a script or follow a tutorial. Also here: <a href="docs/">the reference</a>, <a href="scripts/share/">sharing your own scripts</a> and <a href="about/">the people who build Tapir</a>.':
        'Demandez à une IA, lancez un script ou suivez un tutoriel. Aussi ici : <a href="docs/">la référence</a>, <a href="scripts/share/">partager vos propres scripts</a> et <a href="about/">les personnes qui font Tapir</a>.',
    'Ask an AI to do it': 'Demander à une IA',
    'Ask in plain words; the AI reads and changes your project through the free Tapir MCP server and asks you before each step. No Collaborate or Max plan needed.':
        'Demandez en mots simples ; l’IA lit et modifie votre projet grâce au serveur MCP Tapir gratuit et vous demande avant chaque étape. Aucun abonnement Collaborate ou Max requis.',
    'Run a ready-made script': 'Lancer un script tout prêt',
    'Free scripts shared by architects, each checked to work in any office. Install them from the Script Manager in the Tapir palette.':
        'Des scripts gratuits partagés par des architectes, chacun vérifié pour fonctionner dans toute agence. Installez-les depuis le Script Manager de la palette Tapir.',
    'Automate a real task': 'Automatiser une vraie tâche',
    'Step by step: export properties to Excel, number doors and windows by zone, rename views, connect Grasshopper.':
        'Pas à pas : exporter des propriétés vers Excel, numéroter portes et fenêtres par zone, renommer des vues, connecter Grasshopper.',
    'See the tutorials': 'Voir les tutoriels',
    'Install Tapir': 'Installer Tapir',
    'The installer finds your Archicad versions and adds the Tapir palette. Your first script runs in ten minutes, with no programming.':
        'L’installateur trouve vos versions d’Archicad et ajoute la palette Tapir. Votre premier script tourne en dix minutes, sans programmation.',
    'New here?': 'Nouveau ici ?',

    // Before and after of the six jobs
    'Before': 'Avant',
    'After': 'Après',
    // What to do with each code box
    'Save as CountWalls.py in Documents/Tapir/custom-scripts': 'Enregistrer sous CountWalls.py dans Documents/Tapir/custom-scripts',
    // Links to How Tapir works (dev/), the page for developers
    'Working on Tapir itself? <a href="dev/">How Tapir works</a> follows each of these pieces into its code.':
        'Vous travaillez sur Tapir lui-même ? <a href="dev/">Comment fonctionne Tapir</a> suit chacune de ces pièces jusque dans son code.',
});
