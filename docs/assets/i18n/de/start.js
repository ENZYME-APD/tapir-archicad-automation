/* Deutsch: the Get started page (start/index.html). See ../README.md.
   The menu, palette and button names of Archicad and Tapir stay English, as the add-on shows them. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Automate Archicad with Python – get started | Tapir': 'Archicad mit Python automatisieren – erste Schritte | Tapir',
    'Install Tapir, run a script from the Tapir palette in Archicad, add more scripts, write a first Python script and install the Grasshopper plugin.':
        'Tapir installieren, ein Skript aus der Tapir-Palette in Archicad ausführen, weitere Skripte hinzufügen, ein erstes Python-Skript schreiben und das Grasshopper-Plugin installieren.',
    '<a href="../">Tapir</a> / Get started': '<a href="../">Tapir</a> / Loslegen',
    'Get <em>started.</em>': 'Jetzt <em>loslegen.</em>',
    'From download to your first script in about ten minutes. Steps 1 to 4 need no programming; step 3 has you paste a few lines into a settings file.':
        'Vom Download bis zum ersten Skript in etwa zehn Minuten. Die Schritte 1 bis 4 brauchen keine Programmierung; in Schritt 3 fügen Sie ein paar Zeilen in eine Einstellungsdatei ein.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tutorials</strong> Prefer watching? The <a href="../tutorials/">Tapir video tutorials</a> walk through installing Tapir and using it. Written tutorials, step by step: <a href="../tutorials/export-properties-to-excel/">properties to Excel</a>, <a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>, <a href="../tutorials/batch-rename-views/">renaming views</a>, <a href="../tutorials/number-doors-and-windows-by-zone/">numbering doors and windows</a> and <a href="../tutorials/first-python-script/">your first Python script</a>.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tutorials</strong> Lieber zuschauen? Die <a href="../tutorials/">Video-Tutorials zu Tapir</a> zeigen, wie man Tapir installiert und benutzt (auf Englisch). Schriftliche Tutorials (auf Englisch), Schritt für Schritt: <a href="../tutorials/export-properties-to-excel/">Eigenschaften nach Excel</a>, <a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>, <a href="../tutorials/batch-rename-views/">Ansichten umbenennen</a>, <a href="../tutorials/number-doors-and-windows-by-zone/">Türen und Fenster nummerieren</a> und <a href="../tutorials/first-python-script/">Ihr erstes Python-Skript</a>.',
    'Steps': 'Schritte',

    // 1. Install
    'Install Tapir': 'Tapir installieren',
    '<strong>With the installer (recommended).</strong> It finds every Archicad version on the computer and installs the matching add-on into each, so Archicad loads it on its next start.':
        '<strong>Mit dem Installer (empfohlen).</strong> Er findet jede Archicad-Version auf dem Computer und installiert in jede das passende Add-On, sodass Archicad es beim nächsten Start lädt.',
    'Download <span class="os">Windows</span>': 'Herunterladen <span class="os">Windows</span>',
    'Download <span class="os">macOS</span>': 'Herunterladen <span class="os">macOS</span>',
    'Tapir works with Archicad <span data-live-value="archicad-range"></span>, on Windows and macOS.':
        'Tapir läuft mit Archicad <span data-live-value="archicad-range"></span>, unter Windows und macOS.',
    '<strong>macOS:</strong> unzip the download and open the app.':
        '<strong>macOS:</strong> Den Download entpacken und die App öffnen.',
    '<strong>Prefer to install by hand?</strong> Download the <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> or <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> file for your Archicad version from the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">latest release</a>, then in Archicad: <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, browse to the file and click <em>OK</em>.':
        '<strong>Lieber von Hand installieren?</strong> Laden Sie die Datei <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> oder <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> für Ihre Archicad-Version aus dem <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">neuesten Release</a> herunter, dann in Archicad: <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, die Datei auswählen und auf <em>OK</em> klicken.',
    'Tapir keeps itself up to date: it tells you when a new version is out and installs it for you.':
        'Tapir hält sich selbst aktuell: Es meldet, wenn eine neue Version erschienen ist, und installiert sie für Sie.',
    'Uninstall or remove Tapir': 'Tapir deinstallieren oder entfernen',
    'Close Archicad, run the installer again, select the Archicad versions and click <em>Uninstall</em>. If Tapir was installed for all users of the computer, choose that option first (it needs administrator rights).':
        'Schließen Sie Archicad, starten Sie den Installer erneut, wählen Sie die Archicad-Versionen aus und klicken Sie auf <em>Deinstallieren</em>. Wurde Tapir für alle Benutzer des Computers installiert, wählen Sie zuerst diese Option (sie braucht Administratorrechte).',
    'Added by hand? In Archicad, open <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, select the Tapir add-on, click <em>Remove</em> and restart Archicad. Then delete the add-on file if you no longer need it.':
        'Von Hand hinzugefügt? Öffnen Sie in Archicad <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, wählen Sie das Tapir Add-On aus, klicken Sie auf <em>Remove</em> und starten Sie Archicad neu. Löschen Sie danach die Add-On-Datei, wenn Sie sie nicht mehr brauchen.',

    // 2. Run a script
    'Run your first script': 'Das erste Skript ausführen',
    'Tapir runs the scripts with <a href="https://docs.astral.sh/uv/">uv</a>, which brings the Python and the packages each script needs. If uv is not installed yet, Tapir offers to install it the first time you run a script.':
        'Tapir führt die Skripte mit <a href="https://docs.astral.sh/uv/">uv</a> aus, das Python und die Pakete mitbringt, die ein Skript braucht. Ist uv noch nicht installiert, bietet Tapir beim ersten Ausführen eines Skripts an, es zu installieren.',

    // 3. An AI assistant
    'Connect an AI assistant': 'Einen KI-Assistenten verbinden',
    'Claude, Antigravity, Codex or a local model in LM Studio or Ollama can read and change your project through Tapir while you chat: you ask in plain words, and it sends the Tapir commands. It connects through the Tapir MCP server, which runs with uv, the tool from step 2: run a script once first, so that uv is installed.':
        'Claude, Antigravity, Codex oder ein lokales Modell in LM Studio oder Ollama können Ihr Projekt über Tapir lesen und ändern, während Sie chatten: Sie fragen in einfachen Worten, und der Assistent sendet die Tapir-Befehle. Er verbindet sich über den Tapir-MCP-Server, der mit uv läuft, dem Werkzeug aus Schritt 2: Führen Sie zuerst einmal ein Skript aus, damit uv installiert ist.',
    'For <strong>Claude Desktop</strong>: open <em>Settings &gt; Developer</em>, click <em>Edit Config</em>, paste this into <span class="mono">claude_desktop_config.json</span> and save. Then quit Claude completely (closing its window is not enough) and open it again.':
        'Für <strong>Claude Desktop</strong>: Öffnen Sie <em>Settings &gt; Developer</em>, klicken Sie auf <em>Edit Config</em>, fügen Sie dies in <span class="mono">claude_desktop_config.json</span> ein und speichern Sie. Beenden Sie Claude dann ganz (das Fenster zu schließen reicht nicht) und öffnen Sie es wieder.',
    'If the file already lists other servers, keep them: add only the <span class="mono">ArchicadTapir</span> entry inside <span class="mono">mcpServers</span>, with a comma after the entry before it.':
        'Listet die Datei schon andere Server auf, behalten Sie sie: Fügen Sie nur den Eintrag <span class="mono">ArchicadTapir</span> innerhalb von <span class="mono">mcpServers</span> hinzu, mit einem Komma nach dem Eintrag davor.',
    'With a project open in Archicad, ask it: "What Archicad projects do I have open?" An AI assistant can change the model too, so try changes on a copy of your project first.':
        'Öffnen Sie ein Projekt in Archicad und fragen Sie: „Welche Archicad-Projekte habe ich geöffnet?“ Ein KI-Assistent kann das Modell auch ändern; probieren Sie Änderungen also zuerst an einer Kopie Ihres Projekts aus.',
    '<a href="../ai/#mcp-servers">The full setup for Claude, Antigravity, Codex and local models, and what to do when it does not work</a>':
        '<a href="../ai/#mcp-servers">Die vollständige Einrichtung für Claude, Antigravity, Codex und lokale Modelle, und was zu tun ist, wenn es nicht klappt</a>',

    // 4. More scripts
    'Add more scripts': 'Weitere Skripte hinzufügen',
    '<code>path</code> is the folder (on macOS for example <code>/Users/me/Documents/Tapir scripts</code>). In JSON, a Windows path\'s backslashes are doubled.':
        '<code>path</code> ist der Ordner (unter macOS zum Beispiel <code>/Users/me/Documents/Tapir scripts</code>). In JSON werden die Backslashes eines Windows-Pfads verdoppelt.',
    '<code>displayName</code> is the name the palette shows for the folder\'s scripts; without it, the folder\'s name is used.':
        '<code>displayName</code> ist der Name, den die Palette für die Skripte des Ordners zeigt; ohne ihn wird der Name des Ordners verwendet.',
    'Optionally, <code>includePattern</code> and <code>excludePattern</code> are regular expressions that choose which files of the folder the palette lists.':
        'Optional wählen <code>includePattern</code> und <code>excludePattern</code>, reguläre Ausdrücke, welche Dateien des Ordners die Palette auflistet.',
    'The palette lists the folder\'s scripts next to the built-in ones the next time it loads its scripts.':
        'Die Palette listet die Skripte des Ordners neben den mitgelieferten, sobald sie ihre Skripte das nächste Mal lädt.',
    'Many scripts use the helpers of the built-in scripts, the <code>utilities</code> and <code>aclib</code> folders. A Tapir newer than 2.0.0 gives them to every script it runs, so nothing more is needed. With Tapir 2.0.0 or older, copy those two folders from <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">builtin-scripts</a> next to the script.':
        'Viele Skripte nutzen die Hilfsfunktionen der mitgelieferten Skripte, die Ordner <code>utilities</code> und <code>aclib</code>. Ein Tapir neuer als 2.0.0 stellt sie jedem Skript bereit, das es ausführt, es ist also nichts weiter nötig. Mit Tapir 2.0.0 oder älter kopieren Sie diese beiden Ordner aus <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">builtin-scripts</a> neben das Skript.',

    // 5. Python
    'Write a script of your own': 'Ein eigenes Skript schreiben',
    'Save this as <code>CountWalls.py</code> in the folder <code>Documents/Tapir/custom-scripts</code> (make the folder if it is not there yet). In Archicad, choose <em>Tapir Palette</em> from the <em>Tapir</em> menu, then <em>Reload scripts...</em> at the bottom of its script list, pick <em>CountWalls</em> and click <em>Run Script</em>. What it prints appears in Archicad\'s Session Report window.':
        'Speichern Sie dies als <code>CountWalls.py</code> im Ordner <code>Documents/Tapir/custom-scripts</code> (legen Sie den Ordner an, falls es ihn noch nicht gibt). Wählen Sie in Archicad <em>Tapir Palette</em> im Menü <em>Tapir</em>, dann <em>Reload scripts...</em> unten in der Skriptliste, wählen Sie <em>CountWalls</em> und klicken Sie auf <em>Run Script</em>. Was das Skript ausgibt, erscheint im Fenster Session Report von Archicad.',
    'The script uses <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>, Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers. The palette runs the script with uv, which installs Python and the package for you on the first run. The <a href="../tutorials/first-python-script/">first Python script tutorial</a> explains every line and what to do when it does not work.':
        'Das Skript verwendet <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>, den offiziellen Python-Client von Tapir: eine Methode für jeden Tapir- und jeden offiziellen Befehl, Parameter, die vor dem Senden geprüft werden, und typisierte Antworten. Die Palette führt das Skript mit uv aus, das beim ersten Start Python und das Paket für Sie installiert. Das <a href="../tutorials/first-python-script/">Tutorial zum ersten Python-Skript</a> erklärt jede Zeile und was zu tun ist, wenn es nicht funktioniert.',
    '<strong>Without any package</strong>, for another language or to see what goes over the wire: Archicad answers JSON commands on <code>http://127.0.0.1:19723</code> while a project is open (with several Archicads open, the next ones use 19724, 19725 and so on). Tapir\'s commands are called through Archicad\'s <code>API.ExecuteAddOnCommand</code> command, in the <code>TapirCommand</code> namespace. Python\'s standard library is enough:':
        '<strong>Ganz ohne Paket</strong>, für eine andere Sprache oder um zu sehen, was übertragen wird: Archicad beantwortet JSON-Befehle unter <code>http://127.0.0.1:19723</code>, solange ein Projekt geöffnet ist (sind mehrere Archicads offen, nutzen die weiteren 19724, 19725 und so fort). Die Befehle von Tapir werden über den Archicad-Befehl <code>API.ExecuteAddOnCommand</code> aufgerufen, im Namespace <code>TapirCommand</code>. Die Standardbibliothek von Python genügt:',
    'Graphisoft\'s <a href="https://pypi.org/project/archicad/"><code>archicad</code> package</a> sends the same commands and finds the port by itself, if you prefer it. Save your script in the <a href="#marketplace">custom-scripts folder</a> to run it from the Tapir palette.':
        'Das <a href="https://pypi.org/project/archicad/">Paket <code>archicad</code></a> von Graphisoft sendet dieselben Befehle und findet den Port selbst, falls Sie es bevorzugen. Speichern Sie Ihr Skript im <a href="#marketplace">Ordner custom-scripts</a>, um es aus der Tapir-Palette auszuführen.',
    '<a href="../archicad-addon/">All commands, with schemas and examples</a>':
        '<a href="../archicad-addon/">Alle Befehle, mit Schemas und Beispielen</a>',

    // 6. Grasshopper
    'Use it from Grasshopper': 'Aus Grasshopper verwenden',
    'In Rhino, open the Package Manager (the <code>PackageManager</code> command, or <em>Tools &gt; Package Manager</em>), search for <span class="mono">tapir</span>, install it and restart Rhino. Its components are on the <em>Tapir</em> tab in Grasshopper and work with the Archicad that runs Tapir. Its tool components, one per Archicad tool from Walls and Slabs to Lines and Texts, read and change Archicad elements with the names you know from Archicad\'s settings dialogs.':
        'Öffnen Sie in Rhino den Package Manager (den Befehl <code>PackageManager</code> oder <em>Tools &gt; Package Manager</em>), suchen Sie nach <span class="mono">tapir</span>, installieren Sie es und starten Sie Rhino neu. Die Komponenten liegen in Grasshopper auf dem Reiter <em>Tapir</em> und arbeiten mit dem Archicad, in dem Tapir läuft. Die Werkzeug-Komponenten, eine je Archicad-Werkzeug von Walls und Slabs bis Lines und Texts, lesen und ändern Archicad-Elemente mit den Namen, die Sie aus den Einstellungsdialogen von Archicad kennen.',
    '<a href="../grasshopper/">The Grasshopper guide</a>': '<a href="../grasshopper/">Die Grasshopper-Anleitung</a>',

    // Next step
    'Next step': 'Nächster Schritt',
    'Find a script': 'Ein Skript finden',
    'Scripts shared by architects, checked and adapted for any office.':
        'Von Architekten geteilte Skripte, geprüft und für jedes Büro angepasst.',
    'Browse scripts': 'Skripte durchsehen',
    'The command reference': 'Die Befehlsreferenz',
    'Every Tapir command with its parameters, its response and a Python example.':
        'Jeder Tapir-Befehl mit seinen Parametern, seiner Antwort und einem Python-Beispiel.',
    'Open the reference': 'Zur Referenz',
    'Stuck?': 'Nicht weiter?',
    'Ask on Discord': 'Auf Discord fragen',
    'Architects, developers and the maintainers answer there. Or open an issue on GitHub.':
        'Dort antworten Architekten, Entwickler und die Maintainer. Oder eröffnen Sie ein Issue auf GitHub.',
    'Join Discord': 'Discord beitreten',

    // Drawn Archicad screens, the Script Manager and the folded setup text
    'Tapir adds a <em>Tapir</em> menu to Archicad, with the <em>Tapir Palette</em>: a small bar with a list of scripts and a button that runs the one you pick. The built-in scripts are there from the start. Try <em>ProjectHealthCheck.py</em>: it lists elements without an ID, zones with the same number, unclassified elements and more, and changes the model only when you ask it to create Issues.':
        'Tapir fügt Archicad ein Menü <em>Tapir</em> hinzu, mit der <em>Tapir Palette</em>: eine kleine Leiste mit einer Liste von Skripten und einer Schaltfläche, die das gewählte ausführt. Die mitgelieferten Skripte sind von Anfang an da. Probieren Sie <em>ProjectHealthCheck.py</em>: Es listet Elemente ohne ID, Zonen mit gleicher Nummer, nicht klassifizierte Elemente und mehr auf und ändert das Modell nur, wenn Sie es Issues anlegen lassen.',
    'What this step looks like in Archicad':
        'So sieht dieser Schritt in Archicad aus',
    '<strong>Open the palette.</strong> In Archicad\'s menu bar, choose <em>Tapir &gt; Tapir Palette</em>.':
        '<strong>Die Palette öffnen.</strong> Wählen Sie in der Menüleiste von Archicad <em>Tapir &gt; Tapir Palette</em>.',
    '<strong>Pick a script, run it.</strong> Choose <em>ProjectHealthCheck.py</em> in the palette\'s list, then click the triangle, <em>Run Script</em>.':
        '<strong>Ein Skript wählen und ausführen.</strong> Wählen Sie <em>ProjectHealthCheck.py</em> in der Liste der Palette und klicken Sie auf das Dreieck, <em>Run Script</em>.',
    '<strong>See what it found.</strong> The script opens its own window: press <em>Run checks</em>, then click a finding to see it highlighted in the model.':
        '<strong>Sehen, was es gefunden hat.</strong> Das Skript öffnet ein eigenes Fenster: Klicken Sie auf <em>Run checks</em> und dann auf einen Befund, um ihn im Modell hervorgehoben zu sehen.',
    '<em>Tapir &gt; Manage Script Shortcuts...</em> puts up to six scripts in the Tapir menu, as <em>Run Script Shortcut 1</em> to <em>6</em>.':
        '<em>Tapir &gt; Manage Script Shortcuts...</em> legt bis zu sechs Skripte ins Tapir-Menü, als <em>Run Script Shortcut 1</em> bis <em>6</em>.',
    'The round button at the right end of the palette, <em>Record</em>, records the commands Archicad is sent while it is on, by your scripts, Grasshopper or an AI assistant. Press it again to stop: Tapir saves them as a Python script that sends the same commands again, listed in the palette under <em>Recordings</em>. Official Archicad commands are in it when Tapir\'s scripts or its Grasshopper plugin sent them.':
        'Der runde Knopf am rechten Ende der Palette, <em>Record</em>, zeichnet die Befehle auf, die Archicad erhält, solange er an ist: von Ihren Skripten, Grasshopper oder einem KI-Assistenten. Ein zweiter Klick beendet die Aufnahme: Tapir speichert die Befehle als Python-Skript, das dieselben Befehle noch einmal sendet, in der Palette unter <em>Recordings</em> aufgeführt. Offizielle Archicad-Befehle sind darin, wenn die Skripte von Tapir oder sein Grasshopper-Plugin sie gesendet haben.',
    'Show the text to paste':
        'Den einzufügenden Text zeigen',
    'The <a href="../scripts/">Scripts</a> page collects scripts shared by the community, each one reviewed before it is listed. Install them from Archicad: choose <em>Tapir &gt; Script Manager...</em>, open the <em>Get scripts</em> tab, pick a script and click <em>Install</em>. It then appears in the palette\'s list, under <em>Marketplace</em>.':
        'Die Seite <a href="../scripts/">Skripte</a> sammelt Skripte, die die Community teilt, jedes vor der Aufnahme geprüft. Installieren Sie sie aus Archicad: Wählen Sie <em>Tapir &gt; Script Manager...</em>, öffnen Sie den Reiter <em>Get scripts</em>, wählen Sie ein Skript und klicken Sie auf <em>Install</em>. Danach steht es in der Liste der Palette, unter <em>Marketplace</em>.',
    'Your Tapir has no <em>Script Manager...</em> yet? It came with Tapir 2.0.1: choose <em>Check for Updates...</em> in the <em>Tapir</em> menu.':
        'Ihr Tapir hat noch keinen <em>Script Manager...</em>? Er kam mit Tapir 2.0.1: Wählen Sie <em>Check for Updates...</em> im Menü <em>Tapir</em>.',
    '<strong>Install it.</strong> In <em>Tapir &gt; Script Manager...</em>, the <em>Get scripts</em> tab lists the scripts of the Scripts page. Pick one and click <em>Install</em>.':
        '<strong>Installieren.</strong> In <em>Tapir &gt; Script Manager...</em> listet der Reiter <em>Get scripts</em> die Skripte der Seite Skripte. Wählen Sie eines und klicken Sie auf <em>Install</em>.',
    '<strong>Run it from the palette.</strong> The script is in the palette\'s list, under <em>Marketplace</em>.':
        '<strong>Aus der Palette ausführen.</strong> Das Skript steht in der Liste der Palette, unter <em>Marketplace</em>.',
    'A script from somewhere else, or a folder of your own':
        'Ein Skript von anderswo oder ein eigener Ordner',
    'A script you downloaded or wrote yourself: put it in the <code>Documents/Tapir/custom-scripts</code> folder in your user folder (<em>Add scripts... &gt; Open my scripts folder</em> in the Script Manager opens it), then choose <em>Reload scripts...</em> at the bottom of the palette\'s list.':
        'Ein Skript, das Sie heruntergeladen oder selbst geschrieben haben: Legen Sie es in den Ordner <code>Documents/Tapir/custom-scripts</code> in Ihrem Benutzerordner (<em>Add scripts... &gt; Open my scripts folder</em> im Script Manager öffnet ihn) und wählen Sie dann <em>Reload scripts...</em> unten in der Liste der Palette.',
    'A folder elsewhere, such as one your office shares: tell Tapir about it in its configuration file, <code>Documents/Tapir/config.json</code> in your user folder (Tapir writes it the first time it runs). Add the folder to its <code>localFolders</code> list, keeping the rest of the file as it is:':
        'Ein Ordner an anderer Stelle, etwa einer, den Ihr Büro teilt: Nennen Sie ihn Tapir in seiner Konfigurationsdatei, <code>Documents/Tapir/config.json</code> in Ihrem Benutzerordner (Tapir schreibt sie beim ersten Start). Fügen Sie den Ordner ihrer Liste <code>localFolders</code> hinzu und lassen Sie den Rest der Datei, wie er ist:',

    // The drawn installer and its install modes
    '<strong>Open the installer.</strong> It lists every Archicad on the computer and what Tapir each has. Leave <em>Install for me</em> chosen, tick the Archicad versions you want and click <em>Install</em>.':
        '<strong>Den Installer öffnen.</strong> Er listet jedes Archicad auf dem Computer und welches Tapir es hat. Lassen Sie <em>Install for me</em> gewählt, haken Sie die gewünschten Archicad-Versionen an und klicken Sie auf <em>Install</em>.',
    '<strong>Windows:</strong> <em>Install for me</em> needs no administrator rights. <em>Install for all users of this computer</em> puts the add-on into the Archicad folder under Program Files, which asks for them.':
        '<strong>Windows:</strong> <em>Install for me</em> braucht keine Administratorrechte. <em>Install for all users of this computer</em> legt das Add-On in den Archicad-Ordner unter Programme und fragt deshalb danach.',
    'What the installer looks like': 'So sieht der Installer aus',
    // What to do with each code box
    'Save as CountWalls.py in Documents/Tapir/custom-scripts': 'Als CountWalls.py in Documents/Tapir/custom-scripts speichern',
    'Paste into claude_desktop_config.json': 'In claude_desktop_config.json einfügen',
    'Add to Documents/Tapir/config.json': 'In Documents/Tapir/config.json ergänzen',
    'Save as version.py and run it with Python': 'Als version.py speichern und mit Python ausführen'
});
