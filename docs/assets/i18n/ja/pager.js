/* 日本語: the Pager page (pager/index.html), with the texts its script writes
   (pager.js: TapirI18n.t). The page names come from the footer's translations in common.js. See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Links to the picked page':
        '選んだページにリンクしている',
    'The picked page links to it':
        '選んだページがリンクしている',
    'Close':
        '閉じる',
    'Which pages of this website are hard to reach, and where a link to them would fit. This page reads the other pages each time it opens, so it is never out of date.':
        'このサイトのどのページがたどり着きにくいか、そしてそこへのリンクをどこに置くとよいか。このページは開くたびにほかのページを読むので、いつも最新です。',
    'Pages whose text links to no other page':
        '本文がほかのどのページにもリンクしていないページ',
    'What to fix':
        '直すところ',
    'Link these <em>next.</em>':
        '次に<em>リンクするページ。</em>',
    'The pages readers have the hardest time reaching, and the pages that leave them nowhere to go, the most urgent first. Each comes with the pages where a link would fit best: a sentence there that leads on, where a reader would look for it, does more than another line in a list.':
        '読者がいちばんたどり着きにくいページと、読者をどこへも導かないページを、急ぐものから順に並べています。それぞれに、リンクを置くのに最も合うページを添えました。読者が探しそうな場所で先へ導く一文は、一覧に 1 行足すよりも役に立ちます。',
    'Each page sits under the section of the header it belongs to. The number on it is how many other pages link to it in their text. Point at a page, or tap it, to see the links into it and out of it.':
        '各ページは、所属するヘッダーのセクションの下に並びます。数字は、ほかのいくつのページが本文でそのページにリンクしているかです。ページにポインターを合わせるかタップすると、そのページへのリンクとそこからのリンクが表示されます。',
    'Links to no other page':
        'ほかのページへのリンクなし',
    'Every page, the hardest to find at the top, with the pages that link to it and how many pages it links to.':
        'すべてのページ。見つけにくいものほど上にあり、リンク元のページと、そのページがいくつのページにリンクしているかを示します。',
    'Links to':
        'リンク先の数',
    'The pages are the ones the footer and the site map (<a href="../sitemap.xml">sitemap.xml</a>) list, and every page they link to. Clicks from the home page follow only the links in the pages\' text, as a reader who never scrolls to the footer would; a page three clicks away or more counts as far.':
        '対象のページは、フッターとサイトマップ（<a href="../sitemap.xml">sitemap.xml</a>）に載っているページと、それらがリンクしているすべてのページです。ホームページからのクリック数は、フッターまでスクロールしない読者のように、ページ本文のリンクだけをたどります。3 クリック以上かかるページは遠いとみなします。',
    'Where a link would fit: for a page few pages link to, first the pages it links to itself that do not link back, then the other pages of its section; for a page that links nowhere, the pages that link to it, then its section. The pages with the most links in their text come first, as a list of links takes one more most easily.':
        'リンクを置く場所の選び方：リンク元の少ないページには、まずそのページ自身がリンクしているのにリンクを返していないページ、次に同じセクションのほかのページ。どこにもリンクしていないページには、そのページへリンクしているページ、次に同じセクション。本文にリンクの多いページを先にします。リンクの一覧には 1 つ足しやすいからです。',
    'Looking for a page by what it is for? <a href="../docs/">All docs</a> lists every page of the docs, with what each is for.':
        '用途からページを探していますか？<a href="../docs/">すべてのドキュメント</a>に、ドキュメントの全ページとそれぞれの用途が載っています。',
    'Read just now: {links} links between {pages} pages.':
        'たった今読み込みました：{pages} ページの間の {links} 本のリンク。',
    'Only {page} links to it.':
        '{page} だけがリンクしています。',
    'No other page links to it, only the footer.':
        'ほかのページからのリンクはなく、フッターだけです。',
    'Its text links to no other page: a reader who arrives here has only the header and the footer.':
        '本文がほかのどのページにもリンクしていません。ここに来た読者にはヘッダーとフッターしかありません。',
    'Not reached from the home page through the pages\' text.':
        'ページ本文からはホームページからたどれません。',
    '{n} clicks from the home page.':
        'ホームページから {n} クリック。',
    'Nothing to fix.':
        '直すところはありません。',
    'Every page has at least two ways in and one way on, all within two clicks of the home page.':
        'どのページにも入り口が少なくとも 2 つ、先へ進む道が 1 つあり、すべてホームページから 2 クリック以内です。',
    'A link to it would fit on':
        'このページへのリンクを置くとよいページ：',
    'It could link to':
        'このページからのリンク先の候補：',
    'Show on the map':
        'マップで見る',
    'Point at a page on the map to see its links, or pick it to keep them.':
        'マップのページにポインターを合わせるとリンクが表示されます。選ぶと表示したままになります。',
    'Pager: which pages of this website are hard to reach | Tapir': 'Pager：このサイトでたどり着きにくいページ | Tapir',
    'Pager reads every page of the Tapir website each time it opens and shows which pages are hard to reach, which lead nowhere, and where a link to them would fit.': 'Pager は開くたびに Tapir サイトの全ページを読み、たどり着きにくいページ、どこへも導かないページ、そしてそこへのリンクを置くとよい場所を示します。',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Pager': '<a href="../">Tapir</a> / <a href="../docs/">ドキュメント</a> / Pager',
    'The <em>Pager.</em>': '<em>Pager。</em>',
    'At a glance': '概要',
    'Pages': 'ページ',
    'Pages no other page links to': 'ほかのどのページからもリンクされていないページ',
    'Pages only one other page links to': 'ほかの 1 ページからしかリンクされていないページ',
    'Reading the pages…': 'ページを読み込んでいます…',
    'The map': 'マップ',
    'Every page, <em>and its links.</em>': 'すべてのページ<em>とそのリンク。</em>',
    'No other page links to it': 'ほかのページからのリンクなし',
    'One page links to it': '1 ページからリンク',
    'Two or more': '2 ページ以上',
    'In the header': 'ヘッダーにある',
    'Map of the website\'s pages': 'サイトのページのマップ',
    'The list': '一覧',
    'Least linked <em>first.</em>': 'リンクの少ない<em>順。</em>',
    'Page': 'ページ',
    'Section': 'セクション',
    'Linked from': 'リンク元の数',
    'The pages that link to it': 'リンクしているページ',
    'How it is counted': '数え方',
    'How it is <em>counted.</em>': '<em>数え方。</em>',
    'The header and the footer are the same on every page, so their links are left out, and so is the breadcrumb above each heading. What is counted is a link in a page\'s own text to another page of this website, once for each pair of pages. Links to GitHub, Discord and other sites, and links within a page, are left out.':
        'ヘッダーとフッターはどのページでも同じなので、そのリンクは数えません。各見出しの上のパンくずリストも同様です。数えるのは、ページ本文からこのサイトのほかのページへのリンクで、ページの組ごとに 1 回です。GitHub、Discord などほかのサイトへのリンクや、ページ内のリンクは数えません。',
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
    'The home page': 'ホームページ',
    'The pages could not be read. Open this page on the website, or serve the docs folder, to see its links.':
        'ページを読み込めませんでした。リンクを見るには、このページをサイト上で開くか、docs フォルダーをサーバーで公開してください。',
    'Linked from {n}': 'リンク元 {n}',
    'Links to {n}': 'リンク先 {n}',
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
