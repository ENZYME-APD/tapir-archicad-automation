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
    '<strong>Windows:</strong> the installer asks for administrator rights, because it copies the add-on into the Archicad folder under Program Files.':
        '<strong>Windows:</strong> l\'installer chiede i diritti di amministratore, perché copia l\'add-on nella cartella di Archicad sotto Program Files.',
    '<strong>macOS:</strong> unzip the download and open the app.':
        '<strong>macOS:</strong> decomprimi il file scaricato e apri l\'app.',
    '<strong>Prefer to install by hand?</strong> Download the <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> or <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> file for your Archicad version from the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">latest release</a>, then in Archicad: <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, browse to the file and click <em>OK</em>.':
        '<strong>Preferisci installare a mano?</strong> Scarica il file <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> o <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> per la tua versione di Archicad dall\'<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">ultima release</a>, poi in Archicad: <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, scegli il file e fai clic su <em>OK</em>.',
    'Tapir keeps itself up to date: it tells you when a new version is out and installs it for you.':
        'Tapir si aggiorna da solo: ti avvisa quando esce una nuova versione e la installa per te.',

    // 2. Run a script
    'Run your first script': 'Esegui il tuo primo script',
    'Tapir adds a <em>Tapir</em> menu to Archicad. Choose <em>Tapir Palette</em> from it, pick a script in the palette\'s list and click <em>Run Script</em>. The built-in scripts are there from the start: try <em>ProjectHealthCheck</em>, which lists elements without an ID, zones with the same number, unclassified elements and more. It only reads the model.':
        'Tapir aggiunge ad Archicad un menu <em>Tapir</em>. Scegli <em>Tapir Palette</em>, seleziona uno script nell\'elenco della palette e fai clic su <em>Run Script</em>. Gli script integrati ci sono fin dall\'inizio: prova <em>ProjectHealthCheck</em>, che elenca gli elementi senza ID, le zone con lo stesso numero, gli elementi non classificati e altro. Legge soltanto il modello.',
    'Tapir runs the scripts with <a href="https://docs.astral.sh/uv/">uv</a>, which brings the Python and the packages each script needs. If uv is not installed yet, Tapir offers to install it the first time you run a script.':
        'Tapir esegue gli script con <a href="https://docs.astral.sh/uv/">uv</a>, che porta il Python e i pacchetti di cui ogni script ha bisogno. Se uv non è ancora installato, Tapir propone di installarlo la prima volta che esegui uno script.',
    '<em>Manage Shortcuts</em> on the palette puts up to six scripts in the Tapir menu, as <em>Run Script Shortcut 1</em> to <em>6</em>.':
        '<em>Manage Shortcuts</em> nella palette mette fino a sei script nel menu Tapir, come <em>Run Script Shortcut 1</em> fino a <em>6</em>.',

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
    'The <a href="../scripts/">Scripts</a> page collects scripts shared by the community, each one reviewed before it is listed. Install them from Archicad, with no file to edit: choose <em>Script Manager...</em> in the <em>Tapir</em> menu, pick a script on its <em>Available</em> tab and click <em>Install</em>. The palette lists the installed scripts in its <em>Marketplace</em> section, and the <em>Updates</em> tab installs their new versions.':
        'La pagina <a href="../scripts/">Script</a> raccoglie gli script condivisi dalla community, ognuno verificato prima di essere pubblicato. Installali da Archicad, senza modificare alcun file: scegli <em>Script Manager...</em> nel menu <em>Tapir</em>, scegli uno script nella scheda <em>Available</em> e fai clic su <em>Install</em>. La palette elenca gli script installati nella sua sezione <em>Marketplace</em>, e la scheda <em>Updates</em> ne installa le nuove versioni.',
    '<strong>A script you got some other way</strong>, from a colleague or written yourself: save the <code>.py</code> file in the folder <code>Documents/Tapir/custom-scripts</code> (the Script Manager\'s <em>Scripts folder</em> button opens it) and choose <em>Reload scripts...</em>. The palette lists every Python script in that folder.':
        '<strong>Uno script avuto in altro modo</strong>, da un collega o scritto da te: salva il file <code>.py</code> nella cartella <code>Documents/Tapir/custom-scripts</code> (il pulsante <em>Scripts folder</em> dello Script Manager la apre) e scegli <em>Reload scripts...</em>. La palette elenca ogni script Python di quella cartella.',
    'Your Tapir has no <em>Script Manager...</em> yet? It came with Tapir 2.0.1: choose <em>Check for Updates...</em> in the <em>Tapir</em> menu.':
        'Il tuo Tapir non ha ancora <em>Script Manager...</em>? È arrivato con Tapir 2.0.1: scegli <em>Check for Updates...</em> nel menu <em>Tapir</em>.',

    // 5. Python
    'Write a script of your own': 'Scrivi un tuo script',
    'Archicad answers JSON commands on <code>http://127.0.0.1:19723</code> while a project is open (with several Archicads open, the next ones use 19724, 19725 and so on). Tapir\'s commands are called through Archicad\'s <code>API.ExecuteAddOnCommand</code> command, in the <code>TapirCommand</code> namespace. Python\'s standard library is enough; there are no packages to install.':
        'Archicad risponde ai comandi JSON su <code>http://127.0.0.1:19723</code> mentre un progetto è aperto (con più Archicad aperti, i successivi usano 19724, 19725 e così via). I comandi di Tapir si chiamano tramite il comando <code>API.ExecuteAddOnCommand</code> di Archicad, nel namespace <code>TapirCommand</code>. Basta la libreria standard di Python; non ci sono pacchetti da installare.',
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

    // The official Python client for Tapir (multiconn_archicad)
    'For bigger scripts, use <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>, Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers. Start with its <a href="https://szamosimate.github.io/multiconn_archicad/getting-started/quickstart/">getting started page</a>: a short script that counts the walls of the open project. The <a href="../tutorials/first-python-script/">first Python script tutorial</a> runs it from the Tapir palette.':
        'Per script più grandi, usa <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>, il client Python ufficiale di Tapir: un metodo per ogni comando Tapir e ufficiale, parametri controllati prima dell\'invio e risposte tipizzate. Inizia dalla sua <a href="https://szamosimate.github.io/multiconn_archicad/getting-started/quickstart/">pagina per iniziare</a>: un breve script che conta i muri del progetto aperto. Il <a href="../tutorials/first-python-script/">tutorial sul primo script Python</a> lo esegue dalla palette di Tapir.'
});
