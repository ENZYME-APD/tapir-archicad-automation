/* Français: the Get started page (start/index.html). See ../README.md.
   The menu, palette and button names of Archicad and Tapir stay English, as the add-on shows them. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Automate Archicad with Python – get started | Tapir': 'Automatiser Archicad avec Python – bien démarrer | Tapir',
    'Install Tapir, run a script from the Tapir palette in Archicad, add more scripts, write a first Python script and install the Grasshopper plugin.':
        'Installer Tapir, lancer un script depuis la palette Tapir dans Archicad, ajouter d\'autres scripts, écrire un premier script Python et installer le plugin Grasshopper.',
    '<a href="../">Tapir</a> / Get started': '<a href="../">Tapir</a> / Démarrer',
    'Get <em>started.</em>': 'Bien <em>démarrer.</em>',
    'From download to your first script in about ten minutes. Steps 1 to 4 need no programming; step 3 has you paste a few lines into a settings file.':
        'Du téléchargement à votre premier script en dix minutes environ. Les étapes 1 à 4 ne demandent aucune programmation ; à l\'étape 3, vous collez quelques lignes dans un fichier de réglages.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tutorials</strong> Prefer watching? The <a href="../tutorials/">Tapir video tutorials</a> walk through installing Tapir and using it. Written tutorials, step by step: <a href="../tutorials/export-properties-to-excel/">properties to Excel</a>, <a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>, <a href="../tutorials/batch-rename-views/">renaming views</a>, <a href="../tutorials/number-doors-and-windows-by-zone/">numbering doors and windows</a> and <a href="../tutorials/first-python-script/">your first Python script</a>.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tutoriels</strong> Vous préférez regarder ? Les <a href="../tutorials/">tutoriels vidéo de Tapir</a> (en anglais) montrent comment installer Tapir et s\'en servir. Des tutoriels écrits (en anglais), pas à pas : <a href="../tutorials/export-properties-to-excel/">les propriétés vers Excel</a>, <a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>, <a href="../tutorials/batch-rename-views/">renommer des vues</a>, <a href="../tutorials/number-doors-and-windows-by-zone/">numéroter portes et fenêtres</a> et <a href="../tutorials/first-python-script/">votre premier script Python</a>.',
    'Steps': 'Étapes',

    // 1. Install
    'Install Tapir': 'Installer Tapir',
    '<strong>With the installer (recommended).</strong> It finds every Archicad version on the computer and installs the matching add-on into each, so Archicad loads it on its next start.':
        '<strong>Avec l\'installateur (recommandé).</strong> Il trouve chaque version d\'Archicad sur l\'ordinateur et installe dans chacune l\'add-on correspondant, qu\'Archicad charge à son prochain démarrage.',
    'Download <span class="os">Windows</span>': 'Télécharger <span class="os">Windows</span>',
    'Download <span class="os">macOS</span>': 'Télécharger <span class="os">macOS</span>',
    'Tapir works with Archicad <span data-live-value="archicad-range"></span>, on Windows and macOS.':
        'Tapir fonctionne avec Archicad <span data-live-value="archicad-range"></span>, sous Windows et macOS.',
    '<strong>macOS:</strong> unzip the download and open the app.':
        '<strong>macOS :</strong> décompressez le téléchargement et ouvrez l\'application.',
    '<strong>Prefer to install by hand?</strong> Download the <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> or <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> file for your Archicad version from the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">latest release</a>, then in Archicad: <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, browse to the file and click <em>OK</em>.':
        '<strong>Vous préférez installer à la main ?</strong> Téléchargez le fichier <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> ou <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> de votre version d\'Archicad depuis la <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">dernière version publiée</a>, puis dans Archicad : <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, choisissez le fichier et cliquez sur <em>OK</em>.',
    'Tapir keeps itself up to date: it tells you when a new version is out and installs it for you.':
        'Tapir se tient à jour tout seul : il vous prévient quand une nouvelle version sort et l\'installe pour vous.',
    'Uninstall or remove Tapir': 'Désinstaller ou retirer Tapir',
    'Close Archicad, run the installer again, select the Archicad versions and click <em>Uninstall</em>. If Tapir was installed for all users of the computer, choose that option first (it needs administrator rights).':
        'Fermez Archicad, relancez l\'installateur, sélectionnez les versions d\'Archicad et cliquez sur <em>Désinstaller</em>. Si Tapir a été installé pour tous les utilisateurs de l\'ordinateur, choisissez d\'abord cette option (elle demande des droits d\'administrateur).',
    'Added by hand? In Archicad, open <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, select the Tapir add-on, click <em>Remove</em> and restart Archicad. Then delete the add-on file if you no longer need it.':
        'Ajouté à la main ? Dans Archicad, ouvrez <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, sélectionnez l\'add-on Tapir, cliquez sur <em>Remove</em> et redémarrez Archicad. Supprimez ensuite le fichier de l\'add-on si vous n\'en avez plus besoin.',

    // 2. Run a script
    'Run your first script': 'Lancer votre premier script',
    'Tapir runs the scripts with <a href="https://docs.astral.sh/uv/">uv</a>, which brings the Python and the packages each script needs. If uv is not installed yet, Tapir offers to install it the first time you run a script.':
        'Tapir exécute les scripts avec <a href="https://docs.astral.sh/uv/">uv</a>, qui apporte le Python et les paquets dont chaque script a besoin. Si uv n\'est pas encore installé, Tapir propose de l\'installer la première fois que vous lancez un script.',

    // 3. An AI assistant
    'Connect an AI assistant': 'Connecter un assistant IA',
    'Claude, Antigravity, Codex or a local model in LM Studio or Ollama can read and change your project through Tapir while you chat: you ask in plain words, and it sends the Tapir commands. It connects through the Tapir MCP server, which runs with uv, the tool from step 2: run a script once first, so that uv is installed.':
        'Claude, Antigravity, Codex ou un modèle local dans LM Studio ou Ollama peuvent lire et modifier votre projet grâce à Tapir pendant que vous discutez : vous demandez avec des mots simples, et l\'assistant envoie les commandes Tapir. Il se connecte par le serveur MCP pour Tapir, qui tourne avec uv, l\'outil de l\'étape 2 : lancez d\'abord un script une fois, pour que uv soit installé.',
    'For <strong>Claude Desktop</strong>: open <em>Settings &gt; Developer</em>, click <em>Edit Config</em>, paste this into <span class="mono">claude_desktop_config.json</span> and save. Then quit Claude completely (closing its window is not enough) and open it again.':
        'Pour <strong>Claude Desktop</strong> : ouvrez <em>Settings &gt; Developer</em>, cliquez sur <em>Edit Config</em>, collez ceci dans <span class="mono">claude_desktop_config.json</span> et enregistrez. Quittez ensuite complètement Claude (fermer sa fenêtre ne suffit pas) et rouvrez-le.',
    'If the file already lists other servers, keep them: add only the <span class="mono">ArchicadTapir</span> entry inside <span class="mono">mcpServers</span>, with a comma after the entry before it.':
        'Si le fichier contient déjà d\'autres serveurs, gardez-les : ajoutez seulement l\'entrée <span class="mono">ArchicadTapir</span> dans <span class="mono">mcpServers</span>, avec une virgule après l\'entrée qui la précède.',
    'With a project open in Archicad, ask it: "What Archicad projects do I have open?" An AI assistant can change the model too, so try changes on a copy of your project first.':
        'Avec un projet ouvert dans Archicad, demandez-lui : « Quels projets Archicad ai-je ouverts ? » Un assistant IA peut aussi modifier le modèle : essayez les modifications d\'abord sur une copie de votre projet.',
    '<a href="../ai/#mcp-servers">The full setup for Claude, Antigravity, Codex and local models, and what to do when it does not work</a>':
        '<a href="../ai/#mcp-servers">L\'installation complète pour Claude, Antigravity, Codex et les modèles locaux, et que faire quand cela ne marche pas</a>',

    // 4. More scripts
    'Add more scripts': 'Ajouter d\'autres scripts',
    '<code>path</code> is the folder (on macOS for example <code>/Users/me/Documents/Tapir scripts</code>). In JSON, a Windows path\'s backslashes are doubled.':
        '<code>path</code> est le dossier (sur macOS par exemple <code>/Users/me/Documents/Tapir scripts</code>). En JSON, les barres obliques inverses d\'un chemin Windows sont doublées.',
    '<code>displayName</code> is the name the palette shows for the folder\'s scripts; without it, the folder\'s name is used.':
        '<code>displayName</code> est le nom que la palette affiche pour les scripts du dossier ; sans lui, c\'est le nom du dossier qui est utilisé.',
    'Optionally, <code>includePattern</code> and <code>excludePattern</code> are regular expressions that choose which files of the folder the palette lists.':
        'En option, <code>includePattern</code> et <code>excludePattern</code> sont des expressions régulières qui choisissent les fichiers du dossier que la palette liste.',
    'The palette lists the folder\'s scripts next to the built-in ones the next time it loads its scripts.':
        'La palette liste les scripts du dossier à côté des scripts intégrés la prochaine fois qu\'elle charge ses scripts.',
    'Many scripts use the helpers of the built-in scripts, the <code>utilities</code> and <code>aclib</code> folders. A Tapir newer than 2.0.0 gives them to every script it runs, so nothing more is needed. With Tapir 2.0.0 or older, copy those two folders from <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">builtin-scripts</a> next to the script.':
        'Beaucoup de scripts utilisent les fonctions utilitaires des scripts intégrés, les dossiers <code>utilities</code> et <code>aclib</code>. Un Tapir plus récent que 2.0.0 les fournit à chaque script qu\'il lance, il n\'y a donc rien de plus à faire. Avec Tapir 2.0.0 ou plus ancien, copiez ces deux dossiers depuis <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">builtin-scripts</a> à côté du script.',

    // 5. Python
    'Write a script of your own': 'Écrire votre propre script',
    'Save this as <code>CountWalls.py</code> in the folder <code>Documents/Tapir/custom-scripts</code> (make the folder if it is not there yet). In Archicad, choose <em>Tapir Palette</em> from the <em>Tapir</em> menu, then <em>Reload scripts...</em> at the bottom of its script list, pick <em>CountWalls</em> and click <em>Run Script</em>. What it prints appears in Archicad\'s Session Report window.':
        'Enregistrez ceci sous <code>CountWalls.py</code> dans le dossier <code>Documents/Tapir/custom-scripts</code> (créez le dossier s\'il n\'existe pas encore). Dans Archicad, choisissez <em>Tapir Palette</em> dans le menu <em>Tapir</em>, puis <em>Reload scripts...</em> en bas de sa liste de scripts, sélectionnez <em>CountWalls</em> et cliquez sur <em>Run Script</em>. Ce qu\'il affiche apparaît dans la fenêtre Session Report d\'Archicad.',
    'The script uses <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>, Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers. The palette runs the script with uv, which installs Python and the package for you on the first run. The <a href="../tutorials/first-python-script/">first Python script tutorial</a> explains every line and what to do when it does not work.':
        'Le script utilise <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>, le client Python officiel de Tapir : une méthode pour chaque commande Tapir et officielle, des paramètres vérifiés avant leur envoi et des réponses typées. La palette exécute le script avec uv, qui installe Python et le paquet pour vous au premier lancement. Le <a href="../tutorials/first-python-script/">tutoriel du premier script Python</a> explique chaque ligne et que faire quand cela ne fonctionne pas.',
    '<strong>Without any package</strong>, for another language or to see what goes over the wire: Archicad answers JSON commands on <code>http://127.0.0.1:19723</code> while a project is open (with several Archicads open, the next ones use 19724, 19725 and so on). Tapir\'s commands are called through Archicad\'s <code>API.ExecuteAddOnCommand</code> command, in the <code>TapirCommand</code> namespace. Python\'s standard library is enough:':
        '<strong>Sans aucun paquet</strong>, pour un autre langage ou pour voir ce qui transite : Archicad répond aux commandes JSON sur <code>http://127.0.0.1:19723</code> tant qu\'un projet est ouvert (avec plusieurs Archicad ouverts, les suivants utilisent 19724, 19725, etc.). Les commandes de Tapir sont appelées via la commande <code>API.ExecuteAddOnCommand</code> d\'Archicad, dans l\'espace de noms <code>TapirCommand</code>. La bibliothèque standard de Python suffit :',
    'Graphisoft\'s <a href="https://pypi.org/project/archicad/"><code>archicad</code> package</a> sends the same commands and finds the port by itself, if you prefer it. Save your script in the <a href="#marketplace">custom-scripts folder</a> to run it from the Tapir palette.':
        'Le <a href="https://pypi.org/project/archicad/">paquet <code>archicad</code></a> de Graphisoft envoie les mêmes commandes et trouve le port tout seul, si vous le préférez. Enregistrez votre script dans le <a href="#marketplace">dossier custom-scripts</a> pour le lancer depuis la palette Tapir.',
    '<a href="../archicad-addon/">All commands, with schemas and examples</a>':
        '<a href="../archicad-addon/">Toutes les commandes, avec schémas et exemples</a>',

    // 6. Grasshopper
    'Use it from Grasshopper': 'L\'utiliser depuis Grasshopper',
    'In Rhino, open the Package Manager (the <code>PackageManager</code> command, or <em>Tools &gt; Package Manager</em>), search for <span class="mono">tapir</span>, install it and restart Rhino. Its components are on the <em>Tapir</em> tab in Grasshopper and work with the Archicad that runs Tapir. Its tool components, one per Archicad tool from Walls and Slabs to Lines and Texts, read and change Archicad elements with the names you know from Archicad\'s settings dialogs.':
        'Dans Rhino, ouvrez le Package Manager (la commande <code>PackageManager</code>, ou <em>Tools &gt; Package Manager</em>), cherchez <span class="mono">tapir</span>, installez-le et redémarrez Rhino. Ses composants sont dans l\'onglet <em>Tapir</em> de Grasshopper et travaillent avec l\'Archicad où tourne Tapir. Les composants d\'outil, un par outil d\'Archicad, de Walls et Slabs à Lines et Texts, lisent et modifient les éléments d\'Archicad avec les noms que vous connaissez de ses dialogues de paramètres.',
    '<a href="../grasshopper/">The Grasshopper guide</a>': '<a href="../grasshopper/">Le guide Grasshopper</a>',

    // Next step
    'Next step': 'Étape suivante',
    'Find a script': 'Trouver un script',
    'Scripts shared by architects, checked and adapted for any office.':
        'Des scripts partagés par des architectes, vérifiés et adaptés à toute agence.',
    'Browse scripts': 'Parcourir les scripts',
    'The command reference': 'La référence des commandes',
    'Every Tapir command with its parameters, its response and a Python example.':
        'Chaque commande Tapir avec ses paramètres, sa réponse et un exemple Python.',
    'Open the reference': 'Ouvrir la référence',
    'Stuck?': 'Bloqué ?',
    'Ask on Discord': 'Demander sur Discord',
    'Architects, developers and the maintainers answer there. Or open an issue on GitHub.':
        'Architectes, développeurs et mainteneurs y répondent. Ou ouvrez une issue sur GitHub.',
    'Join Discord': 'Rejoindre Discord',

    // Drawn Archicad screens, the Script Manager and the folded setup text
    'Tapir adds a <em>Tapir</em> menu to Archicad, with the <em>Tapir Palette</em>: a small bar with a list of scripts and a button that runs the one you pick. The built-in scripts are there from the start. Try <em>ProjectHealthCheck.py</em>: it lists elements without an ID, zones with the same number, unclassified elements and more, and changes the model only when you ask it to create Issues.':
        'Tapir ajoute un menu <em>Tapir</em> à Archicad, avec la <em>Tapir Palette</em> : une petite barre avec une liste de scripts et un bouton qui lance celui que vous choisissez. Les scripts intégrés sont là dès le départ. Essayez <em>ProjectHealthCheck.py</em> : il liste les éléments sans ID, les zones de même numéro, les éléments non classés et plus encore, et ne modifie la maquette que si vous lui demandez de créer des Issues.',
    'What this step looks like in Archicad':
        'À quoi ressemble cette étape dans Archicad',
    '<strong>Open the palette.</strong> In Archicad\'s menu bar, choose <em>Tapir &gt; Tapir Palette</em>.':
        '<strong>Ouvrez la palette.</strong> Dans la barre de menus d\'Archicad, choisissez <em>Tapir &gt; Tapir Palette</em>.',
    '<strong>Pick a script, run it.</strong> Choose <em>ProjectHealthCheck.py</em> in the palette\'s list, then click the triangle, <em>Run Script</em>.':
        '<strong>Choisissez un script, lancez-le.</strong> Choisissez <em>ProjectHealthCheck.py</em> dans la liste de la palette, puis cliquez sur le triangle, <em>Run Script</em>.',
    '<strong>See what it found.</strong> The script opens its own window: press <em>Run checks</em>, then click a finding to see it highlighted in the model.':
        '<strong>Voyez ce qu\'il a trouvé.</strong> Le script ouvre sa propre fenêtre : cliquez sur <em>Run checks</em>, puis sur un résultat pour le voir mis en évidence dans la maquette.',
    '<em>Tapir &gt; Manage Script Shortcuts...</em> puts up to six scripts in the Tapir menu, as <em>Run Script Shortcut 1</em> to <em>6</em>.':
        '<em>Tapir &gt; Manage Script Shortcuts...</em> place jusqu\'à six scripts dans le menu Tapir, sous les noms <em>Run Script Shortcut 1</em> à <em>6</em>.',
    'The round button at the right end of the palette, <em>Record</em>, records the commands Archicad is sent while it is on, by your scripts, Grasshopper or an AI assistant. Press it again to stop: Tapir saves them as a Python script that sends the same commands again, listed in the palette under <em>Recordings</em>. Official Archicad commands are in it when Tapir\'s scripts or its Grasshopper plugin sent them.':
        'Le bouton rond à l\'extrémité droite de la palette, <em>Record</em>, enregistre les commandes qu\'Archicad reçoit tant qu\'il est actif : de vos scripts, de Grasshopper ou d\'un assistant IA. Cliquez de nouveau pour arrêter : Tapir les enregistre dans un script Python qui renvoie les mêmes commandes, listé dans la palette sous <em>Recordings</em>. Les commandes officielles d\'Archicad y figurent quand les scripts de Tapir ou son plugin Grasshopper les ont envoyées.',
    'Show the text to paste':
        'Afficher le texte à coller',
    'The <a href="../scripts/">Scripts</a> page collects scripts shared by the community, each one reviewed before it is listed. Install them from Archicad: choose <em>Tapir &gt; Script Manager...</em>, open the <em>Get scripts</em> tab, pick a script and click <em>Install</em>. It then appears in the palette\'s list, under <em>Marketplace</em>.':
        'La page <a href="../scripts/">Scripts</a> rassemble les scripts partagés par la communauté, chacun relu avant d\'être publié. Installez-les depuis Archicad : choisissez <em>Tapir &gt; Script Manager...</em>, ouvrez l\'onglet <em>Get scripts</em>, choisissez un script et cliquez sur <em>Install</em>. Il apparaît alors dans la liste de la palette, sous <em>Marketplace</em>.',
    'Your Tapir has no <em>Script Manager...</em> yet? It came with Tapir 2.0.1: choose <em>Check for Updates...</em> in the <em>Tapir</em> menu.':
        'Votre Tapir n\'a pas encore de <em>Script Manager...</em> ? Il est arrivé avec Tapir 2.0.1 : choisissez <em>Check for Updates...</em> dans le menu <em>Tapir</em>.',
    '<strong>Install it.</strong> In <em>Tapir &gt; Script Manager...</em>, the <em>Get scripts</em> tab lists the scripts of the Scripts page. Pick one and click <em>Install</em>.':
        '<strong>Installez-le.</strong> Dans <em>Tapir &gt; Script Manager...</em>, l\'onglet <em>Get scripts</em> liste les scripts de la page Scripts. Choisissez-en un et cliquez sur <em>Install</em>.',
    '<strong>Run it from the palette.</strong> The script is in the palette\'s list, under <em>Marketplace</em>.':
        '<strong>Lancez-le depuis la palette.</strong> Le script figure dans la liste de la palette, sous <em>Marketplace</em>.',
    'A script from somewhere else, or a folder of your own':
        'Un script venu d\'ailleurs, ou un dossier à vous',
    'A script you downloaded or wrote yourself: put it in the <code>Documents/Tapir/custom-scripts</code> folder in your user folder (<em>Add scripts... &gt; Open my scripts folder</em> in the Script Manager opens it), then choose <em>Reload scripts...</em> at the bottom of the palette\'s list.':
        'Un script que vous avez téléchargé ou écrit vous-même : placez-le dans le dossier <code>Documents/Tapir/custom-scripts</code> de votre dossier utilisateur (<em>Add scripts... &gt; Open my scripts folder</em> dans le Script Manager l\'ouvre), puis choisissez <em>Reload scripts...</em> en bas de la liste de la palette.',
    'A folder elsewhere, such as one your office shares: tell Tapir about it in its configuration file, <code>Documents/Tapir/config.json</code> in your user folder (Tapir writes it the first time it runs). Add the folder to its <code>localFolders</code> list, keeping the rest of the file as it is:':
        'Un dossier situé ailleurs, par exemple partagé par votre agence : indiquez-le à Tapir dans son fichier de configuration, <code>Documents/Tapir/config.json</code> dans votre dossier utilisateur (Tapir l\'écrit à son premier lancement). Ajoutez le dossier à sa liste <code>localFolders</code>, en laissant le reste du fichier tel quel :',

    // The drawn installer and its install modes
    '<strong>Open the installer.</strong> It lists every Archicad on the computer and what Tapir each has. Leave <em>Install for me</em> chosen, tick the Archicad versions you want and click <em>Install</em>.':
        '<strong>Ouvrez l\'installateur.</strong> Il liste chaque Archicad de l\'ordinateur et le Tapir de chacun. Laissez <em>Install for me</em> choisi, cochez les versions d\'Archicad voulues et cliquez sur <em>Install</em>.',
    '<strong>Windows:</strong> <em>Install for me</em> needs no administrator rights. <em>Install for all users of this computer</em> puts the add-on into the Archicad folder under Program Files, which asks for them.':
        '<strong>Windows :</strong> <em>Install for me</em> ne demande pas de droits d\'administrateur. <em>Install for all users of this computer</em> place l\'add-on dans le dossier d\'Archicad sous Program Files, ce qui les demande.',
    'What the installer looks like': 'À quoi ressemble l\'installateur',
    // What to do with each code box
    'Save as CountWalls.py in Documents/Tapir/custom-scripts': 'Enregistrer sous CountWalls.py dans Documents/Tapir/custom-scripts',
    'Paste into claude_desktop_config.json': 'Coller dans claude_desktop_config.json',
    'Add to Documents/Tapir/config.json': 'Ajouter à Documents/Tapir/config.json',
    'Save as version.py and run it with Python': 'Enregistrer sous version.py et l\'exécuter avec Python'
});
