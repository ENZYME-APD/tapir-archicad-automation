/* हिन्दी: the heads, headings and introductions of the reference pages (archicad-addon/, api-coverage/,
   gh-coverage/), which stay mostly English (data-i18n-partial). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    // The command reference (archicad-addon/)
    'Archicad JSON API commands reference | Tapir': 'Archicad JSON API कमांड संदर्भ | Tapir',
    'Every JSON command the Tapir add-on adds to Archicad, with its parameters, its response and a Python example, and how to call one from Python.':
        'Tapir add-on, Archicad में जो JSON कमांड जोड़ता है, उनमें से हर एक, उसके parameters, उसके response और एक Python उदाहरण के साथ, और Python से कोई कमांड call कैसे करें।',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Commands': '<a href="../">Tapir</a> / <a href="../docs/">दस्तावेज़</a> / कमांड',
    'Tapir <em>commands.</em>': 'Tapir <em>कमांड।</em>',
    'The JSON commands the Tapir add-on registers in Archicad, in the <code>TapirCommand</code> namespace, next to Graphisoft\'s official commands. Each command shows its parameters, its response and an example.':
        'वे JSON कमांड जो Tapir add-on, Archicad में <code>TapirCommand</code> namespace में, Graphisoft के official कमांड के साथ register करता है। हर कमांड अपने parameters, अपना response और एक उदाहरण दिखाता है।',
    'New to Tapir? <a href="../start/">Get started</a> shows how to install it and run a first script. Looking for something no command does? <a href="../limits/">What the Archicad API can\'t do</a> lists what Graphisoft\'s API does not offer, with what to do instead.':
        'Tapir में नए हैं? <a href="../start/">शुरू करें</a> में बताया गया है कि इसे install कैसे करें और पहली script कैसे चलाएँ। कुछ ऐसा ढूँढ रहे हैं जो कोई command नहीं करता? <a href="../limits/">Archicad API क्या नहीं कर सकता</a> बताता है कि Graphisoft का API क्या नहीं देता, और उसकी जगह क्या करें।',
    'Calling a <em>command.</em>': 'कमांड <em>call करना।</em>',
    'Archicad answers JSON commands on <code>http://127.0.0.1:19723</code> while a project is open (the next Archicads opened use 19724, 19725 and so on). A Tapir command is sent through Archicad\'s <code>API.ExecuteAddOnCommand</code> command.':
        'जब तक कोई project खुला है, Archicad <code>http://127.0.0.1:19723</code> पर JSON कमांड का जवाब देता है (बाद में खोले गए Archicad 19724, 19725 आदि इस्तेमाल करते हैं)। Tapir कमांड, Archicad के <code>API.ExecuteAddOnCommand</code> कमांड के ज़रिए भेजा जाता है।',
    'Python standard library': 'Python standard library',
    'Graphisoft\'s <a href="https://pypi.org/project/archicad/"><code>archicad</code> package</a>':
        'Graphisoft का <a href="https://pypi.org/project/archicad/"><code>archicad</code> package</a>',
    'The examples of the commands below use <code>aclib</code>, the small helper in <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Examples">archicad-addon/Examples</a> that sends commands the same way as the standard-library script.':
        'नीचे के कमांड के उदाहरण <code>aclib</code> इस्तेमाल करते हैं, जो <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Examples">archicad-addon/Examples</a> में एक छोटा helper है और कमांड उसी तरह भेजता है जैसे standard library वाली script।',
    'All <em>commands.</em>': 'सभी <em>कमांड।</em>',

    // The two coverage pages
    'Coverage at a <em>glance.</em>': 'Coverage एक <em>नज़र में।</em>',
    'By group': 'Group के अनुसार',
    'The whole <em>checklist.</em>': 'पूरी <em>checklist।</em>',

    // The Archicad API coverage (api-coverage/)
    'Archicad API coverage checklist | Tapir': 'Archicad API कवरेज checklist | Tapir',
    'Which parts of Graphisoft\'s Archicad API the Tapir add-on uses, item by item, kept up to date from every issue, pull request and push to the repository.':
        'Tapir add-on, Graphisoft के Archicad API के कौन-से हिस्से इस्तेमाल करता है, एक-एक item करके, repository के हर issue, pull request और push के साथ अपडेट।',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / API coverage': '<a href="../">Tapir</a> / <a href="../docs/">दस्तावेज़</a> / API कवरेज',
    'Archicad API <em>coverage.</em>': 'Archicad API <em>कवरेज।</em>',
    'What Tapir covers of Graphisoft\'s Archicad API, item by item.': 'Tapir, Graphisoft के Archicad API का क्या-क्या cover करता है, एक-एक item करके।',
    'Which parts of the Archicad API (<span id="archicad-range">every supported Archicad version</span>: C functions with their older names and command ids, and the C++ API) the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> uses, updated several times a day and on every release. See also the <a href="../archicad-addon/">command reference</a>.':
        '<a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a>, Archicad API (<span id="archicad-range">हर supported Archicad version</span>: C functions अपने पुराने नामों और command ids के साथ, और C++ API) के कौन-से हिस्से इस्तेमाल करता है। दिन में कई बार और हर release पर अपडेट होता है। <a href="../archicad-addon/">कमांड संदर्भ</a> भी देखें।',
    'By part of the API': 'API के हिस्से के अनुसार',

    // The Grasshopper coverage (gh-coverage/)
    'Grasshopper coverage of the Tapir commands | Tapir': 'Tapir कमांड का Grasshopper कवरेज | Tapir',
    'Which Tapir commands for Archicad the components of the Tapir Grasshopper plugin call, and whether they cover each command\'s parameters or still miss some.':
        'Tapir Grasshopper plugin के components, Archicad के लिए कौन-से Tapir कमांड call करते हैं, और क्या वे हर कमांड के parameters cover करते हैं या अभी कुछ छूट जाते हैं।',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Grasshopper coverage': '<a href="../">Tapir</a> / <a href="../docs/">दस्तावेज़</a> / Grasshopper कवरेज',
    'Grasshopper <em>coverage.</em>': 'Grasshopper <em>कवरेज।</em>',
    'Which Tapir commands the Grasshopper components call, and the parameters they still miss.':
        'Grasshopper components कौन-से Tapir कमांड call करते हैं, और कौन-से parameters अभी बाकी हैं।',
    'Which JSON commands of the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> a component of the Tapir Grasshopper plugin calls, and whether its components cover the command\'s parameters, updated several times a day and on every release. This is a static check of the plugin\'s code: it shows which parameters the components name, not that each one works. See also the <a href="../archicad-addon/">command reference</a> and the <a href="../api-coverage/">Archicad API coverage</a>.':
        'Tapir Grasshopper plugin का कोई component <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> के कौन-से JSON कमांड call करता है, और क्या उसके components कमांड के parameters cover करते हैं। दिन में कई बार और हर release पर अपडेट होता है। यह plugin के code की static जाँच है: यह दिखाती है कि components कौन-से parameters लेते हैं, यह नहीं कि हर एक काम करता है। <a href="../archicad-addon/">कमांड संदर्भ</a> और <a href="../api-coverage/">Archicad API कवरेज</a> भी देखें।',
    'Parameters of the used commands': 'इस्तेमाल हुए कमांड के parameters',

    // The field coverage (field-coverage/), and its block on the API coverage page
    'Field coverage of the Archicad element types | Tapir':
        'Archicad element types की field कवरेज | Tapir',
    'Which settings of every Archicad element type a Tapir command has a key of its own for, and which a script can reach only through GetElementFields and SetElementFields.':
        'हर Archicad element type की किन settings के लिए Tapir कमांड में अपनी key है, और किन तक script सिर्फ़ GetElementFields और SetElementFields से पहुँच सकती है।',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Field coverage':
        '<a href="../">Tapir</a> / <a href="../docs/">दस्तावेज़</a> / Field कवरेज',
    'Field <em>coverage.</em>':
        'Field <em>कवरेज।</em>',
    'Which settings of each Archicad element type a Tapir command has a key for, and which a script reaches only through the generic field commands.':
        'हर Archicad element type की किन settings के लिए Tapir कमांड में key है, और किन तक script सिर्फ़ generic field कमांड से पहुँचती है।',
    'Every field of every element type of the Archicad API (<code>API_WallType.thickness</code>, <code>API_RoofType.shellBase.topMat</code>, …), and whether code of the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> writes or reads it by name, so that a command most likely has a key of its own for it. The rest a script reaches only through <a href="../archicad-addon/#GetElementFields"><code>GetElementFields</code></a> and <a href="../archicad-addon/#SetElementFields"><code>SetElementFields</code></a>, on Archicad 29 and 30. This is a static estimate from the code, updated with every push to main, not a test: "key, written" means some code writes the field by name, not that the command applies the value. A command can still answer success and leave the value as it was (#3054), so 100 % here means "has a key", not "takes effect". The <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Test/FieldAudit">field round trip audit</a> measures that in a running Archicad. See also the <a href="../archicad-addon/">command reference</a> and the <a href="../api-coverage/">Archicad API coverage</a>.':
        'Archicad API के हर element type का हर field (<code>API_WallType.thickness</code>, <code>API_RoofType.shellBase.topMat</code>, …), और क्या <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> का code उसे नाम से लिखता या पढ़ता है, यानी किसी कमांड में उसकी अपनी key होने की पूरी संभावना है। बाकी fields तक script सिर्फ़ <a href="../archicad-addon/#GetElementFields"><code>GetElementFields</code></a> और <a href="../archicad-addon/#SetElementFields"><code>SetElementFields</code></a> से पहुँचती है, Archicad 29 और 30 में। यह code से किया गया static अनुमान है, main पर हर push के साथ अपडेट होता है, कोई test नहीं: "key, written" का मतलब है कि कोई code उस field को नाम से लिखता है, यह नहीं कि कमांड वह value लागू करता है। कोई कमांड फिर भी success लौटा सकता है और value को वैसा ही छोड़ सकता है (#3054), इसलिए यहाँ 100 % का मतलब "key है" है, "असर होता है" नहीं। <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Test/FieldAudit">field round trip audit</a> इसे चलते हुए Archicad में मापता है। <a href="../archicad-addon/">कमांड reference</a> और <a href="../api-coverage/">Archicad API कवरेज</a> भी देखें।',
    'By element type':
        'Element type के अनुसार',
    'Element settings':
        'Element की settings',
    'A call such as <code>ACAPI_Element_Change</code> counts as one used item above, though a command may write only some of an element\'s settings with it. The <a href="../field-coverage/">field coverage</a> lists every setting of every element type, and whether a command has a key of its own for it.':
        '<code>ACAPI_Element_Change</code> जैसी call ऊपर एक used item गिनी जाती है, हालाँकि कोई कमांड इससे element की कुछ ही settings लिख सकता है। <a href="../field-coverage/">Field कवरेज</a> में हर element type की हर setting है, और यह कि किसी कमांड में उसकी अपनी key है या नहीं।',
    // Links to How Tapir works (dev/), the page for developers
    'Want to add a command yourself? <a href="../dev/#add">How Tapir works</a> shows where the add-on\'s code lives and what a new command needs.':
        'खुद एक command जोड़ना चाहते हैं? <a href="../dev/#add">Tapir कैसे काम करता है</a> बताता है कि add-on का code कहाँ है और नए command को क्या चाहिए।',
    'An item no command uses yet is work you can take on: <a href="../dev/#add">How Tapir works</a> shows where the add-on\'s code lives and how a command is added.':
        'जिस item को अभी कोई command इस्तेमाल नहीं करता, वह काम आप उठा सकते हैं: <a href="../dev/#add">Tapir कैसे काम करता है</a> बताता है कि add-on का code कहाँ है और command कैसे जोड़ा जाता है।',
    'A field without a key of its own is work you can take on: <a href="../dev/#find-addon">How Tapir works</a> shows where the add-on\'s code lives and how to build it.':
        'जिस field की अपनी key नहीं है, वह काम आप उठा सकते हैं: <a href="../dev/#find-addon">Tapir कैसे काम करता है</a> बताता है कि add-on का code कहाँ है और उसे build कैसे करें।',
    'A command without a component is work you can take on: <a href="../dev/#find-grasshopper">How Tapir works</a> shows where the plugin\'s code lives.':
        'जिस command का कोई component नहीं है, वह काम आप उठा सकते हैं: <a href="../dev/#find-grasshopper">Tapir कैसे काम करता है</a> बताता है कि plugin का code कहाँ है।',
});
