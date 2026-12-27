/* 中文 (简体): the heads, headings and introductions of the reference pages (archicad-addon/, api-coverage/,
   gh-coverage/), which stay mostly English (data-i18n-partial). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    // The command reference (archicad-addon/)
    'Archicad JSON API commands reference | Tapir': 'Archicad JSON API 命令参考 | Tapir',
    'Every JSON command the Tapir add-on adds to Archicad, with its parameters, its response and a Python example, and how to call one from Python.':
        'Tapir 插件为 Archicad 新增的每个 JSON 命令，附带其参数、响应和 Python 示例，以及如何从 Python 调用命令。',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Commands': '<a href="../">Tapir</a> / <a href="../docs/">文档</a> / 命令',
    'Tapir <em>commands.</em>': 'Tapir <em>命令。</em>',
    'The JSON commands the Tapir add-on registers in Archicad, in the <code>TapirCommand</code> namespace, next to Graphisoft\'s official commands. Each command shows its parameters, its response and an example.':
        'Tapir 插件在 Archicad 中注册的 JSON 命令，位于 <code>TapirCommand</code> 命名空间，与 Graphisoft 的官方命令并列。每个命令都列出其参数、响应和一个示例。',
    'New to Tapir? <a href="../start/">Get started</a> shows how to install it and run a first script. Looking for something no command does? <a href="../limits/">What the Archicad API can\'t do</a> lists what Graphisoft\'s API does not offer, with what to do instead.':
        '第一次使用 Tapir？<a href="../start/">快速开始</a>介绍如何安装并运行第一个脚本。想找没有任何命令能做的事？<a href="../limits/">Archicad API 做不到的事</a>列出了 Graphisoft 的 API 没有提供的功能，以及替代办法。',
    'Calling a <em>command.</em>': '调用<em>命令。</em>',
    'Archicad answers JSON commands on <code>http://127.0.0.1:19723</code> while a project is open (the next Archicads opened use 19724, 19725 and so on). A Tapir command is sent through Archicad\'s <code>API.ExecuteAddOnCommand</code> command.':
        '打开项目时，Archicad 在 <code>http://127.0.0.1:19723</code> 上响应 JSON 命令（之后打开的 Archicad 依次使用 19724、19725 等）。Tapir 命令通过 Archicad 的 <code>API.ExecuteAddOnCommand</code> 命令发送。',
    'Python standard library': 'Python 标准库',
    'Graphisoft\'s <a href="https://pypi.org/project/archicad/"><code>archicad</code> package</a>':
        'Graphisoft 的 <a href="https://pypi.org/project/archicad/"><code>archicad</code> 包</a>',
    'The examples of the commands below use <code>aclib</code>, the small helper in <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Examples">archicad-addon/Examples</a> that sends commands the same way as the standard-library script.':
        '下面各命令的示例使用 <code>aclib</code>，即 <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Examples">archicad-addon/Examples</a> 中的小型辅助模块，它发送命令的方式与使用标准库的脚本相同。',
    'All <em>commands.</em>': '全部<em>命令。</em>',

    // The two coverage pages
    'Coverage at a <em>glance.</em>': '覆盖情况<em>一览。</em>',
    'By group': '按分组',
    'The whole <em>checklist.</em>': '完整<em>清单。</em>',

    // The Archicad API coverage (api-coverage/)
    'Archicad API coverage checklist | Tapir': 'Archicad API 覆盖率清单 | Tapir',
    'Which parts of Graphisoft\'s Archicad API the Tapir add-on uses, item by item, kept up to date from every issue, pull request and push to the repository.':
        'Tapir 插件使用了 Graphisoft 的 Archicad API 的哪些部分，逐项列出，并随仓库的每个 issue、pull request 和 push 保持更新。',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / API coverage': '<a href="../">Tapir</a> / <a href="../docs/">文档</a> / API 覆盖率',
    'Archicad API <em>coverage.</em>': 'Archicad API <em>覆盖率。</em>',
    'What Tapir covers of Graphisoft\'s Archicad API, item by item.': 'Tapir 覆盖了 Graphisoft 的 Archicad API 的哪些内容，逐项列出。',
    'Which parts of the Archicad API (<span id="archicad-range">every supported Archicad version</span>: C functions with their older names and command ids, and the C++ API) the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> uses, updated several times a day and on every release. See also the <a href="../archicad-addon/">command reference</a>.':
        '<a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir 插件</a>使用了 Archicad API（<span id="archicad-range">每个受支持的 Archicad 版本</span>：C 函数及其旧名称和命令 ID，以及 C++ API）的哪些部分。每天更新数次，每次发布时也会更新。另请参阅<a href="../archicad-addon/">命令参考</a>。',
    'By part of the API': '按 API 部分',

    // The Grasshopper coverage (gh-coverage/)
    'Grasshopper coverage of the Tapir commands | Tapir': 'Tapir 命令的 Grasshopper 覆盖率 | Tapir',
    'Which Tapir commands for Archicad the components of the Tapir Grasshopper plugin call, and whether they cover each command\'s parameters or still miss some.':
        'Tapir Grasshopper 插件的运算器调用了哪些用于 Archicad 的 Tapir 命令，以及它们是覆盖了每个命令的参数，还是仍缺少一些。',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Grasshopper coverage': '<a href="../">Tapir</a> / <a href="../docs/">文档</a> / Grasshopper 覆盖率',
    'Grasshopper <em>coverage.</em>': 'Grasshopper <em>覆盖率。</em>',
    'Which Tapir commands the Grasshopper components call, and the parameters they still miss.':
        'Grasshopper 运算器调用了哪些 Tapir 命令，以及它们还缺少哪些参数。',
    'Which JSON commands of the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> a component of the Tapir Grasshopper plugin calls, and whether its components cover the command\'s parameters, updated several times a day and on every release. This is a static check of the plugin\'s code: it shows which parameters the components name, not that each one works. See also the <a href="../archicad-addon/">command reference</a> and the <a href="../api-coverage/">Archicad API coverage</a>.':
        'Tapir Grasshopper 插件的运算器调用了 <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir 插件</a>的哪些 JSON 命令，以及这些运算器是否覆盖了命令的参数。每天更新数次，每次发布时也会更新。这是对插件代码的静态检查：它显示运算器写出了哪些参数，而不保证每个参数都能正常工作。另请参阅<a href="../archicad-addon/">命令参考</a>和 <a href="../api-coverage/">Archicad API 覆盖率</a>。',
    'Parameters of the used commands': '已使用命令的参数',

    // The field coverage (field-coverage/), and its block on the API coverage page
    'Field coverage of the Archicad element types | Tapir':
        'Archicad 元素类型的字段覆盖率 | Tapir',
    'Which settings of every Archicad element type a Tapir command has a key of its own for, and which a script can reach only through GetElementFields and SetElementFields.':
        '每种 Archicad 元素类型的哪些设置在 Tapir 命令中有专门的键，哪些只能由脚本通过 GetElementFields 和 SetElementFields 访问。',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Field coverage':
        '<a href="../">Tapir</a> / <a href="../docs/">文档</a> / 字段覆盖率',
    'Field <em>coverage.</em>':
        '字段<em>覆盖率。</em>',
    'Which settings of each Archicad element type a Tapir command has a key for, and which a script reaches only through the generic field commands.':
        '每种 Archicad 元素类型的哪些设置在 Tapir 命令中有对应的键，哪些只能由脚本通过通用字段命令访问。',
    'Every field of every element type of the Archicad API (<code>API_WallType.thickness</code>, <code>API_RoofType.shellBase.topMat</code>, …), and whether code of the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> writes or reads it by name, so that a command most likely has a key of its own for it. The rest a script reaches only through <a href="../archicad-addon/#GetElementFields"><code>GetElementFields</code></a> and <a href="../archicad-addon/#SetElementFields"><code>SetElementFields</code></a>, on Archicad 29 and 30. This is a static estimate from the code, updated with every push to main, not a test: "key, written" means some code writes the field by name, not that the command applies the value. A command can still answer success and leave the value as it was (#3054), so 100 % here means "has a key", not "takes effect". The <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Test/FieldAudit">field round trip audit</a> measures that in a running Archicad. See also the <a href="../archicad-addon/">command reference</a> and the <a href="../api-coverage/">Archicad API coverage</a>.':
        'Archicad API 每种元素类型的每个字段（<code>API_WallType.thickness</code>, <code>API_RoofType.shellBase.topMat</code>, …），以及 <a href="https://github.com/ENZYME-APD/tapir-archicad-automation">Tapir Add-On</a> 的代码是否按名称写入或读取它，即某个命令很可能有专门的键。其余字段只能由脚本通过 <a href="../archicad-addon/#GetElementFields"><code>GetElementFields</code></a> 和 <a href="../archicad-addon/#SetElementFields"><code>SetElementFields</code></a> 访问，适用于 Archicad 29 和 30。这是根据代码做的静态估计，每次推送到 main 时更新，并非测试：“key, written”表示有代码按名称写入该字段，并不表示命令会应用该值。命令仍可能返回成功却保持原值不变（#3054），因此这里的 100 % 表示“有键”，而不是“生效”。<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/tree/main/archicad-addon/Test/FieldAudit">字段往返审计</a>会在运行中的 Archicad 里测量这一点。另见<a href="../archicad-addon/">命令参考</a>和 <a href="../api-coverage/">Archicad API 覆盖率</a>。',
    'By element type':
        '按元素类型',
    'Element settings':
        '元素设置',
    'A call such as <code>ACAPI_Element_Change</code> counts as one used item above, though a command may write only some of an element\'s settings with it. The <a href="../field-coverage/">field coverage</a> lists every setting of every element type, and whether a command has a key of its own for it.':
        '像 <code>ACAPI_Element_Change</code> 这样的调用在上面算作一个已使用的项目，但命令可能只用它写入元素的部分设置。<a href="../field-coverage/">字段覆盖率</a>列出了每种元素类型的每项设置，以及命令是否有专门的键。',
    // Links to How Tapir works (dev/), the page for developers
    'Want to add a command yourself? <a href="../dev/#add">How Tapir works</a> shows where the add-on\'s code lives and what a new command needs.':
        '想自己添加命令？<a href="../dev/#add">Tapir 的工作原理</a>介绍了插件的代码在哪里，以及新命令需要什么。',
    'An item no command uses yet is work you can take on: <a href="../dev/#add">How Tapir works</a> shows where the add-on\'s code lives and how a command is added.':
        '还没有命令使用的条目，正是你可以接手的工作：<a href="../dev/#add">Tapir 的工作原理</a>介绍了插件的代码在哪里，以及如何添加命令。',
    'A field without a key of its own is work you can take on: <a href="../dev/#find-addon">How Tapir works</a> shows where the add-on\'s code lives and how to build it.':
        '还没有专属键的字段，正是你可以接手的工作：<a href="../dev/#find-addon">Tapir 的工作原理</a>介绍了插件的代码在哪里，以及如何构建它。',
    'A command without a component is work you can take on: <a href="../dev/#find-grasshopper">How Tapir works</a> shows where the plugin\'s code lives.':
        '还没有组件的命令，正是你可以接手的工作：<a href="../dev/#find-grasshopper">Tapir 的工作原理</a>介绍了 Grasshopper 插件的代码在哪里。',
});
