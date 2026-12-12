/* Español: the API limits page (limits/index.html). The Evidence column (headers and function names)
   stays English. See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'What the Archicad API can\'t do | Tapir': 'Lo que la API de Archicad no puede hacer | Tapir',
    'What people ask for that Graphisoft\'s Archicad API does not offer, such as undo or the clipboard, each with what to do instead and the DevKit evidence.':
        'Lo que se pide y la API de Archicad de Graphisoft no ofrece, como deshacer o el portapapeles, cada uno con lo que puede hacer en su lugar y la prueba en el DevKit.',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / API limits': '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Límites de la API',
    'What the Archicad API <em>can\'t do.</em>': 'Lo que la API de Archicad <em>no puede hacer.</em>',
    'Tapir uses the Archicad API that Graphisoft publishes for add-ons, and covers all of it that can be a JSON command. What that API does not offer, Tapir cannot offer either. This page lists what people ask for that is not in it, with what to do instead.':
        'Tapir usa la API de Archicad que Graphisoft publica para los add-ons, y cubre todo lo que de ella puede ser un comando JSON. Lo que esa API no ofrece, Tapir tampoco puede ofrecerlo. Esta página enumera lo que se pide y no está en ella, con lo que puede hacer en su lugar.',

    // The list
    'The <em>list.</em>': 'La <em>lista.</em>',
    'It is also what Tapir would like the Archicad API to offer, and the list Tapir sends to Graphisoft. Every row was checked in the headers of the Archicad API DevKits of Archicad 25 to 30, the versions Tapir is built for; the Evidence column names the headers and functions.':
        'Es también lo que a Tapir le gustaría que ofreciera la API de Archicad, y la lista que Tapir envía a Graphisoft. Cada fila se comprobó en las cabeceras de los DevKits de la API de Archicad 25 a 30, las versiones para las que se compila Tapir; la columna Prueba nombra las cabeceras y funciones.',
    'What people want': 'Lo que se pide',
    'Status': 'Estado',
    'What to do instead': 'Qué hacer en su lugar',
    'Evidence': 'Prueba',
    'Issue': 'Issue',
    'Not possible': 'No es posible',
    'Partly possible': 'Posible en parte',
    'Workaround': 'Alternativa',
    'Nothing yet': 'Nada por ahora',
    'Not documented': 'No documentado',
    'Most Tapir commands change the model in an undo step, so the user can undo them in Archicad; the command reference says which cannot be undone. Save the project with <a href="../archicad-addon/#SaveProject">SaveProject</a> before a script that may need to be taken back.':
        'La mayoría de los comandos de Tapir cambian el modelo en un paso de deshacer, así que el usuario puede deshacerlos en Archicad; la referencia de comandos indica cuáles no se pueden deshacer. Guarde el proyecto con <a href="../archicad-addon/#SaveProject">SaveProject</a> antes de un script que quizá tenga que revertir.',
    'Found something else the Archicad API cannot do? Say so in an issue, with the DevKit headers you checked, and it is added here. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues/new/choose">Open an issue</a>':
        '¿Ha encontrado algo más que la API de Archicad no puede hacer? Dígalo en un issue, con las cabeceras del DevKit que comprobó, y se añadirá aquí. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues/new/choose">Abrir un issue</a>',

    // The rows: written by tools/generate_limits_page.py from docs/limits/rows/. Do not edit below this line.

    // Elements
    'Elements': 'Elementos',
    'Explode an element into its parts, as Edit &gt; Reshape &gt; Explode into Current View does':
        'Descomponer un elemento en sus partes, como hace Edit &gt; Reshape &gt; Explode into Current View',
    'Anchor the sill or header of a window or door to the project zero or to a reference level':
        'Anclar el antepecho o el dintel de una ventana o puerta al cero del proyecto o a un nivel de referencia',
    'Anchor it to a story with <code>verticalLink</code> <code>SillToStory</code> or <code>HeaderToStory</code> in <a href="../archicad-addon/#ModifyWindows">ModifyWindows</a> or <a href="../archicad-addon/#ModifyDoors">ModifyDoors</a>, and work out the height from the story level (<a href="../archicad-addon/#GetStories">GetStories</a>).':
        'Ánclelo a una planta con <code>verticalLink</code> <code>SillToStory</code> o <code>HeaderToStory</code> en <a href="../archicad-addon/#ModifyWindows">ModifyWindows</a> o <a href="../archicad-addon/#ModifyDoors">ModifyDoors</a>, y calcule la altura a partir de la cota de la planta (<a href="../archicad-addon/#GetStories">GetStories</a>).',
    'A camera with a name of its own, or an axonometric camera':
        'Una cámara con nombre propio, o una cámara axonométrica',
    'Name the Camera Set the camera is in. For an axonometric view, set the 3D window with <a href="../archicad-addon/#Set3DProjectionSettings">Set3DProjectionSettings</a>.':
        'Ponga nombre al Camera Set en el que está la cámara. Para una vista axonométrica, ajuste la ventana 3D con <a href="../archicad-addon/#Set3DProjectionSettings">Set3DProjectionSettings</a>.',
    'Move a camera, or make it a two-point perspective':
        'Mover una cámara o convertirla en una perspectiva de dos puntos',
    'Place a new camera where it should be with <a href="../archicad-addon/#CreateCameras">CreateCameras</a> and delete the old one with <a href="../archicad-addon/#DeleteElements">DeleteElements</a>; set the two-point perspective in Archicad’s Camera Settings. <a href="../archicad-addon/#ModifyCameras">ModifyCameras</a> changes the height, view cone, roll angle, sun, pen and wait frames of a camera.':
        'Coloque una cámara nueva donde debe estar con <a href="../archicad-addon/#CreateCameras">CreateCameras</a> y borre la antigua con <a href="../archicad-addon/#DeleteElements">DeleteElements</a>; ajuste la perspectiva de dos puntos en la configuración de cámara de Archicad. <a href="../archicad-addon/#ModifyCameras">ModifyCameras</a> cambia la altura, el cono de visión, el ángulo de giro, el sol, la pluma y los fotogramas de espera de una cámara.',
    'Rename a Camera Set, or make another Camera Set the active one':
        'Renombrar un Camera Set o hacer activo otro Camera Set',
    'Rename it and make it active in Archicad. <a href="../archicad-addon/#CreateCameraSets">CreateCameraSets</a> names a new Camera Set and makes it the active one (<code>isActive</code>).':
        'Renómbrelo y actívelo en Archicad. <a href="../archicad-addon/#CreateCameraSets">CreateCameraSets</a> da nombre a un Camera Set nuevo y lo hace el activo (<code>isActive</code>).',
    'Remove one direction of a trim between two roofs or shells that trim each other':
        'Quitar una sola dirección de un recorte entre dos cubiertas o láminas que se recortan mutuamente',
    'Remove the trim with <a href="../archicad-addon/#RemoveElementTrims">RemoveElementTrims</a>, which removes both directions, then trim the other direction again with <a href="../archicad-addon/#TrimElements">TrimElements</a>.':
        'Quite el recorte con <a href="../archicad-addon/#RemoveElementTrims">RemoveElementTrims</a>, que quita ambas direcciones, y luego vuelva a recortar la otra dirección con <a href="../archicad-addon/#TrimElements">TrimElements</a>.',
    'Switch a mesh\'s cover fill to the fill of its surface material (Vectorial 3D Hatch)':
        'Cambiar el relleno de cubierta de una malla al relleno de su material de superficie (sombreado vectorial 3D)',
    'Read it as <code>floorFill.use3DHatching</code> with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and set it in the Mesh Settings dialog.':
        'Léalo como <code>floorFill.use3DHatching</code> con <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> y ajústelo en el diálogo de configuración de la malla.',
    'Read or set the joint type (Vertical Cut and the others) and the dx offset of a stair structure':
        'Leer o fijar el tipo de unión (Vertical Cut y los demás) y el desfase dx de una estructura de escalera',
    'Change the baseline of an existing stair (move a flight end, a landing or a winder) and keep its GUID':
        'Cambiar la línea base de una escalera existente (mover el extremo de un tramo, un rellano o unos peldaños compensados) y conservar su GUID',
    'Recreate the stair on the new baseline with <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a>, which keeps its settings, Element ID, classifications, categories, properties and solid element operations, and returns the old and the new GUID. Its labels are lost.':
        'Vuelva a crear la escalera sobre la nueva línea base con <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a>, que conserva sus ajustes, ID de elemento, clasificaciones, categorías, propiedades y operaciones de elementos sólidos, y devuelve el GUID antiguo y el nuevo. Sus etiquetas se pierden.',
    'Set the left and right boundaries or the walking line of a stair (a custom outline, or a walking line off the middle of the flight)':
        'Fijar los límites izquierdo y derecho o la línea de huella de una escalera (un contorno propio, o una línea de huella fuera del centro del tramo)',
    'Archicad lays them out from the baseline and the flight width: change the baseline with <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a> or the flight width with <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>. The walking line stays in the middle of the flight. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them.':
        'Archicad los traza a partir de la línea base y del ancho del tramo: cambie la línea base con <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a> o el ancho del tramo con <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>. La línea de huella se queda en el centro del tramo. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> los lee.',
    'Show the stair numbering or the UP/DOWN text in the reflected ceiling plan display of a stair':
        'Mostrar la numeración o el texto SUBE/BAJA de una escalera en su representación en el plano de techo reflejado',
    'Set them in the stair settings in Archicad. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> answers an error that names the setting Archicad kept and puts the stair back as it was, and <a href="../archicad-addon/#CreateStairs">CreateStairs</a> refuses such a new stair; the break line and the floor plan display are written.':
        'Establézcalos en la configuración de la escalera en Archicad. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> responde con un error que nombra el ajuste que Archicad conservó y deja la escalera como estaba; la línea de corte y la representación en planta sí se escriben. <a href="../archicad-addon/#CreateStairs">CreateStairs</a> rechaza una escalera nueva así.',
    'Turn off the finishes of a stair (finishVisible false)':
        'Desactivar los acabados de una escalera (finishVisible false)',
    'Hide the treads and risers of each part with visible false in treads and risers of <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>; the stair keeps finishVisible true. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> with finishVisible false answers an error and puts the stair back as it was, and <a href="../archicad-addon/#CreateStairs">CreateStairs</a> refuses such a new stair.':
        'Oculte las huellas y contrahuellas de cada parte con visible false en treads y risers de <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>; la escalera conserva finishVisible true. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> con finishVisible false responde con un error y deja la escalera como estaba. <a href="../archicad-addon/#CreateStairs">CreateStairs</a> rechaza una escalera nueva así.',
    'Read which slab or stair edge a railing is linked to, or link a railing to one':
        'Leer a qué borde de forjado o escalera está vinculada una barandilla, o vincular una barandilla a uno',
    'Read the slab\'s outline with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and create a static railing along the edge with <a href="../archicad-addon/#CreateRailings">CreateRailings</a>. When the slab changes, delete the railing and create it again.':
        'Lea el contorno del forjado con <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> y cree una barandilla estática a lo largo del borde con <a href="../archicad-addon/#CreateRailings">CreateRailings</a>. Cuando cambie el forjado, borre la barandilla y vuelva a crearla.',
    'List the hidden top rail of a railing segment with the segment’s other components':
        'Listar el pasamanos superior oculto de un segmento de barandilla con los demás componentes del segmento',
    'Keep the top rail’s id from <a href="../archicad-addon/#GetSubelementsOfHierarchicalElements">GetSubelementsOfHierarchicalElements</a> before hiding it: <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> still take that id.':
        'Guarde el id del pasamanos superior con <a href="../archicad-addon/#GetSubelementsOfHierarchicalElements">GetSubelementsOfHierarchicalElements</a> antes de ocultarlo: <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> y <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> siguen aceptando ese id.',
    'Set the top and bottom offsets of the panels and baluster sets of a railing pattern, its baluster model, the inner post model of a railing’s default segment, or inner posts that do not stretch with their pattern':
        'Definir los desfases superior e inferior de los paneles y conjuntos de balaustres de un patrón de barandilla, su modelo de balaustre, el modelo de poste intermedio del segmento por defecto de una barandilla o postes intermedios que no se estiren con su patrón',
    'For the inner post model, change the pattern of segment 0 with <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> (segments[].pattern.innerPost): the default segment’s inner post model follows it. Nothing yet for the others.':
        'Para el modelo de poste intermedio, cambie el patrón del segmento 0 con <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> (segments[].pattern.innerPost): el modelo de poste intermedio del segmento por defecto lo sigue. Para los demás, nada por ahora.',
    'Set the direct fillet of a railing node’s rail connection models':
        'Definir el empalme directo de los modelos de conexión de barandas de un nodo de barandilla',
    'Nothing yet: <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> sets the other settings of the rail connection models and reports the direct fillet as not kept.':
        'Nada por ahora: <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> define los demás ajustes de los modelos de conexión e informa de que el empalme directo no se conserva.',
    'Set the handrail models of a railing’s default segment, the models of the rails and handrails added to a segment, or show a segment’s default rail or handrail through its model':
        'Definir los modelos de pasamanos del segmento predeterminado de una barandilla, los modelos de las barandas y pasamanos añadidos a un segmento, o mostrar la baranda o el pasamanos predeterminado de un segmento mediante su modelo',
    'Change the rails and handrails a segment has with <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> (<code>segments[].rails</code> and <code>handrails</code>), and its default rail and handrail models with <code>railModel</code> and <code>handrailModel</code>.':
        'Cambie las barandas y los pasamanos de un segmento con <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> (<code>segments[].rails</code> y <code>handrails</code>), y sus modelos predeterminados con <code>railModel</code> y <code>handrailModel</code>.',
    'Choose the library part of the rail ends or rail connections of a railing node model':
        'Elegir el objeto de biblioteca de los extremos o las conexiones de barandas de un modelo de nodo',
    'Create the railing from a favorite or from a railing that already uses that library part, with <code>favoriteName</code> or <code>templateElementId</code> of <a href="../archicad-addon/#CreateRailings">CreateRailings</a>.':
        'Cree la barandilla desde un favorito o desde una barandilla que ya use ese objeto, con <code>favoriteName</code> o <code>templateElementId</code> de <a href="../archicad-addon/#CreateRailings">CreateRailings</a>.',
    'Give the default segment of a railing on a Right reference line a lateral offset with the sign written':
        'Dar al segmento predeterminado de una barandilla con línea de referencia a la derecha un desfase lateral con el signo escrito',
    'Write the offset with the opposite sign: Archicad stores it negated on a Right reference line. <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> reports the stored value.':
        'Escriba el desfase con el signo contrario: Archicad lo guarda negado con la línea de referencia a la derecha. <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> informa del valor guardado.',
    'Turn off the automatic story visibility of a railing, so the stories it is shown on can be set':
        'Desactivar la visibilidad automática por plantas de una barandilla, para poder fijar las plantas en las que se muestra',
    'Set a label’s optimised position, “use text pen as uniform pen” of a symbol label, or a perpendicular text direction':
        'Fijar la posición optimizada de una etiqueta, «use text pen as uniform pen» de una etiqueta de símbolo, o una dirección de texto perpendicular',
    'Set the text direction (parallel, horizontal, vertical or a custom angle) with textWay in <a href="../archicad-addon/#CreateLabels">CreateLabels</a> and <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a>. When the symbol label’s library part has a parameter for the other two, set it with <a href="../archicad-addon/#SetGDLParametersOfElements">SetGDLParametersOfElements</a>; otherwise set them in the Label tool settings or a favorite, and create the labels with favoriteName.':
        'Fije la dirección del texto (paralela, horizontal, vertical o un ángulo propio) con textWay en <a href="../archicad-addon/#CreateLabels">CreateLabels</a> y <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a>. Cuando el objeto de biblioteca de la etiqueta de símbolo tenga un parámetro para las otras dos, fíjelo con <a href="../archicad-addon/#SetGDLParametersOfElements">SetGDLParametersOfElements</a>; si no, ajústelas en la configuración de la herramienta Etiqueta o en un favorito, y cree las etiquetas con favoriteName.',
    'Set the offset of a Symbol label’s symbol, link it to another home story, turn its All Relevant Stories off again, or switch its light on':
        'Fijar el desplazamiento del símbolo de una etiqueta de símbolo, vincularlo a otra planta de origen, volver a desactivar «Todas las plantas relevantes» o encender su luz',
    'Set the symbol’s mirroring, angle, level, size, fixed hotspot, fixed angle and the stories it is shown on with symbolStyle in <a href="../archicad-addon/#CreateLabels">CreateLabels</a> and <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a>, and the offset and the home story in the label’s settings in Archicad. The two commands fail an item that gives them, and ModifyLabels puts the label back as it was.':
        'Fije la simetría, el ángulo, la altura, el tamaño, el punto fijo, el ángulo fijo y las plantas en las que se muestra el símbolo con symbolStyle en <a href="../archicad-addon/#CreateLabels">CreateLabels</a> y <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a>, y el desplazamiento y la planta de origen en la configuración de la etiqueta en Archicad. Los dos comandos hacen fallar un elemento que los indique, y ModifyLabels devuelve la etiqueta a como estaba.',
    'Set the Floor Plan Display, Show Projection, uncut and overhead lines or the cut line type of a mesh':
        'Fijar el Floor Plan Display, el Show Projection, las líneas no cortadas y superiores o el tipo de línea del corte de una malla',
    'Read or set the floor plan symbol of a railing: its break mark, which symbol components it shows, their 2D attributes and the symbol overrides':
        'Leer o fijar el símbolo en planta de una barandilla: su línea de corte, qué componentes del símbolo muestra, sus atributos 2D y las sustituciones del símbolo',
    'Give a curtain wall panel class whose panels are library part objects an outer, inner or edge surface':
        'Dar a una clase de panel de muro cortina cuyos paneles son objetos de biblioteca una superficie exterior, interior o de canto',
    'Set the surfaces in the curtain wall panel settings in Archicad. <a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a> answers an error that names the surface Archicad did not keep and puts the curtain wall back as it was; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> tells such a class by its <code>hasLibraryPart</code>.':
        'Defina las superficies en la configuración de paneles del muro cortina en Archicad. <a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a> responde con un error que nombra la superficie que Archicad no conservó y deja el muro cortina como estaba; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reconoce esa clase por su <code>hasLibraryPart</code>.',
    'Create a radial dimension of an arc, a circle, a curved wall or a curved slab edge':
        'Crear una cota de radio de un arco, un círculo, un muro curvo o un borde curvo de forjado',
    'Place the radial dimension in Archicad and read it with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a>, which returns how Archicad stored it. Those readings are what a create command needs.':
        'Coloque la cota de radio en Archicad y léala con <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a>, que devuelve cómo la guardó Archicad. Esos valores son lo que necesita un comando de creación.',
    'Set the profile modifier values, or the stretched width and height, of a wall, beam or column that uses a profile':
        'Establecer los valores de los modificadores de perfil, o el ancho y la altura estirados, de un muro, una viga o un pilar que usa un perfil',
    'Read them with <a href="../archicad-addon/#GetProfileValuesOfElements">GetProfileValuesOfElements</a>. To change them, change the profile with <a href="../archicad-addon/#CreateProfiles">CreateProfiles</a> (a copy for these elements, or the profile itself), or set them in the settings of the element in Archicad.':
        'Léalos con <a href="../archicad-addon/#GetProfileValuesOfElements">GetProfileValuesOfElements</a>. Para cambiarlos, cambie el perfil con <a href="../archicad-addon/#CreateProfiles">CreateProfiles</a> (una copia para estos elementos, o el propio perfil), o ajústelos en la configuración del elemento en Archicad.',
    'Move a window or door into another wall': 'Mover una ventana o una puerta a otro muro',
    'Delete it and create it in the other wall with <a href="../archicad-addon/#CreateWindows">CreateWindows</a> or <a href="../archicad-addon/#CreateDoors">CreateDoors</a>; a favorite (<code>favoriteName</code>) gives it the same settings.':
        'Bórrela y créela en el otro muro con <a href="../archicad-addon/#CreateWindows">CreateWindows</a> o <a href="../archicad-addon/#CreateDoors">CreateDoors</a>; un favorito (<code>favoriteName</code>) le da los mismos ajustes.',
    'Turn a straight or trapezoid wall into a polygonal one, or back':
        'Convertir un muro recto o trapezoidal en uno poligonal, o al revés',
    'Create the new wall with <a href="../archicad-addon/#CreateWalls">CreateWalls</a> (<code>geometryType</code> <code>Polygonal</code> and <code>polygonOutline</code>) and delete the old one with <a href="../archicad-addon/#DeleteElements">DeleteElements</a>. <a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> changes the outline of a wall that is already polygonal.':
        'Cree el muro nuevo con <a href="../archicad-addon/#CreateWalls">CreateWalls</a> (<code>geometryType</code> <code>Polygonal</code> y <code>polygonOutline</code>) y borre el antiguo con <a href="../archicad-addon/#DeleteElements">DeleteElements</a>. <a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> cambia el contorno de un muro que ya es poligonal.',
    'Move a skylight onto another roof or shell': 'Mover un lucernario a otra cubierta o lámina',
    'Delete it and create it on the other roof or shell with <a href="../archicad-addon/#CreateSkylights">CreateSkylights</a>.':
        'Bórrelo y créelo en la otra cubierta o lámina con <a href="../archicad-addon/#CreateSkylights">CreateSkylights</a>.',
    'Turn an automatic zone into a manual one': 'Convertir una zona automática en una manual',
    'Delete the zone and create it again as a manual zone, from its polygon, with <a href="../archicad-addon/#CreateZones">CreateZones</a>.':
        'Borre la zona y vuelva a crearla como zona manual, a partir de su polígono, con <a href="../archicad-addon/#CreateZones">CreateZones</a>.',
    'Change the height of a slanted curtain wall': 'Cambiar la altura de un muro cortina inclinado',
    'Create it again with <a href="../archicad-addon/#CreateCurtainWalls">CreateCurtainWalls</a>, with its <code>angle</code> and the new <code>height</code>.':
        'Vuelva a crearlo con <a href="../archicad-addon/#CreateCurtainWalls">CreateCurtainWalls</a>, con su <code>angle</code> y la nueva <code>height</code>.',
    'Change the surface of a curtain wall’s corner frames, or flip its default junction and accessory':
        'Cambiar la superficie de los montantes de esquina de un muro cortina, o invertir su junta y su accesorio por defecto',
    'Change them in the curtain wall’s settings in Archicad; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them.':
        'Cámbielos en la configuración del muro cortina en Archicad; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> los lee.',
    'Move the lines or the arc of an angle dimension': 'Mover las líneas o el arco de una cota angular',
    'Delete it and create it again with <a href="../archicad-addon/#CreateAngleDimensions">CreateAngleDimensions</a>.':
        'Bórrela y vuelva a crearla con <a href="../archicad-addon/#CreateAngleDimensions">CreateAngleDimensions</a>.',
    'Change the Static dimension checkbox or the layered element options (total, core, reference line) of a linear dimension':
        'Cambiar la casilla «Cota estática» o las opciones de los elementos multicapa (total, núcleo, línea de referencia) de una cota lineal',
    'For a static dimension, give coordinates as its witness points in <a href="../archicad-addon/#CreateAssociativeDimensions">CreateAssociativeDimensions</a>; for an associative one, give elements. Change the layered element options in Archicad, in the Dimension Settings of the selected dimensions.':
        'Para una cota estática, indique coordenadas como sus puntos de cota en <a href="../archicad-addon/#CreateAssociativeDimensions">CreateAssociativeDimensions</a>; para una asociativa, indique elementos. Cambie las opciones de los elementos multicapa en Archicad, en la configuración de cotas de las cotas seleccionadas.',
    'Give the texts of a level or radial dimension a leader line':
        'Dar una línea de referencia a los textos de una cota de nivel o radial',
    'Set the position or the offset of a stair\'s walking line':
        'Definir la posición o el desfase de la línea de huella de una escalera',
    'Read or set how a grid element is shown in sections, elevations and interior elevations: its vertical extent and its markers at the top and bottom':
        'Leer o establecer cómo se muestra un elemento de rejilla en secciones, alzados y alzados interiores: su extensión vertical y sus marcadores arriba y abajo',
    'Select the grid elements in Archicad and set it for all of them at once in their settings dialog.':
        'Seleccione los elementos de rejilla en Archicad y ajústelo para todos a la vez en su cuadro de diálogo de configuración.',
    'Set the hole defaults of a beam: the shape, contour, size and level its new holes start from':
        'Definir los valores por defecto de los huecos de una viga: la forma, el contorno, el tamaño y el nivel con que empiezan sus huecos nuevos',
    'Place the holes themselves with holes in <a href="../archicad-addon/#CreateBeams">CreateBeams</a> and <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a>, each with its own shape, size and contour. The two commands fail an item with holeDefaults and name the fields; ModifyBeams puts the beam back.':
        'Coloque los huecos mismos con holes en <a href="../archicad-addon/#CreateBeams">CreateBeams</a> y <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a>, cada uno con su propia forma, tamaño y contorno. Los dos comandos hacen fallar un elemento con holeDefaults y nombran los campos; ModifyBeams deja la viga como estaba.',
    'Set the default edge type of a shell, or turn the profile of an extruded shell in its plane':
        'Definir el tipo de borde por defecto de una lámina, o girar el perfil de una lámina extruida en su plano',
    'Set them in the Shell Settings in Archicad. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads both (defaultEdgeType, shapeDirection); <a href="../archicad-addon/#CreateShells">CreateShells</a> and <a href="../archicad-addon/#ModifyShells">ModifyShells</a> fail an item that gives them and name the fields; ModifyShells puts the shell back.':
        'Ajústelos en la Configuración de lámina en Archicad. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> lee ambos (defaultEdgeType, shapeDirection); <a href="../archicad-addon/#CreateShells">CreateShells</a> y <a href="../archicad-addon/#ModifyShells">ModifyShells</a> hacen fallar un elemento que los da y nombran los campos; ModifyShells deja la lámina como estaba.',
    'Set the contour line weight of a hatch': 'Definir el grosor de la línea de contorno de un sombreado',
    'Give the contour a pen with the weight you need with contourPenIndex in <a href="../archicad-addon/#CreateHatches">CreateHatches</a> or <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a>. Both fail an item with contourPenWeight and name it; ModifyHatches puts the hatch back.':
        'Dé al contorno una pluma con el grosor que necesita con contourPenIndex en <a href="../archicad-addon/#CreateHatches">CreateHatches</a> o <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a>. Ambos hacen fallar un elemento con contourPenWeight y lo nombran; ModifyHatches deja el sombreado como estaba.',
    'Make the treads of a stair custom, or give them a custom vertical offset':
        'Hacer personalizadas las huellas de una escalera, o darles un desfase vertical propio',
    'Edit the treads in Archicad. The offset of the treads (offset in treads) and their library part (libraryPartGuid) are set with <a href="../archicad-addon/#CreateStairs">CreateStairs</a> and <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>; the two commands fail an item with isCustom or zOffset in treads and name the fields; ModifyStairs puts the stair back.':
        'Edite las huellas en Archicad. El desfase de las huellas (offset en treads) y su objeto de biblioteca (libraryPartGuid) se ajustan con <a href="../archicad-addon/#CreateStairs">CreateStairs</a> y <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>; los dos comandos hacen fallar un elemento con isCustom o zOffset en treads y nombran los campos; ModifyStairs deja la escalera como estaba.',
    'Read the voltage drop of an electrical circuit in volts or percent':
        'Leer la caída de tensión de un circuito eléctrico en voltios o en porcentaje',
    'Work it out yourself from the circuit\'s <code>demandLoad</code>, <code>voltage</code> and <code>estimatedCableLength</code> in <a href="../archicad-addon/#GetElectricalCircuits">GetElectricalCircuits</a> and the <code>crossSectionalArea</code> of its wiring type in <a href="../archicad-addon/#GetElectricalProjectSettings">GetElectricalProjectSettings</a>; for one phase about 2 × length × current (<code>demandLoad</code> / <code>voltage</code>) × 0.0175 / area volts for copper. The <code>voltageDrop</code> Archicad gives is not one.':
        'Calcúlela usted a partir de <code>demandLoad</code>, <code>voltage</code> y <code>estimatedCableLength</code> del circuito en <a href="../archicad-addon/#GetElectricalCircuits">GetElectricalCircuits</a> y la <code>crossSectionalArea</code> de su tipo de cableado en <a href="../archicad-addon/#GetElectricalProjectSettings">GetElectricalProjectSettings</a>; en monofásico, unos 2 × longitud × corriente (<code>demandLoad</code> / <code>voltage</code>) × 0,0175 / sección voltios para el cobre. El <code>voltageDrop</code> que da Archicad no lo es.',
    'Give a line, arc, circle, spline or polyline a pen weight of its own, overriding the weight of its pen':
        'Dar a una línea, un arco, un círculo, un spline o una polilínea un grosor de pluma propio, que sustituya al de su pluma',
    'Give it a pen that has the weight wanted, with <code>linePenIndex</code> of <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> or of the commands that create it; the weight of each pen is set in the project’s pen set. <a href="../archicad-addon/#CreatePolylines">CreatePolylines</a> fails a polyline given a <code>penWeightMm</code> Archicad does not keep.':
        'Asígnele una pluma con el grosor deseado, con <code>linePenIndex</code> de <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> o de los comandos que la crean; el grosor de cada pluma se define en el juego de plumas del proyecto. <a href="../archicad-addon/#CreatePolylines">CreatePolylines</a> hace fallar una polilínea con un <code>penWeightMm</code> que Archicad no conserva.',
    'Arrowheads on a circle': 'Puntas de flecha en un círculo',
    'Draw an arc with <a href="../archicad-addon/#CreateArcs">CreateArcs</a>, or a polyline, with the arrowheads: a circle has no ends. <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> answers an error for a circle given <code>startArrow</code>, <code>endArrow</code> or <code>linkedArrowAttributes</code> that Archicad did not keep, and puts the circle back.':
        'Dibuje un arco con <a href="../archicad-addon/#CreateArcs">CreateArcs</a>, o una polilínea, con las puntas de flecha: un círculo no tiene extremos. <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> responde con un error para un círculo con <code>startArrow</code>, <code>endArrow</code> o <code>linkedArrowAttributes</code> que Archicad no conservó, y deja el círculo como estaba.',
    'Distort the cover fill of a roof or shell, or set the inner radius of a radial one':
        'Distorsionar el relleno de cubierta de una cubierta o lámina, o fijar el radio interior de uno radial',
    'Set the orientation type and the other cover fill settings with floorFill in <a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> or <a href="../archicad-addon/#ModifyShells">ModifyShells</a>, which answer an error naming <code>matrix00</code>–<code>matrix11</code> or <code>innerRadius</code> when Archicad did not keep them and put the element back, and distort the fill in Archicad.':
        'Fije el tipo de orientación y los demás ajustes del relleno de cubierta con floorFill en <a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> o <a href="../archicad-addon/#ModifyShells">ModifyShells</a>, que responden con un error que nombra <code>matrix00</code>&ndash;<code>matrix11</code> o <code>innerRadius</code> cuando Archicad no los conservó y dejan el elemento como estaba; distorsione el relleno en Archicad.',
    'Give one edge of a shell its own surface': 'Dar a un borde de una lámina su propia superficie',
    'Set the side surface of the whole shell with sideMaterial in <a href="../archicad-addon/#ModifyShells">ModifyShells</a>. <a href="../archicad-addon/#ModifyShells">ModifyShells</a> answers an error for edgeMaterials that Archicad did not keep and puts the shell back.':
        'Fije la superficie lateral de toda la lámina con sideMaterial en <a href="../archicad-addon/#ModifyShells">ModifyShells</a>. <a href="../archicad-addon/#ModifyShells">ModifyShells</a> responde con un error para los edgeMaterials que Archicad no conservó y deja la lámina como estaba.',
    'Set linkToSettings.newCreationMode of an existing roof or shell':
        'Fijar linkToSettings.newCreationMode de una cubierta o lámina existente',
    'Set the home story link with linkToSettings.homeStoryDifference in <a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> or <a href="../archicad-addon/#ModifyShells">ModifyShells</a>: newCreationMode only tells Archicad how to read the home story of an element being created. Both answer an error for a newCreationMode Archicad did not keep and put the element back.':
        'Fije el vínculo con la planta de origen con linkToSettings.homeStoryDifference en <a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> o <a href="../archicad-addon/#ModifyShells">ModifyShells</a>: newCreationMode solo indica a Archicad cómo leer la planta de origen de un elemento que se crea. Ambos responden con un error para un newCreationMode que Archicad no conservó y dejan el elemento como estaba.',

    // Design options
    'Design options': 'Opciones de diseño',
    'Read which design option, or the Main Model, is the default that new elements go to':
        'Leer qué opción de diseño, o el Main Model, es la predeterminada a la que van los elementos nuevos',
    'Create a temporary element, read its design option with <a href="../archicad-addon/#GetDesignOptionForElements">GetDesignOptionForElements</a>, then move it to the Main Model with <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a> (a null GUID as <code>designOptionId</code>) and delete it with <a href="../archicad-addon/#DeleteElements">DeleteElements</a>; an element in an option that is not shown cannot be deleted. Set the default with <a href="../archicad-addon/#SetDefaultDesignOption">SetDefaultDesignOption</a>.':
        'Cree un elemento temporal, lea su opción de diseño con <a href="../archicad-addon/#GetDesignOptionForElements">GetDesignOptionForElements</a>, luego muévalo al Main Model con <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a> (un GUID nulo como <code>designOptionId</code>) y bórrelo con <a href="../archicad-addon/#DeleteElements">DeleteElements</a>; un elemento de una opción que no se muestra no se puede borrar. Fije la predeterminada con <a href="../archicad-addon/#SetDefaultDesignOption">SetDefaultDesignOption</a>.',
    'Read or change which design options the current window shows, as the eye icons of the Design Options palette do':
        'Leer o cambiar qué opciones de diseño muestra la ventana actual, como hacen los iconos de ojo de la paleta Design Options',
    'Work with saved views: read and set the combination a View Map view shows with <a href="../archicad-addon/#GetDesignOptionCombinationOfViews">GetDesignOptionCombinationOfViews</a> and <a href="../archicad-addon/#SetDesignOptionCombinationOfViews">SetDesignOptionCombinationOfViews</a>, and the options of a combination with <a href="../archicad-addon/#SetActiveDesignOptionsInCombinations">SetActiveDesignOptionsInCombinations</a>.':
        'Trabaje con vistas guardadas: lea y fije la combinación que muestra una vista del View Map con <a href="../archicad-addon/#GetDesignOptionCombinationOfViews">GetDesignOptionCombinationOfViews</a> y <a href="../archicad-addon/#SetDesignOptionCombinationOfViews">SetDesignOptionCombinationOfViews</a>, y las opciones de una combinación con <a href="../archicad-addon/#SetActiveDesignOptionsInCombinations">SetActiveDesignOptionsInCombinations</a>.',
    'Duplicate a design option or a design option set, as the duplicate button of the Design Options palette does':
        'Duplicar una opción de diseño o un conjunto de opciones de diseño, como hace el botón de duplicar de la paleta Design Options',
    'Create the set and its options with <a href="../archicad-addon/#CreateDesignOptionSets">CreateDesignOptionSets</a> and <a href="../archicad-addon/#CreateDesignOptions">CreateDesignOptions</a>. For the elements, list them with <a href="../archicad-addon/#GetElementsOfDesignOptions">GetElementsOfDesignOptions</a>, copy them with <a href="../archicad-addon/#CopyElements">CopyElements</a> and move the copies to the new option with <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a>.':
        'Cree el conjunto y sus opciones con <a href="../archicad-addon/#CreateDesignOptionSets">CreateDesignOptionSets</a> y <a href="../archicad-addon/#CreateDesignOptions">CreateDesignOptions</a>. Para los elementos, enumérelos con <a href="../archicad-addon/#GetElementsOfDesignOptions">GetElementsOfDesignOptions</a>, cópielos con <a href="../archicad-addon/#CopyElements">CopyElements</a> y mueva las copias a la nueva opción con <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a>.',
    'Lock or colour the passive elements of design options, as the Design Options palette does':
        'Bloquear o colorear los elementos pasivos de las opciones de diseño, como hace la paleta Design Options',

    // Navigator and views
    'Navigator and views': 'Navegador y vistas',
    'Add an item to a publisher set': 'Añadir un elemento a un publisher set',
    'Add the items in Archicad\'s Organizer, then publish the set with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.':
        'Añada los elementos en el Organizer de Archicad y luego publique el set con <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.',
    'Rename a publisher set': 'Renombrar un publisher set',
    'Rename the set in Archicad\'s Organizer. <a href="../archicad-addon/#GetPublisherSets">GetPublisherSets</a> reads the names, and <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> publishes a set by its name.':
        'Renombre el set en el Organizador de Archicad. <a href="../archicad-addon/#GetPublisherSets">GetPublisherSets</a> lee los nombres y <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> publica un set por su nombre.',
    'Change, rename or create a stored Model View Options combination':
        'Cambiar, renombrar o crear una combinación guardada de Model View Options',
    'Read the combinations with <a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a>; change the options of the current window with <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a>.':
        'Lea las combinaciones con <a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a>; cambie las opciones de la ventana actual con <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a>.',
    'Create, change or import a dimension standard (Options &gt; Project Preferences &gt; Dimensions)':
        'Crear, cambiar o importar un estándar de acotación (Options &gt; Project Preferences &gt; Dimensions)',
    'Read the dimension standards with <a href="../archicad-addon/#GetDimensionStandards">GetDimensionStandards</a> (from Archicad 27) and make them in Archicad by hand. A view takes an existing one by name with <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a>.':
        'Lea los estándares de acotación con <a href="../archicad-addon/#GetDimensionStandards">GetDimensionStandards</a> (desde Archicad 27) y créelos a mano en Archicad. Una vista toma uno existente por su nombre con <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a>.',
    'Change the name, ID or settings of one segment of an Interior Elevation of several segments':
        'Cambiar el nombre, el ID o los ajustes de un solo segmento de un Alzado Interior de varios segmentos',
    'Change the segment in Archicad\'s Interior Elevation Settings. <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> changes the segment of an Interior Elevation of one segment, and the settings of the Interior Elevation itself.':
        'Cambie el segmento en la configuración de Alzado Interior de Archicad. <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> cambia el segmento de un Alzado Interior de un solo segmento, y la configuración del propio Alzado Interior.',
    'Change the pen, font, size, text size or visibility of an Interior Elevation\'s common marker':
        'Cambiar la pluma, la fuente, el tamaño, el tamaño del texto o la visibilidad del marcador común de un alzado interior',
    'Set them in Archicad\'s Interior Elevation Settings. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them; <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> refuses a change of them and puts the Interior Elevation back as it was.':
        'Ajústelos en la configuración del alzado interior en Archicad. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> los lee; <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> rechaza su cambio y deja el alzado interior como estaba.',
    'Read or set the floor plan cut plane or the structural analytical model settings saved in a view':
        'Leer o fijar el plano de corte de la planta o los ajustes del modelo analítico estructural guardados en una vista',
    'Set them in the view\'s View Settings in Archicad. The project\'s floor plan cut plane can be set with <a href="../archicad-addon/#SetProjectPreferences">SetProjectPreferences</a>.':
        'Ajústelos en los View Settings de la vista en Archicad. El plano de corte de la planta del proyecto se puede fijar con <a href="../archicad-addon/#SetProjectPreferences">SetProjectPreferences</a>.',
    'Tell a clone folder of the View Map from a normal folder':
        'Distinguir una carpeta clon del View Map de una carpeta normal',
    'Read the View Map with <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a>: a clone folder is an item of type <code>UndefinedItem</code> that has a <code>sourceNavigatorItemId</code>, the Project Map folder it clones. Normal folders are <code>FolderItem</code>. Archicad has no flag for it, so this rule comes from what Archicad reports, not from the API.':
        'Lea el View Map con <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a>: una carpeta clon es un elemento de tipo <code>UndefinedItem</code> que tiene un <code>sourceNavigatorItemId</code>, la carpeta del Project Map que clona. Las carpetas normales son <code>FolderItem</code>. Archicad no tiene un indicador para ello, así que esta regla se basa en lo que Archicad devuelve, no en la API.',
    'Change the settings of an existing Layout Book subset (prefix, numbering style, start at, ...)':
        'Cambiar los ajustes de un subconjunto existente del Layout Book (prefijo, estilo de numeración, empezar en, ...)',
    'Read the subset with <a href="../archicad-addon/#GetLayoutSubsetSettings">GetLayoutSubsetSettings</a>, create a subset with the new settings with <a href="../archicad-addon/#CreateLayoutSubset">CreateLayoutSubset</a> and move the layouts into it with <a href="../archicad-addon/#MoveNavigatorItem">MoveNavigatorItem</a>. The old, empty subset is deleted in Archicad.':
        'Lea el subconjunto con <a href="../archicad-addon/#GetLayoutSubsetSettings">GetLayoutSubsetSettings</a>, cree un subconjunto con los nuevos ajustes con <a href="../archicad-addon/#CreateLayoutSubset">CreateLayoutSubset</a> y mueva a él los layouts con <a href="../archicad-addon/#MoveNavigatorItem">MoveNavigatorItem</a>. El subconjunto antiguo, ya vacío, se borra en Archicad.',
    'Make a folder in the Project Map, or move a section, elevation, worksheet or detail into one (Archicad 30)':
        'Crear una carpeta en el Project Map o mover a ella una sección, un alzado, una hoja de trabajo o un detalle (Archicad 30)',
    'Make the folders and move the viewpoints in Archicad’s Navigator. <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> reads them (type <code>FolderItem</code>), <a href="../archicad-addon/#RenameNavigatorItem">RenameNavigatorItem</a> renames them and <a href="../archicad-addon/#CloneProjectMapItemToViewMap">CloneProjectMapItemToViewMap</a> clones them to the View Map.':
        'Cree las carpetas y mueva los puntos de vista en el Navegador de Archicad. <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> las lee (tipo <code>FolderItem</code>), <a href="../archicad-addon/#RenameNavigatorItem">RenameNavigatorItem</a> les cambia el nombre y <a href="../archicad-addon/#CloneProjectMapItemToViewMap">CloneProjectMapItemToViewMap</a> las clona en el View Map.',
    'Make a 3D style the current one': 'Hacer que un estilo 3D sea el actual',
    'Give a view the 3D style with <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a> (<code>d3styleName</code>) and open that view with <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> (<code>navigatorItemId</code>, from Archicad 27).':
        'Asigne el estilo 3D a una vista con <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a> (<code>d3styleName</code>) y abra esa vista con <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> (<code>navigatorItemId</code>, desde Archicad 27).',

    // Project and files
    'Project and files': 'Proyecto y archivos',
    'Undo or redo, as Edit &gt; Undo does': 'Deshacer o rehacer, como Edit &gt; Undo',
    'Copy and paste through the clipboard': 'Copiar y pegar mediante el portapapeles',
    'In a project, copy 2D elements to another view with <a href="../archicad-addon/#CopyElementsToDatabase">CopyElementsToDatabase</a>. Between projects, save the elements as a module with <a href="../archicad-addon/#SaveAsModuleFile">SaveAsModuleFile</a>, place it in the other project with <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> and <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a>, and, to keep plain elements, <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>.':
        'Dentro de un proyecto, copie elementos 2D a otra vista con <a href="../archicad-addon/#CopyElementsToDatabase">CopyElementsToDatabase</a>. Entre proyectos, guarde los elementos como módulo con <a href="../archicad-addon/#SaveAsModuleFile">SaveAsModuleFile</a>, colóquelo en el otro proyecto con <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> y <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a> y, para quedarse con elementos simples, <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>.',
    'Merge a file into the project, as File &gt; Interoperability &gt; Merge does':
        'Fusionar un archivo en el proyecto, como hace File &gt; Interoperability &gt; Merge',
    'Place the file as a hotlink with <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> and <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a>, then <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>.':
        'Coloque el archivo como hotlink con <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> y <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a>, y luego <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>.',
    'Save a copy of a Teamwork (BIMcloud) project as a current-version .pln and keep working in the shared project, or open a shared project from a script':
        'Guardar una copia de un proyecto Teamwork (BIMcloud) como .pln de la versión actual y seguir trabajando en el proyecto compartido, o abrir un proyecto compartido desde un script',
    'Back the project up as an archive with <a href="../archicad-addon/#SaveProjectAsArchive">SaveProjectAsArchive</a>, which keeps the shared project open; with <code>includeLibraryParts</code> false the archive leaves out the full library and stays small, and on Archicad 27 it still held every library part placed in the project (151 MB instead of 1049 MB, in about 45 s). Do not use <a href="../archicad-addon/#SaveProject">SaveProject</a> with <code>projectPath</code> in a Teamwork project: the window switches to the new .pln while Archicad still behaves and reports as Teamwork, and the shared project has to be opened again from BIMcloud by hand. Open shared projects in Archicad, with Open/Join Teamwork Project.':
        'Haga la copia de seguridad como archivo con <a href="../archicad-addon/#SaveProjectAsArchive">SaveProjectAsArchive</a>, que mantiene abierto el proyecto compartido; con <code>includeLibraryParts</code> en false el archivo no incluye la biblioteca completa y queda pequeño, y en Archicad 27 aun así contenía todos los elementos de biblioteca colocados en el proyecto (151 MB en lugar de 1049 MB, en unos 45 s). No use <a href="../archicad-addon/#SaveProject">SaveProject</a> con <code>projectPath</code> en un proyecto Teamwork: la ventana pasa al nuevo .pln mientras Archicad sigue comportándose e informando como Teamwork, y hay que volver a abrir el proyecto compartido desde BIMcloud a mano. Abra los proyectos compartidos en Archicad, con Open/Join Teamwork Project.',
    'Open an archive (.pla) from a script without a dialog':
        'Abrir un archivo (.pla) desde un script sin un cuadro de diálogo',
    'Open the archive with <a href="../archicad-addon/#OpenProject">OpenProject</a> while someone is at Archicad to answer its dialog for the archive\'s library parts (read them from the archive, extract them into a folder, or pick a library).':
        'Abra el archivo con <a href="../archicad-addon/#OpenProject">OpenProject</a> mientras alguien esté en Archicad para responder a su cuadro de diálogo sobre los elementos de biblioteca del archivo (leerlos del archivo, extraerlos en una carpeta o elegir una biblioteca).',
    'Delete one offset modifier of a profile': 'Borrar un solo modificador de desfase de un perfil',
    'Rebuild the profile with <a href="../archicad-addon/#CreateProfiles">CreateProfiles</a>\' <code>replaceSkins</code> and <code>newSkins</code>, which drops every modifier, then add the ones to keep again with <code>newProfileModifiers</code> (Archicad 27 and later).':
        'Reconstruya el perfil con <code>replaceSkins</code> y <code>newSkins</code> de <a href="../archicad-addon/#CreateProfiles">CreateProfiles</a>, lo que quita todos los modificadores, y luego vuelva a añadir los que quiera conservar con <code>newProfileModifiers</code> (Archicad 27 y posteriores).',
    'Import an IFC translator from a file into the project, or export one to a file':
        'Importar un traductor IFC desde un archivo al proyecto, o exportar uno a un archivo',
    'Keep the office translator in the project template, so new projects have it, and bring it into older projects once with Import… in the IFC Translators dialog. A script can check that a project has it with <a href="../archicad-addon/#GetIFCExportTranslators">GetIFCExportTranslators</a> and export with it by name with <a href="../archicad-addon/#IFCFileOperation">IFCFileOperation</a>.':
        'Guarde el traductor de la oficina en la plantilla de proyecto, para que los proyectos nuevos lo tengan, y llévelo una vez a los proyectos antiguos con Import… en el cuadro de diálogo IFC Translators. Un script puede comprobar que un proyecto lo tiene con <a href="../archicad-addon/#GetIFCExportTranslators">GetIFCExportTranslators</a> y exportar con él, por su nombre, con <a href="../archicad-addon/#IFCFileOperation">IFCFileOperation</a>.',
    'Read the settings of an IFC translator, such as its type mapping and property mapping, for example to check them as the IFC conformity check of the Missing BIM Data report does':
        'Leer la configuración de un traductor IFC, como su asignación de tipos y su asignación de propiedades, por ejemplo para comprobarla como lo hace la comprobación de conformidad IFC del informe de datos BIM que faltan',
    'Check what the translator gives the elements instead: their IFC type with <a href="../archicad-addon/#GetIFCTypeOfElements">GetIFCTypeOfElements</a>, and from Archicad 28 the properties and classification references the preview translator maps to them with <a href="../archicad-addon/#GetIFCPropertiesOfElements">GetIFCPropertiesOfElements</a> and <a href="../archicad-addon/#GetIFCClassificationReferencesOfElements">GetIFCClassificationReferencesOfElements</a>. <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> shows whether the properties a mapping needs exist in the project.':
        'Compruebe en su lugar lo que el traductor da a los elementos: su tipo IFC con <a href="../archicad-addon/#GetIFCTypeOfElements">GetIFCTypeOfElements</a> y, desde Archicad 28, las propiedades y referencias de clasificación que el traductor de vista previa les asigna con <a href="../archicad-addon/#GetIFCPropertiesOfElements">GetIFCPropertiesOfElements</a> y <a href="../archicad-addon/#GetIFCClassificationReferencesOfElements">GetIFCClassificationReferencesOfElements</a>. <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> muestra si existen en el proyecto las propiedades que necesita una asignación.',
    'Find the graphic override rules, Interactive Schedules and SAF translators that refer to a property or classification that no longer exists, as the Missing BIM Data report does':
        'Encontrar las reglas de sustitución gráfica, las tablas interactivas y los traductores SAF que remiten a una propiedad o clasificación que ya no existe, como lo hace el informe de datos BIM que faltan',
    'For graphic override rules (from Archicad 27): read the criterion of each rule with <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> (includeCriterion) and compare the properties and classifications it tests with <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> and <a href="../archicad-addon/#GetAllClassificationSystems">GetAllClassificationSystems</a>. For Interactive Schedules and SAF translators: nothing yet.':
        'Para las reglas de sustitución gráfica (desde Archicad 27): lea el criterio de cada regla con <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> (includeCriterion) y compare las propiedades y clasificaciones que comprueba con <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> y <a href="../archicad-addon/#GetAllClassificationSystems">GetAllClassificationSystems</a>. Para las tablas interactivas y los traductores SAF: nada todavía.',
    'Export and import, all at once, the settings that the dialogs of Archicad save as XML (properties, classifications, the Layout Book, graphic overrides, Model View Options, IFC and DWG translators), to keep several projects in sync':
        'Exportar e importar de una vez la configuración que los diálogos de Archicad guardan como XML (propiedades, clasificaciones, el Libro de presentaciones, sustituciones gráficas, opciones de vista del modelo, traductores IFC y DWG), para mantener varios proyectos sincronizados',
    'Copy what the API can write, one kind at a time, in one script run against each project: properties and classifications from their XML files with <a href="../archicad-addon/#ImportPropertiesXml">ImportPropertiesXml</a> and <a href="../archicad-addon/#ImportClassificationsXml">ImportClassificationsXml</a>; attributes from another project with <a href="../archicad-addon/#ImportAttributesFromProject">ImportAttributesFromProject</a>; graphic override rules with <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> and <a href="../archicad-addon/#CreateGraphicOverrideRules">CreateGraphicOverrideRules</a>; Project Info with <a href="../archicad-addon/#GetProjectInfoFields">GetProjectInfoFields</a> and <a href="../archicad-addon/#SetProjectInfoField">SetProjectInfoField</a>; Favorites with <a href="../archicad-addon/#ExportFavorites">ExportFavorites</a> and <a href="../archicad-addon/#ImportFavorites">ImportFavorites</a>. The Layout Book, Model View Options and the translators: nothing yet.':
        'Copie lo que la API puede escribir, un tipo cada vez, en un script que ejecute en cada proyecto: propiedades y clasificaciones desde sus archivos XML con <a href="../archicad-addon/#ImportPropertiesXml">ImportPropertiesXml</a> y <a href="../archicad-addon/#ImportClassificationsXml">ImportClassificationsXml</a>; atributos de otro proyecto con <a href="../archicad-addon/#ImportAttributesFromProject">ImportAttributesFromProject</a>; reglas de sustitución gráfica con <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> y <a href="../archicad-addon/#CreateGraphicOverrideRules">CreateGraphicOverrideRules</a>; la información del proyecto con <a href="../archicad-addon/#GetProjectInfoFields">GetProjectInfoFields</a> y <a href="../archicad-addon/#SetProjectInfoField">SetProjectInfoField</a>; favoritos con <a href="../archicad-addon/#ExportFavorites">ExportFavorites</a> y <a href="../archicad-addon/#ImportFavorites">ImportFavorites</a>. El Libro de presentaciones, las opciones de vista del modelo y los traductores: nada todavía.',
    'Be told cheaply that the model was edited, without reacting to zooming, orbiting or selecting':
        'Saber sin mucho coste que el modelo se ha editado, sin reaccionar al zoom, la órbita ni la selección',
    'Poll <a href="../archicad-addon/#GetElementChangesSince">GetElementChangesSince</a> with a stamp from <a href="../archicad-addon/#CaptureElementState">CaptureElementState</a>, or have the changes of just the elements you need sent to you with <a href="../archicad-addon/#SetElementNotificationClient">SetElementNotificationClient</a> (<code>elementsToObserve</code>); its <code>notifyOnNewElement</code> reports new elements on a model of any size.':
        'Consulte periódicamente <a href="../archicad-addon/#GetElementChangesSince">GetElementChangesSince</a> con una marca de <a href="../archicad-addon/#CaptureElementState">CaptureElementState</a>, o haga que <a href="../archicad-addon/#SetElementNotificationClient">SetElementNotificationClient</a> (<code>elementsToObserve</code>) le envíe los cambios solo de los elementos que necesita; su <code>notifyOnNewElement</code> avisa de los elementos nuevos en un modelo de cualquier tamaño.',

    // Documents and publishing
    'Documents and publishing': 'Documentos y publicación',
    'Read the rows of an Interactive Schedule': 'Leer las filas de un Interactive Schedule',
    'Build the list yourself: find the elements with <a href="../archicad-addon/#GetElementsByType">GetElementsByType</a> and read their values with <a href="../archicad-addon/#GetPropertyValuesOfElements">GetPropertyValuesOfElements</a> or <a href="../archicad-addon/#GetQuantitiesOfElements">GetQuantitiesOfElements</a>. The <a href="../scripts/">built-in scripts</a> Room Finishes Schedule and Material Take-Off build such lists.':
        'Construya la lista usted mismo: encuentre los elementos con <a href="../archicad-addon/#GetElementsByType">GetElementsByType</a> y lea sus valores con <a href="../archicad-addon/#GetPropertyValuesOfElements">GetPropertyValuesOfElements</a> o <a href="../archicad-addon/#GetQuantitiesOfElements">GetQuantitiesOfElements</a>. Los <a href="../scripts/">scripts incluidos</a> Room Finishes Schedule y Material Take-Off construyen listas así.',
    'Export an Interactive Schedule': 'Exportar un Interactive Schedule',
    'Put the schedule in a publisher set in Archicad once, then publish that set with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.':
        'Ponga una vez el listado en un publisher set en Archicad y luego publique ese set con <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.',
    'Choose the output format (PDF, DWG, DXF …) of a publisher set per call':
        'Elegir el formato de salida (PDF, DWG, DXF …) de un publisher set en cada llamada',
    'Make one publisher set per format in Archicad’s Organizer once, then publish the one you need with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>; its answer lists the files written (<code>writtenFiles</code>).':
        'Cree una vez un publisher set por formato en el Organizer de Archicad y luego publique el que necesite con <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>; su respuesta enumera los archivos escritos (<code>writtenFiles</code>).',
    'Create a revision Change without placing a Change Marker, or change the ID or description of an existing Change':
        'Crear un Change de revisión sin colocar un Change Marker, o cambiar el ID o la descripción de un Change existente',
    'Create the Change together with its first marker with <a href="../archicad-addon/#CreateChangeMarkers">CreateChangeMarkers</a> (createChange). To change an existing Change, use Archicad’s Change Manager.':
        'Cree el Change junto con su primer marcador con <a href="../archicad-addon/#CreateChangeMarkers">CreateChangeMarkers</a> (createChange). Para cambiar un Change existente, use el Change Manager de Archicad.',
    'Set the custom scheme fields of a revision Change':
        'Fijar los campos de esquema personalizados de un Change de revisión',
    'Fill them in Archicad’s Change Manager; <a href="../archicad-addon/#GetRevisionChanges">GetRevisionChanges</a> reads them back.':
        'Rellénelos en el Change Manager de Archicad; <a href="../archicad-addon/#GetRevisionChanges">GetRevisionChanges</a> los vuelve a leer.',
    'Add elements to a revision Change, or remove them from it':
        'Añadir elementos a un Change de revisión, o quitarlos de él',
    'Add them in Archicad’s Change Manager; <a href="../archicad-addon/#GetRevisionChangesOfElements">GetRevisionChangesOfElements</a> reads which Changes an element belongs to.':
        'Añádalos en el Change Manager de Archicad; <a href="../archicad-addon/#GetRevisionChangesOfElements">GetRevisionChangesOfElements</a> lee a qué Changes pertenece un elemento.',
    'Set the boundary pen of a Detail or Worksheet marker, or give it an Element ID':
        'Fijar la pluma del contorno de un marcador de detalle o de hoja de trabajo, o darle un ID de elemento',
    'Set the pen in Archicad’s Detail or Worksheet Settings. <a href="../archicad-addon/#ModifyDetailMarkers">ModifyDetailMarkers</a> sets the marker symbol’s pen (<code>markerPenIndex</code>) and the reference ID (<code>id</code>).':
        'Fije la pluma en la configuración de detalle o de hoja de trabajo de Archicad. <a href="../archicad-addon/#ModifyDetailMarkers">ModifyDetailMarkers</a> fija la pluma del símbolo del marcador (<code>markerPenIndex</code>) y el ID de referencia (<code>id</code>).',
    'Save a picture of a window at a chosen resolution or line weight, so thin dotted and dashed lines stay visible':
        'Guardar una imagen de una ventana con una resolución o un grosor de línea elegidos, para que las líneas finas de puntos y discontinuas sigan siendo visibles',
    'Zoom in first with <a href="../archicad-addon/#SetZoom">SetZoom</a> or <a href="../archicad-addon/#ZoomToElements">ZoomToElements</a>, or make the Archicad window larger, then save with <a href="../archicad-addon/#SaveCurrentWindowAsImage">SaveCurrentWindowAsImage</a>; for print quality, publish an image or a PDF with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.':
        'Acerque primero el zoom con <a href="../archicad-addon/#SetZoom">SetZoom</a> o <a href="../archicad-addon/#ZoomToElements">ZoomToElements</a>, o agrande la ventana de Archicad, y guarde después con <a href="../archicad-addon/#SaveCurrentWindowAsImage">SaveCurrentWindowAsImage</a>; para calidad de impresión, publique una imagen o un PDF con <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.',
    'Read the Drawing Manager status of a drawing placed on a master layout':
        'Leer el estado en el Drawing Manager de un dibujo colocado en un layout maestro',
    'Check it in the Drawing Manager of Archicad. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> still reads the source and path of the drawing, and leaves out its <code>status</code>.':
        'Compruébelo en el Drawing Manager de Archicad. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> sigue leyendo el origen y la ruta del dibujo, y omite su <code>status</code>.',

    // Library parts and GDL
    'Library parts and GDL': 'Objetos de biblioteca y GDL',
    'Run a 2D GDL script given as text, as <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> does with a 3D script':
        'Ejecutar un script GDL 2D dado como texto, como hace <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> con un script 3D',
    'Save the script in a library part with <a href="../archicad-addon/#CreateLibraryParts">CreateLibraryParts</a> (or <a href="../archicad-addon/#SetLibraryPartScripts">SetLibraryPartScripts</a>), then draw its 2D symbol with <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a>.':
        'Guarde el script en un objeto de biblioteca con <a href="../archicad-addon/#CreateLibraryParts">CreateLibraryParts</a> (o <a href="../archicad-addon/#SetLibraryPartScripts">SetLibraryPartScripts</a>) y luego dibuje su símbolo 2D con <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a>.',
    'Get the error message and the line number when a GDL script fails':
        'Obtener el mensaje de error y el número de línea cuando falla un script GDL',
    'Check whether the script runs with <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> (3D) or <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a> (2D). To see the error, open the library part in Archicad’s GDL editor with <a href="../archicad-addon/#OpenLibraryPartInEditor">OpenLibraryPartInEditor</a> (from Archicad 27).':
        'Compruebe si el script se ejecuta con <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> (3D) o <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a> (2D). Para ver el error, abra el objeto de biblioteca en el editor GDL de Archicad con <a href="../archicad-addon/#OpenLibraryPartInEditor">OpenLibraryPartInEditor</a> (desde Archicad 27).',

    // Archicad's interface
    'Archicad\'s interface': 'La interfaz de Archicad',
    'Read the text of the Session Report window': 'Leer el texto de la ventana Session Report',
    'Open the window for the user with <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> and windowType \'Report\' (from Archicad 26).':
        'Abra la ventana para el usuario con <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> y windowType \'Report\' (desde Archicad 26).',
    'Close a window or tab of Archicad, such as a layout, section or worksheet':
        'Cerrar una ventana o pestaña de Archicad, como un plano de presentación, una sección o una hoja de trabajo',
    'Close it in Archicad. A script can switch to another window with <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a>; <a href="../archicad-addon/#CloseWindows">CloseWindows</a> says the window cannot be closed.':
        'Ciérrela en Archicad. Un script puede pasar a otra ventana con <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a>; <a href="../archicad-addon/#CloseWindows">CloseWindows</a> indica que la ventana no se puede cerrar.',
    'Get the outcome of an Action Center check': 'Obtener el resultado de una comprobación del Action Center',
    'Run the check with <a href="../archicad-addon/#RunActionCenterChecks">RunActionCenterChecks</a>; Archicad shows the Action Center when it found an issue. For the hotlink check, read the state of each source with <a href="../archicad-addon/#GetHotlinkSourceStatus">GetHotlinkSourceStatus</a> (from Archicad 27).':
        'Ejecute la comprobación con <a href="../archicad-addon/#RunActionCenterChecks">RunActionCenterChecks</a>; Archicad muestra el Action Center cuando encuentra un problema. Para la comprobación de hotlinks, lea el estado de cada origen con <a href="../archicad-addon/#GetHotlinkSourceStatus">GetHotlinkSourceStatus</a> (desde Archicad 27).',
    'Load a new add-on (.apx or .bundle) while Archicad runs, from an add-on or a script':
        'Cargar un add-on nuevo (.apx o .bundle) mientras Archicad está abierto, desde un add-on o un script',
    'Add it in Archicad\'s Add-On Manager (Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add). An add-on that is already loaded is replaced only after Archicad quits, as the Tapir Installer does when it updates Tapir.':
        'Añádalo en el Add-On Manager de Archicad (Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add). Un add-on que ya está cargado solo se sustituye después de cerrar Archicad, como hace el Tapir Installer cuando actualiza Tapir.',
});
