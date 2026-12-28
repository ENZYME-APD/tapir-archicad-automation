/* Italiano: the Downloads page (downloads/index.html). See ../README.md.
   File names, the installer's own labels (Install for me) and Windows and Mac stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    "Download Tapir for Archicad | Tapir":
        "Scarica Tapir per Archicad | Tapir",
    "Download the Tapir Installer for Windows or macOS, and see how often Tapir is downloaded: live, and per day, per file, per Archicad version and per Tapir version.":
        "Scarica il Tapir Installer per Windows o macOS e guarda quante volte Tapir viene scaricato: in tempo reale, e al giorno, per file, per versione di Archicad e per versione di Tapir.",
    "<a href=\"../\">Tapir</a> / <a href=\"../community/\">Community</a> / Downloads":
        "<a href=\"../\">Tapir</a> / <a href=\"../community/\">Community</a> / Download",
    "Download <em>Tapir.</em>":
        "Scarica <em>Tapir.</em>",
    "The installer finds every Archicad on your computer and adds Tapir to each. Below it, how often Tapir is downloaded, counted live.":
        "L'installer trova ogni Archicad sul tuo computer e aggiunge Tapir a ciascuno. Sotto, quante volte Tapir viene scaricato, contato in tempo reale.",
    "Get Tapir":
        "Ottieni Tapir",
    "For Windows":
        "Per Windows",
    "Windows 10 or 11. <em>Install for me</em> needs no administrator rights.":
        "Windows 10 o 11. <em>Install for me</em> non richiede diritti di amministratore.",
    "Download for Windows":
        "Scarica per Windows",
    "For macOS":
        "Per macOS",
    "Intel and Apple silicon. Unzip the download and open the app.":
        "Intel e Apple silicon. Decomprimi il download e apri l'app.",
    "Download for macOS":
        "Scarica per macOS",
    "For Grasshopper":
        "Per Grasshopper",
    "In Rhino, open the Package Manager and search for <strong>tapir</strong>.":
        "In Rhino, apri il Package Manager e cerca <strong>tapir</strong>.",
    "Read the Grasshopper guide":
        "Leggi la guida Grasshopper",
    "Tapir <span data-live-value=\"release\"></span>, for Archicad <span data-live-value=\"archicad-range\"></span>, on Windows and macOS.":
        "Tapir <span data-live-value=\"release\"></span>, per Archicad <span data-live-value=\"archicad-range\"></span>, su Windows e macOS.",
    "Prefer one Add-On file per Archicad version? Every <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest\">release</a> has them, and <a href=\"../start/#install\">Get started</a> shows how to add one by hand.":
        "Preferisci un file Add-On per versione di Archicad? Ogni <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest\">release</a> li contiene, e <a href=\"../start/#install\">Inizia</a> mostra come aggiungerne uno a mano.",
    "Show how to install it for a whole office":
        "Mostra come installarlo per un intero studio",
    "The installer also runs without its window, from a script or a deployment tool such as Intune or Jamf. Close Archicad, name only the Archicad versions your office uses, and run it as administrator:":
        "L'installer funziona anche senza la sua finestra, da uno script o da uno strumento di distribuzione come Intune o Jamf. Chiudi Archicad, indica solo le versioni di Archicad che usa il tuo studio ed eseguilo come amministratore:",
    "Run as administrator in a command prompt":
        "Esegui come amministratore nel prompt dei comandi",
    "Run in Terminal after unzipping the installer":
        "Esegui nel Terminale dopo aver decompresso l'installer",
    "Installers of releases after 2.2.0 download nothing for an Archicad whose Tapir is up to date; earlier ones download the Add-On every time they run. Fetching the installer counts too, so run it only for a new release: once a day, ask <code>api.github.com/repos/ENZYME-APD/tapir-archicad-automation/releases/latest</code> for its <code>tag_name</code> and compare it with the version you installed. Never fetch the files on a timer to see whether they changed: every fetch counts as a download.":
        "Gli installer delle release successive alla 2.2.0 non scaricano nulla per un Archicad il cui Tapir è aggiornato; quelli precedenti scaricano l'Add-On a ogni esecuzione. Anche scaricare l'installer conta, quindi eseguilo solo per una nuova release: una volta al giorno, chiedi a <code>api.github.com/repos/ENZYME-APD/tapir-archicad-automation/releases/latest</code> il suo <code>tag_name</code> e confrontalo con la versione che hai installato. Non scaricare mai i file a intervalli regolari per vedere se sono cambiati: ogni download viene contato.",
    "Or let a script do it: <a href=\"office/tapir-office-update.ps1\" download=\"\">tapir-office-update.ps1</a> for Windows and <a href=\"office/tapir-office-update.sh\" download=\"\">tapir-office-update.sh</a> for macOS download the installer only when a new release is out, wait while Archicad is open and try a failed install again the next day, so they may run as often as you like. They download a copy of the installer of their own, so the installs they make are counted apart below.":
        "Oppure lasciatelo fare a uno script: <a href=\"office/tapir-office-update.ps1\" download=\"\">tapir-office-update.ps1</a> per Windows e <a href=\"office/tapir-office-update.sh\" download=\"\">tapir-office-update.sh</a> per macOS scaricano l'installer solo quando esce una nuova release, aspettano finché Archicad è aperto e riprovano un'installazione non riuscita solo il giorno dopo, quindi possono girare tutte le volte che volete. Scaricano una copia dell'installer tutta loro, così le installazioni che fanno sono contate a parte qui sotto.",
    "Run as administrator in PowerShell":
        "Eseguire come amministratore in PowerShell",
    "Run in Terminal":
        "Eseguire nel Terminale",
    "Every option, and how to let your deployment decide when users update, is in the <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation#installing-for-a-whole-office\">README</a>.":
        "Tutte le opzioni, e come far decidere alla tua distribuzione quando gli utenti aggiornano, sono nel <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation#installing-for-a-whole-office\">README</a>.",
    "Downloads in numbers":
        "I download in numeri",
    "How often it is <em>downloaded.</em>":
        "Quante volte viene <em>scaricato.</em>",
    "Every file of every release since 2022, as GitHub counts them. A download is not a person: the Add-On's update downloads each new release again, and GitHub counts how often a file was fetched, never by whom.":
        "Ogni file di ogni release dal 2022, come li conta GitHub. Un download non è una persona: l'aggiornamento dell'Add-On riscarica ogni nuova release, e GitHub conta quante volte un file è stato scaricato, mai da chi.",
    "<strong class=\"callout-label\"><span aria-hidden=\"true\">⚠</span> Since 7 December 2026</strong> Many Mac Add-On files are fetched automatically, around the clock and with hardly any installer downloads, most likely by an office's own script that installs Tapir again and again. From that release on, this page counts a release's Mac Add-On files at most about 2.4 times as often as its Mac installer, as the four releases before it were downloaded, and leaves out the rest; the release page on GitHub still counts every download. If it is your script, see <a href=\"#office\">how to install it for a whole office</a>.":
        "<strong class=\"callout-label\"><span aria-hidden=\"true\">⚠</span> Dal 7 dicembre 2026</strong> Molti file dell'Add-On per Mac vengono scaricati automaticamente, a tutte le ore e quasi senza download dell'installer, molto probabilmente da uno script di uno studio che installa Tapir più e più volte. Da quella release, questa pagina conta i file dell'Add-On per Mac di una release al massimo circa 2,4 volte il suo installer per Mac, come sono state scaricate le quattro release precedenti, e lascia fuori il resto; la pagina della release su GitHub conta ancora ogni download. Se lo script è vostro, vedete <a href=\"#office\">come installarlo per un intero studio</a>.",
    "On Windows, the rest on a Mac":
        "Su Windows, il resto su Mac",
    "<i class=\"swatch win\"></i>Windows":
        "<i class=\"swatch win\"></i>Windows",
    "<i class=\"swatch mac\"></i>Mac":
        "<i class=\"swatch mac\"></i>Mac",
    "3 months":
        "3 mesi",
    "12 months":
        "12 mesi",
    "Since 2022":
        "Dal 2022",
    "Downloads a day, on a square-root scale so the quiet months stay visible. GitHub keeps only totals, so before the first daily count a day shows the daily average of the release that was newest then.":
        "Download al giorno, su una scala a radice quadrata perché i mesi tranquilli restino visibili. GitHub tiene solo i totali, quindi prima del primo conteggio giornaliero un giorno mostra la media giornaliera della release più recente in quel momento.",
    "Show the releases as a table":
        "Mostra le release come tabella",
    "Release":
        "Release",
    "Published":
        "Pubblicata",
    "Downloads":
        "Download",
    "Days as the newest":
        "Giorni come la più recente",
    "A day while the newest":
        "Al giorno come la più recente",
    "Where they come from":
        "Da dove arrivano",
    "Which file is <em>downloaded.</em>":
        "Quale file viene <em>scaricato.</em>",
    "GitHub names only the file, so the file tells where a download came from.":
        "GitHub nomina solo il file, quindi è il file a dire da dove è arrivato un download.",
    "By file":
        "Per file",
    "Add-On files":
        "File Add-On",
    "One per Archicad version and system. The installer downloads the ones it installs, on a first install and on every update.":
        "Uno per versione di Archicad e sistema. L'installer scarica quelli che installa, alla prima installazione e a ogni aggiornamento.",
    "Tapir Installer":
        "Tapir Installer",
    "From this page, the README and the Add-On's own update, which runs the same installer.":
        "Da questa pagina, dal README e dall'aggiornamento dell'Add-On, che avvia lo stesso installer.",
    "Installers for office scripts":
        "Installer per gli script di studio",
    "Downloaded only by the office update scripts, once per computer and release: the installs they made.":
        "Scaricati solo dagli script di aggiornamento per studi, una volta per computer e release: le installazioni che hanno fatto.",
    "Installers from the release page":
        "Installer dalla pagina della release",
    "The installers with the version in their name, linked only from each release's page.":
        "Gli installer con la versione nel nome, collegati solo dalla pagina di ogni release.",
    "Other files":
        "Altri file",
    "Files of older releases, such as the first Grasshopper plugin.":
        "File di release più vecchie, come il primo plugin Grasshopper.",
    "By Archicad version":
        "Per versione di Archicad",
    "The Add-On files of every release, Windows and Mac.":
        "I file Add-On di tutte le release, Windows e Mac.",
    "Next step":
        "Passo successivo",
    "Get started":
        "Inizia",
    "Install it and run your first script":
        "Installalo ed esegui il tuo primo script",
    "The guide goes from the installer to a script that changes your project.":
        "La guida va dall'installer a uno script che modifica il tuo progetto.",
    "Open the guide":
        "Apri la guida",
    "{sign}{diff} in {days} days":
        "{sign}{diff} in {days} giorni",
    "{sign}{diff} in 1 day":
        "{sign}{diff} in 1 giorno",
    "A day for the newest release, {tag}":
        "Al giorno per la release più recente, {tag}",
    "Releases since {month}":
        "Release dal {month}",
    "Downloads a day, Windows and Mac stacked, {first} to {last}. The table below lists every release.":
        "Download al giorno, Windows e Mac impilati, dal {first} al {last}. La tabella sotto elenca ogni release.",
    "Release {tag}, {from} to {to}":
        "Release {tag}, dal {from} al {to}",
    "{from} to {to}":
        "Dal {from} al {to}",
    "Total":
        "Totale",
    "Time span":
        "Periodo",
    "Downloads chart. Left and Right arrow keys read the numbers one step at a time, Home and End jump to the first and last, Esc hides them.":
        "Grafico dei download. Le frecce sinistra e destra leggono i numeri un passo alla volta, Home e Fine saltano al primo e all'ultimo, Esc li nasconde.",
    "Archicad {version}":
        "Archicad {version}",
    "Live from GitHub, read at {time}: {diff} since the count at {since}":
        "In tempo reale da GitHub, letto alle {time}: {diff} dal conteggio delle {since}",
    "By Tapir version":
        "Per versione di Tapir",
    "The Windows and Mac files of each release, the newest first.":
        "I file Windows e Mac di ogni release, la più recente per prima.",
    "Show all {count} releases":
        "Mostra tutte le {count} release",
    "Show the newest {count}":
        "Mostra le {count} più recenti",
    "Reading the download counts…":
        "Lettura dei conteggi dei download…",
    "The download counts could not be read. Reload the page in a minute.":
        "Non è stato possibile leggere i conteggi dei download. Ricarica la pagina tra un minuto.",
    "Live from GitHub, read at {time}":
        "In tempo reale da GitHub, letto alle {time}",
    "Without {count} Mac Add-On downloads fetched automatically (see below)":
        "Senza {count} download dell'Add-On per Mac scaricati automaticamente (vedete sotto)",
    // links between the pages (website link map)
    'Installer blocked by an antivirus, or no <em>Tapir</em> menu after installing? <a href="../help/">Troubleshooting</a> has the checks.':
        'Installer bloccato da un antivirus, o nessun menu <em>Tapir</em> dopo l\'installazione? La <a href="../help/">Risoluzione dei problemi</a> ha i controlli.',
    'See what comes next': 'Guarda cosa arriva'
});
