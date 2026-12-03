/* 中文 (简体): the Docs page (docs/index.html). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad automation docs | Tapir': 'Archicad 自动化文档 | Tapir',
    '<a href="../">Tapir</a> / Docs': '<a href="../">Tapir</a> / 文档',

    // References
    'Tapir commands': 'Tapir 命令',
    'Search by name, filter by the version a command came in, and open any command for its input and output schema and a Python example.':
        '按名称搜索，按命令加入的版本筛选，打开任意命令查看其输入和输出结构定义及 Python 示例。',
    'Open the reference': '打开参考',

    // How it works
    'How it works': '工作原理',
    'How it <em>works.</em>': '<em>工作原理。</em>',
    'Tapir is an Archicad add-on that turns native API functions into a stateless JSON server on port 19723. Anything that can send an HTTP request can drive Archicad.':
        'Tapir 是一个 Archicad 插件，它把原生 API 函数变成端口 19723 上的无状态 JSON 服务器。任何能发送 HTTP 请求的程序都能驱动 Archicad。',
    'Grasshopper, Python scripts and AI tools send JSON over HTTP to the Tapir Add-On, which calls Archicad\'s C++ API on the BIM model.':
        'Grasshopper、Python 脚本和 AI 工具通过 HTTP 向 Tapir 插件发送 JSON，插件再调用 Archicad 的 C++ API 操作 BIM 模型。',
    '<strong>Grasshopper</strong><span>The tapir components</span>': '<strong>Grasshopper</strong><span>tapir 运算器</span>',
    '<strong>Python scripts</strong><span>The palette, or your own</span>': '<strong>Python 脚本</strong><span>面板中的或你自己的</span>',
    '<strong>AI and MCP</strong><span>Assistants and MCP servers</span>': '<strong>AI 与 MCP</strong><span>AI 助手和 MCP 服务器</span>',
    '↓ JSON over HTTP ↓': '↓ 通过 HTTP 传输 JSON ↓',
    '<strong>Tapir Add-On</strong><span>A stateless JSON layer: one command per request</span>':
        '<strong>Tapir 插件</strong><span>无状态的 JSON 层：每个请求一个命令</span>',
    '<strong>Archicad</strong><span>The BIM model and its C++ API</span>': '<strong>Archicad</strong><span>BIM 模型及其 C++ API</span>',

    // Anatomy of a call
    'Anatomy of a call': '一次调用的结构',
    'Every Tapir command is sent the same way; only <code>commandName</code> and <code>addOnCommandParameters</code> change. <a href="../start/#python">Your first Python script</a>':
        '每个 Tapir 命令的发送方式都相同，只有 <code>commandName</code> 和 <code>addOnCommandParameters</code> 不同。<a href="../start/#python">你的第一个 Python 脚本</a>',

    'Get started': '快速开始',

    // The page head, Learn, References, Coverage and limits, Next step
    'The <em>docs.</em>': '<em>文档。</em>',
    'Guides to learn Tapir, references to look things up, and what Tapir covers of the Archicad API.':
        '学习 Tapir 的指南、可供查阅的参考资料，以及 Tapir 覆盖了 Archicad API 的哪些部分。',
    'Learn it <em>step by step.</em>': '<em>循序渐进</em>地学习。',
    'New to Tapir? Each guide goes from installing to a result in Archicad.':
        '刚接触 Tapir？每份指南都从安装开始，一直讲到在 Archicad 中得到结果。',
    'No programming': '无需编程',
    'From download to your first script in about ten minutes.': '从下载到运行第一个脚本，大约十分钟。',
    'Install Tapir': '安装 Tapir',
    'Run your first script': '运行第一个脚本',
    'Connect an AI assistant': '连接 AI 助手',
    'Add more scripts': '添加更多脚本',
    'Write a script of your own': '编写自己的脚本',
    'One task each': '每篇一个任务',
    'A whole task in Archicad, from start to finish, with the script that does it.':
        '在 Archicad 中从头到尾完成一项任务，并附上完成它的脚本。',
    'Export properties to Excel': '将属性导出到 Excel',
    'Connect Grasshopper to Archicad': '将 Grasshopper 连接到 Archicad',
    'Batch rename views': '批量重命名视图',
    'Number doors and windows by room': '按房间为门窗编号',
    'Your first Python script': '你的第一个 Python 脚本',
    'The videos': '视频',
    'Visual scripting': '可视化编程',
    'Read, change and create Archicad elements from Rhino, without writing code.':
        '在 Rhino 中读取、修改和创建 Archicad 元素，无需编写代码。',
    'Install the plugin': '安装插件',
    'One component per Archicad tool': '每个 Archicad 工具一个组件',
    'A first definition: one wall': '第一个定义：一面墙',
    'Every component and its inputs': '每个组件及其输入',
    'Plain words': '日常语言',
    'Let an AI assistant read and change your model, or write a script for you.':
        '让 AI 助手读取和修改你的模型，或为你编写脚本。',
    'Connect Claude, Codex or Antigravity': '连接 Claude、Codex 或 Antigravity',
    'Other AI apps and local models': '其他 AI 应用和本地模型',
    'A first prompt': '第一个提示词',
    'Let an AI write a script': '让 AI 编写脚本',
    'References': '参考资料',
    'Look it <em>up.</em>': '<em>查阅。</em>',
    'When you know what you want to do: the names, the parameters and an example.':
        '当你知道要做什么时：名称、参数和示例。',
    'Elements': '元素',
    'Views, layouts and the Navigator': '视图、布图和导航器',
    'Attributes': '属性设置',
    'Properties': '属性',
    'Classifications': '分类',
    'IFC': 'IFC',
    'All commands': '所有命令',
    'Every component of the plugin with its inputs, outputs and the Tapir commands it calls, and the JSON keys of the tool components.':
        '插件的每个组件及其输入、输出和调用的 Tapir 命令，以及工具组件的 JSON 键。',
    'Python': 'Python',
    'The Python client': 'Python 客户端',
    '<span class="mono">multiconn_archicad</span> is Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers.':
        '<span class="mono">multiconn_archicad</span> 是 Tapir 的官方 Python 客户端：每个 Tapir 命令和官方命令都有对应的方法，参数在发送前经过检查，返回结果带有类型。',
    'Its getting started page': '它的入门页面',
    'Its documentation': '它的文档',
    'On PyPI': 'PyPI 页面',
    'For AI tools': '供 AI 工具使用',
    'Docs for machines': '给机器读的文档',
    'Every command with its schemas and example, in files an AI assistant or a script can read.':
        '每个命令及其 schema 和示例，放在 AI 助手或脚本可以读取的文件中。',
    'Coverage and limits': '覆盖范围与限制',
    'What it <em>covers.</em>': '它<em>覆盖了什么。</em>',
    'Four pages that answer whether Tapir reaches something, each kept up to date from the code.':
        '四个页面回答 Tapir 能否做到某件事，每个页面都根据代码保持最新。',
    'Where to check': '在哪里查看',
    'Your question': '你的问题',
    'Where to look': '查看位置',
    'Can the Archicad API do it at all?': 'Archicad API 能做到吗？',
    '<a href="../limits/">API limits</a>: what people ask for that the Archicad API does not offer, with what to do instead.':
        '<a href="../limits/">API 限制</a>：人们想要但 Archicad API 不提供的功能，以及替代做法。',
    'Does Tapir use this function of the Archicad API?': 'Tapir 使用了 Archicad API 的这个函数吗？',
    '<a href="../api-coverage/">API coverage</a>: every function of the API and whether Tapir uses it, is working on it or skipped it, updated every hour.':
        '<a href="../api-coverage/">API 覆盖率</a>：API 的每个函数，以及 Tapir 是否使用、正在处理或已跳过，每小时更新。',
    'Can a command change this setting of an element?': '有命令能修改元素的这个设置吗？',
    '<a href="../field-coverage/">Field coverage</a>: the settings of each element type, and which a command has a key for.':
        '<a href="../field-coverage/">字段覆盖率</a>：每种元素类型的设置，以及哪些设置在命令中有对应的键。',
    'Is there a Grasshopper component for this command?': '这个命令有 Grasshopper 组件吗？',
    '<a href="../gh-coverage/">Grasshopper coverage</a>: which commands have a component, and which inputs each component still lacks.':
        '<a href="../gh-coverage/">Grasshopper 覆盖率</a>：哪些命令有组件，以及每个组件还缺少哪些输入。',
    'Next step': '下一步',
    'Stuck?': '遇到问题？',
    'Ask on Discord': '在 Discord 上提问',
    'Architects, developers and the maintainers answer there. Or open an issue on GitHub.':
        '建筑师、开发者和维护者会在那里解答。也可以在 GitHub 上提交 issue。',
    'Join Discord': '加入 Discord',
    'Open an issue': '提交 issue',
    'Tapir\'s documentation: guides and tutorials, every JSON command, the Grasshopper components, the Python client, what Tapir covers of the Archicad API, and how a call to Tapir works.':
        'Tapir 文档：指南和教程、每条 JSON 命令、Grasshopper 组件、Python 客户端、Tapir 覆盖的 Archicad API，以及调用 Tapir 的方式。'
});
