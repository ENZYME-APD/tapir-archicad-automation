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
    'Three steps, from an empty folder to a script you run from Archicad\'s Tapir palette. For everything after it, read <a href="https://szamosimate.github.io/multiconn_archicad/">multiconn_archicad\'s documentation</a>.':
        'तीन क़दम, एक ख़ाली folder से उस script तक जिसे आप Archicad की Tapir palette से चलाते हैं। इसके आगे की हर चीज़ के लिए <a href="https://szamosimate.github.io/multiconn_archicad/">multiconn_archicad का documentation</a> पढ़ें।',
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
    'Next step':
        'अगला क़दम',
    'Documentation':
        'Documentation',
    'The multiconn_archicad docs':
        'multiconn_archicad का documentation',
    'Every command, element queries, properties, errors, several projects and whole applications, by the package\'s author.':
        'हर कमांड, element queries, properties, errors, कई projects और पूरे applications, package के लेखक की ओर से।',
    'Read the documentation':
        'Documentation पढ़ें',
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
