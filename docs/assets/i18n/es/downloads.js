/* Español: the Downloads page (downloads/index.html). See ../README.md.
   File names, the installer's own labels (Install for me) and Windows and Mac stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    "Download Tapir for Archicad | Tapir":
        "Descargar Tapir para Archicad | Tapir",
    "Download the Tapir Installer for Windows or macOS, and see how often Tapir is downloaded: live, and per day, per file, per Archicad version and per Tapir version.":
        "Descargue el Tapir Installer para Windows o macOS y vea cuántas veces se descarga Tapir: en directo, y por día, por archivo, por versión de Archicad y por versión de Tapir.",
    "<a href=\"../\">Tapir</a> / <a href=\"../community/\">Community</a> / Downloads":
        "<a href=\"../\">Tapir</a> / <a href=\"../community/\">Comunidad</a> / Descargas",
    "Download <em>Tapir.</em>":
        "Descargar <em>Tapir.</em>",
    "The installer finds every Archicad on your computer and adds Tapir to each. Below it, how often Tapir is downloaded, counted live.":
        "El instalador encuentra cada Archicad de su ordenador y añade Tapir a cada uno. Debajo, cuántas veces se descarga Tapir, contado en directo.",
    "Get Tapir":
        "Obtener Tapir",
    "For Windows":
        "Para Windows",
    "Windows 10 or 11. <em>Install for me</em> needs no administrator rights.":
        "Windows 10 u 11. <em>Install for me</em> no necesita permisos de administrador.",
    "Download for Windows":
        "Descargar para Windows",
    "For macOS":
        "Para macOS",
    "Intel and Apple silicon. Unzip the download and open the app.":
        "Intel y Apple silicon. Descomprima la descarga y abra la aplicación.",
    "Download for macOS":
        "Descargar para macOS",
    "For Grasshopper":
        "Para Grasshopper",
    "In Rhino, open the Package Manager and search for <strong>tapir</strong>.":
        "En Rhino, abra el Package Manager y busque <strong>tapir</strong>.",
    "Read the Grasshopper guide":
        "Leer la guía de Grasshopper",
    "Tapir <span data-live-value=\"release\"></span>, for Archicad <span data-live-value=\"archicad-range\"></span>, on Windows and macOS.":
        "Tapir <span data-live-value=\"release\"></span>, para Archicad <span data-live-value=\"archicad-range\"></span>, en Windows y macOS.",
    "Prefer one Add-On file per Archicad version? Every <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest\">release</a> has them, and <a href=\"../start/#install\">Get started</a> shows how to add one by hand.":
        "¿Prefiere un archivo de Add-On por versión de Archicad? Cada <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest\">versión</a> los incluye, y <a href=\"../start/#install\">Primeros pasos</a> muestra cómo añadir uno a mano.",
    "Show how to install it for a whole office":
        "Mostrar cómo instalarlo para toda una oficina",
    "The installer also runs without its window, from a script or a deployment tool such as Intune or Jamf. Close Archicad, name only the Archicad versions your office uses, and run it as administrator:":
        "El instalador también funciona sin su ventana, desde un script o una herramienta de despliegue como Intune o Jamf. Cierre Archicad, indique solo las versiones de Archicad que usa su oficina y ejecútelo como administrador:",
    "Run as administrator in a command prompt":
        "Ejecutar como administrador en un símbolo del sistema",
    "Run in Terminal after unzipping the installer":
        "Ejecutar en Terminal tras descomprimir el instalador",
    "Installers of releases after 2.2.0 download nothing for an Archicad whose Tapir is up to date; earlier ones download the Add-On every time they run. Fetching the installer counts too, so run it only for a new release: once a day, ask <code>api.github.com/repos/ENZYME-APD/tapir-archicad-automation/releases/latest</code> for its <code>tag_name</code> and compare it with the version you installed. Never fetch the files on a timer to see whether they changed: every fetch counts as a download.":
        "Los instaladores de las versiones posteriores a 2.2.0 no descargan nada para un Archicad cuyo Tapir está actualizado; los anteriores descargan el Add-On cada vez que se ejecutan. Descargar el instalador también cuenta, así que ejecútelo solo para una nueva versión: una vez al día, pida a <code>api.github.com/repos/ENZYME-APD/tapir-archicad-automation/releases/latest</code> su <code>tag_name</code> y compárelo con la versión que instaló. Nunca descargue los archivos de forma programada para ver si han cambiado: cada descarga cuenta.",
    "Or let a script do it: <a href=\"office/tapir-office-update.ps1\" download=\"\">tapir-office-update.ps1</a> for Windows and <a href=\"office/tapir-office-update.sh\" download=\"\">tapir-office-update.sh</a> for macOS download the installer only when a new release is out, wait while Archicad is open and try a failed install again the next day, so they may run as often as you like. They download a copy of the installer of their own, so the installs they make are counted apart below.":
        "O deje que lo haga un script: <a href=\"office/tapir-office-update.ps1\" download=\"\">tapir-office-update.ps1</a> para Windows y <a href=\"office/tapir-office-update.sh\" download=\"\">tapir-office-update.sh</a> para macOS descargan el instalador solo cuando sale una versión nueva, esperan mientras Archicad está abierto y vuelven a intentar una instalación fallida al día siguiente, así que pueden ejecutarse tantas veces como quiera. Descargan una copia propia del instalador, así que las instalaciones que hacen se cuentan aparte más abajo.",
    "Run as administrator in PowerShell":
        "Ejecutar como administrador en PowerShell",
    "Run in Terminal":
        "Ejecutar en Terminal",
    "Every option, and how to let your deployment decide when users update, is in the <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation#installing-for-a-whole-office\">README</a>.":
        "Todas las opciones, y cómo hacer que su despliegue decida cuándo actualizan los usuarios, están en el <a href=\"https://github.com/ENZYME-APD/tapir-archicad-automation#installing-for-a-whole-office\">README</a>.",
    "Downloads in numbers":
        "Las descargas en cifras",
    "How often it is <em>downloaded.</em>":
        "Cuántas veces se <em>descarga.</em>",
    "Every file of every release since 2022, as GitHub counts them. A download is not a person: the Add-On's update downloads each new release again, and GitHub counts how often a file was fetched, never by whom.":
        "Cada archivo de cada versión desde 2022, tal como los cuenta GitHub. Una descarga no es una persona: la actualización del Add-On vuelve a descargar cada nueva versión, y GitHub cuenta cuántas veces se obtuvo un archivo, nunca quién.",
    "<strong class=\"callout-label\"><span aria-hidden=\"true\">⚠</span> Since 7 December 2026</strong> Many Mac Add-On files are fetched automatically, around the clock and with hardly any installer downloads, most likely by an office's own script that installs Tapir again and again. From that release on, this page counts a release's Mac Add-On files at most about 2.4 times as often as its Mac installer, as the four releases before it were downloaded, and leaves out the rest; the release page on GitHub still counts every download. If it is your script, see <a href=\"#office\">how to install it for a whole office</a>.":
        "<strong class=\"callout-label\"><span aria-hidden=\"true\">⚠</span> Desde el 7 de diciembre de 2026</strong> Muchos archivos del Add-On para Mac se descargan de forma automática, a todas horas y casi sin descargas del instalador, muy probablemente por un script propio de una oficina que instala Tapir una y otra vez. Desde esa versión, esta página cuenta los archivos del Add-On para Mac de cada versión como máximo unas 2,4 veces su instalador para Mac, como se descargaron las cuatro versiones anteriores, y deja fuera el resto; la página de la versión en GitHub sigue contando cada descarga. Si el script es suyo, vea <a href=\"#office\">cómo instalarlo para toda una oficina</a>.",
    "On Windows, the rest on a Mac":
        "En Windows, el resto en Mac",
    "<i class=\"swatch win\"></i>Windows":
        "<i class=\"swatch win\"></i>Windows",
    "<i class=\"swatch mac\"></i>Mac":
        "<i class=\"swatch mac\"></i>Mac",
    "3 months":
        "3 meses",
    "12 months":
        "12 meses",
    "Since 2022":
        "Desde 2022",
    "Downloads a day, on a square-root scale so the quiet months stay visible. GitHub keeps only totals, so before the first daily count a day shows the daily average of the release that was newest then.":
        "Descargas al día, en una escala de raíz cuadrada para que los meses tranquilos sigan visibles. GitHub solo guarda totales, así que antes del primer recuento diario un día muestra la media diaria del release más reciente en ese momento.",
    "Show the releases as a table":
        "Mostrar las versiones como tabla",
    "Release":
        "Versión",
    "Published":
        "Publicada",
    "Downloads":
        "Descargas",
    "Days as the newest":
        "Días como la más reciente",
    "A day while the newest":
        "Al día como la más reciente",
    "Where they come from":
        "De dónde vienen",
    "Which file is <em>downloaded.</em>":
        "Qué archivo se <em>descarga.</em>",
    "GitHub names only the file, so the file tells where a download came from.":
        "GitHub solo nombra el archivo, así que el archivo dice de dónde vino una descarga.",
    "By file":
        "Por archivo",
    "Add-On files":
        "Archivos de Add-On",
    "One per Archicad version and system. The installer downloads the ones it installs, on a first install and on every update.":
        "Uno por versión de Archicad y sistema. El instalador descarga los que instala, en la primera instalación y en cada actualización.",
    "Tapir Installer":
        "Tapir Installer",
    "From this page, the README and the Add-On's own update, which runs the same installer.":
        "Desde esta página, el README y la actualización del Add-On, que ejecuta el mismo instalador.",
    "Installers for office scripts":
        "Instaladores para scripts de oficina",
    "Downloaded only by the office update scripts, once per computer and release: the installs they made.":
        "Descargados solo por los scripts de actualización de oficina, una vez por equipo y versión: las instalaciones que hicieron.",
    "Installers from the release page":
        "Instaladores de la página de la versión",
    "The installers with the version in their name, linked only from each release's page.":
        "Los instaladores con la versión en el nombre, enlazados solo desde la página de cada versión.",
    "Other files":
        "Otros archivos",
    "Files of older releases, such as the first Grasshopper plugin.":
        "Archivos de versiones antiguas, como el primer plugin de Grasshopper.",
    "By Archicad version":
        "Por versión de Archicad",
    "The Add-On files of every release, Windows and Mac.":
        "Los archivos de Add-On de todas las versiones, Windows y Mac.",
    "Next step":
        "Siguiente paso",
    "Get started":
        "Primeros pasos",
    "Install it and run your first script":
        "Instálelo y ejecute su primer script",
    "The guide goes from the installer to a script that changes your project.":
        "La guía va del instalador a un script que cambia su proyecto.",
    "Open the guide":
        "Abrir la guía",
    "{sign}{diff} in {days} days":
        "{sign}{diff} en {days} días",
    "{sign}{diff} in 1 day":
        "{sign}{diff} en 1 día",
    "A day for the newest release, {tag}":
        "Al día para la versión más reciente, {tag}",
    "Releases since {month}":
        "Versiones desde {month}",
    "Downloads a day, Windows and Mac stacked, {first} to {last}. The table below lists every release.":
        "Descargas al día, Windows y Mac apilados, del {first} al {last}. La tabla de abajo lista cada versión.",
    "Release {tag}, {from} to {to}":
        "Versión {tag}, del {from} al {to}",
    "{from} to {to}":
        "Del {from} al {to}",
    "Total":
        "Total",
    "Time span":
        "Periodo",
    "Downloads chart. Left and Right arrow keys read the numbers one step at a time, Home and End jump to the first and last, Esc hides them.":
        "Gráfico de descargas. Las flechas izquierda y derecha leen las cifras paso a paso, Inicio y Fin saltan al primero y al último, Esc las oculta.",
    "Archicad {version}":
        "Archicad {version}",
    "Live from GitHub, read at {time}: {diff} since the count at {since}":
        "En directo desde GitHub, leído a las {time}: {diff} desde el recuento de las {since}",
    "By Tapir version":
        "Por versión de Tapir",
    "The Windows and Mac files of each release, the newest first.":
        "Los archivos de Windows y Mac de cada versión, la más reciente primero.",
    "Show all {count} releases":
        "Mostrar las {count} versiones",
    "Show the newest {count}":
        "Mostrar las {count} más recientes",
    "Reading the download counts…":
        "Leyendo las cifras de descargas…",
    "The download counts could not be read. Reload the page in a minute.":
        "No se pudieron leer las cifras de descargas. Vuelva a cargar la página en un minuto.",
    "Live from GitHub, read at {time}":
        "En directo desde GitHub, leído a las {time}",
    "Without {count} Mac Add-On downloads fetched automatically (see below)":
        "Sin {count} descargas del Add-On para Mac hechas de forma automática (vea abajo)",
    // links between the pages (website link map)
    'Installer blocked by an antivirus, or no <em>Tapir</em> menu after installing? <a href="../help/">Troubleshooting</a> has the checks.':
        '¿Un antivirus bloquea el instalador, o no aparece el menú <em>Tapir</em> tras instalar? La <a href="../help/">Solución de problemas</a> tiene las comprobaciones.',
    'See what comes next': 'Ver lo que viene'
});
