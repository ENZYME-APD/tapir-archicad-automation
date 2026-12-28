/* Italiano: the Help test page (test/index.html). See ../README.md.
   Command names, file names, code, button and menu names of the runner window, and texts the runner or Windows shows stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'A change that passes goes out in the next Monday\'s release. The <a href="../roadmap/">Roadmap</a> shows what is coming, and <a href="../community/#bots">How fixes happen</a> follows a change from a report to a release.':
        'Una modifica che passa esce nella versione del lunedì successivo. La <a href="../roadmap/">Roadmap</a> mostra cosa arriva, e <a href="../community/#bots">Come nascono le correzioni</a> segue una modifica dalla segnalazione alla versione.',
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
    '<strong>Find, Label and State</strong> above the list shorten it to what you are looking for, for example what is <em>Ready to test</em>. They only change what you see: automatic testing tests the rest too. <em>Reset filters</em> shows everything again.':
        '<strong>Find, Label e State</strong>, sopra l\'elenco, lo riducono a quello che cerchi, per esempio ciò che è pronto da testare (<em>Ready to test</em>). Cambiano solo quello che vedi: il test automatico testa anche il resto. <em>Reset filters</em> mostra di nuovo tutto.',
    '<strong>Automatic testing:</strong> every 15 minutes it tests what the developers marked for testing. Tick <em>Pause automatic testing</em> to stop that. Twice a day everything marked for testing is merged into one <em>Combined test build</em>, which it tests in one go: each change gets its own result from it. Once a day it also tests the current Tapir itself with every check, so a failure that was already there is not blamed on a change.':
        '<strong>Test automatico:</strong> ogni 15 minuti testa quello che gli sviluppatori hanno segnato da testare. Spunta <em>Pause automatic testing</em> per fermarlo. Due volte al giorno tutto ciò che è segnato da testare viene unito in una <em>Combined test build</em>, che testa in una volta sola: ogni modifica ne riceve il proprio risultato. Una volta al giorno testa anche il Tapir attuale con tutti i controlli, così un errore che c\'era già non viene attribuito a una modifica.',
    '<strong>Test selected</strong> tests the rows you clicked (hold Ctrl for several); <strong>Test everything due</strong> tests what is marked, now.':
        '<strong>Test selected</strong> testa le righe su cui hai fatto clic (tieni premuto Ctrl per sceglierne più di una); <strong>Test everything due</strong> testa subito quello che è segnato.',
    '<strong>Stop now</strong> ends the running test at once: the Archicad the runner started is closed, your own Tapir is put back and nothing is posted. The line next to it shows what the test is doing and how far it is.':
        '<strong>Stop now</strong> ferma subito il test in corso: l\'Archicad avviato dal runner viene chiuso, il tuo Tapir torna al suo posto e non viene pubblicato nulla. La riga accanto mostra cosa sta facendo il test e a che punto è.',
    '<strong>Put my add-on back</strong> restores your own Tapir after a test that was interrupted.':
        '<strong>Put my add-on back</strong> rimette a posto il tuo Tapir dopo un test che si è interrotto.',
    '<strong>Try selected by hand</strong> is for changes an automatic test can\'t check, such as a new dialog or menu: their Checks column says <em>try</em>. Archicad starts where you can see it, with the change loaded, and the runner shows what to try. Try it, quit Archicad (your own Tapir is back at once), then click <em>It works</em> or <em>Something is wrong</em> and say what you saw.':
        '<strong>Try selected by hand</strong> serve per le modifiche che un test automatico non può verificare, come una nuova finestra di dialogo o un nuovo menu: nella loro colonna Checks c\'è <em>try</em>. Archicad si avvia dove lo vedi, con la modifica caricata, e il runner mostra cosa provare. Provala, chiudi Archicad (il tuo Tapir torna subito), poi fai clic su <em>It works</em> o <em>Something is wrong</em> e scrivi cosa hai visto.',
    '<strong>Try it again</strong> when a row\'s Last column starts with <em>try again</em>: the change was updated after you tried it, and a try counts only for what you tried. GitHub also mentions you on the pull request.':
        '<strong>Provala di nuovo</strong> quando la colonna Last di una riga inizia con <em>try again</em>: la modifica è stata aggiornata dopo la tua prova, e una prova conta solo per ciò che hai provato. GitHub ti menziona anche nella pull request.',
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
    '<code>tried AC30 WORKS</code> or <code>tried AC30 PROBLEM</code>: what someone found when they tried the change by hand.':
        '<code>tried AC30 WORKS</code> o <code>tried AC30 PROBLEM</code>: ciò che qualcuno ha trovato provando la modifica a mano.',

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
    '<strong>Archicad asks a question when the runner starts it</strong>, for example a licence message, or that it can\'t read the template. The runner closes that Archicad, puts your own Tapir back and writes the question and the template\'s file into the log. To answer it, double-click that template file, answer, and quit Archicad. <strong>After a crash</strong> Archicad keeps your unsaved work and offers to open it at its next start; declining deletes it for good. So the runner does not start an Archicad with such work waiting, and says so in a warning: start that Archicad yourself, open the recovered project and save it.':
        '<strong>Archicad fa una domanda quando il runner lo avvia</strong>, per esempio un messaggio di licenza o che non riesce a leggere il modello. Il runner chiude quell\'Archicad, rimette il tuo Tapir e scrive nel registro la domanda e il file del modello. Per rispondere, fai doppio clic su quel file di modello, rispondi e chiudi Archicad. <strong>Dopo un crash</strong> Archicad conserva il lavoro non salvato e propone di aprirlo all\'avvio successivo; rifiutare lo elimina per sempre. Perciò il runner non avvia un Archicad con un lavoro del genere in attesa e lo segnala con un avviso: avvia tu quell\'Archicad, apri il progetto recuperato e salvalo.',
    '<strong>The log says "did not quit" or "stopped".</strong> Close Archicad yourself without saving the untitled project, then click <em>Put my add-on back</em>.':
        '<strong>Il log dice "did not quit" o "stopped".</strong> Chiudi tu Archicad senza salvare il progetto senza titolo, poi fai clic su <em>Put my add-on back</em>.',
    '<strong>The log says "has no Add-On Manager settings yet".</strong> Open that Archicad, choose <em>Options &gt; Add-On Manager</em>, close it and quit Archicad. The next test finds its add-on list.':
        '<strong>Il log dice "has no Add-On Manager settings yet".</strong> Apri quell\'Archicad, scegli <em>Options &gt; Add-On Manager</em>, chiudi la finestra ed esci da Archicad. Il test successivo trova la sua lista di add-on.',
    '<strong>The runner seems stuck</strong>, for example on <em>Testing ...</em> while the time next to the progress bar stands still. Close the runner, start it again and click <em>Put my add-on back</em> if you can. Then attach <code>runner-log.txt</code> and any <code>hang-….txt</code> from <code>%LOCALAPPDATA%\\TapirRunner</code> (on a Mac <code>~/.local/share/TapirRunner</code>) to your report: they say what the runner was doing.':
        '<strong>Il runner sembra bloccato</strong>, per esempio su <em>Testing ...</em> mentre il tempo accanto alla barra di avanzamento resta fermo. Chiudi il runner, riaprilo e fai clic su <em>Put my add-on back</em> se puoi. Poi allega <code>runner-log.txt</code> e ogni <code>hang-….txt</code> da <code>%LOCALAPPDATA%\\TapirRunner</code> (su Mac <code>~/.local/share/TapirRunner</code>) alla tua segnalazione: dicono cosa stava facendo il runner.',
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
    'The runner keeps itself up to date: when the runner on GitHub is newer than yours, it updates itself between two tests and starts again. Your answers and your token are kept. An older runner cannot do this yet: download it again once (step 2) and extract it over the old folder.':
        'Il runner si tiene aggiornato da solo: quando il runner su GitHub è più recente del tuo, si aggiorna tra due test e riparte. Le tue risposte e il tuo token restano. Un runner più vecchio non lo fa ancora: scaricalo di nuovo una volta (passo 2) ed estrailo sopra la vecchia cartella.',
    'Removing it': 'Rimuoverlo',
    'Close Archicad and the runner\'s window.': 'Chiudi Archicad e la finestra del runner.',
    'Open the runner\'s folder, click the address bar, type <code>cmd</code> and press Enter.':
        'Apri la cartella del runner, fai clic sulla barra degli indirizzi, scrivi <code>cmd</code> e premi Invio.',
    'Type <code>python tapir_test_runner.py uninstall</code> and press Enter. It puts your Tapir back and removes the token, the logon task and the runner\'s files.':
        'Scrivi <code>python tapir_test_runner.py uninstall</code> e premi Invio. Rimette a posto il tuo Tapir e rimuove il token, l\'attività di accesso e i file del runner.',
    'Delete the folder, and delete the token on <a href="https://github.com/settings/tokens">GitHub</a>.':
        'Elimina la cartella, ed elimina il token su <a href="https://github.com/settings/tokens">GitHub</a>.',

    '<strong>On a Mac:</strong> right-click <code>Start Tapir Test Runner.command</code> and choose <em>Open</em>, then <em>Open</em> again: macOS asks this once for a file downloaded from the internet. It needs Python 3.10 or newer from python.org, which comes with the window toolkit; if it is missing, the download page opens. The questions are the same, and the last ones offer to open the runner when you log in to macOS.':
        '<strong>Su un Mac:</strong> fai clic con il tasto destro su <code>Start Tapir Test Runner.command</code> e scegli <em>Open</em>, poi di nuovo <em>Open</em>: macOS lo chiede una volta per un file scaricato da internet. Serve Python 3.10 o successivo da python.org, che include il toolkit delle finestre; se manca, si apre la pagina di download. Le domande sono le stesse, e le ultime propongono di aprire il runner all\'accesso a macOS.',

    // Next step
    'Next step': 'Passo successivo',
    'Questions?': 'Domande?',
    'Ask on Discord': 'Chiedi su Discord',
    'Testers, developers and the maintainers answer there. Or open an issue on GitHub.':
        'Lì rispondono tester, sviluppatori e maintainer. Oppure apri una issue su GitHub.',
    'Join Discord': 'Entra su Discord',
    'See what needs testing': 'Guarda cosa c\'è da testare',

    // The drawn setup questions and the desktop of its own
    '<strong>A desktop of its own (Windows):</strong> press Enter. Archicad then tests on a desktop of its own, so it never takes the focus or covers your work.':
        '<strong>Un desktop a parte (Windows):</strong> premi Invio. Archicad prova allora su un desktop a parte, così non prende mai il focus né copre il tuo lavoro.',
    '<strong>The setup questions.</strong> <b>⏎</b> is Enter, which takes the suggestion in square brackets; type <code>y</code> only where you want something else.':
        '<strong>Le domande della configurazione.</strong> <b>⏎</b> è Invio, che accetta il suggerimento tra parentesi quadre; scrivi <code>y</code> solo dove vuoi altro.',
    'What the setup window looks like': 'Come appare la finestra di configurazione',

    // The runner works on macOS too
    'Windows 10 or 11, or macOS.': 'Windows 10 o 11, oppure macOS.',
    // Drawings
    'Where to look first':
        'Dove guardare prima',
    '<strong>The log says what is wrong.</strong> Its last lines name the problem and the button that fixes it, most often <em>Put my add-on back</em>.':
        '<strong>Il log dice cosa non va.</strong> Le sue ultime righe indicano il problema e il pulsante che lo risolve, quasi sempre <em>Put my add-on back</em>.',
    '<strong>On the runner\'s own desktop.</strong> <em>Show Archicad</em> takes you there to answer Archicad\'s question; this window takes you back.':
        '<strong>Sul desktop del runner.</strong> <em>Show Archicad</em> ti porta lì per rispondere alla domanda di Archicad; questa finestra ti riporta indietro.',
    // Links to How Tapir works (dev/), the page for developers
    'Where your test fits, from a pull request to its release, is on <a href="../dev/#pr">How Tapir works</a>.':
        'Dove si colloca il tuo test, da una pull request al suo rilascio, è su <a href="../dev/#pr">Come funziona Tapir</a>.',
});
