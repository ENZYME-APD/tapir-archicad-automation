(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    // The Python page (python/index.html)
    'Archicad Python scripting | Tapir':
        'Python में Archicad scripting | Tapir',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Python':
        '<a href="../">Tapir</a> / <a href="../docs/">दस्तावेज़</a> / Python',
    'Archicad in <em>Python.</em>':
        'Archicad, <em>Python में।</em>',
    '<a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> is Tapir\'s official Python client: a method for every Tapir and Archicad command, parameters checked before they are sent, and answers as Python objects. Start with one open project and a short script.':
        '<a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> Tapir का official Python client है: हर Tapir और Archicad कमांड के लिए एक method, भेजने से पहले जाँचे गए parameters, और Python objects के रूप में जवाब। एक खुले project और एक छोटी script से शुरू करें।',
    'Your first <em>script.</em>':
        'आपकी पहली <em>script।</em>',
    'Four steps, from an empty folder to a script you run from Archicad\'s Tapir palette.':
        'चार क़दम, एक ख़ाली folder से उस script तक जिसे आप Archicad की Tapir palette से चलाते हैं।',
    'Get ready':
        'तैयारी',
    'Install the Tapir Add-On, as <a href="../start/#install">Get started</a> shows, and <a href="https://docs.astral.sh/uv/getting-started/installation/">uv</a>, which runs Python scripts and installs what they need. The Tapir palette offers to install uv the first time it runs a Python script, so you may have it already.':
        'Tapir Add-On install करें, जैसा <a href="../start/#install">शुरू करें</a> में दिखाया गया है, और <a href="https://docs.astral.sh/uv/getting-started/installation/">uv</a> भी, जो Python scripts चलाता है और उनकी ज़रूरत की चीज़ें install करता है। Tapir palette पहली बार कोई Python script चलाते समय uv install करने की पेशकश करती है, इसलिए हो सकता है वह आपके पास पहले से हो।',
    'Then open a project in Archicad. For this first script, keep only one Archicad open.':
        'फिर Archicad में एक project खोलें। इस पहली script के लिए सिर्फ़ एक Archicad खुला रखें।',
    'Write the script':
        'Script लिखें',
    'Save this as <code>count_walls.py</code> in any folder. The first block tells uv which Python and packages the script needs; the second tells the Tapir palette that the script only reads.':
        'इसे किसी भी folder में <code>count_walls.py</code> के नाम से save करें। पहला block uv को बताता है कि script को कौन-सा Python और कौन-से packages चाहिए; दूसरा Tapir palette को बताता है कि script सिर्फ़ पढ़ती है।',
    '<code>api</code> is your client: <code>api.tapir</code> holds Tapir\'s commands and <code>api.official</code> Archicad\'s own. <code>get_elements_by_type</code> returns the identifiers of the walls, which <code>len</code> counts. The script changes nothing in the project.':
        '<code>api</code> आपका client है: <code>api.tapir</code> में Tapir के commands हैं और <code>api.official</code> में Archicad के अपने। <code>get_elements_by_type</code> walls की पहचान (identifiers) लौटाता है, जिन्हें <code>len</code> गिनता है। Script project में कुछ नहीं बदलती।',
    'Run it':
        'चलाएँ',
    'In a terminal, in the script\'s folder. The first run downloads the package; the numbers are your project\'s.':
        'Terminal में, script के folder में। पहली बार चलाने पर package download होता है; संख्याएँ आपके project की होंगी।',
    'To run it from Archicad, put the file in <code>Documents/Tapir/custom-scripts</code>, open <em>Tapir &gt; Tapir Palette</em>, choose <em>Reload scripts...</em> in its list, then choose the script and run it. The palette tells the script the port of its own Archicad and <code>UnifiedApi()</code> reads it, so the script works on the Archicad you started it from, even with several open.':
        'इसे Archicad से चलाने के लिए file को <code>Documents/Tapir/custom-scripts</code> में रखें, <em>Tapir &gt; Tapir Palette</em> खोलें, उसकी list में <em>Reload scripts...</em> चुनें, फिर script चुनकर चलाएँ। Palette script को अपने Archicad का port बताती है और <code>UnifiedApi()</code> उसे पढ़ता है, इसलिए script उसी Archicad पर काम करती है जिससे आपने उसे चलाया, चाहे कई खुले हों।',
    'Call any command':
        'कोई भी कमांड चलाएँ',
    'Every Tapir command is a method of <code>api.tapir</code>, named in snake_case and grouped by task: <a href="../archicad-addon/#GetSelectedElements"><code>GetSelectedElements</code></a> is <code>api.tapir.element.get_selected_elements()</code>, <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a> is <code>api.tapir.element_creation.create_walls()</code>. Your editor\'s completion lists the groups, the methods and their parameters, and the <a href="https://szamosimate.github.io/multiconn_archicad/reference/commands/">command catalogue</a> lists them all. Add these lines to the script to print the selection and the project\'s name:':
        'हर Tapir कमांड <code>api.tapir</code> का एक method है, जिसका नाम snake_case में है और जो काम के हिसाब से group में है: <a href="../archicad-addon/#GetSelectedElements"><code>GetSelectedElements</code></a> है <code>api.tapir.element.get_selected_elements()</code>, <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a> है <code>api.tapir.element_creation.create_walls()</code>। आपके editor की completion groups, methods और उनके parameters दिखाती है, और <a href="https://szamosimate.github.io/multiconn_archicad/reference/commands/">command catalogue</a> सबकी list देता है। Selection और project का नाम print करने के लिए ये lines script में जोड़ें:',
    'A command the client does not know yet can still be sent as plain JSON: <code>CoreCommands().post_tapir_command("GetProjectInfo")</code> returns its answer as a dictionary.':
        'जिस कमांड को client अभी नहीं जानता, उसे भी plain JSON के रूप में भेजा जा सकता है: <code>CoreCommands().post_tapir_command("GetProjectInfo")</code> उसका जवाब dictionary के रूप में लौटाता है।',
    'Good to know':
        'जानने लायक़',
    '<b>Target</b><strong>Which Archicad</strong><span>Without a port, <code>UnifiedApi()</code> uses the first Archicad it finds on ports 19723 to 19743, not the window in front. Give one with <code>UnifiedApi(port=19724)</code>, but not in a script for the palette, which passes its own.</span>':
        '<b>लक्ष्य</b><strong>कौन-सा Archicad</strong><span>Port के बिना <code>UnifiedApi()</code> ports 19723 से 19743 पर मिलने वाला पहला Archicad लेता है, सामने वाली window नहीं। <code>UnifiedApi(port=19724)</code> से port दें, लेकिन palette वाली script में नहीं, क्योंकि palette अपना port ख़ुद देती है।</span>',
    '<b>Errors</b><strong>If it fails</strong><span><code>APIConnectionError</code> means no Archicad answered: open a project, and check the port. If <code>uv</code> is not recognized, install it and open a new terminal.</span>':
        '<b>Errors</b><strong>अगर न चले</strong><span><code>APIConnectionError</code> का मतलब है कि किसी Archicad ने जवाब नहीं दिया: एक project खोलें और port जाँचें। अगर <code>uv</code> पहचाना नहीं जाता, तो उसे install करें और नया terminal खोलें।</span>',
    '<b>Projects</b><strong>Several Archicads</strong><span>To find, choose or switch projects, add multiconn_archicad\'s <a href="https://szamosimate.github.io/multiconn_archicad/connection-management/discovery-and-selection/">connection management</a> when your tool needs it.</span>':
        '<b>Projects</b><strong>कई Archicad</strong><span>Projects ढूँढने, चुनने या बदलने के लिए, जब आपके tool को ज़रूरत हो, multiconn_archicad का <a href="https://szamosimate.github.io/multiconn_archicad/connection-management/discovery-and-selection/">connection management</a> जोड़ें।</span>',
    'Next step':
        'अगला क़दम',
    'Documentation':
        'Documentation',
    'The multiconn_archicad docs':
        'multiconn_archicad का documentation',
    'Element queries, properties, errors, several projects and whole applications, by the package\'s author.':
        'Element queries, properties, errors, कई projects और पूरे applications, package के लेखक की ओर से।',
    'Read the documentation':
        'Documentation पढ़ें',
    'Tutorial':
        'Tutorial',
    'Without a package':
        'बिना package के',
    'The same start with Tapir\'s own <span class="mono">aclib</span> helper and Python\'s standard library.':
        'वही शुरुआत Tapir के अपने helper <span class="mono">aclib</span> और Python की standard library के साथ।',
    'Read the tutorial':
        'ट्यूटोरियल पढ़ें',
    'Reference':
        'Reference',
    'Every command':
        'हर कमांड',
    'Each Tapir command with its parameters, its answer and an example.':
        'हर Tapir कमांड, उसके parameters, उसके जवाब और एक उदाहरण के साथ।',
    'Open the reference':
        'संदर्भ खोलें',
    'Script Archicad in Python with multiconn_archicad, Tapir\'s official Python client: install it, count the walls of the open project, and run the script from the Tapir palette.':
        'multiconn_archicad, Tapir के official Python client, से Python में Archicad script करें: install करें, खुले project की walls गिनें और script को Tapir palette से चलाएँ।'
});
