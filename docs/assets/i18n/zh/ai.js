/* 中文 (简体): the Tapir and AI page (ai/index.html). See ../README.md.
   The two prompts are translated too (an AI tool understands them in any language), the Python
   example stays as it is. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Tapir Archicad MCP server for Claude and ChatGPT | Tapir': '面向 Claude 和 ChatGPT 的 Tapir Archicad MCP 服务器 | Tapir',
    'The free Tapir Archicad MCP server: connect Claude, ChatGPT, Codex, Antigravity or a local model (LM Studio, Ollama) to Archicad through Tapir in four steps, with a prompt to start with and how to let an AI write a script.':
        '免费的 Tapir Archicad MCP 服务器：通过 Tapir 分四步把 Claude、ChatGPT、Codex、Antigravity 或本地模型(LM Studio、Ollama)连接到 Archicad,附一个入门提示词,以及如何让 AI 编写脚本。',
    '<a href="../">Tapir</a> / AI': '<a href="../">Tapir</a> / AI',
    'Tapir and <em>AI.</em>': 'Tapir 与 <em>AI。</em>',
    'An AI assistant can read your Archicad project and change it through Tapir. You ask in plain words; it sends the commands to the Archicad running on your computer.':
        'AI 助手可以通过 Tapir 读取并修改您的 Archicad 项目。您用日常语言提出要求，它把命令发送到您电脑上运行的 Archicad。',

    // Two ways
    'Two ways to <em>connect.</em>': '两种<em>连接方式。</em>',
    'Both talk to the same Tapir commands on port 19723, on your own computer.':
        '两者都在您自己的电脑上，通过端口 19723 使用相同的 Tapir 命令。',
    'While you chat': '边聊边用',
    'An MCP server': 'MCP 服务器',
    'The AI tool calls Tapir\'s commands itself, while you chat. Works with apps that support the Model Context Protocol (MCP), such as Claude, Antigravity, Codex, and local models in LM Studio or Ollama.':
        '在您聊天时,AI 工具自己调用 Tapir 的命令。适用于支持 Model Context Protocol (MCP) 的应用,例如 Claude、Antigravity、Codex,以及 LM Studio 或 Ollama 中的本地模型。',
    'Set it up': '开始设置',
    'Any AI tool': '任何 AI 工具',
    'A script the AI writes': '由 AI 编写的脚本',
    'Any AI tool can write a short Python script that sends Tapir commands. You read it, then run it from the Tapir palette or a terminal.':
        '任何 AI 工具都能编写一个发送 Tapir 命令的简短 Python 脚本。您先阅读它，再从 Tapir 面板或终端运行。',
    'How it works': '工作原理',

    // Set up the MCP server
    'Set up the MCP server': '设置 MCP 服务器',
    'Connect it in <em>four steps.</em>': '连接只需<em>四步。</em>',
    'The steps use Claude; for Antigravity, Codex, local models and other apps, only step 2 changes (see below). There is nothing to program, and the first time takes about ten minutes.':
        '以下步骤以 Claude 为例;对于 Antigravity、Codex、本地模型和其他应用,只有第 2 步不同(见下文)。无需编程,第一次大约需要十分钟。',
    'Check what you need': '确认所需条件',
    '<strong>Archicad with Tapir:</strong> the Tapir Add-On loaded and a project open. Not yet? <a href="../start/#install">Install Tapir</a> first.':
        '<strong>装有 Tapir 的 Archicad:</strong>已加载 Tapir Add-On 并打开了一个项目。还没有?请先<a href="../start/#install">安装 Tapir</a>。',
    '<strong>uv:</strong> the tool that downloads and starts the MCP server. If you have run a script from the Tapir palette, it is already installed. If not, run the line below for your system, in PowerShell on Windows or in Terminal on macOS, then close that window.':
        '<strong>uv:</strong>下载并启动 MCP 服务器的工具。如果您已从 Tapir 面板运行过脚本,它已经装好了。否则,请运行下面适用于您系统的那一行:Windows 上在 PowerShell 中,macOS 上在终端中,然后关闭该窗口。',
    '<strong>An AI app that works with MCP:</strong> Claude Desktop, Claude Code, Antigravity, Cursor, VS Code and others.':
        '<strong>支持 MCP 的 AI 应用:</strong>Claude Desktop、Claude Code、Antigravity、Cursor、VS Code 等。',
    'Add Tapir to Claude': '把 Tapir 添加到 Claude',
    '<strong>Claude Desktop:</strong> open <em>Settings &gt; Developer</em> and click <em>Edit Config</em>. It shows the file <span class="mono">claude_desktop_config.json</span>; open it in a text editor.':
        '<strong>Claude Desktop:</strong>打开 <em>Settings &gt; Developer</em>,点击 <em>Edit Config</em>。它会显示文件 <span class="mono">claude_desktop_config.json</span>;用文本编辑器打开它。',
    'Paste this into the file and save it. If the file already lists other servers, keep them: add only the <span class="mono">ArchicadTapir</span> entry inside <span class="mono">mcpServers</span>, with a comma after the entry before it.':
        '把下面的内容粘贴到文件中并保存。如果文件中已有其他服务器,请保留它们:只在 <span class="mono">mcpServers</span> 中添加 <span class="mono">ArchicadTapir</span> 这一项,并在它前一项的后面加一个逗号。',
    '<strong>Claude Code:</strong> run this one line in a terminal instead of editing a file.':
        '<strong>Claude Code:</strong>不用编辑文件,在终端中运行这一行即可。',
    '<strong>Other apps</strong>, such as Antigravity, Codex, LM Studio, Ollama, Cursor or VS Code: see <a href="#other-apps">Other AI apps</a> below.':
        '<strong>其他应用</strong>,例如 Antigravity、Codex、LM Studio、Ollama、Cursor 或 VS Code:见下方的<a href="#other-apps">其他 AI 应用</a>。',
    '<strong>Claude Desktop from the Microsoft Store</strong> does not read this file. Download <span class="mono">tapir-archicad.mcpb</span> from the server\'s <a href="https://github.com/SzamosiMate/tapir-archicad-MCP/releases/latest">latest release</a> and open it with Claude Desktop instead.':
        '<strong>Microsoft Store 版的 Claude Desktop</strong> 不读取此文件。请改为从服务器的<a href="https://github.com/SzamosiMate/tapir-archicad-MCP/releases/latest">最新版本</a>下载 <span class="mono">tapir-archicad.mcpb</span>,并用 Claude Desktop 打开它。',
    'Restart the app': '重启应用',
    'Quit the app completely and open it again: closing its window is not enough. On Windows, right-click the Claude icon next to the clock and choose <em>Quit</em>. The first start takes a minute while uv downloads the server.':
        '完全退出应用后再打开:只关闭窗口是不够的。在 Windows 上,右键单击时钟旁的 Claude 图标并选择 <em>Quit</em>。第一次启动需要一分钟左右,uv 会下载服务器。',
    'Ask a first question': '问第一个问题',
    'With a project open in Archicad, start a new chat and ask the question below. The AI asks before it uses a Tapir tool; allow it. It answers with the open Archicad and its project name. Then try the <a href="#prompt">prompt to start with</a>.':
        '在 Archicad 中打开一个项目,开始一个新对话,并提出下面的问题。AI 在使用 Tapir 工具前会先询问;请允许。它会回答打开的 Archicad 及其项目名称。然后试试<a href="#prompt">入门提示词</a>。',
    'a first test': '第一次测试',
    'What Archicad projects do I have open?': '我打开了哪些 Archicad 项目?',
    'Problems and fixes': '问题与解决方法',
    'What you see': '您看到的情况',
    'What to do': '怎么做',
    'The app cannot find <code>uvx</code>, or Tapir is not in its list of servers':
        '应用找不到 <code>uvx</code>,或服务器列表中没有 Tapir',
    'An app started from the Start menu or the Dock may not find uv. Run <code>where uvx</code> (Windows) or <code>which uvx</code> (macOS) in a terminal and put the path it prints in place of <code>"uvx"</code>, for example <code>"C:\\\\Users\\\\you\\\\.local\\\\bin\\\\uvx.exe"</code>. In the file, write each backslash twice. Then restart the app.':
        '从开始菜单或程序坞启动的应用可能找不到 uv。在终端中运行 <code>where uvx</code>(Windows)或 <code>which uvx</code>(macOS),用它输出的路径替换 <code>"uvx"</code>,例如 <code>"C:\\\\Users\\\\you\\\\.local\\\\bin\\\\uvx.exe"</code>。在文件中每个反斜杠要写两次。然后重启应用。',
    'The app reports an error in the settings file': '应用提示设置文件有错误',
    'A comma or bracket is missing or one too many. Every server entry but the last ends with a comma, and every <code>{</code> has its <code>}</code>. Compare the file with the text in step 2.':
        '缺少或多了一个逗号或括号。除最后一项外,每个服务器项都以逗号结尾,每个 <code>{</code> 都有对应的 <code>}</code>。请把文件与第 2 步中的文本对比。',
    'The AI finds no Archicad': 'AI 找不到 Archicad',
    'Open a project in Archicad, and check that Tapir is loaded: it is listed in <em>Options &gt; Add-On Manager</em>. An Archicad without Tapir is reported as unavailable.':
        '在 Archicad 中打开一个项目,并检查 Tapir 是否已加载:它应列在 <em>选项 &gt; Add-On 管理器</em> 中。没有 Tapir 的 Archicad 会显示为不可用。',
    'Something else': '其他问题',
    'The server writes a log to the folder <code>.tapir_mcp/logs</code> in your home folder. <a href="https://discord.gg/NAnSennmpY">Ask on Discord</a> with its last lines.':
        '服务器会在您的用户文件夹下的 <code>.tapir_mcp/logs</code> 文件夹中写日志。带上日志的最后几行,<a href="https://discord.gg/NAnSennmpY">到 Discord 提问</a>。',

    // Other AI apps
    'Antigravity, OpenAI and local models': 'Antigravity、OpenAI 和本地模型',
    'Other AI <em>apps.</em>': '其他 AI <em>应用。</em>',
    'Steps 1, 3 and 4 above stay the same for every app; only where you add Tapir in step 2 changes.':
        '上面的第 1、3、4 步对所有应用都相同;只有第 2 步中添加 Tapir 的位置不同。',
    'OpenAI: Codex and ChatGPT': 'OpenAI:Codex 和 ChatGPT',
    '<strong>Codex</strong>, OpenAI\'s agent, starts the Tapir server on your computer: its app, the <span class="mono">codex</span> command and its editor extension all read the same settings file, <span class="mono">~/.codex/config.toml</span>. Run the command in the first box once in a terminal, or paste the second box into that file.':
        '<strong>Codex</strong> 是 OpenAI 的智能体,它会在您的电脑上启动 Tapir 服务器:它的应用、<span class="mono">codex</span> 命令和编辑器扩展都读取同一个设置文件 <span class="mono">~/.codex/config.toml</span>。在终端中运行一次第一个框中的命令,或把第二个框的内容粘贴到该文件中。',
    '<strong>Chats in ChatGPT</strong> reach only MCP servers on the internet, not the one on your computer. There, let ChatGPT <a href="../ai/#scripts">write a script</a> instead.':
        '<strong>ChatGPT 中的对话</strong>只能连接互联网上的 MCP 服务器,无法连接您电脑上的服务器。在 ChatGPT 中,请改为让它<a href="../ai/#scripts">编写脚本</a>。',
    'Google: Antigravity': 'Google:Antigravity',
    'In <strong>Antigravity</strong>\'s Agent panel, click <em>…</em> at the top, then <em>MCP Servers</em>, <em>Manage MCP Servers</em> and <em>View raw config</em>. It opens the file <span class="mono">mcp_config.json</span>: paste the text in the box (the same as in step 2) and save. If the file already lists other servers, keep them, as in step 2.':
        '在 <strong>Antigravity</strong> 的 Agent 面板中点击顶部的 <em>…</em>,然后依次点击 <em>MCP Servers</em>、<em>Manage MCP Servers</em> 和 <em>View raw config</em>。它会打开文件 <span class="mono">mcp_config.json</span>:粘贴框中的文本(与第 2 步相同)并保存。如果文件中已有其他服务器,请像第 2 步那样保留它们。',
    'Local models: LM Studio': '本地模型:LM Studio',
    'With a local model, the AI runs on your own computer, so what it reads from your project stays there. <strong>LM Studio</strong> downloads open models and chats with them in one app, and connects to MCP servers from version 0.3.17.':
        '使用本地模型时,AI 运行在您自己的电脑上,它从项目中读取的内容不会离开电脑。<strong>LM Studio</strong> 在一个应用中下载开源模型并与之对话,从 0.3.17 版起可以连接 MCP 服务器。',
    'Open the <em>Program</em> tab in the right sidebar, click <em>Install &gt; Edit mcp.json</em>, paste the text in the box (the same as in step 2) and save. LM Studio shows each Tapir call and waits for you to allow it.':
        '打开右侧边栏的 <em>Program</em> 选项卡,点击 <em>Install &gt; Edit mcp.json</em>,粘贴框中的文本(与第 2 步相同)并保存。LM Studio 会显示每次 Tapir 调用,并等待您允许。',
    'Local models: Ollama': '本地模型:Ollama',
    '<strong>Ollama</strong> runs the model but does not connect to MCP servers itself. Its <span class="mono">ollama launch</span> command starts Claude Code or Codex on a local model instead, and they connect to Tapir: add Tapir to Claude Code once, then start it through Ollama. For Codex, add Tapir as above and run <span class="mono">ollama launch codex</span>.':
        '<strong>Ollama</strong> 负责运行模型,但它本身不连接 MCP 服务器。它的 <span class="mono">ollama launch</span> 命令会改为用本地模型启动 Claude Code 或 Codex,由它们连接 Tapir:先把 Tapir 添加到 Claude Code 一次,然后通过 Ollama 启动它。若用 Codex,请按上文添加 Tapir,然后运行 <span class="mono">ollama launch codex</span>。',
    'Set the context length to at least 64000 tokens in Ollama\'s settings; with less, the agent loses track of the task.':
        '在 Ollama 的设置中把上下文长度设为至少 64000 个 token;更短的话,智能体会忘记任务进行到哪里。',
    'Local models: Open WebUI': '本地模型:Open WebUI',
    '<strong>Open WebUI</strong>, a chat page often used with Ollama, connects to MCP servers over HTTP only, from version 0.6.31. Start the Tapir server with the command in the box and keep that terminal open. Then, in Open WebUI\'s admin settings, add a server of the type <em>MCP (Streamable HTTP)</em> with the address <span class="mono">http://127.0.0.1:8000/mcp</span>. When Open WebUI runs in Docker, use <span class="mono">http://host.docker.internal:8000/mcp</span>.':
        '<strong>Open WebUI</strong> 是常与 Ollama 搭配使用的聊天页面,从 0.6.31 版起只通过 HTTP 连接 MCP 服务器。用框中的命令启动 Tapir 服务器并保持该终端打开。然后在 Open WebUI 的管理设置中添加一个类型为 <em>MCP (Streamable HTTP)</em> 的服务器,地址为 <span class="mono">http://127.0.0.1:8000/mcp</span>。如果 Open WebUI 运行在 Docker 中,请使用 <span class="mono">http://host.docker.internal:8000/mcp</span>。',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Which local model</strong> Choose a model that supports tools: ollama.com marks them <em>tools</em>. Small models often call Tapir\'s tools wrongly or not at all; models of about 20B parameters and more, such as gpt-oss:20b or qwen3, are far more reliable, and need a computer with enough memory for them.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> 选择哪个本地模型</strong> 请选择支持工具的模型:ollama.com 会用 <em>tools</em> 标记它们。小模型经常错误地调用 Tapir 的工具,或根本不调用;约 20B 参数及以上的模型(例如 gpt-oss:20b 或 qwen3)可靠得多,但需要内存足够的电脑。',
    'More apps': '更多应用',
    'App': '应用',
    'Where to add Tapir': '在哪里添加 Tapir',
    'The text of step 2, in the file <code>~/.cursor/mcp.json</code>.':
        '第 2 步的文本,写入文件 <code>~/.cursor/mcp.json</code>。',
    'The <code>mcpServers</code> part of step 2, in the file <code>~/.gemini/settings.json</code>, next to the settings already in it.':
        '第 2 步中的 <code>mcpServers</code> 部分,写入文件 <code>~/.gemini/settings.json</code>,与其中已有的设置并列。',
    'The command <em>MCP: Add Server</em>, type <em>stdio</em>, with the command <code>uvx --from tapir-archicad-mcp archicad-server</code>. In VS Code\'s own <code>mcp.json</code> the key is <code>servers</code>, not <code>mcpServers</code>.':
        '使用 <em>MCP: Add Server</em> 命令,类型选 <em>stdio</em>,命令为 <code>uvx --from tapir-archicad-mcp archicad-server</code>。在 VS Code 自己的 <code>mcp.json</code> 中,键名是 <code>servers</code>,而不是 <code>mcpServers</code>。',
    'Goose, Cline, Continue and others': 'Goose、Cline、Continue 等',
    'A server in the app\'s MCP settings with the command <code>uvx</code> and the arguments <code>--from tapir-archicad-mcp archicad-server</code>.':
        '在应用的 MCP 设置中添加一个服务器,命令为 <code>uvx</code>,参数为 <code>--from tapir-archicad-mcp archicad-server</code>。',

    // MCP servers
    'MCP servers': 'MCP 服务器',
    'Tapir MCP <em>servers.</em>': 'Tapir 的 MCP <em>服务器。</em>',
    'These are community projects, not part of Tapir. The steps above use tapir-archicad-MCP; a fork\'s README says how to set it up and what it does differently.':
        '这些是社区项目,不属于 Tapir。上面的步骤使用 tapir-archicad-MCP;分支 (fork) 的 README 会说明如何设置它以及它有哪些不同。',
    'By SzamosiMate': '作者 SzamosiMate',
    'The MCP server for Tapir that the others started from. It is also published on PyPI as the <span class="mono">tapir-archicad-mcp</span> package.':
        '其他项目所基于的 Tapir MCP 服务器。它也以 <span class="mono">tapir-archicad-mcp</span> 包的形式发布在 PyPI 上。',
    'Its repository': '代码仓库',
    'The package on PyPI': 'PyPI 上的包',
    'By the community': '来自社区',
    'Its forks': '它的分支',
    'Versions of it that others changed and published. Check when each was last updated.':
        '其他人修改并发布的版本。请留意每个版本的最近更新时间。',
    'See the forks': '查看分支',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Careful</strong> An MCP server can change your model. Try it on a copy of your project first, and read what the AI is about to do before you allow it.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> 小心</strong> MCP 服务器可以修改您的模型。请先在项目副本上试用，并在允许之前阅读 AI 将要执行的操作。',

    // A prompt to start with
    'A prompt to start with': '入门提示词',
    'Start by <em>reading.</em>': '从<em>读取开始。</em>',
    'Open a project in Archicad, with the Tapir Add-On loaded, and give your AI tool this prompt. It only reads, so it is safe to try on any project.':
        '在已加载 Tapir Add-On 的 Archicad 中打开一个项目，然后把这个提示词交给您的 AI 工具。它只读取数据，因此可以放心地在任何项目上尝试。',
    'When the answer looks right, ask for a change in the same plain words, and say exactly which elements it may change: "Set the property X to Y on the selected walls only."':
        '如果回答看起来正确，再用同样的日常语言提出修改，并明确说明它可以修改哪些构件：“仅将所选墙的属性 X 设为 Y。”',
    'read only': '只读',
    'Use Tapir to look at the Archicad project I have open. Do not change anything; only read. 1. List the stories with their names and levels. 2. Count the walls, slabs, columns, doors and windows on each story. 3. Show the result as one table, one row per story. Tell me which Tapir commands you used.':
        '用 Tapir 查看我打开的 Archicad 项目。\n不要修改任何内容，只读取。\n1. 列出所有楼层及其名称和标高。\n2. 统计每个楼层的墙、楼板、柱、门和窗的数量。\n3. 用一张表显示结果，每个楼层一行。\n告诉我你用了哪些 Tapir 命令。',

    // Check the names first
    'Check the names first': '先核对名称',
    'Check names, <em>don\'t guess.</em>': '核对名称，<em>不要猜。</em>',
    'Your words rarely match the names in the project: "fire rating" may be a property called <span class="mono">FireRating</span> in one template and <span class="mono">Feuerwiderstand</span> in another, and "level 2" may be the story "02 First Floor". An AI that guesses the name still gets an answer, only a wrong one: no values found, so "no doors have a fire rating".':
        '您的说法很少与项目中的名称一致：“耐火等级”在一个模板里可能是名为 <span class="mono">FireRating</span> 的属性，在另一个模板里却是 <span class="mono">Feuerwiderstand</span>；“2 层”可能是名为“02 First Floor”的楼层。靠猜测名称的 AI 仍然会得到答案，只是错误的答案：找不到任何值，于是得出“没有门有耐火等级”。',
    '<b aria-hidden="true">1</b><strong>Look the words up first</strong><span>Before a command whose parameters come from your words (a story, property, classification, layer, building material, composite, surface, zone category or element type), the AI sends those words to <a href="../archicad-addon/#ResolveNames">ResolveNames</a>, with the kind of each when it knows it. It only reads.</span>':
        '<b aria-hidden="true">1</b><strong>先查这些词</strong><span>在执行参数来自您的说法（楼层、属性、分类、图层、建筑材料、复合结构、表面、区域类别或元素类型）的命令之前，AI 会先把这些词发给 <a href="../archicad-addon/#ResolveNames">ResolveNames</a>，知道类型时也一并说明。这个命令只读取。</span>',
    '<b aria-hidden="true">2</b><strong>Use what it returns</strong><span><span class="mono">found</span>: the item named exactly so, with the ids the other commands take (story index, attribute id, elementType, propertyId, classification ids). <span class="mono">closeMatches</span>: only similar names, best first; the AI asks you which one you meant instead of picking one itself.</span>':
        '<b aria-hidden="true">2</b><strong>使用它返回的结果</strong><span><span class="mono">found</span>：名称完全一致的条目，并附带其他命令需要的 id（楼层索引、attribute id、elementType、propertyId、分类 id）。<span class="mono">closeMatches</span>：只有相似的名称，最接近的排在前面；AI 会问您指的是哪一个，而不是自己挑一个。</span>',
    '<b aria-hidden="true">3</b><strong>Say "not in this project"</strong><span><span class="mono">notFound</span>: nothing in the project is close, so the project has no such item. The AI says "this project has no X" instead of guessing a name or reporting an empty result as the answer.</span>':
        '<b aria-hidden="true">3</b><strong>说“项目中没有”</strong><span><span class="mono">notFound</span>：项目中没有相近的名称，所以项目里没有这样的条目。AI 会说“这个项目没有 X”，而不是猜一个名称，或把空结果当作答案。</span>',
    'Add these lines to your prompt, or to the instructions of your MCP server, so the AI checks the names every time. They work the same when the AI writes a script: the script sends <span class="mono">ResolveNames</span> first and stops with a message on <span class="mono">notFound</span>.':
        '把这几行加到您的提示词或 MCP 服务器的说明中，AI 每次都会核对名称。AI 编写脚本时同样适用：脚本先发送 <span class="mono">ResolveNames</span>，遇到 <span class="mono">notFound</span> 时给出提示并停止。',
    'Before a change, ask for a preview. The commands that delete or replace, such as <a href="../archicad-addon/#DeleteElements">DeleteElements</a>, <a href="../archicad-addon/#DeleteAttributes">DeleteAttributes</a> and <a href="../archicad-addon/#DeleteAndReplaceAttributes">DeleteAndReplaceAttributes</a>, take <span class="mono">"dryRun": true</span>: nothing changes, and the response lists what would. The command reference says which commands have it.':
        '修改之前，先要求预览。删除或替换类的命令，例如 <a href="../archicad-addon/#DeleteElements">DeleteElements</a>、<a href="../archicad-addon/#DeleteAttributes">DeleteAttributes</a> 和 <a href="../archicad-addon/#DeleteAndReplaceAttributes">DeleteAndReplaceAttributes</a>，接受 <span class="mono">"dryRun": true</span>：不会做任何更改，响应会列出将要更改的内容。命令参考中写明了哪些命令支持它。',
    'add to any request': '添加到任何请求中',
    'Before you use a name taken from my words (a story, property, classification, layer, building material, composite, surface, zone category or element type), check it with the Tapir command ResolveNames. - found: use the ids it returns. - closeMatches: ask me which one I mean. - notFound: tell me this project has no such item. Never guess a name. Before a command that deletes or replaces, run it with "dryRun": true if it has that input, and show me what it would change.':
        '在使用取自我说法的名称（楼层、属性、分类、图层、\n建筑材料、复合结构、表面、区域类别或元素类型）之前，\n先用 Tapir 命令 ResolveNames 核对。\n- found：使用它返回的 id。\n- closeMatches：问我指的是哪一个。\n- notFound：告诉我这个项目没有这样的条目。\n  绝不要猜测名称。\n在执行删除或替换类的命令之前，如果它有 "dryRun": true\n这个输入，就先这样运行，并告诉我它会更改什么。',

    // When the AI writes a script
    'When the AI writes a script': '当 AI 编写脚本时',
    'Describe it, <em>run it.</em>': '描述它，<em>运行它。</em>',
    'Without an MCP server, describe the task, give the AI the command list, and run the script it writes.':
        '没有 MCP 服务器时，描述任务，把命令列表交给 AI，然后运行它编写的脚本。',
    '<b aria-hidden="true">1</b><strong>Describe what you want</strong><span>For example: "Extract all composite exterior walls on level 2 and calculate their net volume."</span>':
        '<b aria-hidden="true">1</b><strong>描述您的需求</strong><span>例如：“提取 2 层所有复合外墙并计算它们的净体积。”</span>',
    '<b aria-hidden="true">2</b><strong>Share the command list</strong><span>Give the AI the <a href="../archicad-addon/">command reference</a> and the working example below. Ask for Python\'s standard library only, on port 19723.</span>':
        '<b aria-hidden="true">2</b><strong>提供命令列表</strong><span>把<a href="../archicad-addon/">命令参考</a>和下面可运行的示例交给 AI。要求它只使用 Python 标准库，并使用端口 19723。</span>',
    '<b aria-hidden="true">3</b><strong>Read it, then run it</strong><span>Read the script before you run it, from the Tapir palette or a terminal. Try one that changes the model on a copy of your project first.</span>':
        '<b aria-hidden="true">3</b><strong>先阅读，再运行</strong><span>从 Tapir 面板或终端运行脚本之前先阅读它。会修改模型的脚本，请先在项目副本上试用。</span>',
    'for Claude or any AI tool': '适用于 Claude 或任何 AI 工具',
    'Write a Python script that uses only the standard library and sends Tapir commands to Archicad on http://127.0.0.1:19723, like the example I attach. Use the Tapir command reference I attach. Extract all composite exterior walls on level 2 and calculate their net volume. Only read the model; change nothing.':
        '编写一个只使用标准库的 Python 脚本，\n像我附上的示例那样，向\nhttp://127.0.0.1:19723 上的 Archicad 发送 Tapir 命令。\n使用我附上的 Tapir 命令参考。\n\n提取 2 层所有复合外墙，\n并计算它们的净体积。\n\n只读取模型，不要修改任何内容。',

    // Next step
    'Next step': '下一步',
    'Install Tapir': '安装 Tapir',
    'Install Tapir, then give your AI tool the prompt above.': '安装 Tapir，然后把上面的提示词交给您的 AI 工具。',
    'Get started': '快速开始',
    'The command reference': '命令参考',
    'The list to give the AI: every command with its schema.': '要交给 AI 的列表：每个命令及其模式。',
    'Open the reference': '打开参考',
    'Show what you built': '展示您的作品',
    'Ask about MCP servers and share your prompts.': '询问 MCP 服务器相关问题，分享您的提示词。',
    'Join Discord': '加入 Discord',

    // The drawn chat, and the folded commands and example
    'Ask in plain <em>words.</em>':
        '用平常的话<em>提问。</em>',
    'You write what you want to know or change. The assistant asks Archicad through Tapir, shows you what it found, and asks before it changes anything.':
        '你写下想了解或修改的内容。助手通过 Tapir 询问 Archicad，把找到的结果给你看，并在修改任何内容之前先征求你的同意。',
    'AI assistant':
        'AI 助手',
    'Which doors on the ground floor have no fire rating?':
        '首层哪些门没有防火等级？',
    'Tapir: read the doors of the Ground Floor':
        'Tapir：读取首层的门',
    'Allowed':
        '已允许',
    '4 of the 6 doors have no fire rating: D02, D03, D05 and D06. I have selected them in Archicad. Shall I set their fire rating to 30 minutes?':
        '6 扇门中有 4 扇没有防火等级：D02、D03、D05 和 D06。我已在 Archicad 中选中它们。要把它们的防火等级设为 30 分钟吗？',
    'Yes, all four.':
        '好的，四扇都设。',
    'Tapir: change the fire rating of 4 doors':
        'Tapir：修改 4 扇门的防火等级',
    'Done: D02, D03, D05 and D06 now have a fire rating of 30 minutes.':
        '完成：D02、D03、D05 和 D06 现在的防火等级为 30 分钟。',
    'The ground floor plan with the four doors the assistant found marked: D02, D03, D05 and D06':
        '首层平面图，标出了助手找到的四扇门：D02、D03、D05 和 D06',
    'A drawn example. Your assistant\'s words will differ, but it works the same way: it reads first, and you allow each step.':
        '这是一个手绘示例。你的助手措辞会不同，但工作方式一样：先读取，每一步都由你允许。',
    'Two ways to connect':
        '两种连接方式',
    'No uv yet? The line that installs it':
        '还没有 uv？安装它的命令',
    'Show the line for Claude Code':
        '显示 Claude Code 的命令',
    'Show the working example to give the AI':
        '显示要提供给 AI 的可运行示例',
    // Where each box goes
    'Paste into': '粘贴到',
    'Or paste into': '或粘贴到',
    'Run once in a terminal': '在终端中运行一次',
    'Run in a terminal, each time': '每次在终端中运行',
    'Run in a terminal and keep it open': '在终端中运行并保持打开',
    // The chat's plan: the room names of the home page's plan
    'Studio': '工作室',
    'Office': '办公室',
    'Meeting': '会议室',
    'WC': '卫生间',
    'Store': '储藏室',
    'Kitchen': '厨房',
    'Corridor': '走廊',
    // What to do with each code box
    'Run in PowerShell': '在 PowerShell 中运行',
    'Run in Terminal': '在终端中运行',
    'Type in a new chat': '在新对话中输入',
    'Type in the chat': '在对话中输入',
    'Add to your message in the chat': '添加到你在对话中的消息',
    'Attach to your message, as tapir_example.py': '作为 tapir_example.py 附在消息中',

    // Graphisoft's own AI (Archicad 30): the comparison with Tapir
    'Graphisoft’s own AI': 'Graphisoft 自己的 AI',
    'Graphisoft’s own <em>AI.</em>': 'Graphisoft 自己的 <em>AI。</em>',
    'Archicad 30 brings Graphisoft’s own MCP support, in beta: an AI Assistant inside Archicad, and a server that desktop AI apps connect to. It works next to Tapir, not instead of it.':
        'Archicad 30 带来了 Graphisoft 自己的 MCP 支持（测试版）：Archicad 内置的 AI Assistant，以及供桌面 AI 应用连接的服务器。它与 Tapir 并用，而不是取代 Tapir。',
    'Graphisoft’s Archicad MCP and Tapir': 'Graphisoft 的 Archicad MCP 与 Tapir',
    'Topic': '项目',
    'Graphisoft’s Archicad MCP (Beta)': 'Graphisoft 的 Archicad MCP（测试版）',
    'Tapir with an MCP server': '通过 MCP 服务器使用 Tapir',
    'Archicad versions': 'Archicad 版本',
    'What it costs': '费用',
    'An Archicad Collaborate or Max subscription, and AI credits': 'Archicad Collaborate 或 Max 订阅，以及 AI 点数',
    'Free and open source: no plan or credits needed': '免费且开源：无需订阅方案或点数',
    'AI apps': 'AI 应用',
    'Archicad’s own AI Assistant, or Claude Desktop, Cursor and other MCP apps, or a local model':
        'Archicad 自带的 AI Assistant，或 Claude Desktop、Cursor 等 MCP 应用，或本地模型',
    'Claude, Codex, Antigravity, Cursor and other MCP apps, or a local model':
        'Claude、Codex、Antigravity、Cursor 等 MCP 应用，或本地模型',
    'What the AI can do': 'AI 能做什么',
    'Read elements, and change their properties, parameters and attributes after a preview. Graphisoft lists door, window and object parameters among its limits.':
        '读取元素，并在预览后修改其属性、参数和属性设置。Graphisoft 将门、窗和对象的参数列为其限制之一。',
    'More than 800 commands: create walls, slabs, zones and objects, change element settings, properties and classifications, and work with views, layouts and issues.':
        '800 多个命令：创建墙、楼板、区域和对象，修改元素设置、属性和分类，并处理视图、布图和 issue。',
    'Status': '状态',
    'Beta': '测试版',
    'A new release every week': '每周发布新版本',
    '<strong>Use both.</strong> An AI app can connect to Graphisoft’s server and a Tapir MCP server at the same time, and use whichever has the command it needs.':
        '<strong>两者都用。</strong>一个 AI 应用可以同时连接 Graphisoft 的服务器和 Tapir 的 MCP 服务器，并使用拥有所需命令的那一个。',
    'From Graphisoft’s <a href="https://www.graphisoft.com/en-us/plans-and-products/ai-solutions/">AI Solutions</a> page and the <a href="https://help.graphisoft.com/AC/30/INT/Topics/001_GettingHelp/AI_Assistant/ManageElementsMCP.html">Archicad 30 help</a>, December 2026. Both are in beta and may change.':
        '信息来自 Graphisoft 的 <a href="https://www.graphisoft.com/en-us/plans-and-products/ai-solutions/">AI Solutions</a> 页面和 <a href="https://help.graphisoft.com/AC/30/INT/Topics/001_GettingHelp/AI_Assistant/ManageElementsMCP.html">Archicad 30 帮助</a>，2026 年 12 月。两者都是测试版，可能会变化。',
    'Discord': 'Discord',
    'Every Archicad version Tapir supports': 'Tapir 支持的所有 Archicad 版本',
    'AI in Archicad: MCP server or AI-written scripts | Tapir': 'Archicad 中的 AI：MCP 服务器或 AI 编写的脚本 | Tapir',
    'Ask the AI to check the names it takes from your words before it uses them: <a href="../mcp/#names">check names, don\'t guess</a> works for scripts too.': '让 AI 在使用您话语中的名称之前先核对它们：<a href="../mcp/#names">核对名称，不要猜</a>同样适用于脚本。',
    'Two ways to use Claude, ChatGPT or a local model with Archicad through Tapir: the Tapir Archicad MCP server, which the AI uses while you chat, or a Python script the AI writes and you run.': '通过 Tapir 在 Archicad 中使用 Claude、ChatGPT 或本地模型的两种方式：AI 在对话中使用的 Tapir Archicad MCP 服务器，或由 AI 编写、由您运行的 Python 脚本。'
});
