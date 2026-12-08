/* 日本語: the Tapir and AI page (ai/index.html). See ../README.md.
   The two prompts are translated too (an AI tool understands them in any language), the Python
   example stays as it is. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Tapir Archicad MCP server for Claude and ChatGPT | Tapir': 'Claude と ChatGPT のための Tapir Archicad MCP サーバー | Tapir',
    'The free Tapir Archicad MCP server: connect Claude, ChatGPT, Codex, Antigravity or a local model (LM Studio, Ollama) to Archicad through Tapir in four steps, with a prompt to start with and how to let an AI write a script.':
        '無料の Tapir Archicad MCP サーバー。Tapir を通じて Claude、ChatGPT、Codex、Antigravity、ローカルモデル(LM Studio、Ollama)を 4 つのステップで Archicad につなぐ方法、最初に試すプロンプト、スクリプトを AI に書かせる方法を紹介します。',
    '<a href="../">Tapir</a> / AI': '<a href="../">Tapir</a> / AI',
    'Tapir and <em>AI.</em>': 'Tapir と <em>AI。</em>',
    'An AI assistant can read your Archicad project and change it through Tapir. You ask in plain words; it sends the commands to the Archicad running on your computer.':
        'AI アシスタントは Tapir を通じて Archicad プロジェクトを読み取り、変更できます。普段の言葉で頼むだけで、アシスタントがお使いのコンピュータで動いている Archicad にコマンドを送ります。',

    // Two ways
    'Two ways to <em>connect.</em>': '<em>つなぎ方は二通り。</em>',
    'Both talk to the same Tapir commands on port 19723, on your own computer.':
        'どちらも、お使いのコンピュータ上のポート 19723 で同じ Tapir コマンドを使います。',
    'While you chat': 'チャットしながら',
    'An MCP server': 'MCP サーバー',
    'The AI tool calls Tapir\'s commands itself, while you chat. Works with apps that support the Model Context Protocol (MCP), such as Claude, Antigravity, Codex, and local models in LM Studio or Ollama.':
        'チャットの間に、AI ツールが自分で Tapir のコマンドを呼び出します。Claude、Antigravity、Codex、LM Studio や Ollama のローカルモデルなど、Model Context Protocol (MCP) に対応したアプリで使えます。',
    'Set it up': '設定する',
    'Any AI tool': 'どの AI ツールでも',
    'A script the AI writes': 'AI が書くスクリプト',
    'Any AI tool can write a short Python script that sends Tapir commands. You read it, then run it from the Tapir palette or a terminal.':
        'どの AI ツールでも、Tapir コマンドを送る短い Python スクリプトを書けます。内容を読んでから、Tapir パレットかターミナルで実行します。',
    'How it works': '仕組み',

    // Set up the MCP server
    'Set up the MCP server': 'MCP サーバーを設定する',
    'Connect it in <em>four steps.</em>': '<em>4 ステップで接続。</em>',
    'The steps use Claude; for Antigravity, Codex, local models and other apps, only step 2 changes (see below). There is nothing to program, and the first time takes about ten minutes.':
        '手順は Claude を例にしています。Antigravity、Codex、ローカルモデル、その他のアプリで変わるのはステップ 2 だけです(下記参照)。プログラミングは不要で、初回は 10 分ほどかかります。',
    'Check what you need': '必要なものを確認する',
    '<strong>Archicad with Tapir:</strong> the Tapir Add-On loaded and a project open. Not yet? <a href="../start/#install">Install Tapir</a> first.':
        '<strong>Tapir 入りの Archicad:</strong>Tapir Add-On が読み込まれ、プロジェクトが開いていること。まだの場合は、先に<a href="../start/#install">Tapir をインストール</a>してください。',
    '<strong>uv:</strong> the tool that downloads and starts the MCP server. If you have run a script from the Tapir palette, it is already installed. If not, run the line below for your system, in PowerShell on Windows or in Terminal on macOS, then close that window.':
        '<strong>uv:</strong>MCP サーバーをダウンロードして起動するツールです。Tapir パレットからスクリプトを実行したことがあれば、すでにインストールされています。まだなら、お使いのシステム用の下の行を Windows では PowerShell、macOS ではターミナルで実行し、そのウィンドウを閉じてください。',
    '<strong>An AI app that works with MCP:</strong> Claude Desktop, Claude Code, Antigravity, Cursor, VS Code and others.':
        '<strong>MCP に対応した AI アプリ:</strong>Claude Desktop、Claude Code、Antigravity、Cursor、VS Code など。',
    'Add Tapir to Claude': 'Claude に Tapir を追加する',
    '<strong>Claude Desktop:</strong> open <em>Settings &gt; Developer</em> and click <em>Edit Config</em>. It shows the file <span class="mono">claude_desktop_config.json</span>; open it in a text editor.':
        '<strong>Claude Desktop:</strong><em>Settings &gt; Developer</em> を開き、<em>Edit Config</em> をクリックします。ファイル <span class="mono">claude_desktop_config.json</span> が表示されるので、テキストエディターで開きます。',
    'Paste this into the file and save it. If the file already lists other servers, keep them: add only the <span class="mono">ArchicadTapir</span> entry inside <span class="mono">mcpServers</span>, with a comma after the entry before it.':
        'これをファイルに貼り付けて保存します。ほかのサーバーがすでに書かれている場合は残したまま、<span class="mono">mcpServers</span> の中に <span class="mono">ArchicadTapir</span> の項目だけを追加し、その前の項目の後ろにカンマを付けます。',
    '<strong>Claude Code:</strong> run this one line in a terminal instead of editing a file.':
        '<strong>Claude Code:</strong>ファイルを編集する代わりに、ターミナルでこの 1 行を実行します。',
    '<strong>Other apps</strong>, such as Antigravity, Codex, LM Studio, Ollama, Cursor or VS Code: see <a href="#other-apps">Other AI apps</a> below.':
        '<strong>その他のアプリ</strong>(Antigravity、Codex、LM Studio、Ollama、Cursor、VS Code など):下の<a href="#other-apps">その他の AI アプリ</a>を参照してください。',
    '<strong>Claude Desktop from the Microsoft Store</strong> does not read this file. Download <span class="mono">tapir-archicad.mcpb</span> from the server\'s <a href="https://github.com/SzamosiMate/tapir-archicad-MCP/releases/latest">latest release</a> and open it with Claude Desktop instead.':
        '<strong>Microsoft Store 版の Claude Desktop</strong> はこのファイルを読みません。代わりにサーバーの<a href="https://github.com/SzamosiMate/tapir-archicad-MCP/releases/latest">最新リリース</a>から <span class="mono">tapir-archicad.mcpb</span> をダウンロードし、Claude Desktop で開いてください。',
    'Restart the app': 'アプリを再起動する',
    'Quit the app completely and open it again: closing its window is not enough. On Windows, right-click the Claude icon next to the clock and choose <em>Quit</em>. The first start takes a minute while uv downloads the server.':
        'アプリを完全に終了してから開き直します。ウィンドウを閉じるだけでは不十分です。Windows では、時計の横の Claude アイコンを右クリックして <em>Quit</em> を選びます。初回の起動は、uv がサーバーをダウンロードするため 1 分ほどかかります。',
    'Ask a first question': '最初の質問をする',
    'With a project open in Archicad, start a new chat and ask the question below. The AI asks before it uses a Tapir tool; allow it. It answers with the open Archicad and its project name. Then try the <a href="#prompt">prompt to start with</a>.':
        'Archicad でプロジェクトを開いた状態で新しいチャットを始め、下の質問をします。AI は Tapir のツールを使う前に確認するので、許可してください。開いている Archicad とそのプロジェクト名が返ってきます。次に<a href="#prompt">最初に試すプロンプト</a>を試してください。',
    'a first test': '最初のテスト',
    'What Archicad projects do I have open?': '開いている Archicad プロジェクトはどれですか?',
    'Problems and fixes': '問題と対処法',
    'What you see': '表示される内容',
    'What to do': '対処法',
    'The app cannot find <code>uvx</code>, or Tapir is not in its list of servers':
        'アプリが <code>uvx</code> を見つけられない、またはサーバーの一覧に Tapir がない',
    'An app started from the Start menu or the Dock may not find uv. Run <code>where uvx</code> (Windows) or <code>which uvx</code> (macOS) in a terminal and put the path it prints in place of <code>"uvx"</code>, for example <code>"C:\\\\Users\\\\you\\\\.local\\\\bin\\\\uvx.exe"</code>. In the file, write each backslash twice. Then restart the app.':
        'スタートメニューや Dock から起動したアプリは uv を見つけられないことがあります。ターミナルで <code>where uvx</code>(Windows)または <code>which uvx</code>(macOS)を実行し、表示されたパスを <code>"uvx"</code> の代わりに入れます。例:<code>"C:\\\\Users\\\\you\\\\.local\\\\bin\\\\uvx.exe"</code>。ファイルではバックスラッシュをそれぞれ 2 つ書きます。その後アプリを再起動します。',
    'The app reports an error in the settings file': 'アプリが設定ファイルのエラーを表示する',
    'A comma or bracket is missing or one too many. Every server entry but the last ends with a comma, and every <code>{</code> has its <code>}</code>. Compare the file with the text in step 2.':
        'カンマか括弧が足りないか、多すぎます。最後以外のサーバー項目はカンマで終わり、すべての <code>{</code> には対応する <code>}</code> があります。ファイルをステップ 2 のテキストと比べてください。',
    'The AI finds no Archicad': 'AI が Archicad を見つけられない',
    'Open a project in Archicad, and check that Tapir is loaded: it is listed in <em>Options &gt; Add-On Manager</em>. An Archicad without Tapir is reported as unavailable.':
        'Archicad でプロジェクトを開き、Tapir が読み込まれているか確認します。<em>オプション &gt; アドオンマネージャ</em> に表示されていれば読み込まれています。Tapir のない Archicad は利用不可と表示されます。',
    'Something else': 'その他',
    'The server writes a log to the folder <code>.tapir_mcp/logs</code> in your home folder. <a href="https://discord.gg/NAnSennmpY">Ask on Discord</a> with its last lines.':
        'サーバーはホームフォルダーの <code>.tapir_mcp/logs</code> フォルダーにログを書きます。その最後の数行を添えて<a href="https://discord.gg/NAnSennmpY">Discord で質問</a>してください。',

    // Other AI apps
    'Antigravity, OpenAI and local models': 'Antigravity、OpenAI、ローカルモデル',
    'Other AI <em>apps.</em>': 'その他の AI <em>アプリ。</em>',
    'Steps 1, 3 and 4 above stay the same for every app; only where you add Tapir in step 2 changes.':
        '上のステップ 1、3、4 はどのアプリでも同じです。変わるのはステップ 2 で Tapir を追加する場所だけです。',
    'OpenAI: Codex and ChatGPT': 'OpenAI:Codex と ChatGPT',
    '<strong>Codex</strong>, OpenAI\'s agent, starts the Tapir server on your computer: its app, the <span class="mono">codex</span> command and its editor extension all read the same settings file, <span class="mono">~/.codex/config.toml</span>. Run the command in the first box once in a terminal, or paste the second box into that file.':
        'OpenAI のエージェント <strong>Codex</strong> は、お使いのコンピューターで Tapir サーバーを起動します。そのアプリ、<span class="mono">codex</span> コマンド、エディター拡張機能は、すべて同じ設定ファイル <span class="mono">~/.codex/config.toml</span> を読みます。1 つ目の枠のコマンドをターミナルで一度実行するか、2 つ目の枠をそのファイルに貼り付けてください。',
    '<strong>Chats in ChatGPT</strong> reach only MCP servers on the internet, not the one on your computer. There, let ChatGPT <a href="../ai/#scripts">write a script</a> instead.':
        '<strong>ChatGPT のチャット</strong>が使えるのはインターネット上の MCP サーバーだけで、お使いのコンピューター上のサーバーには届きません。ChatGPT では代わりに<a href="../ai/#scripts">スクリプトを書かせて</a>ください。',
    'Google: Antigravity': 'Google:Antigravity',
    'In <strong>Antigravity</strong>\'s Agent panel, click <em>…</em> at the top, then <em>MCP Servers</em>, <em>Manage MCP Servers</em> and <em>View raw config</em>. It opens the file <span class="mono">mcp_config.json</span>: paste the text in the box (the same as in step 2) and save. If the file already lists other servers, keep them, as in step 2.':
        '<strong>Antigravity</strong> の Agent パネル上部の <em>…</em> をクリックし、<em>MCP Servers</em>、<em>Manage MCP Servers</em>、<em>View raw config</em> の順にクリックします。ファイル <span class="mono">mcp_config.json</span> が開くので、枠のテキスト(ステップ 2 と同じ)を貼り付けて保存します。ほかのサーバーがすでに書かれている場合は、ステップ 2 と同じように残してください。',
    'Local models: LM Studio': 'ローカルモデル:LM Studio',
    'With a local model, the AI runs on your own computer, so what it reads from your project stays there. <strong>LM Studio</strong> downloads open models and chats with them in one app, and connects to MCP servers from version 0.3.17.':
        'ローカルモデルでは AI が自分のコンピューターで動くので、プロジェクトから読んだ内容は外に出ません。<strong>LM Studio</strong> は 1 つのアプリでオープンモデルをダウンロードしてチャットでき、バージョン 0.3.17 から MCP サーバーに接続できます。',
    'Open the <em>Program</em> tab in the right sidebar, click <em>Install &gt; Edit mcp.json</em>, paste the text in the box (the same as in step 2) and save. LM Studio shows each Tapir call and waits for you to allow it.':
        '右サイドバーの <em>Program</em> タブを開き、<em>Install &gt; Edit mcp.json</em> をクリックして、枠のテキスト(ステップ 2 と同じ)を貼り付けて保存します。LM Studio は Tapir の呼び出しを 1 回ずつ表示し、許可を待ちます。',
    'Local models: Ollama': 'ローカルモデル:Ollama',
    '<strong>Ollama</strong> runs the model but does not connect to MCP servers itself. Its <span class="mono">ollama launch</span> command starts Claude Code or Codex on a local model instead, and they connect to Tapir: add Tapir to Claude Code once, then start it through Ollama. For Codex, add Tapir as above and run <span class="mono">ollama launch codex</span>.':
        '<strong>Ollama</strong> はモデルを動かしますが、自分では MCP サーバーに接続しません。代わりに <span class="mono">ollama launch</span> コマンドが Claude Code や Codex をローカルモデルで起動し、それらが Tapir に接続します。Tapir を Claude Code に一度追加し、その後は Ollama から起動してください。Codex の場合は上のように Tapir を追加し、<span class="mono">ollama launch codex</span> を実行します。',
    'Set the context length to at least 64000 tokens in Ollama\'s settings; with less, the agent loses track of the task.':
        'Ollama の設定でコンテキスト長を 64000 トークン以上にしてください。短いと、エージェントが作業の流れを見失います。',
    'Local models: Open WebUI': 'ローカルモデル:Open WebUI',
    '<strong>Open WebUI</strong>, a chat page often used with Ollama, connects to MCP servers over HTTP only, from version 0.6.31. Start the Tapir server with the command in the box and keep that terminal open. Then, in Open WebUI\'s admin settings, add a server of the type <em>MCP (Streamable HTTP)</em> with the address <span class="mono">http://127.0.0.1:8000/mcp</span>. When Open WebUI runs in Docker, use <span class="mono">http://host.docker.internal:8000/mcp</span>.':
        'Ollama とよく組み合わせて使われるチャットページ <strong>Open WebUI</strong> は、バージョン 0.6.31 から HTTP でのみ MCP サーバーに接続します。枠のコマンドで Tapir サーバーを起動し、そのターミナルは開いたままにします。次に Open WebUI の管理設定で、種類 <em>MCP (Streamable HTTP)</em>、アドレス <span class="mono">http://127.0.0.1:8000/mcp</span> のサーバーを追加します。Open WebUI を Docker で動かしている場合は <span class="mono">http://host.docker.internal:8000/mcp</span> を使います。',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Which local model</strong> Choose a model that supports tools: ollama.com marks them <em>tools</em>. Small models often call Tapir\'s tools wrongly or not at all; models of about 20B parameters and more, such as gpt-oss:20b or qwen3, are far more reliable, and need a computer with enough memory for them.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> どのローカルモデルを使うか</strong> ツールに対応したモデルを選んでください。ollama.com では <em>tools</em> と表示されています。小さなモデルは Tapir のツールを誤って呼び出したり、まったく呼び出さなかったりします。gpt-oss:20b や qwen3 など、パラメーター数がおよそ 20B 以上のモデルははるかに確実ですが、十分なメモリを持つコンピューターが必要です。',
    'More apps': 'その他のアプリ',
    'App': 'アプリ',
    'Where to add Tapir': 'Tapir を追加する場所',
    'The text of step 2, in the file <code>~/.cursor/mcp.json</code>.':
        'ステップ 2 のテキストを、ファイル <code>~/.cursor/mcp.json</code> に。',
    'The <code>mcpServers</code> part of step 2, in the file <code>~/.gemini/settings.json</code>, next to the settings already in it.':
        'ステップ 2 の <code>mcpServers</code> の部分を、ファイル <code>~/.gemini/settings.json</code> の既存の設定の隣に。',
    'The command <em>MCP: Add Server</em>, type <em>stdio</em>, with the command <code>uvx --from tapir-archicad-mcp archicad-server</code>. In VS Code\'s own <code>mcp.json</code> the key is <code>servers</code>, not <code>mcpServers</code>.':
        '<em>MCP: Add Server</em> コマンドで、種類 <em>stdio</em>、コマンド <code>uvx --from tapir-archicad-mcp archicad-server</code> を指定します。VS Code 独自の <code>mcp.json</code> ではキーは <code>mcpServers</code> ではなく <code>servers</code> です。',
    'Goose, Cline, Continue and others': 'Goose、Cline、Continue など',
    'A server in the app\'s MCP settings with the command <code>uvx</code> and the arguments <code>--from tapir-archicad-mcp archicad-server</code>.':
        'アプリの MCP 設定で、コマンド <code>uvx</code>、引数 <code>--from tapir-archicad-mcp archicad-server</code> のサーバーを追加します。',

    // MCP servers
    'MCP servers': 'MCP サーバー',
    'Tapir MCP <em>servers.</em>': 'Tapir 用 MCP <em>サーバー。</em>',
    'These are community projects, not part of Tapir. The steps above use tapir-archicad-MCP; a fork\'s README says how to set it up and what it does differently.':
        'これらはコミュニティのプロジェクトで、Tapir の一部ではありません。上の手順は tapir-archicad-MCP を使います。フォークの設定方法と違いは、それぞれの README に書かれています。',
    'By SzamosiMate': 'SzamosiMate 作',
    'The MCP server for Tapir that the others started from. It is also published on PyPI as the <span class="mono">tapir-archicad-mcp</span> package.':
        'ほかのサーバーの出発点になった Tapir 用 MCP サーバーです。PyPI でも <span class="mono">tapir-archicad-mcp</span> パッケージとして公開されています。',
    'Its repository': 'リポジトリ',
    'The package on PyPI': 'PyPI のパッケージ',
    'By the community': 'コミュニティ作',
    'Its forks': 'そのフォーク',
    'Versions of it that others changed and published. Check when each was last updated.':
        'ほかの人が変更して公開したバージョンです。それぞれの最終更新日を確認してください。',
    'See the forks': 'フォークを見る',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Careful</strong> An MCP server can change your model. Try it on a copy of your project first, and read what the AI is about to do before you allow it.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> 注意</strong> MCP サーバーはモデルを変更できます。まずプロジェクトのコピーで試し、許可する前に AI が何をしようとしているかを読んでください。',

    // A prompt to start with
    'A prompt to start with': '最初に試すプロンプト',
    'Start by <em>reading.</em>': 'まずは<em>読み取りから。</em>',
    'Open a project in Archicad, with the Tapir Add-On loaded, and give your AI tool this prompt. It only reads, so it is safe to try on any project.':
        'Tapir アドオンを読み込んだ Archicad でプロジェクトを開き、AI ツールにこのプロンプトを渡します。読み取るだけなので、どのプロジェクトでも安心して試せます。',
    'When the answer looks right, ask for a change in the same plain words, and say exactly which elements it may change: "Set the property X to Y on the selected walls only."':
        '答えが正しそうなら、同じように普段の言葉で変更を頼み、変更してよい要素を正確に伝えます。例：「選択した壁だけ、プロパティ X を Y に設定して。」',
    'read only': '読み取りのみ',
    'Use Tapir to look at the Archicad project I have open. Do not change anything; only read. 1. List the stories with their names and levels. 2. Count the walls, slabs, columns, doors and windows on each story. 3. Show the result as one table, one row per story. Tell me which Tapir commands you used.':
        'Tapir を使って、私が開いている Archicad プロジェクトを調べてください。\n何も変更せず、読み取るだけにしてください。\n1. フロアを名前とレベル付きで一覧にしてください。\n2. 各フロアの壁、スラブ、柱、ドア、窓の数を数えてください。\n3. 結果をフロアごとに一行の表一つにまとめてください。\n使った Tapir コマンドも教えてください。',

    // Check the names first
    'Check the names first': 'まず名前を確認する',
    'Check names, <em>don\'t guess.</em>': '名前は<em>推測せず、確認する。</em>',
    'Your words rarely match the names in the project: "fire rating" may be a property called <span class="mono">FireRating</span> in one template and <span class="mono">Feuerwiderstand</span> in another, and "level 2" may be the story "02 First Floor". An AI that guesses the name still gets an answer, only a wrong one: no values found, so "no doors have a fire rating".':
        'ふだんの言葉とプロジェクト内の名前が一致することはまれです。「耐火等級」は、あるテンプレートでは <span class="mono">FireRating</span>、別のテンプレートでは <span class="mono">Feuerwiderstand</span> という名前のプロパティかもしれませんし、「2 階」は「02 First Floor」というフロアかもしれません。名前を推測する AI も答えは返しますが、それは間違った答えです。値が見つからないため、「耐火等級を持つドアはありません」となってしまいます。',
    '<b aria-hidden="true">1</b><strong>Look the words up first</strong><span>Before a command whose parameters come from your words (a story, property, classification, layer, building material, composite, surface, zone category or element type), the AI sends those words to <a href="../archicad-addon/#ResolveNames">ResolveNames</a>, with the kind of each when it knows it. It only reads.</span>':
        '<b aria-hidden="true">1</b><strong>まず言葉を調べる</strong><span>パラメータがユーザーの言葉に基づくコマンド（フロア、プロパティ、分類、レイヤー、ビルディングマテリアル、複合構造、表面材、ゾーンカテゴリ、要素タイプ）の前に、AI はその言葉を <a href="../archicad-addon/#ResolveNames">ResolveNames</a> に送ります。種類がわかっていれば、それぞれの種類も一緒に送ります。このコマンドは読み取るだけです。</span>',
    '<b aria-hidden="true">2</b><strong>Use what it returns</strong><span><span class="mono">found</span>: the item named exactly so, with the ids the other commands take (story index, attribute id, elementType, propertyId, classification ids). <span class="mono">closeMatches</span>: only similar names, best first; the AI asks you which one you meant instead of picking one itself.</span>':
        '<b aria-hidden="true">2</b><strong>返された結果を使う</strong><span><span class="mono">found</span>：名前が完全に一致する項目と、ほかのコマンドが受け取る ID（フロアのインデックス、属性 ID、elementType、propertyId、分類の ID）。<span class="mono">closeMatches</span>：似た名前だけで、近いものから順に並びます。AI は自分で選ばず、どれのことかをユーザーに尋ねます。</span>',
    '<b aria-hidden="true">3</b><strong>Say "not in this project"</strong><span><span class="mono">notFound</span>: nothing in the project is close, so the project has no such item. The AI says "this project has no X" instead of guessing a name or reporting an empty result as the answer.</span>':
        '<b aria-hidden="true">3</b><strong>「このプロジェクトにはない」と伝える</strong><span><span class="mono">notFound</span>：プロジェクト内に近いものがなく、そのような項目はプロジェクトにありません。AI は名前を推測したり、空の結果をそのまま答えにしたりせず、「このプロジェクトには X はありません」と伝えます。</span>',
    'Add these lines to your prompt, or to the instructions of your MCP server, so the AI checks the names every time. They work the same when the AI writes a script: the script sends <span class="mono">ResolveNames</span> first and stops with a message on <span class="mono">notFound</span>.':
        'この数行をプロンプトや MCP サーバーの指示に加えておけば、AI は毎回名前を確認します。AI がスクリプトを書くときも同じです。スクリプトはまず <span class="mono">ResolveNames</span> を送り、<span class="mono">notFound</span> ならメッセージを出して止まります。',
    'Before a change, ask for a preview. The commands that delete or replace, such as <a href="../archicad-addon/#DeleteElements">DeleteElements</a>, <a href="../archicad-addon/#DeleteAttributes">DeleteAttributes</a> and <a href="../archicad-addon/#DeleteAndReplaceAttributes">DeleteAndReplaceAttributes</a>, take <span class="mono">"dryRun": true</span>: nothing changes, and the response lists what would. The command reference says which commands have it.':
        '変更の前には、プレビューを求めましょう。<a href="../archicad-addon/#DeleteElements">DeleteElements</a>、<a href="../archicad-addon/#DeleteAttributes">DeleteAttributes</a>、<a href="../archicad-addon/#DeleteAndReplaceAttributes">DeleteAndReplaceAttributes</a> など、削除や置き換えを行うコマンドは <span class="mono">"dryRun": true</span> を受け付けます。何も変更されず、変更される内容が応答に一覧で返されます。どのコマンドで使えるかはコマンドリファレンスに書かれています。',
    'add to any request': 'どの依頼にも追加',
    'Before you use a name taken from my words (a story, property, classification, layer, building material, composite, surface, zone category or element type), check it with the Tapir command ResolveNames. - found: use the ids it returns. - closeMatches: ask me which one I mean. - notFound: tell me this project has no such item. Never guess a name. Before a command that deletes or replaces, run it with "dryRun": true if it has that input, and show me what it would change.':
        '私の言葉から取った名前（フロア、プロパティ、分類、レイヤー、\nビルディングマテリアル、複合構造、表面材、ゾーンカテゴリ、\n要素タイプ）を使う前に、Tapir コマンド ResolveNames で\n確認してください。\n- found：返された ID を使ってください。\n- closeMatches：どれのことか私に尋ねてください。\n- notFound：このプロジェクトにはそれがないと伝えてください。\n  名前を推測しないでください。\n削除や置き換えを行うコマンドは、"dryRun": true の入力が\nあればまずそれを付けて実行し、何が変わるかを見せてください。',

    // When the AI writes a script
    'When the AI writes a script': 'AI がスクリプトを書く場合',
    'Describe it, <em>run it.</em>': '説明して、<em>実行する。</em>',
    'Without an MCP server, describe the task, give the AI the command list, and run the script it writes.':
        'MCP サーバーがなければ、作業を説明し、AI にコマンド一覧を渡して、AI が書いたスクリプトを実行します。',
    '<b aria-hidden="true">1</b><strong>Describe what you want</strong><span>For example: "Extract all composite exterior walls on level 2 and calculate their net volume."</span>':
        '<b aria-hidden="true">1</b><strong>したいことを説明する</strong><span>例：「2 階の複合構造の外壁をすべて抽出し、その正味体積を計算して。」</span>',
    '<b aria-hidden="true">2</b><strong>Share the command list</strong><span>Give the AI the <a href="../archicad-addon/">command reference</a> and the working example below. Ask for Python\'s standard library only, on port 19723.</span>':
        '<b aria-hidden="true">2</b><strong>コマンド一覧を渡す</strong><span>AI に<a href="../archicad-addon/">コマンドリファレンス</a>と下の動作する例を渡します。Python の標準ライブラリだけを使い、ポート 19723 を使うよう頼みます。</span>',
    '<b aria-hidden="true">3</b><strong>Read it, then run it</strong><span>Read the script before you run it, from the Tapir palette or a terminal. Try one that changes the model on a copy of your project first.</span>':
        '<b aria-hidden="true">3</b><strong>読んでから実行する</strong><span>Tapir パレットやターミナルで実行する前に、スクリプトを読みます。モデルを変更するスクリプトは、まずプロジェクトのコピーで試してください。</span>',
    'for Claude or any AI tool': 'Claude などの AI ツール向け',
    'Write a Python script that uses only the standard library and sends Tapir commands to Archicad on http://127.0.0.1:19723, like the example I attach. Use the Tapir command reference I attach. Extract all composite exterior walls on level 2 and calculate their net volume. Only read the model; change nothing.':
        '標準ライブラリだけを使う Python スクリプトを書いてください。\n添付の例のように、http://127.0.0.1:19723 の\nArchicad に Tapir コマンドを送るものです。\n添付の Tapir コマンドリファレンスを使ってください。\n\n2 階の複合構造の外壁をすべて抽出し、\nその正味体積を計算してください。\n\nモデルは読み取るだけで、何も変更しないでください。',

    // Next step
    'Next step': '次のステップ',
    'Install Tapir': 'Tapir をインストールする',
    'Install Tapir, then give your AI tool the prompt above.': 'Tapir をインストールして、上のプロンプトを AI ツールに渡しましょう。',
    'Get started': 'はじめる',
    'The command reference': 'コマンドリファレンス',
    'The list to give the AI: every command with its schema.': 'AI に渡す一覧。すべてのコマンドとそのスキーマ。',
    'Open the reference': 'リファレンスを開く',
    'Show what you built': '作ったものを見せる',
    'Ask about MCP servers and share your prompts.': 'MCP サーバーについて質問したり、プロンプトを共有したりしましょう。',
    'Join Discord': 'Discord に参加する',

    // The drawn chat, and the folded commands and example
    'Ask in plain <em>words.</em>':
        'ふだんの<em>言葉で。</em>',
    'You write what you want to know or change. The assistant asks Archicad through Tapir, shows you what it found, and asks before it changes anything.':
        '知りたいことや変えたいことを書くだけです。アシスタントは Tapir を通して Archicad に問い合わせ、見つけた内容を示し、何かを変更する前に確認します。',
    'AI assistant':
        'AI アシスタント',
    'Which doors on the ground floor have no fire rating?':
        '1 階で防火等級が入っていないドアはどれ？',
    'Tapir: read the doors of the Ground Floor':
        'Tapir: 1 階のドアを読み取る',
    'Allowed':
        '許可済み',
    '4 of the 6 doors have no fire rating: D02, D03, D05 and D06. I have selected them in Archicad. Shall I set their fire rating to 30 minutes?':
        '6 つのドアのうち 4 つに防火等級がありません: D02、D03、D05、D06。Archicad で選択しました。防火等級を 30 分に設定しますか？',
    'Yes, all four.':
        'はい、4 つとも。',
    'Tapir: change the fire rating of 4 doors':
        'Tapir: 4 つのドアの防火等級を変更する',
    'Done: D02, D03, D05 and D06 now have a fire rating of 30 minutes.':
        '完了しました。D02、D03、D05、D06 の防火等級は 30 分になりました。',
    'The ground floor plan with the four doors the assistant found marked: D02, D03, D05 and D06':
        'アシスタントが見つけた 4 つのドア（D02、D03、D05、D06）に印を付けた 1 階平面図',
    'A drawn example. Your assistant\'s words will differ, but it works the same way: it reads first, and you allow each step.':
        '描いた例です。実際のアシスタントの言葉は違いますが、動き方は同じです。まず読み取り、各ステップはあなたが許可します。',
    'Two ways to connect':
        '2 つの接続方法',
    'No uv yet? The line that installs it':
        'uv がまだない場合: インストールするコマンド',
    'Show the line for Claude Code':
        'Claude Code 用のコマンドを表示',
    'Show the working example to give the AI':
        'AI に渡す動作例を表示',
    // Where each box goes
    'Paste into': '貼り付け先:',
    'Or paste into': 'または貼り付け先:',
    'Run once in a terminal': 'ターミナルで一度だけ実行',
    'Run in a terminal, each time': '毎回ターミナルで実行',
    'Run in a terminal and keep it open': 'ターミナルで実行し、開いたままにする',
    // The chat's plan: the room names of the home page's plan
    'Studio': 'スタジオ',
    'Office': '事務室',
    'Meeting': '会議室',
    'WC': 'トイレ',
    'Store': '倉庫',
    'Kitchen': 'キッチン',
    'Corridor': '廊下',
    // What to do with each code box
    'Run in PowerShell': 'PowerShell で実行',
    'Run in Terminal': 'ターミナルで実行',
    'Type in a new chat': '新しいチャットに入力',
    'Type in the chat': 'チャットに入力',
    'Add to your message in the chat': 'チャットのメッセージに追加',
    'Attach to your message, as tapir_example.py': 'tapir_example.py としてメッセージに添付',

    // Graphisoft's own AI (Archicad 30): the comparison with Tapir
    'Graphisoft’s own AI': 'Graphisoft 独自の AI',
    'Graphisoft’s own <em>AI.</em>': 'Graphisoft 独自の <em>AI。</em>',
    'Archicad 30 brings Graphisoft’s own MCP support, in beta: an AI Assistant inside Archicad, and a server that desktop AI apps connect to. It works next to Tapir, not instead of it.':
        'Archicad 30 には Graphisoft 独自の MCP サポートがベータ版として加わりました。Archicad 内の AI Assistant と、デスクトップの AI アプリが接続するサーバーです。Tapir の代わりではなく、Tapir と並んで動きます。',
    'Graphisoft’s Archicad MCP and Tapir': 'Graphisoft の Archicad MCP と Tapir',
    'Topic': '項目',
    'Graphisoft’s Archicad MCP (Beta)': 'Graphisoft の Archicad MCP（ベータ版）',
    'Tapir with an MCP server': 'MCP サーバー経由の Tapir',
    'Archicad versions': 'Archicad のバージョン',
    'What it costs': '費用',
    'An Archicad Collaborate or Max subscription, and AI credits':
        'Archicad Collaborate または Max のサブスクリプションと AI クレジット',
    'Free and open source: no plan or credits needed': '無料でオープンソース：プランもクレジットも不要',
    'AI apps': 'AI アプリ',
    'Archicad’s own AI Assistant, or Claude Desktop, Cursor and other MCP apps, or a local model':
        'Archicad 内蔵の AI Assistant、または Claude Desktop、Cursor などの MCP アプリ、またはローカルモデル',
    'Claude, Codex, Antigravity, Cursor and other MCP apps, or a local model':
        'Claude、Codex、Antigravity、Cursor などの MCP アプリ、またはローカルモデル',
    'What the AI can do': 'AI にできること',
    'Read elements, and change their properties, parameters and attributes after a preview. Graphisoft lists door, window and object parameters among its limits.':
        '要素を読み取り、プレビューのあとでプロパティ、パラメータ、属性を変更します。Graphisoft はドア、窓、オブジェクトのパラメータを制限事項に挙げています。',
    'More than 800 commands: create walls, slabs, zones and objects, change element settings, properties and classifications, and work with views, layouts and issues.':
        '800 以上のコマンド：壁、スラブ、ゾーン、オブジェクトの作成、要素の設定・プロパティ・分類の変更、ビュー、レイアウト、issue の操作。',
    'Status': 'ステータス',
    'Beta': 'ベータ版',
    'A new release every week': '毎週新しいリリース',
    '<strong>Use both.</strong> An AI app can connect to Graphisoft’s server and a Tapir MCP server at the same time, and use whichever has the command it needs.':
        '<strong>両方使えます。</strong>AI アプリは Graphisoft のサーバーと Tapir の MCP サーバーに同時に接続し、必要なコマンドを持つ方を使えます。',
    'From Graphisoft’s <a href="https://www.graphisoft.com/en-us/plans-and-products/ai-solutions/">AI Solutions</a> page and the <a href="https://help.graphisoft.com/AC/30/INT/Topics/001_GettingHelp/AI_Assistant/ManageElementsMCP.html">Archicad 30 help</a>, December 2026. Both are in beta and may change.':
        'Graphisoft の <a href="https://www.graphisoft.com/en-us/plans-and-products/ai-solutions/">AI Solutions</a> ページと <a href="https://help.graphisoft.com/AC/30/INT/Topics/001_GettingHelp/AI_Assistant/ManageElementsMCP.html">Archicad 30 ヘルプ</a>より（2026 年 12 月）。どちらもベータ版で、変わる可能性があります。',
    'Discord': 'Discord',
    'Every Archicad version Tapir supports': 'Tapir が対応するすべての Archicad バージョン',
    'AI in Archicad: MCP server or AI-written scripts | Tapir': 'Archicad の AI：MCP サーバーか、AI が書くスクリプトか | Tapir',
    'Ask the AI to check the names it takes from your words before it uses them: <a href="../mcp/#names">check names, don\'t guess</a> works for scripts too.': 'AI には、あなたの言葉から取った名前を使う前に確認させてください。<a href="../mcp/#names">名前は推測せず、確認する</a>はスクリプトにも当てはまります。',
    'Two ways to use Claude, ChatGPT or a local model with Archicad through Tapir: the Tapir Archicad MCP server, which the AI uses while you chat, or a Python script the AI writes and you run.': 'Tapir を通じて Claude、ChatGPT、ローカルモデルを Archicad で使う 2 つの方法：チャット中に AI が使う Tapir Archicad MCP サーバーか、AI が書いてあなたが実行する Python スクリプトです。'
});
