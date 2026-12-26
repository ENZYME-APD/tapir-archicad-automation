/* Italiano: the Grasshopper page (grasshopper/index.html). See ../README.md.
   Component, input and button names stay English, as Grasshopper shows them. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad Grasshopper live connection | Tapir': 'Connessione live tra Grasshopper e Archicad | Tapir',
    'Connect Grasshopper live to a running Archicad with the Tapir plugin: read, change and create Archicad elements from Rhino geometry, without writing code.':
        'Collega Grasshopper in tempo reale a un Archicad aperto con il plugin Tapir: leggi, modifica e crea elementi di Archicad dalla geometria di Rhino, senza scrivere codice.',
    '<a href="../">Tapir</a> / Grasshopper': '<a href="../">Tapir</a> / Grasshopper',
    'Grasshopper, <em>visually.</em>': 'Grasshopper, <em>visivamente.</em>',
    'The Tapir plugin connects Grasshopper to a running Archicad: read elements and their settings, change them, and create new ones from Rhino geometry, without writing code.':
        'Il plugin Tapir collega Grasshopper a un Archicad aperto: leggi gli elementi e le loro impostazioni, modificali e creane di nuovi dalla geometria di Rhino, senza scrivere codice.',

    // What the components do
    'What the components <em>do.</em>': 'Cosa fanno i <em>componenti.</em>',
    'Each component sends a Tapir command to Archicad and gives you the answer as Grasshopper data. You find them on the <strong>Tapir</strong> tab, grouped as in Archicad.':
        'Ogni componente invia un comando Tapir ad Archicad e ti restituisce la risposta come dati Grasshopper. Li trovi nella scheda <strong>Tapir</strong>, raggruppati come in Archicad.',
    '<b>Read</b><strong>Elements and their data</strong><span>Elements by type, story or selection; their properties, classifications, settings and geometry.</span>':
        '<b>Leggere</b><strong>Elementi e loro dati</strong><span>Elementi per tipo, piano o selezione; le loro proprietà, classificazioni, impostazioni e geometria.</span>',
    '<b>Change</b><strong>What you pass in</strong><span>Property values, classifications, layers, IDs and tool settings of the elements you pass in.</span>':
        '<b>Modificare</b><strong>Ciò che passi</strong><span>Valori di proprietà, classificazioni, layer, ID e impostazioni strumento degli elementi che passi.</span>',
    '<b>Create</b><strong>From Rhino geometry</strong><span>Walls, doors, windows, railings, level dimensions and more, from points and curves.</span>':
        '<b>Creare</b><strong>Dalla geometria di Rhino</strong><span>Muri, porte, finestre, ringhiere, quote di livello e altro, da punti e curve.</span>',
    '<b>Project</b><strong>The rest of the file</strong><span>Stories, attributes, navigator views, layouts, issues, favorites and libraries.</span>':
        '<b>Progetto</b><strong>Il resto del file</strong><span>Piani, attributi, viste del navigatore, layout, segnalazioni, preferiti e librerie.</span>',
    'Which Tapir commands have a component, and which settings each covers, is on the <a href="../gh-coverage/">Grasshopper coverage</a> page.':
        'Quali comandi Tapir hanno un componente, e quali impostazioni copre ciascuno, è nella pagina <a href="../gh-coverage/">Copertura Grasshopper</a>.',
    'An input that takes a story, a layer, an attribute, a favorite or one of a few fixed words can get a drop-down to pick from: right-click the component and choose <strong>Add options lists</strong>. The lists of the project are read from Archicad; right-click a list to read it again.':
        'Un ingresso che prende un piano, un layer, un attributo, un preferito o una di poche parole fisse può avere un elenco a discesa: fai clic destro sul componente e scegli <strong>Add options lists</strong>. Gli elenchi del progetto vengono letti da Archicad; un clic destro su un elenco lo rilegge.',
    'A component that changes elements, such as MoveElements or SetClassifications, hands the elements it got on in its last output. Wire that into the next component that changes them: Grasshopper then runs the two in that order.':
        'Un componente che modifica elementi, come MoveElements o SetClassifications, passa gli elementi ricevuti dalla sua ultima uscita. Collegala al componente successivo che li modifica: Grasshopper esegue allora i due in quest’ordine.',

    // Tool components
    'Tool components': 'Componenti strumento',
    'One per Archicad <em>tool.</em>': 'Uno per ogni <em>strumento</em> di Archicad.',
    'A tool component works like the Archicad tool of the same name. One JSON input and one JSON output per panel of its settings dialog, keyed by the labels you see there, such as <code>Wall Height</code>.':
        'Un componente strumento funziona come lo strumento di Archicad con lo stesso nome. Un ingresso JSON e un\'uscita JSON per ogni pannello della sua finestra di impostazioni, con come chiavi le etichette inglesi che vedi lì, ad esempio <code>Wall Height</code>.',
    'Tool': 'Strumento',
    'Group': 'Gruppo',
    'Placed by': 'Posizionato da',
    'Execute writes': 'Execute scrive',
    'The settings': 'Le impostazioni',
    'Element ID, layer and draw order': 'ID dell\'elemento, layer e ordine di visualizzazione',
    '<b>Refresh</b><strong>Reads</strong><span>Reads the elements in <code>ElementGuid</code> and fills every output.</span>':
        '<b>Refresh</b><strong>Legge</strong><span>Legge gli elementi in <code>ElementGuid</code> e riempie ogni uscita.</span>',
    '<b>Execute</b><strong>Writes</strong><span>Writes the given settings to those elements. Only the keys you give are written.</span>':
        '<b>Execute</b><strong>Scrive</strong><span>Scrive le impostazioni date in quegli elementi. Vengono scritte solo le chiavi che indichi.</span>',
    '<b>Create</b><strong>Makes new elements</strong><span>From the geometry inputs, starting from the tool\'s defaults or from a <code>FavoriteName</code>.</span>':
        '<b>Create</b><strong>Crea nuovi elementi</strong><span>Dagli ingressi di geometria, partendo dai valori predefiniti dello strumento o da un <code>FavoriteName</code>.</span>',
    'Nothing is written to Archicad until you press Execute or Create. A JSON output read by Refresh can be fed straight back into the same input. Where Tapir has no command to change an element after it is placed, Execute only writes the ID, layer and draw order, as the table shows.':
        'Nulla viene scritto in Archicad finché non premi Execute o Create. Un\'uscita JSON letta da Refresh può tornare direttamente nello stesso ingresso. Quando Tapir non ha un comando per modificare un elemento dopo averlo posizionato, Execute scrive solo l\'ID, il layer e l\'ordine di visualizzazione, come mostra la tabella.',
    'Prefer plain inputs to JSON? The <strong>Settings</strong> component turns one panel of a tool\'s settings dialog into one input per setting, named as in the dialog, and gives the JSON for that panel\'s input. Pick the tool and the panel in its menu. <strong>Read Settings</strong> splits a panel\'s JSON output the same way.':
        'Preferisci ingressi semplici al JSON? Il componente <strong>Settings</strong> trasforma un pannello della finestra delle impostazioni di uno strumento in un ingresso per impostazione, con il nome della finestra, e restituisce il JSON per l’ingresso di quel pannello. Scegli lo strumento e il pannello nel suo menu. <strong>Read Settings</strong> divide allo stesso modo l’uscita JSON di un pannello.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Note</strong> Some tool components, such as Walls and Slabs, remember the elements their Create made, in the <code>.gh</code> file. The next Create updates them instead of making new ones. Turn this off, or forget them, in the component\'s menu.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Nota</strong> Alcuni componenti strumento, come Walls e Slabs, ricordano gli elementi creati dal loro Create, nel file <code>.gh</code>. Il Create successivo li aggiorna invece di crearne di nuovi. Puoi disattivarlo, o farli dimenticare, nel menu del componente.',

    // Install
    'Install': 'Installazione',
    'Install the Tapir Add-On in Archicad': 'Installa l\'Add-On Tapir in Archicad',
    'The components talk to Archicad through the Add-On. <a href="../start/#install">Get started</a> shows how.':
        'I componenti comunicano con Archicad tramite l\'Add-On. <a href="../start/#install">Inizia</a> mostra come installarlo.',
    'Install the <span class="mono">tapir</span> package in Rhino': 'Installa il pacchetto <span class="mono">tapir</span> in Rhino',
    'In Rhino 7 or 8, open <em>Tools &gt; Package Manager</em> (or type <code>PackageManager</code>), search for <strong>tapir</strong> and click Install. Restart Rhino.':
        'In Rhino 7 o 8, apri <em>Tools &gt; Package Manager</em> (o digita <code>PackageManager</code>), cerca <strong>tapir</strong> e fai clic su Install. Riavvia Rhino.',
    'Open Archicad, then Grasshopper': 'Apri Archicad, poi Grasshopper',
    'With a project open in Archicad, start Grasshopper. The <strong>Tapir</strong> tab appears in its toolbar. With more than one Archicad open, give the port of the one you want to the <strong>ConnectArchicad</strong> component (<em>Tapir &gt; General</em>); the first Archicad uses 19723.':
        'Con un progetto aperto in Archicad, avvia Grasshopper. La scheda <strong>Tapir</strong> compare nella sua barra degli strumenti. Con più Archicad aperti, passa la porta di quello che vuoi al componente <strong>ConnectArchicad</strong> (<em>Tapir &gt; General</em>); il primo Archicad usa la 19723.',

    // A first definition
    'A first definition': 'Una prima definizione',
    'One <em>wall.</em>': 'Un <em>muro.</em>',
    'Build this in an empty Grasshopper canvas, with a project open in Archicad:':
        'Costruisci questo in un canvas vuoto di Grasshopper, con un progetto aperto in Archicad:',
    'Place two <strong>Point</strong> parameters and set them to 0,0,0 and 5,0,0. Archicad reads the numbers as metres.':
        'Inserisci due parametri <strong>Point</strong> e impostali su 0,0,0 e 5,0,0. Archicad legge i numeri come metri.',
    'Place the <strong>Walls</strong> component from <em>Tapir &gt; Design Tools</em>. Connect the points to <code>StartPoint</code> and <code>EndPoint</code>.':
        'Inserisci il componente <strong>Walls</strong> da <em>Tapir &gt; Design Tools</em>. Collega i punti a <code>StartPoint</code> e <code>EndPoint</code>.',
    'Place a <strong>Panel</strong> with the text on the right and connect it to <code>GeometryAndPositioning_JSON</code>.':
        'Inserisci un <strong>Panel</strong> con il testo a destra e collegalo a <code>GeometryAndPositioning_JSON</code>.',
    'Press <strong>Create</strong>. A 5 m wall appears in Archicad, 3 m high and 30 cm thick.':
        'Premi <strong>Create</strong>. In Archicad compare un muro di 5 m, alto 3 m e spesso 30 cm.',
    'Move a point and press Create again: the same wall moves. Change the panel and press Create: the same wall changes.':
        'Sposta un punto e premi di nuovo Create: lo stesso muro si sposta. Modifica il panel e premi Create: lo stesso muro cambia.',
    'Press <strong>Refresh</strong> to see every setting of the wall in the JSON outputs. Copy a key from there to set it the next time.':
        'Premi <strong>Refresh</strong> per vedere ogni impostazione del muro nelle uscite JSON. Copia da lì una chiave per impostarla la volta successiva.',

    // Next step
    'Next step': 'Passo successivo',
    'Install the Add-On': 'Installa l\'Add-On',
    'Install Tapir and the <span class="mono">tapir</span> package, then try the wall above.':
        'Installa Tapir e il pacchetto <span class="mono">tapir</span>, poi prova il muro qui sopra.',
    'Get started': 'Inizia',
    'Coverage': 'Copertura',
    'Which commands have a component, and which inputs each still lacks.':
        'Quali comandi hanno un componente, e quali ingressi mancano ancora a ciascuno.',
    'See the coverage': 'Vedi la copertura',
    'Videos': 'Video',
    'Watch it work': 'Guardalo all\'opera',
    'The Archicad and Grasshopper tutorials.': 'I tutorial su Archicad e Grasshopper.',
    'Watch the tutorials': 'Guarda i tutorial',

    // The drawn definition of the first wall
    'The definition: two Point parameters go to StartPoint and EndPoint of the Walls component, a Panel to its GeometryAndPositioning_JSON input; Create makes a 5 m wall in Archicad':
        'La definizione: due parametri Point vanno a StartPoint ed EndPoint del componente Walls, un Panel al suo ingresso GeometryAndPositioning_JSON; Create crea un muro di 5 m in Archicad',

    // The drawing of what Refresh, Execute and Create do
    'Refresh reads the wall in Archicad into the Walls component, Execute writes the settings back to the same wall, and Create makes a new wall':
        'Refresh legge il muro di Archicad nel componente Walls, Execute riscrive le impostazioni nello stesso muro e Create crea un muro nuovo',
    // Drawings
    'Rhino\'s Package Manager':
        'Il Package Manager di Rhino',
    '<strong>Rhino\'s Package Manager.</strong> On the <em>Online</em> tab, search for <span class="mono">tapir</span>, pick it and click <em>Install</em>; then restart Rhino.':
        '<strong>Il Package Manager di Rhino.</strong> Nella scheda <em>Online</em> cerca <span class="mono">tapir</span>, selezionalo e fai clic su <em>Install</em>; poi riavvia Rhino.',
    // What to do with each code box
    'Type into a Panel connected to GeometryAndPositioning_JSON': 'Scrivi in un Panel collegato a GeometryAndPositioning_JSON',
    // links between the pages (website link map)
    'Coming from Revit and Dynamo? <a href="../dynamo-for-archicad/">Dynamo for Archicad</a> compares Grasshopper with the other ways Archicad offers.':
        'Arrivi da Revit e Dynamo? <a href="../dynamo-for-archicad/">Dynamo per Archicad</a> confronta Grasshopper con le altre strade che Archicad offre.',
    // Links to How Tapir works (dev/), the page for developers
    'Want to work on the plugin itself? <a href="../dev/#find-grasshopper">How Tapir works</a> shows where its code lives.':
        'Vuoi lavorare sul plugin stesso? <a href="../dev/#find-grasshopper">Come funziona Tapir</a> mostra dove si trova il suo codice.',
});
