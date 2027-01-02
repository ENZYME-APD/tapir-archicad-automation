/* 中文 (简体): the Troubleshooting page (help/index.html). See ../README.md.
   The menu, palette and button names of Archicad and Tapir stay English, as the add-on shows them. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Tapir not working in Archicad? Fix it here | Tapir': 'Tapir 在 Archicad 中无法使用？在这里解决 | Tapir',
    'What to do when Tapir does not load in Archicad, its menu is missing, an antivirus blocks the installer or an update does not finish, and what to send when you ask for help.':
        '当 Tapir 在 Archicad 中无法加载、菜单缺失、杀毒软件拦截安装程序或更新未完成时该怎么做，以及寻求帮助时要提供哪些信息。',
    '<a href="../">Tapir</a> / <a href="../start/">Get started</a> / Troubleshooting':
        '<a href="../">Tapir</a> / <a href="../start/">快速开始</a> / 故障排除',
    'Fix a <em>problem.</em>': '解决<em>问题。</em>',
    'Tapir does not show up in Archicad, the installer is blocked, or an update did not finish? Pick what you see, follow the checks in order, and you are most likely done in a few minutes.':
        'Tapir 没有出现在 Archicad 中、安装程序被拦截，或更新没有完成？选择你看到的情况，按顺序完成检查，多数情况下几分钟就能解决。',
    'What do you see?': '你看到的是什么情况？',

    // The four cards
    'Archicad': 'Archicad',
    'No Tapir menu': '没有 Tapir 菜单',
    'Archicad starts, but there is no <em>Tapir</em> menu and no palette.':
        'Archicad 能启动，但没有 <em>Tapir</em> 菜单，也没有面板。',
    'See the checks': '查看检查步骤',
    'Add-On Manager': 'Add-On Manager',
    'A mark next to Tapir': 'Tapir 旁边有标记',
    'The Add-On Manager shows Tapir with a warning mark or says it is not loaded.':
        'Add-On Manager 中 Tapir 旁边有警告标记，或显示它未加载。',
    'Installer': '安装程序',
    'Installer blocked': '安装程序被拦截',
    'An antivirus deletes the installer, or Windows will not run it.':
        '杀毒软件删除了安装程序，或 Windows 不让它运行。',
    'Updates': '更新',
    'Update not finished': '更新未完成',
    'Tapir offered an update, but the old version still runs.':
        'Tapir 提示过更新，但运行的仍是旧版本。',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> First</strong> Restart Archicad once. Archicad loads add-ons only when it starts, so a Tapir installed or updated while it ran appears only after a restart.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> 首先</strong> 重启一次 Archicad。Archicad 只在启动时加载插件，因此在它运行期间安装或更新的 Tapir，要重启后才会出现。',

    // No Tapir menu
    'Menu missing': '菜单缺失',
    'No Tapir <em>menu.</em>': '没有 Tapir <em>菜单。</em>',
    'When Tapir is loaded, Archicad\'s menu bar has a <em>Tapir</em> menu. If it is not there, check these in order.':
        'Tapir 加载后，Archicad 的菜单栏中会有一个 <em>Tapir</em> 菜单。如果没有，请按顺序检查以下各项。',
    'Know what to look for': '知道要找什么',
    'The <em>Tapir</em> menu sits in Archicad\'s menu bar, next to Archicad\'s own menus. It opens the palette and every other Tapir command.':
        '<em>Tapir</em> 菜单位于 Archicad 的菜单栏中，在 Archicad 自带菜单的旁边。从它可以打开面板和其他所有 Tapir 命令。',
    '<strong>The Tapir menu.</strong> <em>About Tapir...</em> shows the version you have, which helps when you ask for help.':
        '<strong>Tapir 菜单。</strong><em>About Tapir...</em> 会显示你的版本，寻求帮助时会用到。',
    'What the Tapir menu looks like': 'Tapir 菜单的样子',
    'Ask the Add-On Manager': '查看 Add-On Manager',
    'Open <em>Options &gt; Add-On Manager</em> and find Tapir in the list (its name there is <em>Tapir Additional JSON Commands</em>). Select it and read the status text Archicad shows for it.':
        '打开 <em>Options &gt; Add-On Manager</em>，在列表中找到 Tapir（它在那里的名称是 <em>Tapir Additional JSON Commands</em>）。选中它，阅读 Archicad 为它显示的状态文字。',
    '<strong>Not in the list:</strong> Tapir is not installed for this Archicad version. <a href="../start/#install">Install it</a>, then restart Archicad.':
        '<strong>不在列表中：</strong>这个 Archicad 版本没有安装 Tapir。<a href="../start/#install">安装它</a>，然后重启 Archicad。',
    '<strong>Listed, but not loaded:</strong> see <a href="#add-on-manager">A mark next to Tapir</a> below.':
        '<strong>在列表中，但未加载：</strong>见下文的<a href="#add-on-manager">Tapir 旁边有标记</a>。',
    '<strong>Listed and loaded:</strong> Tapir runs, and only its menu is hidden. Go on with step 3.':
        '<strong>在列表中且已加载：</strong>Tapir 正在运行，只是菜单被隐藏了。请继续第 3 步。',
    'Check the work environment': '检查工作环境',
    'Archicad\'s menu bar comes from the menu scheme of your work environment. An office profile or a scheme saved before Tapir was installed can leave the <em>Tapir</em> menu out.':
        'Archicad 的菜单栏来自你工作环境中的菜单方案。事务所的配置文件，或在安装 Tapir 之前保存的方案，可能没有包含 <em>Tapir</em> 菜单。',
    'Open <em>Options &gt; Work Environment &gt; Menus</em>, find the Tapir commands in the list of commands and add the <em>Tapir</em> menu to the menu bar. Click <em>OK</em>.':
        '打开 <em>Options &gt; Work Environment &gt; Menus</em>，在命令列表中找到 Tapir 的命令，把 <em>Tapir</em> 菜单添加到菜单栏中。点击 <em>OK</em>。',
    'To test whether the scheme is the cause, switch for a moment to one of the work environment profiles Archicad comes with (<em>Options &gt; Work Environment &gt; Work Environment Profiles</em>). If the <em>Tapir</em> menu appears there, add it to your own scheme.':
        '要测试是否是方案的问题，可以暂时切换到 Archicad 自带的某个工作环境配置文件（<em>Options &gt; Work Environment &gt; Work Environment Profiles</em>）。如果 <em>Tapir</em> 菜单在那里出现，就把它添加到你自己的方案中。',
    'In an office, your BIM manager may look after the work environment profiles: ask them to add the <em>Tapir</em> menu to the office profile.':
        '在事务所中，工作环境配置文件可能由 BIM 经理管理：请他们把 <em>Tapir</em> 菜单添加到事务所的配置文件中。',
    'Still no menu?': '仍然没有菜单？',
    'Turn off other add-ons in the Add-On Manager for one start, to see whether one of them is in the way. If the menu stays missing, <a href="#ask">ask for help</a> with the details listed there.':
        '在 Add-On Manager 中关闭其他插件，启动一次，看看是否是其中某个插件造成的。如果菜单仍然没有出现，请<a href="#ask">寻求帮助</a>，并提供那里列出的信息。',

    // A mark next to Tapir
    'A mark next to <em>Tapir.</em>': 'Tapir 旁边有<em>标记。</em>',
    'Archicad marks an add-on in <em>Options &gt; Add-On Manager</em> when something about it needs your attention. Select Tapir and read its status text: it says what is wrong.':
        '当插件有需要你注意的地方时，Archicad 会在 <em>Options &gt; Add-On Manager</em> 中给它加上标记。选中 Tapir 并阅读它的状态文字：上面会说明哪里出了问题。',
    'It says the add-on is loaded': '显示插件已加载',
    'Then Tapir runs, whatever the mark says. If you cannot find its menu, see <a href="#no-menu">No Tapir menu</a> above.':
        '那么无论标记是什么，Tapir 都在运行。如果找不到它的菜单，请见上文的<a href="#no-menu">没有 Tapir 菜单</a>。',
    'Check that the file matches your Archicad': '检查文件是否与你的 Archicad 匹配',
    'Each Archicad version needs its own Tapir: <code>TapirAddOn_AC30_Win.apx</code> for Archicad 30 on Windows, <code>TapirAddOn_AC29_Mac.zip</code> (unzipped, a <code>.bundle</code>) for Archicad 29 on a Mac, and so on. A file for another version or system is not loaded. The easiest way to get the right one is the <a href="../start/#install">installer</a>, which picks it for you.':
        '每个 Archicad 版本都需要自己的 Tapir：Windows 上的 Archicad 30 用 <code>TapirAddOn_AC30_Win.apx</code>，Mac 上的 Archicad 29 用 <code>TapirAddOn_AC29_Mac.zip</code>（解压后是一个 <code>.bundle</code>），依此类推。用于其他版本或其他系统的文件不会被加载。获得正确文件最简单的方法是使用<a href="../start/#install">安装程序</a>，它会为你选好。',
    'Archicad loads by itself only the add-ons in its own add-ons folder, whose name is translated in the language versions: <code>Dodatki</code> in the Polish Archicad, <code>Extensions</code> in the French one. A Tapir copied into an English <code>Add-Ons</code> folder next to it, which another program may have made, is not loaded: move it into the translated folder.':
        'Archicad 只会自动加载它自己的加载项文件夹中的加载项，而这个文件夹的名称在各语言版本中是翻译过的：波兰语版 Archicad 中是 <code>Dodatki</code>，法语版中是 <code>Extensions</code>。复制到它旁边英文 <code>Add-Ons</code> 文件夹（可能是其他程序创建的）中的 Tapir 不会被加载：请把它移到翻译名称的文件夹中。',
    'Keep only one Tapir': '只保留一个 Tapir',
    'Two Tapir entries for the same Archicad (one added by hand and one from the installer, or one installed for you and one for all users) can keep both from loading. In <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, remove every Tapir but one, click <em>OK</em> and restart Archicad. A Tapir installed for all users is removed by running the installer as administrator and choosing <em>Uninstall</em>.':
        '同一个 Archicad 中有两个 Tapir 条目（一个手动添加，一个来自安装程序；或一个为你安装，一个为所有用户安装）可能导致两个都无法加载。在 <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em> 中只保留一个 Tapir，删除其余的，点击 <em>OK</em> 并重启 Archicad。为所有用户安装的 Tapir，要以管理员身份运行安装程序并选择 <em>卸载</em> 来移除。',
    'Check that the file is still there': '检查文件是否还在',
    'An antivirus can quarantine the add-on file itself, and a file on a network drive or a synced folder (OneDrive, Dropbox) may not be there when Archicad starts. Look in your antivirus\'s quarantine, and keep the add-on on the computer itself: the installer\'s own place, or a plain folder such as <code>C:\\Tapir</code>.':
        '杀毒软件可能会隔离插件文件本身；放在网络驱动器或同步文件夹（OneDrive、Dropbox）中的文件，在 Archicad 启动时可能不可用。请查看杀毒软件的隔离区，并把插件保存在电脑本地：安装程序自己的位置，或普通文件夹，例如 <code>C:\\Tapir</code>。',
    'Install it again': '重新安装',
    'Close Archicad and run the <a href="../start/#install">installer</a> again, or remove the Tapir entry in the Add-On Manager and add the newly downloaded file. Then start Archicad.':
        '关闭 Archicad，再次运行<a href="../start/#install">安装程序</a>；或在 Add-On Manager 中删除 Tapir 条目，再添加新下载的文件。然后启动 Archicad。',

    // Installer blocked
    'Installer <em>blocked.</em>': '安装程序<em>被拦截。</em>',
    'The Tapir Installer is a small Python program packed into one file. Some antivirus programs mistake files packed this way for malware. Here is how to check yours and carry on.':
        'Tapir 安装程序是一个打包成单个文件的小型 Python 程序。有些杀毒软件会把这样打包的文件误认为恶意软件。下面介绍如何检查你的文件并继续安装。',
    'Check where it came from': '检查文件来源',
    'Download Tapir only from this website or from the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">Tapir releases on GitHub</a>. On Windows, right-click the installer, choose <em>Properties &gt; Digital Signatures</em>: the signature of a signed release names SignPath Foundation, which signs Tapir\'s installer. The notes of a release say when its installer is unsigned.':
        '只从本网站或 <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">GitHub 上的 Tapir 发布页</a>下载 Tapir。在 Windows 上，右键单击安装程序，选择 <em>Properties &gt; Digital Signatures</em>：已签名版本的签名者是 SignPath Foundation，它为 Tapir 的安装程序签名。如果某个版本的安装程序未签名，该版本的说明中会注明。',
    'Allow it, or report the mistake': '允许它运行，或报告误报',
    '<strong>An antivirus deleted it:</strong> restore it from the antivirus\'s quarantine and allow it there, or ask your IT department to. You can also send the file to your antivirus\'s maker as a false detection, so the next release is not flagged.':
        '<strong>杀毒软件删除了它：</strong>从杀毒软件的隔离区恢复它并在那里允许它，或请 IT 部门帮你操作。你也可以把文件作为误报提交给杀毒软件厂商，这样下一个版本就不会被标记。',
    '<strong>Windows says it protected your PC:</strong> this is SmartScreen, for an unsigned installer. Click <em>More info</em>, then <em>Run anyway</em>.':
        '<strong>Windows 提示它已保护你的电脑：</strong>这是 SmartScreen 针对未签名安装程序的提示。点击 <em>More info</em>，然后点击 <em>Run anyway</em>。',
    '<strong>macOS:</strong> unzip the download and open the app. It is signed and notarized by Apple.':
        '<strong>macOS：</strong>解压下载的文件并打开应用。它已经过 Apple 签名和公证。',
    'Or install without the installer': '或者不用安装程序安装',
    'Download the <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> or <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> file for your Archicad version from the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">latest release</a> and put it in a folder on your computer (unzip it on a Mac). In Archicad, open <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, choose the file, click <em>OK</em> and restart Archicad. Remove any older Tapir entry first.':
        '从<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">最新版本</a>下载与你的 Archicad 版本对应的 <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> 或 <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> 文件，放到电脑上的一个文件夹中（在 Mac 上要先解压）。在 Archicad 中打开 <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>，选择该文件，点击 <em>OK</em> 并重启 Archicad。请先删除所有旧的 Tapir 条目。',
    'Tapir\'s automatic update runs the same installer, so if it is blocked, update the same way: download the new file and replace the old one while Archicad is closed.':
        'Tapir 的自动更新运行的是同一个安装程序，所以如果它被拦截，请用同样的方法更新：下载新文件，在 Archicad 关闭时替换旧文件。',

    // Update not finished
    'Update not <em>finished.</em>': '更新<em>未完成。</em>',
    'Archicad cannot replace an add-on while it runs, so a Tapir update always needs Archicad to close.':
        'Archicad 运行时无法替换插件，因此更新 Tapir 总是需要关闭 Archicad。',
    'Close every Archicad': '关闭所有 Archicad',
    'With <em>Update when Archicad closes</em>, the update waits until the last Archicad that uses the same Tapir is closed, and the next start loads the new version. Archicad is not started again for you.':
        '选择 <em>Update when Archicad closes</em> 后，更新会等到最后一个使用同一 Tapir 的 Archicad 关闭，下次启动时就会加载新版本。Archicad 不会自动重新启动。',
    'Accept the administrator prompt': '接受管理员权限提示',
    'A Tapir installed for all users sits in a folder only an administrator can change. Windows then asks for administrator rights when you choose the update; if you decline, nothing is updated.':
        '为所有用户安装的 Tapir 位于只有管理员才能修改的文件夹中。因此当你选择更新时，Windows 会要求管理员权限；如果你拒绝，就不会进行任何更新。',
    'Update by hand': '手动更新',
    'Close Archicad and run the <a href="../start/#install">installer</a>: it replaces Tapir in every Archicad version you select. If the installer is blocked, see <a href="#blocked">Installer blocked</a>.':
        '关闭 Archicad 并运行<a href="../start/#install">安装程序</a>：它会替换你所选的每个 Archicad 版本中的 Tapir。如果安装程序被拦截，请见<a href="#blocked">安装程序被拦截</a>。',

    // Ask for help
    'Still stuck': '仍未解决',
    'Ask for <em>help.</em>': '寻求<em>帮助。</em>',
    'Send these details with your first message, and the maintainers can answer at once instead of asking back.':
        '在第一条消息中就附上以下信息，维护者便能立即回答，而不必再来回询问。',
    '<strong>Archicad version, build and language</strong>, from <em>Help &gt; About Archicad</em> (on a Mac, <em>Archicad &gt; About Archicad</em>), for example 30.0.0 (3001) INT.':
        '<strong>Archicad 的版本、内部版本号和语言</strong>，见 <em>Help &gt; About Archicad</em>（Mac 上为 <em>Archicad &gt; About Archicad</em>），例如 30.0.0 (3001) INT。',
    '<strong>Windows or macOS</strong>, and on a Mac whether it has Apple silicon or Intel.':
        '<strong>Windows 还是 macOS</strong>；如果是 Mac，是 Apple 芯片还是 Intel 芯片。',
    '<strong>The Tapir version</strong> from <em>Tapir &gt; About Tapir...</em> or the end of Tapir\'s description in the Add-On Manager, and the name of the file you installed.':
        '<strong>Tapir 的版本</strong>，见 <em>Tapir &gt; About Tapir...</em> 或 Add-On Manager 中 Tapir 说明的末尾，以及你安装的文件名。',
    '<strong>The status text of Tapir</strong> in <em>Options &gt; Add-On Manager</em>, typed out, and a screenshot. Add the English words if your Archicad is in another language.':
        '<strong>Tapir 的状态文字</strong>，见 <em>Options &gt; Add-On Manager</em>，请把文字打出来，并附上截图。如果你的 Archicad 不是英文版，请附上对应的英文文字。',
    '<strong>Your antivirus</strong> and what it reported, if it was involved.':
        '<strong>你的杀毒软件</strong>及其报告的内容（如果与它有关）。',
    '<strong>What you already tried</strong> from this page.':
        '<strong>你已经尝试过</strong>本页中的哪些步骤。',
    'Ask on Discord': '在 Discord 上提问',
    'Open an issue on GitHub': '在 GitHub 上提交 issue',

    // Next step
    'Next step': '下一步',
    'Working again?': '恢复正常了？',
    'Run your first script': '运行第一个脚本',
    'Open the Tapir palette, pick a script and run it on your project.':
        '打开 Tapir 面板，选一个脚本，在你的项目上运行。',
    'Read the steps': '阅读步骤',
    'Browse scripts': '浏览脚本',
    // links between the pages (website link map)
    'The <a href="../downloads/">Downloads</a> page has both installers, and shows how IT staff install Tapir for a whole office.':
        '<a href="../downloads/">下载</a>页面提供两个安装程序，并说明 IT 人员如何为整个事务所安装 Tapir。'
});
