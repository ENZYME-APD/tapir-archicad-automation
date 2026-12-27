/* Français: the Roadmap page (roadmap/index.html). See ../README.md.
   Command names, the label enhancement and the names of the issue form and of the old list stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad automation roadmap | Tapir': 'Feuille de route de l\'automatisation d\'Archicad | Tapir',
    'How to ask for a feature in Tapir, the Archicad add-on, what people are asking for now, what shipped from the old list and which ideas are still open.':
        'Comment demander une fonctionnalité dans Tapir, l\'add-on Archicad, ce que l\'on demande en ce moment, ce qui est sorti de l\'ancienne liste et quelles idées sont encore ouvertes.',
    '<a href="../">Tapir</a> / <a href="../community/">Community</a> / Roadmap':
        '<a href="../">Tapir</a> / <a href="../community/">Communauté</a> / Feuille de route',
    'What\'s <em>next.</em>': 'La <em>suite.</em>',
    'Tapir grows from requests. Most new commands, components and fixes start as a message from someone who needed them in their own work.':
        'Tapir grandit grâce aux demandes. La plupart des nouvelles commandes, composants et corrections commencent par le message de quelqu\'un qui en avait besoin dans son propre travail.',

    // How to ask for a feature
    'How to ask for a <em>feature.</em>': 'Demander une <em>fonctionnalité.</em>',
    'Four steps from "I need this" to a Monday release.': 'Quatre étapes entre « J\'en ai besoin » et une version publiée un lundi.',
    'Say what you want to do': 'Dites ce que vous voulez faire',
    'Post it on Discord or open an issue on GitHub. Describe the task in Archicad, not only the command: "number the doors along a line", "read the area of every zone". A Discord message that reads like a feature request becomes a GitHub issue by itself, labelled <code>enhancement</code>.':
        'Écrivez-le sur Discord ou ouvrez une issue sur GitHub. Décrivez la tâche dans Archicad, pas seulement la commande : « numéroter les portes le long d\'une ligne », « lire la surface de chaque zone ». Un message Discord qui ressemble à une demande de fonctionnalité devient de lui-même une issue GitHub, avec le label <code>enhancement</code>.',
    'Asking for a part of the Archicad API?': 'Vous voulez une partie de l\'API Archicad ?',
    'The <a href="../api-coverage/">API coverage</a> page lists every function of the Archicad API and whether Tapir has a command for it. Use the <em>Archicad API request</em> issue form to ask for one that is missing.':
        'La page <a href="../api-coverage/">Couverture de l\'API</a> liste chaque fonction de l\'API Archicad et indique si Tapir a une commande pour elle. Utilisez le formulaire d\'issue <em>Archicad API request</em> pour demander celle qui manque.',
    'The issue bot picks it up': 'Le bot des issues s\'en charge',
    'It ships on a Monday': 'Elle sort un lundi',
    'Merged changes are released every Monday. The release notes list them, and the add-on offers to update itself.':
        'Les modifications fusionnées sont publiées chaque lundi. Les notes de version les listent, et l\'add-on propose de se mettre à jour.',

    // What is being asked for now
    'What is being asked for now': 'Ce qui est demandé en ce moment',
    'Requests': 'Demandes',
    'Open feature requests': 'Demandes de fonctionnalités ouvertes',
    'Every open issue labelled <code>enhancement</code>. Add a comment or a reaction to one you need too.':
        'Chaque issue ouverte avec le label <code>enhancement</code>. Ajoutez un commentaire ou une réaction à celle dont vous avez besoin vous aussi.',
    'See the requests': 'Voir les demandes',
    'Plan': 'Plan',
    'Project board': 'Tableau du projet',
    'The maintainers\' board of planned and ongoing work.': 'Le tableau des mainteneurs, avec le travail prévu et en cours.',
    'Open the board': 'Ouvrir le tableau',
    'In progress': 'En cours',
    'Open pull requests': 'Pull requests ouvertes',
    'Changes being built, reviewed and tested right now.': 'Les modifications en cours de développement, de relecture et de test.',
    'See the pull requests': 'Voir les pull requests',
    'Shipped': 'Sorti',
    'Releases': 'Versions',
    'Every release, with its notes and downloads. The <span class="nowrap">command reference</span> shows the version each command came in.':
        'Chaque version, avec ses notes et ses téléchargements. La <span class="nowrap">référence des commandes</span> indique la version dans laquelle chaque commande est arrivée.',
    'See the releases': 'Voir les versions',

    // Coming next (next-release.js)
    'Coming next': 'Bientôt',
    'Coming <em>on Monday.</em>': 'Arrive <em>lundi.</em>',
    'Merged since version {version} and coming in the release on {date}. Each line is the one the release notes will carry, in English.': 'Intégré depuis la version {version} et disponible dans la version du {date}. Chaque ligne est celle des notes de version, en anglais.',
    'Nothing merged since version {version} is listed for the release on {date} yet. A change shows here within an hour of being merged, with the line the release notes will carry.': 'Rien d\'intégré depuis la version {version} n\'est encore annoncé pour la version du {date}. Une modification apparaît ici moins d\'une heure après son intégration, avec la ligne des notes de version.',
    'Version {next}: merged since version {version} and coming in the release on {date}. Each line is the one the release notes will carry, in English.': 'Version {next} : intégré depuis la version {version} et disponible dans la version du {date}. Chaque ligne est celle des notes de version, en anglais.',
    'Nothing merged since version {version} is listed for version {next}, the release on {date}, yet. A change shows here within an hour of being merged, with the line the release notes will carry.': 'Rien d\'intégré depuis la version {version} n\'est encore annoncé pour la version {next}, celle du {date}. Une modification apparaît ici moins d\'une heure après son intégration, avec la ligne des notes de version.',
    'For scripts and AI assistants': 'Pour les scripts et les assistants IA',
    'Fixed': 'Corrigé',
    'What changes': 'Ce qui change',
    '1 new script': '1 nouveau script',
    '{count} new scripts': '{count} nouveaux scripts',
    '1 new component': '1 nouveau composant',
    '{count} new components': '{count} nouveaux composants',
    '1 new command': '1 nouvelle commande',
    '{count} new commands': '{count} nouvelles commandes',
    '1 fix': '1 correction',
    '{count} fixes': '{count} corrections',
    '1 change': '1 modification',
    '{count} changes': '{count} modifications',
    'The new commands': 'Les nouvelles commandes',
    'Show 1 more': 'Afficher 1 de plus',
    'Show {count} more': 'Afficher {count} de plus',
    // Recently shipped
    'Recently shipped': 'Sorti récemment',
    'Already <em>here.</em>': 'Déjà <em>là.</em>',
    'Asked for on the old site\'s "What\'s cooking" list, and now part of Tapir.':
        'Demandé sur la liste « What\'s cooking » de l\'ancien site, et maintenant dans Tapir.',
    'Stairs, roofs and curtain walls': 'Escaliers, toits et murs-rideaux',
    'Read and change them: <a href="../archicad-addon/#ModifyStairs"><code>ModifyStairs</code></a>, <a href="../archicad-addon/#ModifyRoofs"><code>ModifyRoofs</code></a> and <a href="../archicad-addon/#ModifyCurtainWalls"><code>ModifyCurtainWalls</code></a>.':
        'Les lire et les modifier : <a href="../archicad-addon/#ModifyStairs"><code>ModifyStairs</code></a>, <a href="../archicad-addon/#ModifyRoofs"><code>ModifyRoofs</code></a> et <a href="../archicad-addon/#ModifyCurtainWalls"><code>ModifyCurtainWalls</code></a>.',
    'Building materials and composites': 'Matériaux de construction et composites',
    'Create them from a script: <a href="../archicad-addon/#CreateBuildingMaterials"><code>CreateBuildingMaterials</code></a> and <a href="../archicad-addon/#CreateComposites"><code>CreateComposites</code></a>.':
        'Les créer depuis un script : <a href="../archicad-addon/#CreateBuildingMaterials"><code>CreateBuildingMaterials</code></a> et <a href="../archicad-addon/#CreateComposites"><code>CreateComposites</code></a>.',
    'Dialogs from Python': 'Des dialogues depuis Python',
    'A script shows its own window in Archicad: <a href="../archicad-addon/#ShowScriptUI"><code>ShowScriptUI</code></a> and <a href="../archicad-addon/#GetScriptUIResult"><code>GetScriptUIResult</code></a>.':
        'Un script affiche sa propre fenêtre dans Archicad : <a href="../archicad-addon/#ShowScriptUI"><code>ShowScriptUI</code></a> et <a href="../archicad-addon/#GetScriptUIResult"><code>GetScriptUIResult</code></a>.',
    '2D detailing': 'Détails 2D',
    'Lines, fills and text: <a href="../archicad-addon/#CreateLineElements"><code>CreateLineElements</code></a>, <a href="../archicad-addon/#CreateHatches"><code>CreateHatches</code></a> and <a href="../archicad-addon/#CreateTexts"><code>CreateTexts</code></a>.':
        'Lignes, hachures et textes : <a href="../archicad-addon/#CreateLineElements"><code>CreateLineElements</code></a>, <a href="../archicad-addon/#CreateHatches"><code>CreateHatches</code></a> et <a href="../archicad-addon/#CreateTexts"><code>CreateTexts</code></a>.',
    'Your own properties': 'Vos propres propriétés',
    'Add property definitions from a script: <a href="../archicad-addon/#CreatePropertyDefinitions"><code>CreatePropertyDefinitions</code></a>.':
        'Ajoutez des définitions de propriétés depuis un script : <a href="../archicad-addon/#CreatePropertyDefinitions"><code>CreatePropertyDefinitions</code></a>.',
    'Built-in scripts': 'Scripts intégrés',
    'Ready to run from the palette, from numbering to a project health check. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">See them on GitHub</a>.':
        'Prêts à lancer depuis la palette, de la numérotation au bilan de santé du projet. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">Les voir sur GitHub</a>.',

    // Ideas
    'Ideas': 'Idées',
    'Still <em>open.</em>': 'Encore <em>ouvert.</em>',
    'Two ideas from the old list that nobody has asked for in an issue yet. Want one? Open the issue.':
        'Deux idées de l\'ancienne liste que personne n\'a encore demandées dans une issue. Vous en voulez une ? Ouvrez l\'issue.',
    'Idea': 'Idée',
    'Clearer error messages in Python': 'Des messages d\'erreur plus clairs en Python',
    'Tracebacks and command errors that say what went wrong and how to fix it, so a script is easier to troubleshoot.':
        'Des tracebacks et des erreurs de commande qui disent ce qui n\'a pas marché et comment le corriger, pour dépanner un script plus facilement.',
    'Ask for it': 'La demander',
    'Tapir scripts in CI': 'Des scripts Tapir en CI',
    'Running Tapir scripts automatically, for example in a GitHub Actions pipeline.':
        'Lancer des scripts Tapir automatiquement, par exemple dans un pipeline GitHub Actions.',

    // Next step
    'Next step': 'Étape suivante',
    'Missing something in your work?': 'Il vous manque quelque chose dans votre travail ?',
    'Tell us what you want to automate': 'Dites-nous ce que vous voulez automatiser',
    'Open an issue, or describe it on Discord and the bot files it for you.':
        'Ouvrez une issue, ou décrivez-le sur Discord et le bot la crée pour vous.',
    'Request a feature on GitHub': 'Demander une fonctionnalité sur GitHub',
    'Ask on Discord': 'Demander sur Discord',

    // The community test runner tries feature pull requests too
    'A clear, wanted request is built like a fix: the bot writes it and opens a pull request, and you are asked to try it, as testers\' <a href="../test/">community test runners</a> do. A large one is still one pull request, tested as a whole; pieces that work on their own become issues of their own. When the design is open, the bot describes the choices and a maintainer decides.':
        'Une demande claire et souhaitée est réalisée comme une correction : le bot l\'écrit et ouvre une pull request, et on vous demande de l\'essayer, comme le font les <a href="../test/">community test runners</a> des testeurs. Même une grande demande reste une seule pull request, testée dans son ensemble ; les morceaux qui fonctionnent seuls deviennent des issues à part entière. Quand la conception reste ouverte, le bot décrit les choix possibles et un mainteneur décide.',
    // Drawings
    'From a message to an issue':
        'D\'un message à une issue',
    'Can Tapir number the doors along a polyline I draw through the plan, in the order it passes them?':
        'Tapir peut-il numéroter les portes le long d\'une polyligne que je trace dans le plan, dans l\'ordre où elle les croise ?',
    '<strong>On Discord.</strong> Say it in your own words: what you want to do in Archicad.':
        '<strong>Sur Discord.</strong> Dites-le avec vos propres mots : ce que vous voulez faire dans Archicad.',
    '<strong>On GitHub.</strong> The bot files it as an issue by itself, with a link back to your message.':
        '<strong>Sur GitHub.</strong> Le bot en fait une issue de lui-même, avec un lien vers votre message.',
    'The issue form':
        'Le formulaire d\'issue',
    '<strong>The <em>Archicad API request</em> form.</strong> Name the functions as the API coverage page lists them, and say what you would do with them.':
        '<strong>Le formulaire <em>Archicad API request</em>.</strong> Nommez les fonctions comme la page de couverture de l\'API les liste, et dites ce que vous en feriez.',
    'What a request goes through':
        'Le parcours d\'une demande',
    '<strong>The pull request.</strong> Built for every Archicad version, reviewed, tested in real Archicads, and waiting for you to try it.':
        '<strong>La pull request.</strong> Compilée pour chaque version d\'Archicad, relue, testée dans de vrais Archicad, et prête à être essayée par vous.',
    'The update in Archicad':
        'La mise à jour dans Archicad',
    '<strong>On Monday, in Archicad.</strong> Tapir offers the new version itself, and updates and restarts Archicad when you agree.':
        '<strong>Le lundi, dans Archicad.</strong> Tapir propose lui-même la nouvelle version, puis se met à jour et redémarre Archicad si vous acceptez.',
    // links between the pages (website link map)
    'The installers of the newest release, and how often each release is downloaded, are on the <a href="../downloads/">Downloads</a> page.':
        'Les installateurs de la dernière version, et combien de fois chaque version est téléchargée, sont sur la page <a href="../downloads/">Téléchargements</a>.',
    // Links to How Tapir works (dev/), the page for developers
    'Rather write it yourself? <a href="../dev/">How Tapir works</a> shows where the code lives and what a pull request needs.':
        'Vous préférez l\'écrire vous-même ? <a href="../dev/">Comment fonctionne Tapir</a> montre où se trouve le code et ce qu\'il faut à une pull request.',
});
