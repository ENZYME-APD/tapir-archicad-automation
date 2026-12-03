/* Deutsch: the Help test page (test/index.html). See ../README.md.
   Command names, file names, code, button and menu names of the runner window, and texts the runner or Windows shows stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Help test Tapir in your own Archicad | Tapir': 'Helfen Sie, Tapir in Ihrem eigenen Archicad zu testen | Tapir',
    'Set up the Tapir test runner on Windows: it tries new Tapir features and fixes in your own Archicad while it is closed, puts your Tapir back and posts the result on GitHub.':
        'Richten Sie den Tapir Test Runner unter Windows ein: Er probiert neue Funktionen und Korrekturen von Tapir in Ihrem eigenen Archicad aus, während es geschlossen ist, setzt Ihr Tapir wieder ein und veröffentlicht das Ergebnis auf GitHub.',
    '<a href="../">Tapir</a> / <a href="../community/">Community</a> / Help test':
        '<a href="../">Tapir</a> / <a href="../community/">Community</a> / Mittesten',
    'Help test <em>Tapir.</em>': 'Tapir <em>mittesten.</em>',
    'The Tapir test runner tries new features and fixes in your own Archicad, by itself, and tells the developers whether they work. You don\'t need to know programming, and setting it up takes about 15 minutes, once.':
        'Der Tapir Test Runner probiert neue Funktionen und Korrekturen selbstständig in Ihrem eigenen Archicad aus und teilt den Entwicklern mit, ob sie funktionieren. Programmierkenntnisse brauchen Sie nicht, und die Einrichtung dauert einmalig etwa 15 Minuten.',

    // What it does
    'What it does on your <em>computer.</em>': 'Was er auf Ihrem <em>Computer macht.</em>',
    'It only works while Archicad is closed, and it never opens your own projects.':
        'Er arbeitet nur, während Archicad geschlossen ist, und öffnet nie Ihre eigenen Projekte.',
    '<b>Closed</b><strong>Only while Archicad is closed</strong><span>It never touches an Archicad you have open, so it never gets in the way of your work.</span>':
        '<b>Geschlossen</b><strong>Nur bei geschlossenem Archicad</strong><span>Ein geöffnetes Archicad rührt er nie an, er kommt Ihrer Arbeit also nie in die Quere.</span>',
    '<b>Empty</b><strong>A new, empty project</strong><span>It starts Archicad with an untitled project, tries the new Tapir version for a minute or two and closes Archicad again.</span>':
        '<b>Leer</b><strong>Ein neues, leeres Projekt</strong><span>Er startet Archicad mit einem unbenannten Projekt, probiert die neue Tapir-Version ein, zwei Minuten lang aus und schließt Archicad wieder.</span>',
    '<b>Restored</b><strong>Your Tapir put back</strong><span>Afterwards your own Tapir is back exactly as it was. Nothing in your Archicad installation changes.</span>':
        '<b>Zurück</b><strong>Ihr Tapir wieder eingesetzt</strong><span>Danach ist Ihr eigenes Tapir genau so wieder da, wie es war. An Ihrer Archicad-Installation ändert sich nichts.</span>',
    '<b>Public</b><strong>Results on GitHub</strong><span>It posts each result, pass or fail, on GitHub under your name, so the developers see it.</span>':
        '<b>Öffentlich</b><strong>Ergebnisse auf GitHub</strong><span>Er veröffentlicht jedes Ergebnis, bestanden oder nicht, unter Ihrem Namen auf GitHub, damit die Entwickler es sehen.</span>',

    // What you need
    'What you need': 'Was Sie brauchen',
    'Windows 10 or 11.': 'Windows 10 oder 11.',
    'Archicad 26 or newer, any versions you have installed.':
        'Archicad 26 oder neuer, alle Versionen, die Sie installiert haben.',
    'A free <a href="https://github.com/signup">GitHub account</a>.':
        'Ein kostenloses <a href="https://github.com/signup">GitHub-Konto</a>.',
    'Python, a free program the runner is written in. Step 1 installs it.':
        'Python, ein kostenloses Programm, in dem der Runner geschrieben ist. Schritt 1 installiert es.',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Good to know</strong> The runner installs Tapir versions that are still being tested, built from public pull requests. If you can, use it under a Windows user of its own, not the one your live projects are open under.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> Gut zu wissen</strong> Der Runner installiert Tapir-Versionen, die noch getestet werden, gebaut aus öffentlichen Pull Requests. Nutzen Sie ihn, wenn möglich, unter einem eigenen Windows-Benutzer, nicht unter dem, unter dem Ihre laufenden Projekte geöffnet sind.',

    // Set it up
    'Set it up': 'Einrichten',
    'Set it <em>up.</em>': 'So richten Sie ihn <em>ein.</em>',
    'Three steps, once. After that, one double-click opens the runner.':
        'Drei Schritte, nur einmal. Danach öffnet ein Doppelklick den Runner.',
    'Install Python': 'Python installieren',
    'Go to <a href="https://www.python.org/downloads/windows/">python.org</a>, click the top <em>Download Python 3.x</em> button and open the downloaded file. On its first screen, tick <em>Add python.exe to PATH</em> at the bottom: this matters. Click <em>Install Now</em>, and close it when it says <em>Setup was successful</em>.':
        'Gehen Sie auf <a href="https://www.python.org/downloads/windows/">python.org</a>, klicken Sie oben auf die Schaltfläche <em>Download Python 3.x</em> und öffnen Sie die heruntergeladene Datei. Setzen Sie auf ihrem ersten Bildschirm unten das Häkchen bei <em>Add python.exe to PATH</em>: Das ist wichtig. Klicken Sie auf <em>Install Now</em> und schließen Sie das Fenster, sobald <em>Setup was successful</em> erscheint.',
    'Already have Python 3.10 or newer? Skip this step.':
        'Sie haben schon Python 3.10 oder neuer? Dann überspringen Sie diesen Schritt.',
    'Download the test runner': 'Den Test Runner herunterladen',
    'Download the runner, right-click the ZIP and choose <em>Extract All…</em>, and pick a place you will find again, for example your <em>Documents</em> folder.':
        'Laden Sie den Runner herunter, klicken Sie mit der rechten Maustaste auf die ZIP-Datei, wählen Sie <em>Extract All…</em> (im deutschen Windows „Alle extrahieren…“) und wählen Sie einen Ort, den Sie wiederfinden, zum Beispiel Ihren Ordner <em>Dokumente</em>.',
    'The runner is also in Tapir\'s <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/archive/refs/heads/main.zip">source code</a>, as the folder <code>tools/community-test-runner</code>.':
        'Der Runner ist auch im <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/archive/refs/heads/main.zip">Quellcode</a> von Tapir enthalten, als Ordner <code>tools/community-test-runner</code>.',
    'Start it': 'Starten',
    'Double-click <code>Start Tapir Test Runner.bat</code> in that folder. If Windows shows <em>Windows protected your PC</em>, click <em>More info</em>, then <em>Run anyway</em>: Windows shows this for any file downloaded from the internet that is not from the Store.':
        'Doppelklicken Sie in diesem Ordner auf <code>Start Tapir Test Runner.bat</code>. Zeigt Windows <em>Windows protected your PC</em> (im deutschen Windows „Der Computer wurde durch Windows geschützt“), klicken Sie auf <em>More info</em> („Weitere Informationen“), dann auf <em>Run anyway</em> („Trotzdem ausführen“): Windows zeigt das bei jeder Datei aus dem Internet, die nicht aus dem Store stammt.',
    'A black window asks a few questions. Press Enter to accept the suggestion shown in square brackets:':
        'Ein schwarzes Fenster stellt ein paar Fragen. Drücken Sie Enter, um den Vorschlag in eckigen Klammern zu übernehmen:',
    '<strong>Archicad versions:</strong> press Enter to test every Archicad it found, or type the ones you want, for example <code>29,30</code>.':
        '<strong>Archicad-Versionen:</strong> Drücken Sie Enter, um jedes gefundene Archicad zu testen, oder tippen Sie die gewünschten ein, zum Beispiel <code>29,30</code>.',
    '<strong>GitHub token:</strong> press Enter to open the GitHub page and sign in. Type <code>Tapir test runner</code> as the note, choose an expiration (90 days is fine), leave only <em>public_repo</em> ticked and click <em>Generate token</em>. Copy the code that starts with <code>ghp_</code>, right-click in the black window to paste it and press Enter. Nothing appears while you paste; that is normal.':
        '<strong>GitHub-Token:</strong> Drücken Sie Enter, um die GitHub-Seite zu öffnen, und melden Sie sich an. Tippen Sie <code>Tapir test runner</code> als Notiz (Note) ein, wählen Sie eine Gültigkeitsdauer (90 Tage sind in Ordnung), lassen Sie nur <em>public_repo</em> angehakt und klicken Sie auf <em>Generate token</em>. Kopieren Sie den Code, der mit <code>ghp_</code> beginnt, klicken Sie mit der rechten Maustaste in das schwarze Fenster, um ihn einzufügen, und drücken Sie Enter. Beim Einfügen erscheint nichts; das ist normal.',
    '<strong>Forks:</strong> press Enter.': '<strong>Forks:</strong> Drücken Sie Enter.',
    '<strong>Start with Windows:</strong> type <code>y</code> if the runner should open by itself when you log on, so it tests whenever your computer is on and Archicad is closed.':
        '<strong>Mit Windows starten:</strong> Tippen Sie <code>y</code>, wenn sich der Runner bei Ihrer Anmeldung von selbst öffnen soll, damit er testet, wann immer Ihr Computer läuft und Archicad geschlossen ist.',
    '<strong>Claude Code skill:</strong> press Enter. That one is for developers.':
        '<strong>Claude-Code-Skill:</strong> Drücken Sie Enter. Diese Frage ist für Entwickler.',
    'Then the runner\'s window opens. From now on, double-clicking <code>Start Tapir Test Runner.bat</code> opens it directly.':
        'Dann öffnet sich das Fenster des Runners. Ab jetzt öffnet ein Doppelklick auf <code>Start Tapir Test Runner.bat</code> es direkt.',

    // Use it
    'Use it': 'Benutzen',
    'Using the <em>window.</em>': 'Mit dem <em>Fenster arbeiten.</em>',
    'A list of the changes waiting on GitHub at the top, a row of buttons, and a log at the bottom that says what is happening.':
        'Oben eine Liste der Änderungen, die auf GitHub warten, darunter eine Reihe von Schaltflächen und unten ein Protokoll, das zeigt, was gerade passiert.',
    'The list and the buttons': 'Die Liste und die Schaltflächen',
    '<strong>The list</strong> shows the changes (<em>pull requests</em>) waiting for a test, which Archicad versions are ready and the last results. Gray rows are ones you can\'t test; that\'s fine.':
        '<strong>Die Liste</strong> zeigt die Änderungen (<em>Pull Requests</em>), die auf einen Test warten, welche Archicad-Versionen bereit sind und die letzten Ergebnisse. Graue Zeilen können Sie nicht testen; das ist in Ordnung.',
    '<strong>Automatic testing:</strong> every 15 minutes it tests what the developers marked for testing. Tick <em>Pause automatic testing</em> to stop that.':
        '<strong>Automatisches Testen:</strong> Alle 15 Minuten testet er, was die Entwickler zum Testen markiert haben. Setzen Sie das Häkchen bei <em>Pause automatic testing</em>, um das anzuhalten.',
    '<strong>Test selected</strong> tests the rows you clicked (hold Ctrl for several); <strong>Test everything due</strong> tests what is marked, now.':
        '<strong>Test selected</strong> testet die Zeilen, die Sie angeklickt haben (für mehrere Strg gedrückt halten); <strong>Test everything due</strong> testet sofort, was markiert ist.',
    '<strong>Stop now</strong> ends the running test at once: the Archicad the runner started is closed, your own Tapir is put back and nothing is posted. The line next to it shows what the test is doing and how far it is.':
        '<strong>Stop now</strong> beendet den laufenden Test sofort: Das Archicad, das der Runner gestartet hat, wird geschlossen, Ihr eigenes Tapir wird zurückgesetzt und nichts wird gepostet. Die Zeile daneben zeigt, was der Test gerade tut und wie weit er ist.',
    '<strong>Put my add-on back</strong> restores your own Tapir after a test that was interrupted.':
        '<strong>Put my add-on back</strong> setzt Ihr eigenes Tapir nach einem abgebrochenen Test wieder ein.',
    '<strong>Post results on GitHub:</strong> untick it to try the runner without posting anything.':
        '<strong>Post results on GitHub:</strong> Entfernen Sie das Häkchen, um den Runner auszuprobieren, ohne etwas zu veröffentlichen.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Close Archicad</strong> Tests only run while Archicad is closed. While it is open, the log says <em>AC30 is open - skipped</em>, on purpose.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Archicad schließen</strong> Tests laufen nur, während Archicad geschlossen ist. Solange es geöffnet ist, steht im Protokoll mit Absicht <em>AC30 is open - skipped</em>.',
    'Reading the results': 'Die Ergebnisse lesen',
    '<code>#1088 AC30 PASS 12/12</code>: every check passed in Archicad 30.':
        '<code>#1088 AC30 PASS 12/12</code>: Alle Prüfungen in Archicad 30 bestanden.',
    '<code>#1088 AC30 FAIL 10/12</code>: two checks failed, listed below it. That is useful for the developers, not a problem on your side.':
        '<code>#1088 AC30 FAIL 10/12</code>: Zwei Prüfungen sind fehlgeschlagen, darunter aufgelistet. Das ist nützlich für die Entwickler, kein Problem auf Ihrer Seite.',
    '<code>skipped: no finished AC30 build</code>: GitHub has not finished building the change for every Archicad version yet. It is tested in a later round.':
        '<code>skipped: no finished AC30 build</code>: GitHub hat die Änderung noch nicht für jede Archicad-Version fertig gebaut. Sie wird in einer späteren Runde getestet.',
    '<code>skipped: no check files</code>: the change has no checks yet.':
        '<code>skipped: no check files</code>: Die Änderung hat noch keine Prüfungen.',
    '<code>skipped: already reported</code>: you already tested this exact version.':
        '<code>skipped: already reported</code>: Sie haben genau diese Version schon getestet.',

    // If something goes wrong
    'If something goes wrong': 'Wenn etwas schiefgeht',
    'If something goes <em>wrong.</em>': 'Wenn etwas <em>schiefgeht.</em>',
    'Most problems are a question Archicad asks, which the runner can\'t answer for you.':
        'Meist steckt eine Frage von Archicad dahinter, die der Runner nicht für Sie beantworten kann.',
    '<strong>Nothing seems to happen.</strong> Read the last line of the log. <em>0 marked \'needs-test\'</em> means there is nothing to test yet; you can still select a row and click <em>Test selected</em>. <em>Archicad 30 is open</em> means the tests wait until you close it.':
        '<strong>Es scheint nichts zu passieren.</strong> Lesen Sie die letzte Zeile des Protokolls. <em>0 marked \'needs-test\'</em> bedeutet, dass es noch nichts zu testen gibt; Sie können trotzdem eine Zeile auswählen und auf <em>Test selected</em> klicken. <em>Archicad 30 is open</em> bedeutet, dass die Tests warten, bis Sie es schließen.',
    "<strong>You can't see Archicad, but Task Manager shows it running.</strong> The runner starts Archicad on a desktop of its own, so it never covers your work. When Archicad stops there at a question, the runner asks whether to show it; you can also click <em>Show Archicad</em>. Answer or close it there, click <em>Back to my desktop</em>, then <em>Put my add-on back</em>. If you'd rather see Archicad all the time, click <em>Settings</em> and answer <code>n</code> to <em>Start Archicad on a desktop of its own</em>.":
        "<strong>Sie sehen Archicad nicht, aber der Task-Manager zeigt es an.</strong> Der Runner startet Archicad auf einem eigenen Desktop, damit es Ihre Arbeit nie verdeckt. Bleibt Archicad dort bei einer Frage stehen, fragt der Runner, ob er es zeigen soll; Sie können auch auf <em>Show Archicad</em> klicken. Beantworten oder schließen Sie es dort, klicken Sie auf <em>Back to my desktop</em> und dann auf <em>Put my add-on back</em>. Wenn Sie Archicad lieber immer sehen möchten, klicken Sie auf <em>Settings</em> und antworten Sie <code>n</code> auf <em>Start Archicad on a desktop of its own</em>.",
    "<strong>You closed Archicad in Task Manager.</strong> That's fine: click <em>Put my add-on back</em> afterwards, so your own Tapir loads next time.":
        "<strong>Sie haben Archicad im Task-Manager beendet.</strong> Das ist in Ordnung: Klicken Sie danach auf <em>Put my add-on back</em>, damit beim nächsten Mal Ihr eigenes Tapir geladen wird.",
    "<strong>The benchmark says the project is not untitled.</strong> It only runs in a new, empty project: open Archicad, choose <em>File &gt; New</em>, and don't save it. The project's name in your language (<em>Untitled</em>, <em>Ohne Titel</em>, …) doesn't matter.":
        "<strong>Der Benchmark meldet, dass das Projekt nicht unbenannt ist.</strong> Er läuft nur in einem neuen, leeren Projekt: Öffnen Sie Archicad, wählen Sie <em>File &gt; New</em> und speichern Sie es nicht. Der Name des Projekts in Ihrer Sprache (<em>Untitled</em>, <em>Ohne Titel</em>, …) spielt keine Rolle.",
    '<strong>Archicad asks a question when the runner starts it</strong>, for example <em>Project Recovery</em> after a crash, or a licence message. Answer it yourself, close Archicad, then click <em>Put my add-on back</em>.':
        '<strong>Archicad stellt eine Frage, wenn der Runner es startet</strong>, zum Beispiel <em>Project Recovery</em> nach einem Absturz oder eine Lizenzmeldung. Beantworten Sie sie selbst, schließen Sie Archicad und klicken Sie dann auf <em>Put my add-on back</em>.',
    '<strong>The log says "did not quit" or "stopped".</strong> Close Archicad yourself without saving the untitled project, then click <em>Put my add-on back</em>.':
        '<strong>Im Protokoll steht „did not quit“ oder „stopped“.</strong> Schließen Sie Archicad selbst, ohne das unbenannte Projekt zu speichern, und klicken Sie dann auf <em>Put my add-on back</em>.',
    '<strong>Archicad crashed.</strong> Send the crash report if you like, then click <em>Put my add-on back</em>. The result on GitHub notes the crash.':
        '<strong>Archicad ist abgestürzt.</strong> Senden Sie den Absturzbericht, wenn Sie möchten, und klicken Sie dann auf <em>Put my add-on back</em>. Das Ergebnis auf GitHub vermerkt den Absturz.',
    '<strong>Your own Tapir is missing in Archicad.</strong> Close Archicad and click <em>Put my add-on back</em>. This always works, even after a power cut.':
        '<strong>Ihr eigenes Tapir fehlt in Archicad.</strong> Schließen Sie Archicad und klicken Sie auf <em>Put my add-on back</em>. Das funktioniert immer, selbst nach einem Stromausfall.',
    '<strong>"GitHub\'s request limit is used up" or "no GitHub token".</strong> Click <em>Settings</em> and paste a new token: tokens expire after the time you chose.':
        '<strong>„GitHub\'s request limit is used up“ oder „no GitHub token“.</strong> Klicken Sie auf <em>Settings</em> und fügen Sie einen neuen Token ein: Tokens laufen nach der gewählten Zeit ab.',
    '<strong>The black window closes at once or says Python was not found.</strong> Do step 1 again with <em>Add python.exe to PATH</em> ticked.':
        '<strong>Das schwarze Fenster schließt sich sofort oder meldet, dass Python nicht gefunden wurde.</strong> Wiederholen Sie Schritt 1 mit angehaktem <em>Add python.exe to PATH</em>.',

    // Update or remove it
    'Update or remove it': 'Aktualisieren oder entfernen',
    'Updating': 'Aktualisieren',
    'When the runner on GitHub is newer than yours, the runner says so in its log when it starts. Download it again (step 2) and extract it over the old folder. Your answers and your token are kept.':
        'Ist der Runner auf GitHub neuer als Ihrer, meldet der Runner das beim Start in seinem Protokoll. Laden Sie ihn erneut herunter (Schritt 2) und entpacken Sie ihn über den alten Ordner. Ihre Antworten und Ihr Token bleiben erhalten.',
    'Removing it': 'Entfernen',
    'Close Archicad and the runner\'s window.': 'Schließen Sie Archicad und das Fenster des Runners.',
    'Open the runner\'s folder, click the address bar, type <code>cmd</code> and press Enter.':
        'Öffnen Sie den Ordner des Runners, klicken Sie in die Adressleiste, tippen Sie <code>cmd</code> und drücken Sie Enter.',
    'Type <code>python tapir_test_runner.py uninstall</code> and press Enter. It puts your Tapir back and removes the token, the logon task and the runner\'s files.':
        'Tippen Sie <code>python tapir_test_runner.py uninstall</code> und drücken Sie Enter. Das setzt Ihr Tapir wieder ein und entfernt den Token, die Aufgabe für die Anmeldung und die Dateien des Runners.',
    'Delete the folder, and delete the token on <a href="https://github.com/settings/tokens">GitHub</a>.':
        'Löschen Sie den Ordner, und löschen Sie den Token auf <a href="https://github.com/settings/tokens">GitHub</a>.',


    // On a Mac
    'Windows 10 or 11, or a Mac (see <a href="#mac">On a Mac</a>).':
        'Windows 10 oder 11, oder ein Mac (siehe <a href="#mac">Auf dem Mac</a>).',
    'On a Mac':
        'Auf dem Mac',
    'Set it up on a <em>Mac.</em>':
        'Auf dem Mac <em>einrichten.</em>',
    'The same three steps, with a Mac\'s own clicks. The Mac runner is newer than the Windows one, so tell us on Discord when something doesn\'t work.':
        'Dieselben drei Schritte, mit den Klicks eines Macs. Der Mac-Runner ist neuer als der für Windows: Sagen Sie uns auf Discord Bescheid, wenn etwas nicht funktioniert.',
    'Go to <a href="https://www.python.org/downloads/macos/">python.org</a>, click the top <em>Download Python 3.x</em> button, open the downloaded file and click through the installer.':
        'Gehen Sie auf <a href="https://www.python.org/downloads/macos/">python.org</a>, klicken Sie oben auf die Schaltfläche <em>Download Python 3.x</em>, öffnen Sie die heruntergeladene Datei und klicken Sie sich durch das Installationsprogramm.',
    'Then open the <em>Python 3.x</em> folder in <em>Applications</em> and double-click <code>Install Certificates.command</code>. Without it, the runner can\'t reach GitHub.':
        'Öffnen Sie danach den Ordner <em>Python 3.x</em> unter <em>Applications</em> (<em>Programme</em>) und doppelklicken Sie auf <code>Install Certificates.command</code>. Ohne das erreicht der Runner GitHub nicht.',
    'Already have Python 3.10 or newer from python.org? Skip this step. Homebrew\'s Python works too, after <code>brew install python-tk</code>.':
        'Sie haben schon Python 3.10 oder neuer von python.org? Dann überspringen Sie diesen Schritt. Python von Homebrew geht auch, nach <code>brew install python-tk</code>.',
    'Download the runner. Safari unpacks it in your <em>Downloads</em> folder; with another browser, double-click the ZIP. Move the folder to a place you will find again, for example <em>Documents</em>.':
        'Laden Sie den Runner herunter. Safari entpackt ihn in Ihrem Ordner <em>Downloads</em>; mit einem anderen Browser doppelklicken Sie auf die ZIP-Datei. Verschieben Sie den Ordner an einen Ort, den Sie wiederfinden, zum Beispiel <em>Documents</em> (<em>Dokumente</em>).',
    'Right-click <code>Start Tapir Test Runner.command</code> in that folder, choose <em>Open</em>, then <em>Open</em> again. macOS asks this once for a file downloaded from the internet.':
        'Klicken Sie in diesem Ordner mit der rechten Maustaste auf <code>Start Tapir Test Runner.command</code>, wählen Sie <em>Open</em> (<em>Öffnen</em>) und dann noch einmal <em>Open</em>. macOS fragt das einmal bei einer Datei aus dem Internet.',
    'If macOS only offers <em>Done</em> or <em>Move to Trash</em>, open <em>System Settings &gt; Privacy &amp; Security</em>, scroll down and click <em>Open Anyway</em>.':
        'Bietet macOS nur <em>Done</em> oder <em>Move to Trash</em> an, öffnen Sie <em>System Settings &gt; Privacy &amp; Security</em> (<em>Systemeinstellungen &gt; Datenschutz &amp; Sicherheit</em>), scrollen Sie nach unten und klicken Sie auf <em>Open Anyway</em> (<em>Dennoch öffnen</em>).',
    'A Terminal window asks the same questions as on Windows. Paste the token with Command-V, and the question about starting with Windows asks about logging in to your Mac instead.':
        'Ein Terminal-Fenster stellt dieselben Fragen wie unter Windows. Fügen Sie das Token mit Befehl-V ein; statt nach dem Start mit Windows wird nach der Anmeldung an Ihrem Mac gefragt.',
    'Then the runner\'s window opens. From now on, double-clicking <code>Start Tapir Test Runner.command</code> opens it directly.':
        'Dann öffnet sich das Fenster des Runners. Ab jetzt öffnet ein Doppelklick auf <code>Start Tapir Test Runner.command</code> es direkt.',
    'What is different on a Mac':
        'Was auf dem Mac anders ist',
    '<strong>Archicad opens in front of your work</strong> while it tests. A Mac has no separate desktop for it, so there is no <em>Show Archicad</em> button.':
        '<strong>Archicad öffnet sich vor Ihrer Arbeit</strong>, während es testet. Ein Mac hat keinen eigenen Schreibtisch dafür, daher gibt es keine Schaltfläche <em>Show Archicad</em>.',
    '<strong>The first time, macOS asks whether Terminal may control System Events.</strong> Click <em>OK</em>: the runner needs it to bring Archicad to the front. If you clicked <em>Don\'t Allow</em>, turn it on in <em>System Settings &gt; Privacy &amp; Security &gt; Automation</em>.':
        '<strong>Beim ersten Mal fragt macOS, ob Terminal System Events steuern darf.</strong> Klicken Sie auf <em>OK</em>: Der Runner braucht das, um Archicad nach vorne zu holen. Haben Sie <em>Don\'t Allow</em> geklickt, schalten Sie es unter <em>System Settings &gt; Privacy &amp; Security &gt; Automation</em> ein.',
    '<strong>The runner can\'t see Archicad\'s questions on a Mac yet.</strong> If Archicad stops at one while it starts, answer it yourself; otherwise the runner gives up after 5 minutes.':
        '<strong>Auf dem Mac sieht der Runner die Fragen von Archicad noch nicht.</strong> Hält Archicad beim Start bei einer an, beantworten Sie sie selbst; sonst gibt der Runner nach 5 Minuten auf.',
    'Removing it from a Mac':
        'Vom Mac entfernen',
    'Open Terminal, type <code>cd</code> and a space, drag the runner\'s folder into the window and press Return.':
        'Öffnen Sie Terminal, tippen Sie <code>cd</code> und ein Leerzeichen, ziehen Sie den Ordner des Runners in das Fenster und drücken Sie den Zeilenschalter.',
    'Type <code>python3 tapir_test_runner.py uninstall</code> and press Return. It puts your Tapir back and removes the token from your keychain, the login item and the runner\'s files.':
        'Tippen Sie <code>python3 tapir_test_runner.py uninstall</code> und drücken Sie den Zeilenschalter. Das setzt Ihr Tapir wieder ein und entfernt den Token aus Ihrem Schlüsselbund, das Anmeldeobjekt und die Dateien des Runners.',

    // Next step
    'Next step': 'Nächster Schritt',
    'Questions?': 'Fragen?',
    'Ask on Discord': 'Auf Discord fragen',
    'Testers, developers and the maintainers answer there. Or open an issue on GitHub.':
        'Tester, Entwickler und die Maintainer antworten dort. Oder eröffnen Sie ein Issue auf GitHub.',
    'Join Discord': 'Discord beitreten',
    'See what needs testing': 'Sehen, was getestet werden muss'
});
