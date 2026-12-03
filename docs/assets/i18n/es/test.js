/* Español: the Help test page (test/index.html). See ../README.md.
   Command names, file names, code, button and menu names of the runner window, and texts the runner or Windows shows stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Help test Tapir in your own Archicad | Tapir': 'Ayude a probar Tapir en su propio Archicad | Tapir',
    'Set up the Tapir test runner on Windows: it tries new Tapir features and fixes in your own Archicad while it is closed, puts your Tapir back and posts the result on GitHub.':
        'Configure el test runner de Tapir en Windows: prueba las nuevas funciones y correcciones de Tapir en su propio Archicad mientras está cerrado, vuelve a poner su Tapir y publica el resultado en GitHub.',
    '<a href="../">Tapir</a> / <a href="../community/">Community</a> / Help test':
        '<a href="../">Tapir</a> / <a href="../community/">Comunidad</a> / Ayudar a probar',
    'Help test <em>Tapir.</em>': 'Ayude a probar <em>Tapir.</em>',
    'The Tapir test runner tries new features and fixes in your own Archicad, by itself, and tells the developers whether they work. You don\'t need to know programming, and setting it up takes about 15 minutes, once.':
        'El test runner de Tapir prueba por sí solo las nuevas funciones y correcciones en su propio Archicad, y dice a los desarrolladores si funcionan. No necesita saber programar, y configurarlo lleva unos 15 minutos, una sola vez.',

    // What it does
    'What it does on your <em>computer.</em>': 'Qué hace en su <em>ordenador.</em>',
    'It only works while Archicad is closed, and it never opens your own projects.':
        'Solo trabaja mientras Archicad está cerrado, y nunca abre sus propios proyectos.',
    '<b>Closed</b><strong>Only while Archicad is closed</strong><span>It never touches an Archicad you have open, so it never gets in the way of your work.</span>':
        '<b>Cerrado</b><strong>Solo con Archicad cerrado</strong><span>Nunca toca un Archicad que tenga abierto, así que nunca estorba su trabajo.</span>',
    '<b>Empty</b><strong>A new, empty project</strong><span>It starts Archicad with an untitled project, tries the new Tapir version for a minute or two and closes Archicad again.</span>':
        '<b>Vacío</b><strong>Un proyecto nuevo y vacío</strong><span>Inicia Archicad con un proyecto sin título, prueba la nueva versión de Tapir durante uno o dos minutos y vuelve a cerrar Archicad.</span>',
    '<b>Restored</b><strong>Your Tapir put back</strong><span>Afterwards your own Tapir is back exactly as it was. Nothing in your Archicad installation changes.</span>':
        '<b>Restaurado</b><strong>Su Tapir, de vuelta</strong><span>Después, su propio Tapir vuelve a estar exactamente como estaba. Nada cambia en su instalación de Archicad.</span>',
    '<b>Public</b><strong>Results on GitHub</strong><span>It posts each result, pass or fail, on GitHub under your name, so the developers see it.</span>':
        '<b>Público</b><strong>Resultados en GitHub</strong><span>Publica cada resultado, con éxito o con fallos, en GitHub con su nombre, para que los desarrolladores lo vean.</span>',

    // What you need
    'What you need': 'Qué necesita',
    'Windows 10 or 11.': 'Windows 10 u 11.',
    'Archicad 26 or newer, any versions you have installed.':
        'Archicad 26 o posterior, todas las versiones que tenga instaladas.',
    'A free <a href="https://github.com/signup">GitHub account</a>.':
        'Una <a href="https://github.com/signup">cuenta de GitHub</a> gratuita.',
    'Python, a free program the runner is written in. Step 1 installs it.':
        'Python, un programa gratuito con el que está escrito el runner. El paso 1 lo instala.',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Good to know</strong> The runner installs Tapir versions that are still being tested, built from public pull requests. If you can, use it under a Windows user of its own, not the one your live projects are open under.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> Conviene saberlo</strong> El runner instala versiones de Tapir que aún se están probando, compiladas a partir de pull requests públicas. Si puede, úselo con un usuario de Windows propio, no con el que tiene abiertos sus proyectos reales.',

    // Set it up
    'Set it up': 'Puesta en marcha',
    'Set it <em>up.</em>': 'Póngalo en <em>marcha.</em>',
    'Three steps, once. After that, one double-click opens the runner.':
        'Tres pasos, una sola vez. Después, un doble clic abre el runner.',
    'Install Python': 'Instalar Python',
    'Go to <a href="https://www.python.org/downloads/windows/">python.org</a>, click the top <em>Download Python 3.x</em> button and open the downloaded file. On its first screen, tick <em>Add python.exe to PATH</em> at the bottom: this matters. Click <em>Install Now</em>, and close it when it says <em>Setup was successful</em>.':
        'Vaya a <a href="https://www.python.org/downloads/windows/">python.org</a>, haga clic en el botón superior <em>Download Python 3.x</em> y abra el archivo descargado. En su primera pantalla, marque abajo <em>Add python.exe to PATH</em>: es importante. Haga clic en <em>Install Now</em> y ciérrelo cuando diga <em>Setup was successful</em>.',
    'Already have Python 3.10 or newer? Skip this step.': '¿Ya tiene Python 3.10 o posterior? Sáltese este paso.',
    'Download the test runner': 'Descargar el test runner',
    'Download the runner, right-click the ZIP and choose <em>Extract All…</em>, and pick a place you will find again, for example your <em>Documents</em> folder.':
        'Descargue el runner, haga clic con el botón derecho en el ZIP, elija <em>Extract All…</em> (Extraer todo) y escoja un lugar donde vuelva a encontrarlo, por ejemplo su carpeta <em>Documentos</em>.',
    'The runner is also in Tapir\'s <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/archive/refs/heads/main.zip">source code</a>, as the folder <code>tools/community-test-runner</code>.':
        'El runner también está en el <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/archive/refs/heads/main.zip">código fuente</a> de Tapir, como la carpeta <code>tools/community-test-runner</code>.',
    'Start it': 'Iniciarlo',
    'Double-click <code>Start Tapir Test Runner.bat</code> in that folder. If Windows shows <em>Windows protected your PC</em>, click <em>More info</em>, then <em>Run anyway</em>: Windows shows this for any file downloaded from the internet that is not from the Store.':
        'Haga doble clic en <code>Start Tapir Test Runner.bat</code> en esa carpeta. Si Windows muestra <em>Windows protected your PC</em> (Windows protegió su PC), haga clic en <em>More info</em> (Más información) y luego en <em>Run anyway</em> (Ejecutar de todas formas): Windows lo muestra con cualquier archivo descargado de internet que no venga de la Store.',
    'A black window asks a few questions. Press Enter to accept the suggestion shown in square brackets:':
        'Una ventana negra hace unas cuantas preguntas. Pulse Intro para aceptar la sugerencia que aparece entre corchetes:',
    '<strong>Archicad versions:</strong> press Enter to test every Archicad it found, or type the ones you want, for example <code>29,30</code>.':
        '<strong>Versiones de Archicad:</strong> pulse Intro para probar todos los Archicad que encontró, o escriba los que quiera, por ejemplo <code>29,30</code>.',
    '<strong>GitHub token:</strong> press Enter to open the GitHub page and sign in. Type <code>Tapir test runner</code> as the note, choose an expiration (90 days is fine), leave only <em>public_repo</em> ticked and click <em>Generate token</em>. Copy the code that starts with <code>ghp_</code>, right-click in the black window to paste it and press Enter. Nothing appears while you paste; that is normal.':
        '<strong>Token de GitHub:</strong> pulse Intro para abrir la página de GitHub e inicie sesión. Escriba <code>Tapir test runner</code> como nota, elija una caducidad (90 días está bien), deje marcado solo <em>public_repo</em> y haga clic en <em>Generate token</em>. Copie el código que empieza por <code>ghp_</code>, haga clic con el botón derecho en la ventana negra para pegarlo y pulse Intro. Al pegarlo no aparece nada; es normal.',
    '<strong>Forks:</strong> press Enter.': '<strong>Forks:</strong> pulse Intro.',
    '<strong>Start with Windows:</strong> type <code>y</code> if the runner should open by itself when you log on, so it tests whenever your computer is on and Archicad is closed.':
        '<strong>Iniciar con Windows:</strong> escriba <code>y</code> si el runner debe abrirse solo al iniciar sesión, para que pruebe siempre que el ordenador esté encendido y Archicad cerrado.',
    '<strong>Claude Code skill:</strong> press Enter. That one is for developers.':
        '<strong>Skill de Claude Code:</strong> pulse Intro. Esa es para desarrolladores.',
    'Then the runner\'s window opens. From now on, double-clicking <code>Start Tapir Test Runner.bat</code> opens it directly.':
        'Después se abre la ventana del runner. A partir de ahora, un doble clic en <code>Start Tapir Test Runner.bat</code> la abre directamente.',

    // Use it
    'Use it': 'Usarlo',
    'Using the <em>window.</em>': 'Cómo usar la <em>ventana.</em>',
    'A list of the changes waiting on GitHub at the top, a row of buttons, and a log at the bottom that says what is happening.':
        'Arriba, una lista de los cambios que esperan en GitHub; en medio, una fila de botones; y abajo, un registro que dice lo que está pasando.',
    'The list and the buttons': 'La lista y los botones',
    '<strong>The list</strong> shows the changes (<em>pull requests</em>) waiting for a test, which Archicad versions are ready and the last results. Gray rows are ones you can\'t test; that\'s fine.':
        '<strong>La lista</strong> muestra los cambios (<em>pull requests</em>) que esperan una prueba, qué versiones de Archicad están listas y los últimos resultados. Las filas grises son las que no puede probar; no pasa nada.',
    '<strong>Automatic testing:</strong> every 15 minutes it tests what the developers marked for testing. Tick <em>Pause automatic testing</em> to stop that.':
        '<strong>Prueba automática:</strong> cada 15 minutos prueba lo que los desarrolladores han marcado para probar. Marque <em>Pause automatic testing</em> para detenerla.',
    '<strong>Test selected</strong> tests the rows you clicked (hold Ctrl for several); <strong>Test everything due</strong> tests what is marked, now.':
        '<strong>Test selected</strong> prueba las filas en las que hizo clic (mantenga pulsado Ctrl para elegir varias); <strong>Test everything due</strong> prueba ahora lo que está marcado.',
    '<strong>Stop now</strong> ends the running test at once: the Archicad the runner started is closed, your own Tapir is put back and nothing is posted. The line next to it shows what the test is doing and how far it is.':
        '<strong>Stop now</strong> detiene al instante la prueba en curso: se cierra el Archicad que inició el runner, se vuelve a poner su propio Tapir y no se publica nada. La línea de al lado muestra qué está haciendo la prueba y cuánto le falta.',
    '<strong>Put my add-on back</strong> restores your own Tapir after a test that was interrupted.':
        '<strong>Put my add-on back</strong> vuelve a poner su propio Tapir tras una prueba que se interrumpió.',
    '<strong>Post results on GitHub:</strong> untick it to try the runner without posting anything.':
        '<strong>Post results on GitHub:</strong> desmárquelo para probar el runner sin publicar nada.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Close Archicad</strong> Tests only run while Archicad is closed. While it is open, the log says <em>AC30 is open - skipped</em>, on purpose.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Cierre Archicad</strong> Las pruebas solo se ejecutan con Archicad cerrado. Mientras está abierto, el registro dice <em>AC30 is open - skipped</em> (está abierto, se omite), a propósito.',
    'Reading the results': 'Leer los resultados',
    '<code>#1088 AC30 PASS 12/12</code>: every check passed in Archicad 30.':
        '<code>#1088 AC30 PASS 12/12</code>: todas las comprobaciones pasaron en Archicad 30.',
    '<code>#1088 AC30 FAIL 10/12</code>: two checks failed, listed below it. That is useful for the developers, not a problem on your side.':
        '<code>#1088 AC30 FAIL 10/12</code>: dos comprobaciones fallaron, y aparecen debajo. Eso es útil para los desarrolladores, no un problema por su parte.',
    '<code>skipped: no finished AC30 build</code>: GitHub has not finished building the change for every Archicad version yet. It is tested in a later round.':
        '<code>skipped: no finished AC30 build</code>: GitHub aún no ha terminado de compilar el cambio para todas las versiones de Archicad. Se prueba en una ronda posterior.',
    '<code>skipped: no check files</code>: the change has no checks yet.':
        '<code>skipped: no check files</code>: el cambio aún no tiene comprobaciones.',
    '<code>skipped: already reported</code>: you already tested this exact version.':
        '<code>skipped: already reported</code>: ya probó exactamente esta versión.',

    // If something goes wrong
    'If something goes wrong': 'Si algo sale mal',
    'If something goes <em>wrong.</em>': 'Si algo sale <em>mal.</em>',
    'Most problems are a question Archicad asks, which the runner can\'t answer for you.':
        'La mayoría de los problemas son una pregunta de Archicad que el runner no puede responder por usted.',
    '<strong>Nothing seems to happen.</strong> Read the last line of the log. <em>0 marked \'needs-test\'</em> means there is nothing to test yet; you can still select a row and click <em>Test selected</em>. <em>Archicad 30 is open</em> means the tests wait until you close it.':
        '<strong>Parece que no pasa nada.</strong> Lea la última línea del registro. <em>0 marked \'needs-test\'</em> significa que aún no hay nada que probar; aun así puede seleccionar una fila y hacer clic en <em>Test selected</em>. <em>Archicad 30 is open</em> significa que las pruebas esperan hasta que lo cierre.',
    "<strong>You can't see Archicad, but Task Manager shows it running.</strong> The runner starts Archicad on a desktop of its own, so it never covers your work. When Archicad stops there at a question, the runner asks whether to show it; you can also click <em>Show Archicad</em>. Answer or close it there, click <em>Back to my desktop</em>, then <em>Put my add-on back</em>. If you'd rather see Archicad all the time, click <em>Settings</em> and answer <code>n</code> to <em>Start Archicad on a desktop of its own</em>.":
        "<strong>No ve Archicad, pero el Administrador de tareas lo muestra en ejecución.</strong> El runner inicia Archicad en un escritorio propio para que nunca tape su trabajo. Cuando Archicad se detiene allí en una pregunta, el runner le pregunta si quiere mostrarlo; también puede hacer clic en <em>Show Archicad</em>. Respóndala o ciérrelo allí, haga clic en <em>Back to my desktop</em> y luego en <em>Put my add-on back</em>. Si prefiere ver Archicad siempre, haga clic en <em>Settings</em> y responda <code>n</code> a <em>Start Archicad on a desktop of its own</em>.",
    "<strong>You closed Archicad in Task Manager.</strong> That's fine: click <em>Put my add-on back</em> afterwards, so your own Tapir loads next time.":
        "<strong>Cerró Archicad en el Administrador de tareas.</strong> No pasa nada: después haga clic en <em>Put my add-on back</em> para que la próxima vez se cargue su propio Tapir.",
    "<strong>The benchmark says the project is not untitled.</strong> It only runs in a new, empty project: open Archicad, choose <em>File &gt; New</em>, and don't save it. The project's name in your language (<em>Untitled</em>, <em>Ohne Titel</em>, …) doesn't matter.":
        "<strong>El benchmark dice que el proyecto no está sin título.</strong> Solo se ejecuta en un proyecto nuevo y vacío: abra Archicad, elija <em>File &gt; New</em> y no lo guarde. El nombre del proyecto en su idioma (<em>Untitled</em>, <em>Ohne Titel</em>, …) no importa.",
    '<strong>Archicad asks a question when the runner starts it</strong>, for example <em>Project Recovery</em> after a crash, or a licence message. Answer it yourself, close Archicad, then click <em>Put my add-on back</em>.':
        '<strong>Archicad hace una pregunta cuando el runner lo inicia</strong>, por ejemplo <em>Project Recovery</em> tras un bloqueo, o un mensaje de licencia. Respóndala usted mismo, cierre Archicad y luego haga clic en <em>Put my add-on back</em>.',
    '<strong>The log says "did not quit" or "stopped".</strong> Close Archicad yourself without saving the untitled project, then click <em>Put my add-on back</em>.':
        '<strong>El registro dice "did not quit" o "stopped".</strong> Cierre Archicad usted mismo sin guardar el proyecto sin título y luego haga clic en <em>Put my add-on back</em>.',
    '<strong>Archicad crashed.</strong> Send the crash report if you like, then click <em>Put my add-on back</em>. The result on GitHub notes the crash.':
        '<strong>Archicad se ha bloqueado.</strong> Envíe el informe del bloqueo si quiere y luego haga clic en <em>Put my add-on back</em>. El resultado en GitHub menciona el bloqueo.',
    '<strong>Your own Tapir is missing in Archicad.</strong> Close Archicad and click <em>Put my add-on back</em>. This always works, even after a power cut.':
        '<strong>Su propio Tapir no aparece en Archicad.</strong> Cierre Archicad y haga clic en <em>Put my add-on back</em>. Siempre funciona, incluso después de un corte de luz.',
    '<strong>"GitHub\'s request limit is used up" or "no GitHub token".</strong> Click <em>Settings</em> and paste a new token: tokens expire after the time you chose.':
        '<strong>"GitHub\'s request limit is used up" o "no GitHub token".</strong> Haga clic en <em>Settings</em> y pegue un token nuevo: los tokens caducan al terminar el plazo que eligió.',
    '<strong>The black window closes at once or says Python was not found.</strong> Do step 1 again with <em>Add python.exe to PATH</em> ticked.':
        '<strong>La ventana negra se cierra enseguida o dice que no se encontró Python.</strong> Repita el paso 1 con <em>Add python.exe to PATH</em> marcado.',

    // Update or remove it
    'Update or remove it': 'Actualizar o desinstalar',
    'Updating': 'Actualizar',
    'When the runner on GitHub is newer than yours, the runner says so in its log when it starts. Download it again (step 2) and extract it over the old folder. Your answers and your token are kept.':
        'Cuando el runner de GitHub es más reciente que el suyo, el runner lo indica en su registro al iniciarse. Descárguelo de nuevo (paso 2) y extráigalo sobre la carpeta antigua. Sus respuestas y su token se conservan.',
    'Removing it': 'Desinstalar',
    'Close Archicad and the runner\'s window.': 'Cierre Archicad y la ventana del runner.',
    'Open the runner\'s folder, click the address bar, type <code>cmd</code> and press Enter.':
        'Abra la carpeta del runner, haga clic en la barra de direcciones, escriba <code>cmd</code> y pulse Intro.',
    'Type <code>python tapir_test_runner.py uninstall</code> and press Enter. It puts your Tapir back and removes the token, the logon task and the runner\'s files.':
        'Escriba <code>python tapir_test_runner.py uninstall</code> y pulse Intro. Vuelve a poner su Tapir y elimina el token, la tarea de inicio de sesión y los archivos del runner.',
    'Delete the folder, and delete the token on <a href="https://github.com/settings/tokens">GitHub</a>.':
        'Borre la carpeta, y borre el token en <a href="https://github.com/settings/tokens">GitHub</a>.',


    // On a Mac
    'Windows 10 or 11, or a Mac (see <a href="#mac">On a Mac</a>).':
        'Windows 10 u 11, o un Mac (ver <a href="#mac">En un Mac</a>).',
    'On a Mac':
        'En un Mac',
    'Set it up on a <em>Mac.</em>':
        'Instalarlo en un <em>Mac.</em>',
    'The same three steps, with a Mac\'s own clicks. The Mac runner is newer than the Windows one, so tell us on Discord when something doesn\'t work.':
        'Los mismos tres pasos, con los clics de un Mac. El runner para Mac es más nuevo que el de Windows: díganos en Discord si algo no funciona.',
    'Go to <a href="https://www.python.org/downloads/macos/">python.org</a>, click the top <em>Download Python 3.x</em> button, open the downloaded file and click through the installer.':
        'Vaya a <a href="https://www.python.org/downloads/macos/">python.org</a>, haga clic en el botón <em>Download Python 3.x</em> de arriba, abra el archivo descargado y siga el instalador.',
    'Then open the <em>Python 3.x</em> folder in <em>Applications</em> and double-click <code>Install Certificates.command</code>. Without it, the runner can\'t reach GitHub.':
        'Después abra la carpeta <em>Python 3.x</em> en <em>Applications</em> (<em>Aplicaciones</em>) y haga doble clic en <code>Install Certificates.command</code>. Sin esto, el runner no puede llegar a GitHub.',
    'Already have Python 3.10 or newer from python.org? Skip this step. Homebrew\'s Python works too, after <code>brew install python-tk</code>.':
        '¿Ya tiene Python 3.10 o posterior de python.org? Sáltese este paso. El Python de Homebrew también sirve, tras <code>brew install python-tk</code>.',
    'Download the runner. Safari unpacks it in your <em>Downloads</em> folder; with another browser, double-click the ZIP. Move the folder to a place you will find again, for example <em>Documents</em>.':
        'Descargue el runner. Safari lo descomprime en su carpeta <em>Downloads</em> (<em>Descargas</em>); con otro navegador, haga doble clic en el ZIP. Mueva la carpeta a un lugar donde la vuelva a encontrar, por ejemplo <em>Documents</em> (<em>Documentos</em>).',
    'Right-click <code>Start Tapir Test Runner.command</code> in that folder, choose <em>Open</em>, then <em>Open</em> again. macOS asks this once for a file downloaded from the internet.':
        'Haga clic derecho en <code>Start Tapir Test Runner.command</code> en esa carpeta, elija <em>Open</em> (<em>Abrir</em>) y luego <em>Open</em> otra vez. macOS lo pregunta una vez para un archivo descargado de internet.',
    'If macOS only offers <em>Done</em> or <em>Move to Trash</em>, open <em>System Settings &gt; Privacy &amp; Security</em>, scroll down and click <em>Open Anyway</em>.':
        'Si macOS solo ofrece <em>Done</em> o <em>Move to Trash</em>, abra <em>System Settings &gt; Privacy &amp; Security</em> (<em>Ajustes del Sistema &gt; Privacidad y seguridad</em>), desplácese hacia abajo y haga clic en <em>Open Anyway</em> (<em>Abrir igualmente</em>).',
    'A Terminal window asks the same questions as on Windows. Paste the token with Command-V, and the question about starting with Windows asks about logging in to your Mac instead.':
        'Una ventana de Terminal hace las mismas preguntas que en Windows. Pegue el token con Comando-V; la pregunta sobre iniciar con Windows pregunta aquí por iniciar sesión en su Mac.',
    'Then the runner\'s window opens. From now on, double-clicking <code>Start Tapir Test Runner.command</code> opens it directly.':
        'Entonces se abre la ventana del runner. A partir de ahora, un doble clic en <code>Start Tapir Test Runner.command</code> la abre directamente.',
    'What is different on a Mac':
        'Qué cambia en un Mac',
    '<strong>Archicad opens in front of your work</strong> while it tests. A Mac has no separate desktop for it, so there is no <em>Show Archicad</em> button.':
        '<strong>Archicad se abre delante de su trabajo</strong> mientras prueba. Un Mac no tiene un escritorio aparte para él, así que no hay botón <em>Show Archicad</em>.',
    '<strong>The first time, macOS asks whether Terminal may control System Events.</strong> Click <em>OK</em>: the runner needs it to bring Archicad to the front. If you clicked <em>Don\'t Allow</em>, turn it on in <em>System Settings &gt; Privacy &amp; Security &gt; Automation</em>.':
        '<strong>La primera vez, macOS pregunta si Terminal puede controlar System Events.</strong> Haga clic en <em>OK</em>: el runner lo necesita para traer Archicad al frente. Si hizo clic en <em>Don\'t Allow</em>, actívelo en <em>System Settings &gt; Privacy &amp; Security &gt; Automation</em>.',
    '<strong>The runner can\'t see Archicad\'s questions on a Mac yet.</strong> If Archicad stops at one while it starts, answer it yourself; otherwise the runner gives up after 5 minutes.':
        '<strong>En un Mac, el runner aún no ve las preguntas de Archicad.</strong> Si Archicad se detiene en una al arrancar, respóndala usted; si no, el runner se rinde a los 5 minutos.',
    'Removing it from a Mac':
        'Quitarlo de un Mac',
    'Open Terminal, type <code>cd</code> and a space, drag the runner\'s folder into the window and press Return.':
        'Abra Terminal, escriba <code>cd</code> y un espacio, arrastre la carpeta del runner a la ventana y pulse Retorno.',
    'Type <code>python3 tapir_test_runner.py uninstall</code> and press Return. It puts your Tapir back and removes the token from your keychain, the login item and the runner\'s files.':
        'Escriba <code>python3 tapir_test_runner.py uninstall</code> y pulse Retorno. Vuelve a poner su Tapir y elimina el token de su llavero, el ítem de inicio de sesión y los archivos del runner.',

    // Next step
    'Next step': 'Siguiente paso',
    'Questions?': '¿Preguntas?',
    'Ask on Discord': 'Preguntar en Discord',
    'Testers, developers and the maintainers answer there. Or open an issue on GitHub.':
        'Allí responden quienes prueban, los desarrolladores y los mantenedores. O abra un issue en GitHub.',
    'Join Discord': 'Unirse a Discord',
    'See what needs testing': 'Ver qué hay que probar'
});
