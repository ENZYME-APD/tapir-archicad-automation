(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    // The Python page (python/index.html)
    'Archicad Python scripting | Tapir':
        'Scripts de Archicad en Python | Tapir',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Python':
        '<a href="../">Tapir</a> / <a href="../docs/">Documentación</a> / Python',
    'Archicad in <em>Python.</em>':
        'Archicad en <em>Python.</em>',
    '<a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> is Tapir\'s official Python client: a method for every Tapir and Archicad command, parameters checked before they are sent, and answers as Python objects. Start with one open project and a short script.':
        '<a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> es el cliente oficial de Python de Tapir: un método para cada comando de Tapir y de Archicad, parámetros comprobados antes de enviarlos y respuestas como objetos de Python. Empieza con un proyecto abierto y un script corto.',
    'Your first <em>script.</em>':
        'Tu primer <em>script.</em>',
    'Four steps, from an empty folder to a script you run from Archicad\'s Tapir palette.':
        'Cuatro pasos, de una carpeta vacía a un script que ejecutas desde la paleta de Tapir en Archicad.',
    'Get ready':
        'Prepárate',
    'Install the Tapir Add-On, as <a href="../start/#install">Get started</a> shows, and <a href="https://docs.astral.sh/uv/getting-started/installation/">uv</a>, which runs Python scripts and installs what they need. The Tapir palette offers to install uv the first time it runs a Python script, so you may have it already.':
        'Instala el Add-On de Tapir, como muestra <a href="../start/#install">Empezar</a>, y <a href="https://docs.astral.sh/uv/getting-started/installation/">uv</a>, que ejecuta scripts de Python e instala lo que necesitan. La paleta de Tapir ofrece instalar uv la primera vez que ejecuta un script de Python, así que puede que ya lo tengas.',
    'Then open a project in Archicad. For this first script, keep only one Archicad open.':
        'Después abre un proyecto en Archicad. Para este primer script, deja abierto un solo Archicad.',
    'Write the script':
        'Escribe el script',
    'Save this as <code>count_walls.py</code> in any folder. The first block tells uv which Python and packages the script needs; the second tells the Tapir palette that the script only reads.':
        'Guarda esto como <code>count_walls.py</code> en cualquier carpeta. El primer bloque le dice a uv qué Python y qué paquetes necesita el script; el segundo le dice a la paleta de Tapir que el script solo lee.',
    '<code>api</code> is your client: <code>api.tapir</code> holds Tapir\'s commands and <code>api.official</code> Archicad\'s own. <code>get_elements_by_type</code> returns the identifiers of the walls, which <code>len</code> counts. The script changes nothing in the project.':
        '<code>api</code> es tu cliente: <code>api.tapir</code> contiene los comandos de Tapir y <code>api.official</code> los del propio Archicad. <code>get_elements_by_type</code> devuelve los identificadores de los muros, que <code>len</code> cuenta. El script no cambia nada en el proyecto.',
    'Run it':
        'Ejecútalo',
    'In a terminal, in the script\'s folder. The first run downloads the package; the numbers are your project\'s.':
        'En un terminal, en la carpeta del script. La primera ejecución descarga el paquete; los números son los de tu proyecto.',
    'To run it from Archicad, put the file in <code>Documents/Tapir/custom-scripts</code>, open <em>Tapir &gt; Tapir Palette</em>, choose <em>Reload scripts...</em> in its list, then choose the script and run it. The palette tells the script the port of its own Archicad and <code>UnifiedApi()</code> reads it, so the script works on the Archicad you started it from, even with several open.':
        'Para ejecutarlo desde Archicad, pon el archivo en <code>Documents/Tapir/custom-scripts</code>, abre <em>Tapir &gt; Tapir Palette</em>, elige <em>Reload scripts...</em> en su lista y luego elige el script y ejecútalo. La paleta le pasa al script el puerto de su propio Archicad y <code>UnifiedApi()</code> lo lee, así que el script trabaja con el Archicad desde el que lo iniciaste, aunque haya varios abiertos.',
    'Call any command':
        'Llama a cualquier comando',
    'Every Tapir command is a method of <code>api.tapir</code>, named in snake_case and grouped by task: <a href="../archicad-addon/#GetSelectedElements"><code>GetSelectedElements</code></a> is <code>api.tapir.element.get_selected_elements()</code>, <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a> is <code>api.tapir.element_creation.create_walls()</code>. Your editor\'s completion lists the groups, the methods and their parameters, and the <a href="https://szamosimate.github.io/multiconn_archicad/reference/commands/">command catalogue</a> lists them all. Add these lines to the script to print the selection and the project\'s name:':
        'Cada comando de Tapir es un método de <code>api.tapir</code>, con nombre en snake_case y agrupado por tarea: <a href="../archicad-addon/#GetSelectedElements"><code>GetSelectedElements</code></a> es <code>api.tapir.element.get_selected_elements()</code>, <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a> es <code>api.tapir.element_creation.create_walls()</code>. El autocompletado de tu editor muestra los grupos, los métodos y sus parámetros, y el <a href="https://szamosimate.github.io/multiconn_archicad/reference/commands/">catálogo de comandos</a> los lista todos. Añade estas líneas al script para mostrar la selección y el nombre del proyecto:',
    'A command the client does not know yet can still be sent as plain JSON: <code>CoreCommands().post_tapir_command("GetProjectInfo")</code> returns its answer as a dictionary.':
        'Un comando que el cliente aún no conoce se puede enviar igualmente como JSON: <code>CoreCommands().post_tapir_command("GetProjectInfo")</code> devuelve su respuesta como un diccionario.',
    'Good to know':
        'Conviene saber',
    '<b>Target</b><strong>Which Archicad</strong><span>Without a port, <code>UnifiedApi()</code> uses the first Archicad it finds on ports 19723 to 19743, not the window in front. Give one with <code>UnifiedApi(port=19724)</code>, but not in a script for the palette, which passes its own.</span>':
        '<b>Destino</b><strong>Qué Archicad</strong><span>Sin puerto, <code>UnifiedApi()</code> usa el primer Archicad que encuentra en los puertos 19723 a 19743, no la ventana en primer plano. Indica uno con <code>UnifiedApi(port=19724)</code>, pero no en un script para la paleta, que pasa el suyo.</span>',
    '<b>Errors</b><strong>If it fails</strong><span><code>APIConnectionError</code> means no Archicad answered: open a project, and check the port. If <code>uv</code> is not recognized, install it and open a new terminal.</span>':
        '<b>Errores</b><strong>Si falla</strong><span><code>APIConnectionError</code> significa que ningún Archicad respondió: abre un proyecto y comprueba el puerto. Si no se reconoce <code>uv</code>, instálalo y abre un terminal nuevo.</span>',
    '<b>Projects</b><strong>Several Archicads</strong><span>To find, choose or switch projects, add multiconn_archicad\'s <a href="https://szamosimate.github.io/multiconn_archicad/connection-management/discovery-and-selection/">connection management</a> when your tool needs it.</span>':
        '<b>Proyectos</b><strong>Varios Archicad</strong><span>Para encontrar, elegir o cambiar de proyecto, añade la <a href="https://szamosimate.github.io/multiconn_archicad/connection-management/discovery-and-selection/">gestión de conexiones</a> de multiconn_archicad cuando tu herramienta la necesite.</span>',
    'Next step':
        'Siguiente paso',
    'Documentation':
        'Documentación',
    'The multiconn_archicad docs':
        'La documentación de multiconn_archicad',
    'Element queries, properties, errors, several projects and whole applications, by the package\'s author.':
        'Consultas de elementos, propiedades, errores, varios proyectos y aplicaciones completas, por el autor del paquete.',
    'Read the documentation':
        'Leer la documentación',
    'Tutorial':
        'Tutorial',
    'Without a package':
        'Sin paquete',
    'The same start with Tapir\'s own <span class="mono">aclib</span> helper and Python\'s standard library.':
        'El mismo comienzo con <span class="mono">aclib</span>, la ayuda propia de Tapir, y la biblioteca estándar de Python.',
    'Read the tutorial':
        'Leer el tutorial',
    'Reference':
        'Referencia',
    'Every command':
        'Cada comando',
    'Each Tapir command with its parameters, its answer and an example.':
        'Cada comando de Tapir con sus parámetros, su respuesta y un ejemplo.',
    'Open the reference':
        'Abrir la referencia',
    'Script Archicad in Python with multiconn_archicad, Tapir\'s official Python client: install it, count the walls of the open project, and run the script from the Tapir palette.':
        'Programa Archicad en Python con multiconn_archicad, el cliente oficial de Python de Tapir: instálalo, cuenta los muros del proyecto abierto y ejecuta el script desde la paleta de Tapir.'
});
