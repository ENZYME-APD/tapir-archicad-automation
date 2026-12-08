/* Italiano: the Tapir and AI page (ai/index.html). See ../README.md.
   The two prompts are translated too (an AI tool understands them in any language), the Python
   example stays as it is. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Tapir Archicad MCP server for Claude and ChatGPT | Tapir': 'Server MCP Tapir Archicad per Claude e ChatGPT | Tapir',
    'The free Tapir Archicad MCP server: connect Claude, ChatGPT, Codex, Antigravity or a local model (LM Studio, Ollama) to Archicad through Tapir in four steps, with a prompt to start with and how to let an AI write a script.':
        'Il server MCP gratuito Tapir Archicad: collega Claude, ChatGPT, Codex, Antigravity o un modello locale (LM Studio, Ollama) ad Archicad tramite Tapir in quattro passi, con un prompt per iniziare e come far scrivere uno script a un\'IA.',
    '<a href="../">Tapir</a> / AI': '<a href="../">Tapir</a> / IA',
    'Tapir and <em>AI.</em>': 'Tapir e <em>IA.</em>',
    'An AI assistant can read your Archicad project and change it through Tapir. You ask in plain words; it sends the commands to the Archicad running on your computer.':
        'Un assistente IA può leggere il tuo progetto Archicad e modificarlo tramite Tapir. Tu chiedi con parole semplici; lui invia i comandi all\'Archicad aperto sul tuo computer.',

    // Two ways
    'Two ways to <em>connect.</em>': 'Due modi per <em>collegarsi.</em>',
    'Both talk to the same Tapir commands on port 19723, on your own computer.':
        'Entrambi usano gli stessi comandi Tapir sulla porta 19723, sul tuo computer.',
    'While you chat': 'Mentre chatti',
    'An MCP server': 'Un server MCP',
    'The AI tool calls Tapir\'s commands itself, while you chat. Works with apps that support the Model Context Protocol (MCP), such as Claude, Antigravity, Codex, and local models in LM Studio or Ollama.':
        'Lo strumento di IA chiama da solo i comandi di Tapir mentre chatti. Funziona con le app che supportano il Model Context Protocol (MCP), come Claude, Antigravity, Codex e i modelli locali in LM Studio o Ollama.',
    'Set it up': 'Configuralo',
    'Any AI tool': 'Qualsiasi strumento di IA',
    'A script the AI writes': 'Uno script scritto dall\'IA',
    'Any AI tool can write a short Python script that sends Tapir commands. You read it, then run it from the Tapir palette or a terminal.':
        'Qualsiasi strumento di IA può scrivere un breve script Python che invia comandi Tapir. Tu lo leggi, poi lo esegui dalla palette di Tapir o da un terminale.',
    'How it works': 'Come funziona',

    // Set up the MCP server
    'Set up the MCP server': 'Configura il server MCP',
    'Connect it in <em>four steps.</em>': 'Collegalo in <em>quattro passi.</em>',
    'The steps use Claude; for Antigravity, Codex, local models and other apps, only step 2 changes (see below). There is nothing to program, and the first time takes about ten minutes.':
        'I passi usano Claude; per Antigravity, Codex, i modelli locali e le altre app cambia solo il passo 2 (vedi sotto). Non c\'è niente da programmare, e la prima volta ci vogliono una decina di minuti.',
    'Check what you need': 'Controlla cosa ti serve',
    '<strong>Archicad with Tapir:</strong> the Tapir Add-On loaded and a project open. Not yet? <a href="../start/#install">Install Tapir</a> first.':
        '<strong>Archicad con Tapir:</strong> l\'Add-On Tapir caricato e un progetto aperto. Non ancora? Prima <a href="../start/#install">installa Tapir</a>.',
    '<strong>uv:</strong> the tool that downloads and starts the MCP server. If you have run a script from the Tapir palette, it is already installed. If not, run the line below for your system, in PowerShell on Windows or in Terminal on macOS, then close that window.':
        '<strong>uv:</strong> lo strumento che scarica e avvia il server MCP. Se hai già eseguito uno script dalla palette di Tapir, è già installato. Altrimenti esegui la riga qui sotto per il tuo sistema, in PowerShell su Windows o nel Terminale su macOS, poi chiudi quella finestra.',
    '<strong>An AI app that works with MCP:</strong> Claude Desktop, Claude Code, Antigravity, Cursor, VS Code and others.':
        '<strong>Un\'app di IA che supporta MCP:</strong> Claude Desktop, Claude Code, Antigravity, Cursor, VS Code e altre.',
    'Add Tapir to Claude': 'Aggiungi Tapir a Claude',
    '<strong>Claude Desktop:</strong> open <em>Settings &gt; Developer</em> and click <em>Edit Config</em>. It shows the file <span class="mono">claude_desktop_config.json</span>; open it in a text editor.':
        '<strong>Claude Desktop:</strong> apri <em>Settings &gt; Developer</em> e fai clic su <em>Edit Config</em>. Mostra il file <span class="mono">claude_desktop_config.json</span>; aprilo in un editor di testo.',
    'Paste this into the file and save it. If the file already lists other servers, keep them: add only the <span class="mono">ArchicadTapir</span> entry inside <span class="mono">mcpServers</span>, with a comma after the entry before it.':
        'Incolla questo nel file e salvalo. Se il file elenca già altri server, tienili: aggiungi solo la voce <span class="mono">ArchicadTapir</span> dentro <span class="mono">mcpServers</span>, con una virgola dopo la voce precedente.',
    '<strong>Claude Code:</strong> run this one line in a terminal instead of editing a file.':
        '<strong>Claude Code:</strong> invece di modificare un file, esegui questa sola riga in un terminale.',
    '<strong>Other apps</strong>, such as Antigravity, Codex, LM Studio, Ollama, Cursor or VS Code: see <a href="#other-apps">Other AI apps</a> below.':
        '<strong>Altre app</strong>, come Antigravity, Codex, LM Studio, Ollama, Cursor o VS Code: vedi <a href="#other-apps">Altre app di IA</a> più sotto.',
    '<strong>Claude Desktop from the Microsoft Store</strong> does not read this file. Download <span class="mono">tapir-archicad.mcpb</span> from the server\'s <a href="https://github.com/SzamosiMate/tapir-archicad-MCP/releases/latest">latest release</a> and open it with Claude Desktop instead.':
        '<strong>Claude Desktop del Microsoft Store</strong> non legge questo file. Scarica invece <span class="mono">tapir-archicad.mcpb</span> dall\'<a href="https://github.com/SzamosiMate/tapir-archicad-MCP/releases/latest">ultima versione</a> del server e aprilo con Claude Desktop.',
    'Restart the app': 'Riavvia l\'app',
    'Quit the app completely and open it again: closing its window is not enough. On Windows, right-click the Claude icon next to the clock and choose <em>Quit</em>. The first start takes a minute while uv downloads the server.':
        'Chiudi del tutto l\'app e riaprila: chiuderne la finestra non basta. Su Windows, fai clic destro sull\'icona di Claude vicino all\'orologio e scegli <em>Quit</em>. Il primo avvio richiede un minuto, mentre uv scarica il server.',
    'Ask a first question': 'Fai una prima domanda',
    'With a project open in Archicad, start a new chat and ask the question below. The AI asks before it uses a Tapir tool; allow it. It answers with the open Archicad and its project name. Then try the <a href="#prompt">prompt to start with</a>.':
        'Con un progetto aperto in Archicad, inizia una nuova chat e fai la domanda qui sotto. L\'IA chiede prima di usare uno strumento di Tapir; consentilo. Risponde con l\'Archicad aperto e il nome del suo progetto. Poi prova il <a href="#prompt">prompt per iniziare</a>.',
    'a first test': 'un primo test',
    'What Archicad projects do I have open?': 'Quali progetti Archicad ho aperti?',
    'Problems and fixes': 'Problemi e soluzioni',
    'What you see': 'Cosa vedi',
    'What to do': 'Cosa fare',
    'The app cannot find <code>uvx</code>, or Tapir is not in its list of servers':
        'L\'app non trova <code>uvx</code>, oppure Tapir non è nel suo elenco di server',
    'An app started from the Start menu or the Dock may not find uv. Run <code>where uvx</code> (Windows) or <code>which uvx</code> (macOS) in a terminal and put the path it prints in place of <code>"uvx"</code>, for example <code>"C:\\\\Users\\\\you\\\\.local\\\\bin\\\\uvx.exe"</code>. In the file, write each backslash twice. Then restart the app.':
        'Un\'app avviata dal menu Start o dal Dock può non trovare uv. Esegui <code>where uvx</code> (Windows) o <code>which uvx</code> (macOS) in un terminale e metti il percorso che stampa al posto di <code>"uvx"</code>, per esempio <code>"C:\\\\Users\\\\you\\\\.local\\\\bin\\\\uvx.exe"</code>. Nel file, scrivi ogni barra rovesciata due volte. Poi riavvia l\'app.',
    'The app reports an error in the settings file': 'L\'app segnala un errore nel file delle impostazioni',
    'A comma or bracket is missing or one too many. Every server entry but the last ends with a comma, and every <code>{</code> has its <code>}</code>. Compare the file with the text in step 2.':
        'Manca una virgola o una parentesi, o ce n\'è una di troppo. Ogni voce di server tranne l\'ultima finisce con una virgola, e ogni <code>{</code> ha la sua <code>}</code>. Confronta il file con il testo del passo 2.',
    'The AI finds no Archicad': 'L\'IA non trova nessun Archicad',
    'Open a project in Archicad, and check that Tapir is loaded: it is listed in <em>Options &gt; Add-On Manager</em>. An Archicad without Tapir is reported as unavailable.':
        'Apri un progetto in Archicad e controlla che Tapir sia caricato: compare in <em>Opzioni &gt; Gestione Add-On</em>. Un Archicad senza Tapir risulta non disponibile.',
    'Something else': 'Altro',
    'The server writes a log to the folder <code>.tapir_mcp/logs</code> in your home folder. <a href="https://discord.gg/NAnSennmpY">Ask on Discord</a> with its last lines.':
        'Il server scrive un log nella cartella <code>.tapir_mcp/logs</code> della tua cartella utente. <a href="https://discord.gg/NAnSennmpY">Chiedi su Discord</a> con le sue ultime righe.',

    // Other AI apps
    'Antigravity, OpenAI and local models': 'Antigravity, OpenAI e modelli locali',
    'Other AI <em>apps.</em>': 'Altre app <em>di IA.</em>',
    'Steps 1, 3 and 4 above stay the same for every app; only where you add Tapir in step 2 changes.':
        'I passi 1, 3 e 4 qui sopra restano uguali per ogni app; cambia solo dove aggiungi Tapir al passo 2.',
    'OpenAI: Codex and ChatGPT': 'OpenAI: Codex e ChatGPT',
    '<strong>Codex</strong>, OpenAI\'s agent, starts the Tapir server on your computer: its app, the <span class="mono">codex</span> command and its editor extension all read the same settings file, <span class="mono">~/.codex/config.toml</span>. Run the command in the first box once in a terminal, or paste the second box into that file.':
        '<strong>Codex</strong>, l\'agente di OpenAI, avvia il server di Tapir sul tuo computer: la sua app, il comando <span class="mono">codex</span> e la sua estensione per editor leggono tutti lo stesso file di impostazioni, <span class="mono">~/.codex/config.toml</span>. Esegui una volta il comando del primo riquadro in un terminale, oppure incolla il secondo riquadro in quel file.',
    '<strong>Chats in ChatGPT</strong> reach only MCP servers on the internet, not the one on your computer. There, let ChatGPT <a href="../ai/#scripts">write a script</a> instead.':
        '<strong>Le chat di ChatGPT</strong> raggiungono solo server MCP su internet, non quello sul tuo computer. Lì, fai invece <a href="../ai/#scripts">scrivere uno script</a> a ChatGPT.',
    'Google: Antigravity': 'Google: Antigravity',
    'In <strong>Antigravity</strong>\'s Agent panel, click <em>…</em> at the top, then <em>MCP Servers</em>, <em>Manage MCP Servers</em> and <em>View raw config</em>. It opens the file <span class="mono">mcp_config.json</span>: paste the text in the box (the same as in step 2) and save. If the file already lists other servers, keep them, as in step 2.':
        'Nel pannello Agent di <strong>Antigravity</strong>, fai clic su <em>…</em> in alto, poi su <em>MCP Servers</em>, <em>Manage MCP Servers</em> e <em>View raw config</em>. Si apre il file <span class="mono">mcp_config.json</span>: incolla il testo del riquadro (lo stesso del passo 2) e salva. Se il file elenca già altri server, tienili, come al passo 2.',
    'Local models: LM Studio': 'Modelli locali: LM Studio',
    'With a local model, the AI runs on your own computer, so what it reads from your project stays there. <strong>LM Studio</strong> downloads open models and chats with them in one app, and connects to MCP servers from version 0.3.17.':
        'Con un modello locale l\'IA gira sul tuo computer, quindi ciò che legge dal tuo progetto resta lì. <strong>LM Studio</strong> scarica modelli aperti e ci chatta in un\'unica app, e si collega ai server MCP dalla versione 0.3.17.',
    'Open the <em>Program</em> tab in the right sidebar, click <em>Install &gt; Edit mcp.json</em>, paste the text in the box (the same as in step 2) and save. LM Studio shows each Tapir call and waits for you to allow it.':
        'Apri la scheda <em>Program</em> nella barra laterale destra, fai clic su <em>Install &gt; Edit mcp.json</em>, incolla il testo del riquadro (lo stesso del passo 2) e salva. LM Studio mostra ogni chiamata a Tapir e aspetta che tu la consenta.',
    'Local models: Ollama': 'Modelli locali: Ollama',
    '<strong>Ollama</strong> runs the model but does not connect to MCP servers itself. Its <span class="mono">ollama launch</span> command starts Claude Code or Codex on a local model instead, and they connect to Tapir: add Tapir to Claude Code once, then start it through Ollama. For Codex, add Tapir as above and run <span class="mono">ollama launch codex</span>.':
        '<strong>Ollama</strong> esegue il modello ma non si collega da solo ai server MCP. Il suo comando <span class="mono">ollama launch</span> avvia invece Claude Code o Codex con un modello locale, e loro si collegano a Tapir: aggiungi Tapir a Claude Code una volta, poi avvialo tramite Ollama. Per Codex, aggiungi Tapir come sopra ed esegui <span class="mono">ollama launch codex</span>.',
    'Set the context length to at least 64000 tokens in Ollama\'s settings; with less, the agent loses track of the task.':
        'Imposta la lunghezza del contesto ad almeno 64000 token nelle impostazioni di Ollama; con meno, l\'agente perde il filo del lavoro.',
    'Local models: Open WebUI': 'Modelli locali: Open WebUI',
    '<strong>Open WebUI</strong>, a chat page often used with Ollama, connects to MCP servers over HTTP only, from version 0.6.31. Start the Tapir server with the command in the box and keep that terminal open. Then, in Open WebUI\'s admin settings, add a server of the type <em>MCP (Streamable HTTP)</em> with the address <span class="mono">http://127.0.0.1:8000/mcp</span>. When Open WebUI runs in Docker, use <span class="mono">http://host.docker.internal:8000/mcp</span>.':
        '<strong>Open WebUI</strong>, una pagina di chat usata spesso con Ollama, si collega ai server MCP solo via HTTP, dalla versione 0.6.31. Avvia il server di Tapir con il comando del riquadro e lascia aperto quel terminale. Poi, nelle impostazioni di amministrazione di Open WebUI, aggiungi un server di tipo <em>MCP (Streamable HTTP)</em> con l\'indirizzo <span class="mono">http://127.0.0.1:8000/mcp</span>. Se Open WebUI gira in Docker, usa <span class="mono">http://host.docker.internal:8000/mcp</span>.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Which local model</strong> Choose a model that supports tools: ollama.com marks them <em>tools</em>. Small models often call Tapir\'s tools wrongly or not at all; models of about 20B parameters and more, such as gpt-oss:20b or qwen3, are far more reliable, and need a computer with enough memory for them.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Quale modello locale</strong> Scegli un modello che supporti gli strumenti: ollama.com li segna con <em>tools</em>. I modelli piccoli spesso chiamano male gli strumenti di Tapir, o non li chiamano affatto; quelli da circa 20B parametri in su, come gpt-oss:20b o qwen3, sono molto più affidabili e richiedono un computer con abbastanza memoria.',
    'More apps': 'Altre app',
    'App': 'App',
    'Where to add Tapir': 'Dove aggiungere Tapir',
    'The text of step 2, in the file <code>~/.cursor/mcp.json</code>.':
        'Il testo del passo 2, nel file <code>~/.cursor/mcp.json</code>.',
    'The <code>mcpServers</code> part of step 2, in the file <code>~/.gemini/settings.json</code>, next to the settings already in it.':
        'La parte <code>mcpServers</code> del passo 2, nel file <code>~/.gemini/settings.json</code>, accanto alle impostazioni già presenti.',
    'The command <em>MCP: Add Server</em>, type <em>stdio</em>, with the command <code>uvx --from tapir-archicad-mcp archicad-server</code>. In VS Code\'s own <code>mcp.json</code> the key is <code>servers</code>, not <code>mcpServers</code>.':
        'Il comando <em>MCP: Add Server</em>, tipo <em>stdio</em>, con il comando <code>uvx --from tapir-archicad-mcp archicad-server</code>. Nel <code>mcp.json</code> di VS Code la chiave è <code>servers</code>, non <code>mcpServers</code>.',
    'Goose, Cline, Continue and others': 'Goose, Cline, Continue e altre',
    'A server in the app\'s MCP settings with the command <code>uvx</code> and the arguments <code>--from tapir-archicad-mcp archicad-server</code>.':
        'Un server nelle impostazioni MCP dell\'app con il comando <code>uvx</code> e gli argomenti <code>--from tapir-archicad-mcp archicad-server</code>.',

    // MCP servers
    'MCP servers': 'Server MCP',
    'Tapir MCP <em>servers.</em>': 'Server MCP <em>per Tapir.</em>',
    'These are community projects, not part of Tapir. The steps above use tapir-archicad-MCP; a fork\'s README says how to set it up and what it does differently.':
        'Sono progetti della community, non parte di Tapir. I passi qui sopra usano tapir-archicad-MCP; il README di un fork spiega come configurarlo e cosa fa di diverso.',
    'By SzamosiMate': 'Di SzamosiMate',
    'The MCP server for Tapir that the others started from. It is also published on PyPI as the <span class="mono">tapir-archicad-mcp</span> package.':
        'Il server MCP per Tapir da cui sono partiti gli altri. È pubblicato anche su PyPI come pacchetto <span class="mono">tapir-archicad-mcp</span>.',
    'Its repository': 'Il suo repository',
    'The package on PyPI': 'Il pacchetto su PyPI',
    'By the community': 'Dalla community',
    'Its forks': 'I suoi fork',
    'Versions of it that others changed and published. Check when each was last updated.':
        'Versioni modificate e pubblicate da altri. Controlla quando ciascuna è stata aggiornata l\'ultima volta.',
    'See the forks': 'Vedi i fork',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Careful</strong> An MCP server can change your model. Try it on a copy of your project first, and read what the AI is about to do before you allow it.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> Attenzione</strong> Un server MCP può modificare il tuo modello. Provalo prima su una copia del progetto e leggi cosa sta per fare l\'IA prima di consentirlo.',

    // A prompt to start with
    'A prompt to start with': 'Un prompt per iniziare',
    'Start by <em>reading.</em>': 'Inizia <em>leggendo.</em>',
    'Open a project in Archicad, with the Tapir Add-On loaded, and give your AI tool this prompt. It only reads, so it is safe to try on any project.':
        'Apri un progetto in Archicad, con l\'Add-On Tapir caricato, e dai questo prompt al tuo strumento di IA. Legge soltanto, quindi puoi provarlo senza rischi su qualsiasi progetto.',
    'When the answer looks right, ask for a change in the same plain words, and say exactly which elements it may change: "Set the property X to Y on the selected walls only."':
        'Quando la risposta sembra corretta, chiedi una modifica con le stesse parole semplici e indica esattamente quali elementi può modificare: «Imposta la proprietà X a Y solo sui muri selezionati.»',
    'read only': 'sola lettura',
    'Use Tapir to look at the Archicad project I have open. Do not change anything; only read. 1. List the stories with their names and levels. 2. Count the walls, slabs, columns, doors and windows on each story. 3. Show the result as one table, one row per story. Tell me which Tapir commands you used.':
        'Usa Tapir per esaminare il progetto Archicad che ho aperto.\nNon modificare nulla; limitati a leggere.\n1. Elenca i piani con i loro nomi e le loro quote.\n2. Conta muri, solai, pilastri, porte e finestre su ogni piano.\n3. Mostra il risultato in un\'unica tabella, una riga per piano.\nDimmi quali comandi Tapir hai usato.',

    // Check the names first
    'Check the names first': 'Prima controlla i nomi',
    'Check names, <em>don\'t guess.</em>': 'Controlla i nomi, <em>non tirare a indovinare.</em>',
    'Your words rarely match the names in the project: "fire rating" may be a property called <span class="mono">FireRating</span> in one template and <span class="mono">Feuerwiderstand</span> in another, and "level 2" may be the story "02 First Floor". An AI that guesses the name still gets an answer, only a wrong one: no values found, so "no doors have a fire rating".':
        'Le tue parole raramente corrispondono ai nomi del progetto: “resistenza al fuoco” può essere una proprietà chiamata <span class="mono">FireRating</span> in un modello e <span class="mono">Feuerwiderstand</span> in un altro, e “livello 2” può essere il piano “02 First Floor”. Un’IA che tira a indovinare il nome ottiene comunque una risposta, solo sbagliata: nessun valore trovato, quindi “nessuna porta ha una resistenza al fuoco”.',
    '<b aria-hidden="true">1</b><strong>Look the words up first</strong><span>Before a command whose parameters come from your words (a story, property, classification, layer, building material, composite, surface, zone category or element type), the AI sends those words to <a href="../archicad-addon/#ResolveNames">ResolveNames</a>, with the kind of each when it knows it. It only reads.</span>':
        '<b aria-hidden="true">1</b><strong>Prima cerca le parole</strong><span>Prima di un comando i cui parametri vengono dalle tue parole (un piano, una proprietà, una classificazione, un layer, un materiale da costruzione, una struttura composta, una superficie, una categoria di zona o un tipo di elemento), l’IA invia quelle parole a <a href="../archicad-addon/#ResolveNames">ResolveNames</a>, con il tipo di ciascuna quando lo conosce. Il comando legge soltanto.</span>',
    '<b aria-hidden="true">2</b><strong>Use what it returns</strong><span><span class="mono">found</span>: the item named exactly so, with the ids the other commands take (story index, attribute id, elementType, propertyId, classification ids). <span class="mono">closeMatches</span>: only similar names, best first; the AI asks you which one you meant instead of picking one itself.</span>':
        '<b aria-hidden="true">2</b><strong>Usa ciò che restituisce</strong><span><span class="mono">found</span>: l’elemento con esattamente quel nome, con gli id che prendono gli altri comandi (indice del piano, id dell’attributo, elementType, propertyId, id di classificazione). <span class="mono">closeMatches</span>: solo nomi simili, i migliori per primi; l’IA ti chiede quale intendevi invece di sceglierne uno da sola.</span>',
    '<b aria-hidden="true">3</b><strong>Say "not in this project"</strong><span><span class="mono">notFound</span>: nothing in the project is close, so the project has no such item. The AI says "this project has no X" instead of guessing a name or reporting an empty result as the answer.</span>':
        '<b aria-hidden="true">3</b><strong>Di “non c’è in questo progetto”</strong><span><span class="mono">notFound</span>: nulla nel progetto ci si avvicina, quindi il progetto non ha un elemento simile. L’IA dice “questo progetto non ha X” invece di tirare a indovinare un nome o di dare un risultato vuoto come risposta.</span>',
    'Add these lines to your prompt, or to the instructions of your MCP server, so the AI checks the names every time. They work the same when the AI writes a script: the script sends <span class="mono">ResolveNames</span> first and stops with a message on <span class="mono">notFound</span>.':
        'Aggiungi queste righe al tuo prompt, o alle istruzioni del tuo server MCP, così l’IA controlla i nomi ogni volta. Funzionano allo stesso modo quando l’IA scrive uno script: lo script invia prima <span class="mono">ResolveNames</span> e si ferma con un messaggio su <span class="mono">notFound</span>.',
    'Before a change, ask for a preview. The commands that delete or replace, such as <a href="../archicad-addon/#DeleteElements">DeleteElements</a>, <a href="../archicad-addon/#DeleteAttributes">DeleteAttributes</a> and <a href="../archicad-addon/#DeleteAndReplaceAttributes">DeleteAndReplaceAttributes</a>, take <span class="mono">"dryRun": true</span>: nothing changes, and the response lists what would. The command reference says which commands have it.':
        'Prima di una modifica, chiedi un’anteprima. I comandi che eliminano o sostituiscono, come <a href="../archicad-addon/#DeleteElements">DeleteElements</a>, <a href="../archicad-addon/#DeleteAttributes">DeleteAttributes</a> e <a href="../archicad-addon/#DeleteAndReplaceAttributes">DeleteAndReplaceAttributes</a>, accettano <span class="mono">"dryRun": true</span>: non cambia nulla, e la risposta elenca cosa cambierebbe. Il riferimento dei comandi indica quali comandi lo hanno.',
    'add to any request': 'da aggiungere a ogni richiesta',
    'Before you use a name taken from my words (a story, property, classification, layer, building material, composite, surface, zone category or element type), check it with the Tapir command ResolveNames. - found: use the ids it returns. - closeMatches: ask me which one I mean. - notFound: tell me this project has no such item. Never guess a name. Before a command that deletes or replaces, run it with "dryRun": true if it has that input, and show me what it would change.':
        'Prima di usare un nome preso dalle mie parole (un piano,\nuna proprietà, una classificazione, un layer, un materiale\nda costruzione, una struttura composta, una superficie, una\ncategoria di zona o un tipo di elemento), controllalo con\nil comando Tapir ResolveNames.\n- found: usa gli id che restituisce.\n- closeMatches: chiedimi quale intendo.\n- notFound: dimmi che questo progetto non ha un elemento simile.\n  Non tirare mai a indovinare un nome.\nPrima di un comando che elimina o sostituisce, eseguilo con\n"dryRun": true se ha questo input, e mostrami cosa\ncambierebbe.',

    // When the AI writes a script
    'When the AI writes a script': 'Quando l\'IA scrive uno script',
    'Describe it, <em>run it.</em>': 'Descrivilo, <em>eseguilo.</em>',
    'Without an MCP server, describe the task, give the AI the command list, and run the script it writes.':
        'Senza un server MCP, descrivi il compito, dai all\'IA l\'elenco dei comandi ed esegui lo script che scrive.',
    '<b aria-hidden="true">1</b><strong>Describe what you want</strong><span>For example: "Extract all composite exterior walls on level 2 and calculate their net volume."</span>':
        '<b aria-hidden="true">1</b><strong>Descrivi cosa vuoi</strong><span>Per esempio: «Estrai tutti i muri esterni compositi del piano 2 e calcola il loro volume netto.»</span>',
    '<b aria-hidden="true">2</b><strong>Share the command list</strong><span>Give the AI the <a href="../archicad-addon/">command reference</a> and the working example below. Ask for Python\'s standard library only, on port 19723.</span>':
        '<b aria-hidden="true">2</b><strong>Condividi l\'elenco dei comandi</strong><span>Dai all\'IA il <a href="../archicad-addon/">riferimento dei comandi</a> e l\'esempio funzionante qui sotto. Chiedi di usare solo la libreria standard di Python, sulla porta 19723.</span>',
    '<b aria-hidden="true">3</b><strong>Read it, then run it</strong><span>Read the script before you run it, from the Tapir palette or a terminal. Try one that changes the model on a copy of your project first.</span>':
        '<b aria-hidden="true">3</b><strong>Leggilo, poi eseguilo</strong><span>Leggi lo script prima di eseguirlo dalla palette di Tapir o da un terminale. Prova prima su una copia del progetto uno script che modifica il modello.</span>',
    'for Claude or any AI tool': 'per Claude o qualsiasi strumento di IA',
    'Write a Python script that uses only the standard library and sends Tapir commands to Archicad on http://127.0.0.1:19723, like the example I attach. Use the Tapir command reference I attach. Extract all composite exterior walls on level 2 and calculate their net volume. Only read the model; change nothing.':
        'Scrivi uno script Python che usi solo la libreria\nstandard e invii comandi Tapir ad Archicad su\nhttp://127.0.0.1:19723, come l\'esempio che allego.\nUsa il riferimento dei comandi Tapir che allego.\n\nEstrai tutti i muri esterni compositi del piano 2\ne calcola il loro volume netto.\n\nLimitati a leggere il modello; non modificare nulla.',

    // Next step
    'Next step': 'Passo successivo',
    'Install Tapir': 'Installa Tapir',
    'Install Tapir, then give your AI tool the prompt above.': 'Installa Tapir, poi dai al tuo strumento di IA il prompt qui sopra.',
    'Get started': 'Inizia',
    'The command reference': 'Il riferimento dei comandi',
    'The list to give the AI: every command with its schema.': 'L\'elenco da dare all\'IA: ogni comando con il suo schema.',
    'Open the reference': 'Apri il riferimento',
    'Show what you built': 'Mostra cosa hai creato',
    'Ask about MCP servers and share your prompts.': 'Fai domande sui server MCP e condividi i tuoi prompt.',
    'Join Discord': 'Unisciti a Discord',

    // The drawn chat, and the folded commands and example
    'Ask in plain <em>words.</em>':
        'Chiedi con parole <em>tue.</em>',
    'You write what you want to know or change. The assistant asks Archicad through Tapir, shows you what it found, and asks before it changes anything.':
        'Scrivi cosa vuoi sapere o modificare. L\'assistente interroga Archicad tramite Tapir, ti mostra cosa ha trovato e chiede prima di modificare qualcosa.',
    'AI assistant':
        'Assistente IA',
    'Which doors on the ground floor have no fire rating?':
        'Quali porte del piano terra non hanno una resistenza al fuoco?',
    'Tapir: read the doors of the Ground Floor':
        'Tapir: leggere le porte del piano terra',
    'Allowed':
        'Consentito',
    '4 of the 6 doors have no fire rating: D02, D03, D05 and D06. I have selected them in Archicad. Shall I set their fire rating to 30 minutes?':
        '4 delle 6 porte non hanno una resistenza al fuoco: D02, D03, D05 e D06. Le ho selezionate in Archicad. Imposto una resistenza al fuoco di 30 minuti?',
    'Yes, all four.':
        'Sì, a tutte e quattro.',
    'Tapir: change the fire rating of 4 doors':
        'Tapir: modificare la resistenza al fuoco di 4 porte',
    'Done: D02, D03, D05 and D06 now have a fire rating of 30 minutes.':
        'Fatto: D02, D03, D05 e D06 hanno ora una resistenza al fuoco di 30 minuti.',
    'The ground floor plan with the four doors the assistant found marked: D02, D03, D05 and D06':
        'La pianta del piano terra con le quattro porte trovate dall\'assistente segnate: D02, D03, D05 e D06',
    'A drawn example. Your assistant\'s words will differ, but it works the same way: it reads first, and you allow each step.':
        'Un esempio disegnato. Il tuo assistente userà altre parole, ma lavora allo stesso modo: prima legge, e tu consenti ogni passaggio.',
    'Two ways to connect':
        'Due modi per collegarsi',
    'No uv yet? The line that installs it':
        'Non hai ancora uv? La riga che lo installa',
    'Show the line for Claude Code':
        'Mostra la riga per Claude Code',
    'Show the working example to give the AI':
        'Mostra l\'esempio funzionante da dare all\'IA',
    // Where each box goes
    'Paste into': 'Incolla in',
    'Or paste into': 'Oppure incolla in',
    'Run once in a terminal': 'Esegui una volta in un terminale',
    'Run in a terminal, each time': 'Esegui in un terminale, ogni volta',
    'Run in a terminal and keep it open': 'Esegui in un terminale e lascialo aperto',
    // The chat's plan: the room names of the home page's plan
    'Studio': 'Studio',
    'Office': 'Ufficio',
    'Meeting': 'Riunioni',
    'WC': 'WC',
    'Store': 'Deposito',
    'Kitchen': 'Cucina',
    'Corridor': 'Corridoio',
    // What to do with each code box
    'Run in PowerShell': 'Esegui in PowerShell',
    'Run in Terminal': 'Esegui nel Terminale',
    'Type in a new chat': 'Scrivi in una nuova chat',
    'Type in the chat': 'Scrivi nella chat',
    'Add to your message in the chat': 'Aggiungi al tuo messaggio nella chat',
    'Attach to your message, as tapir_example.py': 'Allega al tuo messaggio, come tapir_example.py',

    // Graphisoft's own AI (Archicad 30): the comparison with Tapir
    'Graphisoft’s own AI': 'L\'IA di Graphisoft',
    'Graphisoft’s own <em>AI.</em>': 'L\'IA di <em>Graphisoft.</em>',
    'Archicad 30 brings Graphisoft’s own MCP support, in beta: an AI Assistant inside Archicad, and a server that desktop AI apps connect to. It works next to Tapir, not instead of it.':
        'Archicad 30 porta il supporto MCP di Graphisoft, in beta: un AI Assistant dentro Archicad e un server a cui si collegano le app di IA desktop. Funziona accanto a Tapir, non al suo posto.',
    'Graphisoft’s Archicad MCP and Tapir': 'Archicad MCP di Graphisoft e Tapir',
    'Topic': 'Argomento',
    'Graphisoft’s Archicad MCP (Beta)': 'Archicad MCP di Graphisoft (beta)',
    'Tapir with an MCP server': 'Tapir con un server MCP',
    'Archicad versions': 'Versioni di Archicad',
    'What it costs': 'Quanto costa',
    'An Archicad Collaborate or Max subscription, and AI credits':
        'Un abbonamento Archicad Collaborate o Max e crediti IA',
    'Free and open source: no plan or credits needed': 'Gratuito e open source: nessun piano né crediti',
    'AI apps': 'App di IA',
    'Archicad’s own AI Assistant, or Claude Desktop, Cursor and other MCP apps, or a local model':
        'L\'AI Assistant di Archicad, oppure Claude Desktop, Cursor e altre app MCP, oppure un modello locale',
    'Claude, Codex, Antigravity, Cursor and other MCP apps, or a local model':
        'Claude, Codex, Antigravity, Cursor e altre app MCP, oppure un modello locale',
    'What the AI can do': 'Cosa può fare l\'IA',
    'Read elements, and change their properties, parameters and attributes after a preview. Graphisoft lists door, window and object parameters among its limits.':
        'Leggere gli elementi e modificarne proprietà, parametri e attributi dopo un’anteprima. Graphisoft indica i parametri di porte, finestre e oggetti tra i suoi limiti.',
    'More than 800 commands: create walls, slabs, zones and objects, change element settings, properties and classifications, and work with views, layouts and issues.':
        'Più di 800 comandi: creare muri, solai, zone e oggetti, modificare impostazioni, proprietà e classificazioni degli elementi, e lavorare con viste, layout e issue.',
    'Status': 'Stato',
    'Beta': 'Beta',
    'A new release every week': 'Una nuova versione ogni settimana',
    '<strong>Use both.</strong> An AI app can connect to Graphisoft’s server and a Tapir MCP server at the same time, and use whichever has the command it needs.':
        '<strong>Usali entrambi.</strong> Un\'app di IA può collegarsi allo stesso tempo al server di Graphisoft e a un server MCP di Tapir, e usare quello che ha il comando che le serve.',
    'From Graphisoft’s <a href="https://www.graphisoft.com/en-us/plans-and-products/ai-solutions/">AI Solutions</a> page and the <a href="https://help.graphisoft.com/AC/30/INT/Topics/001_GettingHelp/AI_Assistant/ManageElementsMCP.html">Archicad 30 help</a>, December 2026. Both are in beta and may change.':
        'Dalla pagina <a href="https://www.graphisoft.com/en-us/plans-and-products/ai-solutions/">AI Solutions</a> di Graphisoft e dalla <a href="https://help.graphisoft.com/AC/30/INT/Topics/001_GettingHelp/AI_Assistant/ManageElementsMCP.html">guida di Archicad 30</a>, dicembre 2026. Entrambi sono in beta e possono cambiare.',
    'Discord': 'Discord',
    'Every Archicad version Tapir supports': 'Tutte le versioni di Archicad supportate da Tapir',
    'AI in Archicad: MCP server or AI-written scripts | Tapir': 'IA in Archicad: server MCP o script scritti dall\'IA | Tapir',
    'Ask the AI to check the names it takes from your words before it uses them: <a href="../mcp/#names">check names, don\'t guess</a> works for scripts too.': 'Chiedi all\'IA di controllare i nomi che prende dalle tue parole prima di usarli: <a href="../mcp/#names">controlla i nomi, non tirare a indovinare</a> vale anche per gli script.',
    'Two ways to use Claude, ChatGPT or a local model with Archicad through Tapir: the Tapir Archicad MCP server, which the AI uses while you chat, or a Python script the AI writes and you run.': 'Due modi per usare Claude, ChatGPT o un modello locale con Archicad tramite Tapir: il server MCP Tapir Archicad, che l\'IA usa mentre chatti, oppure uno script Python che l\'IA scrive e tu esegui.'
});
