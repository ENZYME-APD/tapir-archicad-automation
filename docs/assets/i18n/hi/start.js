/* हिन्दी: the Get started page (start/index.html). See ../README.md.
   The menu, palette and button names of Archicad and Tapir stay English, as the add-on shows them. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Automate Archicad with Python – get started | Tapir': 'Python से Archicad automate करें – शुरुआत करें | Tapir',
    'Install Tapir, run a script from the Tapir palette in Archicad, add more scripts, write a first Python script and install the Grasshopper plugin.':
        'Tapir इंस्टॉल करें, Archicad में Tapir palette से एक script चलाएँ, और scripts जोड़ें, पहली Python script लिखें और Grasshopper plugin इंस्टॉल करें।',
    '<a href="../">Tapir</a> / Get started': '<a href="../">Tapir</a> / शुरू करें',
    'Get <em>started.</em>': '<em>शुरू</em> करें।',
    'From download to your first script in about ten minutes. Steps 1 to 4 need no programming; step 3 has you paste a few lines into a settings file.':
        'डाउनलोड से आपकी पहली script तक, लगभग दस मिनट में। चरण 1 से 4 के लिए programming नहीं चाहिए; चरण 3 में आप एक settings file में कुछ लाइनें paste करते हैं।',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tutorials</strong> Prefer watching? The <a href="../tutorials/">Tapir video tutorials</a> walk through installing Tapir and using it. Written tutorials, step by step: <a href="../tutorials/export-properties-to-excel/">properties to Excel</a>, <a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>, <a href="../tutorials/batch-rename-views/">renaming views</a>, <a href="../tutorials/number-doors-and-windows-by-zone/">numbering doors and windows</a> and <a href="../tutorials/first-python-script/">your first Python script</a>.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> ट्यूटोरियल</strong> देखकर सीखना पसंद है? <a href="../tutorials/">Tapir के वीडियो ट्यूटोरियल</a> Tapir को इंस्टॉल करना और इस्तेमाल करना दिखाते हैं (अंग्रेज़ी में)। लिखित ट्यूटोरियल (अंग्रेज़ी में), step by step: <a href="../tutorials/export-properties-to-excel/">properties को Excel में</a>, <a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>, <a href="../tutorials/batch-rename-views/">views का नाम बदलना</a>, <a href="../tutorials/number-doors-and-windows-by-zone/">doors और windows को number देना</a> और <a href="../tutorials/first-python-script/">आपकी पहली Python script</a>।',
    'Steps': 'चरण',

    // 1. Install
    'Install Tapir': 'Tapir इंस्टॉल करें',
    '<strong>With the installer (recommended).</strong> It finds every Archicad version on the computer and installs the matching add-on into each, so Archicad loads it on its next start.':
        '<strong>Installer से (सुझाया गया तरीका)।</strong> यह कंप्यूटर पर हर Archicad संस्करण ढूँढता है और हर एक में उससे मेल खाता add-on इंस्टॉल करता है, ताकि Archicad अगली बार शुरू होने पर उसे load कर ले।',
    'Download <span class="os">Windows</span>': 'डाउनलोड <span class="os">Windows</span>',
    'Download <span class="os">macOS</span>': 'डाउनलोड <span class="os">macOS</span>',
    'Tapir works with Archicad <span data-live-value="archicad-range"></span>, on Windows and macOS.':
        'Tapir Archicad <span data-live-value="archicad-range"></span> के साथ Windows और macOS पर काम करता है।',
    '<strong>macOS:</strong> unzip the download and open the app.':
        '<strong>macOS:</strong> डाउनलोड की गई फ़ाइल को unzip करें और app खोलें।',
    '<strong>Prefer to install by hand?</strong> Download the <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> or <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> file for your Archicad version from the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">latest release</a>, then in Archicad: <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, browse to the file and click <em>OK</em>.':
        '<strong>ख़ुद इंस्टॉल करना चाहते हैं?</strong> <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">नवीनतम release</a> से अपने Archicad संस्करण के लिए <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> या <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> फ़ाइल डाउनलोड करें, फिर Archicad में: <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, फ़ाइल चुनें और <em>OK</em> पर क्लिक करें।',
    'Tapir keeps itself up to date: it tells you when a new version is out and installs it for you.':
        'Tapir ख़ुद को अपडेट रखता है: नया संस्करण आने पर यह आपको बताता है और उसे आपके लिए इंस्टॉल कर देता है।',
    'Uninstall or remove Tapir': 'Tapir अनइंस्टॉल करें या हटाएँ',
    'Close Archicad, run the installer again, select the Archicad versions and click <em>Uninstall</em>. If Tapir was installed for all users of the computer, choose that option first (it needs administrator rights).':
        'Archicad बंद करें, installer फिर से चलाएँ, Archicad संस्करण चुनें और <em>Uninstall</em> पर क्लिक करें। अगर Tapir कंप्यूटर के सभी users के लिए इंस्टॉल किया गया था, तो पहले वही विकल्प चुनें (इसके लिए administrator rights चाहिए)।',
    'Added by hand? In Archicad, open <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, select the Tapir add-on, click <em>Remove</em> and restart Archicad. Then delete the add-on file if you no longer need it.':
        'ख़ुद जोड़ा था? Archicad में <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em> खोलें, Tapir add-on चुनें, <em>Remove</em> पर क्लिक करें और Archicad फिर से शुरू करें। फिर अगर add-on फ़ाइल की ज़रूरत नहीं है तो उसे मिटा दें।',

    // 2. Run a script
    'Run your first script': 'अपनी पहली script चलाएँ',
    'Tapir runs the scripts with <a href="https://docs.astral.sh/uv/">uv</a>, which brings the Python and the packages each script needs. If uv is not installed yet, Tapir offers to install it the first time you run a script.':
        'Tapir scripts को <a href="https://docs.astral.sh/uv/">uv</a> से चलाता है, जो हर script के लिए ज़रूरी Python और packages ले आता है। अगर uv अभी इंस्टॉल नहीं है, तो पहली बार script चलाने पर Tapir उसे इंस्टॉल करने का विकल्प देता है।',

    // 3. An AI assistant
    'Connect an AI assistant': 'AI assistant जोड़ें',
    'Claude, Antigravity, Codex or a local model in LM Studio or Ollama can read and change your project through Tapir while you chat: you ask in plain words, and it sends the Tapir commands. It connects through the Tapir MCP server, which runs with uv, the tool from step 2: run a script once first, so that uv is installed.':
        'Claude, Antigravity, Codex, या LM Studio या Ollama में कोई local model, आपके chat करते समय Tapir के ज़रिए आपका project पढ़ और बदल सकता है: आप सीधे शब्दों में पूछते हैं, और assistant Tapir के कमांड भेजता है। यह Tapir MCP सर्वर से जुड़ता है, जो चरण 2 वाले tool uv से चलता है: पहले एक बार कोई script चलाएँ, ताकि uv install हो जाए।',
    'For <strong>Claude Desktop</strong>: open <em>Settings &gt; Developer</em>, click <em>Edit Config</em>, paste this into <span class="mono">claude_desktop_config.json</span> and save. Then quit Claude completely (closing its window is not enough) and open it again.':
        '<strong>Claude Desktop</strong> के लिए: <em>Settings &gt; Developer</em> खोलें, <em>Edit Config</em> पर click करें, इसे <span class="mono">claude_desktop_config.json</span> में paste करके save करें। फिर Claude को पूरी तरह बंद करके दोबारा खोलें (सिर्फ़ window बंद करना काफ़ी नहीं है)।',
    'If the file already lists other servers, keep them: add only the <span class="mono">ArchicadTapir</span> entry inside <span class="mono">mcpServers</span>, with a comma after the entry before it.':
        'अगर file में पहले से दूसरे सर्वर हैं, तो उन्हें रहने दें: <span class="mono">mcpServers</span> के अंदर सिर्फ़ <span class="mono">ArchicadTapir</span> वाली entry जोड़ें, और उससे पहले वाली entry के बाद एक comma लगाएँ।',
    'With a project open in Archicad, ask it: "What Archicad projects do I have open?" An AI assistant can change the model too, so try changes on a copy of your project first.':
        'Archicad में project खुला रखकर पूछें: "मेरे कौन-से Archicad projects खुले हैं?" AI assistant model भी बदल सकता है, इसलिए बदलाव पहले अपने project की copy पर आज़माएँ।',
    '<a href="../ai/#mcp-servers">The full setup for Claude, Antigravity, Codex and local models, and what to do when it does not work</a>':
        '<a href="../ai/#mcp-servers">Claude, Antigravity, Codex और local models का पूरा setup, और काम न करे तो क्या करें</a>',

    // 4. More scripts
    'Add more scripts': 'और scripts जोड़ें',
    '<code>path</code> is the folder (on macOS for example <code>/Users/me/Documents/Tapir scripts</code>). In JSON, a Windows path\'s backslashes are doubled.':
        '<code>path</code> वह folder है (macOS पर उदाहरण के लिए <code>/Users/me/Documents/Tapir scripts</code>)। JSON में Windows path के backslashes दो बार लिखे जाते हैं।',
    '<code>displayName</code> is the name the palette shows for the folder\'s scripts; without it, the folder\'s name is used.':
        '<code>displayName</code> वह नाम है जो palette उस folder की scripts के लिए दिखाता है; इसके बिना folder का नाम इस्तेमाल होता है।',
    'Optionally, <code>includePattern</code> and <code>excludePattern</code> are regular expressions that choose which files of the folder the palette lists.':
        'वैकल्पिक रूप से, <code>includePattern</code> और <code>excludePattern</code> regular expressions हैं जो तय करते हैं कि palette folder की कौन-सी फ़ाइलें दिखाए।',
    'The palette lists the folder\'s scripts next to the built-in ones the next time it loads its scripts.':
        'अगली बार scripts load करने पर palette उस folder की scripts को built-in scripts के साथ दिखाता है।',
    'Many scripts use the helpers of the built-in scripts, the <code>utilities</code> and <code>aclib</code> folders. A Tapir newer than 2.0.0 gives them to every script it runs, so nothing more is needed. With Tapir 2.0.0 or older, copy those two folders from <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">builtin-scripts</a> next to the script.':
        'कई scripts built-in scripts के helpers, यानी <code>utilities</code> और <code>aclib</code> folders, इस्तेमाल करती हैं। 2.0.0 से नया Tapir उन्हें हर उस script को देता है जिसे वह चलाता है, इसलिए और कुछ नहीं करना पड़ता। Tapir 2.0.0 या पुराने के साथ, इन दोनों folders को <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">builtin-scripts</a> से script के बगल में copy करें।',

    // 5. Python
    'Write a script of your own': 'अपनी ख़ुद की script लिखें',
    'Save this as <code>CountWalls.py</code> in the folder <code>Documents/Tapir/custom-scripts</code> (make the folder if it is not there yet). In Archicad, choose <em>Tapir Palette</em> from the <em>Tapir</em> menu, then <em>Reload scripts...</em> at the bottom of its script list, pick <em>CountWalls</em> and click <em>Run Script</em>. What it prints appears in Archicad\'s Session Report window.':
        'इसे <code>Documents/Tapir/custom-scripts</code> फ़ोल्डर में <code>CountWalls.py</code> नाम से सेव करें (फ़ोल्डर अभी न हो तो बना लें)। Archicad में <em>Tapir</em> मेन्यू से <em>Tapir Palette</em> चुनें, फिर उसकी script सूची के नीचे <em>Reload scripts...</em>, फिर <em>CountWalls</em> चुनें और <em>Run Script</em> पर क्लिक करें। script जो print करती है, वह Archicad की Session Report window में दिखता है।',
    'The script uses <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>, Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers. The palette runs the script with uv, which installs Python and the package for you on the first run. The <a href="../tutorials/first-python-script/">first Python script tutorial</a> explains every line and what to do when it does not work.':
        'यह script <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> इस्तेमाल करती है, जो Tapir का official Python client है: हर Tapir और official कमांड के लिए एक method, भेजने से पहले जाँचे गए parameters, और typed जवाब। palette script को uv से चलाती है, जो पहली बार चलाने पर आपके लिए Python और package इंस्टॉल कर देता है। <a href="../tutorials/first-python-script/">पहली Python script वाला tutorial</a> हर पंक्ति समझाता है, और यह भी कि काम न करे तो क्या करें।',
    '<strong>Without any package</strong>, for another language or to see what goes over the wire: Archicad answers JSON commands on <code>http://127.0.0.1:19723</code> while a project is open (with several Archicads open, the next ones use 19724, 19725 and so on). Tapir\'s commands are called through Archicad\'s <code>API.ExecuteAddOnCommand</code> command, in the <code>TapirCommand</code> namespace. Python\'s standard library is enough:':
        '<strong>बिना किसी package के</strong>, किसी दूसरी भाषा के लिए या यह देखने के लिए कि असल में क्या भेजा जाता है: प्रोजेक्ट खुला रहने तक Archicad <code>http://127.0.0.1:19723</code> पर JSON कमांड का जवाब देता है (कई Archicad खुले हों तो अगले वाले 19724, 19725 इत्यादि इस्तेमाल करते हैं)। Tapir के कमांड Archicad के <code>API.ExecuteAddOnCommand</code> कमांड से, <code>TapirCommand</code> namespace में, बुलाए जाते हैं। Python की standard library काफ़ी है:',
    'Graphisoft\'s <a href="https://pypi.org/project/archicad/"><code>archicad</code> package</a> sends the same commands and finds the port by itself, if you prefer it. Save your script in the <a href="#marketplace">custom-scripts folder</a> to run it from the Tapir palette.':
        'चाहें तो Graphisoft का <a href="https://pypi.org/project/archicad/"><code>archicad</code> पैकेज</a> भी यही कमांड भेजता है और port ख़ुद ढूँढ लेता है। अपनी script को Tapir palette से चलाने के लिए उसे <a href="#marketplace">custom-scripts folder</a> में save करें।',
    '<a href="../archicad-addon/">All commands, with schemas and examples</a>':
        '<a href="../archicad-addon/">सभी कमांड, schemas और उदाहरणों के साथ</a>',

    // 6. Grasshopper
    'Use it from Grasshopper': 'Grasshopper से इस्तेमाल करें',
    'In Rhino, open the Package Manager (the <code>PackageManager</code> command, or <em>Tools &gt; Package Manager</em>), search for <span class="mono">tapir</span>, install it and restart Rhino. Its components are on the <em>Tapir</em> tab in Grasshopper and work with the Archicad that runs Tapir. Its tool components, one per Archicad tool from Walls and Slabs to Lines and Texts, read and change Archicad elements with the names you know from Archicad\'s settings dialogs.':
        'Rhino में Package Manager खोलें (<code>PackageManager</code> कमांड, या <em>Tools &gt; Package Manager</em>), <span class="mono">tapir</span> खोजें, उसे इंस्टॉल करें और Rhino दोबारा शुरू करें। इसके components Grasshopper में <em>Tapir</em> tab पर हैं और उस Archicad के साथ काम करते हैं जिसमें Tapir चल रहा है। हर Archicad tool का अपना tool component है, Walls और Slabs से लेकर Lines और Texts तक; ये components, Archicad elements को उन्हीं नामों से पढ़ते और बदलते हैं जो आप Archicad के settings dialogs से जानते हैं।',
    '<a href="../grasshopper/">The Grasshopper guide</a>': '<a href="../grasshopper/">Grasshopper गाइड</a>',

    // Next step
    'Next step': 'अगला क़दम',
    'Find a script': 'एक script ढूँढें',
    'Scripts shared by architects, checked and adapted for any office.':
        'आर्किटेक्ट्स द्वारा शेयर की गई scripts, जाँची हुई और किसी भी ऑफ़िस के लिए ढाली गई।',
    'Browse scripts': 'Scripts देखें',
    'The command reference': 'कमांड संदर्भ',
    'Every Tapir command with its parameters, its response and a Python example.':
        'हर Tapir कमांड, अपने parameters, अपने response और एक Python उदाहरण के साथ।',
    'Open the reference': 'संदर्भ खोलें',
    'Stuck?': 'कहीं अटक गए?',
    'Ask on Discord': 'Discord पर पूछें',
    'Architects, developers and the maintainers answer there. Or open an issue on GitHub.':
        'वहाँ आर्किटेक्ट्स, डेवलपर्स और maintainers जवाब देते हैं। या GitHub पर एक issue खोलें।',
    'Join Discord': 'Discord से जुड़ें',

    // Drawn Archicad screens, the Script Manager and the folded setup text
    'Tapir adds a <em>Tapir</em> menu to Archicad, with the <em>Tapir Palette</em>: a small bar with a list of scripts and a button that runs the one you pick. The built-in scripts are there from the start. Try <em>ProjectHealthCheck.py</em>: it lists elements without an ID, zones with the same number, unclassified elements and more, and changes the model only when you ask it to create Issues.':
        'Tapir, Archicad में एक <em>Tapir</em> menu जोड़ता है, जिसमें <em>Tapir Palette</em> है: scripts की सूची और चुनी हुई script चलाने वाले बटन के साथ एक छोटी पट्टी। Built-in scripts शुरू से मौजूद हैं। <em>ProjectHealthCheck.py</em> आज़माएँ: यह बिना ID वाले elements, एक ही नंबर वाले zones, बिना classification वाले elements और बहुत कुछ सूची में दिखाती है, और model तभी बदलती है जब आप इससे Issues बनवाते हैं।',
    'What this step looks like in Archicad':
        'Archicad में यह चरण कैसा दिखता है',
    '<strong>Open the palette.</strong> In Archicad\'s menu bar, choose <em>Tapir &gt; Tapir Palette</em>.':
        '<strong>Palette खोलें।</strong> Archicad की menu bar में <em>Tapir &gt; Tapir Palette</em> चुनें।',
    '<strong>Pick a script, run it.</strong> Choose <em>ProjectHealthCheck.py</em> in the palette\'s list, then click the triangle, <em>Run Script</em>.':
        '<strong>Script चुनें, चलाएँ।</strong> Palette की सूची में <em>ProjectHealthCheck.py</em> चुनें, फिर त्रिकोण वाले बटन, <em>Run Script</em>, पर क्लिक करें।',
    '<strong>See what it found.</strong> The script opens its own window: press <em>Run checks</em>, then click a finding to see it highlighted in the model.':
        '<strong>देखें कि क्या मिला।</strong> Script अपनी खिड़की खोलती है: <em>Run checks</em> दबाएँ, फिर किसी नतीजे पर क्लिक करें ताकि वह model में हाइलाइट हो।',
    '<em>Tapir &gt; Manage Script Shortcuts...</em> puts up to six scripts in the Tapir menu, as <em>Run Script Shortcut 1</em> to <em>6</em>.':
        '<em>Tapir &gt; Manage Script Shortcuts...</em> से छह तक scripts Tapir menu में <em>Run Script Shortcut 1</em> से <em>6</em> के रूप में आ जाती हैं।',
    'The round button at the right end of the palette, <em>Record</em>, records the commands Archicad is sent while it is on, by your scripts, Grasshopper or an AI assistant. Press it again to stop: Tapir saves them as a Python script that sends the same commands again, listed in the palette under <em>Recordings</em>. Official Archicad commands are in it when Tapir\'s scripts or its Grasshopper plugin sent them.':
        'Palette के दाएँ छोर पर गोल button, <em>Record</em>, चालू रहने तक Archicad को भेजे गए commands record करता है: आपकी scripts, Grasshopper या किसी AI assistant से। रोकने के लिए उसे फिर से दबाएँ: Tapir उन्हें एक Python script के रूप में save करता है जो वही commands फिर से भेजती है, और palette में <em>Recordings</em> के नीचे दिखती है। Archicad के official commands उसमें तब होते हैं जब उन्हें Tapir की scripts या उसके Grasshopper plugin ने भेजा हो।',
    'Show the text to paste':
        'चिपकाने वाला text दिखाएँ',
    'The <a href="../scripts/">Scripts</a> page collects scripts shared by the community, each one reviewed before it is listed. Install them from Archicad: choose <em>Tapir &gt; Script Manager...</em>, open the <em>Get scripts</em> tab, pick a script and click <em>Install</em>. It then appears in the palette\'s list, under <em>Marketplace</em>.':
        '<a href="../scripts/">Scripts</a> पेज पर समुदाय द्वारा शेयर की गई scripts हैं, हर एक सूची में आने से पहले जाँची जाती है। इन्हें Archicad से install करें: <em>Tapir &gt; Script Manager...</em> चुनें, <em>Get scripts</em> टैब खोलें, एक script चुनें और <em>Install</em> पर क्लिक करें। फिर वह palette की सूची में <em>Marketplace</em> के नीचे दिखती है।',
    'Your Tapir has no <em>Script Manager...</em> yet? It came with Tapir 2.0.1: choose <em>Check for Updates...</em> in the <em>Tapir</em> menu.':
        'आपके Tapir में अभी <em>Script Manager...</em> नहीं है? यह Tapir 2.0.1 के साथ आया: <em>Tapir</em> मेनू में <em>Check for Updates...</em> चुनें।',
    '<strong>Install it.</strong> In <em>Tapir &gt; Script Manager...</em>, the <em>Get scripts</em> tab lists the scripts of the Scripts page. Pick one and click <em>Install</em>.':
        '<strong>Install करें।</strong> <em>Tapir &gt; Script Manager...</em> में <em>Get scripts</em> टैब Scripts पेज की scripts दिखाता है। एक चुनें और <em>Install</em> पर क्लिक करें।',
    '<strong>Run it from the palette.</strong> The script is in the palette\'s list, under <em>Marketplace</em>.':
        '<strong>Palette से चलाएँ।</strong> Script, palette की सूची में <em>Marketplace</em> के नीचे है।',
    'A script from somewhere else, or a folder of your own':
        'कहीं और से मिली script, या आपका अपना फ़ोल्डर',
    'A script you downloaded or wrote yourself: put it in the <code>Documents/Tapir/custom-scripts</code> folder in your user folder (<em>Add scripts... &gt; Open my scripts folder</em> in the Script Manager opens it), then choose <em>Reload scripts...</em> at the bottom of the palette\'s list.':
        'जो script आपने डाउनलोड की या ख़ुद लिखी: उसे अपने user फ़ोल्डर के <code>Documents/Tapir/custom-scripts</code> फ़ोल्डर में रखें (Script Manager में <em>Add scripts... &gt; Open my scripts folder</em> उसे खोलता है), फिर palette की सूची के नीचे <em>Reload scripts...</em> चुनें।',
    'A folder elsewhere, such as one your office shares: tell Tapir about it in its configuration file, <code>Documents/Tapir/config.json</code> in your user folder (Tapir writes it the first time it runs). Add the folder to its <code>localFolders</code> list, keeping the rest of the file as it is:':
        'किसी और जगह का फ़ोल्डर, जैसे आपके office का साझा फ़ोल्डर: उसे Tapir की configuration फ़ाइल, अपने user फ़ोल्डर में <code>Documents/Tapir/config.json</code>, में बताएँ (Tapir पहली बार चलने पर इसे लिखता है)। फ़ाइल का बाक़ी हिस्सा जैसा है वैसा रखते हुए फ़ोल्डर को उसकी <code>localFolders</code> सूची में जोड़ें:',

    // The drawn installer and its install modes
    '<strong>Open the installer.</strong> It lists every Archicad on the computer and what Tapir each has. Leave <em>Install for me</em> chosen, tick the Archicad versions you want and click <em>Install</em>.':
        '<strong>Installer खोलें।</strong> यह computer पर हर Archicad और उसमें लगा Tapir दिखाता है। <em>Install for me</em> चुना रहने दें, जो Archicad versions चाहिए उन पर tick करें और <em>Install</em> पर click करें।',
    '<strong>Windows:</strong> <em>Install for me</em> needs no administrator rights. <em>Install for all users of this computer</em> puts the add-on into the Archicad folder under Program Files, which asks for them.':
        '<strong>Windows:</strong> <em>Install for me</em> के लिए administrator rights नहीं चाहिए। <em>Install for all users of this computer</em> add-on को Program Files में Archicad के folder में रखता है, इसलिए वह इन्हें माँगता है।',
    'What the installer looks like': 'Installer ऐसा दिखता है',
    // What to do with each code box
    'Save as CountWalls.py in Documents/Tapir/custom-scripts': 'Documents/Tapir/custom-scripts में CountWalls.py नाम से सहेजें',
    'Paste into claude_desktop_config.json': 'claude_desktop_config.json में पेस्ट करें',
    'Add to Documents/Tapir/config.json': 'Documents/Tapir/config.json में जोड़ें',
    'Save as version.py and run it with Python': 'version.py नाम से सहेजें और Python से चलाएँ'
});
