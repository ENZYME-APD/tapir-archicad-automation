/* Italiano: the Get started page (start/index.html). See ../README.md.
   The menu, palette and button names of Archicad and Tapir stay English, as the add-on shows them. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Automate Archicad with Python – get started | Tapir': 'Automatizza Archicad con Python – inizia | Tapir',
    'Install Tapir, run a script from the Tapir palette in Archicad, add more scripts, write a first Python script and install the Grasshopper plugin.':
        'Installa Tapir, esegui uno script dalla palette di Tapir in Archicad, aggiungi altri script, scrivi un primo script Python e installa il plugin per Grasshopper.',
    '<a href="../">Tapir</a> / Get started': '<a href="../">Tapir</a> / Inizia',
    'Get <em>started.</em>': 'Per <em>iniziare.</em>',
    'From download to your first script in about ten minutes. Steps 1 to 4 need no programming; step 3 has you paste a few lines into a settings file.':
        'Dal download al tuo primo script in circa dieci minuti. I passi da 1 a 4 non richiedono programmazione; al passo 3 incolli alcune righe in un file di impostazioni.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tutorials</strong> Prefer watching? The <a href="../tutorials/">Tapir video tutorials</a> walk through installing Tapir and using it. Written tutorials, step by step: <a href="../tutorials/export-properties-to-excel/">properties to Excel</a>, <a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>, <a href="../tutorials/batch-rename-views/">renaming views</a>, <a href="../tutorials/number-doors-and-windows-by-zone/">numbering doors and windows</a> and <a href="../tutorials/first-python-script/">your first Python script</a>.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tutorial</strong> Preferisci guardare? I <a href="../tutorials/">video tutorial di Tapir</a> (in inglese) mostrano come installare Tapir e usarlo. Tutorial scritti (in inglese), passo dopo passo: <a href="../tutorials/export-properties-to-excel/">proprietà in Excel</a>, <a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>, <a href="../tutorials/batch-rename-views/">rinominare le viste</a>, <a href="../tutorials/number-doors-and-windows-by-zone/">numerare porte e finestre</a> e <a href="../tutorials/first-python-script/">il tuo primo script Python</a>.',
    'Steps': 'Passaggi',

    // 1. Install
    'Install Tapir': 'Installa Tapir',
    '<strong>With the installer (recommended).</strong> It finds every Archicad version on the computer and installs the matching add-on into each, so Archicad loads it on its next start.':
        '<strong>Con l\'installer (consigliato).</strong> Trova ogni versione di Archicad sul computer e installa in ciascuna l\'add-on corrispondente, così Archicad lo carica al prossimo avvio.',
    'Download <span class="os">Windows</span>': 'Scarica <span class="os">Windows</span>',
    'Download <span class="os">macOS</span>': 'Scarica <span class="os">macOS</span>',
    'Tapir works with Archicad <span data-live-value="archicad-range"></span>, on Windows and macOS.':
        'Tapir funziona con Archicad <span data-live-value="archicad-range"></span>, su Windows e macOS.',
    '<strong>macOS:</strong> unzip the download and open the app.':
        '<strong>macOS:</strong> decomprimi il file scaricato e apri l\'app.',
    '<strong>Prefer to install by hand?</strong> Download the <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> or <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> file for your Archicad version from the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">latest release</a>, then in Archicad: <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, browse to the file and click <em>OK</em>.':
        '<strong>Preferisci installare a mano?</strong> Scarica il file <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> o <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> per la tua versione di Archicad dall\'<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">ultima release</a>, poi in Archicad: <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, scegli il file e fai clic su <em>OK</em>.',
    'Tapir keeps itself up to date: it tells you when a new version is out and installs it for you.':
        'Tapir si aggiorna da solo: ti avvisa quando esce una nuova versione e la installa per te.',
    'Uninstall or remove Tapir': 'Disinstallare o rimuovere Tapir',
    'Close Archicad, run the installer again, select the Archicad versions and click <em>Uninstall</em>. If Tapir was installed for all users of the computer, choose that option first (it needs administrator rights).':
        'Chiudi Archicad, esegui di nuovo l\'installer, seleziona le versioni di Archicad e fai clic su <em>Disinstalla</em>. Se Tapir è stato installato per tutti gli utenti del computer, scegli prima quell\'opzione (servono diritti di amministratore).',
    'Added by hand? In Archicad, open <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, select the Tapir add-on, click <em>Remove</em> and restart Archicad. Then delete the add-on file if you no longer need it.':
        'Aggiunto a mano? In Archicad apri <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, seleziona l\'add-on Tapir, fai clic su <em>Remove</em> e riavvia Archicad. Poi elimina il file dell\'add-on se non ti serve più.',

    // 2. Run a script
    'Run your first script': 'Esegui il tuo primo script',
    'Tapir runs the scripts with <a href="https://docs.astral.sh/uv/">uv</a>, which brings the Python and the packages each script needs. If uv is not installed yet, Tapir offers to install it the first time you run a script.':
        'Tapir esegue gli script con <a href="https://docs.astral.sh/uv/">uv</a>, che porta il Python e i pacchetti di cui ogni script ha bisogno. Se uv non è ancora installato, Tapir propone di installarlo la prima volta che esegui uno script.',

    // 3. An AI assistant
    'Connect an AI assistant': 'Collega un assistente IA',
    'Claude, Antigravity, Codex or a local model in LM Studio or Ollama can read and change your project through Tapir while you chat: you ask in plain words, and it sends the Tapir commands. It connects through the Tapir MCP server, which runs with uv, the tool from step 2: run a script once first, so that uv is installed.':
        'Claude, Antigravity, Codex o un modello locale in LM Studio o Ollama possono leggere e modificare il tuo progetto tramite Tapir mentre chatti: chiedi con parole semplici, e l\'assistente invia i comandi di Tapir. Si collega tramite il server MCP di Tapir, che gira con uv, lo strumento del passo 2: esegui prima uno script una volta, così uv è installato.',
    'For <strong>Claude Desktop</strong>: open <em>Settings &gt; Developer</em>, click <em>Edit Config</em>, paste this into <span class="mono">claude_desktop_config.json</span> and save. Then quit Claude completely (closing its window is not enough) and open it again.':
        'Per <strong>Claude Desktop</strong>: apri <em>Settings &gt; Developer</em>, fai clic su <em>Edit Config</em>, incolla questo in <span class="mono">claude_desktop_config.json</span> e salva. Poi chiudi del tutto Claude (chiuderne la finestra non basta) e riaprilo.',
    'If the file already lists other servers, keep them: add only the <span class="mono">ArchicadTapir</span> entry inside <span class="mono">mcpServers</span>, with a comma after the entry before it.':
        'Se il file elenca già altri server, tienili: aggiungi solo la voce <span class="mono">ArchicadTapir</span> dentro <span class="mono">mcpServers</span>, con una virgola dopo la voce precedente.',
    'With a project open in Archicad, ask it: "What Archicad projects do I have open?" An AI assistant can change the model too, so try changes on a copy of your project first.':
        'Con un progetto aperto in Archicad, chiedigli: «Quali progetti Archicad ho aperti?» Un assistente IA può anche modificare il modello, quindi prova le modifiche prima su una copia del progetto.',
    '<a href="../ai/#mcp-servers">The full setup for Claude, Antigravity, Codex and local models, and what to do when it does not work</a>':
        '<a href="../ai/#mcp-servers">La configurazione completa per Claude, Antigravity, Codex e i modelli locali, e cosa fare se non funziona</a>',

    // 4. More scripts
    'Add more scripts': 'Aggiungi altri script',
    '<code>path</code> is the folder (on macOS for example <code>/Users/me/Documents/Tapir scripts</code>). In JSON, a Windows path\'s backslashes are doubled.':
        '<code>path</code> è la cartella (su macOS per esempio <code>/Users/me/Documents/Tapir scripts</code>). In JSON, le barre rovesciate di un percorso Windows vanno raddoppiate.',
    '<code>displayName</code> is the name the palette shows for the folder\'s scripts; without it, the folder\'s name is used.':
        '<code>displayName</code> è il nome che la palette mostra per gli script della cartella; se manca, si usa il nome della cartella.',
    'Optionally, <code>includePattern</code> and <code>excludePattern</code> are regular expressions that choose which files of the folder the palette lists.':
        'Facoltativamente, <code>includePattern</code> ed <code>excludePattern</code> sono espressioni regolari che scelgono quali file della cartella la palette elenca.',
    'The palette lists the folder\'s scripts next to the built-in ones the next time it loads its scripts.':
        'La palette elenca gli script della cartella accanto a quelli integrati la prossima volta che carica i suoi script.',
    'Many scripts use the helpers of the built-in scripts, the <code>utilities</code> and <code>aclib</code> folders. A Tapir newer than 2.0.0 gives them to every script it runs, so nothing more is needed. With Tapir 2.0.0 or older, copy those two folders from <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">builtin-scripts</a> next to the script.':
        'Molti script usano le funzioni di supporto degli script integrati, le cartelle <code>utilities</code> e <code>aclib</code>. Un Tapir più recente della 2.0.0 le fornisce a ogni script che esegue, quindi non serve altro. Con Tapir 2.0.0 o precedente, copia quelle due cartelle da <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">builtin-scripts</a> accanto allo script.',

    // 5. Python
    'Write a script of your own': 'Scrivi un tuo script',
    'Save this as <code>CountWalls.py</code> in the folder <code>Documents/Tapir/custom-scripts</code> (make the folder if it is not there yet). In Archicad, choose <em>Tapir Palette</em> from the <em>Tapir</em> menu, then <em>Reload scripts...</em> at the bottom of its script list, pick <em>CountWalls</em> and click <em>Run Script</em>. What it prints appears in Archicad\'s Session Report window.':
        'Salva questo come <code>CountWalls.py</code> nella cartella <code>Documents/Tapir/custom-scripts</code> (crea la cartella se non c\'è ancora). In Archicad, scegli <em>Tapir Palette</em> dal menu <em>Tapir</em>, poi <em>Reload scripts...</em> in fondo al suo elenco di script, seleziona <em>CountWalls</em> e fai clic su <em>Run Script</em>. Ciò che stampa compare nella finestra Session Report di Archicad.',
    'The script uses <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>, Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers. The palette runs the script with uv, which installs Python and the package for you on the first run. The <a href="../tutorials/first-python-script/">first Python script tutorial</a> explains every line and what to do when it does not work.':
        'Lo script usa <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>, il client Python ufficiale di Tapir: un metodo per ogni comando Tapir e ufficiale, parametri controllati prima dell\'invio e risposte tipizzate. La palette esegue lo script con uv, che installa Python e il pacchetto per te alla prima esecuzione. Il <a href="../tutorials/first-python-script/">tutorial sul primo script Python</a> spiega ogni riga e cosa fare quando non funziona.',
    '<strong>Without any package</strong>, for another language or to see what goes over the wire: Archicad answers JSON commands on <code>http://127.0.0.1:19723</code> while a project is open (with several Archicads open, the next ones use 19724, 19725 and so on). Tapir\'s commands are called through Archicad\'s <code>API.ExecuteAddOnCommand</code> command, in the <code>TapirCommand</code> namespace. Python\'s standard library is enough:':
        '<strong>Senza alcun pacchetto</strong>, per un altro linguaggio o per vedere cosa viene inviato: Archicad risponde ai comandi JSON su <code>http://127.0.0.1:19723</code> mentre un progetto è aperto (con più Archicad aperti, i successivi usano 19724, 19725 e così via). I comandi di Tapir si chiamano tramite il comando <code>API.ExecuteAddOnCommand</code> di Archicad, nel namespace <code>TapirCommand</code>. Basta la libreria standard di Python:',
    'Graphisoft\'s <a href="https://pypi.org/project/archicad/"><code>archicad</code> package</a> sends the same commands and finds the port by itself, if you prefer it. Save your script in the <a href="#marketplace">custom-scripts folder</a> to run it from the Tapir palette.':
        'Il <a href="https://pypi.org/project/archicad/">pacchetto <code>archicad</code></a> di Graphisoft invia gli stessi comandi e trova la porta da solo, se lo preferisci. Salva il tuo script nella <a href="#marketplace">cartella custom-scripts</a> per eseguirlo dalla palette di Tapir.',
    '<a href="../archicad-addon/">All commands, with schemas and examples</a>':
        '<a href="../archicad-addon/">Tutti i comandi, con schemi ed esempi</a>',

    // 6. Grasshopper
    'Use it from Grasshopper': 'Usalo da Grasshopper',
    'In Rhino, open the Package Manager (the <code>PackageManager</code> command, or <em>Tools &gt; Package Manager</em>), search for <span class="mono">tapir</span>, install it and restart Rhino. Its components are on the <em>Tapir</em> tab in Grasshopper and work with the Archicad that runs Tapir. Its tool components, one per Archicad tool from Walls and Slabs to Lines and Texts, read and change Archicad elements with the names you know from Archicad\'s settings dialogs.':
        'In Rhino, apri il Package Manager (il comando <code>PackageManager</code>, oppure <em>Tools &gt; Package Manager</em>), cerca <span class="mono">tapir</span>, installalo e riavvia Rhino. I suoi componenti sono nella scheda <em>Tapir</em> di Grasshopper e lavorano con l\'Archicad in cui gira Tapir. I componenti strumento, uno per ogni strumento di Archicad, da Walls e Slabs a Lines e Texts, leggono e modificano gli elementi di Archicad con i nomi che conosci dalle finestre di impostazione di Archicad.',
    '<a href="../grasshopper/">The Grasshopper guide</a>': '<a href="../grasshopper/">La guida a Grasshopper</a>',

    // Next step
    'Next step': 'Prossimo passo',
    'Find a script': 'Trova uno script',
    'Scripts shared by architects, checked and adapted for any office.':
        'Script condivisi da architetti, verificati e adattati per qualsiasi studio.',
    'Browse scripts': 'Sfoglia gli script',
    'The command reference': 'La guida di riferimento dei comandi',
    'Every Tapir command with its parameters, its response and a Python example.':
        'Ogni comando di Tapir con i suoi parametri, la sua risposta e un esempio Python.',
    'Open the reference': 'Apri il riferimento',
    'Stuck?': 'Bloccato?',
    'Ask on Discord': 'Chiedi su Discord',
    'Architects, developers and the maintainers answer there. Or open an issue on GitHub.':
        'Lì rispondono architetti, sviluppatori e i maintainer. Oppure apri una issue su GitHub.',
    'Join Discord': 'Entra su Discord',

    // Drawn Archicad screens, the Script Manager and the folded setup text
    'Tapir adds a <em>Tapir</em> menu to Archicad, with the <em>Tapir Palette</em>: a small bar with a list of scripts and a button that runs the one you pick. The built-in scripts are there from the start. Try <em>ProjectHealthCheck.py</em>: it lists elements without an ID, zones with the same number, unclassified elements and more, and changes the model only when you ask it to create Issues.':
        'Tapir aggiunge ad Archicad un menu <em>Tapir</em>, con la <em>Tapir Palette</em>: una piccola barra con un elenco di script e un pulsante che esegue quello che scegli. Gli script integrati ci sono fin dall\'inizio. Prova <em>ProjectHealthCheck.py</em>: elenca gli elementi senza ID, le zone con lo stesso numero, gli elementi non classificati e altro, e modifica il modello solo se gli chiedi di creare Issues.',
    'What this step looks like in Archicad':
        'Come appare questo passaggio in Archicad',
    '<strong>Open the palette.</strong> In Archicad\'s menu bar, choose <em>Tapir &gt; Tapir Palette</em>.':
        '<strong>Apri la palette.</strong> Nella barra dei menu di Archicad, scegli <em>Tapir &gt; Tapir Palette</em>.',
    '<strong>Pick a script, run it.</strong> Choose <em>ProjectHealthCheck.py</em> in the palette\'s list, then click the triangle, <em>Run Script</em>.':
        '<strong>Scegli uno script ed eseguilo.</strong> Scegli <em>ProjectHealthCheck.py</em> nell\'elenco della palette, poi fai clic sul triangolo, <em>Run Script</em>.',
    '<strong>See what it found.</strong> The script opens its own window: press <em>Run checks</em>, then click a finding to see it highlighted in the model.':
        '<strong>Guarda cosa ha trovato.</strong> Lo script apre una sua finestra: premi <em>Run checks</em>, poi fai clic su un risultato per vederlo evidenziato nel modello.',
    '<em>Tapir &gt; Manage Script Shortcuts...</em> puts up to six scripts in the Tapir menu, as <em>Run Script Shortcut 1</em> to <em>6</em>.':
        '<em>Tapir &gt; Manage Script Shortcuts...</em> mette fino a sei script nel menu Tapir, come <em>Run Script Shortcut 1</em>–<em>6</em>.',
    'The round button at the right end of the palette, <em>Record</em>, records the commands Archicad is sent while it is on, by your scripts, Grasshopper or an AI assistant. Press it again to stop: Tapir saves them as a Python script that sends the same commands again, listed in the palette under <em>Recordings</em>. Official Archicad commands are in it when Tapir\'s scripts or its Grasshopper plugin sent them.':
        'Il pulsante rotondo all\'estremità destra della palette, <em>Record</em>, registra i comandi che Archicad riceve finché è attivo: dai vostri script, da Grasshopper o da un assistente IA. Premetelo di nuovo per fermarlo: Tapir li salva come script Python che invia di nuovo gli stessi comandi, elencato nella palette sotto <em>Recordings</em>. I comandi ufficiali di Archicad ci sono quando li hanno inviati gli script di Tapir o il suo plugin Grasshopper.',
    'Show the text to paste':
        'Mostra il testo da incollare',
    'The <a href="../scripts/">Scripts</a> page collects scripts shared by the community, each one reviewed before it is listed. Install them from Archicad: choose <em>Tapir &gt; Script Manager...</em>, open the <em>Get scripts</em> tab, pick a script and click <em>Install</em>. It then appears in the palette\'s list, under <em>Marketplace</em>.':
        'La pagina <a href="../scripts/">Script</a> raccoglie gli script condivisi dalla comunità, ognuno controllato prima di essere pubblicato. Installali da Archicad: scegli <em>Tapir &gt; Script Manager...</em>, apri la scheda <em>Get scripts</em>, scegli uno script e fai clic su <em>Install</em>. Poi compare nell\'elenco della palette, sotto <em>Marketplace</em>.',
    'Your Tapir has no <em>Script Manager...</em> yet? It came with Tapir 2.0.1: choose <em>Check for Updates...</em> in the <em>Tapir</em> menu.':
        'Il tuo Tapir non ha ancora <em>Script Manager...</em>? È arrivato con Tapir 2.0.1: scegli <em>Check for Updates...</em> nel menu <em>Tapir</em>.',
    '<strong>Install it.</strong> In <em>Tapir &gt; Script Manager...</em>, the <em>Get scripts</em> tab lists the scripts of the Scripts page. Pick one and click <em>Install</em>.':
        '<strong>Installalo.</strong> In <em>Tapir &gt; Script Manager...</em>, la scheda <em>Get scripts</em> elenca gli script della pagina Script. Scegline uno e fai clic su <em>Install</em>.',
    '<strong>Run it from the palette.</strong> The script is in the palette\'s list, under <em>Marketplace</em>.':
        '<strong>Eseguilo dalla palette.</strong> Lo script è nell\'elenco della palette, sotto <em>Marketplace</em>.',
    'A script from somewhere else, or a folder of your own':
        'Uno script preso altrove, o una cartella tua',
    'A script you downloaded or wrote yourself: put it in the <code>Documents/Tapir/custom-scripts</code> folder in your user folder (<em>Add scripts... &gt; Open my scripts folder</em> in the Script Manager opens it), then choose <em>Reload scripts...</em> at the bottom of the palette\'s list.':
        'Uno script scaricato o scritto da te: mettilo nella cartella <code>Documents/Tapir/custom-scripts</code> della tua cartella utente (<em>Add scripts... &gt; Open my scripts folder</em> nello Script Manager la apre), poi scegli <em>Reload scripts...</em> in fondo all\'elenco della palette.',
    'A folder elsewhere, such as one your office shares: tell Tapir about it in its configuration file, <code>Documents/Tapir/config.json</code> in your user folder (Tapir writes it the first time it runs). Add the folder to its <code>localFolders</code> list, keeping the rest of the file as it is:':
        'Una cartella altrove, per esempio una condivisa dallo studio: indicala a Tapir nel suo file di configurazione, <code>Documents/Tapir/config.json</code> nella tua cartella utente (Tapir lo scrive al primo avvio). Aggiungi la cartella al suo elenco <code>localFolders</code>, lasciando il resto del file com\'è:',

    // The drawn installer and its install modes
    '<strong>Open the installer.</strong> It lists every Archicad on the computer and what Tapir each has. Leave <em>Install for me</em> chosen, tick the Archicad versions you want and click <em>Install</em>.':
        '<strong>Apri l\'installer.</strong> Elenca ogni Archicad del computer e quale Tapir ha ciascuno. Lascia scelto <em>Install for me</em>, spunta le versioni di Archicad che vuoi e fai clic su <em>Install</em>.',
    '<strong>Windows:</strong> <em>Install for me</em> needs no administrator rights. <em>Install for all users of this computer</em> puts the add-on into the Archicad folder under Program Files, which asks for them.':
        '<strong>Windows:</strong> <em>Install for me</em> non richiede diritti di amministratore. <em>Install for all users of this computer</em> mette l\'add-on nella cartella di Archicad in Program Files, e per questo li chiede.',
    'What the installer looks like': 'Come appare l\'installer',
    // What to do with each code box
    'Save as CountWalls.py in Documents/Tapir/custom-scripts': 'Salva come CountWalls.py in Documents/Tapir/custom-scripts',
    'Paste into claude_desktop_config.json': 'Incolla in claude_desktop_config.json',
    'Add to Documents/Tapir/config.json': 'Aggiungi a Documents/Tapir/config.json',
    'Save as version.py and run it with Python': 'Salva come version.py ed eseguilo con Python'
});
