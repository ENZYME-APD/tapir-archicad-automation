/* Deutsch: the How Tapir works page (dev/index.html). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'How Tapir works: Archicad, the add-on, MCP, Python and Grasshopper | Tapir':
        'So funktioniert Tapir: Archicad, das Add-On, MCP, Python und Grasshopper | Tapir',
    'How the pieces of Tapir fit together: the add-on inside Archicad, the MCP server, the Python client multiconn_archicad and the Grasshopper plugin all use one JSON port. With a map of the repository, for developers.':
        'Wie die Teile von Tapir zusammenpassen: Das Add-On in Archicad, der MCP-Server, der Python-Client multiconn_archicad und das Grasshopper-Plugin nutzen alle einen JSON-Port. Mit einer Karte des Repositorys, für Entwickler.',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / How Tapir works':
        '<a href="../">Tapir</a> / <a href="../docs/">Doku</a> / So funktioniert Tapir',
    'How Tapir <em>works.</em>': 'So funktioniert <em>Tapir.</em>',
    'An AI assistant, a Python script and Grasshopper all send the same JSON message to Archicad on port 19723, where the Tapir Add-On answers more than 800 commands. This page shows how the pieces connect, where each one lives in the code, how to build your own and what happens to your pull request.':
        'Ein KI-Assistent, ein Python-Skript und Grasshopper senden alle dieselbe JSON-Nachricht an Archicad auf Port 19723, wo das Tapir-Add-On mehr als 800 Befehle beantwortet. Diese Seite zeigt, wie die Teile zusammenhängen, wo jeder im Code liegt, wie Sie Ihren eigenen Build erstellen und was mit Ihrem Pull Request geschieht.',

    // The diagram
    'Three ways in, <em>one door.</em>': 'Drei Wege hinein, <em>eine Tür.</em>',
    '<strong>AI assistant</strong><span>Claude, Codex, Cursor, a local model</span>':
        '<strong>KI-Assistent</strong><span>Claude, Codex, Cursor, ein lokales Modell</span>',
    '<strong>Tapir MCP server</strong><span>Started by the AI app with uvx, built on multiconn_archicad</span>':
        '<strong>Tapir-MCP-Server</strong><span>Von der KI-App mit uvx gestartet, auf multiconn_archicad aufgebaut</span>',
    '<strong>Grasshopper</strong><span>In Rhino, with the tapir plugin</span>':
        '<strong>Grasshopper</strong><span>In Rhino, mit dem Plugin tapir</span>',
    'JSON over HTTP, from C#': 'JSON über HTTP, aus C#',
    '<strong>Python script</strong><span>Yours, built-in or from the Script Manager</span>':
        '<strong>Python-Skript</strong><span>Ihr eigenes, ein mitgeliefertes oder eines aus dem Script Manager</span>',
    '<strong>multiconn_<wbr>archicad</strong><span>The official Python client (or plain JSON)</span>':
        '<strong>multiconn_<wbr>archicad</strong><span>Der offizielle Python-Client (oder reines JSON)</span>',
    '<strong>Official commands</strong><span>Built into Archicad by Graphisoft</span>':
        '<strong>Offizielle Befehle</strong><span>Von Graphisoft in Archicad eingebaut</span>',
    '<strong>Tapir Add-On</strong><span>C++, 800+ commands in the namespace TapirCommand</span>':
        '<strong>Tapir-Add-On</strong><span>C++, über 800 Befehle im Namespace TapirCommand</span>',
    'calls': 'ruft auf',
    '<strong>Archicad API</strong><span>The C++ DevKit</span>':
        '<strong>Archicad-API</strong><span>Das C++-DevKit</span>',
    'reads and writes': 'liest und schreibt',
    '<strong>Your open project</strong><span>Walls, doors, properties, views, layouts</span>':
        '<strong>Ihr geöffnetes Projekt</strong><span>Wände, Türen, Eigenschaften, Ansichten, Layouts</span>',
    'Archicad runs the official commands itself, and hands every <code>API.ExecuteAddOnCommand</code> request whose namespace is <code>TapirCommand</code> to the Tapir Add-On. The Tapir palette, which the add-on adds to Archicad, runs Python scripts with uv, and they reach Archicad through the same port.':
        'Archicad führt die offiziellen Befehle selbst aus und gibt jede Anfrage <code>API.ExecuteAddOnCommand</code> mit dem Namespace <code>TapirCommand</code> an das Tapir-Add-On weiter. Die Tapir-Palette, die das Add-On zu Archicad hinzufügt, führt Python-Skripte mit uv aus, und sie erreichen Archicad über denselben Port.',
    'An AI assistant through the Tapir MCP server, Grasshopper, and a Python script through multiconn_archicad all send JSON over HTTP to Archicad on port 19723. Archicad runs official commands on the open project itself, and hands Tapir commands to the Tapir Add-On, which reads and writes the project through Archicad\'s C++ API.':
        'Ein KI-Assistent über den Tapir-MCP-Server, Grasshopper und ein Python-Skript über multiconn_archicad senden alle JSON über HTTP an Archicad auf Port 19723. Archicad führt offizielle Befehle selbst am geöffneten Projekt aus und gibt Tapir-Befehle an das Tapir-Add-On weiter, das das Projekt über die C++-API von Archicad liest und schreibt.',

    // The message
    'The message': 'Die Nachricht',
    'Every sender writes the same <em>message.</em>': 'Jeder Absender schreibt dieselbe <em>Nachricht.</em>',
    'Archicad has a small web server built in. A Tapir command is wrapped in the official command <code>API.ExecuteAddOnCommand</code>, with the namespace <code>TapirCommand</code>; only <code>commandName</code> and <code>addOnCommandParameters</code> change from one command to the next.':
        'Archicad hat einen kleinen Webserver eingebaut. Ein Tapir-Befehl steckt im offiziellen Befehl <code>API.ExecuteAddOnCommand</code>, mit dem Namespace <code>TapirCommand</code>; nur <code>commandName</code> und <code>addOnCommandParameters</code> ändern sich von Befehl zu Befehl.',
    '<strong>Port.</strong> The first Archicad you open listens on 19723, and the next ones on the next free ports, up to 19743. <span class="mono">multiconn_archicad</span> finds them all.':
        '<strong>Port.</strong> Das erste Archicad, das Sie öffnen, hört auf 19723, die nächsten auf den nächsten freien Ports, bis 19743. <span class="mono">multiconn_archicad</span> findet sie alle.',
    '<strong>Two kinds of command.</strong> Official commands such as <code>API.GetElementsByType</code> are built into Archicad. Tapir\'s, such as <a href="../archicad-addon/#GetDetailsOfElements"><code>GetDetailsOfElements</code></a> and <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a>, are there only while the add-on is loaded.':
        '<strong>Zwei Arten von Befehlen.</strong> Offizielle Befehle wie <code>API.GetElementsByType</code> sind in Archicad eingebaut. Die von Tapir, etwa <a href="../archicad-addon/#GetDetailsOfElements"><code>GetDetailsOfElements</code></a> und <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a>, gibt es nur, solange das Add-On geladen ist.',
    '<strong>On your computer.</strong> Every request goes to 127.0.0.1; an AI app sees only what the MCP server hands it.':
        '<strong>Auf Ihrem Computer.</strong> Jede Anfrage geht an 127.0.0.1; eine KI-App sieht nur, was der MCP-Server ihr übergibt.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> No Tapir loaded?</strong> Archicad still answers its official commands, but refuses Tapir\'s. Check that Tapir is listed in Options &gt; Add-On Manager.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Kein Tapir geladen?</strong> Archicad beantwortet weiter seine offiziellen Befehle, lehnt aber die von Tapir ab. Prüfen Sie, ob Tapir unter Options &gt; Add-On Manager aufgeführt ist.',
    'What is sent, and what Archicad answers': 'Was gesendet wird und was Archicad antwortet',

    // The pieces
    'The pieces': 'Die Teile',
    'Who builds <em>what.</em>': 'Wer baut <em>was.</em>',
    'The MCP server and <span class="mono">multiconn_archicad</span> are projects of their own, published on PyPI; the rest is in Tapir\'s repository.':
        'Der MCP-Server und <span class="mono">multiconn_archicad</span> sind eigene Projekte, auf PyPI veröffentlicht; der Rest liegt im Repository von Tapir.',
    'Piece': 'Teil',
    'What it does': 'Was es tut',
    'Where': 'Wo',
    'Tapir Add-On': 'Tapir-Add-On',
    'Adds 800+ JSON commands to Archicad, and the Tapir menu, palette and updates.':
        'Fügt Archicad über 800 JSON-Befehle hinzu, dazu das Tapir-Menü, die Palette und die Updates.',
    'Grasshopper plugin': 'Grasshopper-Plugin',
    'Components in Rhino\'s Grasshopper that send Tapir and official commands.':
        'Komponenten in Grasshopper für Rhino, die Tapir- und offizielle Befehle senden.',
    'Palette scripts': 'Paletten-Skripte',
    'The built-in scripts packed into the add-on, and the scripts people share for the Script Manager.':
        'Die mitgelieferten Skripte, die im Add-On stecken, und die Skripte, die Leute für den Script Manager teilen.',
    'Tapir Installer': 'Tapir Installer',
    'Finds the Archicad versions on a computer and installs the add-on for each; it also runs the updates.':
        'Findet die Archicad-Versionen auf einem Computer und installiert das Add-On für jede; er führt auch die Updates aus.',
    'This website': 'Diese Website',
    'The guides, and the references that are generated from the code every week.':
        'Die Anleitungen und die Referenzen, die jede Woche aus dem Code erzeugt werden.',
    'The official Python client: a method for every command, parameters checked before they are sent, typed answers, one or many Archicads.':
        'Der offizielle Python-Client: eine Methode für jeden Befehl, Parameter, die vor dem Senden geprüft werden, typisierte Antworten, ein oder viele Archicads.',
    'PyPI, its own repository': 'PyPI, ein eigenes Repository',
    '<a href="../mcp/">Tapir MCP server</a>': '<a href="../mcp/">Tapir-MCP-Server</a>',
    'Lets an AI app use Tapir\'s commands as tools while you chat.':
        'Lässt eine KI-App die Befehle von Tapir als Werkzeuge nutzen, während Sie chatten.',
    'PyPI (<span class="mono">tapir-archicad-mcp</span>), its own repository':
        'PyPI (<span class="mono">tapir-archicad-mcp</span>), ein eigenes Repository',
    'Archicad\'s JSON API and DevKit': 'Die JSON-API und das DevKit von Archicad',
    'Archicad\'s built-in JSON server, and the C++ API the add-on is compiled against, one DevKit per Archicad version.':
        'Der eingebaute JSON-Server von Archicad und die C++-API, gegen die das Add-On kompiliert wird, ein DevKit pro Archicad-Version.',
    'Graphisoft; the build downloads it': 'Graphisoft; der Build lädt es herunter',

    // Which way in
    'Which way in': 'Welcher Weg hinein',
    'Pick the way that <em>suits you.</em>': 'Wählen Sie den Weg, der <em>zu Ihnen passt.</em>',
    'All of them end at the same commands, so pick by how you like to work.':
        'Alle enden bei denselben Befehlen; wählen Sie also danach, wie Sie gern arbeiten.',
    'Chat': 'Chat',
    'The Tapir MCP server': 'Der Tapir-MCP-Server',
    'Ask Claude, Codex or Cursor in plain words. It takes about ten minutes to set up, and the AI asks before each change.':
        'Fragen Sie Claude, Codex oder Cursor in einfachen Worten. Die Einrichtung dauert etwa zehn Minuten, und die KI fragt vor jeder Änderung.',
    'Set it up': 'Einrichten',
    'Visual': 'Visuell',
    'The Grasshopper plugin': 'Das Grasshopper-Plugin',
    'Install <span class="mono">tapir</span> from Rhino\'s Package Manager and connect components, with no code.':
        'Installieren Sie <span class="mono">tapir</span> aus dem Package Manager von Rhino und verbinden Sie Komponenten, ganz ohne Code.',
    'Read the guide': 'Zur Anleitung',
    'Python with multiconn_archicad': 'Python mit multiconn_archicad',
    'For a task you repeat. Save the script in Documents/Tapir/custom-scripts and run it from the Tapir palette or a terminal. A quick test needs only Python\'s standard library and the message above.':
        'Für eine Aufgabe, die Sie wiederholen. Speichern Sie das Skript in Documents/Tapir/custom-scripts und führen Sie es aus der Tapir-Palette oder einem Terminal aus. Für einen schnellen Test genügen die Standardbibliothek von Python und die Nachricht oben.',
    'Write a first script': 'Ein erstes Skript schreiben',
    'Extend': 'Erweitern',
    'A command of your own': 'Ein eigener Befehl',
    'When no command does what you need: C++ in <span class="mono">archicad-addon/Sources/</span>, built for every Archicad version.':
        'Wenn kein Befehl tut, was Sie brauchen: C++ in <span class="mono">archicad-addon/Sources/</span>, für jede Archicad-Version gebaut.',
    'See the steps': 'Zu den Schritten',

    // A round trip
    'A round trip': 'Ein Hin und Zurück',
    'From a question to an <em>answer.</em>': 'Von der Frage zur <em>Antwort.</em>',
    'You ask Claude which doors on the ground floor have no fire rating. This happens before the answer appears.':
        'Sie fragen Claude, welche Türen im Erdgeschoss keine Feuerwiderstandsklasse haben. Das geschieht, bevor die Antwort erscheint.',
    '<b aria-hidden="true">1</b><strong>Claude picks a tool</strong><span>It needs data from Archicad, so it picks a tool of the Tapir MCP server and asks you to allow it.</span>':
        '<b aria-hidden="true">1</b><strong>Claude wählt ein Werkzeug</strong><span>Es braucht Daten aus Archicad, wählt also ein Werkzeug des Tapir-MCP-Servers und bittet Sie, es zu erlauben.</span>',
    '<b aria-hidden="true">2</b><strong>The server builds the command</strong><span>It turns the tool call into a Tapir command with <span class="mono">multiconn_archicad</span>, which checks the parameters against the command\'s schema.</span>':
        '<b aria-hidden="true">2</b><strong>Der Server baut den Befehl</strong><span>Er macht aus dem Werkzeugaufruf einen Tapir-Befehl mit <span class="mono">multiconn_archicad</span>, das die Parameter am Schema des Befehls prüft.</span>',
    '<b aria-hidden="true">3</b><strong>The message goes to the port</strong><span>The JSON message is sent to 127.0.0.1:19723, on your own computer.</span>':
        '<b aria-hidden="true">3</b><strong>Die Nachricht geht an den Port</strong><span>Die JSON-Nachricht wird an 127.0.0.1:19723 gesendet, auf Ihrem eigenen Computer.</span>',
    '<b aria-hidden="true">4</b><strong>Archicad hands it to Tapir</strong><span>It sees <code>API.ExecuteAddOnCommand</code> with the namespace <code>TapirCommand</code> and passes it to the add-on.</span>':
        '<b aria-hidden="true">4</b><strong>Archicad gibt sie an Tapir weiter</strong><span>Es sieht <code>API.ExecuteAddOnCommand</code> mit dem Namespace <code>TapirCommand</code> und reicht sie an das Add-On weiter.</span>',
    '<b aria-hidden="true">5</b><strong>Tapir reads the model</strong><span>The add-on\'s C++ code runs the command, such as <code>GetDetailsOfElements</code>, and reads the doors and their properties through Archicad\'s API.</span>':
        '<b aria-hidden="true">5</b><strong>Tapir liest das Modell</strong><span>Der C++-Code des Add-Ons führt den Befehl aus, etwa <code>GetDetailsOfElements</code>, und liest die Türen und ihre Eigenschaften über die API von Archicad.</span>',
    '<b aria-hidden="true">6</b><strong>The answer comes back</strong><span>The answer goes back the same way, and Claude writes the table. A change, once you allow it, makes the same trip with a command that writes.</span>':
        '<b aria-hidden="true">6</b><strong>Die Antwort kommt zurück</strong><span>Die Antwort geht denselben Weg zurück, und Claude schreibt die Tabelle. Eine Änderung macht, sobald Sie sie erlauben, denselben Weg mit einem Befehl, der schreibt.</span>',

    // The repository
    'The repository': 'Das Repository',
    'Where things <em>live.</em>': 'Wo was <em>liegt.</em>',
    // Where things live: the finder
    'Each arrow carries a JSON request, and the answer comes back along the same arrow. Pick a box to find its code.':
        'Jeder Pfeil trägt eine JSON-Anfrage, und die Antwort kommt über denselben Pfeil zurück. Wählen Sie einen Kasten, um seinen Code zu finden.',
    'Pick a piece to see its folders and files. A file opens at the line to read first, straight from <code>main</code> on GitHub.':
        'Wählen Sie ein Teil, um seine Ordner und Dateien zu sehen. Eine Datei öffnet sich an der Zeile, die Sie zuerst lesen sollten, direkt aus <code>main</code> auf GitHub.',
    'Archicad API': 'Archicad-API',
    'JSON port': 'JSON-Port',
    'Python scripts': 'Python-Skripte',
    'Tapir MCP server': 'Tapir-MCP-Server',
    'Tests': 'Tests',
    'Website': 'Website',
    'Open it to fix a command or add one. The same C++ is built for every Archicad version.':
        'Öffnen Sie es, um einen Befehl zu korrigieren oder hinzuzufügen. Derselbe C++-Code wird für jede Archicad-Version gebaut.',
    'Every command is registered here, with the version it came in and its description.':
        'Hier wird jeder Befehl registriert, mit der Version, in der er kam, und seiner Beschreibung.',
    'The smallest command, from its name to its answer: read it first.':
        'Der kleinste Befehl, von seinem Namen bis zu seiner Antwort: Lesen Sie ihn zuerst.',
    'The base class of every command, and the helpers they share.':
        'Die Basisklasse jedes Befehls und die Hilfsfunktionen, die sie teilen.',
    'The shapes several commands share, which a schema refers to with <code>$ref</code>.':
        'Die Formen, die mehrere Befehle teilen und auf die ein Schema mit <code>$ref</code> verweist.',
    'Writes the repeated parts of a new command from a short spec.':
        'Schreibt die wiederkehrenden Teile eines neuen Befehls aus einer kurzen Beschreibung.',
    'One file per command group, such as <span class="mono">ElementCommands.cpp</span>.':
        'Eine Datei pro Befehlsgruppe, etwa <span class="mono">ElementCommands.cpp</span>.',
    'Open on GitHub': 'Auf GitHub öffnen',
    'This file could not be read just now. Open it on GitHub instead.':
        'Diese Datei konnte gerade nicht gelesen werden. Öffnen Sie sie stattdessen auf GitHub.',
    'Archicad API and versions': 'Archicad-API und Versionen',
    'Open it to see which Archicads Tapir is built for, and how the build finds Graphisoft\'s C++ API.':
        'Öffnen Sie es, um zu sehen, für welche Archicads Tapir gebaut wird und wie der Build die C++-API von Graphisoft findet.',
    'The Archicad versions Tapir is built for, with the DevKit release of each.':
        'Die Archicad-Versionen, für die Tapir gebaut wird, mit dem DevKit-Release jeder Version.',
    'The build: one add-on for the Archicad version and DevKit it is given.':
        'Der Build: ein Add-On für die Archicad-Version und das DevKit, die er bekommt.',
    'Downloads the DevKits and builds every version on Windows.':
        'Lädt die DevKits herunter und baut jede Version unter Windows.',
    'Graphisoft\'s DevKits: the headers and examples of the C++ API.':
        'Die DevKits von Graphisoft: die Header und Beispiele der C++-API.',
    'What the API can\'t do': 'Was die API nicht kann',
    'What no command can do, because Archicad\'s API has no way to.':
        'Was kein Befehl kann, weil die API von Archicad keinen Weg dafür hat.',
    'The JSON port': 'Der JSON-Port',
    'Open it to see the message itself: plain JSON over HTTP, which any language can send.':
        'Öffnen Sie es, um die Nachricht selbst zu sehen: reines JSON über HTTP, das jede Sprache senden kann.',
    'The ports Archicad listens on, one for each Archicad that is open.':
        'Die Ports, auf denen Archicad hört, einer für jedes geöffnete Archicad.',
    'How a Tapir command is wrapped in <code>API.ExecuteAddOnCommand</code>.':
        'Wie ein Tapir-Befehl in <code>API.ExecuteAddOnCommand</code> verpackt wird.',
    'How the request is sent, with Python\'s standard library only.':
        'Wie die Anfrage gesendet wird, nur mit der Standardbibliothek von Python.',
    'Graphisoft\'s own Python package for the official commands.':
        'Das eigene Python-Paket von Graphisoft für die offiziellen Befehle.',
    'Open it to fix a component or add one.':
        'Öffnen Sie es, um eine Komponente zu korrigieren oder hinzuzufügen.',
    'Every component sends its Tapir command through <code>ToAddOn</code>.':
        'Jede Komponente sendet ihren Tapir-Befehl über <code>ToAddOn</code>.',
    'Wraps the command in <code>API.ExecuteAddOnCommand</code> and posts it to the port.':
        'Verpackt den Befehl in <code>API.ExecuteAddOnCommand</code> und sendet ihn an den Port.',
    'Turns a command\'s schema into a component\'s inputs and outputs.':
        'Macht aus dem Schema eines Befehls die Eingänge und Ausgänge einer Komponente.',
    'Writes a component from a command\'s schemas.':
        'Schreibt eine Komponente aus den Schemas eines Befehls.',
    'The components, one folder per command group.':
        'Die Komponenten, ein Ordner pro Befehlsgruppe.',
    'The labels of Archicad\'s settings dialogs, which components use as names.':
        'Die Beschriftungen der Einstellungsdialoge von Archicad, die Komponenten als Namen verwenden.',
    'Open it to write a script, change a built-in one or share yours.':
        'Öffnen Sie es, um ein Skript zu schreiben, ein mitgeliefertes zu ändern oder Ihres zu teilen.',
    'One of the examples: every command has a short one.':
        'Eines der Beispiele: Jeder Befehl hat ein kurzes.',
    'How the palette starts a script with uv, and tells it the port.':
        'Wie die Palette ein Skript mit uv startet und ihm den Port mitteilt.',
    'How a shared script is laid out, for the Scripts page and the Script Manager.':
        'Wie ein geteiltes Skript aufgebaut ist, für die Skripte-Seite und den Script Manager.',
    'The palette\'s built-in scripts, packed into the add-on.':
        'Die mitgelieferten Skripte der Palette, im Add-On verpackt.',
    'The scripts people share, one folder each.': 'Die Skripte, die Leute teilen, je ein Ordner.',
    'Your first Python script': 'Ihr erstes Python-Skript',
    'A tutorial: a script with <span class="mono">multiconn_archicad</span>, run from the palette.':
        'Ein Tutorial: ein Skript mit <span class="mono">multiconn_archicad</span>, aus der Palette ausgeführt.',
    'A project of its own, by SzamosiMate. What Python users need from Tapir goes there.':
        'Ein eigenes Projekt, von SzamosiMate. Was Python-Nutzer von Tapir brauchen, kommt dorthin.',
    'Its repository: a method for every command, with typed answers.':
        'Sein Repository: eine Methode für jeden Befehl, mit typisierten Antworten.',
    'Its documentation starts with one Archicad and <code>UnifiedApi()</code>.':
        'Seine Dokumentation beginnt mit einem Archicad und <code>UnifiedApi()</code>.',
    'The package on PyPI.': 'Das Paket auf PyPI.',
    'A project of its own, built on <span class="mono">multiconn_archicad</span>. Open it to change the tools an AI app sees.':
        'Ein eigenes Projekt, auf <span class="mono">multiconn_archicad</span> aufgebaut. Öffnen Sie es, um die Werkzeuge zu ändern, die eine KI-App sieht.',
    'Its repository.': 'Sein Repository.',
    'How to set it up in Claude, Codex, Cursor and other AI apps.':
        'Wie Sie ihn in Claude, Codex, Cursor und anderen KI-Apps einrichten.',
    'This website for AI assistants, with every command in <span class="mono">commands.json</span>.':
        'Diese Website für KI-Assistenten, mit jedem Befehl in <span class="mono">commands.json</span>.',
    'Tests in Archicad': 'Tests in Archicad',
    'Open it to prove a change works: checks run in a real Archicad, on an empty project.':
        'Öffnen Sie es, um zu belegen, dass eine Änderung funktioniert: Prüfungen laufen in einem echten Archicad, in einem leeren Projekt.',
    'A short check: it places a wall, then reads the answer and tests it.':
        'Eine kurze Prüfung: Sie setzt eine Wand, liest dann die Antwort und testet sie.',
    'How to write a check.': 'Wie man eine Prüfung schreibt.',
    'Checks every step against the schema of the command it calls, without Archicad.':
        'Prüft jeden Schritt am Schema des Befehls, den er aufruft, ohne Archicad.',
    'Every check: the requests, and the answers they must get.':
        'Jede Prüfung: die Anfragen und die Antworten, die sie bekommen müssen.',
    'Test pull requests on your own Archicad with the test runner.':
        'Testen Sie Pull Requests in Ihrem eigenen Archicad mit dem Test Runner.',
    'Website and automation': 'Website und Automatisierung',
    'Open it to change a page, or to see how a pull request is built, tested and released.':
        'Öffnen Sie es, um eine Seite zu ändern oder zu sehen, wie ein Pull Request gebaut, getestet und veröffentlicht wird.',
    'The rules every page of this website follows.':
        'Die Regeln, denen jede Seite dieser Website folgt.',
    'How to contribute, and what helps most.': 'Wie Sie beitragen können und was am meisten hilft.',
    'This website. The references are generated from the code every week.':
        'Diese Website. Die Referenzen werden jede Woche aus dem Code erzeugt.',
    'The generators, and the checks every pull request runs.':
        'Die Generatoren und die Prüfungen, die jeder Pull Request durchläuft.',
    'The builds, the tests, the bots and the Monday release.':
        'Die Builds, die Tests, die Bots und das Release am Montag.',
    'Pieces of Tapir': 'Teile von Tapir',

    // Where to start
    'Where to start': 'Wo anfangen',
    'Something to <em>work on.</em>': 'Woran Sie <em>arbeiten können.</em>',
    'The bots try most issues within the hour, so the work that waits for a person is where they got stuck. Say in the issue or pull request that you are on it, so nobody does it twice.':
        'Die Bots nehmen sich die meisten Issues innerhalb einer Stunde vor; Arbeit, die auf einen Menschen wartet, liegt also dort, wo sie stecken geblieben sind. Schreiben Sie im Issue oder Pull Request, dass Sie daran arbeiten, damit niemand es doppelt macht.',
    'What fails on main': 'Was auf main fehlschlägt',
    'Issues labelled <span class="mono">test-blocker</span>: a check that fails in a real Archicad on <span class="mono">main</span> itself, with the failing rows. Fixing one unblocks every pull request that waits for it. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues?q=is%3Aissue+is%3Aopen+label%3Atest-blocker">See them</a>.':
        'Issues mit dem Label <span class="mono">test-blocker</span>: eine Prüfung, die in einem echten Archicad auf <span class="mono">main</span> selbst fehlschlägt, mit den fehlgeschlagenen Zeilen. Wer eines davon behebt, gibt jeden Pull Request frei, der darauf wartet. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues?q=is%3Aissue+is%3Aopen+label%3Atest-blocker">Ansehen</a>.',
    'Where a bot stopped': 'Wo ein Bot hängen blieb',
    'Bot pull requests labelled <span class="mono">needs-maintainer</span>, each with a comment that says why it stopped. Find the cause, then say what you found or fix it in a pull request of your own. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/pulls?q=is%3Apr+is%3Aopen+label%3Aneeds-maintainer">See them</a>.':
        'Pull Requests von Bots mit dem Label <span class="mono">needs-maintainer</span>, jeweils mit einem Kommentar, der sagt, warum der Bot aufgehört hat. Finden Sie die Ursache, und schreiben Sie dann, was Sie gefunden haben, oder beheben Sie es in einem eigenen Pull Request. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/pulls?q=is%3Apr+is%3Aopen+label%3Aneeds-maintainer">Ansehen</a>.',
    'What no command reaches': 'Was kein Befehl erreicht',
    'The <a href="../api-coverage/">API coverage</a>, <a href="../field-coverage/">field coverage</a> and <a href="../gh-coverage/">Grasshopper coverage</a> list what is still open. An item already in an issue or pull request is marked as claimed or in progress.':
        'Die <a href="../api-coverage/">API-Abdeckung</a>, die <a href="../field-coverage/">Feldabdeckung</a> und die <a href="../gh-coverage/">Grasshopper-Abdeckung</a> zeigen, was noch offen ist. Ein Eintrag, der schon in einem Issue oder Pull Request steckt, ist als vergeben oder in Arbeit markiert.',
    'Read this first': 'Zuerst lesen',
    '<a href="../limits/">What the Archicad API can\'t do</a> lists what no command can do, with the headers that were checked, so nobody spends a week on one of them.':
        '<a href="../limits/">Was die Archicad-API nicht kann</a> listet auf, was kein Befehl tun kann, mit den Headern, die geprüft wurden, damit niemand eine Woche an so etwas verliert.',
    'Not sure where your idea fits? Ask on <a href="https://discord.gg/NAnSennmpY">Discord</a> before you start.':
        'Sie wissen nicht, wo Ihre Idee hinpasst? Fragen Sie auf <a href="https://discord.gg/NAnSennmpY">Discord</a>, bevor Sie anfangen.',

    // Build it
    'Build it': 'Selbst bauen',
    'Your own build, <em>in Archicad.</em>': 'Ihr eigener Build, <em>in Archicad.</em>',
    'You need CMake 3.17 or newer, Python 3, and Visual Studio 2026 on Windows or Xcode on a Mac. The build downloads Graphisoft\'s DevKits itself; they are not in the repository.':
        'Sie brauchen CMake 3.17 oder neuer, Python 3 und Visual Studio 2026 unter Windows oder Xcode auf einem Mac. Der Build lädt die DevKits von Graphisoft selbst herunter; sie liegen nicht im Repository.',
    'Get the code': 'Den Code holen',
    'Clone the repository, or your fork of it if you will open a pull request.':
        'Klonen Sie das Repository oder, wenn Sie einen Pull Request öffnen wollen, Ihren Fork davon.',
    'Run once in a terminal': 'Einmal in einem Terminal ausführen',
    'Build the add-on': 'Das Add-On bauen',
    'On Windows, <span class="mono">build_all_win.bat</span> builds every Archicad version in <span class="mono">devkits.json</span>, which takes a while the first time.':
        'Unter Windows baut <span class="mono">build_all_win.bat</span> jede Archicad-Version aus <span class="mono">devkits.json</span>; beim ersten Mal dauert das eine Weile.',
    'Run in the repository folder': 'Im Ordner des Repositorys ausführen',
    'On a Mac, build one version. The first line prints the DevKit address of each Archicad version: put the one of Archicad 30 in the second line.':
        'Auf einem Mac bauen Sie eine Version. Die erste Zeile gibt die DevKit-Adresse jeder Archicad-Version aus: Setzen Sie die von Archicad 30 in die zweite Zeile ein.',
    'Load it in Archicad': 'In Archicad laden',
    'In Archicad, open <em>Options &gt; Add-On Manager</em>, choose <em>Edit List of Available Add-Ons</em>, then <em>Add</em>, and pick the file the build wrote: for Archicad 30, <span class="mono">archicad-addon/Build/AC30/RelWithDebInfo/TapirAddOn_AC30_Win.apx</span> on Windows or <span class="mono">TapirAddOn_AC30_Mac.bundle</span> in the same folder on a Mac. If the installer put Tapir in that Archicad too, turn that one off, so only yours loads.':
        'Öffnen Sie in Archicad <em>Options &gt; Add-On Manager</em>, wählen Sie <em>Edit List of Available Add-Ons</em>, dann <em>Add</em>, und suchen Sie die Datei aus, die der Build geschrieben hat: für Archicad 30 <span class="mono">archicad-addon/Build/AC30/RelWithDebInfo/TapirAddOn_AC30_Win.apx</span> unter Windows oder <span class="mono">TapirAddOn_AC30_Mac.bundle</span> im selben Ordner auf einem Mac. Hat der Installer Tapir auch in dieses Archicad gelegt, schalten Sie jenes aus, damit nur Ihres geladen wird.',
    'Check that it is yours': 'Prüfen, ob es Ihres ist',
    'With a project open, run the example of <code>GetAddOnVersion</code>. Your build answers with the version <span class="mono">main</span> carries, one patch ahead of the latest release, so you can tell it from an installed Tapir.':
        'Führen Sie bei geöffnetem Projekt das Beispiel von <code>GetAddOnVersion</code> aus. Ihr Build antwortet mit der Version, die <span class="mono">main</span> trägt, einen Patch vor dem neuesten Release, sodass Sie ihn von einem installierten Tapir unterscheiden können.',
    'Change it, and build again': 'Ändern und neu bauen',
    'Archicad loads the add-on when it starts, so quit Archicad before you build again, then start it and try your change: with a short script like the example, or with the change\'s check in the <a href="#test-it">test runner</a>.':
        'Archicad lädt das Add-On beim Start; beenden Sie Archicad also, bevor Sie neu bauen, starten Sie es dann und probieren Sie Ihre Änderung aus: mit einem kurzen Skript wie dem Beispiel oder mit der Prüfung der Änderung im <a href="#test-it">Test Runner</a>.',

    // Add a command
    'Add a command': 'Einen Befehl hinzufügen',
    'A new command, <em>in short.</em>': 'Ein neuer Befehl, <em>kurz gefasst.</em>',
    '<span class="mono">tools/new_command.py</span> writes most of this from a short spec; the code that calls Archicad\'s API and a real test are yours.':
        '<span class="mono">tools/new_command.py</span> schreibt das meiste davon aus einer kurzen Beschreibung; der Code, der die API von Archicad aufruft, und ein echter Test sind Ihre Sache.',
    '<b aria-hidden="true">1</b><strong>Write the class</strong><span>In the right <span class="mono">Sources/*Commands.cpp</span>, with its input and response schemas, reusing the helpers of <span class="mono">CommandBase</span> and the shared schema definitions.</span>':
        '<b aria-hidden="true">1</b><strong>Die Klasse schreiben</strong><span>In der passenden <span class="mono">Sources/*Commands.cpp</span>, mit ihren Eingabe- und Antwortschemas, unter Wiederverwendung der Hilfsfunktionen von <span class="mono">CommandBase</span> und der gemeinsamen Schemadefinitionen.</span>',
    '<b aria-hidden="true">2</b><strong>Register it</strong><span>In <span class="mono">AddOnMain.cpp</span>, with the version Tapir is at and a clear description, which becomes its entry in the command reference.</span>':
        '<b aria-hidden="true">2</b><strong>Ihn registrieren</strong><span>In <span class="mono">AddOnMain.cpp</span>, mit der aktuellen Version von Tapir und einer klaren Beschreibung, die sein Eintrag in der Befehlsreferenz wird.</span>',
    '<b aria-hidden="true">3</b><strong>Add an example</strong><span>A short script in <span class="mono">Examples/</span> that calls it, shown with the command.</span>':
        '<b aria-hidden="true">3</b><strong>Ein Beispiel hinzufügen</strong><span>Ein kurzes Skript in <span class="mono">Examples/</span>, das ihn aufruft, beim Befehl gezeigt.</span>',
    '<b aria-hidden="true">4</b><strong>Add a check</strong><span>A file in <span class="mono">Test/checks/</span> that makes its own elements and reads the result back, so it fails without your change.</span>':
        '<b aria-hidden="true">4</b><strong>Eine Prüfung hinzufügen</strong><span>Eine Datei in <span class="mono">Test/checks/</span>, die ihre eigenen Elemente erstellt und das Ergebnis zurückliest, sodass sie ohne Ihre Änderung fehlschlägt.</span>',
    '<b aria-hidden="true">5</b><strong>Write a release note</strong><span>End the commit with a <span class="mono">Release-note:</span> line: one plain sentence for an architect.</span>':
        '<b aria-hidden="true">5</b><strong>Eine Release-Notiz schreiben</strong><span>Beenden Sie den Commit mit einer Zeile <span class="mono">Release-note:</span>: ein einfacher Satz für einen Architekten.</span>',
    '<b aria-hidden="true">6</b><strong>Open a pull request</strong><span>It is built for every Archicad version, reviewed and tested in Archicad, then released on a Monday.</span>':
        '<b aria-hidden="true">6</b><strong>Einen Pull Request öffnen</strong><span>Er wird für jede Archicad-Version gebaut, geprüft und in Archicad getestet und dann an einem Montag veröffentlicht.</span>',
    'Building the add-on, the rules for checks and what helps most are in <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/CONTRIBUTING.md">the contributing guide</a>. Testing pull requests on your own Archicad is on <a href="../test/">Help test</a>.':
        'Wie man das Add-On baut, die Regeln für Prüfungen und was am meisten hilft, steht im <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/CONTRIBUTING.md">Leitfaden für Beiträge</a>. Wie Sie Pull Requests in Ihrem eigenen Archicad testen, steht unter <a href="../test/">Mittesten</a>.',

    // Try it by hand
    'Try it by hand': 'Von Hand ausprobieren',
    'One command, <em>by hand.</em>': 'Ein Befehl, <em>von Hand.</em>',
    'The quickest loop while you write a command: run its example against your build and read the whole answer, before a script or Grasshopper is involved. <span class="mono">tools/new_command.py</span> writes a starter example for a new command, and with <code>debug = True</code> the <span class="mono">aclib</span> helper prints what it sends and what Archicad answers.':
        'Der schnellste Weg, während Sie einen Befehl schreiben: Führen Sie sein Beispiel gegen Ihren Build aus und lesen Sie die ganze Antwort, bevor ein Skript oder Grasshopper ins Spiel kommt. <span class="mono">tools/new_command.py</span> schreibt für einen neuen Befehl ein erstes Beispiel, und mit <code>debug = True</code> gibt das Hilfsmodul <span class="mono">aclib</span> aus, was es sendet und was Archicad antwortet.',
    '<strong>Refused by Archicad.</strong> Archicad checks the parameters against the command\'s schema before your code runs, and <span class="mono">aclib</span> prints its error. When Tapir is not loaded at all, it says that instead.':
        '<strong>Von Archicad abgelehnt.</strong> Archicad prüft die Parameter gegen das Schema des Befehls, bevor Ihr Code läuft, und <span class="mono">aclib</span> gibt den Fehler aus. Ist Tapir gar nicht geladen, sagt es stattdessen das.',
    '<strong>Failed as a whole.</strong> The command answers with an <code>error</code> that has a <code>code</code> and a <code>message</code>.':
        '<strong>Als Ganzes fehlgeschlagen.</strong> Der Befehl antwortet mit einem <code>error</code>, der einen <code>code</code> und eine <code>message</code> hat.',
    '<strong>Failed for one item.</strong> A command that works on a list answers with <code>executionResults</code>, one for each item, each with <code>success</code> and, when it failed, its <code>error</code>.':
        '<strong>Für einen Eintrag fehlgeschlagen.</strong> Ein Befehl, der mit einer Liste arbeitet, antwortet mit <code>executionResults</code>, einem pro Eintrag, jeweils mit <code>success</code> und, wenn er fehlschlug, seinem <code>error</code>.',
    'An example, with debug on': 'Ein Beispiel, mit Debug-Ausgabe',

    // Test it
    'Test it': 'Testen',
    'Test it <em>before you push.</em>': 'Testen, <em>bevor Sie pushen.</em>',
    'The build checks run these too, but a failure there costs you a round trip. Run the quick ones after every change, and your check in Archicad before you open the pull request.':
        'Die Build-Prüfungen führen das ebenfalls aus, aber ein Fehler dort kostet Sie eine zusätzliche Runde. Führen Sie die schnellen nach jeder Änderung aus und Ihre Prüfung in Archicad, bevor Sie den Pull Request öffnen.',
    'Without Archicad, in a minute': 'Ohne Archicad, in einer Minute',
    'The first line writes the command reference from your code, so the next two see your command: one example for each command, and every check\'s steps against the schemas of the commands they call. The last line puts the reference back, as the Monday release writes it.':
        'Die erste Zeile schreibt die Befehlsreferenz aus Ihrem Code, damit die nächsten beiden Ihren Befehl sehen: ein Beispiel für jeden Befehl, und die Schritte jeder Prüfung gegen die Schemas der Befehle, die sie aufrufen. Die letzte Zeile setzt die Referenz zurück, denn sie schreibt das Release am Montag.',
    'In Archicad, with your build': 'In Archicad, mit Ihrem Build',
    'Start Archicad with your build loaded and a new, empty project, then run your check with the test runner. It finds Archicad\'s port itself and needs no GitHub account.':
        'Starten Sie Archicad mit Ihrem Build und einem neuen, leeren Projekt, und führen Sie dann Ihre Prüfung mit dem Test Runner aus. Er findet den Port von Archicad selbst und braucht kein GitHub-Konto.',
    'After <span class="mono">setup</span>, which asks a few questions once, <span class="mono">trial --ac 30 --build &lt;your add-on&gt;</span> runs the whole round for you: it loads your build, starts Archicad, runs the checks, quits and puts your own Tapir back. The <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/tools/community-test-runner/README.md">runner\'s guide</a> has every command.':
        'Nach <span class="mono">setup</span>, das einmal ein paar Fragen stellt, erledigt <span class="mono">trial --ac 30 --build &lt;your add-on&gt;</span> die ganze Runde für Sie: Es lädt Ihren Build, startet Archicad, führt die Prüfungen aus, beendet Archicad und stellt Ihr eigenes Tapir wieder her. Die <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/tools/community-test-runner/README.md">Anleitung des Runners</a> beschreibt alle Befehle.',

    // The other pieces
    'The other pieces': 'Die anderen Teile',
    'The plugin and the website, <em>too.</em>': 'Das Plugin und die Website <em>ebenso.</em>',
    'Each builds on its own, without the add-on.': 'Beide lassen sich für sich bauen, ohne das Add-On.',
    'On Windows, with Visual Studio and its .NET desktop workload. Run it in the Developer Command Prompt that Visual Studio installs.':
        'Unter Windows, mit Visual Studio und seinem Workload für .NET-Desktopentwicklung. Führen Sie den Befehl in der Developer Command Prompt aus, die Visual Studio installiert.',
    'In Rhino, run <span class="mono">GrasshopperDeveloperSettings</span>, add the build\'s folder, <span class="mono">grasshopper-plugin/<wbr>TapirGrasshopperPlugin/<wbr>bin/<wbr>Debug/<wbr>net48</span> for Rhino 7 or <span class="mono">net7.0</span> next to it for Rhino 8, and start Grasshopper. If the tapir package is installed from the Package Manager, uninstall it first, so only yours loads.':
        'Führen Sie in Rhino <span class="mono">GrasshopperDeveloperSettings</span> aus, fügen Sie den Ordner des Builds hinzu, <span class="mono">grasshopper-plugin/<wbr>TapirGrasshopperPlugin/<wbr>bin/<wbr>Debug/<wbr>net48</span> für Rhino 7 oder <span class="mono">net7.0</span> daneben für Rhino 8, und starten Sie Grasshopper. Ist das Paket tapir aus dem Package Manager installiert, deinstallieren Sie es zuerst, damit nur Ihres geladen wird.',
    'The website': 'Die Website',
    'Plain HTML, CSS and JavaScript in <span class="mono">docs/</span>, with nothing to build. Serve the folder and open <span class="mono">http://localhost:8000/</span>; add <span class="mono">?lang=de</span> to a page\'s address to see it in German.':
        'Reines HTML, CSS und JavaScript in <span class="mono">docs/</span>, ohne Build-Schritt. Stellen Sie den Ordner mit einem lokalen Server bereit und öffnen Sie <span class="mono">http://localhost:8000/</span>; hängen Sie <span class="mono">?lang=de</span> an die Adresse einer Seite an, um sie auf Deutsch zu sehen.',
    'Every page follows <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/branding/WEBSITE_STYLE.md">the style rules</a>, and every text it shows needs its seven translations in <span class="mono">docs/assets/i18n/</span>. Before you push, <span class="mono">tools/<wbr>check_site_lists.py</span> checks the links and the lists against the code.':
        'Jede Seite folgt <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/branding/WEBSITE_STYLE.md">den Stilregeln</a>, und jeder Text, den sie zeigt, braucht seine sieben Übersetzungen in <span class="mono">docs/assets/i18n/</span>. Bevor Sie pushen, prüft <span class="mono">tools/<wbr>check_site_lists.py</span> die Links und die Listen gegen den Code.',

    // Before you open it
    'Before you open it': 'Bevor Sie ihn öffnen',
    'What every pull request <em>needs.</em>': 'Was jeder Pull Request <em>braucht.</em>',
    'The build checks and the review look for these, so they are the quickest way to a merge.':
        'Die Build-Prüfungen und das Review achten darauf; sie sind also der schnellste Weg zur Zusammenführung.',
    'A check of its own': 'Eine eigene Prüfung',
    'A file in <span class="mono">Test/checks/</span> that makes its own elements and reads the result back, so it fails without your change. <a href="#find-checks">See one</a>.':
        'Eine Datei in <span class="mono">Test/checks/</span>, die ihre eigenen Elemente erstellt und das Ergebnis zurückliest, sodass sie ohne Ihre Änderung fehlschlägt. <a href="#find-checks">Ein Beispiel ansehen</a>.',
    'Checks only get stricter': 'Prüfungen werden nur strenger',
    'No removed row, wider tolerance or answer that accepts either outcome to make a check pass: the guardrails job fails it.':
        'Keine entfernte Zeile, keine größere Toleranz und keine Antwort, die jedes Ergebnis gelten lässt, nur damit eine Prüfung besteht: Der Guardrails-Job weist das zurück.',
    'Shared shapes, once': 'Gemeinsame Formen, einmal',
    'A shape two commands use is a definition in <span class="mono">CommonSchemaDefinitions.json</span>, which they refer to with <code>$ref</code>.':
        'Eine Form, die zwei Befehle nutzen, ist eine Definition in <span class="mono">CommonSchemaDefinitions.json</span>, auf die sie mit <code>$ref</code> verweisen.',
    'No success for nothing': 'Kein Erfolg ohne Wirkung',
    'When Archicad refuses or ignores a change, the command reads back and returns an error that says so.':
        'Wenn Archicad eine Änderung ablehnt oder ignoriert, liest der Befehl zurück und gibt einen Fehler zurück, der das sagt.',
    'Every Archicad version': 'Jede Archicad-Version',
    'Code that needs a newer API goes inside <code>#if ServerMainVers_…</code>, so the older versions still build.':
        'Code, der eine neuere API braucht, steht innerhalb von <code>#if ServerMainVers_…</code>, damit die älteren Versionen weiter gebaut werden können.',
    'The version main carries': 'Die Version, die main trägt',
    'Register a new command with the version in <span class="mono">tools/package_info.json</span>; the release corrects it when it needs to.':
        'Registrieren Sie einen neuen Befehl mit der Version in <span class="mono">tools/package_info.json</span>; das Release korrigiert sie, wenn nötig.',
    'A line for the notes': 'Eine Zeile für die Release-Notizen',
    'End the commit with <span class="mono">Release-note:</span> or <span class="mono">Release-fix:</span> and one plain sentence for an architect.':
        'Beenden Sie den Commit mit <span class="mono">Release-note:</span> oder <span class="mono">Release-fix:</span> und einem einfachen Satz für einen Architekten.',
    'No generated files': 'Keine erzeugten Dateien',
    'The command reference and the copies for AI assistants are written by the Monday release: leave them out.':
        'Die Befehlsreferenz und die Kopien für KI-Assistenten schreibt das Release am Montag: Lassen Sie sie weg.',

    // Your pull request
    'Your pull request': 'Ihr Pull Request',
    'From pull request to <em>release.</em>': 'Vom Pull Request zum <em>Release.</em>',
    'Most of it runs by itself, and a person decides what a machine cannot.':
        'Das meiste läuft von selbst, und ein Mensch entscheidet, was eine Maschine nicht entscheiden kann.',
    '<b aria-hidden="true">1</b><strong>It is built</strong><span>For every Archicad version on Windows, and the oldest and newest on a Mac. A change only to docs, tests or examples skips the builds.</span>':
        '<b aria-hidden="true">1</b><strong>Er wird gebaut</strong><span>Für jede Archicad-Version unter Windows und für die älteste und die neueste auf einem Mac. Eine Änderung nur an Doku, Tests oder Beispielen überspringt die Builds.</span>',
    '<b aria-hidden="true">2</b><strong>It is checked</strong><span>The examples, every check against the schemas of the commands it calls, the website\'s lists and the guardrails, all without Archicad.</span>':
        '<b aria-hidden="true">2</b><strong>Er wird geprüft</strong><span>Die Beispiele, jede Prüfung gegen die Schemas der Befehle, die sie aufruft, die Listen der Website und die Guardrails, alles ohne Archicad.</span>',
    '<b aria-hidden="true">3</b><strong>Claude reviews it</strong><span>The review bot reads it against the repository\'s rules and sets the <span class="mono">claude-review</span> status. Answer a finding in a comment and it looks again.</span>':
        '<b aria-hidden="true">3</b><strong>Claude macht das Review</strong><span>Der Review-Bot liest ihn anhand der Regeln des Repositorys und setzt den Status <span class="mono">claude-review</span>. Beantworten Sie einen Befund in einem Kommentar, und er sieht noch einmal hin.</span>',
    '<b aria-hidden="true">4</b><strong>Testers run it in Archicad</strong><span>With the <span class="mono">needs-test</span> label, which a maintainer sets, testers\' runners install its build and run its checks and the existing checks it reaches.</span>':
        '<b aria-hidden="true">4</b><strong>Tester lassen ihn in Archicad laufen</strong><span>Mit dem Label <span class="mono">needs-test</span>, das ein Maintainer setzt, installieren die Test Runner der Tester seinen Build und führen seine Prüfungen und die bestehenden Prüfungen aus, die er berührt.</span>',
    '<b aria-hidden="true">5</b><strong>It is merged</strong><span>Green builds, a passing review and a trusted tester\'s pass in the international Archicad: then auto-merge or a maintainer merges it.</span>':
        '<b aria-hidden="true">5</b><strong>Er wird zusammengeführt</strong><span>Grüne Builds, ein bestandenes Review und ein bestandener Test eines vertrauenswürdigen Testers im internationalen Archicad: Dann führt ihn Auto-Merge oder ein Maintainer zusammen.</span>',
    '<b aria-hidden="true">6</b><strong>It ships on Monday</strong><span>The weekly release puts your <span class="mono">Release-note:</span> line in its notes and thanks everyone whose pull request it carries.</span>':
        '<b aria-hidden="true">6</b><strong>Er erscheint am Montag</strong><span>Das wöchentliche Release übernimmt Ihre Zeile <span class="mono">Release-note:</span> in seine Notizen und dankt allen, deren Pull Request es enthält.</span>',
    'The bots\' comments are part of the process, not a verdict on you, and a person reads every pull request too. Ask in the pull request itself, or on <a href="https://discord.gg/NAnSennmpY">Discord</a>.':
        'Die Kommentare der Bots sind Teil des Ablaufs, kein Urteil über Sie, und ein Mensch liest jeden Pull Request ebenfalls. Fragen Sie im Pull Request selbst oder auf <a href="https://discord.gg/NAnSennmpY">Discord</a>.',

    // Words to know
    'Words to know': 'Begriffe',
    'Words you will <em>meet.</em>': 'Begriffe, die Ihnen <em>begegnen.</em>',
    'The terms the code, the issues and this website use.':
        'Die Begriffe, die der Code, die Issues und diese Website verwenden.',
    'Add-On': 'Add-On',
    'A plug-in compiled for one Archicad version: <span class="mono">.apx</span> on Windows, <span class="mono">.bundle</span> on macOS.':
        'Ein Plug-in, kompiliert für eine Archicad-Version: <span class="mono">.apx</span> unter Windows, <span class="mono">.bundle</span> unter macOS.',
    'DevKit': 'DevKit',
    'Graphisoft\'s C++ headers and libraries for add-ons, one per Archicad version.':
        'Die C++-Header und -Bibliotheken von Graphisoft für Add-Ons, eines pro Archicad-Version.',
    'JSON command': 'JSON-Befehl',
    'A named request with JSON parameters and a JSON answer, sent to Archicad\'s port.':
        'Eine benannte Anfrage mit JSON-Parametern und einer JSON-Antwort, an den Port von Archicad gesendet.',
    'Schema': 'Schema',
    'What a command accepts and returns; the command reference and the Python client are built from it.':
        'Was ein Befehl annimmt und zurückgibt; die Befehlsreferenz und der Python-Client werden daraus erstellt.',
    'Official command': 'Offizieller Befehl',
    'Built into Archicad, named <span class="mono">API.…</span>, and there without Tapir.':
        'In Archicad eingebaut, <span class="mono">API.…</span> benannt, und auch ohne Tapir da.',
    'Tapir command': 'Tapir-Befehl',
    'There only with the add-on, and sent through <span class="mono">API.ExecuteAddOnCommand</span>.':
        'Nur mit dem Add-On da, und über <span class="mono">API.ExecuteAddOnCommand</span> gesendet.',
    'The Model Context Protocol, through which an AI app uses tools. The Tapir MCP server makes Tapir\'s commands into tools.':
        'Das Model Context Protocol, über das eine KI-App Werkzeuge nutzt. Der Tapir-MCP-Server macht die Befehle von Tapir zu Werkzeugen.',
    'Tapir\'s official Python client, which can also talk to several Archicads at once.':
        'Der offizielle Python-Client von Tapir, der auch mit mehreren Archicads gleichzeitig sprechen kann.',
    'uv and uvx': 'uv und uvx',
    'A Python launcher. The palette runs scripts with uv, and AI apps start the MCP server with uvx.':
        'Ein Starter für Python. Die Palette führt Skripte mit uv aus, und KI-Apps starten den MCP-Server mit uvx.',
    'Palette': 'Palette',
    'Tapir\'s window in Archicad that lists scripts and runs them.':
        'Das Fenster von Tapir in Archicad, das Skripte auflistet und ausführt.',
    'Check': 'Prüfung',
    'A test of a command, in <span class="mono">archicad-addon/Test/checks/</span>, played in a real Archicad.':
        'Ein Test eines Befehls, in <span class="mono">archicad-addon/Test/checks/</span>, in einem echten Archicad abgespielt.',
    'Test runner': 'Test Runner',
    'A program testers run that installs a pull request\'s add-on in their Archicad and plays its checks.':
        'Ein Programm, das Tester laufen lassen: Es installiert das Add-On eines Pull Requests in ihrem Archicad und spielt seine Prüfungen ab.',

    // Next step
    'Next step': 'Nächster Schritt',
    'Code': 'Code',
    'Read the code': 'Den Code lesen',
    'Start with AddOnMain.cpp and one of the command files, then pick an issue to work on.':
        'Beginnen Sie mit AddOnMain.cpp und einer der Befehlsdateien, und wählen Sie dann ein Issue, an dem Sie arbeiten.',
    'Open the repository': 'Zum Repository',
    'Read the contributing guide': 'Den Leitfaden für Beiträge lesen'
});
