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
    'Tapir works with Archicad <span data-live-value="archicad-range"></span>, on Windows and macOS.':
        'Tapir は Archicad <span data-live-value="archicad-range"></span> に対応し、Windows と macOS で動きます。',
    '<strong>macOS:</strong> unzip the download and open the app.':
        '<strong>macOS：</strong>ダウンロードしたファイルを解凍し、アプリを開きます。',
    '<strong>Prefer to install by hand?</strong> Download the <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> or <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> file for your Archicad version from the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">latest release</a>, then in Archicad: <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, browse to the file and click <em>OK</em>.':
        '<strong>手動でインストールしたい場合：</strong><a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">最新リリース</a>からお使いの Archicad バージョン用の <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> または <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> をダウンロードし、Archicad で <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em> を開いてファイルを選び、<em>OK</em> をクリックします。',
    'Tapir keeps itself up to date: it tells you when a new version is out and installs it for you.':
        'Tapir は自動で最新の状態を保ちます。新しいバージョンが出ると知らせ、インストールまで行います。',
    'Uninstall or remove Tapir': 'Tapir のアンインストール・削除',
    'Close Archicad, run the installer again, select the Archicad versions and click <em>Uninstall</em>. If Tapir was installed for all users of the computer, choose that option first (it needs administrator rights).':
        'Archicad を閉じ、インストーラーをもう一度実行して Archicad のバージョンを選び、<em>アンインストール</em>をクリックします。このコンピューターのすべてのユーザー用にインストールした場合は、先にそのオプションを選んでください（管理者権限が必要です）。',
    'Added by hand? In Archicad, open <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, select the Tapir add-on, click <em>Remove</em> and restart Archicad. Then delete the add-on file if you no longer need it.':
        '手動で追加した場合：Archicad で <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em> を開き、Tapir アドオンを選んで <em>Remove</em> をクリックし、Archicad を再起動します。不要になったらアドオンのファイルを削除してください。',

    // 2. Run a script
    'Run your first script': '最初のスクリプトを実行',
    'Tapir runs the scripts with <a href="https://docs.astral.sh/uv/">uv</a>, which brings the Python and the packages each script needs. If uv is not installed yet, Tapir offers to install it the first time you run a script.':
        'Tapir はスクリプトを <a href="https://docs.astral.sh/uv/">uv</a> で実行します。uv は各スクリプトに必要な Python とパッケージを用意します。uv がまだインストールされていなければ、最初にスクリプトを実行するときに Tapir がインストールを提案します。',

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
    '<code>path</code> is the folder (on macOS for example <code>/Users/me/Documents/Tapir scripts</code>). In JSON, a Windows path\'s backslashes are doubled.':
        '<code>path</code> はフォルダーです（macOS なら例えば <code>/Users/me/Documents/Tapir scripts</code>）。JSON では、Windows のパスのバックスラッシュを二重にします。',
    '<code>displayName</code> is the name the palette shows for the folder\'s scripts; without it, the folder\'s name is used.':
        '<code>displayName</code> は、パレットがそのフォルダーのスクリプトに表示する名前です。省略するとフォルダー名が使われます。',
    'Optionally, <code>includePattern</code> and <code>excludePattern</code> are regular expressions that choose which files of the folder the palette lists.':
        '必要に応じて、正規表現の <code>includePattern</code> と <code>excludePattern</code> で、フォルダー内のどのファイルをパレットに表示するかを選べます。',
    'The palette lists the folder\'s scripts next to the built-in ones the next time it loads its scripts.':
        '次にパレットがスクリプトを読み込むとき、そのフォルダーのスクリプトが組み込みスクリプトと並んで表示されます。',
    'Many scripts use the helpers of the built-in scripts, the <code>utilities</code> and <code>aclib</code> folders. A Tapir newer than 2.0.0 gives them to every script it runs, so nothing more is needed. With Tapir 2.0.0 or older, copy those two folders from <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">builtin-scripts</a> next to the script.':
        '多くのスクリプトは、組み込みスクリプトのヘルパーである <code>utilities</code> と <code>aclib</code> フォルダを使います。2.0.0 より新しい Tapir は、実行するすべてのスクリプトにこれらを提供するので、ほかに何もする必要はありません。Tapir 2.0.0 以前では、<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">builtin-scripts</a> からこの 2 つのフォルダをスクリプトと同じ場所にコピーしてください。',

    // 5. Python
    'Write a script of your own': '自分のスクリプトを書く',
    'Save this as <code>CountWalls.py</code> in the folder <code>Documents/Tapir/custom-scripts</code> (make the folder if it is not there yet). In Archicad, choose <em>Tapir Palette</em> from the <em>Tapir</em> menu, then <em>Reload scripts...</em> at the bottom of its script list, pick <em>CountWalls</em> and click <em>Run Script</em>. What it prints appears in Archicad\'s Session Report window.':
        'これを <code>CountWalls.py</code> としてフォルダー <code>Documents/Tapir/custom-scripts</code> に保存してください（フォルダーがまだなければ作成します）。Archicad で <em>Tapir</em> メニューから <em>Tapir Palette</em> を選び、スクリプト一覧の下にある <em>Reload scripts...</em> をクリックしてから、<em>CountWalls</em> を選んで <em>Run Script</em> をクリックします。スクリプトの出力は Archicad の Session Report ウィンドウに表示されます。',
    'The script uses <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>, Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers. The palette runs the script with uv, which installs Python and the package for you on the first run. The <a href="../tutorials/first-python-script/">first Python script tutorial</a> explains every line and what to do when it does not work.':
        'このスクリプトは Tapir の公式 Python クライアント <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> を使います。Tapir と公式のすべてのコマンドにメソッドがあり、パラメーターは送信前にチェックされ、型付きの結果が返ります。パレットはスクリプトを uv で実行し、初回の実行時に uv が Python とパッケージをインストールします。<a href="../tutorials/first-python-script/">最初の Python スクリプトのチュートリアル</a>では、各行の意味と、うまく動かないときの対処を説明しています。',
    '<strong>Without any package</strong>, for another language or to see what goes over the wire: Archicad answers JSON commands on <code>http://127.0.0.1:19723</code> while a project is open (with several Archicads open, the next ones use 19724, 19725 and so on). Tapir\'s commands are called through Archicad\'s <code>API.ExecuteAddOnCommand</code> command, in the <code>TapirCommand</code> namespace. Python\'s standard library is enough:':
        '<strong>パッケージを使わない方法</strong>：ほかの言語から使う場合や、実際に送られる内容を知りたい場合です。プロジェクトを開いている間、Archicad は <code>http://127.0.0.1:19723</code> で JSON コマンドに応答します（複数の Archicad を開いている場合、2 つ目以降は 19724、19725 と順に使います）。Tapir のコマンドは Archicad の <code>API.ExecuteAddOnCommand</code> コマンドを通じて、<code>TapirCommand</code> 名前空間で呼び出します。Python の標準ライブラリだけで十分です。',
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

    // Drawn Archicad screens, the Script Manager and the folded setup text
    'Tapir adds a <em>Tapir</em> menu to Archicad, with the <em>Tapir Palette</em>: a small bar with a list of scripts and a button that runs the one you pick. The built-in scripts are there from the start. Try <em>ProjectHealthCheck.py</em>: it lists elements without an ID, zones with the same number, unclassified elements and more, and changes the model only when you ask it to create Issues.':
        'Tapir は Archicad に <em>Tapir</em> メニューを追加します。その中の <em>Tapir Palette</em> は、スクリプトの一覧と、選んだスクリプトを実行するボタンが並んだ小さなバーです。組み込みスクリプトは最初から入っています。<em>ProjectHealthCheck.py</em> を試してみてください。ID のない要素、同じ番号のゾーン、分類されていない要素などを一覧にします。モデルを変更するのは、Issues の作成を指示したときだけです。',
    'What this step looks like in Archicad':
        'この手順の Archicad での見え方',
    '<strong>Open the palette.</strong> In Archicad\'s menu bar, choose <em>Tapir &gt; Tapir Palette</em>.':
        '<strong>パレットを開く。</strong>Archicad のメニューバーで <em>Tapir &gt; Tapir Palette</em> を選びます。',
    '<strong>Pick a script, run it.</strong> Choose <em>ProjectHealthCheck.py</em> in the palette\'s list, then click the triangle, <em>Run Script</em>.':
        '<strong>スクリプトを選んで実行する。</strong>パレットの一覧で <em>ProjectHealthCheck.py</em> を選び、三角形のボタン <em>Run Script</em> をクリックします。',
    '<strong>See what it found.</strong> The script opens its own window: press <em>Run checks</em>, then click a finding to see it highlighted in the model.':
        '<strong>結果を見る。</strong>スクリプトが専用のウィンドウを開きます。<em>Run checks</em> を押し、見つかった項目をクリックすると、モデル上でハイライトされます。',
    '<em>Tapir &gt; Manage Script Shortcuts...</em> puts up to six scripts in the Tapir menu, as <em>Run Script Shortcut 1</em> to <em>6</em>.':
        '<em>Tapir &gt; Manage Script Shortcuts...</em> を使うと、最大 6 つのスクリプトを <em>Run Script Shortcut 1</em> 〜 <em>6</em> として Tapir メニューに置けます。',
    'The round button at the right end of the palette, <em>Record</em>, records the commands Archicad is sent while it is on, by your scripts, Grasshopper or an AI assistant. Press it again to stop: Tapir saves them as a Python script that sends the same commands again, listed in the palette under <em>Recordings</em>. Official Archicad commands are in it when Tapir\'s scripts or its Grasshopper plugin sent them.':
        'パレット右端の丸いボタン <em>Record</em> は、オンの間に Archicad が受け取ったコマンドを記録します。スクリプト、Grasshopper、AI アシスタントから送られたものです。もう一度押すと停止し、Tapir はそれを同じコマンドをもう一度送る Python スクリプトとして保存します。パレットでは <em>Recordings</em> の下に表示されます。Archicad の公式コマンドは、Tapir のスクリプトまたは Grasshopper プラグインが送ったときに含まれます。',
    'Show the text to paste':
        '貼り付けるテキストを表示',
    'The <a href="../scripts/">Scripts</a> page collects scripts shared by the community, each one reviewed before it is listed. Install them from Archicad: choose <em>Tapir &gt; Script Manager...</em>, open the <em>Get scripts</em> tab, pick a script and click <em>Install</em>. It then appears in the palette\'s list, under <em>Marketplace</em>.':
        '<a href="../scripts/">スクリプト</a>ページには、コミュニティが共有したスクリプトが集まっています。どれも掲載前にレビューされています。Archicad からインストールできます。<em>Tapir &gt; Script Manager...</em> を選び、<em>Get scripts</em> タブを開いてスクリプトを選び、<em>Install</em> をクリックします。するとパレットの一覧の <em>Marketplace</em> の下に表示されます。',
    'Your Tapir has no <em>Script Manager...</em> yet? It came with Tapir 2.0.1: choose <em>Check for Updates...</em> in the <em>Tapir</em> menu.':
        'お使いの Tapir にまだ <em>Script Manager...</em> がない場合、これは Tapir 2.0.1 で追加されたものです。<em>Tapir</em> メニューの <em>Check for Updates...</em> を選んでください。',
    '<strong>Install it.</strong> In <em>Tapir &gt; Script Manager...</em>, the <em>Get scripts</em> tab lists the scripts of the Scripts page. Pick one and click <em>Install</em>.':
        '<strong>インストールする。</strong><em>Tapir &gt; Script Manager...</em> の <em>Get scripts</em> タブに、スクリプトページのスクリプトが並びます。1 つ選んで <em>Install</em> をクリックします。',
    '<strong>Run it from the palette.</strong> The script is in the palette\'s list, under <em>Marketplace</em>.':
        '<strong>パレットから実行する。</strong>スクリプトはパレットの一覧の <em>Marketplace</em> の下にあります。',
    'A script from somewhere else, or a folder of your own':
        'ほかから入手したスクリプト、または自分のフォルダー',
    'A script you downloaded or wrote yourself: put it in the <code>Documents/Tapir/custom-scripts</code> folder in your user folder (<em>Add scripts... &gt; Open my scripts folder</em> in the Script Manager opens it), then choose <em>Reload scripts...</em> at the bottom of the palette\'s list.':
        'ダウンロードしたスクリプトや自分で書いたスクリプトは、ユーザーフォルダーの <code>Documents/Tapir/custom-scripts</code> フォルダーに入れます（Script Manager の <em>Add scripts... &gt; Open my scripts folder</em> で開けます）。その後、パレットの一覧の一番下にある <em>Reload scripts...</em> を選びます。',
    'A folder elsewhere, such as one your office shares: tell Tapir about it in its configuration file, <code>Documents/Tapir/config.json</code> in your user folder (Tapir writes it the first time it runs). Add the folder to its <code>localFolders</code> list, keeping the rest of the file as it is:':
        '事務所で共有しているフォルダーなど、別の場所にあるフォルダーは、Tapir の設定ファイル、ユーザーフォルダーの <code>Documents/Tapir/config.json</code> で指定します（初回起動時に Tapir が作成します）。ファイルのほかの部分はそのままにして、<code>localFolders</code> の一覧にフォルダーを追加します:',

    // The drawn installer and its install modes
    '<strong>Open the installer.</strong> It lists every Archicad on the computer and what Tapir each has. Leave <em>Install for me</em> chosen, tick the Archicad versions you want and click <em>Install</em>.':
        '<strong>インストーラーを開きます。</strong>コンピューター上のすべての Archicad と、それぞれの Tapir が一覧表示されます。<em>Install for me</em> を選んだまま、使う Archicad のバージョンにチェックを入れて <em>Install</em> をクリックします。',
    '<strong>Windows:</strong> <em>Install for me</em> needs no administrator rights. <em>Install for all users of this computer</em> puts the add-on into the Archicad folder under Program Files, which asks for them.':
        '<strong>Windows:</strong><em>Install for me</em> は管理者権限が不要です。<em>Install for all users of this computer</em> は Program Files 内の Archicad フォルダーにアドオンを入れるため、管理者権限を求めます。',
    'What the installer looks like': 'インストーラーの画面',
    // What to do with each code box
    'Save as CountWalls.py in Documents/Tapir/custom-scripts': 'CountWalls.py として Documents/Tapir/custom-scripts に保存',
    'Paste into claude_desktop_config.json': 'claude_desktop_config.json に貼り付け',
    'Add to Documents/Tapir/config.json': 'Documents/Tapir/config.json に追加',
    'Save as version.py and run it with Python': 'version.py として保存し、Python で実行'
});
