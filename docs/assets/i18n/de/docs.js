/* Deutsch: the Docs page (docs/index.html). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad automation docs | Tapir': 'Dokumentation zur Archicad-Automatisierung | Tapir',
    '<a href="../">Tapir</a> / Docs': '<a href="../">Tapir</a> / Doku',

    // References
    'Tapir commands': 'Tapir-Befehle',
    'Search by name, filter by the version a command came in, and open any command for its input and output schema and a Python example.':
        'Nach Namen suchen, nach der Version filtern, in der ein Befehl kam, und jeden Befehl mit seinem Ein- und Ausgabeschema und einem Python-Beispiel öffnen.',
    'Open the reference': 'Zur Referenz',

    // How it works
    'How it works': 'So funktioniert es',
    'How it <em>works.</em>': 'So <em>funktioniert es.</em>',
    'Tapir is an Archicad add-on that turns native API functions into a stateless JSON server on port 19723. Anything that can send an HTTP request can drive Archicad.':
        'Tapir ist ein Archicad-Add-On, das native API-Funktionen zu einem zustandslosen JSON-Server auf Port 19723 macht. Alles, was eine HTTP-Anfrage senden kann, kann Archicad steuern.',
    'Grasshopper, Python scripts and AI tools send JSON over HTTP to the Tapir Add-On, which calls Archicad\'s C++ API on the BIM model.':
        'Grasshopper, Python-Skripte und KI-Werkzeuge senden JSON über HTTP an das Tapir Add-On, das die C++-API von Archicad auf dem BIM-Modell aufruft.',
    '<strong>Grasshopper</strong><span>The tapir components</span>': '<strong>Grasshopper</strong><span>Die tapir-Komponenten</span>',
    '<strong>Python scripts</strong><span>The palette, or your own</span>': '<strong>Python-Skripte</strong><span>Die der Palette oder eigene</span>',
    '<strong>AI and MCP</strong><span>Assistants and MCP servers</span>': '<strong>KI und MCP</strong><span>Assistenten und MCP-Server</span>',
    '↓ JSON over HTTP ↓': '↓ JSON über HTTP ↓',
    '<strong>Tapir Add-On</strong><span>A stateless JSON layer: one command per request</span>':
        '<strong>Tapir Add-On</strong><span>Eine zustandslose JSON-Schicht: ein Befehl pro Anfrage</span>',
    '<strong>Archicad</strong><span>The BIM model and its C++ API</span>': '<strong>Archicad</strong><span>Das BIM-Modell und seine C++-API</span>',

    // Anatomy of a call
    'Anatomy of a call': 'Anatomie eines Aufrufs',
    'Every Tapir command is sent the same way; only <code>commandName</code> and <code>addOnCommandParameters</code> change. <a href="../start/#python">Your first Python script</a>':
        'Jeder Tapir-Befehl wird auf dieselbe Weise gesendet; nur <code>commandName</code> und <code>addOnCommandParameters</code> ändern sich. <a href="../start/#python">Ihr erstes Python-Skript</a>',

    'Get started': 'Loslegen',

    // The page head, Learn, References, Coverage and limits, Next step
    'The <em>docs.</em>': 'Die <em>Doku.</em>',
    'Guides to learn Tapir, references to look things up, and what Tapir covers of the Archicad API.':
        'Anleitungen, um Tapir zu lernen, Referenzen zum Nachschlagen und was Tapir von der Archicad-API abdeckt.',
    'Learn it <em>step by step.</em>': 'Schritt für Schritt <em>lernen.</em>',
    'New to Tapir? Each guide goes from installing to a result in Archicad.':
        'Neu bei Tapir? Jede Anleitung führt von der Installation bis zu einem Ergebnis in Archicad.',
    'No programming': 'Ohne Programmierung',
    'From download to your first script in about ten minutes.': 'Vom Download zum ersten Skript in etwa zehn Minuten.',
    'Install Tapir': 'Tapir installieren',
    'Run your first script': 'Das erste Skript ausführen',
    'Connect an AI assistant': 'Einen KI-Assistenten verbinden',
    'Add more scripts': 'Weitere Skripte hinzufügen',
    'Write a script of your own': 'Ein eigenes Skript schreiben',
    'One task each': 'Je eine Aufgabe',
    'A whole task in Archicad, from start to finish, with the script that does it.':
        'Eine ganze Aufgabe in Archicad, von Anfang bis Ende, mit dem Skript, das sie erledigt.',
    'Export properties to Excel': 'Eigenschaften nach Excel exportieren',
    'Connect Grasshopper to Archicad': 'Grasshopper mit Archicad verbinden',
    'Batch rename views': 'Ansichten in einem Schritt umbenennen',
    'Number doors and windows by room': 'Türen und Fenster nach Raum nummerieren',
    'Your first Python script': 'Ihr erstes Python-Skript',
    'The videos': 'Die Videos',
    'Visual scripting': 'Visuelle Programmierung',
    'Read, change and create Archicad elements from Rhino, without writing code.':
        'Archicad-Elemente aus Rhino lesen, ändern und erstellen, ohne Code zu schreiben.',
    'Install the plugin': 'Das Plugin installieren',
    'One component per Archicad tool': 'Eine Komponente pro Archicad-Werkzeug',
    'A first definition: one wall': 'Eine erste Definition: eine Wand',
    'Every component and its inputs': 'Jede Komponente und ihre Eingänge',
    'Plain words': 'Einfache Worte',
    'Let an AI assistant read and change your model, or write a script for you.':
        'Lassen Sie einen KI-Assistenten Ihr Modell lesen und ändern oder ein Skript für Sie schreiben.',
    'Connect Claude, Codex or Antigravity': 'Claude, Codex oder Antigravity verbinden',
    'Other AI apps and local models': 'Andere KI-Apps und lokale Modelle',
    'A first prompt': 'Ein erster Prompt',
    'Let an AI write a script': 'Eine KI ein Skript schreiben lassen',
    'References': 'Referenzen',
    'Look it <em>up.</em>': 'Nach<em>schlagen.</em>',
    'When you know what you want to do: the names, the parameters and an example.':
        'Wenn Sie wissen, was Sie tun wollen: die Namen, die Parameter und ein Beispiel.',
    'Elements': 'Elemente',
    'Views, layouts and the Navigator': 'Ansichten, Layouts und der Navigator',
    'Attributes': 'Attribute',
    'Properties': 'Eigenschaften',
    'Classifications': 'Klassifizierungen',
    'IFC': 'IFC',
    'All commands': 'Alle Befehle',
    'Every component of the plugin with its inputs, outputs and the Tapir commands it calls, and the JSON keys of the tool components.':
        'Jede Komponente des Plugins mit ihren Eingängen, Ausgängen und den Tapir-Befehlen, die sie aufruft, und die JSON-Schlüssel der Werkzeugkomponenten.',
    'Python': 'Python',
    'The Python client': 'Der Python-Client',
    '<span class="mono">multiconn_archicad</span> is Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers.':
        '<span class="mono">multiconn_archicad</span> ist der offizielle Python-Client von Tapir: eine Methode für jeden Tapir- und offiziellen Befehl, Parameter, die vor dem Senden geprüft werden, und typisierte Antworten.',
    'Its getting started page': 'Seine Einstiegsseite',
    'Its documentation': 'Seine Dokumentation',
    'On PyPI': 'Auf PyPI',
    'For AI tools': 'Für KI-Werkzeuge',
    'Docs for machines': 'Doku für Maschinen',
    'Every command with its schemas and example, in files an AI assistant or a script can read.':
        'Jeder Befehl mit seinen Schemas und seinem Beispiel, in Dateien, die ein KI-Assistent oder ein Skript lesen kann.',
    'Coverage and limits': 'Abdeckung und Grenzen',
    'What it <em>covers.</em>': 'Was es <em>abdeckt.</em>',
    'Four pages that answer whether Tapir reaches something, each kept up to date from the code.':
        'Vier Seiten, die beantworten, ob Tapir etwas erreicht, jede aus dem Code aktuell gehalten.',
    'Where to check': 'Wo nachsehen',
    'Your question': 'Ihre Frage',
    'Where to look': 'Wo Sie nachsehen',
    'Can the Archicad API do it at all?': 'Kann die Archicad-API das überhaupt?',
    '<a href="../limits/">API limits</a>: what people ask for that the Archicad API does not offer, with what to do instead.':
        '<a href="../limits/">API-Grenzen</a>: was Leute sich wünschen, das die Archicad-API nicht bietet, und was man stattdessen tun kann.',
    'Does Tapir use this function of the Archicad API?': 'Nutzt Tapir diese Funktion der Archicad-API?',
    '<a href="../api-coverage/">API coverage</a>: every function of the API and whether Tapir uses it, is working on it or skipped it, updated every hour.':
        '<a href="../api-coverage/">API-Abdeckung</a>: jede Funktion der API und ob Tapir sie nutzt, daran arbeitet oder sie ausgelassen hat, stündlich aktualisiert.',
    'Can a command change this setting of an element?': 'Kann ein Befehl diese Einstellung eines Elements ändern?',
    '<a href="../field-coverage/">Field coverage</a>: the settings of each element type, and which a command has a key for.':
        '<a href="../field-coverage/">Feldabdeckung</a>: die Einstellungen jedes Elementtyps und für welche ein Befehl einen Schlüssel hat.',
    'Is there a Grasshopper component for this command?': 'Gibt es eine Grasshopper-Komponente für diesen Befehl?',
    '<a href="../gh-coverage/">Grasshopper coverage</a>: which commands have a component, and which inputs each component still lacks.':
        '<a href="../gh-coverage/">Grasshopper-Abdeckung</a>: welche Befehle eine Komponente haben und welche Eingänge jeder Komponente noch fehlen.',
    'Next step': 'Nächster Schritt',
    'Stuck?': 'Nicht weiter?',
    'Ask on Discord': 'Auf Discord fragen',
    'Architects, developers and the maintainers answer there. Or open an issue on GitHub.':
        'Dort antworten Architekten, Entwickler und die Maintainer. Oder eröffnen Sie ein Issue auf GitHub.',
    'Join Discord': 'Zum Discord',
    'Open an issue': 'Ein Issue öffnen',
    'Tapir\'s documentation: guides and tutorials, every JSON command, the Grasshopper components, the Python client, what Tapir covers of the Archicad API, and how a call to Tapir works.':
        'Die Dokumentation von Tapir: Anleitungen und Tutorials, jeder JSON-Befehl, die Grasshopper-Komponenten, der Python-Client, was Tapir von der Archicad-API abdeckt, und wie ein Aufruf an Tapir funktioniert.'
});
