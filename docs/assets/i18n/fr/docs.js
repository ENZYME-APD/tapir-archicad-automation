/* Français: the Docs page (docs/index.html). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad automation docs | Tapir': 'Documentation de l\'automatisation d\'Archicad | Tapir',
    '<a href="../">Tapir</a> / Docs': '<a href="../">Tapir</a> / Docs',

    // References
    'Tapir commands': 'Commandes Tapir',
    'Search by name, filter by the version a command came in, and open any command for its input and output schema and a Python example.':
        'Cherchez par nom, filtrez par la version d\'apparition d\'une commande, et ouvrez n\'importe quelle commande pour voir ses schémas d\'entrée et de sortie et un exemple Python.',
    'Open the reference': 'Ouvrir la référence',

    // How it works
    'How it works': 'Comment ça marche',
    'How it <em>works.</em>': 'Comment ça <em>marche.</em>',
    'Tapir is an Archicad add-on that turns native API functions into a stateless JSON server on port 19723. Anything that can send an HTTP request can drive Archicad.':
        'Tapir est un add-on Archicad qui transforme les fonctions natives de l\'API en un serveur JSON sans état sur le port 19723. Tout ce qui peut envoyer une requête HTTP peut piloter Archicad.',
    'Grasshopper, Python scripts and AI tools send JSON over HTTP to the Tapir Add-On, which calls Archicad\'s C++ API on the BIM model.':
        'Grasshopper, les scripts Python et les outils d\'IA envoient du JSON par HTTP à l\'add-on Tapir, qui appelle l\'API C++ d\'Archicad sur la maquette BIM.',
    '<strong>Grasshopper</strong><span>The tapir components</span>': '<strong>Grasshopper</strong><span>Les composants tapir</span>',
    '<strong>Python scripts</strong><span>The palette, or your own</span>': '<strong>Scripts Python</strong><span>Ceux de la palette, ou les vôtres</span>',
    '<strong>AI and MCP</strong><span>Assistants and MCP servers</span>': '<strong>IA et MCP</strong><span>Assistants et serveurs MCP</span>',
    '↓ JSON over HTTP ↓': '↓ JSON par HTTP ↓',
    '<strong>Tapir Add-On</strong><span>A stateless JSON layer: one command per request</span>':
        '<strong>Add-on Tapir</strong><span>Une couche JSON sans état : une commande par requête</span>',
    '<strong>Archicad</strong><span>The BIM model and its C++ API</span>': '<strong>Archicad</strong><span>La maquette BIM et son API C++</span>',

    // Anatomy of a call
    'Anatomy of a call': 'Anatomie d\'un appel',
    'Every Tapir command is sent the same way; only <code>commandName</code> and <code>addOnCommandParameters</code> change. <a href="../start/#python">Your first Python script</a>':
        'Chaque commande Tapir s\'envoie de la même façon ; seuls <code>commandName</code> et <code>addOnCommandParameters</code> changent. <a href="../start/#python">Votre premier script Python</a>',

    'Get started': 'Démarrer',

    // The page head, Learn, References, Coverage and limits, Next step
    'The <em>docs.</em>': 'La <em>documentation.</em>',
    'Guides to learn Tapir, references to look things up, and what Tapir covers of the Archicad API.':
        'Des guides pour apprendre Tapir, des références pour chercher une information, et ce que Tapir couvre de l\'API d\'Archicad.',
    'Learn it <em>step by step.</em>': 'Apprendre <em>pas à pas.</em>',
    'New to Tapir? Each guide goes from installing to a result in Archicad.':
        'Nouveau sur Tapir ? Chaque guide va de l\'installation à un résultat dans Archicad.',
    'No programming': 'Sans programmation',
    'From download to your first script in about ten minutes.': 'Du téléchargement à votre premier script en dix minutes environ.',
    'Install Tapir': 'Installer Tapir',
    'Run your first script': 'Lancer votre premier script',
    'Connect an AI assistant': 'Connecter un assistant IA',
    'Add more scripts': 'Ajouter d\'autres scripts',
    'Write a script of your own': 'Écrire votre propre script',
    'One task each': 'Une tâche chacun',
    'A whole task in Archicad, from start to finish, with the script that does it.':
        'Une tâche entière dans Archicad, du début à la fin, avec le script qui la fait.',
    'Export properties to Excel': 'Exporter les propriétés vers Excel',
    'Connect Grasshopper to Archicad': 'Connecter Grasshopper à Archicad',
    'Batch rename views': 'Renommer des vues en lot',
    'Number doors and windows by room': 'Numéroter portes et fenêtres par pièce',
    'Your first Python script': 'Votre premier script Python',
    'The videos': 'Les vidéos',
    'Visual scripting': 'Programmation visuelle',
    'Read, change and create Archicad elements from Rhino, without writing code.':
        'Lisez, modifiez et créez des éléments Archicad depuis Rhino, sans écrire de code.',
    'Install the plugin': 'Installer le plugin',
    'One component per Archicad tool': 'Un composant par outil Archicad',
    'A first definition: one wall': 'Une première définition : un mur',
    'Every component and its inputs': 'Chaque composant et ses entrées',
    'Plain words': 'Des mots simples',
    'Let an AI assistant read and change your model, or write a script for you.':
        'Laissez un assistant IA lire et modifier votre modèle, ou écrire un script pour vous.',
    'Connect Claude, Codex or Antigravity': 'Connecter Claude, Codex ou Antigravity',
    'Other AI apps and local models': 'Autres applis d\'IA et modèles locaux',
    'A first prompt': 'Un premier prompt',
    'Let an AI write a script': 'Faire écrire un script par une IA',
    'References': 'Références',
    'Look it <em>up.</em>': 'Chercher une <em>information.</em>',
    'When you know what you want to do: the names, the parameters and an example.':
        'Quand vous savez ce que vous voulez faire : les noms, les paramètres et un exemple.',
    'Elements': 'Éléments',
    'Views, layouts and the Navigator': 'Vues, mises en page et le Navigateur',
    'Attributes': 'Attributs',
    'Properties': 'Propriétés',
    'Classifications': 'Classifications',
    'IFC': 'IFC',
    'All commands': 'Toutes les commandes',
    'Every component of the plugin with its inputs, outputs and the Tapir commands it calls, and the JSON keys of the tool components.':
        'Chaque composant du plugin avec ses entrées, ses sorties et les commandes Tapir qu\'il appelle, et les clés JSON des composants d\'outil.',
    'Python': 'Python',
    'The Python client': 'Le client Python',
    '<span class="mono">multiconn_archicad</span> is Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers.':
        '<span class="mono">multiconn_archicad</span> est le client Python officiel de Tapir : une méthode pour chaque commande Tapir et officielle, des paramètres vérifiés avant l\'envoi et des réponses typées.',
    'Its getting started page': 'Sa page de démarrage',
    'Its documentation': 'Sa documentation',
    'On PyPI': 'Sur PyPI',
    'For AI tools': 'Pour les outils d\'IA',
    'Docs for machines': 'Une documentation pour les machines',
    'Every command with its schemas and example, in files an AI assistant or a script can read.':
        'Chaque commande avec ses schémas et son exemple, dans des fichiers qu\'un assistant IA ou un script peut lire.',
    'Coverage and limits': 'Couverture et limites',
    'What it <em>covers.</em>': 'Ce qu\'il <em>couvre.</em>',
    'Four pages that answer whether Tapir reaches something, each kept up to date from the code.':
        'Quatre pages qui disent si Tapir atteint quelque chose, chacune tenue à jour à partir du code.',
    'Where to check': 'Où vérifier',
    'Your question': 'Votre question',
    'Where to look': 'Où regarder',
    'Can the Archicad API do it at all?': 'L\'API d\'Archicad peut-elle le faire ?',
    '<a href="../limits/">API limits</a>: what people ask for that the Archicad API does not offer, with what to do instead.':
        '<a href="../limits/">Limites de l\'API</a> : ce que l\'on demande et que l\'API d\'Archicad n\'offre pas, avec ce qu\'on peut faire à la place.',
    'Does Tapir use this function of the Archicad API?': 'Tapir utilise-t-il cette fonction de l\'API d\'Archicad ?',
    '<a href="../api-coverage/">API coverage</a>: every function of the API and whether Tapir uses it, is working on it or skipped it, updated every hour.':
        '<a href="../api-coverage/">Couverture de l\'API</a> : chaque fonction de l\'API et si Tapir l\'utilise, y travaille ou l\'a écartée, mise à jour toutes les heures.',
    'Can a command change this setting of an element?': 'Une commande peut-elle changer ce réglage d\'un élément ?',
    '<a href="../field-coverage/">Field coverage</a>: the settings of each element type, and which a command has a key for.':
        '<a href="../field-coverage/">Couverture des champs</a> : les réglages de chaque type d\'élément, et ceux pour lesquels une commande a une clé.',
    'Is there a Grasshopper component for this command?': 'Existe-t-il un composant Grasshopper pour cette commande ?',
    '<a href="../gh-coverage/">Grasshopper coverage</a>: which commands have a component, and which inputs each component still lacks.':
        '<a href="../gh-coverage/">Couverture Grasshopper</a> : les commandes qui ont un composant, et les entrées qui manquent encore à chaque composant.',
    'Next step': 'Étape suivante',
    'Stuck?': 'Bloqué ?',
    'Ask on Discord': 'Demander sur Discord',
    'Architects, developers and the maintainers answer there. Or open an issue on GitHub.':
        'Architectes, développeurs et mainteneurs y répondent. Ou ouvrez une issue sur GitHub.',
    'Join Discord': 'Rejoindre Discord',
    'Open an issue': 'Ouvrir une issue',
    'Tapir\'s documentation: guides and tutorials, every JSON command, the Grasshopper components, the Python client, what Tapir covers of the Archicad API, and how a call to Tapir works.':
        'La documentation de Tapir : guides et tutoriels, chaque commande JSON, les composants Grasshopper, le client Python, ce que Tapir couvre de l\'API d\'Archicad, et comment fonctionne un appel à Tapir.'
});
