/* Italiano: the Help test page (test/index.html). See ../README.md.
   Command names, file names, code, button and menu names of the runner window, and texts the runner or Windows shows stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Help test Tapir in your own Archicad | Tapir': 'Aiuta a testare Tapir nel tuo Archicad | Tapir',
    'Set up the Tapir test runner on Windows: it tries new Tapir features and fixes in your own Archicad while it is closed, puts your Tapir back and posts the result on GitHub.':
        'Configura il test runner di Tapir su Windows: prova le nuove funzionalità e correzioni di Tapir nel tuo Archicad mentre è chiuso, rimette a posto il tuo Tapir e pubblica il risultato su GitHub.',
    '<a href="../">Tapir</a> / <a href="../community/">Community</a> / Help test':
        '<a href="../">Tapir</a> / <a href="../community/">Community</a> / Aiuta a testare',
    'Help test <em>Tapir.</em>': 'Aiuta a testare <em>Tapir.</em>',
    'The Tapir test runner tries new features and fixes in your own Archicad, by itself, and tells the developers whether they work. You don\'t need to know programming, and setting it up takes about 15 minutes, once.':
        'Il test runner di Tapir prova da solo le nuove funzionalità e correzioni nel tuo Archicad, e dice agli sviluppatori se funzionano. Non serve saper programmare, e configurarlo richiede circa 15 minuti, una volta sola.',

    // What it does
    'What it does on your <em>computer.</em>': 'Cosa fa sul tuo <em>computer.</em>',
    'It only works while Archicad is closed, and it never opens your own projects.':
        'Lavora solo mentre Archicad è chiuso, e non apre mai i tuoi progetti.',
    '<b>Closed</b><strong>Only while Archicad is closed</strong><span>It never touches an Archicad you have open, so it never gets in the way of your work.</span>':
        '<b>Chiuso</b><strong>Solo con Archicad chiuso</strong><span>Non tocca mai un Archicad che hai aperto, quindi non intralcia mai il tuo lavoro.</span>',
    '<b>Empty</b><strong>A new, empty project</strong><span>It starts Archicad with an untitled project, tries the new Tapir version for a minute or two and closes Archicad again.</span>':
        '<b>Vuoto</b><strong>Un progetto nuovo e vuoto</strong><span>Avvia Archicad con un progetto senza titolo, prova la nuova versione di Tapir per un minuto o due e richiude Archicad.</span>',
    '<b>Restored</b><strong>Your Tapir put back</strong><span>Afterwards your own Tapir is back exactly as it was. Nothing in your Archicad installation changes.</span>':
        '<b>Ripristinato</b><strong>Il tuo Tapir rimesso a posto</strong><span>Alla fine il tuo Tapir torna esattamente com\'era. Nella tua installazione di Archicad non cambia nulla.</span>',
    '<b>Public</b><strong>Results on GitHub</strong><span>It posts each result, pass or fail, on GitHub under your name, so the developers see it.</span>':
        '<b>Pubblico</b><strong>Risultati su GitHub</strong><span>Pubblica ogni risultato, riuscito o fallito, su GitHub a tuo nome, così gli sviluppatori lo vedono.</span>',

    // What you need
    'What you need': 'Cosa ti serve',
    'Windows 10 or 11.': 'Windows 10 o 11.',
    'Archicad 26 or newer, any versions you have installed.':
        'Archicad 26 o successivo, tutte le versioni che hai installato.',
    'A free <a href="https://github.com/signup">GitHub account</a>.':
        'Un <a href="https://github.com/signup">account GitHub</a> gratuito.',
    'Python, a free program the runner is written in. Step 1 installs it.':
        'Python, un programma gratuito con cui è scritto il runner. Il passo 1 lo installa.',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Good to know</strong> The runner installs Tapir versions that are still being tested, built from public pull requests. If you can, use it under a Windows user of its own, not the one your live projects are open under.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> Da sapere</strong> Il runner installa versioni di Tapir ancora in fase di test, compilate da pull request pubbliche. Se puoi, usalo con un utente Windows dedicato, non con quello in cui tieni aperti i tuoi progetti di lavoro.',

    // Set it up
    'Set it up': 'Configurazione',
    'Set it <em>up.</em>': 'Mettilo in <em>funzione.</em>',
    'Three steps, once. After that, one double-click opens the runner.':
        'Tre passi, una volta sola. Poi basta un doppio clic per aprire il runner.',
    'Install Python': 'Installa Python',
    'Go to <a href="https://www.python.org/downloads/windows/">python.org</a>, click the top <em>Download Python 3.x</em> button and open the downloaded file. On its first screen, tick <em>Add python.exe to PATH</em> at the bottom: this matters. Click <em>Install Now</em>, and close it when it says <em>Setup was successful</em>.':
        'Vai su <a href="https://www.python.org/downloads/windows/">python.org</a>, fai clic sul pulsante in alto <em>Download Python 3.x</em> e apri il file scaricato. Nella prima schermata, spunta in basso <em>Add python.exe to PATH</em>: è importante. Fai clic su <em>Install Now</em> e chiudi la finestra quando dice <em>Setup was successful</em>.',
    'Already have Python 3.10 or newer? Skip this step.': 'Hai già Python 3.10 o successivo? Salta questo passo.',
    'Download the test runner': 'Scarica il test runner',
    'Download the runner, right-click the ZIP and choose <em>Extract All…</em>, and pick a place you will find again, for example your <em>Documents</em> folder.':
        'Scarica il runner, fai clic destro sullo ZIP, scegli <em>Extract All…</em> (Estrai tutto) e indica un posto dove lo ritroverai, per esempio la cartella <em>Documenti</em>.',
    'The runner is also in Tapir\'s <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/archive/refs/heads/main.zip">source code</a>, as the folder <code>tools/community-test-runner</code>.':
        'Il runner è anche nel <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/archive/refs/heads/main.zip">codice sorgente</a> di Tapir, come cartella <code>tools/community-test-runner</code>.',
    'Start it': 'Avvialo',
    'Double-click <code>Start Tapir Test Runner.bat</code> in that folder. If Windows shows <em>Windows protected your PC</em>, click <em>More info</em>, then <em>Run anyway</em>: Windows shows this for any file downloaded from the internet that is not from the Store.':
        'Fai doppio clic su <code>Start Tapir Test Runner.bat</code> in quella cartella. Se Windows mostra <em>Windows protected your PC</em> (Windows ha protetto il PC), fai clic su <em>More info</em> (Ulteriori informazioni), poi su <em>Run anyway</em> (Esegui comunque): Windows lo mostra per qualsiasi file scaricato da internet che non provenga dallo Store.',
    'A black window asks a few questions. Press Enter to accept the suggestion shown in square brackets:':
        'Una finestra nera fa alcune domande. Premi Invio per accettare il suggerimento mostrato tra parentesi quadre:',
    '<strong>Archicad versions:</strong> press Enter to test every Archicad it found, or type the ones you want, for example <code>29,30</code>.':
        '<strong>Versioni di Archicad:</strong> premi Invio per testare ogni Archicad trovato, oppure scrivi quelli che vuoi, per esempio <code>29,30</code>.',
    '<strong>GitHub token:</strong> press Enter to open the GitHub page and sign in. Type <code>Tapir test runner</code> as the note, choose an expiration (90 days is fine), leave only <em>public_repo</em> ticked and click <em>Generate token</em>. Copy the code that starts with <code>ghp_</code>, right-click in the black window to paste it and press Enter. Nothing appears while you paste; that is normal.':
        '<strong>Token GitHub:</strong> premi Invio per aprire la pagina di GitHub e accedi. Scrivi <code>Tapir test runner</code> come nota, scegli una scadenza (90 giorni va bene), lascia spuntato solo <em>public_repo</em> e fai clic su <em>Generate token</em>. Copia il codice che inizia con <code>ghp_</code>, fai clic destro nella finestra nera per incollarlo e premi Invio. Mentre incolli non compare nulla; è normale.',
    '<strong>Forks:</strong> press Enter.': '<strong>Fork:</strong> premi Invio.',
    '<strong>Start with Windows:</strong> type <code>y</code> if the runner should open by itself when you log on, so it tests whenever your computer is on and Archicad is closed.':
        '<strong>Avvio con Windows:</strong> scrivi <code>y</code> se il runner deve aprirsi da solo quando accedi, così testa ogni volta che il computer è acceso e Archicad è chiuso.',
    '<strong>Claude Code skill:</strong> press Enter. That one is for developers.':
        '<strong>Skill di Claude Code:</strong> premi Invio. Quella è per gli sviluppatori.',
    'Then the runner\'s window opens. From now on, double-clicking <code>Start Tapir Test Runner.bat</code> opens it directly.':
        'Poi si apre la finestra del runner. D\'ora in poi, un doppio clic su <code>Start Tapir Test Runner.bat</code> la apre direttamente.',

    // Use it
    'Use it': 'Usalo',
    'Using the <em>window.</em>': 'Usare la <em>finestra.</em>',
    'A list of the changes waiting on GitHub at the top, a row of buttons, and a log at the bottom that says what is happening.':
        'In alto un elenco delle modifiche in attesa su GitHub, poi una fila di pulsanti, e in basso un log che dice cosa sta succedendo.',
    'The list and the buttons': 'L\'elenco e i pulsanti',
    '<strong>The list</strong> shows the changes (<em>pull requests</em>) waiting for a test, which Archicad versions are ready and the last results. Gray rows are ones you can\'t test; that\'s fine.':
        '<strong>L\'elenco</strong> mostra le modifiche (<em>pull request</em>) in attesa di un test, quali versioni di Archicad sono pronte e gli ultimi risultati. Le righe grigie sono quelle che non puoi testare; va bene così.',
    '<strong>Automatic testing:</strong> every 15 minutes it tests what the developers marked for testing. Tick <em>Pause automatic testing</em> to stop that.':
        '<strong>Test automatico:</strong> ogni 15 minuti testa quello che gli sviluppatori hanno segnato da testare. Spunta <em>Pause automatic testing</em> per fermarlo.',
    '<strong>Test selected</strong> tests the rows you clicked (hold Ctrl for several); <strong>Test everything due</strong> tests what is marked, now.':
        '<strong>Test selected</strong> testa le righe su cui hai fatto clic (tieni premuto Ctrl per sceglierne più di una); <strong>Test everything due</strong> testa subito quello che è segnato.',
    '<strong>Stop now</strong> ends the running test at once: the Archicad the runner started is closed, your own Tapir is put back and nothing is posted. The line next to it shows what the test is doing and how far it is.':
        '<strong>Stop now</strong> ferma subito il test in corso: l\'Archicad avviato dal runner viene chiuso, il tuo Tapir torna al suo posto e non viene pubblicato nulla. La riga accanto mostra cosa sta facendo il test e a che punto è.',
    '<strong>Put my add-on back</strong> restores your own Tapir after a test that was interrupted.':
        '<strong>Put my add-on back</strong> rimette a posto il tuo Tapir dopo un test che si è interrotto.',
    '<strong>Post results on GitHub:</strong> untick it to try the runner without posting anything.':
        '<strong>Post results on GitHub:</strong> togli la spunta per provare il runner senza pubblicare nulla.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Close Archicad</strong> Tests only run while Archicad is closed. While it is open, the log says <em>AC30 is open - skipped</em>, on purpose.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Chiudi Archicad</strong> I test partono solo con Archicad chiuso. Quando è aperto, il log dice <em>AC30 is open - skipped</em> (è aperto, saltato), di proposito.',
    'Reading the results': 'Leggere i risultati',
    '<code>#1088 AC30 PASS 12/12</code>: every check passed in Archicad 30.':
        '<code>#1088 AC30 PASS 12/12</code>: tutti i controlli sono riusciti in Archicad 30.',
    '<code>#1088 AC30 FAIL 10/12</code>: two checks failed, listed below it. That is useful for the developers, not a problem on your side.':
        '<code>#1088 AC30 FAIL 10/12</code>: due controlli sono falliti e sono elencati sotto. È utile per gli sviluppatori, non un problema da parte tua.',
    '<code>skipped: no finished AC30 build</code>: GitHub has not finished building the change for every Archicad version yet. It is tested in a later round.':
        '<code>skipped: no finished AC30 build</code>: GitHub non ha ancora finito di compilare la modifica per ogni versione di Archicad. Viene testata in un giro successivo.',
    '<code>skipped: no check files</code>: the change has no checks yet.':
        '<code>skipped: no check files</code>: la modifica non ha ancora controlli.',
    '<code>skipped: already reported</code>: you already tested this exact version.':
        '<code>skipped: already reported</code>: hai già testato esattamente questa versione.',

    // If something goes wrong
    'If something goes wrong': 'Se qualcosa va storto',
    'If something goes <em>wrong.</em>': 'Se qualcosa va <em>storto.</em>',
    'Most problems are a question Archicad asks, which the runner can\'t answer for you.':
        'La maggior parte dei problemi è una domanda di Archicad a cui il runner non può rispondere al posto tuo.',
    '<strong>Nothing seems to happen.</strong> Read the last line of the log. <em>0 marked \'needs-test\'</em> means there is nothing to test yet; you can still select a row and click <em>Test selected</em>. <em>Archicad 30 is open</em> means the tests wait until you close it.':
        '<strong>Sembra che non succeda nulla.</strong> Leggi l\'ultima riga del log. <em>0 marked \'needs-test\'</em> significa che non c\'è ancora nulla da testare; puoi comunque selezionare una riga e fare clic su <em>Test selected</em>. <em>Archicad 30 is open</em> significa che i test aspettano finché non lo chiudi.',
    "<strong>You can't see Archicad, but Task Manager shows it running.</strong> The runner starts Archicad on a desktop of its own, so it never covers your work. When Archicad stops there at a question, the runner asks whether to show it; you can also click <em>Show Archicad</em>. Answer or close it there, click <em>Back to my desktop</em>, then <em>Put my add-on back</em>. If you'd rather see Archicad all the time, click <em>Settings</em> and answer <code>n</code> to <em>Start Archicad on a desktop of its own</em>.":
        "<strong>Non vedete Archicad, ma Gestione attività lo mostra in esecuzione.</strong> Il runner avvia Archicad su un desktop tutto suo, così non copre mai il vostro lavoro. Quando Archicad si ferma lì su una domanda, il runner chiede se mostrarlo; potete anche fare clic su <em>Show Archicad</em>. Rispondete o chiudetelo lì, fate clic su <em>Back to my desktop</em> e poi su <em>Put my add-on back</em>. Se preferite vedere sempre Archicad, fate clic su <em>Settings</em> e rispondete <code>n</code> a <em>Start Archicad on a desktop of its own</em>.",
    "<strong>You closed Archicad in Task Manager.</strong> That's fine: click <em>Put my add-on back</em> afterwards, so your own Tapir loads next time.":
        "<strong>Avete chiuso Archicad in Gestione attività.</strong> Va bene: fate poi clic su <em>Put my add-on back</em>, così la prossima volta si carica il vostro Tapir.",
    "<strong>The benchmark says the project is not untitled.</strong> It only runs in a new, empty project: open Archicad, choose <em>File &gt; New</em>, and don't save it. The project's name in your language (<em>Untitled</em>, <em>Ohne Titel</em>, …) doesn't matter.":
        "<strong>Il benchmark dice che il progetto non è senza titolo.</strong> Funziona solo in un progetto nuovo e vuoto: aprite Archicad, scegliete <em>File &gt; New</em> e non salvatelo. Il nome del progetto nella vostra lingua (<em>Untitled</em>, <em>Ohne Titel</em>, …) non conta.",
    '<strong>Archicad asks a question when the runner starts it</strong>, for example <em>Project Recovery</em> after a crash, or a licence message. Answer it yourself, close Archicad, then click <em>Put my add-on back</em>.':
        '<strong>Archicad fa una domanda quando il runner lo avvia</strong>, per esempio <em>Project Recovery</em> dopo un crash, o un messaggio sulla licenza. Rispondi tu, chiudi Archicad, poi fai clic su <em>Put my add-on back</em>.',
    '<strong>The log says "did not quit" or "stopped".</strong> Close Archicad yourself without saving the untitled project, then click <em>Put my add-on back</em>.':
        '<strong>Il log dice "did not quit" o "stopped".</strong> Chiudi tu Archicad senza salvare il progetto senza titolo, poi fai clic su <em>Put my add-on back</em>.',
    '<strong>Archicad crashed.</strong> Send the crash report if you like, then click <em>Put my add-on back</em>. The result on GitHub notes the crash.':
        '<strong>Archicad è andato in crash.</strong> Invia il report del crash, se vuoi, poi fai clic su <em>Put my add-on back</em>. Il risultato su GitHub segnala il crash.',
    '<strong>Your own Tapir is missing in Archicad.</strong> Close Archicad and click <em>Put my add-on back</em>. This always works, even after a power cut.':
        '<strong>Il tuo Tapir non c\'è più in Archicad.</strong> Chiudi Archicad e fai clic su <em>Put my add-on back</em>. Funziona sempre, anche dopo un\'interruzione di corrente.',
    '<strong>"GitHub\'s request limit is used up" or "no GitHub token".</strong> Click <em>Settings</em> and paste a new token: tokens expire after the time you chose.':
        '<strong>"GitHub\'s request limit is used up" o "no GitHub token".</strong> Fai clic su <em>Settings</em> e incolla un nuovo token: i token scadono dopo il periodo che hai scelto.',
    '<strong>The black window closes at once or says Python was not found.</strong> Do step 1 again with <em>Add python.exe to PATH</em> ticked.':
        '<strong>La finestra nera si chiude subito o dice che Python non è stato trovato.</strong> Ripeti il passo 1 con <em>Add python.exe to PATH</em> spuntato.',

    // Update or remove it
    'Update or remove it': 'Aggiornare o rimuovere',
    'Updating': 'Aggiornare',
    'When the runner on GitHub is newer than yours, the runner says so in its log when it starts. Download it again (step 2) and extract it over the old folder. Your answers and your token are kept.':
        'Quando il runner su GitHub è più recente del tuo, il runner lo dice nel suo log all\'avvio. Scaricalo di nuovo (passo 2) ed estrailo sopra la vecchia cartella. Le tue risposte e il tuo token restano.',
    'Removing it': 'Rimuoverlo',
    'Close Archicad and the runner\'s window.': 'Chiudi Archicad e la finestra del runner.',
    'Open the runner\'s folder, click the address bar, type <code>cmd</code> and press Enter.':
        'Apri la cartella del runner, fai clic sulla barra degli indirizzi, scrivi <code>cmd</code> e premi Invio.',
    'Type <code>python tapir_test_runner.py uninstall</code> and press Enter. It puts your Tapir back and removes the token, the logon task and the runner\'s files.':
        'Scrivi <code>python tapir_test_runner.py uninstall</code> e premi Invio. Rimette a posto il tuo Tapir e rimuove il token, l\'attività di accesso e i file del runner.',
    'Delete the folder, and delete the token on <a href="https://github.com/settings/tokens">GitHub</a>.':
        'Elimina la cartella, ed elimina il token su <a href="https://github.com/settings/tokens">GitHub</a>.',


    // On a Mac
    'Windows 10 or 11, or a Mac (see <a href="#mac">On a Mac</a>).':
        'Windows 10 o 11, oppure un Mac (vedi <a href="#mac">Su un Mac</a>).',
    'On a Mac':
        'Su un Mac',
    'Set it up on a <em>Mac.</em>':
        'Installarlo su un <em>Mac.</em>',
    'The same three steps, with a Mac\'s own clicks. The Mac runner is newer than the Windows one, so tell us on Discord when something doesn\'t work.':
        'Gli stessi tre passi, con i clic di un Mac. Il runner per Mac è più recente di quello per Windows: diccelo su Discord se qualcosa non funziona.',
    'Go to <a href="https://www.python.org/downloads/macos/">python.org</a>, click the top <em>Download Python 3.x</em> button, open the downloaded file and click through the installer.':
        'Vai su <a href="https://www.python.org/downloads/macos/">python.org</a>, fai clic sul pulsante <em>Download Python 3.x</em> in alto, apri il file scaricato e segui l’installer.',
    'Then open the <em>Python 3.x</em> folder in <em>Applications</em> and double-click <code>Install Certificates.command</code>. Without it, the runner can\'t reach GitHub.':
        'Poi apri la cartella <em>Python 3.x</em> in <em>Applications</em> (<em>Applicazioni</em>) e fai doppio clic su <code>Install Certificates.command</code>. Senza questo, il runner non raggiunge GitHub.',
    'Already have Python 3.10 or newer from python.org? Skip this step. Homebrew\'s Python works too, after <code>brew install python-tk</code>.':
        'Hai già Python 3.10 o successivo da python.org? Salta questo passo. Funziona anche il Python di Homebrew, dopo <code>brew install python-tk</code>.',
    'Download the runner. Safari unpacks it in your <em>Downloads</em> folder; with another browser, double-click the ZIP. Move the folder to a place you will find again, for example <em>Documents</em>.':
        'Scarica il runner. Safari lo decomprime nella cartella <em>Downloads</em> (<em>Download</em>); con un altro browser, fai doppio clic sullo ZIP. Sposta la cartella in un posto che ritroverai, per esempio <em>Documents</em> (<em>Documenti</em>).',
    'Right-click <code>Start Tapir Test Runner.command</code> in that folder, choose <em>Open</em>, then <em>Open</em> again. macOS asks this once for a file downloaded from the internet.':
        'Fai clic destro su <code>Start Tapir Test Runner.command</code> in quella cartella, scegli <em>Open</em> (<em>Apri</em>), poi di nuovo <em>Open</em>. macOS lo chiede una volta per un file scaricato da internet.',
    'If macOS only offers <em>Done</em> or <em>Move to Trash</em>, open <em>System Settings &gt; Privacy &amp; Security</em>, scroll down and click <em>Open Anyway</em>.':
        'Se macOS offre solo <em>Done</em> o <em>Move to Trash</em>, apri <em>System Settings &gt; Privacy &amp; Security</em> (<em>Impostazioni di Sistema &gt; Privacy e sicurezza</em>), scorri in basso e fai clic su <em>Open Anyway</em> (<em>Apri comunque</em>).',
    'A Terminal window asks the same questions as on Windows. Paste the token with Command-V, and the question about starting with Windows asks about logging in to your Mac instead.':
        'Una finestra di Terminale fa le stesse domande che su Windows. Incolla il token con Comando-V; la domanda sull’avvio con Windows qui riguarda l’accesso al tuo Mac.',
    'Then the runner\'s window opens. From now on, double-clicking <code>Start Tapir Test Runner.command</code> opens it directly.':
        'Poi si apre la finestra del runner. D’ora in poi, un doppio clic su <code>Start Tapir Test Runner.command</code> la apre direttamente.',
    'What is different on a Mac':
        'Cosa cambia su un Mac',
    '<strong>Archicad opens in front of your work</strong> while it tests. A Mac has no separate desktop for it, so there is no <em>Show Archicad</em> button.':
        '<strong>Archicad si apre davanti al tuo lavoro</strong> mentre testa. Un Mac non ha una scrivania separata per lui, quindi non c’è il pulsante <em>Show Archicad</em>.',
    '<strong>The first time, macOS asks whether Terminal may control System Events.</strong> Click <em>OK</em>: the runner needs it to bring Archicad to the front. If you clicked <em>Don\'t Allow</em>, turn it on in <em>System Settings &gt; Privacy &amp; Security &gt; Automation</em>.':
        '<strong>La prima volta, macOS chiede se Terminale può controllare System Events.</strong> Fai clic su <em>OK</em>: il runner ne ha bisogno per portare Archicad in primo piano. Se hai fatto clic su <em>Don\'t Allow</em>, attivalo in <em>System Settings &gt; Privacy &amp; Security &gt; Automation</em>.',
    '<strong>The runner can\'t see Archicad\'s questions on a Mac yet.</strong> If Archicad stops at one while it starts, answer it yourself; otherwise the runner gives up after 5 minutes.':
        '<strong>Su un Mac il runner non vede ancora le domande di Archicad.</strong> Se Archicad si ferma su una all’avvio, rispondi tu; altrimenti il runner rinuncia dopo 5 minuti.',
    'Removing it from a Mac':
        'Rimuoverlo da un Mac',
    'Open Terminal, type <code>cd</code> and a space, drag the runner\'s folder into the window and press Return.':
        'Apri Terminale, scrivi <code>cd</code> e uno spazio, trascina la cartella del runner nella finestra e premi Invio.',
    'Type <code>python3 tapir_test_runner.py uninstall</code> and press Return. It puts your Tapir back and removes the token from your keychain, the login item and the runner\'s files.':
        'Scrivi <code>python3 tapir_test_runner.py uninstall</code> e premi Invio. Rimette il tuo Tapir e rimuove il token dal portachiavi, l’elemento di login e i file del runner.',

    // Next step
    'Next step': 'Passo successivo',
    'Questions?': 'Domande?',
    'Ask on Discord': 'Chiedi su Discord',
    'Testers, developers and the maintainers answer there. Or open an issue on GitHub.':
        'Lì rispondono tester, sviluppatori e maintainer. Oppure apri una issue su GitHub.',
    'Join Discord': 'Entra su Discord',
    'See what needs testing': 'Guarda cosa c\'è da testare'
});
