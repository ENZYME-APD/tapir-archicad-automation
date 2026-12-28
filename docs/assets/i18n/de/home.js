/* Deutsch: the home page (index.html and the texts home.js shows). See ../README.md.
   The labels of the floor plan sit in boxes of a fixed width: keep them as short as the English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Tapir – free Archicad add-on: Python scripts, AI and Grasshopper': 'Tapir – kostenloses Archicad-Add-On: Python-Skripte, KI und Grasshopper',
    'Tapir is a free, open-source Archicad add-on: hundreds of extra JSON commands, a palette that runs scripts in one click, and a Grasshopper plugin.':
        'Tapir ist ein kostenloses, quelloffenes Archicad-Add-On: Hunderte zusätzliche JSON-Befehle, eine Palette, die Skripte mit einem Klick ausführt, und ein Grasshopper-Plugin.',

    // The hero
    'Automation for Archicad': 'Automatisierung für Archicad',
    'Archicad, on <em>autopilot.</em>': 'Archicad, mit <em>Autopilot.</em>',
    'Number every door along a line. Colour the model by any property. Check a project before it goes out. Tapir adds hundreds of commands to Archicad and a palette that runs scripts in one click, and lets AI assistants such as Claude work in your model.':
        'Alle Türen entlang einer Linie nummerieren. Das Modell nach einer beliebigen Eigenschaft einfärben. Ein Projekt prüfen, bevor es rausgeht. Tapir fügt Archicad Hunderte Befehle hinzu und eine Palette, die Skripte mit einem Klick ausführt. Und KI-Assistenten wie Claude können in Ihrem Modell arbeiten.',
    'Download the Tapir Installer': 'Den Tapir Installer herunterladen',
    'Download <span class="os">Windows</span>': 'Herunterladen <span class="os">Windows</span>',
    'Download <span class="os">macOS</span>': 'Herunterladen <span class="os">macOS</span>',
    '100% free': '100 % kostenlos',
    'Open source (MIT)': 'Open Source (MIT)',
    'Watch the tutorials': 'Die Tutorials ansehen',
    'Then run the installer, start Archicad and follow <a href="start/">Get started</a> to your first script, in about ten minutes.':
        'Führen Sie dann das Installationsprogramm aus, starten Sie Archicad und folgen Sie <a href="start/">Loslegen</a> bis zu Ihrem ersten Skript, in etwa zehn Minuten.',
    'All downloads': 'Alle Downloads',

    // The floor-plan demo (the script names stay English, as in the palette)
    'running…': 'läuft…',
    'Ground Floor · 1:100': 'Erdgeschoss · 1:100',
    'Try a built-in script': 'Ein mitgeliefertes Skript ausprobieren',
    'Script': 'Skript',
    'Run': 'Ausführen',
    '6 doors numbered D01–D06': '6 Türen nummeriert, D01–D06',
    '6 zones coloured by area': '6 Zonen nach Fläche eingefärbt',
    '3 problems found': '3 Probleme gefunden',
    '<b>Automatic Numbering Based on Polyline</b> · 6 doors numbered D01–D06':
        '<b>Automatic Numbering Based on Polyline</b> · 6 Türen nummeriert, D01–D06',
    'A floor plan of six rooms on which a script numbers the doors, colours the rooms by area or marks problems':
        'Ein Grundriss mit sechs Räumen, in dem ein Skript die Türen nummeriert, die Räume nach Fläche einfärbt oder Probleme markiert',
    'Studio · 24 m²': 'Atelier · 24 m²',
    'Office · 18 m²': 'Büro · 18 m²',
    'Meeting · 32 m²': 'Besprechung · 32 m²',
    'WC · 9 m²': 'WC · 9 m²',
    'Store · 14 m²': 'Lager · 14 m²',
    'Kitchen · 28 m²': 'Küche · 28 m²',
    'Corridor': 'Flur',
    'Studio': 'Atelier',
    'Office': 'Büro',
    'Meeting': 'Besprechung',
    'WC': 'WC',
    'Store': 'Lager',
    'Kitchen': 'Küche',
    'Zone number used twice': 'Zonennummer doppelt',
    'Door without an ID': 'Tür ohne ID',
    'Unclassified object': 'Nicht klassifiziert',
    'Zone area': 'Zonenfläche',
    'under 15 m²': 'unter 15 m²',
    '15 to 25 m²': '15 bis 25 m²',
    'over 25 m²': 'über 25 m²',

    // The figures
    'Tapir in figures': 'Tapir in Zahlen',
    'JSON commands': 'JSON-Befehle',
    'Archicad versions, <span data-live-value="archicad-range"></span>': 'Archicad-Versionen, <span data-live-value="archicad-range"></span>',
    'Of the Archicad API': 'der Archicad-API',
    'Of element settings a command can set': 'der Einstellungen von Elementen, die ein Befehl setzen kann',
    'Scripts to install': 'Skripte zum Installieren',
    'Weekly': 'Jede Woche',
    'Yearly|Monthly|Biweekly': 'Jedes Jahr|Jeden Monat|Alle zwei Wochen',
    'A new release every Monday': 'Jeden Montag eine neue Version',

    // How it works (the same drawing as on the Docs page)
    'How it works': 'So funktioniert es',
    'How it <em>works.</em>': 'So <em>funktioniert es.</em>',
    'Tapir is an add-on that runs inside Archicad. Grasshopper, Python scripts and AI assistants send it commands, and it carries them out in the open project.':
        'Tapir ist ein Add-On, das in Archicad läuft. Grasshopper, Python-Skripte und KI-Assistenten senden ihm Befehle, und es führt sie im geöffneten Projekt aus.',
    'Grasshopper, Python scripts and AI tools send JSON over HTTP to the Tapir Add-On, which calls Archicad\'s C++ API on the BIM model.':
        'Grasshopper, Python-Skripte und KI-Werkzeuge senden JSON über HTTP an das Tapir Add-On, das die C++-API von Archicad auf dem BIM-Modell aufruft.',
    '<strong>Grasshopper</strong><span>The tapir components</span>': '<strong>Grasshopper</strong><span>Die tapir-Komponenten</span>',
    '<strong>Python scripts</strong><span>The palette, or your own</span>': '<strong>Python-Skripte</strong><span>Die der Palette oder eigene</span>',
    '<strong>AI and MCP</strong><span>Assistants and MCP servers</span>': '<strong>KI und MCP</strong><span>Assistenten und MCP-Server</span>',
    '↓ JSON over HTTP ↓': '↓ JSON über HTTP ↓',
    '<strong>Tapir Add-On</strong><span>A stateless JSON layer: one command per request</span>':
        '<strong>Tapir Add-On</strong><span>Eine zustandslose JSON-Schicht: ein Befehl pro Anfrage</span>',
    '<strong>Archicad</strong><span>The BIM model and its C++ API</span>': '<strong>Archicad</strong><span>Das BIM-Modell und seine C++-API</span>',

    // Four ways in
    'Four ways in': 'Vier Wege hinein',
    'Start where you <em>already work.</em>': 'Fangen Sie dort an, wo Sie <em>schon arbeiten.</em>',
    'Three of the four need no programming. All of them use the same commands.':
        'Drei der vier brauchen keine Programmierung. Alle nutzen dieselben Befehle.',
    'For architects': 'Für Architekten',
    'Scripts in the palette': 'Skripte in der Palette',
    'Open the Tapir palette, pick a script and press Run Script. The built-in scripts are there from the start, and more are shared by the community.':
        'Öffnen Sie die Tapir-Palette, wählen Sie ein Skript und klicken Sie auf Run Script. Die mitgelieferten Skripte sind von Anfang an da, weitere teilt die Community.',
    'Browse scripts': 'Skripte ansehen',
    'For everyone': 'Für alle',
    'An AI assistant': 'Ein KI-Assistent',
    'Connect Claude, Codex, Antigravity or a local model through the Tapir MCP server, then ask in plain words: list the walls, fill in properties, check the model.':
        'Verbinden Sie Claude, Codex, Antigravity oder ein lokales Modell über den Tapir-MCP-Server und fragen Sie in einfachen Worten: die Wände auflisten, Eigenschaften ausfüllen, das Modell prüfen.',
    'Connect an AI assistant': 'Einen KI-Assistenten verbinden',
    'For computational designers': 'Für Computational Designer',
    'The <span class="mono">tapir</span> package in Rhino\'s Package Manager. Walls, doors, windows and more as components that read and change the model, with the names of Archicad\'s settings dialogs.':
        'Das Paket <span class="mono">tapir</span> im Package Manager von Rhino. Wände, Türen, Fenster und mehr als Komponenten, die das Modell lesen und ändern, mit den Namen aus den Einstellungsdialogen von Archicad.',
    'Grasshopper guide': 'Grasshopper-Anleitung',
    'For developers': 'Für Entwickler',
    'Python and the JSON API': 'Python und die JSON-API',
    'Every command answers on port 19723, each with a schema and an example. Python\'s standard library is enough.':
        'Jeder Befehl antwortet auf Port 19723, jeder mit einem Schema und einem Beispiel. Die Standardbibliothek von Python genügt.',
    'Command reference': 'Befehlsreferenz',

    // What it does
    'What it does': 'Was es kann',
    'Six jobs it <em>already does.</em>': 'Sechs Aufgaben, die es <em>schon erledigt.</em>',
    'Five built-in scripts of the Tapir palette and one workflow script, each a short Python file you can read and change.':
        'Fünf mitgelieferte Skripte der Tapir-Palette und ein Workflow-Skript, jedes eine kurze Python-Datei, die Sie lesen und ändern können.',
    'Built-in script': 'Mitgeliefertes Skript',
    'Workflow': 'Workflow',
    'Changes the model': 'Ändert das Modell',
    'In the palette:': 'In der Palette:',
    'How to run it': 'So führen Sie es aus',
    'Its code': 'Der Code',
    'Read only': 'Nur lesend',
    'Writes files': 'Schreibt Dateien',
    'Number elements along a line': 'Elemente entlang einer Linie nummerieren',
    'Select a polyline and the doors, zones or objects to number. Each one gets its Element ID in the order the polyline passes it.':
        'Wählen Sie eine Polylinie und die Türen, Zonen oder Objekte, die nummeriert werden sollen. Jedes erhält seine Element ID in der Reihenfolge, in der die Polylinie es passiert.',
    'Colour the model by a property': 'Das Modell nach einer Eigenschaft einfärben',
    'Pick a property; every element gets a colour for its value, with a legend of the values and how many elements have each. Number values can be grouped into ranges.':
        'Wählen Sie eine Eigenschaft; jedes Element erhält eine Farbe für seinen Wert, mit einer Legende der Werte und wie viele Elemente jeden haben. Zahlenwerte lassen sich in Bereiche gruppieren.',
    'Check a project before it goes out': 'Ein Projekt prüfen, bevor es rausgeht',
    'Lists elements without an ID, zones with the same number, unclassified and duplicate elements, empty stories and unused layers. Export the list to Excel or turn it into Issues.':
        'Listet Elemente ohne ID, Zonen mit derselben Nummer, nicht klassifizierte und doppelte Elemente, leere Geschosse und unbenutzte Ebenen auf. Exportieren Sie die Liste nach Excel oder machen Sie daraus Issues.',
    'Publish on a schedule': 'Nach Zeitplan publizieren',
    'Publishes the chosen Publisher Sets now or on a schedule, every few hours or daily at a set time. It can receive the Teamwork changes and update the drawings first, and logs every run.':
        'Publiziert die gewählten Publisher Sets sofort oder nach Zeitplan, alle paar Stunden oder täglich zu einer festen Uhrzeit. Es kann vorher die Teamwork-Änderungen empfangen und die Zeichnungen aktualisieren und protokolliert jeden Lauf.',
    'Tidy up the View Map': 'Die View Map aufräumen',
    'Finds the views that are neither placed on a layout nor published, and moves the ones you choose into a separate folder that keeps their folder structure.':
        'Findet die Ansichten, die weder auf einem Layout platziert noch publiziert sind, und verschiebt die gewählten in einen eigenen Ordner, der ihre Ordnerstruktur beibehält.',
    'Export the model to OBJ': 'Das Modell als OBJ exportieren',
    'Writes the 3D model, or only the selected elements, to a Wavefront OBJ file, one object per element, for Blender and other tools.':
        'Schreibt das 3D-Modell oder nur die ausgewählten Elemente in eine Wavefront-OBJ-Datei, ein Objekt pro Element, für Blender und andere Programme.',

    // What you can do today
    'What you can do today': 'Was heute schon geht',
    'What you can do <em>today.</em>': 'Was Sie <em>heute</em> schon tun können.',
    'Twelve kinds of work offices automate with Tapir, from a palette script to a Grasshopper definition. Each leads to its tutorial, script or guide.':
        'Zwölf Arten von Arbeit, die Büros mit Tapir automatisieren, vom Paletten-Skript bis zur Grasshopper-Definition. Jede führt zu ihrem Tutorial, Skript oder ihrer Anleitung.',
    'Property management': 'Eigenschaften verwalten',
    'Read and update the properties of hundreds of elements in seconds.': 'Die Eigenschaften Hunderter Elemente in Sekunden lesen und aktualisieren.',
    'Geometry generation': 'Geometrie erzeugen',
    'Create walls, slabs and beams from Python, with the settings you choose.': 'Wände, Decken und Unterzüge aus Python erstellen, mit den Einstellungen Ihrer Wahl.',
    'Quantity take-offs': 'Mengenermittlung',
    'Material and element quantities for reports, straight from the model.': 'Material- und Elementmengen für Berichte, direkt aus dem Modell.',
    'AI assistants (MCP)': 'KI-Assistenten (MCP)',
    'Let an AI assistant read and change your model through a Tapir MCP server.': 'Lassen Sie einen KI-Assistenten Ihr Modell über einen Tapir-MCP-Server lesen und ändern.',
    'BCF issue tracking': 'Issues mit BCF verfolgen',
    'Create and track issues and exchange them as BCF files from Python.': 'Issues aus Python erstellen, verfolgen und als BCF-Dateien austauschen.',
    'Classification mapping': 'Klassifizierungen zuordnen',
    'Classify elements by naming conventions or by rules on their geometry.': 'Elemente nach Namenskonventionen oder nach Regeln für ihre Geometrie klassifizieren.',
    'Views and layouts': 'Ansichten und Layouts',
    'Script views, sections and the Layout Book.': 'Ansichten, Schnitte und das Layout Book per Skript steuern.',
    'Model checking': 'Modellprüfung',
    'Find missing values and elements that break the office\'s standards.': 'Fehlende Werte und Elemente finden, die gegen die Bürostandards verstoßen.',
    'Office workflows': 'Büro-Workflows',
    'Python scripts made for your office\'s standards, run from the palette.': 'Python-Skripte für die Standards Ihres Büros, gestartet aus der Palette.',
    'Grasshopper links': 'Grasshopper-Verbindungen',
    'Connect Rhino and Grasshopper definitions to native Archicad elements.': 'Rhino- und Grasshopper-Definitionen mit nativen Archicad-Elementen verbinden.',
    'Element filtering': 'Elemente filtern',
    'Select elements by type, layer, classification or nested properties.': 'Elemente nach Typ, Ebene, Klassifizierung oder verschachtelten Eigenschaften auswählen.',
    'Bulk renaming': 'Massenumbenennung',
    'Rename views, layouts and Publisher Sets to match the project\'s standards.': 'Ansichten, Layouts und Publisher Sets nach den Projektstandards umbenennen.',

    // Your first script
    'Your first script': 'Ihr erstes Skript',
    'One file, <em>run from the palette.</em>': 'Eine Datei, <em>aus der Palette gestartet.</em>',
    'Save this as <code>CountWalls.py</code> in <code>Documents/Tapir/custom-scripts</code>, pick it in the Tapir palette and click <em>Run Script</em>. It uses <code>multiconn_archicad</code>, Tapir\'s official Python client, which the palette installs for you on the first run.':
        'Speichern Sie dies als <code>CountWalls.py</code> in <code>Documents/Tapir/custom-scripts</code>, wählen Sie es in der Tapir-Palette und klicken Sie auf <em>Run Script</em>. Es verwendet <code>multiconn_archicad</code>, den offiziellen Python-Client von Tapir, den die Palette beim ersten Start für Sie installiert.',
    'No package, or another language? Every command is plain JSON on <code>http://127.0.0.1:19723</code>: <a href="start/#without-packages">Get started</a> shows how.':
        'Kein Paket oder eine andere Sprache? Jeder Befehl ist einfaches JSON unter <code>http://127.0.0.1:19723</code>: <a href="start/#without-packages">Loslegen</a> zeigt, wie.',
    'Your first Python script, step by step': 'Ihr erstes Python-Skript, Schritt für Schritt',

    // More
    'More': 'Mehr',
    'Try it on <em>your project.</em>': 'Gleich <em>ausprobieren.</em>',
    'Ask an AI, run a script or follow a tutorial. Also here: <a href="docs/">the reference</a>, <a href="scripts/share/">sharing your own scripts</a> and <a href="about/">the people who build Tapir</a>.':
        'Fragen Sie eine KI, führen Sie ein Skript aus oder folgen Sie einem Tutorial. Außerdem: <a href="docs/">die Referenz</a>, <a href="scripts/share/">eigene Skripte teilen</a> und <a href="about/">die Menschen, die Tapir bauen</a>.',
    'Ask an AI to do it': 'Eine KI erledigt es',
    'Ask in plain words; the AI reads and changes your project through the free Tapir MCP server and asks you before each step. No Collaborate or Max plan needed.':
        'Fragen Sie in einfachen Worten; die KI liest und ändert Ihr Projekt über den kostenlosen Tapir-MCP-Server und fragt Sie vor jedem Schritt. Kein Collaborate- oder Max-Abo nötig.',
    'Run a ready-made script': 'Ein fertiges Skript ausführen',
    'Free scripts shared by architects, each checked to work in any office. Install them from the Script Manager in the Tapir palette.':
        'Kostenlose Skripte, von Architekten geteilt und jeweils geprüft, damit sie in jedem Büro funktionieren. Installieren Sie sie über den Script Manager in der Tapir-Palette.',
    'Automate a real task': 'Eine echte Aufgabe automatisieren',
    'Step by step: export properties to Excel, number doors and windows by zone, rename views, connect Grasshopper.':
        'Schritt für Schritt: Eigenschaften nach Excel exportieren, Türen und Fenster nach Zone nummerieren, Ansichten umbenennen, Grasshopper verbinden.',
    'See the tutorials': 'Zu den Tutorials',
    'Install Tapir': 'Tapir installieren',
    'The installer finds your Archicad versions and adds the Tapir palette. Your first script runs in ten minutes, with no programming.':
        'Der Installer findet Ihre Archicad-Versionen und fügt die Tapir-Palette hinzu. Ihr erstes Skript läuft in zehn Minuten, ohne Programmierung.',
    'New here?': 'Neu hier?',

    // Before and after of the six jobs
    'Before': 'Vorher',
    'After': 'Nachher',
    // What to do with each code box
    'Save as CountWalls.py in Documents/Tapir/custom-scripts': 'Als CountWalls.py in Documents/Tapir/custom-scripts speichern',
    // Links to How Tapir works (dev/), the page for developers
    'Working on Tapir itself? <a href="dev/">How Tapir works</a> follows each of these pieces into its code.':
        'Arbeiten Sie an Tapir selbst? <a href="dev/">So funktioniert Tapir</a> folgt jedem dieser Teile bis in seinen Code.',
});
