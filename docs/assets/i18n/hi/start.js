/* हिन्दी: the Get started page (start/index.html). See ../README.md.
   The menu, palette and button names of Archicad and Tapir stay English, as the add-on shows them. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Automate Archicad with Python – get started | Tapir': 'Python से Archicad automate करें – शुरुआत करें | Tapir',
    'Install Tapir, run a script from the Tapir palette in Archicad, add more scripts, write a first Python script and install the Grasshopper plugin.':
        'Tapir इंस्टॉल करें, Archicad में Tapir palette से एक script चलाएँ, और scripts जोड़ें, पहली Python script लिखें और Grasshopper plugin इंस्टॉल करें।',
    '<a href="../">Tapir</a> / Get started': '<a href="../">Tapir</a> / शुरू करें',
    'Get <em>started.</em>': '<em>शुरू</em> करें।',
    'From download to your first script in about ten minutes. Steps 1 to 4 need no programming.':
        'डाउनलोड से आपकी पहली script तक, लगभग दस मिनट में। चरण 1 से 4 के लिए programming नहीं चाहिए।',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tutorials</strong> Prefer watching? The <a href="../tutorials/">Tapir video tutorials</a> walk through installing Tapir and using it. Written tutorials, step by step: <a href="../tutorials/export-properties-to-excel/">properties to Excel</a>, <a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>, <a href="../tutorials/batch-rename-views/">renaming views</a>, <a href="../tutorials/number-doors-and-windows-by-zone/">numbering doors and windows</a> and <a href="../tutorials/first-python-script/">your first Python script</a>.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> ट्यूटोरियल</strong> देखकर सीखना पसंद है? <a href="../tutorials/">Tapir के वीडियो ट्यूटोरियल</a> Tapir को इंस्टॉल करना और इस्तेमाल करना दिखाते हैं (अंग्रेज़ी में)। लिखित ट्यूटोरियल (अंग्रेज़ी में), step by step: <a href="../tutorials/export-properties-to-excel/">properties को Excel में</a>, <a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>, <a href="../tutorials/batch-rename-views/">views का नाम बदलना</a>, <a href="../tutorials/number-doors-and-windows-by-zone/">doors और windows को number देना</a> और <a href="../tutorials/first-python-script/">आपकी पहली Python script</a>।',
    'Steps': 'चरण',

    // 1. Install
    'Install Tapir': 'Tapir इंस्टॉल करें',
    '<strong>With the installer (recommended).</strong> It finds every Archicad version on the computer and installs the matching add-on into each, so Archicad loads it on its next start.':
        '<strong>Installer से (सुझाया गया तरीका)।</strong> यह कंप्यूटर पर हर Archicad संस्करण ढूँढता है और हर एक में उससे मेल खाता add-on इंस्टॉल करता है, ताकि Archicad अगली बार शुरू होने पर उसे load कर ले।',
    'Download <span class="os">Windows</span>': 'डाउनलोड <span class="os">Windows</span>',
    'Download <span class="os">macOS</span>': 'डाउनलोड <span class="os">macOS</span>',
    '<strong>Windows:</strong> the installer asks for administrator rights, because it copies the add-on into the Archicad folder under Program Files.':
        '<strong>Windows:</strong> installer administrator अधिकार माँगता है, क्योंकि वह add-on को Program Files के अंदर Archicad folder में कॉपी करता है।',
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
    'Tapir adds a <em>Tapir</em> menu to Archicad. Choose <em>Tapir Palette</em> from it, pick a script in the palette\'s list and click <em>Run Script</em>. The built-in scripts are there from the start: try <em>ProjectHealthCheck</em>, which lists elements without an ID, zones with the same number, unclassified elements and more. It only reads the model.':
        'Tapir, Archicad में एक <em>Tapir</em> menu जोड़ता है। उसमें से <em>Tapir Palette</em> चुनें, palette की सूची में एक script चुनें और <em>Run Script</em> पर क्लिक करें। Built-in scripts शुरू से मौजूद हैं: <em>ProjectHealthCheck</em> आज़माएँ, जो बिना ID वाले elements, एक ही नंबर वाले zones, अवर्गीकृत elements और बहुत कुछ की सूची बनाती है। यह मॉडल को सिर्फ़ पढ़ती है।',
    'Tapir runs the scripts with <a href="https://docs.astral.sh/uv/">uv</a>, which brings the Python and the packages each script needs. If uv is not installed yet, Tapir offers to install it the first time you run a script.':
        'Tapir scripts को <a href="https://docs.astral.sh/uv/">uv</a> से चलाता है, जो हर script के लिए ज़रूरी Python और packages ले आता है। अगर uv अभी इंस्टॉल नहीं है, तो पहली बार script चलाने पर Tapir उसे इंस्टॉल करने का विकल्प देता है।',
    '<em>Manage Shortcuts</em> on the palette puts up to six scripts in the Tapir menu, as <em>Run Script Shortcut 1</em> to <em>6</em>.':
        'Palette पर <em>Manage Shortcuts</em> से छह तक scripts Tapir menu में <em>Run Script Shortcut 1</em> से <em>6</em> के रूप में रखी जा सकती हैं।',

    // 3. An AI assistant
    'Connect an AI assistant': 'AI assistant जोड़ें',
    'Claude, Antigravity, Codex or a local model in LM Studio or Ollama can read and change your project through Tapir while you chat: you ask in plain words, and it sends the Tapir commands. It connects through the Tapir MCP server, which runs with uv, the tool from step 2: run a script once first, so that uv is installed.':
        'Claude, Antigravity, Codex, या LM Studio या Ollama में कोई local model, आपके chat करते समय Tapir के ज़रिए आपका project पढ़ और बदल सकता है: आप सीधे शब्दों में पूछते हैं, और assistant Tapir के कमांड भेजता है। यह Tapir MCP सर्वर से जुड़ता है, जो चरण 2 वाले tool uv से चलता है: पहले एक बार कोई script चलाएँ, ताकि uv install हो जाए।',
    'For <strong>Claude Desktop</strong>: open <em>Settings &gt; Developer</em>, click <em>Edit Config</em>, paste this into <span class="mono">claude_desktop_config.json</span> and save. Then quit Claude completely (closing its window is not enough) and open it again.':
        '<strong>Claude Desktop</strong> के लिए: <em>Settings &gt; Developer</em> खोलें, <em>Edit Config</em> पर click करें, इसे <span class="mono">claude_desktop_config.json</span> में paste करके save करें। फिर Claude को पूरी तरह बंद करके दोबारा खोलें (सिर्फ़ window बंद करना काफ़ी नहीं है)।',
    'With a project open in Archicad, ask it: "What Archicad projects do I have open?" An AI assistant can change the model too, so try changes on a copy of your project first.':
        'Archicad में project खुला रखकर पूछें: "मेरे कौन-से Archicad projects खुले हैं?" AI assistant model भी बदल सकता है, इसलिए बदलाव पहले अपने project की copy पर आज़माएँ।',
    '<a href="../ai/#mcp-servers">The full setup for Claude, Antigravity, Codex and local models, and what to do when it does not work</a>':
        '<a href="../ai/#mcp-servers">Claude, Antigravity, Codex और local models का पूरा setup, और काम न करे तो क्या करें</a>',

    // 4. More scripts
    'Add more scripts': 'और scripts जोड़ें',
    'The <a href="../scripts/">Scripts</a> page collects scripts shared by the community, each one reviewed before it is listed. The Tapir palette is getting a window to find and install them in one click.':
        '<a href="../scripts/">Scripts</a> पेज पर समुदाय द्वारा शेयर की गई scripts हैं, हर एक सूची में आने से पहले जाँची जाती है। Tapir palette में जल्द ही एक window आएगी जिससे इन्हें एक क्लिक में ढूँढकर इंस्टॉल किया जा सकेगा।',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Until then</strong> If your palette has no such window yet, add a script by hand, as below.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> तब तक</strong> अगर आपके palette में अभी ऐसी window नहीं है, तो नीचे बताए अनुसार script ख़ुद जोड़ें।',
    'Download the scripts you want into a folder, then tell Tapir about that folder in its configuration file, <code>Documents/Tapir/config.json</code> in your user folder (Tapir writes it the first time it runs). Add the folder to its <code>localFolders</code> list, keeping the rest of the file as it is:':
        'अपनी चाही scripts एक folder में डाउनलोड करें, फिर Tapir की configuration फ़ाइल में उस folder का नाम दें, जो आपके user folder में <code>Documents/Tapir/config.json</code> है (Tapir इसे पहली बार चलने पर लिखता है)। Folder को उसकी <code>localFolders</code> सूची में जोड़ें, और फ़ाइल का बाक़ी हिस्सा जैसा है वैसा ही रहने दें:',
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
    'Archicad answers JSON commands on <code>http://127.0.0.1:19723</code> while a project is open (with several Archicads open, the next ones use 19724, 19725 and so on). Tapir\'s commands are called through Archicad\'s <code>API.ExecuteAddOnCommand</code> command, in the <code>TapirCommand</code> namespace. Python\'s standard library is enough; there are no packages to install.':
        'प्रोजेक्ट खुला रहने तक Archicad <code>http://127.0.0.1:19723</code> पर JSON कमांड का जवाब देता है (कई Archicad खुले हों तो अगले वाले 19724, 19725 इत्यादि इस्तेमाल करते हैं)। Tapir के कमांड Archicad के <code>API.ExecuteAddOnCommand</code> कमांड से, <code>TapirCommand</code> namespace में, बुलाए जाते हैं। Python की standard library काफ़ी है; कोई package इंस्टॉल नहीं करना है।',
    'Graphisoft\'s <a href="https://pypi.org/project/archicad/"><code>archicad</code> package</a> sends the same commands and finds the port by itself, if you prefer it. Put your script in a <a href="#marketplace">local folder</a> to run it from the Tapir palette.':
        'चाहें तो Graphisoft का <a href="https://pypi.org/project/archicad/"><code>archicad</code> पैकेज</a> भी यही कमांड भेजता है और port ख़ुद ढूँढ लेता है। अपनी script को Tapir palette से चलाने के लिए उसे एक <a href="#marketplace">लोकल फ़ोल्डर</a> में रखें।',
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

    // The official Python client for Tapir (multiconn_archicad)
    'For bigger scripts, use <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>, Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers. Start with its <a href="https://szamosimate.github.io/multiconn_archicad/getting-started/quickstart/">getting started page</a>: a short script that counts the walls of the open project. The <a href="../tutorials/first-python-script/">first Python script tutorial</a> runs it from the Tapir palette.':
        'बड़ी scripts के लिए <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> इस्तेमाल करें, जो Tapir का official Python client है: हर Tapir और official कमांड के लिए एक method, भेजने से पहले जाँचे गए parameters, और typed जवाब। इसके <a href="https://szamosimate.github.io/multiconn_archicad/getting-started/quickstart/">getting started पेज</a> से शुरू करें: एक छोटी script जो खुले project की walls गिनती है। <a href="../tutorials/first-python-script/">पहली Python script वाला tutorial</a> इसे Tapir palette से चलाता है।'
});
