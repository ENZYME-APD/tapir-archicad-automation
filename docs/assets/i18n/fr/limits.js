/* Français: the API limits page (limits/index.html). The Evidence column (headers and function names)
   stays English. See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'What the Archicad API can\'t do | Tapir': 'Ce que l’API Archicad ne sait pas faire | Tapir',
    'What people ask for that Graphisoft\'s Archicad API does not offer, such as undo or the clipboard, each with what to do instead and the DevKit evidence.':
        'Ce que l’on demande et que l’API Archicad de Graphisoft n’offre pas, comme annuler ou le presse-papiers, chacun avec ce qu’il faut faire à la place et la preuve dans le DevKit.',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / API limits': '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Limites de l’API',
    'What the Archicad API <em>can\'t do.</em>': 'Ce que l’API Archicad <em>ne sait pas faire.</em>',
    'Tapir uses the Archicad API that Graphisoft publishes for add-ons, and covers all of it that can be a JSON command. What that API does not offer, Tapir cannot offer either. This page lists what people ask for that is not in it, with what to do instead.':
        'Tapir utilise l’API Archicad que Graphisoft publie pour les add-ons, et en couvre tout ce qui peut devenir une commande JSON. Ce que cette API n’offre pas, Tapir ne peut pas l’offrir non plus. Cette page liste ce que l’on demande et qui n’y figure pas, avec ce qu’il faut faire à la place.',

    // The list
    'The <em>list.</em>': 'La <em>liste.</em>',
    'It is also what Tapir would like the Archicad API to offer, and the list Tapir sends to Graphisoft. Every row was checked in the headers of the Archicad API DevKits of Archicad 25 to 30, the versions Tapir is built for; the Evidence column names the headers and functions.':
        'C’est aussi ce que Tapir aimerait que l’API Archicad offre, et la liste que Tapir envoie à Graphisoft. Chaque ligne a été vérifiée dans les en-têtes des DevKits de l’API Archicad d’Archicad 25 à 30, les versions pour lesquelles Tapir est compilé ; la colonne Preuve nomme les en-têtes et les fonctions.',
    'What people want': 'Ce que l’on veut',
    'Status': 'Statut',
    'What to do instead': 'Que faire à la place',
    'Evidence': 'Preuve',
    'Issue': 'Issue',
    'Not possible': 'Impossible',
    'Partly possible': 'Possible en partie',
    'Workaround': 'Contournement',
    'Nothing yet': 'Rien pour l’instant',
    'Not documented': 'Non documenté',

    // Elements
    'Elements': 'Éléments',
    'Explode an element into its parts, as Edit &gt; Reshape &gt; Explode into Current View does':
        'Décomposer un élément en ses parties, comme le fait Edit &gt; Reshape &gt; Explode into Current View',
    'A camera with a name of its own, or an axonometric camera': 'Une caméra avec son propre nom, ou une caméra axonométrique',
    'Name the Camera Set the camera is in. For an axonometric view, set the 3D window with <a href="../archicad-addon/#Set3DProjectionSettings">Set3DProjectionSettings</a>.':
        'Nommez le Camera Set qui contient la caméra. Pour une vue axonométrique, réglez la fenêtre 3D avec <a href="../archicad-addon/#Set3DProjectionSettings">Set3DProjectionSettings</a>.',
    'Move a camera, or make it a two-point perspective':
        'Déplacer une caméra ou en faire une perspective à deux points de fuite',
    'Place a new camera where it should be with <a href="../archicad-addon/#CreateCameras">CreateCameras</a> and delete the old one with <a href="../archicad-addon/#DeleteElements">DeleteElements</a>; set the two-point perspective in Archicad’s Camera Settings. <a href="../archicad-addon/#ModifyCameras">ModifyCameras</a> changes the height, view cone, roll angle, sun, pen and wait frames of a camera.':
        'Placez une nouvelle caméra à l’endroit voulu avec <a href="../archicad-addon/#CreateCameras">CreateCameras</a> et supprimez l’ancienne avec <a href="../archicad-addon/#DeleteElements">DeleteElements</a> ; réglez la perspective à deux points de fuite dans les réglages de caméra d’Archicad. <a href="../archicad-addon/#ModifyCameras">ModifyCameras</a> change la hauteur, le cône de vision, l’angle de roulis, le soleil, la plume et les images d’attente d’une caméra.',
    'Rename a Camera Set, or make another Camera Set the active one':
        'Renommer un Camera Set ou rendre actif un autre Camera Set',
    'Rename it and make it active in Archicad. <a href="../archicad-addon/#CreateCameraSets">CreateCameraSets</a> names a new Camera Set and makes it the active one (<code>isActive</code>).':
        'Renommez-le et rendez-le actif dans Archicad. <a href="../archicad-addon/#CreateCameraSets">CreateCameraSets</a> nomme un nouveau Camera Set et le rend actif (<code>isActive</code>).',
    'Switch a mesh\'s cover fill to the fill of its surface material (Vectorial 3D Hatch)':
        'Passer le motif de recouvrement d\'un maillage au motif de son matériau de surface (hachure vectorielle 3D)',
    'Read it as <code>floorFill.use3DHatching</code> with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and set it in the Mesh Settings dialog.':
        'Lisez-le comme <code>floorFill.use3DHatching</code> avec <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> et réglez-le dans la boîte de dialogue des réglages du maillage.',
    'Remove one direction of a trim between two roofs or shells that trim each other':
        'Supprimer une seule direction d\'un ajustement entre deux toits ou coques qui s\'ajustent l\'un l\'autre',
    'Remove the trim with <a href="../archicad-addon/#RemoveElementTrims">RemoveElementTrims</a>, which removes both directions, then trim the other direction again with <a href="../archicad-addon/#TrimElements">TrimElements</a>.':
        'Supprimez l\'ajustement avec <a href="../archicad-addon/#RemoveElementTrims">RemoveElementTrims</a>, qui supprime les deux directions, puis ajustez à nouveau l\'autre direction avec <a href="../archicad-addon/#TrimElements">TrimElements</a>.',
    'Read which slab or stair edge a railing is linked to, or link a railing to one':
        'Lire à quel bord de dalle ou d\'escalier un garde-corps est lié, ou lier un garde-corps à l\'un d\'eux',
    'List the hidden top rail of a railing segment with the segment’s other components':
        'Lister la lisse supérieure masquée d’un segment de garde-corps avec les autres composants du segment',
    'Keep the top rail’s id from <a href="../archicad-addon/#GetSubelementsOfHierarchicalElements">GetSubelementsOfHierarchicalElements</a> before hiding it: <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> still take that id.':
        'Conservez l’identifiant de la lisse supérieure, lu avec <a href="../archicad-addon/#GetSubelementsOfHierarchicalElements">GetSubelementsOfHierarchicalElements</a>, avant de la masquer : <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> et <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> acceptent toujours cet identifiant.',
    'Set the top and bottom offsets of the panels and baluster sets of a railing pattern, its baluster model, the inner post model of a railing’s default segment, or inner posts that do not stretch with their pattern':
        'Définir les décalages haut et bas des panneaux et des ensembles de balustres d’un motif de garde-corps, son modèle de balustre, le modèle de poteau intermédiaire du segment par défaut d’un garde-corps ou des poteaux intermédiaires qui ne s’étirent pas avec leur motif',
    'For the inner post model, change the pattern of segment 0 with <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> (segments[].pattern.innerPost): the default segment’s inner post model follows it. Nothing yet for the others.':
        'Pour le modèle de poteau intermédiaire, modifiez le motif du segment 0 avec <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> (segments[].pattern.innerPost) : le modèle de poteau intermédiaire du segment par défaut le suit. Rien pour l’instant pour les autres.',
    'Turn off the automatic story visibility of a railing, so the stories it is shown on can be set':
        'Désactiver la visibilité automatique par niveau d\'un garde-corps, pour pouvoir choisir les niveaux où il est affiché',
    'Set the Floor Plan Display, Show Projection, uncut and overhead lines or the cut line type of a mesh':
        'Définir le Floor Plan Display, le Show Projection, les lignes non coupées et au-dessus ou le type de ligne de la coupe d\'un maillage',
    'Read or set the floor plan symbol of a railing: its break mark, which symbol components it shows, their 2D attributes and the symbol overrides':
        'Lire ou régler le symbole en plan d\'un garde-corps : sa ligne de coupure, les composants du symbole qu\'il affiche, leurs attributs 2D et les remplacements du symbole',
    'Read the slab\'s outline with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and create a static railing along the edge with <a href="../archicad-addon/#CreateRailings">CreateRailings</a>. When the slab changes, delete the railing and create it again.':
        'Lisez le contour de la dalle avec <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> et créez un garde-corps statique le long du bord avec <a href="../archicad-addon/#CreateRailings">CreateRailings</a>. Quand la dalle change, supprimez le garde-corps et créez-le à nouveau.',
    'Move a window or door into another wall': 'Déplacer une fenêtre ou une porte dans un autre mur',
    'Delete it and create it in the other wall with <a href="../archicad-addon/#CreateWindows">CreateWindows</a> or <a href="../archicad-addon/#CreateDoors">CreateDoors</a>; a favorite (<code>favoriteName</code>) gives it the same settings.':
        'Supprimez-la et créez-la dans l’autre mur avec <a href="../archicad-addon/#CreateWindows">CreateWindows</a> ou <a href="../archicad-addon/#CreateDoors">CreateDoors</a> ; un favori (<code>favoriteName</code>) lui donne les mêmes réglages.',
    'Move a skylight onto another roof or shell': 'Déplacer une fenêtre de toit sur un autre toit ou une autre coque',
    'Delete it and create it on the other roof or shell with <a href="../archicad-addon/#CreateSkylights">CreateSkylights</a>.':
        'Supprimez-la et créez-la sur l’autre toit ou l’autre coque avec <a href="../archicad-addon/#CreateSkylights">CreateSkylights</a>.',
    'Turn an automatic zone into a manual one': 'Transformer une zone automatique en zone manuelle',
    'Delete the zone and create it again as a manual zone, from its polygon, with <a href="../archicad-addon/#CreateZones">CreateZones</a>.':
        'Supprimez la zone et créez-la à nouveau comme zone manuelle, à partir de son polygone, avec <a href="../archicad-addon/#CreateZones">CreateZones</a>.',
    'Change the height of a slanted curtain wall': 'Changer la hauteur d’un mur-rideau incliné',
    'Create it again with <a href="../archicad-addon/#CreateCurtainWalls">CreateCurtainWalls</a>, with its <code>angle</code> and the new <code>height</code>.':
        'Créez-le à nouveau avec <a href="../archicad-addon/#CreateCurtainWalls">CreateCurtainWalls</a>, avec son <code>angle</code> et la nouvelle <code>height</code>.',
    'Move the lines or the arc of an angle dimension': 'Déplacer les lignes ou l’arc d’une cote angulaire',
    'Delete it and create it again with <a href="../archicad-addon/#CreateAngleDimensions">CreateAngleDimensions</a>.':
        'Supprimez-la et créez-la à nouveau avec <a href="../archicad-addon/#CreateAngleDimensions">CreateAngleDimensions</a>.',
    'Give the texts of a level or radial dimension a leader line':
        'Donner une ligne de rappel aux textes d’une cote de niveau ou d’une cote radiale',
    'Change the Static dimension checkbox or the layered element options (total, core, reference line) of a linear dimension':
        'Modifier la case « Cotation statique » ou les options des éléments multicouches (total, noyau, ligne de référence) d’une cotation linéaire',
    'For a static dimension, give coordinates as its witness points in <a href="../archicad-addon/#CreateAssociativeDimensions">CreateAssociativeDimensions</a>; for an associative one, give elements. Change the layered element options in Archicad, in the Dimension Settings of the selected dimensions.':
        'Pour une cotation statique, donnez des coordonnées comme points de cote dans <a href="../archicad-addon/#CreateAssociativeDimensions">CreateAssociativeDimensions</a> ; pour une cotation associative, donnez des éléments. Modifiez les options des éléments multicouches dans Archicad, dans les Paramètres de cotation des cotations sélectionnées.',
    'Set the position or the offset of a stair\'s walking line': 'Définir la position ou le décalage de la ligne de foulée d’un escalier',
    'Anchor the sill or header of a window or door to the project zero or to a reference level':
        'Ancrer l’allège ou le linteau d’une fenêtre ou d’une porte au zéro du projet ou à un niveau de référence',
    'Anchor it to a story with <code>verticalLink</code> <code>SillToStory</code> or <code>HeaderToStory</code> in <a href="../archicad-addon/#ModifyWindows">ModifyWindows</a> or <a href="../archicad-addon/#ModifyDoors">ModifyDoors</a>, and work out the height from the story level (<a href="../archicad-addon/#GetStories">GetStories</a>).':
        'Ancrez-le à un niveau avec <code>verticalLink</code> <code>SillToStory</code> ou <code>HeaderToStory</code> dans <a href="../archicad-addon/#ModifyWindows">ModifyWindows</a> ou <a href="../archicad-addon/#ModifyDoors">ModifyDoors</a>, et calculez la hauteur à partir de la cote du niveau (<a href="../archicad-addon/#GetStories">GetStories</a>).',
    'Read or set the joint type (Vertical Cut and the others) and the dx offset of a stair structure':
        'Lire ou régler le type de jonction (Vertical Cut et les autres) et le décalage dx d’une structure d’escalier',
    'Change the baseline of an existing stair (move a flight end, a landing or a winder) and keep its GUID':
        'Modifier la ligne de base d’un escalier existant (déplacer l’extrémité d’une volée, un palier ou un tournant) en gardant son GUID',
    'Recreate the stair on the new baseline with <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a>, which keeps its settings, Element ID, classifications, categories, properties and solid element operations, and returns the old and the new GUID. Its labels are lost.':
        'Recréez l’escalier sur la nouvelle ligne de base avec <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a>, qui garde ses paramètres, son ID d’élément, ses classifications, ses catégories, ses propriétés et ses opérations sur éléments solides, et renvoie l’ancien et le nouveau GUID. Ses étiquettes sont perdues.',
    'Set the left and right boundaries or the walking line of a stair (a custom outline, or a walking line off the middle of the flight)':
        'Régler les contours gauche et droit ou la ligne de foulée d’un escalier (un contour personnalisé, ou une ligne de foulée hors du milieu de la volée)',
    'Archicad lays them out from the baseline and the flight width: change the baseline with <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a> or the flight width with <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>. The walking line stays in the middle of the flight. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them.':
        'Archicad les trace d’après la ligne de base et la largeur de volée : changez la ligne de base avec <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a> ou la largeur de volée avec <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>. La ligne de foulée reste au milieu de la volée. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> les lit.',
    'Show the stair numbering or the UP/DOWN text in the reflected ceiling plan display of a stair':
        'Afficher la numérotation ou le texte MONTÉE/DESCENTE d’un escalier dans sa représentation en plan de plafond réfléchi',
    'Set them in the stair settings in Archicad. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> answers an error that names the setting Archicad kept and puts the stair back as it was, and <a href="../archicad-addon/#CreateStairs">CreateStairs</a> refuses such a new stair; the break line and the floor plan display are written.':
        'Définissez-les dans les réglages de l’escalier dans Archicad. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> répond par une erreur qui nomme le réglage qu’Archicad a gardé et remet l’escalier tel qu’il était ; la ligne de coupure et la représentation en plan sont écrites. <a href="../archicad-addon/#CreateStairs">CreateStairs</a> refuse un tel nouvel escalier.',
    'Turn off the finishes of a stair (finishVisible false)':
        'Désactiver les finitions d’un escalier (finishVisible false)',
    'Hide the treads and risers of each part with visible false in treads and risers of <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>; the stair keeps finishVisible true. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> with finishVisible false answers an error and puts the stair back as it was, and <a href="../archicad-addon/#CreateStairs">CreateStairs</a> refuses such a new stair.':
        'Masquez les marches et contremarches de chaque partie avec visible false dans treads et risers de <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> ; l’escalier garde finishVisible true. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> avec finishVisible false répond par une erreur et remet l’escalier tel qu’il était. <a href="../archicad-addon/#CreateStairs">CreateStairs</a> refuse un tel nouvel escalier.',
    'Set a label’s optimised position, “use text pen as uniform pen” of a symbol label, or a perpendicular text direction':
        'Régler la position optimisée d’une étiquette, « use text pen as uniform pen » d’une étiquette symbole, ou une direction de texte perpendiculaire',
    'Set the text direction (parallel, horizontal, vertical or a custom angle) with textWay in <a href="../archicad-addon/#CreateLabels">CreateLabels</a> and <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a>. When the symbol label’s library part has a parameter for the other two, set it with <a href="../archicad-addon/#SetGDLParametersOfElements">SetGDLParametersOfElements</a>; otherwise set them in the Label tool settings or a favorite, and create the labels with favoriteName.':
        'Réglez la direction du texte (parallèle, horizontale, verticale ou un angle libre) avec textWay dans <a href="../archicad-addon/#CreateLabels">CreateLabels</a> et <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a>. Quand l’élément de bibliothèque de l’étiquette symbole a un paramètre pour les deux autres, réglez-le avec <a href="../archicad-addon/#SetGDLParametersOfElements">SetGDLParametersOfElements</a> ; sinon réglez-les dans les paramètres de l’outil Étiquette ou dans un favori, et créez les étiquettes avec favoriteName.',
    'Create a radial dimension of an arc, a circle, a curved wall or a curved slab edge':
        'Créer une cote de rayon d’un arc, d’un cercle, d’un mur courbe ou d’un bord de dalle courbe',
    'Place the radial dimension in Archicad and read it with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a>, which returns how Archicad stored it. Those readings are what a create command needs.':
        'Placez la cote de rayon dans Archicad et lisez-la avec <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a>, qui renvoie la façon dont Archicad l’a enregistrée. Ce sont ces valeurs dont une commande de création a besoin.',

    // Design options
    'Design options': 'Options de conception',
    'Read which design option, or the Main Model, is the default that new elements go to':
        'Lire quelle option de conception, ou le Main Model, est celle par défaut dans laquelle vont les nouveaux éléments',
    'Create a temporary element, read its design option with <a href="../archicad-addon/#GetDesignOptionForElements">GetDesignOptionForElements</a>, then move it to the Main Model with <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a> (a null GUID as <code>designOptionId</code>) and delete it with <a href="../archicad-addon/#DeleteElements">DeleteElements</a>; an element in an option that is not shown cannot be deleted. Set the default with <a href="../archicad-addon/#SetDefaultDesignOption">SetDefaultDesignOption</a>.':
        'Créez un élément temporaire, lisez son option de conception avec <a href="../archicad-addon/#GetDesignOptionForElements">GetDesignOptionForElements</a>, puis déplacez-le dans le Main Model avec <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a> (un GUID nul comme <code>designOptionId</code>) et supprimez-le avec <a href="../archicad-addon/#DeleteElements">DeleteElements</a> ; un élément d’une option qui n’est pas affichée ne peut pas être supprimé. Définissez l’option par défaut avec <a href="../archicad-addon/#SetDefaultDesignOption">SetDefaultDesignOption</a>.',
    'Read or change which design options the current window shows, as the eye icons of the Design Options palette do':
        'Lire ou changer les options de conception que la fenêtre active affiche, comme le font les icônes en forme d’œil de la palette Design Options',
    'Work with saved views: read and set the combination a View Map view shows with <a href="../archicad-addon/#GetDesignOptionCombinationOfViews">GetDesignOptionCombinationOfViews</a> and <a href="../archicad-addon/#SetDesignOptionCombinationOfViews">SetDesignOptionCombinationOfViews</a>, and the options of a combination with <a href="../archicad-addon/#SetActiveDesignOptionsInCombinations">SetActiveDesignOptionsInCombinations</a>.':
        'Travaillez avec des vues enregistrées : lisez et définissez la combinaison qu’affiche une vue de la View Map avec <a href="../archicad-addon/#GetDesignOptionCombinationOfViews">GetDesignOptionCombinationOfViews</a> et <a href="../archicad-addon/#SetDesignOptionCombinationOfViews">SetDesignOptionCombinationOfViews</a>, et les options d’une combinaison avec <a href="../archicad-addon/#SetActiveDesignOptionsInCombinations">SetActiveDesignOptionsInCombinations</a>.',
    'Duplicate a design option or a design option set, as the duplicate button of the Design Options palette does':
        'Dupliquer une option de conception ou un jeu d’options de conception, comme le fait le bouton de duplication de la palette Design Options',
    'Create the set and its options with <a href="../archicad-addon/#CreateDesignOptionSets">CreateDesignOptionSets</a> and <a href="../archicad-addon/#CreateDesignOptions">CreateDesignOptions</a>. For the elements, list them with <a href="../archicad-addon/#GetElementsOfDesignOptions">GetElementsOfDesignOptions</a>, copy them with <a href="../archicad-addon/#CopyElements">CopyElements</a> and move the copies to the new option with <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a>.':
        'Créez le jeu et ses options avec <a href="../archicad-addon/#CreateDesignOptionSets">CreateDesignOptionSets</a> et <a href="../archicad-addon/#CreateDesignOptions">CreateDesignOptions</a>. Pour les éléments, listez-les avec <a href="../archicad-addon/#GetElementsOfDesignOptions">GetElementsOfDesignOptions</a>, copiez-les avec <a href="../archicad-addon/#CopyElements">CopyElements</a> et déplacez les copies dans la nouvelle option avec <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a>.',
    'Lock or colour the passive elements of design options, as the Design Options palette does':
        'Verrouiller ou colorer les éléments passifs des options de conception, comme le fait la palette Design Options',

    // Navigator and views
    'Navigator and views': 'Navigateur et vues',
    'Add an item to a publisher set': 'Ajouter un élément à un publisher set',
    'Add the items in Archicad\'s Organizer, then publish the set with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.':
        'Ajoutez les éléments dans l’Organizer d’Archicad, puis publiez le set avec <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.',
    'Rename a publisher set': 'Renommer un publisher set',
    'Rename the set in Archicad\'s Organizer. <a href="../archicad-addon/#GetPublisherSets">GetPublisherSets</a> reads the names, and <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> publishes a set by its name.':
        'Renommez le set dans l’Organizer d’Archicad. <a href="../archicad-addon/#GetPublisherSets">GetPublisherSets</a> lit les noms, et <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> publie un set par son nom.',
    'Change, rename or create a stored Model View Options combination': 'Modifier, renommer ou créer une combinaison enregistrée de Model View Options',
    'Read the combinations with <a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a>; change the options of the current window with <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a>.':
        'Lisez les combinaisons avec <a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a> ; modifiez les options de la fenêtre active avec <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a>.',
    'Create, change or import a dimension standard (Options &gt; Project Preferences &gt; Dimensions)':
        'Créer, modifier ou importer un standard de cotation (Options &gt; Project Preferences &gt; Dimensions)',
    'Read the dimension standards with <a href="../archicad-addon/#GetDimensionStandards">GetDimensionStandards</a> (from Archicad 27) and make them in Archicad by hand. A view takes an existing one by name with <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a>.':
        'Lisez les standards de cotation avec <a href="../archicad-addon/#GetDimensionStandards">GetDimensionStandards</a> (à partir d’Archicad 27) et créez-les à la main dans Archicad. Une vue prend un standard existant par son nom avec <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a>.',
    'Make a 3D style the current one': 'Faire d’un style 3D le style courant',
    'Give a view the 3D style with <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a> (<code>d3styleName</code>) and open that view with <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> (<code>navigatorItemId</code>, from Archicad 27).':
        'Donnez le style 3D à une vue avec <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a> (<code>d3styleName</code>) et ouvrez cette vue avec <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> (<code>navigatorItemId</code>, à partir d’Archicad 27).',
    'Read or set the floor plan cut plane or the structural analytical model settings saved in a view':
        'Lire ou régler le plan de coupe du plan d’étage ou les paramètres du modèle analytique structurel enregistrés dans une vue',
    'Set them in the view\'s View Settings in Archicad. The project\'s floor plan cut plane can be set with <a href="../archicad-addon/#SetProjectPreferences">SetProjectPreferences</a>.':
        'Réglez-les dans les View Settings de la vue dans Archicad. Le plan de coupe du plan d’étage du projet peut être réglé avec <a href="../archicad-addon/#SetProjectPreferences">SetProjectPreferences</a>.',
    'Tell a clone folder of the View Map from a normal folder': 'Distinguer un dossier clone de la View Map d’un dossier normal',
    'Read the View Map with <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a>: a clone folder is an item of type <code>UndefinedItem</code> that has a <code>sourceNavigatorItemId</code>, the Project Map folder it clones. Normal folders are <code>FolderItem</code>. Archicad has no flag for it, so this rule comes from what Archicad reports, not from the API.':
        'Lisez la View Map avec <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> : un dossier clone est un élément de type <code>UndefinedItem</code> qui a un <code>sourceNavigatorItemId</code>, le dossier de la Project Map qu’il clone. Les dossiers normaux sont <code>FolderItem</code>. Archicad n’a pas d’indicateur pour cela : cette règle vient de ce que renvoie Archicad, pas de l’API.',
    'Change the settings of an existing Layout Book subset (prefix, numbering style, start at, ...)':
        'Modifier les paramètres d’un sous-ensemble existant du Layout Book (préfixe, style de numérotation, début, ...)',
    'Read the subset with <a href="../archicad-addon/#GetLayoutSubsetSettings">GetLayoutSubsetSettings</a>, create a subset with the new settings with <a href="../archicad-addon/#CreateLayoutSubset">CreateLayoutSubset</a> and move the layouts into it with <a href="../archicad-addon/#MoveNavigatorItem">MoveNavigatorItem</a>. The old, empty subset is deleted in Archicad.':
        'Lisez le sous-ensemble avec <a href="../archicad-addon/#GetLayoutSubsetSettings">GetLayoutSubsetSettings</a>, créez un sous-ensemble avec les nouveaux paramètres avec <a href="../archicad-addon/#CreateLayoutSubset">CreateLayoutSubset</a> et déplacez-y les layouts avec <a href="../archicad-addon/#MoveNavigatorItem">MoveNavigatorItem</a>. L’ancien sous-ensemble, désormais vide, se supprime dans Archicad.',
    'Make a folder in the Project Map, or move a section, elevation, worksheet or detail into one (Archicad 30)':
        'Créer un dossier dans la Project Map, ou y ranger une coupe, une façade, une feuille de travail ou un détail (Archicad 30)',
    'Make the folders and move the viewpoints in Archicad’s Navigator. <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> reads them (type <code>FolderItem</code>), <a href="../archicad-addon/#RenameNavigatorItem">RenameNavigatorItem</a> renames them and <a href="../archicad-addon/#CloneProjectMapItemToViewMap">CloneProjectMapItemToViewMap</a> clones them to the View Map.':
        'Créez les dossiers et rangez-y les vues dans le Navigateur d’Archicad. <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> les lit (type <code>FolderItem</code>), <a href="../archicad-addon/#RenameNavigatorItem">RenameNavigatorItem</a> les renomme et <a href="../archicad-addon/#CloneProjectMapItemToViewMap">CloneProjectMapItemToViewMap</a> les clone dans la View Map.',

    // Project and files
    'Project and files': 'Projet et fichiers',
    'Undo or redo, as Edit &gt; Undo does': 'Annuler ou rétablir, comme Edit &gt; Undo',
    'Most Tapir commands change the model in an undo step, so the user can undo them in Archicad; the command reference says which cannot be undone. Save the project with <a href="../archicad-addon/#SaveProject">SaveProject</a> before a script that may need to be taken back.':
        'La plupart des commandes Tapir modifient le modèle en une étape d’annulation, que l’utilisateur peut donc annuler dans Archicad ; la référence des commandes indique celles qui ne peuvent pas l’être. Enregistrez le projet avec <a href="../archicad-addon/#SaveProject">SaveProject</a> avant un script que vous pourriez devoir défaire.',
    'Copy and paste through the clipboard': 'Copier et coller par le presse-papiers',
    'In a project, copy 2D elements to another view with <a href="../archicad-addon/#CopyElementsToDatabase">CopyElementsToDatabase</a>. Between projects, save the elements as a module with <a href="../archicad-addon/#SaveAsModuleFile">SaveAsModuleFile</a>, place it in the other project with <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> and <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a>, and, to keep plain elements, <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>.':
        'Dans un projet, copiez des éléments 2D vers une autre vue avec <a href="../archicad-addon/#CopyElementsToDatabase">CopyElementsToDatabase</a>. Entre projets, enregistrez les éléments comme module avec <a href="../archicad-addon/#SaveAsModuleFile">SaveAsModuleFile</a>, placez-le dans l’autre projet avec <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> et <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a> puis, pour garder de simples éléments, <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>.',
    'Merge a file into the project, as File &gt; Interoperability &gt; Merge does': 'Fusionner un fichier dans le projet, comme le fait File &gt; Interoperability &gt; Merge',
    'Place the file as a hotlink with <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> and <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a>, then <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>.':
        'Placez le fichier comme hotlink avec <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> et <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a>, puis <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>.',
    'Save a copy of a Teamwork (BIMcloud) project as a current-version .pln and keep working in the shared project, or open a shared project from a script':
        'Enregistrer une copie d’un projet Teamwork (BIMcloud) en .pln de la version actuelle et continuer à travailler dans le projet partagé, ou ouvrir un projet partagé depuis un script',
    'Back the project up as an archive with <a href="../archicad-addon/#SaveProjectAsArchive">SaveProjectAsArchive</a>, which keeps the shared project open; with <code>includeLibraryParts</code> false the archive leaves out the full library and stays small, and on Archicad 27 it still held every library part placed in the project (151 MB instead of 1049 MB, in about 45 s). Do not use <a href="../archicad-addon/#SaveProject">SaveProject</a> with <code>projectPath</code> in a Teamwork project: the window switches to the new .pln while Archicad still behaves and reports as Teamwork, and the shared project has to be opened again from BIMcloud by hand. Open shared projects in Archicad, with Open/Join Teamwork Project.':
        'Sauvegardez le projet en archive avec <a href="../archicad-addon/#SaveProjectAsArchive">SaveProjectAsArchive</a>, qui laisse le projet partagé ouvert ; avec <code>includeLibraryParts</code> à false, l’archive ne contient pas la bibliothèque complète et reste petite, et sous Archicad 27 elle contenait pourtant tous les éléments de bibliothèque placés dans le projet (151 Mo au lieu de 1049 Mo, en 45 s environ). N’utilisez pas <a href="../archicad-addon/#SaveProject">SaveProject</a> avec <code>projectPath</code> dans un projet Teamwork : la fenêtre passe au nouveau .pln alors qu’Archicad se comporte et se déclare toujours en Teamwork, et il faut rouvrir le projet partagé depuis BIMcloud à la main. Ouvrez les projets partagés dans Archicad, avec Open/Join Teamwork Project.',
    'Open an archive (.pla) from a script without a dialog': 'Ouvrir une archive (.pla) depuis un script sans dialogue',
    'Open the archive with <a href="../archicad-addon/#OpenProject">OpenProject</a> while someone is at Archicad to answer its dialog for the archive\'s library parts (read them from the archive, extract them into a folder, or pick a library).':
        'Ouvrez l’archive avec <a href="../archicad-addon/#OpenProject">OpenProject</a> pendant que quelqu’un est devant Archicad pour répondre à son dialogue sur les éléments de bibliothèque de l’archive (les lire depuis l’archive, les extraire dans un dossier ou choisir une bibliothèque).',
    'Delete one offset modifier of a profile': 'Supprimer un seul modificateur de décalage d’un profil',
    'Rebuild the profile with <a href="../archicad-addon/#CreateProfiles">CreateProfiles</a>\' <code>replaceSkins</code> and <code>newSkins</code>, which drops every modifier, then add the ones to keep again with <code>newProfileModifiers</code> (Archicad 27 and later).':
        'Reconstruisez le profil avec <code>replaceSkins</code> et <code>newSkins</code> de <a href="../archicad-addon/#CreateProfiles">CreateProfiles</a>, ce qui supprime tous les modificateurs, puis ajoutez à nouveau ceux à garder avec <code>newProfileModifiers</code> (Archicad 27 et suivants).',
    'Import an IFC translator from a file into the project, or export one to a file':
        'Importer un traducteur IFC d’un fichier dans le projet, ou en exporter un vers un fichier',
    'Keep the office translator in the project template, so new projects have it, and bring it into older projects once with Import… in the IFC Translators dialog. A script can check that a project has it with <a href="../archicad-addon/#GetIFCExportTranslators">GetIFCExportTranslators</a> and export with it by name with <a href="../archicad-addon/#IFCFileOperation">IFCFileOperation</a>.':
        'Gardez le traducteur du bureau dans le gabarit de projet, pour que les nouveaux projets l’aient, et importez-le une fois dans les projets plus anciens avec Import… dans la boîte de dialogue IFC Translators. Un script peut vérifier qu’un projet l’a avec <a href="../archicad-addon/#GetIFCExportTranslators">GetIFCExportTranslators</a> et exporter avec lui, par son nom, avec <a href="../archicad-addon/#IFCFileOperation">IFCFileOperation</a>.',

    // Documents and publishing
    'Documents and publishing': 'Documents et publication',
    'Read the rows of an Interactive Schedule': 'Lire les lignes d’un Interactive Schedule',
    'Build the list yourself: find the elements with <a href="../archicad-addon/#GetElementsByType">GetElementsByType</a> and read their values with <a href="../archicad-addon/#GetPropertyValuesOfElements">GetPropertyValuesOfElements</a> or <a href="../archicad-addon/#GetQuantitiesOfElements">GetQuantitiesOfElements</a>. The <a href="../scripts/">built-in scripts</a> Room Finishes Schedule and Material Take-Off build such lists.':
        'Construisez la liste vous-même : trouvez les éléments avec <a href="../archicad-addon/#GetElementsByType">GetElementsByType</a> et lisez leurs valeurs avec <a href="../archicad-addon/#GetPropertyValuesOfElements">GetPropertyValuesOfElements</a> ou <a href="../archicad-addon/#GetQuantitiesOfElements">GetQuantitiesOfElements</a>. Les <a href="../scripts/">scripts intégrés</a> Room Finishes Schedule et Material Take-Off construisent de telles listes.',
    'Export an Interactive Schedule': 'Exporter un Interactive Schedule',
    'Put the schedule in a publisher set in Archicad once, then publish that set with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.':
        'Placez une fois le tableau dans un publisher set dans Archicad, puis publiez ce set avec <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.',
    'Choose the output format (PDF, DWG, DXF …) of a publisher set per call':
        'Choisir le format de sortie (PDF, DWG, DXF …) d’un publisher set à chaque appel',
    'Make one publisher set per format in Archicad’s Organizer once, then publish the one you need with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>; its answer lists the files written (<code>writtenFiles</code>).':
        'Créez une fois un publisher set par format dans l’Organizer d’Archicad, puis publiez celui dont vous avez besoin avec <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> ; sa réponse liste les fichiers écrits (<code>writtenFiles</code>).',
    'Create a revision Change without placing a Change Marker, or change the ID or description of an existing Change':
        'Créer un Change de révision sans placer de Change Marker, ou modifier l’ID ou la description d’un Change existant',
    'Create the Change together with its first marker with <a href="../archicad-addon/#CreateChangeMarkers">CreateChangeMarkers</a> (createChange). To change an existing Change, use Archicad’s Change Manager.':
        'Créez le Change avec son premier marqueur grâce à <a href="../archicad-addon/#CreateChangeMarkers">CreateChangeMarkers</a> (createChange). Pour modifier un Change existant, utilisez le Change Manager d’Archicad.',
    'Set the custom scheme fields of a revision Change': 'Renseigner les champs de schéma personnalisés d’un Change de révision',
    'Fill them in Archicad’s Change Manager; <a href="../archicad-addon/#GetRevisionChanges">GetRevisionChanges</a> reads them back.':
        'Remplissez-les dans le Change Manager d’Archicad ; <a href="../archicad-addon/#GetRevisionChanges">GetRevisionChanges</a> les relit.',
    'Add elements to a revision Change, or remove them from it':
        'Ajouter des éléments à un Change de révision, ou les en retirer',
    'Add them in Archicad’s Change Manager; <a href="../archicad-addon/#GetRevisionChangesOfElements">GetRevisionChangesOfElements</a> reads which Changes an element belongs to.':
        'Ajoutez-les dans le Change Manager d’Archicad ; <a href="../archicad-addon/#GetRevisionChangesOfElements">GetRevisionChangesOfElements</a> lit à quels Changes appartient un élément.',
    'Set the boundary pen of a Detail or Worksheet marker, or give it an Element ID':
        'Définir la plume du contour d’un marqueur de détail ou de feuille de travail, ou lui donner un ID d’élément',
    'Set the pen in Archicad’s Detail or Worksheet Settings. <a href="../archicad-addon/#ModifyDetailMarkers">ModifyDetailMarkers</a> sets the marker symbol’s pen (<code>markerPenIndex</code>) and the reference ID (<code>id</code>).':
        'Définissez la plume dans les réglages de détail ou de feuille de travail d’Archicad. <a href="../archicad-addon/#ModifyDetailMarkers">ModifyDetailMarkers</a> définit la plume du symbole du marqueur (<code>markerPenIndex</code>) et l’ID de référence (<code>id</code>).',

    // Library parts and GDL
    'Library parts and GDL': 'Objets de bibliothèque et GDL',
    'Run a 2D GDL script given as text, as <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> does with a 3D script':
        'Exécuter un script GDL 2D donné sous forme de texte, comme <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> le fait pour un script 3D',
    'Save the script in a library part with <a href="../archicad-addon/#CreateLibraryParts">CreateLibraryParts</a> (or <a href="../archicad-addon/#SetLibraryPartScripts">SetLibraryPartScripts</a>), then draw its 2D symbol with <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a>.':
        'Enregistrez le script dans un objet de bibliothèque avec <a href="../archicad-addon/#CreateLibraryParts">CreateLibraryParts</a> (ou <a href="../archicad-addon/#SetLibraryPartScripts">SetLibraryPartScripts</a>), puis dessinez son symbole 2D avec <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a>.',
    'Get the error message and the line number when a GDL script fails':
        'Obtenir le message d’erreur et le numéro de ligne quand un script GDL échoue',
    'Check whether the script runs with <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> (3D) or <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a> (2D). To see the error, open the library part in Archicad’s GDL editor with <a href="../archicad-addon/#OpenLibraryPartInEditor">OpenLibraryPartInEditor</a> (from Archicad 27).':
        'Vérifiez que le script s’exécute avec <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> (3D) ou <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a> (2D). Pour voir l’erreur, ouvrez l’objet dans l’éditeur GDL d’Archicad avec <a href="../archicad-addon/#OpenLibraryPartInEditor">OpenLibraryPartInEditor</a> (à partir d’Archicad 27).',

    // Archicad's interface
    'Archicad\'s interface': 'L’interface d’Archicad',
    'Read the text of the Session Report window': 'Lire le texte de la fenêtre Session Report',
    'Open the window for the user with <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> and windowType \'Report\' (from Archicad 26).':
        'Ouvrez la fenêtre pour l’utilisateur avec <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> et windowType \'Report\' (à partir d’Archicad 26).',
    'Close a window or tab of Archicad, such as a layout, section or worksheet':
        'Fermer une fenêtre ou un onglet d’Archicad, comme une mise en page, une coupe ou une feuille de travail',
    'Close it in Archicad. A script can switch to another window with <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a>; <a href="../archicad-addon/#CloseWindows">CloseWindows</a> says the window cannot be closed.':
        'Fermez-la dans Archicad. Un script peut passer à une autre fenêtre avec <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> ; <a href="../archicad-addon/#CloseWindows">CloseWindows</a> indique que la fenêtre ne peut pas être fermée.',
    'Get the outcome of an Action Center check': 'Obtenir le résultat d’une vérification de l’Action Center',
    'Run the check with <a href="../archicad-addon/#RunActionCenterChecks">RunActionCenterChecks</a>; Archicad shows the Action Center when it found an issue. For the hotlink check, read the state of each source with <a href="../archicad-addon/#GetHotlinkSourceStatus">GetHotlinkSourceStatus</a> (from Archicad 27).':
        'Lancez la vérification avec <a href="../archicad-addon/#RunActionCenterChecks">RunActionCenterChecks</a> ; Archicad affiche l’Action Center s’il a trouvé un problème. Pour la vérification des hotlinks, lisez l’état de chaque source avec <a href="../archicad-addon/#GetHotlinkSourceStatus">GetHotlinkSourceStatus</a> (à partir d’Archicad 27).',
    'Load a new add-on (.apx or .bundle) while Archicad runs, from an add-on or a script':
        'Charger un nouvel add-on (.apx ou .bundle) pendant qu’Archicad tourne, depuis un add-on ou un script',
    'Add it in Archicad\'s Add-On Manager (Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add). An add-on that is already loaded is replaced only after Archicad quits, as the Tapir Installer does when it updates Tapir.':
        'Ajoutez-le dans l’Add-On Manager d’Archicad (Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add). Un add-on déjà chargé n’est remplacé qu’après la fermeture d’Archicad, comme le fait le Tapir Installer quand il met Tapir à jour.',

    'Set the profile modifier values, or the stretched width and height, of a wall, beam or column that uses a profile':
        'Définir les valeurs des modificateurs de profil, ou la largeur et la hauteur étirées, d\'un mur, d\'une poutre ou d\'un poteau qui utilise un profil',
    'Read them with <a href="../archicad-addon/#GetProfileValuesOfElements">GetProfileValuesOfElements</a>. To change them, change the profile with <a href="../archicad-addon/#CreateProfiles">CreateProfiles</a> (a copy for these elements, or the profile itself), or set them in the settings of the element in Archicad.':
        'Lisez-les avec <a href="../archicad-addon/#GetProfileValuesOfElements">GetProfileValuesOfElements</a>. Pour les changer, modifiez le profil avec <a href="../archicad-addon/#CreateProfiles">CreateProfiles</a> (une copie pour ces éléments, ou le profil lui-même), ou réglez-les dans les paramètres de l\'élément dans Archicad.',
    'Read or set how a grid element is shown in sections, elevations and interior elevations: its vertical extent and its markers at the top and bottom':
        'Lire ou définir comment un élément de grille est affiché dans les coupes, les façades et les élévations intérieures : son étendue verticale et ses marqueurs en haut et en bas',
    'Select the grid elements in Archicad and set it for all of them at once in their settings dialog.':
        'Sélectionnez les éléments de grille dans Archicad et réglez-le pour tous à la fois dans leur boîte de dialogue de paramètres.',
    'Read the settings of an IFC translator, such as its type mapping and property mapping, for example to check them as the IFC conformity check of the Missing BIM Data report does':
        'Lire les réglages d\'un traducteur IFC, comme son mappage de types et son mappage de propriétés, par exemple pour les vérifier comme le fait le contrôle de conformité IFC du rapport sur les données BIM manquantes',
    'Check what the translator gives the elements instead: their IFC type with <a href="../archicad-addon/#GetIFCTypeOfElements">GetIFCTypeOfElements</a>, and from Archicad 28 the properties and classification references the preview translator maps to them with <a href="../archicad-addon/#GetIFCPropertiesOfElements">GetIFCPropertiesOfElements</a> and <a href="../archicad-addon/#GetIFCClassificationReferencesOfElements">GetIFCClassificationReferencesOfElements</a>. <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> shows whether the properties a mapping needs exist in the project.':
        'Vérifiez plutôt ce que le traducteur donne aux éléments : leur type IFC avec <a href="../archicad-addon/#GetIFCTypeOfElements">GetIFCTypeOfElements</a>, et à partir d\'Archicad 28 les propriétés et les références de classification que le traducteur d\'aperçu leur associe avec <a href="../archicad-addon/#GetIFCPropertiesOfElements">GetIFCPropertiesOfElements</a> et <a href="../archicad-addon/#GetIFCClassificationReferencesOfElements">GetIFCClassificationReferencesOfElements</a>. <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> montre si les propriétés dont un mappage a besoin existent dans le projet.',
    'Find the graphic override rules, Interactive Schedules and SAF translators that refer to a property or classification that no longer exists, as the Missing BIM Data report does':
        'Trouver les règles de remplacement graphique, les nomenclatures interactives et les traducteurs SAF qui renvoient à une propriété ou une classification qui n\'existe plus, comme le fait le rapport sur les données BIM manquantes',
    'For graphic override rules (from Archicad 27): read the criterion of each rule with <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> (includeCriterion) and compare the properties and classifications it tests with <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> and <a href="../archicad-addon/#GetAllClassificationSystems">GetAllClassificationSystems</a>. For Interactive Schedules and SAF translators: nothing yet.':
        'Pour les règles de remplacement graphique (à partir d\'Archicad 27) : lisez le critère de chaque règle avec <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> (includeCriterion) et comparez les propriétés et les classifications qu\'il teste avec <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> et <a href="../archicad-addon/#GetAllClassificationSystems">GetAllClassificationSystems</a>. Pour les nomenclatures interactives et les traducteurs SAF : rien pour l\'instant.',
    'Export and import, all at once, the settings that the dialogs of Archicad save as XML (properties, classifications, the Layout Book, graphic overrides, Model View Options, IFC and DWG translators), to keep several projects in sync':
        'Exporter et importer en une fois les réglages que les dialogues d\'Archicad enregistrent en XML (propriétés, classifications, le Classeur de mises en page, remplacements graphiques, options de vue du modèle, traducteurs IFC et DWG), pour garder plusieurs projets synchronisés',
    'Copy what the API can write, one kind at a time, in one script run against each project: properties and classifications from their XML files with <a href="../archicad-addon/#ImportPropertiesXml">ImportPropertiesXml</a> and <a href="../archicad-addon/#ImportClassificationsXml">ImportClassificationsXml</a>; attributes from another project with <a href="../archicad-addon/#ImportAttributesFromProject">ImportAttributesFromProject</a>; graphic override rules with <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> and <a href="../archicad-addon/#CreateGraphicOverrideRules">CreateGraphicOverrideRules</a>; Project Info with <a href="../archicad-addon/#GetProjectInfoFields">GetProjectInfoFields</a> and <a href="../archicad-addon/#SetProjectInfoField">SetProjectInfoField</a>; Favorites with <a href="../archicad-addon/#ExportFavorites">ExportFavorites</a> and <a href="../archicad-addon/#ImportFavorites">ImportFavorites</a>. The Layout Book, Model View Options and the translators: nothing yet.':
        'Copiez ce que l\'API peut écrire, un type à la fois, dans un script lancé sur chaque projet : les propriétés et les classifications depuis leurs fichiers XML avec <a href="../archicad-addon/#ImportPropertiesXml">ImportPropertiesXml</a> et <a href="../archicad-addon/#ImportClassificationsXml">ImportClassificationsXml</a> ; les attributs d\'un autre projet avec <a href="../archicad-addon/#ImportAttributesFromProject">ImportAttributesFromProject</a> ; les règles de remplacement graphique avec <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> et <a href="../archicad-addon/#CreateGraphicOverrideRules">CreateGraphicOverrideRules</a> ; les infos du projet avec <a href="../archicad-addon/#GetProjectInfoFields">GetProjectInfoFields</a> et <a href="../archicad-addon/#SetProjectInfoField">SetProjectInfoField</a> ; les favoris avec <a href="../archicad-addon/#ExportFavorites">ExportFavorites</a> et <a href="../archicad-addon/#ImportFavorites">ImportFavorites</a>. Le Classeur de mises en page, les options de vue du modèle et les traducteurs : rien pour l\'instant.',


    'Found something else the Archicad API cannot do? Say so in an issue, with the DevKit headers you checked, and it is added here. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues/new/choose">Open an issue</a>':
        'Vous avez trouvé autre chose que l’API Archicad ne sait pas faire ? Signalez-le dans une issue, avec les en-têtes du DevKit que vous avez vérifiés, et ce sera ajouté ici. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues/new/choose">Ouvrir une issue</a>',
    'Be told cheaply that the model was edited, without reacting to zooming, orbiting or selecting':
        'Être averti à peu de frais que le modèle a été modifié, sans réagir au zoom, à l’orbite ni à la sélection',
    'Poll <a href="../archicad-addon/#GetElementChangesSince">GetElementChangesSince</a> with a stamp from <a href="../archicad-addon/#CaptureElementState">CaptureElementState</a>, or have the changes of just the elements you need sent to you with <a href="../archicad-addon/#SetElementNotificationClient">SetElementNotificationClient</a> (<code>elementsToObserve</code>); its <code>notifyOnNewElement</code> reports new elements on a model of any size.':
        'Interrogez régulièrement <a href="../archicad-addon/#GetElementChangesSince">GetElementChangesSince</a> avec un tampon de <a href="../archicad-addon/#CaptureElementState">CaptureElementState</a>, ou faites-vous envoyer les modifications des seuls éléments dont vous avez besoin avec <a href="../archicad-addon/#SetElementNotificationClient">SetElementNotificationClient</a> (<code>elementsToObserve</code>) ; son <code>notifyOnNewElement</code> signale les nouveaux éléments sur un modèle de toute taille.',
    'Save a picture of a window at a chosen resolution or line weight, so thin dotted and dashed lines stay visible':
        'Enregistrer une image d’une fenêtre à une résolution ou une épaisseur de trait choisie, pour que les traits fins pointillés et tiretés restent visibles',
    'Zoom in first with <a href="../archicad-addon/#SetZoom">SetZoom</a> or <a href="../archicad-addon/#ZoomToElements">ZoomToElements</a>, or make the Archicad window larger, then save with <a href="../archicad-addon/#SaveCurrentWindowAsImage">SaveCurrentWindowAsImage</a>; for print quality, publish an image or a PDF with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.':
        'Zoomez d’abord avec <a href="../archicad-addon/#SetZoom">SetZoom</a> ou <a href="../archicad-addon/#ZoomToElements">ZoomToElements</a>, ou agrandissez la fenêtre d’Archicad, puis enregistrez avec <a href="../archicad-addon/#SaveCurrentWindowAsImage">SaveCurrentWindowAsImage</a> ; pour une qualité d’impression, publiez une image ou un PDF avec <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.',
    'Read the Drawing Manager status of a drawing placed on a master layout':
        'Lire le statut dans le Drawing Manager d’un dessin placé sur une mise en page modèle',
    'Check it in the Drawing Manager of Archicad. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> still reads the source and path of the drawing, and leaves out its <code>status</code>.':
        'Vérifiez-le dans le Drawing Manager d’Archicad. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> lit toujours la source et le chemin du dessin, et omet son <code>status</code>.',
    'Read the voltage drop of an electrical circuit in volts or percent':
        'Lire la chute de tension d’un circuit électrique en volts ou en pourcentage',
    'Work it out yourself from the circuit\'s <code>demandLoad</code>, <code>voltage</code> and <code>estimatedCableLength</code> in <a href="../archicad-addon/#GetElectricalCircuits">GetElectricalCircuits</a> and the <code>crossSectionalArea</code> of its wiring type in <a href="../archicad-addon/#GetElectricalProjectSettings">GetElectricalProjectSettings</a>; for one phase about 2 × length × current (<code>demandLoad</code> / <code>voltage</code>) × 0.0175 / area volts for copper. The <code>voltageDrop</code> Archicad gives is not one.':
        'Calculez-la vous-même à partir de <code>demandLoad</code>, <code>voltage</code> et <code>estimatedCableLength</code> du circuit dans <a href="../archicad-addon/#GetElectricalCircuits">GetElectricalCircuits</a> et de la <code>crossSectionalArea</code> de son type de câblage dans <a href="../archicad-addon/#GetElectricalProjectSettings">GetElectricalProjectSettings</a> ; en monophasé, environ 2 × longueur × courant (<code>demandLoad</code> / <code>voltage</code>) × 0,0175 / section volts pour le cuivre. Le <code>voltageDrop</code> que donne Archicad n’en est pas une.',
    'Turn a straight or trapezoid wall into a polygonal one, or back':
        'Transformer un mur droit ou trapézoïdal en mur polygonal, ou l\'inverse',
    'Create the new wall with <a href="../archicad-addon/#CreateWalls">CreateWalls</a> (<code>geometryType</code> <code>Polygonal</code> and <code>polygonOutline</code>) and delete the old one with <a href="../archicad-addon/#DeleteElements">DeleteElements</a>. <a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> changes the outline of a wall that is already polygonal.':
        'Créez le nouveau mur avec <a href="../archicad-addon/#CreateWalls">CreateWalls</a> (<code>geometryType</code> <code>Polygonal</code> et <code>polygonOutline</code>) et supprimez l\'ancien avec <a href="../archicad-addon/#DeleteElements">DeleteElements</a>. <a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> modifie le contour d\'un mur déjà polygonal.',
    'Set the direct fillet of a railing node’s rail connection models':
        'Définir le raccord direct des modèles de raccord de lisses d’un nœud de garde-corps',
    'Nothing yet: <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> sets the other settings of the rail connection models and reports the direct fillet as not kept.':
        'Rien pour l’instant : <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> définit les autres réglages des modèles de raccord et signale que le raccord direct n’est pas conservé.',
    'Set the handrail models of a railing’s default segment, the models of the rails and handrails added to a segment, or show a segment’s default rail or handrail through its model':
        'Définir les modèles de main courante du segment par défaut d’un garde-corps, les modèles des lisses et mains courantes ajoutées à un segment, ou afficher la lisse ou la main courante par défaut d’un segment via son modèle',
    'Change the rails and handrails a segment has with <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> (<code>segments[].rails</code> and <code>handrails</code>), and its default rail and handrail models with <code>railModel</code> and <code>handrailModel</code>.':
        'Modifiez les lisses et mains courantes d’un segment avec <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> (<code>segments[].rails</code> et <code>handrails</code>), et ses modèles par défaut avec <code>railModel</code> et <code>handrailModel</code>.',
    'Choose the library part of the rail ends or rail connections of a railing node model':
        'Choisir l’élément de bibliothèque des extrémités ou des raccords de lisses d’un modèle de nœud',
    'Create the railing from a favorite or from a railing that already uses that library part, with <code>favoriteName</code> or <code>templateElementId</code> of <a href="../archicad-addon/#CreateRailings">CreateRailings</a>.':
        'Créez le garde-corps à partir d’un favori ou d’un garde-corps qui utilise déjà cet élément, avec <code>favoriteName</code> ou <code>templateElementId</code> de <a href="../archicad-addon/#CreateRailings">CreateRailings</a>.',
    'Give the default segment of a railing on a Right reference line a lateral offset with the sign written':
        'Donner au segment par défaut d’un garde-corps à ligne de référence à droite un décalage latéral avec le signe écrit',
    'Write the offset with the opposite sign: Archicad stores it negated on a Right reference line. <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> reports the stored value.':
        'Écrivez le décalage avec le signe opposé : Archicad le stocke inversé avec une ligne de référence à droite. <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> renvoie la valeur stockée.'
});
