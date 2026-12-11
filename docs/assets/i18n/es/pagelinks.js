/* Español: the Page links page (page-links/index.html), with the texts its script writes
   (page-links.js: TapirI18n.t). The page names come from the footer's translations in common.js. See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'How the pages of this website link to each other | Tapir': 'Cómo se enlazan las páginas de este sitio | Tapir',
    'Which page of the Tapir website links to which, read from the pages themselves each time it opens, so pages that are hard to find stand out.':
        'Qué página del sitio de Tapir enlaza a cuál, leído de las propias páginas cada vez que se abre, para que destaquen las páginas difíciles de encontrar.',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Page links': '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Enlaces entre páginas',
    'How the pages <em>link.</em>': 'Cómo se <em>enlazan las páginas.</em>',
    'Which page of this website links to which. This page reads the other pages each time it opens, so it is never out of date, and a page that few others link to, and that readers find only through the footer, stands out.':
        'Qué página de este sitio enlaza a cuál. Esta página lee las demás cada vez que se abre, así que nunca está desactualizada, y destaca una página a la que pocas enlazan y que los lectores solo encuentran por el pie de página.',
    'At a glance': 'De un vistazo',
    'Pages': 'Páginas',
    'Links between them, in their text': 'Enlaces entre ellas, en su texto',
    'Pages no other page links to': 'Páginas a las que no enlaza ninguna otra',
    'Pages only one other page links to': 'Páginas a las que solo enlaza otra página',
    'Reading the pages…': 'Leyendo las páginas…',
    'The map': 'El mapa',
    'Every page, <em>and its links.</em>': 'Cada página, <em>y sus enlaces.</em>',
    'Each page sits under the section of the header it belongs to. The number on it is how many other pages link to it in their text. Pick a page to see the links into it and out of it.':
        'Cada página está bajo la sección del encabezado a la que pertenece. Su número indica cuántas otras páginas la enlazan en su texto. Elige una página para ver los enlaces que llegan a ella y los que salen.',
    'No other page links to it': 'Ninguna otra página la enlaza',
    'One page links to it': 'La enlaza una página',
    'Two or more': 'Dos o más',
    'In the header': 'En el encabezado',
    'Map of the website\'s pages': 'Mapa de las páginas del sitio',
    'The list': 'La lista',
    'Least linked <em>first.</em>': 'Las menos enlazadas <em>primero.</em>',
    'The pages at the top are the hardest to find. One more link on a page that leads to them, in a sentence where a reader would look for it, helps most.':
        'Las páginas de arriba son las más difíciles de encontrar. Lo que más ayuda es un enlace más en una página que lleve a ellas, en una frase donde un lector lo buscaría.',
    'Page': 'Página',
    'Section': 'Sección',
    'Linked from': 'Enlazada desde',
    'The pages that link to it': 'Las páginas que la enlazan',
    'Clicks from the home page': 'Clics desde la página de inicio',
    'How it is counted': 'Cómo se cuenta',
    'How it is <em>counted.</em>': 'Cómo se <em>cuenta.</em>',
    'The header and the footer are the same on every page, so their links are left out, and so is the breadcrumb above each heading. What is counted is a link in a page\'s own text to another page of this website, once for each pair of pages. Links to GitHub, Discord and other sites, and links within a page, are left out.':
        'El encabezado y el pie de página son iguales en todas las páginas, así que sus enlaces no cuentan, ni tampoco la ruta sobre cada título. Lo que cuenta es un enlace en el propio texto de una página a otra página de este sitio, una vez por cada par de páginas. Los enlaces a GitHub, Discord y otros sitios, y los enlaces dentro de una página, no cuentan.',
    'The pages are the ones the footer and the site map (<a href="../sitemap.xml">sitemap.xml</a>) list, and every page they link to. <em>Clicks from the home page</em> follow only the links in the pages\' text, as a reader who never scrolls to the footer would.':
        'Las páginas son las que listan el pie de página y el mapa del sitio (<a href="../sitemap.xml">sitemap.xml</a>), y cada página a la que enlazan. Los <em>clics desde la página de inicio</em> siguen solo los enlaces del texto de las páginas, como un lector que nunca baja hasta el pie de página.',
    '<strong class="callout-label">Checked on every change.</strong> The website check of a pull request (<code>tools/check_site_lists.py</code>) fails when a page is linked from no other page\'s text, so a new page always gets at least one way in besides the footer.':
        '<strong class="callout-label">Comprobado en cada cambio.</strong> La comprobación del sitio de una pull request (<code>tools/check_site_lists.py</code>) falla cuando ninguna otra página enlaza a una página en su texto, así que una página nueva siempre tiene al menos una entrada además del pie de página.',
    '(and the header of every page)': '(y el encabezado de cada página)',
    'Home': 'Inicio',
    'In the footer': 'En el pie de página',
    'None, only the footer': 'Ninguna, solo el pie de página',
    'None.': 'Ninguna.',
    'Not in the footer': 'No está en el pie de página',
    'Not reached from the home page through the pages\' text': 'No se llega desde la página de inicio por el texto de las páginas',
    'Other': 'Otras',
    'Pick a page on the map, or in the list below, to see its links.': 'Elige una página en el mapa, o en la lista de abajo, para ver sus enlaces.',
    'The home page': 'La página de inicio',
    'The pages could not be read. Open this page on the website, or serve the docs folder, to see its links.':
        'No se pudieron leer las páginas. Abre esta página en el sitio, o sirve la carpeta docs, para ver sus enlaces.',
    'Linked from {n}': 'Enlazada desde {n}',
    'Links to {n}': 'Enlaza a {n}',
    'Read from {n} pages of this website just now.': 'Leído ahora mismo de {n} páginas de este sitio.',
    '{n} page links to it': '{n} página la enlaza',
    '{n} pages link to it': '{n} páginas la enlazan',
    '{n} click from the home page': '{n} clic desde la página de inicio',
    '{n} clicks from the home page': '{n} clics desde la página de inicio',
    // The pages' names from their breadcrumbs, for the pages the footer and the header do not name
    'Batch rename views': 'Renombrar vistas en lote',
    'Connect Grasshopper': 'Conectar Grasshopper con Archicad',
    'Dynamo for Archicad': 'Dynamo para Archicad',
    'Export properties to Excel': 'Exportar propiedades a Excel',
    'First Python script': 'Tu primer script en Python',
    'MCP server': 'Servidor MCP',
    'Macros in Archicad': 'Macros en Archicad',
    'Number doors and windows': 'Numerar puertas y ventanas'
});
