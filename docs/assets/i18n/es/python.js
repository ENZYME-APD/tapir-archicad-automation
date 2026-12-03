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
    'Three steps, from an empty folder to a script you run from Archicad\'s Tapir palette. For everything after it, read <a href="https://szamosimate.github.io/multiconn_archicad/">multiconn_archicad\'s documentation</a>.':
        'Tres pasos, de una carpeta vacía a un script que ejecutas desde la paleta de Tapir en Archicad. Para todo lo demás, lee la <a href="https://szamosimate.github.io/multiconn_archicad/">documentación de multiconn_archicad</a>.',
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
    'Next step':
        'Siguiente paso',
    'Documentation':
        'Documentación',
    'The multiconn_archicad docs':
        'La documentación de multiconn_archicad',
    'Every command, element queries, properties, errors, several projects and whole applications, by the package\'s author.':
        'Cada comando, consultas de elementos, propiedades, errores, varios proyectos y aplicaciones completas, por el autor del paquete.',
    'Read the documentation':
        'Leer la documentación',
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
