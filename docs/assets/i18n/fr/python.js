(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    // The Python page (python/index.html)
    'Archicad Python scripting | Tapir':
        'Scripts Archicad en Python | Tapir',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Python':
        '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Python',
    'Archicad in <em>Python.</em>':
        'Archicad en <em>Python.</em>',
    '<a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> is Tapir\'s official Python client: a method for every Tapir and Archicad command, parameters checked before they are sent, and answers as Python objects. Start with one open project and a short script.':
        '<a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> est le client Python officiel de Tapir : une méthode pour chaque commande Tapir et Archicad, des paramètres vérifiés avant leur envoi et des réponses sous forme d\'objets Python. Commencez avec un projet ouvert et un court script.',
    'Your first <em>script.</em>':
        'Votre premier <em>script.</em>',
    'Three steps, from an empty folder to a script you run from Archicad\'s Tapir palette. For everything after it, read <a href="https://szamosimate.github.io/multiconn_archicad/">multiconn_archicad\'s documentation</a>.':
        'Trois étapes, d\'un dossier vide à un script que vous lancez depuis la palette Tapir d\'Archicad. Pour la suite, lisez la <a href="https://szamosimate.github.io/multiconn_archicad/">documentation de multiconn_archicad</a>.',
    'Get ready':
        'Préparez-vous',
    'Install the Tapir Add-On, as <a href="../start/#install">Get started</a> shows, and <a href="https://docs.astral.sh/uv/getting-started/installation/">uv</a>, which runs Python scripts and installs what they need. The Tapir palette offers to install uv the first time it runs a Python script, so you may have it already.':
        'Installez l\'Add-On Tapir, comme le montre <a href="../start/#install">Commencer</a>, et <a href="https://docs.astral.sh/uv/getting-started/installation/">uv</a>, qui exécute les scripts Python et installe ce dont ils ont besoin. La palette Tapir propose d\'installer uv la première fois qu\'elle lance un script Python ; vous l\'avez donc peut-être déjà.',
    'Then open a project in Archicad. For this first script, keep only one Archicad open.':
        'Ouvrez ensuite un projet dans Archicad. Pour ce premier script, gardez un seul Archicad ouvert.',
    'Write the script':
        'Écrivez le script',
    'Save this as <code>count_walls.py</code> in any folder. The first block tells uv which Python and packages the script needs; the second tells the Tapir palette that the script only reads.':
        'Enregistrez ceci sous <code>count_walls.py</code> dans n\'importe quel dossier. Le premier bloc indique à uv quel Python et quels paquets le script requiert ; le second indique à la palette Tapir que le script ne fait que lire.',
    '<code>api</code> is your client: <code>api.tapir</code> holds Tapir\'s commands and <code>api.official</code> Archicad\'s own. <code>get_elements_by_type</code> returns the identifiers of the walls, which <code>len</code> counts. The script changes nothing in the project.':
        '<code>api</code> est votre client : <code>api.tapir</code> contient les commandes de Tapir et <code>api.official</code> celles d\'Archicad lui-même. <code>get_elements_by_type</code> renvoie les identifiants des murs, que <code>len</code> compte. Le script ne modifie rien dans le projet.',
    'Run it':
        'Lancez-le',
    'In a terminal, in the script\'s folder. The first run downloads the package; the numbers are your project\'s.':
        'Dans un terminal, dans le dossier du script. Le premier lancement télécharge le paquet ; les nombres sont ceux de votre projet.',
    'To run it from Archicad, put the file in <code>Documents/Tapir/custom-scripts</code>, open <em>Tapir &gt; Tapir Palette</em>, choose <em>Reload scripts...</em> in its list, then choose the script and run it. The palette tells the script the port of its own Archicad and <code>UnifiedApi()</code> reads it, so the script works on the Archicad you started it from, even with several open.':
        'Pour le lancer depuis Archicad, placez le fichier dans <code>Documents/Tapir/custom-scripts</code>, ouvrez <em>Tapir &gt; Tapir Palette</em>, choisissez <em>Reload scripts...</em> dans sa liste, puis choisissez le script et lancez-le. La palette donne au script le port de son propre Archicad et <code>UnifiedApi()</code> le lit, de sorte que le script travaille avec l\'Archicad depuis lequel vous l\'avez lancé, même si plusieurs sont ouverts.',
    'Next step':
        'Étape suivante',
    'Documentation':
        'Documentation',
    'The multiconn_archicad docs':
        'La documentation de multiconn_archicad',
    'Every command, element queries, properties, errors, several projects and whole applications, by the package\'s author.':
        'Chaque commande, requêtes d\'éléments, propriétés, erreurs, plusieurs projets et applications complètes, par l\'auteur du paquet.',
    'Read the documentation':
        'Lire la documentation',
    'Reference':
        'Référence',
    'Every command':
        'Chaque commande',
    'Each Tapir command with its parameters, its answer and an example.':
        'Chaque commande Tapir avec ses paramètres, sa réponse et un exemple.',
    'Open the reference':
        'Ouvrir la référence',
    'Script Archicad in Python with multiconn_archicad, Tapir\'s official Python client: install it, count the walls of the open project, and run the script from the Tapir palette.':
        'Programmez Archicad en Python avec multiconn_archicad, le client Python officiel de Tapir : installez-le, comptez les murs du projet ouvert et lancez le script depuis la palette Tapir.'
});
