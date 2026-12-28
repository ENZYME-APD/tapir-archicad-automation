/* Español: the Help test page (test/index.html). See ../README.md.
   Command names, file names, code, button and menu names of the runner window, and texts the runner or Windows shows stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'A change that passes goes out in the next Monday\'s release. The <a href="../roadmap/">Roadmap</a> shows what is coming, and <a href="../community/#bots">How fixes happen</a> follows a change from a report to a release.':
        'Un cambio que pasa sale en la versión del lunes siguiente. La <a href="../roadmap/">Hoja de ruta</a> muestra lo que viene, y <a href="../community/#bots">Cómo se corrigen los errores</a> sigue un cambio desde el aviso hasta la versión.',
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
    '<strong>Find, Label and State</strong> above the list shorten it to what you are looking for, for example what is <em>Ready to test</em>. They only change what you see: automatic testing tests the rest too. <em>Reset filters</em> shows everything again.':
        '<strong>Find, Label y State</strong>, encima de la lista, la reducen a lo que busca, por ejemplo lo que está listo para probar (<em>Ready to test</em>). Solo cambian lo que ve: la prueba automática prueba también el resto. <em>Reset filters</em> vuelve a mostrarlo todo.',
    '<strong>Automatic testing:</strong> every 15 minutes it tests what the developers marked for testing. Tick <em>Pause automatic testing</em> to stop that. Twice a day everything marked for testing is merged into one <em>Combined test build</em>, which it tests in one go: each change gets its own result from it. Once a day it also tests the current Tapir itself with every check, so a failure that was already there is not blamed on a change.':
        '<strong>Prueba automática:</strong> cada 15 minutos prueba lo que los desarrolladores han marcado para probar. Marque <em>Pause automatic testing</em> para detenerla. Dos veces al día todo lo marcado para probar se combina en una <em>Combined test build</em>, que prueba de una vez: cada cambio recibe de ella su propio resultado. Una vez al día también prueba el Tapir actual con todas las comprobaciones, para que un fallo que ya existía no se atribuya a un cambio.',
    '<strong>Test selected</strong> tests the rows you clicked (hold Ctrl for several); <strong>Test everything due</strong> tests what is marked, now.':
        '<strong>Test selected</strong> prueba las filas en las que hizo clic (mantenga pulsado Ctrl para elegir varias); <strong>Test everything due</strong> prueba ahora lo que está marcado.',
    '<strong>Stop now</strong> ends the running test at once: the Archicad the runner started is closed, your own Tapir is put back and nothing is posted. The line next to it shows what the test is doing and how far it is.':
        '<strong>Stop now</strong> detiene al instante la prueba en curso: se cierra el Archicad que inició el runner, se vuelve a poner su propio Tapir y no se publica nada. La línea de al lado muestra qué está haciendo la prueba y cuánto le falta.',
    '<strong>Put my add-on back</strong> restores your own Tapir after a test that was interrupted.':
        '<strong>Put my add-on back</strong> vuelve a poner su propio Tapir tras una prueba que se interrumpió.',
    '<strong>Try selected by hand</strong> is for changes an automatic test can\'t check, such as a new dialog or menu: their Checks column says <em>try</em>. Archicad starts where you can see it, with the change loaded, and the runner shows what to try. Try it, quit Archicad (your own Tapir is back at once), then click <em>It works</em> or <em>Something is wrong</em> and say what you saw.':
        '<strong>Try selected by hand</strong> es para cambios que una prueba automática no puede comprobar, como un nuevo cuadro de diálogo o menú: su columna Checks dice <em>try</em>. Archicad se abre donde usted lo ve, con el cambio cargado, y el runner muestra qué probar. Pruébelo, cierre Archicad (su propio Tapir vuelve al instante) y haga clic en <em>It works</em> o <em>Something is wrong</em> y cuente lo que vio.',
    '<strong>Try it again</strong> when a row\'s Last column starts with <em>try again</em>: the change was updated after you tried it, and a try counts only for what you tried. GitHub also mentions you on the pull request.':
        '<strong>Pruébelo de nuevo</strong> cuando la columna Last de una fila empiece por <em>try again</em>: el cambio se actualizó después de que usted lo probara, y una prueba solo cuenta para lo que usted probó. GitHub también le menciona en la pull request.',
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
    '<code>tried AC30 WORKS</code> or <code>tried AC30 PROBLEM</code>: what someone found when they tried the change by hand.':
        '<code>tried AC30 WORKS</code> o <code>tried AC30 PROBLEM</code>: lo que alguien encontró al probar el cambio a mano.',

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
    '<strong>Archicad asks a question when the runner starts it</strong>, for example a licence message, or that it can\'t read the template. The runner closes that Archicad, puts your own Tapir back and writes the question and the template\'s file into the log. To answer it, double-click that template file, answer, and quit Archicad. <strong>After a crash</strong> Archicad keeps your unsaved work and offers to open it at its next start; declining deletes it for good. So the runner does not start an Archicad with such work waiting, and says so in a warning: start that Archicad yourself, open the recovered project and save it.':
        '<strong>Archicad hace una pregunta cuando el runner lo inicia</strong>, por ejemplo un mensaje de licencia o que no puede leer la plantilla. El runner cierra ese Archicad, vuelve a poner su propio Tapir y escribe la pregunta y el archivo de la plantilla en el registro. Para responderla, haga doble clic en ese archivo de plantilla, responda y cierre Archicad. <strong>Tras un fallo</strong> Archicad conserva el trabajo que no había guardado y ofrece abrirlo en el siguiente inicio; si lo rechaza, se borra para siempre. Por eso el runner no inicia un Archicad con ese trabajo pendiente y lo avisa: inicie usted ese Archicad, abra el proyecto recuperado y guárdelo.',
    '<strong>The log says "did not quit" or "stopped".</strong> Close Archicad yourself without saving the untitled project, then click <em>Put my add-on back</em>.':
        '<strong>El registro dice "did not quit" o "stopped".</strong> Cierre Archicad usted mismo sin guardar el proyecto sin título y luego haga clic en <em>Put my add-on back</em>.',
    '<strong>The log says "has no Add-On Manager settings yet".</strong> Open that Archicad, choose <em>Options &gt; Add-On Manager</em>, close it and quit Archicad. The next test finds its add-on list.':
        '<strong>El registro dice "has no Add-On Manager settings yet".</strong> Abra ese Archicad, elija <em>Options &gt; Add-On Manager</em>, cierre el cuadro de diálogo y salga de Archicad. La siguiente prueba encontrará su lista de add-ons.',
    '<strong>The runner seems stuck</strong>, for example on <em>Testing ...</em> while the time next to the progress bar stands still. Close the runner, start it again and click <em>Put my add-on back</em> if you can. Then attach <code>runner-log.txt</code> and any <code>hang-….txt</code> from <code>%LOCALAPPDATA%\\TapirRunner</code> (on a Mac <code>~/.local/share/TapirRunner</code>) to your report: they say what the runner was doing.':
        '<strong>El runner parece atascado</strong>, por ejemplo en <em>Testing ...</em> mientras el tiempo junto a la barra de progreso no avanza. Cierre el runner, ábralo de nuevo y haga clic en <em>Put my add-on back</em> si puede. Luego adjunte <code>runner-log.txt</code> y cada <code>hang-….txt</code> de <code>%LOCALAPPDATA%\\TapirRunner</code> (en un Mac <code>~/.local/share/TapirRunner</code>) a su informe: dicen qué estaba haciendo el runner.',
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
    'The runner keeps itself up to date: when the runner on GitHub is newer than yours, it updates itself between two tests and starts again. Your answers and your token are kept. An older runner cannot do this yet: download it again once (step 2) and extract it over the old folder.':
        'El runner se mantiene actualizado solo: cuando el runner de GitHub es más reciente que el suyo, se actualiza entre dos pruebas y se vuelve a iniciar. Sus respuestas y su token se conservan. Un runner más antiguo aún no puede hacerlo: descárguelo de nuevo una vez (paso 2) y extráigalo sobre la carpeta antigua.',
    'Removing it': 'Desinstalar',
    'Close Archicad and the runner\'s window.': 'Cierre Archicad y la ventana del runner.',
    'Open the runner\'s folder, click the address bar, type <code>cmd</code> and press Enter.':
        'Abra la carpeta del runner, haga clic en la barra de direcciones, escriba <code>cmd</code> y pulse Intro.',
    'Type <code>python tapir_test_runner.py uninstall</code> and press Enter. It puts your Tapir back and removes the token, the logon task and the runner\'s files.':
        'Escriba <code>python tapir_test_runner.py uninstall</code> y pulse Intro. Vuelve a poner su Tapir y elimina el token, la tarea de inicio de sesión y los archivos del runner.',
    'Delete the folder, and delete the token on <a href="https://github.com/settings/tokens">GitHub</a>.':
        'Borre la carpeta, y borre el token en <a href="https://github.com/settings/tokens">GitHub</a>.',

    '<strong>On a Mac:</strong> right-click <code>Start Tapir Test Runner.command</code> and choose <em>Open</em>, then <em>Open</em> again: macOS asks this once for a file downloaded from the internet. It needs Python 3.10 or newer from python.org, which comes with the window toolkit; if it is missing, the download page opens. The questions are the same, and the last ones offer to open the runner when you log in to macOS.':
        '<strong>En un Mac:</strong> haga clic con el botón derecho en <code>Start Tapir Test Runner.command</code> y elija <em>Open</em>, y luego <em>Open</em> otra vez: macOS lo pregunta una vez para un archivo descargado de internet. Necesita Python 3.10 o posterior de python.org, que incluye el kit de ventanas; si falta, se abre la página de descarga. Las preguntas son las mismas, y las últimas ofrecen abrir el runner al iniciar sesión en macOS.',

    // Next step
    'Next step': 'Siguiente paso',
    'Questions?': '¿Preguntas?',
    'Ask on Discord': 'Preguntar en Discord',
    'Testers, developers and the maintainers answer there. Or open an issue on GitHub.':
        'Allí responden quienes prueban, los desarrolladores y los mantenedores. O abra un issue en GitHub.',
    'Join Discord': 'Unirse a Discord',
    'See what needs testing': 'Ver qué hay que probar',

    // The drawn setup questions and the desktop of its own
    '<strong>A desktop of its own (Windows):</strong> press Enter. Archicad then tests on a desktop of its own, so it never takes the focus or covers your work.':
        '<strong>Un escritorio propio (Windows):</strong> pulsa Intro. Archicad prueba entonces en un escritorio propio, así nunca toma el foco ni tapa tu trabajo.',
    '<strong>The setup questions.</strong> <b>⏎</b> is Enter, which takes the suggestion in square brackets; type <code>y</code> only where you want something else.':
        '<strong>Las preguntas de la configuración.</strong> <b>⏎</b> es Intro, que acepta la sugerencia entre corchetes; escribe <code>y</code> solo donde quieras otra cosa.',
    'What the setup window looks like': 'Cómo se ve la ventana de configuración',

    // The runner works on macOS too
    'Windows 10 or 11, or macOS.': 'Windows 10 u 11, o macOS.',
    // Drawings
    'Where to look first':
        'Dónde mirar primero',
    '<strong>The log says what is wrong.</strong> Its last lines name the problem and the button that fixes it, most often <em>Put my add-on back</em>.':
        '<strong>El registro dice qué falla.</strong> Sus últimas líneas nombran el problema y el botón que lo arregla, casi siempre <em>Put my add-on back</em>.',
    '<strong>On the runner\'s own desktop.</strong> <em>Show Archicad</em> takes you there to answer Archicad\'s question; this window takes you back.':
        '<strong>En el escritorio propio del runner.</strong> <em>Show Archicad</em> te lleva allí para responder a la pregunta de Archicad; esta ventana te devuelve.',
    // Links to How Tapir works (dev/), the page for developers
    'Where your test fits, from a pull request to its release, is on <a href="../dev/#pr">How Tapir works</a>.':
        'Dónde encaja su prueba, desde un pull request hasta su publicación, está en <a href="../dev/#pr">Cómo funciona Tapir</a>.',
});
