/* हिन्दी: the Grasshopper page (grasshopper/index.html). See ../README.md.
   Component, input and button names stay English, as Grasshopper shows them. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad Grasshopper live connection | Tapir': 'Archicad और Grasshopper का live connection | Tapir',
    'Connect Grasshopper live to a running Archicad with the Tapir plugin: read, change and create Archicad elements from Rhino geometry, without writing code.':
        'Tapir plugin से Grasshopper को चल रहे Archicad से live जोड़ें: Rhino geometry से Archicad elements पढ़ें, बदलें और बनाएँ, बिना code लिखे।',
    '<a href="../">Tapir</a> / Grasshopper': '<a href="../">Tapir</a> / Grasshopper',
    'Grasshopper, <em>visually.</em>': 'Grasshopper, <em>दृश्य रूप में।</em>',
    'The Tapir plugin connects Grasshopper to a running Archicad: read elements and their settings, change them, and create new ones from Rhino geometry, without writing code.':
        'Tapir plugin, Grasshopper को चल रहे Archicad से जोड़ता है: elements और उनकी settings पढ़ें, उन्हें बदलें, और Rhino geometry से नए elements बनाएँ, बिना code लिखे।',

    // What the components do
    'What the components <em>do.</em>': 'Components <em>क्या करते हैं।</em>',
    'Each component sends a Tapir command to Archicad and gives you the answer as Grasshopper data. You find them on the <strong>Tapir</strong> tab, grouped as in Archicad.':
        'हर component, Archicad को एक Tapir कमांड भेजता है और जवाब आपको Grasshopper data के रूप में देता है। ये <strong>Tapir</strong> tab पर मिलते हैं, Archicad की तरह समूहों में।',
    '<b>Read</b><strong>Elements and their data</strong><span>Elements by type, story or selection; their properties, classifications, settings and geometry.</span>':
        '<b>पढ़ें</b><strong>Elements और उनका data</strong><span>Type, story या selection के अनुसार elements; उनकी properties, classifications, settings और geometry।</span>',
    '<b>Change</b><strong>What you pass in</strong><span>Property values, classifications, layers, IDs and tool settings of the elements you pass in.</span>':
        '<b>बदलें</b><strong>जो आप देते हैं</strong><span>आपके दिए गए elements की property values, classifications, layers, IDs और tool settings।</span>',
    '<b>Create</b><strong>From Rhino geometry</strong><span>Walls, doors, windows, railings, level dimensions and more, from points and curves.</span>':
        '<b>बनाएँ</b><strong>Rhino geometry से</strong><span>Points और curves से walls, doors, windows, railings, level dimensions और बहुत कुछ।</span>',
    '<b>Project</b><strong>The rest of the file</strong><span>Stories, attributes, navigator views, layouts, issues, favorites and libraries.</span>':
        '<b>प्रोजेक्ट</b><strong>फ़ाइल का बाक़ी हिस्सा</strong><span>Stories, attributes, navigator views, layouts, issues, favorites और libraries।</span>',
    'Which Tapir commands have a component, and which settings each covers, is on the <a href="../gh-coverage/">Grasshopper coverage</a> page.':
        'किन Tapir कमांड का component है, और हर एक कौन-सी settings cover करता है, यह <a href="../gh-coverage/">Grasshopper कवरेज</a> पेज पर है।',
    'An input that takes a story, a layer, an attribute, a favorite or one of a few fixed words can get a drop-down to pick from: right-click the component and choose <strong>Add options lists</strong>. The lists of the project are read from Archicad; right-click a list to read it again.':
        'जो input कोई story, layer, attribute, favorite या कुछ तय शब्दों में से एक लेता है, उसे चुनने के लिए एक drop-down मिल सकता है: component पर right-click करें और <strong>Add options lists</strong> चुनें। Project की lists Archicad से पढ़ी जाती हैं; किसी list पर right-click करके उसे फिर से पढ़ें।',
    'A component that changes elements, such as MoveElements or SetClassifications, hands the elements it got on in its last output. Wire that into the next component that changes them: Grasshopper then runs the two in that order.':
        'जो component elements बदलता है, जैसे MoveElements या SetClassifications, वह मिले हुए elements को अपने आख़िरी output से आगे देता है। उसे अगले component से जोड़ें जो उन्हें बदलता है: तब Grasshopper दोनों को इसी क्रम में चलाता है।',

    // Tool components
    'Tool components': 'Tool के components',
    'One per Archicad <em>tool.</em>': 'हर Archicad tool के लिए <em>एक।</em>',
    'A tool component works like the Archicad tool of the same name. One JSON input and one JSON output per panel of its settings dialog, keyed by the labels you see there, such as <code>Wall Height</code>.':
        'एक tool component उसी नाम के Archicad tool की तरह काम करता है। उसके settings dialog के हर panel के लिए एक JSON input और एक JSON output, जिनकी keys वही labels हैं जो आप वहाँ देखते हैं, जैसे <code>Wall Height</code>।',
    'Tool': 'Tool',
    'Group': 'Group',
    'Placed by': 'किससे रखा जाता है',
    'Execute writes': 'Execute क्या लिखता है',
    'The settings': 'Settings',
    'Element ID, layer and draw order': 'Element ID, layer और display order',
    '<b>Refresh</b><strong>Reads</strong><span>Reads the elements in <code>ElementGuid</code> and fills every output.</span>':
        '<b>Refresh</b><strong>पढ़ता है</strong><span><code>ElementGuid</code> के elements पढ़ता है और हर output भरता है।</span>',
    '<b>Execute</b><strong>Writes</strong><span>Writes the given settings to those elements. Only the keys you give are written.</span>':
        '<b>Execute</b><strong>लिखता है</strong><span>दी गई settings उन elements में लिखता है। सिर्फ़ वही keys लिखी जाती हैं जो आप देते हैं।</span>',
    '<b>Create</b><strong>Makes new elements</strong><span>From the geometry inputs, starting from the tool\'s defaults or from a <code>FavoriteName</code>.</span>':
        '<b>Create</b><strong>नए elements बनाता है</strong><span>Geometry inputs से, tool के defaults या किसी <code>FavoriteName</code> से शुरू करके।</span>',
    'Nothing is written to Archicad until you press Execute or Create. A JSON output read by Refresh can be fed straight back into the same input. Where Tapir has no command to change an element after it is placed, Execute only writes the ID, layer and draw order, as the table shows.':
        'जब तक आप Execute या Create नहीं दबाते, Archicad में कुछ नहीं लिखा जाता। Refresh से पढ़ा गया JSON output सीधे उसी input में वापस दिया जा सकता है। जिस element को रखने के बाद बदलने का कोई कमांड Tapir में नहीं है, उसके लिए Execute सिर्फ़ ID, layer और draw order लिखता है, जैसा table में दिखाया गया है।',
    'Prefer plain inputs to JSON? The <strong>Settings</strong> component turns one panel of a tool\'s settings dialog into one input per setting, named as in the dialog, and gives the JSON for that panel\'s input. Pick the tool and the panel in its menu. <strong>Read Settings</strong> splits a panel\'s JSON output the same way.':
        'JSON की जगह सीधे inputs चाहिए? <strong>Settings</strong> component किसी tool के settings dialog के एक panel को हर setting के लिए एक input में बदल देता है, नाम dialog जैसे ही, और उस panel के input के लिए JSON देता है। Tool और panel उसके menu में चुनें। <strong>Read Settings</strong> किसी panel के JSON output को इसी तरह अलग-अलग करता है।',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Note</strong> Some tool components, such as Walls and Slabs, remember the elements their Create made, in the <code>.gh</code> file. The next Create updates them instead of making new ones. Turn this off, or forget them, in the component\'s menu.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> ध्यान दें</strong> कुछ tool components, जैसे Walls और Slabs, अपने Create से बने elements को <code>.gh</code> फ़ाइल में याद रखते हैं। अगला Create नए elements बनाने के बजाय उन्हीं को अपडेट करता है। इसे component के menu में बंद करें, या उन्हें भुला दें।',

    // Install
    'Install': 'इंस्टॉल करें',
    'Install the Tapir Add-On in Archicad': 'Archicad में Tapir Add-On इंस्टॉल करें',
    'The components talk to Archicad through the Add-On. <a href="../start/#install">Get started</a> shows how.':
        'Components, Add-On के ज़रिए Archicad से बात करते हैं। <a href="../start/#install">शुरू करें</a> में तरीका दिया गया है।',
    'Install the <span class="mono">tapir</span> package in Rhino':
        'Rhino में <span class="mono">tapir</span> package इंस्टॉल करें',
    'In Rhino 7 or 8, open <em>Tools &gt; Package Manager</em> (or type <code>PackageManager</code>), search for <strong>tapir</strong> and click Install. Restart Rhino.':
        'Rhino 7 या 8 में <em>Tools &gt; Package Manager</em> खोलें (या <code>PackageManager</code> टाइप करें), <strong>tapir</strong> खोजें और Install पर क्लिक करें। Rhino को फिर से शुरू करें।',
    'Open Archicad, then Grasshopper': 'पहले Archicad खोलें, फिर Grasshopper',
    'With a project open in Archicad, start Grasshopper. The <strong>Tapir</strong> tab appears in its toolbar. With more than one Archicad open, give the port of the one you want to the <strong>ConnectArchicad</strong> component (<em>Tapir &gt; General</em>); the first Archicad uses 19723.':
        'Archicad में एक प्रोजेक्ट खुला हो, तब Grasshopper शुरू करें। उसके toolbar में <strong>Tapir</strong> tab दिखता है। एक से ज़्यादा Archicad खुले हों, तो जिसे चाहते हैं उसका port <strong>ConnectArchicad</strong> component (<em>Tapir &gt; General</em>) को दें; पहला Archicad 19723 इस्तेमाल करता है।',

    // A first definition
    'A first definition': 'पहली definition',
    'One <em>wall.</em>': 'एक <em>wall।</em>',
    'Build this in an empty Grasshopper canvas, with a project open in Archicad:':
        'Archicad में एक प्रोजेक्ट खुला रखकर, एक खाली Grasshopper canvas पर यह बनाएँ:',
    'Place two <strong>Point</strong> parameters and set them to 0,0,0 and 5,0,0. Archicad reads the numbers as metres.':
        'दो <strong>Point</strong> parameters रखें और उन्हें 0,0,0 और 5,0,0 पर सेट करें। Archicad इन संख्याओं को मीटर में पढ़ता है।',
    'Place the <strong>Walls</strong> component from <em>Tapir &gt; Design Tools</em>. Connect the points to <code>StartPoint</code> and <code>EndPoint</code>.':
        '<em>Tapir &gt; Design Tools</em> से <strong>Walls</strong> component रखें। Points को <code>StartPoint</code> और <code>EndPoint</code> से जोड़ें।',
    'Place a <strong>Panel</strong> with the text on the right and connect it to <code>GeometryAndPositioning_JSON</code>.':
        'दाईं ओर वाले text के साथ एक <strong>Panel</strong> रखें और उसे <code>GeometryAndPositioning_JSON</code> से जोड़ें।',
    'Press <strong>Create</strong>. A 5 m wall appears in Archicad, 3 m high and 30 cm thick.':
        '<strong>Create</strong> दबाएँ। Archicad में 5 m लंबी, 3 m ऊँची और 30 cm मोटी एक wall दिखती है।',
    'Move a point and press Create again: the same wall moves. Change the panel and press Create: the same wall changes.':
        'एक point हिलाएँ और फिर से Create दबाएँ: वही wall खिसक जाती है। Panel बदलें और Create दबाएँ: वही wall बदल जाती है।',
    'Press <strong>Refresh</strong> to see every setting of the wall in the JSON outputs. Copy a key from there to set it the next time.':
        'Wall की हर setting JSON outputs में देखने के लिए <strong>Refresh</strong> दबाएँ। अगली बार उसे सेट करने के लिए वहाँ से एक key कॉपी करें।',

    // Next step
    'Next step': 'अगला क़दम',
    'Install the Add-On': 'Add-On इंस्टॉल करें',
    'Install Tapir and the <span class="mono">tapir</span> package, then try the wall above.':
        'Tapir और <span class="mono">tapir</span> package इंस्टॉल करें, फिर ऊपर वाली wall आज़माएँ।',
    'Get started': 'शुरू करें',
    'Coverage': 'कवरेज',
    'Which commands have a component, and which inputs each still lacks.':
        'किन कमांड का component है, और हर एक में अभी कौन-से inputs बाक़ी हैं।',
    'See the coverage': 'कवरेज देखें',
    'Videos': 'वीडियो',
    'Watch it work': 'इसे काम करते देखें',
    'The Archicad and Grasshopper tutorials.': 'Archicad और Grasshopper के ट्यूटोरियल।',
    'Watch the tutorials': 'ट्यूटोरियल देखें',

    // The drawn definition of the first wall
    'The definition: two Point parameters go to StartPoint and EndPoint of the Walls component, a Panel to its GeometryAndPositioning_JSON input; Create makes a 5 m wall in Archicad':
        'Definition: दो Point parameters, Walls component के StartPoint और EndPoint से जुड़ते हैं, और एक Panel उसके GeometryAndPositioning_JSON input से; Create, Archicad में 5 m की दीवार बनाता है',

    // The drawing of what Refresh, Execute and Create do
    'Refresh reads the wall in Archicad into the Walls component, Execute writes the settings back to the same wall, and Create makes a new wall':
        'Refresh, Archicad की दीवार को Walls component में पढ़ता है, Execute settings को उसी दीवार में वापस लिखता है, और Create एक नई दीवार बनाता है',
    // Drawings
    'Rhino\'s Package Manager':
        'Rhino का Package Manager',
    '<strong>Rhino\'s Package Manager.</strong> On the <em>Online</em> tab, search for <span class="mono">tapir</span>, pick it and click <em>Install</em>; then restart Rhino.':
        '<strong>Rhino का Package Manager।</strong> <em>Online</em> टैब में <span class="mono">tapir</span> खोजिए, उसे चुनिए और <em>Install</em> पर क्लिक कीजिए; फिर Rhino को दोबारा शुरू कीजिए।',
    // What to do with each code box
    'Type into a Panel connected to GeometryAndPositioning_JSON': 'GeometryAndPositioning_JSON से जुड़े Panel में लिखें',
    // links between the pages (website link map)
    'Coming from Revit and Dynamo? <a href="../dynamo-for-archicad/">Dynamo for Archicad</a> compares Grasshopper with the other ways Archicad offers.':
        'Revit और Dynamo से आ रहे हैं? <a href="../dynamo-for-archicad/">Archicad के लिए Dynamo</a> Grasshopper की तुलना Archicad के दूसरे तरीक़ों से करता है।',
    // Links to How Tapir works (dev/), the page for developers
    'Want to work on the plugin itself? <a href="../dev/#find-grasshopper">How Tapir works</a> shows where its code lives.':
        'खुद plugin पर काम करना चाहते हैं? <a href="../dev/#find-grasshopper">Tapir कैसे काम करता है</a> बताता है कि उसका code कहाँ है।',
});
