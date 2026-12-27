/* 日本語: the heads, headings and introductions of the reference pages (archicad-addon/, api-coverage/,
   gh-coverage/), which stay mostly English (data-i18n-partial). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    // The command reference (archicad-addon/)
    'Archicad JSON API commands reference | Tapir': 'Archicad JSON API コマンドリファレンス | Tapir',
    'Every JSON command the Tapir add-on adds to Archicad, with its parameters, its response and a Python example, and how to call one from Python.':
        'Tapir アドオンが Archicad に追加するすべての JSON コマンドを、パラメーター、レスポンス、Python の例とともに掲載し、Python から呼び出す方法も説明します。',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Commands': '<a href="../">Tapir</a> / <a href="../docs/">ドキュメント</a> / コマンド',
    'Tapir <em>commands.</em>': 'Tapir <em>コマンド。</em>',
    'The JSON commands the Tapir add-on registers in Archicad, in the <code>TapirCommand</code> namespace, next to Graphisoft\'s official commands. Each command shows its parameters, its response and an example.':
        'Tapir アドオンが Archicad に登録する JSON コマンドです。Graphisoft の公式コマンドと並んで、<code>TapirCommand</code> 名前空間にあります。各コマンドにパラメーター、レスポンス、例を示します。',
    'New to Tapir? <a href="../start/">Get started</a> shows how to install it and run a first script. Looking for something no command does? <a href="../limits/">What the Archicad API can\'t do</a> lists what Graphisoft\'s API does not offer, with what to do instead.':
        'Tapir は初めてですか？<a href="../start/">はじめる</a>で、インストールと最初のスクリプトの実行方法を説明しています。どのコマンドにもできないことを探していますか？<a href="../limits/">Archicad API にできないこと</a>に、Graphisoft の API が提供していないものと代わりにできることをまとめています。',
    'Calling a <em>command.</em>': 'コマンドの<em>呼び出し。</em>',
    'Archicad answers JSON commands on <code>http://127.0.0.1:19723</code> while a project is open (the next Archicads opened use 19724, 19725 and so on). A Tapir command is sent through Archicad\'s <code>API.ExecuteAddOnCommand</code> command.':
        'プロジェクトを開いている間、Archicad は <code>http://127.0.0.1:19723</code> で JSON コマンドに応答します（続けて開いた Archicad は 19724、19725 などを使います）。Tapir コマンドは Archicad の <code>API.ExecuteAddOnCommand</code> コマンドを通じて送ります。',
    'Python standard library': 'Python 標準ライブラリ',
    'Graphisoft\'s <a href="https://pypi.org/project/archicad/"><code>archicad</code> package</a>':
        'Graphisoft の <a href="https://pypi.org/project/archicad/"><code>archicad</code> パッケージ</a>',
    'The examples of the commands below use <code>aclib</code>, the small helper in <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Examples">archicad-addon/Examples</a> that sends commands the same way as the standard-library script.':
        '以下のコマンドの例では、<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Examples">archicad-addon/Examples</a> にある小さなヘルパー <code>aclib</code> を使います。標準ライブラリのスクリプトと同じ方法でコマンドを送ります。',
    'All <em>commands.</em>': 'すべての<em>コマンド。</em>',

    // The two coverage pages
    'Coverage at a <em>glance.</em>': 'カバレッジの<em>概要。</em>',
    'By group': 'グループ別',
    'The whole <em>checklist.</em>': 'チェックリストの<em>全体。</em>',

    // The Archicad API coverage (api-coverage/)
    'Archicad API coverage checklist | Tapir': 'Archicad API カバレッジチェックリスト | Tapir',
    'Which parts of Graphisoft\'s Archicad API the Tapir add-on uses, item by item, kept up to date from every issue, pull request and push to the repository.':
        'Tapir アドオンが Graphisoft の Archicad API のどの部分を使っているかを項目ごとに示します。リポジトリへの issue、pull request、push のたびに更新されます。',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / API coverage': '<a href="../">Tapir</a> / <a href="../docs/">ドキュメント</a> / API カバレッジ',
    'Archicad API <em>coverage.</em>': 'Archicad API <em>カバレッジ。</em>',
    'What Tapir covers of Graphisoft\'s Archicad API, item by item.': 'Tapir が Graphisoft の Archicad API の何をカバーしているかを、項目ごとに示します。',
    'Which parts of the Archicad API (<span id="archicad-range">every supported Archicad version</span>: C functions with their older names and command ids, and the C++ API) the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> uses, updated several times a day and on every release. See also the <a href="../archicad-addon/">command reference</a>.':
        '<a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir アドオン</a>が Archicad API（<span id="archicad-range">サポートするすべての Archicad バージョン</span>：旧名称とコマンド ID を含む C 関数、および C++ API）のどの部分を使っているか。1 日に数回と、リリースのたびに更新されます。<a href="../archicad-addon/">コマンドリファレンス</a>もご覧ください。',
    'By part of the API': 'API の部分別',

    // The Grasshopper coverage (gh-coverage/)
    'Grasshopper coverage of the Tapir commands | Tapir': 'Tapir コマンドの Grasshopper カバレッジ | Tapir',
    'Which Tapir commands for Archicad the components of the Tapir Grasshopper plugin call, and whether they cover each command\'s parameters or still miss some.':
        'Tapir Grasshopper プラグインのコンポーネントが Archicad 用のどの Tapir コマンドを呼び出し、各コマンドのパラメーターをカバーしているか、まだ足りないものがあるか。',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Grasshopper coverage': '<a href="../">Tapir</a> / <a href="../docs/">ドキュメント</a> / Grasshopper カバレッジ',
    'Grasshopper <em>coverage.</em>': 'Grasshopper <em>カバレッジ。</em>',
    'Which Tapir commands the Grasshopper components call, and the parameters they still miss.':
        'Grasshopper コンポーネントがどの Tapir コマンドを呼び出し、どのパラメーターがまだ足りないか。',
    'Which JSON commands of the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> a component of the Tapir Grasshopper plugin calls, and whether its components cover the command\'s parameters, updated several times a day and on every release. This is a static check of the plugin\'s code: it shows which parameters the components name, not that each one works. See also the <a href="../archicad-addon/">command reference</a> and the <a href="../api-coverage/">Archicad API coverage</a>.':
        'Tapir Grasshopper プラグインのコンポーネントが <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir アドオン</a>のどの JSON コマンドを呼び出し、そのコンポーネントがコマンドのパラメーターをカバーしているか。1 日に数回と、リリースのたびに更新されます。これはプラグインのコードの静的チェックです。コンポーネントがどのパラメーターを指定しているかを示すもので、それぞれが動作することを示すものではありません。<a href="../archicad-addon/">コマンドリファレンス</a>と <a href="../api-coverage/">Archicad API カバレッジ</a>もご覧ください。',
    'Parameters of the used commands': '使用中のコマンドのパラメーター',

    // The field coverage (field-coverage/), and its block on the API coverage page
    'Field coverage of the Archicad element types | Tapir':
        'Archicad 要素タイプのフィールドカバレッジ | Tapir',
    'Which settings of every Archicad element type a Tapir command has a key of its own for, and which a script can reach only through GetElementFields and SetElementFields.':
        '各 Archicad 要素タイプのどの設定に Tapir コマンドの専用キーがあり、どの設定にはスクリプトが GetElementFields と SetElementFields でしか届かないか。',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Field coverage':
        '<a href="../">Tapir</a> / <a href="../docs/">ドキュメント</a> / フィールドカバレッジ',
    'Field <em>coverage.</em>':
        'フィールド<em>カバレッジ。</em>',
    'Which settings of each Archicad element type a Tapir command has a key for, and which a script reaches only through the generic field commands.':
        '各 Archicad 要素タイプのどの設定に Tapir コマンドのキーがあり、どの設定にはスクリプトが汎用のフィールドコマンドでしか届かないか。',
    'Every field of every element type of the Archicad API (<code>API_WallType.thickness</code>, <code>API_RoofType.shellBase.topMat</code>, …), and whether code of the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> writes or reads it by name, so that a command most likely has a key of its own for it. The rest a script reaches only through <a href="../archicad-addon/#GetElementFields"><code>GetElementFields</code></a> and <a href="../archicad-addon/#SetElementFields"><code>SetElementFields</code></a>, on Archicad 29 and 30. This is a static estimate from the code, updated with every push to main, not a test: "key, written" means some code writes the field by name, not that the command applies the value. A command can still answer success and leave the value as it was (#3054), so 100 % here means "has a key", not "takes effect". The <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Test/FieldAudit">field round trip audit</a> measures that in a running Archicad. See also the <a href="../archicad-addon/">command reference</a> and the <a href="../api-coverage/">Archicad API coverage</a>.':
        'Archicad API の各要素タイプのすべてのフィールド（<code>API_WallType.thickness</code>, <code>API_RoofType.shellBase.topMat</code>, …）と、<a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir アドオン</a>のコードがそれを名前で書き込むか読み取るか。そうであれば、コマンドに専用のキーがある可能性が高いということです。それ以外のフィールドには、Archicad 29 と 30 で、スクリプトが <a href="../archicad-addon/#GetElementFields"><code>GetElementFields</code></a> と <a href="../archicad-addon/#SetElementFields"><code>SetElementFields</code></a> からしか届きません。これはコードからの静的な推定で、main への push のたびに更新されますが、テストではありません。「key, written」は、コードがそのフィールドを名前で書き込むことを意味し、コマンドがその値を適用することを意味しません。コマンドが成功を返しても値が変わらないことがあります（#3054）。そのため、ここでの 100 % は「キーがある」という意味で、「反映される」という意味ではありません。<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Test/FieldAudit">フィールドのラウンドトリップ監査</a>が、実行中の Archicad でそれを測定します。<a href="../archicad-addon/">コマンドリファレンス</a>と <a href="../api-coverage/">Archicad API カバレッジ</a>もご覧ください。',
    'By element type':
        '要素タイプ別',
    'Element settings':
        '要素の設定',
    'A call such as <code>ACAPI_Element_Change</code> counts as one used item above, though a command may write only some of an element\'s settings with it. The <a href="../field-coverage/">field coverage</a> lists every setting of every element type, and whether a command has a key of its own for it.':
        '<code>ACAPI_Element_Change</code> のような呼び出しは上では使用済みの 1 項目として数えられますが、コマンドはそれで要素の設定の一部しか書き込まないことがあります。<a href="../field-coverage/">フィールドカバレッジ</a>には、各要素タイプのすべての設定と、コマンドに専用のキーがあるかどうかが載っています。',
    // Links to How Tapir works (dev/), the page for developers
    'Want to add a command yourself? <a href="../dev/#add">How Tapir works</a> shows where the add-on\'s code lives and what a new command needs.':
        '自分でコマンドを追加しますか？<a href="../dev/#add">Tapir の仕組み</a>では、アドオンのコードの場所と、新しいコマンドに必要なものを紹介しています。',
    'An item no command uses yet is work you can take on: <a href="../dev/#add">How Tapir works</a> shows where the add-on\'s code lives and how a command is added.':
        'まだどのコマンドも使っていない項目は、あなたが引き受けられる作業です。<a href="../dev/#add">Tapir の仕組み</a>では、アドオンのコードの場所とコマンドの追加方法を紹介しています。',
    'A field without a key of its own is work you can take on: <a href="../dev/#find-addon">How Tapir works</a> shows where the add-on\'s code lives and how to build it.':
        '専用のキーがないフィールドは、あなたが引き受けられる作業です。<a href="../dev/#find-addon">Tapir の仕組み</a>では、アドオンのコードの場所とビルド方法を紹介しています。',
    'A command without a component is work you can take on: <a href="../dev/#find-grasshopper">How Tapir works</a> shows where the plugin\'s code lives.':
        'コンポーネントのないコマンドは、あなたが引き受けられる作業です。<a href="../dev/#find-grasshopper">Tapir の仕組み</a>では、プラグインのコードの場所を紹介しています。',
});
