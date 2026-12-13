/* 中文 (简体): the How Tapir works page (dev/index.html). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'How Tapir works: Archicad, the add-on, MCP, Python and Grasshopper | Tapir':
        'Tapir 的工作原理：Archicad、插件、MCP、Python 和 Grasshopper | Tapir',
    'How the pieces of Tapir fit together: the add-on inside Archicad, the MCP server, the Python client multiconn_archicad and the Grasshopper plugin all use one JSON port. With a map of the repository, for developers.':
        'Tapir 的各个部分如何配合：Archicad 中的插件、MCP 服务器、Python 客户端 multiconn_archicad 和 Grasshopper 插件都使用同一个 JSON 端口。另附一张面向开发者的仓库地图。',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / How Tapir works':
        '<a href="../">Tapir</a> / <a href="../docs/">文档</a> / Tapir 的工作原理',
    'How Tapir <em>works.</em>': 'Tapir 的<em>工作原理。</em>',
    'An AI assistant, a Python script and Grasshopper all send the same JSON message to Archicad on port 19723, where the Tapir Add-On answers more than 800 commands. This page shows how the pieces connect, where each one lives in the code, how to build your own and what happens to your pull request.':
        'AI 助手、Python 脚本和 Grasshopper 都向端口 19723 上的 Archicad 发送同样的 JSON 消息，Tapir Add-On 在那里响应 800 多个命令。本页介绍各个部分如何连接、每个部分在代码中的位置、如何自己构建，以及你的 pull request 会经历什么。',

    // The diagram
    'Three ways in, <em>one door.</em>': '三条路，<em>一扇门。</em>',
    '<strong>AI assistant</strong><span>Claude, Codex, Cursor, a local model</span>':
        '<strong>AI 助手</strong><span>Claude、Codex、Cursor、本地模型</span>',
    '<strong>Tapir MCP server</strong><span>Started by the AI app with uvx, built on multiconn_archicad</span>':
        '<strong>Tapir MCP 服务器</strong><span>由 AI 应用用 uvx 启动，基于 multiconn_archicad 构建</span>',
    '<strong>Grasshopper</strong><span>In Rhino, with the tapir plugin</span>':
        '<strong>Grasshopper</strong><span>在 Rhino 中，使用 tapir 插件</span>',
    'JSON over HTTP, from C#': '通过 HTTP 发送 JSON，来自 C#',
    '<strong>Python script</strong><span>Yours, built-in or from the Script Manager</span>':
        '<strong>Python 脚本</strong><span>你自己的、内置的或来自 Script Manager 的</span>',
    '<strong>multiconn_<wbr>archicad</strong><span>The official Python client (or plain JSON)</span>':
        '<strong>multiconn_<wbr>archicad</strong><span>官方 Python 客户端（或直接发送 JSON）</span>',
    '<strong>Official commands</strong><span>Built into Archicad by Graphisoft</span>':
        '<strong>官方命令</strong><span>由 Graphisoft 内置于 Archicad</span>',
    '<strong>Tapir Add-On</strong><span>C++, 800+ commands in the namespace TapirCommand</span>':
        '<strong>Tapir Add-On</strong><span>C++，命名空间 TapirCommand 中的 800 多个命令</span>',
    'calls': '调用',
    '<strong>Archicad API</strong><span>The C++ DevKit</span>':
        '<strong>Archicad API</strong><span>C++ DevKit</span>',
    'reads and writes': '读取和写入',
    '<strong>Your open project</strong><span>Walls, doors, properties, views, layouts</span>':
        '<strong>你打开的项目</strong><span>墙、门、属性、视图、布图</span>',
    'Archicad runs the official commands itself, and hands every <code>API.ExecuteAddOnCommand</code> request whose namespace is <code>TapirCommand</code> to the Tapir Add-On. The Tapir palette, which the add-on adds to Archicad, runs Python scripts with uv, and they reach Archicad through the same port.':
        'Archicad 自己执行官方命令，并把命名空间为 <code>TapirCommand</code> 的每个 <code>API.ExecuteAddOnCommand</code> 请求交给 Tapir Add-On。 插件添加到 Archicad 中的 Tapir 面板用 uv 运行 Python 脚本，这些脚本也通过同一个端口访问 Archicad。',
    'An AI assistant through the Tapir MCP server, Grasshopper, and a Python script through multiconn_archicad all send JSON over HTTP to Archicad on port 19723. Archicad runs official commands on the open project itself, and hands Tapir commands to the Tapir Add-On, which reads and writes the project through Archicad\'s C++ API.':
        '通过 Tapir MCP 服务器的 AI 助手、Grasshopper，以及通过 multiconn_archicad 的 Python 脚本，都通过 HTTP 向 Archicad 的端口 19723 发送 JSON。Archicad 自己在打开的项目上执行官方命令，并把 Tapir 命令交给 Tapir Add-On，由它通过 Archicad 的 C++ API 读写项目。',

    // The message
    'The message': '消息',
    'Every sender writes the same <em>message.</em>': '每个发送方都写同样的<em>消息。</em>',
    'Archicad has a small web server built in. A Tapir command is wrapped in the official command <code>API.ExecuteAddOnCommand</code>, with the namespace <code>TapirCommand</code>; only <code>commandName</code> and <code>addOnCommandParameters</code> change from one command to the next.':
        'Archicad 内置了一个小型 Web 服务器。Tapir 命令包装在官方命令 <code>API.ExecuteAddOnCommand</code> 中，命名空间为 <code>TapirCommand</code>；不同命令之间只有 <code>commandName</code> 和 <code>addOnCommandParameters</code> 不同。',
    '<strong>Port.</strong> The first Archicad you open listens on 19723, and the next ones on the next free ports, up to 19743. <span class="mono">multiconn_archicad</span> finds them all.':
        '<strong>端口。</strong>你打开的第一个 Archicad 监听 19723，之后打开的依次使用下一个空闲端口，最多到 19743。<span class="mono">multiconn_archicad</span> 能找到它们全部。',
    '<strong>Two kinds of command.</strong> Official commands such as <code>API.GetElementsByType</code> are built into Archicad. Tapir\'s, such as <a href="../archicad-addon/#GetDetailsOfElements"><code>GetDetailsOfElements</code></a> and <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a>, are there only while the add-on is loaded.':
        '<strong>两类命令。</strong>官方命令（例如 <code>API.GetElementsByType</code>）内置于 Archicad。Tapir 的命令（例如 <a href="../archicad-addon/#GetDetailsOfElements"><code>GetDetailsOfElements</code></a> 和 <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a>）只有在插件加载后才可用。',
    '<strong>On your computer.</strong> Every request goes to 127.0.0.1; an AI app sees only what the MCP server hands it.':
        '<strong>在你的电脑上。</strong>每个请求都发往 127.0.0.1；AI 应用只能看到 MCP 服务器交给它的内容。',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> No Tapir loaded?</strong> Archicad still answers its official commands, but refuses Tapir\'s. Check that Tapir is listed in Options &gt; Add-On Manager.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> 没有加载 Tapir？</strong>Archicad 仍会响应它的官方命令，但会拒绝 Tapir 的命令。请检查 Tapir 是否列在 Options &gt; Add-On Manager 中。',
    'What is sent, and what Archicad answers': '发送的内容，以及 Archicad 的回答',

    // The pieces
    'The pieces': '组成部分',
    'Who builds <em>what.</em>': '谁<em>负责什么。</em>',
    'The MCP server and <span class="mono">multiconn_archicad</span> are projects of their own, published on PyPI; the rest is in Tapir\'s repository.':
        'MCP 服务器和 <span class="mono">multiconn_archicad</span> 是独立的项目，发布在 PyPI 上；其余部分都在 Tapir 的仓库中。',
    'Piece': '部分',
    'What it does': '作用',
    'Where': '位置',
    'Tapir Add-On': 'Tapir Add-On',
    'Adds 800+ JSON commands to Archicad, and the Tapir menu, palette and updates.':
        '为 Archicad 增加 800 多个 JSON 命令，以及 Tapir 菜单、面板和更新功能。',
    'Grasshopper plugin': 'Grasshopper 插件',
    'Components in Rhino\'s Grasshopper that send Tapir and official commands.':
        'Rhino 的 Grasshopper 中发送 Tapir 命令和官方命令的组件。',
    'Palette scripts': '面板脚本',
    'The built-in scripts packed into the add-on, and the scripts people share for the Script Manager.':
        '打包在插件中的内置脚本，以及大家通过 Script Manager 分享的脚本。',
    'Tapir Installer': 'Tapir 安装程序',
    'Finds the Archicad versions on a computer and installs the add-on for each; it also runs the updates.':
        '找到电脑上的各个 Archicad 版本，并为每个版本安装插件；它也负责执行更新。',
    'This website': '本网站',
    'The guides, and the references that are generated from the code every week.':
        '各类指南，以及每周根据代码生成的参考资料。',
    'The official Python client: a method for every command, parameters checked before they are sent, typed answers, one or many Archicads.':
        '官方 Python 客户端：每个命令都有对应的方法，参数在发送前经过检查，返回结果带有类型，可连接一个或多个 Archicad。',
    'PyPI, its own repository': 'PyPI，独立仓库',
    '<a href="../mcp/">Tapir MCP server</a>': '<a href="../mcp/">Tapir MCP 服务器</a>',
    'Lets an AI app use Tapir\'s commands as tools while you chat.':
        '让 AI 应用在你聊天时把 Tapir 的命令当作工具使用。',
    'PyPI (<span class="mono">tapir-archicad-mcp</span>), its own repository':
        'PyPI（<span class="mono">tapir-archicad-mcp</span>），独立仓库',
    'Archicad\'s JSON API and DevKit': 'Archicad 的 JSON API 和 DevKit',
    'Archicad\'s built-in JSON server, and the C++ API the add-on is compiled against, one DevKit per Archicad version.':
        'Archicad 内置的 JSON 服务器，以及编译插件所依据的 C++ API，每个 Archicad 版本一个 DevKit。',
    'Graphisoft; the build downloads it': 'Graphisoft；构建时自动下载',

    // Which way in
    'Which way in': '选择哪条路',
    'Pick the way that <em>suits you.</em>': '选择<em>适合你的方式。</em>',
    'All of them end at the same commands, so pick by how you like to work.':
        '它们最终都使用相同的命令，所以按你喜欢的工作方式来选。',
    'Chat': '聊天',
    'The Tapir MCP server': 'Tapir MCP 服务器',
    'Ask Claude, Codex or Cursor in plain words. It takes about ten minutes to set up, and the AI asks before each change.':
        '用日常语言向 Claude、Codex 或 Cursor 提问。设置大约需要十分钟，AI 在每次修改前都会先询问。',
    'Set it up': '开始设置',
    'Visual': '可视化',
    'The Grasshopper plugin': 'Grasshopper 插件',
    'Install <span class="mono">tapir</span> from Rhino\'s Package Manager and connect components, with no code.':
        '从 Rhino 的 Package Manager 安装 <span class="mono">tapir</span>，连接组件即可，无需代码。',
    'Read the guide': '阅读指南',
    'Python with multiconn_archicad': '使用 multiconn_archicad 的 Python',
    'For a task you repeat. Save the script in Documents/Tapir/custom-scripts and run it from the Tapir palette or a terminal. A quick test needs only Python\'s standard library and the message above.':
        '适合需要重复执行的任务。把脚本保存在 Documents/Tapir/custom-scripts 中，然后从 Tapir 面板或终端运行。快速测试只需要 Python 标准库和上面的消息。',
    'Write a first script': '编写第一个脚本',
    'Extend': '扩展',
    'A command of your own': '你自己的命令',
    'When no command does what you need: C++ in <span class="mono">archicad-addon/Sources/</span>, built for every Archicad version.':
        '当没有命令能满足需要时：在 <span class="mono">archicad-addon/Sources/</span> 中编写 C++，为每个 Archicad 版本构建。',
    'See the steps': '查看步骤',

    // A round trip
    'A round trip': '一次往返',
    'From a question to an <em>answer.</em>': '从提问到<em>回答。</em>',
    'You ask Claude which doors on the ground floor have no fire rating. This happens before the answer appears.':
        '你问 Claude 首层哪些门没有防火等级。在回答出现之前，会发生以下过程。',
    '<b aria-hidden="true">1</b><strong>Claude picks a tool</strong><span>It needs data from Archicad, so it picks a tool of the Tapir MCP server and asks you to allow it.</span>':
        '<b aria-hidden="true">1</b><strong>Claude 选择一个工具</strong><span>它需要 Archicad 中的数据，于是选择 Tapir MCP 服务器的一个工具，并请你允许。</span>',
    '<b aria-hidden="true">2</b><strong>The server builds the command</strong><span>It turns the tool call into a Tapir command with <span class="mono">multiconn_archicad</span>, which checks the parameters against the command\'s schema.</span>':
        '<b aria-hidden="true">2</b><strong>服务器构建命令</strong><span>它用 <span class="mono">multiconn_archicad</span> 把工具调用转换成 Tapir 命令，并按命令的结构定义检查参数。</span>',
    '<b aria-hidden="true">3</b><strong>The message goes to the port</strong><span>The JSON message is sent to 127.0.0.1:19723, on your own computer.</span>':
        '<b aria-hidden="true">3</b><strong>消息发往端口</strong><span>JSON 消息被发送到你自己电脑上的 127.0.0.1:19723。</span>',
    '<b aria-hidden="true">4</b><strong>Archicad hands it to Tapir</strong><span>It sees <code>API.ExecuteAddOnCommand</code> with the namespace <code>TapirCommand</code> and passes it to the add-on.</span>':
        '<b aria-hidden="true">4</b><strong>Archicad 把它交给 Tapir</strong><span>它看到命名空间为 <code>TapirCommand</code> 的 <code>API.ExecuteAddOnCommand</code>，于是把它交给插件。</span>',
    '<b aria-hidden="true">5</b><strong>Tapir reads the model</strong><span>The add-on\'s C++ code runs the command, such as <code>GetDetailsOfElements</code>, and reads the doors and their properties through Archicad\'s API.</span>':
        '<b aria-hidden="true">5</b><strong>Tapir 读取模型</strong><span>插件的 C++ 代码执行命令（例如 <code>GetDetailsOfElements</code>），并通过 Archicad 的 API 读取门及其属性。</span>',
    '<b aria-hidden="true">6</b><strong>The answer comes back</strong><span>The answer goes back the same way, and Claude writes the table. A change, once you allow it, makes the same trip with a command that writes.</span>':
        '<b aria-hidden="true">6</b><strong>回答返回</strong><span>回答沿原路返回，Claude 写出表格。修改在你允许后，也会用一个写入命令走同样的路径。</span>',

    // The repository
    'The repository': '仓库',
    'Where things <em>live.</em>': '各部分<em>在哪里。</em>',

    // Where things live: the finder
    'Each arrow carries a JSON request, and the answer comes back along the same arrow. Pick a box to find its code.':
        '每个箭头传递一个 JSON 请求，回答沿着同一个箭头返回。点选一个方框，找到它的代码。',
    'Pick a piece to see its folders and files. A file opens at the line to read first, straight from <code>main</code> on GitHub.':
        '选择一个部分，查看它的文件夹和文件。文件直接从 GitHub 上的 <code>main</code> 打开，并定位到最先要读的那一行。',
    'Archicad API': 'Archicad API',
    'JSON port': 'JSON 端口',
    'Python scripts': 'Python 脚本',
    'Tapir MCP server': 'Tapir MCP 服务器',
    'Tests': '测试',
    'Website': '网站',
    'Open it to fix a command or add one. The same C++ is built for every Archicad version.':
        '打开它来修复或添加命令。同一套 C++ 代码为每个 Archicad 版本构建。',
    'Every command is registered here, with the version it came in and its description.':
        '每个命令都在这里注册，附带它加入时的版本和说明。',
    'The smallest command, from its name to its answer: read it first.': '最小的命令，从名称到回答：先读它。',
    'The base class of every command, and the helpers they share.': '所有命令的基类，以及它们共享的辅助函数。',
    'The shapes several commands share, which a schema refers to with <code>$ref</code>.':
        '多个命令共享的结构定义，命令的结构定义用 <code>$ref</code> 引用它们。',
    'Writes the repeated parts of a new command from a short spec.': '根据简短规格写出新命令中重复的部分。',
    'One file per command group, such as <span class="mono">ElementCommands.cpp</span>.':
        '每个命令组一个文件，例如 <span class="mono">ElementCommands.cpp</span>。',
    'Open on GitHub': '在 GitHub 上打开',
    'This file could not be read just now. Open it on GitHub instead.':
        '暂时无法读取此文件。请改为在 GitHub 上打开。',
    'Archicad API and versions': 'Archicad API 和版本',
    'Open it to see which Archicads Tapir is built for, and how the build finds Graphisoft\'s C++ API.':
        '打开它，查看 Tapir 为哪些 Archicad 版本构建，以及构建如何找到 Graphisoft 的 C++ API。',
    'The Archicad versions Tapir is built for, with the DevKit release of each.':
        'Tapir 所构建的 Archicad 版本，以及各自的 DevKit 版本。',
    'The build: one add-on for the Archicad version and DevKit it is given.':
        '构建：为给定的 Archicad 版本和 DevKit 生成一个插件。',
    'Downloads the DevKits and builds every version on Windows.': '下载 DevKit，并在 Windows 上构建每个版本。',
    'Graphisoft\'s DevKits: the headers and examples of the C++ API.':
        'Graphisoft 的 DevKit：C++ API 的头文件和示例。',
    'What the API can\'t do': 'API 做不到的事',
    'What no command can do, because Archicad\'s API has no way to.':
        '任何命令都做不到的事，因为 Archicad 的 API 没有办法做到。',
    'The JSON port': 'JSON 端口',
    'Open it to see the message itself: plain JSON over HTTP, which any language can send.':
        '打开它，查看消息本身：通过 HTTP 发送的普通 JSON，任何语言都能发送。',
    'The ports Archicad listens on, one for each Archicad that is open.':
        'Archicad 监听的端口，每个打开的 Archicad 一个。',
    'How a Tapir command is wrapped in <code>API.ExecuteAddOnCommand</code>.':
        'Tapir 命令如何包装在 <code>API.ExecuteAddOnCommand</code> 中。',
    'How the request is sent, with Python\'s standard library only.': '如何只用 Python 标准库发送请求。',
    'Graphisoft\'s own Python package for the official commands.':
        'Graphisoft 自己为官方命令提供的 Python 包。',
    'Open it to fix a component or add one.': '打开它来修复或添加组件。',
    'Every component sends its Tapir command through <code>ToAddOn</code>.':
        '每个组件都通过 <code>ToAddOn</code> 发送它的 Tapir 命令。',
    'Wraps the command in <code>API.ExecuteAddOnCommand</code> and posts it to the port.':
        '把命令包装在 <code>API.ExecuteAddOnCommand</code> 中，并发送到端口。',
    'Turns a command\'s schema into a component\'s inputs and outputs.': '把命令的结构定义转换为组件的输入和输出。',
    'Writes a component from a command\'s schemas.': '根据命令的结构定义写出组件。',
    'The components, one folder per command group.': '各个组件，每个命令组一个文件夹。',
    'The labels of Archicad\'s settings dialogs, which components use as names.':
        'Archicad 设置对话框的标签，组件用它们作为名称。',
    'Open it to write a script, change a built-in one or share yours.': '打开它来编写脚本、修改内置脚本或分享你的脚本。',
    'One of the examples: every command has a short one.': '示例之一：每个命令都有一个简短示例。',
    'How the palette starts a script with uv, and tells it the port.': '面板如何用 uv 启动脚本，并告诉它端口。',
    'How a shared script is laid out, for the Scripts page and the Script Manager.':
        '共享脚本的组织方式，供脚本页面和 Script Manager 使用。',
    'The palette\'s built-in scripts, packed into the add-on.': '面板的内置脚本，打包在插件中。',
    'The scripts people share, one folder each.': '大家分享的脚本，每个脚本一个文件夹。',
    'Your first Python script': '你的第一个 Python 脚本',
    'A tutorial: a script with <span class="mono">multiconn_archicad</span>, run from the palette.':
        '教程：一个使用 <span class="mono">multiconn_archicad</span> 的脚本，从面板运行。',
    'A project of its own, by SzamosiMate. What Python users need from Tapir goes there.':
        '一个独立的项目，由 SzamosiMate 开发。Python 用户需要 Tapir 提供的功能都加到那里。',
    'Its repository: a method for every command, with typed answers.': '它的仓库：每个命令都有对应的方法，返回结果带有类型。',
    'Its documentation starts with one Archicad and <code>UnifiedApi()</code>.':
        '它的文档从一个 Archicad 和 <code>UnifiedApi()</code> 开始。',
    'The package on PyPI.': 'PyPI 上的包。',
    'A project of its own, built on <span class="mono">multiconn_archicad</span>. Open it to change the tools an AI app sees.':
        '一个独立的项目，基于 <span class="mono">multiconn_archicad</span> 构建。打开它来修改 AI 应用看到的工具。',
    'Its repository.': '它的仓库。',
    'How to set it up in Claude, Codex, Cursor and other AI apps.':
        '如何在 Claude、Codex、Cursor 和其他 AI 应用中设置它。',
    'This website for AI assistants, with every command in <span class="mono">commands.json</span>.':
        '面向 AI 助手的本网站，所有命令都在 <span class="mono">commands.json</span> 中。',
    'Tests in Archicad': '在 Archicad 中测试',
    'Open it to prove a change works: checks run in a real Archicad, on an empty project.':
        '打开它来证明更改有效：检查在真实的 Archicad 中、在空项目上运行。',
    'A short check: it places a wall, then reads the answer and tests it.':
        '一个简短的检查：它放置一面墙，然后读取回答并加以检验。',
    'How to write a check.': '如何编写检查。',
    'Checks every step against the schema of the command it calls, without Archicad.':
        '无需 Archicad，按所调用命令的结构定义检查每个步骤。',
    'Every check: the requests, and the answers they must get.': '所有检查：请求，以及它们必须得到的回答。',
    'Test pull requests on your own Archicad with the test runner.':
        '用测试运行器在你自己的 Archicad 中测试 pull request。',
    'Website and automation': '网站和自动化',
    'Open it to change a page, or to see how a pull request is built, tested and released.':
        '打开它来修改页面，或查看 pull request 如何构建、测试和发布。',
    'The rules every page of this website follows.': '本网站每个页面都遵循的规则。',
    'How to contribute, and what helps most.': '如何贡献，以及最有帮助的贡献。',
    'This website. The references are generated from the code every week.': '本网站。参考资料每周根据代码生成。',
    'The generators, and the checks every pull request runs.': '生成器，以及每个 pull request 都要运行的检查。',
    'The builds, the tests, the bots and the Monday release.': '构建、测试、机器人和周一的发布。',
    'Pieces of Tapir': 'Tapir 的组成部分',

    // Where to start
    'Where to start': '从哪里开始',
    'Something to <em>work on.</em>': '可以<em>着手的工作。</em>',
    'The bots try most issues within the hour, so the work that waits for a person is where they got stuck. Say in the issue or pull request that you are on it, so nobody does it twice.':
        '大多数 issue 机器人会在一小时内尝试处理，所以等着人来做的，正是它们卡住的地方。请在 issue 或 pull request 中说一声你在做，免得有人重复劳动。',
    'What fails on main': 'main 上的失败',
    'Issues labelled <span class="mono">test-blocker</span>: a check that fails in a real Archicad on <span class="mono">main</span> itself, with the failing rows. Fixing one unblocks every pull request that waits for it. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues?q=is%3Aissue+is%3Aopen+label%3Atest-blocker">See them</a>.':
        '标记为 <span class="mono">test-blocker</span> 的 issue：在真实的 Archicad 中、在 <span class="mono">main</span> 本身上就失败的检查，附有失败的行。修好一个，所有在等它的 pull request 都能继续推进。<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues?q=is%3Aissue+is%3Aopen+label%3Atest-blocker">查看</a>。',
    'Where a bot stopped': '机器人停下的地方',
    'Bot pull requests labelled <span class="mono">needs-maintainer</span>, each with a comment that says why it stopped. Find the cause, then say what you found or fix it in a pull request of your own. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/pulls?q=is%3Apr+is%3Aopen+label%3Aneeds-maintainer">See them</a>.':
        '标记为 <span class="mono">needs-maintainer</span> 的机器人 pull request，每个都附有一条说明它为何停下的评论。找出原因，然后说明你的发现，或在你自己的 pull request 中修复它。<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/pulls?q=is%3Apr+is%3Aopen+label%3Aneeds-maintainer">查看</a>。',
    'What no command reaches': '还没有命令覆盖的部分',
    'The <a href="../api-coverage/">API coverage</a>, <a href="../field-coverage/">field coverage</a> and <a href="../gh-coverage/">Grasshopper coverage</a> list what is still open. An item already in an issue or pull request is marked as claimed or in progress.':
        '<a href="../api-coverage/">API 覆盖率</a>、<a href="../field-coverage/">字段覆盖率</a>和 <a href="../gh-coverage/">Grasshopper 覆盖率</a>列出了仍待完成的项目。已在某个 issue 或 pull request 中的项目会标记为已认领或进行中。',
    'Read this first': '先读这个',
    '<a href="../limits/">What the Archicad API can\'t do</a> lists what no command can do, with the headers that were checked, so nobody spends a week on one of them.':
        '<a href="../limits/">Archicad API 做不到的事</a>列出了任何命令都做不到的事，并附上检查过的头文件，免得有人在其中某一项上白费一周。',
    'Not sure where your idea fits? Ask on <a href="https://discord.gg/NAnSennmpY">Discord</a> before you start.':
        '不确定你的想法该放在哪里？开始之前，先在 <a href="https://discord.gg/NAnSennmpY">Discord</a> 上问问。',

    // Build it
    'Build it': '构建',
    'Your own build, <em>in Archicad.</em>': '自己构建，<em>在 Archicad 中运行。</em>',
    'You need CMake 3.17 or newer, Python 3, and Visual Studio 2026 on Windows or Xcode on a Mac. The build downloads Graphisoft\'s DevKits itself; they are not in the repository.':
        '你需要 CMake 3.17 或更高版本、Python 3，以及 Windows 上的 Visual Studio 2026 或 Mac 上的 Xcode。构建会自行下载 Graphisoft 的 DevKit；它们不在仓库中。',
    'Get the code': '获取代码',
    'Clone the repository, or your fork of it if you will open a pull request.':
        '克隆仓库；如果你要创建 pull request，则克隆你自己的 fork。',
    'Run once in a terminal': '在终端中运行一次',
    'Build the add-on': '构建插件',
    'On Windows, <span class="mono">build_all_win.bat</span> builds every Archicad version in <span class="mono">devkits.json</span>, which takes a while the first time.':
        '在 Windows 上，<span class="mono">build_all_win.bat</span> 会构建 <span class="mono">devkits.json</span> 中的每个 Archicad 版本，第一次需要较长时间。',
    'Run in the repository folder': '在仓库文件夹中运行',
    'On a Mac, build one version. The first line prints the DevKit address of each Archicad version: put the one of Archicad 30 in the second line.':
        '在 Mac 上，只构建一个版本。第一行会打印每个 Archicad 版本的 DevKit 地址：把 Archicad 30 的地址填入第二行。',
    'Load it in Archicad': '在 Archicad 中加载',
    'In Archicad, open <em>Options &gt; Add-On Manager</em>, choose <em>Edit List of Available Add-Ons</em>, then <em>Add</em>, and pick the file the build wrote: for Archicad 30, <span class="mono">archicad-addon/Build/AC30/RelWithDebInfo/TapirAddOn_AC30_Win.apx</span> on Windows or <span class="mono">TapirAddOn_AC30_Mac.bundle</span> in the same folder on a Mac. If the installer put Tapir in that Archicad too, turn that one off, so only yours loads.':
        '在 Archicad 中打开 <em>Options &gt; Add-On Manager</em>，选择 <em>Edit List of Available Add-Ons</em>，然后点击 <em>Add</em>，并选择构建生成的文件：对于 Archicad 30，Windows 上是 <span class="mono">archicad-addon/Build/AC30/RelWithDebInfo/TapirAddOn_AC30_Win.apx</span>，Mac 上是同一文件夹中的 <span class="mono">TapirAddOn_AC30_Mac.bundle</span>。如果安装程序也在这个 Archicad 中安装了 Tapir，请关闭那一个，只让你的构建加载。',
    'Check that it is yours': '确认加载的是你的构建',
    'With a project open, run the example of <code>GetAddOnVersion</code>. Your build answers with the version <span class="mono">main</span> carries, one patch ahead of the latest release, so you can tell it from an installed Tapir.':
        '打开一个项目，运行 <code>GetAddOnVersion</code> 的示例。你的构建会回答 <span class="mono">main</span> 所带的版本号，比最新发布高一个补丁版本，因此你能把它和已安装的 Tapir 区分开。',
    'Change it, and build again': '修改并重新构建',
    'Archicad loads the add-on when it starts, so quit Archicad before you build again, then start it and try your change: with a short script like the example, or with the change\'s check in the <a href="#test-it">test runner</a>.':
        'Archicad 在启动时加载插件，所以重新构建前请先退出 Archicad，然后再启动它并试用你的更改：用一个像示例那样的简短脚本，或者在<a href="#test-it">测试运行器</a>中运行这项更改的检查。',

    // Add a command
    'Add a command': '添加命令',
    'A new command, <em>in short.</em>': '新命令，<em>简要步骤。</em>',
    '<span class="mono">tools/new_command.py</span> writes most of this from a short spec; the code that calls Archicad\'s API and a real test are yours.':
        '<span class="mono">tools/new_command.py</span> 会根据简短规格写出其中大部分内容；调用 Archicad API 的代码和真正的测试由你来写。',
    '<b aria-hidden="true">1</b><strong>Write the class</strong><span>In the right <span class="mono">Sources/*Commands.cpp</span>, with its input and response schemas, reusing the helpers of <span class="mono">CommandBase</span> and the shared schema definitions.</span>':
        '<b aria-hidden="true">1</b><strong>编写类</strong><span>在合适的 <span class="mono">Sources/*Commands.cpp</span> 中编写，包括其输入和响应结构定义，并复用 <span class="mono">CommandBase</span> 的辅助函数和共享结构定义。</span>',
    '<b aria-hidden="true">2</b><strong>Register it</strong><span>In <span class="mono">AddOnMain.cpp</span>, with the version Tapir is at and a clear description, which becomes its entry in the command reference.</span>':
        '<b aria-hidden="true">2</b><strong>注册它</strong><span>在 <span class="mono">AddOnMain.cpp</span> 中注册，注明 Tapir 当前的版本和清楚的说明，这段说明会成为它在命令参考中的条目。</span>',
    '<b aria-hidden="true">3</b><strong>Add an example</strong><span>A short script in <span class="mono">Examples/</span> that calls it, shown with the command.</span>':
        '<b aria-hidden="true">3</b><strong>添加示例</strong><span>在 <span class="mono">Examples/</span> 中写一个调用它的简短脚本，与命令一起显示。</span>',
    '<b aria-hidden="true">4</b><strong>Add a check</strong><span>A file in <span class="mono">Test/checks/</span> that makes its own elements and reads the result back, so it fails without your change.</span>':
        '<b aria-hidden="true">4</b><strong>添加检查</strong><span>在 <span class="mono">Test/checks/</span> 中添加一个文件，它自己创建元素并读回结果，这样没有你的更改时它就会失败。</span>',
    '<b aria-hidden="true">5</b><strong>Write a release note</strong><span>End the commit with a <span class="mono">Release-note:</span> line: one plain sentence for an architect.</span>':
        '<b aria-hidden="true">5</b><strong>编写版本说明</strong><span>在提交信息末尾加一行 <span class="mono">Release-note:</span>：一句写给建筑师的简明说明。</span>',
    '<b aria-hidden="true">6</b><strong>Open a pull request</strong><span>It is built for every Archicad version, reviewed and tested in Archicad, then released on a Monday.</span>':
        '<b aria-hidden="true">6</b><strong>创建 pull request</strong><span>它会为每个 Archicad 版本构建，经过审查并在 Archicad 中测试，然后在某个周一发布。</span>',
    'Building the add-on, the rules for checks and what helps most are in <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/CONTRIBUTING.md">the contributing guide</a>. Testing pull requests on your own Archicad is on <a href="../test/">Help test</a>.':
        '如何构建插件、检查的规则以及最有帮助的贡献，请见<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/CONTRIBUTING.md">贡献指南</a>。在你自己的 Archicad 中测试 pull request，请见<a href="../test/">帮助测试</a>。',

    // Try it by hand
    'Try it by hand': '手动试试',
    'One command, <em>by hand.</em>': '一个命令，<em>手动运行。</em>',
    'The quickest loop while you write a command: run its example against your build and read the whole answer, before a script or Grasshopper is involved. <span class="mono">tools/new_command.py</span> writes a starter example for a new command, and with <code>debug = True</code> the <span class="mono">aclib</span> helper prints what it sends and what Archicad answers.':
        '编写命令时最快的循环：在用到脚本或 Grasshopper 之前，先用你的构建运行它的示例，读完整的回答。<span class="mono">tools/new_command.py</span> 会为新命令写一个起步示例；设置 <code>debug = True</code> 后，<span class="mono">aclib</span> 辅助模块会打印它发送的内容和 Archicad 的回答。',
    '<strong>Refused by Archicad.</strong> Archicad checks the parameters against the command\'s schema before your code runs, and <span class="mono">aclib</span> prints its error. When Tapir is not loaded at all, it says that instead.':
        '<strong>被 Archicad 拒绝。</strong>在你的代码运行之前，Archicad 会按命令的结构定义检查参数，<span class="mono">aclib</span> 会打印它的错误。如果 Tapir 根本没有加载，它会直接说明这一点。',
    '<strong>Failed as a whole.</strong> The command answers with an <code>error</code> that has a <code>code</code> and a <code>message</code>.':
        '<strong>整体失败。</strong>命令返回一个 <code>error</code>，其中带有 <code>code</code> 和 <code>message</code>。',
    '<strong>Failed for one item.</strong> A command that works on a list answers with <code>executionResults</code>, one for each item, each with <code>success</code> and, when it failed, its <code>error</code>.':
        '<strong>单项失败。</strong>处理列表的命令会返回 <code>executionResults</code>，每一项一个结果，各自带有 <code>success</code>，失败时还带有对应的 <code>error</code>。',
    'An example, with debug on': '示例（开启 debug）',

    // Test it
    'Test it': '测试',
    'Test it <em>before you push.</em>': '先测试，<em>再推送。</em>',
    'The build checks run these too, but a failure there costs you a round trip. Run the quick ones after every change, and your check in Archicad before you open the pull request.':
        '构建检查也会运行这些，但在那里失败就得多来回一趟。每次修改后运行快速的那几项；创建 pull request 之前，在 Archicad 中运行你的检查。',
    'Without Archicad, in a minute': '无需 Archicad，一分钟搞定',
    'The first line writes the command reference from your code, so the next two see your command: one example for each command, and every check\'s steps against the schemas of the commands they call. The last line puts the reference back, as the Monday release writes it.':
        '第一行根据你的代码生成命令参考，这样接下来两行就能看到你的命令：确认每个命令都有一个示例，并按所调用命令的结构定义检查每个检查的步骤。最后一行把命令参考恢复原样，因为它由周一的发布生成。',
    'In Archicad, with your build': '在 Archicad 中，用你的构建',
    'Start Archicad with your build loaded and a new, empty project, then run your check with the test runner. It finds Archicad\'s port itself and needs no GitHub account.':
        '启动加载了你的构建的 Archicad，新建一个空项目，然后用测试运行器运行你的检查。它会自己找到 Archicad 的端口，不需要 GitHub 账户。',
    'After <span class="mono">setup</span>, which asks a few questions once, <span class="mono">trial --ac 30 --build &lt;your add-on&gt;</span> runs the whole round for you: it loads your build, starts Archicad, runs the checks, quits and puts your own Tapir back. The <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/tools/community-test-runner/README.md">runner\'s guide</a> has every command.':
        '<span class="mono">setup</span> 只需回答一次几个问题，之后 <span class="mono">trial --ac 30 --build &lt;your add-on&gt;</span> 会替你跑完整个流程：加载你的构建、启动 Archicad、运行检查、退出，再装回你自己的 Tapir。<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/tools/community-test-runner/README.md">运行器指南</a>中有全部命令。',

    // The other pieces
    'The other pieces': '其他部分',
    'The plugin and the website, <em>too.</em>': 'Grasshopper 插件和网站，<em>也一样。</em>',
    'Each builds on its own, without the add-on.': '两者都能单独构建，不需要 Archicad 插件。',
    'On Windows, with Visual Studio and its .NET desktop workload. Run it in the Developer Command Prompt that Visual Studio installs.':
        '在 Windows 上，需要 Visual Studio 及其 .NET 桌面开发工作负载。请在 Visual Studio 安装的 Developer Command Prompt 中运行。',
    'In Rhino, run <span class="mono">GrasshopperDeveloperSettings</span>, add the build\'s folder, <span class="mono">grasshopper-plugin/<wbr>TapirGrasshopperPlugin/<wbr>bin/<wbr>Debug/<wbr>net48</span> for Rhino 7 or <span class="mono">net7.0</span> next to it for Rhino 8, and start Grasshopper. If the tapir package is installed from the Package Manager, uninstall it first, so only yours loads.':
        '在 Rhino 中运行 <span class="mono">GrasshopperDeveloperSettings</span>，添加构建输出的文件夹：Rhino 7 用 <span class="mono">grasshopper-plugin/<wbr>TapirGrasshopperPlugin/<wbr>bin/<wbr>Debug/<wbr>net48</span>，Rhino 8 用它旁边的 <span class="mono">net7.0</span>，然后启动 Grasshopper。如果已从 Package Manager 安装了 tapir 包，请先卸载它，只让你的构建加载。',
    'The website': '网站',
    'Plain HTML, CSS and JavaScript in <span class="mono">docs/</span>, with nothing to build. Serve the folder and open <span class="mono">http://localhost:8000/</span>; add <span class="mono">?lang=de</span> to a page\'s address to see it in German.':
        '位于 <span class="mono">docs/</span> 中的纯 HTML、CSS 和 JavaScript，无需构建。用任意服务器托管该文件夹，然后打开 <span class="mono">http://localhost:8000/</span>；在页面地址后加上 <span class="mono">?lang=zh</span> 即可查看中文版。',
    'Every page follows <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/branding/WEBSITE_STYLE.md">the style rules</a>, and every text it shows needs its seven translations in <span class="mono">docs/assets/i18n/</span>. Before you push, <span class="mono">tools/<wbr>check_site_lists.py</span> checks the links and the lists against the code.':
        '每个页面都遵循<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/branding/WEBSITE_STYLE.md">样式规则</a>，页面显示的每段文字都需要在 <span class="mono">docs/assets/i18n/</span> 中有七种语言的翻译。推送之前，<span class="mono">tools/<wbr>check_site_lists.py</span> 会对照代码检查链接和列表。',

    // Before you open it
    'Before you open it': '创建之前',
    'What every pull request <em>needs.</em>': '每个 pull request <em>需要什么。</em>',
    'The build checks and the review look for these, so they are the quickest way to a merge.':
        '构建检查和审查都会查看这些，所以满足它们是最快的合并途径。',
    'A check of its own': '自己的检查',
    'A file in <span class="mono">Test/checks/</span> that makes its own elements and reads the result back, so it fails without your change. <a href="#find-checks">See one</a>.':
        '在 <span class="mono">Test/checks/</span> 中添加一个文件，它自己创建元素并读回结果，这样没有你的更改时它就会失败。<a href="#find-checks">看一个例子</a>。',
    'Checks only get stricter': '检查只会更严格',
    'No removed row, wider tolerance or answer that accepts either outcome to make a check pass: the guardrails job fails it.':
        '不能为了让检查通过而删除行、放宽容差，或让回答接受两种结果中的任意一种：guardrails 作业会让它失败。',
    'Shared shapes, once': '共享结构只定义一次',
    'A shape two commands use is a definition in <span class="mono">CommonSchemaDefinitions.json</span>, which they refer to with <code>$ref</code>.':
        '两个命令都用到的结构是 <span class="mono">CommonSchemaDefinitions.json</span> 中的一个定义，命令用 <code>$ref</code> 引用它。',
    'No success for nothing': '没有变化就不报成功',
    'When Archicad refuses or ignores a change, the command reads back and returns an error that says so.':
        '当 Archicad 拒绝或忽略某项更改时，命令会读回结果，并返回一个说明情况的错误。',
    'Every Archicad version': '每个 Archicad 版本',
    'Code that needs a newer API goes inside <code>#if ServerMainVers_…</code>, so the older versions still build.':
        '需要较新 API 的代码放在 <code>#if ServerMainVers_…</code> 中，这样旧版本仍能构建。',
    'The version main carries': 'main 所带的版本',
    'Register a new command with the version in <span class="mono">tools/package_info.json</span>; the release corrects it when it needs to.':
        '注册新命令时使用 <span class="mono">tools/package_info.json</span> 中的版本；需要时，发布会修正它。',
    'A line for the notes': '一行版本说明',
    'End the commit with <span class="mono">Release-note:</span> or <span class="mono">Release-fix:</span> and one plain sentence for an architect.':
        '在提交信息末尾加上 <span class="mono">Release-note:</span> 或 <span class="mono">Release-fix:</span>，以及一句写给建筑师的简明说明。',
    'No generated files': '不提交生成的文件',
    'The command reference and the copies for AI assistants are written by the Monday release: leave them out.':
        '命令参考和面向 AI 助手的副本由周一的发布生成：不要把它们放进来。',

    // Your pull request
    'Your pull request': '你的 pull request',
    'From pull request to <em>release.</em>': '从 pull request 到<em>发布。</em>',
    'Most of it runs by itself, and a person decides what a machine cannot.':
        '大部分过程会自动进行，机器做不了的决定由人来做。',
    '<b aria-hidden="true">1</b><strong>It is built</strong><span>For every Archicad version on Windows, and the oldest and newest on a Mac. A change only to docs, tests or examples skips the builds.</span>':
        '<b aria-hidden="true">1</b><strong>构建</strong><span>为 Windows 上的每个 Archicad 版本构建，在 Mac 上构建最旧和最新的版本。只改动文档、测试或示例的更改会跳过构建。</span>',
    '<b aria-hidden="true">2</b><strong>It is checked</strong><span>The examples, every check against the schemas of the commands it calls, the website\'s lists and the guardrails, all without Archicad.</span>':
        '<b aria-hidden="true">2</b><strong>检查</strong><span>检查示例、按所调用命令的结构定义检查每个检查、检查网站的列表，并运行 guardrails，全部无需 Archicad。</span>',
    '<b aria-hidden="true">3</b><strong>Claude reviews it</strong><span>The review bot reads it against the repository\'s rules and sets the <span class="mono">claude-review</span> status. Answer a finding in a comment and it looks again.</span>':
        '<b aria-hidden="true">3</b><strong>Claude 审查</strong><span>审查机器人按照仓库的规则阅读它，并设置 <span class="mono">claude-review</span> 状态。在评论中回应某条发现，它就会再看一遍。</span>',
    '<b aria-hidden="true">4</b><strong>Testers run it in Archicad</strong><span>With the <span class="mono">needs-test</span> label, which a maintainer sets, testers\' runners install its build and run its checks and the existing checks it reaches.</span>':
        '<b aria-hidden="true">4</b><strong>测试者在 Archicad 中运行</strong><span>有了维护者设置的 <span class="mono">needs-test</span> 标签后，测试者的运行器会安装它的构建，运行它自己的检查以及它影响到的现有检查。</span>',
    '<b aria-hidden="true">5</b><strong>It is merged</strong><span>Green builds, a passing review and a trusted tester\'s pass in the international Archicad: then auto-merge or a maintainer merges it.</span>':
        '<b aria-hidden="true">5</b><strong>合并</strong><span>构建通过、审查通过，并且有可信测试者在国际版 Archicad 中测试通过：然后由自动合并或维护者合并它。</span>',
    '<b aria-hidden="true">6</b><strong>It ships on Monday</strong><span>The weekly release puts your <span class="mono">Release-note:</span> line in its notes and thanks everyone whose pull request it carries.</span>':
        '<b aria-hidden="true">6</b><strong>周一发布</strong><span>每周发布会把你的 <span class="mono">Release-note:</span> 行写入版本说明，并感谢所有 pull request 被收入其中的人。</span>',
    'The bots\' comments are part of the process, not a verdict on you, and a person reads every pull request too. Ask in the pull request itself, or on <a href="https://discord.gg/NAnSennmpY">Discord</a>.':
        '机器人的评论是流程的一部分，不是对你的评判，而且每个 pull request 也都有人阅读。请直接在 pull request 中提问，或在 <a href="https://discord.gg/NAnSennmpY">Discord</a> 上提问。',

    // Words to know
    'Words to know': '术语',
    'Words you will <em>meet.</em>': '你会<em>遇到的术语。</em>',
    'The terms the code, the issues and this website use.': '代码、issue 和本网站中使用的术语。',
    'Add-On': 'Add-On',
    'A plug-in compiled for one Archicad version: <span class="mono">.apx</span> on Windows, <span class="mono">.bundle</span> on macOS.':
        '为某个 Archicad 版本编译的插件：Windows 上是 <span class="mono">.apx</span>，macOS 上是 <span class="mono">.bundle</span>。',
    'DevKit': 'DevKit',
    'Graphisoft\'s C++ headers and libraries for add-ons, one per Archicad version.':
        'Graphisoft 为插件提供的 C++ 头文件和库，每个 Archicad 版本一套。',
    'JSON command': 'JSON 命令',
    'A named request with JSON parameters and a JSON answer, sent to Archicad\'s port.':
        '一个带名称的请求，参数和回答都是 JSON，发送到 Archicad 的端口。',
    'Schema': '结构定义（Schema）',
    'What a command accepts and returns; the command reference and the Python client are built from it.':
        '命令接受和返回的内容；命令参考和 Python 客户端都由它生成。',
    'Official command': '官方命令',
    'Built into Archicad, named <span class="mono">API.…</span>, and there without Tapir.':
        '内置于 Archicad，名称为 <span class="mono">API.…</span>，没有 Tapir 也可用。',
    'Tapir command': 'Tapir 命令',
    'There only with the add-on, and sent through <span class="mono">API.ExecuteAddOnCommand</span>.':
        '只有加载插件后才可用，通过 <span class="mono">API.ExecuteAddOnCommand</span> 发送。',
    'The Model Context Protocol, through which an AI app uses tools. The Tapir MCP server makes Tapir\'s commands into tools.':
        'Model Context Protocol，AI 应用通过它使用工具。Tapir MCP 服务器把 Tapir 的命令变成工具。',
    'Tapir\'s official Python client, which can also talk to several Archicads at once.':
        'Tapir 的官方 Python 客户端，也能同时与多个 Archicad 通信。',
    'uv and uvx': 'uv 和 uvx',
    'A Python launcher. The palette runs scripts with uv, and AI apps start the MCP server with uvx.':
        '一个 Python 启动器。面板用 uv 运行脚本，AI 应用用 uvx 启动 MCP 服务器。',
    'Palette': '面板',
    'Tapir\'s window in Archicad that lists scripts and runs them.': 'Tapir 在 Archicad 中的窗口，列出脚本并运行它们。',
    'Check': '检查',
    'A test of a command, in <span class="mono">archicad-addon/Test/checks/</span>, played in a real Archicad.':
        '对命令的测试，位于 <span class="mono">archicad-addon/Test/checks/</span> 中，在真实的 Archicad 中运行。',
    'Test runner': '测试运行器',
    'A program testers run that installs a pull request\'s add-on in their Archicad and plays its checks.':
        '测试者运行的程序，它把 pull request 的插件安装到他们的 Archicad 中，并运行其检查。',

    // Next step
    'Next step': '下一步',
    'Code': '代码',
    'Read the code': '阅读代码',
    'Start with AddOnMain.cpp and one of the command files, then pick an issue to work on.':
        '从 AddOnMain.cpp 和一个命令文件开始，然后挑一个 issue 来做。',
    'Open the repository': '打开仓库',
    'Read the contributing guide': '阅读贡献指南'
});
