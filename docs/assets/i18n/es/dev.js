/* Español: the How Tapir works page (dev/index.html). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'How Tapir works: Archicad, the add-on, MCP, Python and Grasshopper | Tapir':
        'Cómo funciona Tapir: Archicad, el add-on, MCP, Python y Grasshopper | Tapir',
    'How the pieces of Tapir fit together: the add-on inside Archicad, the MCP server, the Python client multiconn_archicad and the Grasshopper plugin all use one JSON port. With a map of the repository, for developers.':
        'Cómo encajan las piezas de Tapir: el add-on dentro de Archicad, el servidor MCP, el cliente de Python multiconn_archicad y el plugin de Grasshopper usan todos un mismo puerto JSON. Con un mapa del repositorio, para desarrolladores.',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / How Tapir works':
        '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Cómo funciona Tapir',
    'How Tapir <em>works.</em>': 'Cómo funciona <em>Tapir.</em>',
    'An AI assistant, a Python script and Grasshopper all send the same JSON message to Archicad on port 19723, where the Tapir Add-On answers more than 800 commands. This page shows how the pieces connect, where each one lives in the code, how to build your own and what happens to your pull request.':
        'Un asistente de IA, un script de Python y Grasshopper envían todos el mismo mensaje JSON a Archicad en el puerto 19723, donde el Add-On de Tapir responde a más de 800 comandos. Esta página muestra cómo se conectan las piezas, dónde está cada una en el código, cómo compilar tu propia versión y qué pasa con tu pull request.',

    // The map
    'Three ways in, <em>one door.</em>': 'Tres caminos, <em>una puerta.</em>',
    'An AI assistant through the Tapir MCP server, Grasshopper, and a Python script through multiconn_archicad all send JSON over HTTP to Archicad on port 19723. Archicad runs official commands on the open project itself, and hands Tapir commands to the Tapir Add-On, which reads and writes the project through Archicad\'s C++ API.':
        'Un asistente de IA a través del servidor MCP de Tapir, Grasshopper y un script de Python a través de multiconn_archicad envían todos JSON por HTTP a Archicad en el puerto 19723. Archicad ejecuta él mismo los comandos oficiales sobre el proyecto abierto, y pasa los comandos de Tapir al Add-On de Tapir, que lee y escribe el proyecto mediante la API de C++ de Archicad.',
    '<strong>AI assistant</strong><span>Claude, Codex, Cursor, a local model</span>':
        '<strong>Asistente de IA</strong><span>Claude, Codex, Cursor, un modelo local</span>',
    '<strong>Tapir MCP server</strong><span>Started by the AI app with uvx, built on multiconn_archicad</span>':
        '<strong>Servidor MCP de Tapir</strong><span>Lo inicia la aplicación de IA con uvx, construido sobre multiconn_archicad</span>',
    '<strong>Grasshopper</strong><span>In Rhino, with the tapir plugin</span>':
        '<strong>Grasshopper</strong><span>En Rhino, con el plugin tapir</span>',
    'JSON over HTTP, from C#': 'JSON por HTTP, desde C#',
    '<strong>Python script</strong><span>Yours, built-in or from the Script Manager</span>':
        '<strong>Script de Python</strong><span>Tuyo, integrado o del Script Manager</span>',
    '<strong>multiconn_<wbr>archicad</strong><span>The official Python client (or plain JSON)</span>':
        '<strong>multiconn_<wbr>archicad</strong><span>El cliente oficial de Python (o JSON a secas)</span>',
    '<strong>Official commands</strong><span>Built into Archicad by Graphisoft</span>':
        '<strong>Comandos oficiales</strong><span>Integrados en Archicad por Graphisoft</span>',
    '<strong>Tapir Add-On</strong><span>C++, 800+ commands in the namespace TapirCommand</span>':
        '<strong>Add-On de Tapir</strong><span>C++, más de 800 comandos en el namespace TapirCommand</span>',
    'calls': 'llama',
    '<strong>Archicad API</strong><span>The C++ DevKit</span>':
        '<strong>API de Archicad</strong><span>El DevKit de C++</span>',
    'reads and writes': 'lee y escribe',
    '<strong>Your open project</strong><span>Walls, doors, properties, views, layouts</span>':
        '<strong>Tu proyecto abierto</strong><span>Muros, puertas, propiedades, vistas, layouts</span>',
    'Archicad runs the official commands itself, and hands every <code>API.ExecuteAddOnCommand</code> request whose namespace is <code>TapirCommand</code> to the Tapir Add-On. The Tapir palette, which the add-on adds to Archicad, runs Python scripts with uv, and they reach Archicad through the same port.':
        'Archicad ejecuta él mismo los comandos oficiales y pasa al Add-On de Tapir cada petición <code>API.ExecuteAddOnCommand</code> cuyo namespace es <code>TapirCommand</code>. La paleta de Tapir, que el add-on añade a Archicad, ejecuta scripts de Python con uv, y estos llegan a Archicad por el mismo puerto.',

    // The message
    'The message': 'El mensaje',
    'Every sender writes the same <em>message.</em>': 'Todos escriben el mismo <em>mensaje.</em>',
    'Archicad has a small web server built in. A Tapir command is wrapped in the official command <code>API.ExecuteAddOnCommand</code>, with the namespace <code>TapirCommand</code>; only <code>commandName</code> and <code>addOnCommandParameters</code> change from one command to the next.':
        'Archicad lleva integrado un pequeño servidor web. Un comando de Tapir va envuelto en el comando oficial <code>API.ExecuteAddOnCommand</code>, con el namespace <code>TapirCommand</code>; de un comando a otro solo cambian <code>commandName</code> y <code>addOnCommandParameters</code>.',
    '<strong>Port.</strong> The first Archicad you open listens on 19723, and the next ones on the next free ports, up to 19743. <span class="mono">multiconn_archicad</span> finds them all.':
        '<strong>Puerto.</strong> El primer Archicad que abres escucha en el 19723, y los siguientes en los siguientes puertos libres, hasta el 19743. <span class="mono">multiconn_archicad</span> los encuentra todos.',
    '<strong>Two kinds of command.</strong> Official commands such as <code>API.GetElementsByType</code> are built into Archicad. Tapir\'s, such as <a href="../archicad-addon/#GetDetailsOfElements"><code>GetDetailsOfElements</code></a> and <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a>, are there only while the add-on is loaded.':
        '<strong>Dos tipos de comando.</strong> Los comandos oficiales, como <code>API.GetElementsByType</code>, vienen integrados en Archicad. Los de Tapir, como <a href="../archicad-addon/#GetDetailsOfElements"><code>GetDetailsOfElements</code></a> y <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a>, solo están mientras el add-on está cargado.',
    '<strong>On your computer.</strong> Every request goes to 127.0.0.1; an AI app sees only what the MCP server hands it.':
        '<strong>En tu ordenador.</strong> Cada petición va a 127.0.0.1; una aplicación de IA solo ve lo que le pasa el servidor MCP.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> No Tapir loaded?</strong> Archicad still answers its official commands, but refuses Tapir\'s. Check that Tapir is listed in Options &gt; Add-On Manager.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> ¿Tapir no está cargado?</strong> Archicad sigue respondiendo a sus comandos oficiales, pero rechaza los de Tapir. Comprueba que Tapir aparece en Options &gt; Add-On Manager.',
    'What is sent, and what Archicad answers': 'Lo que se envía y lo que responde Archicad',

    // The pieces
    'The pieces': 'Las piezas',
    'Who builds <em>what.</em>': 'Quién hace <em>qué.</em>',
    'The MCP server and <span class="mono">multiconn_archicad</span> are projects of their own, published on PyPI; the rest is in Tapir\'s repository.':
        'El servidor MCP y <span class="mono">multiconn_archicad</span> son proyectos propios, publicados en PyPI; el resto está en el repositorio de Tapir.',
    'Piece': 'Pieza',
    'What it does': 'Qué hace',
    'Where': 'Dónde',
    'Tapir Add-On': 'Add-On de Tapir',
    'Adds 800+ JSON commands to Archicad, and the Tapir menu, palette and updates.':
        'Añade más de 800 comandos JSON a Archicad, y el menú, la paleta y las actualizaciones de Tapir.',
    'Grasshopper plugin': 'Plugin de Grasshopper',
    'Components in Rhino\'s Grasshopper that send Tapir and official commands.':
        'Componentes en el Grasshopper de Rhino que envían comandos de Tapir y oficiales.',
    'Palette scripts': 'Scripts de la paleta',
    'The built-in scripts packed into the add-on, and the scripts people share for the Script Manager.':
        'Los scripts integrados que lleva el add-on, y los scripts que la gente comparte para el Script Manager.',
    'Tapir Installer': 'Tapir Installer',
    'Finds the Archicad versions on a computer and installs the add-on for each; it also runs the updates.':
        'Encuentra las versiones de Archicad de un ordenador e instala el add-on para cada una; también hace las actualizaciones.',
    'This website': 'Este sitio web',
    'The guides, and the references that are generated from the code every week.':
        'Las guías, y las referencias que se generan a partir del código cada semana.',
    'The official Python client: a method for every command, parameters checked before they are sent, typed answers, one or many Archicads.':
        'El cliente oficial de Python: un método para cada comando, parámetros comprobados antes de enviarse, respuestas tipadas, uno o varios Archicad.',
    'PyPI, its own repository': 'PyPI, su propio repositorio',
    '<a href="../mcp/">Tapir MCP server</a>': '<a href="../mcp/">Servidor MCP de Tapir</a>',
    'Lets an AI app use Tapir\'s commands as tools while you chat.':
        'Permite que una aplicación de IA use los comandos de Tapir como herramientas mientras chateas.',
    'PyPI (<span class="mono">tapir-archicad-mcp</span>), its own repository':
        'PyPI (<span class="mono">tapir-archicad-mcp</span>), su propio repositorio',
    'Archicad\'s JSON API and DevKit': 'La API JSON y el DevKit de Archicad',
    'Archicad\'s built-in JSON server, and the C++ API the add-on is compiled against, one DevKit per Archicad version.':
        'El servidor JSON integrado de Archicad, y la API de C++ con la que se compila el add-on, un DevKit por versión de Archicad.',
    'Graphisoft; the build downloads it': 'Graphisoft; la compilación lo descarga',

    // Which way in
    'Which way in': 'Qué camino',
    'Pick the way that <em>suits you.</em>': 'Elige el camino que <em>te encaje.</em>',
    'All of them end at the same commands, so pick by how you like to work.':
        'Todos terminan en los mismos comandos, así que elige según cómo te guste trabajar.',
    'Chat': 'Chat',
    'The Tapir MCP server': 'El servidor MCP de Tapir',
    'Ask Claude, Codex or Cursor in plain words. It takes about ten minutes to set up, and the AI asks before each change.':
        'Pide a Claude, Codex o Cursor lo que quieras con palabras sencillas. Configurarlo lleva unos diez minutos, y la IA pregunta antes de cada cambio.',
    'Set it up': 'Configurarlo',
    'Visual': 'Visual',
    'The Grasshopper plugin': 'El plugin de Grasshopper',
    'Install <span class="mono">tapir</span> from Rhino\'s Package Manager and connect components, with no code.':
        'Instala <span class="mono">tapir</span> desde el Package Manager de Rhino y conecta componentes, sin código.',
    'Read the guide': 'Leer la guía',
    'Python with multiconn_archicad': 'Python con multiconn_archicad',
    'For a task you repeat. Save the script in Documents/Tapir/custom-scripts and run it from the Tapir palette or a terminal. A quick test needs only Python\'s standard library and the message above.':
        'Para una tarea que repites. Guarda el script en Documents/Tapir/custom-scripts y ejecútalo desde la paleta de Tapir o un terminal. Para una prueba rápida basta con la biblioteca estándar de Python y el mensaje de arriba.',
    'Write a first script': 'Escribir un primer script',
    'Extend': 'Ampliar',
    'A command of your own': 'Un comando propio',
    'When no command does what you need: C++ in <span class="mono">archicad-addon/Sources/</span>, built for every Archicad version.':
        'Cuando ningún comando hace lo que necesitas: C++ en <span class="mono">archicad-addon/Sources/</span>, compilado para cada versión de Archicad.',
    'See the steps': 'Ver los pasos',

    // A round trip
    'A round trip': 'Ida y vuelta',
    'From a question to an <em>answer.</em>': 'De una pregunta a una <em>respuesta.</em>',
    'You ask Claude which doors on the ground floor have no fire rating. This happens before the answer appears.':
        'Preguntas a Claude qué puertas de la planta baja no tienen resistencia al fuego. Esto es lo que pasa antes de que aparezca la respuesta.',
    '<b aria-hidden="true">1</b><strong>Claude picks a tool</strong><span>It needs data from Archicad, so it picks a tool of the Tapir MCP server and asks you to allow it.</span>':
        '<b aria-hidden="true">1</b><strong>Claude elige una herramienta</strong><span>Necesita datos de Archicad, así que elige una herramienta del servidor MCP de Tapir y te pide permiso.</span>',
    '<b aria-hidden="true">2</b><strong>The server builds the command</strong><span>It turns the tool call into a Tapir command with <span class="mono">multiconn_archicad</span>, which checks the parameters against the command\'s schema.</span>':
        '<b aria-hidden="true">2</b><strong>El servidor arma el comando</strong><span>Convierte la llamada a la herramienta en un comando de Tapir con <span class="mono">multiconn_archicad</span>, que comprueba los parámetros con el esquema del comando.</span>',
    '<b aria-hidden="true">3</b><strong>The message goes to the port</strong><span>The JSON message is sent to 127.0.0.1:19723, on your own computer.</span>':
        '<b aria-hidden="true">3</b><strong>El mensaje va al puerto</strong><span>El mensaje JSON se envía a 127.0.0.1:19723, en tu propio ordenador.</span>',
    '<b aria-hidden="true">4</b><strong>Archicad hands it to Tapir</strong><span>It sees <code>API.ExecuteAddOnCommand</code> with the namespace <code>TapirCommand</code> and passes it to the add-on.</span>':
        '<b aria-hidden="true">4</b><strong>Archicad se lo pasa a Tapir</strong><span>Ve <code>API.ExecuteAddOnCommand</code> con el namespace <code>TapirCommand</code> y lo pasa al add-on.</span>',
    '<b aria-hidden="true">5</b><strong>Tapir reads the model</strong><span>The add-on\'s C++ code runs the command, such as <code>GetDetailsOfElements</code>, and reads the doors and their properties through Archicad\'s API.</span>':
        '<b aria-hidden="true">5</b><strong>Tapir lee el modelo</strong><span>El código C++ del add-on ejecuta el comando, por ejemplo <code>GetDetailsOfElements</code>, y lee las puertas y sus propiedades a través de la API de Archicad.</span>',
    '<b aria-hidden="true">6</b><strong>The answer comes back</strong><span>The answer goes back the same way, and Claude writes the table. A change, once you allow it, makes the same trip with a command that writes.</span>':
        '<b aria-hidden="true">6</b><strong>Vuelve la respuesta</strong><span>La respuesta vuelve por el mismo camino, y Claude escribe la tabla. Un cambio, cuando lo permites, hace el mismo recorrido con un comando que escribe.</span>',

    // The repository
    'The repository': 'El repositorio',
    'Where things <em>live.</em>': 'Dónde está <em>cada cosa.</em>',
    // Where things live: the finder
    'Each arrow carries a JSON request, and the answer comes back along the same arrow. Pick a box to find its code.':
        'Cada flecha lleva una petición JSON, y la respuesta vuelve por la misma flecha. Elige un recuadro para encontrar su código.',
    'Pick a piece to see its folders and files. A file opens at the line to read first, straight from <code>main</code> on GitHub.':
        'Elige una pieza para ver sus carpetas y archivos. Un archivo se abre en la línea que hay que leer primero, directamente desde <code>main</code> en GitHub.',
    'Archicad API': 'API de Archicad',
    'JSON port': 'Puerto JSON',
    'Python scripts': 'Scripts de Python',
    'Tapir MCP server': 'Servidor MCP de Tapir',
    'Tests': 'Pruebas',
    'Website': 'Sitio web',
    'Open it to fix a command or add one. The same C++ is built for every Archicad version.':
        'Ábrelo para corregir un comando o añadir uno. El mismo C++ se compila para cada versión de Archicad.',
    'Every command is registered here, with the version it came in and its description.':
        'Aquí se registra cada comando, con la versión en la que llegó y su descripción.',
    'The smallest command, from its name to its answer: read it first.':
        'El comando más pequeño, de su nombre a su respuesta: léelo primero.',
    'The base class of every command, and the helpers they share.':
        'La clase base de todos los comandos, y las funciones auxiliares que comparten.',
    'The shapes several commands share, which a schema refers to with <code>$ref</code>.':
        'Las estructuras que comparten varios comandos, a las que un esquema se refiere con <code>$ref</code>.',
    'Writes the repeated parts of a new command from a short spec.':
        'Escribe las partes repetitivas de un comando nuevo a partir de una especificación corta.',
    'One file per command group, such as <span class="mono">ElementCommands.cpp</span>.':
        'Un archivo por grupo de comandos, como <span class="mono">ElementCommands.cpp</span>.',
    'Open on GitHub': 'Abrir en GitHub',
    'This file could not be read just now. Open it on GitHub instead.':
        'Ahora mismo no se ha podido leer este archivo. Ábrelo en GitHub.',
    'Archicad API and versions': 'API de Archicad y versiones',
    'Open it to see which Archicads Tapir is built for, and how the build finds Graphisoft\'s C++ API.':
        'Ábrelo para ver para qué versiones de Archicad se compila Tapir, y cómo encuentra la compilación la API de C++ de Graphisoft.',
    'The Archicad versions Tapir is built for, with the DevKit release of each.':
        'Las versiones de Archicad para las que se compila Tapir, con la versión del DevKit de cada una.',
    'The build: one add-on for the Archicad version and DevKit it is given.':
        'La compilación: un add-on para la versión de Archicad y el DevKit que recibe.',
    'Downloads the DevKits and builds every version on Windows.':
        'Descarga los DevKits y compila todas las versiones en Windows.',
    'Graphisoft\'s DevKits: the headers and examples of the C++ API.':
        'Los DevKits de Graphisoft: las cabeceras y los ejemplos de la API de C++.',
    'What the API can\'t do': 'Lo que la API no puede hacer',
    'What no command can do, because Archicad\'s API has no way to.':
        'Lo que ningún comando puede hacer, porque la API de Archicad no tiene forma de hacerlo.',
    'The JSON port': 'El puerto JSON',
    'Open it to see the message itself: plain JSON over HTTP, which any language can send.':
        'Ábrelo para ver el propio mensaje: JSON a secas por HTTP, que cualquier lenguaje puede enviar.',
    'The ports Archicad listens on, one for each Archicad that is open.':
        'Los puertos en los que escucha Archicad, uno por cada Archicad abierto.',
    'How a Tapir command is wrapped in <code>API.ExecuteAddOnCommand</code>.':
        'Cómo se envuelve un comando de Tapir en <code>API.ExecuteAddOnCommand</code>.',
    'How the request is sent, with Python\'s standard library only.':
        'Cómo se envía la petición, solo con la biblioteca estándar de Python.',
    'Graphisoft\'s own Python package for the official commands.':
        'El propio paquete de Python de Graphisoft para los comandos oficiales.',
    'Open it to fix a component or add one.': 'Ábrelo para corregir un componente o añadir uno.',
    'Every component sends its Tapir command through <code>ToAddOn</code>.':
        'Cada componente envía su comando de Tapir a través de <code>ToAddOn</code>.',
    'Wraps the command in <code>API.ExecuteAddOnCommand</code> and posts it to the port.':
        'Envuelve el comando en <code>API.ExecuteAddOnCommand</code> y lo envía al puerto.',
    'Turns a command\'s schema into a component\'s inputs and outputs.':
        'Convierte el esquema de un comando en las entradas y salidas de un componente.',
    'Writes a component from a command\'s schemas.':
        'Escribe un componente a partir de los esquemas de un comando.',
    'The components, one folder per command group.':
        'Los componentes, una carpeta por grupo de comandos.',
    'The labels of Archicad\'s settings dialogs, which components use as names.':
        'Las etiquetas de los cuadros de diálogo de ajustes de Archicad, que los componentes usan como nombres.',
    'Open it to write a script, change a built-in one or share yours.':
        'Ábrelo para escribir un script, cambiar uno integrado o compartir el tuyo.',
    'One of the examples: every command has a short one.':
        'Uno de los ejemplos: cada comando tiene uno corto.',
    'How the palette starts a script with uv, and tells it the port.':
        'Cómo la paleta inicia un script con uv y le indica el puerto.',
    'How a shared script is laid out, for the Scripts page and the Script Manager.':
        'Cómo se organiza un script compartido, para la página Scripts y el Script Manager.',
    'The palette\'s built-in scripts, packed into the add-on.':
        'Los scripts integrados de la paleta, empaquetados en el add-on.',
    'The scripts people share, one folder each.':
        'Los scripts que comparte la gente, una carpeta cada uno.',
    'Your first Python script': 'Tu primer script en Python',
    'A tutorial: a script with <span class="mono">multiconn_archicad</span>, run from the palette.':
        'Un tutorial: un script con <span class="mono">multiconn_archicad</span>, ejecutado desde la paleta.',
    'A project of its own, by SzamosiMate. What Python users need from Tapir goes there.':
        'Un proyecto propio, de SzamosiMate. Lo que los usuarios de Python necesitan de Tapir va allí.',
    'Its repository: a method for every command, with typed answers.':
        'Su repositorio: un método para cada comando, con respuestas tipadas.',
    'Its documentation starts with one Archicad and <code>UnifiedApi()</code>.':
        'Su documentación empieza con un solo Archicad y <code>UnifiedApi()</code>.',
    'The package on PyPI.': 'El paquete en PyPI.',
    'A project of its own, built on <span class="mono">multiconn_archicad</span>. Open it to change the tools an AI app sees.':
        'Un proyecto propio, construido sobre <span class="mono">multiconn_archicad</span>. Ábrelo para cambiar las herramientas que ve una aplicación de IA.',
    'Its repository.': 'Su repositorio.',
    'How to set it up in Claude, Codex, Cursor and other AI apps.':
        'Cómo configurarlo en Claude, Codex, Cursor y otras aplicaciones de IA.',
    'This website for AI assistants, with every command in <span class="mono">commands.json</span>.':
        'Este sitio web para asistentes de IA, con todos los comandos en <span class="mono">commands.json</span>.',
    'Tests in Archicad': 'Pruebas en Archicad',
    'Open it to prove a change works: checks run in a real Archicad, on an empty project.':
        'Ábrelo para demostrar que un cambio funciona: las comprobaciones se ejecutan en un Archicad real, sobre un proyecto vacío.',
    'A short check: it places a wall, then reads the answer and tests it.':
        'Una comprobación corta: coloca un muro, luego lee la respuesta y la comprueba.',
    'How to write a check.': 'Cómo escribir una comprobación.',
    'Checks every step against the schema of the command it calls, without Archicad.':
        'Comprueba cada paso con el esquema del comando al que llama, sin Archicad.',
    'Every check: the requests, and the answers they must get.':
        'Todas las comprobaciones: las peticiones y las respuestas que deben obtener.',
    'Test pull requests on your own Archicad with the test runner.':
        'Prueba pull requests en tu propio Archicad con el test runner.',
    'Website and automation': 'Sitio web y automatización',
    'Open it to change a page, or to see how a pull request is built, tested and released.':
        'Ábrelo para cambiar una página, o para ver cómo se compila, se prueba y se publica una pull request.',
    'The rules every page of this website follows.':
        'Las reglas que sigue cada página de este sitio web.',
    'How to contribute, and what helps most.': 'Cómo contribuir, y lo que más ayuda.',
    'This website. The references are generated from the code every week.':
        'Este sitio web. Las referencias se generan a partir del código cada semana.',
    'The generators, and the checks every pull request runs.':
        'Los generadores, y las comprobaciones que ejecuta cada pull request.',
    'The builds, the tests, the bots and the Monday release.':
        'Las compilaciones, las pruebas, los bots y la publicación de los lunes.',
    'Pieces of Tapir': 'Piezas de Tapir',

    // Where to start
    'Where to start': 'Por dónde empezar',
    'Something to <em>work on.</em>': 'Algo en lo que <em>trabajar.</em>',
    'The bots try most issues within the hour, so the work that waits for a person is where they got stuck. Say in the issue or pull request that you are on it, so nobody does it twice.':
        'Los bots intentan resolver la mayoría de las issues en menos de una hora, así que el trabajo que espera a una persona está justo donde ellos se atascaron. Di en la issue o en la pull request que te encargas tú, para que nadie lo haga dos veces.',
    'What fails on main': 'Lo que falla en main',
    'Issues labelled <span class="mono">test-blocker</span>: a check that fails in a real Archicad on <span class="mono">main</span> itself, with the failing rows. Fixing one unblocks every pull request that waits for it. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues?q=is%3Aissue+is%3Aopen+label%3Atest-blocker">See them</a>.':
        'Issues con la etiqueta <span class="mono">test-blocker</span>: una comprobación que falla en un Archicad real en el propio <span class="mono">main</span>, con las filas que fallan. Arreglar una desbloquea todas las pull requests que la esperan. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues?q=is%3Aissue+is%3Aopen+label%3Atest-blocker">Verlas</a>.',
    'Where a bot stopped': 'Donde se detuvo un bot',
    'Bot pull requests labelled <span class="mono">needs-maintainer</span>, each with a comment that says why it stopped. Find the cause, then say what you found or fix it in a pull request of your own. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/pulls?q=is%3Apr+is%3Aopen+label%3Aneeds-maintainer">See them</a>.':
        'Pull requests de bots con la etiqueta <span class="mono">needs-maintainer</span>, cada una con un comentario que explica por qué se detuvo. Encuentra la causa y luego cuenta lo que descubriste o arréglalo en una pull request propia. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/pulls?q=is%3Apr+is%3Aopen+label%3Aneeds-maintainer">Verlas</a>.',
    'What no command reaches': 'Lo que ningún comando cubre',
    'The <a href="../api-coverage/">API coverage</a>, <a href="../field-coverage/">field coverage</a> and <a href="../gh-coverage/">Grasshopper coverage</a> list what is still open. An item already in an issue or pull request is marked as claimed or in progress.':
        'La <a href="../api-coverage/">cobertura de la API</a>, la <a href="../field-coverage/">cobertura de campos</a> y la <a href="../gh-coverage/">cobertura de Grasshopper</a> enumeran lo que sigue pendiente. Lo que ya está en una issue o en una pull request aparece como reservado o en curso.',
    'Read this first': 'Lee esto primero',
    '<a href="../limits/">What the Archicad API can\'t do</a> lists what no command can do, with the headers that were checked, so nobody spends a week on one of them.':
        '<a href="../limits/">Lo que la API de Archicad no puede hacer</a> enumera lo que ningún comando puede hacer, con las cabeceras que se revisaron, para que nadie pierda una semana en una de esas cosas.',
    'Not sure where your idea fits? Ask on <a href="https://discord.gg/NAnSennmpY">Discord</a> before you start.':
        '¿No sabes dónde encaja tu idea? Pregunta en <a href="https://discord.gg/NAnSennmpY">Discord</a> antes de empezar.',

    // Build it
    'Build it': 'Compílalo',
    'Your own build, <em>in Archicad.</em>': 'Tu propia compilación, <em>en Archicad.</em>',
    'You need CMake 3.17 or newer, Python 3, and Visual Studio 2026 on Windows or Xcode on a Mac. The build downloads Graphisoft\'s DevKits itself; they are not in the repository.':
        'Necesitas CMake 3.17 o posterior, Python 3, y Visual Studio 2026 en Windows o Xcode en un Mac. La compilación descarga por sí misma los DevKits de Graphisoft; no están en el repositorio.',
    'Get the code': 'Obtén el código',
    'Clone the repository, or your fork of it if you will open a pull request.':
        'Clona el repositorio, o tu fork de él si vas a abrir una pull request.',
    'Run once in a terminal': 'Ejecutar una vez en un terminal',
    'Build the add-on': 'Compila el add-on',
    'On Windows, <span class="mono">build_all_win.bat</span> builds every Archicad version in <span class="mono">devkits.json</span>, which takes a while the first time.':
        'En Windows, <span class="mono">build_all_win.bat</span> compila cada versión de Archicad de <span class="mono">devkits.json</span>, lo que lleva un rato la primera vez.',
    'Run in the repository folder': 'Ejecutar en la carpeta del repositorio',
    'On a Mac, build one version. The first line prints the DevKit address of each Archicad version: put the one of Archicad 30 in the second line.':
        'En un Mac, compila una versión. La primera línea muestra la dirección del DevKit de cada versión de Archicad: pon la de Archicad 30 en la segunda línea.',
    'Load it in Archicad': 'Cárgalo en Archicad',
    'In Archicad, open <em>Options &gt; Add-On Manager</em>, choose <em>Edit List of Available Add-Ons</em>, then <em>Add</em>, and pick the file the build wrote: for Archicad 30, <span class="mono">archicad-addon/Build/AC30/RelWithDebInfo/TapirAddOn_AC30_Win.apx</span> on Windows or <span class="mono">TapirAddOn_AC30_Mac.bundle</span> in the same folder on a Mac. If the installer put Tapir in that Archicad too, turn that one off, so only yours loads.':
        'En Archicad, abre <em>Options &gt; Add-On Manager</em>, elige <em>Edit List of Available Add-Ons</em>, luego <em>Add</em>, y selecciona el archivo que escribió la compilación: para Archicad 30, <span class="mono">archicad-addon/Build/AC30/RelWithDebInfo/TapirAddOn_AC30_Win.apx</span> en Windows o <span class="mono">TapirAddOn_AC30_Mac.bundle</span> en la misma carpeta en un Mac. Si el instalador también puso Tapir en ese Archicad, desactiva ese, para que solo se cargue el tuyo.',
    'Check that it is yours': 'Comprueba que es el tuyo',
    'With a project open, run the example of <code>GetAddOnVersion</code>. Your build answers with the version <span class="mono">main</span> carries, one patch ahead of the latest release, so you can tell it from an installed Tapir.':
        'Con un proyecto abierto, ejecuta el ejemplo de <code>GetAddOnVersion</code>. Tu compilación responde con la versión que lleva <span class="mono">main</span>, un parche por delante de la última versión publicada, así que puedes distinguirla de un Tapir instalado.',
    'Change it, and build again': 'Cámbialo y vuelve a compilar',
    'Archicad loads the add-on when it starts, so quit Archicad before you build again, then start it and try your change: with a short script like the example, or with the change\'s check in the <a href="#test-it">test runner</a>.':
        'Archicad carga el add-on al iniciarse, así que cierra Archicad antes de volver a compilar; luego inícialo y prueba tu cambio: con un script corto como el ejemplo, o con la comprobación del cambio en el <a href="#test-it">test runner</a>.',

    // Add a command
    'Add a command': 'Añadir un comando',
    'A new command, <em>in short.</em>': 'Un comando nuevo, <em>en resumen.</em>',
    '<span class="mono">tools/new_command.py</span> writes most of this from a short spec; the code that calls Archicad\'s API and a real test are yours.':
        '<span class="mono">tools/new_command.py</span> escribe la mayor parte a partir de una especificación corta; el código que llama a la API de Archicad y una prueba real son cosa tuya.',
    '<b aria-hidden="true">1</b><strong>Write the class</strong><span>In the right <span class="mono">Sources/*Commands.cpp</span>, with its input and response schemas, reusing the helpers of <span class="mono">CommandBase</span> and the shared schema definitions.</span>':
        '<b aria-hidden="true">1</b><strong>Escribe la clase</strong><span>En el <span class="mono">Sources/*Commands.cpp</span> que corresponda, con sus esquemas de entrada y de respuesta, reutilizando las funciones auxiliares de <span class="mono">CommandBase</span> y las definiciones de esquema compartidas.</span>',
    '<b aria-hidden="true">2</b><strong>Register it</strong><span>In <span class="mono">AddOnMain.cpp</span>, with the version Tapir is at and a clear description, which becomes its entry in the command reference.</span>':
        '<b aria-hidden="true">2</b><strong>Regístralo</strong><span>En <span class="mono">AddOnMain.cpp</span>, con la versión actual de Tapir y una descripción clara, que será su entrada en la referencia de comandos.</span>',
    '<b aria-hidden="true">3</b><strong>Add an example</strong><span>A short script in <span class="mono">Examples/</span> that calls it, shown with the command.</span>':
        '<b aria-hidden="true">3</b><strong>Añade un ejemplo</strong><span>Un script corto en <span class="mono">Examples/</span> que lo llama, y que se muestra con el comando.</span>',
    '<b aria-hidden="true">4</b><strong>Add a check</strong><span>A file in <span class="mono">Test/checks/</span> that makes its own elements and reads the result back, so it fails without your change.</span>':
        '<b aria-hidden="true">4</b><strong>Añade una comprobación</strong><span>Un archivo en <span class="mono">Test/checks/</span> que crea sus propios elementos y vuelve a leer el resultado, de modo que falla sin tu cambio.</span>',
    '<b aria-hidden="true">5</b><strong>Write a release note</strong><span>End the commit with a <span class="mono">Release-note:</span> line: one plain sentence for an architect.</span>':
        '<b aria-hidden="true">5</b><strong>Escribe una nota de versión</strong><span>Termina el commit con una línea <span class="mono">Release-note:</span>: una frase sencilla para un arquitecto.</span>',
    '<b aria-hidden="true">6</b><strong>Open a pull request</strong><span>It is built for every Archicad version, reviewed and tested in Archicad, then released on a Monday.</span>':
        '<b aria-hidden="true">6</b><strong>Abre una pull request</strong><span>Se compila para cada versión de Archicad, se revisa y se prueba en Archicad, y luego se publica un lunes.</span>',
    'Building the add-on, the rules for checks and what helps most are in <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/CONTRIBUTING.md">the contributing guide</a>. Testing pull requests on your own Archicad is on <a href="../test/">Help test</a>.':
        'Cómo compilar el add-on, las reglas de las comprobaciones y lo que más ayuda están en <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/CONTRIBUTING.md">la guía de contribución</a>. Cómo probar pull requests en tu propio Archicad está en <a href="../test/">Ayudar a probar</a>.',

    // Try it by hand
    'Try it by hand': 'Pruébalo a mano',
    'One command, <em>by hand.</em>': 'Un comando, <em>a mano.</em>',
    'The quickest loop while you write a command: run its example against your build and read the whole answer, before a script or Grasshopper is involved. <span class="mono">tools/new_command.py</span> writes a starter example for a new command, and with <code>debug = True</code> the <span class="mono">aclib</span> helper prints what it sends and what Archicad answers.':
        'El ciclo más rápido mientras escribes un comando: ejecuta su ejemplo contra tu compilación y lee la respuesta completa, antes de que entren en juego un script o Grasshopper. <span class="mono">tools/new_command.py</span> escribe un ejemplo inicial para un comando nuevo, y con <code>debug = True</code> el módulo auxiliar <span class="mono">aclib</span> muestra lo que envía y lo que responde Archicad.',
    '<strong>Refused by Archicad.</strong> Archicad checks the parameters against the command\'s schema before your code runs, and <span class="mono">aclib</span> prints its error. When Tapir is not loaded at all, it says that instead.':
        '<strong>Rechazado por Archicad.</strong> Archicad comprueba los parámetros con el esquema del comando antes de que se ejecute tu código, y <span class="mono">aclib</span> muestra su error. Si Tapir ni siquiera está cargado, te lo dice.',
    '<strong>Failed as a whole.</strong> The command answers with an <code>error</code> that has a <code>code</code> and a <code>message</code>.':
        '<strong>Falla en su conjunto.</strong> El comando responde con un <code>error</code> que tiene un <code>code</code> y un <code>message</code>.',
    '<strong>Failed for one item.</strong> A command that works on a list answers with <code>executionResults</code>, one for each item, each with <code>success</code> and, when it failed, its <code>error</code>.':
        '<strong>Falla en un solo elemento.</strong> Un comando que trabaja con una lista responde con <code>executionResults</code>, uno por elemento, cada uno con <code>success</code> y, si falló, su <code>error</code>.',
    'An example, with debug on': 'Un ejemplo, con debug activado',

    // Test it
    'Test it': 'Ponlo a prueba',
    'Test it <em>before you push.</em>': 'Pruébalo <em>antes de hacer push.</em>',
    'The build checks run these too, but a failure there costs you a round trip. Run the quick ones after every change, and your check in Archicad before you open the pull request.':
        'Las comprobaciones de compilación también ejecutan esto, pero un fallo ahí te cuesta una ronda más. Ejecuta las rápidas después de cada cambio, y tu comprobación en Archicad antes de abrir la pull request.',
    'Without Archicad, in a minute': 'Sin Archicad, en un minuto',
    'The first line writes the command reference from your code, so the next two see your command: one example for each command, and every check\'s steps against the schemas of the commands they call. The last line puts the reference back, as the Monday release writes it.':
        'La primera línea genera la referencia de comandos a partir de tu código, para que las dos siguientes vean tu comando: un ejemplo por cada comando, y los pasos de cada comprobación frente a los esquemas de los comandos que llaman. La última línea deja la referencia como estaba, ya que la escribe la publicación de los lunes.',
    'In Archicad, with your build': 'En Archicad, con tu compilación',
    'Start Archicad with your build loaded and a new, empty project, then run your check with the test runner. It finds Archicad\'s port itself and needs no GitHub account.':
        'Inicia Archicad con tu compilación cargada y un proyecto nuevo y vacío, y luego ejecuta tu comprobación con el test runner. Encuentra solo el puerto de Archicad y no necesita una cuenta de GitHub.',
    'After <span class="mono">setup</span>, which asks a few questions once, <span class="mono">trial --ac 30 --build &lt;your add-on&gt;</span> runs the whole round for you: it loads your build, starts Archicad, runs the checks, quits and puts your own Tapir back. The <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/tools/community-test-runner/README.md">runner\'s guide</a> has every command.':
        'Después de <span class="mono">setup</span>, que hace unas pocas preguntas una sola vez, <span class="mono">trial --ac 30 --build &lt;your add-on&gt;</span> hace toda la ronda por ti: carga tu compilación, inicia Archicad, ejecuta las comprobaciones, lo cierra y vuelve a poner tu propio Tapir. La <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/tools/community-test-runner/README.md">guía del runner</a> tiene todos los comandos.',

    // The other pieces
    'The other pieces': 'Las otras piezas',
    'The plugin and the website, <em>too.</em>': 'El plugin y el sitio web, <em>también.</em>',
    'Each builds on its own, without the add-on.': 'Cada uno se compila por su cuenta, sin el add-on.',
    'On Windows, with Visual Studio and its .NET desktop workload. Run it in the Developer Command Prompt that Visual Studio installs.':
        'En Windows, con Visual Studio y su carga de trabajo de escritorio .NET. Ejecútalo en el Developer Command Prompt que instala Visual Studio.',
    'In Rhino, run <span class="mono">GrasshopperDeveloperSettings</span>, add the build\'s folder, <span class="mono">grasshopper-plugin/<wbr>TapirGrasshopperPlugin/<wbr>bin/<wbr>Debug/<wbr>net48</span> for Rhino 7 or <span class="mono">net7.0</span> next to it for Rhino 8, and start Grasshopper. If the tapir package is installed from the Package Manager, uninstall it first, so only yours loads.':
        'En Rhino, ejecuta <span class="mono">GrasshopperDeveloperSettings</span>, añade la carpeta de la compilación, <span class="mono">grasshopper-plugin/<wbr>TapirGrasshopperPlugin/<wbr>bin/<wbr>Debug/<wbr>net48</span> para Rhino 7 o <span class="mono">net7.0</span>, junto a ella, para Rhino 8, e inicia Grasshopper. Si el paquete tapir está instalado desde el Package Manager, desinstálalo antes, para que solo se cargue el tuyo.',
    'The website': 'El sitio web',
    'Plain HTML, CSS and JavaScript in <span class="mono">docs/</span>, with nothing to build. Serve the folder and open <span class="mono">http://localhost:8000/</span>; add <span class="mono">?lang=de</span> to a page\'s address to see it in German.':
        'HTML, CSS y JavaScript sin más en <span class="mono">docs/</span>, sin nada que compilar. Sirve la carpeta y abre <span class="mono">http://localhost:8000/</span>; añade <span class="mono">?lang=es</span> a la dirección de una página para verla en español.',
    'Every page follows <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/branding/WEBSITE_STYLE.md">the style rules</a>, and every text it shows needs its seven translations in <span class="mono">docs/assets/i18n/</span>. Before you push, <span class="mono">tools/<wbr>check_site_lists.py</span> checks the links and the lists against the code.':
        'Cada página sigue <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/branding/WEBSITE_STYLE.md">las reglas de estilo</a>, y cada texto que muestra necesita sus siete traducciones en <span class="mono">docs/assets/i18n/</span>. Antes de hacer push, <span class="mono">tools/<wbr>check_site_lists.py</span> comprueba los enlaces y las listas frente al código.',

    // Before you open it
    'Before you open it': 'Antes de abrirla',
    'What every pull request <em>needs.</em>': 'Lo que cada pull request <em>necesita.</em>',
    'The build checks and the review look for these, so they are the quickest way to a merge.':
        'Las comprobaciones de compilación y la revisión buscan estos puntos, así que son el camino más rápido hacia la fusión.',
    'A check of its own': 'Una comprobación propia',
    'A file in <span class="mono">Test/checks/</span> that makes its own elements and reads the result back, so it fails without your change. <a href="#find-checks">See one</a>.':
        'Un archivo en <span class="mono">Test/checks/</span> que crea sus propios elementos y vuelve a leer el resultado, de modo que falla sin tu cambio. <a href="#find-checks">Ver una</a>.',
    'Checks only get stricter': 'Las comprobaciones solo se vuelven más estrictas',
    'No removed row, wider tolerance or answer that accepts either outcome to make a check pass: the guardrails job fails it.':
        'Nada de quitar filas, ampliar tolerancias ni aceptar cualquiera de los dos resultados para que una comprobación pase: el job guardrails hace fallar la pull request.',
    'Shared shapes, once': 'Formas compartidas, una sola vez',
    'A shape two commands use is a definition in <span class="mono">CommonSchemaDefinitions.json</span>, which they refer to with <code>$ref</code>.':
        'Una forma que usan dos comandos es una definición en <span class="mono">CommonSchemaDefinitions.json</span>, a la que ambos se refieren con <code>$ref</code>.',
    'No success for nothing': 'Ningún éxito sin resultado',
    'When Archicad refuses or ignores a change, the command reads back and returns an error that says so.':
        'Cuando Archicad rechaza o ignora un cambio, el comando vuelve a leer y devuelve un error que lo dice.',
    'Every Archicad version': 'Cada versión de Archicad',
    'Code that needs a newer API goes inside <code>#if ServerMainVers_…</code>, so the older versions still build.':
        'El código que necesita una API más reciente va dentro de <code>#if ServerMainVers_…</code>, para que las versiones anteriores sigan compilando.',
    'The version main carries': 'La versión que lleva main',
    'Register a new command with the version in <span class="mono">tools/package_info.json</span>; the release corrects it when it needs to.':
        'Registra un comando nuevo con la versión de <span class="mono">tools/package_info.json</span>; la publicación la corrige cuando hace falta.',
    'A line for the notes': 'Una línea para las notas',
    'End the commit with <span class="mono">Release-note:</span> or <span class="mono">Release-fix:</span> and one plain sentence for an architect.':
        'Termina el commit con <span class="mono">Release-note:</span> o <span class="mono">Release-fix:</span> y una frase sencilla para un arquitecto.',
    'No generated files': 'Sin archivos generados',
    'The command reference and the copies for AI assistants are written by the Monday release: leave them out.':
        'La referencia de comandos y las copias para asistentes de IA las escribe la publicación de los lunes: no las incluyas.',

    // Your pull request
    'Your pull request': 'Tu pull request',
    'From pull request to <em>release.</em>': 'De la pull request a la <em>publicación.</em>',
    'Most of it runs by itself, and a person decides what a machine cannot.':
        'La mayor parte funciona sola, y una persona decide lo que una máquina no puede decidir.',
    '<b aria-hidden="true">1</b><strong>It is built</strong><span>For every Archicad version on Windows, and the oldest and newest on a Mac. A change only to docs, tests or examples skips the builds.</span>':
        '<b aria-hidden="true">1</b><strong>Se compila</strong><span>Para cada versión de Archicad en Windows, y para la más antigua y la más reciente en un Mac. Un cambio solo en la documentación, las pruebas o los ejemplos se salta las compilaciones.</span>',
    '<b aria-hidden="true">2</b><strong>It is checked</strong><span>The examples, every check against the schemas of the commands it calls, the website\'s lists and the guardrails, all without Archicad.</span>':
        '<b aria-hidden="true">2</b><strong>Se comprueba</strong><span>Los ejemplos, cada comprobación frente a los esquemas de los comandos que llama, las listas del sitio web y los guardrails, todo sin Archicad.</span>',
    '<b aria-hidden="true">3</b><strong>Claude reviews it</strong><span>The review bot reads it against the repository\'s rules and sets the <span class="mono">claude-review</span> status. Answer a finding in a comment and it looks again.</span>':
        '<b aria-hidden="true">3</b><strong>Claude la revisa</strong><span>El bot de revisión la lee según las reglas del repositorio y fija el estado <span class="mono">claude-review</span>. Responde a una observación en un comentario y la vuelve a mirar.</span>',
    '<b aria-hidden="true">4</b><strong>Testers run it in Archicad</strong><span>With the <span class="mono">needs-test</span> label, which a maintainer sets, testers\' runners install its build and run its checks and the existing checks it reaches.</span>':
        '<b aria-hidden="true">4</b><strong>Los testers la prueban en Archicad</strong><span>Con la etiqueta <span class="mono">needs-test</span>, que pone un mantenedor, los runners de los testers instalan su compilación y ejecutan sus comprobaciones y las comprobaciones existentes a las que llega.</span>',
    '<b aria-hidden="true">5</b><strong>It is merged</strong><span>Green builds, a passing review and a trusted tester\'s pass in the international Archicad: then auto-merge or a maintainer merges it.</span>':
        '<b aria-hidden="true">5</b><strong>Se fusiona</strong><span>Compilaciones en verde, una revisión aprobada y el pase de un tester de confianza en el Archicad internacional: entonces la fusiona el auto-merge o un mantenedor.</span>',
    '<b aria-hidden="true">6</b><strong>It ships on Monday</strong><span>The weekly release puts your <span class="mono">Release-note:</span> line in its notes and thanks everyone whose pull request it carries.</span>':
        '<b aria-hidden="true">6</b><strong>Se publica el lunes</strong><span>La publicación semanal pone tu línea <span class="mono">Release-note:</span> en sus notas y da las gracias a todas las personas cuyas pull requests incluye.</span>',
    'The bots\' comments are part of the process, not a verdict on you, and a person reads every pull request too. Ask in the pull request itself, or on <a href="https://discord.gg/NAnSennmpY">Discord</a>.':
        'Los comentarios de los bots son parte del proceso, no un veredicto sobre ti, y una persona también lee cada pull request. Pregunta en la propia pull request, o en <a href="https://discord.gg/NAnSennmpY">Discord</a>.',

    // Words to know
    'Words to know': 'Palabras clave',
    'Words you will <em>meet.</em>': 'Palabras que <em>encontrarás.</em>',
    'The terms the code, the issues and this website use.':
        'Los términos que usan el código, las issues y este sitio web.',
    'Add-On': 'Add-On',
    'A plug-in compiled for one Archicad version: <span class="mono">.apx</span> on Windows, <span class="mono">.bundle</span> on macOS.':
        'Un complemento compilado para una versión de Archicad: <span class="mono">.apx</span> en Windows, <span class="mono">.bundle</span> en macOS.',
    'DevKit': 'DevKit',
    'Graphisoft\'s C++ headers and libraries for add-ons, one per Archicad version.':
        'Las cabeceras y bibliotecas de C++ de Graphisoft para add-ons, uno por versión de Archicad.',
    'JSON command': 'Comando JSON',
    'A named request with JSON parameters and a JSON answer, sent to Archicad\'s port.':
        'Una petición con nombre, con parámetros JSON y una respuesta JSON, enviada al puerto de Archicad.',
    'Schema': 'Esquema',
    'What a command accepts and returns; the command reference and the Python client are built from it.':
        'Lo que un comando acepta y devuelve; la referencia de comandos y el cliente de Python se generan a partir de él.',
    'Official command': 'Comando oficial',
    'Built into Archicad, named <span class="mono">API.…</span>, and there without Tapir.':
        'Integrado en Archicad, con el nombre <span class="mono">API.…</span>, y disponible sin Tapir.',
    'Tapir command': 'Comando de Tapir',
    'There only with the add-on, and sent through <span class="mono">API.ExecuteAddOnCommand</span>.':
        'Disponible solo con el add-on, y enviado a través de <span class="mono">API.ExecuteAddOnCommand</span>.',
    'The Model Context Protocol, through which an AI app uses tools. The Tapir MCP server makes Tapir\'s commands into tools.':
        'El Model Context Protocol, con el que una aplicación de IA usa herramientas. El servidor MCP de Tapir convierte los comandos de Tapir en herramientas.',
    'Tapir\'s official Python client, which can also talk to several Archicads at once.':
        'El cliente oficial de Python de Tapir, que también puede hablar con varios Archicad a la vez.',
    'uv and uvx': 'uv y uvx',
    'A Python launcher. The palette runs scripts with uv, and AI apps start the MCP server with uvx.':
        'Un lanzador de Python. La paleta ejecuta scripts con uv, y las aplicaciones de IA inician el servidor MCP con uvx.',
    'Palette': 'Paleta',
    'Tapir\'s window in Archicad that lists scripts and runs them.':
        'La ventana de Tapir en Archicad que lista los scripts y los ejecuta.',
    'Check': 'Comprobación',
    'A test of a command, in <span class="mono">archicad-addon/Test/checks/</span>, played in a real Archicad.':
        'Una prueba de un comando, en <span class="mono">archicad-addon/Test/checks/</span>, que se ejecuta en un Archicad real.',
    'Test runner': 'Test runner',
    'A program testers run that installs a pull request\'s add-on in their Archicad and plays its checks.':
        'Un programa que ejecutan los testers: instala el add-on de una pull request en su Archicad y ejecuta sus comprobaciones.',

    // Next step
    'Next step': 'Siguiente paso',
    'Code': 'Código',
    'Read the code': 'Lee el código',
    'Start with AddOnMain.cpp and one of the command files, then pick an issue to work on.':
        'Empieza por AddOnMain.cpp y uno de los archivos de comandos, y luego elige una issue en la que trabajar.',
    'Open the repository': 'Abrir el repositorio',
    'Read the contributing guide': 'Leer la guía de contribución'
});
