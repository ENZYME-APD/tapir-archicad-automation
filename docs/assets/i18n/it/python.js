(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    // The Python page (python/index.html)
    'Archicad Python scripting | Tapir':
        'Script di Archicad in Python | Tapir',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / Python':
        '<a href="../">Tapir</a> / <a href="../docs/">Documentazione</a> / Python',
    'Archicad in <em>Python.</em>':
        'Archicad in <em>Python.</em>',
    '<a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> is Tapir\'s official Python client: a method for every Tapir and Archicad command, parameters checked before they are sent, and answers as Python objects. Start with one open project and a short script.':
        '<a href="https://szamosimate.github.io/multiconn_archicad/"><code>multiconn_archicad</code></a> è il client Python ufficiale di Tapir: un metodo per ogni comando di Tapir e di Archicad, parametri controllati prima dell\'invio e risposte come oggetti Python. Inizia con un progetto aperto e uno script breve.',
    'Your first <em>script.</em>':
        'Il tuo primo <em>script.</em>',
    'Three steps, from an empty folder to a script you run from Archicad\'s Tapir palette. For everything after it, read <a href="https://szamosimate.github.io/multiconn_archicad/">multiconn_archicad\'s documentation</a>.':
        'Tre passi, da una cartella vuota a uno script che avvii dalla palette di Tapir in Archicad. Per tutto il resto, leggi la <a href="https://szamosimate.github.io/multiconn_archicad/">documentazione di multiconn_archicad</a>.',
    'Get ready':
        'Preparati',
    'Install the Tapir Add-On, as <a href="../start/#install">Get started</a> shows, and <a href="https://docs.astral.sh/uv/getting-started/installation/">uv</a>, which runs Python scripts and installs what they need. The Tapir palette offers to install uv the first time it runs a Python script, so you may have it already.':
        'Installa l\'Add-On di Tapir, come mostra <a href="../start/#install">Inizia</a>, e <a href="https://docs.astral.sh/uv/getting-started/installation/">uv</a>, che esegue gli script Python e installa ciò che serve loro. La palette di Tapir propone di installare uv la prima volta che esegue uno script Python, quindi potresti averlo già.',
    'Then open a project in Archicad. For this first script, keep only one Archicad open.':
        'Poi apri un progetto in Archicad. Per questo primo script, tieni aperto un solo Archicad.',
    'Write the script':
        'Scrivi lo script',
    'Save this as <code>count_walls.py</code> in any folder. The first block tells uv which Python and packages the script needs; the second tells the Tapir palette that the script only reads.':
        'Salva questo come <code>count_walls.py</code> in una cartella qualsiasi. Il primo blocco dice a uv quale Python e quali pacchetti servono allo script; il secondo dice alla palette di Tapir che lo script legge soltanto.',
    '<code>api</code> is your client: <code>api.tapir</code> holds Tapir\'s commands and <code>api.official</code> Archicad\'s own. <code>get_elements_by_type</code> returns the identifiers of the walls, which <code>len</code> counts. The script changes nothing in the project.':
        '<code>api</code> è il tuo client: <code>api.tapir</code> contiene i comandi di Tapir e <code>api.official</code> quelli di Archicad stesso. <code>get_elements_by_type</code> restituisce gli identificativi dei muri, che <code>len</code> conta. Lo script non modifica nulla nel progetto.',
    'Run it':
        'Eseguilo',
    'In a terminal, in the script\'s folder. The first run downloads the package; the numbers are your project\'s.':
        'In un terminale, nella cartella dello script. La prima esecuzione scarica il pacchetto; i numeri sono quelli del tuo progetto.',
    'To run it from Archicad, put the file in <code>Documents/Tapir/custom-scripts</code>, open <em>Tapir &gt; Tapir Palette</em>, choose <em>Reload scripts...</em> in its list, then choose the script and run it. The palette tells the script the port of its own Archicad and <code>UnifiedApi()</code> reads it, so the script works on the Archicad you started it from, even with several open.':
        'Per eseguirlo da Archicad, metti il file in <code>Documents/Tapir/custom-scripts</code>, apri <em>Tapir &gt; Tapir Palette</em>, scegli <em>Reload scripts...</em> nel suo elenco, poi scegli lo script ed eseguilo. La palette comunica allo script la porta del proprio Archicad e <code>UnifiedApi()</code> la legge, così lo script lavora sull\'Archicad da cui l\'hai avviato, anche con più Archicad aperti.',
    'Next step':
        'Passo successivo',
    'Documentation':
        'Documentazione',
    'The multiconn_archicad docs':
        'La documentazione di multiconn_archicad',
    'Every command, element queries, properties, errors, several projects and whole applications, by the package\'s author.':
        'Ogni comando, query sugli elementi, proprietà, errori, più progetti e applicazioni complete, dall\'autore del pacchetto.',
    'Read the documentation':
        'Leggi la documentazione',
    'Reference':
        'Riferimento',
    'Every command':
        'Ogni comando',
    'Each Tapir command with its parameters, its answer and an example.':
        'Ogni comando di Tapir con i suoi parametri, la sua risposta e un esempio.',
    'Open the reference':
        'Apri il riferimento',
    'Script Archicad in Python with multiconn_archicad, Tapir\'s official Python client: install it, count the walls of the open project, and run the script from the Tapir palette.':
        'Programma Archicad in Python con multiconn_archicad, il client Python ufficiale di Tapir: installalo, conta i muri del progetto aperto ed esegui lo script dalla palette di Tapir.'
});
