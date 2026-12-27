/* हिन्दी: the Downloads page (downloads/index.html). See ../README.md.
   File names, the installer's own labels (Install for me) and Windows and Mac stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    "Download Tapir for Archicad | Tapir":
        "Archicad के लिए Tapir डाउनलोड करें | Tapir",
    "Download the Tapir Installer for Windows or macOS, and see how often Tapir is downloaded: live, and per day, per file, per Archicad version and per Tapir version.":
        "Windows या macOS के लिए Tapir Installer डाउनलोड करें, और देखें कि Tapir कितनी बार डाउनलोड होता है: लाइव, और हर दिन, हर file, हर Archicad version और हर Tapir version के हिसाब से।",
    "<a href=\"../\">Tapir</a> / <a href=\"../community/\">Community</a> / Downloads":
        "<a href=\"../\">Tapir</a> / <a href=\"../community/\">समुदाय</a> / डाउनलोड्स",
    "Download <em>Tapir.</em>":
        "Tapir <em>डाउनलोड करें।</em>",
    "The installer finds every Archicad on your computer and adds Tapir to each. Below it, how often Tapir is downloaded, counted live.":
        "Installer आपके कंप्यूटर पर हर Archicad ढूँढता है और हर एक में Tapir जोड़ देता है। नीचे, Tapir कितनी बार डाउनलोड होता है, लाइव गिना हुआ।",
    "Get Tapir":
        "Tapir पाएँ",
    "For Windows":
        "Windows के लिए",
    "Windows 10 or 11. <em>Install for me</em> needs no administrator rights.":
        "Windows 10 या 11. <em>Install for me</em> के लिए administrator अधिकार नहीं चाहिए।",
    "Download for Windows":
        "Windows के लिए डाउनलोड करें",
    "For macOS":
        "macOS के लिए",
    "Intel and Apple silicon. Unzip the download and open the app.":
        "Intel और Apple silicon. डाउनलोड को unzip करें और app खोलें।",
    "Download for macOS":
        "macOS के लिए डाउनलोड करें",
    "For Grasshopper":
        "Grasshopper के लिए",
    "In Rhino, open the Package Manager and search for <strong>tapir</strong>.":
        "Rhino में Package Manager खोलें और <strong>tapir</strong> खोजें।",
    "Read the Grasshopper guide":
        "Grasshopper गाइड पढ़ें",
    "Tapir <span data-live-value=\"release\"></span>, for Archicad <span data-live-value=\"archicad-range\"></span>, on Windows and macOS.":
        "Tapir <span data-live-value=\"release\"></span>, Archicad <span data-live-value=\"archicad-range\"></span> के लिए, Windows और macOS पर।",
    "Prefer one Add-On file per Archicad version? Every <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest\">release</a> has them, and <a href=\"../start/#install\">Get started</a> shows how to add one by hand.":
        "हर Archicad version के लिए एक Add-On file चाहिए? हर <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest\">release</a> में वे हैं, और <a href=\"../start/#install\">शुरू करें</a> बताता है कि एक को हाथ से कैसे जोड़ें।",
    "Show how to install it for a whole office":
        "पूरे office के लिए install करने का तरीका दिखाएँ",
    "The installer also runs without its window, from a script or a deployment tool such as Intune or Jamf. Close Archicad, name only the Archicad versions your office uses, and run it as administrator:":
        "Installer अपनी window के बिना भी चलता है, किसी script से या Intune या Jamf जैसे deployment tool से। Archicad बंद करें, सिर्फ़ वे Archicad versions लिखें जो आपका office इस्तेमाल करता है, और इसे administrator के रूप में चलाएँ:",
    "Run as administrator in a command prompt":
        "Command prompt में administrator के रूप में चलाएँ",
    "Run in Terminal after unzipping the installer":
        "Installer को unzip करने के बाद Terminal में चलाएँ",
    "Installers of releases after 2.2.0 download nothing for an Archicad whose Tapir is up to date; earlier ones download the Add-On every time they run. Fetching the installer counts too, so run it only for a new release: once a day, ask <code>api.github.com/repos/ENZYME-APD/tapir-archicad-automation/releases/latest</code> for its <code>tag_name</code> and compare it with the version you installed. Never fetch the files on a timer to see whether they changed: every fetch counts as a download.":
        "2.2.0 के बाद की releases के installers उस Archicad के लिए कुछ भी download नहीं करते जिसका Tapir up to date है; पुराने installers हर बार चलने पर Add-On download करते हैं। Installer का download भी गिना जाता है, इसलिए इसे सिर्फ़ नई release के लिए चलाएँ: दिन में एक बार <code>api.github.com/repos/ENZYME-APD/tapir-archicad-automation/releases/latest</code> से उसका <code>tag_name</code> पूछें और उसे अपने installed version से मिलाएँ। Files बदलीं या नहीं, यह देखने के लिए उन्हें कभी timer पर download न करें: हर fetch एक download गिना जाता है।",
    "Or let a script do it: <a href=\"office/tapir-office-update.ps1\" download=\"\">tapir-office-update.ps1</a> for Windows and <a href=\"office/tapir-office-update.sh\" download=\"\">tapir-office-update.sh</a> for macOS download the installer only when a new release is out, wait while Archicad is open and try a failed install again the next day, so they may run as often as you like. They download a copy of the installer of their own, so the installs they make are counted apart below.":
        "या यह काम किसी script पर छोड़ दें: Windows के लिए <a href=\"office/tapir-office-update.ps1\" download=\"\">tapir-office-update.ps1</a> और macOS के लिए <a href=\"office/tapir-office-update.sh\" download=\"\">tapir-office-update.sh</a> installer तभी download करती हैं जब नया release आया हो, Archicad खुला रहने तक रुकती हैं और असफल install को अगले दिन ही दोबारा आज़माती हैं, इसलिए इन्हें जितनी बार चाहें चला सकते हैं। ये installer की अपनी अलग copy download करती हैं, इसलिए इनसे हुए installs नीचे अलग गिने जाते हैं।",
    "Run as administrator in PowerShell":
        "PowerShell में administrator के रूप में चलाएँ",
    "Run in Terminal":
        "Terminal में चलाएँ",
    "Every option, and how to let your deployment decide when users update, is in the <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation#installing-for-a-whole-office\">README</a>.":
        "सारे options, और users कब update करें यह आपका deployment कैसे तय करे, <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation#installing-for-a-whole-office\">README</a> में हैं।",
    "Downloads in numbers":
        "डाउनलोड्स आँकड़ों में",
    "How often it is <em>downloaded.</em>":
        "यह कितनी बार <em>डाउनलोड होता है।</em>",
    "Every file of every release since 2022, as GitHub counts them. A download is not a person: the Add-On's update downloads each new release again, and GitHub counts how often a file was fetched, never by whom.":
        "2022 से हर release की हर file, जैसे GitHub उन्हें गिनता है। एक डाउनलोड एक व्यक्ति नहीं है: Add-On का update हर नया release फिर से डाउनलोड करता है, और GitHub बस यह गिनता है कि कोई file कितनी बार ली गई, कभी यह नहीं कि किसने।",
    "<strong class=\"callout-label\"><span aria-hidden=\"true\">⚠</span> Since 7 December 2026</strong> Many Mac Add-On files are fetched automatically, around the clock and with hardly any installer downloads, most likely by an office's own script that installs Tapir again and again. From that release on, this page counts a release's Mac Add-On files at most about 2.4 times as often as its Mac installer, as the four releases before it were downloaded, and leaves out the rest; the release page on GitHub still counts every download. If it is your script, see <a href=\"#office\">how to install it for a whole office</a>.":
        "<strong class=\"callout-label\"><span aria-hidden=\"true\">⚠</span> 7 दिसंबर 2026 से</strong> Mac की कई Add-On files अपने-आप डाउनलोड हो रही हैं, दिन-रात और लगभग बिना installer downloads के, सबसे संभवतः किसी office की अपनी script से जो Tapir को बार-बार install करती है। उस release से, यह page किसी release की Mac Add-On files को उसके Mac installer से ज़्यादा से ज़्यादा लगभग 2.4 गुना गिनता है, जैसे उससे पहले के चार releases download हुए थे, और बाकी को छोड़ देता है; GitHub पर release page अब भी हर download गिनता है। अगर यह आपकी script है, तो देखें <a href=\"#office\">पूरे office के लिए install कैसे करें</a>।",
    "On Windows, the rest on a Mac":
        "Windows पर, बाकी Mac पर",
    "<i class=\"swatch win\"></i>Windows":
        "<i class=\"swatch win\"></i>Windows",
    "<i class=\"swatch mac\"></i>Mac":
        "<i class=\"swatch mac\"></i>Mac",
    "3 months":
        "3 महीने",
    "12 months":
        "12 महीने",
    "Since 2022":
        "2022 से",
    "Downloads a day, on a square-root scale so the quiet months stay visible. GitHub keeps only totals, so before the first daily count a day shows the daily average of the release that was newest then.":
        "हर दिन के डाउनलोड, square-root scale पर ताकि शांत महीने भी दिखें। GitHub केवल कुल संख्या रखता है, इसलिए पहली दैनिक गिनती से पहले हर दिन उस समय के सबसे नए release का दैनिक औसत दिखाता है।",
    "Show the releases as a table":
        "Releases को table के रूप में दिखाएँ",
    "Release":
        "Release",
    "Published":
        "प्रकाशित",
    "Downloads":
        "डाउनलोड्स",
    "Days as the newest":
        "सबसे नया रहने के दिन",
    "A day while the newest":
        "सबसे नया रहते हुए प्रति दिन",
    "Where they come from":
        "ये कहाँ से आते हैं",
    "Which file is <em>downloaded.</em>":
        "कौन सी file <em>डाउनलोड होती है।</em>",
    "GitHub names only the file, so the file tells where a download came from.":
        "GitHub बस file का नाम बताता है, इसलिए file से पता चलता है कि डाउनलोड कहाँ से आया।",
    "By file":
        "File के हिसाब से",
    "Add-On files":
        "Add-On files",
    "One per Archicad version and system. The installer downloads the ones it installs, on a first install and on every update.":
        "हर Archicad version और system के लिए एक। Installer वही files डाउनलोड करता है जिन्हें वह install करता है, पहली बार install पर और हर update पर।",
    "Tapir Installer":
        "Tapir Installer",
    "From this page, the README and the Add-On's own update, which runs the same installer.":
        "इस पेज से, README से और Add-On के अपने update से, जो वही installer चलाता है।",
    "Installers for office scripts":
        "Office scripts के installers",
    "Downloaded only by the office update scripts, once per computer and release: the installs they made.":
        "सिर्फ़ office update scripts द्वारा download, हर computer और release पर एक बार: इनसे हुए installs।",
    "Installers from the release page":
        "Release पेज के installers",
    "The installers with the version in their name, linked only from each release's page.":
        "नाम में version वाले installers, जो सिर्फ़ हर release के पेज से जुड़े हैं।",
    "Other files":
        "दूसरी files",
    "Files of older releases, such as the first Grasshopper plugin.":
        "पुराने releases की files, जैसे पहला Grasshopper plugin.",
    "By Archicad version":
        "Archicad version के हिसाब से",
    "The Add-On files of every release, Windows and Mac.":
        "हर release की Add-On files, Windows और Mac.",
    "Next step":
        "अगला कदम",
    "Get started":
        "शुरू करें",
    "Install it and run your first script":
        "इसे install करें और अपना पहला script चलाएँ",
    "The guide goes from the installer to a script that changes your project.":
        "गाइड installer से लेकर उस script तक ले जाती है जो आपका project बदलता है।",
    "Open the guide":
        "गाइड खोलें",
    "{sign}{diff} in {days} days":
        "{days} दिनों में {sign}{diff}",
    "{sign}{diff} in 1 day":
        "1 दिन में {sign}{diff}",
    "A day for the newest release, {tag}":
        "सबसे नए release {tag} के लिए प्रति दिन",
    "Releases since {month}":
        "{month} से releases",
    "Downloads a day, Windows and Mac stacked, {first} to {last}. The table below lists every release.":
        "हर दिन के डाउनलोड्स, Windows और Mac एक के ऊपर एक, {first} से {last} तक। नीचे की table में हर release है।",
    "Release {tag}, {from} to {to}":
        "Release {tag}, {from} से {to} तक",
    "{from} to {to}":
        "{from} से {to} तक",
    "Total":
        "कुल",
    "Time span":
        "समय अवधि",
    "Downloads chart. Left and Right arrow keys read the numbers one step at a time, Home and End jump to the first and last, Esc hides them.":
        "डाउनलोड्स chart. बाएँ और दाएँ arrow keys एक-एक कदम करके संख्याएँ पढ़ती हैं, Home और End पहले और आखिरी पर जाती हैं, Esc उन्हें छिपाती है।",
    "Archicad {version}":
        "Archicad {version}",
    "Live from GitHub, read at {time}: {diff} since the count at {since}":
        "GitHub से लाइव, {time} पर पढ़ा गया: {since} की गिनती से {diff}",
    "By Tapir version":
        "Tapir version के हिसाब से",
    "The Windows and Mac files of each release, the newest first.":
        "हर release की Windows और Mac files, सबसे नई पहले.",
    "Show all {count} releases":
        "सभी {count} releases दिखाएँ",
    "Show the newest {count}":
        "सबसे नई {count} दिखाएँ",
    "Reading the download counts…":
        "डाउनलोड की गिनती पढ़ी जा रही है…",
    "The download counts could not be read. Reload the page in a minute.":
        "डाउनलोड की गिनती पढ़ी नहीं जा सकी। एक मिनट बाद पेज फिर से लोड करें।",
    "Live from GitHub, read at {time}":
        "GitHub से लाइव, {time} पर पढ़ा गया",
    "Without {count} Mac Add-On downloads fetched automatically (see below)":
        "अपने-आप डाउनलोड हुए {count} Mac Add-On downloads के बिना (नीचे देखें)",
    // links between the pages (website link map)
    'Installer blocked by an antivirus, or no <em>Tapir</em> menu after installing? <a href="../help/">Troubleshooting</a> has the checks.':
        'Antivirus ने installer रोक दिया, या install के बाद <em>Tapir</em> menu नहीं दिखता? <a href="../help/">समस्या निवारण</a> में जाँचें दी गई हैं।',
    'See what comes next': 'देखें आगे क्या आ रहा है'
});
