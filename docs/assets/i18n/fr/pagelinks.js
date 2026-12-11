/* Français: the Page links page (page-links/index.html), with the texts its script writes
   (page-links.js: TapirI18n.t). The page names come from the footer's translations in common.js. See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'How the pages of this website link to each other | Tapir': 'Comment les pages de ce site sont liées entre elles | Tapir',
    'Which page of the Tapir website links to which, read from the pages themselves each time it opens, so pages that are hard to find stand out.':
        'Quelle page du site Tapir mène à quelle autre, lu dans les pages elles-mêmes à chaque ouverture, pour faire ressortir les pages difficiles à trouver.',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Page links': '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Liens entre les pages',
    'How the pages <em>link.</em>': 'Comment les pages <em>sont liées.</em>',
    'Which page of this website links to which. This page reads the other pages each time it opens, so it is never out of date, and a page that few others link to, and that readers find only through the footer, stands out.':
        'Quelle page de ce site mène à quelle autre. Cette page lit les autres pages à chaque ouverture, elle n\'est donc jamais dépassée, et une page vers laquelle peu d\'autres mènent, que les lecteurs ne trouvent que par le pied de page, ressort.',
    'At a glance': 'En un coup d\'œil',
    'Pages': 'Pages',
    'Links between them, in their text': 'Liens entre elles, dans leur texte',
    'Pages no other page links to': 'Pages vers lesquelles aucune autre page ne mène',
    'Pages only one other page links to': 'Pages vers lesquelles une seule autre page mène',
    'Reading the pages…': 'Lecture des pages…',
    'The map': 'La carte',
    'Every page, <em>and its links.</em>': 'Chaque page, <em>et ses liens.</em>',
    'Each page sits under the section of the header it belongs to. The number on it is how many other pages link to it in their text. Pick a page to see the links into it and out of it.':
        'Chaque page se trouve sous la section de l\'en-tête à laquelle elle appartient. Son nombre indique combien d\'autres pages y mènent dans leur texte. Choisissez une page pour voir les liens qui y mènent et qui en partent.',
    'No other page links to it': 'Aucune autre page n\'y mène',
    'One page links to it': 'Une page y mène',
    'Two or more': 'Deux ou plus',
    'In the header': 'Dans l\'en-tête',
    'Map of the website\'s pages': 'Carte des pages du site',
    'The list': 'La liste',
    'Least linked <em>first.</em>': 'Les moins liées <em>d\'abord.</em>',
    'The pages at the top are the hardest to find. One more link on a page that leads to them, in a sentence where a reader would look for it, helps most.':
        'Les pages du haut sont les plus difficiles à trouver. Un lien de plus sur une page qui y mène, dans une phrase où un lecteur le chercherait, aide le plus.',
    'Page': 'Page',
    'Section': 'Section',
    'Linked from': 'Liée depuis',
    'The pages that link to it': 'Les pages qui y mènent',
    'Clicks from the home page': 'Clics depuis l\'accueil',
    'How it is counted': 'Comment c\'est compté',
    'How it is <em>counted.</em>': 'Comment c\'est <em>compté.</em>',
    'The header and the footer are the same on every page, so their links are left out, and so is the breadcrumb above each heading. What is counted is a link in a page\'s own text to another page of this website, once for each pair of pages. Links to GitHub, Discord and other sites, and links within a page, are left out.':
        'L\'en-tête et le pied de page sont les mêmes sur chaque page, leurs liens ne sont donc pas comptés, pas plus que le fil d\'Ariane au-dessus de chaque titre. Ce qui compte, c\'est un lien dans le texte d\'une page vers une autre page de ce site, une fois par paire de pages. Les liens vers GitHub, Discord et d\'autres sites, et les liens au sein d\'une page, ne sont pas comptés.',
    'The pages are the ones the footer and the site map (<a href="../sitemap.xml">sitemap.xml</a>) list, and every page they link to. <em>Clicks from the home page</em> follow only the links in the pages\' text, as a reader who never scrolls to the footer would.':
        'Les pages sont celles que listent le pied de page et le plan du site (<a href="../sitemap.xml">sitemap.xml</a>), et chaque page vers laquelle elles mènent. Les <em>clics depuis l\'accueil</em> ne suivent que les liens du texte des pages, comme un lecteur qui ne descend jamais jusqu\'au pied de page.',
    '<strong class="callout-label">Checked on every change.</strong> The website check of a pull request (<code>tools/check_site_lists.py</code>) fails when a page is linked from no other page\'s text, so a new page always gets at least one way in besides the footer.':
        '<strong class="callout-label">Vérifié à chaque changement.</strong> La vérification du site d\'une pull request (<code>tools/check_site_lists.py</code>) échoue quand aucune autre page ne mène à une page dans son texte : une nouvelle page a donc toujours au moins un accès en plus du pied de page.',
    '(and the header of every page)': '(et l\'en-tête de chaque page)',
    'Home': 'Accueil',
    'In the footer': 'Dans le pied de page',
    'None, only the footer': 'Aucune, seulement le pied de page',
    'None.': 'Aucune.',
    'Not in the footer': 'Pas dans le pied de page',
    'Not reached from the home page through the pages\' text': 'Inaccessible depuis l\'accueil par le texte des pages',
    'Other': 'Autres',
    'Pick a page on the map, or in the list below, to see its links.': 'Choisissez une page sur la carte, ou dans la liste ci-dessous, pour voir ses liens.',
    'The home page': 'La page d\'accueil',
    'The pages could not be read. Open this page on the website, or serve the docs folder, to see its links.':
        'Les pages n\'ont pas pu être lues. Ouvrez cette page sur le site, ou servez le dossier docs, pour voir ses liens.',
    'Linked from {n}': 'Liée depuis {n}',
    'Links to {n}': 'Mène vers {n}',
    'Read from {n} pages of this website just now.': 'Lu à l\'instant dans {n} pages de ce site.',
    '{n} page links to it': '{n} page y mène',
    '{n} pages link to it': '{n} pages y mènent',
    '{n} click from the home page': '{n} clic depuis l\'accueil',
    '{n} clicks from the home page': '{n} clics depuis l\'accueil',
    // The pages' names from their breadcrumbs, for the pages the footer and the header do not name
    'Batch rename views': 'Renommer des vues en lot',
    'Connect Grasshopper': 'Connecter Grasshopper à Archicad',
    'Dynamo for Archicad': 'Dynamo pour Archicad',
    'Export properties to Excel': 'Exporter les propriétés vers Excel',
    'First Python script': 'Votre premier script Python',
    'MCP server': 'Serveur MCP',
    'Macros in Archicad': 'Macros dans Archicad',
    'Number doors and windows': 'Numéroter portes et fenêtres'
});
