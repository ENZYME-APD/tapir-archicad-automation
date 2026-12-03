(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    // The Python page (python/index.html)
    'Archicad Python scripting | Tapir':
        '用 Python 编写 Archicad 脚本 | Tapir',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Python':
        '<a href="../">Tapir</a> / <a href="../docs/">文档</a> / Python',
    'Archicad in <em>Python.</em>':
        '用 <em>Python 操作 Archicad。</em>',
    '<a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> is Tapir\'s official Python client: a method for every Tapir and Archicad command, parameters checked before they are sent, and answers as Python objects. Start with one open project and a short script.':
        '<a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> 是 Tapir 的官方 Python 客户端：每个 Tapir 命令和 Archicad 命令都有对应的方法，参数在发送前会经过检查，结果以 Python 对象返回。从一个打开的项目和一个简短的脚本开始。',
    'Your first <em>script.</em>':
        '你的第一个<em>脚本。</em>',
    'Four steps, from an empty folder to a script you run from Archicad\'s Tapir palette.':
        '四个步骤，从一个空文件夹到一个在 Archicad 的 Tapir 面板中运行的脚本。',
    'Get ready':
        '准备',
    'Install the Tapir Add-On, as <a href="../start/#install">Get started</a> shows, and <a href="https://docs.astral.sh/uv/getting-started/installation/">uv</a>, which runs Python scripts and installs what they need. The Tapir palette offers to install uv the first time it runs a Python script, so you may have it already.':
        '按照<a href="../start/#install">入门</a>中的说明安装 Tapir 插件，并安装 <a href="https://docs.astral.sh/uv/getting-started/installation/">uv</a>，它负责运行 Python 脚本并安装脚本所需的内容。Tapir 面板第一次运行 Python 脚本时会提议安装 uv，所以你可能已经装好了。',
    'Then open a project in Archicad. For this first script, keep only one Archicad open.':
        '然后在 Archicad 中打开一个项目。运行这第一个脚本时，只保持一个 Archicad 打开。',
    'Write the script':
        '编写脚本',
    'Save this as <code>count_walls.py</code> in any folder. The first block tells uv which Python and packages the script needs; the second tells the Tapir palette that the script only reads.':
        '将以下内容另存为任意文件夹中的 <code>count_walls.py</code>。第一个块告诉 uv 脚本需要哪个 Python 和哪些包；第二个块告诉 Tapir 面板该脚本只读取数据。',
    '<code>api</code> is your client: <code>api.tapir</code> holds Tapir\'s commands and <code>api.official</code> Archicad\'s own. <code>get_elements_by_type</code> returns the identifiers of the walls, which <code>len</code> counts. The script changes nothing in the project.':
        '<code>api</code> 是你的客户端：<code>api.tapir</code> 包含 Tapir 的命令，<code>api.official</code> 包含 Archicad 自己的命令。<code>get_elements_by_type</code> 返回墙体的标识符，由 <code>len</code> 计数。该脚本不会修改项目中的任何内容。',
    'Run it':
        '运行',
    'In a terminal, in the script\'s folder. The first run downloads the package; the numbers are your project\'s.':
        '在终端中，进入脚本所在的文件夹运行。第一次运行会下载该包；数字取决于你的项目。',
    'To run it from Archicad, put the file in <code>Documents/Tapir/custom-scripts</code>, open <em>Tapir &gt; Tapir Palette</em>, choose <em>Reload scripts...</em> in its list, then choose the script and run it. The palette tells the script the port of its own Archicad and <code>UnifiedApi()</code> reads it, so the script works on the Archicad you started it from, even with several open.':
        '要从 Archicad 中运行，请把文件放到 <code>Documents/Tapir/custom-scripts</code>，打开 <em>Tapir &gt; Tapir Palette</em>，在其列表中选择 <em>Reload scripts...</em>，然后选择该脚本并运行。面板会把它所属 Archicad 的端口传给脚本，<code>UnifiedApi()</code> 会读取该端口，因此即使打开了多个 Archicad，脚本也会作用于你启动它的那个 Archicad。',
    'Call any command':
        '调用任意命令',
    'Every Tapir command is a method of <code>api.tapir</code>, named in snake_case and grouped by task: <a href="../archicad-addon/#GetSelectedElements"><code>GetSelectedElements</code></a> is <code>api.tapir.element.get_selected_elements()</code>, <a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a> is <code>api.tapir.element_creation.create_walls()</code>. Your editor\'s completion lists the groups, the methods and their parameters, and the <a href="https://szamosimate.github.io/multiconn_archicad/reference/commands/">command catalogue</a> lists them all. Add these lines to the script to print the selection and the project\'s name:':
        '每个 Tapir 命令都是 <code>api.tapir</code> 的一个方法，以 snake_case 命名并按任务分组：<a href="../archicad-addon/#GetSelectedElements"><code>GetSelectedElements</code></a> 对应 <code>api.tapir.element.get_selected_elements()</code>，<a href="../archicad-addon/#CreateWalls"><code>CreateWalls</code></a> 对应 <code>api.tapir.element_creation.create_walls()</code>。编辑器的自动补全会列出各组、方法及其参数，<a href="https://szamosimate.github.io/multiconn_archicad/reference/commands/">命令目录</a>则列出全部命令。在脚本中加入以下几行，即可打印选择集和项目名称：',
    'A command the client does not know yet can still be sent as plain JSON: <code>CoreCommands().post_tapir_command("GetProjectInfo")</code> returns its answer as a dictionary.':
        '客户端尚不认识的命令，也可以作为纯 JSON 发送：<code>CoreCommands().post_tapir_command("GetProjectInfo")</code> 会以字典形式返回结果。',
    'Good to know':
        '须知',
    '<b>Target</b><strong>Which Archicad</strong><span>Without a port, <code>UnifiedApi()</code> uses the first Archicad it finds on ports 19723 to 19743, not the window in front. Give one with <code>UnifiedApi(port=19724)</code>, but not in a script for the palette, which passes its own.</span>':
        '<b>目标</b><strong>哪个 Archicad</strong><span>未指定端口时，<code>UnifiedApi()</code> 使用在端口 19723 到 19743 上找到的第一个 Archicad，而不是最前面的窗口。可以用 <code>UnifiedApi(port=19724)</code> 指定端口，但不要在面板用的脚本中这样做，面板会传入自己的端口。</span>',
    '<b>Errors</b><strong>If it fails</strong><span><code>APIConnectionError</code> means no Archicad answered: open a project, and check the port. If <code>uv</code> is not recognized, install it and open a new terminal.</span>':
        '<b>错误</b><strong>如果失败</strong><span><code>APIConnectionError</code> 表示没有 Archicad 响应：请打开一个项目并检查端口。如果无法识别 <code>uv</code>，请安装它并打开一个新的终端。</span>',
    '<b>Projects</b><strong>Several Archicads</strong><span>To find, choose or switch projects, add multiconn_archicad\'s <a href="https://szamosimate.github.io/multiconn_archicad/connection-management/discovery-and-selection/">connection management</a> when your tool needs it.</span>':
        '<b>项目</b><strong>多个 Archicad</strong><span>如果你的工具需要查找、选择或切换项目，可以加入 multiconn_archicad 的<a href="https://szamosimate.github.io/multiconn_archicad/connection-management/discovery-and-selection/">连接管理</a>。</span>',
    'Next step':
        '下一步',
    'Documentation':
        '文档',
    'The multiconn_archicad docs':
        'multiconn_archicad 文档',
    'Element queries, properties, errors, several projects and whole applications, by the package\'s author.':
        '元素查询、属性、错误、多个项目以及完整的应用程序，由该包的作者编写。',
    'Read the documentation':
        '阅读文档',
    'Tutorial':
        '教程',
    'Without a package':
        '不用任何包',
    'The same start with Tapir\'s own <span class="mono">aclib</span> helper and Python\'s standard library.':
        '用 Tapir 自带的辅助工具 <span class="mono">aclib</span> 和 Python 标准库完成同样的入门。',
    'Read the tutorial':
        '阅读教程',
    'Reference':
        '参考',
    'Every command':
        '每个命令',
    'Each Tapir command with its parameters, its answer and an example.':
        '每个 Tapir 命令及其参数、返回结果和示例。',
    'Open the reference':
        '打开参考',
    'Script Archicad in Python with multiconn_archicad, Tapir\'s official Python client: install it, count the walls of the open project, and run the script from the Tapir palette.':
        '使用 Tapir 的官方 Python 客户端 multiconn_archicad 在 Python 中编写 Archicad 脚本：安装它，统计打开项目中的墙体数量，并从 Tapir 面板运行脚本。'
});
