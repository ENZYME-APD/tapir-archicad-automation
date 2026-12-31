/* 中文 (简体): the Community page (community/index.html, with the texts community/community.js reads
   from it). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad automation community | Tapir': 'Archicad 自动化社区 | Tapir',
    'Ask on Discord, report a bug, test a fix in your Archicad: how Tapir\'s community and its bots turn a report into a release, and how the project grew.':
        '在 Discord 上提问、报告 bug、在你的 Archicad 中测试修复：Tapir 的社区和它的机器人如何把一份报告变成一次发布，以及这个项目如何成长。',
    '<a href="../">Tapir</a> / Community': '<a href="../">Tapir</a> / 社区',
    'Ask. Report. <em>Test.</em>': '提问。报告。<em>测试。</em>',
    'Architects, developers and the maintainers in one place. Bugs and ideas become fixes that someone with your Archicad version tests before they ship.':
        '建筑师、开发者和维护者聚在一起。bug 和想法会变成修复，并在发布前由使用与你相同 Archicad 版本的人测试。',

    // Where to find us
    'Where to find us': '在哪里找到我们',
    'Ask anything': '有问必答',
    'Architects, developers and the maintainers, in one server. Show what you made and talk with the people who build Tapir.':
        '建筑师、开发者和维护者都在同一个服务器里。展示你的作品，和开发 Tapir 的人交流。',
    'Join Discord': '加入 Discord',
    'Learn the API': '学习 API',
    'A video series from the first command to full workflows.': '一套视频教程，从第一个命令讲到完整的工作流程。',
    'Watch the tutorials': '观看教程',
    'AI assistants': 'AI 助手',
    'Talk to your model': '和你的模型对话',
    'MCP servers let Claude and other assistants read and change a project through Tapir.':
        'MCP 服务器让 Claude 和其他助手通过 Tapir 读取和修改项目。',

    // How the bots work
    'From report to release': '从报告到发布',
    'How the bots <em>work.</em>': '机器人如何<em>工作。</em>',
    'Most fixes are written by bots and checked by people. The maintainers set the rules and can stop any change; you decide whether a fix works in your Archicad.':
        '大多数修复由机器人编写、由人检查。维护者制定规则，并且可以叫停任何改动；修复在你的 Archicad 中是否有效，由你来判断。',
    '<b aria-hidden="true">1</b><strong>Post it</strong><span>Describe the bug or idea on Discord or GitHub. A GitHub account is not needed on Discord.</span>':
        '<b aria-hidden="true">1</b><strong>发帖</strong><span>在 Discord 或 GitHub 上描述 bug 或想法。在 Discord 上不需要 GitHub 账号。</span>',
    '<b aria-hidden="true">2</b><strong>An issue</strong><span>Every half hour, Discord posts that read like a bug report or a feature request become GitHub issues, and the bot replies with the link.</span>':
        '<b aria-hidden="true">2</b><strong>一个 issue</strong><span>每半小时，看起来像 bug 报告或功能请求的 Discord 帖子会变成 GitHub issue，机器人会回复链接。</span>',
    '<b aria-hidden="true">3</b><strong>A draft fix</strong><span>The issue bot answers, asks for what it is missing, or writes the fix and opens a pull request. It is built for every Archicad version and reviewed.</span>':
        '<b aria-hidden="true">3</b><strong>修复草案</strong><span>issue 机器人会回答、询问缺少的信息，或者编写修复并创建 pull request。它会为每个 Archicad 版本构建并经过审查。</span>',
    '<b aria-hidden="true">5</b><strong>Released</strong><span>Green and reviewed, it is merged three days later unless a maintainer stops it, and ships in Monday\'s <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases">release</a>.</span>':
        '<b aria-hidden="true">5</b><strong>发布</strong><span>构建通过并经过审查后，除非维护者叫停，它会在三天后合并，并随周一的<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases">版本</a>发布。</span>',

    // Report and test
    'Report and test': '报告与测试',
    'Report': '报告',
    'How to report a bug': '如何报告 bug',
    'Post it on Discord or open an issue on GitHub; both reach the same place. A report that can be fixed in one go says:':
        '在 Discord 上发帖，或在 GitHub 上创建 issue，两者会汇集到同一个地方。一份能一次修好的报告会写明：',
    'your Archicad version and build, and its language (for example 29.0.0 (3100) INT);':
        '你的 Archicad 版本、构建号及语言（例如 29.0.0 (3100) INT）；',
    'your Tapir version (the <em>About Tapir</em> dialog shows it);':
        '你的 Tapir 版本（<em>About Tapir</em> 对话框中可以看到）；',
    'what you did: the script or Grasshopper definition, or the command and the JSON you sent;':
        '你做了什么：脚本或 Grasshopper 定义，或者你发送的命令和 JSON；',
    'what you expected and what happened instead, with the error message;':
        '你预期的结果和实际发生的情况，附上错误信息；',
    'whether the project is a Teamwork project, and which libraries are loaded, when it matters.':
        '在相关时，说明项目是否为 Teamwork 项目，以及加载了哪些库。',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Public</strong> Issues and Discord channels are public. Leave out client names, project names and file paths you don\'t want to share.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> 公开</strong> issue 和 Discord 频道都是公开的。请不要写入你不想公开的客户名称、项目名称和文件路径。',
    'Open an issue on GitHub': '在 GitHub 上创建 issue',
    'Post on Discord': '在 Discord 上发帖',
    'Test': '测试',
    'How to test a fix': '如何测试修复',
    'A fix is only known to work once someone has run it in Archicad. The bots can build Tapir but cannot run Archicad, so your test is what matters most.':
        '只有在有人于 Archicad 中运行过之后，才能确定修复有效。机器人可以构建 Tapir，却无法运行 Archicad，所以你的测试最为重要。',
    'Open the pull request linked from your issue. A comment on it lists the downloads, one per Archicad version and platform. Downloading needs a GitHub login.':
        '打开你的 issue 中链接的 pull request。其中一条评论列出了下载文件，每个 Archicad 版本和平台各一个。下载需要登录 GitHub。',
    'Unzip the download for your Archicad version. On macOS it holds another zip with the <code>.bundle</code>.':
        '解压与你的 Archicad 版本对应的下载文件。在 macOS 上，里面还有一个包含 <code>.bundle</code> 的 zip。',
    'In Archicad, open <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, remove or disable the installed Tapir, then <em>Add</em> the <code>.apx</code> (Windows) or <code>.bundle</code> (macOS) and click OK.':
        '在 Archicad 中打开 <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>，移除或停用已安装的 Tapir，然后用 <em>Add</em> 添加 <code>.apx</code>（Windows）或 <code>.bundle</code>（macOS），并点击 OK。',
    'Do what went wrong before, in a copy of your project.':
        '在项目的副本中，重复之前出错的操作。',
    'Say on the pull request whether it works and fixes your case. Afterwards, put your installed Tapir back the same way.':
        '在 pull request 上说明它是否有效、是否解决了你的问题。之后，用同样的方法恢复你原来安装的 Tapir。',

    // Momentum (community.js fills in the numbers)
    '{sign}{diff} in {days} days': '{days} 天内 {sign}{diff}',
    'Momentum': '动态',
    'Commits': '提交',
    'Discord messages': 'Discord 消息',
    'Discord members <span class="change"></span>': 'Discord 成员 <span class="change"></span>',
    'People taking part, last 12 months': '参与人数（最近 12 个月）',
    'Top contributors': '主要贡献者',
    'Counted: commits (co-authors included), issues they reported that a merged fix closed, and pull requests they tested in Archicad (passed or failed). Tap a name to see what their work brought to Tapir. Much of Tapir is written with AI assistants, and each profile says how much of a person\'s work one wrote.':
        '统计内容：提交（包括共同作者）、本人报告并由已合并的修复关闭的 issue，以及本人在 Archicad 中测试过的 pull request（无论通过与否）。点按姓名，查看其工作为 Tapir 带来了什么。Tapir 的很大一部分是借助 AI 助手编写的，每份档案都会说明一个人的工作中有多少由 AI 助手编写。',
    '{count} commit': '{count} 次提交',
    '{count} commits': '{count} 次提交',
    '{count} report': '{count} 次报告',
    '{count} reports': '{count} 次报告',
    '{count} test': '{count} 次测试',
    '{count} tests': '{count} 次测试',
    'Contributing since {month}': '自 {month} 起参与贡献',
    'Maintainer': '维护者',
    'Contributor': '贡献者',
    'Member': '成员',
    'Maintainer: reviews and merges changes': '维护者：审核并合并改动',
    'Contributor: work merged into Tapir': '贡献者：其工作已合并到 Tapir',
    'Member: reports problems and tests changes': '成员：报告问题并测试改动',
    'Maintainer since {month}.': '自 {month} 起担任维护者。',
    'GitHub profile': 'GitHub 主页',
    'Their pull requests': '其 pull request',
    'Support on GitHub Sponsors': '在 GitHub Sponsors 上支持',
    'Support the people behind Tapir': '支持 Tapir 背后的人',
    'Tapir is free and open source. These contributors and script authors take support on GitHub Sponsors: it goes to them directly, not to the project.':
        'Tapir 免费且开源。以下贡献者和脚本作者在 GitHub Sponsors 上接受支持：款项直接给他们本人，而不是给项目。',
    'shipped in {count} release': '已随 {count} 个版本发布',
    'shipped in {count} releases': '已随 {count} 个版本发布',
    'Added {count} Archicad automation command, covering {areas}.': '添加了 {count} 个 Archicad 自动化命令，涵盖{areas}。',
    'Added {count} Archicad automation commands, covering {areas}.': '添加了 {count} 个 Archicad 自动化命令，涵盖{areas}。',
    'Added {count} Archicad automation command.': '添加了 {count} 个 Archicad 自动化命令。',
    'Added {count} Archicad automation commands.': '添加了 {count} 个 Archicad 自动化命令。',
    'Asked for {count} Archicad automation command, covering {areas}, which Tapir\'s issue bot then built.': '提出了 {count} 个涵盖{areas}的 Archicad 自动化命令，随后由 Tapir 的 issue 机器人编写。',
    'Asked for {count} Archicad automation commands, covering {areas}, which Tapir\'s issue bot then built.': '提出了 {count} 个涵盖{areas}的 Archicad 自动化命令，随后由 Tapir 的 issue 机器人编写。',
    'Asked for {count} Archicad automation command, which Tapir\'s issue bot then built.': '提出了 {count} 个 Archicad 自动化命令，随后由 Tapir 的 issue 机器人编写。',
    'Asked for {count} Archicad automation commands, which Tapir\'s issue bot then built.': '提出了 {count} 个 Archicad 自动化命令，随后由 Tapir 的 issue 机器人编写。',
    'Added {count} Grasshopper component, so designers can drive Archicad from Rhino without code.': '添加了 {count} 个 Grasshopper 组件，让设计师无需代码即可从 Rhino 驱动 Archicad。',
    'Added {count} Grasshopper components, so designers can drive Archicad from Rhino without code.': '添加了 {count} 个 Grasshopper 组件，让设计师无需代码即可从 Rhino 驱动 Archicad。',
    'Asked for {count} Grasshopper component, which the issue bot then built.': '提出了 {count} 个 Grasshopper 组件，随后由 issue 机器人编写。',
    'Asked for {count} Grasshopper components, which the issue bot then built.': '提出了 {count} 个 Grasshopper 组件，随后由 issue 机器人编写。',
    'Shared the automation script {names} with every Tapir user.': '与所有 Tapir 用户分享了自动化脚本 {names}。',
    'Shared {count} automation scripts with every Tapir user: {names}.': '与所有 Tapir 用户分享了 {count} 个自动化脚本：{names}。',
    '{count} more': '另外 {count} 个',
    'Tested {count} change in their own Archicad before it was released.': '在自己的 Archicad 中测试了 {count} 项改动，然后才发布。',
    'Tested {count} changes in their own Archicad before they were released.': '在自己的 Archicad 中测试了 {count} 项改动，然后才发布。',
    'Raised {count} issue that a merged change then resolved.': '提出了 {count} 个 issue，随后由已合并的改动解决。',
    'Raised {count} issues that merged changes then resolved.': '提出了 {count} 个 issue，随后由已合并的改动解决。',
    'Opened {count} pull request that was merged into Tapir.': '提交了 {count} 个已合并到 Tapir 的 pull request。',
    'Opened {count} pull requests that were merged into Tapir.': '提交了 {count} 个已合并到 Tapir 的 pull request。',
    'Largest pull requests': '规模最大的 pull request',
    '{percent}% of their commits were written with an AI assistant such as Claude Code.': '其提交中有 {percent}% 是借助 Claude Code 等 AI 助手编写的。',
    'Release highlight: {text}': '版本亮点：{text}',
    'Worked on': '参与的部分',
    'Archicad and the add-on': 'Archicad 与插件',
    'projects': '项目',
    'custom data': '自定义数据',
    'elements': '元素',
    'groups': '组',
    'favorites': '收藏夹',
    'properties': '属性',
    'classifications': '分类',
    'attributes': '属性设置',
    'library parts': '库部件',
    'views, layouts and the Navigator': '视图、布图与导航器',
    'graphic overrides': '图形覆盖',
    'issues and BCF': 'issue 与 BCF',
    'revisions': '修订',
    'design options': '设计选项',
    'keynotes': '关键注释',
    'project data': '项目数据',
    'structural analysis': '结构分析',
    'solid element operations': '实体构件操作',
    'script dialogs': '脚本对话框',
    'developer tools': '开发者工具',
    'Archicad Add-On': 'Archicad 插件',
    'Grasshopper plugin': 'Grasshopper 插件',
    'Scripts': '脚本',
    'Installer': '安装程序',
    'Tests in Archicad': 'Archicad 中的测试',
    'Build and bots': '构建与机器人',
    'Website': '网站',

    // Growth
    'Commits, issues and pull requests, and Discord messages per month, stacked, with the number of Discord members as a line, {first} to {last}. The table below lists every number.':
        '每月的提交、issue 和 pull request 以及 Discord 消息（堆叠显示），Discord 成员数以折线表示，{first} 至 {last}。下方表格列出了所有数字。',
    'Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec': '1月 2月 3月 4月 5月 6月 7月 8月 9月 10月 11月 12月',
    '{month} {year}': '{year}年{month}',
    'Growth': '增长',
    'Total': '合计',
    'Growth chart. Left and Right arrow keys read the numbers month by month, Home and End jump to the first and last month, Esc hides them.':
        '增长图。左右方向键逐月读出数字，Home 和 End 跳到第一个月和最后一个月，Esc 隐藏数字。',
    'Growth since <em>2022.</em>': '自 <em>2022</em> 年以来的增长。',
    'Everything that happens around Tapir each month, from the first commit at Enzyme to today. Only numbers are collected, never the text of a message.':
        '每个月围绕 Tapir 发生的一切，从在 Enzyme 的第一次提交到今天。只统计数字，从不收集消息的内容。',
    '<i class="swatch layer-commits"></i>Commits': '<i class="swatch layer-commits"></i>提交',
    '<i class="swatch layer-github"></i>Issues and pull requests': '<i class="swatch layer-github"></i>issue 和 pull request',
    '<i class="swatch layer-discordMessages"></i>Discord messages': '<i class="swatch layer-discordMessages"></i>Discord 消息',
    '<i class="swatch swatch-line"></i>Discord members, right scale': '<i class="swatch swatch-line"></i>Discord 成员（右侧刻度）',
    'Per month, stacked, on a square-root scale so the early years stay visible. Commits by people, without merges and bots; Discord messages include threads and forum posts. Discord members are the people in the server at the end of each month, counted by when they joined; people who later left are not included.':
        '按月堆叠，采用平方根刻度，让早年的数据也清晰可见。提交只计人的提交，不含合并提交和机器人；Discord 消息包括子区和论坛帖子。Discord 成员是每月月底服务器中的人数，按加入时间统计；之后离开的人不计在内。',
    'Show the numbers as a table': '以表格显示数字',
    'Month': '月份',
    'Issues opened': '新建 issue',
    'Pull requests merged': '已合并的 pull request',
    'Discord members': 'Discord 成员',

    // Help build it
    'Help build it': '一起参与',
    'Made a script your office uses? Share it, and any office can install it from the palette.':
        '写了一个你的事务所在用的脚本？分享出来，任何事务所都能从面板中安装它。',
    'How to share': '如何分享',
    'Ask for a feature': '请求新功能',
    'How features are requested, and what is being asked for now.': '如何请求功能，以及目前大家在请求什么。',
    'See the roadmap': '查看路线图',
    'Code': '代码',
    'Write a command': '编写命令',
    'Get involved': '参与进来',
    'We\'re building a motivated, diverse community around Archicad automation.':
        '我们正在围绕 Archicad 自动化建设一个积极而多元的社区。',
    'Say hello on Discord, and tell us what you automate in Archicad.':
        '来 Discord 打个招呼，告诉我们你在 Archicad 中自动化了什么。',
    'Join the Discord': '加入 Discord',

    // On the map (user-map.js)
    "On the map": "地图",
    "Where Tapir is <em>used.</em>": "Tapir 在哪里<em>被使用。</em>",
    "The towns people named on Discord, counted per town: never a name or a message. Type <code>/where</code> and your town in any Discord channel to put it on the map.": "大家在 Discord 上提到的城市，按城市计数：从不记录姓名或消息内容。在任意 Discord 频道输入 <code>/where</code> 和你的城市，把它放上地图。",
    "People on the map": "地图上的人数",
    "Countries": "国家",
    "Towns": "城市",
    "Continents": "大洲",
    "A dot per town, larger where more people are. Land: Natural Earth.": "每个城市一个点，人越多点越大。陆地数据：Natural Earth。",
    "Add your town on Discord": "在 Discord 上添加你的城市",
    "Show the countries": "显示国家",
    "Hide the countries": "隐藏国家",
    "{place}, {country}: {count} person": "{place}，{country}：{count} 人",
    "{place}, {country}: {count} people": "{place}，{country}：{count} 人",
    "{count} person": "{count} 人",
    "{count} people": "{count} 人",
    "World map of where people use Tapir: {people} people in {countries} countries. The list below names every country.": "Tapir 用户分布世界地图：{countries} 个国家的 {people} 人。下方列表列出了每个国家。",

    // The community test runner, easier to find
    '<b aria-hidden="true">4</b><strong>You test</strong><span>A comment on the pull request links the built add-on and asks the person who reported it to try it. Testers\' <a href="../test/">community test runners</a> try it in Archicad too, and post the result.</span>':
        '<b aria-hidden="true">4</b><strong>你来测试</strong><span>pull request 上的一条评论会给出构建好的插件的链接，并请报告问题的人试用。测试者的 <a href="../test/">community test runners</a> 也会在 Archicad 中试用它，并发布结果。</span>',
    'Testing often? The <a href="../test/">community test runner</a> tests open pull requests on your own Archicad while it is closed, leaves your Tapir in place and posts the result. It runs on Windows and macOS and needs Python and a GitHub account.':
        '经常测试？<a href="../test/">community test runner</a> 会在你的 Archicad 关闭时，用它测试未合并的 pull request，不动你安装的 Tapir，并发布结果。它在 Windows 和 macOS 上运行，需要 Python 和 GitHub 账号。',
    'Test on your computer': '在你的电脑上测试',
    'Lend your Archicad while you are away from it: the test runner tries new fixes in it and posts what it finds.':
        '在你不用 Archicad 时把它借出来：test runner 会在其中试用新的修复，并发布结果。',
    'Set up the runner': '设置 runner',
    // Drawings
    'The About Tapir dialog':
        'About Tapir 对话框',
    '<strong>Tapir &gt; About Tapir...</strong> shows the version to put in the report.':
        '<strong>Tapir &gt; About Tapir...</strong> 会显示报告中要写的版本。',
    'The comment with the downloads':
        '带下载的评论',
    '<strong>The comment with the downloads.</strong> Pick the one for your Archicad version and system, here Archicad 29 on Windows.':
        '<strong>带下载的评论。</strong>选择与你的 Archicad 版本和系统对应的那个，这里是 Windows 上的 Archicad 29。',
    // links between the pages (website link map)
    'The project': '项目',
    'Coming next': '即将推出',
    'What ships on Monday, what people are asking for, and how to ask for a feature.':
        '周一发布什么、大家在提哪些需求，以及如何提出新功能。',
    'Every download': '所有下载',
    'The installers, and how often each release, file and Archicad version is downloaded.':
        '安装程序，以及每个版本、每个文件和每个 Archicad 版本的下载次数。',
    'See the downloads': '查看下载',
    'Where Tapir came from': 'Tapir 的由来',
    'Why it exists, how it started, the people behind it and how to support it.':
        '为何存在、如何起步、背后的人，以及如何支持它。',
    'Read the story': '阅读由来',
    // Links to How Tapir works (dev/), the page for developers
    'The add-on is C++ on the Archicad API. How Tapir works shows where its code lives, how to build it and how to add a command.':
        '这个插件是基于 Archicad API 的 C++ 代码。Tapir 的工作原理介绍了代码在哪里、如何构建以及如何添加命令。',
    'For developers':
        '面向开发者',
});
