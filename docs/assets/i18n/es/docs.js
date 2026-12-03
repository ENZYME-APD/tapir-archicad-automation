/* Español: the Docs page (docs/index.html). See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Archicad automation docs | Tapir': 'Documentación de automatización de Archicad | Tapir',
    '<a href="../">Tapir</a> / Docs': '<a href="../">Tapir</a> / Docs',

    // References
    'Tapir commands': 'Comandos de Tapir',
    'Search by name, filter by the version a command came in, and open any command for its input and output schema and a Python example.':
        'Busca por nombre, filtra por la versión en la que llegó un comando y abre cualquier comando para ver su esquema de entrada y salida y un ejemplo en Python.',
    'Open the reference': 'Abrir la referencia',

    // How it works
    'How it works': 'Cómo funciona',
    'How it <em>works.</em>': 'Cómo <em>funciona.</em>',
    'Tapir is an Archicad add-on that turns native API functions into a stateless JSON server on port 19723. Anything that can send an HTTP request can drive Archicad.':
        'Tapir es un add-on de Archicad que convierte funciones nativas de la API en un servidor JSON sin estado en el puerto 19723. Cualquier cosa que pueda enviar una petición HTTP puede controlar Archicad.',
    'Grasshopper, Python scripts and AI tools send JSON over HTTP to the Tapir Add-On, which calls Archicad\'s C++ API on the BIM model.':
        'Grasshopper, los scripts de Python y las herramientas de IA envían JSON por HTTP al add-on Tapir, que llama a la API C++ de Archicad sobre el modelo BIM.',
    '<strong>Grasshopper</strong><span>The tapir components</span>': '<strong>Grasshopper</strong><span>Los componentes tapir</span>',
    '<strong>Python scripts</strong><span>The palette, or your own</span>': '<strong>Scripts de Python</strong><span>Los de la paleta o los tuyos</span>',
    '<strong>AI and MCP</strong><span>Assistants and MCP servers</span>': '<strong>IA y MCP</strong><span>Asistentes y servidores MCP</span>',
    '↓ JSON over HTTP ↓': '↓ JSON por HTTP ↓',
    '<strong>Tapir Add-On</strong><span>A stateless JSON layer: one command per request</span>':
        '<strong>Add-on Tapir</strong><span>Una capa JSON sin estado: un comando por petición</span>',
    '<strong>Archicad</strong><span>The BIM model and its C++ API</span>': '<strong>Archicad</strong><span>El modelo BIM y su API C++</span>',

    // Anatomy of a call
    'Anatomy of a call': 'Anatomía de una llamada',
    'Every Tapir command is sent the same way; only <code>commandName</code> and <code>addOnCommandParameters</code> change. <a href="../start/#python">Your first Python script</a>':
        'Todos los comandos de Tapir se envían igual; solo cambian <code>commandName</code> y <code>addOnCommandParameters</code>. <a href="../start/#python">Tu primer script en Python</a>',

    'Get started': 'Empezar',

    // The page head, Learn, References, Coverage and limits, Next step
    'The <em>docs.</em>': 'La <em>documentación.</em>',
    'Guides to learn Tapir, references to look things up, and what Tapir covers of the Archicad API.':
        'Guías para aprender Tapir, referencias para consultar y lo que Tapir cubre de la API de Archicad.',
    'Learn it <em>step by step.</em>': 'Aprende <em>paso a paso.</em>',
    'New to Tapir? Each guide goes from installing to a result in Archicad.':
        '¿Nuevo en Tapir? Cada guía va desde la instalación hasta un resultado en Archicad.',
    'No programming': 'Sin programar',
    'From download to your first script in about ten minutes.': 'De la descarga a tu primer script en unos diez minutos.',
    'Install Tapir': 'Instala Tapir',
    'Run your first script': 'Ejecuta tu primer script',
    'Connect an AI assistant': 'Conectar un asistente de IA',
    'Add more scripts': 'Añade más scripts',
    'Write a script of your own': 'Escribe tu propio script',
    'One task each': 'Una tarea cada uno',
    'A whole task in Archicad, from start to finish, with the script that does it.':
        'Una tarea completa en Archicad, de principio a fin, con el script que la hace.',
    'Export properties to Excel': 'Exportar propiedades a Excel',
    'Connect Grasshopper to Archicad': 'Conectar Grasshopper con Archicad',
    'Batch rename views': 'Renombrar vistas en lote',
    'Number doors and windows by room': 'Numerar puertas y ventanas por habitación',
    'Your first Python script': 'Tu primer script en Python',
    'The videos': 'Los vídeos',
    'Visual scripting': 'Programación visual',
    'Read, change and create Archicad elements from Rhino, without writing code.':
        'Lee, cambia y crea elementos de Archicad desde Rhino, sin escribir código.',
    'Install the plugin': 'Instalar el plugin',
    'One component per Archicad tool': 'Un componente por herramienta de Archicad',
    'A first definition: one wall': 'Una primera definición: un muro',
    'Every component and its inputs': 'Cada componente y sus entradas',
    'Plain words': 'Palabras sencillas',
    'Let an AI assistant read and change your model, or write a script for you.':
        'Deja que un asistente de IA lea y cambie tu modelo, o que escriba un script por ti.',
    'Connect Claude, Codex or Antigravity': 'Conecta Claude, Codex o Antigravity',
    'Other AI apps and local models': 'Otras apps de IA y modelos locales',
    'A first prompt': 'Un primer prompt',
    'Let an AI write a script': 'Que una IA escriba un script',
    'References': 'Referencias',
    'Look it <em>up.</em>': '<em>Consulta.</em>',
    'When you know what you want to do: the names, the parameters and an example.':
        'Cuando sabes lo que quieres hacer: los nombres, los parámetros y un ejemplo.',
    'Elements': 'Elementos',
    'Views, layouts and the Navigator': 'Vistas, layouts y el Navegador',
    'Attributes': 'Atributos',
    'Properties': 'Propiedades',
    'Classifications': 'Clasificaciones',
    'IFC': 'IFC',
    'All commands': 'Todos los comandos',
    'Every component of the plugin with its inputs, outputs and the Tapir commands it calls, and the JSON keys of the tool components.':
        'Cada componente del plugin con sus entradas, sus salidas y los comandos de Tapir que llama, y las claves JSON de los componentes de herramienta.',
    'Python': 'Python',
    'The Python client': 'El cliente de Python',
    '<span class="mono">multiconn_archicad</span> is Tapir\'s official Python client: a method for every Tapir and official command, parameters checked before they are sent, and typed answers.':
        '<span class="mono">multiconn_archicad</span> es el cliente oficial de Python de Tapir: un método para cada comando de Tapir y oficial, parámetros comprobados antes de enviarse y respuestas tipadas.',
    'Its getting started page': 'Su página de primeros pasos',
    'Its documentation': 'Su documentación',
    'On PyPI': 'En PyPI',
    'For AI tools': 'Para herramientas de IA',
    'Docs for machines': 'Documentación para máquinas',
    'Every command with its schemas and example, in files an AI assistant or a script can read.':
        'Cada comando con sus esquemas y su ejemplo, en archivos que un asistente de IA o un script pueden leer.',
    'Coverage and limits': 'Cobertura y límites',
    'What it <em>covers.</em>': 'Lo que <em>cubre.</em>',
    'Four pages that answer whether Tapir reaches something, each kept up to date from the code.':
        'Cuatro páginas que responden si Tapir llega a algo, cada una actualizada a partir del código.',
    'Where to check': 'Dónde comprobarlo',
    'Your question': 'Tu pregunta',
    'Where to look': 'Dónde mirar',
    'Can the Archicad API do it at all?': '¿Puede hacerlo la API de Archicad?',
    '<a href="../limits/">API limits</a>: what people ask for that the Archicad API does not offer, with what to do instead.':
        '<a href="../limits/">Límites de la API</a>: lo que se pide y la API de Archicad no ofrece, con qué hacer en su lugar.',
    'Does Tapir use this function of the Archicad API?': '¿Usa Tapir esta función de la API de Archicad?',
    '<a href="../api-coverage/">API coverage</a>: every function of the API and whether Tapir uses it, is working on it or skipped it, updated every hour.':
        '<a href="../api-coverage/">Cobertura de la API</a>: cada función de la API y si Tapir la usa, trabaja en ella o la omitió, actualizada cada hora.',
    'Can a command change this setting of an element?': '¿Puede un comando cambiar este ajuste de un elemento?',
    '<a href="../field-coverage/">Field coverage</a>: the settings of each element type, and which a command has a key for.':
        '<a href="../field-coverage/">Cobertura de campos</a>: los ajustes de cada tipo de elemento y cuáles tienen una clave en un comando.',
    'Is there a Grasshopper component for this command?': '¿Hay un componente de Grasshopper para este comando?',
    '<a href="../gh-coverage/">Grasshopper coverage</a>: which commands have a component, and which inputs each component still lacks.':
        '<a href="../gh-coverage/">Cobertura de Grasshopper</a>: qué comandos tienen un componente y qué entradas le faltan aún a cada componente.',
    'Next step': 'Siguiente paso',
    'Stuck?': '¿Atascado?',
    'Ask on Discord': 'Preguntar en Discord',
    'Architects, developers and the maintainers answer there. Or open an issue on GitHub.':
        'Allí responden arquitectos, desarrolladores y los mantenedores. O abre un issue en GitHub.',
    'Join Discord': 'Únete a Discord',
    'Open an issue': 'Abrir una issue',
    'Tapir\'s documentation: guides and tutorials, every JSON command, the Grasshopper components, the Python client, what Tapir covers of the Archicad API, and how a call to Tapir works.':
        'La documentación de Tapir: guías y tutoriales, cada comando JSON, los componentes de Grasshopper, el cliente de Python, lo que Tapir cubre de la API de Archicad y cómo funciona una llamada a Tapir.'
});
