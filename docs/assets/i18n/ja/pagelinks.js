/* 日本語: the Page links page (page-links/index.html), with the texts its script writes
   (page-links.js: TapirI18n.t). The page names come from the footer's translations in common.js. See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'How the pages of this website link to each other | Tapir': 'このサイトのページ同士のリンク | Tapir',
    'Which page of the Tapir website links to which, read from the pages themselves each time it opens, so pages that are hard to find stand out.':
        'Tapir のサイトのどのページがどのページにリンクしているかを、開くたびにページそのものから読み取り、見つけにくいページを浮かび上がらせます。',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Page links': '<a href="../">Tapir</a> / <a href="../docs/">ドキュメント</a> / ページのリンク',
    'How the pages <em>link.</em>': 'ページ同士の<em>リンク。</em>',
    'Which page of this website links to which. This page reads the other pages each time it opens, so it is never out of date, and a page that few others link to, and that readers find only through the footer, stands out.':
        'このサイトのどのページがどのページにリンクしているか。このページは開くたびにほかのページを読むので古くなることはなく、リンクしているページが少なく、フッターからしかたどり着けないページが目立ちます。',
    'At a glance': '概要',
    'Pages': 'ページ',
    'Links between them, in their text': '本文中のページ間リンク',
    'Pages no other page links to': 'ほかのどのページからもリンクされていないページ',
    'Pages only one other page links to': 'ほかの 1 ページからしかリンクされていないページ',
    'Reading the pages…': 'ページを読み込んでいます…',
    'The map': 'マップ',
    'Every page, <em>and its links.</em>': 'すべてのページ<em>とそのリンク。</em>',
    'Each page sits under the section of the header it belongs to. The number on it is how many other pages link to it in their text. Pick a page to see the links into it and out of it.':
        '各ページは、所属するヘッダーのセクションの下に並びます。数字は、ほかのいくつのページが本文でそのページにリンクしているかです。ページを選ぶと、そのページへのリンクとそこからのリンクが表示されます。',
    'No other page links to it': 'ほかのページからのリンクなし',
    'One page links to it': '1 ページからリンク',
    'Two or more': '2 ページ以上',
    'In the header': 'ヘッダーにある',
    'Map of the website\'s pages': 'サイトのページのマップ',
    'The list': '一覧',
    'Least linked <em>first.</em>': 'リンクの少ない<em>順。</em>',
    'The pages at the top are the hardest to find. One more link on a page that leads to them, in a sentence where a reader would look for it, helps most.':
        '上にあるページほど見つけにくいページです。そこへ通じるページに、読者が探しそうな文の中でリンクを 1 つ足すのが最も効果的です。',
    'Page': 'ページ',
    'Section': 'セクション',
    'Linked from': 'リンク元の数',
    'The pages that link to it': 'リンクしているページ',
    'Clicks from the home page': 'ホームページからのクリック数',
    'How it is counted': '数え方',
    'How it is <em>counted.</em>': '<em>数え方。</em>',
    'The header and the footer are the same on every page, so their links are left out, and so is the breadcrumb above each heading. What is counted is a link in a page\'s own text to another page of this website, once for each pair of pages. Links to GitHub, Discord and other sites, and links within a page, are left out.':
        'ヘッダーとフッターはどのページでも同じなので、そのリンクは数えません。各見出しの上のパンくずリストも同様です。数えるのは、ページ本文からこのサイトのほかのページへのリンクで、ページの組ごとに 1 回です。GitHub、Discord などほかのサイトへのリンクや、ページ内のリンクは数えません。',
    'The pages are the ones the footer and the site map (<a href="../sitemap.xml">sitemap.xml</a>) list, and every page they link to. <em>Clicks from the home page</em> follow only the links in the pages\' text, as a reader who never scrolls to the footer would.':
        '対象のページは、フッターとサイトマップ（<a href="../sitemap.xml">sitemap.xml</a>）に載っているページと、それらがリンクしているすべてのページです。<em>ホームページからのクリック数</em>は、フッターまでスクロールしない読者のように、ページ本文のリンクだけをたどります。',
    '<strong class="callout-label">Checked on every change.</strong> The website check of a pull request (<code>tools/check_site_lists.py</code>) fails when a page is linked from no other page\'s text, so a new page always gets at least one way in besides the footer.':
        '<strong class="callout-label">変更のたびに確認。</strong>ほかのどのページも本文でリンクしていないページがあると、プルリクエストのサイトチェック（<code>tools/check_site_lists.py</code>）が失敗します。そのため新しいページには、フッター以外に少なくとも 1 つの入り口が必ずあります。',
    '(and the header of every page)': '（と各ページのヘッダー）',
    'Home': 'ホーム',
    'In the footer': 'フッターにある',
    'None, only the footer': 'なし（フッターのみ）',
    'None.': 'なし。',
    'Not in the footer': 'フッターにない',
    'Not reached from the home page through the pages\' text': 'ページ本文からはホームページからたどれません',
    'Other': 'その他',
    'Pick a page on the map, or in the list below, to see its links.': 'マップか下の一覧でページを選ぶと、そのリンクが表示されます。',
    'The home page': 'ホームページ',
    'The pages could not be read. Open this page on the website, or serve the docs folder, to see its links.':
        'ページを読み込めませんでした。リンクを見るには、このページをサイト上で開くか、docs フォルダーをサーバーで公開してください。',
    'Linked from {n}': 'リンク元 {n}',
    'Links to {n}': 'リンク先 {n}',
    'Read from {n} pages of this website just now.': 'このサイトの {n} ページを今読み込みました。',
    '{n} page links to it': '{n} ページからリンク',
    '{n} pages link to it': '{n} ページからリンク',
    '{n} click from the home page': 'ホームページから {n} クリック',
    '{n} clicks from the home page': 'ホームページから {n} クリック',
    // The pages' names from their breadcrumbs, for the pages the footer and the header do not name
    'About': 'Tapir について',
    'Batch rename views': 'ビューを一括で名前変更する',
    'Connect Grasshopper': 'Grasshopper を Archicad に接続する',
    'Dynamo for Archicad': 'Archicad と Dynamo',
    'Export properties to Excel': 'プロパティを Excel に書き出す',
    'First Python script': '最初の Python スクリプト',
    'MCP server': 'MCP サーバー',
    'Macros in Archicad': 'Archicad のマクロ',
    'Number doors and windows': 'ドアと窓に番号を付ける'
});
