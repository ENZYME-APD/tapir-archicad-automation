/* हिन्दी: the Page links page (page-links/index.html), with the texts its script writes
   (page-links.js: TapirI18n.t). The page names come from the footer's translations in common.js. See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'How the pages of this website link to each other | Tapir': 'इस website के पेज आपस में कैसे link होते हैं | Tapir',
    'Which page of the Tapir website links to which, read from the pages themselves each time it opens, so pages that are hard to find stand out.':
        'Tapir website का कौन-सा पेज किस पेज को link करता है, हर बार खुलने पर पेजों से ही पढ़ा जाता है, ताकि मुश्किल से मिलने वाले पेज सामने आ जाएँ।',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Page links': '<a href="../">Tapir</a> / <a href="../docs/">दस्तावेज़</a> / पेज लिंक',
    'How the pages <em>link.</em>': 'पेज आपस में कैसे <em>link होते हैं।</em>',
    'Which page of this website links to which. This page reads the other pages each time it opens, so it is never out of date, and a page that few others link to, and that readers find only through the footer, stands out.':
        'इस website का कौन-सा पेज किस पेज को link करता है। यह पेज हर बार खुलने पर बाकी पेज पढ़ता है, इसलिए कभी पुराना नहीं होता, और जिस पेज को कम पेज link करते हैं और जिसे पाठक सिर्फ़ footer से ढूँढ पाते हैं, वह साफ़ दिखता है।',
    'At a glance': 'एक नज़र में',
    'Pages': 'पेज',
    'Links between them, in their text': 'उनके text में आपस के links',
    'Pages no other page links to': 'पेज जिन्हें कोई और पेज link नहीं करता',
    'Pages only one other page links to': 'पेज जिन्हें सिर्फ़ एक और पेज link करता है',
    'Reading the pages…': 'पेज पढ़े जा रहे हैं…',
    'The map': 'नक्शा',
    'Every page, <em>and its links.</em>': 'हर पेज <em>और उसके links।</em>',
    'Each page sits under the section of the header it belongs to. The number on it is how many other pages link to it in their text. Pick a page to see the links into it and out of it.':
        'हर पेज header के उस section के नीचे है जिसका वह हिस्सा है। उस पर लिखी संख्या बताती है कि कितने दूसरे पेज अपने text में उसे link करते हैं। किसी पेज को चुनें, तो उस तक आने वाले और उससे जाने वाले links दिखेंगे।',
    'No other page links to it': 'कोई और पेज link नहीं करता',
    'One page links to it': 'एक पेज link करता है',
    'Two or more': 'दो या ज़्यादा',
    'In the header': 'Header में',
    'Map of the website\'s pages': 'Website के पेजों का नक्शा',
    'The list': 'सूची',
    'Least linked <em>first.</em>': 'सबसे कम link वाले <em>पहले।</em>',
    'The pages at the top are the hardest to find. One more link on a page that leads to them, in a sentence where a reader would look for it, helps most.':
        'सबसे ऊपर वाले पेज ढूँढना सबसे मुश्किल है। उन तक ले जाने वाले किसी पेज पर, ऐसे वाक्य में जहाँ पाठक उसे ढूँढेगा, एक और link सबसे ज़्यादा मदद करता है।',
    'Page': 'पेज',
    'Section': 'Section',
    'Linked from': 'कितने पेज link करते हैं',
    'The pages that link to it': 'उसे link करने वाले पेज',
    'Clicks from the home page': 'Home page से clicks',
    'How it is counted': 'कैसे गिना जाता है',
    'How it is <em>counted.</em>': 'कैसे <em>गिना जाता है।</em>',
    'The header and the footer are the same on every page, so their links are left out, and so is the breadcrumb above each heading. What is counted is a link in a page\'s own text to another page of this website, once for each pair of pages. Links to GitHub, Discord and other sites, and links within a page, are left out.':
        'Header और footer हर पेज पर एक जैसे हैं, इसलिए उनके links नहीं गिने जाते, और न ही हर heading के ऊपर का breadcrumb। गिना जाता है किसी पेज के अपने text में इस website के दूसरे पेज का link, हर पेज-जोड़ी के लिए एक बार। GitHub, Discord और दूसरी sites के links, और पेज के अंदर के links, नहीं गिने जाते।',
    'The pages are the ones the footer and the site map (<a href="../sitemap.xml">sitemap.xml</a>) list, and every page they link to. <em>Clicks from the home page</em> follow only the links in the pages\' text, as a reader who never scrolls to the footer would.':
        'पेज वे हैं जिन्हें footer और site map (<a href="../sitemap.xml">sitemap.xml</a>) में गिनाया गया है, और हर वह पेज जिसे वे link करते हैं। <em>Home page से clicks</em> सिर्फ़ पेजों के text के links पर चलते हैं, उस पाठक की तरह जो कभी footer तक scroll नहीं करता।',
    '<strong class="callout-label">Checked on every change.</strong> The website check of a pull request (<code>tools/check_site_lists.py</code>) fails when a page is linked from no other page\'s text, so a new page always gets at least one way in besides the footer.':
        '<strong class="callout-label">हर बदलाव पर जाँचा जाता है।</strong> जब किसी पेज को कोई और पेज अपने text में link नहीं करता, तो pull request की website जाँच (<code>tools/check_site_lists.py</code>) fail होती है, ताकि नए पेज तक footer के अलावा कम से कम एक रास्ता हमेशा रहे।',
    '(and the header of every page)': '(और हर पेज का header)',
    'Home': 'Home',
    'In the footer': 'Footer में',
    'None, only the footer': 'कोई नहीं, सिर्फ़ footer',
    'None.': 'कोई नहीं।',
    'Not in the footer': 'Footer में नहीं',
    'Not reached from the home page through the pages\' text': 'पेजों के text से home page से नहीं पहुँचा जा सकता',
    'Other': 'अन्य',
    'Pick a page on the map, or in the list below, to see its links.': 'इसके links देखने के लिए नक्शे पर या नीचे की सूची में कोई पेज चुनें।',
    'The home page': 'Home page',
    'The pages could not be read. Open this page on the website, or serve the docs folder, to see its links.':
        'पेज पढ़े नहीं जा सके। इसके links देखने के लिए यह पेज website पर खोलें, या docs folder को serve करें।',
    'Linked from {n}': '{n} पेज link करते हैं',
    'Links to {n}': '{n} पेजों को link करता है',
    'Read from {n} pages of this website just now.': 'अभी इस website के {n} पेजों से पढ़ा गया।',
    '{n} page links to it': '{n} पेज इसे link करता है',
    '{n} pages link to it': '{n} पेज इसे link करते हैं',
    '{n} click from the home page': 'Home page से {n} click',
    '{n} clicks from the home page': 'Home page से {n} clicks',
    // The pages' names from their breadcrumbs, for the pages the footer and the header do not name
    'Batch rename views': 'Views का नाम एक साथ बदलें',
    'Connect Grasshopper': 'Grasshopper को Archicad से जोड़ें',
    'Dynamo for Archicad': 'Archicad के लिए Dynamo',
    'Export properties to Excel': 'Properties को Excel में export करें',
    'First Python script': 'आपकी पहली Python script',
    'MCP server': 'MCP सर्वर',
    'Macros in Archicad': 'Archicad में macros',
    'Number doors and windows': 'दरवाज़ों और खिड़कियों को नंबर दें'
});
