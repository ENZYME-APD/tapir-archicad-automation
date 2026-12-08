/* Français: the Tapir and AI page (ai/index.html). See ../README.md.
   The two prompts are translated too (an AI tool understands them in any language), the Python
   example stays as it is. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Tapir Archicad MCP server for Claude and ChatGPT | Tapir': 'Serveur MCP Tapir Archicad pour Claude et ChatGPT | Tapir',
    'The free Tapir Archicad MCP server: connect Claude, ChatGPT, Codex, Antigravity or a local model (LM Studio, Ollama) to Archicad through Tapir in four steps, with a prompt to start with and how to let an AI write a script.':
        'Le serveur MCP gratuit Tapir Archicad : connecter Claude, ChatGPT, Codex, Antigravity ou un modèle local (LM Studio, Ollama) à Archicad grâce à Tapir en quatre étapes, avec un prompt pour commencer et comment faire écrire un script à une IA.',
    '<a href="../">Tapir</a> / AI': '<a href="../">Tapir</a> / IA',
    'Tapir and <em>AI.</em>': 'Tapir et l\'<em>IA.</em>',
    'An AI assistant can read your Archicad project and change it through Tapir. You ask in plain words; it sends the commands to the Archicad running on your computer.':
        'Un assistant IA peut lire votre projet Archicad et le modifier grâce à Tapir. Vous demandez avec des mots simples ; il envoie les commandes à l\'Archicad ouvert sur votre ordinateur.',

    // Two ways
    'Two ways to <em>connect.</em>': 'Deux façons de se <em>connecter.</em>',
    'Both talk to the same Tapir commands on port 19723, on your own computer.':
        'Les deux utilisent les mêmes commandes Tapir sur le port 19723, sur votre propre ordinateur.',
    'While you chat': 'Pendant la conversation',
    'An MCP server': 'Un serveur MCP',
    'The AI tool calls Tapir\'s commands itself, while you chat. Works with apps that support the Model Context Protocol (MCP), such as Claude, Antigravity, Codex, and local models in LM Studio or Ollama.':
        'L\'outil d\'IA appelle lui-même les commandes de Tapir pendant que vous discutez. Fonctionne avec les applications qui prennent en charge le Model Context Protocol (MCP), comme Claude, Antigravity, Codex et les modèles locaux dans LM Studio ou Ollama.',
    'Set it up': 'L\'installer',
    'Any AI tool': 'Tout outil d\'IA',
    'A script the AI writes': 'Un script écrit par l\'IA',
    'Any AI tool can write a short Python script that sends Tapir commands. You read it, then run it from the Tapir palette or a terminal.':
        'Tout outil d\'IA peut écrire un court script Python qui envoie des commandes Tapir. Vous le lisez, puis vous le lancez depuis la palette Tapir ou un terminal.',
    'How it works': 'Comment ça marche',

    // Set up the MCP server
    'Set up the MCP server': 'Installer le serveur MCP',
    'Connect it in <em>four steps.</em>': 'Le connecter en <em>quatre étapes.</em>',
    'The steps use Claude; for Antigravity, Codex, local models and other apps, only step 2 changes (see below). There is nothing to program, and the first time takes about ten minutes.':
        'Les étapes utilisent Claude ; pour Antigravity, Codex, les modèles locaux et les autres applications, seule l\'étape 2 change (voir plus bas). Il n\'y a rien à programmer, et la première fois prend une dizaine de minutes.',
    'Check what you need': 'Vérifier ce qu\'il vous faut',
    '<strong>Archicad with Tapir:</strong> the Tapir Add-On loaded and a project open. Not yet? <a href="../start/#install">Install Tapir</a> first.':
        '<strong>Archicad avec Tapir :</strong> l\'Add-On Tapir chargé et un projet ouvert. Pas encore ? <a href="../start/#install">Installez Tapir</a> d\'abord.',
    '<strong>uv:</strong> the tool that downloads and starts the MCP server. If you have run a script from the Tapir palette, it is already installed. If not, run the line below for your system, in PowerShell on Windows or in Terminal on macOS, then close that window.':
        '<strong>uv :</strong> l\'outil qui télécharge et lance le serveur MCP. Si vous avez déjà lancé un script depuis la palette Tapir, il est déjà installé. Sinon, lancez la ligne ci-dessous pour votre système, dans PowerShell sous Windows ou dans le Terminal sous macOS, puis fermez cette fenêtre.',
    '<strong>An AI app that works with MCP:</strong> Claude Desktop, Claude Code, Antigravity, Cursor, VS Code and others.':
        '<strong>Une application d\'IA compatible MCP :</strong> Claude Desktop, Claude Code, Antigravity, Cursor, VS Code et d\'autres.',
    'Add Tapir to Claude': 'Ajouter Tapir à Claude',
    '<strong>Claude Desktop:</strong> open <em>Settings &gt; Developer</em> and click <em>Edit Config</em>. It shows the file <span class="mono">claude_desktop_config.json</span>; open it in a text editor.':
        '<strong>Claude Desktop :</strong> ouvrez <em>Settings &gt; Developer</em> et cliquez sur <em>Edit Config</em>. Cela affiche le fichier <span class="mono">claude_desktop_config.json</span> ; ouvrez-le dans un éditeur de texte.',
    'Paste this into the file and save it. If the file already lists other servers, keep them: add only the <span class="mono">ArchicadTapir</span> entry inside <span class="mono">mcpServers</span>, with a comma after the entry before it.':
        'Collez ceci dans le fichier et enregistrez-le. Si le fichier contient déjà d\'autres serveurs, gardez-les : ajoutez seulement l\'entrée <span class="mono">ArchicadTapir</span> dans <span class="mono">mcpServers</span>, avec une virgule après l\'entrée qui la précède.',
    '<strong>Claude Code:</strong> run this one line in a terminal instead of editing a file.':
        '<strong>Claude Code :</strong> au lieu de modifier un fichier, lancez cette seule ligne dans un terminal.',
    '<strong>Other apps</strong>, such as Antigravity, Codex, LM Studio, Ollama, Cursor or VS Code: see <a href="#other-apps">Other AI apps</a> below.':
        '<strong>Autres applications</strong>, comme Antigravity, Codex, LM Studio, Ollama, Cursor ou VS Code : voir <a href="#other-apps">Autres applications d\'IA</a> plus bas.',
    '<strong>Claude Desktop from the Microsoft Store</strong> does not read this file. Download <span class="mono">tapir-archicad.mcpb</span> from the server\'s <a href="https://github.com/SzamosiMate/tapir-archicad-MCP/releases/latest">latest release</a> and open it with Claude Desktop instead.':
        '<strong>Claude Desktop du Microsoft Store</strong> ne lit pas ce fichier. Téléchargez plutôt <span class="mono">tapir-archicad.mcpb</span> depuis la <a href="https://github.com/SzamosiMate/tapir-archicad-MCP/releases/latest">dernière version</a> du serveur et ouvrez-le avec Claude Desktop.',
    'Restart the app': 'Redémarrer l\'application',
    'Quit the app completely and open it again: closing its window is not enough. On Windows, right-click the Claude icon next to the clock and choose <em>Quit</em>. The first start takes a minute while uv downloads the server.':
        'Quittez complètement l\'application et rouvrez-la : fermer sa fenêtre ne suffit pas. Sous Windows, faites un clic droit sur l\'icône de Claude près de l\'horloge et choisissez <em>Quit</em>. Le premier démarrage prend une minute, le temps que uv télécharge le serveur.',
    'Ask a first question': 'Poser une première question',
    'With a project open in Archicad, start a new chat and ask the question below. The AI asks before it uses a Tapir tool; allow it. It answers with the open Archicad and its project name. Then try the <a href="#prompt">prompt to start with</a>.':
        'Avec un projet ouvert dans Archicad, ouvrez une nouvelle conversation et posez la question ci-dessous. L\'IA demande avant d\'utiliser un outil Tapir ; autorisez-le. Elle répond avec l\'Archicad ouvert et le nom de son projet. Essayez ensuite le <a href="#prompt">prompt pour commencer</a>.',
    'a first test': 'un premier test',
    'What Archicad projects do I have open?': 'Quels projets Archicad ai-je ouverts ?',
    'Problems and fixes': 'Problèmes et solutions',
    'What you see': 'Ce que vous voyez',
    'What to do': 'Que faire',
    'The app cannot find <code>uvx</code>, or Tapir is not in its list of servers':
        'L\'application ne trouve pas <code>uvx</code>, ou Tapir n\'est pas dans sa liste de serveurs',
    'An app started from the Start menu or the Dock may not find uv. Run <code>where uvx</code> (Windows) or <code>which uvx</code> (macOS) in a terminal and put the path it prints in place of <code>"uvx"</code>, for example <code>"C:\\\\Users\\\\you\\\\.local\\\\bin\\\\uvx.exe"</code>. In the file, write each backslash twice. Then restart the app.':
        'Une application lancée depuis le menu Démarrer ou le Dock peut ne pas trouver uv. Lancez <code>where uvx</code> (Windows) ou <code>which uvx</code> (macOS) dans un terminal et mettez le chemin affiché à la place de <code>"uvx"</code>, par exemple <code>"C:\\\\Users\\\\you\\\\.local\\\\bin\\\\uvx.exe"</code>. Dans le fichier, écrivez chaque barre oblique inverse deux fois. Puis redémarrez l\'application.',
    'The app reports an error in the settings file':
        'L\'application signale une erreur dans le fichier de réglages',
    'A comma or bracket is missing or one too many. Every server entry but the last ends with a comma, and every <code>{</code> has its <code>}</code>. Compare the file with the text in step 2.':
        'Il manque une virgule ou un crochet, ou il y en a un de trop. Chaque entrée de serveur sauf la dernière finit par une virgule, et chaque <code>{</code> a sa <code>}</code>. Comparez le fichier avec le texte de l\'étape 2.',
    'The AI finds no Archicad': 'L\'IA ne trouve aucun Archicad',
    'Open a project in Archicad, and check that Tapir is loaded: it is listed in <em>Options &gt; Add-On Manager</em>. An Archicad without Tapir is reported as unavailable.':
        'Ouvrez un projet dans Archicad et vérifiez que Tapir est chargé : il figure dans <em>Options &gt; Gestionnaire d\'Add-On</em>. Un Archicad sans Tapir est signalé comme indisponible.',
    'Something else': 'Autre chose',
    'The server writes a log to the folder <code>.tapir_mcp/logs</code> in your home folder. <a href="https://discord.gg/NAnSennmpY">Ask on Discord</a> with its last lines.':
        'Le serveur écrit un journal dans le dossier <code>.tapir_mcp/logs</code> de votre dossier personnel. <a href="https://discord.gg/NAnSennmpY">Demandez sur Discord</a> avec ses dernières lignes.',

    // Other AI apps
    'Antigravity, OpenAI and local models': 'Antigravity, OpenAI et modèles locaux',
    'Other AI <em>apps.</em>': 'Autres applications <em>d\'IA.</em>',
    'Steps 1, 3 and 4 above stay the same for every app; only where you add Tapir in step 2 changes.':
        'Les étapes 1, 3 et 4 ci-dessus restent les mêmes pour toute application ; seul l\'endroit où vous ajoutez Tapir à l\'étape 2 change.',
    'OpenAI: Codex and ChatGPT': 'OpenAI : Codex et ChatGPT',
    '<strong>Codex</strong>, OpenAI\'s agent, starts the Tapir server on your computer: its app, the <span class="mono">codex</span> command and its editor extension all read the same settings file, <span class="mono">~/.codex/config.toml</span>. Run the command in the first box once in a terminal, or paste the second box into that file.':
        '<strong>Codex</strong>, l\'agent d\'OpenAI, lance le serveur Tapir sur votre ordinateur : son application, la commande <span class="mono">codex</span> et son extension d\'éditeur lisent toutes le même fichier de réglages, <span class="mono">~/.codex/config.toml</span>. Lancez une fois la commande du premier cadre dans un terminal, ou collez le second cadre dans ce fichier.',
    '<strong>Chats in ChatGPT</strong> reach only MCP servers on the internet, not the one on your computer. There, let ChatGPT <a href="../ai/#scripts">write a script</a> instead.':
        '<strong>Les conversations dans ChatGPT</strong> n\'atteignent que des serveurs MCP sur Internet, pas celui de votre ordinateur. Là, faites plutôt <a href="../ai/#scripts">écrire un script</a> à ChatGPT.',
    'Google: Antigravity': 'Google : Antigravity',
    'In <strong>Antigravity</strong>\'s Agent panel, click <em>…</em> at the top, then <em>MCP Servers</em>, <em>Manage MCP Servers</em> and <em>View raw config</em>. It opens the file <span class="mono">mcp_config.json</span>: paste the text in the box (the same as in step 2) and save. If the file already lists other servers, keep them, as in step 2.':
        'Dans le panneau Agent d\'<strong>Antigravity</strong>, cliquez sur <em>…</em> en haut, puis sur <em>MCP Servers</em>, <em>Manage MCP Servers</em> et <em>View raw config</em>. Cela ouvre le fichier <span class="mono">mcp_config.json</span> : collez le texte du cadre (le même qu\'à l\'étape 2) et enregistrez. Si le fichier contient déjà d\'autres serveurs, gardez-les, comme à l\'étape 2.',
    'Local models: LM Studio': 'Modèles locaux : LM Studio',
    'With a local model, the AI runs on your own computer, so what it reads from your project stays there. <strong>LM Studio</strong> downloads open models and chats with them in one app, and connects to MCP servers from version 0.3.17.':
        'Avec un modèle local, l\'IA tourne sur votre propre ordinateur : ce qu\'elle lit de votre projet y reste. <strong>LM Studio</strong> télécharge des modèles ouverts et discute avec eux dans une seule application ; il se connecte aux serveurs MCP depuis la version 0.3.17.',
    'Open the <em>Program</em> tab in the right sidebar, click <em>Install &gt; Edit mcp.json</em>, paste the text in the box (the same as in step 2) and save. LM Studio shows each Tapir call and waits for you to allow it.':
        'Ouvrez l\'onglet <em>Program</em> dans la barre latérale de droite, cliquez sur <em>Install &gt; Edit mcp.json</em>, collez le texte du cadre (le même qu\'à l\'étape 2) et enregistrez. LM Studio montre chaque appel à Tapir et attend que vous l\'autorisiez.',
    'Local models: Ollama': 'Modèles locaux : Ollama',
    '<strong>Ollama</strong> runs the model but does not connect to MCP servers itself. Its <span class="mono">ollama launch</span> command starts Claude Code or Codex on a local model instead, and they connect to Tapir: add Tapir to Claude Code once, then start it through Ollama. For Codex, add Tapir as above and run <span class="mono">ollama launch codex</span>.':
        '<strong>Ollama</strong> fait tourner le modèle mais ne se connecte pas lui-même aux serveurs MCP. Sa commande <span class="mono">ollama launch</span> lance plutôt Claude Code ou Codex sur un modèle local, et eux se connectent à Tapir : ajoutez Tapir une fois à Claude Code, puis lancez-le via Ollama. Pour Codex, ajoutez Tapir comme ci-dessus et lancez <span class="mono">ollama launch codex</span>.',
    'Set the context length to at least 64000 tokens in Ollama\'s settings; with less, the agent loses track of the task.':
        'Réglez la longueur de contexte sur au moins 64000 tokens dans les réglages d\'Ollama ; en dessous, l\'agent perd le fil de la tâche.',
    'Local models: Open WebUI': 'Modèles locaux : Open WebUI',
    '<strong>Open WebUI</strong>, a chat page often used with Ollama, connects to MCP servers over HTTP only, from version 0.6.31. Start the Tapir server with the command in the box and keep that terminal open. Then, in Open WebUI\'s admin settings, add a server of the type <em>MCP (Streamable HTTP)</em> with the address <span class="mono">http://127.0.0.1:8000/mcp</span>. When Open WebUI runs in Docker, use <span class="mono">http://host.docker.internal:8000/mcp</span>.':
        '<strong>Open WebUI</strong>, une page de discussion souvent utilisée avec Ollama, ne se connecte aux serveurs MCP qu\'en HTTP, depuis la version 0.6.31. Lancez le serveur Tapir avec la commande du cadre et laissez ce terminal ouvert. Puis, dans les réglages d\'administration d\'Open WebUI, ajoutez un serveur de type <em>MCP (Streamable HTTP)</em> avec l\'adresse <span class="mono">http://127.0.0.1:8000/mcp</span>. Si Open WebUI tourne dans Docker, utilisez <span class="mono">http://host.docker.internal:8000/mcp</span>.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Which local model</strong> Choose a model that supports tools: ollama.com marks them <em>tools</em>. Small models often call Tapir\'s tools wrongly or not at all; models of about 20B parameters and more, such as gpt-oss:20b or qwen3, are far more reliable, and need a computer with enough memory for them.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Quel modèle local</strong> Choisissez un modèle qui prend en charge les outils : ollama.com les marque <em>tools</em>. Les petits modèles appellent souvent mal les outils de Tapir, ou pas du tout ; les modèles d\'environ 20B paramètres et plus, comme gpt-oss:20b ou qwen3, sont bien plus fiables, et demandent un ordinateur avec assez de mémoire.',
    'More apps': 'Autres applications',
    'App': 'Application',
    'Where to add Tapir': 'Où ajouter Tapir',
    'The text of step 2, in the file <code>~/.cursor/mcp.json</code>.':
        'Le texte de l\'étape 2, dans le fichier <code>~/.cursor/mcp.json</code>.',
    'The <code>mcpServers</code> part of step 2, in the file <code>~/.gemini/settings.json</code>, next to the settings already in it.':
        'La partie <code>mcpServers</code> de l\'étape 2, dans le fichier <code>~/.gemini/settings.json</code>, à côté des réglages qui s\'y trouvent déjà.',
    'The command <em>MCP: Add Server</em>, type <em>stdio</em>, with the command <code>uvx --from tapir-archicad-mcp archicad-server</code>. In VS Code\'s own <code>mcp.json</code> the key is <code>servers</code>, not <code>mcpServers</code>.':
        'La commande <em>MCP: Add Server</em>, type <em>stdio</em>, avec la commande <code>uvx --from tapir-archicad-mcp archicad-server</code>. Dans le <code>mcp.json</code> propre à VS Code, la clé est <code>servers</code>, pas <code>mcpServers</code>.',
    'Goose, Cline, Continue and others': 'Goose, Cline, Continue et d\'autres',
    'A server in the app\'s MCP settings with the command <code>uvx</code> and the arguments <code>--from tapir-archicad-mcp archicad-server</code>.':
        'Un serveur dans les réglages MCP de l\'application, avec la commande <code>uvx</code> et les arguments <code>--from tapir-archicad-mcp archicad-server</code>.',

    // MCP servers
    'MCP servers': 'Serveurs MCP',
    'Tapir MCP <em>servers.</em>': 'Serveurs MCP <em>pour Tapir.</em>',
    'These are community projects, not part of Tapir. The steps above use tapir-archicad-MCP; a fork\'s README says how to set it up and what it does differently.':
        'Ce sont des projets de la communauté, qui ne font pas partie de Tapir. Les étapes ci-dessus utilisent tapir-archicad-MCP ; le README d\'un fork dit comment l\'installer et ce qu\'il fait autrement.',
    'By SzamosiMate': 'Par SzamosiMate',
    'The MCP server for Tapir that the others started from. It is also published on PyPI as the <span class="mono">tapir-archicad-mcp</span> package.':
        'Le serveur MCP pour Tapir dont les autres sont partis. Il est aussi publié sur PyPI sous le nom de paquet <span class="mono">tapir-archicad-mcp</span>.',
    'Its repository': 'Son dépôt',
    'The package on PyPI': 'Le paquet sur PyPI',
    'By the community': 'Par la communauté',
    'Its forks': 'Ses forks',
    'Versions of it that others changed and published. Check when each was last updated.':
        'Des versions que d\'autres ont modifiées et publiées. Vérifiez la date de dernière mise à jour de chacune.',
    'See the forks': 'Voir les forks',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Careful</strong> An MCP server can change your model. Try it on a copy of your project first, and read what the AI is about to do before you allow it.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> Attention</strong> Un serveur MCP peut modifier votre maquette. Essayez-le d\'abord sur une copie de votre projet, et lisez ce que l\'IA s\'apprête à faire avant de l\'autoriser.',

    // A prompt to start with
    'A prompt to start with': 'Un prompt pour commencer',
    'Start by <em>reading.</em>': 'Commencez par <em>lire.</em>',
    'Open a project in Archicad, with the Tapir Add-On loaded, and give your AI tool this prompt. It only reads, so it is safe to try on any project.':
        'Ouvrez un projet dans Archicad, avec l\'Add-On Tapir chargé, et donnez ce prompt à votre outil d\'IA. Il ne fait que lire : vous pouvez l\'essayer sans risque sur n\'importe quel projet.',
    'When the answer looks right, ask for a change in the same plain words, and say exactly which elements it may change: "Set the property X to Y on the selected walls only."':
        'Quand la réponse semble juste, demandez une modification avec les mêmes mots simples, en précisant quels éléments elle peut modifier : « Mets la propriété X à Y uniquement sur les murs sélectionnés. »',
    'read only': 'lecture seule',
    'Use Tapir to look at the Archicad project I have open. Do not change anything; only read. 1. List the stories with their names and levels. 2. Count the walls, slabs, columns, doors and windows on each story. 3. Show the result as one table, one row per story. Tell me which Tapir commands you used.':
        'Utilise Tapir pour examiner le projet Archicad que j\'ai ouvert.\nNe modifie rien ; lis seulement.\n1. Liste les étages avec leurs noms et leurs niveaux.\n2. Compte les murs, dalles, poteaux, portes et fenêtres de chaque étage.\n3. Présente le résultat dans un seul tableau, une ligne par étage.\nDis-moi quelles commandes Tapir tu as utilisées.',

    // Check the names first
    'Check the names first': 'Vérifier d’abord les noms',
    'Check names, <em>don\'t guess.</em>': 'Vérifier les noms, <em>ne pas deviner.</em>',
    'Your words rarely match the names in the project: "fire rating" may be a property called <span class="mono">FireRating</span> in one template and <span class="mono">Feuerwiderstand</span> in another, and "level 2" may be the story "02 First Floor". An AI that guesses the name still gets an answer, only a wrong one: no values found, so "no doors have a fire rating".':
        'Vos mots correspondent rarement aux noms du projet : « résistance au feu » peut être une propriété appelée <span class="mono">FireRating</span> dans un gabarit et <span class="mono">Feuerwiderstand</span> dans un autre, et « niveau 2 » peut être l’étage « 02 First Floor ». Une IA qui devine le nom obtient quand même une réponse, mais fausse : aucune valeur trouvée, donc « aucune porte n’a de résistance au feu ».',
    '<b aria-hidden="true">1</b><strong>Look the words up first</strong><span>Before a command whose parameters come from your words (a story, property, classification, layer, building material, composite, surface, zone category or element type), the AI sends those words to <a href="../archicad-addon/#ResolveNames">ResolveNames</a>, with the kind of each when it knows it. It only reads.</span>':
        '<b aria-hidden="true">1</b><strong>Chercher d’abord les mots</strong><span>Avant une commande dont les paramètres viennent de vos mots (un étage, une propriété, une classification, un calque, un matériau de construction, un composite, une surface, une catégorie de zone ou un type d’élément), l’IA envoie ces mots à <a href="../archicad-addon/#ResolveNames">ResolveNames</a>, avec le type de chacun quand elle le connaît. Cette commande ne fait que lire.</span>',
    '<b aria-hidden="true">2</b><strong>Use what it returns</strong><span><span class="mono">found</span>: the item named exactly so, with the ids the other commands take (story index, attribute id, elementType, propertyId, classification ids). <span class="mono">closeMatches</span>: only similar names, best first; the AI asks you which one you meant instead of picking one itself.</span>':
        '<b aria-hidden="true">2</b><strong>Utiliser ce qu’elle renvoie</strong><span><span class="mono">found</span> : l’élément qui porte exactement ce nom, avec les identifiants que prennent les autres commandes (index d’étage, id d’attribut, elementType, propertyId, ids de classification). <span class="mono">closeMatches</span> : seulement des noms proches, les meilleurs d’abord ; l’IA vous demande lequel vous vouliez dire au lieu d’en choisir un elle-même.</span>',
    '<b aria-hidden="true">3</b><strong>Say "not in this project"</strong><span><span class="mono">notFound</span>: nothing in the project is close, so the project has no such item. The AI says "this project has no X" instead of guessing a name or reporting an empty result as the answer.</span>':
        '<b aria-hidden="true">3</b><strong>Dire « pas dans ce projet »</strong><span><span class="mono">notFound</span> : rien dans le projet n’en est proche, le projet n’a donc pas cet élément. L’IA dit « ce projet n’a pas de X » au lieu de deviner un nom ou de donner un résultat vide comme réponse.</span>',
    'Add these lines to your prompt, or to the instructions of your MCP server, so the AI checks the names every time. They work the same when the AI writes a script: the script sends <span class="mono">ResolveNames</span> first and stops with a message on <span class="mono">notFound</span>.':
        'Ajoutez ces lignes à votre prompt, ou aux instructions de votre serveur MCP, pour que l’IA vérifie les noms à chaque fois. Elles fonctionnent de la même façon quand l’IA écrit un script : le script envoie d’abord <span class="mono">ResolveNames</span> et s’arrête avec un message sur <span class="mono">notFound</span>.',
    'Before a change, ask for a preview. The commands that delete or replace, such as <a href="../archicad-addon/#DeleteElements">DeleteElements</a>, <a href="../archicad-addon/#DeleteAttributes">DeleteAttributes</a> and <a href="../archicad-addon/#DeleteAndReplaceAttributes">DeleteAndReplaceAttributes</a>, take <span class="mono">"dryRun": true</span>: nothing changes, and the response lists what would. The command reference says which commands have it.':
        'Avant une modification, demandez un aperçu. Les commandes qui suppriment ou remplacent, comme <a href="../archicad-addon/#DeleteElements">DeleteElements</a>, <a href="../archicad-addon/#DeleteAttributes">DeleteAttributes</a> et <a href="../archicad-addon/#DeleteAndReplaceAttributes">DeleteAndReplaceAttributes</a>, acceptent <span class="mono">"dryRun": true</span> : rien ne change, et la réponse liste ce qui changerait. La référence des commandes indique lesquelles l’acceptent.',
    'add to any request': 'à ajouter à toute demande',
    'Before you use a name taken from my words (a story, property, classification, layer, building material, composite, surface, zone category or element type), check it with the Tapir command ResolveNames. - found: use the ids it returns. - closeMatches: ask me which one I mean. - notFound: tell me this project has no such item. Never guess a name. Before a command that deletes or replaces, run it with "dryRun": true if it has that input, and show me what it would change.':
        'Avant d\'utiliser un nom tiré de mes mots (un étage,\nune propriété, une classification, un calque, un matériau\nde construction, un composite, une surface, une catégorie\nde zone ou un type d\'élément), vérifie-le avec la commande\nTapir ResolveNames.\n- found : utilise les ids qu\'elle renvoie.\n- closeMatches : demande-moi lequel je veux dire.\n- notFound : dis-moi que ce projet n\'a pas cet élément.\n  Ne devine jamais un nom.\nAvant une commande qui supprime ou remplace, lance-la avec\n"dryRun": true si elle a cette entrée, et montre-moi ce\nqu\'elle changerait.',

    // When the AI writes a script
    'When the AI writes a script': 'Quand l\'IA écrit un script',
    'Describe it, <em>run it.</em>': 'Décrivez-le, <em>lancez-le.</em>',
    'Without an MCP server, describe the task, give the AI the command list, and run the script it writes.':
        'Sans serveur MCP, décrivez la tâche, donnez à l\'IA la liste des commandes et lancez le script qu\'elle écrit.',
    '<b aria-hidden="true">1</b><strong>Describe what you want</strong><span>For example: "Extract all composite exterior walls on level 2 and calculate their net volume."</span>':
        '<b aria-hidden="true">1</b><strong>Décrivez ce que vous voulez</strong><span>Par exemple : « Extrais tous les murs extérieurs composites du niveau 2 et calcule leur volume net. »</span>',
    '<b aria-hidden="true">2</b><strong>Share the command list</strong><span>Give the AI the <a href="../archicad-addon/">command reference</a> and the working example below. Ask for Python\'s standard library only, on port 19723.</span>':
        '<b aria-hidden="true">2</b><strong>Partagez la liste des commandes</strong><span>Donnez à l\'IA la <a href="../archicad-addon/">référence des commandes</a> et l\'exemple fonctionnel ci-dessous. Demandez uniquement la bibliothèque standard de Python, sur le port 19723.</span>',
    '<b aria-hidden="true">3</b><strong>Read it, then run it</strong><span>Read the script before you run it, from the Tapir palette or a terminal. Try one that changes the model on a copy of your project first.</span>':
        '<b aria-hidden="true">3</b><strong>Lisez-le, puis lancez-le</strong><span>Lisez le script avant de le lancer, depuis la palette Tapir ou un terminal. Essayez d\'abord sur une copie de votre projet un script qui modifie la maquette.</span>',
    'for Claude or any AI tool': 'pour Claude ou tout outil d\'IA',
    'Write a Python script that uses only the standard library and sends Tapir commands to Archicad on http://127.0.0.1:19723, like the example I attach. Use the Tapir command reference I attach. Extract all composite exterior walls on level 2 and calculate their net volume. Only read the model; change nothing.':
        'Écris un script Python qui n\'utilise que la\nbibliothèque standard et envoie des commandes Tapir\nà Archicad sur http://127.0.0.1:19723, comme\nl\'exemple joint.\nUtilise la référence des commandes Tapir jointe.\n\nExtrais tous les murs extérieurs composites du\nniveau 2 et calcule leur volume net.\n\nLis seulement la maquette ; ne modifie rien.',

    // Next step
    'Next step': 'Étape suivante',
    'Install Tapir': 'Installer Tapir',
    'Install Tapir, then give your AI tool the prompt above.': 'Installez Tapir, puis donnez le prompt ci-dessus à votre outil d\'IA.',
    'Get started': 'Démarrer',
    'The command reference': 'La référence des commandes',
    'The list to give the AI: every command with its schema.': 'La liste à donner à l\'IA : chaque commande avec son schéma.',
    'Open the reference': 'Ouvrir la référence',
    'Show what you built': 'Montrez ce que vous avez fait',
    'Ask about MCP servers and share your prompts.': 'Posez vos questions sur les serveurs MCP et partagez vos prompts.',
    'Join Discord': 'Rejoindre Discord',

    // The drawn chat, and the folded commands and example
    'Ask in plain <em>words.</em>':
        'Demandez avec <em>vos mots.</em>',
    'You write what you want to know or change. The assistant asks Archicad through Tapir, shows you what it found, and asks before it changes anything.':
        'Vous écrivez ce que vous voulez savoir ou modifier. L\'assistant interroge Archicad par Tapir, vous montre ce qu\'il a trouvé et vous demande avant de modifier quoi que ce soit.',
    'AI assistant':
        'Assistant IA',
    'Which doors on the ground floor have no fire rating?':
        'Quelles portes du rez-de-chaussée n\'ont pas de degré coupe-feu ?',
    'Tapir: read the doors of the Ground Floor':
        'Tapir : lire les portes du rez-de-chaussée',
    'Allowed':
        'Autorisé',
    '4 of the 6 doors have no fire rating: D02, D03, D05 and D06. I have selected them in Archicad. Shall I set their fire rating to 30 minutes?':
        '4 des 6 portes n\'ont pas de degré coupe-feu : D02, D03, D05 et D06. Je les ai sélectionnées dans Archicad. Dois-je leur donner un degré coupe-feu de 30 minutes ?',
    'Yes, all four.':
        'Oui, aux quatre.',
    'Tapir: change the fire rating of 4 doors':
        'Tapir : modifier le degré coupe-feu de 4 portes',
    'Done: D02, D03, D05 and D06 now have a fire rating of 30 minutes.':
        'C\'est fait : D02, D03, D05 et D06 ont maintenant un degré coupe-feu de 30 minutes.',
    'The ground floor plan with the four doors the assistant found marked: D02, D03, D05 and D06':
        'Le plan du rez-de-chaussée, avec les quatre portes trouvées par l\'assistant marquées : D02, D03, D05 et D06',
    'A drawn example. Your assistant\'s words will differ, but it works the same way: it reads first, and you allow each step.':
        'Un exemple dessiné. Votre assistant formulera autrement, mais il procède de la même façon : il lit d\'abord, et vous autorisez chaque étape.',
    'Two ways to connect':
        'Deux façons de se connecter',
    'No uv yet? The line that installs it':
        'Pas encore uv ? La ligne qui l\'installe',
    'Show the line for Claude Code':
        'Afficher la ligne pour Claude Code',
    'Show the working example to give the AI':
        'Afficher l\'exemple fonctionnel à donner à l\'IA',
    // Where each box goes
    'Paste into': 'Coller dans',
    'Or paste into': 'Ou coller dans',
    'Run once in a terminal': 'Exécuter une fois dans un terminal',
    'Run in a terminal, each time': 'Exécuter dans un terminal, à chaque fois',
    'Run in a terminal and keep it open': 'Exécuter dans un terminal et le laisser ouvert',
    // The chat's plan: the room names of the home page's plan
    'Studio': 'Atelier',
    'Office': 'Bureau',
    'Meeting': 'Réunion',
    'WC': 'WC',
    'Store': 'Stock',
    'Kitchen': 'Cuisine',
    'Corridor': 'Couloir',
    // What to do with each code box
    'Run in PowerShell': 'Exécuter dans PowerShell',
    'Run in Terminal': 'Exécuter dans le Terminal',
    'Type in a new chat': 'Saisir dans une nouvelle conversation',
    'Type in the chat': 'Saisir dans la conversation',
    'Add to your message in the chat': 'Ajouter à votre message dans la conversation',
    'Attach to your message, as tapir_example.py': 'Joindre à votre message, sous le nom tapir_example.py',

    // Graphisoft's own AI (Archicad 30): the comparison with Tapir
    'Graphisoft’s own AI': 'L\'IA de Graphisoft',
    'Graphisoft’s own <em>AI.</em>': 'L\'IA de <em>Graphisoft.</em>',
    'Archicad 30 brings Graphisoft’s own MCP support, in beta: an AI Assistant inside Archicad, and a server that desktop AI apps connect to. It works next to Tapir, not instead of it.':
        'Archicad 30 apporte la prise en charge MCP de Graphisoft, en bêta : un AI Assistant dans Archicad, et un serveur auquel se connectent les applications d\'IA de bureau. Elle fonctionne à côté de Tapir, pas à sa place.',
    'Graphisoft’s Archicad MCP and Tapir': 'Archicad MCP de Graphisoft et Tapir',
    'Topic': 'Sujet',
    'Graphisoft’s Archicad MCP (Beta)': 'Archicad MCP de Graphisoft (bêta)',
    'Tapir with an MCP server': 'Tapir avec un serveur MCP',
    'Archicad versions': 'Versions d\'Archicad',
    'What it costs': 'Ce que ça coûte',
    'An Archicad Collaborate or Max subscription, and AI credits':
        'Un abonnement Archicad Collaborate ou Max, et des crédits IA',
    'Free and open source: no plan or credits needed': 'Gratuit et open source : ni abonnement ni crédits',
    'AI apps': 'Applications d\'IA',
    'Archicad’s own AI Assistant, or Claude Desktop, Cursor and other MCP apps, or a local model':
        'L\'AI Assistant d\'Archicad, ou Claude Desktop, Cursor et d\'autres applications MCP, ou un modèle local',
    'Claude, Codex, Antigravity, Cursor and other MCP apps, or a local model':
        'Claude, Codex, Antigravity, Cursor et d\'autres applications MCP, ou un modèle local',
    'What the AI can do': 'Ce que l\'IA peut faire',
    'Read elements, and change their properties, parameters and attributes after a preview. Graphisoft lists door, window and object parameters among its limits.':
        'Lire les éléments, et modifier leurs propriétés, paramètres et attributs après un aperçu. Graphisoft cite les paramètres des portes, fenêtres et objets parmi ses limites.',
    'More than 800 commands: create walls, slabs, zones and objects, change element settings, properties and classifications, and work with views, layouts and issues.':
        'Plus de 800 commandes : créer des murs, dalles, zones et objets, modifier les réglages, propriétés et classifications des éléments, et travailler avec les vues, mises en page et issues.',
    'Status': 'Statut',
    'Beta': 'Bêta',
    'A new release every week': 'Une nouvelle version chaque semaine',
    '<strong>Use both.</strong> An AI app can connect to Graphisoft’s server and a Tapir MCP server at the same time, and use whichever has the command it needs.':
        '<strong>Utilisez les deux.</strong> Une application d\'IA peut se connecter en même temps au serveur de Graphisoft et à un serveur MCP pour Tapir, et utiliser celui qui a la commande voulue.',
    'From Graphisoft’s <a href="https://www.graphisoft.com/en-us/plans-and-products/ai-solutions/">AI Solutions</a> page and the <a href="https://help.graphisoft.com/AC/30/INT/Topics/001_GettingHelp/AI_Assistant/ManageElementsMCP.html">Archicad 30 help</a>, December 2026. Both are in beta and may change.':
        'D\'après la page <a href="https://www.graphisoft.com/en-us/plans-and-products/ai-solutions/">AI Solutions</a> de Graphisoft et l\'<a href="https://help.graphisoft.com/AC/30/INT/Topics/001_GettingHelp/AI_Assistant/ManageElementsMCP.html">aide d\'Archicad 30</a>, décembre 2026. Les deux sont en bêta et peuvent changer.',
    'Discord': 'Discord',
    'Every Archicad version Tapir supports': 'Toutes les versions d\'Archicad que Tapir prend en charge',
    'AI in Archicad: MCP server or AI-written scripts | Tapir': 'L\'IA dans Archicad : serveur MCP ou scripts écrits par l\'IA | Tapir',
    'Ask the AI to check the names it takes from your words before it uses them: <a href="../mcp/#names">check names, don\'t guess</a> works for scripts too.': 'Demandez à l\'IA de vérifier les noms tirés de vos mots avant de les utiliser : <a href="../mcp/#names">vérifier les noms, ne pas deviner</a> vaut aussi pour les scripts.',
    'Two ways to use Claude, ChatGPT or a local model with Archicad through Tapir: the Tapir Archicad MCP server, which the AI uses while you chat, or a Python script the AI writes and you run.': 'Deux façons d\'utiliser Claude, ChatGPT ou un modèle local avec Archicad grâce à Tapir : le serveur MCP Tapir Archicad, que l\'IA utilise pendant que vous discutez, ou un script Python que l\'IA écrit et que vous lancez.'
});
