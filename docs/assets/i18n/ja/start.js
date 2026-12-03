/* 日本語: the Get started page (start/index.html). See ../README.md.
   The menu, palette and button names of Archicad and Tapir stay English, as the add-on shows them. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Automate Archicad with Python – get started | Tapir': 'Python で Archicad を自動化 – はじめる | Tapir',
    'Install Tapir, run a script from the Tapir palette in Archicad, add more scripts, write a first Python script and install the Grasshopper plugin.':
        'Tapir をインストールし、Archicad の Tapir パレットからスクリプトを実行し、スクリプトを追加し、最初の Python スクリプトを書き、Grasshopper プラグインをインストールします。',
    '<a href="../">Tapir</a> / Get started': '<a href="../">Tapir</a> / はじめる',
    'Get <em>started.</em>': 'さあ、<em>はじめよう。</em>',
    'From download to your first script in about ten minutes. Steps 1 to 4 need no programming; step 3 has you paste a few lines into a settings file.':
        'ダウンロードから最初のスクリプトまで約 10 分。ステップ 1〜4 にプログラミングは不要です。ステップ 3 では、設定ファイルに数行を貼り付けます。',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tutorials</strong> Prefer watching? The <a href="../tutorials/">Tapir video tutorials</a> walk through installing Tapir and using it. Written tutorials, step by step: <a href="../tutorials/export-properties-to-excel/">properties to Excel</a>, <a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>, <a href="../tutorials/batch-rename-views/">renaming views</a>, <a href="../tutorials/number-doors-and-windows-by-zone/">numbering doors and windows</a> and <a href="../tutorials/first-python-script/">your first Python script</a>.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> チュートリアル</strong> 動画で見たい方は、<a href="../tutorials/">Tapir の動画チュートリアル</a>（英語）で Tapir のインストールと使い方を順に紹介しています。順を追って解説するチュートリアル記事（英語）：<a href="../tutorials/export-properties-to-excel/">プロパティを Excel へ</a>、<a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>、<a href="../tutorials/batch-rename-views/">ビューの名前変更</a>、<a href="../tutorials/number-doors-and-windows-by-zone/">ドアと窓の番号付け</a>、<a href="../tutorials/first-python-script/">はじめての Python スクリプト</a>。',
    'Steps': '手順',

    // 1. Install
    'Install Tapir': 'Tapir をインストール',
    '<strong>With the installer (recommended).</strong> It finds every Archicad version on the computer and installs the matching add-on into each, so Archicad loads it on its next start.':
        '<strong>インストーラーを使う（推奨）。</strong>コンピューター上のすべての Archicad バージョンを見つけ、それぞれに対応するアドオンをインストールします。Archicad は次回起動時にそれを読み込みます。',
    'Download <span class="os">Windows</span>': 'ダウンロード <span class="os">Windows</span>',
    'Download <span class="os">macOS</span>': 'ダウンロード <span class="os">macOS</span>',
    '<strong>Windows:</strong> the installer asks for administrator rights, because it copies the add-on into the Archicad folder under Program Files.':
        '<strong>Windows：</strong>インストーラーは Program Files 内の Archicad フォルダーにアドオンをコピーするため、管理者権限を求めます。',
    '<strong>macOS:</strong> unzip the download and open the app.':
        '<strong>macOS：</strong>ダウンロードしたファイルを解凍し、アプリを開きます。',
    '<strong>Prefer to install by hand?</strong> Download the <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> or <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> file for your Archicad version from the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">latest release</a>, then in Archicad: <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, browse to the file and click <em>OK</em>.':
        '<strong>手動でインストールしたい場合：</strong><a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">最新リリース</a>からお使いの Archicad バージョン用の <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> または <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> をダウンロードし、Archicad で <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em> を開いてファイルを選び、<em>OK</em> をクリックします。',
    'Tapir keeps itself up to date: it tells you when a new version is out and installs it for you.':
        'Tapir は自動で最新の状態を保ちます。新しいバージョンが出ると知らせ、インストールまで行います。',

    // 2. Run a script
    'Run your first script': '最初のスクリプトを実行',
    'Tapir adds a <em>Tapir</em> menu to Archicad. Choose <em>Tapir Palette</em> from it, pick a script in the palette\'s list and click <em>Run Script</em>. The built-in scripts are there from the start: try <em>ProjectHealthCheck</em>, which lists elements without an ID, zones with the same number, unclassified elements and more. It only reads the model.':
        'Tapir は Archicad に <em>Tapir</em> メニューを追加します。そこから <em>Tapir Palette</em> を選び、パレットの一覧でスクリプトを選んで <em>Run Script</em> をクリックします。組み込みスクリプトは最初から入っています。<em>ProjectHealthCheck</em> を試してみてください。ID のない要素、同じ番号のゾーン、未分類の要素などを一覧にします。モデルを読み取るだけです。',
    'Tapir runs the scripts with <a href="https://docs.astral.sh/uv/">uv</a>, which brings the Python and the packages each script needs. If uv is not installed yet, Tapir offers to install it the first time you run a script.':
        'Tapir はスクリプトを <a href="https://docs.astral.sh/uv/">uv</a> で実行します。uv は各スクリプトに必要な Python とパッケージを用意します。uv がまだインストールされていなければ、最初にスクリプトを実行するときに Tapir がインストールを提案します。',
    '<em>Manage Shortcuts</em> on the palette puts up to six scripts in the Tapir menu, as <em>Run Script Shortcut 1</em> to <em>6</em>.':
        'パレットの <em>Manage Shortcuts</em> で、最大 6 つのスクリプトを <em>Run Script Shortcut 1</em>〜<em>6</em> として Tapir メニューに置けます。',

    // 3. An AI assistant
    'Connect an AI assistant': 'AI アシスタントを接続する',
    'Claude, Antigravity, Codex or a local model in LM Studio or Ollama can read and change your project through Tapir while you chat: you ask in plain words, and it sends the Tapir commands. It connects through the Tapir MCP server, which runs with uv, the tool from step 2: run a script once first, so that uv is installed.':
        'Claude、Antigravity、Codex、または LM Studio や Ollama のローカルモデルは、チャットしながら Tapir を通じてプロジェクトを読み取り、変更できます。普段の言葉で頼むと、アシスタントが Tapir のコマンドを送ります。接続には Tapir の MCP サーバーを使い、これはステップ 2 のツール uv で動きます。uv が入るよう、先にスクリプトを一度実行してください。',
    'For <strong>Claude Desktop</strong>: open <em>Settings &gt; Developer</em>, click <em>Edit Config</em>, paste this into <span class="mono">claude_desktop_config.json</span> and save. Then quit Claude completely (closing its window is not enough) and open it again.':
        '<strong>Claude Desktop</strong> の場合:<em>Settings &gt; Developer</em> を開いて <em>Edit Config</em> をクリックし、これを <span class="mono">claude_desktop_config.json</span> に貼り付けて保存します。その後 Claude を完全に終了し(ウィンドウを閉じるだけでは不十分です)、開き直します。',
    'If the file already lists other servers, keep them: add only the <span class="mono">ArchicadTapir</span> entry inside <span class="mono">mcpServers</span>, with a comma after the entry before it.':
        'ほかのサーバーがすでに書かれている場合は残したまま、<span class="mono">mcpServers</span> の中に <span class="mono">ArchicadTapir</span> の項目だけを追加し、その前の項目の後ろにカンマを付けます。',
    'With a project open in Archicad, ask it: "What Archicad projects do I have open?" An AI assistant can change the model too, so try changes on a copy of your project first.':
        'Archicad でプロジェクトを開いた状態で、「開いている Archicad プロジェクトはどれですか?」と聞いてください。AI アシスタントはモデルを変更することもできるので、変更はまずプロジェクトのコピーで試してください。',
    '<a href="../ai/#mcp-servers">The full setup for Claude, Antigravity, Codex and local models, and what to do when it does not work</a>':
        '<a href="../ai/#mcp-servers">Claude、Antigravity、Codex、ローカルモデルの詳しい設定と、うまくいかないときの対処法</a>',

    // 4. More scripts
    'Add more scripts': 'スクリプトを追加',
    'The <a href="../scripts/">Scripts</a> page collects scripts shared by the community, each one reviewed before it is listed. Install them from Archicad, with no file to edit: choose <em>Script Manager...</em> in the <em>Tapir</em> menu, pick a script on its <em>Available</em> tab and click <em>Install</em>. The palette lists the installed scripts in its <em>Marketplace</em> section, and the <em>Updates</em> tab installs their new versions.':
        '<a href="../scripts/">スクリプト</a>ページには、コミュニティが共有したスクリプトが集まっています。どれも掲載前にレビューされています。ファイルを編集せずに Archicad からインストールできます。<em>Tapir</em> メニューの <em>Script Manager...</em> を選び、<em>Available</em> タブでスクリプトを選んで <em>Install</em> をクリックします。インストールしたスクリプトはパレットの <em>Marketplace</em> セクションに表示され、<em>Updates</em> タブで新しいバージョンをインストールできます。',
    '<strong>A script you got some other way</strong>, from a colleague or written yourself: save the <code>.py</code> file in the folder <code>Documents/Tapir/custom-scripts</code> (the Script Manager\'s <em>Scripts folder</em> button opens it) and choose <em>Reload scripts...</em>. The palette lists every Python script in that folder.':
        '<strong>ほかの方法で入手したスクリプト</strong>（同僚から受け取ったものや自分で書いたもの）は、<code>.py</code> ファイルを <code>Documents/Tapir/custom-scripts</code> フォルダーに保存し（Script Manager の <em>Scripts folder</em> ボタンで開けます）、<em>Reload scripts...</em> を選びます。パレットには、このフォルダーにあるすべての Python スクリプトが表示されます。',
    'Your Tapir has no <em>Script Manager...</em> yet? It came with Tapir 2.0.1: choose <em>Check for Updates...</em> in the <em>Tapir</em> menu.':
        'お使いの Tapir にまだ <em>Script Manager...</em> がない場合、これは Tapir 2.0.1 で追加されたものです。<em>Tapir</em> メニューの <em>Check for Updates...</em> を選んでください。',

    // 5. Python
    'Write a script of your own': '自分のスクリプトを書く',
    'Archicad answers JSON commands on <code>http://127.0.0.1:19723</code> while a project is open (with several Archicads open, the next ones use 19724, 19725 and so on). Tapir\'s commands are called through Archicad\'s <code>API.ExecuteAddOnCommand</code> command, in the <code>TapirCommand</code> namespace. Python\'s standard library is enough; there are no packages to install.':
        'プロジェクトを開いている間、Archicad は <code>http://127.0.0.1:19723</code> で JSON コマンドに応答します（複数の Archicad を開いている場合、2 つ目以降は 19724、19725 と順に使います）。Tapir のコマンドは Archicad の <code>API.ExecuteAddOnCommand</code> コマンドを通じて、<code>TapirCommand</code> 名前空間で呼び出します。Python の標準ライブラリだけで十分で、インストールするパッケージはありません。',
    'Graphisoft\'s <a href="https://pypi.org/project/archicad/"><code>archicad</code> package</a> sends the same commands and finds the port by itself, if you prefer it. Save your script in the <a href="#marketplace">custom-scripts folder</a> to run it from the Tapir palette.':
        'お好みで、Graphisoft の <a href="https://pypi.org/project/archicad/"><code>archicad</code> パッケージ</a>も使えます。同じコマンドを送り、ポートも自動で見つけます。スクリプトを <a href="#marketplace">custom-scripts フォルダー</a>に保存すれば、Tapir パレットから実行できます。',
    '<a href="../archicad-addon/">All commands, with schemas and examples</a>':
        '<a href="../archicad-addon/">すべてのコマンド（スキーマと例付き）</a>',

    // 6. Grasshopper
    'Use it from Grasshopper': 'Grasshopper から使う',
    'In Rhino, open the Package Manager (the <code>PackageManager</code> command, or <em>Tools &gt; Package Manager</em>), search for <span class="mono">tapir</span>, install it and restart Rhino. Its components are on the <em>Tapir</em> tab in Grasshopper and work with the Archicad that runs Tapir. Its tool components, one per Archicad tool from Walls and Slabs to Lines and Texts, read and change Archicad elements with the names you know from Archicad\'s settings dialogs.':
        'Rhino で Package Manager（<code>PackageManager</code> コマンド、または <em>Tools &gt; Package Manager</em>）を開き、<span class="mono">tapir</span> を検索してインストールし、Rhino を再起動します。コンポーネントは Grasshopper の <em>Tapir</em> タブにあり、Tapir が動いている Archicad と連携します。Walls や Slabs から Lines や Texts まで、Archicad のツールごとにあるツールコンポーネントは、Archicad の設定ダイアログでおなじみの名前で Archicad の要素を読み取り、変更します。',
    '<a href="../grasshopper/">The Grasshopper guide</a>': '<a href="../grasshopper/">Grasshopper ガイド</a>',

    // Next step
    'Next step': '次のステップ',
    'Find a script': 'スクリプトを探す',
    'Scripts shared by architects, checked and adapted for any office.':
        '建築家が共有したスクリプトを、チェックしてどの事務所でも使えるようにしたものです。',
    'Browse scripts': 'スクリプトを見る',
    'The command reference': 'コマンドリファレンス',
    'Every Tapir command with its parameters, its response and a Python example.':
        'すべての Tapir コマンドを、パラメーター、レスポンス、Python の例とともに。',
    'Open the reference': 'リファレンスを開く',
    'Stuck?': '困ったら',
    'Ask on Discord': 'Discord で質問',
    'Architects, developers and the maintainers answer there. Or open an issue on GitHub.':
        '建築家、開発者、メンテナーが答えてくれます。GitHub で issue を作成することもできます。',
    'Join Discord': 'Discord に参加',

    // The official Python client for Tapir (multiconn_archicad)
    'For bigger scripts, use <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>, Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers. Start with its <a href="https://szamosimate.github.io/multiconn_archicad/getting-started/quickstart/">getting started page</a>: a short script that counts the walls of the open project. The <a href="../tutorials/first-python-script/">first Python script tutorial</a> runs it from the Tapir palette.':
        '大きめのスクリプトには、Tapir の公式 Python クライアント <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> を使ってください。Tapir と公式のすべてのコマンドにメソッドがあり、パラメーターは送信前にチェックされ、型付きの結果が返ります。まずは<a href="https://szamosimate.github.io/multiconn_archicad/getting-started/quickstart/">入門ページ</a>から始めてください。開いているプロジェクトの壁を数える短いスクリプトです。<a href="../tutorials/first-python-script/">最初の Python スクリプトのチュートリアル</a>では、これを Tapir パレットから実行します。'
});
