/* हिन्दी: the Docs page (docs/index.html). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad automation docs | Tapir': 'Archicad automation दस्तावेज़ | Tapir',
    '<a href="../">Tapir</a> / Docs': '<a href="../">Tapir</a> / दस्तावेज़',

    // References
    'Tapir commands': 'Tapir कमांड',
    'Search by name, filter by the version a command came in, and open any command for its input and output schema and a Python example.':
        'नाम से खोजें, जिस संस्करण में कमांड आया उससे filter करें, और किसी भी कमांड को खोलकर उसका input और output schema और एक Python उदाहरण देखें।',
    'Open the reference': 'संदर्भ खोलें',

    // How it works
    'How it <em>works.</em>': 'यह कैसे <em>काम करता है।</em>',
    'Tapir is an Archicad add-on that turns native API functions into a stateless JSON server on port 19723. Anything that can send an HTTP request can drive Archicad.':
        'Tapir एक Archicad add-on है जो native API functions को port 19723 पर एक stateless JSON server में बदल देता है। जो कुछ भी HTTP request भेज सकता है, वह Archicad को चला सकता है।',

    // Anatomy of a call
    'Anatomy of a call': 'एक call की बनावट',
    'Every Tapir command is sent the same way; only <code>commandName</code> and <code>addOnCommandParameters</code> change. <a href="../start/#python">Your first Python script</a>':
        'हर Tapir कमांड एक ही तरीके से भेजा जाता है; सिर्फ़ <code>commandName</code> और <code>addOnCommandParameters</code> बदलते हैं। <a href="../start/#python">आपकी पहली Python script</a>',

    'Get started': 'शुरू करें',

    // The page head, Learn, References, Coverage and limits, Next step
    'The <em>docs.</em>': '<em>दस्तावेज़।</em>',
    'Guides to learn Tapir, references to look things up, and what Tapir covers of the Archicad API.':
        'Tapir सीखने के लिए गाइड, कुछ ढूँढने के लिए reference, और Tapir Archicad API का कितना हिस्सा कवर करता है।',
    'Learn it <em>step by step.</em>': '<em>कदम-दर-कदम</em> सीखें।',
    'New to Tapir? Each guide goes from installing to a result in Archicad.':
        'Tapir में नए हैं? हर गाइड इंस्टॉल करने से लेकर Archicad में नतीजे तक ले जाती है।',
    'No programming': 'बिना programming',
    'From download to your first script in about ten minutes.': 'डाउनलोड से पहली script तक, लगभग दस मिनट में।',
    'Install Tapir': 'Tapir इंस्टॉल करें',
    'Run your first script': 'अपनी पहली script चलाएँ',
    'Connect an AI assistant': 'AI assistant जोड़ें',
    'Add more scripts': 'और scripts जोड़ें',
    'Write a script of your own': 'अपनी ख़ुद की script लिखें',
    'One task each': 'हर एक में एक काम',
    'A whole task in Archicad, from start to finish, with the script that does it.':
        'Archicad में एक पूरा काम, शुरू से आख़िर तक, उसे करने वाली script के साथ।',
    'Export properties to Excel': 'Properties को Excel में export करें',
    'Connect Grasshopper to Archicad': 'Grasshopper को Archicad से जोड़ें',
    'Batch rename views': 'Views का नाम एक साथ बदलें',
    'Number doors and windows by room': 'कमरे के हिसाब से दरवाज़ों और खिड़कियों को नंबर दें',
    'Your first Python script': 'आपकी पहली Python script',
    'The videos': 'वीडियो',
    'Visual scripting': 'Visual scripting',
    'Read, change and create Archicad elements from Rhino, without writing code.':
        'Rhino से Archicad elements पढ़ें, बदलें और बनाएँ, बिना code लिखे।',
    'Install the plugin': 'Plugin इंस्टॉल करें',
    'One component per Archicad tool': 'हर Archicad tool के लिए एक component',
    'A first definition: one wall': 'पहली definition: एक दीवार',
    'Every component and its inputs': 'हर component और उसके inputs',
    'Plain words': 'आसान शब्दों में',
    'Let an AI assistant read and change your model, or write a script for you.':
        'AI assistant को अपना मॉडल पढ़ने और बदलने दें, या अपने लिए script लिखने दें।',
    'Connect Claude, Codex or Antigravity': 'Claude, Codex या Antigravity जोड़ें',
    'Other AI apps and local models': 'दूसरे AI apps और local models',
    'A first prompt': 'पहला prompt',
    'Let an AI write a script': 'AI से script लिखवाएँ',
    'References': 'Reference',
    'Look it <em>up.</em>': '<em>ढूँढें।</em>',
    'When you know what you want to do: the names, the parameters and an example.':
        'जब आप जानते हैं कि क्या करना है: नाम, parameters और एक उदाहरण।',
    'Elements': 'Elements',
    'Views, layouts and the Navigator': 'Views, layouts और Navigator',
    'Attributes': 'Attributes',
    'Properties': 'Properties',
    'Classifications': 'Classifications',
    'IFC': 'IFC',
    'All commands': 'सभी कमांड',
    'Every component of the plugin with its inputs, outputs and the Tapir commands it calls, and the JSON keys of the tool components.':
        'Plugin का हर component, उसके inputs, outputs और वे Tapir कमांड जिन्हें वह चलाता है, और tool components की JSON keys।',
    'Python': 'Python',
    'The Python client': 'Python client',
    '<span class="mono">multiconn_archicad</span> is Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers.':
        '<span class="mono">multiconn_archicad</span> Tapir का आधिकारिक Python client है: हर Tapir और आधिकारिक कमांड के लिए एक method, भेजने से पहले जाँचे गए parameters, और typed जवाब।',
    'Its getting started page': 'इसका getting started पेज',
    'Its documentation': 'इसके दस्तावेज़',
    'On PyPI': 'PyPI पर',
    'For AI tools': 'AI tools के लिए',
    'Docs for machines': 'मशीनों के लिए दस्तावेज़',
    'Every command with its schemas and example, in files an AI assistant or a script can read.':
        'हर कमांड अपने schemas और उदाहरण के साथ, ऐसी files में जिन्हें AI assistant या script पढ़ सके।',
    'Coverage and limits': 'कवरेज और सीमाएँ',
    'What it <em>covers.</em>': 'यह क्या <em>कवर करता है।</em>',
    'Four pages that answer whether Tapir reaches something, each kept up to date from the code.':
        'चार पेज जो बताते हैं कि Tapir किसी चीज़ तक पहुँचता है या नहीं, हर एक code से अपडेट रहता है।',
    'Where to check': 'कहाँ देखें',
    'Your question': 'आपका सवाल',
    'Where to look': 'कहाँ देखें',
    'Can the Archicad API do it at all?': 'क्या Archicad API यह कर सकता है?',
    '<a href="../limits/">API limits</a>: what people ask for that the Archicad API does not offer, with what to do instead.':
        '<a href="../limits/">API सीमाएँ</a>: लोग जो माँगते हैं पर Archicad API नहीं देता, और उसकी जगह क्या करें।',
    'Does Tapir use this function of the Archicad API?': 'क्या Tapir Archicad API का यह function इस्तेमाल करता है?',
    '<a href="../api-coverage/">API coverage</a>: every function of the API and whether Tapir uses it, is working on it or skipped it, updated several times a day.':
        '<a href="../api-coverage/">API कवरेज</a>: API का हर function और क्या Tapir उसे इस्तेमाल करता है, उस पर काम चल रहा है या छोड़ दिया गया, दिन में कई बार अपडेट।',
    'Can a command change this setting of an element?': 'क्या कोई कमांड element की यह setting बदल सकता है?',
    '<a href="../field-coverage/">Field coverage</a>: the settings of each element type, and which a command has a key for.':
        '<a href="../field-coverage/">Field कवरेज</a>: हर element type की settings, और किनके लिए किसी कमांड में key है।',
    'Is there a Grasshopper component for this command?': 'क्या इस कमांड के लिए Grasshopper component है?',
    '<a href="../gh-coverage/">Grasshopper coverage</a>: which commands have a component, and which inputs each component still lacks.':
        '<a href="../gh-coverage/">Grasshopper कवरेज</a>: किन कमांड का component है, और हर component में अभी कौन से inputs नहीं हैं।',
    'Next step': 'अगला क़दम',
    'Stuck?': 'कहीं अटक गए?',
    'Ask on Discord': 'Discord पर पूछें',
    'Architects, developers and the maintainers answer there. Or open an issue on GitHub.':
        'वहाँ आर्किटेक्ट्स, डेवलपर्स और maintainers जवाब देते हैं। या GitHub पर एक issue खोलें।',
    'Join Discord': 'Discord से जुड़ें',
    'Open an issue': 'Issue खोलें',
    'Tapir\'s documentation: guides and tutorials, every JSON command, the Grasshopper components, the Python client, what Tapir covers of the Archicad API, and how a call to Tapir works.':
        'Tapir के दस्तावेज़: गाइड और tutorials, हर JSON कमांड, Grasshopper components, Python client, Tapir Archicad API का कितना कवर करता है, और Tapir को call कैसे काम करता है।',
    // What to do with each code box
    'What a script sends': 'script क्या भेजता है',
    'What Archicad answers': 'Archicad क्या जवाब देता है',
    'Coming from Dynamo?': 'Dynamo से आ रहे हैं?',
    'Looking for macros?': 'Macros ढूँढ रहे हैं?',
    // links between the pages (website link map)
    'When Tapir does not load': 'जब Tapir load न हो',
    'Looking for a page of this website? <a href="../pager/">Pager</a> shows every page, and the pages that lead to it.': 'इस website का कोई पेज ढूँढ रहे हैं? <a href="../pager/">Pager</a> हर पेज और उस तक ले जाने वाले पेज दिखाता है।',
    // How Tapir works
    'Want to see how the pieces fit together, or work on Tapir itself? <a href="../how-it-works/">How Tapir works</a> draws them on one page, with a map of the code.':
        'देखना चाहते हैं कि हिस्से आपस में कैसे जुड़ते हैं, या ख़ुद Tapir पर काम करना चाहते हैं? <a href="../how-it-works/">Tapir कैसे काम करता है</a> उन्हें एक पेज पर, code के नक्शे के साथ, दिखाता है।'
});
