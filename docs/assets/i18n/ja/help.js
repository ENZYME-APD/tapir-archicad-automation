/* 日本語: the Troubleshooting page (help/index.html). See ../README.md.
   The menu, dialog and button names of Archicad and Tapir stay English, as the international Archicad shows them. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Tapir not working in Archicad? Fix it here | Tapir': 'Archicad で Tapir が動かない？ここで解決 | Tapir',
    'What to do when Tapir does not load in Archicad, its menu is missing, an antivirus blocks the installer or an update does not finish, and what to send when you ask for help.':
        'Archicad で Tapir が読み込まれない、メニューがない、ウイルス対策ソフトがインストーラーをブロックする、アップデートが終わらない、といったときの対処法と、助けを求めるときに送る情報。',
    '<a href="../">Tapir</a> / <a href="../start/">Get started</a> / Troubleshooting':
        '<a href="../">Tapir</a> / <a href="../start/">はじめる</a> / トラブルシューティング',
    'Fix a <em>problem.</em>': '問題を<em>解決する。</em>',
    'Tapir does not show up in Archicad, the installer is blocked, or an update did not finish? Pick what you see, follow the checks in order, and you are most likely done in a few minutes.':
        'Archicad に Tapir が表示されない、インストーラーがブロックされた、アップデートが終わらない、といった場合は、表示されている症状を選び、順番に確認してください。たいていは数分で解決します。',
    'What do you see?': 'どんな症状ですか？',

    // The cards
    'Archicad': 'Archicad',
    'No Tapir menu': 'Tapir メニューがない',
    'Archicad starts, but there is no <em>Tapir</em> menu and no palette.':
        'Archicad は起動するが、<em>Tapir</em> メニューもパレットもない。',
    'See the checks': '確認項目を見る',
    'Add-On Manager': 'Add-On Manager',
    'A mark next to Tapir': 'Tapir の横にマークがある',
    'The Add-On Manager shows Tapir with a warning mark or says it is not loaded.':
        'Add-On Manager で Tapir に警告マークが付いている、または読み込まれていないと表示される。',
    'Installer': 'インストーラー',
    'Installer blocked': 'インストーラーがブロックされた',
    'An antivirus deletes the installer, or Windows will not run it.':
        'ウイルス対策ソフトがインストーラーを削除する、または Windows が実行させてくれない。',
    'Updates': 'アップデート',
    'Update not finished': 'アップデートが終わらない',
    'Tapir offered an update, but the old version still runs.':
        'Tapir がアップデートを提案したが、古いバージョンのまま動いている。',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> First</strong> Restart Archicad once. Archicad loads add-ons only when it starts, so a Tapir installed or updated while it ran appears only after a restart.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> まず</strong> Archicad を一度再起動してください。Archicad はアドオンを起動時にしか読み込まないため、Archicad の実行中にインストールまたはアップデートした Tapir は、再起動後に初めて表示されます。',

    // No Tapir menu
    'Menu missing': 'メニューがない',
    'No Tapir <em>menu.</em>': 'Tapir <em>メニューがない。</em>',
    'When Tapir is loaded, Archicad\'s menu bar has a <em>Tapir</em> menu. If it is not there, check these in order.':
        'Tapir が読み込まれていれば、Archicad のメニューバーに <em>Tapir</em> メニューがあります。ない場合は、次の項目を順番に確認してください。',
    'Know what to look for': '探すものを知る',
    'The <em>Tapir</em> menu sits in Archicad\'s menu bar, next to Archicad\'s own menus. It opens the palette and every other Tapir command.':
        '<em>Tapir</em> メニューは、Archicad のメニューバーで Archicad 自身のメニューの隣にあります。ここからパレットや Tapir のほかのすべてのコマンドを開きます。',
    'What the Tapir menu looks like': 'Tapir メニューの見た目',
    '<strong>The Tapir menu.</strong> <em>About Tapir...</em> shows the version you have, which helps when you ask for help.':
        '<strong>Tapir メニュー。</strong><em>About Tapir...</em> でお使いのバージョンがわかります。助けを求めるときに役立ちます。',
    'Ask the Add-On Manager': 'Add-On Manager で確認する',
    'Open <em>Options &gt; Add-On Manager</em> and find Tapir in the list (its name there is <em>Tapir Additional JSON Commands</em>). Select it and read the status text Archicad shows for it.':
        '<em>Options &gt; Add-On Manager</em> を開き、一覧から Tapir を探します（そこでの名前は <em>Tapir Additional JSON Commands</em> です）。選択して、Archicad が表示する状態のテキストを読んでください。',
    '<strong>Not in the list:</strong> Tapir is not installed for this Archicad version. <a href="../start/#install">Install it</a>, then restart Archicad.':
        '<strong>一覧にない：</strong>この Archicad バージョンには Tapir がインストールされていません。<a href="../start/#install">インストール</a>してから Archicad を再起動してください。',
    '<strong>Listed, but not loaded:</strong> see <a href="#add-on-manager">A mark next to Tapir</a> below.':
        '<strong>一覧にあるが読み込まれていない：</strong>下の <a href="#add-on-manager">Tapir の横にマークがある</a>を見てください。',
    '<strong>Listed and loaded:</strong> Tapir runs, and only its menu is hidden. Go on with step 3.':
        '<strong>一覧にあり、読み込まれている：</strong>Tapir は動いていて、メニューだけが隠れています。ステップ 3 に進んでください。',
    'Check the work environment': '作業環境を確認する',
    'Archicad\'s menu bar comes from the menu scheme of your work environment. An office profile or a scheme saved before Tapir was installed can leave the <em>Tapir</em> menu out.':
        'Archicad のメニューバーは、作業環境のメニュースキームで決まります。事務所のプロファイルや、Tapir をインストールする前に保存したスキームでは、<em>Tapir</em> メニューが含まれていないことがあります。',
    'Open <em>Options &gt; Work Environment &gt; Menus</em>, find the Tapir commands in the list of commands and add the <em>Tapir</em> menu to the menu bar. Click <em>OK</em>.':
        '<em>Options &gt; Work Environment &gt; Menus</em> を開き、コマンドの一覧から Tapir のコマンドを探して、<em>Tapir</em> メニューをメニューバーに追加します。<em>OK</em> をクリックします。',
    'To test whether the scheme is the cause, switch for a moment to one of the work environment profiles Archicad comes with (<em>Options &gt; Work Environment &gt; Work Environment Profiles</em>). If the <em>Tapir</em> menu appears there, add it to your own scheme.':
        'スキームが原因かどうかを確かめるには、一時的に Archicad に付属の作業環境プロファイルに切り替えます（<em>Options &gt; Work Environment &gt; Work Environment Profiles</em>）。そこで <em>Tapir</em> メニューが表示されたら、ご自分のスキームに追加してください。',
    'In an office, your BIM manager may look after the work environment profiles: ask them to add the <em>Tapir</em> menu to the office profile.':
        '事務所では、作業環境プロファイルを BIM マネージャーが管理していることがあります。事務所のプロファイルに <em>Tapir</em> メニューを追加するよう依頼してください。',
    'Still no menu?': 'それでもメニューがない？',
    'Turn off other add-ons in the Add-On Manager for one start, to see whether one of them is in the way. If the menu stays missing, <a href="#ask">ask for help</a> with the details listed there.':
        'Add-On Manager でほかのアドオンを一度だけオフにして起動し、どれかが邪魔をしていないか確かめます。それでもメニューがない場合は、そこに挙げた情報を添えて<a href="#ask">助けを求めて</a>ください。',

    // A mark next to Tapir
    'A mark next to <em>Tapir.</em>': 'Tapir の横に<em>マークがある。</em>',
    'Archicad marks an add-on in <em>Options &gt; Add-On Manager</em> when something about it needs your attention. Select Tapir and read its status text: it says what is wrong.':
        'アドオンに注意が必要なとき、Archicad は <em>Options &gt; Add-On Manager</em> でそのアドオンにマークを付けます。Tapir を選択して状態のテキストを読んでください。何が問題かが書かれています。',
    'It says the add-on is loaded': 'アドオンが読み込まれていると表示される',
    'Then Tapir runs, whatever the mark says. If you cannot find its menu, see <a href="#no-menu">No Tapir menu</a> above.':
        'その場合、マークに関係なく Tapir は動いています。メニューが見つからない場合は、上の <a href="#no-menu">Tapir メニューがない</a>を見てください。',
    'Check that the file matches your Archicad': 'ファイルが Archicad に合っているか確認する',
    'Each Archicad version needs its own Tapir: <code>TapirAddOn_AC30_Win.apx</code> for Archicad 30 on Windows, <code>TapirAddOn_AC29_Mac.zip</code> (unzipped, a <code>.bundle</code>) for Archicad 29 on a Mac, and so on. A file for another version or system is not loaded. The easiest way to get the right one is the <a href="../start/#install">installer</a>, which picks it for you.':
        'Archicad のバージョンごとに専用の Tapir が必要です。Windows の Archicad 30 には <code>TapirAddOn_AC30_Win.apx</code>、Mac の Archicad 29 には <code>TapirAddOn_AC29_Mac.zip</code>（解凍すると <code>.bundle</code>）、という具合です。ほかのバージョンや OS 用のファイルは読み込まれません。正しいファイルを手に入れる一番簡単な方法は、自動で選んでくれる<a href="../start/#install">インストーラー</a>です。',
    'Archicad loads by itself only the add-ons in its own add-ons folder, whose name is translated in the language versions: <code>Dodatki</code> in the Polish Archicad, <code>Extensions</code> in the French one. A Tapir copied into an English <code>Add-Ons</code> folder next to it, which another program may have made, is not loaded: move it into the translated folder.':
        'Archicad が自動で読み込むのは、自分のアドオンフォルダーにあるアドオンだけです。このフォルダーの名前は言語版ごとに翻訳されています（ポーランド語版では <code>Dodatki</code>、フランス語版では <code>Extensions</code>）。その隣にある英語の <code>Add-Ons</code> フォルダー（ほかのプログラムが作ることがあります）にコピーした Tapir は読み込まれません。翻訳された名前のフォルダーに移してください。',
    'Keep only one Tapir': 'Tapir は 1 つだけにする',
    'Two Tapir entries for the same Archicad (one added by hand and one from the installer, or one installed for you and one for all users) can keep both from loading. In <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, remove every Tapir but one, click <em>OK</em> and restart Archicad. A Tapir installed for all users is removed by running the installer as administrator and choosing <em>Uninstall</em>.':
        '同じ Archicad に Tapir の項目が 2 つある（手動で追加したものとインストーラーで入れたもの、または自分用とすべてのユーザー用）と、どちらも読み込まれないことがあります。<em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em> で Tapir を 1 つだけ残して削除し、<em>OK</em> をクリックして Archicad を再起動します。すべてのユーザー用にインストールした Tapir は、インストーラーを管理者として実行し、<em>アンインストール</em> を選んで削除します。',
    'Check that the file is still there': 'ファイルがまだあるか確認する',
    'An antivirus can quarantine the add-on file itself, and a file on a network drive or a synced folder (OneDrive, Dropbox) may not be there when Archicad starts. Look in your antivirus\'s quarantine, and keep the add-on on the computer itself: the installer\'s own place, or a plain folder such as <code>C:\\Tapir</code>.':
        'ウイルス対策ソフトがアドオンのファイル自体を隔離することがあります。また、ネットワークドライブや同期フォルダー（OneDrive、Dropbox）にあるファイルは、Archicad の起動時に存在しないことがあります。ウイルス対策ソフトの隔離領域を確認し、アドオンはコンピューター本体に置いてください。インストーラーが置く場所か、<code>C:\\Tapir</code> のような普通のフォルダーです。',
    'Install it again': 'もう一度インストールする',
    'Close Archicad and run the <a href="../start/#install">installer</a> again, or remove the Tapir entry in the Add-On Manager and add the newly downloaded file. Then start Archicad.':
        'Archicad を閉じて<a href="../start/#install">インストーラー</a>をもう一度実行するか、Add-On Manager で Tapir の項目を削除し、新しくダウンロードしたファイルを追加します。その後 Archicad を起動します。',

    // Installer blocked
    'Installer <em>blocked.</em>': 'インストーラーが<em>ブロックされた。</em>',
    'The Tapir Installer is a small Python program packed into one file. Some antivirus programs mistake files packed this way for malware. Here is how to check yours and carry on.':
        'Tapir インストーラーは、1 つのファイルにまとめた小さな Python プログラムです。ウイルス対策ソフトの中には、この方法でまとめたファイルをマルウェアと誤認するものがあります。お手元のファイルを確認して先に進む方法は次のとおりです。',
    'Check where it came from': '入手元を確認する',
    'Download Tapir only from this website or from the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">Tapir releases on GitHub</a>. On Windows, right-click the installer, choose <em>Properties &gt; Digital Signatures</em>: the signature of a signed release names SignPath Foundation, which signs Tapir\'s installer. The notes of a release say when its installer is unsigned.':
        'Tapir は、このウェブサイトか <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">GitHub の Tapir リリース</a>からのみダウンロードしてください。Windows では、インストーラーを右クリックして <em>Properties &gt; Digital Signatures</em> を選びます。署名済みリリースの署名には、Tapir のインストーラーに署名している SignPath Foundation の名前があります。インストーラーが未署名の場合は、リリースノートにそう書かれています。',
    'Allow it, or report the mistake': '許可するか、誤検出を報告する',
    '<strong>An antivirus deleted it:</strong> restore it from the antivirus\'s quarantine and allow it there, or ask your IT department to. You can also send the file to your antivirus\'s maker as a false detection, so the next release is not flagged.':
        '<strong>ウイルス対策ソフトが削除した場合：</strong>ウイルス対策ソフトの隔離領域から復元して許可するか、IT 部門に依頼してください。誤検出としてファイルをウイルス対策ソフトのメーカーに送ることもでき、次のリリースが検出されなくなります。',
    '<strong>Windows says it protected your PC:</strong> this is SmartScreen, for an unsigned installer. Click <em>More info</em>, then <em>Run anyway</em>.':
        '<strong>Windows が PC を保護したと表示した場合：</strong>これは未署名のインストーラーに対する SmartScreen の表示です。<em>More info</em>、続いて <em>Run anyway</em> をクリックします。',
    '<strong>macOS:</strong> unzip the download and open the app. It is signed and notarized by Apple.':
        '<strong>macOS：</strong>ダウンロードしたファイルを解凍し、アプリを開きます。Apple の署名と公証を受けています。',
    'Or install without the installer': 'またはインストーラーを使わずにインストールする',
    'Download the <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> or <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> file for your Archicad version from the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">latest release</a> and put it in a folder on your computer (unzip it on a Mac). In Archicad, open <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, choose the file, click <em>OK</em> and restart Archicad. Remove any older Tapir entry first.':
        '<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">最新リリース</a>からお使いの Archicad バージョン用の <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> または <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> をダウンロードし、コンピューター上のフォルダーに置きます（Mac では解凍します）。Archicad で <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em> を開き、ファイルを選んで <em>OK</em> をクリックし、Archicad を再起動します。古い Tapir の項目があれば先に削除してください。',
    'Tapir\'s automatic update runs the same installer, so if it is blocked, update the same way: download the new file and replace the old one while Archicad is closed.':
        'Tapir の自動アップデートも同じインストーラーを使うため、ブロックされる場合は同じ方法でアップデートしてください。Archicad を閉じた状態で、新しいファイルをダウンロードして古いファイルと置き換えます。',

    // Update not finished
    'Update not <em>finished.</em>': 'アップデートが<em>終わらない。</em>',
    'Archicad cannot replace an add-on while it runs, so a Tapir update always needs Archicad to close.':
        'Archicad は実行中にアドオンを置き換えられないため、Tapir のアップデートには必ず Archicad を閉じる必要があります。',
    'Close every Archicad': 'すべての Archicad を閉じる',
    'With <em>Update when Archicad closes</em>, the update waits until the last Archicad that uses the same Tapir is closed, and the next start loads the new version. Archicad is not started again for you.':
        '<em>Update when Archicad closes</em> を選ぶと、同じ Tapir を使う最後の Archicad が閉じられるまでアップデートは待機し、次回の起動で新しいバージョンが読み込まれます。Archicad が自動で再起動されることはありません。',
    'Accept the administrator prompt': '管理者の確認を許可する',
    'A Tapir installed for all users sits in a folder only an administrator can change. Windows then asks for administrator rights when you choose the update; if you decline, nothing is updated.':
        'すべてのユーザー用にインストールした Tapir は、管理者しか変更できないフォルダーにあります。そのため、アップデートを選ぶと Windows が管理者権限を求めます。拒否すると何もアップデートされません。',
    'Update by hand': '手動でアップデートする',
    'Close Archicad and run the <a href="../start/#install">installer</a>: it replaces Tapir in every Archicad version you select. If the installer is blocked, see <a href="#blocked">Installer blocked</a>.':
        'Archicad を閉じて<a href="../start/#install">インストーラー</a>を実行します。選んだすべての Archicad バージョンの Tapir を置き換えます。インストーラーがブロックされる場合は、<a href="#blocked">インストーラーがブロックされた</a>を見てください。',

    // Ask for help
    'Still stuck': 'まだ解決しない',
    'Ask for <em>help.</em>': '助けを<em>求める。</em>',
    'Send these details with your first message, and the maintainers can answer at once instead of asking back.':
        '最初のメッセージに次の情報を添えてください。メンテナーが聞き返さずにすぐ答えられます。',
    '<strong>Archicad version, build and language</strong>, from <em>Help &gt; About Archicad</em> (on a Mac, <em>Archicad &gt; About Archicad</em>), for example 30.0.0 (3001) INT.':
        '<strong>Archicad のバージョン、ビルド、言語</strong>：<em>Help &gt; About Archicad</em>（Mac では <em>Archicad &gt; About Archicad</em>）で確認できます。例：30.0.0 (3001) INT。',
    '<strong>Windows or macOS</strong>, and on a Mac whether it has Apple silicon or Intel.':
        '<strong>Windows か macOS か</strong>、Mac の場合は Apple シリコンか Intel か。',
    '<strong>The Tapir version</strong> from <em>Tapir &gt; About Tapir...</em> or the end of Tapir\'s description in the Add-On Manager, and the name of the file you installed.':
        '<strong>Tapir のバージョン</strong>：<em>Tapir &gt; About Tapir...</em> または Add-On Manager の Tapir の説明の末尾で確認できます。インストールしたファイルの名前も。',
    '<strong>The status text of Tapir</strong> in <em>Options &gt; Add-On Manager</em>, typed out, and a screenshot. Add the English words if your Archicad is in another language.':
        '<strong>Tapir の状態のテキスト</strong>：<em>Options &gt; Add-On Manager</em> に表示される文を書き写したものと、スクリーンショット。Archicad がほかの言語版なら、英語の文言も添えてください。',
    '<strong>Your antivirus</strong> and what it reported, if it was involved.':
        '<strong>ウイルス対策ソフト</strong>と、関係している場合はその報告内容。',
    '<strong>What you already tried</strong> from this page.':
        '<strong>このページで既に試したこと</strong>。',
    'Ask on Discord': 'Discord で質問する',
    'Open an issue on GitHub': 'GitHub で Issue を作成する',

    // Next step
    'Next step': '次のステップ',
    'Working again?': '直りましたか？',
    'Run your first script': '最初のスクリプトを実行',
    'Open the Tapir palette, pick a script and run it on your project.':
        'Tapir パレットを開き、スクリプトを選んでプロジェクトで実行します。',
    'Read the steps': '手順を読む',
    'Browse scripts': 'スクリプトを見る',
    // links between the pages (website link map)
    'The <a href="../downloads/">Downloads</a> page has both installers, and shows how IT staff install Tapir for a whole office.':
        '<a href="../downloads/">ダウンロード</a>ページには両方のインストーラーがあり、IT 担当者が事務所全体に Tapir を入れる方法も載っています。'
});
