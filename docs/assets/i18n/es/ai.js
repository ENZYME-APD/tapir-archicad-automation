/* Español: the Tapir and AI page (ai/index.html). See ../README.md.
   The two prompts are translated too (an AI tool understands them in any language), the Python
   example stays as it is. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Tapir Archicad MCP server for Claude and ChatGPT | Tapir': 'Servidor MCP Tapir Archicad para Claude y ChatGPT | Tapir',
    'The free Tapir Archicad MCP server: connect Claude, ChatGPT, Codex, Antigravity or a local model (LM Studio, Ollama) to Archicad through Tapir in four steps, with a prompt to start with and how to let an AI write a script.':
        'El servidor MCP gratuito Tapir Archicad: conecta Claude, ChatGPT, Codex, Antigravity o un modelo local (LM Studio, Ollama) con Archicad a través de Tapir en cuatro pasos, con un prompt para empezar y cómo hacer que una IA escriba un script.',
    '<a href="../">Tapir</a> / AI': '<a href="../">Tapir</a> / IA',
    'Tapir and <em>AI.</em>': 'Tapir e <em>IA.</em>',
    'An AI assistant can read your Archicad project and change it through Tapir. You ask in plain words; it sends the commands to the Archicad running on your computer.':
        'Un asistente de IA puede leer tu proyecto de Archicad y cambiarlo a través de Tapir. Tú lo pides con palabras sencillas; él envía los comandos al Archicad que tienes abierto en tu ordenador.',

    // Two ways
    'Two ways to <em>connect.</em>': 'Dos formas de <em>conectar.</em>',
    'Both talk to the same Tapir commands on port 19723, on your own computer.':
        'Las dos usan los mismos comandos de Tapir en el puerto 19723, en tu propio ordenador.',
    'While you chat': 'Mientras chateas',
    'An MCP server': 'Un servidor MCP',
    'The AI tool calls Tapir\'s commands itself, while you chat. Works with apps that support the Model Context Protocol (MCP), such as Claude, Antigravity, Codex, and local models in LM Studio or Ollama.':
        'La herramienta de IA llama ella misma a los comandos de Tapir mientras chateas. Funciona con aplicaciones compatibles con el Model Context Protocol (MCP), como Claude, Antigravity, Codex y modelos locales en LM Studio u Ollama.',
    'Set it up': 'Configurarlo',
    'Any AI tool': 'Cualquier herramienta de IA',
    'A script the AI writes': 'Un script que escribe la IA',
    'Any AI tool can write a short Python script that sends Tapir commands. You read it, then run it from the Tapir palette or a terminal.':
        'Cualquier herramienta de IA puede escribir un script corto en Python que envíe comandos de Tapir. Tú lo lees y luego lo ejecutas desde la paleta de Tapir o un terminal.',
    'How it works': 'Cómo funciona',

    // Set up the MCP server
    'Set up the MCP server': 'Configura el servidor MCP',
    'Connect it in <em>four steps.</em>': 'Conéctalo en <em>cuatro pasos.</em>',
    'The steps use Claude; for Antigravity, Codex, local models and other apps, only step 2 changes (see below). There is nothing to program, and the first time takes about ten minutes.':
        'Los pasos usan Claude; para Antigravity, Codex, modelos locales y otras aplicaciones solo cambia el paso 2 (ver abajo). No hay que programar nada, y la primera vez lleva unos diez minutos.',
    'Check what you need': 'Comprueba lo que necesitas',
    '<strong>Archicad with Tapir:</strong> the Tapir Add-On loaded and a project open. Not yet? <a href="../start/#install">Install Tapir</a> first.':
        '<strong>Archicad con Tapir:</strong> el Add-On de Tapir cargado y un proyecto abierto. ¿Aún no? Primero <a href="../start/#install">instala Tapir</a>.',
    '<strong>uv:</strong> the tool that downloads and starts the MCP server. If you have run a script from the Tapir palette, it is already installed. If not, run the line below for your system, in PowerShell on Windows or in Terminal on macOS, then close that window.':
        '<strong>uv:</strong> la herramienta que descarga e inicia el servidor MCP. Si ya ejecutaste un script desde la paleta de Tapir, ya está instalada. Si no, ejecuta la línea de abajo para tu sistema, en PowerShell en Windows o en Terminal en macOS, y luego cierra esa ventana.',
    '<strong>An AI app that works with MCP:</strong> Claude Desktop, Claude Code, Antigravity, Cursor, VS Code and others.':
        '<strong>Una aplicación de IA compatible con MCP:</strong> Claude Desktop, Claude Code, Antigravity, Cursor, VS Code y otras.',
    'Add Tapir to Claude': 'Añade Tapir a Claude',
    '<strong>Claude Desktop:</strong> open <em>Settings &gt; Developer</em> and click <em>Edit Config</em>. It shows the file <span class="mono">claude_desktop_config.json</span>; open it in a text editor.':
        '<strong>Claude Desktop:</strong> abre <em>Settings &gt; Developer</em> y haz clic en <em>Edit Config</em>. Muestra el archivo <span class="mono">claude_desktop_config.json</span>; ábrelo en un editor de texto.',
    'Paste this into the file and save it. If the file already lists other servers, keep them: add only the <span class="mono">ArchicadTapir</span> entry inside <span class="mono">mcpServers</span>, with a comma after the entry before it.':
        'Pega esto en el archivo y guárdalo. Si el archivo ya tiene otros servidores, consérvalos: añade solo la entrada <span class="mono">ArchicadTapir</span> dentro de <span class="mono">mcpServers</span>, con una coma después de la entrada anterior.',
    '<strong>Claude Code:</strong> run this one line in a terminal instead of editing a file.':
        '<strong>Claude Code:</strong> en lugar de editar un archivo, ejecuta esta única línea en un terminal.',
    '<strong>Other apps</strong>, such as Antigravity, Codex, LM Studio, Ollama, Cursor or VS Code: see <a href="#other-apps">Other AI apps</a> below.':
        '<strong>Otras aplicaciones</strong>, como Antigravity, Codex, LM Studio, Ollama, Cursor o VS Code: consulta <a href="#other-apps">Otras aplicaciones de IA</a> más abajo.',
    '<strong>Claude Desktop from the Microsoft Store</strong> does not read this file. Download <span class="mono">tapir-archicad.mcpb</span> from the server\'s <a href="https://github.com/SzamosiMate/tapir-archicad-MCP/releases/latest">latest release</a> and open it with Claude Desktop instead.':
        '<strong>Claude Desktop de Microsoft Store</strong> no lee este archivo. Descarga en su lugar <span class="mono">tapir-archicad.mcpb</span> de la <a href="https://github.com/SzamosiMate/tapir-archicad-MCP/releases/latest">última versión</a> del servidor y ábrelo con Claude Desktop.',
    'Restart the app': 'Reinicia la aplicación',
    'Quit the app completely and open it again: closing its window is not enough. On Windows, right-click the Claude icon next to the clock and choose <em>Quit</em>. The first start takes a minute while uv downloads the server.':
        'Cierra la aplicación por completo y vuelve a abrirla: cerrar su ventana no basta. En Windows, haz clic derecho en el icono de Claude junto al reloj y elige <em>Quit</em>. El primer inicio tarda un minuto mientras uv descarga el servidor.',
    'Ask a first question': 'Haz una primera pregunta',
    'With a project open in Archicad, start a new chat and ask the question below. The AI asks before it uses a Tapir tool; allow it. It answers with the open Archicad and its project name. Then try the <a href="#prompt">prompt to start with</a>.':
        'Con un proyecto abierto en Archicad, empieza un chat nuevo y haz la pregunta de abajo. La IA pregunta antes de usar una herramienta de Tapir; permíteselo. Responde con el Archicad abierto y el nombre de su proyecto. Después prueba el <a href="#prompt">prompt para empezar</a>.',
    'a first test': 'una primera prueba',
    'What Archicad projects do I have open?': '¿Qué proyectos de Archicad tengo abiertos?',
    'Problems and fixes': 'Problemas y soluciones',
    'What you see': 'Lo que ves',
    'What to do': 'Qué hacer',
    'The app cannot find <code>uvx</code>, or Tapir is not in its list of servers':
        'La aplicación no encuentra <code>uvx</code>, o Tapir no está en su lista de servidores',
    'An app started from the Start menu or the Dock may not find uv. Run <code>where uvx</code> (Windows) or <code>which uvx</code> (macOS) in a terminal and put the path it prints in place of <code>"uvx"</code>, for example <code>"C:\\\\Users\\\\you\\\\.local\\\\bin\\\\uvx.exe"</code>. In the file, write each backslash twice. Then restart the app.':
        'Una aplicación iniciada desde el menú Inicio o el Dock puede no encontrar uv. Ejecuta <code>where uvx</code> (Windows) o <code>which uvx</code> (macOS) en un terminal y pon la ruta que muestra en lugar de <code>"uvx"</code>, por ejemplo <code>"C:\\\\Users\\\\you\\\\.local\\\\bin\\\\uvx.exe"</code>. En el archivo, escribe cada barra invertida dos veces. Luego reinicia la aplicación.',
    'The app reports an error in the settings file': 'La aplicación muestra un error en el archivo de ajustes',
    'A comma or bracket is missing or one too many. Every server entry but the last ends with a comma, and every <code>{</code> has its <code>}</code>. Compare the file with the text in step 2.':
        'Falta una coma o un corchete, o sobra uno. Cada entrada de servidor menos la última termina en coma, y cada <code>{</code> tiene su <code>}</code>. Compara el archivo con el texto del paso 2.',
    'The AI finds no Archicad': 'La IA no encuentra ningún Archicad',
    'Open a project in Archicad, and check that Tapir is loaded: it is listed in <em>Options &gt; Add-On Manager</em>. An Archicad without Tapir is reported as unavailable.':
        'Abre un proyecto en Archicad y comprueba que Tapir está cargado: aparece en <em>Opciones &gt; Gestor de Add-Ons</em>. Un Archicad sin Tapir aparece como no disponible.',
    'Something else': 'Otra cosa',
    'The server writes a log to the folder <code>.tapir_mcp/logs</code> in your home folder. <a href="https://discord.gg/NAnSennmpY">Ask on Discord</a> with its last lines.':
        'El servidor escribe un registro en la carpeta <code>.tapir_mcp/logs</code> de tu carpeta de usuario. <a href="https://discord.gg/NAnSennmpY">Pregunta en Discord</a> con sus últimas líneas.',

    // Other AI apps
    'Antigravity, OpenAI and local models': 'Antigravity, OpenAI y modelos locales',
    'Other AI <em>apps.</em>': 'Otras aplicaciones <em>de IA.</em>',
    'Steps 1, 3 and 4 above stay the same for every app; only where you add Tapir in step 2 changes.':
        'Los pasos 1, 3 y 4 de arriba son iguales para todas las aplicaciones; solo cambia dónde añades Tapir en el paso 2.',
    'OpenAI: Codex and ChatGPT': 'OpenAI: Codex y ChatGPT',
    '<strong>Codex</strong>, OpenAI\'s agent, starts the Tapir server on your computer: its app, the <span class="mono">codex</span> command and its editor extension all read the same settings file, <span class="mono">~/.codex/config.toml</span>. Run the command in the first box once in a terminal, or paste the second box into that file.':
        '<strong>Codex</strong>, el agente de OpenAI, inicia el servidor de Tapir en tu ordenador: su aplicación, el comando <span class="mono">codex</span> y su extensión para editores leen el mismo archivo de ajustes, <span class="mono">~/.codex/config.toml</span>. Ejecuta una vez el comando del primer recuadro en un terminal, o pega el segundo recuadro en ese archivo.',
    '<strong>Chats in ChatGPT</strong> reach only MCP servers on the internet, not the one on your computer. There, let ChatGPT <a href="../ai/#scripts">write a script</a> instead.':
        '<strong>Los chats de ChatGPT</strong> solo llegan a servidores MCP en internet, no al de tu ordenador. Ahí, pide a ChatGPT que <a href="../ai/#scripts">escriba un script</a>.',
    'Google: Antigravity': 'Google: Antigravity',
    'In <strong>Antigravity</strong>\'s Agent panel, click <em>…</em> at the top, then <em>MCP Servers</em>, <em>Manage MCP Servers</em> and <em>View raw config</em>. It opens the file <span class="mono">mcp_config.json</span>: paste the text in the box (the same as in step 2) and save. If the file already lists other servers, keep them, as in step 2.':
        'En el panel Agent de <strong>Antigravity</strong>, haz clic en <em>…</em> arriba y luego en <em>MCP Servers</em>, <em>Manage MCP Servers</em> y <em>View raw config</em>. Se abre el archivo <span class="mono">mcp_config.json</span>: pega el texto del recuadro (el mismo del paso 2) y guarda. Si el archivo ya tiene otros servidores, consérvalos, como en el paso 2.',
    'Local models: LM Studio': 'Modelos locales: LM Studio',
    'With a local model, the AI runs on your own computer, so what it reads from your project stays there. <strong>LM Studio</strong> downloads open models and chats with them in one app, and connects to MCP servers from version 0.3.17.':
        'Con un modelo local, la IA funciona en tu propio ordenador, así que lo que lee de tu proyecto se queda ahí. <strong>LM Studio</strong> descarga modelos abiertos y chatea con ellos en una sola aplicación, y se conecta a servidores MCP desde la versión 0.3.17.',
    'Open the <em>Program</em> tab in the right sidebar, click <em>Install &gt; Edit mcp.json</em>, paste the text in the box (the same as in step 2) and save. LM Studio shows each Tapir call and waits for you to allow it.':
        'Abre la pestaña <em>Program</em> en la barra lateral derecha, haz clic en <em>Install &gt; Edit mcp.json</em>, pega el texto del recuadro (el mismo del paso 2) y guarda. LM Studio muestra cada llamada a Tapir y espera a que la permitas.',
    'Local models: Ollama': 'Modelos locales: Ollama',
    '<strong>Ollama</strong> runs the model but does not connect to MCP servers itself. Its <span class="mono">ollama launch</span> command starts Claude Code or Codex on a local model instead, and they connect to Tapir: add Tapir to Claude Code once, then start it through Ollama. For Codex, add Tapir as above and run <span class="mono">ollama launch codex</span>.':
        '<strong>Ollama</strong> ejecuta el modelo, pero no se conecta él mismo a servidores MCP. Su comando <span class="mono">ollama launch</span> inicia en cambio Claude Code o Codex con un modelo local, y ellos se conectan a Tapir: añade Tapir a Claude Code una vez y luego inícialo a través de Ollama. Para Codex, añade Tapir como arriba y ejecuta <span class="mono">ollama launch codex</span>.',
    'Set the context length to at least 64000 tokens in Ollama\'s settings; with less, the agent loses track of the task.':
        'Ajusta la longitud de contexto a 64000 tokens como mínimo en los ajustes de Ollama; con menos, el agente pierde el hilo de la tarea.',
    'Local models: Open WebUI': 'Modelos locales: Open WebUI',
    '<strong>Open WebUI</strong>, a chat page often used with Ollama, connects to MCP servers over HTTP only, from version 0.6.31. Start the Tapir server with the command in the box and keep that terminal open. Then, in Open WebUI\'s admin settings, add a server of the type <em>MCP (Streamable HTTP)</em> with the address <span class="mono">http://127.0.0.1:8000/mcp</span>. When Open WebUI runs in Docker, use <span class="mono">http://host.docker.internal:8000/mcp</span>.':
        '<strong>Open WebUI</strong>, una página de chat que se usa a menudo con Ollama, se conecta a servidores MCP solo por HTTP, desde la versión 0.6.31. Inicia el servidor de Tapir con el comando del recuadro y deja ese terminal abierto. Después, en los ajustes de administración de Open WebUI, añade un servidor del tipo <em>MCP (Streamable HTTP)</em> con la dirección <span class="mono">http://127.0.0.1:8000/mcp</span>. Si Open WebUI funciona en Docker, usa <span class="mono">http://host.docker.internal:8000/mcp</span>.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Which local model</strong> Choose a model that supports tools: ollama.com marks them <em>tools</em>. Small models often call Tapir\'s tools wrongly or not at all; models of about 20B parameters and more, such as gpt-oss:20b or qwen3, are far more reliable, and need a computer with enough memory for them.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Qué modelo local</strong> Elige un modelo compatible con herramientas: ollama.com los marca con <em>tools</em>. Los modelos pequeños suelen llamar mal a las herramientas de Tapir, o no llamarlas; los de unos 20B parámetros o más, como gpt-oss:20b o qwen3, son mucho más fiables y necesitan un ordenador con memoria suficiente.',
    'More apps': 'Más aplicaciones',
    'App': 'Aplicación',
    'Where to add Tapir': 'Dónde añadir Tapir',
    'The text of step 2, in the file <code>~/.cursor/mcp.json</code>.':
        'El texto del paso 2, en el archivo <code>~/.cursor/mcp.json</code>.',
    'The <code>mcpServers</code> part of step 2, in the file <code>~/.gemini/settings.json</code>, next to the settings already in it.':
        'La parte <code>mcpServers</code> del paso 2, en el archivo <code>~/.gemini/settings.json</code>, junto a los ajustes que ya tiene.',
    'The command <em>MCP: Add Server</em>, type <em>stdio</em>, with the command <code>uvx --from tapir-archicad-mcp archicad-server</code>. In VS Code\'s own <code>mcp.json</code> the key is <code>servers</code>, not <code>mcpServers</code>.':
        'El comando <em>MCP: Add Server</em>, tipo <em>stdio</em>, con el comando <code>uvx --from tapir-archicad-mcp archicad-server</code>. En el <code>mcp.json</code> propio de VS Code la clave es <code>servers</code>, no <code>mcpServers</code>.',
    'Goose, Cline, Continue and others': 'Goose, Cline, Continue y otras',
    'A server in the app\'s MCP settings with the command <code>uvx</code> and the arguments <code>--from tapir-archicad-mcp archicad-server</code>.':
        'Un servidor en los ajustes MCP de la aplicación con el comando <code>uvx</code> y los argumentos <code>--from tapir-archicad-mcp archicad-server</code>.',

    // MCP servers
    'MCP servers': 'Servidores MCP',
    'Tapir MCP <em>servers.</em>': 'Servidores MCP <em>para Tapir.</em>',
    'These are community projects, not part of Tapir. The steps above use tapir-archicad-MCP; a fork\'s README says how to set it up and what it does differently.':
        'Son proyectos de la comunidad, no parte de Tapir. Los pasos de arriba usan tapir-archicad-MCP; el README de un fork explica cómo configurarlo y qué hace de otra forma.',
    'By SzamosiMate': 'De SzamosiMate',
    'The MCP server for Tapir that the others started from. It is also published on PyPI as the <span class="mono">tapir-archicad-mcp</span> package.':
        'El servidor MCP para Tapir del que partieron los demás. También está publicado en PyPI como el paquete <span class="mono">tapir-archicad-mcp</span>.',
    'Its repository': 'Su repositorio',
    'The package on PyPI': 'El paquete en PyPI',
    'By the community': 'De la comunidad',
    'Its forks': 'Sus forks',
    'Versions of it that others changed and published. Check when each was last updated.':
        'Versiones que otros han modificado y publicado. Comprueba cuándo se actualizó cada una por última vez.',
    'See the forks': 'Ver los forks',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Careful</strong> An MCP server can change your model. Try it on a copy of your project first, and read what the AI is about to do before you allow it.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> Cuidado</strong> Un servidor MCP puede cambiar tu modelo. Pruébalo primero en una copia de tu proyecto y lee lo que la IA va a hacer antes de permitirlo.',

    // A prompt to start with
    'A prompt to start with': 'Un prompt para empezar',
    'Start by <em>reading.</em>': 'Empieza por <em>leer.</em>',
    'Open a project in Archicad, with the Tapir Add-On loaded, and give your AI tool this prompt. It only reads, so it is safe to try on any project.':
        'Abre un proyecto en Archicad, con el Add-On de Tapir cargado, y dale este prompt a tu herramienta de IA. Solo lee, así que puedes probarlo sin riesgo en cualquier proyecto.',
    'When the answer looks right, ask for a change in the same plain words, and say exactly which elements it may change: "Set the property X to Y on the selected walls only."':
        'Cuando la respuesta parezca correcta, pide un cambio con las mismas palabras sencillas y di exactamente qué elementos puede cambiar: «Pon la propiedad X a Y solo en los muros seleccionados».',
    'read only': 'solo lectura',
    'Use Tapir to look at the Archicad project I have open. Do not change anything; only read. 1. List the stories with their names and levels. 2. Count the walls, slabs, columns, doors and windows on each story. 3. Show the result as one table, one row per story. Tell me which Tapir commands you used.':
        'Usa Tapir para revisar el proyecto de Archicad que tengo abierto.\nNo cambies nada; solo lee.\n1. Enumera las plantas con sus nombres y niveles.\n2. Cuenta los muros, forjados, pilares, puertas y ventanas de cada planta.\n3. Muestra el resultado en una sola tabla, una fila por planta.\nDime qué comandos de Tapir has usado.',

    // Check the names first
    'Check the names first': 'Comprueba primero los nombres',
    'Check names, <em>don\'t guess.</em>': 'Comprueba los nombres, <em>no adivines.</em>',
    'Your words rarely match the names in the project: "fire rating" may be a property called <span class="mono">FireRating</span> in one template and <span class="mono">Feuerwiderstand</span> in another, and "level 2" may be the story "02 First Floor". An AI that guesses the name still gets an answer, only a wrong one: no values found, so "no doors have a fire rating".':
        'Tus palabras rara vez coinciden con los nombres del proyecto: «resistencia al fuego» puede ser una propiedad llamada <span class="mono">FireRating</span> en una plantilla y <span class="mono">Feuerwiderstand</span> en otra, y «nivel 2» puede ser la planta «02 First Floor». Una IA que adivina el nombre obtiene igualmente una respuesta, solo que equivocada: no encuentra valores, así que «ninguna puerta tiene resistencia al fuego».',
    '<b aria-hidden="true">1</b><strong>Look the words up first</strong><span>Before a command whose parameters come from your words (a story, property, classification, layer, building material, composite, surface, zone category or element type), the AI sends those words to <a href="../archicad-addon/#ResolveNames">ResolveNames</a>, with the kind of each when it knows it. It only reads.</span>':
        '<b aria-hidden="true">1</b><strong>Busca primero las palabras</strong><span>Antes de un comando cuyos parámetros salen de tus palabras (una planta, propiedad, clasificación, capa, material de construcción, compuesto, superficie, categoría de zona o tipo de elemento), la IA envía esas palabras a <a href="../archicad-addon/#ResolveNames">ResolveNames</a>, con el tipo de cada una cuando lo sabe. Este comando solo lee.</span>',
    '<b aria-hidden="true">2</b><strong>Use what it returns</strong><span><span class="mono">found</span>: the item named exactly so, with the ids the other commands take (story index, attribute id, elementType, propertyId, classification ids). <span class="mono">closeMatches</span>: only similar names, best first; the AI asks you which one you meant instead of picking one itself.</span>':
        '<b aria-hidden="true">2</b><strong>Usa lo que devuelve</strong><span><span class="mono">found</span>: el elemento que se llama exactamente así, con los ids que usan los demás comandos (índice de planta, id de atributo, elementType, propertyId, ids de clasificación). <span class="mono">closeMatches</span>: solo nombres parecidos, los mejores primero; la IA te pregunta a cuál te referías en lugar de elegir uno por su cuenta.</span>',
    '<b aria-hidden="true">3</b><strong>Say "not in this project"</strong><span><span class="mono">notFound</span>: nothing in the project is close, so the project has no such item. The AI says "this project has no X" instead of guessing a name or reporting an empty result as the answer.</span>':
        '<b aria-hidden="true">3</b><strong>Di «no está en este proyecto»</strong><span><span class="mono">notFound</span>: nada en el proyecto se le parece, así que el proyecto no tiene ese elemento. La IA dice «este proyecto no tiene X» en lugar de adivinar un nombre o dar un resultado vacío como respuesta.</span>',
    'Add these lines to your prompt, or to the instructions of your MCP server, so the AI checks the names every time. They work the same when the AI writes a script: the script sends <span class="mono">ResolveNames</span> first and stops with a message on <span class="mono">notFound</span>.':
        'Añade estas líneas a tu prompt, o a las instrucciones de tu servidor MCP, para que la IA compruebe los nombres cada vez. Funcionan igual cuando la IA escribe un script: el script envía primero <span class="mono">ResolveNames</span> y se detiene con un mensaje ante <span class="mono">notFound</span>.',
    'Before a change, ask for a preview. The commands that delete or replace, such as <a href="../archicad-addon/#DeleteElements">DeleteElements</a>, <a href="../archicad-addon/#DeleteAttributes">DeleteAttributes</a> and <a href="../archicad-addon/#DeleteAndReplaceAttributes">DeleteAndReplaceAttributes</a>, take <span class="mono">"dryRun": true</span>: nothing changes, and the response lists what would. The command reference says which commands have it.':
        'Antes de un cambio, pide una vista previa. Los comandos que borran o sustituyen, como <a href="../archicad-addon/#DeleteElements">DeleteElements</a>, <a href="../archicad-addon/#DeleteAttributes">DeleteAttributes</a> y <a href="../archicad-addon/#DeleteAndReplaceAttributes">DeleteAndReplaceAttributes</a>, aceptan <span class="mono">"dryRun": true</span>: no cambia nada, y la respuesta enumera lo que cambiaría. La referencia de comandos indica cuáles lo tienen.',
    'add to any request': 'añádelo a cualquier petición',
    'Before you use a name taken from my words (a story, property, classification, layer, building material, composite, surface, zone category or element type), check it with the Tapir command ResolveNames. - found: use the ids it returns. - closeMatches: ask me which one I mean. - notFound: tell me this project has no such item. Never guess a name. Before a command that deletes or replaces, run it with "dryRun": true if it has that input, and show me what it would change.':
        'Antes de usar un nombre sacado de mis palabras (una planta,\npropiedad, clasificación, capa, material de construcción,\ncompuesto, superficie, categoría de zona o tipo de elemento),\ncompruébalo con el comando de Tapir ResolveNames.\n- found: usa los ids que devuelve.\n- closeMatches: pregúntame a cuál me refiero.\n- notFound: dime que este proyecto no tiene ese elemento.\n  Nunca adivines un nombre.\nAntes de un comando que borra o sustituye, ejecútalo con\n"dryRun": true si tiene esa entrada, y muéstrame qué\ncambiaría.',

    // When the AI writes a script
    'When the AI writes a script': 'Cuando la IA escribe un script',
    'Describe it, <em>run it.</em>': 'Descríbelo, <em>ejecútalo.</em>',
    'Without an MCP server, describe the task, give the AI the command list, and run the script it writes.':
        'Sin servidor MCP, describe la tarea, dale a la IA la lista de comandos y ejecuta el script que escriba.',
    '<b aria-hidden="true">1</b><strong>Describe what you want</strong><span>For example: "Extract all composite exterior walls on level 2 and calculate their net volume."</span>':
        '<b aria-hidden="true">1</b><strong>Describe lo que quieres</strong><span>Por ejemplo: «Extrae todos los muros exteriores compuestos de la planta 2 y calcula su volumen neto».</span>',
    '<b aria-hidden="true">2</b><strong>Share the command list</strong><span>Give the AI the <a href="../archicad-addon/">command reference</a> and the working example below. Ask for Python\'s standard library only, on port 19723.</span>':
        '<b aria-hidden="true">2</b><strong>Comparte la lista de comandos</strong><span>Dale a la IA la <a href="../archicad-addon/">referencia de comandos</a> y el ejemplo funcional de abajo. Pide que use solo la biblioteca estándar de Python, en el puerto 19723.</span>',
    '<b aria-hidden="true">3</b><strong>Read it, then run it</strong><span>Read the script before you run it, from the Tapir palette or a terminal. Try one that changes the model on a copy of your project first.</span>':
        '<b aria-hidden="true">3</b><strong>Léelo y luego ejecútalo</strong><span>Lee el script antes de ejecutarlo desde la paleta de Tapir o un terminal. Prueba primero en una copia de tu proyecto un script que cambie el modelo.</span>',
    'for Claude or any AI tool': 'para Claude o cualquier herramienta de IA',
    'Write a Python script that uses only the standard library and sends Tapir commands to Archicad on http://127.0.0.1:19723, like the example I attach. Use the Tapir command reference I attach. Extract all composite exterior walls on level 2 and calculate their net volume. Only read the model; change nothing.':
        'Escribe un script de Python que use solo la\nbiblioteca estándar y envíe comandos de Tapir a\nArchicad en http://127.0.0.1:19723, como el\nejemplo que adjunto.\nUsa la referencia de comandos de Tapir que adjunto.\n\nExtrae todos los muros exteriores compuestos de la\nplanta 2 y calcula su volumen neto.\n\nSolo lee el modelo; no cambies nada.',

    // Next step
    'Next step': 'Siguiente paso',
    'Install Tapir': 'Instala Tapir',
    'Install Tapir, then give your AI tool the prompt above.': 'Instala Tapir y luego dale a tu herramienta de IA el prompt de arriba.',
    'Get started': 'Empezar',
    'The command reference': 'La referencia de comandos',
    'The list to give the AI: every command with its schema.': 'La lista que darle a la IA: cada comando con su esquema.',
    'Open the reference': 'Abrir la referencia',
    'Show what you built': 'Enseña lo que has hecho',
    'Ask about MCP servers and share your prompts.': 'Pregunta por los servidores MCP y comparte tus prompts.',
    'Join Discord': 'Únete a Discord',

    // The drawn chat, and the folded commands and example
    'Ask in plain <em>words.</em>':
        'Pregunta con tus <em>palabras.</em>',
    'You write what you want to know or change. The assistant asks Archicad through Tapir, shows you what it found, and asks before it changes anything.':
        'Escribes lo que quieres saber o cambiar. El asistente consulta a Archicad mediante Tapir, te muestra lo que ha encontrado y te pregunta antes de cambiar nada.',
    'AI assistant':
        'Asistente de IA',
    'Which doors on the ground floor have no fire rating?':
        '¿Qué puertas de la planta baja no tienen resistencia al fuego?',
    'Tapir: read the doors of the Ground Floor':
        'Tapir: leer las puertas de la planta baja',
    'Allowed':
        'Permitido',
    '4 of the 6 doors have no fire rating: D02, D03, D05 and D06. I have selected them in Archicad. Shall I set their fire rating to 30 minutes?':
        '4 de las 6 puertas no tienen resistencia al fuego: D02, D03, D05 y D06. Las he seleccionado en Archicad. ¿Les pongo una resistencia al fuego de 30 minutos?',
    'Yes, all four.':
        'Sí, a las cuatro.',
    'Tapir: change the fire rating of 4 doors':
        'Tapir: cambiar la resistencia al fuego de 4 puertas',
    'Done: D02, D03, D05 and D06 now have a fire rating of 30 minutes.':
        'Hecho: D02, D03, D05 y D06 tienen ahora una resistencia al fuego de 30 minutos.',
    'The ground floor plan with the four doors the assistant found marked: D02, D03, D05 and D06':
        'La planta baja con las cuatro puertas que encontró el asistente marcadas: D02, D03, D05 y D06',
    'A drawn example. Your assistant\'s words will differ, but it works the same way: it reads first, and you allow each step.':
        'Un ejemplo dibujado. Tu asistente lo dirá con otras palabras, pero trabaja igual: primero lee, y tú permites cada paso.',
    'Two ways to connect':
        'Dos formas de conectarse',
    'No uv yet? The line that installs it':
        '¿Todavía sin uv? La línea que lo instala',
    'Show the line for Claude Code':
        'Mostrar la línea para Claude Code',
    'Show the working example to give the AI':
        'Mostrar el ejemplo que funciona para dárselo a la IA',
    // Where each box goes
    'Paste into': 'Pegar en',
    'Or paste into': 'O pegar en',
    'Run once in a terminal': 'Ejecutar una vez en un terminal',
    'Run in a terminal, each time': 'Ejecutar en un terminal, cada vez',
    'Run in a terminal and keep it open': 'Ejecutar en un terminal y dejarlo abierto',
    // The chat's plan: the room names of the home page's plan
    'Studio': 'Estudio',
    'Office': 'Oficina',
    'Meeting': 'Reuniones',
    'WC': 'Aseo',
    'Store': 'Almacén',
    'Kitchen': 'Cocina',
    'Corridor': 'Pasillo',
    // What to do with each code box
    'Run in PowerShell': 'Ejecutar en PowerShell',
    'Run in Terminal': 'Ejecutar en Terminal',
    'Type in a new chat': 'Escribir en un chat nuevo',
    'Type in the chat': 'Escribir en el chat',
    'Add to your message in the chat': 'Añadir a tu mensaje en el chat',
    'Attach to your message, as tapir_example.py': 'Adjuntar a tu mensaje, como tapir_example.py',

    // Graphisoft's own AI (Archicad 30): the comparison with Tapir
    'Graphisoft’s own AI': 'La IA propia de Graphisoft',
    'Graphisoft’s own <em>AI.</em>': 'La IA propia de <em>Graphisoft.</em>',
    'Archicad 30 brings Graphisoft’s own MCP support, in beta: an AI Assistant inside Archicad, and a server that desktop AI apps connect to. It works next to Tapir, not instead of it.':
        'Archicad 30 trae el soporte MCP propio de Graphisoft, en beta: un AI Assistant dentro de Archicad y un servidor al que se conectan las aplicaciones de IA de escritorio. Funciona junto a Tapir, no en su lugar.',
    'Graphisoft’s Archicad MCP and Tapir': 'Archicad MCP de Graphisoft y Tapir',
    'Topic': 'Tema',
    'Graphisoft’s Archicad MCP (Beta)': 'Archicad MCP de Graphisoft (beta)',
    'Tapir with an MCP server': 'Tapir con un servidor MCP',
    'Archicad versions': 'Versiones de Archicad',
    'What it costs': 'Qué cuesta',
    'An Archicad Collaborate or Max subscription, and AI credits':
        'Una suscripción a Archicad Collaborate o Max, y créditos de IA',
    'Free and open source: no plan or credits needed': 'Gratuito y de código abierto: sin plan ni créditos',
    'AI apps': 'Aplicaciones de IA',
    'Archicad’s own AI Assistant, or Claude Desktop, Cursor and other MCP apps, or a local model':
        'El AI Assistant propio de Archicad, o Claude Desktop, Cursor y otras aplicaciones MCP, o un modelo local',
    'Claude, Codex, Antigravity, Cursor and other MCP apps, or a local model':
        'Claude, Codex, Antigravity, Cursor y otras aplicaciones MCP, o un modelo local',
    'What the AI can do': 'Qué puede hacer la IA',
    'Read elements, and change their properties, parameters and attributes after a preview. Graphisoft lists door, window and object parameters among its limits.':
        'Leer elementos y cambiar sus propiedades, parámetros y atributos tras una vista previa. Graphisoft incluye los parámetros de puertas, ventanas y objetos entre sus límites.',
    'More than 800 commands: create walls, slabs, zones and objects, change element settings, properties and classifications, and work with views, layouts and issues.':
        'Más de 800 comandos: crear muros, losas, zonas y objetos, cambiar ajustes, propiedades y clasificaciones de los elementos, y trabajar con vistas, layouts e issues.',
    'Status': 'Estado',
    'Beta': 'Beta',
    'A new release every week': 'Una nueva versión cada semana',
    '<strong>Use both.</strong> An AI app can connect to Graphisoft’s server and a Tapir MCP server at the same time, and use whichever has the command it needs.':
        '<strong>Use ambos.</strong> Una aplicación de IA puede conectarse a la vez al servidor de Graphisoft y a un servidor MCP de Tapir, y usar el que tenga el comando que necesita.',
    'From Graphisoft’s <a href="https://www.graphisoft.com/en-us/plans-and-products/ai-solutions/">AI Solutions</a> page and the <a href="https://help.graphisoft.com/AC/30/INT/Topics/001_GettingHelp/AI_Assistant/ManageElementsMCP.html">Archicad 30 help</a>, December 2026. Both are in beta and may change.':
        'Según la página <a href="https://www.graphisoft.com/en-us/plans-and-products/ai-solutions/">AI Solutions</a> de Graphisoft y la <a href="https://help.graphisoft.com/AC/30/INT/Topics/001_GettingHelp/AI_Assistant/ManageElementsMCP.html">ayuda de Archicad 30</a>, diciembre de 2026. Ambos están en beta y pueden cambiar.',
    'Discord': 'Discord',
    'Every Archicad version Tapir supports': 'Todas las versiones de Archicad que admite Tapir',
    'AI in Archicad: MCP server or AI-written scripts | Tapir': 'IA en Archicad: servidor MCP o scripts escritos por la IA | Tapir',
    'Ask the AI to check the names it takes from your words before it uses them: <a href="../mcp/#names">check names, don\'t guess</a> works for scripts too.': 'Pide a la IA que compruebe los nombres que toma de tus palabras antes de usarlos: <a href="../mcp/#names">comprueba los nombres, no adivines</a> también sirve para los scripts.',
    'Two ways to use Claude, ChatGPT or a local model with Archicad through Tapir: the Tapir Archicad MCP server, which the AI uses while you chat, or a Python script the AI writes and you run.': 'Dos formas de usar Claude, ChatGPT o un modelo local con Archicad a través de Tapir: el servidor MCP Tapir Archicad, que la IA usa mientras chateas, o un script de Python que la IA escribe y tú ejecutas.'
});
