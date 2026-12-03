/* 中文 (简体): the Get started page (start/index.html). See ../README.md.
   The menu, palette and button names of Archicad and Tapir stay English, as the add-on shows them. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Automate Archicad with Python – get started | Tapir': '用 Python 实现 Archicad 自动化 – 快速开始 | Tapir',
    'Install Tapir, run a script from the Tapir palette in Archicad, add more scripts, write a first Python script and install the Grasshopper plugin.':
        '安装 Tapir，在 Archicad 中从 Tapir 面板运行脚本，添加更多脚本，编写第一个 Python 脚本，并安装 Grasshopper 插件。',
    '<a href="../">Tapir</a> / Get started': '<a href="../">Tapir</a> / 快速开始',
    'Get <em>started.</em>': '<em>快速开始。</em>',
    'From download to your first script in about ten minutes. Steps 1 to 4 need no programming.':
        '从下载到运行第一个脚本,大约十分钟。第 1 到第 4 步无需编程。',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Tutorials</strong> Prefer watching? The <a href="../tutorials/">Tapir video tutorials</a> walk through installing Tapir and using it. Written tutorials, step by step: <a href="../tutorials/export-properties-to-excel/">properties to Excel</a>, <a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>, <a href="../tutorials/batch-rename-views/">renaming views</a>, <a href="../tutorials/number-doors-and-windows-by-zone/">numbering doors and windows</a> and <a href="../tutorials/first-python-script/">your first Python script</a>.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> 教程</strong> 更喜欢看视频？<a href="../tutorials/">Tapir 视频教程</a>（英文）演示了如何安装和使用 Tapir。图文教程（英文），分步讲解：<a href="../tutorials/export-properties-to-excel/">把属性导出到 Excel</a>、<a href="../tutorials/connect-grasshopper-to-archicad/">Grasshopper</a>、<a href="../tutorials/batch-rename-views/">重命名视图</a>、<a href="../tutorials/number-doors-and-windows-by-zone/">为门窗编号</a>以及<a href="../tutorials/first-python-script/">您的第一个 Python 脚本</a>。',
    'Steps': '步骤',

    // 1. Install
    'Install Tapir': '安装 Tapir',
    '<strong>With the installer (recommended).</strong> It finds every Archicad version on the computer and installs the matching add-on into each, so Archicad loads it on its next start.':
        '<strong>使用安装程序（推荐）。</strong>它会找到电脑上的每个 Archicad 版本，并为每个版本安装匹配的插件，Archicad 下次启动时便会加载它。',
    'Download <span class="os">Windows</span>': '下载 <span class="os">Windows</span>',
    'Download <span class="os">macOS</span>': '下载 <span class="os">macOS</span>',
    '<strong>Windows:</strong> the installer asks for administrator rights, because it copies the add-on into the Archicad folder under Program Files.':
        '<strong>Windows：</strong>安装程序会请求管理员权限，因为它要把插件复制到 Program Files 下的 Archicad 文件夹中。',
    '<strong>macOS:</strong> unzip the download and open the app.':
        '<strong>macOS：</strong>解压下载的文件并打开应用。',
    '<strong>Prefer to install by hand?</strong> Download the <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> or <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> file for your Archicad version from the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">latest release</a>, then in Archicad: <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, browse to the file and click <em>OK</em>.':
        '<strong>想手动安装？</strong>从<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">最新版本</a>下载与你的 Archicad 版本对应的 <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> 或 <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> 文件，然后在 Archicad 中：<em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>，选择该文件并点击 <em>OK</em>。',
    'Tapir keeps itself up to date: it tells you when a new version is out and installs it for you.':
        'Tapir 会自动保持最新：有新版本时它会提醒你，并为你安装。',
    'Uninstall or remove Tapir': '卸载或移除 Tapir',
    'Close Archicad, run the installer again, select the Archicad versions and click <em>Uninstall</em>. If Tapir was installed for all users of the computer, choose that option first (it needs administrator rights).':
        '关闭 Archicad，再次运行安装程序，选择 Archicad 版本并点击<em>卸载</em>。如果 Tapir 是为这台电脑的所有用户安装的，请先选择该选项（需要管理员权限）。',
    'Added by hand? In Archicad, open <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, select the Tapir add-on, click <em>Remove</em> and restart Archicad. Then delete the add-on file if you no longer need it.':
        '手动添加的？在 Archicad 中打开 <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>，选中 Tapir 插件，点击 <em>Remove</em> 并重启 Archicad。如果不再需要，再删除插件文件。',

    // 2. Run a script
    'Run your first script': '运行第一个脚本',
    'Tapir adds a <em>Tapir</em> menu to Archicad. Choose <em>Tapir Palette</em> from it, pick a script in the palette\'s list and click <em>Run Script</em>. The built-in scripts are there from the start: try <em>ProjectHealthCheck</em>, which lists elements without an ID, zones with the same number, unclassified elements and more. It only reads the model.':
        'Tapir 会在 Archicad 中添加一个 <em>Tapir</em> 菜单。从中选择 <em>Tapir Palette</em>，在面板的列表中选一个脚本，然后点击 <em>Run Script</em>。内置脚本一开始就在：试试 <em>ProjectHealthCheck</em>，它会列出没有 ID 的构件、编号相同的区域、未分类的构件等。它只读取模型。',
    'Tapir runs the scripts with <a href="https://docs.astral.sh/uv/">uv</a>, which brings the Python and the packages each script needs. If uv is not installed yet, Tapir offers to install it the first time you run a script.':
        'Tapir 使用 <a href="https://docs.astral.sh/uv/">uv</a> 运行脚本，uv 会带来每个脚本所需的 Python 和软件包。如果还没有安装 uv，Tapir 会在你第一次运行脚本时提出安装。',
    '<em>Manage Shortcuts</em> on the palette puts up to six scripts in the Tapir menu, as <em>Run Script Shortcut 1</em> to <em>6</em>.':
        '面板上的 <em>Manage Shortcuts</em> 可以把最多六个脚本放进 Tapir 菜单，显示为 <em>Run Script Shortcut 1</em> 到 <em>6</em>。',

    // 3. An AI assistant
    'Connect an AI assistant': '连接 AI 助手',
    'Claude, Antigravity, Codex or a local model in LM Studio or Ollama can read and change your project through Tapir while you chat: you ask in plain words, and it sends the Tapir commands. It connects through the Tapir MCP server, which runs with uv, the tool from step 2: run a script once first, so that uv is installed.':
        'Claude、Antigravity、Codex,或 LM Studio、Ollama 中的本地模型,可以在您聊天时通过 Tapir 读取和修改您的项目:您用简单的话提问,助手就会发送 Tapir 命令。它通过 Tapir 的 MCP 服务器连接,该服务器依靠第 2 步中的工具 uv 运行:请先运行一次脚本,确保 uv 已安装。',
    'For <strong>Claude Desktop</strong>: open <em>Settings &gt; Developer</em>, click <em>Edit Config</em>, paste this into <span class="mono">claude_desktop_config.json</span> and save. Then quit Claude completely (closing its window is not enough) and open it again.':
        '对于 <strong>Claude Desktop</strong>:打开 <em>Settings &gt; Developer</em>,点击 <em>Edit Config</em>,把下面的内容粘贴到 <span class="mono">claude_desktop_config.json</span> 中并保存。然后完全退出 Claude(只关闭窗口是不够的),再重新打开。',
    'With a project open in Archicad, ask it: "What Archicad projects do I have open?" An AI assistant can change the model too, so try changes on a copy of your project first.':
        '在 Archicad 中打开一个项目,然后问它:“我打开了哪些 Archicad 项目?”AI 助手也可以修改模型,所以请先在项目副本上尝试修改。',
    '<a href="../ai/#mcp-servers">The full setup for Claude, Antigravity, Codex and local models, and what to do when it does not work</a>':
        '<a href="../ai/#mcp-servers">Claude、Antigravity、Codex 和本地模型的完整设置,以及出现问题时该怎么办</a>',

    // 4. More scripts
    'Add more scripts': '添加更多脚本',
    'The <a href="../scripts/">Scripts</a> page collects scripts shared by the community, each one reviewed before it is listed. The Tapir palette is getting a window to find and install them in one click.':
        '<a href="../scripts/">脚本</a>页面收集了社区分享的脚本，每个脚本在上架前都经过审核。Tapir 面板即将提供一个窗口，一键查找并安装它们。',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Until then</strong> If your palette has no such window yet, add a script by hand, as below.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> 在此之前</strong> 如果你的面板还没有这个窗口，请按下面的方法手动添加脚本。',
    'Download the scripts you want into a folder, then tell Tapir about that folder in its configuration file, <code>Documents/Tapir/config.json</code> in your user folder (Tapir writes it the first time it runs). Add the folder to its <code>localFolders</code> list, keeping the rest of the file as it is:':
        '把需要的脚本下载到一个文件夹，然后在 Tapir 的配置文件中告诉它这个文件夹：用户文件夹中的 <code>Documents/Tapir/config.json</code>（Tapir 首次运行时会创建它）。把文件夹加入其中的 <code>localFolders</code> 列表，文件的其余部分保持不变：',
    '<code>path</code> is the folder (on macOS for example <code>/Users/me/Documents/Tapir scripts</code>). In JSON, a Windows path\'s backslashes are doubled.':
        '<code>path</code> 是文件夹（例如 macOS 上的 <code>/Users/me/Documents/Tapir scripts</code>）。在 JSON 中，Windows 路径的反斜杠要写两次。',
    '<code>displayName</code> is the name the palette shows for the folder\'s scripts; without it, the folder\'s name is used.':
        '<code>displayName</code> 是面板为该文件夹的脚本显示的名称；没有它时，使用文件夹的名称。',
    'Optionally, <code>includePattern</code> and <code>excludePattern</code> are regular expressions that choose which files of the folder the palette lists.':
        '可选的 <code>includePattern</code> 和 <code>excludePattern</code> 是正则表达式，用来选择面板列出文件夹中的哪些文件。',
    'The palette lists the folder\'s scripts next to the built-in ones the next time it loads its scripts.':
        '面板下次加载脚本时，会把该文件夹的脚本列在内置脚本旁边。',
    'Many scripts use the helpers of the built-in scripts, the <code>utilities</code> and <code>aclib</code> folders. A Tapir newer than 2.0.0 gives them to every script it runs, so nothing more is needed. With Tapir 2.0.0 or older, copy those two folders from <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">builtin-scripts</a> next to the script.':
        '许多脚本会用到内置脚本的辅助代码，即 <code>utilities</code> 和 <code>aclib</code> 文件夹。高于 2.0.0 的 Tapir 会把它们提供给它运行的每个脚本，因此无需再做什么。使用 Tapir 2.0.0 或更早版本时，请把这两个文件夹从 <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/builtin-scripts">builtin-scripts</a> 复制到脚本旁边。',

    // 5. Python
    'Write a script of your own': '编写自己的脚本',
    'Archicad answers JSON commands on <code>http://127.0.0.1:19723</code> while a project is open (with several Archicads open, the next ones use 19724, 19725 and so on). Tapir\'s commands are called through Archicad\'s <code>API.ExecuteAddOnCommand</code> command, in the <code>TapirCommand</code> namespace. Python\'s standard library is enough; there are no packages to install.':
        '项目打开时，Archicad 在 <code>http://127.0.0.1:19723</code> 上响应 JSON 命令（同时打开多个 Archicad 时，后面的依次使用 19724、19725 等）。Tapir 的命令通过 Archicad 的 <code>API.ExecuteAddOnCommand</code> 命令调用，命名空间为 <code>TapirCommand</code>。Python 标准库就足够了，无需安装任何软件包。',
    'Graphisoft\'s <a href="https://pypi.org/project/archicad/"><code>archicad</code> package</a> sends the same commands and finds the port by itself, if you prefer it. Put your script in a <a href="#marketplace">local folder</a> to run it from the Tapir palette.':
        '如果你愿意，也可以使用 Graphisoft 的 <a href="https://pypi.org/project/archicad/"><code>archicad</code> 软件包</a>，它发送同样的命令，并会自己找到端口。把脚本放进一个<a href="#marketplace">本地文件夹</a>，即可从 Tapir 面板运行它。',
    '<a href="../archicad-addon/">All commands, with schemas and examples</a>':
        '<a href="../archicad-addon/">所有命令，附结构定义和示例</a>',

    // 6. Grasshopper
    'Use it from Grasshopper': '在 Grasshopper 中使用',
    'In Rhino, open the Package Manager (the <code>PackageManager</code> command, or <em>Tools &gt; Package Manager</em>), search for <span class="mono">tapir</span>, install it and restart Rhino. Its components are on the <em>Tapir</em> tab in Grasshopper and work with the Archicad that runs Tapir. Its tool components, one per Archicad tool from Walls and Slabs to Lines and Texts, read and change Archicad elements with the names you know from Archicad\'s settings dialogs.':
        '在 Rhino 中打开 Package Manager（<code>PackageManager</code> 命令，或 <em>Tools &gt; Package Manager</em>），搜索 <span class="mono">tapir</span>，安装后重启 Rhino。它的运算器位于 Grasshopper 的 <em>Tapir</em> 选项卡中，与运行 Tapir 的 Archicad 协同工作。工具运算器（每个 Archicad 工具一个，从 Walls、Slabs 到 Lines、Texts）使用你在 Archicad 设置对话框中熟悉的名称来读取和修改 Archicad 构件。',
    '<a href="../grasshopper/">The Grasshopper guide</a>': '<a href="../grasshopper/">Grasshopper 指南</a>',

    // Next step
    'Next step': '下一步',
    'Find a script': '查找脚本',
    'Scripts shared by architects, checked and adapted for any office.':
        '建筑师分享的脚本，经过检查并调整为适用于任何事务所。',
    'Browse scripts': '浏览脚本',
    'The command reference': '命令参考',
    'Every Tapir command with its parameters, its response and a Python example.':
        '每个 Tapir 命令及其参数、响应和 Python 示例。',
    'Open the reference': '打开参考',
    'Stuck?': '遇到问题？',
    'Ask on Discord': '在 Discord 上提问',
    'Architects, developers and the maintainers answer there. Or open an issue on GitHub.':
        '建筑师、开发者和维护者会在那里解答。也可以在 GitHub 上提交 issue。',
    'Join Discord': '加入 Discord',

    // The official Python client for Tapir (multiconn_archicad)
    'For bigger scripts, use <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>, Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers. Start with its <a href="https://szamosimate.github.io/multiconn_archicad/getting-started/quickstart/">getting started page</a>: a short script that counts the walls of the open project. The <a href="../tutorials/first-python-script/">first Python script tutorial</a> runs it from the Tapir palette.':
        '对于较大的脚本，请使用 Tapir 的官方 Python 客户端 <a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a>：每个 Tapir 命令和官方命令都有对应的方法，参数在发送前会经过检查，并返回带类型的结果。从它的<a href="https://szamosimate.github.io/multiconn_archicad/getting-started/quickstart/">入门页面</a>开始：一个统计当前打开项目中墙体数量的简短脚本。<a href="../tutorials/first-python-script/">第一个 Python 脚本教程</a>会从 Tapir 面板运行它。'
});
