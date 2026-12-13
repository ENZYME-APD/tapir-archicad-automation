/* 日本語: the Docs page (docs/index.html). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad automation docs | Tapir': 'Archicad 自動化ドキュメント | Tapir',
    '<a href="../">Tapir</a> / Docs': '<a href="../">Tapir</a> / ドキュメント',

    // References
    'Tapir commands': 'Tapir コマンド',
    'Search by name, filter by the version a command came in, and open any command for its input and output schema and a Python example.':
        '名前で検索し、コマンドが追加されたバージョンで絞り込み、各コマンドの入力・出力スキーマと Python の例を表示できます。',
    'Open the reference': 'リファレンスを開く',

    // How it works
    'How it <em>works.</em>': '<em>仕組み。</em>',
    'Tapir is an Archicad add-on that turns native API functions into a stateless JSON server on port 19723. Anything that can send an HTTP request can drive Archicad.':
        'Tapir は、ネイティブの API 関数をポート 19723 上のステートレスな JSON サーバーにする Archicad アドオンです。HTTP リクエストを送れるものなら何でも Archicad を操作できます。',

    // Anatomy of a call
    'Anatomy of a call': '呼び出しの構造',
    'Every Tapir command is sent the same way; only <code>commandName</code> and <code>addOnCommandParameters</code> change. <a href="../start/#python">Your first Python script</a>':
        'Tapir のコマンドはどれも同じ方法で送ります。変わるのは <code>commandName</code> と <code>addOnCommandParameters</code> だけです。<a href="../start/#python">最初の Python スクリプト</a>',

    'Get started': 'はじめる',

    // The page head, Learn, References, Coverage and limits, Next step
    'The <em>docs.</em>': '<em>ドキュメント。</em>',
    'Guides to learn Tapir, references to look things up, and what Tapir covers of the Archicad API.':
        'Tapir を学ぶためのガイド、調べものに使うリファレンス、そして Tapir が Archicad API のどこまでをカバーしているか。',
    'Learn it <em>step by step.</em>': '<em>一歩ずつ</em>学ぶ。',
    'New to Tapir? Each guide goes from installing to a result in Archicad.':
        'Tapir は初めてですか？どのガイドもインストールから Archicad での結果までを扱います。',
    'No programming': 'プログラミング不要',
    'From download to your first script in about ten minutes.': 'ダウンロードから最初のスクリプトまで約 10 分。',
    'Install Tapir': 'Tapir をインストールする',
    'Run your first script': '最初のスクリプトを実行',
    'Connect an AI assistant': 'AI アシスタントを接続する',
    'Add more scripts': 'スクリプトを追加',
    'Write a script of your own': '自分のスクリプトを書く',
    'One task each': '1 つずつ課題を',
    'A whole task in Archicad, from start to finish, with the script that does it.':
        'Archicad での 1 つの作業を最初から最後まで、それを行うスクリプトとともに。',
    'Export properties to Excel': 'プロパティを Excel に書き出す',
    'Connect Grasshopper to Archicad': 'Grasshopper を Archicad に接続する',
    'Batch rename views': 'ビューを一括で名前変更する',
    'Number doors and windows by room': '部屋ごとにドアと窓に番号を付ける',
    'Your first Python script': '最初の Python スクリプト',
    'The videos': '動画',
    'Visual scripting': 'ビジュアルスクリプティング',
    'Read, change and create Archicad elements from Rhino, without writing code.':
        'コードを書かずに、Rhino から Archicad の要素を読み取り、変更し、作成します。',
    'Install the plugin': 'プラグインをインストールする',
    'One component per Archicad tool': 'Archicad のツールごとに 1 つのコンポーネント',
    'A first definition: one wall': '最初の定義：壁 1 枚',
    'Every component and its inputs': 'すべてのコンポーネントとその入力',
    'Plain words': '普段の言葉で',
    'Let an AI assistant read and change your model, or write a script for you.':
        'AI アシスタントにモデルを読み取らせて変更させたり、スクリプトを書かせたりします。',
    'Connect Claude, Codex or Antigravity': 'Claude、Codex、Antigravity を接続する',
    'Other AI apps and local models': 'その他の AI アプリとローカルモデル',
    'A first prompt': '最初のプロンプト',
    'Let an AI write a script': 'AI にスクリプトを書かせる',
    'References': 'リファレンス',
    'Look it <em>up.</em>': '<em>調べる。</em>',
    'When you know what you want to do: the names, the parameters and an example.':
        'やりたいことが決まっているときに：名前、パラメーター、例。',
    'Elements': '要素',
    'Views, layouts and the Navigator': 'ビュー、レイアウト、ナビゲーター',
    'Attributes': '属性',
    'Properties': 'プロパティ',
    'Classifications': '分類',
    'IFC': 'IFC',
    'All commands': 'すべてのコマンド',
    'Every component of the plugin with its inputs, outputs and the Tapir commands it calls, and the JSON keys of the tool components.':
        'プラグインの全コンポーネントの入力、出力、呼び出す Tapir コマンド、そしてツールコンポーネントの JSON キー。',
    'Python': 'Python',
    'The Python client': 'Python クライアント',
    '<span class="mono">multiconn_archicad</span> is Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers.':
        '<span class="mono">multiconn_archicad</span> は Tapir の公式 Python クライアントです。Tapir と公式のすべてのコマンドにメソッドがあり、パラメーターは送信前にチェックされ、応答には型が付きます。',
    'Its getting started page': '入門ページ',
    'Its documentation': 'ドキュメント',
    'On PyPI': 'PyPI',
    'For AI tools': 'AI ツール向け',
    'Docs for machines': '機械向けのドキュメント',
    'Every command with its schemas and example, in files an AI assistant or a script can read.':
        'すべてのコマンドのスキーマと例を、AI アシスタントやスクリプトが読めるファイルで。',
    'Coverage and limits': 'カバレッジと制限',
    'What it <em>covers.</em>': '<em>カバー範囲。</em>',
    'Four pages that answer whether Tapir reaches something, each kept up to date from the code.':
        'Tapir が何かに届くかどうかに答える 4 つのページ。どれもコードから最新の状態に保たれています。',
    'Where to check': '確認する場所',
    'Your question': '質問',
    'Where to look': '見る場所',
    'Can the Archicad API do it at all?': 'そもそも Archicad API でできるか？',
    '<a href="../limits/">API limits</a>: what people ask for that the Archicad API does not offer, with what to do instead.':
        '<a href="../limits/">API の制限</a>：要望が多いのに Archicad API にない機能と、その代わりにできること。',
    'Does Tapir use this function of the Archicad API?': 'Tapir は Archicad API のこの関数を使っているか？',
    '<a href="../api-coverage/">API coverage</a>: every function of the API and whether Tapir uses it, is working on it or skipped it, updated several times a day.':
        '<a href="../api-coverage/">API カバレッジ</a>：API の各関数と、Tapir が使っているか、対応中か、見送ったか。1 日に数回更新。',
    'Can a command change this setting of an element?': '要素のこの設定をコマンドで変更できるか？',
    '<a href="../field-coverage/">Field coverage</a>: the settings of each element type, and which a command has a key for.':
        '<a href="../field-coverage/">フィールドカバレッジ</a>：要素タイプごとの設定と、コマンドにキーがあるもの。',
    'Is there a Grasshopper component for this command?': 'このコマンドの Grasshopper コンポーネントはあるか？',
    '<a href="../gh-coverage/">Grasshopper coverage</a>: which commands have a component, and which inputs each component still lacks.':
        '<a href="../gh-coverage/">Grasshopper カバレッジ</a>：どのコマンドにコンポーネントがあり、各コンポーネントにまだどの入力がないか。',
    'Next step': '次のステップ',
    'Stuck?': '困ったら',
    'Ask on Discord': 'Discord で質問',
    'Architects, developers and the maintainers answer there. Or open an issue on GitHub.':
        '建築家、開発者、メンテナーが答えてくれます。GitHub で issue を作成することもできます。',
    'Join Discord': 'Discord に参加する',
    'Open an issue': 'Issue を作成する',
    'Tapir\'s documentation: guides and tutorials, every JSON command, the Grasshopper components, the Python client, what Tapir covers of the Archicad API, and how a call to Tapir works.':
        'Tapir のドキュメント：ガイドとチュートリアル、すべての JSON コマンド、Grasshopper コンポーネント、Python クライアント、Tapir がカバーする Archicad API、そして Tapir の呼び出し方。',
    // What to do with each code box
    'What a script sends': 'スクリプトが送るもの',
    'What Archicad answers': 'Archicad の応答',
    'Coming from Dynamo?': 'Dynamo から移行する方へ',
    'Looking for macros?': 'マクロをお探しですか？',
    // links between the pages (website link map)
    'When Tapir does not load': 'Tapir が読み込まれないとき',
    'Looking for a page of this website? <a href="../pager/">Pager</a> shows every page, and the pages that lead to it.': 'このサイトのページをお探しですか？<a href="../pager/">Pager</a>に、すべてのページと、そこへ通じるページが載っています。',
    'Want to see how the pieces fit together, or work on Tapir itself? <a href="../how-it-works/">How Tapir works</a> draws them on one page, with a map of the code.':
        '各部分がどうつながっているかを知りたい、または Tapir そのものに取り組みたいですか？<a href="../how-it-works/">Tapir の仕組み</a>では、それらを 1 ページに図示し、コードの地図も載せています。'
});
