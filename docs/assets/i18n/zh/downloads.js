/* 中文: the Downloads page (downloads/index.html). See ../README.md.
   File names, the installer's own labels (Install for me) and Windows and Mac stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    "Download Tapir for Archicad | Tapir":
        "下载适用于 Archicad 的 Tapir | Tapir",
    "Download the Tapir Installer for Windows or macOS, and see how often Tapir is downloaded: live, and per day, per file, per Archicad version and per Tapir version.":
        "下载适用于 Windows 或 macOS 的 Tapir Installer，并查看 Tapir 的下载次数：实时统计，以及按天、按文件、按 Archicad 版本和按 Tapir 版本。",
    "<a href=\"../\">Tapir</a> / <a href=\"../community/\">Community</a> / Downloads":
        "<a href=\"../\">Tapir</a> / <a href=\"../community/\">社区</a> / 下载",
    "Download <em>Tapir.</em>":
        "下载 <em>Tapir。</em>",
    "The installer finds every Archicad on your computer and adds Tapir to each. Below it, how often Tapir is downloaded, counted live.":
        "安装程序会找到你电脑上的每个 Archicad，并为每个添加 Tapir。下方是 Tapir 的下载次数，实时统计。",
    "Get Tapir":
        "获取 Tapir",
    "For Windows":
        "Windows 版",
    "Windows 10 or 11. <em>Install for me</em> needs no administrator rights.":
        "Windows 10 或 11。<em>Install for me</em> 不需要管理员权限。",
    "Download for Windows":
        "下载 Windows 版",
    "For macOS":
        "macOS 版",
    "Intel and Apple silicon. Unzip the download and open the app.":
        "支持 Intel 和 Apple 芯片。解压下载的文件并打开应用。",
    "Download for macOS":
        "下载 macOS 版",
    "For Grasshopper":
        "Grasshopper 版",
    "In Rhino, open the Package Manager and search for <strong>tapir</strong>.":
        "在 Rhino 中打开 Package Manager，搜索 <strong>tapir</strong>。",
    "Read the Grasshopper guide":
        "阅读 Grasshopper 指南",
    "Tapir <span data-live-value=\"release\"></span>, for Archicad <span data-live-value=\"archicad-range\"></span>, on Windows and macOS.":
        "Tapir <span data-live-value=\"release\"></span>，适用于 Archicad <span data-live-value=\"archicad-range\"></span>，支持 Windows 和 macOS。",
    "Prefer one Add-On file per Archicad version? Every <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest\">release</a> has them, and <a href=\"../start/#install\">Get started</a> shows how to add one by hand.":
        "想要每个 Archicad 版本单独的 Add-On 文件？每个<a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest\">版本发布</a>都包含它们，<a href=\"../start/#install\">快速开始</a>介绍了如何手动添加。",
    "Show how to install it for a whole office":
        "显示如何为整个事务所安装",
    "The installer also runs without its window, from a script or a deployment tool such as Intune or Jamf. Close Archicad, name only the Archicad versions your office uses, and run it as administrator:":
        "安装程序也可以不显示窗口运行，由脚本或 Intune、Jamf 等部署工具启动。关闭 Archicad，只列出事务所使用的 Archicad 版本，并以管理员身份运行：",
    "Run as administrator in a command prompt":
        "在命令提示符中以管理员身份运行",
    "Run in Terminal after unzipping the installer":
        "解压安装程序后在终端中运行",
    "Installers of releases after 2.2.0 download nothing for an Archicad whose Tapir is up to date; earlier ones download the Add-On every time they run. Fetching the installer counts too, so run it only for a new release: once a day, ask <code>api.github.com/repos/ENZYME-APD/tapir-archicad-automation/releases/latest</code> for its <code>tag_name</code> and compare it with the version you installed. Never fetch the files on a timer to see whether they changed: every fetch counts as a download.":
        "2.2.0 之后版本的安装程序不会为 Tapir 已是最新的 Archicad 下载任何内容；更早的安装程序每次运行都会下载 Add-On。下载安装程序本身也会被计数，因此只在有新版本时运行：每天向 <code>api.github.com/repos/ENZYME-APD/tapir-archicad-automation/releases/latest</code> 查询一次其 <code>tag_name</code>，并与已安装的版本比较。切勿定时下载这些文件来查看是否有变化：每次获取都会被计为一次下载。",
    "Or let a script do it: <a href=\"office/tapir-office-update.ps1\" download=\"\">tapir-office-update.ps1</a> for Windows and <a href=\"office/tapir-office-update.sh\" download=\"\">tapir-office-update.sh</a> for macOS download the installer only when a new release is out, wait while Archicad is open and try a failed install again the next day, so they may run as often as you like. They download a copy of the installer of their own, so the installs they make are counted apart below.":
        "也可以交给脚本完成：适用于 Windows 的 <a href=\"office/tapir-office-update.ps1\" download=\"\">tapir-office-update.ps1</a> 和适用于 macOS 的 <a href=\"office/tapir-office-update.sh\" download=\"\">tapir-office-update.sh</a> 只在有新版本发布时才下载安装程序，在 Archicad 打开期间等待，安装失败则最早于第二天再试，因此可以随意多次运行。它们下载专属的安装程序副本，因此由它们完成的安装会在下方单独计数。",
    "Run as administrator in PowerShell":
        "以管理员身份在 PowerShell 中运行",
    "Run in Terminal":
        "在终端中运行",
    "Every option, and how to let your deployment decide when users update, is in the <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation#installing-for-a-whole-office\">README</a>.":
        "所有选项，以及如何由您的部署决定用户何时更新，请见 <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation#installing-for-a-whole-office\">README</a>。",
    "Downloads in numbers":
        "下载数据",
    "How often it is <em>downloaded.</em>":
        "下载了<em>多少次。</em>",
    "Every file of every release since 2022, as GitHub counts them. A download is not a person: the Add-On's update downloads each new release again, and GitHub counts how often a file was fetched, never by whom.":
        "自 2022 年以来每个版本的每个文件，按 GitHub 的统计。一次下载不等于一个人：Add-On 的更新会再次下载每个新版本，而 GitHub 只统计文件被获取的次数，从不记录是谁。",
    "<strong class=\"callout-label\"><span aria-hidden=\"true\">⚠</span> Since 7 December 2026</strong> Many Mac Add-On files are fetched automatically, around the clock and with hardly any installer downloads, most likely by an office's own script that installs Tapir again and again. From that release on, this page counts a release's Mac Add-On files at most about 2.4 times as often as its Mac installer, as the four releases before it were downloaded, and leaves out the rest; the release page on GitHub still counts every download. If it is your script, see <a href=\"#office\">how to install it for a whole office</a>.":
        "<strong class=\"callout-label\"><span aria-hidden=\"true\">⚠</span> 自 2026 年 12 月 7 日起</strong> 许多 Mac 版 Add-On 文件被自动下载，昼夜不停，几乎没有伴随的安装程序下载，很可能是某个事务所自己的脚本在一次又一次地安装 Tapir。从该版本起，本页对每个版本的 Mac 版 Add-On 文件最多按其 Mac 安装程序下载量的约 2.4 倍计数（与之前四个版本的下载比例相同），其余不计；GitHub 上的发布页面仍计入每一次下载。如果这是您的脚本，请参阅<a href=\"#office\">如何为整个事务所安装</a>。",
    "On Windows, the rest on a Mac":
        "在 Windows 上，其余在 Mac 上",
    "<i class=\"swatch win\"></i>Windows":
        "<i class=\"swatch win\"></i>Windows",
    "<i class=\"swatch mac\"></i>Mac":
        "<i class=\"swatch mac\"></i>Mac",
    "3 months":
        "3 个月",
    "12 months":
        "12 个月",
    "Since 2022":
        "自 2022 年",
    "Downloads a day, on a square-root scale so the quiet months stay visible. GitHub keeps only totals, so before the first daily count a day shows the daily average of the release that was newest then.":
        "每天的下载次数，采用平方根刻度，让下载较少的月份也清晰可见。GitHub 只保存总数，因此在第一次每日统计之前，每天显示当时最新版本的日均下载次数。",
    "Show the releases as a table":
        "以表格显示各版本",
    "Release":
        "版本",
    "Published":
        "发布日期",
    "Downloads":
        "下载次数",
    "Days as the newest":
        "作为最新版本的天数",
    "A day while the newest":
        "作为最新版本时每天",
    "Where they come from":
        "下载来源",
    "Which file is <em>downloaded.</em>":
        "下载的是<em>哪个文件。</em>",
    "GitHub names only the file, so the file tells where a download came from.":
        "GitHub 只记录文件名，所以从文件可以看出下载来自哪里。",
    "By file":
        "按文件",
    "Add-On files":
        "Add-On 文件",
    "One per Archicad version and system. The installer downloads the ones it installs, on a first install and on every update.":
        "每个 Archicad 版本和系统一个。安装程序会下载它要安装的文件，首次安装和每次更新时都会下载。",
    "Tapir Installer":
        "Tapir Installer",
    "From this page, the README and the Add-On's own update, which runs the same installer.":
        "来自本页、README 以及 Add-On 自身的更新，更新运行的是同一个安装程序。",
    "Installers for office scripts":
        "事务所脚本使用的安装程序",
    "Downloaded only by the office update scripts, once per computer and release: the installs they made.":
        "仅由事务所更新脚本下载，每台电脑每个版本一次：即脚本完成的安装次数。",
    "Installers from the release page":
        "版本发布页上的安装程序",
    "The installers with the version in their name, linked only from each release's page.":
        "名称中带版本号的安装程序，只在每个版本的发布页上有链接。",
    "Other files":
        "其他文件",
    "Files of older releases, such as the first Grasshopper plugin.":
        "旧版本的文件，例如最早的 Grasshopper 插件。",
    "By Archicad version":
        "按 Archicad 版本",
    "The Add-On files of every release, Windows and Mac.":
        "所有版本的 Add-On 文件，Windows 和 Mac。",
    "Next step":
        "下一步",
    "Get started":
        "快速开始",
    "Install it and run your first script":
        "安装并运行你的第一个脚本",
    "The guide goes from the installer to a script that changes your project.":
        "指南从安装程序一直讲到一个修改你项目的脚本。",
    "Open the guide":
        "打开指南",
    "{sign}{diff} in {days} days":
        "{days} 天内 {sign}{diff}",
    "{sign}{diff} in 1 day":
        "1 天内 {sign}{diff}",
    "A day for the newest release, {tag}":
        "最新版本 {tag} 每天的下载次数",
    "Releases since {month}":
        "自 {month}以来的版本数",
    "Downloads a day, Windows and Mac stacked, {first} to {last}. The table below lists every release.":
        "每天的下载次数，Windows 和 Mac 堆叠显示，{first} 至 {last}。下方表格列出了每个版本。",
    "Release {tag}, {from} to {to}":
        "版本 {tag}，{from} 至 {to}",
    "{from} to {to}":
        "{from} 至 {to}",
    "Total":
        "合计",
    "Time span":
        "时间范围",
    "Downloads chart. Left and Right arrow keys read the numbers one step at a time, Home and End jump to the first and last, Esc hides them.":
        "下载图表。左右方向键逐步朗读数字，Home 和 End 跳到第一个和最后一个，Esc 隐藏。",
    "Archicad {version}":
        "Archicad {version}",
    "Live from GitHub, read at {time}: {diff} since the count at {since}":
        "来自 GitHub 的实时数据，读取于 {time}：自 {since} 的统计起 {diff}",
    "By Tapir version":
        "按 Tapir 版本",
    "The Windows and Mac files of each release, the newest first.":
        "每个版本的 Windows 和 Mac 文件，最新的在前。",
    "Show all {count} releases":
        "显示全部 {count} 个版本",
    "Show the newest {count}":
        "显示最新的 {count} 个",
    "Reading the download counts…":
        "正在读取下载次数…",
    "The download counts could not be read. Reload the page in a minute.":
        "无法读取下载次数。请在一分钟后重新加载页面。",
    "Live from GitHub, read at {time}":
        "来自 GitHub 的实时数据，读取于 {time}",
    "Without {count} Mac Add-On downloads fetched automatically (see below)":
        "不含 {count} 次自动下载的 Mac 版 Add-On（见下文）",
    // links between the pages (website link map)
    'Installer blocked by an antivirus, or no <em>Tapir</em> menu after installing? <a href="../help/">Troubleshooting</a> has the checks.':
        '安装程序被杀毒软件拦截，或安装后没有 <em>Tapir</em> 菜单？<a href="../help/">故障排除</a>列出了检查步骤。',
    'See what comes next': '看看接下来有什么'
});
