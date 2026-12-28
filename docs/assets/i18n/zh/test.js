/* 中文 (简体): the Help test page (test/index.html). See ../README.md.
   Command names, file names, code, button and menu names of the runner window, and texts the runner or Windows shows stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'A change that passes goes out in the next Monday\'s release. The <a href="../roadmap/">Roadmap</a> shows what is coming, and <a href="../community/#bots">How fixes happen</a> follows a change from a report to a release.':
        '通过测试的更改会随下周一的版本发布。<a href="../roadmap/">路线图</a>列出即将到来的内容，<a href="../community/#bots">问题如何被修复</a>讲述一项更改从报告到发布的过程。',
    'Help test Tapir in your own Archicad | Tapir':
        '在你自己的 Archicad 中帮助测试 Tapir | Tapir',
    'Set up the Tapir test runner on Windows: it tries new Tapir features and fixes in your own Archicad while it is closed, puts your Tapir back and posts the result on GitHub.':
        '在 Windows 上设置 Tapir 测试运行器：它会在你的 Archicad 关闭时，在其中试用 Tapir 的新功能和修复，然后恢复你的 Tapir，并把结果发布到 GitHub。',
    '<a href="../">Tapir</a> / <a href="../community/">Community</a> / Help test':
        '<a href="../">Tapir</a> / <a href="../community/">社区</a> / 帮助测试',
    'Help test <em>Tapir.</em>':
        '帮助测试 <em>Tapir。</em>',
    'The Tapir test runner tries new features and fixes in your own Archicad, by itself, and tells the developers whether they work. You don\'t need to know programming, and setting it up takes about 15 minutes, once.':
        'Tapir 测试运行器会自动在你自己的 Archicad 中试用新功能和修复，并告诉开发者它们是否有效。你不需要懂编程，设置只需做一次，大约 15 分钟。',

    // What it does
    'What it does on your <em>computer.</em>':
        '它在你的<em>电脑上做什么。</em>',
    'It only works while Archicad is closed, and it never opens your own projects.':
        '它只在 Archicad 关闭时工作，并且从不打开你自己的项目。',
    '<b>Closed</b><strong>Only while Archicad is closed</strong><span>It never touches an Archicad you have open, so it never gets in the way of your work.</span>':
        '<b>关闭时</b><strong>仅在 Archicad 关闭时</strong><span>它从不碰你正在使用的 Archicad，所以绝不会妨碍你的工作。</span>',
    '<b>Empty</b><strong>A new, empty project</strong><span>It starts Archicad with an untitled project, tries the new Tapir version for a minute or two and closes Archicad again.</span>':
        '<b>空白</b><strong>一个新的空白项目</strong><span>它用一个未命名项目启动 Archicad，用一两分钟试用新的 Tapir 版本，然后再关闭 Archicad。</span>',
    '<b>Restored</b><strong>Your Tapir put back</strong><span>Afterwards your own Tapir is back exactly as it was. Nothing in your Archicad installation changes.</span>':
        '<b>恢复</b><strong>恢复你的 Tapir</strong><span>之后，你自己的 Tapir 会完全恢复原样。你的 Archicad 安装不会有任何改变。</span>',
    '<b>Public</b><strong>Results on GitHub</strong><span>It posts each result, pass or fail, on GitHub under your name, so the developers see it.</span>':
        '<b>公开</b><strong>结果发布在 GitHub 上</strong><span>每个结果，无论通过还是失败，都会以你的名义发布在 GitHub 上，让开发者看到。</span>',
    'What you need':
        '所需条件',
    'Archicad 26 or newer, any versions you have installed.':
        'Archicad 26 或更新版本，你安装的任何版本均可。',
    'A free <a href="https://github.com/signup">GitHub account</a>.':
        '一个免费的 <a href="https://github.com/signup">GitHub 账号</a>。',
    'Python, a free program the runner is written in. Step 1 installs it.':
        'Python，一个免费程序，运行器就是用它编写的。第 1 步会安装它。',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Good to know</strong> The runner installs Tapir versions that are still being tested, built from public pull requests. If you can, use it under a Windows user of its own, not the one your live projects are open under.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> 须知</strong> 运行器安装的是仍在测试中的 Tapir 版本，由公开的 pull request 构建而成。如果可以，请在一个单独的 Windows 用户下使用它，而不是你打开正式项目的那个用户。',

    // Set it up
    'Set it up':
        '设置',
    'Set it <em>up.</em>':
        '开始<em>设置。</em>',
    'Three steps, once. After that, one double-click opens the runner.':
        '三个步骤，只需做一次。之后，双击一下就能打开运行器。',
    'Install Python':
        '安装 Python',
    'Go to <a href="https://www.python.org/downloads/windows/">python.org</a>, click the top <em>Download Python 3.x</em> button and open the downloaded file. On its first screen, tick <em>Add python.exe to PATH</em> at the bottom: this matters. Click <em>Install Now</em>, and close it when it says <em>Setup was successful</em>.':
        '前往 <a href="https://www.python.org/downloads/windows/">python.org</a>，点击顶部的 <em>Download Python 3.x</em> 按钮，然后打开下载的文件。在第一个界面的底部勾选 <em>Add python.exe to PATH</em>：这一点很重要。点击 <em>Install Now</em>，看到 <em>Setup was successful</em> 后关闭它。',
    'Already have Python 3.10 or newer? Skip this step.':
        '已经有 Python 3.10 或更新版本？跳过这一步。',
    'Download the test runner':
        '下载测试运行器',
    'Download the runner, right-click the ZIP and choose <em>Extract All…</em>, and pick a place you will find again, for example your <em>Documents</em> folder.':
        '下载运行器，右键单击该 ZIP，选择 <em>Extract All…</em>（全部解压缩），并选一个之后还能找到的位置，例如你的 <em>Documents</em>（文档）文件夹。',
    'The runner is also in Tapir\'s <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/archive/refs/heads/main.zip">source code</a>, as the folder <code>tools/community-test-runner</code>.':
        '运行器也包含在 Tapir 的<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/archive/refs/heads/main.zip">源代码</a>中，即 <code>tools/community-test-runner</code> 文件夹。',
    'Start it':
        '启动它',
    'Double-click <code>Start Tapir Test Runner.bat</code> in that folder. If Windows shows <em>Windows protected your PC</em>, click <em>More info</em>, then <em>Run anyway</em>: Windows shows this for any file downloaded from the internet that is not from the Store.':
        '在该文件夹中双击 <code>Start Tapir Test Runner.bat</code>。如果 Windows 显示 <em>Windows protected your PC</em>（Windows 已保护你的电脑），请点击 <em>More info</em>（更多信息），然后点击 <em>Run anyway</em>（仍要运行）：对于任何从互联网下载、并非来自 Microsoft Store 的文件，Windows 都会这样提示。',
    'A black window asks a few questions. Press Enter to accept the suggestion shown in square brackets:':
        '一个黑色窗口会问几个问题。按 Enter 即可接受方括号中显示的建议：',
    '<strong>Archicad versions:</strong> press Enter to test every Archicad it found, or type the ones you want, for example <code>29,30</code>.':
        '<strong>Archicad 版本：</strong>按 Enter 测试它找到的所有 Archicad，或输入你想测试的版本，例如 <code>29,30</code>。',
    '<strong>GitHub token:</strong> press Enter to open the GitHub page and sign in. Type <code>Tapir test runner</code> as the note, choose an expiration (90 days is fine), leave only <em>public_repo</em> ticked and click <em>Generate token</em>. Copy the code that starts with <code>ghp_</code>, right-click in the black window to paste it and press Enter. Nothing appears while you paste; that is normal.':
        '<strong>GitHub token：</strong>按 Enter 打开 GitHub 页面并登录。在备注（Note）中输入 <code>Tapir test runner</code>，选择一个有效期（90 天即可），只保留 <em>public_repo</em> 的勾选，然后点击 <em>Generate token</em>。复制以 <code>ghp_</code> 开头的代码，在黑色窗口中单击右键粘贴，然后按 Enter。粘贴时窗口中什么也不显示，这是正常的。',
    '<strong>Forks:</strong> press Enter.':
        '<strong>Fork 仓库：</strong>按 Enter。',
    '<strong>Start with Windows:</strong> type <code>y</code> if the runner should open by itself when you log on, so it tests whenever your computer is on and Archicad is closed.':
        '<strong>随 Windows 启动：</strong>如果希望你登录时运行器自动打开，请输入 <code>y</code>，这样只要电脑开着且 Archicad 已关闭，它就会进行测试。',
    '<strong>Claude Code skill:</strong> press Enter. That one is for developers.':
        '<strong>Claude Code 技能：</strong>按 Enter。这一项是给开发者用的。',
    'Then the runner\'s window opens. From now on, double-clicking <code>Start Tapir Test Runner.bat</code> opens it directly.':
        '然后运行器的窗口就会打开。以后双击 <code>Start Tapir Test Runner.bat</code> 会直接打开它。',

    // Use it
    'Use it':
        '使用',
    'Using the <em>window.</em>':
        '使用<em>窗口。</em>',
    'A list of the changes waiting on GitHub at the top, a row of buttons, and a log at the bottom that says what is happening.':
        '顶部是 GitHub 上等待中的更改列表，接着是一排按钮，底部是一个日志，说明正在发生什么。',
    'The list and the buttons':
        '列表和按钮',
    '<strong>The list</strong> shows the changes (<em>pull requests</em>) waiting for a test, which Archicad versions are ready and the last results. Gray rows are ones you can\'t test; that\'s fine.':
        '<strong>列表</strong>显示等待测试的更改（<em>pull request</em>）、哪些 Archicad 版本已就绪，以及最近的结果。灰色的行是你无法测试的，这没关系。',
    '<strong>Find, Label and State</strong> above the list shorten it to what you are looking for, for example what is <em>Ready to test</em>. They only change what you see: automatic testing tests the rest too. <em>Reset filters</em> shows everything again.':
        '列表上方的 <strong>Find、Label 和 State</strong> 可将列表缩小到你要找的内容，例如可以测试的更改（<em>Ready to test</em>）。它们只改变你看到的内容：自动测试仍会测试其余的更改。<em>Reset filters</em> 会重新显示全部。',
    '<strong>Automatic testing:</strong> every 15 minutes it tests what the developers marked for testing. Tick <em>Pause automatic testing</em> to stop that. Twice a day everything marked for testing is merged into one <em>Combined test build</em>, which it tests in one go: each change gets its own result from it. Once a day it also tests the current Tapir itself with every check, so a failure that was already there is not blamed on a change.':
        '<strong>自动测试：</strong>每 15 分钟，它会测试开发者标记为待测试的内容。勾选 <em>Pause automatic testing</em> 即可停止。每天两次，所有标记为待测试的内容会合并成一个 <em>Combined test build</em>，运行器一次性测试它：每项更改都会从中得到自己的结果。 它每天还会用所有检查测试一次当前的 Tapir 本身，这样原本就存在的失败不会被归咎于某个改动。',
    '<strong>Test selected</strong> tests the rows you clicked (hold Ctrl for several); <strong>Test everything due</strong> tests what is marked, now.':
        '<strong>Test selected</strong> 测试你点击选中的行（按住 Ctrl 可选多行）；<strong>Test everything due</strong> 立即测试所有已标记的内容。',
    '<strong>Stop now</strong> ends the running test at once: the Archicad the runner started is closed, your own Tapir is put back and nothing is posted. The line next to it shows what the test is doing and how far it is.':
        '<strong>Stop now</strong> 会立即结束正在运行的测试：关闭运行器启动的 Archicad，放回你自己的 Tapir，并且不发布任何结果。旁边的那一行显示测试正在做什么以及进行到哪一步。',
    '<strong>Put my add-on back</strong> restores your own Tapir after a test that was interrupted.':
        '<strong>Put my add-on back</strong> 在测试被中断后恢复你自己的 Tapir。',
    '<strong>Try selected by hand</strong> is for changes an automatic test can\'t check, such as a new dialog or menu: their Checks column says <em>try</em>. Archicad starts where you can see it, with the change loaded, and the runner shows what to try. Try it, quit Archicad (your own Tapir is back at once), then click <em>It works</em> or <em>Something is wrong</em> and say what you saw.':
        '<strong>Try selected by hand</strong> 用于自动测试无法检查的更改，例如新的对话框或菜单：它们的 Checks 列显示 <em>try</em>。Archicad 会在你能看到的地方启动，并加载这项更改，运行器会显示要试什么。试一试，退出 Archicad（你自己的 Tapir 会立即回来），然后点击 <em>It works</em> 或 <em>Something is wrong</em>，并写下你看到的情况。',
    '<strong>Try it again</strong> when a row\'s Last column starts with <em>try again</em>: the change was updated after you tried it, and a try counts only for what you tried. GitHub also mentions you on the pull request.':
        '当某一行的 Last 列以 <em>try again</em> 开头时，<strong>请再试一次</strong>：你试过之后这项更改又更新了，而一次试用只对你试过的那个版本有效。GitHub 也会在拉取请求中提及你。',
    '<strong>Post results on GitHub:</strong> untick it to try the runner without posting anything.':
        '<strong>Post results on GitHub：</strong>取消勾选，即可试用运行器而不发布任何内容。',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Close Archicad</strong> Tests only run while Archicad is closed. While it is open, the log says <em>AC30 is open - skipped</em>, on purpose.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> 关闭 Archicad</strong> 测试只在 Archicad 关闭时运行。Archicad 打开时，日志会显示 <em>AC30 is open - skipped</em>，这是有意为之。',
    'Reading the results':
        '解读结果',
    '<code>#1088 AC30 PASS 12/12</code>: every check passed in Archicad 30.':
        '<code>#1088 AC30 PASS 12/12</code>：所有检查在 Archicad 30 中都通过了。',
    '<code>#1088 AC30 FAIL 10/12</code>: two checks failed, listed below it. That is useful for the developers, not a problem on your side.':
        '<code>#1088 AC30 FAIL 10/12</code>：有两项检查失败，列在它下面。这对开发者很有用，并不是你这边的问题。',
    '<code>skipped: no finished AC30 build</code>: GitHub has not finished building the change for every Archicad version yet. It is tested in a later round.':
        '<code>skipped: no finished AC30 build</code>：GitHub 还没有为每个 Archicad 版本构建完这项更改。它会在之后的一轮中测试。',
    '<code>skipped: no check files</code>: the change has no checks yet.':
        '<code>skipped: no check files</code>：这项更改还没有检查。',
    '<code>skipped: already reported</code>: you already tested this exact version.':
        '<code>skipped: already reported</code>：你已经测试过这个完全相同的版本。',
    '<code>tried AC30 WORKS</code> or <code>tried AC30 PROBLEM</code>: what someone found when they tried the change by hand.':
        '<code>tried AC30 WORKS</code> 或 <code>tried AC30 PROBLEM</code>：有人亲手试用这项更改时发现的结果。',

    // If something goes wrong
    'If something goes wrong':
        '出现问题时',
    'If something goes <em>wrong.</em>':
        '如果<em>出了问题。</em>',
    'Most problems are a question Archicad asks, which the runner can\'t answer for you.':
        '大多数问题是 Archicad 提出了一个问题，而运行器无法替你回答。',
    '<strong>Nothing seems to happen.</strong> Read the last line of the log. <em>0 marked \'needs-test\'</em> means there is nothing to test yet; you can still select a row and click <em>Test selected</em>. <em>Archicad 30 is open</em> means the tests wait until you close it.':
        '<strong>好像什么都没发生。</strong>看看日志的最后一行。<em>0 marked \'needs-test\'</em> 表示目前还没有要测试的内容；你仍然可以选中一行并点击 <em>Test selected</em>。<em>Archicad 30 is open</em> 表示测试会等到你关闭 Archicad。',
    "<strong>You can't see Archicad, but Task Manager shows it running.</strong> The runner starts Archicad on a desktop of its own, so it never covers your work. When Archicad stops there at a question, the runner asks whether to show it; you can also click <em>Show Archicad</em>. Answer or close it there, click <em>Back to my desktop</em>, then <em>Put my add-on back</em>. If you'd rather see Archicad all the time, click <em>Settings</em> and answer <code>n</code> to <em>Start Archicad on a desktop of its own</em>.":
        "<strong>看不到 Archicad，但任务管理器显示它正在运行。</strong>运行器会在自己的桌面上启动 Archicad，这样它不会挡住您的工作。当 Archicad 在那里停在某个问题上时，运行器会询问是否要显示它；您也可以点击 <em>Show Archicad</em>。在那里回答或关闭它，点击 <em>Back to my desktop</em>，然后点击 <em>Put my add-on back</em>。如果您希望始终看到 Archicad，请点击 <em>Settings</em>，并对 <em>Start Archicad on a desktop of its own</em> 回答 <code>n</code>。",
    "<strong>You closed Archicad in Task Manager.</strong> That's fine: click <em>Put my add-on back</em> afterwards, so your own Tapir loads next time.":
        "<strong>您在任务管理器中关闭了 Archicad。</strong>没关系：之后点击 <em>Put my add-on back</em>，下次就会加载您自己的 Tapir。",
    "<strong>The benchmark says the project is not untitled.</strong> It only runs in a new, empty project: open Archicad, choose <em>File &gt; New</em>, and don't save it. The project's name in your language (<em>Untitled</em>, <em>Ohne Titel</em>, …) doesn't matter.":
        "<strong>基准测试说项目不是无标题的。</strong>它只在新的空项目中运行：打开 Archicad，选择 <em>File &gt; New</em>，不要保存。项目在您语言中的名称 (<em>Untitled</em>, <em>Ohne Titel</em>, …) 无关紧要。",
    '<strong>Archicad asks a question when the runner starts it</strong>, for example a licence message, or that it can\'t read the template. The runner closes that Archicad, puts your own Tapir back and writes the question and the template\'s file into the log. To answer it, double-click that template file, answer, and quit Archicad. <strong>After a crash</strong> Archicad keeps your unsaved work and offers to open it at its next start; declining deletes it for good. So the runner does not start an Archicad with such work waiting, and says so in a warning: start that Archicad yourself, open the recovered project and save it.':
        '<strong>运行器启动 Archicad 时它提出了问题</strong>，例如许可证消息，或无法读取模板。运行器会关闭这个 Archicad，放回你自己的 Tapir，并把问题和模板文件写入日志。要回答它，请双击该模板文件，回答后退出 Archicad。<strong>崩溃后</strong>，Archicad 会保留你未保存的工作，并在下次启动时提示打开它；拒绝会将其永久删除。因此，当有这样的工作等待恢复时，运行器不会启动该 Archicad，并会发出警告：请自己启动该 Archicad，打开恢复的项目并保存。',
    '<strong>The log says "did not quit" or "stopped".</strong> Close Archicad yourself without saving the untitled project, then click <em>Put my add-on back</em>.':
        '<strong>日志显示“did not quit”或“stopped”。</strong>自己关闭 Archicad，不要保存未命名项目，然后点击 <em>Put my add-on back</em>。',
    '<strong>The log says "has no Add-On Manager settings yet".</strong> Open that Archicad, choose <em>Options &gt; Add-On Manager</em>, close it and quit Archicad. The next test finds its add-on list.':
        '<strong>日志显示“has no Add-On Manager settings yet”。</strong>打开该 Archicad，选择 <em>Options &gt; Add-On Manager</em>，关闭对话框并退出 Archicad。下一次测试就能找到它的插件列表。',
    '<strong>The runner seems stuck</strong>, for example on <em>Testing ...</em> while the time next to the progress bar stands still. Close the runner, start it again and click <em>Put my add-on back</em> if you can. Then attach <code>runner-log.txt</code> and any <code>hang-….txt</code> from <code>%LOCALAPPDATA%\\TapirRunner</code> (on a Mac <code>~/.local/share/TapirRunner</code>) to your report: they say what the runner was doing.':
        '<strong>Runner 似乎卡住了</strong>，例如停在 <em>Testing ...</em>，进度条旁边的时间不再走动。关闭 runner 并重新启动，如果可以，点击 <em>Put my add-on back</em>。然后把 <code>%LOCALAPPDATA%\\TapirRunner</code>（Mac 上是 <code>~/.local/share/TapirRunner</code>）中的 <code>runner-log.txt</code> 和所有 <code>hang-….txt</code> 附在你的报告里：它们记录了 runner 当时在做什么。',
    '<strong>Archicad crashed.</strong> Send the crash report if you like, then click <em>Put my add-on back</em>. The result on GitHub notes the crash.':
        '<strong>Archicad 崩溃了。</strong>如果愿意，可以发送崩溃报告，然后点击 <em>Put my add-on back</em>。GitHub 上的结果会注明这次崩溃。',
    '<strong>Your own Tapir is missing in Archicad.</strong> Close Archicad and click <em>Put my add-on back</em>. This always works, even after a power cut.':
        '<strong>Archicad 中你自己的 Tapir 不见了。</strong>关闭 Archicad 并点击 <em>Put my add-on back</em>。这总是有效，即使在断电之后。',
    '<strong>"GitHub\'s request limit is used up" or "no GitHub token".</strong> Click <em>Settings</em> and paste a new token: tokens expire after the time you chose.':
        '<strong>“GitHub\'s request limit is used up”或“no GitHub token”。</strong>点击 <em>Settings</em> 并粘贴一个新的 token：token 会在你选择的期限后过期。',
    '<strong>The black window closes at once or says Python was not found.</strong> Do step 1 again with <em>Add python.exe to PATH</em> ticked.':
        '<strong>黑色窗口立即关闭，或者提示找不到 Python。</strong>重新做第 1 步，并勾选 <em>Add python.exe to PATH</em>。',

    // Update or remove it
    'Update or remove it':
        '更新或移除',
    'Updating':
        '更新',
    'The runner keeps itself up to date: when the runner on GitHub is newer than yours, it updates itself between two tests and starts again. Your answers and your token are kept. An older runner cannot do this yet: download it again once (step 2) and extract it over the old folder.':
        '运行器会自动保持最新：当 GitHub 上的运行器比你的新时，它会在两次测试之间自行更新并重新启动。你的回答和 token 都会保留。旧版运行器还不能这样做：请重新下载一次（第 2 步），并解压覆盖旧文件夹。',
    'Removing it':
        '移除',
    'Close Archicad and the runner\'s window.':
        '关闭 Archicad 和运行器的窗口。',
    'Open the runner\'s folder, click the address bar, type <code>cmd</code> and press Enter.':
        '打开运行器所在的文件夹，点击地址栏，输入 <code>cmd</code> 并按 Enter。',
    'Type <code>python tapir_test_runner.py uninstall</code> and press Enter. It puts your Tapir back and removes the token, the logon task and the runner\'s files.':
        '输入 <code>python tapir_test_runner.py uninstall</code> 并按 Enter。它会恢复你的 Tapir，并删除 token、登录时的任务和运行器的文件。',
    'Delete the folder, and delete the token on <a href="https://github.com/settings/tokens">GitHub</a>.':
        '删除该文件夹，并在 <a href="https://github.com/settings/tokens">GitHub</a> 上删除 token。',

    '<strong>On a Mac:</strong> right-click <code>Start Tapir Test Runner.command</code> and choose <em>Open</em>, then <em>Open</em> again: macOS asks this once for a file downloaded from the internet. It needs Python 3.10 or newer from python.org, which comes with the window toolkit; if it is missing, the download page opens. The questions are the same, and the last ones offer to open the runner when you log in to macOS.':
        '<strong>在 Mac 上：</strong>右键点击 <code>Start Tapir Test Runner.command</code>，选择 <em>Open</em>，然后再次选择 <em>Open</em>：对于从互联网下载的文件，macOS 只会询问一次。需要来自 python.org 的 Python 3.10 或更新版本，它自带窗口工具包；如果缺少，会打开下载页面。问题相同，最后几个问题会询问是否在登录 macOS 时打开运行器。',

    // Next step
    'Next step':
        '下一步',
    'Questions?':
        '有疑问？',
    'Ask on Discord':
        '在 Discord 上提问',
    'Testers, developers and the maintainers answer there. Or open an issue on GitHub.':
        '测试者、开发者和维护者会在那里解答。也可以在 GitHub 上提交 issue。',
    'Join Discord':
        '加入 Discord',
    'See what needs testing':
        '查看待测试的内容',

    // The drawn setup questions and the desktop of its own
    '<strong>A desktop of its own (Windows):</strong> press Enter. Archicad then tests on a desktop of its own, so it never takes the focus or covers your work.':
        '<strong>独立的桌面(Windows):</strong>按 Enter。Archicad 会在独立的桌面上测试,不会抢走焦点,也不会遮住您的工作。',
    '<strong>The setup questions.</strong> <b>⏎</b> is Enter, which takes the suggestion in square brackets; type <code>y</code> only where you want something else.':
        '<strong>设置时的问题。</strong><b>⏎</b> 是 Enter 键,接受方括号中的建议;只有想要别的选择时才输入 <code>y</code>。',
    'What the setup window looks like': '设置窗口的样子',

    // The runner works on macOS too
    'Windows 10 or 11, or macOS.': 'Windows 10 或 11，或 macOS。',
    // Drawings
    'Where to look first':
        '先看哪里',
    '<strong>The log says what is wrong.</strong> Its last lines name the problem and the button that fixes it, most often <em>Put my add-on back</em>.':
        '<strong>日志会说明哪里出了问题。</strong>最后几行写明问题和能解决它的按钮，最常见的是 <em>Put my add-on back</em>。',
    '<strong>On the runner\'s own desktop.</strong> <em>Show Archicad</em> takes you there to answer Archicad\'s question; this window takes you back.':
        '<strong>在运行器自己的桌面上。</strong><em>Show Archicad</em> 带你去那里回答 Archicad 的问题；这个窗口带你回来。',
    // Links to How Tapir works (dev/), the page for developers
    'Where your test fits, from a pull request to its release, is on <a href="../dev/#pr">How Tapir works</a>.':
        '你的测试在从 pull request 到发布的过程中处于哪一步，请看<a href="../dev/#pr">Tapir 的工作原理</a>。',
});
