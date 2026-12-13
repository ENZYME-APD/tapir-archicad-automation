/* 日本語: the Downloads page (downloads/index.html). See ../README.md.
   File names, the installer's own labels (Install for me) and Windows and Mac stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    "Download Tapir for Archicad | Tapir":
        "Archicad 用 Tapir のダウンロード | Tapir",
    "Download the Tapir Installer for Windows or macOS, and see how often Tapir is downloaded: live, and per day, per file, per Archicad version and per Tapir version.":
        "Windows または macOS 用の Tapir Installer をダウンロードし、Tapir が何回ダウンロードされているかを見られます：リアルタイムで、そして日別、ファイル別、Archicad のバージョン別、Tapir のバージョン別に。",
    "<a href=\"../\">Tapir</a> / <a href=\"../community/\">Community</a> / Downloads":
        "<a href=\"../\">Tapir</a> / <a href=\"../community/\">コミュニティ</a> / ダウンロード",
    "Download <em>Tapir.</em>":
        "Tapir を<em>ダウンロード。</em>",
    "The installer finds every Archicad on your computer and adds Tapir to each. Below it, how often Tapir is downloaded, counted live.":
        "インストーラーがコンピューター上のすべての Archicad を見つけ、それぞれに Tapir を追加します。その下に、Tapir のダウンロード回数をリアルタイムで集計して載せています。",
    "Get Tapir":
        "Tapir を入手",
    "For Windows":
        "Windows 用",
    "Windows 10 or 11. <em>Install for me</em> needs no administrator rights.":
        "Windows 10 または 11。<em>Install for me</em> は管理者権限が不要です。",
    "Download for Windows":
        "Windows 用をダウンロード",
    "For macOS":
        "macOS 用",
    "Intel and Apple silicon. Unzip the download and open the app.":
        "Intel と Apple シリコンに対応。ダウンロードしたファイルを解凍してアプリを開きます。",
    "Download for macOS":
        "macOS 用をダウンロード",
    "For Grasshopper":
        "Grasshopper 用",
    "In Rhino, open the Package Manager and search for <strong>tapir</strong>.":
        "Rhino で Package Manager を開き、<strong>tapir</strong> を検索します。",
    "Read the Grasshopper guide":
        "Grasshopper ガイドを読む",
    "Tapir <span data-live-value=\"release\"></span>, for Archicad <span data-live-value=\"archicad-range\"></span>, on Windows and macOS.":
        "Tapir <span data-live-value=\"release\"></span>、Archicad <span data-live-value=\"archicad-range\"></span> 用、Windows と macOS に対応。",
    "Prefer one Add-On file per Archicad version? Every <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest\">release</a> has them, and <a href=\"../start/#install\">Get started</a> shows how to add one by hand.":
        "Archicad のバージョンごとの Add-On ファイルが良い場合は、各<a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest\">リリース</a>に含まれています。手動で追加する方法は<a href=\"../start/#install\">はじめに</a>にあります。",
    "Show how to install it for a whole office":
        "事務所全体にインストールする方法を表示",
    "The installer also runs without its window, from a script or a deployment tool such as Intune or Jamf. Close Archicad, name only the Archicad versions your office uses, and run it as administrator:":
        "インストーラーはウィンドウなしでも、スクリプトや Intune、Jamf などの配布ツールから実行できます。Archicad を閉じ、事務所で使う Archicad のバージョンだけを指定して、管理者として実行します：",
    "Run as administrator in a command prompt":
        "コマンド プロンプトで管理者として実行",
    "Run in Terminal after unzipping the installer":
        "インストーラーを解凍してからターミナルで実行",
    "Installers of releases after 2.2.0 download nothing for an Archicad whose Tapir is up to date; earlier ones download the Add-On every time they run. Fetching the installer counts too, so run it only for a new release: once a day, ask <code>api.github.com/repos/ENZYME-APD/tapir-archicad-automation/releases/latest</code> for its <code>tag_name</code> and compare it with the version you installed. Never fetch the files on a timer to see whether they changed: every fetch counts as a download.":
        "2.2.0 より後のリリースのインストーラーは、Tapir が最新の Archicad については何もダウンロードしません。それ以前のインストーラーは、実行するたびに Add-On をダウンロードします。インストーラーの取得も数えられるため、新しいリリースのときだけ実行してください。1 日 1 回 <code>api.github.com/repos/ENZYME-APD/tapir-archicad-automation/releases/latest</code> に <code>tag_name</code> を問い合わせ、インストール済みのバージョンと比べます。変わったかどうかを確かめるためにファイルを定期的にダウンロードしないでください。取得のたびにダウンロードとして数えられます。",
    "Or let a script do it: <a href=\"office/tapir-office-update.ps1\" download=\"\">tapir-office-update.ps1</a> for Windows and <a href=\"office/tapir-office-update.sh\" download=\"\">tapir-office-update.sh</a> for macOS download the installer only when a new release is out, wait while Archicad is open and try a failed install again the next day, so they may run as often as you like. They download a copy of the installer of their own, so the installs they make are counted apart below.":
        "スクリプトに任せることもできます。Windows 用の <a href=\"office/tapir-office-update.ps1\" download=\"\">tapir-office-update.ps1</a> と macOS 用の <a href=\"office/tapir-office-update.sh\" download=\"\">tapir-office-update.sh</a> は、新しいリリースが出たときだけインストーラーをダウンロードし、Archicad が開いている間は待ち、失敗したインストールは翌日になってから再試行します。そのため、何度実行してもかまいません。これらは専用のインストーラーのコピーをダウンロードするため、スクリプトによるインストールは下で別に数えられます。",
    "Run as administrator in PowerShell":
        "PowerShell で管理者として実行",
    "Run in Terminal":
        "ターミナルで実行",
    "Every option, and how to let your deployment decide when users update, is in the <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation#installing-for-a-whole-office\">README</a>.":
        "すべてのオプションと、ユーザーがいつ更新するかを配布側で決める方法は <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation#installing-for-a-whole-office\">README</a> にあります。",
    "Downloads in numbers":
        "ダウンロードの数字",
    "How often it is <em>downloaded.</em>":
        "何回<em>ダウンロードされたか。</em>",
    "Every file of every release since 2022, as GitHub counts them. A download is not a person: the Add-On's update downloads each new release again, and GitHub counts how often a file was fetched, never by whom.":
        "2022 年以降のすべてのリリースのすべてのファイルを、GitHub が数えたとおりに。1 回のダウンロードは 1 人ではありません：Add-On のアップデートは新しいリリースのたびに再びダウンロードし、GitHub はファイルが取得された回数だけを数え、誰が取得したかは記録しません。",
    "<strong class=\"callout-label\"><span aria-hidden=\"true\">⚠</span> Since 7 December 2026</strong> Many Mac Add-On files are fetched automatically, around the clock and with hardly any installer downloads, most likely by an office's own script that installs Tapir again and again. From that release on, this page counts a release's Mac Add-On files at most about 2.4 times as often as its Mac installer, as the four releases before it were downloaded, and leaves out the rest; the release page on GitHub still counts every download. If it is your script, see <a href=\"#office\">how to install it for a whole office</a>.":
        "<strong class=\"callout-label\"><span aria-hidden=\"true\">⚠</span> 2026年12月7日から</strong> Mac 用の Add-On ファイルの多くが、昼夜を問わず、インストーラーのダウンロードをほとんど伴わずに自動で取得されています。おそらく、Tapir を何度もインストールし直す事務所独自のスクリプトによるものです。このリリース以降、このページではリリースごとの Mac 用 Add-On ファイルを、その前の 4 つのリリースと同じく Mac 用インストーラーの約 2.4 倍までとして数え、残りは除いています。GitHub のリリースページでは、今もすべてのダウンロードが数えられています。あなたのスクリプトなら、<a href=\"#office\">事務所全体にインストールする方法</a>をご覧ください。",
    "On Windows, the rest on a Mac":
        "Windows、残りは Mac",
    "<i class=\"swatch win\"></i>Windows":
        "<i class=\"swatch win\"></i>Windows",
    "<i class=\"swatch mac\"></i>Mac":
        "<i class=\"swatch mac\"></i>Mac",
    "3 months":
        "3 か月",
    "12 months":
        "12 か月",
    "Since 2022":
        "2022 年以降",
    "Downloads a day, on a square-root scale so the quiet months stay visible. GitHub keeps only totals, so before the first daily count a day shows the daily average of the release that was newest then.":
        "1 日あたりのダウンロード数を、静かな月も見えるように平方根スケールで表示しています。GitHub は合計しか保存しないため、最初の日次カウントより前の日は、その時点で最新だったリリースの 1 日平均を示します。",
    "Show the releases as a table":
        "リリースを表で表示",
    "Release":
        "リリース",
    "Published":
        "公開日",
    "Downloads":
        "ダウンロード数",
    "Days as the newest":
        "最新だった日数",
    "A day while the newest":
        "最新だった期間の 1 日あたり",
    "Where they come from":
        "どこから来るか",
    "Which file is <em>downloaded.</em>":
        "どのファイルが<em>ダウンロードされたか。</em>",
    "GitHub names only the file, so the file tells where a download came from.":
        "GitHub が記録するのはファイル名だけなので、ファイルからダウンロードの経路がわかります。",
    "By file":
        "ファイル別",
    "Add-On files":
        "Add-On ファイル",
    "One per Archicad version and system. The installer downloads the ones it installs, on a first install and on every update.":
        "Archicad のバージョンとシステムごとに 1 つ。インストーラーは、初回インストールでもアップデートのたびにも、インストールするファイルをダウンロードします。",
    "Tapir Installer":
        "Tapir Installer",
    "From this page, the README and the Add-On's own update, which runs the same installer.":
        "このページ、README、そして同じインストーラーを実行する Add-On 自身のアップデートから。",
    "Installers for office scripts":
        "事務所用スクリプトのインストーラー",
    "Downloaded only by the office update scripts, once per computer and release: the installs they made.":
        "事務所用の更新スクリプトだけがダウンロードします。コンピューターとリリースごとに 1 回で、スクリプトによるインストール数を示します。",
    "Installers from the release page":
        "リリースページのインストーラー",
    "The installers with the version in their name, linked only from each release's page.":
        "名前にバージョンが入ったインストーラーで、各リリースのページからのみリンクされています。",
    "Other files":
        "その他のファイル",
    "Files of older releases, such as the first Grasshopper plugin.":
        "最初の Grasshopper プラグインなど、古いリリースのファイル。",
    "By Archicad version":
        "Archicad のバージョン別",
    "The Add-On files of every release, Windows and Mac.":
        "すべてのリリースの Add-On ファイル、Windows と Mac。",
    "Next step":
        "次のステップ",
    "Get started":
        "はじめに",
    "Install it and run your first script":
        "インストールして最初のスクリプトを実行",
    "The guide goes from the installer to a script that changes your project.":
        "ガイドは、インストーラーからプロジェクトを変更するスクリプトまでを案内します。",
    "Open the guide":
        "ガイドを開く",
    "{sign}{diff} in {days} days":
        "{days} 日で {sign}{diff}",
    "{sign}{diff} in 1 day":
        "1 日で {sign}{diff}",
    "A day for the newest release, {tag}":
        "最新リリース {tag} の 1 日あたり",
    "Releases since {month}":
        "{month}以降のリリース",
    "Downloads a day, Windows and Mac stacked, {first} to {last}. The table below lists every release.":
        "1 日あたりのダウンロード数、Windows と Mac の積み上げ、{first}～{last}。下の表にすべてのリリースがあります。",
    "Release {tag}, {from} to {to}":
        "リリース {tag}、{from}～{to}",
    "{from} to {to}":
        "{from}～{to}",
    "Total":
        "合計",
    "Time span":
        "期間",
    "Downloads chart. Left and Right arrow keys read the numbers one step at a time, Home and End jump to the first and last, Esc hides them.":
        "ダウンロードのグラフ。左右の矢印キーで数値を 1 ステップずつ読み上げ、Home と End で最初と最後に移動、Esc で非表示にします。",
    "Archicad {version}":
        "Archicad {version}",
    "Live from GitHub, read at {time}: {diff} since the count at {since}":
        "GitHub からリアルタイムで取得、{time} に読み込み：{since} の集計以降 {diff}",
    "By Tapir version":
        "Tapir のバージョン別",
    "The Windows and Mac files of each release, the newest first.":
        "各リリースの Windows と Mac のファイル、新しい順。",
    "Show all {count} releases":
        "{count} 件のリリースをすべて表示",
    "Show the newest {count}":
        "新しい {count} 件を表示",
    "Reading the download counts…":
        "ダウンロード数を読み込んでいます…",
    "The download counts could not be read. Reload the page in a minute.":
        "ダウンロード数を読み込めませんでした。1 分後にページを再読み込みしてください。",
    "Live from GitHub, read at {time}":
        "GitHub からリアルタイムで取得、{time} に読み込み",
    "Without {count} Mac Add-On downloads fetched automatically (see below)":
        "自動で取得された Mac 用 Add-On のダウンロード {count} 件を除く（下記参照）",
    // links between the pages (website link map)
    'Installer blocked by an antivirus, or no <em>Tapir</em> menu after installing? <a href="../help/">Troubleshooting</a> has the checks.':
        'インストーラーがウイルス対策ソフトにブロックされた、またはインストール後に <em>Tapir</em> メニューが出ない場合は、<a href="../help/">トラブルシューティング</a>で確認できます。',
    'See what comes next': '次に来るものを見る'
});
