/* 日本語: the Help test page (test/index.html). See ../README.md.
   Command names, file names, code, button and menu names of the runner window, and texts the runner or Windows shows stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'A change that passes goes out in the next Monday\'s release. The <a href="../roadmap/">Roadmap</a> shows what is coming, and <a href="../community/#bots">How fixes happen</a> follows a change from a report to a release.':
        'テストに合格した変更は、次の月曜日のリリースで公開されます。<a href="../roadmap/">ロードマップ</a>にはこれから来るものが、<a href="../community/#bots">修正の流れ</a>には報告からリリースまでの変更の道のりがあります。',
    'Help test Tapir in your own Archicad | Tapir':
        'お使いの Archicad で Tapir のテストに協力する | Tapir',
    'Set up the Tapir test runner on Windows: it tries new Tapir features and fixes in your own Archicad while it is closed, puts your Tapir back and posts the result on GitHub.':
        'Windows に Tapir テストランナーをセットアップします。Archicad を閉じている間に、お使いの Archicad で Tapir の新機能や修正を試し、Tapir を元に戻して、結果を GitHub に投稿します。',
    '<a href="../">Tapir</a> / <a href="../community/">Community</a> / Help test':
        '<a href="../">Tapir</a> / <a href="../community/">コミュニティ</a> / テストに協力',
    'Help test <em>Tapir.</em>':
        '<em>Tapir</em> のテストに協力する。',
    'The Tapir test runner tries new features and fixes in your own Archicad, by itself, and tells the developers whether they work. You don\'t need to know programming, and setting it up takes about 15 minutes, once.':
        'Tapir テストランナーは、お使いの Archicad で新機能や修正を自動で試し、動作するかどうかを開発者に伝えます。プログラミングの知識は不要で、セットアップは一度だけ、約 15 分です。',

    // What it does
    'What it does on your <em>computer.</em>':
        'お使いの<em>コンピューターで行うこと。</em>',
    'It only works while Archicad is closed, and it never opens your own projects.':
        'Archicad が閉じている間だけ動作し、あなたのプロジェクトを開くことはありません。',
    '<b>Closed</b><strong>Only while Archicad is closed</strong><span>It never touches an Archicad you have open, so it never gets in the way of your work.</span>':
        '<b>終了時</b><strong>Archicad を閉じている間だけ</strong><span>開いている Archicad には一切触れないので、作業の邪魔になりません。</span>',
    '<b>Empty</b><strong>A new, empty project</strong><span>It starts Archicad with an untitled project, tries the new Tapir version for a minute or two and closes Archicad again.</span>':
        '<b>空</b><strong>新しい空のプロジェクト</strong><span>名前のないプロジェクトで Archicad を起動し、新しい Tapir バージョンを 1〜2 分試して、Archicad を再び閉じます。</span>',
    '<b>Restored</b><strong>Your Tapir put back</strong><span>Afterwards your own Tapir is back exactly as it was. Nothing in your Archicad installation changes.</span>':
        '<b>復元</b><strong>Tapir を元どおりに</strong><span>終わると、あなたの Tapir は元どおりに戻ります。Archicad のインストールには何の変更も残りません。</span>',
    '<b>Public</b><strong>Results on GitHub</strong><span>It posts each result, pass or fail, on GitHub under your name, so the developers see it.</span>':
        '<b>公開</b><strong>結果は GitHub に</strong><span>合格・不合格を問わず、各結果をあなたの名前で GitHub に投稿するので、開発者が確認できます。</span>',
    'What you need':
        '必要なもの',
    'Archicad 26 or newer, any versions you have installed.':
        'Archicad 26 以降。インストール済みのどのバージョンでも構いません。',
    'A free <a href="https://github.com/signup">GitHub account</a>.':
        '無料の <a href="https://github.com/signup">GitHub アカウント</a>。',
    'Python, a free program the runner is written in. Step 1 installs it.':
        'Python（ランナーを動かす無料のプログラム）。ステップ 1 でインストールします。',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Good to know</strong> The runner installs Tapir versions that are still being tested, built from public pull requests. If you can, use it under a Windows user of its own, not the one your live projects are open under.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> 知っておくこと</strong> ランナーは、公開されたプルリクエストからビルドされた、まだテスト中の Tapir バージョンをインストールします。できれば、実務のプロジェクトを開いている Windows ユーザーではなく、ランナー専用の Windows ユーザーで使ってください。',

    // Set it up
    'Set it up':
        'セットアップ',
    'Set it <em>up.</em>':
        '<em>セットアップする。</em>',
    'Three steps, once. After that, one double-click opens the runner.':
        '3 つのステップを一度だけ。その後は、ダブルクリック 1 回でランナーが開きます。',
    'Install Python':
        'Python をインストール',
    'Go to <a href="https://www.python.org/downloads/windows/">python.org</a>, click the top <em>Download Python 3.x</em> button and open the downloaded file. On its first screen, tick <em>Add python.exe to PATH</em> at the bottom: this matters. Click <em>Install Now</em>, and close it when it says <em>Setup was successful</em>.':
        '<a href="https://www.python.org/downloads/windows/">python.org</a> を開き、一番上の <em>Download Python 3.x</em> ボタンをクリックして、ダウンロードしたファイルを開きます。最初の画面の下にある <em>Add python.exe to PATH</em> にチェックを入れます。これが重要です。<em>Install Now</em> をクリックし、<em>Setup was successful</em> と表示されたら閉じます。',
    'Already have Python 3.10 or newer? Skip this step.':
        'Python 3.10 以降がすでにありますか？ このステップは飛ばしてください。',
    'Download the test runner':
        'テストランナーをダウンロード',
    'Download the runner, right-click the ZIP and choose <em>Extract All…</em>, and pick a place you will find again, for example your <em>Documents</em> folder.':
        'ランナーをダウンロードし、ZIP を右クリックして <em>Extract All…</em>（すべて展開）を選び、あとで見つけやすい場所、たとえば <em>Documents</em>（ドキュメント）フォルダーを選びます。',
    'The runner is also in Tapir\'s <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/archive/refs/heads/main.zip">source code</a>, as the folder <code>tools/community-test-runner</code>.':
        'ランナーは Tapir の<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/archive/refs/heads/main.zip">ソースコード</a>にも、<code>tools/community-test-runner</code> フォルダーとして含まれています。',
    'Start it':
        '起動する',
    'Double-click <code>Start Tapir Test Runner.bat</code> in that folder. If Windows shows <em>Windows protected your PC</em>, click <em>More info</em>, then <em>Run anyway</em>: Windows shows this for any file downloaded from the internet that is not from the Store.':
        'そのフォルダーの <code>Start Tapir Test Runner.bat</code> をダブルクリックします。Windows に <em>Windows protected your PC</em>（Windows によって PC が保護されました）と表示されたら、<em>More info</em>（詳細情報）をクリックし、次に <em>Run anyway</em>（実行）をクリックします。インターネットからダウンロードした Microsoft Store 以外のファイルには、Windows はいつもこの表示を出します。',
    'A black window asks a few questions. Press Enter to accept the suggestion shown in square brackets:':
        '黒いウィンドウがいくつか質問します。角かっこ内に表示された候補をそのまま使うには、Enter キーを押します。',
    '<strong>Archicad versions:</strong> press Enter to test every Archicad it found, or type the ones you want, for example <code>29,30</code>.':
        '<strong>Archicad のバージョン：</strong>Enter キーを押すと、見つかったすべての Archicad をテストします。または、テストしたいバージョンを入力します（例：<code>29,30</code>）。',
    '<strong>GitHub token:</strong> press Enter to open the GitHub page and sign in. Type <code>Tapir test runner</code> as the note, choose an expiration (90 days is fine), leave only <em>public_repo</em> ticked and click <em>Generate token</em>. Copy the code that starts with <code>ghp_</code>, right-click in the black window to paste it and press Enter. Nothing appears while you paste; that is normal.':
        '<strong>GitHub トークン：</strong>Enter キーを押すと GitHub のページが開くので、サインインします。メモ（Note）に <code>Tapir test runner</code> と入力し、有効期限を選び（90 日で十分です）、<em>public_repo</em> だけにチェックを残して <em>Generate token</em> をクリックします。<code>ghp_</code> で始まるコードをコピーし、黒いウィンドウ内で右クリックして貼り付け、Enter キーを押します。貼り付けても何も表示されませんが、それで正常です。',
    '<strong>Forks:</strong> press Enter.':
        '<strong>フォーク：</strong>Enter キーを押します。',
    '<strong>Start with Windows:</strong> type <code>y</code> if the runner should open by itself when you log on, so it tests whenever your computer is on and Archicad is closed.':
        '<strong>Windows と同時に起動：</strong>ログオン時にランナーを自動で開くなら <code>y</code> と入力します。そうすれば、コンピューターが起動していて Archicad が閉じているときはいつでもテストします。',
    '<strong>Claude Code skill:</strong> press Enter. That one is for developers.':
        '<strong>Claude Code スキル：</strong>Enter キーを押します。これは開発者向けです。',
    'Then the runner\'s window opens. From now on, double-clicking <code>Start Tapir Test Runner.bat</code> opens it directly.':
        'するとランナーのウィンドウが開きます。これ以降は、<code>Start Tapir Test Runner.bat</code> をダブルクリックすると直接開きます。',

    // Use it
    'Use it':
        '使い方',
    'Using the <em>window.</em>':
        '<em>ウィンドウの使い方。</em>',
    'A list of the changes waiting on GitHub at the top, a row of buttons, and a log at the bottom that says what is happening.':
        '上部に GitHub で待機中の変更の一覧、その下にボタンの列、下部に何が起きているかを示すログがあります。',
    'The list and the buttons':
        '一覧とボタン',
    '<strong>The list</strong> shows the changes (<em>pull requests</em>) waiting for a test, which Archicad versions are ready and the last results. Gray rows are ones you can\'t test; that\'s fine.':
        '<strong>一覧</strong>には、テストを待っている変更（<em>プルリクエスト</em>）、準備ができている Archicad バージョン、最新の結果が表示されます。灰色の行はテストできないものですが、問題ありません。',
    '<strong>Find, Label and State</strong> above the list shorten it to what you are looking for, for example what is <em>Ready to test</em>. They only change what you see: automatic testing tests the rest too. <em>Reset filters</em> shows everything again.':
        '一覧の上にある <strong>Find、Label、State</strong> で、探しているものだけに絞り込めます。たとえば、テストの準備ができているもの（<em>Ready to test</em>）です。変わるのは表示だけで、自動テストは残りもテストします。<em>Reset filters</em> ですべての表示に戻ります。',
    '<strong>Automatic testing:</strong> every 15 minutes it tests what the developers marked for testing. Tick <em>Pause automatic testing</em> to stop that. Twice a day everything marked for testing is merged into one <em>Combined test build</em>, which it tests in one go: each change gets its own result from it. Once a day it also tests the current Tapir itself with every check, so a failure that was already there is not blamed on a change.':
        '<strong>自動テスト：</strong>15 分ごとに、開発者がテスト対象としてマークしたものをテストします。止めるには <em>Pause automatic testing</em> にチェックを入れます。 1 日 2 回、テスト対象としてマークされたものすべてが 1 つの <em>Combined test build</em> にまとめられ、ランナーはそれを一度にテストします。各変更はそこから個別の結果を受け取ります。 1 日 1 回、現在の Tapir そのものもすべてのチェックでテストするので、もともとあった失敗が変更のせいにされることはありません。',
    '<strong>Test selected</strong> tests the rows you clicked (hold Ctrl for several); <strong>Test everything due</strong> tests what is marked, now.':
        '<strong>Test selected</strong> はクリックした行をテストします（複数選ぶには Ctrl キーを押したまま）。<strong>Test everything due</strong> はマークされたものを今すぐテストします。',
    '<strong>Stop now</strong> ends the running test at once: the Archicad the runner started is closed, your own Tapir is put back and nothing is posted. The line next to it shows what the test is doing and how far it is.':
        '<strong>Stop now</strong> は実行中のテストをすぐに終了します。ランナーが起動した Archicad を閉じ、お使いの Tapir を元に戻し、何も投稿しません。横の行には、テストが何をしているかとどこまで進んだかが表示されます。',
    '<strong>Put my add-on back</strong> restores your own Tapir after a test that was interrupted.':
        '<strong>Put my add-on back</strong> は、中断されたテストの後に、あなたの Tapir を元に戻します。',
    '<strong>Try selected by hand</strong> is for changes an automatic test can\'t check, such as a new dialog or menu: their Checks column says <em>try</em>. Archicad starts where you can see it, with the change loaded, and the runner shows what to try. Try it, quit Archicad (your own Tapir is back at once), then click <em>It works</em> or <em>Something is wrong</em> and say what you saw.':
        '<strong>Try selected by hand</strong> は、新しいダイアログやメニューなど、自動テストでは確認できない変更のためのものです。その Checks 列には <em>try</em> と表示されます。Archicad が変更を読み込んだ状態で見える場所に起動し、ランナーが試す内容を表示します。試したら Archicad を終了し（ご自身の Tapir はすぐに戻ります）、<em>It works</em> または <em>Something is wrong</em> をクリックして、見た内容を書いてください。',
    '<strong>Try it again</strong> when a row\'s Last column starts with <em>try again</em>: the change was updated after you tried it, and a try counts only for what you tried. GitHub also mentions you on the pull request.':
        '行の Last 列が <em>try again</em> で始まっているときは<strong>もう一度試してください</strong>。試した後に変更が更新されており、試した結果はそのとき試したものにだけ有効です。GitHub のプルリクエストでもあなたにメンションが届きます。',
    '<strong>Post results on GitHub:</strong> untick it to try the runner without posting anything.':
        '<strong>Post results on GitHub：</strong>チェックを外すと、何も投稿せずにランナーを試せます。',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Close Archicad</strong> Tests only run while Archicad is closed. While it is open, the log says <em>AC30 is open - skipped</em>, on purpose.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Archicad を閉じる</strong> テストは Archicad が閉じている間だけ実行されます。開いている間は、ログに <em>AC30 is open - skipped</em> と表示されます。これは意図どおりです。',
    'Reading the results':
        '結果の読み方',
    '<code>#1088 AC30 PASS 12/12</code>: every check passed in Archicad 30.':
        '<code>#1088 AC30 PASS 12/12</code>：Archicad 30 ですべてのチェックに合格しました。',
    '<code>#1088 AC30 FAIL 10/12</code>: two checks failed, listed below it. That is useful for the developers, not a problem on your side.':
        '<code>#1088 AC30 FAIL 10/12</code>：2 つのチェックが不合格で、その下に一覧表示されます。これは開発者にとって役立つ情報で、あなたの側の問題ではありません。',
    '<code>skipped: no finished AC30 build</code>: GitHub has not finished building the change for every Archicad version yet. It is tested in a later round.':
        '<code>skipped: no finished AC30 build</code>：GitHub がまだすべての Archicad バージョン向けに変更のビルドを終えていません。後の回でテストされます。',
    '<code>skipped: no check files</code>: the change has no checks yet.':
        '<code>skipped: no check files</code>：その変更にはまだチェックがありません。',
    '<code>skipped: already reported</code>: you already tested this exact version.':
        '<code>skipped: already reported</code>：まったく同じバージョンをすでにテストしています。',
    '<code>tried AC30 WORKS</code> or <code>tried AC30 PROBLEM</code>: what someone found when they tried the change by hand.':
        '<code>tried AC30 WORKS</code> または <code>tried AC30 PROBLEM</code>：誰かが変更を手で試して確認した結果です。',

    // If something goes wrong
    'If something goes wrong':
        '問題が起きたら',
    'If something goes <em>wrong.</em>':
        '<em>うまくいかないときは。</em>',
    'Most problems are a question Archicad asks, which the runner can\'t answer for you.':
        'ほとんどの問題は、Archicad が質問を出していて、ランナーが代わりに答えられないことが原因です。',
    '<strong>Nothing seems to happen.</strong> Read the last line of the log. <em>0 marked \'needs-test\'</em> means there is nothing to test yet; you can still select a row and click <em>Test selected</em>. <em>Archicad 30 is open</em> means the tests wait until you close it.':
        '<strong>何も起きていないように見える。</strong>ログの最後の行を読んでください。<em>0 marked \'needs-test\'</em> は、まだテストするものがないという意味です。それでも行を選んで <em>Test selected</em> をクリックできます。<em>Archicad 30 is open</em> は、Archicad を閉じるまでテストが待機しているという意味です。',
    "<strong>You can't see Archicad, but Task Manager shows it running.</strong> The runner starts Archicad on a desktop of its own, so it never covers your work. When Archicad stops there at a question, the runner asks whether to show it; you can also click <em>Show Archicad</em>. Answer or close it there, click <em>Back to my desktop</em>, then <em>Put my add-on back</em>. If you'd rather see Archicad all the time, click <em>Settings</em> and answer <code>n</code> to <em>Start Archicad on a desktop of its own</em>.":
        "<strong>Archicad は見えないのに、タスク マネージャーでは実行中と表示される。</strong>ランナーは作業の邪魔にならないよう、Archicad を専用のデスクトップで起動します。そこで Archicad が質問で止まると、ランナーが表示するかどうかを尋ねます。<em>Show Archicad</em> をクリックしても表示できます。そこで応答するか閉じてから、<em>Back to my desktop</em>、続いて <em>Put my add-on back</em> をクリックしてください。Archicad を常に表示したい場合は、<em>Settings</em> をクリックし、<em>Start Archicad on a desktop of its own</em> に <code>n</code> と答えてください。",
    "<strong>You closed Archicad in Task Manager.</strong> That's fine: click <em>Put my add-on back</em> afterwards, so your own Tapir loads next time.":
        "<strong>タスク マネージャーで Archicad を終了した。</strong>問題ありません。その後 <em>Put my add-on back</em> をクリックすれば、次回はご自分の Tapir が読み込まれます。",
    "<strong>The benchmark says the project is not untitled.</strong> It only runs in a new, empty project: open Archicad, choose <em>File &gt; New</em>, and don't save it. The project's name in your language (<em>Untitled</em>, <em>Ohne Titel</em>, …) doesn't matter.":
        "<strong>ベンチマークが「プロジェクトが無題ではない」と言う。</strong>ベンチマークは新しい空のプロジェクトでのみ動きます。Archicad を開き、<em>File &gt; New</em> を選び、保存しないでください。言語ごとのプロジェクト名 (<em>Untitled</em>, <em>Ohne Titel</em>, …) は関係ありません。",
    '<strong>Archicad asks a question when the runner starts it</strong>, for example a licence message, or that it can\'t read the template. The runner closes that Archicad, puts your own Tapir back and writes the question and the template\'s file into the log. To answer it, double-click that template file, answer, and quit Archicad. <strong>After a crash</strong> Archicad keeps your unsaved work and offers to open it at its next start; declining deletes it for good. So the runner does not start an Archicad with such work waiting, and says so in a warning: start that Archicad yourself, open the recovered project and save it.':
        '<strong>ランナーが Archicad を起動したときに質問が表示された</strong>：たとえばライセンスのメッセージ、テンプレートを読み込めないという表示などです。ランナーはその Archicad を閉じ、ご自身の Tapir を元に戻し、質問とテンプレートのファイルをログに書き込みます。答えるには、そのテンプレートファイルをダブルクリックし、答えてから Archicad を終了してください。<strong>クラッシュ後</strong>、Archicad は保存されていない作業を保持し、次回の起動時に開くよう提案します。断るとその作業は完全に削除されます。そのためランナーは、そのような作業が残っている Archicad を起動せず、警告で知らせます。その Archicad をご自身で起動し、復元されたプロジェクトを開いて保存してください。',
    '<strong>The log says "did not quit" or "stopped".</strong> Close Archicad yourself without saving the untitled project, then click <em>Put my add-on back</em>.':
        '<strong>ログに「did not quit」または「stopped」と表示される。</strong>名前のないプロジェクトを保存せずに自分で Archicad を閉じ、<em>Put my add-on back</em> をクリックします。',
    '<strong>The log says "has no Add-On Manager settings yet".</strong> Open that Archicad, choose <em>Options &gt; Add-On Manager</em>, close it and quit Archicad. The next test finds its add-on list.':
        '<strong>ログに「has no Add-On Manager settings yet」と表示される。</strong>その Archicad を開いて <em>Options &gt; Add-On Manager</em> を選び、ダイアログを閉じてから Archicad を終了します。次のテストではアドオンリストが見つかります。',
    '<strong>The runner seems stuck</strong>, for example on <em>Testing ...</em> while the time next to the progress bar stands still. Close the runner, start it again and click <em>Put my add-on back</em> if you can. Then attach <code>runner-log.txt</code> and any <code>hang-….txt</code> from <code>%LOCALAPPDATA%\\TapirRunner</code> (on a Mac <code>~/.local/share/TapirRunner</code>) to your report: they say what the runner was doing.':
        '<strong>Runner が止まったように見える。</strong>たとえば <em>Testing ...</em> のまま、進行状況バーの横の時間が進まない場合です。Runner を閉じて起動し直し、押せる場合は <em>Put my add-on back</em> をクリックします。そのうえで <code>%LOCALAPPDATA%\\TapirRunner</code>（Mac では <code>~/.local/share/TapirRunner</code>）にある <code>runner-log.txt</code> と <code>hang-….txt</code> をすべて報告に添付してください。Runner が何をしていたかが記録されています。',
    '<strong>Archicad crashed.</strong> Send the crash report if you like, then click <em>Put my add-on back</em>. The result on GitHub notes the crash.':
        '<strong>Archicad がクラッシュした。</strong>よければクラッシュレポートを送信してから、<em>Put my add-on back</em> をクリックします。GitHub 上の結果にはクラッシュが記録されます。',
    '<strong>Your own Tapir is missing in Archicad.</strong> Close Archicad and click <em>Put my add-on back</em>. This always works, even after a power cut.':
        '<strong>Archicad にあなたの Tapir が見当たらない。</strong>Archicad を閉じて <em>Put my add-on back</em> をクリックします。停電の後でも、これで必ず元に戻ります。',
    '<strong>"GitHub\'s request limit is used up" or "no GitHub token".</strong> Click <em>Settings</em> and paste a new token: tokens expire after the time you chose.':
        '<strong>「GitHub\'s request limit is used up」または「no GitHub token」と表示される。</strong><em>Settings</em> をクリックして新しいトークンを貼り付けます。トークンは選んだ期間が過ぎると期限切れになります。',
    '<strong>The black window closes at once or says Python was not found.</strong> Do step 1 again with <em>Add python.exe to PATH</em> ticked.':
        '<strong>黒いウィンドウがすぐ閉じる、または Python が見つからないと表示される。</strong><em>Add python.exe to PATH</em> にチェックを入れて、ステップ 1 をやり直します。',

    // Update or remove it
    'Update or remove it':
        '更新と削除',
    'Updating':
        '更新する',
    'The runner keeps itself up to date: when the runner on GitHub is newer than yours, it updates itself between two tests and starts again. Your answers and your token are kept. An older runner cannot do this yet: download it again once (step 2) and extract it over the old folder.':
        'ランナーは自分で最新の状態を保ちます。GitHub 上のランナーがお使いのものより新しい場合は、2 つのテストの合間に自分を更新して再起動します。回答とトークンはそのまま残ります。古いランナーにはまだこの機能がありません。一度だけもう一度ダウンロードし（ステップ 2）、古いフォルダーに上書きして展開してください。',
    'Removing it':
        '削除する',
    'Close Archicad and the runner\'s window.':
        'Archicad とランナーのウィンドウを閉じます。',
    'Open the runner\'s folder, click the address bar, type <code>cmd</code> and press Enter.':
        'ランナーのフォルダーを開き、アドレスバーをクリックして <code>cmd</code> と入力し、Enter キーを押します。',
    'Type <code>python tapir_test_runner.py uninstall</code> and press Enter. It puts your Tapir back and removes the token, the logon task and the runner\'s files.':
        '<code>python tapir_test_runner.py uninstall</code> と入力して Enter キーを押します。Tapir が元に戻り、トークン、ログオン時のタスク、ランナーのファイルが削除されます。',
    'Delete the folder, and delete the token on <a href="https://github.com/settings/tokens">GitHub</a>.':
        'フォルダーを削除し、<a href="https://github.com/settings/tokens">GitHub</a> でトークンも削除します。',

    '<strong>On a Mac:</strong> right-click <code>Start Tapir Test Runner.command</code> and choose <em>Open</em>, then <em>Open</em> again: macOS asks this once for a file downloaded from the internet. It needs Python 3.10 or newer from python.org, which comes with the window toolkit; if it is missing, the download page opens. The questions are the same, and the last ones offer to open the runner when you log in to macOS.':
        '<strong>Mac の場合:</strong> <code>Start Tapir Test Runner.command</code> を右クリックして <em>Open</em> を選び、もう一度 <em>Open</em> を選びます。インターネットからダウンロードしたファイルについて、macOS が一度だけ確認します。python.org の Python 3.10 以降が必要です（ウィンドウ用ツールキットが付属しています）。見つからない場合はダウンロードページが開きます。質問は同じで、最後の質問で macOS へのログイン時にランナーを開くかどうかを選べます。',

    // Next step
    'Next step':
        '次のステップ',
    'Questions?':
        '質問がありますか？',
    'Ask on Discord':
        'Discord で質問',
    'Testers, developers and the maintainers answer there. Or open an issue on GitHub.':
        'テスター、開発者、メンテナーが答えてくれます。GitHub で issue を作成することもできます。',
    'Join Discord':
        'Discord に参加',
    'See what needs testing':
        'テストが必要なものを見る',

    // The drawn setup questions and the desktop of its own
    '<strong>A desktop of its own (Windows):</strong> press Enter. Archicad then tests on a desktop of its own, so it never takes the focus or covers your work.':
        '<strong>専用のデスクトップ(Windows):</strong>Enter を押します。Archicad は専用のデスクトップでテストするので、フォーカスを奪ったり作業を隠したりしません。',
    '<strong>The setup questions.</strong> <b>⏎</b> is Enter, which takes the suggestion in square brackets; type <code>y</code> only where you want something else.':
        '<strong>セットアップの質問。</strong><b>⏎</b> は Enter キーで、角かっこ内の候補を受け入れます。別の答えにしたいときだけ <code>y</code> と入力します。',
    'What the setup window looks like': 'セットアップ画面の様子',

    // The runner works on macOS too
    'Windows 10 or 11, or macOS.': 'Windows 10 または 11、あるいは macOS。',
    // Drawings
    'Where to look first':
        'まず確認するところ',
    '<strong>The log says what is wrong.</strong> Its last lines name the problem and the button that fixes it, most often <em>Put my add-on back</em>.':
        '<strong>ログが原因を教えてくれます。</strong>最後の数行に問題と、それを直すボタン（多くは <em>Put my add-on back</em>）が書かれています。',
    '<strong>On the runner\'s own desktop.</strong> <em>Show Archicad</em> takes you there to answer Archicad\'s question; this window takes you back.':
        '<strong>ランナー専用のデスクトップで。</strong><em>Show Archicad</em> でそこへ移り Archicad の質問に答えます。このウィンドウで元に戻ります。',
    // Links to How Tapir works (dev/), the page for developers
    'Where your test fits, from a pull request to its release, is on <a href="../dev/#pr">How Tapir works</a>.':
        'pull request からリリースまでの流れの中で、あなたのテストがどこに位置するかは<a href="../dev/#pr">Tapir の仕組み</a>にあります。',
});
