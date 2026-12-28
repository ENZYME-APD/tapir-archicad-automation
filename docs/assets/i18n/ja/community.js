/* 日本語: the Community page (community/index.html, with the texts community/community.js reads
   from it). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad automation community | Tapir': 'Archicad 自動化コミュニティ | Tapir',
    'Ask on Discord, report a bug, test a fix in your Archicad: how Tapir\'s community and its bots turn a report into a release, and how the project grew.':
        'Discord で質問し、バグを報告し、お使いの Archicad で修正をテストする。Tapir のコミュニティとボットが報告をリリースにつなげる仕組みと、プロジェクトの成長の歩みです。',
    '<a href="../">Tapir</a> / Community': '<a href="../">Tapir</a> / コミュニティ',
    'Ask. Report. <em>Test.</em>': '質問する。報告する。<em>テストする。</em>',
    'Architects, developers and the maintainers in one place. Bugs and ideas become fixes that someone with your Archicad version tests before they ship.':
        '建築家、開発者、メンテナーが一か所に集まっています。バグやアイデアは修正になり、リリース前にあなたと同じ Archicad バージョンを使う人がテストします。',

    // Where to find us
    'Where to find us': '私たちの居場所',
    'Ask anything': '何でも質問',
    'Architects, developers and the maintainers, in one server. Show what you made and talk with the people who build Tapir.':
        '建築家、開発者、メンテナーがひとつのサーバーに集まっています。作ったものを見せ、Tapir を開発している人たちと話しましょう。',
    'Join Discord': 'Discord に参加',
    'Learn the API': 'API を学ぶ',
    'A video series from the first command to full workflows.': '最初のコマンドから本格的なワークフローまでを扱う動画シリーズです。',
    'Watch the tutorials': 'チュートリアルを見る',
    'AI assistants': 'AI アシスタント',
    'Talk to your model': 'モデルと対話する',
    'MCP servers let Claude and other assistants read and change a project through Tapir.':
        'MCP サーバーを使うと、Claude などのアシスタントが Tapir を通じてプロジェクトを読み取り、変更できます。',

    // How the bots work
    'From report to release': '報告からリリースまで',
    'How the bots <em>work.</em>': 'ボットの<em>仕組み。</em>',
    'Most fixes are written by bots and checked by people. The maintainers set the rules and can stop any change; you decide whether a fix works in your Archicad.':
        'ほとんどの修正はボットが書き、人が確認します。メンテナーがルールを決め、どの変更でも止めることができます。修正があなたの Archicad で動くかどうかを決めるのはあなたです。',
    '<b aria-hidden="true">1</b><strong>Post it</strong><span>Describe the bug or idea on Discord or GitHub. A GitHub account is not needed on Discord.</span>':
        '<b aria-hidden="true">1</b><strong>投稿する</strong><span>バグやアイデアを Discord か GitHub に書きます。Discord なら GitHub アカウントは不要です。</span>',
    '<b aria-hidden="true">2</b><strong>An issue</strong><span>Every half hour, Discord posts that read like a bug report or a feature request become GitHub issues, and the bot replies with the link.</span>':
        '<b aria-hidden="true">2</b><strong>Issue になる</strong><span>30 分ごとに、バグ報告や機能リクエストらしい Discord の投稿が GitHub の Issue になり、ボットがそのリンクを返信します。</span>',
    '<b aria-hidden="true">3</b><strong>A draft fix</strong><span>The issue bot answers, asks for what it is missing, or writes the fix and opens a pull request. It is built for every Archicad version and reviewed.</span>':
        '<b aria-hidden="true">3</b><strong>修正案</strong><span>Issue ボットが回答するか、足りない情報を尋ねるか、修正を書いてプルリクエストを作成します。プルリクエストはすべての Archicad バージョン向けにビルドされ、レビューされます。</span>',
    '<b aria-hidden="true">5</b><strong>Released</strong><span>Green and reviewed, it is merged three days later unless a maintainer stops it, and ships in Monday\'s <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases">release</a>.</span>':
        '<b aria-hidden="true">5</b><strong>リリース</strong><span>ビルドが通りレビューが済むと、メンテナーが止めない限り 3 日後にマージされ、月曜日の<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases">リリース</a>に含まれます。</span>',

    // Report and test
    'Report and test': '報告とテスト',
    'Report': '報告',
    'How to report a bug': 'バグの報告方法',
    'Post it on Discord or open an issue on GitHub; both reach the same place. A report that can be fixed in one go says:':
        'Discord に投稿するか、GitHub で Issue を作成してください。どちらも同じ場所に届きます。一度で修正できる報告には次のことが書かれています。',
    'your Archicad version and build, and its language (for example 29.0.0 (3100) INT);':
        'Archicad のバージョンとビルド、その言語版（例: 29.0.0 (3100) INT）',
    'your Tapir version (the <em>About Tapir</em> dialog shows it);':
        'Tapir のバージョン（<em>About Tapir</em> ダイアログに表示されます）',
    'what you did: the script or Grasshopper definition, or the command and the JSON you sent;':
        '行ったこと: スクリプトや Grasshopper 定義、または送信したコマンドと JSON',
    'what you expected and what happened instead, with the error message;':
        '期待した結果と実際に起きたこと、およびエラーメッセージ',
    'whether the project is a Teamwork project, and which libraries are loaded, when it matters.':
        '関係する場合は、プロジェクトが Teamwork プロジェクトかどうかと、読み込まれているライブラリ',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Public</strong> Issues and Discord channels are public. Leave out client names, project names and file paths you don\'t want to share.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> 公開</strong> Issue と Discord のチャンネルは公開されています。共有したくない施主名、プロジェクト名、ファイルパスは書かないでください。',
    'Open an issue on GitHub': 'GitHub で Issue を作成',
    'Post on Discord': 'Discord に投稿',
    'Test': 'テスト',
    'How to test a fix': '修正のテスト方法',
    'A fix is only known to work once someone has run it in Archicad. The bots can build Tapir but cannot run Archicad, so your test is what matters most.':
        '修正が動くと分かるのは、誰かが Archicad で実行してからです。ボットは Tapir をビルドできても Archicad を実行できないため、あなたのテストが何より大切です。',
    'Open the pull request linked from your issue. A comment on it lists the downloads, one per Archicad version and platform. Downloading needs a GitHub login.':
        'Issue からリンクされているプルリクエストを開きます。そのコメントに、Archicad のバージョンとプラットフォームごとのダウンロードが並んでいます。ダウンロードには GitHub へのログインが必要です。',
    'Unzip the download for your Archicad version. On macOS it holds another zip with the <code>.bundle</code>.':
        'お使いの Archicad バージョン用のダウンロードを解凍します。macOS では、中にさらに <code>.bundle</code> を含む zip があります。',
    'In Archicad, open <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, remove or disable the installed Tapir, then <em>Add</em> the <code>.apx</code> (Windows) or <code>.bundle</code> (macOS) and click OK.':
        'Archicad で <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em> を開き、インストール済みの Tapir を削除または無効にしてから、<em>Add</em> で <code>.apx</code>（Windows）または <code>.bundle</code>（macOS）を追加し、OK をクリックします。',
    'Do what went wrong before, in a copy of your project.':
        'プロジェクトのコピーで、以前うまくいかなかった操作をもう一度行います。',
    'Say on the pull request whether it works and fixes your case. Afterwards, put your installed Tapir back the same way.':
        '動作したか、問題が解決したかをプルリクエストに書いてください。その後、同じ方法で元の Tapir に戻します。',

    // Momentum (community.js fills in the numbers)
    '{sign}{diff} in {days} days': '{days} 日間で {sign}{diff}',
    'Momentum': '勢い',
    'Commits': 'コミット',
    'Discord messages': 'Discord メッセージ',
    'Discord members <span class="change"></span>': 'Discord メンバー <span class="change"></span>',
    'People taking part, last 12 months': '参加している人（過去 12 か月）',
    'Top contributors': '主な貢献者',
    'Counted: commits (co-authors included), issues they reported that a merged fix closed, and pull requests they tested in Archicad (passed or failed). Tap a name to see what their work brought to Tapir. Much of Tapir is written with AI assistants, and each profile says how much of a person\'s work one wrote.':
        '数えているもの：コミット（共同作成者を含む）、本人が報告し、マージされた修正で閉じられた Issue、本人が Archicad でテストしたプルリクエスト（成功・失敗を問わず）。名前をタップすると、その人の仕事が Tapir にもたらしたものが表示されます。Tapir の多くは AI アシスタントを使って書かれており、各プロフィールには、その人の仕事のうちどれだけをアシスタントが書いたかを示しています。',
    '{count} commit': '{count} コミット',
    '{count} commits': '{count} コミット',
    '{count} report': '{count} 件の報告',
    '{count} reports': '{count} 件の報告',
    '{count} test': '{count} 件のテスト',
    '{count} tests': '{count} 件のテスト',
    'Contributing since {month}': '{month}から貢献',
    'Maintainer': 'メンテナー',
    'Contributor': 'コントリビューター',
    'Member': 'メンバー',
    'Maintainer: reviews and merges changes': 'メンテナー：変更をレビューしてマージする',
    'Contributor: work merged into Tapir': 'コントリビューター：仕事が Tapir にマージされた',
    'Member: reports problems and tests changes': 'メンバー：問題を報告し、変更をテストする',
    'Maintainer since {month}.': '{month}からメンテナー。',
    'GitHub profile': 'GitHub プロフィール',
    'Their pull requests': 'この人のプルリクエスト',
    'Support on GitHub Sponsors': 'GitHub Sponsors で支援する',
    'Support the people behind Tapir': 'Tapir を支える人たちを支援する',
    'Tapir is free and open source. These contributors and script authors take support on GitHub Sponsors: it goes to them directly, not to the project.':
        'Tapir は無料のオープンソースです。ここに挙げたコントリビューターとスクリプトの作者は GitHub Sponsors で支援を受け付けています。支援はプロジェクトではなく、本人に直接届きます。',
    'shipped in {count} release': '{count} 回のリリースで公開',
    'shipped in {count} releases': '{count} 回のリリースで公開',
    'Added {count} Archicad automation command, covering {areas}.': '{areas}を扱う Archicad 自動化コマンドを {count} 個追加。',
    'Added {count} Archicad automation commands, covering {areas}.': '{areas}を扱う Archicad 自動化コマンドを {count} 個追加。',
    'Added {count} Archicad automation command.': 'Archicad 自動化コマンドを {count} 個追加。',
    'Added {count} Archicad automation commands.': 'Archicad 自動化コマンドを {count} 個追加。',
    'Asked for {count} Archicad automation command, covering {areas}, which Tapir\'s issue bot then built.': '{areas}を扱う Archicad 自動化コマンドを {count} 個提案し、Tapir の Issue ボットがそれを作成。',
    'Asked for {count} Archicad automation commands, covering {areas}, which Tapir\'s issue bot then built.': '{areas}を扱う Archicad 自動化コマンドを {count} 個提案し、Tapir の Issue ボットがそれを作成。',
    'Asked for {count} Archicad automation command, which Tapir\'s issue bot then built.': 'Archicad 自動化コマンドを {count} 個提案し、Tapir の Issue ボットがそれを作成。',
    'Asked for {count} Archicad automation commands, which Tapir\'s issue bot then built.': 'Archicad 自動化コマンドを {count} 個提案し、Tapir の Issue ボットがそれを作成。',
    'Added {count} Grasshopper component, so designers can drive Archicad from Rhino without code.': 'Grasshopper コンポーネントを {count} 個追加し、コードなしで Rhino から Archicad を動かせるように。',
    'Added {count} Grasshopper components, so designers can drive Archicad from Rhino without code.': 'Grasshopper コンポーネントを {count} 個追加し、コードなしで Rhino から Archicad を動かせるように。',
    'Asked for {count} Grasshopper component, which the issue bot then built.': 'Grasshopper コンポーネントを {count} 個提案し、Issue ボットがそれを作成。',
    'Asked for {count} Grasshopper components, which the issue bot then built.': 'Grasshopper コンポーネントを {count} 個提案し、Issue ボットがそれを作成。',
    'Shared the automation script {names} with every Tapir user.': '自動化スクリプト「{names}」をすべての Tapir ユーザーと共有。',
    'Shared {count} automation scripts with every Tapir user: {names}.': '自動化スクリプト {count} 本をすべての Tapir ユーザーと共有：{names}。',
    '{count} more': 'ほか {count} 本',
    'Tested {count} change in their own Archicad before it was released.': 'リリース前に、自分の Archicad で {count} 件の変更をテスト。',
    'Tested {count} changes in their own Archicad before they were released.': 'リリース前に、自分の Archicad で {count} 件の変更をテスト。',
    'Raised {count} issue that a merged change then resolved.': '{count} 件の Issue を起票し、マージされた変更で解決された。',
    'Raised {count} issues that merged changes then resolved.': '{count} 件の Issue を起票し、マージされた変更で解決された。',
    'Opened {count} pull request that was merged into Tapir.': 'Tapir にマージされたプルリクエストを {count} 件作成。',
    'Opened {count} pull requests that were merged into Tapir.': 'Tapir にマージされたプルリクエストを {count} 件作成。',
    'Largest pull requests': '最も大きなプルリクエスト',
    '{percent}% of their commits were written with an AI assistant such as Claude Code.': 'コミットの {percent}% は Claude Code などの AI アシスタントを使って書かれています。',
    'Release highlight: {text}': 'リリースのハイライト：{text}',
    'Worked on': '担当した部分',
    'Archicad and the add-on': 'Archicad とアドオン',
    'projects': 'プロジェクト',
    'custom data': 'カスタムデータ',
    'elements': '要素',
    'groups': 'グループ',
    'favorites': 'お気に入り',
    'properties': 'プロパティ',
    'classifications': '分類',
    'attributes': '属性',
    'library parts': 'ライブラリ部品',
    'views, layouts and the Navigator': 'ビュー、レイアウト、ナビゲータ',
    'graphic overrides': 'グラフィックオーバーライド',
    'issues and BCF': 'Issue と BCF',
    'revisions': 'リビジョン',
    'design options': 'デザインオプション',
    'keynotes': 'キーノート',
    'project data': 'プロジェクトデータ',
    'structural analysis': '構造解析',
    'solid element operations': 'ソリッド要素操作',
    'script dialogs': 'スクリプトのダイアログ',
    'developer tools': '開発者向けツール',
    'Archicad Add-On': 'Archicad アドオン',
    'Grasshopper plugin': 'Grasshopper プラグイン',
    'Scripts': 'スクリプト',
    'Installer': 'インストーラー',
    'Tests in Archicad': 'Archicad でのテスト',
    'Build and bots': 'ビルドとボット',
    'Website': 'ウェブサイト',

    // Growth
    'Commits, issues and pull requests, and Discord messages per month, stacked, with the number of Discord members as a line, {first} to {last}. The table below lists every number.':
        '月ごとのコミット、Issue とプルリクエスト、Discord メッセージの積み上げグラフと、Discord メンバー数の折れ線（{first}〜{last}）。下の表にすべての数値があります。',
    'Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec': '1月 2月 3月 4月 5月 6月 7月 8月 9月 10月 11月 12月',
    '{month} {year}': '{year}年{month}',
    'Growth': '成長',
    'Total': '合計',
    'Growth chart. Left and Right arrow keys read the numbers month by month, Home and End jump to the first and last month, Esc hides them.':
        '成長グラフ。左右の矢印キーで月ごとの数値を読み、Home と End で最初と最後の月に移動し、Esc で数値を隠します。',
    'Growth since <em>2022.</em>': '<em>2022 年</em>からの成長。',
    'Everything that happens around Tapir each month, from the first commit at Enzyme to today. Only numbers are collected, never the text of a message.':
        'Enzyme での最初のコミットから今日まで、Tapir の周りで毎月起きていることのすべてです。集めるのは数値だけで、メッセージの本文は決して集めません。',
    '<i class="swatch layer-commits"></i>Commits': '<i class="swatch layer-commits"></i>コミット',
    '<i class="swatch layer-github"></i>Issues and pull requests': '<i class="swatch layer-github"></i>Issue とプルリクエスト',
    '<i class="swatch layer-discordMessages"></i>Discord messages': '<i class="swatch layer-discordMessages"></i>Discord メッセージ',
    '<i class="swatch swatch-line"></i>Discord members, right scale': '<i class="swatch swatch-line"></i>Discord メンバー（右目盛り）',
    'Per month, stacked, on a square-root scale so the early years stay visible. Commits by people, without merges and bots; Discord messages include threads and forum posts. Discord members are the people in the server at the end of each month, counted by when they joined; people who later left are not included.':
        '月ごとの積み上げで、初期の年も見えるように平方根の目盛りを使っています。コミットは人によるもので、マージとボットを除きます。Discord メッセージにはスレッドとフォーラムの投稿を含みます。Discord メンバーは各月末にサーバーにいた人数で、参加日で数えています。後で退出した人は含みません。',
    'Show the numbers as a table': '数値を表で表示',
    'Month': '月',
    'Issues opened': '作成された Issue',
    'Pull requests merged': 'マージされたプルリクエスト',
    'Discord members': 'Discord メンバー',

    // Help build it
    'Help build it': '開発に参加する',
    'Made a script your office uses? Share it, and any office can install it from the palette.':
        '事務所で使っているスクリプトを作りましたか？共有すれば、どの事務所でもパレットからインストールできます。',
    'How to share': '共有の方法',
    'Ask for a feature': '機能をリクエスト',
    'How features are requested, and what is being asked for now.': '機能のリクエスト方法と、いまリクエストされているもの。',
    'See the roadmap': 'ロードマップを見る',
    'Code': 'コード',
    'Write a command': 'コマンドを書く',
    'Get involved': '参加しよう',
    'We\'re building a motivated, diverse community around Archicad automation.':
        '私たちは Archicad の自動化を軸に、意欲的で多様なコミュニティを築いています。',
    'Say hello on Discord, and tell us what you automate in Archicad.':
        'Discord であいさつして、Archicad で何を自動化しているか教えてください。',
    'Join the Discord': 'Discord に参加',

    // On the map (user-map.js)
    "On the map": "マップ",
    "Where Tapir is <em>used.</em>": "Tapir が<em>使われている場所。</em>",
    "The towns people named on Discord, counted per town: never a name or a message. Type <code>/where</code> and your town in any Discord channel to put it on the map.": "Discord で皆さんが書いてくれた都市を、都市ごとに数えています。名前やメッセージは一切記録しません。Discord の任意のチャンネルで <code>/where</code> と都市名を入力すると、マップに載ります。",
    "People on the map": "マップ上の人数",
    "Countries": "国",
    "Towns": "都市",
    "Continents": "大陸",
    "A dot per town, larger where more people are. Land: Natural Earth.": "都市ごとに1つの点。人が多いほど大きくなります。陸地：Natural Earth。",
    "Add your town on Discord": "Discord であなたの都市を追加",
    "Show the countries": "国を表示",
    "Hide the countries": "国を隠す",
    "{place}, {country}: {count} person": "{place}、{country}：{count} 人",
    "{place}, {country}: {count} people": "{place}、{country}：{count} 人",
    "{count} person": "{count} 人",
    "{count} people": "{count} 人",
    "World map of where people use Tapir: {people} people in {countries} countries. The list below names every country.": "Tapir が使われている場所の世界地図：{countries} か国に {people} 人。下のリストにすべての国があります。",

    // The community test runner, easier to find
    '<b aria-hidden="true">4</b><strong>You test</strong><span>A comment on the pull request links the built add-on and asks the person who reported it to try it. Testers\' <a href="../test/">community test runners</a> try it in Archicad too, and post the result.</span>':
        '<b aria-hidden="true">4</b><strong>あなたがテスト</strong><span>プルリクエストのコメントにビルドされたアドオンへのリンクが載り、報告した人に試してもらうよう依頼します。テスターの <a href="../test/">community test runners</a> も Archicad で試し、結果を投稿します。</span>',
    'Testing often? The <a href="../test/">community test runner</a> tests open pull requests on your own Archicad while it is closed, leaves your Tapir in place and posts the result. It runs on Windows and macOS and needs Python and a GitHub account.':
        '頻繁にテストしますか？ <a href="../test/">community test runner</a> は、Archicad を閉じている間にオープンなプルリクエストをあなたの Archicad でテストし、インストール済みの Tapir はそのままにして、結果を投稿します。Windows と macOS で動作し、Python と GitHub アカウントが必要です。',
    'Test on your computer': 'あなたのコンピューターでテスト',
    'Lend your Archicad while you are away from it: the test runner tries new fixes in it and posts what it finds.':
        'Archicad を使っていない間に貸してください。test runner がそこで新しい修正を試し、見つけたことを投稿します。',
    'Set up the runner': 'runner を設定する',
    // Drawings
    'The About Tapir dialog':
        'About Tapir ダイアログ',
    '<strong>Tapir &gt; About Tapir...</strong> shows the version to put in the report.':
        '<strong>Tapir &gt; About Tapir...</strong> で、報告に書くバージョンが表示されます。',
    'The comment with the downloads':
        'ダウンロード付きのコメント',
    '<strong>The comment with the downloads.</strong> Pick the one for your Archicad version and system, here Archicad 29 on Windows.':
        '<strong>ダウンロード付きのコメント。</strong>あなたの Archicad のバージョンとシステムに合うものを選びます（ここでは Windows の Archicad 29）。',
    // links between the pages (website link map)
    'The project': 'プロジェクト',
    'Coming next': '近日公開',
    'What ships on Monday, what people are asking for, and how to ask for a feature.':
        '月曜日に出るもの、いま求められているもの、そして機能のリクエスト方法。',
    'Every download': 'すべてのダウンロード',
    'The installers, and how often each release, file and Archicad version is downloaded.':
        'インストーラーと、各リリース・各ファイル・各 Archicad バージョンのダウンロード数。',
    'See the downloads': 'ダウンロードを見る',
    'Where Tapir came from': 'Tapir の始まり',
    'Why it exists, how it started, the people behind it and how to support it.':
        'なぜあるのか、どう始まったのか、支えている人たち、そして支援の方法。',
    'Read the story': '経緯を読む',
    // Links to How Tapir works (dev/), the page for developers
    'The add-on is C++ on the Archicad API. How Tapir works shows where its code lives, how to build it and how to add a command.':
        'アドオンは Archicad API 上の C++ です。Tapir の仕組みでは、コードの場所、ビルド方法、コマンドの追加方法を紹介しています。',
    'For developers':
        '開発者向け',
});
