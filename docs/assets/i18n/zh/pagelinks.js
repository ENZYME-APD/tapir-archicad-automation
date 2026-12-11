/* 中文: the Page links page (page-links/index.html), with the texts its script writes
   (page-links.js: TapirI18n.t). The page names come from the footer's translations in common.js. See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'How the pages of this website link to each other | Tapir': '本网站各页面如何互相链接 | Tapir',
    'Which page of the Tapir website links to which, read from the pages themselves each time it opens, so pages that are hard to find stand out.':
        'Tapir 网站的哪个页面链接到哪个页面，每次打开时都直接从页面本身读取，让难以找到的页面一目了然。',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Page links': '<a href="../">Tapir</a> / <a href="../docs/">文档</a> / 页面链接',
    'How the pages <em>link.</em>': '页面如何<em>互相链接。</em>',
    'Which page of this website links to which. This page reads the other pages each time it opens, so it is never out of date, and a page that few others link to, and that readers find only through the footer, stands out.':
        '本网站的哪个页面链接到哪个页面。本页每次打开时都会读取其他页面，因此永远不会过时；很少有页面链接到、读者只能通过页脚找到的页面会一目了然。',
    'At a glance': '概览',
    'Pages': '页面',
    'Links between them, in their text': '页面正文中的互相链接',
    'Pages no other page links to': '没有其他页面链接到的页面',
    'Pages only one other page links to': '只有一个页面链接到的页面',
    'Reading the pages…': '正在读取页面…',
    'The map': '地图',
    'Every page, <em>and its links.</em>': '每个页面<em>及其链接。</em>',
    'Each page sits under the section of the header it belongs to. The number on it is how many other pages link to it in their text. Pick a page to see the links into it and out of it.':
        '每个页面都位于它所属的页眉栏目之下。上面的数字表示有多少其他页面在正文中链接到它。选择一个页面，查看链接到它和从它链出的链接。',
    'No other page links to it': '没有其他页面链接到它',
    'One page links to it': '有一个页面链接到它',
    'Two or more': '两个或更多',
    'In the header': '在页眉中',
    'Map of the website\'s pages': '网站页面地图',
    'The list': '列表',
    'Least linked <em>first.</em>': '链接最少的<em>排在前面。</em>',
    'The pages at the top are the hardest to find. One more link on a page that leads to them, in a sentence where a reader would look for it, helps most.':
        '排在最前面的页面最难找到。在通往它们的页面上、在读者会寻找的句子里再加一个链接，最有帮助。',
    'Page': '页面',
    'Section': '栏目',
    'Linked from': '被链接次数',
    'The pages that link to it': '链接到它的页面',
    'Clicks from the home page': '从首页出发的点击次数',
    'How it is counted': '计数方式',
    'How it is <em>counted.</em>': '计数<em>方式。</em>',
    'The header and the footer are the same on every page, so their links are left out, and so is the breadcrumb above each heading. What is counted is a link in a page\'s own text to another page of this website, once for each pair of pages. Links to GitHub, Discord and other sites, and links within a page, are left out.':
        '每个页面的页眉和页脚都相同，因此不计入它们的链接，每个标题上方的面包屑导航也不计入。计入的是页面正文中指向本网站其他页面的链接，每对页面只算一次。指向 GitHub、Discord 等其他网站的链接以及页面内部的链接都不计入。',
    'The pages are the ones the footer and the site map (<a href="../sitemap.xml">sitemap.xml</a>) list, and every page they link to. <em>Clicks from the home page</em> follow only the links in the pages\' text, as a reader who never scrolls to the footer would.':
        '页面是页脚和站点地图（<a href="../sitemap.xml">sitemap.xml</a>）列出的页面，以及它们链接到的每个页面。<em>从首页出发的点击次数</em>只沿页面正文中的链接计算，就像一位从不滚动到页脚的读者。',
    '<strong class="callout-label">Checked on every change.</strong> The website check of a pull request (<code>tools/check_site_lists.py</code>) fails when a page is linked from no other page\'s text, so a new page always gets at least one way in besides the footer.':
        '<strong class="callout-label">每次修改都会检查。</strong>当没有其他页面在正文中链接到某个页面时，拉取请求的网站检查（<code>tools/check_site_lists.py</code>）会失败，因此新页面除了页脚之外，至少总有一个入口。',
    '(and the header of every page)': '（以及每个页面的页眉）',
    'Home': '首页',
    'In the footer': '在页脚中',
    'None, only the footer': '没有，只有页脚',
    'None.': '无。',
    'Not in the footer': '不在页脚中',
    'Not reached from the home page through the pages\' text': '无法通过页面正文从首页到达',
    'Other': '其他',
    'Pick a page on the map, or in the list below, to see its links.': '在地图上或下方列表中选择一个页面，查看它的链接。',
    'The home page': '首页',
    'The pages could not be read. Open this page on the website, or serve the docs folder, to see its links.':
        '无法读取页面。请在网站上打开本页，或用服务器提供 docs 文件夹，以查看其链接。',
    'Linked from {n}': '被 {n} 个页面链接',
    'Links to {n}': '链接到 {n} 个页面',
    'Read from {n} pages of this website just now.': '刚刚读取了本网站的 {n} 个页面。',
    '{n} page links to it': '{n} 个页面链接到它',
    '{n} pages link to it': '{n} 个页面链接到它',
    '{n} click from the home page': '从首页出发 {n} 次点击',
    '{n} clicks from the home page': '从首页出发 {n} 次点击',
    // The pages' names from their breadcrumbs, for the pages the footer and the header do not name
    'Batch rename views': '批量重命名视图',
    'Connect Grasshopper': '将 Grasshopper 连接到 Archicad',
    'Dynamo for Archicad': 'Archicad 与 Dynamo',
    'Export properties to Excel': '将属性导出到 Excel',
    'First Python script': '你的第一个 Python 脚本',
    'MCP server': 'MCP 服务器',
    'Macros in Archicad': 'Archicad 中的宏',
    'Number doors and windows': '为门窗编号'
});
