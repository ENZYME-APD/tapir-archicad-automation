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
    'Three steps, from an empty folder to a script you run from Archicad\'s Tapir palette. For everything after it, read <a href="https://szamosimate.github.io/multiconn_archicad/">multiconn_archicad\'s documentation</a>.':
        '空のフォルダーから、Archicad の Tapir パレットで実行するスクリプトまでの三つのステップです。その先のことは、<a href="https://szamosimate.github.io/multiconn_archicad/">multiconn_archicad のドキュメント</a>をお読みください。',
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
    'Next step':
        '次のステップ',
    'Documentation':
        'ドキュメント',
    'The multiconn_archicad docs':
        'multiconn_archicad のドキュメント',
    'Every command, element queries, properties, errors, several projects and whole applications, by the package\'s author.':
        'すべてのコマンド、要素のクエリ、プロパティ、エラー、複数のプロジェクト、アプリケーション全体まで。パッケージの作者によるものです。',
    'Read the documentation':
        'ドキュメントを読む',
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
