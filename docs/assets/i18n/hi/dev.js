/* हिन्दी: the How Tapir works page (dev/index.html). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'How Tapir works: Archicad, the add-on, MCP, Python and Grasshopper | Tapir':
        'Tapir कैसे काम करता है: Archicad, add-on, MCP, Python और Grasshopper | Tapir',
    'How the pieces of Tapir fit together: the add-on inside Archicad, the MCP server, the Python client multiconn_archicad and the Grasshopper plugin all use one JSON port. With a map of the repository, for developers.':
        'Tapir के हिस्से आपस में कैसे जुड़ते हैं: Archicad के अंदर add-on, MCP सर्वर, Python client multiconn_archicad और Grasshopper plugin, सभी एक ही JSON port इस्तेमाल करते हैं। Developers के लिए repository के नक्शे के साथ।',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / How Tapir works':
        '<a href="../">Tapir</a> / <a href="../docs/">दस्तावेज़</a> / Tapir कैसे काम करता है',
    'How Tapir <em>works.</em>': 'Tapir कैसे <em>काम करता है।</em>',
    'An AI assistant, a Python script and Grasshopper all send the same JSON message to Archicad on port 19723, where the Tapir Add-On answers more than 800 commands. This page shows how the pieces connect, where each one lives in the code, how to build your own and what happens to your pull request.':
        'एक AI assistant, एक Python script और Grasshopper, तीनों port 19723 पर Archicad को एक ही JSON message भेजते हैं, जहाँ Tapir Add-On 800 से ज़्यादा कमांड का जवाब देता है। यह पेज दिखाता है कि ये हिस्से आपस में कैसे जुड़ते हैं, हर एक code में कहाँ रहता है, अपना build कैसे बनाएँ और आपके pull request के साथ क्या होता है।',

    // The diagram
    'Three ways in, <em>one door.</em>': 'अंदर आने के तीन रास्ते, <em>एक दरवाज़ा।</em>',
    '<strong>AI assistant</strong><span>Claude, Codex, Cursor, a local model</span>':
        '<strong>AI assistant</strong><span>Claude, Codex, Cursor, या एक local model</span>',
    '<strong>Tapir MCP server</strong><span>Started by the AI app with uvx, built on multiconn_archicad</span>':
        '<strong>Tapir MCP सर्वर</strong><span>AI app इसे uvx से शुरू करता है, multiconn_archicad पर बना है</span>',
    '<strong>Grasshopper</strong><span>In Rhino, with the tapir plugin</span>':
        '<strong>Grasshopper</strong><span>Rhino में, tapir plugin के साथ</span>',
    'JSON over HTTP, from C#': 'C# से, HTTP पर JSON',
    '<strong>Python script</strong><span>Yours, built-in or from the Script Manager</span>':
        '<strong>Python script</strong><span>आपकी अपनी, built-in, या Script Manager से</span>',
    '<strong>multiconn_<wbr>archicad</strong><span>The official Python client (or plain JSON)</span>':
        '<strong>multiconn_<wbr>archicad</strong><span>आधिकारिक Python client (या सीधा JSON)</span>',
    '<strong>Official commands</strong><span>Built into Archicad by Graphisoft</span>':
        '<strong>आधिकारिक कमांड</strong><span>Graphisoft द्वारा Archicad में built-in</span>',
    '<strong>Tapir Add-On</strong><span>C++, 800+ commands in the namespace TapirCommand</span>':
        '<strong>Tapir Add-On</strong><span>C++, namespace TapirCommand में 800+ कमांड</span>',
    'calls': 'call करता है',
    '<strong>Archicad API</strong><span>The C++ DevKit</span>':
        '<strong>Archicad API</strong><span>C++ DevKit</span>',
    'reads and writes': 'पढ़ता और लिखता है',
    '<strong>Your open project</strong><span>Walls, doors, properties, views, layouts</span>':
        '<strong>आपका खुला प्रोजेक्ट</strong><span>दीवारें, दरवाज़े, properties, views, layouts</span>',
    'Archicad runs the official commands itself, and hands every <code>API.ExecuteAddOnCommand</code> request whose namespace is <code>TapirCommand</code> to the Tapir Add-On. The Tapir palette, which the add-on adds to Archicad, runs Python scripts with uv, and they reach Archicad through the same port.':
        'Archicad आधिकारिक कमांड ख़ुद चलाता है, और हर वह <code>API.ExecuteAddOnCommand</code> request जिसका namespace <code>TapirCommand</code> है, Tapir Add-On को सौंप देता है। Tapir palette, जिसे add-on Archicad में जोड़ता है, Python scripts को uv से चलाता है, और वे उसी port से Archicad तक पहुँचती हैं।',
    'An AI assistant through the Tapir MCP server, Grasshopper, and a Python script through multiconn_archicad all send JSON over HTTP to Archicad on port 19723. Archicad runs official commands on the open project itself, and hands Tapir commands to the Tapir Add-On, which reads and writes the project through Archicad\'s C++ API.':
        'Tapir MCP सर्वर के ज़रिए AI assistant, Grasshopper, और multiconn_archicad के ज़रिए Python script, सभी Archicad को port 19723 पर HTTP से JSON भेजते हैं। Archicad आधिकारिक कमांड खुले प्रोजेक्ट पर ख़ुद चलाता है, और Tapir कमांड Tapir Add-On को सौंप देता है, जो Archicad के C++ API से प्रोजेक्ट पढ़ता और लिखता है।',

    // The message
    'The message': 'Message',
    'Every sender writes the same <em>message.</em>': 'हर भेजने वाला एक ही <em>message लिखता है।</em>',
    'Archicad has a small web server built in. A Tapir command is wrapped in the official command <code>API.ExecuteAddOnCommand</code>, with the namespace <code>TapirCommand</code>; only <code>commandName</code> and <code>addOnCommandParameters</code> change from one command to the next.':
        'Archicad में एक छोटा web server built-in है। Tapir कमांड को आधिकारिक कमांड <code>API.ExecuteAddOnCommand</code> में लपेटकर, namespace <code>TapirCommand</code> के साथ भेजा जाता है; एक कमांड से दूसरे तक सिर्फ़ <code>commandName</code> और <code>addOnCommandParameters</code> बदलते हैं।',
    '<strong>Port.</strong> The first Archicad you open listens on 19723, and the next ones on the next free ports, up to 19743. <span class="mono">multiconn_archicad</span> finds them all.':
        '<strong>Port।</strong> आपका खोला हुआ पहला Archicad 19723 पर सुनता है, और उसके बाद वाले अगले ख़ाली ports पर, 19743 तक। <span class="mono">multiconn_archicad</span> उन सबको ढूँढ लेता है।',
    '<strong>Two kinds of command.</strong> Official commands such as <code>API.GetElementsByType</code> are built into Archicad. Tapir\'s, such as <a href="../archicad-addon/#GetDetailsOfElements"><code>GetDetailsOfElements</code></a> and <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a>, are there only while the add-on is loaded.':
        '<strong>दो तरह के कमांड।</strong> <code>API.GetElementsByType</code> जैसे आधिकारिक कमांड Archicad में built-in हैं। Tapir के कमांड, जैसे <a href="../archicad-addon/#GetDetailsOfElements"><code>GetDetailsOfElements</code></a> और <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a>, सिर्फ़ तभी मौजूद होते हैं जब add-on loaded हो।',
    '<strong>On your computer.</strong> Every request goes to 127.0.0.1; an AI app sees only what the MCP server hands it.':
        '<strong>आपके कंप्यूटर पर।</strong> हर request 127.0.0.1 पर जाती है; AI app को सिर्फ़ वही दिखता है जो MCP सर्वर उसे देता है।',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> No Tapir loaded?</strong> Archicad still answers its official commands, but refuses Tapir\'s. Check that Tapir is listed in Options &gt; Add-On Manager.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tapir loaded नहीं है?</strong> Archicad तब भी अपने आधिकारिक कमांड का जवाब देता है, पर Tapir के कमांड मना कर देता है। देखें कि Tapir, Options &gt; Add-On Manager में दिखता है।',
    'What is sent, and what Archicad answers': 'क्या भेजा जाता है, और Archicad क्या जवाब देता है',

    // The pieces
    'The pieces': 'हिस्से',
    'Who builds <em>what.</em>': 'कौन <em>क्या बनाता है।</em>',
    'The MCP server and <span class="mono">multiconn_archicad</span> are projects of their own, published on PyPI; the rest is in Tapir\'s repository.':
        'MCP सर्वर और <span class="mono">multiconn_archicad</span> अपने अलग projects हैं, जो PyPI पर प्रकाशित हैं; बाक़ी सब Tapir की repository में है।',
    'Piece': 'हिस्सा',
    'What it does': 'यह क्या करता है',
    'Where': 'कहाँ',
    'Tapir Add-On': 'Tapir Add-On',
    'Adds 800+ JSON commands to Archicad, and the Tapir menu, palette and updates.':
        'Archicad में 800+ JSON कमांड जोड़ता है, साथ ही Tapir menu, palette और updates भी।',
    'Grasshopper plugin': 'Grasshopper plugin',
    'Components in Rhino\'s Grasshopper that send Tapir and official commands.':
        'Rhino के Grasshopper में components, जो Tapir और आधिकारिक कमांड भेजते हैं।',
    'Palette scripts': 'Palette scripts',
    'The built-in scripts packed into the add-on, and the scripts people share for the Script Manager.':
        'Add-on में packed built-in scripts, और वे scripts जो लोग Script Manager के लिए शेयर करते हैं।',
    'Tapir Installer': 'Tapir Installer',
    'Finds the Archicad versions on a computer and installs the add-on for each; it also runs the updates.':
        'कंप्यूटर पर Archicad के संस्करण ढूँढता है और हर एक के लिए add-on इंस्टॉल करता है; updates भी यही चलाता है।',
    'This website': 'यह website',
    'The guides, and the references that are generated from the code every week.':
        'गाइड, और वे references जो हर हफ़्ते code से generate होते हैं।',
    'The official Python client: a method for every command, parameters checked before they are sent, typed answers, one or many Archicads.':
        'आधिकारिक Python client: हर कमांड के लिए एक method, parameters भेजने से पहले जाँचे जाते हैं, typed जवाब, एक या कई Archicad।',
    'PyPI, its own repository': 'PyPI, इसकी अपनी repository',
    '<a href="../mcp/">Tapir MCP server</a>': '<a href="../mcp/">Tapir MCP सर्वर</a>',
    'Lets an AI app use Tapir\'s commands as tools while you chat.':
        'आपके chat करते समय AI app को Tapir के कमांड tools की तरह इस्तेमाल करने देता है।',
    'PyPI (<span class="mono">tapir-archicad-mcp</span>), its own repository':
        'PyPI (<span class="mono">tapir-archicad-mcp</span>), इसकी अपनी repository',
    'Archicad\'s JSON API and DevKit': 'Archicad का JSON API और DevKit',
    'Archicad\'s built-in JSON server, and the C++ API the add-on is compiled against, one DevKit per Archicad version.':
        'Archicad का built-in JSON server, और वह C++ API जिसके साथ add-on compile होता है, हर Archicad संस्करण के लिए एक DevKit।',
    'Graphisoft; the build downloads it': 'Graphisoft; build इसे download करता है',

    // Which way in
    'Which way in': 'कौन-सा रास्ता',
    'Pick the way that <em>suits you.</em>': 'वह रास्ता चुनें जो <em>आपके लिए सही हो।</em>',
    'All of them end at the same commands, so pick by how you like to work.':
        'सभी रास्ते उन्हीं कमांड तक पहुँचते हैं, इसलिए वही चुनें जैसे आपको काम करना पसंद हो।',
    'Chat': 'Chat',
    'The Tapir MCP server': 'Tapir MCP सर्वर',
    'Ask Claude, Codex or Cursor in plain words. It takes about ten minutes to set up, and the AI asks before each change.':
        'Claude, Codex या Cursor से सीधे शब्दों में पूछें। Setup में लगभग दस मिनट लगते हैं, और AI हर बदलाव से पहले पूछता है।',
    'Set it up': 'Setup करें',
    'Visual': 'Visual',
    'The Grasshopper plugin': 'Grasshopper plugin',
    'Install <span class="mono">tapir</span> from Rhino\'s Package Manager and connect components, with no code.':
        'Rhino के Package Manager से <span class="mono">tapir</span> इंस्टॉल करें और components जोड़ें, बिना code लिखे।',
    'Read the guide': 'गाइड पढ़ें',
    'Python with multiconn_archicad': 'multiconn_archicad के साथ Python',
    'For a task you repeat. Save the script in Documents/Tapir/custom-scripts and run it from the Tapir palette or a terminal. A quick test needs only Python\'s standard library and the message above.':
        'बार-बार किए जाने वाले काम के लिए। Script को Documents/Tapir/custom-scripts में save करें और Tapir palette या terminal से चलाएँ। जल्दी test करने के लिए सिर्फ़ Python की standard library और ऊपर वाला message काफ़ी है।',
    'Write a first script': 'पहली script लिखें',
    'Extend': 'विस्तार',
    'A command of your own': 'आपका अपना कमांड',
    'When no command does what you need: C++ in <span class="mono">archicad-addon/Sources/</span>, built for every Archicad version.':
        'जब कोई कमांड वह न करे जो आपको चाहिए: <span class="mono">archicad-addon/Sources/</span> में C++, जो हर Archicad संस्करण के लिए build होता है।',
    'See the steps': 'Steps देखें',

    // A round trip
    'A round trip': 'एक round trip',
    'From a question to an <em>answer.</em>': 'सवाल से <em>जवाब तक।</em>',
    'You ask Claude which doors on the ground floor have no fire rating. This happens before the answer appears.':
        'आप Claude से पूछते हैं कि ground floor के किन दरवाज़ों की fire rating नहीं है। जवाब आने से पहले यह होता है।',
    '<b aria-hidden="true">1</b><strong>Claude picks a tool</strong><span>It needs data from Archicad, so it picks a tool of the Tapir MCP server and asks you to allow it.</span>':
        '<b aria-hidden="true">1</b><strong>Claude एक tool चुनता है</strong><span>उसे Archicad से data चाहिए, इसलिए वह Tapir MCP सर्वर का एक tool चुनता है और आपसे अनुमति माँगता है।</span>',
    '<b aria-hidden="true">2</b><strong>The server builds the command</strong><span>It turns the tool call into a Tapir command with <span class="mono">multiconn_archicad</span>, which checks the parameters against the command\'s schema.</span>':
        '<b aria-hidden="true">2</b><strong>सर्वर कमांड बनाता है</strong><span>वह tool call को <span class="mono">multiconn_archicad</span> से एक Tapir कमांड में बदलता है, जो parameters को कमांड के schema से जाँचता है।</span>',
    '<b aria-hidden="true">3</b><strong>The message goes to the port</strong><span>The JSON message is sent to 127.0.0.1:19723, on your own computer.</span>':
        '<b aria-hidden="true">3</b><strong>Message port पर जाता है</strong><span>JSON message 127.0.0.1:19723 पर भेजा जाता है, आपके अपने कंप्यूटर पर।</span>',
    '<b aria-hidden="true">4</b><strong>Archicad hands it to Tapir</strong><span>It sees <code>API.ExecuteAddOnCommand</code> with the namespace <code>TapirCommand</code> and passes it to the add-on.</span>':
        '<b aria-hidden="true">4</b><strong>Archicad उसे Tapir को सौंपता है</strong><span>उसे namespace <code>TapirCommand</code> के साथ <code>API.ExecuteAddOnCommand</code> दिखता है, और वह उसे add-on को दे देता है।</span>',
    '<b aria-hidden="true">5</b><strong>Tapir reads the model</strong><span>The add-on\'s C++ code runs the command, such as <code>GetDetailsOfElements</code>, and reads the doors and their properties through Archicad\'s API.</span>':
        '<b aria-hidden="true">5</b><strong>Tapir मॉडल पढ़ता है</strong><span>Add-on का C++ code कमांड चलाता है, जैसे <code>GetDetailsOfElements</code>, और Archicad के API से दरवाज़े और उनकी properties पढ़ता है।</span>',
    '<b aria-hidden="true">6</b><strong>The answer comes back</strong><span>The answer goes back the same way, and Claude writes the table. A change, once you allow it, makes the same trip with a command that writes.</span>':
        '<b aria-hidden="true">6</b><strong>जवाब वापस आता है</strong><span>जवाब उसी रास्ते से वापस जाता है, और Claude table लिखता है। कोई बदलाव, आपकी अनुमति के बाद, लिखने वाले कमांड के साथ यही रास्ता तय करता है।</span>',

    // The repository
    'The repository': 'Repository',
    'Where things <em>live.</em>': 'चीज़ें <em>कहाँ रहती हैं।</em>',
    // Where things live: the finder
    'Each arrow carries a JSON request, and the answer comes back along the same arrow. Pick a box to find its code.':
        'हर तीर एक JSON request ले जाता है, और जवाब उसी तीर से वापस आता है। उसका code ढूँढने के लिए कोई box चुनें।',
    'Pick a piece to see its folders and files. A file opens at the line to read first, straight from <code>main</code> on GitHub.':
        'उसके folders और files देखने के लिए कोई हिस्सा चुनें। File उसी line पर खुलती है जिसे पहले पढ़ना है, सीधे GitHub पर <code>main</code> से।',
    'Archicad API': 'Archicad API',
    'JSON port': 'JSON port',
    'Python scripts': 'Python scripts',
    'Tapir MCP server': 'Tapir MCP सर्वर',
    'Tests': 'Tests',
    'Website': 'Website',
    'Open it to fix a command or add one. The same C++ is built for every Archicad version.':
        'कोई कमांड ठीक करने या नया जोड़ने के लिए इसे खोलें। वही C++ हर Archicad संस्करण के लिए build होता है।',
    'Every command is registered here, with the version it came in and its description.':
        'हर कमांड यहाँ register होता है, उस संस्करण के साथ जिसमें वह आया, और उसके description के साथ।',
    'The smallest command, from its name to its answer: read it first.':
        'सबसे छोटा कमांड, उसके नाम से उसके जवाब तक: इसे पहले पढ़ें।',
    'The base class of every command, and the helpers they share.':
        'हर कमांड की base class, और वे helpers जो सभी कमांड साझा करते हैं।',
    'The shapes several commands share, which a schema refers to with <code>$ref</code>.':
        'वे shapes जो कई कमांड साझा करते हैं, और जिन्हें schema <code>$ref</code> से refer करता है।',
    'Writes the repeated parts of a new command from a short spec.':
        'एक छोटे spec से नए कमांड के दोहराए जाने वाले हिस्से लिखता है।',
    'One file per command group, such as <span class="mono">ElementCommands.cpp</span>.':
        'हर command group के लिए एक file, जैसे <span class="mono">ElementCommands.cpp</span>।',
    'Open on GitHub': 'GitHub पर खोलें',
    'This file could not be read just now. Open it on GitHub instead.':
        'यह file अभी पढ़ी नहीं जा सकी। इसकी जगह इसे GitHub पर खोलें।',
    'Archicad API and versions': 'Archicad API और संस्करण',
    'Open it to see which Archicads Tapir is built for, and how the build finds Graphisoft\'s C++ API.':
        'यह देखने के लिए इसे खोलें कि Tapir किन Archicad के लिए build होता है, और build को Graphisoft का C++ API कैसे मिलता है।',
    'The Archicad versions Tapir is built for, with the DevKit release of each.':
        'Archicad के वे संस्करण जिनके लिए Tapir build होता है, हर एक के DevKit release के साथ।',
    'The build: one add-on for the Archicad version and DevKit it is given.':
        'Build: जो Archicad संस्करण और DevKit उसे दिया जाए, उसके लिए एक add-on।',
    'Downloads the DevKits and builds every version on Windows.':
        'DevKits download करता है और Windows पर हर संस्करण build करता है।',
    'Graphisoft\'s DevKits: the headers and examples of the C++ API.':
        'Graphisoft के DevKits: C++ API के headers और उदाहरण।',
    'What the API can\'t do': 'API क्या नहीं कर सकता',
    'What no command can do, because Archicad\'s API has no way to.':
        'वह जो कोई कमांड नहीं कर सकता, क्योंकि Archicad के API में इसका कोई तरीका नहीं है।',
    'The JSON port': 'JSON port',
    'Open it to see the message itself: plain JSON over HTTP, which any language can send.':
        'Message को ख़ुद देखने के लिए इसे खोलें: HTTP पर सीधा JSON, जिसे कोई भी भाषा भेज सकती है।',
    'The ports Archicad listens on, one for each Archicad that is open.':
        'वे ports जिन पर Archicad सुनता है, हर खुले Archicad के लिए एक।',
    'How a Tapir command is wrapped in <code>API.ExecuteAddOnCommand</code>.':
        'Tapir कमांड को <code>API.ExecuteAddOnCommand</code> में कैसे लपेटा जाता है।',
    'How the request is sent, with Python\'s standard library only.':
        'Request कैसे भेजी जाती है, सिर्फ़ Python की standard library से।',
    'Graphisoft\'s own Python package for the official commands.':
        'आधिकारिक कमांड के लिए Graphisoft का अपना Python package।',
    'Open it to fix a component or add one.':
        'कोई component ठीक करने या नया जोड़ने के लिए इसे खोलें।',
    'Every component sends its Tapir command through <code>ToAddOn</code>.':
        'हर component अपना Tapir कमांड <code>ToAddOn</code> के ज़रिए भेजता है।',
    'Wraps the command in <code>API.ExecuteAddOnCommand</code> and posts it to the port.':
        'कमांड को <code>API.ExecuteAddOnCommand</code> में लपेटता है और उसे port पर भेजता है।',
    'Turns a command\'s schema into a component\'s inputs and outputs.':
        'कमांड के schema को component के inputs और outputs में बदलता है।',
    'Writes a component from a command\'s schemas.': 'कमांड के schemas से component लिखता है।',
    'The components, one folder per command group.':
        'Components, हर command group के लिए एक folder।',
    'The labels of Archicad\'s settings dialogs, which components use as names.':
        'Archicad के settings dialogs के labels, जिन्हें components नामों की तरह इस्तेमाल करते हैं।',
    'Open it to write a script, change a built-in one or share yours.':
        'Script लिखने, built-in script बदलने या अपनी script शेयर करने के लिए इसे खोलें।',
    'One of the examples: every command has a short one.':
        'उदाहरणों में से एक: हर कमांड का एक छोटा उदाहरण है।',
    'How the palette starts a script with uv, and tells it the port.':
        'Palette किसी script को uv से कैसे शुरू करता है, और उसे port कैसे बताता है।',
    'How a shared script is laid out, for the Scripts page and the Script Manager.':
        'Scripts पेज और Script Manager के लिए शेयर की गई script कैसे व्यवस्थित होती है।',
    'The palette\'s built-in scripts, packed into the add-on.':
        'Palette की built-in scripts, जो add-on में packed हैं।',
    'The scripts people share, one folder each.':
        'वे scripts जो लोग शेयर करते हैं, हर एक का अपना folder।',
    'Your first Python script': 'आपकी पहली Python script',
    'A tutorial: a script with <span class="mono">multiconn_archicad</span>, run from the palette.':
        'एक tutorial: <span class="mono">multiconn_archicad</span> वाली एक script, जो palette से चलती है।',
    'A project of its own, by SzamosiMate. What Python users need from Tapir goes there.':
        'SzamosiMate का एक अलग project। Python users को Tapir से जो चाहिए, वह वहाँ जाता है।',
    'Its repository: a method for every command, with typed answers.':
        'इसकी repository: हर कमांड के लिए एक method, typed जवाबों के साथ।',
    'Its documentation starts with one Archicad and <code>UnifiedApi()</code>.':
        'इसके दस्तावेज़ एक Archicad और <code>UnifiedApi()</code> से शुरू होते हैं।',
    'The package on PyPI.': 'PyPI पर package।',
    'A project of its own, built on <span class="mono">multiconn_archicad</span>. Open it to change the tools an AI app sees.':
        '<span class="mono">multiconn_archicad</span> पर बना एक अलग project। AI app को दिखने वाले tools बदलने के लिए इसे खोलें।',
    'Its repository.': 'इसकी repository।',
    'How to set it up in Claude, Codex, Cursor and other AI apps.':
        'Claude, Codex, Cursor और दूसरे AI apps में इसका setup कैसे करें।',
    'This website for AI assistants, with every command in <span class="mono">commands.json</span>.':
        'AI assistants के लिए यह website, <span class="mono">commands.json</span> में हर कमांड के साथ।',
    'Tests in Archicad': 'Archicad में tests',
    'Open it to prove a change works: checks run in a real Archicad, on an empty project.':
        'यह साबित करने के लिए इसे खोलें कि बदलाव काम करता है: checks असली Archicad में, एक ख़ाली project पर चलते हैं।',
    'A short check: it places a wall, then reads the answer and tests it.':
        'एक छोटा check: यह एक दीवार रखता है, फिर जवाब पढ़ता है और उसे test करता है।',
    'How to write a check.': 'Check कैसे लिखें।',
    'Checks every step against the schema of the command it calls, without Archicad.':
        'हर step को उस कमांड के schema से जाँचता है जिसे वह call करता है, Archicad के बिना।',
    'Every check: the requests, and the answers they must get.':
        'हर check: requests, और वे जवाब जो उन्हें मिलने चाहिए।',
    'Test pull requests on your own Archicad with the test runner.':
        'Test runner से अपने Archicad पर pull requests test करें।',
    'Website and automation': 'Website और automation',
    'Open it to change a page, or to see how a pull request is built, tested and released.':
        'कोई पेज बदलने के लिए, या यह देखने के लिए इसे खोलें कि pull request कैसे build, test और release होता है।',
    'The rules every page of this website follows.':
        'वे नियम जिनका इस website का हर पेज पालन करता है।',
    'How to contribute, and what helps most.':
        'योगदान कैसे करें, और किस चीज़ से सबसे ज़्यादा मदद मिलती है।',
    'This website. The references are generated from the code every week.':
        'यह website। References हर हफ़्ते code से generate होते हैं।',
    'The generators, and the checks every pull request runs.':
        'Generators, और वे checks जो हर pull request पर चलते हैं।',
    'The builds, the tests, the bots and the Monday release.':
        'Builds, tests, bots और सोमवार की release।',
    'Pieces of Tapir': 'Tapir के हिस्से',

    // Where to start
    'Where to start': 'कहाँ से शुरू करें',
    'Something to <em>work on.</em>': 'करने को <em>कुछ काम।</em>',
    'The bots try most issues within the hour, so the work that waits for a person is where they got stuck. Say in the issue or pull request that you are on it, so nobody does it twice.':
        'Bots ज़्यादातर issues पर एक घंटे के अंदर कोशिश कर लेते हैं, इसलिए जो काम किसी इंसान का इंतज़ार कर रहा है, वह वहीं है जहाँ वे अटक गए। Issue या pull request में बता दें कि आप उस पर काम कर रहे हैं, ताकि कोई उसे दोबारा न करे।',
    'What fails on main': 'main पर क्या फ़ेल होता है',
    'Issues labelled <span class="mono">test-blocker</span>: a check that fails in a real Archicad on <span class="mono">main</span> itself, with the failing rows. Fixing one unblocks every pull request that waits for it. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues?q=is%3Aissue+is%3Aopen+label%3Atest-blocker">See them</a>.':
        '<span class="mono">test-blocker</span> label वाले issues: ऐसा check जो असली Archicad में ख़ुद <span class="mono">main</span> पर फ़ेल होता है, फ़ेल होने वाली rows के साथ। एक को ठीक करने से हर वह pull request आगे बढ़ सकता है जो उसका इंतज़ार कर रहा है। <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues?q=is%3Aissue+is%3Aopen+label%3Atest-blocker">उन्हें देखें</a>।',
    'Where a bot stopped': 'जहाँ bot रुक गया',
    'Bot pull requests labelled <span class="mono">needs-maintainer</span>, each with a comment that says why it stopped. Find the cause, then say what you found or fix it in a pull request of your own. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/pulls?q=is%3Apr+is%3Aopen+label%3Aneeds-maintainer">See them</a>.':
        '<span class="mono">needs-maintainer</span> label वाले bot pull requests, हर एक के साथ एक comment जो बताता है कि वह क्यों रुका। कारण ढूँढें, फिर बताएँ कि आपको क्या मिला, या अपने pull request में उसे ठीक करें। <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/pulls?q=is%3Apr+is%3Aopen+label%3Aneeds-maintainer">उन्हें देखें</a>।',
    'What no command reaches': 'जहाँ अभी कोई कमांड नहीं पहुँचता',
    'The <a href="../api-coverage/">API coverage</a>, <a href="../field-coverage/">field coverage</a> and <a href="../gh-coverage/">Grasshopper coverage</a> list what is still open. An item already in an issue or pull request is marked as claimed or in progress.':
        '<a href="../api-coverage/">API कवरेज</a>, <a href="../field-coverage/">Field कवरेज</a> और <a href="../gh-coverage/">Grasshopper कवरेज</a> बताते हैं कि क्या अभी बाकी है। जो item पहले से किसी issue या pull request में है, उसे claimed या in progress के रूप में चिह्नित किया जाता है।',
    'Read this first': 'पहले यह पढ़ें',
    '<a href="../limits/">What the Archicad API can\'t do</a> lists what no command can do, with the headers that were checked, so nobody spends a week on one of them.':
        '<a href="../limits/">Archicad API क्या नहीं कर सकता</a> में वह सब है जो कोई कमांड नहीं कर सकता, जाँचे गए headers के साथ, ताकि कोई इनमें से किसी एक पर हफ़्ता बर्बाद न करे।',
    'Not sure where your idea fits? Ask on <a href="https://discord.gg/NAnSennmpY">Discord</a> before you start.':
        'पक्का नहीं कि आपका idea कहाँ फ़िट होता है? शुरू करने से पहले <a href="https://discord.gg/NAnSennmpY">Discord</a> पर पूछ लें।',

    // Build it
    'Build it': 'Build करें',
    'Your own build, <em>in Archicad.</em>': 'आपका अपना build, <em>Archicad में।</em>',
    'You need CMake 3.17 or newer, Python 3, and Visual Studio 2026 on Windows or Xcode on a Mac. The build downloads Graphisoft\'s DevKits itself; they are not in the repository.':
        'आपको CMake 3.17 या उससे नया, Python 3, और Windows पर Visual Studio 2026 या Mac पर Xcode चाहिए। Build, Graphisoft के DevKits ख़ुद download करता है; वे repository में नहीं हैं।',
    'Get the code': 'Code लें',
    'Clone the repository, or your fork of it if you will open a pull request.':
        'Repository को clone करें, या अगर आप pull request खोलेंगे तो उसके अपने fork को।',
    'Run once in a terminal': 'Terminal में एक बार चलाएँ',
    'Build the add-on': 'Add-on build करें',
    'On Windows, <span class="mono">build_all_win.bat</span> builds every Archicad version in <span class="mono">devkits.json</span>, which takes a while the first time.':
        'Windows पर <span class="mono">build_all_win.bat</span>, <span class="mono">devkits.json</span> में दिए हर Archicad संस्करण को build करता है, जिसमें पहली बार कुछ समय लगता है।',
    'Run in the repository folder': 'Repository folder में चलाएँ',
    'On a Mac, build one version. The first line prints the DevKit address of each Archicad version: put the one of Archicad 30 in the second line.':
        'Mac पर एक संस्करण build करें। पहली line हर Archicad संस्करण का DevKit address दिखाती है: Archicad 30 वाला address दूसरी line में डालें।',
    'Load it in Archicad': 'Archicad में load करें',
    'In Archicad, open <em>Options &gt; Add-On Manager</em>, choose <em>Edit List of Available Add-Ons</em>, then <em>Add</em>, and pick the file the build wrote: for Archicad 30, <span class="mono">archicad-addon/Build/AC30/RelWithDebInfo/TapirAddOn_AC30_Win.apx</span> on Windows or <span class="mono">TapirAddOn_AC30_Mac.bundle</span> in the same folder on a Mac. If the installer put Tapir in that Archicad too, turn that one off, so only yours loads.':
        'Archicad में <em>Options &gt; Add-On Manager</em> खोलें, <em>Edit List of Available Add-Ons</em> चुनें, फिर <em>Add</em>, और वह file चुनें जो build ने लिखी: Archicad 30 के लिए, Windows पर <span class="mono">archicad-addon/Build/AC30/RelWithDebInfo/TapirAddOn_AC30_Win.apx</span> या Mac पर उसी folder में <span class="mono">TapirAddOn_AC30_Mac.bundle</span>। अगर installer ने उस Archicad में भी Tapir डाला है, तो उसे बंद कर दें, ताकि सिर्फ़ आपका add-on load हो।',
    'Check that it is yours': 'देखें कि यह आपका ही है',
    'With a project open, run the example of <code>GetAddOnVersion</code>. Your build answers with the version <span class="mono">main</span> carries, one patch ahead of the latest release, so you can tell it from an installed Tapir.':
        'कोई project खुला रखकर <code>GetAddOnVersion</code> का उदाहरण चलाएँ। आपका build वह संस्करण बताता है जो <span class="mono">main</span> में है, यानी नवीनतम release से एक patch आगे, ताकि आप उसे इंस्टॉल किए हुए Tapir से अलग पहचान सकें।',
    'Change it, and build again': 'बदलाव करें, और फिर से build करें',
    'Archicad loads the add-on when it starts, so quit Archicad before you build again, then start it and try your change: with a short script like the example, or with the change\'s check in the <a href="#test-it">test runner</a>.':
        'Archicad शुरू होते समय add-on load करता है, इसलिए फिर से build करने से पहले Archicad बंद करें, फिर उसे शुरू करें और अपना बदलाव आज़माएँ: उदाहरण जैसी किसी छोटी script से, या <a href="#test-it">test runner</a> में बदलाव के check से।',

    // Add a command
    'Add a command': 'कमांड जोड़ें',
    'A new command, <em>in short.</em>': 'नया कमांड, <em>संक्षेप में।</em>',
    '<span class="mono">tools/new_command.py</span> writes most of this from a short spec; the code that calls Archicad\'s API and a real test are yours.':
        '<span class="mono">tools/new_command.py</span> इसका ज़्यादातर हिस्सा एक छोटे spec से लिख देता है; Archicad का API call करने वाला code और एक असली test आपको लिखना है।',
    '<b aria-hidden="true">1</b><strong>Write the class</strong><span>In the right <span class="mono">Sources/*Commands.cpp</span>, with its input and response schemas, reusing the helpers of <span class="mono">CommandBase</span> and the shared schema definitions.</span>':
        '<b aria-hidden="true">1</b><strong>Class लिखें</strong><span>सही <span class="mono">Sources/*Commands.cpp</span> में, उसके input और response schemas के साथ, <span class="mono">CommandBase</span> के helpers और shared schema definitions को दोबारा इस्तेमाल करते हुए।</span>',
    '<b aria-hidden="true">2</b><strong>Register it</strong><span>In <span class="mono">AddOnMain.cpp</span>, with the version Tapir is at and a clear description, which becomes its entry in the command reference.</span>':
        '<b aria-hidden="true">2</b><strong>उसे register करें</strong><span><span class="mono">AddOnMain.cpp</span> में, Tapir के मौजूदा संस्करण और एक साफ़ description के साथ, जो command reference में उसकी entry बनती है।</span>',
    '<b aria-hidden="true">3</b><strong>Add an example</strong><span>A short script in <span class="mono">Examples/</span> that calls it, shown with the command.</span>':
        '<b aria-hidden="true">3</b><strong>एक उदाहरण जोड़ें</strong><span><span class="mono">Examples/</span> में एक छोटी script जो उसे call करे; यह कमांड के साथ दिखाई जाती है।</span>',
    '<b aria-hidden="true">4</b><strong>Add a check</strong><span>A file in <span class="mono">Test/checks/</span> that makes its own elements and reads the result back, so it fails without your change.</span>':
        '<b aria-hidden="true">4</b><strong>एक check जोड़ें</strong><span><span class="mono">Test/checks/</span> में एक file जो अपने elements ख़ुद बनाती है और नतीजा वापस पढ़ती है, ताकि आपके बदलाव के बिना वह फ़ेल हो।</span>',
    '<b aria-hidden="true">5</b><strong>Write a release note</strong><span>End the commit with a <span class="mono">Release-note:</span> line: one plain sentence for an architect.</span>':
        '<b aria-hidden="true">5</b><strong>Release note लिखें</strong><span>Commit को एक <span class="mono">Release-note:</span> line से ख़त्म करें: आर्किटेक्ट के लिए एक सीधा वाक्य।</span>',
    '<b aria-hidden="true">6</b><strong>Open a pull request</strong><span>It is built for every Archicad version, reviewed and tested in Archicad, then released on a Monday.</span>':
        '<b aria-hidden="true">6</b><strong>Pull request खोलें</strong><span>यह हर Archicad संस्करण के लिए build होता है, review होता है और Archicad में test होता है, फिर किसी सोमवार को release होता है।</span>',
    'Building the add-on, the rules for checks and what helps most are in <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/CONTRIBUTING.md">the contributing guide</a>. Testing pull requests on your own Archicad is on <a href="../test/">Help test</a>.':
        'Add-on build करना, checks के नियम और किस चीज़ से सबसे ज़्यादा मदद मिलती है, यह सब <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/CONTRIBUTING.md">contributing गाइड</a> में है। अपने Archicad पर pull requests test करना <a href="../test/">टेस्ट में मदद</a> पर है।',

    // Try it by hand
    'Try it by hand': 'हाथ से आज़माएँ',
    'One command, <em>by hand.</em>': 'एक कमांड, <em>हाथ से।</em>',
    'The quickest loop while you write a command: run its example against your build and read the whole answer, before a script or Grasshopper is involved. <span class="mono">tools/new_command.py</span> writes a starter example for a new command, and with <code>debug = True</code> the <span class="mono">aclib</span> helper prints what it sends and what Archicad answers.':
        'कमांड लिखते समय सबसे तेज़ loop: किसी script या Grasshopper के आने से पहले, उसका उदाहरण अपने build पर चलाएँ और पूरा जवाब पढ़ें। <span class="mono">tools/new_command.py</span> नए कमांड के लिए एक शुरुआती उदाहरण लिख देता है, और <code>debug = True</code> के साथ <span class="mono">aclib</span> helper दिखाता है कि वह क्या भेजता है और Archicad क्या जवाब देता है।',
    '<strong>Refused by Archicad.</strong> Archicad checks the parameters against the command\'s schema before your code runs, and <span class="mono">aclib</span> prints its error. When Tapir is not loaded at all, it says that instead.':
        '<strong>Archicad ने मना कर दिया।</strong> आपका code चलने से पहले Archicad parameters को कमांड के schema से जाँचता है, और <span class="mono">aclib</span> उसकी error दिखाता है। अगर Tapir load ही नहीं हुआ है, तो वह यही बताता है।',
    '<strong>Failed as a whole.</strong> The command answers with an <code>error</code> that has a <code>code</code> and a <code>message</code>.':
        '<strong>पूरा कमांड फ़ेल।</strong> कमांड एक <code>error</code> के साथ जवाब देता है जिसमें एक <code>code</code> और एक <code>message</code> होता है।',
    '<strong>Failed for one item.</strong> A command that works on a list answers with <code>executionResults</code>, one for each item, each with <code>success</code> and, when it failed, its <code>error</code>.':
        '<strong>एक item के लिए फ़ेल।</strong> जो कमांड किसी list पर काम करता है, वह <code>executionResults</code> के साथ जवाब देता है, हर item के लिए एक, और हर एक में <code>success</code> और, फ़ेल होने पर, उसकी <code>error</code> होती है।',
    'An example, with debug on': 'एक उदाहरण, debug चालू',

    // Test it
    'Test it': 'Test करें',
    'Test it <em>before you push.</em>': 'Push से <em>पहले test करें।</em>',
    'The build checks run these too, but a failure there costs you a round trip. Run the quick ones after every change, and your check in Archicad before you open the pull request.':
        'Build checks भी इन्हें चलाते हैं, लेकिन वहाँ फ़ेल होने पर आपको एक चक्कर और लगाना पड़ता है। हर बदलाव के बाद जल्दी चलने वाले चलाएँ, और pull request खोलने से पहले Archicad में अपना check।',
    'Without Archicad, in a minute': 'Archicad के बिना, एक मिनट में',
    'The first line writes the command reference from your code, so the next two see your command: one example for each command, and every check\'s steps against the schemas of the commands they call. The last line puts the reference back, as the Monday release writes it.':
        'पहली line आपके code से command reference लिखती है, ताकि अगली दो lines आपका कमांड देख सकें: हर कमांड का एक उदाहरण, और हर check के steps उन कमांड्स के schemas के सामने जिन्हें वे call करते हैं। आख़िरी line reference को वापस वैसा कर देती है जैसा सोमवार की release उसे लिखती है।',
    'In Archicad, with your build': 'Archicad में, आपके build के साथ',
    'Start Archicad with your build loaded and a new, empty project, then run your check with the test runner. It finds Archicad\'s port itself and needs no GitHub account.':
        'अपना build load करके Archicad शुरू करें और एक नया, खाली project खोलें, फिर test runner से अपना check चलाएँ। यह Archicad का port ख़ुद ढूँढ लेता है और इसे GitHub account की ज़रूरत नहीं होती।',
    'After <span class="mono">setup</span>, which asks a few questions once, <span class="mono">trial --ac 30 --build &lt;your add-on&gt;</span> runs the whole round for you: it loads your build, starts Archicad, runs the checks, quits and puts your own Tapir back. The <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/tools/community-test-runner/README.md">runner\'s guide</a> has every command.':
        '<span class="mono">setup</span> के बाद, जो एक बार कुछ सवाल पूछता है, <span class="mono">trial --ac 30 --build &lt;your add-on&gt;</span> आपके लिए पूरा round चला देता है: यह आपका build load करता है, Archicad शुरू करता है, checks चलाता है, Archicad बंद करता है और आपका अपना Tapir वापस लगा देता है। <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/tools/community-test-runner/README.md">Runner की गाइड</a> में हर कमांड है।',

    // The other pieces
    'The other pieces': 'बाकी हिस्से',
    'The plugin and the website, <em>too.</em>': 'Plugin और website <em>भी।</em>',
    'Each builds on its own, without the add-on.': 'दोनों add-on के बिना, अपने आप build होते हैं।',
    'On Windows, with Visual Studio and its .NET desktop workload. Run it in the Developer Command Prompt that Visual Studio installs.':
        'Windows पर, Visual Studio और उसके .NET desktop workload के साथ। इसे उस Developer Command Prompt में चलाएँ जो Visual Studio install करता है।',
    'In Rhino, run <span class="mono">GrasshopperDeveloperSettings</span>, add the build\'s folder, <span class="mono">grasshopper-plugin/<wbr>TapirGrasshopperPlugin/<wbr>bin/<wbr>Debug/<wbr>net48</span> for Rhino 7 or <span class="mono">net7.0</span> next to it for Rhino 8, and start Grasshopper. If the tapir package is installed from the Package Manager, uninstall it first, so only yours loads.':
        'Rhino में <span class="mono">GrasshopperDeveloperSettings</span> चलाएँ, build का folder जोड़ें, Rhino 7 के लिए <span class="mono">grasshopper-plugin/<wbr>TapirGrasshopperPlugin/<wbr>bin/<wbr>Debug/<wbr>net48</span> या Rhino 8 के लिए उसके बगल वाला <span class="mono">net7.0</span>, और Grasshopper शुरू करें। अगर tapir package Package Manager से install है, तो पहले उसे uninstall करें, ताकि सिर्फ़ आपका plugin load हो।',
    'The website': 'Website',
    'Plain HTML, CSS and JavaScript in <span class="mono">docs/</span>, with nothing to build. Serve the folder and open <span class="mono">http://localhost:8000/</span>; add <span class="mono">?lang=de</span> to a page\'s address to see it in German.':
        '<span class="mono">docs/</span> में सीधा HTML, CSS और JavaScript, build करने को कुछ नहीं। Folder को serve करें और <span class="mono">http://localhost:8000/</span> खोलें; किसी page को हिंदी में देखने के लिए उसके address में <span class="mono">?lang=hi</span> जोड़ें।',
    'Every page follows <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/branding/WEBSITE_STYLE.md">the style rules</a>, and every text it shows needs its seven translations in <span class="mono">docs/assets/i18n/</span>. Before you push, <span class="mono">tools/<wbr>check_site_lists.py</span> checks the links and the lists against the code.':
        'हर page <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/branding/WEBSITE_STYLE.md">style के नियमों</a> का पालन करता है, और वह जो भी text दिखाता है, उसके सात अनुवाद <span class="mono">docs/assets/i18n/</span> में होने चाहिए। Push करने से पहले <span class="mono">tools/<wbr>check_site_lists.py</span> links और lists को code से मिलाकर जाँचता है।',

    // Before you open it
    'Before you open it': 'खोलने से पहले',
    'What every pull request <em>needs.</em>': 'हर pull request को <em>क्या चाहिए।</em>',
    'The build checks and the review look for these, so they are the quickest way to a merge.':
        'Build checks और review इन्हीं चीज़ों को देखते हैं, इसलिए merge तक पहुँचने का यही सबसे तेज़ रास्ता है।',
    'A check of its own': 'अपना एक check',
    'A file in <span class="mono">Test/checks/</span> that makes its own elements and reads the result back, so it fails without your change. <a href="#find-checks">See one</a>.':
        '<span class="mono">Test/checks/</span> में एक file जो अपने elements ख़ुद बनाती है और नतीजा वापस पढ़ती है, ताकि आपके बदलाव के बिना वह फ़ेल हो। <a href="#find-checks">एक उदाहरण देखें</a>।',
    'Checks only get stricter': 'Checks सिर्फ़ और सख़्त होते हैं',
    'No removed row, wider tolerance or answer that accepts either outcome to make a check pass: the guardrails job fails it.':
        'Check पास कराने के लिए न कोई row हटाएँ, न tolerance बढ़ाएँ, न ऐसा जवाब रखें जो दोनों नतीजे मान ले: guardrails job उसे फ़ेल कर देता है।',
    'Shared shapes, once': 'Shared shapes, सिर्फ़ एक बार',
    'A shape two commands use is a definition in <span class="mono">CommonSchemaDefinitions.json</span>, which they refer to with <code>$ref</code>.':
        'जो shape दो कमांड इस्तेमाल करते हैं, वह <span class="mono">CommonSchemaDefinitions.json</span> में एक definition है, जिसे वे <code>$ref</code> से refer करते हैं।',
    'No success for nothing': 'कुछ न होने पर success नहीं',
    'When Archicad refuses or ignores a change, the command reads back and returns an error that says so.':
        'जब Archicad किसी बदलाव को मना करता है या अनदेखा करता है, तो कमांड नतीजा वापस पढ़ता है और एक error लौटाता है जो यही बताती है।',
    'Every Archicad version': 'हर Archicad संस्करण',
    'Code that needs a newer API goes inside <code>#if ServerMainVers_…</code>, so the older versions still build.':
        'जिस code को नया API चाहिए, वह <code>#if ServerMainVers_…</code> के अंदर जाता है, ताकि पुराने संस्करण भी build होते रहें।',
    'The version main carries': 'वह संस्करण जो main में है',
    'Register a new command with the version in <span class="mono">tools/package_info.json</span>; the release corrects it when it needs to.':
        'नए कमांड को <span class="mono">tools/package_info.json</span> वाले संस्करण के साथ register करें; ज़रूरत होने पर release उसे ठीक कर देती है।',
    'A line for the notes': 'Release notes के लिए एक line',
    'End the commit with <span class="mono">Release-note:</span> or <span class="mono">Release-fix:</span> and one plain sentence for an architect.':
        'Commit को <span class="mono">Release-note:</span> या <span class="mono">Release-fix:</span> और आर्किटेक्ट के लिए एक सीधे वाक्य से ख़त्म करें।',
    'No generated files': 'Generated files नहीं',
    'The command reference and the copies for AI assistants are written by the Monday release: leave them out.':
        'Command reference और AI assistants के लिए copies सोमवार की release लिखती है: उन्हें शामिल न करें।',

    // Your pull request
    'Your pull request': 'आपका pull request',
    'From pull request to <em>release.</em>': 'Pull request से <em>release तक।</em>',
    'Most of it runs by itself, and a person decides what a machine cannot.':
        'ज़्यादातर काम अपने-आप चलता है, और जो machine तय नहीं कर सकती, वह एक व्यक्ति तय करता है।',
    '<b aria-hidden="true">1</b><strong>It is built</strong><span>For every Archicad version on Windows, and the oldest and newest on a Mac. A change only to docs, tests or examples skips the builds.</span>':
        '<b aria-hidden="true">1</b><strong>यह build होता है</strong><span>Windows पर हर Archicad संस्करण के लिए, और Mac पर सबसे पुराने और सबसे नए के लिए। सिर्फ़ docs, tests या उदाहरणों का बदलाव builds को छोड़ देता है।</span>',
    '<b aria-hidden="true">2</b><strong>It is checked</strong><span>The examples, every check against the schemas of the commands it calls, the website\'s lists and the guardrails, all without Archicad.</span>':
        '<b aria-hidden="true">2</b><strong>यह जाँचा जाता है</strong><span>उदाहरण, हर check उन कमांड के schemas से जिन्हें वह call करता है, website की सूचियाँ और guardrails, सब Archicad के बिना।</span>',
    '<b aria-hidden="true">3</b><strong>Claude reviews it</strong><span>The review bot reads it against the repository\'s rules and sets the <span class="mono">claude-review</span> status. Answer a finding in a comment and it looks again.</span>':
        '<b aria-hidden="true">3</b><strong>Claude इसका review करता है</strong><span>Review bot इसे repository के नियमों के हिसाब से पढ़ता है और <span class="mono">claude-review</span> status set करता है। किसी finding का जवाब comment में दें, और वह फिर से देखता है।</span>',
    '<b aria-hidden="true">4</b><strong>Testers run it in Archicad</strong><span>With the <span class="mono">needs-test</span> label, which a maintainer sets, testers\' runners install its build and run its checks and the existing checks it reaches.</span>':
        '<b aria-hidden="true">4</b><strong>Testers इसे Archicad में चलाते हैं</strong><span><span class="mono">needs-test</span> label के साथ, जिसे एक maintainer लगाता है, testers के runners इसका build इंस्टॉल करते हैं और इसके checks और वे मौजूदा checks चलाते हैं जिन तक यह पहुँचता है।</span>',
    '<b aria-hidden="true">5</b><strong>It is merged</strong><span>Green builds, a passing review and a trusted tester\'s pass in the international Archicad: then auto-merge or a maintainer merges it.</span>':
        '<b aria-hidden="true">5</b><strong>यह merge होता है</strong><span>Green builds, पास हुआ review और international Archicad में किसी भरोसेमंद tester का pass: फिर auto-merge या एक maintainer इसे merge करता है।</span>',
    '<b aria-hidden="true">6</b><strong>It ships on Monday</strong><span>The weekly release puts your <span class="mono">Release-note:</span> line in its notes and thanks everyone whose pull request it carries.</span>':
        '<b aria-hidden="true">6</b><strong>यह सोमवार को ship होता है</strong><span>साप्ताहिक release आपकी <span class="mono">Release-note:</span> line को अपने notes में डालती है और हर उस व्यक्ति को धन्यवाद देती है जिसका pull request उसमें शामिल है।</span>',
    'The bots\' comments are part of the process, not a verdict on you, and a person reads every pull request too. Ask in the pull request itself, or on <a href="https://discord.gg/NAnSennmpY">Discord</a>.':
        'Bots के comments प्रक्रिया का हिस्सा हैं, आप पर कोई फ़ैसला नहीं, और हर pull request को एक व्यक्ति भी पढ़ता है। Pull request में ही पूछें, या <a href="https://discord.gg/NAnSennmpY">Discord</a> पर।',

    // Words to know
    'Words to know': 'जानने लायक शब्द',
    'Words you will <em>meet.</em>': 'शब्द जो आपको <em>मिलेंगे।</em>',
    'The terms the code, the issues and this website use.': 'वे शब्द जो code, issues और यह website इस्तेमाल करते हैं।',
    'Add-On': 'Add-On',
    'A plug-in compiled for one Archicad version: <span class="mono">.apx</span> on Windows, <span class="mono">.bundle</span> on macOS.':
        'एक Archicad संस्करण के लिए compile किया गया plug-in: Windows पर <span class="mono">.apx</span>, macOS पर <span class="mono">.bundle</span>।',
    'DevKit': 'DevKit',
    'Graphisoft\'s C++ headers and libraries for add-ons, one per Archicad version.':
        'Add-ons के लिए Graphisoft के C++ headers और libraries, हर Archicad संस्करण के लिए एक।',
    'JSON command': 'JSON कमांड',
    'A named request with JSON parameters and a JSON answer, sent to Archicad\'s port.':
        'JSON parameters और JSON जवाब वाली एक नामित request, जो Archicad के port पर भेजी जाती है।',
    'Schema': 'Schema',
    'What a command accepts and returns; the command reference and the Python client are built from it.':
        'कमांड क्या लेता है और क्या लौटाता है; command reference और Python client इसी से बनते हैं।',
    'Official command': 'आधिकारिक कमांड',
    'Built into Archicad, named <span class="mono">API.…</span>, and there without Tapir.':
        'Archicad में built-in, नाम <span class="mono">API.…</span>, और Tapir के बिना भी मौजूद।',
    'Tapir command': 'Tapir कमांड',
    'There only with the add-on, and sent through <span class="mono">API.ExecuteAddOnCommand</span>.':
        'सिर्फ़ add-on के साथ मौजूद, और <span class="mono">API.ExecuteAddOnCommand</span> के ज़रिए भेजा जाता है।',
    'The Model Context Protocol, through which an AI app uses tools. The Tapir MCP server makes Tapir\'s commands into tools.':
        'Model Context Protocol, जिसके ज़रिए AI app tools इस्तेमाल करता है। Tapir MCP सर्वर Tapir के कमांड को tools बना देता है।',
    'Tapir\'s official Python client, which can also talk to several Archicads at once.':
        'Tapir का आधिकारिक Python client, जो एक साथ कई Archicad से भी बात कर सकता है।',
    'uv and uvx': 'uv और uvx',
    'A Python launcher. The palette runs scripts with uv, and AI apps start the MCP server with uvx.':
        'एक Python launcher। Palette scripts को uv से चलाता है, और AI apps MCP सर्वर को uvx से शुरू करते हैं।',
    'Palette': 'Palette',
    'Tapir\'s window in Archicad that lists scripts and runs them.':
        'Archicad में Tapir की window, जो scripts की सूची दिखाती है और उन्हें चलाती है।',
    'Check': 'Check',
    'A test of a command, in <span class="mono">archicad-addon/Test/checks/</span>, played in a real Archicad.':
        'किसी कमांड का test, <span class="mono">archicad-addon/Test/checks/</span> में, जो असली Archicad में चलाया जाता है।',
    'Test runner': 'Test runner',
    'A program testers run that installs a pull request\'s add-on in their Archicad and plays its checks.':
        'एक program जिसे testers चलाते हैं: यह किसी pull request का add-on उनके Archicad में इंस्टॉल करता है और उसके checks चलाता है।',

    // Next step
    'Next step': 'अगला क़दम',
    'Code': 'Code',
    'Read the code': 'Code पढ़ें',
    'Start with AddOnMain.cpp and one of the command files, then pick an issue to work on.':
        'AddOnMain.cpp और किसी एक command file से शुरू करें, फिर काम करने के लिए एक issue चुनें।',
    'Open the repository': 'Repository खोलें',
    'Read the contributing guide': 'Contributing गाइड पढ़ें'
});
