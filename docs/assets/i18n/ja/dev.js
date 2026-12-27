/* 日本語: the How Tapir works page (dev/index.html). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'How Tapir works: Archicad, the add-on, MCP, Python and Grasshopper | Tapir':
        'Tapir の仕組み：Archicad、アドオン、MCP、Python、Grasshopper | Tapir',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / How Tapir works':
        '<a href="../">Tapir</a> / <a href="../docs/">ドキュメント</a> / Tapir の仕組み',
    'How Tapir <em>works.</em>': 'Tapir の<em>仕組み。</em>',
    'An AI assistant, a Python script and Grasshopper all send the same JSON message to Archicad on port 19723, where the Tapir Add-On answers more than 800 commands. This page shows how the pieces connect, where each one lives in the code, how to build your own and what happens to your pull request.':
        'AI アシスタントも Python スクリプトも Grasshopper も、ポート 19723 の Archicad に同じ JSON メッセージを送ります。そこで Tapir アドオンが 800 以上のコマンドに応答します。このページでは、各部分がどうつながり、コードのどこにあるか、自分でビルドする方法、そしてあなたのプルリクエストがどうなるかを示します。',
    'How the pieces of Tapir fit together: the add-on inside Archicad, the MCP server, the Python client multiconn_archicad and the Grasshopper plugin all use one JSON port. With a map of the repository, for developers.':
        'Tapir の各部分の関係：Archicad 内のアドオン、MCP サーバー、Python クライアント multiconn_archicad、Grasshopper プラグインは、どれも 1 つの JSON ポートを使います。開発者向けのリポジトリの地図付き。',

    // The diagram
    'Three ways in, <em>one door.</em>': '入口は三つ、<em>扉は一つ。</em>',
    '<strong>AI assistant</strong><span>Claude, Codex, Cursor, a local model</span>':
        '<strong>AI アシスタント</strong><span>Claude、Codex、Cursor、ローカルモデル</span>',
    '<strong>Tapir MCP server</strong><span>Started by the AI app with uvx, built on multiconn_archicad</span>':
        '<strong>Tapir MCP サーバー</strong><span>AI アプリが uvx で起動。multiconn_archicad の上に構築</span>',
    '<strong>Grasshopper</strong><span>In Rhino, with the tapir plugin</span>':
        '<strong>Grasshopper</strong><span>Rhino で、tapir プラグインを使用</span>',
    'JSON over HTTP, from C#': 'C# から HTTP で JSON',
    '<strong>Python script</strong><span>Yours, built-in or from the Script Manager</span>':
        '<strong>Python スクリプト</strong><span>自作、組み込み、または Script Manager から</span>',
    '<strong>multiconn_<wbr>archicad</strong><span>The official Python client (or plain JSON)</span>':
        '<strong>multiconn_<wbr>archicad</strong><span>公式 Python クライアント（または素の JSON）</span>',
    '<strong>Official commands</strong><span>Built into Archicad by Graphisoft</span>':
        '<strong>公式コマンド</strong><span>Graphisoft が Archicad に組み込んだもの</span>',
    '<strong>Tapir Add-On</strong><span>C++, 800+ commands in the namespace TapirCommand</span>':
        '<strong>Tapir アドオン</strong><span>C++、名前空間 TapirCommand に 800 以上のコマンド</span>',
    'calls': '呼び出す',
    '<strong>Archicad API</strong><span>The C++ DevKit</span>':
        '<strong>Archicad API</strong><span>C++ の DevKit</span>',
    'reads and writes': '読み書きする',
    '<strong>Your open project</strong><span>Walls, doors, properties, views, layouts</span>':
        '<strong>開いているプロジェクト</strong><span>壁、ドア、プロパティ、ビュー、レイアウト</span>',
    'Archicad runs the official commands itself, and hands every <code>API.ExecuteAddOnCommand</code> request whose namespace is <code>TapirCommand</code> to the Tapir Add-On. The Tapir palette, which the add-on adds to Archicad, runs Python scripts with uv, and they reach Archicad through the same port.':
        'Archicad は公式コマンドを自分で実行し、名前空間が <code>TapirCommand</code> の <code>API.ExecuteAddOnCommand</code> リクエストはすべて Tapir アドオンに渡します。 アドオンが Archicad に追加する Tapir パレットは Python スクリプトを uv で実行し、そのスクリプトも同じポートから Archicad に届きます。',
    'An AI assistant through the Tapir MCP server, Grasshopper, and a Python script through multiconn_archicad all send JSON over HTTP to Archicad on port 19723. Archicad runs official commands on the open project itself, and hands Tapir commands to the Tapir Add-On, which reads and writes the project through Archicad\'s C++ API.':
        'Tapir MCP サーバーを通る AI アシスタント、Grasshopper、multiconn_archicad を通る Python スクリプトは、どれも HTTP で JSON を Archicad のポート 19723 に送ります。Archicad は公式コマンドを開いているプロジェクトに対して自分で実行し、Tapir コマンドは Tapir アドオンに渡します。アドオンは Archicad の C++ API を通じてプロジェクトを読み書きします。',

    // The message
    'The message': 'メッセージ',
    'Every sender writes the same <em>message.</em>': 'どの送り手も<em>同じメッセージ。</em>',
    'Archicad has a small web server built in. A Tapir command is wrapped in the official command <code>API.ExecuteAddOnCommand</code>, with the namespace <code>TapirCommand</code>; only <code>commandName</code> and <code>addOnCommandParameters</code> change from one command to the next.':
        'Archicad には小さな Web サーバーが組み込まれています。Tapir コマンドは名前空間 <code>TapirCommand</code> とともに公式コマンド <code>API.ExecuteAddOnCommand</code> に包まれます。コマンドごとに変わるのは <code>commandName</code> と <code>addOnCommandParameters</code> だけです。',
    '<strong>Port.</strong> The first Archicad you open listens on 19723, and the next ones on the next free ports, up to 19743. <span class="mono">multiconn_archicad</span> finds them all.':
        '<strong>ポート。</strong>最初に開いた Archicad は 19723 で待ち受け、次からは空いている次のポートを 19743 まで使います。<span class="mono">multiconn_archicad</span> はそのすべてを見つけます。',
    '<strong>Two kinds of command.</strong> Official commands such as <code>API.GetElementsByType</code> are built into Archicad. Tapir\'s, such as <a href="../archicad-addon/#GetDetailsOfElements"><code>GetDetailsOfElements</code></a> and <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a>, are there only while the add-on is loaded.':
        '<strong>2 種類のコマンド。</strong><code>API.GetElementsByType</code> などの公式コマンドは Archicad に組み込まれています。<a href="../archicad-addon/#GetDetailsOfElements"><code>GetDetailsOfElements</code></a> や <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a> などの Tapir のコマンドは、アドオンが読み込まれている間だけ使えます。',
    '<strong>On your computer.</strong> Every request goes to 127.0.0.1; an AI app sees only what the MCP server hands it.':
        '<strong>お使いのコンピュータ上で。</strong>リクエストはすべて 127.0.0.1 に送られます。AI アプリに見えるのは、MCP サーバーが渡したものだけです。',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> No Tapir loaded?</strong> Archicad still answers its official commands, but refuses Tapir\'s. Check that Tapir is listed in Options &gt; Add-On Manager.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tapir が読み込まれていない？</strong>Archicad は公式コマンドには応答しますが、Tapir のコマンドは拒否します。Options &gt; Add-On Manager に Tapir が表示されているか確認してください。',
    'What is sent, and what Archicad answers': '送るものと Archicad の応答',

    // The pieces
    'The pieces': '構成要素',
    'Who builds <em>what.</em>': '誰が<em>何を作るか。</em>',
    'The MCP server and <span class="mono">multiconn_archicad</span> are projects of their own, published on PyPI; the rest is in Tapir\'s repository.':
        'MCP サーバーと <span class="mono">multiconn_archicad</span> は独立したプロジェクトで、PyPI で公開されています。それ以外は Tapir のリポジトリにあります。',
    'Piece': '構成要素',
    'What it does': '役割',
    'Where': '場所',
    'Tapir Add-On': 'Tapir アドオン',
    'Adds 800+ JSON commands to Archicad, and the Tapir menu, palette and updates.':
        'Archicad に 800 以上の JSON コマンドと、Tapir のメニュー、パレット、アップデートを追加します。',
    'Grasshopper plugin': 'Grasshopper プラグイン',
    'Components in Rhino\'s Grasshopper that send Tapir and official commands.':
        'Tapir のコマンドと公式コマンドを送る、Rhino の Grasshopper のコンポーネント。',
    'Palette scripts': 'パレットのスクリプト',
    'The built-in scripts packed into the add-on, and the scripts people share for the Script Manager.':
        'アドオンに同梱された組み込みスクリプトと、Script Manager 向けにみんなが共有するスクリプト。',
    'Tapir Installer': 'Tapir Installer',
    'Finds the Archicad versions on a computer and installs the add-on for each; it also runs the updates.':
        'コンピュータ上の Archicad のバージョンを見つけ、それぞれにアドオンをインストールします。アップデートも行います。',
    'This website': 'このウェブサイト',
    'The guides, and the references that are generated from the code every week.':
        'ガイドと、毎週コードから生成されるリファレンス。',
    'The official Python client: a method for every command, parameters checked before they are sent, typed answers, one or many Archicads.':
        '公式 Python クライアント。すべてのコマンドにメソッドがあり、パラメーターは送信前にチェックされ、応答には型が付き、1 つでも複数でも Archicad を扱えます。',
    'PyPI, its own repository': 'PyPI、独自のリポジトリ',
    '<a href="../mcp/">Tapir MCP server</a>': '<a href="../mcp/">Tapir MCP サーバー</a>',
    'Lets an AI app use Tapir\'s commands as tools while you chat.':
        'チャットの間に、AI アプリが Tapir のコマンドをツールとして使えるようにします。',
    'PyPI (<span class="mono">tapir-archicad-mcp</span>), its own repository':
        'PyPI（<span class="mono">tapir-archicad-mcp</span>）、独自のリポジトリ',
    'Archicad\'s JSON API and DevKit': 'Archicad の JSON API と DevKit',
    'Archicad\'s built-in JSON server, and the C++ API the add-on is compiled against, one DevKit per Archicad version.':
        'Archicad 組み込みの JSON サーバーと、アドオンのコンパイルに使う C++ API。Archicad のバージョンごとに DevKit が 1 つあります。',
    'Graphisoft; the build downloads it': 'Graphisoft。ビルド時にダウンロード',

    // Which way in
    'Which way in': 'どの入口から',
    'Pick the way that <em>suits you.</em>': '自分に<em>合う方法を選ぶ。</em>',
    'All of them end at the same commands, so pick by how you like to work.':
        'どれも同じコマンドにたどり着くので、好きな作業のしかたで選んでください。',
    'Chat': 'チャット',
    'The Tapir MCP server': 'Tapir MCP サーバー',
    'Ask Claude, Codex or Cursor in plain words. It takes about ten minutes to set up, and the AI asks before each change.':
        'Claude、Codex、Cursor に普段の言葉で頼みます。設定は 10 分ほどで、AI は変更のたびに確認します。',
    'Set it up': '設定する',
    'Visual': 'ビジュアル',
    'The Grasshopper plugin': 'Grasshopper プラグイン',
    'Install <span class="mono">tapir</span> from Rhino\'s Package Manager and connect components, with no code.':
        'Rhino の Package Manager から <span class="mono">tapir</span> をインストールし、コードを書かずにコンポーネントをつなぎます。',
    'Read the guide': 'ガイドを読む',
    'Python with multiconn_archicad': 'multiconn_archicad で Python',
    'For a task you repeat. Save the script in Documents/Tapir/custom-scripts and run it from the Tapir palette or a terminal. A quick test needs only Python\'s standard library and the message above.':
        '繰り返す作業に。スクリプトを Documents/Tapir/custom-scripts に保存し、Tapir パレットかターミナルから実行します。ちょっと試すだけなら、Python の標準ライブラリと上のメッセージだけで足ります。',
    'Write a first script': '最初のスクリプトを書く',
    'Extend': '拡張',
    'A command of your own': '自分のコマンド',
    'When no command does what you need: C++ in <span class="mono">archicad-addon/Sources/</span>, built for every Archicad version.':
        '必要なことをするコマンドがないときに：<span class="mono">archicad-addon/Sources/</span> の C++ で書き、Archicad の全バージョン向けにビルドします。',
    'See the steps': '手順を見る',

    // A round trip
    'A round trip': '往復の流れ',
    'From a question to an <em>answer.</em>': '質問から<em>答えまで。</em>',
    'You ask Claude which doors on the ground floor have no fire rating. This happens before the answer appears.':
        '1 階のドアのうち防火等級のないものを Claude に尋ねたとします。答えが表示されるまでに、次のことが起こります。',
    '<b aria-hidden="true">1</b><strong>Claude picks a tool</strong><span>It needs data from Archicad, so it picks a tool of the Tapir MCP server and asks you to allow it.</span>':
        '<b aria-hidden="true">1</b><strong>Claude がツールを選ぶ</strong><span>Archicad のデータが必要なので、Tapir MCP サーバーのツールを選び、使ってよいか確認します。</span>',
    '<b aria-hidden="true">2</b><strong>The server builds the command</strong><span>It turns the tool call into a Tapir command with <span class="mono">multiconn_archicad</span>, which checks the parameters against the command\'s schema.</span>':
        '<b aria-hidden="true">2</b><strong>サーバーがコマンドを組み立てる</strong><span><span class="mono">multiconn_archicad</span> でツールの呼び出しを Tapir コマンドに変えます。パラメーターはコマンドのスキーマに照らしてチェックされます。</span>',
    '<b aria-hidden="true">3</b><strong>The message goes to the port</strong><span>The JSON message is sent to 127.0.0.1:19723, on your own computer.</span>':
        '<b aria-hidden="true">3</b><strong>メッセージがポートへ</strong><span>JSON メッセージは、お使いのコンピュータ上の 127.0.0.1:19723 に送られます。</span>',
    '<b aria-hidden="true">4</b><strong>Archicad hands it to Tapir</strong><span>It sees <code>API.ExecuteAddOnCommand</code> with the namespace <code>TapirCommand</code> and passes it to the add-on.</span>':
        '<b aria-hidden="true">4</b><strong>Archicad が Tapir に渡す</strong><span>名前空間 <code>TapirCommand</code> の <code>API.ExecuteAddOnCommand</code> を受け取り、アドオンに渡します。</span>',
    '<b aria-hidden="true">5</b><strong>Tapir reads the model</strong><span>The add-on\'s C++ code runs the command, such as <code>GetDetailsOfElements</code>, and reads the doors and their properties through Archicad\'s API.</span>':
        '<b aria-hidden="true">5</b><strong>Tapir がモデルを読む</strong><span>アドオンの C++ コードが <code>GetDetailsOfElements</code> などのコマンドを実行し、Archicad の API を通じてドアとそのプロパティを読み取ります。</span>',
    '<b aria-hidden="true">6</b><strong>The answer comes back</strong><span>The answer goes back the same way, and Claude writes the table. A change, once you allow it, makes the same trip with a command that writes.</span>':
        '<b aria-hidden="true">6</b><strong>答えが戻る</strong><span>応答は同じ道を戻り、Claude が表を書きます。変更も、許可すれば、書き込むコマンドで同じ道をたどります。</span>',

    // The repository
    'The repository': 'リポジトリ',
    'Where things <em>live.</em>': 'どこに<em>何があるか。</em>',

    // Where things live: the finder
    'Each arrow carries a JSON request, and the answer comes back along the same arrow. Pick a box to find its code.':
        '矢印はそれぞれ JSON リクエストを運び、応答は同じ矢印を通って戻ってきます。ボックスを選ぶと、そのコードが見つかります。',
    'Pick a piece to see its folders and files. A file opens at the line to read first, straight from <code>main</code> on GitHub.':
        '部分を選ぶと、そのフォルダーとファイルが表示されます。ファイルは GitHub の <code>main</code> から直接、最初に読むべき行で開きます。',
    'Archicad API': 'Archicad API',
    'JSON port': 'JSON ポート',
    'Python scripts': 'Python スクリプト',
    'Tapir MCP server': 'Tapir MCP サーバー',
    'Tests': 'テスト',
    'Website': 'ウェブサイト',
    'Open it to fix a command or add one. The same C++ is built for every Archicad version.':
        'コマンドを修正・追加するときに開きます。同じ C++ が Archicad の全バージョン向けにビルドされます。',
    'Every command is registered here, with the version it came in and its description.':
        'すべてのコマンドがここで、導入されたバージョンと説明とともに登録されます。',
    'The smallest command, from its name to its answer: read it first.':
        'いちばん小さなコマンド。名前から応答までを、まずこれで読んでください。',
    'The base class of every command, and the helpers they share.': 'すべてのコマンドの基底クラスと、それらが共有するヘルパー。',
    'The shapes several commands share, which a schema refers to with <code>$ref</code>.':
        'いくつものコマンドが共有する形。スキーマは <code>$ref</code> でこれを参照します。',
    'Writes the repeated parts of a new command from a short spec.': '新しいコマンドの繰り返し部分を、短い仕様から書きます。',
    'One file per command group, such as <span class="mono">ElementCommands.cpp</span>.':
        'コマンドグループごとに 1 ファイル。例：<span class="mono">ElementCommands.cpp</span>。',
    'Open on GitHub': 'GitHub で開く',
    'This file could not be read just now. Open it on GitHub instead.':
        'このファイルは今は読み込めませんでした。代わりに GitHub で開いてください。',
    'Archicad API and versions': 'Archicad API とバージョン',
    'Open it to see which Archicads Tapir is built for, and how the build finds Graphisoft\'s C++ API.':
        'Tapir がどの Archicad 向けにビルドされるか、ビルドが Graphisoft の C++ API をどう見つけるかを見るときに開きます。',
    'The Archicad versions Tapir is built for, with the DevKit release of each.':
        'Tapir がビルドされる Archicad のバージョンと、それぞれの DevKit のリリース。',
    'The build: one add-on for the Archicad version and DevKit it is given.':
        'ビルド：与えられた Archicad のバージョンと DevKit 向けに、アドオンを 1 つ作ります。',
    'Downloads the DevKits and builds every version on Windows.':
        'DevKit をダウンロードし、Windows で全バージョンをビルドします。',
    'Graphisoft\'s DevKits: the headers and examples of the C++ API.':
        'Graphisoft の DevKit：C++ API のヘッダーと例。',
    'What the API can\'t do': 'API にできないこと',
    'What no command can do, because Archicad\'s API has no way to.':
        'Archicad の API に方法がないため、どのコマンドにもできないこと。',
    'The JSON port': 'JSON ポート',
    'Open it to see the message itself: plain JSON over HTTP, which any language can send.':
        'メッセージそのものを見るときに開きます。HTTP で送る素の JSON なので、どの言語からでも送れます。',
    'The ports Archicad listens on, one for each Archicad that is open.':
        'Archicad が待ち受けるポート。開いている Archicad ごとに 1 つです。',
    'How a Tapir command is wrapped in <code>API.ExecuteAddOnCommand</code>.':
        'Tapir コマンドが <code>API.ExecuteAddOnCommand</code> にどう包まれるか。',
    'How the request is sent, with Python\'s standard library only.':
        'Python の標準ライブラリだけで、リクエストをどう送るか。',
    'Graphisoft\'s own Python package for the official commands.':
        '公式コマンド用の、Graphisoft 自身の Python パッケージ。',
    'Open it to fix a component or add one.': 'コンポーネントを修正・追加するときに開きます。',
    'Every component sends its Tapir command through <code>ToAddOn</code>.':
        'どのコンポーネントも、Tapir コマンドを <code>ToAddOn</code> で送ります。',
    'Wraps the command in <code>API.ExecuteAddOnCommand</code> and posts it to the port.':
        'コマンドを <code>API.ExecuteAddOnCommand</code> に包み、ポートに送信します。',
    'Turns a command\'s schema into a component\'s inputs and outputs.':
        'コマンドのスキーマを、コンポーネントの入力と出力に変えます。',
    'Writes a component from a command\'s schemas.': 'コマンドのスキーマからコンポーネントを書きます。',
    'The components, one folder per command group.': 'コンポーネント。コマンドグループごとに 1 フォルダー。',
    'The labels of Archicad\'s settings dialogs, which components use as names.':
        'Archicad の設定ダイアログのラベル。コンポーネントはこれを名前に使います。',
    'Open it to write a script, change a built-in one or share yours.':
        'スクリプトを書く、組み込みスクリプトを変更する、自分のスクリプトを共有するときに開きます。',
    'One of the examples: every command has a short one.': '例の 1 つ。どのコマンドにも短い例があります。',
    'How the palette starts a script with uv, and tells it the port.':
        'パレットが uv でスクリプトを起動し、ポートを伝える方法。',
    'How a shared script is laid out, for the Scripts page and the Script Manager.':
        '共有スクリプトの構成。スクリプトページと Script Manager 向けです。',
    'The palette\'s built-in scripts, packed into the add-on.': 'パレットの組み込みスクリプト。アドオンに同梱されます。',
    'The scripts people share, one folder each.': 'みんなが共有するスクリプト。1 つずつフォルダーに入っています。',
    'Your first Python script': '最初の Python スクリプト',
    'A tutorial: a script with <span class="mono">multiconn_archicad</span>, run from the palette.':
        'チュートリアル：<span class="mono">multiconn_archicad</span> を使い、パレットから実行するスクリプト。',
    'A project of its own, by SzamosiMate. What Python users need from Tapir goes there.':
        'SzamosiMate による独立したプロジェクト。Python ユーザーが Tapir に求めるものは、こちらに入ります。',
    'Its repository: a method for every command, with typed answers.':
        'そのリポジトリ：すべてのコマンドにメソッドがあり、応答には型が付きます。',
    'Its documentation starts with one Archicad and <code>UnifiedApi()</code>.':
        'そのドキュメントは、1 つの Archicad と <code>UnifiedApi()</code> から始まります。',
    'The package on PyPI.': 'PyPI のパッケージ。',
    'A project of its own, built on <span class="mono">multiconn_archicad</span>. Open it to change the tools an AI app sees.':
        '<span class="mono">multiconn_archicad</span> の上に構築された独立したプロジェクト。AI アプリに見えるツールを変えるときに開きます。',
    'Its repository.': 'そのリポジトリ。',
    'How to set it up in Claude, Codex, Cursor and other AI apps.':
        'Claude、Codex、Cursor などの AI アプリでの設定方法。',
    'This website for AI assistants, with every command in <span class="mono">commands.json</span>.':
        'AI アシスタント向けのこのウェブサイト。すべてのコマンドが <span class="mono">commands.json</span> にあります。',
    'Tests in Archicad': 'Archicad でのテスト',
    'Open it to prove a change works: checks run in a real Archicad, on an empty project.':
        '変更が動くことを証明するときに開きます。チェックは実際の Archicad の空のプロジェクトで実行されます。',
    'A short check: it places a wall, then reads the answer and tests it.':
        '短いチェック：壁を配置し、応答を読んでテストします。',
    'How to write a check.': 'チェックの書き方。',
    'Checks every step against the schema of the command it calls, without Archicad.':
        'すべてのステップを、呼び出すコマンドのスキーマに照らしてチェックします。Archicad は不要です。',
    'Every check: the requests, and the answers they must get.': 'すべてのチェック：リクエストと、それに返るべき応答。',
    'Test pull requests on your own Archicad with the test runner.':
        'テストランナーで、ご自分の Archicad でプルリクエストをテストします。',
    'Website and automation': 'ウェブサイトと自動化',
    'Open it to change a page, or to see how a pull request is built, tested and released.':
        'ページを変更するとき、またはプルリクエストがどうビルド、テスト、リリースされるかを見るときに開きます。',
    'The rules every page of this website follows.': 'このウェブサイトのすべてのページが従うルール。',
    'How to contribute, and what helps most.': '貢献の方法と、いちばん役立つこと。',
    'This website. The references are generated from the code every week.':
        'このウェブサイト。リファレンスは毎週コードから生成されます。',
    'The generators, and the checks every pull request runs.': 'ジェネレーターと、すべてのプルリクエストで実行されるチェック。',
    'The builds, the tests, the bots and the Monday release.': 'ビルド、テスト、ボット、月曜日のリリース。',
    'Pieces of Tapir': 'Tapir の構成要素',

    // Where to start
    'Where to start': 'どこから始めるか',
    'Something to <em>work on.</em>': '取り組める<em>仕事。</em>',
    'The bots try most issues within the hour, so the work that waits for a person is where they got stuck. Say in the issue or pull request that you are on it, so nobody does it twice.':
        'ボットはほとんどの issue に 1 時間以内に取りかかります。ですから、人の手を待っている作業は、ボットが行き詰まったところです。同じ作業を二人がしないよう、取り組むことを issue かプルリクエストで伝えてください。',
    'What fails on main': 'main で失敗しているもの',
    'Issues labelled <span class="mono">test-blocker</span>: a check that fails in a real Archicad on <span class="mono">main</span> itself, with the failing rows. Fixing one unblocks every pull request that waits for it. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues?q=is%3Aissue+is%3Aopen+label%3Atest-blocker">See them</a>.':
        '<span class="mono">test-blocker</span> ラベルの付いた issue です。<span class="mono">main</span> そのものが実際の Archicad で失敗するチェックで、失敗した行が載っています。1 つ直せば、それを待っているすべてのプルリクエストが先に進めます。<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues?q=is%3Aissue+is%3Aopen+label%3Atest-blocker">一覧を見る</a>。',
    'Where a bot stopped': 'ボットが止まったところ',
    'Bot pull requests labelled <span class="mono">needs-maintainer</span>, each with a comment that says why it stopped. Find the cause, then say what you found or fix it in a pull request of your own. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/pulls?q=is%3Apr+is%3Aopen+label%3Aneeds-maintainer">See them</a>.':
        '<span class="mono">needs-maintainer</span> ラベルの付いたボットのプルリクエストです。それぞれに、止まった理由を説明するコメントがあります。原因を突き止めたら、わかったことを書き込むか、自分のプルリクエストで修正してください。<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/pulls?q=is%3Apr+is%3Aopen+label%3Aneeds-maintainer">一覧を見る</a>。',
    'What no command reaches': 'まだどのコマンドも扱っていないもの',
    'The <a href="../api-coverage/">API coverage</a>, <a href="../field-coverage/">field coverage</a> and <a href="../gh-coverage/">Grasshopper coverage</a> list what is still open. An item already in an issue or pull request is marked as claimed or in progress.':
        '<a href="../api-coverage/">API カバレッジ</a>、<a href="../field-coverage/">フィールドカバレッジ</a>、<a href="../gh-coverage/">Grasshopper カバレッジ</a>に、まだ残っている項目が載っています。すでに issue やプルリクエストで扱われている項目には、担当済みまたは進行中の印が付いています。',
    'Read this first': 'まずこれを読む',
    '<a href="../limits/">What the Archicad API can\'t do</a> lists what no command can do, with the headers that were checked, so nobody spends a week on one of them.':
        '<a href="../limits/">Archicad API にできないこと</a>には、どのコマンドにもできないことが、確認したヘッダーとともにまとめてあります。そのどれかに 1 週間を費やす人が出ないようにするためです。',
    'Not sure where your idea fits? Ask on <a href="https://discord.gg/NAnSennmpY">Discord</a> before you start.':
        'アイデアをどこに当てはめればよいかわからないときは、始める前に <a href="https://discord.gg/NAnSennmpY">Discord</a> で聞いてください。',

    // Build it
    'Build it': 'ビルドする',
    'Your own build, <em>in Archicad.</em>': '自分のビルドを<em>Archicad で。</em>',
    'You need CMake 3.17 or newer, Python 3, and Visual Studio 2026 on Windows or Xcode on a Mac. The build downloads Graphisoft\'s DevKits itself; they are not in the repository.':
        'CMake 3.17 以降、Python 3、そして Windows では Visual Studio 2026、Mac では Xcode が必要です。Graphisoft の DevKit はビルドが自動でダウンロードします。リポジトリには含まれていません。',
    'Get the code': 'コードを入手する',
    'Clone the repository, or your fork of it if you will open a pull request.':
        'リポジトリをクローンします。プルリクエストを作る場合は、自分のフォークをクローンします。',
    'Run once in a terminal': 'ターミナルで一度だけ実行',
    'Build the add-on': 'アドオンをビルドする',
    'On Windows, <span class="mono">build_all_win.bat</span> builds every Archicad version in <span class="mono">devkits.json</span>, which takes a while the first time.':
        'Windows では、<span class="mono">build_all_win.bat</span> が <span class="mono">devkits.json</span> にあるすべての Archicad バージョンをビルドします。初回は時間がかかります。',
    'Run in the repository folder': 'リポジトリのフォルダーで実行',
    'On a Mac, build one version. The first line prints the DevKit address of each Archicad version: put the one of Archicad 30 in the second line.':
        'Mac では、1 つのバージョンをビルドします。1 行目は各 Archicad バージョンの DevKit のアドレスを表示します。Archicad 30 のものを 2 行目に入れてください。',
    'Load it in Archicad': 'Archicad に読み込む',
    'In Archicad, open <em>Options &gt; Add-On Manager</em>, choose <em>Edit List of Available Add-Ons</em>, then <em>Add</em>, and pick the file the build wrote: for Archicad 30, <span class="mono">archicad-addon/Build/AC30/RelWithDebInfo/TapirAddOn_AC30_Win.apx</span> on Windows or <span class="mono">TapirAddOn_AC30_Mac.bundle</span> in the same folder on a Mac. If the installer put Tapir in that Archicad too, turn that one off, so only yours loads.':
        'Archicad で <em>Options &gt; Add-On Manager</em> を開き、<em>Edit List of Available Add-Ons</em> を選んでから <em>Add</em> をクリックし、ビルドが書き出したファイルを選びます。Archicad 30 の場合、Windows では <span class="mono">archicad-addon/Build/AC30/RelWithDebInfo/TapirAddOn_AC30_Win.apx</span>、Mac では同じフォルダーの <span class="mono">TapirAddOn_AC30_Mac.bundle</span> です。インストーラーがその Archicad にも Tapir を入れている場合は、そちらをオフにして、自分のものだけが読み込まれるようにします。',
    'Check that it is yours': '自分のビルドか確かめる',
    'With a project open, run the example of <code>GetAddOnVersion</code>. Your build answers with the version <span class="mono">main</span> carries, one patch ahead of the latest release, so you can tell it from an installed Tapir.':
        'プロジェクトを開いた状態で、<code>GetAddOnVersion</code> の例を実行します。あなたのビルドは <span class="mono">main</span> のバージョン、つまり最新リリースより 1 パッチ先のバージョンを返すので、インストール済みの Tapir と見分けられます。',
    'Change it, and build again': '変更して、もう一度ビルドする',
    'Archicad loads the add-on when it starts, so quit Archicad before you build again, then start it and try your change: with a short script like the example, or with the change\'s check in the <a href="#test-it">test runner</a>.':
        'Archicad は起動時にアドオンを読み込むので、もう一度ビルドする前に Archicad を終了し、それから起動して変更を試します。例のような短いスクリプトを使うか、<a href="#test-it">テストランナー</a>でその変更のチェックを実行します。',

    // Add a command
    'Add a command': 'コマンドを追加する',
    'A new command, <em>in short.</em>': '新しいコマンドを<em>手短に。</em>',
    '<span class="mono">tools/new_command.py</span> writes most of this from a short spec; the code that calls Archicad\'s API and a real test are yours.':
        '<span class="mono">tools/new_command.py</span> が短い仕様からこの大部分を書きます。Archicad の API を呼び出すコードと本物のテストは、あなたが書きます。',
    '<b aria-hidden="true">1</b><strong>Write the class</strong><span>In the right <span class="mono">Sources/*Commands.cpp</span>, with its input and response schemas, reusing the helpers of <span class="mono">CommandBase</span> and the shared schema definitions.</span>':
        '<b aria-hidden="true">1</b><strong>クラスを書く</strong><span>適切な <span class="mono">Sources/*Commands.cpp</span> に、入力と応答のスキーマとともに書きます。<span class="mono">CommandBase</span> のヘルパーと共通のスキーマ定義を再利用します。</span>',
    '<b aria-hidden="true">2</b><strong>Register it</strong><span>In <span class="mono">AddOnMain.cpp</span>, with the version Tapir is at and a clear description, which becomes its entry in the command reference.</span>':
        '<b aria-hidden="true">2</b><strong>登録する</strong><span><span class="mono">AddOnMain.cpp</span> に、Tapir の現在のバージョンとわかりやすい説明を付けて登録します。説明はコマンドリファレンスの項目になります。</span>',
    '<b aria-hidden="true">3</b><strong>Add an example</strong><span>A short script in <span class="mono">Examples/</span> that calls it, shown with the command.</span>':
        '<b aria-hidden="true">3</b><strong>例を追加する</strong><span>それを呼び出す短いスクリプトを <span class="mono">Examples/</span> に置きます。コマンドと一緒に表示されます。</span>',
    '<b aria-hidden="true">4</b><strong>Add a check</strong><span>A file in <span class="mono">Test/checks/</span> that makes its own elements and reads the result back, so it fails without your change.</span>':
        '<b aria-hidden="true">4</b><strong>チェックを追加する</strong><span><span class="mono">Test/checks/</span> のファイルで、自分で要素を作り、結果を読み戻します。こうして、あなたの変更がなければ失敗するようにします。</span>',
    '<b aria-hidden="true">5</b><strong>Write a release note</strong><span>End the commit with a <span class="mono">Release-note:</span> line: one plain sentence for an architect.</span>':
        '<b aria-hidden="true">5</b><strong>リリースノートを書く</strong><span>コミットの最後に <span class="mono">Release-note:</span> の行を付けます。建築家向けのわかりやすい 1 文です。</span>',
    '<b aria-hidden="true">6</b><strong>Open a pull request</strong><span>It is built for every Archicad version, reviewed and tested in Archicad, then released on a Monday.</span>':
        '<b aria-hidden="true">6</b><strong>プルリクエストを作る</strong><span>Archicad の全バージョン向けにビルドされ、レビューされ、Archicad でテストされてから、月曜日にリリースされます。</span>',
    'Building the add-on, the rules for checks and what helps most are in <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/CONTRIBUTING.md">the contributing guide</a>. Testing pull requests on your own Archicad is on <a href="../test/">Help test</a>.':
        'アドオンのビルド方法、チェックのルール、いちばん役立つことは<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/CONTRIBUTING.md">コントリビューションガイド</a>にあります。ご自分の Archicad でプルリクエストをテストする方法は<a href="../test/">テストに協力</a>にあります。',

    // Try it by hand
    'Try it by hand': '手で試す',
    'One command, <em>by hand.</em>': 'コマンドを 1 つ、<em>手で。</em>',
    'The quickest loop while you write a command: run its example against your build and read the whole answer, before a script or Grasshopper is involved. <span class="mono">tools/new_command.py</span> writes a starter example for a new command, and with <code>debug = True</code> the <span class="mono">aclib</span> helper prints what it sends and what Archicad answers.':
        'コマンドを書いている間の、いちばん速いループです。スクリプトや Grasshopper を通す前に、その例を自分のビルドに対して実行し、応答全体を読みます。<span class="mono">tools/new_command.py</span> は新しいコマンド用に最初の例を書き、<code>debug = True</code> にすると、<span class="mono">aclib</span> ヘルパーが送った内容と Archicad の応答を表示します。',
    '<strong>Refused by Archicad.</strong> Archicad checks the parameters against the command\'s schema before your code runs, and <span class="mono">aclib</span> prints its error. When Tapir is not loaded at all, it says that instead.':
        '<strong>Archicad が拒否した場合。</strong>Archicad はコードが実行される前にパラメーターをコマンドのスキーマと照合し、<span class="mono">aclib</span> がそのエラーを表示します。Tapir がまったく読み込まれていない場合は、代わりにそう表示します。',
    '<strong>Failed as a whole.</strong> The command answers with an <code>error</code> that has a <code>code</code> and a <code>message</code>.':
        '<strong>全体が失敗した場合。</strong>コマンドは <code>code</code> と <code>message</code> を持つ <code>error</code> を返します。',
    '<strong>Failed for one item.</strong> A command that works on a list answers with <code>executionResults</code>, one for each item, each with <code>success</code> and, when it failed, its <code>error</code>.':
        '<strong>1 項目だけ失敗した場合。</strong>リストを扱うコマンドは、項目ごとに 1 つの結果を持つ <code>executionResults</code> を返します。それぞれに <code>success</code> があり、失敗したときはその <code>error</code> もあります。',
    'An example, with debug on': 'debug を有効にした例',

    // Test it
    'Test it': 'テストする',
    'Test it <em>before you push.</em>': 'テストは<em>プッシュの前に。</em>',
    'The build checks run these too, but a failure there costs you a round trip. Run the quick ones after every change, and your check in Archicad before you open the pull request.':
        'ビルドチェックでもこれらは実行されますが、そこで失敗すると、やり直しに一往復かかります。手早いものは変更のたびに、Archicad での自分のチェックはプルリクエストを作る前に実行してください。',
    'Without Archicad, in a minute': 'Archicad なしで、1 分で',
    'The first line writes the command reference from your code, so the next two see your command: one example for each command, and every check\'s steps against the schemas of the commands they call. The last line puts the reference back, as the Monday release writes it.':
        '1 行目はコードからコマンドリファレンスを書き出すので、続く 2 行があなたのコマンドを認識できます。コマンドごとに例が 1 つあるか、各チェックの手順が呼び出すコマンドのスキーマに合っているかを確かめます。最後の行はリファレンスを元に戻します。リファレンスは月曜日のリリースが書くからです。',
    'In Archicad, with your build': 'Archicad で、自分のビルドで',
    'Start Archicad with your build loaded and a new, empty project, then run your check with the test runner. It finds Archicad\'s port itself and needs no GitHub account.':
        '自分のビルドを読み込み、新しい空のプロジェクトを開いた状態で Archicad を起動し、テストランナーで自分のチェックを実行します。テストランナーは Archicad のポートを自分で見つけるので、GitHub アカウントは不要です。',
    'After <span class="mono">setup</span>, which asks a few questions once, <span class="mono">trial --ac 30 --build &lt;your add-on&gt;</span> runs the whole round for you: it loads your build, starts Archicad, runs the checks, quits and puts your own Tapir back. The <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/tools/community-test-runner/README.md">runner\'s guide</a> has every command.':
        '<span class="mono">setup</span>（最初に一度だけ、いくつか質問します）のあとは、<span class="mono">trial --ac 30 --build &lt;your add-on&gt;</span> が一連の作業をすべて行います。ビルドを読み込み、Archicad を起動し、チェックを実行して終了し、元の Tapir を戻します。すべてのコマンドは<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/tools/community-test-runner/README.md">テストランナーのガイド</a>にあります。',

    // The other pieces
    'The other pieces': 'そのほかの構成要素',
    'The plugin and the website, <em>too.</em>': 'プラグインとウェブサイト<em>も。</em>',
    'Each builds on its own, without the add-on.': 'どちらもアドオンなしで、単独でビルドできます。',
    'On Windows, with Visual Studio and its .NET desktop workload. Run it in the Developer Command Prompt that Visual Studio installs.':
        'Windows で、Visual Studio とその .NET デスクトップ開発ワークロードを使います。Visual Studio がインストールする Developer Command Prompt で実行してください。',
    'In Rhino, run <span class="mono">GrasshopperDeveloperSettings</span>, add the build\'s folder, <span class="mono">grasshopper-plugin/<wbr>TapirGrasshopperPlugin/<wbr>bin/<wbr>Debug/<wbr>net48</span> for Rhino 7 or <span class="mono">net7.0</span> next to it for Rhino 8, and start Grasshopper. If the tapir package is installed from the Package Manager, uninstall it first, so only yours loads.':
        'Rhino で <span class="mono">GrasshopperDeveloperSettings</span> を実行し、ビルドのフォルダー（Rhino 7 なら <span class="mono">grasshopper-plugin/<wbr>TapirGrasshopperPlugin/<wbr>bin/<wbr>Debug/<wbr>net48</span>、Rhino 8 ならその隣の <span class="mono">net7.0</span>）を追加して、Grasshopper を起動します。tapir パッケージを Package Manager からインストールしている場合は、自分のものだけが読み込まれるよう、先にアンインストールしてください。',
    'The website': 'ウェブサイト',
    'Plain HTML, CSS and JavaScript in <span class="mono">docs/</span>, with nothing to build. Serve the folder and open <span class="mono">http://localhost:8000/</span>; add <span class="mono">?lang=de</span> to a page\'s address to see it in German.':
        '<span class="mono">docs/</span> にあるプレーンな HTML、CSS、JavaScript で、ビルドするものはありません。フォルダーをサーバーで配信し、<span class="mono">http://localhost:8000/</span> を開きます。ページのアドレスに <span class="mono">?lang=ja</span> を付けると日本語で表示されます。',
    'Every page follows <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/branding/WEBSITE_STYLE.md">the style rules</a>, and every text it shows needs its seven translations in <span class="mono">docs/assets/i18n/</span>. Before you push, <span class="mono">tools/<wbr>check_site_lists.py</span> checks the links and the lists against the code.':
        'どのページも<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/branding/WEBSITE_STYLE.md">スタイルのルール</a>に従い、表示するテキストにはすべて <span class="mono">docs/assets/i18n/</span> に 7 つの翻訳が必要です。プッシュする前に、<span class="mono">tools/<wbr>check_site_lists.py</span> がリンクとリストをコードと照合します。',

    // Before you open it
    'Before you open it': 'プルリクエストを作る前に',
    'What every pull request <em>needs.</em>': 'すべてのプルリクエストに<em>必要なもの。</em>',
    'The build checks and the review look for these, so they are the quickest way to a merge.':
        'ビルドチェックとレビューはこれらを確認するので、これらを守るのがマージへのいちばんの近道です。',
    'A check of its own': '専用のチェック',
    'A file in <span class="mono">Test/checks/</span> that makes its own elements and reads the result back, so it fails without your change. <a href="#find-checks">See one</a>.':
        '<span class="mono">Test/checks/</span> のファイルで、自分で要素を作り、結果を読み戻します。こうして、あなたの変更がなければ失敗するようにします。<a href="#find-checks">例を見る</a>。',
    'Checks only get stricter': 'チェックは厳しくするだけ',
    'No removed row, wider tolerance or answer that accepts either outcome to make a check pass: the guardrails job fails it.':
        'チェックを合格させるために、行を削除したり、許容差を広げたり、どちらの結果でも受け入れる答えにしたりしてはいけません。guardrails ジョブがそれを不合格にします。',
    'Shared shapes, once': '共通の形は一度だけ',
    'A shape two commands use is a definition in <span class="mono">CommonSchemaDefinitions.json</span>, which they refer to with <code>$ref</code>.':
        '2 つのコマンドが使う形は <span class="mono">CommonSchemaDefinitions.json</span> の定義にし、各コマンドは <code>$ref</code> でそれを参照します。',
    'No success for nothing': '何も起きなければ成功にしない',
    'When Archicad refuses or ignores a change, the command reads back and returns an error that says so.':
        'Archicad が変更を拒否または無視したときは、コマンドが読み戻して、そう伝えるエラーを返します。',
    'Every Archicad version': 'すべての Archicad バージョン',
    'Code that needs a newer API goes inside <code>#if ServerMainVers_…</code>, so the older versions still build.':
        '新しい API が必要なコードは <code>#if ServerMainVers_…</code> の中に置き、古いバージョンもビルドできるようにします。',
    'The version main carries': 'main のバージョン',
    'Register a new command with the version in <span class="mono">tools/package_info.json</span>; the release corrects it when it needs to.':
        '新しいコマンドは <span class="mono">tools/package_info.json</span> のバージョンで登録します。必要なときはリリースが修正します。',
    'A line for the notes': 'リリースノート用の 1 行',
    'End the commit with <span class="mono">Release-note:</span> or <span class="mono">Release-fix:</span> and one plain sentence for an architect.':
        'コミットの最後に <span class="mono">Release-note:</span> または <span class="mono">Release-fix:</span> と、建築家向けのわかりやすい 1 文を付けます。',
    'No generated files': '生成ファイルは含めない',
    'The command reference and the copies for AI assistants are written by the Monday release: leave them out.':
        'コマンドリファレンスと AI アシスタント向けのコピーは、月曜日のリリースが書き出します。含めないでください。',

    // Your pull request
    'Your pull request': 'あなたのプルリクエスト',
    'From pull request to <em>release.</em>': 'プルリクエストから<em>リリースまで。</em>',
    'Most of it runs by itself, and a person decides what a machine cannot.':
        'ほとんどは自動で進み、機械に決められないことは人が決めます。',
    '<b aria-hidden="true">1</b><strong>It is built</strong><span>For every Archicad version on Windows, and the oldest and newest on a Mac. A change only to docs, tests or examples skips the builds.</span>':
        '<b aria-hidden="true">1</b><strong>ビルドされる</strong><span>Windows ではすべての Archicad バージョン、Mac では最も古いものと最も新しいものがビルドされます。ドキュメント、テスト、例だけの変更はビルドを省きます。</span>',
    '<b aria-hidden="true">2</b><strong>It is checked</strong><span>The examples, every check against the schemas of the commands it calls, the website\'s lists and the guardrails, all without Archicad.</span>':
        '<b aria-hidden="true">2</b><strong>チェックされる</strong><span>例、呼び出すコマンドのスキーマに対する各チェック、ウェブサイトの一覧、guardrails を、すべて Archicad なしで確認します。</span>',
    '<b aria-hidden="true">3</b><strong>Claude reviews it</strong><span>The review bot reads it against the repository\'s rules and sets the <span class="mono">claude-review</span> status. Answer a finding in a comment and it looks again.</span>':
        '<b aria-hidden="true">3</b><strong>Claude がレビューする</strong><span>レビューボットがリポジトリのルールに照らして読み、<span class="mono">claude-review</span> ステータスを設定します。指摘にコメントで答えると、もう一度確認します。</span>',
    '<b aria-hidden="true">4</b><strong>Testers run it in Archicad</strong><span>With the <span class="mono">needs-test</span> label, which a maintainer sets, testers\' runners install its build and run its checks and the existing checks it reaches.</span>':
        '<b aria-hidden="true">4</b><strong>テスターが Archicad で実行する</strong><span>メンテナーが <span class="mono">needs-test</span> ラベルを付けると、テスターのランナーがそのビルドをインストールし、そのチェックと、変更が及ぶ既存のチェックを実行します。</span>',
    '<b aria-hidden="true">5</b><strong>It is merged</strong><span>Green builds, a passing review and a trusted tester\'s pass in the international Archicad: then auto-merge or a maintainer merges it.</span>':
        '<b aria-hidden="true">5</b><strong>マージされる</strong><span>ビルドが成功し、レビューに合格し、信頼できるテスターが国際版（INT）の Archicad で合格を出したら、自動マージかメンテナーがマージします。</span>',
    '<b aria-hidden="true">6</b><strong>It ships on Monday</strong><span>The weekly release puts your <span class="mono">Release-note:</span> line in its notes and thanks everyone whose pull request it carries.</span>':
        '<b aria-hidden="true">6</b><strong>月曜日にリリースされる</strong><span>毎週月曜日のリリースは、あなたの <span class="mono">Release-note:</span> の行をリリースノートに載せ、取り込んだプルリクエストの作者全員に感謝します。</span>',
    'The bots\' comments are part of the process, not a verdict on you, and a person reads every pull request too. Ask in the pull request itself, or on <a href="https://discord.gg/NAnSennmpY">Discord</a>.':
        'ボットのコメントはプロセスの一部であって、あなたへの評価ではありません。すべてのプルリクエストは人も読みます。質問はプルリクエストの中か、<a href="https://discord.gg/NAnSennmpY">Discord</a> でどうぞ。',

    // Words to know
    'Words to know': '知っておきたい言葉',
    'Words you will <em>meet.</em>': 'よく<em>出てくる言葉。</em>',
    'The terms the code, the issues and this website use.': 'コード、issue、このウェブサイトで使う用語。',
    'Add-On': 'アドオン',
    'A plug-in compiled for one Archicad version: <span class="mono">.apx</span> on Windows, <span class="mono">.bundle</span> on macOS.':
        '1 つの Archicad バージョン向けにコンパイルされたプラグイン。Windows では <span class="mono">.apx</span>、macOS では <span class="mono">.bundle</span>。',
    'DevKit': 'DevKit',
    'Graphisoft\'s C++ headers and libraries for add-ons, one per Archicad version.':
        'Graphisoft が提供するアドオン用の C++ ヘッダーとライブラリ。Archicad のバージョンごとに 1 つ。',
    'JSON command': 'JSON コマンド',
    'A named request with JSON parameters and a JSON answer, sent to Archicad\'s port.':
        'JSON のパラメーターと JSON の応答を持つ、名前の付いたリクエスト。Archicad のポートに送ります。',
    'Schema': 'スキーマ',
    'What a command accepts and returns; the command reference and the Python client are built from it.':
        'コマンドが受け取るものと返すもの。コマンドリファレンスと Python クライアントはこれから作られます。',
    'Official command': '公式コマンド',
    'Built into Archicad, named <span class="mono">API.…</span>, and there without Tapir.':
        'Archicad に組み込まれ、<span class="mono">API.…</span> という名前で、Tapir がなくても使えます。',
    'Tapir command': 'Tapir コマンド',
    'There only with the add-on, and sent through <span class="mono">API.ExecuteAddOnCommand</span>.':
        'アドオンがあるときだけ使え、<span class="mono">API.ExecuteAddOnCommand</span> を通して送ります。',
    'The Model Context Protocol, through which an AI app uses tools. The Tapir MCP server makes Tapir\'s commands into tools.':
        'Model Context Protocol。AI アプリはこれを通じてツールを使います。Tapir MCP サーバーは Tapir のコマンドをツールにします。',
    'Tapir\'s official Python client, which can also talk to several Archicads at once.':
        'Tapir の公式 Python クライアント。複数の Archicad と同時にやり取りすることもできます。',
    'uv and uvx': 'uv と uvx',
    'A Python launcher. The palette runs scripts with uv, and AI apps start the MCP server with uvx.':
        'Python のランチャー。パレットは uv でスクリプトを実行し、AI アプリは uvx で MCP サーバーを起動します。',
    'Palette': 'パレット',
    'Tapir\'s window in Archicad that lists scripts and runs them.':
        'スクリプトを一覧にして実行する、Archicad 内の Tapir のウィンドウ。',
    'Check': 'チェック',
    'A test of a command, in <span class="mono">archicad-addon/Test/checks/</span>, played in a real Archicad.':
        'コマンドのテスト。<span class="mono">archicad-addon/Test/checks/</span> にあり、実際の Archicad で実行されます。',
    'Test runner': 'テストランナー',
    'A program testers run that installs a pull request\'s add-on in their Archicad and plays its checks.':
        'テスターが動かすプログラム。プルリクエストのアドオンを自分の Archicad にインストールし、そのチェックを実行します。',

    // Next step
    'Next step': '次のステップ',
    'Code': 'コード',
    'Read the code': 'コードを読む',
    'Start with AddOnMain.cpp and one of the command files, then pick an issue to work on.':
        'まず AddOnMain.cpp とコマンドファイルの 1 つを読み、それから取り組む issue を選んでください。',
    'Open the repository': 'リポジトリを開く',
    'Read the contributing guide': 'コントリビューションガイドを読む'
});
