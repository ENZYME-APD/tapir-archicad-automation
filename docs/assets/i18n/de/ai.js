/* Deutsch: the Tapir and AI page (ai/index.html). See ../README.md.
   The two prompts are translated too (an AI tool understands them in any language), the Python
   example stays as it is. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Tapir Archicad MCP server for Claude and ChatGPT | Tapir': 'Tapir-Archicad-MCP-Server für Claude und ChatGPT | Tapir',
    'The free Tapir Archicad MCP server: connect Claude, ChatGPT, Codex, Antigravity or a local model (LM Studio, Ollama) to Archicad through Tapir in four steps, with a prompt to start with and how to let an AI write a script.':
        'Der kostenlose Tapir-Archicad-MCP-Server: Claude, ChatGPT, Codex, Antigravity oder ein lokales Modell (LM Studio, Ollama) in vier Schritten über Tapir mit Archicad verbinden, mit einem Prompt für den Anfang und wie Sie eine KI ein Skript schreiben lassen.',
    '<a href="../">Tapir</a> / AI': '<a href="../">Tapir</a> / KI',
    'Tapir and <em>AI.</em>': 'Tapir und <em>KI.</em>',
    'An AI assistant can read your Archicad project and change it through Tapir. You ask in plain words; it sends the commands to the Archicad running on your computer.':
        'Ein KI-Assistent kann Ihr Archicad-Projekt über Tapir lesen und ändern. Sie fragen in einfachen Worten; er sendet die Befehle an das Archicad auf Ihrem Computer.',

    // Two ways
    'Two ways to <em>connect.</em>': 'Zwei Wege zur <em>Verbindung.</em>',
    'Both talk to the same Tapir commands on port 19723, on your own computer.':
        'Beide nutzen dieselben Tapir-Befehle auf Port 19723, auf Ihrem eigenen Computer.',
    'While you chat': 'Während Sie chatten',
    'An MCP server': 'Ein MCP-Server',
    'The AI tool calls Tapir\'s commands itself, while you chat. Works with apps that support the Model Context Protocol (MCP), such as Claude, Antigravity, Codex, and local models in LM Studio or Ollama.':
        'Das KI-Werkzeug ruft die Befehle von Tapir selbst auf, während Sie chatten. Funktioniert mit Apps, die das Model Context Protocol (MCP) unterstützen, etwa Claude, Antigravity, Codex und lokalen Modellen in LM Studio oder Ollama.',
    'Set it up': 'Einrichten',
    'Any AI tool': 'Jedes KI-Werkzeug',
    'A script the AI writes': 'Ein Skript, das die KI schreibt',
    'Any AI tool can write a short Python script that sends Tapir commands. You read it, then run it from the Tapir palette or a terminal.':
        'Jedes KI-Werkzeug kann ein kurzes Python-Skript schreiben, das Tapir-Befehle sendet. Sie lesen es und führen es dann aus der Tapir-Palette oder einem Terminal aus.',
    'How it works': 'So funktioniert es',

    // Set up the MCP server
    'Set up the MCP server': 'Den MCP-Server einrichten',
    'Connect it in <em>four steps.</em>': 'In <em>vier Schritten verbinden.</em>',
    'The steps use Claude; for Antigravity, Codex, local models and other apps, only step 2 changes (see below). There is nothing to program, and the first time takes about ten minutes.':
        'Die Schritte verwenden Claude; für Antigravity, Codex, lokale Modelle und andere Apps ändert sich nur Schritt 2 (siehe unten). Programmieren müssen Sie nichts, und beim ersten Mal dauert es etwa zehn Minuten.',
    'Check what you need': 'Prüfen, was Sie brauchen',
    '<strong>Archicad with Tapir:</strong> the Tapir Add-On loaded and a project open. Not yet? <a href="../start/#install">Install Tapir</a> first.':
        '<strong>Archicad mit Tapir:</strong> das Tapir-Add-On geladen und ein Projekt geöffnet. Noch nicht? Zuerst <a href="../start/#install">Tapir installieren</a>.',
    '<strong>uv:</strong> the tool that downloads and starts the MCP server. If you have run a script from the Tapir palette, it is already installed. If not, run the line below for your system, in PowerShell on Windows or in Terminal on macOS, then close that window.':
        '<strong>uv:</strong> das Werkzeug, das den MCP-Server herunterlädt und startet. Wenn Sie schon ein Skript aus der Tapir-Palette ausgeführt haben, ist es bereits installiert. Sonst führen Sie die Zeile unten für Ihr System aus, unter Windows in PowerShell, unter macOS im Terminal, und schließen dann dieses Fenster.',
    '<strong>An AI app that works with MCP:</strong> Claude Desktop, Claude Code, Antigravity, Cursor, VS Code and others.':
        '<strong>Eine KI-App, die MCP unterstützt:</strong> Claude Desktop, Claude Code, Antigravity, Cursor, VS Code und andere.',
    'Add Tapir to Claude': 'Tapir zu Claude hinzufügen',
    '<strong>Claude Desktop:</strong> open <em>Settings &gt; Developer</em> and click <em>Edit Config</em>. It shows the file <span class="mono">claude_desktop_config.json</span>; open it in a text editor.':
        '<strong>Claude Desktop:</strong> Öffnen Sie <em>Settings &gt; Developer</em> und klicken Sie auf <em>Edit Config</em>. Das zeigt die Datei <span class="mono">claude_desktop_config.json</span>; öffnen Sie sie in einem Texteditor.',
    'Paste this into the file and save it. If the file already lists other servers, keep them: add only the <span class="mono">ArchicadTapir</span> entry inside <span class="mono">mcpServers</span>, with a comma after the entry before it.':
        'Fügen Sie dies in die Datei ein und speichern Sie sie. Stehen schon andere Server in der Datei, behalten Sie sie: Fügen Sie nur den Eintrag <span class="mono">ArchicadTapir</span> innerhalb von <span class="mono">mcpServers</span> hinzu, mit einem Komma nach dem Eintrag davor.',
    '<strong>Claude Code:</strong> run this one line in a terminal instead of editing a file.':
        '<strong>Claude Code:</strong> Führen Sie statt der Datei diese eine Zeile in einem Terminal aus.',
    '<strong>Other apps</strong>, such as Antigravity, Codex, LM Studio, Ollama, Cursor or VS Code: see <a href="#other-apps">Other AI apps</a> below.':
        '<strong>Andere Apps</strong>, etwa Antigravity, Codex, LM Studio, Ollama, Cursor oder VS Code: siehe <a href="#other-apps">Andere KI-Apps</a> weiter unten.',
    '<strong>Claude Desktop from the Microsoft Store</strong> does not read this file. Download <span class="mono">tapir-archicad.mcpb</span> from the server\'s <a href="https://github.com/SzamosiMate/tapir-archicad-MCP/releases/latest">latest release</a> and open it with Claude Desktop instead.':
        '<strong>Claude Desktop aus dem Microsoft Store</strong> liest diese Datei nicht. Laden Sie stattdessen <span class="mono">tapir-archicad.mcpb</span> aus der <a href="https://github.com/SzamosiMate/tapir-archicad-MCP/releases/latest">neuesten Version</a> des Servers herunter und öffnen Sie es mit Claude Desktop.',
    'Restart the app': 'Die App neu starten',
    'Quit the app completely and open it again: closing its window is not enough. On Windows, right-click the Claude icon next to the clock and choose <em>Quit</em>. The first start takes a minute while uv downloads the server.':
        'Beenden Sie die App ganz und öffnen Sie sie wieder: Das Fenster zu schließen reicht nicht. Unter Windows klicken Sie mit der rechten Maustaste auf das Claude-Symbol neben der Uhr und wählen <em>Quit</em>. Der erste Start dauert eine Minute, während uv den Server herunterlädt.',
    'Ask a first question': 'Eine erste Frage stellen',
    'With a project open in Archicad, start a new chat and ask the question below. The AI asks before it uses a Tapir tool; allow it. It answers with the open Archicad and its project name. Then try the <a href="#prompt">prompt to start with</a>.':
        'Öffnen Sie ein Projekt in Archicad, beginnen Sie einen neuen Chat und stellen Sie die Frage unten. Die KI fragt, bevor sie ein Tapir-Werkzeug benutzt; erlauben Sie es. Sie antwortet mit dem geöffneten Archicad und dem Projektnamen. Probieren Sie dann das <a href="#prompt">Prompt für den Anfang</a>.',
    'a first test': 'ein erster Test',
    'What Archicad projects do I have open?': 'Welche Archicad-Projekte habe ich geöffnet?',
    'Problems and fixes': 'Probleme und Lösungen',
    'What you see': 'Was Sie sehen',
    'What to do': 'Was zu tun ist',
    'The app cannot find <code>uvx</code>, or Tapir is not in its list of servers':
        'Die App findet <code>uvx</code> nicht, oder Tapir fehlt in ihrer Liste der Server',
    'An app started from the Start menu or the Dock may not find uv. Run <code>where uvx</code> (Windows) or <code>which uvx</code> (macOS) in a terminal and put the path it prints in place of <code>"uvx"</code>, for example <code>"C:\\\\Users\\\\you\\\\.local\\\\bin\\\\uvx.exe"</code>. In the file, write each backslash twice. Then restart the app.':
        'Eine App, die aus dem Startmenü oder dem Dock gestartet wird, findet uv womöglich nicht. Führen Sie in einem Terminal <code>where uvx</code> (Windows) oder <code>which uvx</code> (macOS) aus und setzen Sie den ausgegebenen Pfad an die Stelle von <code>"uvx"</code>, zum Beispiel <code>"C:\\\\Users\\\\you\\\\.local\\\\bin\\\\uvx.exe"</code>. Schreiben Sie in der Datei jeden Backslash doppelt. Starten Sie dann die App neu.',
    'The app reports an error in the settings file': 'Die App meldet einen Fehler in der Einstellungsdatei',
    'A comma or bracket is missing or one too many. Every server entry but the last ends with a comma, and every <code>{</code> has its <code>}</code>. Compare the file with the text in step 2.':
        'Ein Komma oder eine Klammer fehlt oder ist zu viel. Jeder Server-Eintrag außer dem letzten endet mit einem Komma, und zu jeder <code>{</code> gehört eine <code>}</code>. Vergleichen Sie die Datei mit dem Text in Schritt 2.',
    'The AI finds no Archicad': 'Die KI findet kein Archicad',
    'Open a project in Archicad, and check that Tapir is loaded: it is listed in <em>Options &gt; Add-On Manager</em>. An Archicad without Tapir is reported as unavailable.':
        'Öffnen Sie ein Projekt in Archicad und prüfen Sie, ob Tapir geladen ist: Es steht unter <em>Optionen &gt; Add-On-Verwaltung</em>. Ein Archicad ohne Tapir wird als nicht verfügbar gemeldet.',
    'Something else': 'Etwas anderes',
    'The server writes a log to the folder <code>.tapir_mcp/logs</code> in your home folder. <a href="https://discord.gg/NAnSennmpY">Ask on Discord</a> with its last lines.':
        'Der Server schreibt ein Protokoll in den Ordner <code>.tapir_mcp/logs</code> in Ihrem Benutzerordner. <a href="https://discord.gg/NAnSennmpY">Fragen Sie auf Discord</a> mit seinen letzten Zeilen.',

    // Other AI apps
    'Antigravity, OpenAI and local models': 'Antigravity, OpenAI und lokale Modelle',
    'Other AI <em>apps.</em>': 'Andere KI-<em>Apps.</em>',
    'Steps 1, 3 and 4 above stay the same for every app; only where you add Tapir in step 2 changes.':
        'Die Schritte 1, 3 und 4 oben bleiben für jede App gleich; nur wo Sie Tapir in Schritt 2 hinzufügen, ändert sich.',
    'OpenAI: Codex and ChatGPT': 'OpenAI: Codex und ChatGPT',
    '<strong>Codex</strong>, OpenAI\'s agent, starts the Tapir server on your computer: its app, the <span class="mono">codex</span> command and its editor extension all read the same settings file, <span class="mono">~/.codex/config.toml</span>. Run the command in the first box once in a terminal, or paste the second box into that file.':
        '<strong>Codex</strong>, der Agent von OpenAI, startet den Tapir-Server auf Ihrem Computer: seine App, der Befehl <span class="mono">codex</span> und seine Editor-Erweiterung lesen alle dieselbe Einstellungsdatei, <span class="mono">~/.codex/config.toml</span>. Führen Sie den Befehl im ersten Kasten einmal in einem Terminal aus, oder fügen Sie den zweiten Kasten in diese Datei ein.',
    '<strong>Chats in ChatGPT</strong> reach only MCP servers on the internet, not the one on your computer. There, let ChatGPT <a href="../ai/#scripts">write a script</a> instead.':
        '<strong>Chats in ChatGPT</strong> erreichen nur MCP-Server im Internet, nicht den auf Ihrem Computer. Lassen Sie ChatGPT dort stattdessen <a href="../ai/#scripts">ein Skript schreiben</a>.',
    'Google: Antigravity': 'Google: Antigravity',
    'In <strong>Antigravity</strong>\'s Agent panel, click <em>…</em> at the top, then <em>MCP Servers</em>, <em>Manage MCP Servers</em> and <em>View raw config</em>. It opens the file <span class="mono">mcp_config.json</span>: paste the text in the box (the same as in step 2) and save. If the file already lists other servers, keep them, as in step 2.':
        'Klicken Sie im Agent-Bereich von <strong>Antigravity</strong> oben auf <em>…</em>, dann auf <em>MCP Servers</em>, <em>Manage MCP Servers</em> und <em>View raw config</em>. Das öffnet die Datei <span class="mono">mcp_config.json</span>: Fügen Sie den Text im Kasten ein (derselbe wie in Schritt 2) und speichern Sie. Stehen schon andere Server in der Datei, behalten Sie sie, wie in Schritt 2.',
    'Local models: LM Studio': 'Lokale Modelle: LM Studio',
    'With a local model, the AI runs on your own computer, so what it reads from your project stays there. <strong>LM Studio</strong> downloads open models and chats with them in one app, and connects to MCP servers from version 0.3.17.':
        'Mit einem lokalen Modell läuft die KI auf Ihrem eigenen Computer, und was sie aus Ihrem Projekt liest, bleibt dort. <strong>LM Studio</strong> lädt offene Modelle herunter und chattet mit ihnen in einer App; ab Version 0.3.17 verbindet es sich mit MCP-Servern.',
    'Open the <em>Program</em> tab in the right sidebar, click <em>Install &gt; Edit mcp.json</em>, paste the text in the box (the same as in step 2) and save. LM Studio shows each Tapir call and waits for you to allow it.':
        'Öffnen Sie rechts in der Seitenleiste den Reiter <em>Program</em>, klicken Sie auf <em>Install &gt; Edit mcp.json</em>, fügen Sie den Text im Kasten ein (derselbe wie in Schritt 2) und speichern Sie. LM Studio zeigt jeden Tapir-Aufruf und wartet, bis Sie ihn erlauben.',
    'Local models: Ollama': 'Lokale Modelle: Ollama',
    '<strong>Ollama</strong> runs the model but does not connect to MCP servers itself. Its <span class="mono">ollama launch</span> command starts Claude Code or Codex on a local model instead, and they connect to Tapir: add Tapir to Claude Code once, then start it through Ollama. For Codex, add Tapir as above and run <span class="mono">ollama launch codex</span>.':
        '<strong>Ollama</strong> führt das Modell aus, verbindet sich aber selbst nicht mit MCP-Servern. Sein Befehl <span class="mono">ollama launch</span> startet stattdessen Claude Code oder Codex mit einem lokalen Modell, und diese verbinden sich mit Tapir: Fügen Sie Tapir einmal zu Claude Code hinzu und starten Sie es dann über Ollama. Für Codex fügen Sie Tapir wie oben hinzu und führen <span class="mono">ollama launch codex</span> aus.',
    'Set the context length to at least 64000 tokens in Ollama\'s settings; with less, the agent loses track of the task.':
        'Stellen Sie in den Einstellungen von Ollama eine Kontextlänge von mindestens 64000 Tokens ein; mit weniger verliert der Agent den Faden.',
    'Local models: Open WebUI': 'Lokale Modelle: Open WebUI',
    '<strong>Open WebUI</strong>, a chat page often used with Ollama, connects to MCP servers over HTTP only, from version 0.6.31. Start the Tapir server with the command in the box and keep that terminal open. Then, in Open WebUI\'s admin settings, add a server of the type <em>MCP (Streamable HTTP)</em> with the address <span class="mono">http://127.0.0.1:8000/mcp</span>. When Open WebUI runs in Docker, use <span class="mono">http://host.docker.internal:8000/mcp</span>.':
        '<strong>Open WebUI</strong>, eine Chat-Seite, die oft mit Ollama genutzt wird, verbindet sich ab Version 0.6.31 nur über HTTP mit MCP-Servern. Starten Sie den Tapir-Server mit dem Befehl im Kasten und lassen Sie dieses Terminal offen. Fügen Sie dann in den Admin-Einstellungen von Open WebUI einen Server vom Typ <em>MCP (Streamable HTTP)</em> mit der Adresse <span class="mono">http://127.0.0.1:8000/mcp</span> hinzu. Läuft Open WebUI in Docker, verwenden Sie <span class="mono">http://host.docker.internal:8000/mcp</span>.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Which local model</strong> Choose a model that supports tools: ollama.com marks them <em>tools</em>. Small models often call Tapir\'s tools wrongly or not at all; models of about 20B parameters and more, such as gpt-oss:20b or qwen3, are far more reliable, and need a computer with enough memory for them.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Welches lokale Modell</strong> Wählen Sie ein Modell, das Werkzeuge unterstützt: ollama.com kennzeichnet sie mit <em>tools</em>. Kleine Modelle rufen die Werkzeuge von Tapir oft falsch oder gar nicht auf; Modelle ab etwa 20B Parametern, etwa gpt-oss:20b oder qwen3, sind deutlich zuverlässiger und brauchen einen Computer mit genug Speicher dafür.',
    'More apps': 'Weitere Apps',
    'App': 'App',
    'Where to add Tapir': 'Wo Sie Tapir hinzufügen',
    'The text of step 2, in the file <code>~/.cursor/mcp.json</code>.':
        'Der Text aus Schritt 2, in der Datei <code>~/.cursor/mcp.json</code>.',
    'The <code>mcpServers</code> part of step 2, in the file <code>~/.gemini/settings.json</code>, next to the settings already in it.':
        'Der Teil <code>mcpServers</code> aus Schritt 2, in der Datei <code>~/.gemini/settings.json</code>, neben den Einstellungen, die schon darin stehen.',
    'The command <em>MCP: Add Server</em>, type <em>stdio</em>, with the command <code>uvx --from tapir-archicad-mcp archicad-server</code>. In VS Code\'s own <code>mcp.json</code> the key is <code>servers</code>, not <code>mcpServers</code>.':
        'Der Befehl <em>MCP: Add Server</em>, Typ <em>stdio</em>, mit dem Befehl <code>uvx --from tapir-archicad-mcp archicad-server</code>. In der eigenen <code>mcp.json</code> von VS Code heißt der Schlüssel <code>servers</code>, nicht <code>mcpServers</code>.',
    'Goose, Cline, Continue and others': 'Goose, Cline, Continue und andere',
    'A server in the app\'s MCP settings with the command <code>uvx</code> and the arguments <code>--from tapir-archicad-mcp archicad-server</code>.':
        'Ein Server in den MCP-Einstellungen der App mit dem Befehl <code>uvx</code> und den Argumenten <code>--from tapir-archicad-mcp archicad-server</code>.',

    // MCP servers
    'MCP servers': 'MCP-Server',
    'Tapir MCP <em>servers.</em>': 'Tapir-MCP-<em>Server.</em>',
    'These are community projects, not part of Tapir. The steps above use tapir-archicad-MCP; a fork\'s README says how to set it up and what it does differently.':
        'Das sind Community-Projekte, nicht Teil von Tapir. Die Schritte oben verwenden tapir-archicad-MCP; die README eines Forks sagt, wie man ihn einrichtet und was er anders macht.',
    'By SzamosiMate': 'Von SzamosiMate',
    'The MCP server for Tapir that the others started from. It is also published on PyPI as the <span class="mono">tapir-archicad-mcp</span> package.':
        'Der MCP-Server für Tapir, von dem die anderen ausgingen. Er ist auch auf PyPI als Paket <span class="mono">tapir-archicad-mcp</span> veröffentlicht.',
    'Its repository': 'Sein Repository',
    'The package on PyPI': 'Das Paket auf PyPI',
    'By the community': 'Von der Community',
    'Its forks': 'Seine Forks',
    'Versions of it that others changed and published. Check when each was last updated.':
        'Versionen davon, die andere geändert und veröffentlicht haben. Prüfen Sie, wann jede zuletzt aktualisiert wurde.',
    'See the forks': 'Zu den Forks',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Careful</strong> An MCP server can change your model. Try it on a copy of your project first, and read what the AI is about to do before you allow it.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> Vorsicht</strong> Ein MCP-Server kann Ihr Modell ändern. Probieren Sie ihn zuerst an einer Kopie Ihres Projekts aus, und lesen Sie, was die KI vorhat, bevor Sie es erlauben.',

    // A prompt to start with
    'A prompt to start with': 'Ein Prompt für den Anfang',
    'Start by <em>reading.</em>': 'Erst <em>lesen.</em>',
    'Open a project in Archicad, with the Tapir Add-On loaded, and give your AI tool this prompt. It only reads, so it is safe to try on any project.':
        'Öffnen Sie ein Projekt in Archicad mit geladenem Tapir-Add-On und geben Sie Ihrem KI-Werkzeug diesen Prompt. Er liest nur, Sie können ihn also gefahrlos an jedem Projekt ausprobieren.',
    'When the answer looks right, ask for a change in the same plain words, and say exactly which elements it may change: "Set the property X to Y on the selected walls only."':
        'Wenn die Antwort stimmt, bitten Sie in denselben einfachen Worten um eine Änderung und sagen Sie genau, welche Elemente sie ändern darf: „Setze die Eigenschaft X nur bei den ausgewählten Wänden auf Y.“',
    'read only': 'nur lesen',
    'Use Tapir to look at the Archicad project I have open. Do not change anything; only read. 1. List the stories with their names and levels. 2. Count the walls, slabs, columns, doors and windows on each story. 3. Show the result as one table, one row per story. Tell me which Tapir commands you used.':
        'Sieh dir mit Tapir das Archicad-Projekt an, das ich geöffnet habe.\nÄndere nichts; lies nur.\n1. Liste die Geschosse mit ihren Namen und Höhen auf.\n2. Zähle die Wände, Decken, Stützen, Türen und Fenster in jedem Geschoss.\n3. Zeige das Ergebnis als eine Tabelle, eine Zeile je Geschoss.\nSag mir, welche Tapir-Befehle du benutzt hast.',

    // Check the names first
    'Check the names first': 'Zuerst die Namen prüfen',
    'Check names, <em>don\'t guess.</em>': 'Namen prüfen, <em>nicht raten.</em>',
    'Your words rarely match the names in the project: "fire rating" may be a property called <span class="mono">FireRating</span> in one template and <span class="mono">Feuerwiderstand</span> in another, and "level 2" may be the story "02 First Floor". An AI that guesses the name still gets an answer, only a wrong one: no values found, so "no doors have a fire rating".':
        'Ihre Worte stimmen selten mit den Namen im Projekt überein: „Brandschutzklasse“ kann in einer Vorlage eine Eigenschaft namens <span class="mono">FireRating</span> sein und in einer anderen <span class="mono">Feuerwiderstand</span>, und „Ebene 2“ kann das Geschoss „02 First Floor“ sein. Eine KI, die den Namen rät, bekommt trotzdem eine Antwort, nur eine falsche: keine Werte gefunden, also „keine Tür hat eine Brandschutzklasse“.',
    '<b aria-hidden="true">1</b><strong>Look the words up first</strong><span>Before a command whose parameters come from your words (a story, property, classification, layer, building material, composite, surface, zone category or element type), the AI sends those words to <a href="../archicad-addon/#ResolveNames">ResolveNames</a>, with the kind of each when it knows it. It only reads.</span>':
        '<b aria-hidden="true">1</b><strong>Zuerst die Wörter nachschlagen</strong><span>Vor einem Befehl, dessen Parameter aus Ihren Worten stammen (ein Geschoss, eine Eigenschaft, Klassifizierung, Ebene, ein Baustoff, mehrschichtiges Bauteil, eine Oberfläche, Zonenkategorie oder ein Elementtyp), schickt die KI diese Wörter an <a href="../archicad-addon/#ResolveNames">ResolveNames</a>, mit der Art jedes Worts, wenn sie sie kennt. Der Befehl liest nur.</span>',
    '<b aria-hidden="true">2</b><strong>Use what it returns</strong><span><span class="mono">found</span>: the item named exactly so, with the ids the other commands take (story index, attribute id, elementType, propertyId, classification ids). <span class="mono">closeMatches</span>: only similar names, best first; the AI asks you which one you meant instead of picking one itself.</span>':
        '<b aria-hidden="true">2</b><strong>Verwenden, was er zurückgibt</strong><span><span class="mono">found</span>: das Element mit genau diesem Namen, mit den IDs, die die anderen Befehle nehmen (Geschossindex, Attribut-ID, elementType, propertyId, Klassifizierungs-IDs). <span class="mono">closeMatches</span>: nur ähnliche Namen, die besten zuerst; die KI fragt Sie, welchen Sie meinten, statt selbst einen auszuwählen.</span>',
    '<b aria-hidden="true">3</b><strong>Say "not in this project"</strong><span><span class="mono">notFound</span>: nothing in the project is close, so the project has no such item. The AI says "this project has no X" instead of guessing a name or reporting an empty result as the answer.</span>':
        '<b aria-hidden="true">3</b><strong>„Nicht in diesem Projekt“ sagen</strong><span><span class="mono">notFound</span>: Nichts im Projekt kommt dem nahe, das Projekt hat also kein solches Element. Die KI sagt „dieses Projekt hat kein X“, statt einen Namen zu raten oder ein leeres Ergebnis als Antwort zu melden.</span>',
    'Add these lines to your prompt, or to the instructions of your MCP server, so the AI checks the names every time. They work the same when the AI writes a script: the script sends <span class="mono">ResolveNames</span> first and stops with a message on <span class="mono">notFound</span>.':
        'Fügen Sie diese Zeilen Ihrem Prompt oder den Anweisungen Ihres MCP-Servers hinzu, damit die KI die Namen jedes Mal prüft. Sie wirken genauso, wenn die KI ein Skript schreibt: Das Skript sendet zuerst <span class="mono">ResolveNames</span> und bricht bei <span class="mono">notFound</span> mit einer Meldung ab.',
    'Before a change, ask for a preview. The commands that delete or replace, such as <a href="../archicad-addon/#DeleteElements">DeleteElements</a>, <a href="../archicad-addon/#DeleteAttributes">DeleteAttributes</a> and <a href="../archicad-addon/#DeleteAndReplaceAttributes">DeleteAndReplaceAttributes</a>, take <span class="mono">"dryRun": true</span>: nothing changes, and the response lists what would. The command reference says which commands have it.':
        'Bitten Sie vor einer Änderung um eine Vorschau. Die Befehle, die löschen oder ersetzen, etwa <a href="../archicad-addon/#DeleteElements">DeleteElements</a>, <a href="../archicad-addon/#DeleteAttributes">DeleteAttributes</a> und <a href="../archicad-addon/#DeleteAndReplaceAttributes">DeleteAndReplaceAttributes</a>, nehmen <span class="mono">"dryRun": true</span>: Nichts ändert sich, und die Antwort listet auf, was sich ändern würde. Die Befehlsreferenz sagt, welche Befehle das haben.',
    'add to any request': 'zu jeder Anfrage hinzufügen',
    'Before you use a name taken from my words (a story, property, classification, layer, building material, composite, surface, zone category or element type), check it with the Tapir command ResolveNames. - found: use the ids it returns. - closeMatches: ask me which one I mean. - notFound: tell me this project has no such item. Never guess a name. Before a command that deletes or replaces, run it with "dryRun": true if it has that input, and show me what it would change.':
        'Bevor du einen Namen aus meinen Worten verwendest (ein Geschoss,\neine Eigenschaft, Klassifizierung, Ebene, einen Baustoff,\nein mehrschichtiges Bauteil, eine Oberfläche, Zonenkategorie\noder einen Elementtyp), prüfe ihn mit dem Tapir-Befehl\nResolveNames.\n- found: verwende die IDs, die er zurückgibt.\n- closeMatches: frag mich, welchen ich meine.\n- notFound: sag mir, dass dieses Projekt so etwas nicht hat.\n  Rate nie einen Namen.\nFühre einen Befehl, der löscht oder ersetzt, mit\n"dryRun": true aus, wenn er diese Eingabe hat, und zeig mir,\nwas er ändern würde.',

    // When the AI writes a script
    'When the AI writes a script': 'Wenn die KI ein Skript schreibt',
    'Describe it, <em>run it.</em>': 'Beschreiben, <em>ausführen.</em>',
    'Without an MCP server, describe the task, give the AI the command list, and run the script it writes.':
        'Ohne MCP-Server beschreiben Sie die Aufgabe, geben der KI die Befehlsliste und führen das Skript aus, das sie schreibt.',
    '<b aria-hidden="true">1</b><strong>Describe what you want</strong><span>For example: "Extract all composite exterior walls on level 2 and calculate their net volume."</span>':
        '<b aria-hidden="true">1</b><strong>Beschreiben, was Sie wollen</strong><span>Zum Beispiel: „Finde alle mehrschichtigen Außenwände im 2. Geschoss und berechne ihr Nettovolumen.“</span>',
    '<b aria-hidden="true">2</b><strong>Share the command list</strong><span>Give the AI the <a href="../archicad-addon/">command reference</a> and the working example below. Ask for Python\'s standard library only, on port 19723.</span>':
        '<b aria-hidden="true">2</b><strong>Die Befehlsliste teilen</strong><span>Geben Sie der KI die <a href="../archicad-addon/">Befehlsreferenz</a> und das funktionierende Beispiel unten. Verlangen Sie nur die Standardbibliothek von Python, auf Port 19723.</span>',
    '<b aria-hidden="true">3</b><strong>Read it, then run it</strong><span>Read the script before you run it, from the Tapir palette or a terminal. Try one that changes the model on a copy of your project first.</span>':
        '<b aria-hidden="true">3</b><strong>Lesen, dann ausführen</strong><span>Lesen Sie das Skript, bevor Sie es aus der Tapir-Palette oder einem Terminal ausführen. Probieren Sie eines, das das Modell ändert, zuerst an einer Kopie Ihres Projekts aus.</span>',
    'for Claude or any AI tool': 'für Claude oder jedes KI-Werkzeug',
    'Write a Python script that uses only the standard library and sends Tapir commands to Archicad on http://127.0.0.1:19723, like the example I attach. Use the Tapir command reference I attach. Extract all composite exterior walls on level 2 and calculate their net volume. Only read the model; change nothing.':
        'Schreibe ein Python-Skript, das nur die\nStandardbibliothek nutzt und Tapir-Befehle an Archicad\nauf http://127.0.0.1:19723 sendet, wie das Beispiel im Anhang.\nNutze die Tapir-Befehlsreferenz im Anhang.\n\nFinde alle mehrschichtigen Außenwände im 2. Geschoss\nund berechne ihr Nettovolumen.\n\nLies das Modell nur; ändere nichts.',

    // Next step
    'Next step': 'Nächster Schritt',
    'Install Tapir': 'Tapir installieren',
    'Install Tapir, then give your AI tool the prompt above.': 'Installieren Sie Tapir und geben Sie Ihrem KI-Werkzeug dann den Prompt oben.',
    'Get started': 'Loslegen',
    'The command reference': 'Die Befehlsreferenz',
    'The list to give the AI: every command with its schema.': 'Die Liste für die KI: jeder Befehl mit seinem Schema.',
    'Open the reference': 'Zur Referenz',
    'Show what you built': 'Zeigen Sie, was Sie gebaut haben',
    'Ask about MCP servers and share your prompts.': 'Fragen Sie zu MCP-Servern und teilen Sie Ihre Prompts.',
    'Join Discord': 'Zum Discord',

    // The drawn chat, and the folded commands and example
    'Ask in plain <em>words.</em>':
        'Fragen Sie in <em>eigenen Worten.</em>',
    'You write what you want to know or change. The assistant asks Archicad through Tapir, shows you what it found, and asks before it changes anything.':
        'Sie schreiben, was Sie wissen oder ändern möchten. Der Assistent fragt Archicad über Tapir, zeigt Ihnen, was er gefunden hat, und fragt, bevor er etwas ändert.',
    'AI assistant':
        'KI-Assistent',
    'Which doors on the ground floor have no fire rating?':
        'Welche Türen im Erdgeschoss haben keine Feuerwiderstandsklasse?',
    'Tapir: read the doors of the Ground Floor':
        'Tapir: die Türen des Erdgeschosses lesen',
    'Allowed':
        'Erlaubt',
    '4 of the 6 doors have no fire rating: D02, D03, D05 and D06. I have selected them in Archicad. Shall I set their fire rating to 30 minutes?':
        '4 der 6 Türen haben keine Feuerwiderstandsklasse: D02, D03, D05 und D06. Ich habe sie in Archicad ausgewählt. Soll ich ihnen 30 Minuten Feuerwiderstand geben?',
    'Yes, all four.':
        'Ja, allen vier.',
    'Tapir: change the fire rating of 4 doors':
        'Tapir: die Feuerwiderstandsklasse von 4 Türen ändern',
    'Done: D02, D03, D05 and D06 now have a fire rating of 30 minutes.':
        'Erledigt: D02, D03, D05 und D06 haben jetzt 30 Minuten Feuerwiderstand.',
    'The ground floor plan with the four doors the assistant found marked: D02, D03, D05 and D06':
        'Der Grundriss des Erdgeschosses mit den vier Türen markiert, die der Assistent gefunden hat: D02, D03, D05 und D06',
    'A drawn example. Your assistant\'s words will differ, but it works the same way: it reads first, and you allow each step.':
        'Ein gezeichnetes Beispiel. Ihr Assistent formuliert anders, arbeitet aber genauso: Er liest zuerst, und Sie erlauben jeden Schritt.',
    'Two ways to connect':
        'Zwei Wege zur Verbindung',
    'No uv yet? The line that installs it':
        'Noch kein uv? Die Zeile, die es installiert',
    'Show the line for Claude Code':
        'Die Zeile für Claude Code zeigen',
    'Show the working example to give the AI':
        'Das funktionierende Beispiel für die KI zeigen',
    // Where each box goes
    'Paste into': 'Einfügen in',
    'Or paste into': 'Oder einfügen in',
    'Run once in a terminal': 'Einmal im Terminal ausführen',
    'Run in a terminal, each time': 'Jedes Mal im Terminal ausführen',
    'Run in a terminal and keep it open': 'Im Terminal ausführen und offen lassen',
    // The chat's plan: the room names of the home page's plan
    'Studio': 'Atelier',
    'Office': 'Büro',
    'Meeting': 'Besprechung',
    'WC': 'WC',
    'Store': 'Lager',
    'Kitchen': 'Küche',
    'Corridor': 'Flur',
    // What to do with each code box
    'Run in PowerShell': 'In PowerShell ausführen',
    'Run in Terminal': 'Im Terminal ausführen',
    'Type in a new chat': 'In einen neuen Chat eingeben',
    'Type in the chat': 'In den Chat eingeben',
    'Add to your message in the chat': 'An Ihre Nachricht im Chat anfügen',
    'Attach to your message, as tapir_example.py': 'An Ihre Nachricht anhängen, als tapir_example.py',

    // Graphisoft's own AI (Archicad 30): the comparison with Tapir
    'Graphisoft’s own AI': 'Graphisofts eigene KI',
    'Graphisoft’s own <em>AI.</em>': 'Graphisofts eigene <em>KI.</em>',
    'Archicad 30 brings Graphisoft’s own MCP support, in beta: an AI Assistant inside Archicad, and a server that desktop AI apps connect to. It works next to Tapir, not instead of it.':
        'Archicad 30 bringt Graphisofts eigene MCP-Unterstützung, als Beta: einen AI Assistant in Archicad und einen Server, mit dem sich Desktop-KI-Apps verbinden. Sie arbeitet neben Tapir, nicht an seiner Stelle.',
    'Graphisoft’s Archicad MCP and Tapir': 'Graphisofts Archicad MCP und Tapir',
    'Topic': 'Thema',
    'Graphisoft’s Archicad MCP (Beta)': 'Graphisofts Archicad MCP (Beta)',
    'Tapir with an MCP server': 'Tapir mit einem MCP-Server',
    'Archicad versions': 'Archicad-Versionen',
    'What it costs': 'Was es kostet',
    'An Archicad Collaborate or Max subscription, and AI credits':
        'Ein Abonnement Archicad Collaborate oder Max und AI-Credits',
    'Free and open source: no plan or credits needed':
        'Kostenlos und Open Source: kein Plan und keine Credits nötig',
    'AI apps': 'KI-Apps',
    'Archicad’s own AI Assistant, or Claude Desktop, Cursor and other MCP apps, or a local model':
        'Der eigene AI Assistant von Archicad oder Claude Desktop, Cursor und andere MCP-Apps oder ein lokales Modell',
    'Claude, Codex, Antigravity, Cursor and other MCP apps, or a local model':
        'Claude, Codex, Antigravity, Cursor und andere MCP-Apps oder ein lokales Modell',
    'What the AI can do': 'Was die KI kann',
    'Read elements, and change their properties, parameters and attributes after a preview. Graphisoft lists door, window and object parameters among its limits.':
        'Elemente lesen und ihre Eigenschaften, Parameter und Attribute nach einer Vorschau ändern. Graphisoft nennt Parameter von Türen, Fenstern und Objekten unter den Grenzen.',
    'More than 800 commands: create walls, slabs, zones and objects, change element settings, properties and classifications, and work with views, layouts and issues.':
        'Mehr als 800 Befehle: Wände, Decken, Zonen und Objekte erstellen, Elementeinstellungen, Eigenschaften und Klassifizierungen ändern und mit Ansichten, Layouts und Issues arbeiten.',
    'Status': 'Status',
    'Beta': 'Beta',
    'A new release every week': 'Jede Woche ein neues Release',
    '<strong>Use both.</strong> An AI app can connect to Graphisoft’s server and a Tapir MCP server at the same time, and use whichever has the command it needs.':
        '<strong>Beides nutzen.</strong> Eine KI-App kann sich gleichzeitig mit Graphisofts Server und einem Tapir-MCP-Server verbinden und den nehmen, der den passenden Befehl hat.',
    'From Graphisoft’s <a href="https://www.graphisoft.com/en-us/plans-and-products/ai-solutions/">AI Solutions</a> page and the <a href="https://help.graphisoft.com/AC/30/INT/Topics/001_GettingHelp/AI_Assistant/ManageElementsMCP.html">Archicad 30 help</a>, December 2026. Both are in beta and may change.':
        'Nach Graphisofts Seite <a href="https://www.graphisoft.com/en-us/plans-and-products/ai-solutions/">AI Solutions</a> und der <a href="https://help.graphisoft.com/AC/30/INT/Topics/001_GettingHelp/AI_Assistant/ManageElementsMCP.html">Archicad 30 Hilfe</a>, Dezember 2026. Beides ist Beta und kann sich ändern.',
    'Discord': 'Discord',
    'Every Archicad version Tapir supports': 'Jede Archicad-Version, die Tapir unterstützt',
    'AI in Archicad: MCP server or AI-written scripts | Tapir': 'KI in Archicad: MCP-Server oder Skripte von der KI | Tapir',
    'Ask the AI to check the names it takes from your words before it uses them: <a href="../mcp/#names">check names, don\'t guess</a> works for scripts too.': 'Lassen Sie die KI die Namen aus Ihren Worten prüfen, bevor sie sie verwendet: <a href="../mcp/#names">Namen prüfen, nicht raten</a> gilt auch für Skripte.',
    'Two ways to use Claude, ChatGPT or a local model with Archicad through Tapir: the Tapir Archicad MCP server, which the AI uses while you chat, or a Python script the AI writes and you run.': 'Zwei Wege, Claude, ChatGPT oder ein lokales Modell über Tapir mit Archicad zu nutzen: der Tapir-Archicad-MCP-Server, den die KI beim Chatten verwendet, oder ein Python-Skript, das die KI schreibt und Sie ausführen.'
});
