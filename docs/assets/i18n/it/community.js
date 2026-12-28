/* Italiano: the Community page (community/index.html, with the texts community/community.js reads
   from it). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad automation community | Tapir': 'Community dell\'automazione di Archicad | Tapir',
    'Ask on Discord, report a bug, test a fix in your Archicad: how Tapir\'s community and its bots turn a report into a release, and how the project grew.':
        'Chiedi su Discord, segnala un bug, prova una correzione nel tuo Archicad: come la community di Tapir e i suoi bot trasformano una segnalazione in una release, e come è cresciuto il progetto.',
    '<a href="../">Tapir</a> / Community': '<a href="../">Tapir</a> / Community',
    'Ask. Report. <em>Test.</em>': 'Chiedi. Segnala. <em>Prova.</em>',
    'Architects, developers and the maintainers in one place. Bugs and ideas become fixes that someone with your Archicad version tests before they ship.':
        'Architetti, sviluppatori e maintainer in un unico posto. Bug e idee diventano correzioni che qualcuno con la tua versione di Archicad prova prima che vengano pubblicate.',

    // Where to find us
    'Where to find us': 'Dove trovarci',
    'Ask anything': 'Chiedi qualsiasi cosa',
    'Architects, developers and the maintainers, in one server. Show what you made and talk with the people who build Tapir.':
        'Architetti, sviluppatori e maintainer, in un unico server. Mostra quello che hai fatto e parla con le persone che sviluppano Tapir.',
    'Join Discord': 'Entra su Discord',
    'Learn the API': 'Impara l\'API',
    'A video series from the first command to full workflows.': 'Una serie di video, dal primo comando a workflow completi.',
    'Watch the tutorials': 'Guarda i tutorial',
    'AI assistants': 'Assistenti IA',
    'Talk to your model': 'Parla con il tuo modello',
    'MCP servers let Claude and other assistants read and change a project through Tapir.':
        'I server MCP permettono a Claude e ad altri assistenti di leggere e modificare un progetto tramite Tapir.',

    // How the bots work
    'From report to release': 'Dalla segnalazione alla release',
    'How the bots <em>work.</em>': 'Come lavorano <em>i bot.</em>',
    'Most fixes are written by bots and checked by people. The maintainers set the rules and can stop any change; you decide whether a fix works in your Archicad.':
        'La maggior parte delle correzioni è scritta dai bot e controllata dalle persone. I maintainer stabiliscono le regole e possono fermare qualsiasi modifica; sei tu a decidere se una correzione funziona nel tuo Archicad.',
    '<b aria-hidden="true">1</b><strong>Post it</strong><span>Describe the bug or idea on Discord or GitHub. A GitHub account is not needed on Discord.</span>':
        '<b aria-hidden="true">1</b><strong>Pubblicalo</strong><span>Descrivi il bug o l\'idea su Discord o su GitHub. Su Discord non serve un account GitHub.</span>',
    '<b aria-hidden="true">2</b><strong>An issue</strong><span>Every half hour, Discord posts that read like a bug report or a feature request become GitHub issues, and the bot replies with the link.</span>':
        '<b aria-hidden="true">2</b><strong>Una issue</strong><span>Ogni mezz\'ora, i messaggi su Discord che sembrano una segnalazione di bug o una richiesta di funzionalità diventano issue su GitHub, e il bot risponde con il link.</span>',
    '<b aria-hidden="true">3</b><strong>A draft fix</strong><span>The issue bot answers, asks for what it is missing, or writes the fix and opens a pull request. It is built for every Archicad version and reviewed.</span>':
        '<b aria-hidden="true">3</b><strong>Una bozza di correzione</strong><span>Il bot delle issue risponde, chiede quello che gli manca, oppure scrive la correzione e apre una pull request. Viene compilata per ogni versione di Archicad e revisionata.</span>',
    '<b aria-hidden="true">5</b><strong>Released</strong><span>Green and reviewed, it is merged three days later unless a maintainer stops it, and ships in Monday\'s <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases">release</a>.</span>':
        '<b aria-hidden="true">5</b><strong>Pubblicata</strong><span>Verde e revisionata, viene unita tre giorni dopo, a meno che un maintainer non la fermi, ed esce nella <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases">release</a> del lunedì.</span>',

    // Report and test
    'Report and test': 'Segnala e prova',
    'Report': 'Segnala',
    'How to report a bug': 'Come segnalare un bug',
    'Post it on Discord or open an issue on GitHub; both reach the same place. A report that can be fixed in one go says:':
        'Pubblicalo su Discord o apri una issue su GitHub; arrivano entrambi nello stesso posto. Una segnalazione che si può correggere in un colpo solo indica:',
    'your Archicad version and build, and its language (for example 29.0.0 (3100) INT);':
        'la tua versione e build di Archicad, e la sua lingua (per esempio 29.0.0 (3100) INT);',
    'your Tapir version (the <em>About Tapir</em> dialog shows it);':
        'la tua versione di Tapir (la mostra la finestra <em>About Tapir</em>);',
    'what you did: the script or Grasshopper definition, or the command and the JSON you sent;':
        'cosa hai fatto: lo script o la definizione Grasshopper, oppure il comando e il JSON che hai inviato;',
    'what you expected and what happened instead, with the error message;':
        'cosa ti aspettavi e cosa è successo invece, con il messaggio di errore;',
    'whether the project is a Teamwork project, and which libraries are loaded, when it matters.':
        'se il progetto è un progetto Teamwork e quali librerie sono caricate, quando conta.',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Public</strong> Issues and Discord channels are public. Leave out client names, project names and file paths you don\'t want to share.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> Pubblico</strong> Le issue e i canali Discord sono pubblici. Non inserire nomi di clienti, nomi di progetti e percorsi di file che non vuoi condividere.',
    'Open an issue on GitHub': 'Apri una issue su GitHub',
    'Post on Discord': 'Scrivi su Discord',
    'Test': 'Prova',
    'How to test a fix': 'Come provare una correzione',
    'A fix is only known to work once someone has run it in Archicad. The bots can build Tapir but cannot run Archicad, so your test is what matters most.':
        'Si sa che una correzione funziona solo quando qualcuno l\'ha eseguita in Archicad. I bot possono compilare Tapir ma non eseguire Archicad, quindi la tua prova è ciò che conta di più.',
    'Open the pull request linked from your issue. A comment on it lists the downloads, one per Archicad version and platform. Downloading needs a GitHub login.':
        'Apri la pull request collegata alla tua issue. Un commento elenca i download, uno per versione di Archicad e piattaforma. Per scaricare serve l\'accesso a GitHub.',
    'Unzip the download for your Archicad version. On macOS it holds another zip with the <code>.bundle</code>.':
        'Decomprimi il download per la tua versione di Archicad. Su macOS contiene un altro zip con il <code>.bundle</code>.',
    'In Archicad, open <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, remove or disable the installed Tapir, then <em>Add</em> the <code>.apx</code> (Windows) or <code>.bundle</code> (macOS) and click OK.':
        'In Archicad, apri <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, rimuovi o disattiva il Tapir installato, poi aggiungi con <em>Add</em> il file <code>.apx</code> (Windows) o il <code>.bundle</code> (macOS) e fai clic su OK.',
    'Do what went wrong before, in a copy of your project.':
        'Rifai quello che prima non funzionava, in una copia del tuo progetto.',
    'Say on the pull request whether it works and fixes your case. Afterwards, put your installed Tapir back the same way.':
        'Scrivi sulla pull request se funziona e risolve il tuo caso. Dopo, rimetti allo stesso modo il Tapir che avevi installato.',

    // Momentum (community.js fills in the numbers)
    '{sign}{diff} in {days} days': '{sign}{diff} in {days} giorni',
    'Momentum': 'Slancio',
    'Commits': 'Commit',
    'Discord messages': 'Messaggi su Discord',
    'Discord members <span class="change"></span>': 'Membri di Discord <span class="change"></span>',
    'People taking part, last 12 months': 'Persone che partecipano, ultimi 12 mesi',
    'Top contributors': 'Principali contributori',
    'Counted: commits (co-authors included), issues they reported that a merged fix closed, and pull requests they tested in Archicad (passed or failed). Tap a name to see what their work brought to Tapir. Much of Tapir is written with AI assistants, and each profile says how much of a person\'s work one wrote.':
        'Si contano i commit (coautori inclusi), le issue segnalate che una correzione unita ha chiuso e le pull request provate in Archicad (riuscite o no). Tocca un nome per vedere che cosa il suo lavoro ha portato a Tapir. Gran parte di Tapir è scritta con assistenti IA, e ogni profilo dice quanta parte del lavoro di una persona ne ha scritta uno.',
    '{count} commit': '{count} commit',
    '{count} commits': '{count} commit',
    '{count} report': '{count} segnalazione',
    '{count} reports': '{count} segnalazioni',
    '{count} test': '{count} test',
    '{count} tests': '{count} test',
    'Contributing since {month}': 'Contribuisce dal {month}',
    'Maintainer': 'Maintainer',
    'Contributor': 'Contributore',
    'Member': 'Membro',
    'Maintainer: reviews and merges changes': 'Maintainer: rivede e unisce le modifiche',
    'Contributor: work merged into Tapir': 'Contributore: lavoro unito in Tapir',
    'Member: reports problems and tests changes': 'Membro: segnala problemi e prova le modifiche',
    'Maintainer since {month}.': 'Maintainer da {month}.',
    'GitHub profile': 'Profilo GitHub',
    'Their pull requests': 'Le sue pull request',
    'Support on GitHub Sponsors': 'Sostieni su GitHub Sponsors',
    'Support the people behind Tapir': 'Sostieni le persone dietro Tapir',
    'Tapir is free and open source. These contributors and script authors take support on GitHub Sponsors: it goes to them directly, not to the project.':
        'Tapir è gratuito e open source. Questi contributori e autori di script accettano sostegno su GitHub Sponsors: va direttamente a loro, non al progetto.',
    'shipped in {count} release': 'distribuito in {count} versione',
    'shipped in {count} releases': 'distribuito in {count} versioni',
    'Added {count} Archicad automation command, covering {areas}.': 'Ha aggiunto {count} comando di automazione di Archicad, per {areas}.',
    'Added {count} Archicad automation commands, covering {areas}.': 'Ha aggiunto {count} comandi di automazione di Archicad, per {areas}.',
    'Added {count} Archicad automation command.': 'Ha aggiunto {count} comando di automazione di Archicad.',
    'Added {count} Archicad automation commands.': 'Ha aggiunto {count} comandi di automazione di Archicad.',
    'Asked for {count} Archicad automation command, covering {areas}, which Tapir\'s issue bot then built.': 'Ha chiesto {count} comando di automazione di Archicad, per {areas}, che il bot delle issue di Tapir ha poi creato.',
    'Asked for {count} Archicad automation commands, covering {areas}, which Tapir\'s issue bot then built.': 'Ha chiesto {count} comandi di automazione di Archicad, per {areas}, che il bot delle issue di Tapir ha poi creato.',
    'Asked for {count} Archicad automation command, which Tapir\'s issue bot then built.': 'Ha chiesto {count} comando di automazione di Archicad, che il bot delle issue di Tapir ha poi creato.',
    'Asked for {count} Archicad automation commands, which Tapir\'s issue bot then built.': 'Ha chiesto {count} comandi di automazione di Archicad, che il bot delle issue di Tapir ha poi creato.',
    'Added {count} Grasshopper component, so designers can drive Archicad from Rhino without code.': 'Ha aggiunto {count} componente Grasshopper, per guidare Archicad da Rhino senza codice.',
    'Added {count} Grasshopper components, so designers can drive Archicad from Rhino without code.': 'Ha aggiunto {count} componenti Grasshopper, per guidare Archicad da Rhino senza codice.',
    'Asked for {count} Grasshopper component, which the issue bot then built.': 'Ha chiesto {count} componente Grasshopper, che il bot delle issue ha poi creato.',
    'Asked for {count} Grasshopper components, which the issue bot then built.': 'Ha chiesto {count} componenti Grasshopper, che il bot delle issue ha poi creato.',
    'Shared the automation script {names} with every Tapir user.': 'Ha condiviso lo script di automazione {names} con tutti gli utenti di Tapir.',
    'Shared {count} automation scripts with every Tapir user: {names}.': 'Ha condiviso {count} script di automazione con tutti gli utenti di Tapir: {names}.',
    '{count} more': 'altri {count}',
    'Tested {count} change in their own Archicad before it was released.': 'Ha provato {count} modifica nel proprio Archicad prima del rilascio.',
    'Tested {count} changes in their own Archicad before they were released.': 'Ha provato {count} modifiche nel proprio Archicad prima del rilascio.',
    'Raised {count} issue that a merged change then resolved.': 'Ha aperto {count} issue, poi risolta da una modifica unita.',
    'Raised {count} issues that merged changes then resolved.': 'Ha aperto {count} issue, poi risolte da modifiche unite.',
    'Opened {count} pull request that was merged into Tapir.': 'Ha aperto {count} pull request, unita in Tapir.',
    'Opened {count} pull requests that were merged into Tapir.': 'Ha aperto {count} pull request, unite in Tapir.',
    'Largest pull requests': 'Pull request più grandi',
    '{percent}% of their commits were written with an AI assistant such as Claude Code.': 'Il {percent}% dei suoi commit è stato scritto con un assistente IA come Claude Code.',
    'Release highlight: {text}': 'Novità principale della versione: {text}',
    'Worked on': 'Ha lavorato su',
    'Archicad and the add-on': 'Archicad e l\'add-on',
    'projects': 'progetti',
    'custom data': 'dati personalizzati',
    'elements': 'elementi',
    'groups': 'gruppi',
    'favorites': 'preferiti',
    'properties': 'proprietà',
    'classifications': 'classificazioni',
    'attributes': 'attributi',
    'library parts': 'oggetti di libreria',
    'views, layouts and the Navigator': 'viste, layout e il Navigatore',
    'graphic overrides': 'sostituzioni grafiche',
    'issues and BCF': 'issue e BCF',
    'revisions': 'revisioni',
    'design options': 'opzioni di progetto',
    'keynotes': 'note chiave',
    'project data': 'dati del progetto',
    'structural analysis': 'analisi strutturale',
    'solid element operations': 'operazioni sugli elementi solidi',
    'script dialogs': 'finestre di dialogo degli script',
    'developer tools': 'strumenti per sviluppatori',
    'Archicad Add-On': 'Add-on di Archicad',
    'Grasshopper plugin': 'Plugin Grasshopper',
    'Scripts': 'Script',
    'Installer': 'Programma di installazione',
    'Tests in Archicad': 'Test in Archicad',
    'Build and bots': 'Build e bot',
    'Website': 'Sito web',

    // Growth
    'Commits, issues and pull requests, and Discord messages per month, stacked, with the number of Discord members as a line, {first} to {last}. The table below lists every number.':
        'Commit, issue e pull request, e messaggi su Discord al mese, impilati, con il numero di membri di Discord come linea, da {first} a {last}. La tabella sotto riporta tutti i numeri.',
    'Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec': 'gen feb mar apr mag giu lug ago set ott nov dic',
    '{month} {year}': '{month} {year}',
    'Growth': 'Crescita',
    'Total': 'Totale',
    'Growth chart. Left and Right arrow keys read the numbers month by month, Home and End jump to the first and last month, Esc hides them.':
        'Grafico della crescita. Le frecce sinistra e destra leggono i numeri mese per mese, Home e Fine saltano al primo e all’ultimo mese, Esc li nasconde.',
    'Growth since <em>2022.</em>': 'La crescita dal <em>2022.</em>',
    'Everything that happens around Tapir each month, from the first commit at Enzyme to today. Only numbers are collected, never the text of a message.':
        'Tutto quello che succede intorno a Tapir ogni mese, dal primo commit in Enzyme a oggi. Si raccolgono solo numeri, mai il testo di un messaggio.',
    '<i class="swatch layer-commits"></i>Commits': '<i class="swatch layer-commits"></i>Commit',
    '<i class="swatch layer-github"></i>Issues and pull requests': '<i class="swatch layer-github"></i>Issue e pull request',
    '<i class="swatch layer-discordMessages"></i>Discord messages': '<i class="swatch layer-discordMessages"></i>Messaggi su Discord',
    '<i class="swatch swatch-line"></i>Discord members, right scale': '<i class="swatch swatch-line"></i>Membri di Discord, scala a destra',
    'Per month, stacked, on a square-root scale so the early years stay visible. Commits by people, without merges and bots; Discord messages include threads and forum posts. Discord members are the people in the server at the end of each month, counted by when they joined; people who later left are not included.':
        'Al mese, impilati, su una scala a radice quadrata perché i primi anni restino visibili. Commit di persone, senza merge e bot; i messaggi su Discord comprendono thread e post del forum. I membri di Discord sono le persone presenti nel server alla fine di ogni mese, contate in base a quando sono entrate; chi è uscito in seguito non è incluso.',
    'Show the numbers as a table': 'Mostra i numeri in una tabella',
    'Month': 'Mese',
    'Issues opened': 'Issue aperte',
    'Pull requests merged': 'Pull request unite',
    'Discord members': 'Membri di Discord',

    // Help build it
    'Help build it': 'Aiuta a costruirlo',
    'Made a script your office uses? Share it, and any office can install it from the palette.':
        'Hai fatto uno script che usa il tuo studio? Condividilo, e qualsiasi studio potrà installarlo dalla palette.',
    'How to share': 'Come condividere',
    'Ask for a feature': 'Chiedi una funzionalità',
    'How features are requested, and what is being asked for now.': 'Come si richiedono le funzionalità e cosa viene chiesto adesso.',
    'See the roadmap': 'Guarda la roadmap',
    'Code': 'Codice',
    'Write a command': 'Scrivi un comando',
    'Get involved': 'Partecipa',
    'We\'re building a motivated, diverse community around Archicad automation.':
        'Stiamo costruendo una community motivata e varia intorno all\'automazione di Archicad.',
    'Say hello on Discord, and tell us what you automate in Archicad.':
        'Passa a salutare su Discord e raccontaci cosa automatizzi in Archicad.',
    'Join the Discord': 'Entra nel Discord',

    // On the map (user-map.js)
    "On the map": "Sulla mappa",
    "Where Tapir is <em>used.</em>": "Dove si usa <em>Tapir.</em>",
    "The towns people named on Discord, counted per town: never a name or a message. Type <code>/where</code> and your town in any Discord channel to put it on the map.": "Le città indicate dalle persone su Discord, contate per città: mai un nome o un messaggio. Scrivi <code>/where</code> e la tua città in un qualsiasi canale Discord per metterla sulla mappa.",
    "People on the map": "Persone sulla mappa",
    "Countries": "Paesi",
    "Towns": "Città",
    "Continents": "Continenti",
    "A dot per town, larger where more people are. Land: Natural Earth.": "Un punto per città, più grande dove ci sono più persone. Terre: Natural Earth.",
    "Add your town on Discord": "Aggiungi la tua città su Discord",
    "Show the countries": "Mostra i paesi",
    "Hide the countries": "Nascondi i paesi",
    "{place}, {country}: {count} person": "{place}, {country}: {count} persona",
    "{place}, {country}: {count} people": "{place}, {country}: {count} persone",
    "{count} person": "{count} persona",
    "{count} people": "{count} persone",
    "World map of where people use Tapir: {people} people in {countries} countries. The list below names every country.": "Mappa del mondo di dove si usa Tapir: {people} persone in {countries} paesi. L'elenco sotto nomina ogni paese.",

    // The community test runner, easier to find
    '<b aria-hidden="true">4</b><strong>You test</strong><span>A comment on the pull request links the built add-on and asks the person who reported it to try it. Testers\' <a href="../test/">community test runners</a> try it in Archicad too, and post the result.</span>':
        '<b aria-hidden="true">4</b><strong>Tu provi</strong><span>Un commento sulla pull request mette il link all\'add-on compilato e chiede a chi ha fatto la segnalazione di provarlo. Anche i <a href="../test/">community test runners</a> dei tester lo provano in Archicad e pubblicano il risultato.</span>',
    'Testing often? The <a href="../test/">community test runner</a> tests open pull requests on your own Archicad while it is closed, leaves your Tapir in place and posts the result. It runs on Windows and macOS and needs Python and a GitHub account.':
        'Provi spesso? Il <a href="../test/">community test runner</a> prova le pull request aperte sul tuo Archicad mentre è chiuso, lascia al suo posto il tuo Tapir e pubblica il risultato. Funziona su Windows e macOS e richiede Python e un account GitHub.',
    'Test on your computer': 'Prova sul tuo computer',
    'Lend your Archicad while you are away from it: the test runner tries new fixes in it and posts what it finds.':
        'Presta il tuo Archicad quando non lo usi: il test runner vi prova le nuove correzioni e pubblica cosa trova.',
    'Set up the runner': 'Configura il runner',
    // Drawings
    'The About Tapir dialog':
        'La finestra About Tapir',
    '<strong>Tapir &gt; About Tapir...</strong> shows the version to put in the report.':
        '<strong>Tapir &gt; About Tapir...</strong> mostra la versione da indicare nella segnalazione.',
    'The comment with the downloads':
        'Il commento con i download',
    '<strong>The comment with the downloads.</strong> Pick the one for your Archicad version and system, here Archicad 29 on Windows.':
        '<strong>Il commento con i download.</strong> Scegli quello per la tua versione di Archicad e il tuo sistema, qui Archicad 29 su Windows.',
    // links between the pages (website link map)
    'The project': 'Il progetto',
    'Coming next': 'In arrivo',
    'What ships on Monday, what people are asking for, and how to ask for a feature.':
        'Cosa esce lunedì, cosa viene chiesto e come chiedere una funzione.',
    'Every download': 'Tutti i download',
    'The installers, and how often each release, file and Archicad version is downloaded.':
        'Gli installer, e quante volte viene scaricata ogni release, ogni file e ogni versione di Archicad.',
    'See the downloads': 'Guarda i download',
    'Where Tapir came from': 'Da dove viene Tapir',
    'Why it exists, how it started, the people behind it and how to support it.':
        'Perché esiste, come è nato, le persone che lo fanno e come sostenerlo.',
    'Read the story': 'Leggi la storia',
    // Links to How Tapir works (dev/), the page for developers
    'The add-on is C++ on the Archicad API. How Tapir works shows where its code lives, how to build it and how to add a command.':
        'L\'add-on è C++ sull\'API di Archicad. Come funziona Tapir mostra dove si trova il suo codice, come compilarlo e come aggiungere un comando.',
    'For developers':
        'Per sviluppatori',
});
