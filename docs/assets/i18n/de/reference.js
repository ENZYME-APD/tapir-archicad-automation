/* Deutsch: the heads, headings and introductions of the reference pages (archicad-addon/, api-coverage/,
   gh-coverage/), which stay mostly English (data-i18n-partial). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    // The command reference (archicad-addon/)
    'Archicad JSON API commands reference | Tapir': 'Referenz der Archicad JSON API-Befehle | Tapir',
    'Every JSON command the Tapir add-on adds to Archicad, with its parameters, its response and a Python example, and how to call one from Python.':
        'Jeder JSON-Befehl, den das Tapir Add-On zu Archicad hinzufügt, mit seinen Parametern, seiner Antwort und einem Python-Beispiel, und wie Sie einen davon aus Python aufrufen.',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Commands': '<a href="../">Tapir</a> / <a href="../docs/">Doku</a> / Befehle',
    'Tapir <em>commands.</em>': 'Tapir-<em>Befehle.</em>',
    'The JSON commands the Tapir add-on registers in Archicad, in the <code>TapirCommand</code> namespace, next to Graphisoft\'s official commands. Each command shows its parameters, its response and an example.':
        'Die JSON-Befehle, die das Tapir Add-On in Archicad registriert, im Namensraum <code>TapirCommand</code>, neben den offiziellen Befehlen von Graphisoft. Jeder Befehl zeigt seine Parameter, seine Antwort und ein Beispiel.',
    'New to Tapir? <a href="../start/">Get started</a> shows how to install it and run a first script. Looking for something no command does? <a href="../limits/">What the Archicad API can\'t do</a> lists what Graphisoft\'s API does not offer, with what to do instead.':
        'Neu bei Tapir? <a href="../start/">Loslegen</a> zeigt, wie Sie es installieren und ein erstes Skript ausführen. Sie suchen etwas, das kein Befehl kann? <a href="../limits/">Was die Archicad-API nicht kann</a> listet, was die API von Graphisoft nicht bietet, und was Sie stattdessen tun können.',
    'Calling a <em>command.</em>': 'Einen Befehl <em>aufrufen.</em>',
    'Archicad answers JSON commands on <code>http://127.0.0.1:19723</code> while a project is open (the next Archicads opened use 19724, 19725 and so on). A Tapir command is sent through Archicad\'s <code>API.ExecuteAddOnCommand</code> command.':
        'Archicad beantwortet JSON-Befehle auf <code>http://127.0.0.1:19723</code>, solange ein Projekt geöffnet ist (weitere geöffnete Archicads nutzen 19724, 19725 und so weiter). Ein Tapir-Befehl wird über den Archicad-Befehl <code>API.ExecuteAddOnCommand</code> gesendet.',
    'Python standard library': 'Python-Standardbibliothek',
    'Graphisoft\'s <a href="https://pypi.org/project/archicad/"><code>archicad</code> package</a>':
        'Das <a href="https://pypi.org/project/archicad/"><code>archicad</code>-Paket</a> von Graphisoft',
    'The examples of the commands below use <code>aclib</code>, the small helper in <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Examples">archicad-addon/Examples</a> that sends commands the same way as the standard-library script.':
        'Die Beispiele der Befehle unten nutzen <code>aclib</code>, das kleine Hilfsmodul in <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Examples">archicad-addon/Examples</a>, das Befehle genauso sendet wie das Skript mit der Standardbibliothek.',
    'All <em>commands.</em>': 'Alle <em>Befehle.</em>',

    // The two coverage pages
    'Coverage at a <em>glance.</em>': 'Die Abdeckung auf einen <em>Blick.</em>',
    'By group': 'Nach Gruppe',
    'The whole <em>checklist.</em>': 'Die ganze <em>Checkliste.</em>',

    // The Archicad API coverage (api-coverage/)
    'Archicad API coverage checklist | Tapir': 'Checkliste zur Abdeckung der Archicad-API | Tapir',
    'Which parts of Graphisoft\'s Archicad API the Tapir add-on uses, item by item, kept up to date from every issue, pull request and push to the repository.':
        'Welche Teile der Archicad-API von Graphisoft das Tapir Add-On nutzt, Punkt für Punkt, aktuell gehalten bei jedem Issue, Pull Request und Push in das Repository.',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / API coverage': '<a href="../">Tapir</a> / <a href="../docs/">Doku</a> / API-Abdeckung',
    'Archicad API <em>coverage.</em>': 'Abdeckung der <em>Archicad-API.</em>',
    'What Tapir covers of Graphisoft\'s Archicad API, item by item.': 'Was Tapir von der Archicad-API von Graphisoft abdeckt, Punkt für Punkt.',
    'Which parts of the Archicad API (<span id="archicad-range">every supported Archicad version</span>: C functions with their older names and command ids, and the C++ API) the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> uses, updated several times a day and on every release. See also the <a href="../archicad-addon/">command reference</a>.':
        'Welche Teile der Archicad-API (<span id="archicad-range">jede unterstützte Archicad-Version</span>: C-Funktionen mit ihren älteren Namen und Befehls-IDs, und die C++-API) das <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> nutzt, mehrmals täglich und bei jedem Release aktualisiert. Siehe auch die <a href="../archicad-addon/">Befehlsreferenz</a>.',
    'By part of the API': 'Nach Teil der API',

    // The Grasshopper coverage (gh-coverage/)
    'Grasshopper coverage of the Tapir commands | Tapir': 'Grasshopper-Abdeckung der Tapir-Befehle | Tapir',
    'Which Tapir commands for Archicad the components of the Tapir Grasshopper plugin call, and whether they cover each command\'s parameters or still miss some.':
        'Welche Tapir-Befehle für Archicad die Komponenten des Tapir-Grasshopper-Plugins aufrufen und ob sie alle Parameter jedes Befehls abdecken oder ihnen noch einige fehlen.',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Grasshopper coverage': '<a href="../">Tapir</a> / <a href="../docs/">Doku</a> / Grasshopper-Abdeckung',
    'Grasshopper <em>coverage.</em>': 'Grasshopper-<em>Abdeckung.</em>',
    'Which Tapir commands the Grasshopper components call, and the parameters they still miss.':
        'Welche Tapir-Befehle die Grasshopper-Komponenten aufrufen und welche Parameter ihnen noch fehlen.',
    'Which JSON commands of the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> a component of the Tapir Grasshopper plugin calls, and whether its components cover the command\'s parameters, updated several times a day and on every release. This is a static check of the plugin\'s code: it shows which parameters the components name, not that each one works. See also the <a href="../archicad-addon/">command reference</a> and the <a href="../api-coverage/">Archicad API coverage</a>.':
        'Welche JSON-Befehle des <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-Ons</a> eine Komponente des Tapir-Grasshopper-Plugins aufruft und ob seine Komponenten die Parameter des Befehls abdecken, mehrmals täglich und bei jedem Release aktualisiert. Dies ist eine statische Prüfung des Plugin-Codes: Sie zeigt, welche Parameter die Komponenten nennen, nicht, dass jeder funktioniert. Siehe auch die <a href="../archicad-addon/">Befehlsreferenz</a> und die <a href="../api-coverage/">Abdeckung der Archicad-API</a>.',
    'Parameters of the used commands': 'Parameter der genutzten Befehle',

    // The field coverage (field-coverage/), and its block on the API coverage page
    'Field coverage of the Archicad element types | Tapir':
        'Feldabdeckung der Archicad-Elementtypen | Tapir',
    'Which settings of every Archicad element type a Tapir command has a key of its own for, and which a script can reach only through GetElementFields and SetElementFields.':
        'Für welche Einstellungen jedes Archicad-Elementtyps ein Tapir-Befehl einen eigenen Schlüssel hat und welche ein Skript nur über GetElementFields und SetElementFields erreichen kann.',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Field coverage':
        '<a href="../">Tapir</a> / <a href="../docs/">Doku</a> / Feldabdeckung',
    'Field <em>coverage.</em>':
        'Abdeckung der <em>Felder.</em>',
    'Which settings of each Archicad element type a Tapir command has a key for, and which a script reaches only through the generic field commands.':
        'Für welche Einstellungen jedes Archicad-Elementtyps ein Tapir-Befehl einen Schlüssel hat und welche ein Skript nur über die allgemeinen Feldbefehle erreicht.',
    'Every field of every element type of the Archicad API (<code>API_WallType.thickness</code>, <code>API_RoofType.shellBase.topMat</code>, …), and whether code of the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> writes or reads it by name, so that a command most likely has a key of its own for it. The rest a script reaches only through <a href="../archicad-addon/#GetElementFields"><code>GetElementFields</code></a> and <a href="../archicad-addon/#SetElementFields"><code>SetElementFields</code></a>, on Archicad 29 and 30. This is a static estimate from the code, updated with every push to main, not a test: "key, written" means some code writes the field by name, not that the command applies the value. A command can still answer success and leave the value as it was (#3054), so 100 % here means "has a key", not "takes effect". The <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Test/FieldAudit">field round trip audit</a> measures that in a running Archicad. See also the <a href="../archicad-addon/">command reference</a> and the <a href="../api-coverage/">Archicad API coverage</a>.':
        'Jedes Feld jedes Elementtyps der Archicad-API (<code>API_WallType.thickness</code>, <code>API_RoofType.shellBase.topMat</code>, …) und ob Code des <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-Ons</a> es mit Namen schreibt oder liest, sodass ein Befehl sehr wahrscheinlich einen eigenen Schlüssel dafür hat. Die übrigen erreicht ein Skript nur über <a href="../archicad-addon/#GetElementFields"><code>GetElementFields</code></a> und <a href="../archicad-addon/#SetElementFields"><code>SetElementFields</code></a>, in Archicad 29 und 30. Dies ist eine statische Schätzung aus dem Code, aktualisiert bei jedem Push auf main, kein Test: „key, written“ heißt, dass Code das Feld mit Namen schreibt, nicht, dass der Befehl den Wert anwendet. Ein Befehl kann trotzdem Erfolg melden und den Wert unverändert lassen (#3054), 100 % heißt hier also „hat einen Schlüssel“, nicht „wirkt“. Das <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Test/FieldAudit">Round-Trip-Audit der Felder</a> misst das in einem laufenden Archicad. Siehe auch die <a href="../archicad-addon/">Befehlsreferenz</a> und die <a href="../api-coverage/">Abdeckung der Archicad-API</a>.',
    'By element type':
        'Nach Elementtyp',
    'Element settings':
        'Elementeinstellungen',
    'A call such as <code>ACAPI_Element_Change</code> counts as one used item above, though a command may write only some of an element\'s settings with it. The <a href="../field-coverage/">field coverage</a> lists every setting of every element type, and whether a command has a key of its own for it.':
        'Ein Aufruf wie <code>ACAPI_Element_Change</code> zählt oben als ein genutzter Eintrag, obwohl ein Befehl damit vielleicht nur einige Einstellungen eines Elements schreibt. Die <a href="../field-coverage/">Feldabdeckung</a> listet jede Einstellung jedes Elementtyps und ob ein Befehl einen eigenen Schlüssel dafür hat.',
    // Links to How Tapir works (dev/), the page for developers
    'Want to add a command yourself? <a href="../dev/#add">How Tapir works</a> shows where the add-on\'s code lives and what a new command needs.':
        'Möchten Sie selbst einen Befehl hinzufügen? <a href="../dev/#add">So funktioniert Tapir</a> zeigt, wo der Code des Add-Ons liegt und was ein neuer Befehl braucht.',
    'An item no command uses yet is work you can take on: <a href="../dev/#add">How Tapir works</a> shows where the add-on\'s code lives and how a command is added.':
        'Ein Eintrag, den noch kein Befehl nutzt, ist Arbeit, die Sie übernehmen können: <a href="../dev/#add">So funktioniert Tapir</a> zeigt, wo der Code des Add-Ons liegt und wie ein Befehl hinzukommt.',
    'A field without a key of its own is work you can take on: <a href="../dev/#find-addon">How Tapir works</a> shows where the add-on\'s code lives and how to build it.':
        'Ein Feld ohne eigenen Schlüssel ist Arbeit, die Sie übernehmen können: <a href="../dev/#find-addon">So funktioniert Tapir</a> zeigt, wo der Code des Add-Ons liegt und wie Sie es bauen.',
    'A command without a component is work you can take on: <a href="../dev/#find-grasshopper">How Tapir works</a> shows where the plugin\'s code lives.':
        'Ein Befehl ohne Komponente ist Arbeit, die Sie übernehmen können: <a href="../dev/#find-grasshopper">So funktioniert Tapir</a> zeigt, wo der Code des Plugins liegt.',
});
