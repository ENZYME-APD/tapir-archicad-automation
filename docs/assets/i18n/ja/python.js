(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    // The Python page (python/index.html)
    'Archicad Python scripting | Tapir':
        'Python による Archicad スクリプト | Tapir',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Python':
        '<a href="../">Tapir</a> / <a href="../docs/">ドキュメント</a> / Python',
    'Archicad in <em>Python.</em>':
        'Archicad を <em>Python で。</em>',
    '<a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> is Tapir\'s official Python client: a method for every Tapir and Archicad command, parameters checked before they are sent, and answers as Python objects. Start with one open project and a short script.':
        '<a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> は Tapir の公式 Python クライアントです。Tapir と Archicad のすべてのコマンドにメソッドがあり、パラメーターは送信前にチェックされ、結果は Python オブジェクトで返ります。開いているプロジェクト一つと短いスクリプトから始めましょう。',
    'Your first <em>script.</em>':
        '最初の<em>スクリプト。</em>',
    'Four steps, from an empty folder to a script you run from Archicad\'s Tapir palette.':
        '空のフォルダーから、Archicad の Tapir パレットで実行するスクリプトまでの四つのステップです。',
    'Get ready':
        '準備する',
    'Install the Tapir Add-On, as <a href="../start/#install">Get started</a> shows, and <a href="https://docs.astral.sh/uv/getting-started/installation/">uv</a>, which runs Python scripts and installs what they need. The Tapir palette offers to install uv the first time it runs a Python script, so you may have it already.':
        '<a href="../start/#install">はじめに</a> のとおりに Tapir アドオンをインストールし、Python スクリプトを実行して必要なものをインストールする <a href="https://docs.astral.sh/uv/getting-started/installation/">uv</a> も入れます。Tapir パレットは初めて Python スクリプトを実行するときに uv のインストールを提案するので、すでに入っているかもしれません。',
    'Then open a project in Archicad. For this first script, keep only one Archicad open.':
        '次に Archicad でプロジェクトを開きます。この最初のスクリプトでは、Archicad を一つだけ開いておいてください。',
    'Write the script':
        'スクリプトを書く',
    'Save this as <code>count_walls.py</code> in any folder. The first block tells uv which Python and packages the script needs; the second tells the Tapir palette that the script only reads.':
        'これを任意のフォルダーに <code>count_walls.py</code> として保存します。最初のブロックはスクリプトに必要な Python とパッケージを uv に伝え、二つ目はこのスクリプトが読み取るだけであることを Tapir パレットに伝えます。',
    '<code>api</code> is your client: <code>api.tapir</code> holds Tapir\'s commands and <code>api.official</code> Archicad\'s own. <code>get_elements_by_type</code> returns the identifiers of the walls, which <code>len</code> counts. The script changes nothing in the project.':
        '<code>api</code> がクライアントです。<code>api.tapir</code> には Tapir のコマンドが、<code>api.official</code> には Archicad 自身のコマンドが入っています。<code>get_elements_by_type</code> は壁の識別子を返し、<code>len</code> がそれを数えます。このスクリプトはプロジェクトを何も変更しません。',
    'Run it':
        '実行する',
    'In a terminal, in the script\'s folder. The first run downloads the package; the numbers are your project\'s.':
        'ターミナルで、スクリプトのフォルダーから実行します。初回はパッケージをダウンロードします。数値はお使いのプロジェクトのものになります。',
    'To run it from Archicad, put the file in <code>Documents/Tapir/custom-scripts</code>, open <em>Tapir &gt; Tapir Palette</em>, choose <em>Reload scripts...</em> in its list, then choose the script and run it. The palette tells the script the port of its own Archicad and <code>UnifiedApi()</code> reads it, so the script works on the Archicad you started it from, even with several open.':
        'Archicad から実行するには、ファイルを <code>Documents/Tapir/custom-scripts</code> に置き、<em>Tapir &gt; Tapir Palette</em> を開いて、リストで <em>Reload scripts...</em> を選び、スクリプトを選んで実行します。パレットは自分の Archicad のポートをスクリプトに渡し、<code>UnifiedApi()</code> がそれを読むので、複数の Archicad が開いていても、起動元の Archicad で動作します。',
    'Call any command':
        '任意のコマンドを呼び出す',
    'Every Tapir command is a method of <code>api.tapir</code>, named in snake_case and grouped by task: <a href="../archicad-addon/#GetSelectedElements"><code>GetSelectedElements</code></a> is <code>api.tapir.element.get_selected_elements()</code>, <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a> is <code>api.tapir.element_creation.create_walls()</code>. Your editor\'s completion lists the groups, the methods and their parameters, and the <a href="https://szamosimate.github.io/multiconn_archicad/reference/commands/">command catalogue</a> lists them all. Add these lines to the script to print the selection and the project\'s name:':
        'Tapir のすべてのコマンドは <code>api.tapir</code> のメソッドで、名前は snake_case、作業ごとにグループ分けされています。<a href="../archicad-addon/#GetSelectedElements"><code>GetSelectedElements</code></a> は <code>api.tapir.element.get_selected_elements()</code>、<a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a> は <code>api.tapir.element_creation.create_walls()</code> です。エディターの補完がグループ、メソッド、そのパラメーターを表示し、<a href="https://szamosimate.github.io/multiconn_archicad/reference/commands/">コマンドカタログ</a> にはすべてが載っています。選択とプロジェクト名を表示するには、次の行をスクリプトに追加します。',
    'A command the client does not know yet can still be sent as plain JSON: <code>CoreCommands().post_tapir_command("GetProjectInfo")</code> returns its answer as a dictionary.':
        'クライアントがまだ知らないコマンドも、プレーンな JSON として送れます。<code>CoreCommands().post_tapir_command("GetProjectInfo")</code> は結果を辞書で返します。',
    'Good to know':
        '知っておきたいこと',
    '<b>Target</b><strong>Which Archicad</strong><span>Without a port, <code>UnifiedApi()</code> uses the first Archicad it finds on ports 19723 to 19743, not the window in front. Give one with <code>UnifiedApi(port=19724)</code>, but not in a script for the palette, which passes its own.</span>':
        '<b>対象</b><strong>どの Archicad か</strong><span>ポートを指定しないと、<code>UnifiedApi()</code> は手前のウィンドウではなく、ポート 19723〜19743 で最初に見つかった Archicad を使います。<code>UnifiedApi(port=19724)</code> で指定できますが、パレット用のスクリプトでは指定しないでください。パレットが自分のポートを渡します。</span>',
    '<b>Errors</b><strong>If it fails</strong><span><code>APIConnectionError</code> means no Archicad answered: open a project, and check the port. If <code>uv</code> is not recognized, install it and open a new terminal.</span>':
        '<b>エラー</b><strong>うまくいかないとき</strong><span><code>APIConnectionError</code> は、どの Archicad も応答しなかったことを意味します。プロジェクトを開き、ポートを確認してください。<code>uv</code> が認識されない場合は、インストールして新しいターミナルを開きます。</span>',
    '<b>Projects</b><strong>Several Archicads</strong><span>To find, choose or switch projects, add multiconn_archicad\'s <a href="https://szamosimate.github.io/multiconn_archicad/connection-management/discovery-and-selection/">connection management</a> when your tool needs it.</span>':
        '<b>プロジェクト</b><strong>複数の Archicad</strong><span>プロジェクトを探したり、選んだり、切り替えたりするには、ツールで必要になったときに multiconn_archicad の<a href="https://szamosimate.github.io/multiconn_archicad/connection-management/discovery-and-selection/">接続管理</a>を追加します。</span>',
    'Next step':
        '次のステップ',
    'Documentation':
        'ドキュメント',
    'The multiconn_archicad docs':
        'multiconn_archicad のドキュメント',
    'Element queries, properties, errors, several projects and whole applications, by the package\'s author.':
        '要素のクエリ、プロパティ、エラー、複数のプロジェクト、アプリケーション全体まで。パッケージの作者によるものです。',
    'Read the documentation':
        'ドキュメントを読む',
    'Tutorial':
        'チュートリアル',
    'Without a package':
        'パッケージなしで',
    'The same start with Tapir\'s own <span class="mono">aclib</span> helper and Python\'s standard library.':
        'Tapir 独自のヘルパー <span class="mono">aclib</span> と Python の標準ライブラリで、同じことから始めます。',
    'Read the tutorial':
        'チュートリアルを読む',
    'Reference':
        'リファレンス',
    'Every command':
        'すべてのコマンド',
    'Each Tapir command with its parameters, its answer and an example.':
        'Tapir の各コマンドを、パラメーター、結果、例とともに。',
    'Open the reference':
        'リファレンスを開く',
    'Script Archicad in Python with multiconn_archicad, Tapir\'s official Python client: install it, count the walls of the open project, and run the script from the Tapir palette.':
        'Tapir の公式 Python クライアント multiconn_archicad で Archicad を Python からスクリプト化します。インストールし、開いているプロジェクトの壁を数え、Tapir パレットからスクリプトを実行します。'
});
