/* Deutsch: the Grasshopper page (grasshopper/index.html). See ../README.md.
   Component, input and button names stay English, as Grasshopper shows them. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad Grasshopper live connection | Tapir': 'Live-Verbindung zwischen Archicad und Grasshopper | Tapir',
    'Connect Grasshopper live to a running Archicad with the Tapir plugin: read, change and create Archicad elements from Rhino geometry, without writing code.':
        'Grasshopper mit dem Tapir-Plugin live mit einem laufenden Archicad verbinden: Archicad-Elemente aus Rhino-Geometrie lesen, ändern und erstellen, ohne Code zu schreiben.',
    '<a href="../">Tapir</a> / Grasshopper': '<a href="../">Tapir</a> / Grasshopper',
    'Grasshopper, <em>visually.</em>': 'Grasshopper, <em>visuell.</em>',
    'The Tapir plugin connects Grasshopper to a running Archicad: read elements and their settings, change them, and create new ones from Rhino geometry, without writing code.':
        'Das Tapir-Plugin verbindet Grasshopper mit einem laufenden Archicad: Elemente und ihre Einstellungen lesen, sie ändern und neue aus Rhino-Geometrie erstellen, ohne Code zu schreiben.',

    // What the components do
    'What the components <em>do.</em>': 'Was die Komponenten <em>tun.</em>',
    'Each component sends a Tapir command to Archicad and gives you the answer as Grasshopper data. You find them on the <strong>Tapir</strong> tab, grouped as in Archicad.':
        'Jede Komponente sendet einen Tapir-Befehl an Archicad und gibt Ihnen die Antwort als Grasshopper-Daten. Sie finden sie im Reiter <strong>Tapir</strong>, gruppiert wie in Archicad.',
    '<b>Read</b><strong>Elements and their data</strong><span>Elements by type, story or selection; their properties, classifications, settings and geometry.</span>':
        '<b>Lesen</b><strong>Elemente und ihre Daten</strong><span>Elemente nach Typ, Geschoss oder Auswahl; ihre Eigenschaften, Klassifizierungen, Einstellungen und Geometrie.</span>',
    '<b>Change</b><strong>What you pass in</strong><span>Property values, classifications, layers, IDs and tool settings of the elements you pass in.</span>':
        '<b>Ändern</b><strong>Was Sie übergeben</strong><span>Eigenschaftswerte, Klassifizierungen, Ebenen, IDs und Werkzeugeinstellungen der übergebenen Elemente.</span>',
    '<b>Create</b><strong>From Rhino geometry</strong><span>Walls, doors, windows, railings, level dimensions and more, from points and curves.</span>':
        '<b>Erstellen</b><strong>Aus Rhino-Geometrie</strong><span>Wände, Türen, Fenster, Geländer, Höhenkoten und mehr, aus Punkten und Kurven.</span>',
    '<b>Project</b><strong>The rest of the file</strong><span>Stories, attributes, navigator views, layouts, issues, favorites and libraries.</span>':
        '<b>Projekt</b><strong>Der Rest der Datei</strong><span>Geschosse, Attribute, Navigator-Ausschnitte, Layouts, Anmerkungen, Favoriten und Bibliotheken.</span>',
    'Which Tapir commands have a component, and which settings each covers, is on the <a href="../gh-coverage/">Grasshopper coverage</a> page.':
        'Welche Tapir-Befehle eine Komponente haben und welche Einstellungen jede abdeckt, steht auf der Seite <a href="../gh-coverage/">Grasshopper-Abdeckung</a>.',
    'An input that takes a story, a layer, an attribute, a favorite or one of a few fixed words can get a drop-down to pick from: right-click the component and choose <strong>Add options lists</strong>. The lists of the project are read from Archicad; right-click a list to read it again.':
        'Ein Eingang, der ein Geschoss, eine Ebene, ein Attribut, einen Favoriten oder eines von wenigen festen Wörtern erwartet, kann eine Auswahlliste bekommen: Klicken Sie mit der rechten Maustaste auf die Komponente und wählen Sie <strong>Add options lists</strong>. Die Listen des Projekts werden aus Archicad gelesen; ein Rechtsklick auf eine Liste liest sie neu.',
    'A component that changes elements, such as MoveElements or SetClassifications, hands the elements it got on in its last output. Wire that into the next component that changes them: Grasshopper then runs the two in that order.':
        'Eine Komponente, die Elemente ändert, etwa MoveElements oder SetClassifications, gibt die erhaltenen Elemente an ihrem letzten Ausgang weiter. Verbinden Sie ihn mit der nächsten Komponente, die sie ändert: Dann führt Grasshopper beide in dieser Reihenfolge aus.',

    // Tool components
    'Tool components': 'Werkzeug-Komponenten',
    'One per Archicad <em>tool.</em>': 'Eine je Archicad-<em>Werkzeug.</em>',
    'A tool component works like the Archicad tool of the same name. One JSON input and one JSON output per panel of its settings dialog, keyed by the labels you see there, such as <code>Wall Height</code>.':
        'Eine Werkzeug-Komponente arbeitet wie das gleichnamige Archicad-Werkzeug. Ein JSON-Eingang und ein JSON-Ausgang je Bereich seines Einstellungsdialogs, mit den englischen Beschriftungen, die Sie dort sehen, als Schlüssel, etwa <code>Wall Height</code>.',
    'Tool': 'Werkzeug',
    'Group': 'Gruppe',
    'Placed by': 'Platziert über',
    'Execute writes': 'Execute schreibt',
    'The settings': 'Die Einstellungen',
    'Element ID, layer and draw order': 'Element-ID, Ebene und Anzeigereihenfolge',
    '<b>Refresh</b><strong>Reads</strong><span>Reads the elements in <code>ElementGuid</code> and fills every output.</span>':
        '<b>Refresh</b><strong>Liest</strong><span>Liest die Elemente in <code>ElementGuid</code> und füllt jeden Ausgang.</span>',
    '<b>Execute</b><strong>Writes</strong><span>Writes the given settings to those elements. Only the keys you give are written.</span>':
        '<b>Execute</b><strong>Schreibt</strong><span>Schreibt die angegebenen Einstellungen in diese Elemente. Nur die angegebenen Schlüssel werden geschrieben.</span>',
    '<b>Create</b><strong>Makes new elements</strong><span>From the geometry inputs, starting from the tool\'s defaults or from a <code>FavoriteName</code>.</span>':
        '<b>Create</b><strong>Erstellt neue Elemente</strong><span>Aus den Geometrie-Eingängen, ausgehend von den Standardwerten des Werkzeugs oder von einem <code>FavoriteName</code>.</span>',
    'Nothing is written to Archicad until you press Execute or Create. A JSON output read by Refresh can be fed straight back into the same input. Where Tapir has no command to change an element after it is placed, Execute only writes the ID, layer and draw order, as the table shows.':
        'Nichts wird nach Archicad geschrieben, bevor Sie Execute oder Create drücken. Ein von Refresh gelesener JSON-Ausgang kann direkt wieder in denselben Eingang gegeben werden. Wo Tapir keinen Befehl hat, ein Element nach dem Platzieren zu ändern, schreibt Execute nur die ID, die Ebene und die Anzeigereihenfolge, wie die Tabelle zeigt.',
    'Prefer plain inputs to JSON? The <strong>Settings</strong> component turns one panel of a tool\'s settings dialog into one input per setting, named as in the dialog, and gives the JSON for that panel\'s input. Pick the tool and the panel in its menu. <strong>Read Settings</strong> splits a panel\'s JSON output the same way.':
        'Lieber einzelne Eingänge statt JSON? Die Komponente <strong>Settings</strong> macht aus einem Bereich des Einstellungsdialogs eines Werkzeugs einen Eingang pro Einstellung, benannt wie im Dialog, und gibt das JSON für den Eingang dieses Bereichs aus. Werkzeug und Bereich wählen Sie in ihrem Menü. <strong>Read Settings</strong> teilt die JSON-Ausgabe eines Bereichs ebenso auf.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Note</strong> Some tool components, such as Walls and Slabs, remember the elements their Create made, in the <code>.gh</code> file. The next Create updates them instead of making new ones. Turn this off, or forget them, in the component\'s menu.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Hinweis</strong> Einige Werkzeug-Komponenten, etwa Walls und Slabs, merken sich die Elemente, die ihr Create erstellt hat, in der <code>.gh</code>-Datei. Das nächste Create aktualisiert sie, statt neue zu erstellen. Im Menü der Komponente schalten Sie das aus oder lassen sie vergessen.',

    // Install
    'Install': 'Installation',
    'Install the Tapir Add-On in Archicad': 'Das Tapir-Add-On in Archicad installieren',
    'The components talk to Archicad through the Add-On. <a href="../start/#install">Get started</a> shows how.':
        'Die Komponenten sprechen über das Add-On mit Archicad. <a href="../start/#install">Loslegen</a> zeigt, wie es geht.',
    'Install the <span class="mono">tapir</span> package in Rhino': 'Das Paket <span class="mono">tapir</span> in Rhino installieren',
    'In Rhino 7 or 8, open <em>Tools &gt; Package Manager</em> (or type <code>PackageManager</code>), search for <strong>tapir</strong> and click Install. Restart Rhino.':
        'Öffnen Sie in Rhino 7 oder 8 <em>Tools &gt; Package Manager</em> (oder geben Sie <code>PackageManager</code> ein), suchen Sie nach <strong>tapir</strong> und klicken Sie auf Install. Starten Sie Rhino neu.',
    'Open Archicad, then Grasshopper': 'Erst Archicad, dann Grasshopper öffnen',
    'With a project open in Archicad, start Grasshopper. The <strong>Tapir</strong> tab appears in its toolbar. With more than one Archicad open, give the port of the one you want to the <strong>ConnectArchicad</strong> component (<em>Tapir &gt; General</em>); the first Archicad uses 19723.':
        'Starten Sie Grasshopper, während in Archicad ein Projekt geöffnet ist. Der Reiter <strong>Tapir</strong> erscheint in seiner Werkzeugleiste. Sind mehrere Archicad geöffnet, geben Sie den Port des gewünschten an die Komponente <strong>ConnectArchicad</strong> (<em>Tapir &gt; General</em>); das erste Archicad nutzt 19723.',

    // A first definition
    'A first definition': 'Eine erste Definition',
    'One <em>wall.</em>': 'Eine <em>Wand.</em>',
    'Build this in an empty Grasshopper canvas, with a project open in Archicad:':
        'Bauen Sie dies auf einer leeren Grasshopper-Arbeitsfläche, während in Archicad ein Projekt geöffnet ist:',
    'Place two <strong>Point</strong> parameters and set them to 0,0,0 and 5,0,0. Archicad reads the numbers as metres.':
        'Platzieren Sie zwei <strong>Point</strong>-Parameter und setzen Sie sie auf 0,0,0 und 5,0,0. Archicad liest die Zahlen als Meter.',
    'Place the <strong>Walls</strong> component from <em>Tapir &gt; Design Tools</em>. Connect the points to <code>StartPoint</code> and <code>EndPoint</code>.':
        'Platzieren Sie die Komponente <strong>Walls</strong> aus <em>Tapir &gt; Design Tools</em>. Verbinden Sie die Punkte mit <code>StartPoint</code> und <code>EndPoint</code>.',
    'Place a <strong>Panel</strong> with the text on the right and connect it to <code>GeometryAndPositioning_JSON</code>.':
        'Platzieren Sie ein <strong>Panel</strong> mit dem Text rechts und verbinden Sie es mit <code>GeometryAndPositioning_JSON</code>.',
    'Press <strong>Create</strong>. A 5 m wall appears in Archicad, 3 m high and 30 cm thick.':
        'Drücken Sie <strong>Create</strong>. In Archicad erscheint eine 5 m lange Wand, 3 m hoch und 30 cm dick.',
    'Move a point and press Create again: the same wall moves. Change the panel and press Create: the same wall changes.':
        'Verschieben Sie einen Punkt und drücken Sie erneut Create: Dieselbe Wand bewegt sich. Ändern Sie das Panel und drücken Sie Create: Dieselbe Wand ändert sich.',
    'Press <strong>Refresh</strong> to see every setting of the wall in the JSON outputs. Copy a key from there to set it the next time.':
        'Drücken Sie <strong>Refresh</strong>, um jede Einstellung der Wand in den JSON-Ausgängen zu sehen. Kopieren Sie einen Schlüssel von dort, um ihn beim nächsten Mal zu setzen.',

    // Next step
    'Next step': 'Nächster Schritt',
    'Install the Add-On': 'Das Add-On installieren',
    'Install Tapir and the <span class="mono">tapir</span> package, then try the wall above.':
        'Installieren Sie Tapir und das Paket <span class="mono">tapir</span>, dann probieren Sie die Wand oben aus.',
    'Get started': 'Loslegen',
    'Coverage': 'Abdeckung',
    'Which commands have a component, and which inputs each still lacks.':
        'Welche Befehle eine Komponente haben und welche Eingänge jeweils noch fehlen.',
    'See the coverage': 'Zur Abdeckung',
    'Videos': 'Videos',
    'Watch it work': 'Sehen, wie es funktioniert',
    'The Archicad and Grasshopper tutorials.': 'Die Tutorials zu Archicad und Grasshopper.',
    'Watch the tutorials': 'Zu den Tutorials',

    // The drawn definition of the first wall
    'The definition: two Point parameters go to StartPoint and EndPoint of the Walls component, a Panel to its GeometryAndPositioning_JSON input; Create makes a 5 m wall in Archicad':
        'Die Definition: Zwei Point-Parameter gehen an StartPoint und EndPoint der Komponente Walls, ein Panel an ihren Eingang GeometryAndPositioning_JSON; Create erzeugt in Archicad eine 5 m lange Wand',

    // The drawing of what Refresh, Execute and Create do
    'Refresh reads the wall in Archicad into the Walls component, Execute writes the settings back to the same wall, and Create makes a new wall':
        'Refresh liest die Wand aus Archicad in die Komponente Walls, Execute schreibt die Einstellungen in dieselbe Wand zurück, und Create erzeugt eine neue Wand',
    // Drawings
    'Rhino\'s Package Manager':
        'Der Package Manager von Rhino',
    '<strong>Rhino\'s Package Manager.</strong> On the <em>Online</em> tab, search for <span class="mono">tapir</span>, pick it and click <em>Install</em>; then restart Rhino.':
        '<strong>Der Package Manager von Rhino.</strong> Suchen Sie auf dem Reiter <em>Online</em> nach <span class="mono">tapir</span>, wählen Sie es und klicken Sie auf <em>Install</em>; starten Sie Rhino danach neu.',
    // What to do with each code box
    'Type into a Panel connected to GeometryAndPositioning_JSON': 'In ein Panel eingeben, das mit GeometryAndPositioning_JSON verbunden ist',
    // links between the pages (website link map)
    'Coming from Revit and Dynamo? <a href="../dynamo-for-archicad/">Dynamo for Archicad</a> compares Grasshopper with the other ways Archicad offers.':
        'Sie kommen von Revit und Dynamo? <a href="../dynamo-for-archicad/">Dynamo für Archicad</a> vergleicht Grasshopper mit den anderen Wegen, die Archicad bietet.',
    // Links to How Tapir works (dev/), the page for developers
    'Want to work on the plugin itself? <a href="../dev/#find-grasshopper">How Tapir works</a> shows where its code lives.':
        'Möchten Sie am Plugin selbst arbeiten? <a href="../dev/#find-grasshopper">So funktioniert Tapir</a> zeigt, wo sein Code liegt.',
});
