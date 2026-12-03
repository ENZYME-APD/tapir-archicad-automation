/* Italiano: the Docs page (docs/index.html). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad automation docs | Tapir': 'Documentazione sull\'automazione di Archicad | Tapir',
    '<a href="../">Tapir</a> / Docs': '<a href="../">Tapir</a> / Docs',

    // References
    'Tapir commands': 'Comandi di Tapir',
    'Search by name, filter by the version a command came in, and open any command for its input and output schema and a Python example.':
        'Cerca per nome, filtra per la versione in cui è arrivato un comando, e apri qualsiasi comando per vederne lo schema di input e di output e un esempio Python.',
    'Open the reference': 'Apri il riferimento',

    // How it works
    'How it works': 'Come funziona',
    'How it <em>works.</em>': 'Come <em>funziona.</em>',
    'Tapir is an Archicad add-on that turns native API functions into a stateless JSON server on port 19723. Anything that can send an HTTP request can drive Archicad.':
        'Tapir è un add-on di Archicad che trasforma le funzioni native dell\'API in un server JSON senza stato sulla porta 19723. Qualsiasi cosa possa inviare una richiesta HTTP può pilotare Archicad.',
    'Grasshopper, Python scripts and AI tools send JSON over HTTP to the Tapir Add-On, which calls Archicad\'s C++ API on the BIM model.':
        'Grasshopper, gli script Python e gli strumenti di IA inviano JSON via HTTP all\'add-on Tapir, che chiama l\'API C++ di Archicad sul modello BIM.',
    '<strong>Grasshopper</strong><span>The tapir components</span>': '<strong>Grasshopper</strong><span>I componenti tapir</span>',
    '<strong>Python scripts</strong><span>The palette, or your own</span>': '<strong>Script Python</strong><span>Quelli della palette o i tuoi</span>',
    '<strong>AI and MCP</strong><span>Assistants and MCP servers</span>': '<strong>IA e MCP</strong><span>Assistenti e server MCP</span>',
    '↓ JSON over HTTP ↓': '↓ JSON via HTTP ↓',
    '<strong>Tapir Add-On</strong><span>A stateless JSON layer: one command per request</span>':
        '<strong>Add-on Tapir</strong><span>Uno strato JSON senza stato: un comando per richiesta</span>',
    '<strong>Archicad</strong><span>The BIM model and its C++ API</span>': '<strong>Archicad</strong><span>Il modello BIM e la sua API C++</span>',

    // Anatomy of a call
    'Anatomy of a call': 'Anatomia di una chiamata',
    'Every Tapir command is sent the same way; only <code>commandName</code> and <code>addOnCommandParameters</code> change. <a href="../start/#python">Your first Python script</a>':
        'Ogni comando di Tapir si invia allo stesso modo; cambiano solo <code>commandName</code> e <code>addOnCommandParameters</code>. <a href="../start/#python">Il tuo primo script Python</a>',

    'Get started': 'Inizia',

    // The page head, Learn, References, Coverage and limits, Next step
    'The <em>docs.</em>': 'La <em>documentazione.</em>',
    'Guides to learn Tapir, references to look things up, and what Tapir covers of the Archicad API.':
        'Guide per imparare Tapir, riferimenti da consultare e ciò che Tapir copre dell\'API di Archicad.',
    'Learn it <em>step by step.</em>': 'Impara <em>passo dopo passo.</em>',
    'New to Tapir? Each guide goes from installing to a result in Archicad.':
        'Nuovo su Tapir? Ogni guida va dall\'installazione a un risultato in Archicad.',
    'No programming': 'Senza programmare',
    'From download to your first script in about ten minutes.': 'Dal download al tuo primo script in circa dieci minuti.',
    'Install Tapir': 'Installa Tapir',
    'Run your first script': 'Esegui il tuo primo script',
    'Connect an AI assistant': 'Collega un assistente IA',
    'Add more scripts': 'Aggiungi altri script',
    'Write a script of your own': 'Scrivi un tuo script',
    'One task each': 'Un compito ciascuno',
    'A whole task in Archicad, from start to finish, with the script that does it.':
        'Un compito intero in Archicad, dall\'inizio alla fine, con lo script che lo svolge.',
    'Export properties to Excel': 'Esportare le proprietà in Excel',
    'Connect Grasshopper to Archicad': 'Collegare Grasshopper ad Archicad',
    'Batch rename views': 'Rinominare le viste in blocco',
    'Number doors and windows by room': 'Numerare porte e finestre per locale',
    'Your first Python script': 'Il tuo primo script Python',
    'The videos': 'I video',
    'Visual scripting': 'Programmazione visuale',
    'Read, change and create Archicad elements from Rhino, without writing code.':
        'Leggi, modifica e crea elementi di Archicad da Rhino, senza scrivere codice.',
    'Install the plugin': 'Installare il plugin',
    'One component per Archicad tool': 'Un componente per strumento di Archicad',
    'A first definition: one wall': 'Una prima definizione: un muro',
    'Every component and its inputs': 'Ogni componente e i suoi input',
    'Plain words': 'Parole semplici',
    'Let an AI assistant read and change your model, or write a script for you.':
        'Lascia che un assistente IA legga e modifichi il tuo modello, o scriva uno script per te.',
    'Connect Claude, Codex or Antigravity': 'Collega Claude, Codex o Antigravity',
    'Other AI apps and local models': 'Altre app di IA e modelli locali',
    'A first prompt': 'Un primo prompt',
    'Let an AI write a script': 'Far scrivere uno script a un\'IA',
    'References': 'Riferimenti',
    'Look it <em>up.</em>': '<em>Consulta.</em>',
    'When you know what you want to do: the names, the parameters and an example.':
        'Quando sai cosa vuoi fare: i nomi, i parametri e un esempio.',
    'Elements': 'Elementi',
    'Views, layouts and the Navigator': 'Viste, layout e il Navigatore',
    'Attributes': 'Attributi',
    'Properties': 'Proprietà',
    'Classifications': 'Classificazioni',
    'IFC': 'IFC',
    'All commands': 'Tutti i comandi',
    'Every component of the plugin with its inputs, outputs and the Tapir commands it calls, and the JSON keys of the tool components.':
        'Ogni componente del plugin con i suoi input, output e i comandi Tapir che chiama, e le chiavi JSON dei componenti strumento.',
    'Python': 'Python',
    'The Python client': 'Il client Python',
    '<span class="mono">multiconn_archicad</span> is Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers.':
        '<span class="mono">multiconn_archicad</span> è il client Python ufficiale di Tapir: un metodo per ogni comando Tapir e ufficiale, parametri controllati prima dell\'invio e risposte tipizzate.',
    'Its getting started page': 'La sua pagina per iniziare',
    'Its documentation': 'La sua documentazione',
    'On PyPI': 'Su PyPI',
    'For AI tools': 'Per strumenti di IA',
    'Docs for machines': 'Documentazione per le macchine',
    'Every command with its schemas and example, in files an AI assistant or a script can read.':
        'Ogni comando con i suoi schemi e il suo esempio, in file che un assistente IA o uno script possono leggere.',
    'Coverage and limits': 'Copertura e limiti',
    'What it <em>covers.</em>': 'Cosa <em>copre.</em>',
    'Four pages that answer whether Tapir reaches something, each kept up to date from the code.':
        'Quattro pagine che dicono se Tapir arriva a qualcosa, ognuna aggiornata a partire dal codice.',
    'Where to check': 'Dove controllare',
    'Your question': 'La tua domanda',
    'Where to look': 'Dove guardare',
    'Can the Archicad API do it at all?': 'L\'API di Archicad può farlo?',
    '<a href="../limits/">API limits</a>: what people ask for that the Archicad API does not offer, with what to do instead.':
        '<a href="../limits/">Limiti dell\'API</a>: ciò che si chiede e l\'API di Archicad non offre, con cosa fare invece.',
    'Does Tapir use this function of the Archicad API?': 'Tapir usa questa funzione dell\'API di Archicad?',
    '<a href="../api-coverage/">API coverage</a>: every function of the API and whether Tapir uses it, is working on it or skipped it, updated every hour.':
        '<a href="../api-coverage/">Copertura dell\'API</a>: ogni funzione dell\'API e se Tapir la usa, ci sta lavorando o l\'ha saltata, aggiornata ogni ora.',
    'Can a command change this setting of an element?': 'Un comando può cambiare questa impostazione di un elemento?',
    '<a href="../field-coverage/">Field coverage</a>: the settings of each element type, and which a command has a key for.':
        '<a href="../field-coverage/">Copertura dei campi</a>: le impostazioni di ogni tipo di elemento e quali hanno una chiave in un comando.',
    'Is there a Grasshopper component for this command?': 'Esiste un componente Grasshopper per questo comando?',
    '<a href="../gh-coverage/">Grasshopper coverage</a>: which commands have a component, and which inputs each component still lacks.':
        '<a href="../gh-coverage/">Copertura Grasshopper</a>: quali comandi hanno un componente e quali input mancano ancora a ogni componente.',
    'Next step': 'Passo successivo',
    'Stuck?': 'Bloccato?',
    'Ask on Discord': 'Chiedi su Discord',
    'Architects, developers and the maintainers answer there. Or open an issue on GitHub.':
        'Lì rispondono architetti, sviluppatori e i maintainer. Oppure apri una issue su GitHub.',
    'Join Discord': 'Unisciti a Discord',
    'Open an issue': 'Apri una issue',
    'Tapir\'s documentation: guides and tutorials, every JSON command, the Grasshopper components, the Python client, what Tapir covers of the Archicad API, and how a call to Tapir works.':
        'La documentazione di Tapir: guide e tutorial, ogni comando JSON, i componenti Grasshopper, il client Python, ciò che Tapir copre dell\'API di Archicad e come funziona una chiamata a Tapir.'
});
