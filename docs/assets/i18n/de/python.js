(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    // The Python page (python/index.html)
    'Archicad Python scripting | Tapir':
        'Archicad-Skripte in Python | Tapir',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Python':
        '<a href="../">Tapir</a> / <a href="../docs/">Doku</a> / Python',
    'Archicad in <em>Python.</em>':
        'Archicad in <em>Python.</em>',
    '<a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> is Tapir\'s official Python client: a method for every Tapir and Archicad command, parameters checked before they are sent, and answers as Python objects. Start with one open project and a short script.':
        '<a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> ist der offizielle Python-Client von Tapir: eine Methode für jeden Tapir- und Archicad-Befehl, Parameter, die vor dem Senden geprüft werden, und Antworten als Python-Objekte. Beginnen Sie mit einem geöffneten Projekt und einem kurzen Skript.',
    'Your first <em>script.</em>':
        'Ihr erstes <em>Skript.</em>',
    'Four steps, from an empty folder to a script you run from Archicad\'s Tapir palette.':
        'Vier Schritte, von einem leeren Ordner zu einem Skript, das Sie aus der Tapir-Palette von Archicad starten.',
    'Get ready':
        'Vorbereiten',
    'Install the Tapir Add-On, as <a href="../start/#install">Get started</a> shows, and <a href="https://docs.astral.sh/uv/getting-started/installation/">uv</a>, which runs Python scripts and installs what they need. The Tapir palette offers to install uv the first time it runs a Python script, so you may have it already.':
        'Installieren Sie das Tapir-Add-On, wie <a href="../start/#install">Loslegen</a> zeigt, und <a href="https://docs.astral.sh/uv/getting-started/installation/">uv</a>, das Python-Skripte ausführt und installiert, was sie brauchen. Die Tapir-Palette bietet die Installation von uv an, wenn sie zum ersten Mal ein Python-Skript startet; vielleicht haben Sie es also schon.',
    'Then open a project in Archicad. For this first script, keep only one Archicad open.':
        'Öffnen Sie dann ein Projekt in Archicad. Lassen Sie für dieses erste Skript nur ein Archicad offen.',
    'Write the script':
        'Das Skript schreiben',
    'Save this as <code>count_walls.py</code> in any folder. The first block tells uv which Python and packages the script needs; the second tells the Tapir palette that the script only reads.':
        'Speichern Sie dies als <code>count_walls.py</code> in einem beliebigen Ordner. Der erste Block sagt uv, welches Python und welche Pakete das Skript braucht; der zweite sagt der Tapir-Palette, dass das Skript nur liest.',
    '<code>api</code> is your client: <code>api.tapir</code> holds Tapir\'s commands and <code>api.official</code> Archicad\'s own. <code>get_elements_by_type</code> returns the identifiers of the walls, which <code>len</code> counts. The script changes nothing in the project.':
        '<code>api</code> ist Ihr Client: <code>api.tapir</code> enthält die Befehle von Tapir und <code>api.official</code> die von Archicad selbst. <code>get_elements_by_type</code> gibt die Kennungen der Wände zurück, die <code>len</code> zählt. Das Skript ändert nichts am Projekt.',
    'Run it':
        'Ausführen',
    'In a terminal, in the script\'s folder. The first run downloads the package; the numbers are your project\'s.':
        'In einem Terminal, im Ordner des Skripts. Der erste Lauf lädt das Paket herunter; die Zahlen sind die Ihres Projekts.',
    'To run it from Archicad, put the file in <code>Documents/Tapir/custom-scripts</code>, open <em>Tapir &gt; Tapir Palette</em>, choose <em>Reload scripts...</em> in its list, then choose the script and run it. The palette tells the script the port of its own Archicad and <code>UnifiedApi()</code> reads it, so the script works on the Archicad you started it from, even with several open.':
        'Um es aus Archicad zu starten, legen Sie die Datei in <code>Documents/Tapir/custom-scripts</code>, öffnen <em>Tapir &gt; Tapir Palette</em>, wählen in ihrer Liste <em>Reload scripts...</em> und dann das Skript und führen es aus. Die Palette teilt dem Skript den Port ihres eigenen Archicad mit, und <code>UnifiedApi()</code> liest ihn, sodass das Skript mit dem Archicad arbeitet, aus dem Sie es gestartet haben, auch wenn mehrere offen sind.',
    'Call any command':
        'Jeden Befehl aufrufen',
    'Every Tapir command is a method of <code>api.tapir</code>, named in snake_case and grouped by task: <a href="../archicad-addon/#GetSelectedElements"><code>GetSelectedElements</code></a> is <code>api.tapir.element.get_selected_elements()</code>, <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a> is <code>api.tapir.element_creation.create_walls()</code>. Your editor\'s completion lists the groups, the methods and their parameters, and the <a href="https://szamosimate.github.io/multiconn_archicad/reference/commands/">command catalogue</a> lists them all. Add these lines to the script to print the selection and the project\'s name:':
        'Jeder Tapir-Befehl ist eine Methode von <code>api.tapir</code>, in snake_case benannt und nach Aufgabe gruppiert: <a href="../archicad-addon/#GetSelectedElements"><code>GetSelectedElements</code></a> ist <code>api.tapir.element.get_selected_elements()</code>, <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a> ist <code>api.tapir.element_creation.create_walls()</code>. Die Vervollständigung Ihres Editors listet die Gruppen, die Methoden und ihre Parameter, und der <a href="https://szamosimate.github.io/multiconn_archicad/reference/commands/">Befehlskatalog</a> listet sie alle. Fügen Sie diese Zeilen zum Skript hinzu, um die Auswahl und den Namen des Projekts auszugeben:',
    'A command the client does not know yet can still be sent as plain JSON: <code>CoreCommands().post_tapir_command("GetProjectInfo")</code> returns its answer as a dictionary.':
        'Einen Befehl, den der Client noch nicht kennt, können Sie trotzdem als reines JSON senden: <code>CoreCommands().post_tapir_command("GetProjectInfo")</code> gibt seine Antwort als Dictionary zurück.',
    'Good to know':
        'Gut zu wissen',
    '<b>Target</b><strong>Which Archicad</strong><span>Without a port, <code>UnifiedApi()</code> uses the first Archicad it finds on ports 19723 to 19743, not the window in front. Give one with <code>UnifiedApi(port=19724)</code>, but not in a script for the palette, which passes its own.</span>':
        '<b>Ziel</b><strong>Welches Archicad</strong><span>Ohne Port nimmt <code>UnifiedApi()</code> das erste Archicad, das es auf den Ports 19723 bis 19743 findet, nicht das Fenster im Vordergrund. Geben Sie einen mit <code>UnifiedApi(port=19724)</code> an, aber nicht in einem Skript für die Palette, die ihren eigenen übergibt.</span>',
    '<b>Errors</b><strong>If it fails</strong><span><code>APIConnectionError</code> means no Archicad answered: open a project, and check the port. If <code>uv</code> is not recognized, install it and open a new terminal.</span>':
        '<b>Fehler</b><strong>Wenn es scheitert</strong><span><code>APIConnectionError</code> bedeutet, dass kein Archicad geantwortet hat: Öffnen Sie ein Projekt und prüfen Sie den Port. Wird <code>uv</code> nicht erkannt, installieren Sie es und öffnen Sie ein neues Terminal.</span>',
    '<b>Projects</b><strong>Several Archicads</strong><span>To find, choose or switch projects, add multiconn_archicad\'s <a href="https://szamosimate.github.io/multiconn_archicad/connection-management/discovery-and-selection/">connection management</a> when your tool needs it.</span>':
        '<b>Projekte</b><strong>Mehrere Archicads</strong><span>Um Projekte zu finden, auszuwählen oder zu wechseln, nehmen Sie das <a href="https://szamosimate.github.io/multiconn_archicad/connection-management/discovery-and-selection/">Verbindungsmanagement</a> von multiconn_archicad hinzu, wenn Ihr Werkzeug es braucht.</span>',
    'Next step':
        'Nächster Schritt',
    'Documentation':
        'Dokumentation',
    'The multiconn_archicad docs':
        'Die Doku von multiconn_archicad',
    'Element queries, properties, errors, several projects and whole applications, by the package\'s author.':
        'Elementabfragen, Eigenschaften, Fehler, mehrere Projekte und ganze Anwendungen, vom Autor des Pakets.',
    'Read the documentation':
        'Zur Dokumentation',
    'Tutorial':
        'Tutorial',
    'Without a package':
        'Ohne Paket',
    'The same start with Tapir\'s own <span class="mono">aclib</span> helper and Python\'s standard library.':
        'Derselbe Einstieg mit Tapirs eigenem Helfer <span class="mono">aclib</span> und der Standardbibliothek von Python.',
    'Read the tutorial':
        'Zum Tutorial',
    'Reference':
        'Referenz',
    'Every command':
        'Jeder Befehl',
    'Each Tapir command with its parameters, its answer and an example.':
        'Jeder Tapir-Befehl mit seinen Parametern, seiner Antwort und einem Beispiel.',
    'Open the reference':
        'Zur Referenz',
    'Script Archicad in Python with multiconn_archicad, Tapir\'s official Python client: install it, count the walls of the open project, and run the script from the Tapir palette.':
        'Archicad mit Python skripten, mit multiconn_archicad, dem offiziellen Python-Client von Tapir: installieren, die Wände des geöffneten Projekts zählen und das Skript aus der Tapir-Palette starten.'
});
