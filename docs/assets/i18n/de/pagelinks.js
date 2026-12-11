/* Deutsch: the Page links page (page-links/index.html), with the texts its script writes
   (page-links.js: TapirI18n.t). The page names come from the footer's translations in common.js. See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'How the pages of this website link to each other | Tapir': 'Wie die Seiten dieser Website aufeinander verlinken | Tapir',
    'Which page of the Tapir website links to which, read from the pages themselves each time it opens, so pages that are hard to find stand out.':
        'Welche Seite der Tapir-Website auf welche verlinkt, bei jedem Öffnen aus den Seiten selbst gelesen, sodass schwer auffindbare Seiten hervorstechen.',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Page links': '<a href="../">Tapir</a> / <a href="../docs/">Doku</a> / Seitenlinks',
    'How the pages <em>link.</em>': 'Wie die Seiten <em>verlinken.</em>',
    'Which page of this website links to which. This page reads the other pages each time it opens, so it is never out of date, and a page that few others link to, and that readers find only through the footer, stands out.':
        'Welche Seite dieser Website auf welche verlinkt. Diese Seite liest die anderen Seiten bei jedem Öffnen, ist also nie veraltet, und eine Seite, auf die wenige andere verlinken und die Leser nur über die Fußzeile finden, sticht hervor.',
    'At a glance': 'Auf einen Blick',
    'Pages': 'Seiten',
    'Links between them, in their text': 'Links zwischen ihnen, in ihrem Text',
    'Pages no other page links to': 'Seiten, auf die keine andere Seite verlinkt',
    'Pages only one other page links to': 'Seiten, auf die nur eine andere Seite verlinkt',
    'Reading the pages…': 'Die Seiten werden gelesen…',
    'The map': 'Die Karte',
    'Every page, <em>and its links.</em>': 'Jede Seite <em>und ihre Links.</em>',
    'Each page sits under the section of the header it belongs to. The number on it is how many other pages link to it in their text. Pick a page to see the links into it and out of it.':
        'Jede Seite steht unter dem Bereich der Kopfzeile, zu dem sie gehört. Die Zahl darauf sagt, wie viele andere Seiten in ihrem Text auf sie verlinken. Wählen Sie eine Seite, um die Links zu ihr und von ihr zu sehen.',
    'No other page links to it': 'Keine andere Seite verlinkt darauf',
    'One page links to it': 'Eine Seite verlinkt darauf',
    'Two or more': 'Zwei oder mehr',
    'In the header': 'In der Kopfzeile',
    'Map of the website\'s pages': 'Karte der Seiten der Website',
    'The list': 'Die Liste',
    'Least linked <em>first.</em>': 'Am wenigsten verlinkt <em>zuerst.</em>',
    'The pages at the top are the hardest to find. One more link on a page that leads to them, in a sentence where a reader would look for it, helps most.':
        'Die Seiten oben sind am schwersten zu finden. Am meisten hilft ein weiterer Link auf einer Seite, die zu ihnen führt, in einem Satz, in dem ein Leser ihn suchen würde.',
    'Page': 'Seite',
    'Section': 'Bereich',
    'Linked from': 'Verlinkt von',
    'The pages that link to it': 'Die Seiten, die darauf verlinken',
    'Clicks from the home page': 'Klicks von der Startseite',
    'How it is counted': 'Wie gezählt wird',
    'How it is <em>counted.</em>': 'Wie <em>gezählt wird.</em>',
    'The header and the footer are the same on every page, so their links are left out, and so is the breadcrumb above each heading. What is counted is a link in a page\'s own text to another page of this website, once for each pair of pages. Links to GitHub, Discord and other sites, and links within a page, are left out.':
        'Kopf- und Fußzeile sind auf jeder Seite gleich, daher bleiben ihre Links außen vor, ebenso der Pfad über jeder Überschrift. Gezählt wird ein Link im eigenen Text einer Seite auf eine andere Seite dieser Website, einmal je Seitenpaar. Links zu GitHub, Discord und anderen Websites sowie Links innerhalb einer Seite bleiben außen vor.',
    'The pages are the ones the footer and the site map (<a href="../sitemap.xml">sitemap.xml</a>) list, and every page they link to. <em>Clicks from the home page</em> follow only the links in the pages\' text, as a reader who never scrolls to the footer would.':
        'Die Seiten sind die, die die Fußzeile und die Sitemap (<a href="../sitemap.xml">sitemap.xml</a>) nennen, und jede Seite, auf die sie verlinken. <em>Klicks von der Startseite</em> folgen nur den Links im Text der Seiten, wie ein Leser, der nie bis zur Fußzeile scrollt.',
    '<strong class="callout-label">Checked on every change.</strong> The website check of a pull request (<code>tools/check_site_lists.py</code>) fails when a page is linked from no other page\'s text, so a new page always gets at least one way in besides the footer.':
        '<strong class="callout-label">Bei jeder Änderung geprüft.</strong> Die Website-Prüfung eines Pull Requests (<code>tools/check_site_lists.py</code>) schlägt fehl, wenn keine andere Seite in ihrem Text auf eine Seite verlinkt. So bekommt eine neue Seite immer mindestens einen Weg hinein außer der Fußzeile.',
    '(and the header of every page)': '(und die Kopfzeile jeder Seite)',
    'Home': 'Startseite',
    'In the footer': 'In der Fußzeile',
    'None, only the footer': 'Keine, nur die Fußzeile',
    'None.': 'Keine.',
    'Not in the footer': 'Nicht in der Fußzeile',
    'Not reached from the home page through the pages\' text': 'Von der Startseite aus über den Text der Seiten nicht erreichbar',
    'Other': 'Sonstige',
    'Pick a page on the map, or in the list below, to see its links.': 'Wählen Sie eine Seite auf der Karte oder in der Liste unten, um ihre Links zu sehen.',
    'The home page': 'Die Startseite',
    'The pages could not be read. Open this page on the website, or serve the docs folder, to see its links.':
        'Die Seiten konnten nicht gelesen werden. Öffnen Sie diese Seite auf der Website oder stellen Sie den Ordner docs bereit, um ihre Links zu sehen.',
    'Linked from {n}': 'Verlinkt von {n}',
    'Links to {n}': 'Verlinkt auf {n}',
    'Read from {n} pages of this website just now.': 'Gerade aus {n} Seiten dieser Website gelesen.',
    '{n} page links to it': '{n} Seite verlinkt darauf',
    '{n} pages link to it': '{n} Seiten verlinken darauf',
    '{n} click from the home page': '{n} Klick von der Startseite',
    '{n} clicks from the home page': '{n} Klicks von der Startseite',
    // The pages' names from their breadcrumbs, for the pages the footer and the header do not name
    'Batch rename views': 'Ansichten in einem Schritt umbenennen',
    'Connect Grasshopper': 'Grasshopper mit Archicad verbinden',
    'Dynamo for Archicad': 'Dynamo für Archicad',
    'Export properties to Excel': 'Eigenschaften nach Excel exportieren',
    'First Python script': 'Ihr erstes Python-Skript',
    'MCP server': 'MCP-Server',
    'Macros in Archicad': 'Makros in Archicad',
    'Number doors and windows': 'Türen und Fenster nummerieren'
});
