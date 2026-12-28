/* Deutsch: the Help test page (test/index.html). See ../README.md.
   Command names, file names, code, button and menu names of the runner window, and texts the runner or Windows shows stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'A change that passes goes out in the next Monday\'s release. The <a href="../roadmap/">Roadmap</a> shows what is coming, and <a href="../community/#bots">How fixes happen</a> follows a change from a report to a release.':
        'Eine Änderung, die besteht, kommt mit der Version am nächsten Montag. Die <a href="../roadmap/">Roadmap</a> zeigt, was kommt, und <a href="../community/#bots">Wie Fehler behoben werden</a> verfolgt eine Änderung von der Meldung bis zur Version.',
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
    '<strong>Find, Label and State</strong> above the list shorten it to what you are looking for, for example what is <em>Ready to test</em>. They only change what you see: automatic testing tests the rest too. <em>Reset filters</em> shows everything again.':
        '<strong>Find, Label und State</strong> über der Liste kürzen sie auf das, was Sie suchen, zum Beispiel was bereit zum Testen ist (<em>Ready to test</em>). Sie ändern nur, was Sie sehen: Das automatische Testen testet auch den Rest. <em>Reset filters</em> zeigt wieder alles.',
    '<strong>Automatic testing:</strong> every 15 minutes it tests what the developers marked for testing. Tick <em>Pause automatic testing</em> to stop that. Twice a day everything marked for testing is merged into one <em>Combined test build</em>, which it tests in one go: each change gets its own result from it. Once a day it also tests the current Tapir itself with every check, so a failure that was already there is not blamed on a change.':
        '<strong>Automatisches Testen:</strong> Alle 15 Minuten testet er, was die Entwickler zum Testen markiert haben. Setzen Sie das Häkchen bei <em>Pause automatic testing</em>, um das anzuhalten. Zweimal am Tag wird alles zum Testen Markierte zu einem <em>Combined test build</em> zusammengeführt, den er in einem Durchgang testet: Jede Änderung bekommt daraus ihr eigenes Ergebnis. Einmal am Tag testet er außerdem das aktuelle Tapir selbst mit allen Prüfungen, damit ein Fehler, den es schon vorher gab, nicht einer Änderung angelastet wird.',
    '<strong>Test selected</strong> tests the rows you clicked (hold Ctrl for several); <strong>Test everything due</strong> tests what is marked, now.':
        '<strong>Test selected</strong> testet die Zeilen, die Sie angeklickt haben (für mehrere Strg gedrückt halten); <strong>Test everything due</strong> testet sofort, was markiert ist.',
    '<strong>Stop now</strong> ends the running test at once: the Archicad the runner started is closed, your own Tapir is put back and nothing is posted. The line next to it shows what the test is doing and how far it is.':
        '<strong>Stop now</strong> beendet den laufenden Test sofort: Das Archicad, das der Runner gestartet hat, wird geschlossen, Ihr eigenes Tapir wird zurückgesetzt und nichts wird gepostet. Die Zeile daneben zeigt, was der Test gerade tut und wie weit er ist.',
    '<strong>Put my add-on back</strong> restores your own Tapir after a test that was interrupted.':
        '<strong>Put my add-on back</strong> setzt Ihr eigenes Tapir nach einem abgebrochenen Test wieder ein.',
    '<strong>Try selected by hand</strong> is for changes an automatic test can\'t check, such as a new dialog or menu: their Checks column says <em>try</em>. Archicad starts where you can see it, with the change loaded, and the runner shows what to try. Try it, quit Archicad (your own Tapir is back at once), then click <em>It works</em> or <em>Something is wrong</em> and say what you saw.':
        '<strong>Try selected by hand</strong> ist für Änderungen, die ein automatischer Test nicht prüfen kann, etwa einen neuen Dialog oder ein neues Menü: In ihrer Spalte Checks steht <em>try</em>. Archicad startet sichtbar für Sie, mit der Änderung geladen, und der Runner zeigt, was Sie ausprobieren sollen. Probieren Sie es aus, beenden Sie Archicad (Ihr eigenes Tapir ist sofort wieder da), klicken Sie dann auf <em>It works</em> oder <em>Something is wrong</em> und schreiben Sie, was Sie gesehen haben.',
    '<strong>Try it again</strong> when a row\'s Last column starts with <em>try again</em>: the change was updated after you tried it, and a try counts only for what you tried. GitHub also mentions you on the pull request.':
        '<strong>Erneut ausprobieren</strong>, wenn die Spalte Last einer Zeile mit <em>try again</em> beginnt: Die Änderung wurde aktualisiert, nachdem Sie sie ausprobiert haben, und ein Versuch zählt nur für das, was Sie ausprobiert haben. GitHub erwähnt Sie auch im Pull Request.',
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
    '<code>tried AC30 WORKS</code> or <code>tried AC30 PROBLEM</code>: what someone found when they tried the change by hand.':
        '<code>tried AC30 WORKS</code> oder <code>tried AC30 PROBLEM</code>: was jemand beim Ausprobieren der Änderung von Hand festgestellt hat.',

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
    '<strong>Archicad asks a question when the runner starts it</strong>, for example a licence message, or that it can\'t read the template. The runner closes that Archicad, puts your own Tapir back and writes the question and the template\'s file into the log. To answer it, double-click that template file, answer, and quit Archicad. <strong>After a crash</strong> Archicad keeps your unsaved work and offers to open it at its next start; declining deletes it for good. So the runner does not start an Archicad with such work waiting, and says so in a warning: start that Archicad yourself, open the recovered project and save it.':
        '<strong>Archicad stellt eine Frage, wenn der Runner es startet</strong>, zum Beispiel eine Lizenzmeldung oder dass es die Vorlage nicht lesen kann. Der Runner schließt dieses Archicad, setzt Ihr eigenes Tapir wieder ein und schreibt die Frage und die Datei der Vorlage ins Protokoll. Um sie zu beantworten, doppelklicken Sie auf diese Vorlagendatei, antworten Sie und beenden Sie Archicad. <strong>Nach einem Absturz</strong> behält Archicad Ihre ungesicherte Arbeit und bietet beim nächsten Start an, sie zu öffnen; wer ablehnt, löscht sie endgültig. Darum startet der Runner kein Archicad, für das solche Arbeit wartet, und sagt es in einer Warnung: Starten Sie dieses Archicad selbst, öffnen Sie das wiederhergestellte Projekt und sichern Sie es.',
    '<strong>The log says "did not quit" or "stopped".</strong> Close Archicad yourself without saving the untitled project, then click <em>Put my add-on back</em>.':
        '<strong>Im Protokoll steht „did not quit“ oder „stopped“.</strong> Schließen Sie Archicad selbst, ohne das unbenannte Projekt zu speichern, und klicken Sie dann auf <em>Put my add-on back</em>.',
    '<strong>The log says "has no Add-On Manager settings yet".</strong> Open that Archicad, choose <em>Options &gt; Add-On Manager</em>, close it and quit Archicad. The next test finds its add-on list.':
        '<strong>Im Protokoll steht „has no Add-On Manager settings yet“.</strong> Öffnen Sie dieses Archicad, wählen Sie <em>Options &gt; Add-On Manager</em>, schließen Sie den Dialog und beenden Sie Archicad. Der nächste Test findet dann seine Add-On-Liste.',
    '<strong>The runner seems stuck</strong>, for example on <em>Testing ...</em> while the time next to the progress bar stands still. Close the runner, start it again and click <em>Put my add-on back</em> if you can. Then attach <code>runner-log.txt</code> and any <code>hang-….txt</code> from <code>%LOCALAPPDATA%\\TapirRunner</code> (on a Mac <code>~/.local/share/TapirRunner</code>) to your report: they say what the runner was doing.':
        '<strong>Der Runner scheint festzuhängen</strong>, etwa bei <em>Testing ...</em>, während die Zeit neben dem Fortschrittsbalken stillsteht. Schließen Sie den Runner, starten Sie ihn neu und klicken Sie auf <em>Put my add-on back</em>, wenn das geht. Hängen Sie dann <code>runner-log.txt</code> und jede <code>hang-….txt</code> aus <code>%LOCALAPPDATA%\\TapirRunner</code> (auf dem Mac <code>~/.local/share/TapirRunner</code>) an Ihre Meldung an: Sie zeigen, was der Runner gerade tat.',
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
    'The runner keeps itself up to date: when the runner on GitHub is newer than yours, it updates itself between two tests and starts again. Your answers and your token are kept. An older runner cannot do this yet: download it again once (step 2) and extract it over the old folder.':
        'Der Runner hält sich selbst aktuell: Ist der Runner auf GitHub neuer als Ihrer, aktualisiert er sich zwischen zwei Tests und startet neu. Ihre Antworten und Ihr Token bleiben erhalten. Ein älterer Runner kann das noch nicht: Laden Sie ihn einmal erneut herunter (Schritt 2) und entpacken Sie ihn über den alten Ordner.',
    'Removing it': 'Entfernen',
    'Close Archicad and the runner\'s window.': 'Schließen Sie Archicad und das Fenster des Runners.',
    'Open the runner\'s folder, click the address bar, type <code>cmd</code> and press Enter.':
        'Öffnen Sie den Ordner des Runners, klicken Sie in die Adressleiste, tippen Sie <code>cmd</code> und drücken Sie Enter.',
    'Type <code>python tapir_test_runner.py uninstall</code> and press Enter. It puts your Tapir back and removes the token, the logon task and the runner\'s files.':
        'Tippen Sie <code>python tapir_test_runner.py uninstall</code> und drücken Sie Enter. Das setzt Ihr Tapir wieder ein und entfernt den Token, die Aufgabe für die Anmeldung und die Dateien des Runners.',
    'Delete the folder, and delete the token on <a href="https://github.com/settings/tokens">GitHub</a>.':
        'Löschen Sie den Ordner, und löschen Sie den Token auf <a href="https://github.com/settings/tokens">GitHub</a>.',

    '<strong>On a Mac:</strong> right-click <code>Start Tapir Test Runner.command</code> and choose <em>Open</em>, then <em>Open</em> again: macOS asks this once for a file downloaded from the internet. It needs Python 3.10 or newer from python.org, which comes with the window toolkit; if it is missing, the download page opens. The questions are the same, and the last ones offer to open the runner when you log in to macOS.':
        '<strong>Auf dem Mac:</strong> Klicken Sie mit der rechten Maustaste auf <code>Start Tapir Test Runner.command</code>, wählen Sie <em>Open</em> und dann noch einmal <em>Open</em>: macOS fragt das einmal bei einer Datei aus dem Internet. Es braucht Python 3.10 oder neuer von python.org, das das Fenster-Toolkit mitbringt; fehlt es, öffnet sich die Download-Seite. Die Fragen sind dieselben, und die letzten bieten an, den Runner bei der Anmeldung an macOS zu öffnen.',

    // Next step
    'Next step': 'Nächster Schritt',
    'Questions?': 'Fragen?',
    'Ask on Discord': 'Auf Discord fragen',
    'Testers, developers and the maintainers answer there. Or open an issue on GitHub.':
        'Tester, Entwickler und die Maintainer antworten dort. Oder eröffnen Sie ein Issue auf GitHub.',
    'Join Discord': 'Discord beitreten',
    'See what needs testing': 'Sehen, was getestet werden muss',

    // The drawn setup questions and the desktop of its own
    '<strong>A desktop of its own (Windows):</strong> press Enter. Archicad then tests on a desktop of its own, so it never takes the focus or covers your work.':
        '<strong>Ein eigener Desktop (Windows):</strong> Drücken Sie die Eingabetaste. Archicad testet dann auf einem eigenen Desktop, nimmt Ihnen also nie den Fokus und verdeckt nichts.',
    '<strong>The setup questions.</strong> <b>⏎</b> is Enter, which takes the suggestion in square brackets; type <code>y</code> only where you want something else.':
        '<strong>Die Fragen der Einrichtung.</strong> <b>⏎</b> ist die Eingabetaste, die den Vorschlag in eckigen Klammern übernimmt; tippen Sie <code>y</code> nur, wo Sie etwas anderes möchten.',
    'What the setup window looks like': 'So sieht das Fenster der Einrichtung aus',

    // The runner works on macOS too
    'Windows 10 or 11, or macOS.': 'Windows 10 oder 11, oder macOS.',
    // Drawings
    'Where to look first':
        'Wo Sie zuerst nachsehen',
    '<strong>The log says what is wrong.</strong> Its last lines name the problem and the button that fixes it, most often <em>Put my add-on back</em>.':
        '<strong>Das Protokoll sagt, was nicht stimmt.</strong> Seine letzten Zeilen nennen das Problem und die Schaltfläche, die es behebt, meist <em>Put my add-on back</em>.',
    '<strong>On the runner\'s own desktop.</strong> <em>Show Archicad</em> takes you there to answer Archicad\'s question; this window takes you back.':
        '<strong>Auf dem eigenen Desktop des Runners.</strong> <em>Show Archicad</em> bringt Sie dorthin, um die Frage von Archicad zu beantworten; dieses Fenster bringt Sie zurück.',
    // Links to How Tapir works (dev/), the page for developers
    'Where your test fits, from a pull request to its release, is on <a href="../dev/#pr">How Tapir works</a>.':
        'Wo Ihr Test hingehört, vom Pull Request bis zum Release, steht auf <a href="../dev/#pr">So funktioniert Tapir</a>.',
});
