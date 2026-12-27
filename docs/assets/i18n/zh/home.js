/* 中文 (简体): the home page (index.html and the texts home.js shows). See ../README.md.
   The labels of the floor plan sit in boxes of a fixed width: keep them as short as the English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Tapir – free Archicad add-on: Python scripts, AI and Grasshopper': 'Tapir – 免费的 Archicad 插件：Python 脚本、AI 和 Grasshopper',
    'Tapir is a free, open-source Archicad add-on: hundreds of extra JSON commands, a palette that runs scripts in one click, and a Grasshopper plugin.':
        'Tapir 是一个免费、开源的 Archicad 插件：数百条额外的 JSON 命令、一个一键运行脚本的面板，以及一个 Grasshopper 插件。',

    // The hero
    'Automation for Archicad': 'Archicad 自动化',
    'Archicad, on <em>autopilot.</em>': 'Archicad，<em>自动驾驶。</em>',
    'Number every door along a line. Colour the model by any property. Check a project before it goes out. Tapir adds hundreds of commands to Archicad and a palette that runs scripts in one click, and lets AI assistants such as Claude work in your model.':
        '沿一条线为所有门编号。按任意属性为模型着色。在项目交付前进行检查。Tapir 为 Archicad 增加了数百条命令，以及一个一键运行脚本的面板。它还让 Claude 等 AI 助手在你的模型中工作。',
    'Download the Tapir Installer': '下载 Tapir Installer',
    'Download <span class="os">Windows</span>': '下载 <span class="os">Windows</span>',
    'Download <span class="os">macOS</span>': '下载 <span class="os">macOS</span>',
    '100% free': '100% 免费',
    'Open source (MIT)': '开源 (MIT)',
    'Watch the tutorials': '观看教程',
    'Then run the installer, start Archicad and follow <a href="start/">Get started</a> to your first script, in about ten minutes.':
        '然后运行安装程序，启动 Archicad，按照<a href="start/">快速开始</a>运行你的第一个脚本，大约十分钟。',
    'All downloads': '全部下载',

    // The floor-plan demo (the script names stay English, as in the palette)
    'running…': '运行中…',
    'Ground Floor · 1:100': '首层 · 1:100',
    'Try a built-in script': '试用内置脚本',
    'Script': '脚本',
    'Run': '运行',
    '6 doors numbered D01–D06': '6 扇门已编号 D01–D06',
    '6 zones coloured by area': '6 个区域已按面积着色',
    '3 problems found': '发现 3 个问题',
    '<b>Automatic Numbering Based on Polyline</b> · 6 doors numbered D01–D06':
        '<b>Automatic Numbering Based on Polyline</b> · 6 扇门已编号 D01–D06',
    'A floor plan of six rooms on which a script numbers the doors, colours the rooms by area or marks problems':
        '一张有六个房间的平面图，脚本在上面为门编号、按面积为房间着色或标出问题',
    'Studio · 24 m²': '工作室 · 24 m²',
    'Office · 18 m²': '办公室 · 18 m²',
    'Meeting · 32 m²': '会议室 · 32 m²',
    'WC · 9 m²': '卫生间 · 9 m²',
    'Store · 14 m²': '储藏室 · 14 m²',
    'Kitchen · 28 m²': '厨房 · 28 m²',
    'Corridor': '走廊',
    'Studio': '工作室',
    'Office': '办公室',
    'Meeting': '会议室',
    'WC': '卫生间',
    'Store': '储藏室',
    'Kitchen': '厨房',
    'Zone number used twice': '区域编号重复',
    'Door without an ID': '门缺少 ID',
    'Unclassified object': '对象未分类',
    'Zone area': '区域面积',
    'under 15 m²': '小于 15 m²',
    '15 to 25 m²': '15 至 25 m²',
    'over 25 m²': '大于 25 m²',

    // The figures
    'Tapir in figures': '数字看 Tapir',
    'JSON commands': 'JSON 命令',
    'Archicad versions, <span data-live-value="archicad-range"></span>': 'Archicad 版本，<span data-live-value="archicad-range"></span>',
    'Of the Archicad API': 'Archicad API 覆盖率',
    'Of element settings a command can set': '命令可设置的元素设置',
    'Scripts to install': '可安装的脚本',
    'Weekly': '每周',
    'Yearly|Monthly|Biweekly': '每年|每月|每两周',
    'A new release every Monday': '每周一发布新版本',

    // How it works (the same drawing as on the Docs page)
    'How it works': '工作原理',
    'How it <em>works.</em>': '<em>工作原理。</em>',
    'Tapir is an add-on that runs inside Archicad. Grasshopper, Python scripts and AI assistants send it commands, and it carries them out in the open project.':
        'Tapir 是一个在 Archicad 中运行的插件。Grasshopper、Python 脚本和 AI 助手向它发送命令，它在打开的项目中执行这些命令。',
    'Grasshopper, Python scripts and AI tools send JSON over HTTP to the Tapir Add-On, which calls Archicad\'s C++ API on the BIM model.':
        'Grasshopper、Python 脚本和 AI 工具通过 HTTP 向 Tapir 插件发送 JSON，插件再调用 Archicad 的 C++ API 操作 BIM 模型。',
    '<strong>Grasshopper</strong><span>The tapir components</span>': '<strong>Grasshopper</strong><span>tapir 运算器</span>',
    '<strong>Python scripts</strong><span>The palette, or your own</span>': '<strong>Python 脚本</strong><span>面板中的或你自己的</span>',
    '<strong>AI and MCP</strong><span>Assistants and MCP servers</span>': '<strong>AI 与 MCP</strong><span>AI 助手和 MCP 服务器</span>',
    '↓ JSON over HTTP ↓': '↓ 通过 HTTP 传输 JSON ↓',
    '<strong>Tapir Add-On</strong><span>A stateless JSON layer: one command per request</span>':
        '<strong>Tapir 插件</strong><span>无状态的 JSON 层：每个请求一个命令</span>',
    '<strong>Archicad</strong><span>The BIM model and its C++ API</span>': '<strong>Archicad</strong><span>BIM 模型及其 C++ API</span>',

    // Four ways in
    'Four ways in': '四种入门方式',
    'Start where you <em>already work.</em>': '从你<em>熟悉的地方</em>开始。',
    'Three of the four need no programming. All of them use the same commands.':
        '其中三种无需编程。四者使用相同的命令。',
    'For architects': '面向建筑师',
    'Scripts in the palette': '面板中的脚本',
    'Open the Tapir palette, pick a script and press Run Script. The built-in scripts are there from the start, and more are shared by the community.':
        '打开 Tapir 面板，选择一个脚本，然后点击 Run Script。内置脚本开箱即用，社区还分享了更多脚本。',
    'Browse scripts': '浏览脚本',
    'For everyone': '适合所有人',
    'An AI assistant': 'AI 助手',
    'Connect Claude, Codex, Antigravity or a local model through the Tapir MCP server, then ask in plain words: list the walls, fill in properties, check the model.':
        '通过 Tapir MCP 服务器连接 Claude、Codex、Antigravity 或本地模型，然后用日常语言提问：列出墙体、填写属性、检查模型。',
    'Connect an AI assistant': '连接 AI 助手',
    'For computational designers': '面向参数化设计师',
    'The <span class="mono">tapir</span> package in Rhino\'s Package Manager. Walls, doors, windows and more as components that read and change the model, with the names of Archicad\'s settings dialogs.':
        'Rhino Package Manager 中的 <span class="mono">tapir</span> 包。墙、门、窗等作为读取和修改模型的运算器，使用 Archicad 设置对话框中的名称。',
    'Grasshopper guide': 'Grasshopper 指南',
    'For developers': '面向开发者',
    'Python and the JSON API': 'Python 与 JSON API',
    'Every command answers on port 19723, each with a schema and an example. Python\'s standard library is enough.':
        '每条命令都在 19723 端口响应，并各有一个 schema 和示例。只需 Python 标准库即可。',
    'Command reference': '命令参考',

    // What it does
    'What it does': '它能做什么',
    'Six jobs it <em>already does.</em>': '它<em>已经能做</em>的六项工作。',
    'Five built-in scripts of the Tapir palette and one workflow script, each a short Python file you can read and change.':
        'Tapir 面板的五个内置脚本和一个工作流脚本，每个都是可以阅读和修改的简短 Python 文件。',
    'Built-in script': '内置脚本',
    'Workflow': '工作流',
    'Changes the model': '修改模型',
    'In the palette:': '在面板中：',
    'How to run it': '如何运行',
    'Its code': '源代码',
    'Read only': '只读',
    'Writes files': '写入文件',
    'Number elements along a line': '沿一条线为构件编号',
    'Select a polyline and the doors, zones or objects to number. Each one gets its Element ID in the order the polyline passes it.':
        '选择一条多段线以及要编号的门、区域或对象。每个构件按多段线经过的顺序获得 Element ID。',
    'Colour the model by a property': '按属性为模型着色',
    'Pick a property; every element gets a colour for its value, with a legend of the values and how many elements have each. Number values can be grouped into ranges.':
        '选择一个属性，每个构件按其值获得一种颜色，并附有图例列出各个值及其构件数量。数值可以分组为区间。',
    'Check a project before it goes out': '在交付前检查项目',
    'Lists elements without an ID, zones with the same number, unclassified and duplicate elements, empty stories and unused layers. Export the list to Excel or turn it into Issues.':
        '列出没有 ID 的构件、编号相同的区域、未分类和重复的构件、空楼层以及未使用的图层。可将列表导出到 Excel 或转为 Issues。',
    'Publish on a schedule': '按计划发布',
    'Publishes the chosen Publisher Sets now or on a schedule, every few hours or daily at a set time. It can receive the Teamwork changes and update the drawings first, and logs every run.':
        '立即或按计划发布所选的 Publisher Sets，每隔几小时或每天在固定时间发布。它可以先接收 Teamwork 更改并更新图纸，并记录每次运行。',
    'Tidy up the View Map': '整理 View Map',
    'Finds the views that are neither placed on a layout nor published, and moves the ones you choose into a separate folder that keeps their folder structure.':
        '找出既未放置在布图上也未发布的视图，并把你选择的视图移到一个单独的文件夹中，保留其文件夹结构。',
    'Export the model to OBJ': '将模型导出为 OBJ',
    'Writes the 3D model, or only the selected elements, to a Wavefront OBJ file, one object per element, for Blender and other tools.':
        '将 3D 模型或仅所选构件写入 Wavefront OBJ 文件，每个构件一个对象，供 Blender 等工具使用。',

    // What you can do today
    'What you can do today': '现在就能做的事',
    'What you can do <em>today.</em>': '<em>现在</em>就能做的事。',
    'Twelve kinds of work offices automate with Tapir, from a palette script to a Grasshopper definition. Each leads to its tutorial, script or guide.':
        '事务所用 Tapir 自动化的十二类工作，从面板脚本到 Grasshopper 定义。每一类都链接到相应的教程、脚本或指南。',
    'Property management': '属性管理',
    'Read and update the properties of hundreds of elements in seconds.': '在几秒钟内读取和更新数百个构件的属性。',
    'Geometry generation': '几何生成',
    'Create walls, slabs and beams from Python, with the settings you choose.': '用 Python 创建墙、楼板和梁，并使用你选择的设置。',
    'Quantity take-offs': '工程量统计',
    'Material and element quantities for reports, straight from the model.': '直接从模型中获取用于报告的材料和构件数量。',
    'AI assistants (MCP)': 'AI 助手 (MCP)',
    'Let an AI assistant read and change your model through a Tapir MCP server.': '让 AI 助手通过 Tapir MCP 服务器读取和修改你的模型。',
    'BCF issue tracking': 'BCF 问题跟踪',
    'Create and track issues and exchange them as BCF files from Python.': '用 Python 创建和跟踪问题，并以 BCF 文件交换。',
    'Classification mapping': '分类映射',
    'Classify elements by naming conventions or by rules on their geometry.': '按命名规则或几何规则为构件分类。',
    'Views and layouts': '视图与布图',
    'Script views, sections and the Layout Book.': '用脚本处理视图、剖面和 Layout Book。',
    'Model checking': '模型检查',
    'Find missing values and elements that break the office\'s standards.': '找出缺失的值以及不符合事务所标准的构件。',
    'Office workflows': '事务所工作流',
    'Python scripts made for your office\'s standards, run from the palette.': '为你事务所的标准编写的 Python 脚本，从面板运行。',
    'Grasshopper links': 'Grasshopper 连接',
    'Connect Rhino and Grasshopper definitions to native Archicad elements.': '将 Rhino 和 Grasshopper 定义连接到原生 Archicad 构件。',
    'Element filtering': '构件筛选',
    'Select elements by type, layer, classification or nested properties.': '按类型、图层、分类或嵌套属性选择构件。',
    'Bulk renaming': '批量重命名',
    'Rename views, layouts and Publisher Sets to match the project\'s standards.': '按项目标准重命名视图、布图和 Publisher Sets。',

    // Your first script
    'Your first script': '你的第一个脚本',
    'One file, <em>run from the palette.</em>': '一个文件，<em>从面板运行。</em>',
    'Save this as <code>CountWalls.py</code> in <code>Documents/Tapir/custom-scripts</code>, pick it in the Tapir palette and click <em>Run Script</em>. It uses <code>multiconn_archicad</code>, Tapir\'s official Python client, which the palette installs for you on the first run.':
        '将下面的代码保存为 <code>Documents/Tapir/custom-scripts</code> 中的 <code>CountWalls.py</code>，在 Tapir 面板中选中它并点击 <em>Run Script</em>。它使用 Tapir 的官方 Python 客户端 <code>multiconn_archicad</code>，面板会在第一次运行时为你安装。',
    'No package, or another language? Every command is plain JSON on <code>http://127.0.0.1:19723</code>: <a href="start/#without-packages">Get started</a> shows how.':
        '不想用包，或使用其他语言？每个命令都是发送到 <code>http://127.0.0.1:19723</code> 的普通 JSON：<a href="start/#without-packages">快速开始</a>介绍了具体做法。',
    'Your first Python script, step by step': '一步步编写你的第一个 Python 脚本',

    // More
    'More': '更多',
    'Try it on <em>your project.</em>': '在<em>你的项目</em>上试试。',
    'Ask an AI, run a script or follow a tutorial. Also here: <a href="docs/">the reference</a>, <a href="scripts/share/">sharing your own scripts</a> and <a href="about/">the people who build Tapir</a>.':
        '问 AI、运行脚本或跟着教程做。这里还有：<a href="docs/">参考文档</a>、<a href="scripts/share/">分享你自己的脚本</a>，以及<a href="about/">打造 Tapir 的人</a>。',
    'Ask an AI to do it': '让 AI 来做',
    'Ask in plain words; the AI reads and changes your project through the free Tapir MCP server and asks you before each step. No Collaborate or Max plan needed.':
        '用平常的话提问；AI 通过免费的 Tapir MCP 服务器读取并修改你的项目，每一步之前都会先问你。无需 Collaborate 或 Max 订阅。',
    'Run a ready-made script': '运行现成的脚本',
    'Free scripts shared by architects, each checked to work in any office. Install them from the Script Manager in the Tapir palette.':
        '建筑师分享的免费脚本，每个都经过检查，可在任何事务所使用。在 Tapir 面板的 Script Manager 中安装。',
    'Automate a real task': '自动化一项实际任务',
    'Step by step: export properties to Excel, number doors and windows by zone, rename views, connect Grasshopper.':
        '一步一步：把属性导出到 Excel、按区域为门窗编号、重命名视图、连接 Grasshopper。',
    'See the tutorials': '查看教程',
    'Install Tapir': '安装 Tapir',
    'The installer finds your Archicad versions and adds the Tapir palette. Your first script runs in ten minutes, with no programming.':
        '安装程序会找到你的 Archicad 版本并添加 Tapir 面板。十分钟内运行你的第一个脚本，无需编程。',
    'New here?': '新来的？',

    // Before and after of the six jobs
    'Before': '之前',
    'After': '之后',
    // What to do with each code box
    'Save as CountWalls.py in Documents/Tapir/custom-scripts': '另存为 Documents/Tapir/custom-scripts 中的 CountWalls.py',
    // Links to How Tapir works (dev/), the page for developers
    'Working on Tapir itself? <a href="dev/">How Tapir works</a> follows each of these pieces into its code.':
        '想参与开发 Tapir 本身？<a href="dev/">Tapir 的工作原理</a>会带你从这些部分一直看到它们的代码。',
});
