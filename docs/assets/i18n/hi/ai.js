/* हिन्दी: the Tapir and AI page (ai/index.html). See ../README.md.
   The two prompts are translated too (an AI tool understands them in any language), the Python
   example stays as it is. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Tapir Archicad MCP server for Claude and ChatGPT | Tapir': 'Claude और ChatGPT के लिए Tapir Archicad MCP सर्वर | Tapir',
    'The free Tapir Archicad MCP server: connect Claude, ChatGPT, Codex, Antigravity or a local model (LM Studio, Ollama) to Archicad through Tapir in four steps, with a prompt to start with and how to let an AI write a script.':
        'मुफ़्त Tapir Archicad MCP सर्वर: Tapir के ज़रिए Claude, ChatGPT, Codex, Antigravity या local model (LM Studio, Ollama) को चार steps में Archicad से जोड़ें, शुरुआत के लिए एक प्रॉम्प्ट, और AI से script कैसे लिखवाएँ।',
    '<a href="../">Tapir</a> / AI': '<a href="../">Tapir</a> / AI',
    'Tapir and <em>AI.</em>': 'Tapir और <em>AI।</em>',
    'An AI assistant can read your Archicad project and change it through Tapir. You ask in plain words; it sends the commands to the Archicad running on your computer.':
        'एक AI assistant, Tapir के ज़रिए आपका Archicad प्रोजेक्ट पढ़ और बदल सकता है। आप सीधे शब्दों में पूछते हैं; वह आपके कंप्यूटर पर चल रहे Archicad को कमांड भेजता है।',

    // Two ways
    'Two ways to <em>connect.</em>': 'जोड़ने के <em>दो तरीके।</em>',
    'Both talk to the same Tapir commands on port 19723, on your own computer.':
        'दोनों आपके अपने कंप्यूटर पर, port 19723 पर, उन्हीं Tapir कमांड से बात करते हैं।',
    'While you chat': 'Chat करते हुए',
    'An MCP server': 'एक MCP सर्वर',
    'The AI tool calls Tapir\'s commands itself, while you chat. Works with apps that support the Model Context Protocol (MCP), such as Claude, Antigravity, Codex, and local models in LM Studio or Ollama.':
        'आपके chat करते समय AI tool ख़ुद Tapir के कमांड चलाता है। यह उन apps के साथ काम करता है जो Model Context Protocol (MCP) को support करते हैं, जैसे Claude, Antigravity, Codex, और LM Studio या Ollama में local models।',
    'Set it up': 'Setup करें',
    'Any AI tool': 'कोई भी AI tool',
    'A script the AI writes': 'AI की लिखी script',
    'Any AI tool can write a short Python script that sends Tapir commands. You read it, then run it from the Tapir palette or a terminal.':
        'कोई भी AI tool एक छोटी Python script लिख सकता है जो Tapir कमांड भेजे। आप उसे पढ़ते हैं, फिर Tapir palette या terminal से चलाते हैं।',
    'How it works': 'यह कैसे काम करता है',

    // Set up the MCP server
    'Set up the MCP server': 'MCP सर्वर setup करें',
    'Connect it in <em>four steps.</em>': '<em>चार steps में जोड़ें।</em>',
    'The steps use Claude; for Antigravity, Codex, local models and other apps, only step 2 changes (see below). There is nothing to program, and the first time takes about ten minutes.':
        'Steps में Claude इस्तेमाल होता है; Antigravity, Codex, local models और दूसरे apps के लिए सिर्फ़ step 2 बदलता है (नीचे देखें)। कुछ भी program नहीं करना है, और पहली बार इसमें लगभग दस मिनट लगते हैं।',
    'Check what you need': 'देखें कि क्या चाहिए',
    '<strong>Archicad with Tapir:</strong> the Tapir Add-On loaded and a project open. Not yet? <a href="../start/#install">Install Tapir</a> first.':
        '<strong>Tapir के साथ Archicad:</strong> Tapir Add-On loaded हो और एक project खुला हो। अभी नहीं? पहले <a href="../start/#install">Tapir install करें</a>।',
    '<strong>uv:</strong> the tool that downloads and starts the MCP server. If you have run a script from the Tapir palette, it is already installed. If not, run the line below for your system, in PowerShell on Windows or in Terminal on macOS, then close that window.':
        '<strong>uv:</strong> वह tool जो MCP सर्वर download करके चलाता है। अगर आपने Tapir palette से कोई script चलाई है, तो यह पहले से install है। नहीं तो अपने system के लिए नीचे की line चलाएँ, Windows पर PowerShell में या macOS पर Terminal में, फिर वह window बंद कर दें।',
    '<strong>An AI app that works with MCP:</strong> Claude Desktop, Claude Code, Antigravity, Cursor, VS Code and others.':
        '<strong>MCP के साथ काम करने वाला AI app:</strong> Claude Desktop, Claude Code, Antigravity, Cursor, VS Code और दूसरे।',
    'Add Tapir to Claude': 'Tapir को Claude में जोड़ें',
    '<strong>Claude Desktop:</strong> open <em>Settings &gt; Developer</em> and click <em>Edit Config</em>. It shows the file <span class="mono">claude_desktop_config.json</span>; open it in a text editor.':
        '<strong>Claude Desktop:</strong> <em>Settings &gt; Developer</em> खोलें और <em>Edit Config</em> पर click करें। यह file <span class="mono">claude_desktop_config.json</span> दिखाता है; उसे किसी text editor में खोलें।',
    'Paste this into the file and save it. If the file already lists other servers, keep them: add only the <span class="mono">ArchicadTapir</span> entry inside <span class="mono">mcpServers</span>, with a comma after the entry before it.':
        'इसे file में paste करके save करें। अगर file में पहले से दूसरे सर्वर हैं, तो उन्हें रहने दें: <span class="mono">mcpServers</span> के अंदर सिर्फ़ <span class="mono">ArchicadTapir</span> वाली entry जोड़ें, और उससे पहले वाली entry के बाद एक comma लगाएँ।',
    '<strong>Claude Code:</strong> run this one line in a terminal instead of editing a file.':
        '<strong>Claude Code:</strong> file edit करने के बजाय terminal में यह एक line चलाएँ।',
    '<strong>Other apps</strong>, such as Antigravity, Codex, LM Studio, Ollama, Cursor or VS Code: see <a href="#other-apps">Other AI apps</a> below.':
        '<strong>दूसरे apps</strong>, जैसे Antigravity, Codex, LM Studio, Ollama, Cursor या VS Code: नीचे <a href="#other-apps">दूसरे AI apps</a> देखें।',
    '<strong>Claude Desktop from the Microsoft Store</strong> does not read this file. Download <span class="mono">tapir-archicad.mcpb</span> from the server\'s <a href="https://github.com/SzamosiMate/tapir-archicad-MCP/releases/latest">latest release</a> and open it with Claude Desktop instead.':
        '<strong>Microsoft Store वाला Claude Desktop</strong> यह file नहीं पढ़ता। उसकी जगह सर्वर के <a href="https://github.com/SzamosiMate/tapir-archicad-MCP/releases/latest">latest release</a> से <span class="mono">tapir-archicad.mcpb</span> download करें और उसे Claude Desktop से खोलें।',
    'Restart the app': 'App को restart करें',
    'Quit the app completely and open it again: closing its window is not enough. On Windows, right-click the Claude icon next to the clock and choose <em>Quit</em>. The first start takes a minute while uv downloads the server.':
        'App को पूरी तरह बंद करके फिर से खोलें: सिर्फ़ उसकी window बंद करना काफ़ी नहीं है। Windows पर घड़ी के पास वाले Claude icon पर right-click करके <em>Quit</em> चुनें। पहली बार शुरू होने में एक मिनट लगता है, जब uv सर्वर download करता है।',
    'Ask a first question': 'पहला सवाल पूछें',
    'With a project open in Archicad, start a new chat and ask the question below. The AI asks before it uses a Tapir tool; allow it. It answers with the open Archicad and its project name. Then try the <a href="#prompt">prompt to start with</a>.':
        'Archicad में एक project खुला रखकर नया chat शुरू करें और नीचे वाला सवाल पूछें। AI किसी Tapir tool को इस्तेमाल करने से पहले पूछता है; अनुमति दें। वह खुले Archicad और उसके project का नाम बताता है। फिर <a href="#prompt">शुरुआत का प्रॉम्प्ट</a> आज़माएँ।',
    'a first test': 'पहला test',
    'What Archicad projects do I have open?': 'मेरे कौन-से Archicad projects खुले हैं?',
    'Problems and fixes': 'समस्याएँ और हल',
    'What you see': 'आपको क्या दिखता है',
    'What to do': 'क्या करें',
    'The app cannot find <code>uvx</code>, or Tapir is not in its list of servers':
        'App को <code>uvx</code> नहीं मिलता, या उसकी सर्वर list में Tapir नहीं है',
    'An app started from the Start menu or the Dock may not find uv. Run <code>where uvx</code> (Windows) or <code>which uvx</code> (macOS) in a terminal and put the path it prints in place of <code>"uvx"</code>, for example <code>"C:\\\\Users\\\\you\\\\.local\\\\bin\\\\uvx.exe"</code>. In the file, write each backslash twice. Then restart the app.':
        'Start menu या Dock से शुरू किया गया app शायद uv न ढूँढ पाए। Terminal में <code>where uvx</code> (Windows) या <code>which uvx</code> (macOS) चलाएँ और जो path दिखे उसे <code>"uvx"</code> की जगह लिखें, जैसे <code>"C:\\\\Users\\\\you\\\\.local\\\\bin\\\\uvx.exe"</code>। File में हर backslash दो बार लिखें। फिर app को restart करें।',
    'The app reports an error in the settings file': 'App settings file में error बताता है',
    'A comma or bracket is missing or one too many. Every server entry but the last ends with a comma, and every <code>{</code> has its <code>}</code>. Compare the file with the text in step 2.':
        'कोई comma या bracket छूट गया है या ज़्यादा है। आख़िरी को छोड़कर हर सर्वर entry comma पर ख़त्म होती है, और हर <code>{</code> का अपना <code>}</code> होता है। File को step 2 के text से मिलाएँ।',
    'The AI finds no Archicad': 'AI को कोई Archicad नहीं मिलता',
    'Open a project in Archicad, and check that Tapir is loaded: it is listed in <em>Options &gt; Add-On Manager</em>. An Archicad without Tapir is reported as unavailable.':
        'Archicad में एक project खोलें और देखें कि Tapir loaded है: वह <em>Options &gt; Add-On Manager</em> में दिखता है। बिना Tapir वाला Archicad unavailable बताया जाता है।',
    'Something else': 'कुछ और',
    'The server writes a log to the folder <code>.tapir_mcp/logs</code> in your home folder. <a href="https://discord.gg/NAnSennmpY">Ask on Discord</a> with its last lines.':
        'सर्वर आपके home folder में <code>.tapir_mcp/logs</code> folder में log लिखता है। उसकी आख़िरी lines के साथ <a href="https://discord.gg/NAnSennmpY">Discord पर पूछें</a>।',

    // Other AI apps
    'Antigravity, OpenAI and local models': 'Antigravity, OpenAI और local models',
    'Other AI <em>apps.</em>': 'दूसरे AI <em>apps।</em>',
    'Steps 1, 3 and 4 above stay the same for every app; only where you add Tapir in step 2 changes.':
        'ऊपर के steps 1, 3 और 4 हर app के लिए एक जैसे हैं; सिर्फ़ step 2 में Tapir जोड़ने की जगह बदलती है।',
    'OpenAI: Codex and ChatGPT': 'OpenAI: Codex और ChatGPT',
    '<strong>Codex</strong>, OpenAI\'s agent, starts the Tapir server on your computer: its app, the <span class="mono">codex</span> command and its editor extension all read the same settings file, <span class="mono">~/.codex/config.toml</span>. Run the command in the first box once in a terminal, or paste the second box into that file.':
        'OpenAI का agent <strong>Codex</strong> आपके computer पर Tapir सर्वर चलाता है: उसका app, <span class="mono">codex</span> command और उसका editor extension, तीनों एक ही settings file <span class="mono">~/.codex/config.toml</span> पढ़ते हैं। पहले box का command एक बार terminal में चलाएँ, या दूसरा box उस file में paste करें।',
    '<strong>Chats in ChatGPT</strong> reach only MCP servers on the internet, not the one on your computer. There, let ChatGPT <a href="../ai/#scripts">write a script</a> instead.':
        '<strong>ChatGPT के chats</strong> सिर्फ़ internet पर मौजूद MCP सर्वरों तक पहुँचते हैं, आपके computer वाले तक नहीं। वहाँ ChatGPT से <a href="../ai/#scripts">script लिखवाएँ</a>।',
    'Google: Antigravity': 'Google: Antigravity',
    'In <strong>Antigravity</strong>\'s Agent panel, click <em>…</em> at the top, then <em>MCP Servers</em>, <em>Manage MCP Servers</em> and <em>View raw config</em>. It opens the file <span class="mono">mcp_config.json</span>: paste the text in the box (the same as in step 2) and save. If the file already lists other servers, keep them, as in step 2.':
        '<strong>Antigravity</strong> के Agent panel में ऊपर <em>…</em> पर click करें, फिर <em>MCP Servers</em>, <em>Manage MCP Servers</em> और <em>View raw config</em> पर। इससे file <span class="mono">mcp_config.json</span> खुलती है: box का text (step 2 वाला ही) paste करके save करें। अगर file में पहले से दूसरे सर्वर हैं, तो step 2 की तरह उन्हें रहने दें।',
    'Local models: LM Studio': 'Local models: LM Studio',
    'With a local model, the AI runs on your own computer, so what it reads from your project stays there. <strong>LM Studio</strong> downloads open models and chats with them in one app, and connects to MCP servers from version 0.3.17.':
        'Local model के साथ AI आपके अपने computer पर चलता है, इसलिए वह आपके project से जो पढ़ता है वह वहीं रहता है। <strong>LM Studio</strong> एक ही app में open models download करता है और उनसे chat करता है, और version 0.3.17 से MCP सर्वरों से जुड़ता है।',
    'Open the <em>Program</em> tab in the right sidebar, click <em>Install &gt; Edit mcp.json</em>, paste the text in the box (the same as in step 2) and save. LM Studio shows each Tapir call and waits for you to allow it.':
        'दाईं sidebar में <em>Program</em> tab खोलें, <em>Install &gt; Edit mcp.json</em> पर click करें, box का text (step 2 वाला ही) paste करें और save करें। LM Studio हर Tapir call दिखाता है और आपकी अनुमति का इंतज़ार करता है।',
    'Local models: Ollama': 'Local models: Ollama',
    '<strong>Ollama</strong> runs the model but does not connect to MCP servers itself. Its <span class="mono">ollama launch</span> command starts Claude Code or Codex on a local model instead, and they connect to Tapir: add Tapir to Claude Code once, then start it through Ollama. For Codex, add Tapir as above and run <span class="mono">ollama launch codex</span>.':
        '<strong>Ollama</strong> model चलाता है, पर ख़ुद MCP सर्वरों से नहीं जुड़ता। उसका <span class="mono">ollama launch</span> command इसके बजाय Claude Code या Codex को local model पर शुरू करता है, और वे Tapir से जुड़ते हैं: Tapir को Claude Code में एक बार जोड़ें, फिर उसे Ollama के ज़रिए शुरू करें। Codex के लिए Tapir ऊपर की तरह जोड़ें और <span class="mono">ollama launch codex</span> चलाएँ।',
    'Set the context length to at least 64000 tokens in Ollama\'s settings; with less, the agent loses track of the task.':
        'Ollama की settings में context length कम से कम 64000 tokens रखें; इससे कम में agent काम का सिरा खो देता है।',
    'Local models: Open WebUI': 'Local models: Open WebUI',
    '<strong>Open WebUI</strong>, a chat page often used with Ollama, connects to MCP servers over HTTP only, from version 0.6.31. Start the Tapir server with the command in the box and keep that terminal open. Then, in Open WebUI\'s admin settings, add a server of the type <em>MCP (Streamable HTTP)</em> with the address <span class="mono">http://127.0.0.1:8000/mcp</span>. When Open WebUI runs in Docker, use <span class="mono">http://host.docker.internal:8000/mcp</span>.':
        '<strong>Open WebUI</strong>, एक chat page जो अक्सर Ollama के साथ इस्तेमाल होता है, version 0.6.31 से MCP सर्वरों से सिर्फ़ HTTP पर जुड़ता है। box के command से Tapir सर्वर शुरू करें और वह terminal खुला रखें। फिर Open WebUI की admin settings में <em>MCP (Streamable HTTP)</em> type का एक सर्वर <span class="mono">http://127.0.0.1:8000/mcp</span> address के साथ जोड़ें। अगर Open WebUI Docker में चलता है, तो <span class="mono">http://host.docker.internal:8000/mcp</span> इस्तेमाल करें।',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Which local model</strong> Choose a model that supports tools: ollama.com marks them <em>tools</em>. Small models often call Tapir\'s tools wrongly or not at all; models of about 20B parameters and more, such as gpt-oss:20b or qwen3, are far more reliable, and need a computer with enough memory for them.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> कौन-सा local model</strong> ऐसा model चुनें जो tools support करता हो: ollama.com उन पर <em>tools</em> लिखता है। छोटे models अक्सर Tapir के tools ग़लत call करते हैं या बिल्कुल नहीं; लगभग 20B parameters और उससे बड़े models, जैसे gpt-oss:20b या qwen3, कहीं ज़्यादा भरोसेमंद हैं, और उनके लिए पर्याप्त memory वाला computer चाहिए।',
    'More apps': 'और apps',
    'App': 'App',
    'Where to add Tapir': 'Tapir कहाँ जोड़ें',
    'The text of step 2, in the file <code>~/.cursor/mcp.json</code>.':
        'Step 2 का text, file <code>~/.cursor/mcp.json</code> में।',
    'The <code>mcpServers</code> part of step 2, in the file <code>~/.gemini/settings.json</code>, next to the settings already in it.':
        'Step 2 का <code>mcpServers</code> वाला हिस्सा, file <code>~/.gemini/settings.json</code> में, उसमें पहले से मौजूद settings के साथ।',
    'The command <em>MCP: Add Server</em>, type <em>stdio</em>, with the command <code>uvx --from tapir-archicad-mcp archicad-server</code>. In VS Code\'s own <code>mcp.json</code> the key is <code>servers</code>, not <code>mcpServers</code>.':
        '<em>MCP: Add Server</em> command, type <em>stdio</em>, command <code>uvx --from tapir-archicad-mcp archicad-server</code> के साथ। VS Code की अपनी <code>mcp.json</code> में key <code>servers</code> है, <code>mcpServers</code> नहीं।',
    'Goose, Cline, Continue and others': 'Goose, Cline, Continue और दूसरे',
    'A server in the app\'s MCP settings with the command <code>uvx</code> and the arguments <code>--from tapir-archicad-mcp archicad-server</code>.':
        'App की MCP settings में एक सर्वर, command <code>uvx</code> और arguments <code>--from tapir-archicad-mcp archicad-server</code> के साथ।',

    // MCP servers
    'MCP servers': 'MCP सर्वर',
    'Tapir MCP <em>servers.</em>': 'Tapir के MCP <em>सर्वर।</em>',
    'These are community projects, not part of Tapir. The steps above use tapir-archicad-MCP; a fork\'s README says how to set it up and what it does differently.':
        'ये समुदाय के projects हैं, Tapir का हिस्सा नहीं। ऊपर के steps tapir-archicad-MCP इस्तेमाल करते हैं; किसी fork का README बताता है कि उसे कैसे setup करें और वह क्या अलग करता है।',
    'By SzamosiMate': 'SzamosiMate द्वारा',
    'The MCP server for Tapir that the others started from. It is also published on PyPI as the <span class="mono">tapir-archicad-mcp</span> package.':
        'Tapir का वह MCP सर्वर जिससे बाक़ी सब शुरू हुए। यह PyPI पर <span class="mono">tapir-archicad-mcp</span> पैकेज के रूप में भी प्रकाशित है।',
    'Its repository': 'इसकी repository',
    'The package on PyPI': 'PyPI पर package',
    'By the community': 'समुदाय द्वारा',
    'Its forks': 'इसके forks',
    'Versions of it that others changed and published. Check when each was last updated.':
        'इसके वे संस्करण जिन्हें दूसरों ने बदलकर प्रकाशित किया। देख लें कि हर एक आख़िरी बार कब अपडेट हुआ।',
    'See the forks': 'Forks देखें',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Careful</strong> An MCP server can change your model. Try it on a copy of your project first, and read what the AI is about to do before you allow it.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> सावधान</strong> MCP सर्वर आपका मॉडल बदल सकता है। पहले इसे अपने प्रोजेक्ट की एक copy पर आज़माएँ, और AI जो करने वाला है, उसकी अनुमति देने से पहले उसे पढ़ लें।',

    // A prompt to start with
    'A prompt to start with': 'शुरुआत के लिए एक प्रॉम्प्ट',
    'Start by <em>reading.</em>': 'शुरुआत <em>पढ़ने से।</em>',
    'Open a project in Archicad, with the Tapir Add-On loaded, and give your AI tool this prompt. It only reads, so it is safe to try on any project.':
        'Tapir Add-On load करके Archicad में एक प्रोजेक्ट खोलें, और अपने AI tool को यह प्रॉम्प्ट दें। यह सिर्फ़ पढ़ता है, इसलिए किसी भी प्रोजेक्ट पर आज़माना सुरक्षित है।',
    'When the answer looks right, ask for a change in the same plain words, and say exactly which elements it may change: "Set the property X to Y on the selected walls only."':
        'जब जवाब सही लगे, तो उन्हीं सीधे शब्दों में बदलाव माँगें, और साफ़ बताएँ कि वह कौन-से elements बदल सकता है: "सिर्फ़ चुनी गई walls पर property X को Y पर सेट करो।"',
    'read only': 'सिर्फ़ पढ़ना',
    'Use Tapir to look at the Archicad project I have open. Do not change anything; only read. 1. List the stories with their names and levels. 2. Count the walls, slabs, columns, doors and windows on each story. 3. Show the result as one table, one row per story. Tell me which Tapir commands you used.':
        'मेरे खुले हुए Archicad प्रोजेक्ट को देखने के लिए Tapir का इस्तेमाल करो।\nकुछ भी मत बदलो; सिर्फ़ पढ़ो।\n1. Stories को उनके नाम और levels के साथ सूचीबद्ध करो।\n2. हर story पर walls, slabs, columns, doors और windows गिनो।\n3. नतीजा एक table में दिखाओ, हर story के लिए एक row।\nमुझे बताओ कि तुमने कौन-से Tapir कमांड इस्तेमाल किए।',

    // Check the names first
    'Check the names first': 'पहले नाम जाँचें',
    'Check names, <em>don\'t guess.</em>': 'नाम जाँचें, <em>अंदाज़ा न लगाएँ।</em>',
    'Your words rarely match the names in the project: "fire rating" may be a property called <span class="mono">FireRating</span> in one template and <span class="mono">Feuerwiderstand</span> in another, and "level 2" may be the story "02 First Floor". An AI that guesses the name still gets an answer, only a wrong one: no values found, so "no doors have a fire rating".':
        'आपके शब्द project के नामों से शायद ही मेल खाते हैं: "fire rating" किसी template में <span class="mono">FireRating</span> नाम की property हो सकती है और दूसरे में <span class="mono">Feuerwiderstand</span>, और "level 2" story "02 First Floor" हो सकती है। जो AI नाम का अंदाज़ा लगाता है, उसे फिर भी जवाब मिलता है, बस गलत: कोई value नहीं मिली, इसलिए "किसी door की fire rating नहीं है"।',
    '<b aria-hidden="true">1</b><strong>Look the words up first</strong><span>Before a command whose parameters come from your words (a story, property, classification, layer, building material, composite, surface, zone category or element type), the AI sends those words to <a href="../archicad-addon/#ResolveNames">ResolveNames</a>, with the kind of each when it knows it. It only reads.</span>':
        '<b aria-hidden="true">1</b><strong>पहले शब्द खोजें</strong><span>जिस command के parameters आपके शब्दों से आते हैं (story, property, classification, layer, building material, composite, surface, zone category या element type), उससे पहले AI उन शब्दों को <a href="../archicad-addon/#ResolveNames">ResolveNames</a> को भेजता है, और जब उसे पता हो तो हर शब्द का प्रकार भी। यह command सिर्फ़ पढ़ता है।</span>',
    '<b aria-hidden="true">2</b><strong>Use what it returns</strong><span><span class="mono">found</span>: the item named exactly so, with the ids the other commands take (story index, attribute id, elementType, propertyId, classification ids). <span class="mono">closeMatches</span>: only similar names, best first; the AI asks you which one you meant instead of picking one itself.</span>':
        '<b aria-hidden="true">2</b><strong>जो लौटता है उसे इस्तेमाल करें</strong><span><span class="mono">found</span>: ठीक इसी नाम वाला item, उन ids के साथ जो बाकी commands लेते हैं (story index, attribute id, elementType, propertyId, classification ids)। <span class="mono">closeMatches</span>: सिर्फ़ मिलते-जुलते नाम, सबसे अच्छा पहले; AI ख़ुद कोई चुनने के बजाय आपसे पूछता है कि आपका मतलब किससे था।</span>',
    '<b aria-hidden="true">3</b><strong>Say "not in this project"</strong><span><span class="mono">notFound</span>: nothing in the project is close, so the project has no such item. The AI says "this project has no X" instead of guessing a name or reporting an empty result as the answer.</span>':
        '<b aria-hidden="true">3</b><strong>"इस project में नहीं" कहें</strong><span><span class="mono">notFound</span>: project में कुछ भी पास का नहीं है, इसलिए project में ऐसा कोई item नहीं है। AI नाम का अंदाज़ा लगाने या खाली नतीजे को जवाब बताने के बजाय कहता है "इस project में कोई X नहीं है"।</span>',
    'Add these lines to your prompt, or to the instructions of your MCP server, so the AI checks the names every time. They work the same when the AI writes a script: the script sends <span class="mono">ResolveNames</span> first and stops with a message on <span class="mono">notFound</span>.':
        'इन lines को अपने prompt में, या अपने MCP server के instructions में जोड़ें, ताकि AI हर बार नाम जाँचे। जब AI script लिखता है तब भी ये ऐसे ही काम करती हैं: script पहले <span class="mono">ResolveNames</span> भेजती है और <span class="mono">notFound</span> पर message देकर रुक जाती है।',
    'Before a change, ask for a preview. The commands that delete or replace, such as <a href="../archicad-addon/#DeleteElements">DeleteElements</a>, <a href="../archicad-addon/#DeleteAttributes">DeleteAttributes</a> and <a href="../archicad-addon/#DeleteAndReplaceAttributes">DeleteAndReplaceAttributes</a>, take <span class="mono">"dryRun": true</span>: nothing changes, and the response lists what would. The command reference says which commands have it.':
        'किसी बदलाव से पहले preview माँगें। जो commands delete या replace करते हैं, जैसे <a href="../archicad-addon/#DeleteElements">DeleteElements</a>, <a href="../archicad-addon/#DeleteAttributes">DeleteAttributes</a> और <a href="../archicad-addon/#DeleteAndReplaceAttributes">DeleteAndReplaceAttributes</a>, वे <span class="mono">"dryRun": true</span> लेते हैं: कुछ नहीं बदलता, और response बताता है कि क्या बदलता। Command reference बताता है कि किन commands में यह है।',
    'add to any request': 'किसी भी request में जोड़ें',
    'Before you use a name taken from my words (a story, property, classification, layer, building material, composite, surface, zone category or element type), check it with the Tapir command ResolveNames. - found: use the ids it returns. - closeMatches: ask me which one I mean. - notFound: tell me this project has no such item. Never guess a name. Before a command that deletes or replaces, run it with "dryRun": true if it has that input, and show me what it would change.':
        'मेरे शब्दों से लिया गया कोई नाम (story, property,\nclassification, layer, building material, composite,\nsurface, zone category या element type) इस्तेमाल करने से\nपहले, उसे Tapir command ResolveNames से जाँचो।\n- found: जो ids वह लौटाए, वही इस्तेमाल करो।\n- closeMatches: मुझसे पूछो कि मेरा मतलब किससे है।\n- notFound: मुझे बताओ कि इस project में ऐसा कोई item नहीं है।\n  कभी नाम का अंदाज़ा मत लगाओ।\nजो command delete या replace करता है, अगर उसमें\n"dryRun": true input है तो उसे पहले उसी के साथ चलाओ,\nऔर मुझे दिखाओ कि वह क्या बदलेगा।',

    // When the AI writes a script
    'When the AI writes a script': 'जब AI script लिखता है',
    'Describe it, <em>run it.</em>': 'बताएँ, <em>चलाएँ।</em>',
    'Without an MCP server, describe the task, give the AI the command list, and run the script it writes.':
        'MCP सर्वर के बिना: काम बताएँ, AI को कमांड की सूची दें, और उसकी लिखी script चलाएँ।',
    '<b aria-hidden="true">1</b><strong>Describe what you want</strong><span>For example: "Extract all composite exterior walls on level 2 and calculate their net volume."</span>':
        '<b aria-hidden="true">1</b><strong>बताएँ कि आपको क्या चाहिए</strong><span>उदाहरण के लिए: "Level 2 की सभी composite exterior walls निकालो और उनका net volume निकालो।"</span>',
    '<b aria-hidden="true">2</b><strong>Share the command list</strong><span>Give the AI the <a href="../archicad-addon/">command reference</a> and the working example below. Ask for Python\'s standard library only, on port 19723.</span>':
        '<b aria-hidden="true">2</b><strong>कमांड की सूची दें</strong><span>AI को <a href="../archicad-addon/">कमांड संदर्भ</a> और नीचे दिया गया काम करने वाला उदाहरण दें। सिर्फ़ Python की standard library और port 19723 माँगें।</span>',
    '<b aria-hidden="true">3</b><strong>Read it, then run it</strong><span>Read the script before you run it, from the Tapir palette or a terminal. Try one that changes the model on a copy of your project first.</span>':
        '<b aria-hidden="true">3</b><strong>पढ़ें, फिर चलाएँ</strong><span>Script को Tapir palette या terminal से चलाने से पहले पढ़ें। जो script मॉडल बदलती है, उसे पहले अपने प्रोजेक्ट की copy पर आज़माएँ।</span>',
    'for Claude or any AI tool': 'Claude या किसी भी AI tool के लिए',
    'Write a Python script that uses only the standard library and sends Tapir commands to Archicad on http://127.0.0.1:19723, like the example I attach. Use the Tapir command reference I attach. Extract all composite exterior walls on level 2 and calculate their net volume. Only read the model; change nothing.':
        'एक Python script लिखो जो सिर्फ़ standard library\nइस्तेमाल करे और http://127.0.0.1:19723 पर\nArchicad को Tapir कमांड भेजे, साथ दिए उदाहरण की तरह।\nसाथ दिया गया Tapir कमांड संदर्भ इस्तेमाल करो।\n\nLevel 2 की सभी composite exterior walls निकालो\nऔर उनका net volume निकालो।\n\nमॉडल को सिर्फ़ पढ़ो; कुछ मत बदलो।',

    // Next step
    'Next step': 'अगला क़दम',
    'Install Tapir': 'Tapir इंस्टॉल करें',
    'Install Tapir, then give your AI tool the prompt above.':
        'Tapir इंस्टॉल करें, फिर अपने AI tool को ऊपर वाला प्रॉम्प्ट दें।',
    'Get started': 'शुरू करें',
    'The command reference': 'कमांड संदर्भ',
    'The list to give the AI: every command with its schema.':
        'AI को देने वाली सूची: हर कमांड, उसके schema के साथ।',
    'Open the reference': 'संदर्भ खोलें',
    'Show what you built': 'जो बनाया, वह दिखाएँ',
    'Ask about MCP servers and share your prompts.': 'MCP सर्वर के बारे में पूछें और अपने प्रॉम्प्ट शेयर करें।',
    'Join Discord': 'Discord से जुड़ें',

    // The drawn chat, and the folded commands and example
    'Ask in plain <em>words.</em>':
        'अपने <em>शब्दों में पूछें।</em>',
    'You write what you want to know or change. The assistant asks Archicad through Tapir, shows you what it found, and asks before it changes anything.':
        'आप लिखते हैं कि क्या जानना या बदलना है। Assistant, Tapir के ज़रिए Archicad से पूछता है, आपको दिखाता है कि उसे क्या मिला, और कुछ भी बदलने से पहले पूछता है।',
    'AI assistant':
        'AI assistant',
    'Which doors on the ground floor have no fire rating?':
        'Ground floor के किन दरवाज़ों की fire rating नहीं है?',
    'Tapir: read the doors of the Ground Floor':
        'Tapir: Ground floor के दरवाज़े पढ़ें',
    'Allowed':
        'अनुमति दी',
    '4 of the 6 doors have no fire rating: D02, D03, D05 and D06. I have selected them in Archicad. Shall I set their fire rating to 30 minutes?':
        '6 में से 4 दरवाज़ों की fire rating नहीं है: D02, D03, D05 और D06। मैंने उन्हें Archicad में select कर दिया है। क्या मैं उनकी fire rating 30 मिनट कर दूँ?',
    'Yes, all four.':
        'हाँ, चारों की।',
    'Tapir: change the fire rating of 4 doors':
        'Tapir: 4 दरवाज़ों की fire rating बदलें',
    'Done: D02, D03, D05 and D06 now have a fire rating of 30 minutes.':
        'हो गया: D02, D03, D05 और D06 की fire rating अब 30 मिनट है।',
    'The ground floor plan with the four doors the assistant found marked: D02, D03, D05 and D06':
        'Ground floor का plan, जिसमें assistant को मिले चार दरवाज़े चिह्नित हैं: D02, D03, D05 और D06',
    'A drawn example. Your assistant\'s words will differ, but it works the same way: it reads first, and you allow each step.':
        'एक बनाया हुआ उदाहरण। आपके assistant के शब्द अलग होंगे, पर वह इसी तरह काम करता है: पहले पढ़ता है, और हर क़दम की अनुमति आप देते हैं।',
    'Two ways to connect':
        'जुड़ने के दो तरीक़े',
    'No uv yet? The line that installs it':
        'अभी uv नहीं है? उसे install करने वाली line',
    'Show the line for Claude Code':
        'Claude Code वाली line दिखाएँ',
    'Show the working example to give the AI':
        'AI को देने वाला चालू उदाहरण दिखाएँ',
    // Where each box goes
    'Paste into': 'इसमें पेस्ट करें:',
    'Or paste into': 'या इसमें पेस्ट करें:',
    'Run once in a terminal': 'टर्मिनल में एक बार चलाएँ',
    'Run in a terminal, each time': 'हर बार टर्मिनल में चलाएँ',
    'Run in a terminal and keep it open': 'टर्मिनल में चलाएँ और खुला रखें',
    // The chat's plan: the room names of the home page's plan
    'Studio': 'स्टूडियो',
    'Office': 'ऑफ़िस',
    'Meeting': 'मीटिंग',
    'WC': 'WC',
    'Store': 'स्टोर',
    'Kitchen': 'रसोई',
    'Corridor': 'गलियारा',
    // What to do with each code box
    'Run in PowerShell': 'PowerShell में चलाएँ',
    'Run in Terminal': 'Terminal में चलाएँ',
    'Type in a new chat': 'नई चैट में लिखें',
    'Type in the chat': 'चैट में लिखें',
    'Add to your message in the chat': 'चैट में अपने संदेश में जोड़ें',
    'Attach to your message, as tapir_example.py': 'tapir_example.py के रूप में अपने संदेश के साथ जोड़ें',

    // Graphisoft's own AI (Archicad 30): the comparison with Tapir
    'Graphisoft’s own AI': 'Graphisoft का अपना AI',
    'Graphisoft’s own <em>AI.</em>': 'Graphisoft का अपना <em>AI।</em>',
    'Archicad 30 brings Graphisoft’s own MCP support, in beta: an AI Assistant inside Archicad, and a server that desktop AI apps connect to. It works next to Tapir, not instead of it.':
        'Archicad 30 में Graphisoft का अपना MCP support आया है, beta में: Archicad के अंदर एक AI Assistant, और एक server जिससे desktop AI apps जुड़ते हैं। यह Tapir के साथ काम करता है, उसकी जगह नहीं।',
    'Graphisoft’s Archicad MCP and Tapir': 'Graphisoft का Archicad MCP और Tapir',
    'Topic': 'विषय',
    'Graphisoft’s Archicad MCP (Beta)': 'Graphisoft का Archicad MCP (Beta)',
    'Tapir with an MCP server': 'MCP server के साथ Tapir',
    'Archicad versions': 'Archicad versions',
    'What it costs': 'कितना खर्च',
    'An Archicad Collaborate or Max subscription, and AI credits':
        'Archicad Collaborate या Max subscription, और AI credits',
    'Free and open source: no plan or credits needed': 'मुफ़्त और open source: कोई plan या credits नहीं चाहिए',
    'AI apps': 'AI apps',
    'Archicad’s own AI Assistant, or Claude Desktop, Cursor and other MCP apps, or a local model':
        'Archicad का अपना AI Assistant, या Claude Desktop, Cursor और दूसरे MCP apps, या कोई local model',
    'Claude, Codex, Antigravity, Cursor and other MCP apps, or a local model':
        'Claude, Codex, Antigravity, Cursor और दूसरे MCP apps, या कोई local model',
    'What the AI can do': 'AI क्या कर सकता है',
    'Read elements, and change their properties, parameters and attributes after a preview. Graphisoft lists door, window and object parameters among its limits.':
        'Elements पढ़ना, और preview के बाद उनकी properties, parameters और attributes बदलना। Graphisoft दरवाज़ों, खिड़कियों और objects के parameters को इसकी सीमाओं में गिनता है।',
    'More than 800 commands: create walls, slabs, zones and objects, change element settings, properties and classifications, and work with views, layouts and issues.':
        '800 से ज़्यादा commands: walls, slabs, zones और objects बनाना, elements की settings, properties और classifications बदलना, और views, layouts और issues के साथ काम करना।',
    'Status': 'Status',
    'Beta': 'Beta',
    'A new release every week': 'हर हफ़्ते नई release',
    '<strong>Use both.</strong> An AI app can connect to Graphisoft’s server and a Tapir MCP server at the same time, and use whichever has the command it needs.':
        '<strong>दोनों इस्तेमाल करें।</strong> एक AI app एक साथ Graphisoft के server और Tapir MCP server से जुड़ सकता है, और जिसके पास ज़रूरी command हो उसे इस्तेमाल कर सकता है।',
    'From Graphisoft’s <a href="https://www.graphisoft.com/en-us/plans-and-products/ai-solutions/">AI Solutions</a> page and the <a href="https://help.graphisoft.com/AC/30/INT/Topics/001_GettingHelp/AI_Assistant/ManageElementsMCP.html">Archicad 30 help</a>, December 2026. Both are in beta and may change.':
        'Graphisoft के <a href="https://www.graphisoft.com/en-us/plans-and-products/ai-solutions/">AI Solutions</a> page और <a href="https://help.graphisoft.com/AC/30/INT/Topics/001_GettingHelp/AI_Assistant/ManageElementsMCP.html">Archicad 30 help</a> से, दिसंबर 2026। दोनों beta में हैं और बदल सकते हैं।',
    'Discord': 'Discord',
    'Every Archicad version Tapir supports': 'Tapir जिन Archicad versions को support करता है, वे सभी',
    'AI in Archicad: MCP server or AI-written scripts | Tapir': 'Archicad में AI: MCP सर्वर या AI के लिखे scripts | Tapir',
    'Ask the AI to check the names it takes from your words before it uses them: <a href="../mcp/#names">check names, don\'t guess</a> works for scripts too.': 'AI से कहें कि आपके शब्दों से लिए नाम इस्तेमाल करने से पहले जाँचे: <a href="../mcp/#names">नाम जाँचें, अंदाज़ा न लगाएँ</a> scripts पर भी लागू होता है।',
    'Two ways to use Claude, ChatGPT or a local model with Archicad through Tapir: the Tapir Archicad MCP server, which the AI uses while you chat, or a Python script the AI writes and you run.': 'Tapir के ज़रिए Archicad के साथ Claude, ChatGPT या local model इस्तेमाल करने के दो तरीके: Tapir Archicad MCP सर्वर, जिसे AI chat के दौरान इस्तेमाल करता है, या एक Python script जिसे AI लिखता है और आप चलाते हैं।'
});
