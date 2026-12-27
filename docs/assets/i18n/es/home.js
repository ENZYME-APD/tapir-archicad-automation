/* Español: the home page (index.html and the texts home.js shows). See ../README.md.
   The labels of the floor plan sit in boxes of a fixed width: keep them as short as the English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Tapir – free Archicad add-on: Python scripts, AI and Grasshopper':
        'Tapir – add-on gratuito para Archicad: scripts de Python, IA y Grasshopper',
    'Tapir is a free, open-source Archicad add-on: hundreds of extra JSON commands, a palette that runs scripts in one click, and a Grasshopper plugin.':
        'Tapir es un complemento gratuito y de código abierto para Archicad: cientos de comandos JSON adicionales, una paleta que ejecuta scripts con un clic y un plugin para Grasshopper.',

    // The hero
    'Automation for Archicad': 'Automatización para Archicad',
    'Archicad, on <em>autopilot.</em>': 'Archicad, en <em>piloto automático.</em>',
    'Number every door along a line. Colour the model by any property. Check a project before it goes out. Tapir adds hundreds of commands to Archicad and a palette that runs scripts in one click, and lets AI assistants such as Claude work in your model.':
        'Numere todas las puertas a lo largo de una línea. Coloree el modelo según cualquier propiedad. Revise un proyecto antes de entregarlo. Tapir añade cientos de comandos a Archicad y una paleta que ejecuta scripts con un clic. Y permite que asistentes de IA como Claude trabajen en su modelo.',
    'Download the Tapir Installer': 'Descargar el Tapir Installer',
    'Download <span class="os">Windows</span>': 'Descargar <span class="os">Windows</span>',
    'Download <span class="os">macOS</span>': 'Descargar <span class="os">macOS</span>',
    '100% free': '100 % gratis',
    'Open source (MIT)': 'Código abierto (MIT)',
    'Watch the tutorials': 'Ver los tutoriales',
    'Then run the installer, start Archicad and follow <a href="start/">Get started</a> to your first script, in about ten minutes.':
        'Después ejecute el instalador, inicie Archicad y siga <a href="start/">Empezar</a> hasta su primer script, en unos diez minutos.',
    'All downloads': 'Todas las descargas',

    // The floor-plan demo (the script names stay English, as in the palette)
    'running…': 'ejecutando…',
    'Ground Floor · 1:100': 'Planta baja · 1:100',
    'Try a built-in script': 'Probar un script incluido',
    'Script': 'Script',
    'Run': 'Ejecutar',
    '6 doors numbered D01–D06': '6 puertas numeradas D01–D06',
    '6 zones coloured by area': '6 zonas coloreadas por área',
    '3 problems found': '3 problemas encontrados',
    '<b>Automatic Numbering Based on Polyline</b> · 6 doors numbered D01–D06':
        '<b>Automatic Numbering Based on Polyline</b> · 6 puertas numeradas D01–D06',
    'A floor plan of six rooms on which a script numbers the doors, colours the rooms by area or marks problems':
        'Una planta de seis estancias en la que un script numera las puertas, colorea las estancias por área o marca problemas',
    'Studio · 24 m²': 'Estudio · 24 m²',
    'Office · 18 m²': 'Oficina · 18 m²',
    'Meeting · 32 m²': 'Reuniones · 32 m²',
    'WC · 9 m²': 'Aseo · 9 m²',
    'Store · 14 m²': 'Almacén · 14 m²',
    'Kitchen · 28 m²': 'Cocina · 28 m²',
    'Corridor': 'Pasillo',
    'Studio': 'Estudio',
    'Office': 'Oficina',
    'Meeting': 'Reuniones',
    'WC': 'Aseo',
    'Store': 'Almacén',
    'Kitchen': 'Cocina',
    'Zone number used twice': 'N.º de zona repetido',
    'Door without an ID': 'Puerta sin ID',
    'Unclassified object': 'Objeto sin clasificar',
    'Zone area': 'Área de zona',
    'under 15 m²': 'menos de 15 m²',
    '15 to 25 m²': 'de 15 a 25 m²',
    'over 25 m²': 'más de 25 m²',

    // The figures
    'Tapir in figures': 'Tapir en cifras',
    'JSON commands': 'Comandos JSON',
    'Archicad versions, <span data-live-value="archicad-range"></span>': 'Versiones de Archicad, <span data-live-value="archicad-range"></span>',
    'Of the Archicad API': 'De la API de Archicad',
    'Of element settings a command can set': 'De los ajustes de elementos que un comando puede cambiar',
    'Scripts to install': 'Scripts para instalar',
    'Weekly': 'Semanal',
    'Yearly|Monthly|Biweekly': 'Anual|Mensual|Quincenal',
    'A new release every Monday': 'Una versión nueva cada lunes',

    // How it works (the same drawing as on the Docs page)
    'How it works': 'Cómo funciona',
    'How it <em>works.</em>': 'Cómo <em>funciona.</em>',
    'Tapir is an add-on that runs inside Archicad. Grasshopper, Python scripts and AI assistants send it commands, and it carries them out in the open project.':
        'Tapir es un complemento que funciona dentro de Archicad. Grasshopper, los scripts de Python y los asistentes de IA le envían comandos, y él los ejecuta en el proyecto abierto.',
    'Grasshopper, Python scripts and AI tools send JSON over HTTP to the Tapir Add-On, which calls Archicad\'s C++ API on the BIM model.':
        'Grasshopper, los scripts de Python y las herramientas de IA envían JSON por HTTP al add-on Tapir, que llama a la API C++ de Archicad sobre el modelo BIM.',
    '<strong>Grasshopper</strong><span>The tapir components</span>': '<strong>Grasshopper</strong><span>Los componentes tapir</span>',
    '<strong>Python scripts</strong><span>The palette, or your own</span>': '<strong>Scripts de Python</strong><span>Los de la paleta o los tuyos</span>',
    '<strong>AI and MCP</strong><span>Assistants and MCP servers</span>': '<strong>IA y MCP</strong><span>Asistentes y servidores MCP</span>',
    '↓ JSON over HTTP ↓': '↓ JSON por HTTP ↓',
    '<strong>Tapir Add-On</strong><span>A stateless JSON layer: one command per request</span>':
        '<strong>Add-on Tapir</strong><span>Una capa JSON sin estado: un comando por petición</span>',
    '<strong>Archicad</strong><span>The BIM model and its C++ API</span>': '<strong>Archicad</strong><span>El modelo BIM y su API C++</span>',

    // Four ways in
    'Four ways in': 'Cuatro maneras de empezar',
    'Start where you <em>already work.</em>': 'Empiece donde <em>ya trabaja.</em>',
    'Three of the four need no programming. All of them use the same commands.':
        'Tres de las cuatro no requieren programar. Todas usan los mismos comandos.',
    'For architects': 'Para arquitectos',
    'Scripts in the palette': 'Scripts en la paleta',
    'Open the Tapir palette, pick a script and press Run Script. The built-in scripts are there from the start, and more are shared by the community.':
        'Abra la paleta de Tapir, elija un script y pulse Run Script. Los scripts incluidos están ahí desde el principio, y la comunidad comparte más.',
    'Browse scripts': 'Ver scripts',
    'For everyone': 'Para todos',
    'An AI assistant': 'Un asistente de IA',
    'Connect Claude, Codex, Antigravity or a local model through the Tapir MCP server, then ask in plain words: list the walls, fill in properties, check the model.':
        'Conecte Claude, Codex, Antigravity o un modelo local a través del servidor MCP de Tapir y pida en palabras sencillas: listar los muros, rellenar propiedades, revisar el modelo.',
    'Connect an AI assistant': 'Conectar un asistente de IA',
    'For computational designers': 'Para diseñadores computacionales',
    'The <span class="mono">tapir</span> package in Rhino\'s Package Manager. Walls, doors, windows and more as components that read and change the model, with the names of Archicad\'s settings dialogs.':
        'El paquete <span class="mono">tapir</span> en el Package Manager de Rhino. Muros, puertas, ventanas y más como componentes que leen y cambian el modelo, con los nombres de los cuadros de configuración de Archicad.',
    'Grasshopper guide': 'Guía de Grasshopper',
    'For developers': 'Para desarrolladores',
    'Python and the JSON API': 'Python y la API JSON',
    'Every command answers on port 19723, each with a schema and an example. Python\'s standard library is enough.':
        'Cada comando responde en el puerto 19723, cada uno con un esquema y un ejemplo. Basta con la biblioteca estándar de Python.',
    'Command reference': 'Referencia de comandos',

    // What it does
    'What it does': 'Qué hace',
    'Six jobs it <em>already does.</em>': 'Seis tareas que <em>ya hace.</em>',
    'Five built-in scripts of the Tapir palette and one workflow script, each a short Python file you can read and change.':
        'Cinco scripts incluidos en la paleta de Tapir y un script de flujo de trabajo, cada uno un breve archivo Python que puede leer y modificar.',
    'Built-in script': 'Script incluido',
    'Workflow': 'Flujo de trabajo',
    'Changes the model': 'Cambia el modelo',
    'In the palette:': 'En la paleta:',
    'How to run it': 'Cómo ejecutarlo',
    'Its code': 'Su código',
    'Read only': 'Solo lectura',
    'Writes files': 'Escribe archivos',
    'Number elements along a line': 'Numerar elementos a lo largo de una línea',
    'Select a polyline and the doors, zones or objects to number. Each one gets its Element ID in the order the polyline passes it.':
        'Seleccione una polilínea y las puertas, zonas u objetos que quiera numerar. Cada uno recibe su Element ID en el orden en que la polilínea pasa por él.',
    'Colour the model by a property': 'Colorear el modelo según una propiedad',
    'Pick a property; every element gets a colour for its value, with a legend of the values and how many elements have each. Number values can be grouped into ranges.':
        'Elija una propiedad; cada elemento recibe un color según su valor, con una leyenda de los valores y cuántos elementos tienen cada uno. Los valores numéricos pueden agruparse en rangos.',
    'Check a project before it goes out': 'Revisar un proyecto antes de entregarlo',
    'Lists elements without an ID, zones with the same number, unclassified and duplicate elements, empty stories and unused layers. Export the list to Excel or turn it into Issues.':
        'Enumera los elementos sin ID, las zonas con el mismo número, los elementos sin clasificar y duplicados, las plantas vacías y las capas sin usar. Exporte la lista a Excel o conviértala en Issues.',
    'Publish on a schedule': 'Publicar según un horario',
    'Publishes the chosen Publisher Sets now or on a schedule, every few hours or daily at a set time. It can receive the Teamwork changes and update the drawings first, and logs every run.':
        'Publica los Publisher Sets elegidos ahora o según un horario, cada pocas horas o a diario a una hora fija. Puede recibir antes los cambios de Teamwork y actualizar los dibujos, y registra cada ejecución.',
    'Tidy up the View Map': 'Ordenar el View Map',
    'Finds the views that are neither placed on a layout nor published, and moves the ones you choose into a separate folder that keeps their folder structure.':
        'Encuentra las vistas que no están colocadas en ningún plano de presentación ni publicadas, y mueve las que elija a una carpeta aparte que conserva su estructura de carpetas.',
    'Export the model to OBJ': 'Exportar el modelo a OBJ',
    'Writes the 3D model, or only the selected elements, to a Wavefront OBJ file, one object per element, for Blender and other tools.':
        'Escribe el modelo 3D, o solo los elementos seleccionados, en un archivo Wavefront OBJ, un objeto por elemento, para Blender y otras herramientas.',

    // What you can do today
    'What you can do today': 'Lo que puede hacer hoy',
    'What you can do <em>today.</em>': 'Lo que puede hacer <em>hoy.</em>',
    'Twelve kinds of work offices automate with Tapir, from a palette script to a Grasshopper definition. Each leads to its tutorial, script or guide.':
        'Doce tipos de trabajo que los estudios automatizan con Tapir, desde un script de la paleta hasta una definición de Grasshopper. Cada uno lleva a su tutorial, script o guía.',
    'Property management': 'Gestión de propiedades',
    'Read and update the properties of hundreds of elements in seconds.': 'Lea y actualice las propiedades de cientos de elementos en segundos.',
    'Geometry generation': 'Generación de geometría',
    'Create walls, slabs and beams from Python, with the settings you choose.': 'Cree muros, forjados y vigas desde Python, con la configuración que elija.',
    'Quantity take-offs': 'Mediciones',
    'Material and element quantities for reports, straight from the model.': 'Cantidades de materiales y elementos para informes, directamente del modelo.',
    'AI assistants (MCP)': 'Asistentes de IA (MCP)',
    'Let an AI assistant read and change your model through a Tapir MCP server.': 'Deje que un asistente de IA lea y cambie su modelo a través de un servidor MCP de Tapir.',
    'BCF issue tracking': 'Seguimiento de issues BCF',
    'Create and track issues and exchange them as BCF files from Python.': 'Cree y siga issues e intercámbielos como archivos BCF desde Python.',
    'Classification mapping': 'Asignación de clasificaciones',
    'Classify elements by naming conventions or by rules on their geometry.': 'Clasifique elementos según convenciones de nombres o reglas sobre su geometría.',
    'Views and layouts': 'Vistas y planos de presentación',
    'Script views, sections and the Layout Book.': 'Controle con scripts las vistas, las secciones y el Layout Book.',
    'Model checking': 'Revisión del modelo',
    'Find missing values and elements that break the office\'s standards.': 'Encuentre valores que faltan y elementos que incumplen los estándares del estudio.',
    'Office workflows': 'Flujos de trabajo del estudio',
    'Python scripts made for your office\'s standards, run from the palette.': 'Scripts de Python hechos para los estándares de su estudio, ejecutados desde la paleta.',
    'Grasshopper links': 'Enlaces con Grasshopper',
    'Connect Rhino and Grasshopper definitions to native Archicad elements.': 'Conecte definiciones de Rhino y Grasshopper con elementos nativos de Archicad.',
    'Element filtering': 'Filtrado de elementos',
    'Select elements by type, layer, classification or nested properties.': 'Seleccione elementos por tipo, capa, clasificación o propiedades anidadas.',
    'Bulk renaming': 'Cambio de nombre masivo',
    'Rename views, layouts and Publisher Sets to match the project\'s standards.': 'Cambie el nombre de vistas, planos de presentación y Publisher Sets según los estándares del proyecto.',

    // Your first script
    'Your first script': 'Su primer script',
    'One file, <em>run from the palette.</em>': 'Un archivo, <em>ejecutado desde la paleta.</em>',
    'Save this as <code>CountWalls.py</code> in <code>Documents/Tapir/custom-scripts</code>, pick it in the Tapir palette and click <em>Run Script</em>. It uses <code>multiconn_archicad</code>, Tapir\'s official Python client, which the palette installs for you on the first run.':
        'Guarde esto como <code>CountWalls.py</code> en <code>Documents/Tapir/custom-scripts</code>, selecciónelo en la paleta de Tapir y haga clic en <em>Run Script</em>. Usa <code>multiconn_archicad</code>, el cliente oficial de Python de Tapir, que la paleta instala por usted en la primera ejecución.',
    'No package, or another language? Every command is plain JSON on <code>http://127.0.0.1:19723</code>: <a href="start/#without-packages">Get started</a> shows how.':
        '¿Sin paquetes, o en otro lenguaje? Cada comando es JSON simple en <code>http://127.0.0.1:19723</code>: <a href="start/#without-packages">Empezar</a> muestra cómo.',
    'Your first Python script, step by step': 'Su primer script de Python, paso a paso',

    // More
    'More': 'Más',
    'Try it on <em>your project.</em>': 'Pruébalo en <em>tu proyecto.</em>',
    'Ask an AI, run a script or follow a tutorial. Also here: <a href="docs/">the reference</a>, <a href="scripts/share/">sharing your own scripts</a> and <a href="about/">the people who build Tapir</a>.':
        'Pregunta a una IA, ejecuta un script o sigue un tutorial. También aquí: <a href="docs/">la referencia</a>, <a href="scripts/share/">compartir tus propios scripts</a> y <a href="about/">las personas que hacen Tapir</a>.',
    'Ask an AI to do it': 'Que lo haga una IA',
    'Ask in plain words; the AI reads and changes your project through the free Tapir MCP server and asks you before each step. No Collaborate or Max plan needed.':
        'Pregunta con palabras sencillas; la IA lee y cambia tu proyecto a través del servidor MCP de Tapir, gratuito, y te pregunta antes de cada paso. Sin plan Collaborate ni Max.',
    'Run a ready-made script': 'Ejecuta un script ya hecho',
    'Free scripts shared by architects, each checked to work in any office. Install them from the Script Manager in the Tapir palette.':
        'Scripts gratuitos compartidos por arquitectos, cada uno revisado para funcionar en cualquier estudio. Instálalos desde el Script Manager de la paleta de Tapir.',
    'Automate a real task': 'Automatiza una tarea real',
    'Step by step: export properties to Excel, number doors and windows by zone, rename views, connect Grasshopper.':
        'Paso a paso: exportar propiedades a Excel, numerar puertas y ventanas por zona, renombrar vistas, conectar Grasshopper.',
    'See the tutorials': 'Ver los tutoriales',
    'Install Tapir': 'Instala Tapir',
    'The installer finds your Archicad versions and adds the Tapir palette. Your first script runs in ten minutes, with no programming.':
        'El instalador encuentra tus versiones de Archicad y añade la paleta de Tapir. Tu primer script funciona en diez minutos, sin programar.',
    'New here?': '¿Es nuevo aquí?',

    // Before and after of the six jobs
    'Before': 'Antes',
    'After': 'Después',
    // What to do with each code box
    'Save as CountWalls.py in Documents/Tapir/custom-scripts': 'Guardar como CountWalls.py en Documents/Tapir/custom-scripts',
    // Links to How Tapir works (dev/), the page for developers
    'Working on Tapir itself? <a href="dev/">How Tapir works</a> follows each of these pieces into its code.':
        '¿Trabaja en el propio Tapir? <a href="dev/">Cómo funciona Tapir</a> sigue cada una de estas piezas hasta su código.',
});
