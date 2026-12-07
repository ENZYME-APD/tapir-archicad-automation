/* Español: the Get started page (start/index.html). See ../README.md.
   The menu, palette and button names of Archicad and Tapir stay English, as the add-on shows them. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Automate Archicad with Python – get started | Tapir': 'Automatizar Archicad con Python – primeros pasos | Tapir',
    'Install Tapir, run a script from the Tapir palette in Archicad, add more scripts, write a first Python script and install the Grasshopper plugin.':
        'Instalar Tapir, ejecutar un script desde la paleta de Tapir en Archicad, añadir más scripts, escribir un primer script en Python e instalar el plugin de Grasshopper.',
    '<a href="../">Tapir</a> / Get started': '<a href="../">Tapir</a> / Empezar',
    'Get <em>started.</em>': 'Para <em>empezar.</em>',
    'From download to your first script in about ten minutes. Steps 1 to 4 need no programming; step 3 has you paste a few lines into a settings file.':
        'De la descarga a tu primer script en unos diez minutos. Los pasos 1 a 4 no requieren programar; en el paso 3 pegas unas líneas en un archivo de configuración.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tutorials</strong> Prefer watching? The <a href="../tutorials/">Tapir video tutorials</a> walk through installing Tapir and using it. Written tutorials, step by step: <a href="../tutorials/export-properties-to-excel/">properties to Excel</a>, <a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>, <a href="../tutorials/batch-rename-views/">renaming views</a>, <a href="../tutorials/number-doors-and-windows-by-zone/">numbering doors and windows</a> and <a href="../tutorials/first-python-script/">your first Python script</a>.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tutoriales</strong> ¿Prefieres verlo? Los <a href="../tutorials/">vídeos tutoriales de Tapir</a> (en inglés) muestran cómo instalar Tapir y usarlo. Tutoriales escritos (en inglés), paso a paso: <a href="../tutorials/export-properties-to-excel/">propiedades a Excel</a>, <a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>, <a href="../tutorials/batch-rename-views/">renombrar vistas</a>, <a href="../tutorials/number-doors-and-windows-by-zone/">numerar puertas y ventanas</a> y <a href="../tutorials/first-python-script/">tu primer script de Python</a>.',
    'Steps': 'Pasos',

    // 1. Install
    'Install Tapir': 'Instalar Tapir',
    '<strong>With the installer (recommended).</strong> It finds every Archicad version on the computer and installs the matching add-on into each, so Archicad loads it on its next start.':
        '<strong>Con el instalador (recomendado).</strong> Encuentra todas las versiones de Archicad del ordenador e instala en cada una el add-on correspondiente, para que Archicad lo cargue en su próximo inicio.',
    'Download <span class="os">Windows</span>': 'Descargar <span class="os">Windows</span>',
    'Download <span class="os">macOS</span>': 'Descargar <span class="os">macOS</span>',
    'Tapir works with Archicad <span data-live-value="archicad-range"></span>, on Windows and macOS.':
        'Tapir funciona con Archicad <span data-live-value="archicad-range"></span>, en Windows y macOS.',
    '<strong>macOS:</strong> unzip the download and open the app.':
        '<strong>macOS:</strong> descomprime la descarga y abre la aplicación.',
    '<strong>Prefer to install by hand?</strong> Download the <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> or <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> file for your Archicad version from the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">latest release</a>, then in Archicad: <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, browse to the file and click <em>OK</em>.':
        '<strong>¿Prefieres instalarlo a mano?</strong> Descarga el archivo <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> o <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> de tu versión de Archicad desde la <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">última versión publicada</a>, y luego en Archicad: <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, busca el archivo y haz clic en <em>OK</em>.',
    'Tapir keeps itself up to date: it tells you when a new version is out and installs it for you.':
        'Tapir se mantiene actualizado solo: te avisa cuando sale una nueva versión y la instala por ti.',
    'Uninstall or remove Tapir': 'Desinstalar o quitar Tapir',
    'Close Archicad, run the installer again, select the Archicad versions and click <em>Uninstall</em>. If Tapir was installed for all users of the computer, choose that option first (it needs administrator rights).':
        'Cierra Archicad, vuelve a ejecutar el instalador, selecciona las versiones de Archicad y haz clic en <em>Desinstalar</em>. Si Tapir se instaló para todos los usuarios del ordenador, elige primero esa opción (requiere derechos de administrador).',
    'Added by hand? In Archicad, open <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, select the Tapir add-on, click <em>Remove</em> and restart Archicad. Then delete the add-on file if you no longer need it.':
        '¿Lo añadiste a mano? En Archicad, abre <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, selecciona el add-on de Tapir, haz clic en <em>Remove</em> y reinicia Archicad. Después borra el archivo del add-on si ya no lo necesitas.',

    // 2. Run a script
    'Run your first script': 'Ejecuta tu primer script',
    'Tapir runs the scripts with <a href="https://docs.astral.sh/uv/">uv</a>, which brings the Python and the packages each script needs. If uv is not installed yet, Tapir offers to install it the first time you run a script.':
        'Tapir ejecuta los scripts con <a href="https://docs.astral.sh/uv/">uv</a>, que trae el Python y los paquetes que necesita cada script. Si uv aún no está instalado, Tapir ofrece instalarlo la primera vez que ejecutas un script.',

    // 3. An AI assistant
    'Connect an AI assistant': 'Conecta un asistente de IA',
    'Claude, Antigravity, Codex or a local model in LM Studio or Ollama can read and change your project through Tapir while you chat: you ask in plain words, and it sends the Tapir commands. It connects through the Tapir MCP server, which runs with uv, the tool from step 2: run a script once first, so that uv is installed.':
        'Claude, Antigravity, Codex o un modelo local en LM Studio u Ollama pueden leer y cambiar tu proyecto a través de Tapir mientras chateas: preguntas con palabras sencillas y el asistente envía los comandos de Tapir. Se conecta mediante el servidor MCP de Tapir, que funciona con uv, la herramienta del paso 2: ejecuta antes un script una vez para que uv quede instalado.',
    'For <strong>Claude Desktop</strong>: open <em>Settings &gt; Developer</em>, click <em>Edit Config</em>, paste this into <span class="mono">claude_desktop_config.json</span> and save. Then quit Claude completely (closing its window is not enough) and open it again.':
        'Para <strong>Claude Desktop</strong>: abre <em>Settings &gt; Developer</em>, haz clic en <em>Edit Config</em>, pega esto en <span class="mono">claude_desktop_config.json</span> y guarda. Después cierra Claude por completo (cerrar su ventana no basta) y vuelve a abrirlo.',
    'If the file already lists other servers, keep them: add only the <span class="mono">ArchicadTapir</span> entry inside <span class="mono">mcpServers</span>, with a comma after the entry before it.':
        'Si el archivo ya tiene otros servidores, consérvalos: añade solo la entrada <span class="mono">ArchicadTapir</span> dentro de <span class="mono">mcpServers</span>, con una coma después de la entrada anterior.',
    'With a project open in Archicad, ask it: "What Archicad projects do I have open?" An AI assistant can change the model too, so try changes on a copy of your project first.':
        'Con un proyecto abierto en Archicad, pregúntale: «¿Qué proyectos de Archicad tengo abiertos?» Un asistente de IA también puede cambiar el modelo, así que prueba los cambios primero en una copia de tu proyecto.',
    '<a href="../ai/#mcp-servers">The full setup for Claude, Antigravity, Codex and local models, and what to do when it does not work</a>':
        '<a href="../ai/#mcp-servers">La configuración completa para Claude, Antigravity, Codex y modelos locales, y qué hacer si no funciona</a>',

    // 4. More scripts
    'Add more scripts': 'Añade más scripts',
    '<code>path</code> is the folder (on macOS for example <code>/Users/me/Documents/Tapir scripts</code>). In JSON, a Windows path\'s backslashes are doubled.':
        '<code>path</code> es la carpeta (en macOS, por ejemplo, <code>/Users/me/Documents/Tapir scripts</code>). En JSON, las barras invertidas de una ruta de Windows se escriben dobles.',
    '<code>displayName</code> is the name the palette shows for the folder\'s scripts; without it, the folder\'s name is used.':
        '<code>displayName</code> es el nombre que muestra la paleta para los scripts de la carpeta; sin él, se usa el nombre de la carpeta.',
    'Optionally, <code>includePattern</code> and <code>excludePattern</code> are regular expressions that choose which files of the folder the palette lists.':
        'Opcionalmente, <code>includePattern</code> y <code>excludePattern</code> son expresiones regulares que eligen qué archivos de la carpeta lista la paleta.',
    'The palette lists the folder\'s scripts next to the built-in ones the next time it loads its scripts.':
        'La paleta lista los scripts de la carpeta junto a los incluidos la próxima vez que cargue sus scripts.',
    'Many scripts use the helpers of the built-in scripts, the <code>utilities</code> and <code>aclib</code> folders. A Tapir newer than 2.0.0 gives them to every script it runs, so nothing more is needed. With Tapir 2.0.0 or older, copy those two folders from <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">builtin-scripts</a> next to the script.':
        'Muchos scripts usan las funciones auxiliares de los scripts incluidos, las carpetas <code>utilities</code> y <code>aclib</code>. Un Tapir más reciente que 2.0.0 se las da a cada script que ejecuta, así que no hace falta nada más. Con Tapir 2.0.0 o anterior, copia esas dos carpetas de <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">builtin-scripts</a> junto al script.',

    // 5. Python
    'Write a script of your own': 'Escribe tu propio script',
    'Save this as <code>CountWalls.py</code> in the folder <code>Documents/Tapir/custom-scripts</code> (make the folder if it is not there yet). In Archicad, choose <em>Tapir Palette</em> from the <em>Tapir</em> menu, then <em>Reload scripts...</em> at the bottom of its script list, pick <em>CountWalls</em> and click <em>Run Script</em>. What it prints appears in Archicad\'s Session Report window.':
        'Guarda esto como <code>CountWalls.py</code> en la carpeta <code>Documents/Tapir/custom-scripts</code> (crea la carpeta si aún no existe). En Archicad, elige <em>Tapir Palette</em> en el menú <em>Tapir</em>, luego <em>Reload scripts...</em> al final de su lista de scripts, selecciona <em>CountWalls</em> y haz clic en <em>Run Script</em>. Lo que imprime aparece en la ventana Session Report de Archicad.',
    'The script uses <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>, Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers. The palette runs the script with uv, which installs Python and the package for you on the first run. The <a href="../tutorials/first-python-script/">first Python script tutorial</a> explains every line and what to do when it does not work.':
        'El script usa <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>, el cliente oficial de Python de Tapir: un método para cada comando de Tapir y oficial, parámetros comprobados antes de enviarlos y respuestas tipadas. La paleta ejecuta el script con uv, que instala Python y el paquete por ti en la primera ejecución. El <a href="../tutorials/first-python-script/">tutorial del primer script de Python</a> explica cada línea y qué hacer cuando no funciona.',
    '<strong>Without any package</strong>, for another language or to see what goes over the wire: Archicad answers JSON commands on <code>http://127.0.0.1:19723</code> while a project is open (with several Archicads open, the next ones use 19724, 19725 and so on). Tapir\'s commands are called through Archicad\'s <code>API.ExecuteAddOnCommand</code> command, in the <code>TapirCommand</code> namespace. Python\'s standard library is enough:':
        '<strong>Sin ningún paquete</strong>, para otro lenguaje o para ver lo que se envía: Archicad responde a comandos JSON en <code>http://127.0.0.1:19723</code> mientras hay un proyecto abierto (con varios Archicad abiertos, los siguientes usan 19724, 19725, etc.). Los comandos de Tapir se llaman mediante el comando <code>API.ExecuteAddOnCommand</code> de Archicad, en el espacio de nombres <code>TapirCommand</code>. Basta con la biblioteca estándar de Python:',
    'Graphisoft\'s <a href="https://pypi.org/project/archicad/"><code>archicad</code> package</a> sends the same commands and finds the port by itself, if you prefer it. Save your script in the <a href="#marketplace">custom-scripts folder</a> to run it from the Tapir palette.':
        'El <a href="https://pypi.org/project/archicad/">paquete <code>archicad</code></a> de Graphisoft envía los mismos comandos y encuentra el puerto solo, si lo prefieres. Guarda tu script en la <a href="#marketplace">carpeta custom-scripts</a> para ejecutarlo desde la paleta de Tapir.',
    '<a href="../archicad-addon/">All commands, with schemas and examples</a>':
        '<a href="../archicad-addon/">Todos los comandos, con esquemas y ejemplos</a>',

    // 6. Grasshopper
    'Use it from Grasshopper': 'Úsalo desde Grasshopper',
    'In Rhino, open the Package Manager (the <code>PackageManager</code> command, or <em>Tools &gt; Package Manager</em>), search for <span class="mono">tapir</span>, install it and restart Rhino. Its components are on the <em>Tapir</em> tab in Grasshopper and work with the Archicad that runs Tapir. Its tool components, one per Archicad tool from Walls and Slabs to Lines and Texts, read and change Archicad elements with the names you know from Archicad\'s settings dialogs.':
        'En Rhino, abre el Package Manager (el comando <code>PackageManager</code>, o <em>Tools &gt; Package Manager</em>), busca <span class="mono">tapir</span>, instálalo y reinicia Rhino. Sus componentes están en la pestaña <em>Tapir</em> de Grasshopper y trabajan con el Archicad en el que se ejecuta Tapir. Los componentes de herramienta, uno por herramienta de Archicad, de Walls y Slabs a Lines y Texts, leen y cambian elementos de Archicad con los nombres que conoces de los cuadros de diálogo de configuración de Archicad.',
    '<a href="../grasshopper/">The Grasshopper guide</a>': '<a href="../grasshopper/">La guía de Grasshopper</a>',

    // Next step
    'Next step': 'Siguiente paso',
    'Find a script': 'Encuentra un script',
    'Scripts shared by architects, checked and adapted for any office.':
        'Scripts compartidos por arquitectos, revisados y adaptados para cualquier estudio.',
    'Browse scripts': 'Ver los scripts',
    'The command reference': 'La referencia de comandos',
    'Every Tapir command with its parameters, its response and a Python example.':
        'Cada comando de Tapir con sus parámetros, su respuesta y un ejemplo en Python.',
    'Open the reference': 'Abrir la referencia',
    'Stuck?': '¿Atascado?',
    'Ask on Discord': 'Pregunta en Discord',
    'Architects, developers and the maintainers answer there. Or open an issue on GitHub.':
        'Allí responden arquitectos, desarrolladores y los mantenedores. O abre un issue en GitHub.',
    'Join Discord': 'Únete a Discord',

    // Drawn Archicad screens, the Script Manager and the folded setup text
    'Tapir adds a <em>Tapir</em> menu to Archicad, with the <em>Tapir Palette</em>: a small bar with a list of scripts and a button that runs the one you pick. The built-in scripts are there from the start. Try <em>ProjectHealthCheck.py</em>: it lists elements without an ID, zones with the same number, unclassified elements and more, and changes the model only when you ask it to create Issues.':
        'Tapir añade a Archicad un menú <em>Tapir</em>, con la <em>Tapir Palette</em>: una barra pequeña con una lista de scripts y un botón que ejecuta el que elijas. Los scripts integrados están ahí desde el principio. Prueba <em>ProjectHealthCheck.py</em>: lista los elementos sin ID, las zonas con el mismo número, los elementos sin clasificar y más, y solo cambia el modelo si le pides que cree Issues.',
    'What this step looks like in Archicad':
        'Cómo se ve este paso en Archicad',
    '<strong>Open the palette.</strong> In Archicad\'s menu bar, choose <em>Tapir &gt; Tapir Palette</em>.':
        '<strong>Abre la paleta.</strong> En la barra de menús de Archicad, elige <em>Tapir &gt; Tapir Palette</em>.',
    '<strong>Pick a script, run it.</strong> Choose <em>ProjectHealthCheck.py</em> in the palette\'s list, then click the triangle, <em>Run Script</em>.':
        '<strong>Elige un script y ejecútalo.</strong> Elige <em>ProjectHealthCheck.py</em> en la lista de la paleta y haz clic en el triángulo, <em>Run Script</em>.',
    '<strong>See what it found.</strong> The script opens its own window: press <em>Run checks</em>, then click a finding to see it highlighted in the model.':
        '<strong>Mira lo que ha encontrado.</strong> El script abre su propia ventana: pulsa <em>Run checks</em> y luego haz clic en un hallazgo para verlo resaltado en el modelo.',
    '<em>Tapir &gt; Manage Script Shortcuts...</em> puts up to six scripts in the Tapir menu, as <em>Run Script Shortcut 1</em> to <em>6</em>.':
        '<em>Tapir &gt; Manage Script Shortcuts...</em> pone hasta seis scripts en el menú Tapir, como <em>Run Script Shortcut 1</em> a <em>6</em>.',
    'The round button at the right end of the palette, <em>Record</em>, records the commands Archicad is sent while it is on, by your scripts, Grasshopper or an AI assistant. Press it again to stop: Tapir saves them as a Python script that sends the same commands again, listed in the palette under <em>Recordings</em>. Official Archicad commands are in it when Tapir\'s scripts or its Grasshopper plugin sent them.':
        'El botón redondo del extremo derecho de la paleta, <em>Record</em>, graba los comandos que recibe Archicad mientras está activo: de sus scripts, de Grasshopper o de un asistente de IA. Púlselo de nuevo para detenerlo: Tapir los guarda como un script de Python que vuelve a enviar los mismos comandos, listado en la paleta bajo <em>Recordings</em>. Los comandos oficiales de Archicad están en él cuando los enviaron los scripts de Tapir o su plugin de Grasshopper.',
    'Show the text to paste':
        'Mostrar el texto que hay que pegar',
    'The <a href="../scripts/">Scripts</a> page collects scripts shared by the community, each one reviewed before it is listed. Install them from Archicad: choose <em>Tapir &gt; Script Manager...</em>, open the <em>Get scripts</em> tab, pick a script and click <em>Install</em>. It then appears in the palette\'s list, under <em>Marketplace</em>.':
        'La página <a href="../scripts/">Scripts</a> reúne scripts compartidos por la comunidad, cada uno revisado antes de publicarse. Instálalos desde Archicad: elige <em>Tapir &gt; Script Manager...</em>, abre la pestaña <em>Get scripts</em>, elige un script y haz clic en <em>Install</em>. Después aparece en la lista de la paleta, bajo <em>Marketplace</em>.',
    'Your Tapir has no <em>Script Manager...</em> yet? It came with Tapir 2.0.1: choose <em>Check for Updates...</em> in the <em>Tapir</em> menu.':
        '¿Tu Tapir aún no tiene <em>Script Manager...</em>? Llegó con Tapir 2.0.1: elige <em>Check for Updates...</em> en el menú <em>Tapir</em>.',
    '<strong>Install it.</strong> In <em>Tapir &gt; Script Manager...</em>, the <em>Get scripts</em> tab lists the scripts of the Scripts page. Pick one and click <em>Install</em>.':
        '<strong>Instálalo.</strong> En <em>Tapir &gt; Script Manager...</em>, la pestaña <em>Get scripts</em> lista los scripts de la página Scripts. Elige uno y haz clic en <em>Install</em>.',
    '<strong>Run it from the palette.</strong> The script is in the palette\'s list, under <em>Marketplace</em>.':
        '<strong>Ejecútalo desde la paleta.</strong> El script está en la lista de la paleta, bajo <em>Marketplace</em>.',
    'A script from somewhere else, or a folder of your own':
        'Un script de otro sitio o una carpeta propia',
    'A script you downloaded or wrote yourself: put it in the <code>Documents/Tapir/custom-scripts</code> folder in your user folder (<em>Add scripts... &gt; Open my scripts folder</em> in the Script Manager opens it), then choose <em>Reload scripts...</em> at the bottom of the palette\'s list.':
        'Un script que has descargado o escrito tú: ponlo en la carpeta <code>Documents/Tapir/custom-scripts</code> de tu carpeta de usuario (<em>Add scripts... &gt; Open my scripts folder</em> en el Script Manager la abre) y elige <em>Reload scripts...</em> al final de la lista de la paleta.',
    'A folder elsewhere, such as one your office shares: tell Tapir about it in its configuration file, <code>Documents/Tapir/config.json</code> in your user folder (Tapir writes it the first time it runs). Add the folder to its <code>localFolders</code> list, keeping the rest of the file as it is:':
        'Una carpeta en otro sitio, como una que comparte tu estudio: indícasela a Tapir en su archivo de configuración, <code>Documents/Tapir/config.json</code> en tu carpeta de usuario (Tapir lo escribe la primera vez que se ejecuta). Añade la carpeta a su lista <code>localFolders</code>, dejando el resto del archivo como está:',

    // The drawn installer and its install modes
    '<strong>Open the installer.</strong> It lists every Archicad on the computer and what Tapir each has. Leave <em>Install for me</em> chosen, tick the Archicad versions you want and click <em>Install</em>.':
        '<strong>Abre el instalador.</strong> Lista cada Archicad del ordenador y qué Tapir tiene cada uno. Deja elegido <em>Install for me</em>, marca las versiones de Archicad que quieras y haz clic en <em>Install</em>.',
    '<strong>Windows:</strong> <em>Install for me</em> needs no administrator rights. <em>Install for all users of this computer</em> puts the add-on into the Archicad folder under Program Files, which asks for them.':
        '<strong>Windows:</strong> <em>Install for me</em> no necesita derechos de administrador. <em>Install for all users of this computer</em> pone el add-on en la carpeta de Archicad en Program Files, y por eso los pide.',
    'What the installer looks like': 'Cómo se ve el instalador',
    // What to do with each code box
    'Save as CountWalls.py in Documents/Tapir/custom-scripts': 'Guardar como CountWalls.py en Documents/Tapir/custom-scripts',
    'Paste into claude_desktop_config.json': 'Pegar en claude_desktop_config.json',
    'Add to Documents/Tapir/config.json': 'Añadir a Documents/Tapir/config.json',
    'Save as version.py and run it with Python': 'Guardar como version.py y ejecutarlo con Python'
});
