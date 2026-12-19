/* Français: the Grasshopper page (grasshopper/index.html). See ../README.md.
   Component, input and button names stay English, as Grasshopper shows them. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad Grasshopper live connection | Tapir': 'Connexion en direct entre Archicad et Grasshopper | Tapir',
    'Connect Grasshopper live to a running Archicad with the Tapir plugin: read, change and create Archicad elements from Rhino geometry, without writing code.':
        'Reliez Grasshopper en direct à un Archicad ouvert avec le plugin Tapir : lisez, modifiez et créez des éléments Archicad à partir de géométrie Rhino, sans écrire de code.',
    '<a href="../">Tapir</a> / Grasshopper': '<a href="../">Tapir</a> / Grasshopper',
    'Grasshopper, <em>visually.</em>': 'Grasshopper, <em>visuellement.</em>',
    'The Tapir plugin connects Grasshopper to a running Archicad: read elements and their settings, change them, and create new ones from Rhino geometry, without writing code.':
        'Le plugin Tapir relie Grasshopper à un Archicad ouvert : lisez les éléments et leurs paramètres, modifiez-les et créez-en de nouveaux à partir de géométrie Rhino, sans écrire de code.',

    // What the components do
    'What the components <em>do.</em>': 'Ce que font les <em>composants.</em>',
    'Each component sends a Tapir command to Archicad and gives you the answer as Grasshopper data. You find them on the <strong>Tapir</strong> tab, grouped as in Archicad.':
        'Chaque composant envoie une commande Tapir à Archicad et vous rend la réponse sous forme de données Grasshopper. Vous les trouvez dans l\'onglet <strong>Tapir</strong>, groupés comme dans Archicad.',
    '<b>Read</b><strong>Elements and their data</strong><span>Elements by type, story or selection; their properties, classifications, settings and geometry.</span>':
        '<b>Lire</b><strong>Les éléments et leurs données</strong><span>Les éléments par type, étage ou sélection ; leurs propriétés, classifications, paramètres et géométrie.</span>',
    '<b>Change</b><strong>What you pass in</strong><span>Property values, classifications, layers, IDs and tool settings of the elements you pass in.</span>':
        '<b>Modifier</b><strong>Ce que vous transmettez</strong><span>Valeurs de propriétés, classifications, calques, ID et paramètres d\'outil des éléments transmis.</span>',
    '<b>Create</b><strong>From Rhino geometry</strong><span>Walls, doors, windows, railings, level dimensions and more, from points and curves.</span>':
        '<b>Créer</b><strong>À partir de géométrie Rhino</strong><span>Murs, portes, fenêtres, garde-corps, cotes de niveau et plus, à partir de points et de courbes.</span>',
    '<b>Project</b><strong>The rest of the file</strong><span>Stories, attributes, navigator views, layouts, issues, favorites and libraries.</span>':
        '<b>Projet</b><strong>Le reste du fichier</strong><span>Étages, attributs, vues du navigateur, mises en page, annotations, favoris et bibliothèques.</span>',
    'Which Tapir commands have a component, and which settings each covers, is on the <a href="../gh-coverage/">Grasshopper coverage</a> page.':
        'Les commandes Tapir qui ont un composant, et les paramètres que couvre chacun, sont sur la page <a href="../gh-coverage/">Couverture Grasshopper</a>.',
    'An input that takes a story, a layer, an attribute, a favorite or one of a few fixed words can get a drop-down to pick from: right-click the component and choose <strong>Add options lists</strong>. The lists of the project are read from Archicad; right-click a list to read it again.':
        'Une entrée qui attend un étage, un calque, un attribut, un favori ou l’un de quelques mots fixes peut recevoir une liste déroulante : cliquez avec le bouton droit sur le composant et choisissez <strong>Add options lists</strong>. Les listes du projet sont lues dans Archicad ; un clic droit sur une liste la relit.',
    'A component that changes elements, such as MoveElements or SetClassifications, hands the elements it got on in its last output. Wire that into the next component that changes them: Grasshopper then runs the two in that order.':
        'Un composant qui modifie des éléments, comme MoveElements ou SetClassifications, transmet les éléments reçus par sa dernière sortie. Reliez-la au composant suivant qui les modifie : Grasshopper exécute alors les deux dans cet ordre.',

    // Tool components
    'Tool components': 'Composants d\'outil',
    'One per Archicad <em>tool.</em>': 'Un par <em>outil</em> Archicad.',
    'A tool component works like the Archicad tool of the same name. One JSON input and one JSON output per panel of its settings dialog, keyed by the labels you see there, such as <code>Wall Height</code>.':
        'Un composant d\'outil fonctionne comme l\'outil Archicad du même nom. Une entrée JSON et une sortie JSON par panneau de sa boîte de dialogue de paramètres, avec pour clés les libellés anglais que vous y voyez, comme <code>Wall Height</code>.',
    'Tool': 'Outil',
    'Group': 'Groupe',
    'Placed by': 'Placé par',
    'Execute writes': 'Execute écrit',
    'The settings': 'Les réglages',
    'Element ID, layer and draw order': 'ID de l\'élément, calque et ordre d\'affichage',
    '<b>Refresh</b><strong>Reads</strong><span>Reads the elements in <code>ElementGuid</code> and fills every output.</span>':
        '<b>Refresh</b><strong>Lit</strong><span>Lit les éléments de <code>ElementGuid</code> et remplit chaque sortie.</span>',
    '<b>Execute</b><strong>Writes</strong><span>Writes the given settings to those elements. Only the keys you give are written.</span>':
        '<b>Execute</b><strong>Écrit</strong><span>Écrit les paramètres donnés dans ces éléments. Seules les clés fournies sont écrites.</span>',
    '<b>Create</b><strong>Makes new elements</strong><span>From the geometry inputs, starting from the tool\'s defaults or from a <code>FavoriteName</code>.</span>':
        '<b>Create</b><strong>Crée de nouveaux éléments</strong><span>À partir des entrées de géométrie, en partant des valeurs par défaut de l\'outil ou d\'un <code>FavoriteName</code>.</span>',
    'Nothing is written to Archicad until you press Execute or Create. A JSON output read by Refresh can be fed straight back into the same input. Where Tapir has no command to change an element after it is placed, Execute only writes the ID, layer and draw order, as the table shows.':
        'Rien n\'est écrit dans Archicad tant que vous n\'appuyez pas sur Execute ou Create. Une sortie JSON lue par Refresh peut être renvoyée telle quelle dans la même entrée. Quand Tapir n\'a pas de commande pour modifier un élément une fois placé, Execute n\'écrit que l\'ID, le calque et l\'ordre d\'affichage, comme le montre le tableau.',
    'Prefer plain inputs to JSON? The <strong>Settings</strong> component turns one panel of a tool\'s settings dialog into one input per setting, named as in the dialog, and gives the JSON for that panel\'s input. Pick the tool and the panel in its menu. <strong>Read Settings</strong> splits a panel\'s JSON output the same way.':
        'Vous préférez des entrées simples au JSON ? Le composant <strong>Settings</strong> transforme un panneau de la boîte de dialogue des paramètres d’un outil en une entrée par paramètre, nommée comme dans la boîte de dialogue, et donne le JSON de l’entrée de ce panneau. Choisissez l’outil et le panneau dans son menu. <strong>Read Settings</strong> découpe de la même façon la sortie JSON d’un panneau.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Note</strong> Some tool components, such as Walls and Slabs, remember the elements their Create made, in the <code>.gh</code> file. The next Create updates them instead of making new ones. Turn this off, or forget them, in the component\'s menu.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Remarque</strong> Certains composants d\'outil, comme Walls et Slabs, retiennent les éléments créés par leur Create, dans le fichier <code>.gh</code>. Le Create suivant les met à jour au lieu d\'en créer de nouveaux. Désactivez cela, ou faites-les oublier, dans le menu du composant.',

    // Install
    'Install': 'Installation',
    'Install the Tapir Add-On in Archicad': 'Installer l\'Add-On Tapir dans Archicad',
    'The components talk to Archicad through the Add-On. <a href="../start/#install">Get started</a> shows how.':
        'Les composants communiquent avec Archicad par l\'Add-On. <a href="../start/#install">Démarrer</a> montre comment l\'installer.',
    'Install the <span class="mono">tapir</span> package in Rhino': 'Installer le paquet <span class="mono">tapir</span> dans Rhino',
    'In Rhino 7 or 8, open <em>Tools &gt; Package Manager</em> (or type <code>PackageManager</code>), search for <strong>tapir</strong> and click Install. Restart Rhino.':
        'Dans Rhino 7 ou 8, ouvrez <em>Tools &gt; Package Manager</em> (ou tapez <code>PackageManager</code>), cherchez <strong>tapir</strong> et cliquez sur Install. Redémarrez Rhino.',
    'Open Archicad, then Grasshopper': 'Ouvrir Archicad, puis Grasshopper',
    'With a project open in Archicad, start Grasshopper. The <strong>Tapir</strong> tab appears in its toolbar. With more than one Archicad open, give the port of the one you want to the <strong>ConnectArchicad</strong> component (<em>Tapir &gt; General</em>); the first Archicad uses 19723.':
        'Avec un projet ouvert dans Archicad, lancez Grasshopper. L\'onglet <strong>Tapir</strong> apparaît dans sa barre d\'outils. Si plusieurs Archicad sont ouverts, donnez le port de celui que vous voulez au composant <strong>ConnectArchicad</strong> (<em>Tapir &gt; General</em>) ; le premier Archicad utilise 19723.',

    // A first definition
    'A first definition': 'Une première définition',
    'One <em>wall.</em>': 'Un <em>mur.</em>',
    'Build this in an empty Grasshopper canvas, with a project open in Archicad:':
        'Construisez ceci dans un canevas Grasshopper vide, avec un projet ouvert dans Archicad :',
    'Place two <strong>Point</strong> parameters and set them to 0,0,0 and 5,0,0. Archicad reads the numbers as metres.':
        'Placez deux paramètres <strong>Point</strong> et réglez-les sur 0,0,0 et 5,0,0. Archicad lit les nombres en mètres.',
    'Place the <strong>Walls</strong> component from <em>Tapir &gt; Design Tools</em>. Connect the points to <code>StartPoint</code> and <code>EndPoint</code>.':
        'Placez le composant <strong>Walls</strong> de <em>Tapir &gt; Design Tools</em>. Reliez les points à <code>StartPoint</code> et <code>EndPoint</code>.',
    'Place a <strong>Panel</strong> with the text on the right and connect it to <code>GeometryAndPositioning_JSON</code>.':
        'Placez un <strong>Panel</strong> contenant le texte de droite et reliez-le à <code>GeometryAndPositioning_JSON</code>.',
    'Press <strong>Create</strong>. A 5 m wall appears in Archicad, 3 m high and 30 cm thick.':
        'Appuyez sur <strong>Create</strong>. Un mur de 5 m apparaît dans Archicad, haut de 3 m et épais de 30 cm.',
    'Move a point and press Create again: the same wall moves. Change the panel and press Create: the same wall changes.':
        'Déplacez un point et appuyez de nouveau sur Create : le même mur se déplace. Modifiez le panel et appuyez sur Create : le même mur change.',
    'Press <strong>Refresh</strong> to see every setting of the wall in the JSON outputs. Copy a key from there to set it the next time.':
        'Appuyez sur <strong>Refresh</strong> pour voir chaque paramètre du mur dans les sorties JSON. Copiez-y une clé pour la définir la fois suivante.',

    // Next step
    'Next step': 'Étape suivante',
    'Install the Add-On': 'Installer l\'Add-On',
    'Install Tapir and the <span class="mono">tapir</span> package, then try the wall above.':
        'Installez Tapir et le paquet <span class="mono">tapir</span>, puis essayez le mur ci-dessus.',
    'Get started': 'Démarrer',
    'Coverage': 'Couverture',
    'Which commands have a component, and which inputs each still lacks.':
        'Les commandes qui ont un composant, et les entrées qui manquent encore à chacun.',
    'See the coverage': 'Voir la couverture',
    'Videos': 'Vidéos',
    'Watch it work': 'Le voir à l\'œuvre',
    'The Archicad and Grasshopper tutorials.': 'Les tutoriels Archicad et Grasshopper.',
    'Watch the tutorials': 'Voir les tutoriels',

    // The drawn definition of the first wall
    'The definition: two Point parameters go to StartPoint and EndPoint of the Walls component, a Panel to its GeometryAndPositioning_JSON input; Create makes a 5 m wall in Archicad':
        'La définition : deux paramètres Point vont à StartPoint et EndPoint du composant Walls, un Panel à son entrée GeometryAndPositioning_JSON ; Create crée un mur de 5 m dans Archicad',

    // The drawing of what Refresh, Execute and Create do
    'Refresh reads the wall in Archicad into the Walls component, Execute writes the settings back to the same wall, and Create makes a new wall':
        'Refresh lit le mur d\'Archicad dans le composant Walls, Execute réécrit les réglages dans ce même mur, et Create crée un nouveau mur',
    // Drawings
    'Rhino\'s Package Manager':
        'Le Package Manager de Rhino',
    '<strong>Rhino\'s Package Manager.</strong> On the <em>Online</em> tab, search for <span class="mono">tapir</span>, pick it and click <em>Install</em>; then restart Rhino.':
        '<strong>Le Package Manager de Rhino.</strong> Dans l\'onglet <em>Online</em>, cherchez <span class="mono">tapir</span>, sélectionnez-le et cliquez sur <em>Install</em>, puis redémarrez Rhino.',
    // What to do with each code box
    'Type into a Panel connected to GeometryAndPositioning_JSON': 'Saisir dans un Panel relié à GeometryAndPositioning_JSON',
    // links between the pages (website link map)
    'Coming from Revit and Dynamo? <a href="../dynamo-for-archicad/">Dynamo for Archicad</a> compares Grasshopper with the other ways Archicad offers.':
        'Vous venez de Revit et Dynamo ? <a href="../dynamo-for-archicad/">Dynamo pour Archicad</a> compare Grasshopper avec les autres possibilités d\'Archicad.',
    // Links to How Tapir works (dev/), the page for developers
    'Want to work on the plugin itself? <a href="../dev/#find-grasshopper">How Tapir works</a> shows where its code lives.':
        'Vous voulez travailler sur le plugin lui-même ? <a href="../dev/#find-grasshopper">Comment fonctionne Tapir</a> montre où se trouve son code.',
});
