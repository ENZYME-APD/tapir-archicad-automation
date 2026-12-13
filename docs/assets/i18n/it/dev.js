/* Italiano: the How Tapir works page (dev/index.html). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'How Tapir works: Archicad, the add-on, MCP, Python and Grasshopper | Tapir':
        'Come funziona Tapir: Archicad, l\'add-on, MCP, Python e Grasshopper | Tapir',
    'How the pieces of Tapir fit together: the add-on inside Archicad, the MCP server, the Python client multiconn_archicad and the Grasshopper plugin all use one JSON port. With a map of the repository, for developers.':
        'Come si incastrano i pezzi di Tapir: l\'add-on dentro Archicad, il server MCP, il client Python multiconn_archicad e il plugin Grasshopper usano tutti la stessa porta JSON. Con una mappa del repository, per gli sviluppatori.',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / How Tapir works':
        '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Come funziona Tapir',
    'How Tapir <em>works.</em>': 'Come funziona <em>Tapir.</em>',
    'An AI assistant, a Python script and Grasshopper all send the same JSON message to Archicad on port 19723, where the Tapir Add-On answers more than 800 commands. This page shows how the pieces connect, where each one lives in the code, how to build your own and what happens to your pull request.':
        'Un assistente IA, uno script Python e Grasshopper inviano tutti lo stesso messaggio JSON ad Archicad sulla porta 19723, dove l\'Add-On Tapir risponde a oltre 800 comandi. Questa pagina mostra come si collegano i pezzi, dove si trova ciascuno nel codice, come compilare la tua versione e cosa succede alla tua pull request.',

    // The map
    'Three ways in, <em>one door.</em>': 'Tre vie d\'accesso, <em>una sola porta.</em>',
    '<strong>AI assistant</strong><span>Claude, Codex, Cursor, a local model</span>':
        '<strong>Assistente IA</strong><span>Claude, Codex, Cursor, un modello locale</span>',
    '<strong>Tapir MCP server</strong><span>Started by the AI app with uvx, built on multiconn_archicad</span>':
        '<strong>Server MCP di Tapir</strong><span>Avviato dall\'app di IA con uvx, basato su multiconn_archicad</span>',
    '<strong>Grasshopper</strong><span>In Rhino, with the tapir plugin</span>':
        '<strong>Grasshopper</strong><span>In Rhino, con il plugin tapir</span>',
    'JSON over HTTP, from C#': 'JSON su HTTP, da C#',
    '<strong>Python script</strong><span>Yours, built-in or from the Script Manager</span>':
        '<strong>Script Python</strong><span>Tuo, incluso o dallo Script Manager</span>',
    '<strong>multiconn_<wbr>archicad</strong><span>The official Python client (or plain JSON)</span>':
        '<strong>multiconn_<wbr>archicad</strong><span>Il client Python ufficiale (o JSON semplice)</span>',
    '<strong>Official commands</strong><span>Built into Archicad by Graphisoft</span>':
        '<strong>Comandi ufficiali</strong><span>Integrati in Archicad da Graphisoft</span>',
    '<strong>Tapir Add-On</strong><span>C++, 800+ commands in the namespace TapirCommand</span>':
        '<strong>Add-On Tapir</strong><span>C++, oltre 800 comandi nel namespace TapirCommand</span>',
    'calls': 'chiama',
    '<strong>Archicad API</strong><span>The C++ DevKit</span>':
        '<strong>API di Archicad</strong><span>Il DevKit C++</span>',
    'reads and writes': 'legge e scrive',
    '<strong>Your open project</strong><span>Walls, doors, properties, views, layouts</span>':
        '<strong>Il tuo progetto aperto</strong><span>Muri, porte, proprietà, viste, layout</span>',
    'Archicad runs the official commands itself, and hands every <code>API.ExecuteAddOnCommand</code> request whose namespace is <code>TapirCommand</code> to the Tapir Add-On. The Tapir palette, which the add-on adds to Archicad, runs Python scripts with uv, and they reach Archicad through the same port.':
        'Archicad esegue da sé i comandi ufficiali, e passa all\'Add-On Tapir ogni richiesta <code>API.ExecuteAddOnCommand</code> il cui namespace è <code>TapirCommand</code>. La palette di Tapir, che l\'add-on aggiunge ad Archicad, esegue script Python con uv, e questi raggiungono Archicad dalla stessa porta.',
    'An AI assistant through the Tapir MCP server, Grasshopper, and a Python script through multiconn_archicad all send JSON over HTTP to Archicad on port 19723. Archicad runs official commands on the open project itself, and hands Tapir commands to the Tapir Add-On, which reads and writes the project through Archicad\'s C++ API.':
        'Un assistente IA tramite il server MCP di Tapir, Grasshopper e uno script Python tramite multiconn_archicad inviano tutti JSON su HTTP ad Archicad sulla porta 19723. Archicad esegue da sé i comandi ufficiali sul progetto aperto, e passa i comandi Tapir all\'Add-On Tapir, che legge e scrive il progetto tramite l\'API C++ di Archicad.',

    // The message
    'The message': 'Il messaggio',
    'Every sender writes the same <em>message.</em>': 'Chi invia scrive sempre lo stesso <em>messaggio.</em>',
    'Archicad has a small web server built in. A Tapir command is wrapped in the official command <code>API.ExecuteAddOnCommand</code>, with the namespace <code>TapirCommand</code>; only <code>commandName</code> and <code>addOnCommandParameters</code> change from one command to the next.':
        'Archicad ha un piccolo server web integrato. Un comando Tapir è racchiuso nel comando ufficiale <code>API.ExecuteAddOnCommand</code>, con il namespace <code>TapirCommand</code>; da un comando all\'altro cambiano solo <code>commandName</code> e <code>addOnCommandParameters</code>.',
    '<strong>Port.</strong> The first Archicad you open listens on 19723, and the next ones on the next free ports, up to 19743. <span class="mono">multiconn_archicad</span> finds them all.':
        '<strong>Porta.</strong> Il primo Archicad che apri ascolta sulla 19723, i successivi sulle porte libere seguenti, fino alla 19743. <span class="mono">multiconn_archicad</span> li trova tutti.',
    '<strong>Two kinds of command.</strong> Official commands such as <code>API.GetElementsByType</code> are built into Archicad. Tapir\'s, such as <a href="../archicad-addon/#GetDetailsOfElements"><code>GetDetailsOfElements</code></a> and <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a>, are there only while the add-on is loaded.':
        '<strong>Due tipi di comando.</strong> I comandi ufficiali come <code>API.GetElementsByType</code> sono integrati in Archicad. Quelli di Tapir, come <a href="../archicad-addon/#GetDetailsOfElements"><code>GetDetailsOfElements</code></a> e <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a>, ci sono solo mentre l\'add-on è caricato.',
    '<strong>On your computer.</strong> Every request goes to 127.0.0.1; an AI app sees only what the MCP server hands it.':
        '<strong>Sul tuo computer.</strong> Ogni richiesta va a 127.0.0.1; un\'app di IA vede solo ciò che le passa il server MCP.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> No Tapir loaded?</strong> Archicad still answers its official commands, but refuses Tapir\'s. Check that Tapir is listed in Options &gt; Add-On Manager.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tapir non è caricato?</strong> Archicad risponde comunque ai suoi comandi ufficiali, ma rifiuta quelli di Tapir. Controlla che Tapir compaia in Options &gt; Add-On Manager.',
    'What is sent, and what Archicad answers': 'Cosa viene inviato e cosa risponde Archicad',

    // The pieces
    'The pieces': 'I pezzi',
    'Who builds <em>what.</em>': 'Chi fa <em>cosa.</em>',
    'The MCP server and <span class="mono">multiconn_archicad</span> are projects of their own, published on PyPI; the rest is in Tapir\'s repository.':
        'Il server MCP e <span class="mono">multiconn_archicad</span> sono progetti a sé, pubblicati su PyPI; il resto è nel repository di Tapir.',
    'Piece': 'Pezzo',
    'What it does': 'Cosa fa',
    'Where': 'Dove',
    'Tapir Add-On': 'Add-On Tapir',
    'Adds 800+ JSON commands to Archicad, and the Tapir menu, palette and updates.':
        'Aggiunge ad Archicad oltre 800 comandi JSON, oltre al menu, alla palette e agli aggiornamenti di Tapir.',
    'Grasshopper plugin': 'Plugin Grasshopper',
    'Components in Rhino\'s Grasshopper that send Tapir and official commands.':
        'Componenti nel Grasshopper di Rhino che inviano comandi Tapir e ufficiali.',
    'Palette scripts': 'Script della palette',
    'The built-in scripts packed into the add-on, and the scripts people share for the Script Manager.':
        'Gli script inclusi, impacchettati nell\'add-on, e gli script che le persone condividono per lo Script Manager.',
    'Tapir Installer': 'Tapir Installer',
    'Finds the Archicad versions on a computer and installs the add-on for each; it also runs the updates.':
        'Trova le versioni di Archicad su un computer e installa l\'add-on per ciascuna; si occupa anche degli aggiornamenti.',
    'This website': 'Questo sito',
    'The guides, and the references that are generated from the code every week.':
        'Le guide, e i riferimenti generati ogni settimana a partire dal codice.',
    'The official Python client: a method for every command, parameters checked before they are sent, typed answers, one or many Archicads.':
        'Il client Python ufficiale: un metodo per ogni comando, parametri controllati prima dell\'invio, risposte tipizzate, uno o più Archicad.',
    'PyPI, its own repository': 'PyPI, un repository a sé',
    '<a href="../mcp/">Tapir MCP server</a>': '<a href="../mcp/">Server MCP di Tapir</a>',
    'Lets an AI app use Tapir\'s commands as tools while you chat.':
        'Permette a un\'app di IA di usare i comandi di Tapir come strumenti mentre chatti.',
    'PyPI (<span class="mono">tapir-archicad-mcp</span>), its own repository':
        'PyPI (<span class="mono">tapir-archicad-mcp</span>), un repository a sé',
    'Archicad\'s JSON API and DevKit': 'L\'API JSON e il DevKit di Archicad',
    'Archicad\'s built-in JSON server, and the C++ API the add-on is compiled against, one DevKit per Archicad version.':
        'Il server JSON integrato in Archicad, e l\'API C++ su cui è compilato l\'add-on, un DevKit per ogni versione di Archicad.',
    'Graphisoft; the build downloads it': 'Graphisoft; la build lo scarica',

    // Which way in
    'Which way in': 'Da dove entrare',
    'Pick the way that <em>suits you.</em>': 'Scegli la via <em>che fa per te.</em>',
    'All of them end at the same commands, so pick by how you like to work.':
        'Arrivano tutte agli stessi comandi, quindi scegli in base a come ti piace lavorare.',
    'Chat': 'Chat',
    'The Tapir MCP server': 'Il server MCP di Tapir',
    'Ask Claude, Codex or Cursor in plain words. It takes about ten minutes to set up, and the AI asks before each change.':
        'Chiedi a Claude, Codex o Cursor con parole semplici. La configurazione richiede una decina di minuti, e l\'IA chiede prima di ogni modifica.',
    'Set it up': 'Configuralo',
    'Visual': 'Visuale',
    'The Grasshopper plugin': 'Il plugin Grasshopper',
    'Install <span class="mono">tapir</span> from Rhino\'s Package Manager and connect components, with no code.':
        'Installa <span class="mono">tapir</span> dal Package Manager di Rhino e collega i componenti, senza codice.',
    'Read the guide': 'Leggi la guida',
    'Python with multiconn_archicad': 'Python con multiconn_archicad',
    'For a task you repeat. Save the script in Documents/Tapir/custom-scripts and run it from the Tapir palette or a terminal. A quick test needs only Python\'s standard library and the message above.':
        'Per un compito che ripeti. Salva lo script in Documents/Tapir/custom-scripts ed eseguilo dalla palette di Tapir o da un terminale. Per una prova veloce bastano la libreria standard di Python e il messaggio qui sopra.',
    'Write a first script': 'Scrivi un primo script',
    'Extend': 'Estendere',
    'A command of your own': 'Un comando tutto tuo',
    'When no command does what you need: C++ in <span class="mono">archicad-addon/Sources/</span>, built for every Archicad version.':
        'Quando nessun comando fa ciò che ti serve: C++ in <span class="mono">archicad-addon/Sources/</span>, compilato per ogni versione di Archicad.',
    'See the steps': 'Vedi i passi',

    // A round trip
    'A round trip': 'Andata e ritorno',
    'From a question to an <em>answer.</em>': 'Da una domanda a una <em>risposta.</em>',
    'You ask Claude which doors on the ground floor have no fire rating. This happens before the answer appears.':
        'Chiedi a Claude quali porte del piano terra non hanno una classe di resistenza al fuoco. Ecco cosa succede prima che compaia la risposta.',
    '<b aria-hidden="true">1</b><strong>Claude picks a tool</strong><span>It needs data from Archicad, so it picks a tool of the Tapir MCP server and asks you to allow it.</span>':
        '<b aria-hidden="true">1</b><strong>Claude sceglie uno strumento</strong><span>Gli servono dati da Archicad, quindi sceglie uno strumento del server MCP di Tapir e ti chiede di consentirlo.</span>',
    '<b aria-hidden="true">2</b><strong>The server builds the command</strong><span>It turns the tool call into a Tapir command with <span class="mono">multiconn_archicad</span>, which checks the parameters against the command\'s schema.</span>':
        '<b aria-hidden="true">2</b><strong>Il server costruisce il comando</strong><span>Trasforma la chiamata allo strumento in un comando Tapir con <span class="mono">multiconn_archicad</span>, che controlla i parametri rispetto allo schema del comando.</span>',
    '<b aria-hidden="true">3</b><strong>The message goes to the port</strong><span>The JSON message is sent to 127.0.0.1:19723, on your own computer.</span>':
        '<b aria-hidden="true">3</b><strong>Il messaggio va alla porta</strong><span>Il messaggio JSON viene inviato a 127.0.0.1:19723, sul tuo computer.</span>',
    '<b aria-hidden="true">4</b><strong>Archicad hands it to Tapir</strong><span>It sees <code>API.ExecuteAddOnCommand</code> with the namespace <code>TapirCommand</code> and passes it to the add-on.</span>':
        '<b aria-hidden="true">4</b><strong>Archicad lo passa a Tapir</strong><span>Vede <code>API.ExecuteAddOnCommand</code> con il namespace <code>TapirCommand</code> e lo passa all\'add-on.</span>',
    '<b aria-hidden="true">5</b><strong>Tapir reads the model</strong><span>The add-on\'s C++ code runs the command, such as <code>GetDetailsOfElements</code>, and reads the doors and their properties through Archicad\'s API.</span>':
        '<b aria-hidden="true">5</b><strong>Tapir legge il modello</strong><span>Il codice C++ dell\'add-on esegue il comando, per esempio <code>GetDetailsOfElements</code>, e legge le porte e le loro proprietà tramite l\'API di Archicad.</span>',
    '<b aria-hidden="true">6</b><strong>The answer comes back</strong><span>The answer goes back the same way, and Claude writes the table. A change, once you allow it, makes the same trip with a command that writes.</span>':
        '<b aria-hidden="true">6</b><strong>La risposta torna indietro</strong><span>La risposta fa la stessa strada al contrario, e Claude scrive la tabella. Una modifica, una volta che l\'hai consentita, fa lo stesso viaggio con un comando che scrive.</span>',

    // The repository
    'The repository': 'Il repository',
    'Where things <em>live.</em>': 'Dove si trovano <em>le cose.</em>',
    // Where things live: the finder
    'Each arrow carries a JSON request, and the answer comes back along the same arrow. Pick a box to find its code.':
        'Ogni freccia porta una richiesta JSON, e la risposta torna indietro lungo la stessa freccia. Scegli un riquadro per trovarne il codice.',
    'Pick a piece to see its folders and files. A file opens at the line to read first, straight from <code>main</code> on GitHub.':
        'Scegli un pezzo per vederne le cartelle e i file. Un file si apre alla riga da leggere per prima, direttamente da <code>main</code> su GitHub.',
    'Archicad API': 'API di Archicad',
    'JSON port': 'Porta JSON',
    'Python scripts': 'Script Python',
    'Tapir MCP server': 'Server MCP di Tapir',
    'Tests': 'Test',
    'Website': 'Sito web',
    'Open it to fix a command or add one. The same C++ is built for every Archicad version.':
        'Aprilo per correggere un comando o aggiungerne uno. Lo stesso C++ viene compilato per ogni versione di Archicad.',
    'Every command is registered here, with the version it came in and its description.':
        'Qui viene registrato ogni comando, con la versione in cui è arrivato e la sua descrizione.',
    'The smallest command, from its name to its answer: read it first.':
        'Il comando più piccolo, dal nome alla risposta: leggilo per primo.',
    'The base class of every command, and the helpers they share.':
        'La classe base di ogni comando, e le funzioni di supporto che condividono.',
    'The shapes several commands share, which a schema refers to with <code>$ref</code>.':
        'Le strutture condivise da più comandi, a cui uno schema rimanda con <code>$ref</code>.',
    'Writes the repeated parts of a new command from a short spec.':
        'Scrive le parti ripetitive di un nuovo comando da una breve specifica.',
    'One file per command group, such as <span class="mono">ElementCommands.cpp</span>.':
        'Un file per gruppo di comandi, come <span class="mono">ElementCommands.cpp</span>.',
    'Open on GitHub': 'Apri su GitHub',
    'This file could not be read just now. Open it on GitHub instead.':
        'Al momento non è stato possibile leggere questo file. Aprilo invece su GitHub.',
    'Archicad API and versions': 'API di Archicad e versioni',
    'Open it to see which Archicads Tapir is built for, and how the build finds Graphisoft\'s C++ API.':
        'Aprilo per vedere per quali Archicad viene compilato Tapir, e come la build trova l\'API C++ di Graphisoft.',
    'The Archicad versions Tapir is built for, with the DevKit release of each.':
        'Le versioni di Archicad per cui Tapir viene compilato, con la release del DevKit di ciascuna.',
    'The build: one add-on for the Archicad version and DevKit it is given.':
        'La build: un add-on per la versione di Archicad e il DevKit che riceve.',
    'Downloads the DevKits and builds every version on Windows.':
        'Scarica i DevKit e compila ogni versione su Windows.',
    'Graphisoft\'s DevKits: the headers and examples of the C++ API.':
        'I DevKit di Graphisoft: gli header e gli esempi dell\'API C++.',
    'What the API can\'t do': 'Cosa non può fare l\'API',
    'What no command can do, because Archicad\'s API has no way to.':
        'Ciò che nessun comando può fare, perché l\'API di Archicad non ne ha il modo.',
    'The JSON port': 'La porta JSON',
    'Open it to see the message itself: plain JSON over HTTP, which any language can send.':
        'Aprilo per vedere il messaggio stesso: semplice JSON su HTTP, che qualsiasi linguaggio può inviare.',
    'The ports Archicad listens on, one for each Archicad that is open.':
        'Le porte su cui Archicad ascolta, una per ogni Archicad aperto.',
    'How a Tapir command is wrapped in <code>API.ExecuteAddOnCommand</code>.':
        'Come un comando Tapir viene racchiuso in <code>API.ExecuteAddOnCommand</code>.',
    'How the request is sent, with Python\'s standard library only.':
        'Come viene inviata la richiesta, solo con la libreria standard di Python.',
    'Graphisoft\'s own Python package for the official commands.':
        'Il pacchetto Python di Graphisoft per i comandi ufficiali.',
    'Open it to fix a component or add one.':
        'Aprilo per correggere un componente o aggiungerne uno.',
    'Every component sends its Tapir command through <code>ToAddOn</code>.':
        'Ogni componente invia il suo comando Tapir tramite <code>ToAddOn</code>.',
    'Wraps the command in <code>API.ExecuteAddOnCommand</code> and posts it to the port.':
        'Racchiude il comando in <code>API.ExecuteAddOnCommand</code> e lo invia alla porta.',
    'Turns a command\'s schema into a component\'s inputs and outputs.':
        'Trasforma lo schema di un comando negli input e negli output di un componente.',
    'Writes a component from a command\'s schemas.':
        'Scrive un componente a partire dagli schemi di un comando.',
    'The components, one folder per command group.':
        'I componenti, una cartella per gruppo di comandi.',
    'The labels of Archicad\'s settings dialogs, which components use as names.':
        'Le etichette delle finestre di impostazioni di Archicad, che i componenti usano come nomi.',
    'Open it to write a script, change a built-in one or share yours.':
        'Aprilo per scrivere uno script, modificarne uno incluso o condividere il tuo.',
    'One of the examples: every command has a short one.':
        'Uno degli esempi: ogni comando ne ha uno breve.',
    'How the palette starts a script with uv, and tells it the port.':
        'Come la palette avvia uno script con uv e gli comunica la porta.',
    'How a shared script is laid out, for the Scripts page and the Script Manager.':
        'Come è organizzato uno script condiviso, per la pagina Script e lo Script Manager.',
    'The palette\'s built-in scripts, packed into the add-on.':
        'Gli script inclusi della palette, impacchettati nell\'add-on.',
    'The scripts people share, one folder each.':
        'Gli script che le persone condividono, una cartella ciascuno.',
    'Your first Python script': 'Il tuo primo script Python',
    'A tutorial: a script with <span class="mono">multiconn_archicad</span>, run from the palette.':
        'Un tutorial: uno script con <span class="mono">multiconn_archicad</span>, eseguito dalla palette.',
    'A project of its own, by SzamosiMate. What Python users need from Tapir goes there.':
        'Un progetto a sé, di SzamosiMate. Ciò che serve da Tapir a chi usa Python va lì.',
    'Its repository: a method for every command, with typed answers.':
        'Il suo repository: un metodo per ogni comando, con risposte tipizzate.',
    'Its documentation starts with one Archicad and <code>UnifiedApi()</code>.':
        'La sua documentazione inizia con un solo Archicad e <code>UnifiedApi()</code>.',
    'The package on PyPI.': 'Il pacchetto su PyPI.',
    'A project of its own, built on <span class="mono">multiconn_archicad</span>. Open it to change the tools an AI app sees.':
        'Un progetto a sé, basato su <span class="mono">multiconn_archicad</span>. Aprilo per cambiare gli strumenti che vede un\'app di IA.',
    'Its repository.': 'Il suo repository.',
    'How to set it up in Claude, Codex, Cursor and other AI apps.':
        'Come configurarlo in Claude, Codex, Cursor e altre app di IA.',
    'This website for AI assistants, with every command in <span class="mono">commands.json</span>.':
        'Questo sito per gli assistenti IA, con ogni comando in <span class="mono">commands.json</span>.',
    'Tests in Archicad': 'Test in Archicad',
    'Open it to prove a change works: checks run in a real Archicad, on an empty project.':
        'Aprilo per dimostrare che una modifica funziona: i controlli vengono eseguiti in un vero Archicad, su un progetto vuoto.',
    'A short check: it places a wall, then reads the answer and tests it.':
        'Un breve controllo: posiziona un muro, poi legge la risposta e la verifica.',
    'How to write a check.': 'Come scrivere un controllo.',
    'Checks every step against the schema of the command it calls, without Archicad.':
        'Controlla ogni passo rispetto allo schema del comando che chiama, senza Archicad.',
    'Every check: the requests, and the answers they must get.':
        'Ogni controllo: le richieste, e le risposte che devono ottenere.',
    'Test pull requests on your own Archicad with the test runner.':
        'Testa le pull request nel tuo Archicad con il test runner.',
    'Website and automation': 'Sito web e automazione',
    'Open it to change a page, or to see how a pull request is built, tested and released.':
        'Aprilo per modificare una pagina, o per vedere come una pull request viene compilata, testata e pubblicata.',
    'The rules every page of this website follows.':
        'Le regole che ogni pagina di questo sito segue.',
    'How to contribute, and what helps most.': 'Come contribuire, e cosa aiuta di più.',
    'This website. The references are generated from the code every week.':
        'Questo sito. I riferimenti vengono generati ogni settimana a partire dal codice.',
    'The generators, and the checks every pull request runs.':
        'I generatori, e i controlli che ogni pull request esegue.',
    'The builds, the tests, the bots and the Monday release.':
        'Le build, i test, i bot e il rilascio del lunedì.',
    'Pieces of Tapir': 'Pezzi di Tapir',

    // Where to start
    'Where to start': 'Da dove iniziare',
    'Something to <em>work on.</em>': 'Qualcosa su cui <em>lavorare.</em>',
    'The bots try most issues within the hour, so the work that waits for a person is where they got stuck. Say in the issue or pull request that you are on it, so nobody does it twice.':
        'I bot affrontano la maggior parte delle issue entro un\'ora, quindi il lavoro che aspetta una persona è dove si sono bloccati. Scrivi nella issue o nella pull request che te ne stai occupando, così nessuno lo fa due volte.',
    'What fails on main': 'Cosa fallisce su main',
    'Issues labelled <span class="mono">test-blocker</span>: a check that fails in a real Archicad on <span class="mono">main</span> itself, with the failing rows. Fixing one unblocks every pull request that waits for it. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues?q=is%3Aissue+is%3Aopen+label%3Atest-blocker">See them</a>.':
        'Le issue con l\'etichetta <span class="mono">test-blocker</span>: un controllo che fallisce in un vero Archicad su <span class="mono">main</span> stesso, con le righe che falliscono. Risolverne una sblocca tutte le pull request che la aspettano. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues?q=is%3Aissue+is%3Aopen+label%3Atest-blocker">Vedile</a>.',
    'Where a bot stopped': 'Dove si è fermato un bot',
    'Bot pull requests labelled <span class="mono">needs-maintainer</span>, each with a comment that says why it stopped. Find the cause, then say what you found or fix it in a pull request of your own. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/pulls?q=is%3Apr+is%3Aopen+label%3Aneeds-maintainer">See them</a>.':
        'Le pull request dei bot con l\'etichetta <span class="mono">needs-maintainer</span>, ognuna con un commento che spiega perché il bot si è fermato. Trova la causa, poi scrivi cosa hai scoperto o correggila in una tua pull request. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/pulls?q=is%3Apr+is%3Aopen+label%3Aneeds-maintainer">Vedile</a>.',
    'What no command reaches': 'Cosa nessun comando raggiunge',
    'The <a href="../api-coverage/">API coverage</a>, <a href="../field-coverage/">field coverage</a> and <a href="../gh-coverage/">Grasshopper coverage</a> list what is still open. An item already in an issue or pull request is marked as claimed or in progress.':
        'La <a href="../api-coverage/">copertura dell\'API</a>, la <a href="../field-coverage/">copertura dei campi</a> e la <a href="../gh-coverage/">copertura Grasshopper</a> elencano ciò che è ancora aperto. Una voce già presente in una issue o in una pull request è segnata come presa in carico o in corso.',
    'Read this first': 'Leggi prima questo',
    '<a href="../limits/">What the Archicad API can\'t do</a> lists what no command can do, with the headers that were checked, so nobody spends a week on one of them.':
        '<a href="../limits/">Cosa non può fare l\'API di Archicad</a> elenca ciò che nessun comando può fare, con gli header controllati, così nessuno ci perde una settimana.',
    'Not sure where your idea fits? Ask on <a href="https://discord.gg/NAnSennmpY">Discord</a> before you start.':
        'Non sai dove collocare la tua idea? Chiedi su <a href="https://discord.gg/NAnSennmpY">Discord</a> prima di iniziare.',

    // Build it
    'Build it': 'Compilalo',
    'Your own build, <em>in Archicad.</em>': 'La tua build, <em>in Archicad.</em>',
    'You need CMake 3.17 or newer, Python 3, and Visual Studio 2026 on Windows or Xcode on a Mac. The build downloads Graphisoft\'s DevKits itself; they are not in the repository.':
        'Ti servono CMake 3.17 o successivo, Python 3 e Visual Studio 2026 su Windows o Xcode su Mac. La build scarica da sola i DevKit di Graphisoft; non sono nel repository.',
    'Get the code': 'Scarica il codice',
    'Clone the repository, or your fork of it if you will open a pull request.':
        'Clona il repository, o il tuo fork se aprirai una pull request.',
    'Run once in a terminal': 'Esegui una volta in un terminale',
    'Build the add-on': 'Compila l\'add-on',
    'On Windows, <span class="mono">build_all_win.bat</span> builds every Archicad version in <span class="mono">devkits.json</span>, which takes a while the first time.':
        'Su Windows, <span class="mono">build_all_win.bat</span> compila ogni versione di Archicad in <span class="mono">devkits.json</span>; la prima volta richiede un po\' di tempo.',
    'Run in the repository folder': 'Esegui nella cartella del repository',
    'On a Mac, build one version. The first line prints the DevKit address of each Archicad version: put the one of Archicad 30 in the second line.':
        'Su Mac, compila una versione. La prima riga stampa l\'indirizzo del DevKit di ogni versione di Archicad: metti quello di Archicad 30 nella seconda riga.',
    'Load it in Archicad': 'Caricalo in Archicad',
    'In Archicad, open <em>Options &gt; Add-On Manager</em>, choose <em>Edit List of Available Add-Ons</em>, then <em>Add</em>, and pick the file the build wrote: for Archicad 30, <span class="mono">archicad-addon/Build/AC30/RelWithDebInfo/TapirAddOn_AC30_Win.apx</span> on Windows or <span class="mono">TapirAddOn_AC30_Mac.bundle</span> in the same folder on a Mac. If the installer put Tapir in that Archicad too, turn that one off, so only yours loads.':
        'In Archicad apri <em>Options &gt; Add-On Manager</em>, scegli <em>Edit List of Available Add-Ons</em>, poi <em>Add</em>, e seleziona il file scritto dalla build: per Archicad 30, <span class="mono">archicad-addon/Build/AC30/RelWithDebInfo/TapirAddOn_AC30_Win.apx</span> su Windows o <span class="mono">TapirAddOn_AC30_Mac.bundle</span> nella stessa cartella su Mac. Se l\'installer ha messo Tapir anche in quell\'Archicad, disattiva quello, così si carica solo il tuo.',
    'Check that it is yours': 'Verifica che sia il tuo',
    'With a project open, run the example of <code>GetAddOnVersion</code>. Your build answers with the version <span class="mono">main</span> carries, one patch ahead of the latest release, so you can tell it from an installed Tapir.':
        'Con un progetto aperto, esegui l\'esempio di <code>GetAddOnVersion</code>. La tua build risponde con la versione di <span class="mono">main</span>, una patch più avanti dell\'ultima release, così la distingui da un Tapir installato.',
    'Change it, and build again': 'Modificalo e ricompila',
    'Archicad loads the add-on when it starts, so quit Archicad before you build again, then start it and try your change: with a short script like the example, or with the change\'s check in the <a href="#test-it">test runner</a>.':
        'Archicad carica l\'add-on all\'avvio, quindi chiudi Archicad prima di ricompilare, poi avvialo e prova la tua modifica: con un breve script come l\'esempio, o con il controllo della modifica nel <a href="#test-it">test runner</a>.',

    // Add a command
    'Add a command': 'Aggiungi un comando',
    'A new command, <em>in short.</em>': 'Un nuovo comando, <em>in breve.</em>',
    '<span class="mono">tools/new_command.py</span> writes most of this from a short spec; the code that calls Archicad\'s API and a real test are yours.':
        '<span class="mono">tools/new_command.py</span> scrive gran parte di questo da una breve specifica; il codice che chiama l\'API di Archicad e un vero test spettano a te.',
    '<b aria-hidden="true">1</b><strong>Write the class</strong><span>In the right <span class="mono">Sources/*Commands.cpp</span>, with its input and response schemas, reusing the helpers of <span class="mono">CommandBase</span> and the shared schema definitions.</span>':
        '<b aria-hidden="true">1</b><strong>Scrivi la classe</strong><span>Nel <span class="mono">Sources/*Commands.cpp</span> giusto, con i suoi schemi di input e di risposta, riusando le funzioni di supporto di <span class="mono">CommandBase</span> e le definizioni di schema comuni.</span>',
    '<b aria-hidden="true">2</b><strong>Register it</strong><span>In <span class="mono">AddOnMain.cpp</span>, with the version Tapir is at and a clear description, which becomes its entry in the command reference.</span>':
        '<b aria-hidden="true">2</b><strong>Registralo</strong><span>In <span class="mono">AddOnMain.cpp</span>, con la versione attuale di Tapir e una descrizione chiara, che diventa la sua voce nel riferimento dei comandi.</span>',
    '<b aria-hidden="true">3</b><strong>Add an example</strong><span>A short script in <span class="mono">Examples/</span> that calls it, shown with the command.</span>':
        '<b aria-hidden="true">3</b><strong>Aggiungi un esempio</strong><span>Un breve script in <span class="mono">Examples/</span> che lo chiama, mostrato insieme al comando.</span>',
    '<b aria-hidden="true">4</b><strong>Add a check</strong><span>A file in <span class="mono">Test/checks/</span> that makes its own elements and reads the result back, so it fails without your change.</span>':
        '<b aria-hidden="true">4</b><strong>Aggiungi un controllo</strong><span>Un file in <span class="mono">Test/checks/</span> che crea i propri elementi e rilegge il risultato, così fallisce senza la tua modifica.</span>',
    '<b aria-hidden="true">5</b><strong>Write a release note</strong><span>End the commit with a <span class="mono">Release-note:</span> line: one plain sentence for an architect.</span>':
        '<b aria-hidden="true">5</b><strong>Scrivi una nota di rilascio</strong><span>Termina il commit con una riga <span class="mono">Release-note:</span>: una frase semplice per un architetto.</span>',
    '<b aria-hidden="true">6</b><strong>Open a pull request</strong><span>It is built for every Archicad version, reviewed and tested in Archicad, then released on a Monday.</span>':
        '<b aria-hidden="true">6</b><strong>Apri una pull request</strong><span>Viene compilata per ogni versione di Archicad, revisionata e testata in Archicad, poi pubblicata di lunedì.</span>',
    'Building the add-on, the rules for checks and what helps most are in <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/CONTRIBUTING.md">the contributing guide</a>. Testing pull requests on your own Archicad is on <a href="../test/">Help test</a>.':
        'Come compilare l\'add-on, le regole per i controlli e cosa aiuta di più sono nella <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/CONTRIBUTING.md">guida per contribuire</a>. Come testare le pull request nel tuo Archicad è in <a href="../test/">Aiuta a testare</a>.',

    // Try it by hand
    'Try it by hand': 'Provalo a mano',
    'One command, <em>by hand.</em>': 'Un comando, <em>a mano.</em>',
    'The quickest loop while you write a command: run its example against your build and read the whole answer, before a script or Grasshopper is involved. <span class="mono">tools/new_command.py</span> writes a starter example for a new command, and with <code>debug = True</code> the <span class="mono">aclib</span> helper prints what it sends and what Archicad answers.':
        'Il ciclo più rapido mentre scrivi un comando: esegui il suo esempio sulla tua build e leggi tutta la risposta, prima che entrino in gioco uno script o Grasshopper. <span class="mono">tools/new_command.py</span> scrive un esempio di partenza per un nuovo comando, e con <code>debug = True</code> l\'helper <span class="mono">aclib</span> stampa ciò che invia e ciò che Archicad risponde.',
    '<strong>Refused by Archicad.</strong> Archicad checks the parameters against the command\'s schema before your code runs, and <span class="mono">aclib</span> prints its error. When Tapir is not loaded at all, it says that instead.':
        '<strong>Rifiutato da Archicad.</strong> Archicad controlla i parametri rispetto allo schema del comando prima che il tuo codice venga eseguito, e <span class="mono">aclib</span> ne stampa l\'errore. Se Tapir non è caricato per niente, ti dice questo.',
    '<strong>Failed as a whole.</strong> The command answers with an <code>error</code> that has a <code>code</code> and a <code>message</code>.':
        '<strong>Fallito per intero.</strong> Il comando risponde con un <code>error</code> che ha un <code>code</code> e un <code>message</code>.',
    '<strong>Failed for one item.</strong> A command that works on a list answers with <code>executionResults</code>, one for each item, each with <code>success</code> and, when it failed, its <code>error</code>.':
        '<strong>Fallito per una voce.</strong> Un comando che lavora su un elenco risponde con <code>executionResults</code>, uno per voce, ognuno con <code>success</code> e, se è fallito, il suo <code>error</code>.',
    'An example, with debug on': 'Un esempio, con il debug attivo',

    // Test it
    'Test it': 'Testalo',
    'Test it <em>before you push.</em>': 'Testalo <em>prima del push.</em>',
    'The build checks run these too, but a failure there costs you a round trip. Run the quick ones after every change, and your check in Archicad before you open the pull request.':
        'Anche i controlli di build li eseguono, ma un errore lì ti costa un giro in più. Esegui quelli rapidi dopo ogni modifica, e il tuo controllo in Archicad prima di aprire la pull request.',
    'Without Archicad, in a minute': 'Senza Archicad, in un minuto',
    'The first line writes the command reference from your code, so the next two see your command: one example for each command, and every check\'s steps against the schemas of the commands they call. The last line puts the reference back, as the Monday release writes it.':
        'La prima riga scrive il riferimento dei comandi dal tuo codice, così le due successive vedono il tuo comando: un esempio per ogni comando, e i passi di ogni controllo rispetto agli schemi dei comandi che chiamano. L\'ultima riga ripristina il riferimento, perché lo scrive la release del lunedì.',
    'In Archicad, with your build': 'In Archicad, con la tua build',
    'Start Archicad with your build loaded and a new, empty project, then run your check with the test runner. It finds Archicad\'s port itself and needs no GitHub account.':
        'Avvia Archicad con la tua build caricata e un progetto nuovo e vuoto, poi esegui il tuo controllo con il test runner. Trova da solo la porta di Archicad e non richiede un account GitHub.',
    'After <span class="mono">setup</span>, which asks a few questions once, <span class="mono">trial --ac 30 --build &lt;your add-on&gt;</span> runs the whole round for you: it loads your build, starts Archicad, runs the checks, quits and puts your own Tapir back. The <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/tools/community-test-runner/README.md">runner\'s guide</a> has every command.':
        'Dopo <span class="mono">setup</span>, che fa qualche domanda una volta sola, <span class="mono">trial --ac 30 --build &lt;your add-on&gt;</span> fa tutto il giro per te: carica la tua build, avvia Archicad, esegue i controlli, chiude Archicad e rimette al suo posto il tuo Tapir. La <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/tools/community-test-runner/README.md">guida del runner</a> riporta tutti i comandi.',

    // The other pieces
    'The other pieces': 'Gli altri pezzi',
    'The plugin and the website, <em>too.</em>': 'Anche il plugin <em>e il sito.</em>',
    'Each builds on its own, without the add-on.': 'Ognuno si compila da sé, senza l\'add-on.',
    'On Windows, with Visual Studio and its .NET desktop workload. Run it in the Developer Command Prompt that Visual Studio installs.':
        'Su Windows, con Visual Studio e il suo carico di lavoro .NET desktop. Esegui il comando nel Developer Command Prompt che Visual Studio installa.',
    'In Rhino, run <span class="mono">GrasshopperDeveloperSettings</span>, add the build\'s folder, <span class="mono">grasshopper-plugin/<wbr>TapirGrasshopperPlugin/<wbr>bin/<wbr>Debug/<wbr>net48</span> for Rhino 7 or <span class="mono">net7.0</span> next to it for Rhino 8, and start Grasshopper. If the tapir package is installed from the Package Manager, uninstall it first, so only yours loads.':
        'In Rhino, esegui <span class="mono">GrasshopperDeveloperSettings</span>, aggiungi la cartella della build, <span class="mono">grasshopper-plugin/<wbr>TapirGrasshopperPlugin/<wbr>bin/<wbr>Debug/<wbr>net48</span> per Rhino 7 o <span class="mono">net7.0</span> lì accanto per Rhino 8, e avvia Grasshopper. Se il pacchetto tapir è installato dal Package Manager, disinstallalo prima, così si carica solo il tuo.',
    'The website': 'Il sito web',
    'Plain HTML, CSS and JavaScript in <span class="mono">docs/</span>, with nothing to build. Serve the folder and open <span class="mono">http://localhost:8000/</span>; add <span class="mono">?lang=de</span> to a page\'s address to see it in German.':
        'Semplice HTML, CSS e JavaScript in <span class="mono">docs/</span>, senza niente da compilare. Servi la cartella e apri <span class="mono">http://localhost:8000/</span>; aggiungi <span class="mono">?lang=it</span> all\'indirizzo di una pagina per vederla in italiano.',
    'Every page follows <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/branding/WEBSITE_STYLE.md">the style rules</a>, and every text it shows needs its seven translations in <span class="mono">docs/assets/i18n/</span>. Before you push, <span class="mono">tools/<wbr>check_site_lists.py</span> checks the links and the lists against the code.':
        'Ogni pagina segue <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/branding/WEBSITE_STYLE.md">le regole di stile</a>, e ogni testo che mostra ha bisogno delle sue sette traduzioni in <span class="mono">docs/assets/i18n/</span>. Prima del push, <span class="mono">tools/<wbr>check_site_lists.py</span> controlla i link e gli elenchi rispetto al codice.',

    // Before you open it
    'Before you open it': 'Prima di aprirla',
    'What every pull request <em>needs.</em>': 'Ciò che ogni pull request <em>richiede.</em>',
    'The build checks and the review look for these, so they are the quickest way to a merge.':
        'I controlli di build e la revisione cercano proprio questi punti: rispettarli è la via più rapida per essere unita.',
    'A check of its own': 'Un controllo tutto suo',
    'A file in <span class="mono">Test/checks/</span> that makes its own elements and reads the result back, so it fails without your change. <a href="#find-checks">See one</a>.':
        'Un file in <span class="mono">Test/checks/</span> che crea i propri elementi e rilegge il risultato, così fallisce senza la tua modifica. <a href="#find-checks">Vedine uno</a>.',
    'Checks only get stricter': 'I controlli diventano solo più severi',
    'No removed row, wider tolerance or answer that accepts either outcome to make a check pass: the guardrails job fails it.':
        'Nessuna riga rimossa, tolleranza più ampia o risposta che accetta entrambi gli esiti per far passare un controllo: il job guardrails la fa fallire.',
    'Shared shapes, once': 'Forme condivise, una volta sola',
    'A shape two commands use is a definition in <span class="mono">CommonSchemaDefinitions.json</span>, which they refer to with <code>$ref</code>.':
        'Una forma usata da due comandi è una definizione in <span class="mono">CommonSchemaDefinitions.json</span>, a cui fanno riferimento con <code>$ref</code>.',
    'No success for nothing': 'Nessun successo a vuoto',
    'When Archicad refuses or ignores a change, the command reads back and returns an error that says so.':
        'Quando Archicad rifiuta o ignora una modifica, il comando rilegge e restituisce un errore che lo dice.',
    'Every Archicad version': 'Ogni versione di Archicad',
    'Code that needs a newer API goes inside <code>#if ServerMainVers_…</code>, so the older versions still build.':
        'Il codice che richiede un\'API più recente va dentro <code>#if ServerMainVers_…</code>, così le versioni precedenti si compilano ancora.',
    'The version main carries': 'La versione di main',
    'Register a new command with the version in <span class="mono">tools/package_info.json</span>; the release corrects it when it needs to.':
        'Registra un nuovo comando con la versione in <span class="mono">tools/package_info.json</span>; la release la corregge quando serve.',
    'A line for the notes': 'Una riga per le note',
    'End the commit with <span class="mono">Release-note:</span> or <span class="mono">Release-fix:</span> and one plain sentence for an architect.':
        'Termina il commit con <span class="mono">Release-note:</span> o <span class="mono">Release-fix:</span> e una frase semplice per un architetto.',
    'No generated files': 'Nessun file generato',
    'The command reference and the copies for AI assistants are written by the Monday release: leave them out.':
        'Il riferimento dei comandi e le copie per gli assistenti IA li scrive la release del lunedì: lasciali fuori.',

    // Your pull request
    'Your pull request': 'La tua pull request',
    'From pull request to <em>release.</em>': 'Dalla pull request alla <em>release.</em>',
    'Most of it runs by itself, and a person decides what a machine cannot.':
        'Quasi tutto procede da sé, e una persona decide ciò che una macchina non può decidere.',
    '<b aria-hidden="true">1</b><strong>It is built</strong><span>For every Archicad version on Windows, and the oldest and newest on a Mac. A change only to docs, tests or examples skips the builds.</span>':
        '<b aria-hidden="true">1</b><strong>Viene compilata</strong><span>Per ogni versione di Archicad su Windows, e per la più vecchia e la più recente su Mac. Una modifica solo a documentazione, test o esempi salta le build.</span>',
    '<b aria-hidden="true">2</b><strong>It is checked</strong><span>The examples, every check against the schemas of the commands it calls, the website\'s lists and the guardrails, all without Archicad.</span>':
        '<b aria-hidden="true">2</b><strong>Viene verificata</strong><span>Gli esempi, ogni controllo rispetto agli schemi dei comandi che chiama, gli elenchi del sito e i guardrails, tutto senza Archicad.</span>',
    '<b aria-hidden="true">3</b><strong>Claude reviews it</strong><span>The review bot reads it against the repository\'s rules and sets the <span class="mono">claude-review</span> status. Answer a finding in a comment and it looks again.</span>':
        '<b aria-hidden="true">3</b><strong>Claude la revisiona</strong><span>Il bot di revisione la confronta con le regole del repository e imposta lo stato <span class="mono">claude-review</span>. Rispondi a un rilievo in un commento e la riesamina.</span>',
    '<b aria-hidden="true">4</b><strong>Testers run it in Archicad</strong><span>With the <span class="mono">needs-test</span> label, which a maintainer sets, testers\' runners install its build and run its checks and the existing checks it reaches.</span>':
        '<b aria-hidden="true">4</b><strong>I tester la provano in Archicad</strong><span>Con l\'etichetta <span class="mono">needs-test</span>, che imposta un maintainer, i runner dei tester installano la sua build ed eseguono i suoi controlli e quelli esistenti che la modifica raggiunge.</span>',
    '<b aria-hidden="true">5</b><strong>It is merged</strong><span>Green builds, a passing review and a trusted tester\'s pass in the international Archicad: then auto-merge or a maintainer merges it.</span>':
        '<b aria-hidden="true">5</b><strong>Viene unita</strong><span>Build verdi, una revisione superata e il test superato da un tester fidato nell\'Archicad internazionale: poi la unisce l\'auto-merge o un maintainer.</span>',
    '<b aria-hidden="true">6</b><strong>It ships on Monday</strong><span>The weekly release puts your <span class="mono">Release-note:</span> line in its notes and thanks everyone whose pull request it carries.</span>':
        '<b aria-hidden="true">6</b><strong>Esce di lunedì</strong><span>La release settimanale mette la tua riga <span class="mono">Release-note:</span> nelle sue note e ringrazia tutti coloro di cui contiene una pull request.</span>',
    'The bots\' comments are part of the process, not a verdict on you, and a person reads every pull request too. Ask in the pull request itself, or on <a href="https://discord.gg/NAnSennmpY">Discord</a>.':
        'I commenti dei bot fanno parte del processo, non sono un giudizio su di te, e ogni pull request la legge anche una persona. Chiedi nella pull request stessa, o su <a href="https://discord.gg/NAnSennmpY">Discord</a>.',

    // Words to know
    'Words to know': 'Parole da conoscere',
    'Words you will <em>meet.</em>': 'Parole che <em>incontrerai.</em>',
    'The terms the code, the issues and this website use.':
        'I termini usati nel codice, nelle issue e in questo sito.',
    'Add-On': 'Add-On',
    'A plug-in compiled for one Archicad version: <span class="mono">.apx</span> on Windows, <span class="mono">.bundle</span> on macOS.':
        'Un plug-in compilato per una versione di Archicad: <span class="mono">.apx</span> su Windows, <span class="mono">.bundle</span> su macOS.',
    'DevKit': 'DevKit',
    'Graphisoft\'s C++ headers and libraries for add-ons, one per Archicad version.':
        'Gli header e le librerie C++ di Graphisoft per gli add-on, uno per ogni versione di Archicad.',
    'JSON command': 'Comando JSON',
    'A named request with JSON parameters and a JSON answer, sent to Archicad\'s port.':
        'Una richiesta con un nome, parametri JSON e una risposta JSON, inviata alla porta di Archicad.',
    'Schema': 'Schema',
    'What a command accepts and returns; the command reference and the Python client are built from it.':
        'Ciò che un comando accetta e restituisce; il riferimento dei comandi e il client Python sono costruiti a partire da esso.',
    'Official command': 'Comando ufficiale',
    'Built into Archicad, named <span class="mono">API.…</span>, and there without Tapir.':
        'Integrato in Archicad, con un nome <span class="mono">API.…</span>, e presente anche senza Tapir.',
    'Tapir command': 'Comando Tapir',
    'There only with the add-on, and sent through <span class="mono">API.ExecuteAddOnCommand</span>.':
        'Presente solo con l\'add-on, e inviato tramite <span class="mono">API.ExecuteAddOnCommand</span>.',
    'The Model Context Protocol, through which an AI app uses tools. The Tapir MCP server makes Tapir\'s commands into tools.':
        'Il Model Context Protocol, con cui un\'app di IA usa degli strumenti. Il server MCP di Tapir trasforma i comandi di Tapir in strumenti.',
    'Tapir\'s official Python client, which can also talk to several Archicads at once.':
        'Il client Python ufficiale di Tapir, che può anche parlare con più Archicad alla volta.',
    'uv and uvx': 'uv e uvx',
    'A Python launcher. The palette runs scripts with uv, and AI apps start the MCP server with uvx.':
        'Un launcher Python. La palette esegue gli script con uv, e le app di IA avviano il server MCP con uvx.',
    'Palette': 'Palette',
    'Tapir\'s window in Archicad that lists scripts and runs them.':
        'La finestra di Tapir in Archicad che elenca gli script e li esegue.',
    'Check': 'Controllo',
    'A test of a command, in <span class="mono">archicad-addon/Test/checks/</span>, played in a real Archicad.':
        'Un test di un comando, in <span class="mono">archicad-addon/Test/checks/</span>, eseguito in un vero Archicad.',
    'Test runner': 'Test runner',
    'A program testers run that installs a pull request\'s add-on in their Archicad and plays its checks.':
        'Un programma che i tester usano per installare l\'add-on di una pull request nel loro Archicad ed eseguirne i controlli.',

    // Next step
    'Next step': 'Passo successivo',
    'Code': 'Codice',
    'Read the code': 'Leggi il codice',
    'Start with AddOnMain.cpp and one of the command files, then pick an issue to work on.':
        'Inizia da AddOnMain.cpp e da uno dei file dei comandi, poi scegli una issue su cui lavorare.',
    'Open the repository': 'Apri il repository',
    'Read the contributing guide': 'Leggi la guida per contribuire'
});
