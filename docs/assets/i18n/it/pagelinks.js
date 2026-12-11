/* Italiano: the Page links page (page-links/index.html), with the texts its script writes
   (page-links.js: TapirI18n.t). The page names come from the footer's translations in common.js. See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'How the pages of this website link to each other | Tapir': 'Come si collegano le pagine di questo sito | Tapir',
    'Which page of the Tapir website links to which, read from the pages themselves each time it opens, so pages that are hard to find stand out.':
        'Quale pagina del sito di Tapir porta a quale, letto dalle pagine stesse a ogni apertura, così le pagine difficili da trovare risaltano.',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Page links': '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Link tra le pagine',
    'How the pages <em>link.</em>': 'Come si <em>collegano le pagine.</em>',
    'Which page of this website links to which. This page reads the other pages each time it opens, so it is never out of date, and a page that few others link to, and that readers find only through the footer, stands out.':
        'Quale pagina di questo sito porta a quale. Questa pagina legge le altre a ogni apertura, quindi non è mai superata, e una pagina a cui portano poche altre, che i lettori trovano solo dal piè di pagina, risalta.',
    'At a glance': 'In breve',
    'Pages': 'Pagine',
    'Links between them, in their text': 'Link tra loro, nel loro testo',
    'Pages no other page links to': 'Pagine a cui non porta nessun\'altra pagina',
    'Pages only one other page links to': 'Pagine a cui porta una sola altra pagina',
    'Reading the pages…': 'Lettura delle pagine…',
    'The map': 'La mappa',
    'Every page, <em>and its links.</em>': 'Ogni pagina <em>e i suoi link.</em>',
    'Each page sits under the section of the header it belongs to. The number on it is how many other pages link to it in their text. Pick a page to see the links into it and out of it.':
        'Ogni pagina sta sotto la sezione dell\'intestazione a cui appartiene. Il numero indica quante altre pagine la collegano nel loro testo. Scegli una pagina per vedere i link in entrata e in uscita.',
    'No other page links to it': 'Nessun\'altra pagina la collega',
    'One page links to it': 'La collega una pagina',
    'Two or more': 'Due o più',
    'In the header': 'Nell\'intestazione',
    'Map of the website\'s pages': 'Mappa delle pagine del sito',
    'The list': 'L\'elenco',
    'Least linked <em>first.</em>': 'Le meno collegate <em>prima.</em>',
    'The pages at the top are the hardest to find. One more link on a page that leads to them, in a sentence where a reader would look for it, helps most.':
        'Le pagine in alto sono le più difficili da trovare. Aiuta di più un link in più su una pagina che porta a loro, in una frase dove un lettore lo cercherebbe.',
    'Page': 'Pagina',
    'Section': 'Sezione',
    'Linked from': 'Collegata da',
    'The pages that link to it': 'Le pagine che la collegano',
    'Clicks from the home page': 'Clic dalla home page',
    'How it is counted': 'Come si conta',
    'How it is <em>counted.</em>': 'Come si <em>conta.</em>',
    'The header and the footer are the same on every page, so their links are left out, and so is the breadcrumb above each heading. What is counted is a link in a page\'s own text to another page of this website, once for each pair of pages. Links to GitHub, Discord and other sites, and links within a page, are left out.':
        'L\'intestazione e il piè di pagina sono uguali su ogni pagina, quindi i loro link non contano, e nemmeno il percorso sopra ogni titolo. Conta un link nel testo di una pagina verso un\'altra pagina di questo sito, una volta per ogni coppia di pagine. I link a GitHub, Discord e altri siti, e quelli all\'interno di una pagina, non contano.',
    'The pages are the ones the footer and the site map (<a href="../sitemap.xml">sitemap.xml</a>) list, and every page they link to. <em>Clicks from the home page</em> follow only the links in the pages\' text, as a reader who never scrolls to the footer would.':
        'Le pagine sono quelle elencate dal piè di pagina e dalla mappa del sito (<a href="../sitemap.xml">sitemap.xml</a>), e ogni pagina a cui portano. I <em>clic dalla home page</em> seguono solo i link nel testo delle pagine, come un lettore che non scorre mai fino al piè di pagina.',
    '<strong class="callout-label">Checked on every change.</strong> The website check of a pull request (<code>tools/check_site_lists.py</code>) fails when a page is linked from no other page\'s text, so a new page always gets at least one way in besides the footer.':
        '<strong class="callout-label">Controllato a ogni modifica.</strong> Il controllo del sito di una pull request (<code>tools/check_site_lists.py</code>) fallisce quando nessun\'altra pagina collega una pagina nel suo testo, così una pagina nuova ha sempre almeno un accesso oltre al piè di pagina.',
    '(and the header of every page)': '(e l\'intestazione di ogni pagina)',
    'Home': 'Home',
    'In the footer': 'Nel piè di pagina',
    'None, only the footer': 'Nessuna, solo il piè di pagina',
    'None.': 'Nessuna.',
    'Not in the footer': 'Non nel piè di pagina',
    'Not reached from the home page through the pages\' text': 'Non raggiungibile dalla home page tramite il testo delle pagine',
    'Other': 'Altre',
    'Pick a page on the map, or in the list below, to see its links.': 'Scegli una pagina sulla mappa, o nell\'elenco qui sotto, per vedere i suoi link.',
    'The home page': 'La home page',
    'The pages could not be read. Open this page on the website, or serve the docs folder, to see its links.':
        'Non è stato possibile leggere le pagine. Apri questa pagina sul sito, o servi la cartella docs, per vedere i suoi link.',
    'Linked from {n}': 'Collegata da {n}',
    'Links to {n}': 'Porta a {n}',
    'Read from {n} pages of this website just now.': 'Letto ora da {n} pagine di questo sito.',
    '{n} page links to it': '{n} pagina la collega',
    '{n} pages link to it': '{n} pagine la collegano',
    '{n} click from the home page': '{n} clic dalla home page',
    '{n} clicks from the home page': '{n} clic dalla home page',
    // The pages' names from their breadcrumbs, for the pages the footer and the header do not name
    'About': 'Informazioni',
    'Batch rename views': 'Rinominare le viste in blocco',
    'Connect Grasshopper': 'Collegare Grasshopper ad Archicad',
    'Dynamo for Archicad': 'Dynamo per Archicad',
    'Export properties to Excel': 'Esportare le proprietà in Excel',
    'First Python script': 'Il tuo primo script Python',
    'MCP server': 'Server MCP',
    'Macros in Archicad': 'Macro in Archicad',
    'Number doors and windows': 'Numerare porte e finestre'
});
