/* Français: the How Tapir works page (dev/index.html). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'How Tapir works: Archicad, the add-on, MCP, Python and Grasshopper | Tapir':
        'Comment fonctionne Tapir : Archicad, l\'add-on, MCP, Python et Grasshopper | Tapir',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / How Tapir works':
        '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Comment fonctionne Tapir',
    'How Tapir <em>works.</em>': 'Comment fonctionne <em>Tapir.</em>',
    'An AI assistant, a Python script and Grasshopper all send the same JSON message to Archicad on port 19723, where the Tapir Add-On answers more than 800 commands. This page shows how the pieces connect, where each one lives in the code, how to build your own and what happens to your pull request.':
        'Un assistant IA, un script Python et Grasshopper envoient tous le même message JSON à Archicad sur le port 19723, où l\'Add-On Tapir répond à plus de 800 commandes. Cette page montre comment les pièces s\'assemblent, où chacune se trouve dans le code, comment compiler votre propre version et ce qui arrive à votre pull request.',
    'How the pieces of Tapir fit together: the add-on inside Archicad, the MCP server, the Python client multiconn_archicad and the Grasshopper plugin all use one JSON port. With a map of the repository, for developers.':
        'Comment les pièces de Tapir s\'assemblent : l\'add-on dans Archicad, le serveur MCP, le client Python multiconn_archicad et le plugin Grasshopper utilisent tous un seul port JSON. Avec un plan du dépôt, pour les développeurs.',

    // Three ways in
    'Three ways in, <em>one door.</em>': 'Trois entrées, <em>une seule porte.</em>',
    '<strong>AI assistant</strong><span>Claude, Codex, Cursor, a local model</span>':
        '<strong>Assistant IA</strong><span>Claude, Codex, Cursor, un modèle local</span>',
    '<strong>Tapir MCP server</strong><span>Started by the AI app with uvx, built on multiconn_archicad</span>':
        '<strong>Serveur MCP Tapir</strong><span>Lancé par l\'application d\'IA avec uvx, construit sur multiconn_archicad</span>',
    '<strong>Grasshopper</strong><span>In Rhino, with the tapir plugin</span>':
        '<strong>Grasshopper</strong><span>Dans Rhino, avec le plugin tapir</span>',
    'JSON over HTTP, from C#': 'JSON sur HTTP, depuis C#',
    '<strong>Python script</strong><span>Yours, built-in or from the Script Manager</span>':
        '<strong>Script Python</strong><span>Le vôtre, intégré ou venu du Script Manager</span>',
    '<strong>multiconn_<wbr>archicad</strong><span>The official Python client (or plain JSON)</span>':
        '<strong>multiconn_<wbr>archicad</strong><span>Le client Python officiel (ou du JSON simple)</span>',
    '<strong>Official commands</strong><span>Built into Archicad by Graphisoft</span>':
        '<strong>Commandes officielles</strong><span>Intégrées à Archicad par Graphisoft</span>',
    '<strong>Tapir Add-On</strong><span>C++, 800+ commands in the namespace TapirCommand</span>':
        '<strong>Add-On Tapir</strong><span>C++, plus de 800 commandes dans l\'espace de noms TapirCommand</span>',
    'calls': 'appelle',
    '<strong>Archicad API</strong><span>The C++ DevKit</span>':
        '<strong>API d\'Archicad</strong><span>Le DevKit C++</span>',
    'reads and writes': 'lit et écrit',
    '<strong>Your open project</strong><span>Walls, doors, properties, views, layouts</span>':
        '<strong>Votre projet ouvert</strong><span>Murs, portes, propriétés, vues, mises en page</span>',
    'Archicad runs the official commands itself, and hands every <code>API.ExecuteAddOnCommand</code> request whose namespace is <code>TapirCommand</code> to the Tapir Add-On. The Tapir palette, which the add-on adds to Archicad, runs Python scripts with uv, and they reach Archicad through the same port.':
        'Archicad exécute lui-même les commandes officielles, et transmet à l\'Add-On Tapir chaque requête <code>API.ExecuteAddOnCommand</code> dont l\'espace de noms est <code>TapirCommand</code>. La palette Tapir, que l\'add-on ajoute à Archicad, lance des scripts Python avec uv, qui atteignent Archicad par le même port.',

    // The message
    'The message': 'Le message',
    'Every sender writes the same <em>message.</em>': 'Chaque expéditeur écrit le même <em>message.</em>',
    'Archicad has a small web server built in. A Tapir command is wrapped in the official command <code>API.ExecuteAddOnCommand</code>, with the namespace <code>TapirCommand</code>; only <code>commandName</code> and <code>addOnCommandParameters</code> change from one command to the next.':
        'Archicad contient un petit serveur web. Une commande Tapir est enveloppée dans la commande officielle <code>API.ExecuteAddOnCommand</code>, avec l\'espace de noms <code>TapirCommand</code> ; seuls <code>commandName</code> et <code>addOnCommandParameters</code> changent d\'une commande à l\'autre.',
    '<strong>Port.</strong> The first Archicad you open listens on 19723, and the next ones on the next free ports, up to 19743. <span class="mono">multiconn_archicad</span> finds them all.':
        '<strong>Port.</strong> Le premier Archicad que vous ouvrez écoute sur le 19723, et les suivants sur les ports libres suivants, jusqu\'au 19743. <span class="mono">multiconn_archicad</span> les trouve tous.',
    '<strong>Two kinds of command.</strong> Official commands such as <code>API.GetElementsByType</code> are built into Archicad. Tapir\'s, such as <a href="../archicad-addon/#GetDetailsOfElements"><code>GetDetailsOfElements</code></a> and <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a>, are there only while the add-on is loaded.':
        '<strong>Deux sortes de commandes.</strong> Les commandes officielles comme <code>API.GetElementsByType</code> sont intégrées à Archicad. Celles de Tapir, comme <a href="../archicad-addon/#GetDetailsOfElements"><code>GetDetailsOfElements</code></a> et <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a>, n\'existent que lorsque l\'add-on est chargé.',
    '<strong>On your computer.</strong> Every request goes to 127.0.0.1; an AI app sees only what the MCP server hands it.':
        '<strong>Sur votre ordinateur.</strong> Chaque requête va à 127.0.0.1 ; une application d\'IA ne voit que ce que le serveur MCP lui transmet.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> No Tapir loaded?</strong> Archicad still answers its official commands, but refuses Tapir\'s. Check that Tapir is listed in Options &gt; Add-On Manager.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tapir n\'est pas chargé ?</strong> Archicad répond toujours à ses commandes officielles, mais refuse celles de Tapir. Vérifiez que Tapir figure dans Options &gt; Add-On Manager.',
    'What is sent, and what Archicad answers': 'Ce qui est envoyé, et ce qu\'Archicad répond',

    // The pieces
    'The pieces': 'Les pièces',
    'Who builds <em>what.</em>': 'Qui fait <em>quoi.</em>',
    'The MCP server and <span class="mono">multiconn_archicad</span> are projects of their own, published on PyPI; the rest is in Tapir\'s repository.':
        'Le serveur MCP et <span class="mono">multiconn_archicad</span> sont des projets à part, publiés sur PyPI ; le reste se trouve dans le dépôt de Tapir.',
    'Piece': 'Pièce',
    'What it does': 'Ce qu\'elle fait',
    'Where': 'Où',
    'Tapir Add-On': 'Add-On Tapir',
    'Adds 800+ JSON commands to Archicad, and the Tapir menu, palette and updates.':
        'Ajoute plus de 800 commandes JSON à Archicad, ainsi que le menu, la palette et les mises à jour de Tapir.',
    'Grasshopper plugin': 'Plugin Grasshopper',
    'Components in Rhino\'s Grasshopper that send Tapir and official commands.':
        'Des composants dans le Grasshopper de Rhino qui envoient des commandes Tapir et officielles.',
    'Palette scripts': 'Scripts de la palette',
    'The built-in scripts packed into the add-on, and the scripts people share for the Script Manager.':
        'Les scripts intégrés, embarqués dans l\'add-on, et les scripts que les utilisateurs partagent pour le Script Manager.',
    'Tapir Installer': 'Tapir Installer',
    'Finds the Archicad versions on a computer and installs the add-on for each; it also runs the updates.':
        'Trouve les versions d\'Archicad d\'un ordinateur et installe l\'add-on pour chacune ; il fait aussi les mises à jour.',
    'This website': 'Ce site',
    'The guides, and the references that are generated from the code every week.':
        'Les guides, et les références générées à partir du code chaque semaine.',
    'The official Python client: a method for every command, parameters checked before they are sent, typed answers, one or many Archicads.':
        'Le client Python officiel : une méthode pour chaque commande, des paramètres vérifiés avant l\'envoi, des réponses typées, un ou plusieurs Archicad.',
    'PyPI, its own repository': 'PyPI, son propre dépôt',
    '<a href="../mcp/">Tapir MCP server</a>': '<a href="../mcp/">Serveur MCP Tapir</a>',
    'Lets an AI app use Tapir\'s commands as tools while you chat.':
        'Permet à une application d\'IA d\'utiliser les commandes de Tapir comme outils pendant que vous discutez.',
    'PyPI (<span class="mono">tapir-archicad-mcp</span>), its own repository':
        'PyPI (<span class="mono">tapir-archicad-mcp</span>), son propre dépôt',
    'Archicad\'s JSON API and DevKit': 'L\'API JSON et le DevKit d\'Archicad',
    'Archicad\'s built-in JSON server, and the C++ API the add-on is compiled against, one DevKit per Archicad version.':
        'Le serveur JSON intégré à Archicad, et l\'API C++ avec laquelle l\'add-on est compilé, un DevKit par version d\'Archicad.',
    'Graphisoft; the build downloads it': 'Graphisoft ; la compilation le télécharge',

    // Which way in
    'Which way in': 'Quelle entrée',
    'Pick the way that <em>suits you.</em>': 'Choisissez la voie qui <em>vous convient.</em>',
    'All of them end at the same commands, so pick by how you like to work.':
        'Toutes mènent aux mêmes commandes : choisissez selon votre façon de travailler.',
    'Chat': 'Conversation',
    'The Tapir MCP server': 'Le serveur MCP Tapir',
    'Ask Claude, Codex or Cursor in plain words. It takes about ten minutes to set up, and the AI asks before each change.':
        'Demandez à Claude, Codex ou Cursor avec des mots simples. L\'installation prend une dizaine de minutes, et l\'IA demande avant chaque modification.',
    'Set it up': 'L\'installer',
    'Visual': 'Visuel',
    'The Grasshopper plugin': 'Le plugin Grasshopper',
    'Install <span class="mono">tapir</span> from Rhino\'s Package Manager and connect components, with no code.':
        'Installez <span class="mono">tapir</span> depuis le Package Manager de Rhino et reliez des composants, sans code.',
    'Read the guide': 'Lire le guide',
    'Python with multiconn_archicad': 'Python avec multiconn_archicad',
    'For a task you repeat. Save the script in Documents/Tapir/custom-scripts and run it from the Tapir palette or a terminal. A quick test needs only Python\'s standard library and the message above.':
        'Pour une tâche que vous répétez. Enregistrez le script dans Documents/Tapir/custom-scripts et lancez-le depuis la palette Tapir ou un terminal. Pour un essai rapide, la bibliothèque standard de Python et le message ci-dessus suffisent.',
    'Write a first script': 'Écrire un premier script',
    'Extend': 'Étendre',
    'A command of your own': 'Une commande à vous',
    'When no command does what you need: C++ in <span class="mono">archicad-addon/Sources/</span>, built for every Archicad version.':
        'Quand aucune commande ne fait ce qu\'il vous faut : du C++ dans <span class="mono">archicad-addon/Sources/</span>, compilé pour chaque version d\'Archicad.',
    'See the steps': 'Voir les étapes',

    // A round trip
    'A round trip': 'Un aller-retour',
    'From a question to an <em>answer.</em>': 'D\'une question à une <em>réponse.</em>',
    'You ask Claude which doors on the ground floor have no fire rating. This happens before the answer appears.':
        'Vous demandez à Claude quelles portes du rez-de-chaussée n\'ont pas de classement au feu. Voici ce qui se passe avant que la réponse n\'apparaisse.',
    '<b aria-hidden="true">1</b><strong>Claude picks a tool</strong><span>It needs data from Archicad, so it picks a tool of the Tapir MCP server and asks you to allow it.</span>':
        '<b aria-hidden="true">1</b><strong>Claude choisit un outil</strong><span>Il a besoin de données d\'Archicad, alors il choisit un outil du serveur MCP Tapir et vous demande de l\'autoriser.</span>',
    '<b aria-hidden="true">2</b><strong>The server builds the command</strong><span>It turns the tool call into a Tapir command with <span class="mono">multiconn_archicad</span>, which checks the parameters against the command\'s schema.</span>':
        '<b aria-hidden="true">2</b><strong>Le serveur construit la commande</strong><span>Il transforme l\'appel d\'outil en commande Tapir avec <span class="mono">multiconn_archicad</span>, qui vérifie les paramètres d\'après le schéma de la commande.</span>',
    '<b aria-hidden="true">3</b><strong>The message goes to the port</strong><span>The JSON message is sent to 127.0.0.1:19723, on your own computer.</span>':
        '<b aria-hidden="true">3</b><strong>Le message part vers le port</strong><span>Le message JSON est envoyé à 127.0.0.1:19723, sur votre propre ordinateur.</span>',
    '<b aria-hidden="true">4</b><strong>Archicad hands it to Tapir</strong><span>It sees <code>API.ExecuteAddOnCommand</code> with the namespace <code>TapirCommand</code> and passes it to the add-on.</span>':
        '<b aria-hidden="true">4</b><strong>Archicad le transmet à Tapir</strong><span>Il voit <code>API.ExecuteAddOnCommand</code> avec l\'espace de noms <code>TapirCommand</code> et le passe à l\'add-on.</span>',
    '<b aria-hidden="true">5</b><strong>Tapir reads the model</strong><span>The add-on\'s C++ code runs the command, such as <code>GetDetailsOfElements</code>, and reads the doors and their properties through Archicad\'s API.</span>':
        '<b aria-hidden="true">5</b><strong>Tapir lit le modèle</strong><span>Le code C++ de l\'add-on exécute la commande, par exemple <code>GetDetailsOfElements</code>, et lit les portes et leurs propriétés via l\'API d\'Archicad.</span>',
    '<b aria-hidden="true">6</b><strong>The answer comes back</strong><span>The answer goes back the same way, and Claude writes the table. A change, once you allow it, makes the same trip with a command that writes.</span>':
        '<b aria-hidden="true">6</b><strong>La réponse revient</strong><span>La réponse repart par le même chemin, et Claude écrit le tableau. Une modification, une fois que vous l\'autorisez, fait le même trajet avec une commande qui écrit.</span>',

    // The repository
    'The repository': 'Le dépôt',
    'Where things <em>live.</em>': 'Où se trouvent <em>les choses.</em>',

    // Where things live: the finder
    'Each arrow carries a JSON request, and the answer comes back along the same arrow. Pick a box to find its code.':
        'Chaque flèche porte une requête JSON, et la réponse revient par la même flèche. Choisissez une case pour trouver son code.',
    'Pick a piece to see its folders and files. A file opens at the line to read first, straight from <code>main</code> on GitHub.':
        'Choisissez une pièce pour voir ses dossiers et fichiers. Un fichier s\'ouvre à la ligne à lire en premier, directement depuis <code>main</code> sur GitHub.',
    'Archicad API': 'API d\'Archicad',
    'JSON port': 'Port JSON',
    'Python scripts': 'Scripts Python',
    'Tapir MCP server': 'Serveur MCP Tapir',
    'Tests': 'Tests',
    'Website': 'Site web',
    'Open it to fix a command or add one. The same C++ is built for every Archicad version.':
        'Ouvrez-le pour corriger une commande ou en ajouter une. Le même C++ est compilé pour chaque version d\'Archicad.',
    'Every command is registered here, with the version it came in and its description.':
        'Chaque commande est enregistrée ici, avec la version où elle est apparue et sa description.',
    'The smallest command, from its name to its answer: read it first.':
        'La plus petite commande, de son nom à sa réponse : à lire en premier.',
    'The base class of every command, and the helpers they share.':
        'La classe de base de chaque commande, et les fonctions utilitaires qu\'elles partagent.',
    'The shapes several commands share, which a schema refers to with <code>$ref</code>.':
        'Les formes que plusieurs commandes partagent, auxquelles un schéma renvoie avec <code>$ref</code>.',
    'Writes the repeated parts of a new command from a short spec.':
        'Écrit les parties répétitives d\'une nouvelle commande à partir d\'une courte spécification.',
    'One file per command group, such as <span class="mono">ElementCommands.cpp</span>.':
        'Un fichier par groupe de commandes, comme <span class="mono">ElementCommands.cpp</span>.',
    'Open on GitHub': 'Ouvrir sur GitHub',
    'This file could not be read just now. Open it on GitHub instead.':
        'Ce fichier n\'a pas pu être lu pour l\'instant. Ouvrez-le plutôt sur GitHub.',
    'Archicad API and versions': 'API d\'Archicad et versions',
    'Open it to see which Archicads Tapir is built for, and how the build finds Graphisoft\'s C++ API.':
        'Ouvrez-la pour voir pour quels Archicad Tapir est compilé, et comment la compilation trouve l\'API C++ de Graphisoft.',
    'The Archicad versions Tapir is built for, with the DevKit release of each.':
        'Les versions d\'Archicad pour lesquelles Tapir est compilé, avec la version du DevKit de chacune.',
    'The build: one add-on for the Archicad version and DevKit it is given.':
        'La compilation : un add-on pour la version d\'Archicad et le DevKit qu\'on lui donne.',
    'Downloads the DevKits and builds every version on Windows.':
        'Télécharge les DevKits et compile chaque version sous Windows.',
    'Graphisoft\'s DevKits: the headers and examples of the C++ API.':
        'Les DevKits de Graphisoft : les en-têtes et les exemples de l\'API C++.',
    'What the API can\'t do': 'Ce que l\'API ne peut pas faire',
    'What no command can do, because Archicad\'s API has no way to.':
        'Ce qu\'aucune commande ne peut faire, parce que l\'API d\'Archicad n\'en a pas le moyen.',
    'The JSON port': 'Le port JSON',
    'Open it to see the message itself: plain JSON over HTTP, which any language can send.':
        'Ouvrez-le pour voir le message lui-même : du JSON simple sur HTTP, que n\'importe quel langage peut envoyer.',
    'The ports Archicad listens on, one for each Archicad that is open.':
        'Les ports sur lesquels Archicad écoute, un pour chaque Archicad ouvert.',
    'How a Tapir command is wrapped in <code>API.ExecuteAddOnCommand</code>.':
        'Comment une commande Tapir est enveloppée dans <code>API.ExecuteAddOnCommand</code>.',
    'How the request is sent, with Python\'s standard library only.':
        'Comment la requête est envoyée, avec la seule bibliothèque standard de Python.',
    'Graphisoft\'s own Python package for the official commands.':
        'Le propre package Python de Graphisoft pour les commandes officielles.',
    'Open it to fix a component or add one.': 'Ouvrez-le pour corriger un composant ou en ajouter un.',
    'Every component sends its Tapir command through <code>ToAddOn</code>.':
        'Chaque composant envoie sa commande Tapir via <code>ToAddOn</code>.',
    'Wraps the command in <code>API.ExecuteAddOnCommand</code> and posts it to the port.':
        'Enveloppe la commande dans <code>API.ExecuteAddOnCommand</code> et l\'envoie au port.',
    'Turns a command\'s schema into a component\'s inputs and outputs.':
        'Transforme le schéma d\'une commande en entrées et sorties d\'un composant.',
    'Writes a component from a command\'s schemas.':
        'Écrit un composant à partir des schémas d\'une commande.',
    'The components, one folder per command group.': 'Les composants, un dossier par groupe de commandes.',
    'The labels of Archicad\'s settings dialogs, which components use as names.':
        'Les libellés des boîtes de dialogue de réglages d\'Archicad, que les composants utilisent comme noms.',
    'Open it to write a script, change a built-in one or share yours.':
        'Ouvrez-les pour écrire un script, modifier un script intégré ou partager le vôtre.',
    'One of the examples: every command has a short one.':
        'L\'un des exemples : chaque commande en a un court.',
    'How the palette starts a script with uv, and tells it the port.':
        'Comment la palette lance un script avec uv, et lui indique le port.',
    'How a shared script is laid out, for the Scripts page and the Script Manager.':
        'Comment un script partagé est organisé, pour la page Scripts et le Script Manager.',
    'The palette\'s built-in scripts, packed into the add-on.':
        'Les scripts intégrés de la palette, embarqués dans l\'add-on.',
    'The scripts people share, one folder each.':
        'Les scripts que les utilisateurs partagent, un dossier chacun.',
    'Your first Python script': 'Votre premier script Python',
    'A tutorial: a script with <span class="mono">multiconn_archicad</span>, run from the palette.':
        'Un tutoriel : un script avec <span class="mono">multiconn_archicad</span>, lancé depuis la palette.',
    'A project of its own, by SzamosiMate. What Python users need from Tapir goes there.':
        'Un projet à part, par SzamosiMate. Ce dont les utilisateurs de Python ont besoin de Tapir va là-bas.',
    'Its repository: a method for every command, with typed answers.':
        'Son dépôt : une méthode pour chaque commande, avec des réponses typées.',
    'Its documentation starts with one Archicad and <code>UnifiedApi()</code>.':
        'Sa documentation commence avec un seul Archicad et <code>UnifiedApi()</code>.',
    'The package on PyPI.': 'Le package sur PyPI.',
    'A project of its own, built on <span class="mono">multiconn_archicad</span>. Open it to change the tools an AI app sees.':
        'Un projet à part, construit sur <span class="mono">multiconn_archicad</span>. Ouvrez-le pour changer les outils que voit une application d\'IA.',
    'Its repository.': 'Son dépôt.',
    'How to set it up in Claude, Codex, Cursor and other AI apps.':
        'Comment l\'installer dans Claude, Codex, Cursor et d\'autres applications d\'IA.',
    'This website for AI assistants, with every command in <span class="mono">commands.json</span>.':
        'Ce site pour les assistants IA, avec chaque commande dans <span class="mono">commands.json</span>.',
    'Tests in Archicad': 'Tests dans Archicad',
    'Open it to prove a change works: checks run in a real Archicad, on an empty project.':
        'Ouvrez-les pour prouver qu\'une modification fonctionne : les vérifications tournent dans un vrai Archicad, sur un projet vide.',
    'A short check: it places a wall, then reads the answer and tests it.':
        'Une courte vérification : elle place un mur, puis lit la réponse et la teste.',
    'How to write a check.': 'Comment écrire une vérification.',
    'Checks every step against the schema of the command it calls, without Archicad.':
        'Vérifie chaque étape d\'après le schéma de la commande qu\'elle appelle, sans Archicad.',
    'Every check: the requests, and the answers they must get.':
        'Chaque vérification : les requêtes, et les réponses qu\'elles doivent obtenir.',
    'Test pull requests on your own Archicad with the test runner.':
        'Testez des pull requests dans votre propre Archicad avec le test runner.',
    'Website and automation': 'Site web et automatisation',
    'Open it to change a page, or to see how a pull request is built, tested and released.':
        'Ouvrez-le pour modifier une page, ou pour voir comment une pull request est compilée, testée et publiée.',
    'The rules every page of this website follows.': 'Les règles que suit chaque page de ce site.',
    'How to contribute, and what helps most.': 'Comment contribuer, et ce qui aide le plus.',
    'This website. The references are generated from the code every week.':
        'Ce site. Les références sont générées à partir du code chaque semaine.',
    'The generators, and the checks every pull request runs.':
        'Les générateurs, et les vérifications que lance chaque pull request.',
    'The builds, the tests, the bots and the Monday release.':
        'Les compilations, les tests, les bots et la publication du lundi.',
    'Pieces of Tapir': 'Pièces de Tapir',

    // Where to start
    'Where to start': 'Par où commencer',
    'Something to <em>work on.</em>': 'De quoi <em>s\'occuper.</em>',
    'The bots try most issues within the hour, so the work that waits for a person is where they got stuck. Say in the issue or pull request that you are on it, so nobody does it twice.':
        'Les bots s\'attaquent à la plupart des issues dans l\'heure : le travail qui attend une personne se trouve donc là où ils ont calé. Indiquez dans l\'issue ou la pull request que vous vous en chargez, pour que personne ne le fasse en double.',
    'What fails on main': 'Ce qui échoue sur main',
    'Issues labelled <span class="mono">test-blocker</span>: a check that fails in a real Archicad on <span class="mono">main</span> itself, with the failing rows. Fixing one unblocks every pull request that waits for it. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues?q=is%3Aissue+is%3Aopen+label%3Atest-blocker">See them</a>.':
        'Les issues avec le label <span class="mono">test-blocker</span> : une vérification qui échoue dans un vrai Archicad sur <span class="mono">main</span> lui-même, avec les lignes en échec. En corriger une débloque toutes les pull requests qui l\'attendent. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues?q=is%3Aissue+is%3Aopen+label%3Atest-blocker">Les voir</a>.',
    'Where a bot stopped': 'Là où un bot a calé',
    'Bot pull requests labelled <span class="mono">needs-maintainer</span>, each with a comment that says why it stopped. Find the cause, then say what you found or fix it in a pull request of your own. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/pulls?q=is%3Apr+is%3Aopen+label%3Aneeds-maintainer">See them</a>.':
        'Les pull requests des bots avec le label <span class="mono">needs-maintainer</span>, chacune avec un commentaire qui explique pourquoi le bot s\'est arrêté. Trouvez la cause, puis dites ce que vous avez trouvé ou corrigez-la dans une pull request à vous. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/pulls?q=is%3Apr+is%3Aopen+label%3Aneeds-maintainer">Les voir</a>.',
    'What no command reaches': 'Ce qu\'aucune commande n\'atteint',
    'The <a href="../api-coverage/">API coverage</a>, <a href="../field-coverage/">field coverage</a> and <a href="../gh-coverage/">Grasshopper coverage</a> list what is still open. An item already in an issue or pull request is marked as claimed or in progress.':
        'La <a href="../api-coverage/">couverture de l\'API</a>, la <a href="../field-coverage/">couverture des champs</a> et la <a href="../gh-coverage/">couverture Grasshopper</a> listent ce qui reste à faire. Un élément déjà repris dans une issue ou une pull request est marqué comme réservé ou en cours.',
    'Read this first': 'À lire d\'abord',
    '<a href="../limits/">What the Archicad API can\'t do</a> lists what no command can do, with the headers that were checked, so nobody spends a week on one of them.':
        '<a href="../limits/">Ce que l\'API Archicad ne sait pas faire</a> recense ce qu\'aucune commande ne peut faire, avec les en-têtes vérifiés, pour que personne n\'y perde une semaine.',
    'Not sure where your idea fits? Ask on <a href="https://discord.gg/NAnSennmpY">Discord</a> before you start.':
        'Vous ne savez pas où placer votre idée ? Demandez sur <a href="https://discord.gg/NAnSennmpY">Discord</a> avant de vous lancer.',

    // Build it
    'Build it': 'Compiler',
    'Your own build, <em>in Archicad.</em>': 'Votre propre compilation, <em>dans Archicad.</em>',
    'You need CMake 3.17 or newer, Python 3, and Visual Studio 2026 on Windows or Xcode on a Mac. The build downloads Graphisoft\'s DevKits itself; they are not in the repository.':
        'Il vous faut CMake 3.17 ou plus récent, Python 3, et Visual Studio 2026 sous Windows ou Xcode sur Mac. La compilation télécharge elle-même les DevKits de Graphisoft ; ils ne sont pas dans le dépôt.',
    'Get the code': 'Récupérer le code',
    'Clone the repository, or your fork of it if you will open a pull request.':
        'Clonez le dépôt, ou votre fork si vous comptez ouvrir une pull request.',
    'Run once in a terminal': 'Exécuter une fois dans un terminal',
    'Build the add-on': 'Compiler l\'add-on',
    'On Windows, <span class="mono">build_all_win.bat</span> builds every Archicad version in <span class="mono">devkits.json</span>, which takes a while the first time.':
        'Sous Windows, <span class="mono">build_all_win.bat</span> compile chaque version d\'Archicad de <span class="mono">devkits.json</span>, ce qui prend un moment la première fois.',
    'Run in the repository folder': 'Exécuter dans le dossier du dépôt',
    'On a Mac, build one version. The first line prints the DevKit address of each Archicad version: put the one of Archicad 30 in the second line.':
        'Sur Mac, compilez une seule version. La première ligne affiche l\'adresse du DevKit de chaque version d\'Archicad : mettez celle d\'Archicad 30 dans la deuxième ligne.',
    'Load it in Archicad': 'Le charger dans Archicad',
    'In Archicad, open <em>Options &gt; Add-On Manager</em>, choose <em>Edit List of Available Add-Ons</em>, then <em>Add</em>, and pick the file the build wrote: for Archicad 30, <span class="mono">archicad-addon/Build/AC30/RelWithDebInfo/TapirAddOn_AC30_Win.apx</span> on Windows or <span class="mono">TapirAddOn_AC30_Mac.bundle</span> in the same folder on a Mac. If the installer put Tapir in that Archicad too, turn that one off, so only yours loads.':
        'Dans Archicad, ouvrez <em>Options &gt; Add-On Manager</em>, choisissez <em>Edit List of Available Add-Ons</em>, puis <em>Add</em>, et sélectionnez le fichier écrit par la compilation : pour Archicad 30, <span class="mono">archicad-addon/Build/AC30/RelWithDebInfo/TapirAddOn_AC30_Win.apx</span> sous Windows ou <span class="mono">TapirAddOn_AC30_Mac.bundle</span> dans le même dossier sur Mac. Si l\'installateur a aussi mis Tapir dans cet Archicad, désactivez celui-là, pour que seul le vôtre se charge.',
    'Check that it is yours': 'Vérifier que c\'est le vôtre',
    'With a project open, run the example of <code>GetAddOnVersion</code>. Your build answers with the version <span class="mono">main</span> carries, one patch ahead of the latest release, so you can tell it from an installed Tapir.':
        'Avec un projet ouvert, lancez l\'exemple de <code>GetAddOnVersion</code>. Votre compilation répond avec la version que porte <span class="mono">main</span>, un correctif en avance sur la dernière version publiée : vous la distinguez ainsi d\'un Tapir installé.',
    'Change it, and build again': 'Le modifier et recompiler',
    'Archicad loads the add-on when it starts, so quit Archicad before you build again, then start it and try your change: with a short script like the example, or with the change\'s check in the <a href="#test-it">test runner</a>.':
        'Archicad charge l\'add-on à son démarrage : quittez donc Archicad avant de recompiler, puis relancez-le et essayez votre modification, avec un court script comme l\'exemple, ou avec la vérification de la modification dans le <a href="#test-it">test runner</a>.',

    // Add a command
    'Add a command': 'Ajouter une commande',
    'A new command, <em>in short.</em>': 'Une nouvelle commande, <em>en bref.</em>',
    '<span class="mono">tools/new_command.py</span> writes most of this from a short spec; the code that calls Archicad\'s API and a real test are yours.':
        '<span class="mono">tools/new_command.py</span> écrit l\'essentiel à partir d\'une courte spécification ; le code qui appelle l\'API d\'Archicad et un vrai test sont à votre charge.',
    '<b aria-hidden="true">1</b><strong>Write the class</strong><span>In the right <span class="mono">Sources/*Commands.cpp</span>, with its input and response schemas, reusing the helpers of <span class="mono">CommandBase</span> and the shared schema definitions.</span>':
        '<b aria-hidden="true">1</b><strong>Écrire la classe</strong><span>Dans le bon <span class="mono">Sources/*Commands.cpp</span>, avec ses schémas d\'entrée et de réponse, en réutilisant les fonctions utilitaires de <span class="mono">CommandBase</span> et les définitions de schéma partagées.</span>',
    '<b aria-hidden="true">2</b><strong>Register it</strong><span>In <span class="mono">AddOnMain.cpp</span>, with the version Tapir is at and a clear description, which becomes its entry in the command reference.</span>':
        '<b aria-hidden="true">2</b><strong>L\'enregistrer</strong><span>Dans <span class="mono">AddOnMain.cpp</span>, avec la version actuelle de Tapir et une description claire, qui devient son entrée dans la référence des commandes.</span>',
    '<b aria-hidden="true">3</b><strong>Add an example</strong><span>A short script in <span class="mono">Examples/</span> that calls it, shown with the command.</span>':
        '<b aria-hidden="true">3</b><strong>Ajouter un exemple</strong><span>Un court script dans <span class="mono">Examples/</span> qui l\'appelle, affiché avec la commande.</span>',
    '<b aria-hidden="true">4</b><strong>Add a check</strong><span>A file in <span class="mono">Test/checks/</span> that makes its own elements and reads the result back, so it fails without your change.</span>':
        '<b aria-hidden="true">4</b><strong>Ajouter une vérification</strong><span>Un fichier dans <span class="mono">Test/checks/</span> qui crée ses propres éléments et relit le résultat, pour qu\'il échoue sans votre modification.</span>',
    '<b aria-hidden="true">5</b><strong>Write a release note</strong><span>End the commit with a <span class="mono">Release-note:</span> line: one plain sentence for an architect.</span>':
        '<b aria-hidden="true">5</b><strong>Écrire une note de version</strong><span>Terminez le commit par une ligne <span class="mono">Release-note:</span> : une phrase simple pour un architecte.</span>',
    '<b aria-hidden="true">6</b><strong>Open a pull request</strong><span>It is built for every Archicad version, reviewed and tested in Archicad, then released on a Monday.</span>':
        '<b aria-hidden="true">6</b><strong>Ouvrir une pull request</strong><span>Elle est compilée pour chaque version d\'Archicad, relue et testée dans Archicad, puis publiée un lundi.</span>',
    'Building the add-on, the rules for checks and what helps most are in <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/CONTRIBUTING.md">the contributing guide</a>. Testing pull requests on your own Archicad is on <a href="../test/">Help test</a>.':
        'La compilation de l\'add-on, les règles des vérifications et ce qui aide le plus sont dans <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/CONTRIBUTING.md">le guide de contribution</a>. Tester des pull requests dans votre propre Archicad, c\'est sur <a href="../test/">Aider à tester</a>.',

    // Try it by hand
    'Try it by hand': 'Essayer à la main',
    'One command, <em>by hand.</em>': 'Une commande, <em>à la main.</em>',
    'The quickest loop while you write a command: run its example against your build and read the whole answer, before a script or Grasshopper is involved. <span class="mono">tools/new_command.py</span> writes a starter example for a new command, and with <code>debug = True</code> the <span class="mono">aclib</span> helper prints what it sends and what Archicad answers.':
        'La boucle la plus rapide pendant que vous écrivez une commande : lancez son exemple sur votre compilation et lisez la réponse en entier, avant qu\'un script ou Grasshopper n\'entre en jeu. <span class="mono">tools/new_command.py</span> écrit un premier exemple pour une nouvelle commande, et avec <code>debug = True</code> l\'utilitaire <span class="mono">aclib</span> affiche ce qu\'il envoie et ce qu\'Archicad répond.',
    '<strong>Refused by Archicad.</strong> Archicad checks the parameters against the command\'s schema before your code runs, and <span class="mono">aclib</span> prints its error. When Tapir is not loaded at all, it says that instead.':
        '<strong>Refusée par Archicad.</strong> Archicad vérifie les paramètres d\'après le schéma de la commande avant que votre code ne s\'exécute, et <span class="mono">aclib</span> affiche son erreur. Si Tapir n\'est pas chargé du tout, c\'est ce qu\'il signale à la place.',
    '<strong>Failed as a whole.</strong> The command answers with an <code>error</code> that has a <code>code</code> and a <code>message</code>.':
        '<strong>Échec global.</strong> La commande répond par un objet <code>error</code> doté d\'un <code>code</code> et d\'un <code>message</code>.',
    '<strong>Failed for one item.</strong> A command that works on a list answers with <code>executionResults</code>, one for each item, each with <code>success</code> and, when it failed, its <code>error</code>.':
        '<strong>Échec pour un élément.</strong> Une commande qui traite une liste répond par <code>executionResults</code>, un résultat par élément, chacun avec <code>success</code> et, en cas d\'échec, son <code>error</code>.',
    'An example, with debug on': 'Un exemple, en mode débogage',

    // Test it
    'Test it': 'Tester',
    'Test it <em>before you push.</em>': 'Testez <em>avant de pousser.</em>',
    'The build checks run these too, but a failure there costs you a round trip. Run the quick ones after every change, and your check in Archicad before you open the pull request.':
        'Les contrôles de compilation les lancent aussi, mais un échec à ce stade vous coûte un aller-retour. Lancez les plus rapides après chaque modification, et votre vérification dans Archicad avant d\'ouvrir la pull request.',
    'Without Archicad, in a minute': 'Sans Archicad, en une minute',
    'The first line writes the command reference from your code, so the next two see your command: one example for each command, and every check\'s steps against the schemas of the commands they call. The last line puts the reference back, as the Monday release writes it.':
        'La première ligne écrit la référence des commandes à partir de votre code, pour que les deux suivantes voient votre commande : un exemple par commande, et les étapes de chaque vérification d\'après les schémas des commandes qu\'elles appellent. La dernière ligne remet la référence en l\'état, puisque c\'est la publication du lundi qui l\'écrit.',
    'In Archicad, with your build': 'Dans Archicad, avec votre compilation',
    'Start Archicad with your build loaded and a new, empty project, then run your check with the test runner. It finds Archicad\'s port itself and needs no GitHub account.':
        'Démarrez Archicad avec votre compilation chargée et un nouveau projet vide, puis lancez votre vérification avec le test runner. Il trouve lui-même le port d\'Archicad et n\'a besoin d\'aucun compte GitHub.',
    'After <span class="mono">setup</span>, which asks a few questions once, <span class="mono">trial --ac 30 --build &lt;your add-on&gt;</span> runs the whole round for you: it loads your build, starts Archicad, runs the checks, quits and puts your own Tapir back. The <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/tools/community-test-runner/README.md">runner\'s guide</a> has every command.':
        'Après <span class="mono">setup</span>, qui pose quelques questions une seule fois, <span class="mono">trial --ac 30 --build &lt;your add-on&gt;</span> fait tout le tour pour vous : il charge votre compilation, démarre Archicad, lance les vérifications, quitte Archicad et remet votre propre Tapir en place. Le <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/tools/community-test-runner/README.md">guide du runner</a> donne toutes les commandes.',

    // The other pieces
    'The other pieces': 'Les autres pièces',
    'The plugin and the website, <em>too.</em>': 'Le plugin et le site, <em>aussi.</em>',
    'Each builds on its own, without the add-on.': 'Chacun se construit seul, sans l\'add-on.',
    'On Windows, with Visual Studio and its .NET desktop workload. Run it in the Developer Command Prompt that Visual Studio installs.':
        'Sous Windows, avec Visual Studio et sa charge de travail .NET Desktop. Lancez la commande dans le Developer Command Prompt qu\'installe Visual Studio.',
    'In Rhino, run <span class="mono">GrasshopperDeveloperSettings</span>, add the build\'s folder, <span class="mono">grasshopper-plugin/<wbr>TapirGrasshopperPlugin/<wbr>bin/<wbr>Debug/<wbr>net48</span> for Rhino 7 or <span class="mono">net7.0</span> next to it for Rhino 8, and start Grasshopper. If the tapir package is installed from the Package Manager, uninstall it first, so only yours loads.':
        'Dans Rhino, lancez <span class="mono">GrasshopperDeveloperSettings</span>, ajoutez le dossier de la compilation, <span class="mono">grasshopper-plugin/<wbr>TapirGrasshopperPlugin/<wbr>bin/<wbr>Debug/<wbr>net48</span> pour Rhino 7 ou <span class="mono">net7.0</span> juste à côté pour Rhino 8, puis démarrez Grasshopper. Si le paquet tapir est installé depuis le Package Manager, désinstallez-le d\'abord, pour que seul le vôtre se charge.',
    'The website': 'Le site web',
    'Plain HTML, CSS and JavaScript in <span class="mono">docs/</span>, with nothing to build. Serve the folder and open <span class="mono">http://localhost:8000/</span>; add <span class="mono">?lang=de</span> to a page\'s address to see it in German.':
        'Du HTML, du CSS et du JavaScript tout simples dans <span class="mono">docs/</span>, sans rien à compiler. Servez le dossier et ouvrez <span class="mono">http://localhost:8000/</span> ; ajoutez <span class="mono">?lang=fr</span> à l\'adresse d\'une page pour la voir en français.',
    'Every page follows <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/branding/WEBSITE_STYLE.md">the style rules</a>, and every text it shows needs its seven translations in <span class="mono">docs/assets/i18n/</span>. Before you push, <span class="mono">tools/<wbr>check_site_lists.py</span> checks the links and the lists against the code.':
        'Chaque page suit <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/branding/WEBSITE_STYLE.md">les règles de style</a>, et chaque texte qu\'elle affiche a besoin de ses sept traductions dans <span class="mono">docs/assets/i18n/</span>. Avant de pousser, <span class="mono">tools/<wbr>check_site_lists.py</span> vérifie les liens et les listes d\'après le code.',

    // Before you open it
    'Before you open it': 'Avant de l\'ouvrir',
    'What every pull request <em>needs.</em>': 'Ce qu\'il faut à chaque <em>pull request.</em>',
    'The build checks and the review look for these, so they are the quickest way to a merge.':
        'Les contrôles de compilation et la relecture y veillent : c\'est le plus court chemin vers une fusion.',
    'A check of its own': 'Sa propre vérification',
    'A file in <span class="mono">Test/checks/</span> that makes its own elements and reads the result back, so it fails without your change. <a href="#find-checks">See one</a>.':
        'Un fichier dans <span class="mono">Test/checks/</span> qui crée ses propres éléments et relit le résultat, pour qu\'il échoue sans votre modification. <a href="#find-checks">En voir une</a>.',
    'Checks only get stricter': 'Des vérifications jamais assouplies',
    'No removed row, wider tolerance or answer that accepts either outcome to make a check pass: the guardrails job fails it.':
        'Aucune ligne retirée, tolérance élargie ou réponse qui accepte l\'un ou l\'autre résultat pour faire passer une vérification : le job guardrails fait échouer la pull request.',
    'Shared shapes, once': 'Les formes partagées, une seule fois',
    'A shape two commands use is a definition in <span class="mono">CommonSchemaDefinitions.json</span>, which they refer to with <code>$ref</code>.':
        'Une forme qu\'utilisent deux commandes est une définition dans <span class="mono">CommonSchemaDefinitions.json</span>, à laquelle elles renvoient avec <code>$ref</code>.',
    'No success for nothing': 'Pas de succès pour rien',
    'When Archicad refuses or ignores a change, the command reads back and returns an error that says so.':
        'Quand Archicad refuse ou ignore une modification, la commande relit et renvoie une erreur qui le dit.',
    'Every Archicad version': 'Chaque version d\'Archicad',
    'Code that needs a newer API goes inside <code>#if ServerMainVers_…</code>, so the older versions still build.':
        'Le code qui demande une API plus récente va dans <code>#if ServerMainVers_…</code>, pour que les versions plus anciennes compilent toujours.',
    'The version main carries': 'La version que porte main',
    'Register a new command with the version in <span class="mono">tools/package_info.json</span>; the release corrects it when it needs to.':
        'Enregistrez une nouvelle commande avec la version de <span class="mono">tools/package_info.json</span> ; la publication la corrige si nécessaire.',
    'A line for the notes': 'Une ligne pour les notes',
    'End the commit with <span class="mono">Release-note:</span> or <span class="mono">Release-fix:</span> and one plain sentence for an architect.':
        'Terminez le commit par <span class="mono">Release-note:</span> ou <span class="mono">Release-fix:</span> et une phrase simple pour un architecte.',
    'No generated files': 'Pas de fichiers générés',
    'The command reference and the copies for AI assistants are written by the Monday release: leave them out.':
        'La référence des commandes et les copies pour les assistants IA sont écrites par la publication du lundi : laissez-les de côté.',

    // Your pull request
    'Your pull request': 'Votre pull request',
    'From pull request to <em>release.</em>': 'De la pull request à la <em>publication.</em>',
    'Most of it runs by itself, and a person decides what a machine cannot.':
        'L\'essentiel se fait tout seul, et une personne décide de ce qu\'une machine ne peut pas trancher.',
    '<b aria-hidden="true">1</b><strong>It is built</strong><span>For every Archicad version on Windows, and the oldest and newest on a Mac. A change only to docs, tests or examples skips the builds.</span>':
        '<b aria-hidden="true">1</b><strong>Elle est compilée</strong><span>Pour chaque version d\'Archicad sous Windows, et pour la plus ancienne et la plus récente sur Mac. Une modification qui ne touche que la documentation, les tests ou les exemples saute les compilations.</span>',
    '<b aria-hidden="true">2</b><strong>It is checked</strong><span>The examples, every check against the schemas of the commands it calls, the website\'s lists and the guardrails, all without Archicad.</span>':
        '<b aria-hidden="true">2</b><strong>Elle est contrôlée</strong><span>Les exemples, chaque vérification d\'après les schémas des commandes qu\'elle appelle, les listes du site et les guardrails, le tout sans Archicad.</span>',
    '<b aria-hidden="true">3</b><strong>Claude reviews it</strong><span>The review bot reads it against the repository\'s rules and sets the <span class="mono">claude-review</span> status. Answer a finding in a comment and it looks again.</span>':
        '<b aria-hidden="true">3</b><strong>Claude la relit</strong><span>Le bot de relecture la confronte aux règles du dépôt et définit le statut <span class="mono">claude-review</span>. Répondez à une remarque dans un commentaire et il la réexamine.</span>',
    '<b aria-hidden="true">4</b><strong>Testers run it in Archicad</strong><span>With the <span class="mono">needs-test</span> label, which a maintainer sets, testers\' runners install its build and run its checks and the existing checks it reaches.</span>':
        '<b aria-hidden="true">4</b><strong>Des testeurs la lancent dans Archicad</strong><span>Avec le label <span class="mono">needs-test</span>, qu\'un mainteneur pose, les test runners des testeurs installent sa compilation et lancent ses vérifications ainsi que les vérifications existantes qu\'elle touche.</span>',
    '<b aria-hidden="true">5</b><strong>It is merged</strong><span>Green builds, a passing review and a trusted tester\'s pass in the international Archicad: then auto-merge or a maintainer merges it.</span>':
        '<b aria-hidden="true">5</b><strong>Elle est fusionnée</strong><span>Des compilations au vert, une relecture favorable et un test réussi par un testeur de confiance dans l\'Archicad international : alors l\'auto-merge ou un mainteneur la fusionne.</span>',
    '<b aria-hidden="true">6</b><strong>It ships on Monday</strong><span>The weekly release puts your <span class="mono">Release-note:</span> line in its notes and thanks everyone whose pull request it carries.</span>':
        '<b aria-hidden="true">6</b><strong>Elle sort le lundi</strong><span>La publication hebdomadaire met votre ligne <span class="mono">Release-note:</span> dans ses notes et remercie chaque personne dont elle contient une pull request.</span>',
    'The bots\' comments are part of the process, not a verdict on you, and a person reads every pull request too. Ask in the pull request itself, or on <a href="https://discord.gg/NAnSennmpY">Discord</a>.':
        'Les commentaires des bots font partie du processus, ce n\'est pas un jugement sur vous, et une personne lit aussi chaque pull request. Posez vos questions dans la pull request elle-même, ou sur <a href="https://discord.gg/NAnSennmpY">Discord</a>.',

    // Words to know
    'Words to know': 'Vocabulaire',
    'Words you will <em>meet.</em>': 'Les mots que vous <em>croiserez.</em>',
    'The terms the code, the issues and this website use.':
        'Les termes qu\'utilisent le code, les issues et ce site.',
    'Add-On': 'Add-On',
    'A plug-in compiled for one Archicad version: <span class="mono">.apx</span> on Windows, <span class="mono">.bundle</span> on macOS.':
        'Un module compilé pour une version d\'Archicad : <span class="mono">.apx</span> sous Windows, <span class="mono">.bundle</span> sous macOS.',
    'DevKit': 'DevKit',
    'Graphisoft\'s C++ headers and libraries for add-ons, one per Archicad version.':
        'Les en-têtes et bibliothèques C++ de Graphisoft pour les add-ons, un par version d\'Archicad.',
    'JSON command': 'Commande JSON',
    'A named request with JSON parameters and a JSON answer, sent to Archicad\'s port.':
        'Une requête nommée avec des paramètres JSON et une réponse JSON, envoyée au port d\'Archicad.',
    'Schema': 'Schéma',
    'What a command accepts and returns; the command reference and the Python client are built from it.':
        'Ce qu\'une commande accepte et renvoie ; la référence des commandes et le client Python en sont tirés.',
    'Official command': 'Commande officielle',
    'Built into Archicad, named <span class="mono">API.…</span>, and there without Tapir.':
        'Intégrée à Archicad, nommée <span class="mono">API.…</span>, et présente sans Tapir.',
    'Tapir command': 'Commande Tapir',
    'There only with the add-on, and sent through <span class="mono">API.ExecuteAddOnCommand</span>.':
        'Présente seulement avec l\'add-on, et envoyée via <span class="mono">API.ExecuteAddOnCommand</span>.',
    'The Model Context Protocol, through which an AI app uses tools. The Tapir MCP server makes Tapir\'s commands into tools.':
        'Le Model Context Protocol, par lequel une application d\'IA utilise des outils. Le serveur MCP Tapir fait des commandes de Tapir des outils.',
    'Tapir\'s official Python client, which can also talk to several Archicads at once.':
        'Le client Python officiel de Tapir, qui peut aussi parler à plusieurs Archicad à la fois.',
    'uv and uvx': 'uv et uvx',
    'A Python launcher. The palette runs scripts with uv, and AI apps start the MCP server with uvx.':
        'Un lanceur Python. La palette lance les scripts avec uv, et les applications d\'IA démarrent le serveur MCP avec uvx.',
    'Palette': 'Palette',
    'Tapir\'s window in Archicad that lists scripts and runs them.':
        'La fenêtre de Tapir dans Archicad qui liste les scripts et les lance.',
    'Check': 'Vérification (check)',
    'A test of a command, in <span class="mono">archicad-addon/Test/checks/</span>, played in a real Archicad.':
        'Un test d\'une commande, dans <span class="mono">archicad-addon/Test/checks/</span>, rejoué dans un vrai Archicad.',
    'Test runner': 'Test runner',
    'A program testers run that installs a pull request\'s add-on in their Archicad and plays its checks.':
        'Un programme que lancent les testeurs, qui installe l\'add-on d\'une pull request dans leur Archicad et rejoue ses vérifications.',

    // Next step
    'Next step': 'Étape suivante',
    'Code': 'Code',
    'Read the code': 'Lire le code',
    'Start with AddOnMain.cpp and one of the command files, then pick an issue to work on.':
        'Commencez par AddOnMain.cpp et l\'un des fichiers de commandes, puis choisissez une issue sur laquelle travailler.',
    'Open the repository': 'Ouvrir le dépôt',
    'Read the contributing guide': 'Lire le guide de contribution',

    // The page description and the diagram's text alternative
    'An AI assistant through the Tapir MCP server, Grasshopper, and a Python script through multiconn_archicad all send JSON over HTTP to Archicad on port 19723. Archicad runs official commands on the open project itself, and hands Tapir commands to the Tapir Add-On, which reads and writes the project through Archicad\'s C++ API.':
        'Un assistant IA via le serveur MCP Tapir, Grasshopper, et un script Python via multiconn_archicad envoient tous du JSON sur HTTP à Archicad, sur le port 19723. Archicad exécute lui-même les commandes officielles sur le projet ouvert, et transmet les commandes Tapir à l\'Add-On Tapir, qui lit et écrit le projet par l\'API C++ d\'Archicad.',
});
