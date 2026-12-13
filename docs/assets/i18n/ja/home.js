/* 日本語: the home page (index.html and the texts home.js shows). See ../README.md.
   The labels of the floor plan sit in boxes of a fixed width: keep them as short as the English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Tapir – free Archicad add-on: Python scripts, AI and Grasshopper':
        'Tapir – 無料の Archicad アドオン：Python スクリプト、AI、Grasshopper',
    'Tapir is a free, open-source Archicad add-on: hundreds of extra JSON commands, a palette that runs scripts in one click, and a Grasshopper plugin.':
        'Tapir は無料でオープンソースの Archicad アドオンです。数百の追加 JSON コマンド、ワンクリックでスクリプトを実行するパレット、そして Grasshopper プラグインを備えています。',

    // The hero
    'Automation for Archicad': 'Archicad のための自動化',
    'Archicad, on <em>autopilot.</em>': 'Archicad を<em>自動操縦に。</em>',
    'Number every door along a line. Colour the model by any property. Check a project before it goes out. Tapir adds hundreds of commands to Archicad and a palette that runs scripts in one click, and lets AI assistants such as Claude work in your model.':
        '線に沿ってすべてのドアに番号を付ける。任意のプロパティでモデルを色分けする。提出前にプロジェクトをチェックする。Tapir は Archicad に数百のコマンドと、ワンクリックでスクリプトを実行するパレットを追加します。さらに、Claude などの AI アシスタントがモデルの中で作業できるようになります。',
    'Download the Tapir Installer': 'Tapir Installer をダウンロード',
    'Download <span class="os">Windows</span>': 'ダウンロード <span class="os">Windows</span>',
    'Download <span class="os">macOS</span>': 'ダウンロード <span class="os">macOS</span>',
    '100% free': '完全無料',
    'Open source (MIT)': 'オープンソース (MIT)',
    'Watch the tutorials': 'チュートリアルを見る',
    'Then run the installer, start Archicad and follow <a href="start/">Get started</a> to your first script, in about ten minutes.':
        'インストーラーを実行して Archicad を起動したら、<a href="start/">はじめる</a>に沿って最初のスクリプトまで進みましょう。約 10 分です。',
    'All downloads': 'すべてのダウンロード',

    // The floor-plan demo (the script names stay English, as in the palette)
    'running…': '実行中…',
    'Ground Floor · 1:100': '1階 · 1:100',
    'Try a built-in script': '組み込みスクリプトを試す',
    'Script': 'スクリプト',
    'Run': '実行',
    '6 doors numbered D01–D06': '6 つのドアに番号 D01–D06',
    '6 zones coloured by area': '6 つのゾーンを面積で色分け',
    '3 problems found': '3 件の問題を検出',
    '<b>Automatic Numbering Based on Polyline</b> · 6 doors numbered D01–D06':
        '<b>Automatic Numbering Based on Polyline</b> · 6 つのドアに番号 D01–D06',
    'A floor plan of six rooms on which a script numbers the doors, colours the rooms by area or marks problems':
        '6 部屋の平面図。スクリプトがドアに番号を付け、部屋を面積で色分けし、または問題を示します',
    'Studio · 24 m²': 'スタジオ · 24 m²',
    'Office · 18 m²': '事務室 · 18 m²',
    'Meeting · 32 m²': '会議室 · 32 m²',
    'WC · 9 m²': 'トイレ · 9 m²',
    'Store · 14 m²': '倉庫 · 14 m²',
    'Kitchen · 28 m²': 'キッチン · 28 m²',
    'Corridor': '廊下',
    'Studio': 'スタジオ',
    'Office': '事務室',
    'Meeting': '会議室',
    'WC': 'トイレ',
    'Store': '倉庫',
    'Kitchen': 'キッチン',
    'Zone number used twice': 'ゾーン番号が重複',
    'Door without an ID': 'ID のないドア',
    'Unclassified object': '未分類のオブジェクト',
    'Zone area': 'ゾーン面積',
    'under 15 m²': '15 m² 未満',
    '15 to 25 m²': '15〜25 m²',
    'over 25 m²': '25 m² 超',

    // The figures
    'Tapir in figures': '数字で見る Tapir',
    'JSON commands': 'JSON コマンド',
    'Archicad versions, <span data-live-value="archicad-range"></span>': 'Archicad バージョン (<span data-live-value="archicad-range"></span>)',
    'Of the Archicad API': 'Archicad API のカバー率',
    'Of element settings a command can set': 'コマンドで設定できる要素設定',
    'Scripts to install': 'インストールできるスクリプト',
    'Weekly': '毎週',
    'Yearly|Monthly|Biweekly': '毎年|毎月|隔週',
    'A new release every Monday': '毎週月曜に新しいリリース',

    // How it works (the same drawing as on the Docs page)
    'How it works': '仕組み',
    'How it <em>works.</em>': '<em>仕組み。</em>',
    'Tapir is an add-on that runs inside Archicad. Grasshopper, Python scripts and AI assistants send it commands, and it carries them out in the open project.':
        'Tapir は Archicad の中で動くアドオンです。Grasshopper、Python スクリプト、AI アシスタントがコマンドを送り、Tapir が開いているプロジェクトでそれを実行します。',
    'Grasshopper, Python scripts and AI tools send JSON over HTTP to the Tapir Add-On, which calls Archicad\'s C++ API on the BIM model.':
        'Grasshopper、Python スクリプト、AI ツールが HTTP で JSON を Tapir アドオンに送り、アドオンが BIM モデルに対して Archicad の C++ API を呼び出します。',
    '<strong>Grasshopper</strong><span>The tapir components</span>': '<strong>Grasshopper</strong><span>tapir コンポーネント</span>',
    '<strong>Python scripts</strong><span>The palette, or your own</span>': '<strong>Python スクリプト</strong><span>パレットのもの、または自作</span>',
    '<strong>AI and MCP</strong><span>Assistants and MCP servers</span>': '<strong>AI と MCP</strong><span>アシスタントと MCP サーバー</span>',
    '↓ JSON over HTTP ↓': '↓ HTTP で JSON ↓',
    '<strong>Tapir Add-On</strong><span>A stateless JSON layer: one command per request</span>':
        '<strong>Tapir アドオン</strong><span>ステートレスな JSON 層：1 リクエストに 1 コマンド</span>',
    '<strong>Archicad</strong><span>The BIM model and its C++ API</span>': '<strong>Archicad</strong><span>BIM モデルとその C++ API</span>',

    // Four ways in
    'Four ways in': '4 つの入口',
    'Start where you <em>already work.</em>': '<em>いつもの環境</em>から始めましょう。',
    'Three of the four need no programming. All of them use the same commands.':
        '4 つのうち 3 つはプログラミング不要です。どれも同じコマンドを使います。',
    'For architects': '建築家向け',
    'Scripts in the palette': 'パレットのスクリプト',
    'Open the Tapir palette, pick a script and press Run Script. The built-in scripts are there from the start, and more are shared by the community.':
        'Tapir パレットを開き、スクリプトを選んで Run Script を押します。組み込みスクリプトは最初から入っており、コミュニティがさらに多くを共有しています。',
    'Browse scripts': 'スクリプトを見る',
    'For everyone': 'すべての人に',
    'An AI assistant': 'AI アシスタント',
    'Connect Claude, Codex, Antigravity or a local model through the Tapir MCP server, then ask in plain words: list the walls, fill in properties, check the model.':
        'Tapir MCP サーバーを通じて Claude、Codex、Antigravity またはローカルモデルを接続し、普段の言葉で頼みます。壁の一覧、プロパティの入力、モデルのチェックなど。',
    'Connect an AI assistant': 'AI アシスタントを接続する',
    'For computational designers': 'コンピュテーショナルデザイナー向け',
    'The <span class="mono">tapir</span> package in Rhino\'s Package Manager. Walls, doors, windows and more as components that read and change the model, with the names of Archicad\'s settings dialogs.':
        'Rhino の Package Manager にある <span class="mono">tapir</span> パッケージ。壁、ドア、窓などを、モデルを読み取り変更するコンポーネントとして、Archicad の設定ダイアログと同じ名前で使えます。',
    'Grasshopper guide': 'Grasshopper ガイド',
    'For developers': '開発者向け',
    'Python and the JSON API': 'Python と JSON API',
    'Every command answers on port 19723, each with a schema and an example. Python\'s standard library is enough.':
        'すべてのコマンドはポート 19723 で応答し、それぞれにスキーマと例があります。Python の標準ライブラリだけで十分です。',
    'Command reference': 'コマンドリファレンス',

    // What it does
    'What it does': 'できること',
    'Six jobs it <em>already does.</em>': '<em>すでにできる</em> 6 つの仕事。',
    'Five built-in scripts of the Tapir palette and one workflow script, each a short Python file you can read and change.':
        'Tapir パレットの組み込みスクリプト 5 つとワークフロースクリプト 1 つ。どれも読んで変更できる短い Python ファイルです。',
    'Built-in script': '組み込みスクリプト',
    'Workflow': 'ワークフロー',
    'Changes the model': 'モデルを変更',
    'In the palette:': 'パレットでの名前：',
    'How to run it': '実行方法',
    'Its code': 'コード',
    'Read only': '読み取りのみ',
    'Writes files': 'ファイルを書き出し',
    'Number elements along a line': '線に沿って要素に番号を付ける',
    'Select a polyline and the doors, zones or objects to number. Each one gets its Element ID in the order the polyline passes it.':
        'ポリラインと、番号を付けるドア、ゾーン、オブジェクトを選択します。ポリラインが通過する順に、それぞれに Element ID が付きます。',
    'Colour the model by a property': 'プロパティでモデルを色分け',
    'Pick a property; every element gets a colour for its value, with a legend of the values and how many elements have each. Number values can be grouped into ranges.':
        'プロパティを選ぶと、各要素がその値に応じた色になり、値とそれぞれの要素数を示す凡例が付きます。数値は範囲ごとにまとめられます。',
    'Check a project before it goes out': '提出前にプロジェクトをチェック',
    'Lists elements without an ID, zones with the same number, unclassified and duplicate elements, empty stories and unused layers. Export the list to Excel or turn it into Issues.':
        'ID のない要素、同じ番号のゾーン、未分類や重複した要素、空のフロア、使われていないレイヤーを一覧にします。一覧は Excel に書き出すか、Issues にできます。',
    'Publish on a schedule': 'スケジュールで発行',
    'Publishes the chosen Publisher Sets now or on a schedule, every few hours or daily at a set time. It can receive the Teamwork changes and update the drawings first, and logs every run.':
        '選んだ Publisher Sets を今すぐ、または数時間ごとや毎日決まった時刻にスケジュールで発行します。先に Teamwork の変更を受信して図面を更新でき、毎回の実行を記録します。',
    'Tidy up the View Map': 'View Map を整理',
    'Finds the views that are neither placed on a layout nor published, and moves the ones you choose into a separate folder that keeps their folder structure.':
        'レイアウトに配置されておらず発行もされていないビューを見つけ、選んだものをフォルダ構成を保ったまま別のフォルダに移動します。',
    'Export the model to OBJ': 'モデルを OBJ に書き出し',
    'Writes the 3D model, or only the selected elements, to a Wavefront OBJ file, one object per element, for Blender and other tools.':
        '3D モデル、または選択した要素だけを、要素ごとに 1 オブジェクトの Wavefront OBJ ファイルに書き出します。Blender などのツール向けです。',

    // What you can do today
    'What you can do today': '今日からできること',
    'What you can do <em>today.</em>': '<em>今日から</em>できること。',
    'Twelve kinds of work offices automate with Tapir, from a palette script to a Grasshopper definition. Each leads to its tutorial, script or guide.':
        '事務所が Tapir で自動化している 12 種類の仕事。パレットのスクリプトから Grasshopper の定義まで。それぞれのチュートリアル、スクリプト、ガイドにつながります。',
    'Property management': 'プロパティ管理',
    'Read and update the properties of hundreds of elements in seconds.': '数百の要素のプロパティを数秒で読み取り、更新します。',
    'Geometry generation': 'ジオメトリ生成',
    'Create walls, slabs and beams from Python, with the settings you choose.': '壁、スラブ、梁を、選んだ設定で Python から作成します。',
    'Quantity take-offs': '数量拾い',
    'Material and element quantities for reports, straight from the model.': 'レポート用の材料と要素の数量を、モデルから直接取得します。',
    'AI assistants (MCP)': 'AI アシスタント (MCP)',
    'Let an AI assistant read and change your model through a Tapir MCP server.': 'Tapir MCP サーバーを通じて、AI アシスタントにモデルを読み取り・変更させます。',
    'BCF issue tracking': 'BCF による課題管理',
    'Create and track issues and exchange them as BCF files from Python.': 'Python から課題を作成・追跡し、BCF ファイルとしてやり取りします。',
    'Classification mapping': '分類のマッピング',
    'Classify elements by naming conventions or by rules on their geometry.': '命名規則やジオメトリのルールで要素を分類します。',
    'Views and layouts': 'ビューとレイアウト',
    'Script views, sections and the Layout Book.': 'ビュー、断面図、Layout Book をスクリプトで操作します。',
    'Model checking': 'モデルチェック',
    'Find missing values and elements that break the office\'s standards.': '欠けている値や、事務所の基準に反する要素を見つけます。',
    'Office workflows': '事務所のワークフロー',
    'Python scripts made for your office\'s standards, run from the palette.': '事務所の基準に合わせて作った Python スクリプトを、パレットから実行します。',
    'Grasshopper links': 'Grasshopper との連携',
    'Connect Rhino and Grasshopper definitions to native Archicad elements.': 'Rhino と Grasshopper の定義をネイティブの Archicad 要素につなぎます。',
    'Element filtering': '要素のフィルタリング',
    'Select elements by type, layer, classification or nested properties.': 'タイプ、レイヤー、分類、入れ子のプロパティで要素を選択します。',
    'Bulk renaming': '一括名前変更',
    'Rename views, layouts and Publisher Sets to match the project\'s standards.': 'ビュー、レイアウト、Publisher Sets の名前をプロジェクトの基準に合わせて変更します。',

    // Your first script
    'Your first script': '最初のスクリプト',
    'One file, <em>run from the palette.</em>': 'ファイル 1 つ、<em>パレットから実行。</em>',
    'Save this as <code>CountWalls.py</code> in <code>Documents/Tapir/custom-scripts</code>, pick it in the Tapir palette and click <em>Run Script</em>. It uses <code>multiconn_archicad</code>, Tapir\'s official Python client, which the palette installs for you on the first run.':
        'これを <code>Documents/Tapir/custom-scripts</code> に <code>CountWalls.py</code> として保存し、Tapir パレットで選んで <em>Run Script</em> をクリックします。Tapir の公式 Python クライアント <code>multiconn_archicad</code> を使い、初回の実行時にパレットがインストールします。',
    'No package, or another language? Every command is plain JSON on <code>http://127.0.0.1:19723</code>: <a href="start/#without-packages">Get started</a> shows how.':
        'パッケージなしで、またはほかの言語で使いたい場合は？どのコマンドも <code>http://127.0.0.1:19723</code> に送るただの JSON です。方法は<a href="start/#without-packages">はじめる</a>で説明しています。',
    'Your first Python script, step by step': '最初の Python スクリプトをステップごとに',

    // More
    'More': 'さらに',
    'Try it on <em>your project.</em>': '<em>あなたのプロジェクト</em>で試す。',
    'Ask an AI, run a script or follow a tutorial. Also here: <a href="docs/">the reference</a>, <a href="scripts/share/">sharing your own scripts</a> and <a href="about/">the people who build Tapir</a>.':
        'AI に頼む、スクリプトを実行する、チュートリアルに沿って進める。ほかに <a href="docs/">リファレンス</a>、<a href="scripts/share/">自作スクリプトの共有</a>、<a href="about/">Tapir をつくる人たち</a> もあります。',
    'Ask an AI to do it': 'AI に任せる',
    'Ask in plain words; the AI reads and changes your project through the free Tapir MCP server and asks you before each step. No Collaborate or Max plan needed.':
        'ふだんの言葉で頼むと、AI が無料の Tapir MCP サーバーを通じてプロジェクトを読み取り変更し、各ステップの前に確認します。Collaborate や Max のプランは不要です。',
    'Run a ready-made script': '用意されたスクリプトを実行',
    'Free scripts shared by architects, each checked to work in any office. Install them from the Script Manager in the Tapir palette.':
        '建築家が共有した無料のスクリプトで、どの事務所でも動くよう一つずつ確認されています。Tapir パレットの Script Manager からインストールできます。',
    'Automate a real task': '実際の作業を自動化',
    'Step by step: export properties to Excel, number doors and windows by zone, rename views, connect Grasshopper.':
        '手順を追って：プロパティを Excel に書き出す、ゾーンごとにドアと窓に番号を付ける、ビューの名前を変える、Grasshopper をつなぐ。',
    'See the tutorials': 'チュートリアルを見る',
    'Install Tapir': 'Tapir をインストール',
    'The installer finds your Archicad versions and adds the Tapir palette. Your first script runs in ten minutes, with no programming.':
        'インストーラーが Archicad のバージョンを見つけて Tapir パレットを追加します。最初のスクリプトは 10 分で、プログラミングなしで動きます。',
    'New here?': 'はじめての方へ',

    // Before and after of the six jobs
    'Before': '変更前',
    'After': '変更後',
    // What to do with each code box
    'Save as CountWalls.py in Documents/Tapir/custom-scripts': 'CountWalls.py として Documents/Tapir/custom-scripts に保存',
    // Links to How Tapir works (dev/), the page for developers
    'Working on Tapir itself? <a href="dev/">How Tapir works</a> follows each of these pieces into its code.':
        'Tapir そのものを開発しますか？<a href="dev/">Tapir の仕組み</a>では、これらの各部分をコードまでたどれます。',
});
