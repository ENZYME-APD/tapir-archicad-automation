/* Français: the Help test page (test/index.html). See ../README.md.
   Command names, file names, code, button and menu names of the runner window, and texts the runner or Windows shows stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'A change that passes goes out in the next Monday\'s release. The <a href="../roadmap/">Roadmap</a> shows what is coming, and <a href="../community/#bots">How fixes happen</a> follows a change from a report to a release.':
        'Une modification qui réussit sort dans la version du lundi suivant. La <a href="../roadmap/">Feuille de route</a> montre ce qui arrive, et <a href="../community/#bots">Comment les bugs sont corrigés</a> suit une modification du signalement à la version.',
    'Help test Tapir in your own Archicad | Tapir': 'Aidez à tester Tapir dans votre propre Archicad | Tapir',
    'Set up the Tapir test runner on Windows: it tries new Tapir features and fixes in your own Archicad while it is closed, puts your Tapir back and posts the result on GitHub.':
        'Installez le test runner de Tapir sous Windows : il essaie les nouvelles fonctions et les correctifs de Tapir dans votre propre Archicad pendant qu\'il est fermé, remet votre Tapir en place et publie le résultat sur GitHub.',
    '<a href="../">Tapir</a> / <a href="../community/">Community</a> / Help test':
        '<a href="../">Tapir</a> / <a href="../community/">Communauté</a> / Aider à tester',
    'Help test <em>Tapir.</em>': 'Aidez à tester <em>Tapir.</em>',
    'The Tapir test runner tries new features and fixes in your own Archicad, by itself, and tells the developers whether they work. You don\'t need to know programming, and setting it up takes about 15 minutes, once.':
        'Le test runner de Tapir essaie tout seul les nouvelles fonctions et les correctifs dans votre propre Archicad, et dit aux développeurs s\'ils fonctionnent. Inutile de savoir programmer, et l\'installation prend environ 15 minutes, une seule fois.',

    // What it does
    'What it does on your <em>computer.</em>': 'Ce qu\'il fait sur votre <em>ordinateur.</em>',
    'It only works while Archicad is closed, and it never opens your own projects.':
        'Il ne travaille que lorsqu\'Archicad est fermé, et n\'ouvre jamais vos propres projets.',
    '<b>Closed</b><strong>Only while Archicad is closed</strong><span>It never touches an Archicad you have open, so it never gets in the way of your work.</span>':
        '<b>Fermé</b><strong>Seulement quand Archicad est fermé</strong><span>Il ne touche jamais à un Archicad ouvert, il ne gêne donc jamais votre travail.</span>',
    '<b>Empty</b><strong>A new, empty project</strong><span>It starts Archicad with an untitled project, tries the new Tapir version for a minute or two and closes Archicad again.</span>':
        '<b>Vide</b><strong>Un nouveau projet vide</strong><span>Il lance Archicad avec un projet sans titre, essaie la nouvelle version de Tapir pendant une minute ou deux, puis referme Archicad.</span>',
    '<b>Restored</b><strong>Your Tapir put back</strong><span>Afterwards your own Tapir is back exactly as it was. Nothing in your Archicad installation changes.</span>':
        '<b>Restauré</b><strong>Votre Tapir remis en place</strong><span>Ensuite, votre propre Tapir est exactement comme avant. Rien ne change dans votre installation d\'Archicad.</span>',
    '<b>Public</b><strong>Results on GitHub</strong><span>It posts each result, pass or fail, on GitHub under your name, so the developers see it.</span>':
        '<b>Public</b><strong>Résultats sur GitHub</strong><span>Il publie chaque résultat, réussi ou non, sur GitHub sous votre nom, pour que les développeurs le voient.</span>',

    // What you need
    'What you need': 'Ce qu\'il vous faut',
    'Archicad 26 or newer, any versions you have installed.':
        'Archicad 26 ou plus récent, toutes les versions que vous avez installées.',
    'A free <a href="https://github.com/signup">GitHub account</a>.':
        'Un <a href="https://github.com/signup">compte GitHub</a> gratuit.',
    'Python, a free program the runner is written in. Step 1 installs it.':
        'Python, un programme gratuit dans lequel le runner est écrit. L\'étape 1 l\'installe.',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Good to know</strong> The runner installs Tapir versions that are still being tested, built from public pull requests. If you can, use it under a Windows user of its own, not the one your live projects are open under.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> Bon à savoir</strong> Le runner installe des versions de Tapir encore en test, construites à partir de pull requests publiques. Si possible, utilisez-le sous un utilisateur Windows à part, pas celui sous lequel vos projets en cours sont ouverts.',

    // Set it up
    'Set it up': 'Installation',
    'Set it <em>up.</em>': 'Mise en <em>place.</em>',
    'Three steps, once. After that, one double-click opens the runner.':
        'Trois étapes, une seule fois. Ensuite, un double-clic ouvre le runner.',
    'Install Python': 'Installer Python',
    'Go to <a href="https://www.python.org/downloads/windows/">python.org</a>, click the top <em>Download Python 3.x</em> button and open the downloaded file. On its first screen, tick <em>Add python.exe to PATH</em> at the bottom: this matters. Click <em>Install Now</em>, and close it when it says <em>Setup was successful</em>.':
        'Allez sur <a href="https://www.python.org/downloads/windows/">python.org</a>, cliquez sur le bouton <em>Download Python 3.x</em> en haut et ouvrez le fichier téléchargé. Sur son premier écran, cochez <em>Add python.exe to PATH</em> en bas : c\'est important. Cliquez sur <em>Install Now</em>, et fermez-le quand il affiche <em>Setup was successful</em>.',
    'Already have Python 3.10 or newer? Skip this step.':
        'Vous avez déjà Python 3.10 ou plus récent ? Passez cette étape.',
    'Download the test runner': 'Télécharger le test runner',
    'Download the runner, right-click the ZIP and choose <em>Extract All…</em>, and pick a place you will find again, for example your <em>Documents</em> folder.':
        'Téléchargez le runner, faites un clic droit sur le ZIP et choisissez <em>Extract All…</em> (« Extraire tout… » dans Windows en français), puis choisissez un emplacement que vous retrouverez, par exemple votre dossier <em>Documents</em>.',
    'The runner is also in Tapir\'s <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/archive/refs/heads/main.zip">source code</a>, as the folder <code>tools/community-test-runner</code>.':
        'Le runner se trouve aussi dans le <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/archive/refs/heads/main.zip">code source</a> de Tapir, dans le dossier <code>tools/community-test-runner</code>.',
    'Start it': 'Le lancer',
    'Double-click <code>Start Tapir Test Runner.bat</code> in that folder. If Windows shows <em>Windows protected your PC</em>, click <em>More info</em>, then <em>Run anyway</em>: Windows shows this for any file downloaded from the internet that is not from the Store.':
        'Double-cliquez sur <code>Start Tapir Test Runner.bat</code> dans ce dossier. Si Windows affiche <em>Windows protected your PC</em> (« Windows a protégé votre ordinateur » dans Windows en français), cliquez sur <em>More info</em> (« Informations complémentaires »), puis sur <em>Run anyway</em> (« Exécuter quand même ») : Windows affiche cela pour tout fichier téléchargé sur Internet qui ne vient pas du Store.',
    'A black window asks a few questions. Press Enter to accept the suggestion shown in square brackets:':
        'Une fenêtre noire pose quelques questions. Appuyez sur Entrée pour accepter la suggestion affichée entre crochets :',
    '<strong>Archicad versions:</strong> press Enter to test every Archicad it found, or type the ones you want, for example <code>29,30</code>.':
        '<strong>Versions d\'Archicad :</strong> appuyez sur Entrée pour tester chaque Archicad trouvé, ou tapez celles que vous voulez, par exemple <code>29,30</code>.',
    '<strong>GitHub token:</strong> press Enter to open the GitHub page and sign in. Type <code>Tapir test runner</code> as the note, choose an expiration (90 days is fine), leave only <em>public_repo</em> ticked and click <em>Generate token</em>. Copy the code that starts with <code>ghp_</code>, right-click in the black window to paste it and press Enter. Nothing appears while you paste; that is normal.':
        '<strong>Jeton GitHub :</strong> appuyez sur Entrée pour ouvrir la page GitHub et connectez-vous. Tapez <code>Tapir test runner</code> comme note (Note), choisissez une expiration (90 jours, c\'est bien), ne laissez cochée que <em>public_repo</em> et cliquez sur <em>Generate token</em>. Copiez le code qui commence par <code>ghp_</code>, faites un clic droit dans la fenêtre noire pour le coller et appuyez sur Entrée. Rien ne s\'affiche pendant que vous collez ; c\'est normal.',
    '<strong>Forks:</strong> press Enter.': '<strong>Forks :</strong> appuyez sur Entrée.',
    '<strong>Start with Windows:</strong> type <code>y</code> if the runner should open by itself when you log on, so it tests whenever your computer is on and Archicad is closed.':
        '<strong>Démarrer avec Windows :</strong> tapez <code>y</code> si le runner doit s\'ouvrir tout seul quand vous ouvrez votre session, pour qu\'il teste dès que votre ordinateur est allumé et qu\'Archicad est fermé.',
    '<strong>Claude Code skill:</strong> press Enter. That one is for developers.':
        '<strong>Skill Claude Code :</strong> appuyez sur Entrée. Cette question s\'adresse aux développeurs.',
    'Then the runner\'s window opens. From now on, double-clicking <code>Start Tapir Test Runner.bat</code> opens it directly.':
        'La fenêtre du runner s\'ouvre alors. Désormais, un double-clic sur <code>Start Tapir Test Runner.bat</code> l\'ouvre directement.',

    // Use it
    'Use it': 'Utilisation',
    'Using the <em>window.</em>': 'Utiliser la <em>fenêtre.</em>',
    'A list of the changes waiting on GitHub at the top, a row of buttons, and a log at the bottom that says what is happening.':
        'En haut, la liste des modifications en attente sur GitHub, puis une rangée de boutons, et en bas un journal qui indique ce qui se passe.',
    'The list and the buttons': 'La liste et les boutons',
    '<strong>The list</strong> shows the changes (<em>pull requests</em>) waiting for a test, which Archicad versions are ready and the last results. Gray rows are ones you can\'t test; that\'s fine.':
        '<strong>La liste</strong> montre les modifications (<em>pull requests</em>) en attente de test, les versions d\'Archicad prêtes et les derniers résultats. Les lignes grises sont celles que vous ne pouvez pas tester ; ce n\'est pas grave.',
    '<strong>Find, Label and State</strong> above the list shorten it to what you are looking for, for example what is <em>Ready to test</em>. They only change what you see: automatic testing tests the rest too. <em>Reset filters</em> shows everything again.':
        '<strong>Find, Label et State</strong>, au-dessus de la liste, la réduisent à ce que vous cherchez, par exemple ce qui est prêt à tester (<em>Ready to test</em>). Ils ne changent que ce que vous voyez : le test automatique teste aussi le reste. <em>Reset filters</em> affiche de nouveau tout.',
    '<strong>Automatic testing:</strong> every 15 minutes it tests what the developers marked for testing. Tick <em>Pause automatic testing</em> to stop that. Twice a day everything marked for testing is merged into one <em>Combined test build</em>, which it tests in one go: each change gets its own result from it. Once a day it also tests the current Tapir itself with every check, so a failure that was already there is not blamed on a change.':
        '<strong>Test automatique :</strong> toutes les 15 minutes, il teste ce que les développeurs ont marqué pour le test. Cochez <em>Pause automatic testing</em> pour l\'arrêter. Deux fois par jour, tout ce qui est marqué pour le test est réuni dans un <em>Combined test build</em>, qu\'il teste en une seule fois : chaque modification en reçoit son propre résultat. Une fois par jour, il teste aussi le Tapir actuel lui-même avec toutes les vérifications, pour qu\'une erreur qui existait déjà ne soit pas imputée à une modification.',
    '<strong>Test selected</strong> tests the rows you clicked (hold Ctrl for several); <strong>Test everything due</strong> tests what is marked, now.':
        '<strong>Test selected</strong> teste les lignes sur lesquelles vous avez cliqué (maintenez Ctrl pour en choisir plusieurs) ; <strong>Test everything due</strong> teste tout de suite ce qui est marqué.',
    '<strong>Stop now</strong> ends the running test at once: the Archicad the runner started is closed, your own Tapir is put back and nothing is posted. The line next to it shows what the test is doing and how far it is.':
        '<strong>Stop now</strong> arrête immédiatement le test en cours : l\'Archicad lancé par le runner est fermé, votre propre Tapir est remis en place et rien n\'est publié. La ligne à côté indique ce que fait le test et où il en est.',
    '<strong>Put my add-on back</strong> restores your own Tapir after a test that was interrupted.':
        '<strong>Put my add-on back</strong> remet votre propre Tapir en place après un test interrompu.',
    '<strong>Try selected by hand</strong> is for changes an automatic test can\'t check, such as a new dialog or menu: their Checks column says <em>try</em>. Archicad starts where you can see it, with the change loaded, and the runner shows what to try. Try it, quit Archicad (your own Tapir is back at once), then click <em>It works</em> or <em>Something is wrong</em> and say what you saw.':
        '<strong>Try selected by hand</strong> sert aux modifications qu\'un test automatique ne peut pas vérifier, comme une nouvelle boîte de dialogue ou un nouveau menu : leur colonne Checks indique <em>try</em>. Archicad démarre là où vous le voyez, avec la modification chargée, et le runner montre quoi essayer. Essayez-la, quittez Archicad (votre propre Tapir revient aussitôt), puis cliquez sur <em>It works</em> ou <em>Something is wrong</em> et dites ce que vous avez vu.',
    '<strong>Try it again</strong> when a row\'s Last column starts with <em>try again</em>: the change was updated after you tried it, and a try counts only for what you tried. GitHub also mentions you on the pull request.':
        '<strong>Réessayez-la</strong> quand la colonne Last d\'une ligne commence par <em>try again</em> : la modification a été mise à jour après votre essai, et un essai ne compte que pour ce que vous avez essayé. GitHub vous mentionne aussi dans la pull request.',
    '<strong>Post results on GitHub:</strong> untick it to try the runner without posting anything.':
        '<strong>Post results on GitHub :</strong> décochez cette case pour essayer le runner sans rien publier.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Close Archicad</strong> Tests only run while Archicad is closed. While it is open, the log says <em>AC30 is open - skipped</em>, on purpose.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Fermez Archicad</strong> Les tests ne tournent que lorsqu\'Archicad est fermé. Tant qu\'il est ouvert, le journal affiche <em>AC30 is open - skipped</em>, et c\'est voulu.',
    'Reading the results': 'Lire les résultats',
    '<code>#1088 AC30 PASS 12/12</code>: every check passed in Archicad 30.':
        '<code>#1088 AC30 PASS 12/12</code> : toutes les vérifications ont réussi dans Archicad 30.',
    '<code>#1088 AC30 FAIL 10/12</code>: two checks failed, listed below it. That is useful for the developers, not a problem on your side.':
        '<code>#1088 AC30 FAIL 10/12</code> : deux vérifications ont échoué, listées en dessous. C\'est utile aux développeurs, pas un problème de votre côté.',
    '<code>skipped: no finished AC30 build</code>: GitHub has not finished building the change for every Archicad version yet. It is tested in a later round.':
        '<code>skipped: no finished AC30 build</code> : GitHub n\'a pas encore fini de construire la modification pour chaque version d\'Archicad. Elle sera testée lors d\'un prochain passage.',
    '<code>skipped: no check files</code>: the change has no checks yet.':
        '<code>skipped: no check files</code> : la modification n\'a pas encore de vérifications.',
    '<code>skipped: already reported</code>: you already tested this exact version.':
        '<code>skipped: already reported</code> : vous avez déjà testé exactement cette version.',
    '<code>tried AC30 WORKS</code> or <code>tried AC30 PROBLEM</code>: what someone found when they tried the change by hand.':
        '<code>tried AC30 WORKS</code> ou <code>tried AC30 PROBLEM</code> : ce qu\'une personne a constaté en essayant la modification à la main.',

    // If something goes wrong
    'If something goes wrong': 'En cas de problème',
    'If something goes <em>wrong.</em>': 'En cas de <em>problème.</em>',
    'Most problems are a question Archicad asks, which the runner can\'t answer for you.':
        'La plupart des problèmes viennent d\'une question d\'Archicad, à laquelle le runner ne peut pas répondre à votre place.',
    '<strong>Nothing seems to happen.</strong> Read the last line of the log. <em>0 marked \'needs-test\'</em> means there is nothing to test yet; you can still select a row and click <em>Test selected</em>. <em>Archicad 30 is open</em> means the tests wait until you close it.':
        '<strong>Rien ne semble se passer.</strong> Lisez la dernière ligne du journal. <em>0 marked \'needs-test\'</em> signifie qu\'il n\'y a encore rien à tester ; vous pouvez quand même sélectionner une ligne et cliquer sur <em>Test selected</em>. <em>Archicad 30 is open</em> signifie que les tests attendent que vous le fermiez.',
    "<strong>You can't see Archicad, but Task Manager shows it running.</strong> The runner starts Archicad on a desktop of its own, so it never covers your work. When Archicad stops there at a question, the runner asks whether to show it; you can also click <em>Show Archicad</em>. Answer or close it there, click <em>Back to my desktop</em>, then <em>Put my add-on back</em>. If you'd rather see Archicad all the time, click <em>Settings</em> and answer <code>n</code> to <em>Start Archicad on a desktop of its own</em>.":
        "<strong>Vous ne voyez pas Archicad, mais le Gestionnaire des tâches l'affiche en cours d'exécution.</strong> Le runner démarre Archicad sur un bureau à part, pour qu'il ne masque jamais votre travail. Quand Archicad s'y arrête sur une question, le runner vous propose de l'afficher ; vous pouvez aussi cliquer sur <em>Show Archicad</em>. Répondez-y ou fermez-le là-bas, cliquez sur <em>Back to my desktop</em>, puis sur <em>Put my add-on back</em>. Si vous préférez voir Archicad en permanence, cliquez sur <em>Settings</em> et répondez <code>n</code> à <em>Start Archicad on a desktop of its own</em>.",
    "<strong>You closed Archicad in Task Manager.</strong> That's fine: click <em>Put my add-on back</em> afterwards, so your own Tapir loads next time.":
        "<strong>Vous avez fermé Archicad dans le Gestionnaire des tâches.</strong> Pas de problème : cliquez ensuite sur <em>Put my add-on back</em>, pour que votre propre Tapir se charge la prochaine fois.",
    "<strong>The benchmark says the project is not untitled.</strong> It only runs in a new, empty project: open Archicad, choose <em>File &gt; New</em>, and don't save it. The project's name in your language (<em>Untitled</em>, <em>Ohne Titel</em>, …) doesn't matter.":
        "<strong>Le benchmark indique que le projet n'est pas sans titre.</strong> Il ne tourne que dans un projet nouveau et vide : ouvrez Archicad, choisissez <em>File &gt; New</em> et ne l'enregistrez pas. Le nom du projet dans votre langue (<em>Untitled</em>, <em>Ohne Titel</em>, …) n'a pas d'importance.",
    '<strong>Archicad asks a question when the runner starts it</strong>, for example a licence message, or that it can\'t read the template. The runner closes that Archicad, puts your own Tapir back and writes the question and the template\'s file into the log. To answer it, double-click that template file, answer, and quit Archicad. <strong>After a crash</strong> Archicad keeps your unsaved work and offers to open it at its next start; declining deletes it for good. So the runner does not start an Archicad with such work waiting, and says so in a warning: start that Archicad yourself, open the recovered project and save it.':
        '<strong>Archicad pose une question quand le runner le démarre</strong>, par exemple un message de licence, ou qu\'il ne peut pas lire le gabarit. Le runner ferme cet Archicad, remet votre propre Tapir en place et écrit la question et le fichier du gabarit dans le journal. Pour y répondre, double-cliquez sur ce fichier de gabarit, répondez, puis quittez Archicad. <strong>Après un plantage</strong>, Archicad conserve votre travail non enregistré et propose de l\'ouvrir au démarrage suivant ; le refuser le supprime définitivement. Le runner ne démarre donc pas un Archicad qui a un tel travail en attente et le signale par un avertissement : démarrez vous-même cet Archicad, ouvrez le projet récupéré et enregistrez-le.',
    '<strong>The log says "did not quit" or "stopped".</strong> Close Archicad yourself without saving the untitled project, then click <em>Put my add-on back</em>.':
        '<strong>Le journal indique « did not quit » ou « stopped ».</strong> Fermez Archicad vous-même sans enregistrer le projet sans titre, puis cliquez sur <em>Put my add-on back</em>.',
    '<strong>The log says "has no Add-On Manager settings yet".</strong> Open that Archicad, choose <em>Options &gt; Add-On Manager</em>, close it and quit Archicad. The next test finds its add-on list.':
        '<strong>Le journal indique « has no Add-On Manager settings yet ».</strong> Ouvrez cet Archicad, choisissez <em>Options &gt; Add-On Manager</em>, fermez la boîte de dialogue et quittez Archicad. Le test suivant trouve alors sa liste d\'add-ons.',
    '<strong>The runner seems stuck</strong>, for example on <em>Testing ...</em> while the time next to the progress bar stands still. Close the runner, start it again and click <em>Put my add-on back</em> if you can. Then attach <code>runner-log.txt</code> and any <code>hang-….txt</code> from <code>%LOCALAPPDATA%\\TapirRunner</code> (on a Mac <code>~/.local/share/TapirRunner</code>) to your report: they say what the runner was doing.':
        '<strong>Le runner semble bloqué</strong>, par exemple sur <em>Testing ...</em>, alors que le temps à côté de la barre de progression ne bouge plus. Fermez le runner, relancez-le et cliquez sur <em>Put my add-on back</em> si c\'est possible. Joignez ensuite <code>runner-log.txt</code> et chaque <code>hang-….txt</code> de <code>%LOCALAPPDATA%\\TapirRunner</code> (sur Mac <code>~/.local/share/TapirRunner</code>) à votre signalement : ils disent ce que faisait le runner.',
    '<strong>Archicad crashed.</strong> Send the crash report if you like, then click <em>Put my add-on back</em>. The result on GitHub notes the crash.':
        '<strong>Archicad a planté.</strong> Envoyez le rapport de plantage si vous le souhaitez, puis cliquez sur <em>Put my add-on back</em>. Le résultat sur GitHub mentionne le plantage.',
    '<strong>Your own Tapir is missing in Archicad.</strong> Close Archicad and click <em>Put my add-on back</em>. This always works, even after a power cut.':
        '<strong>Votre propre Tapir a disparu d\'Archicad.</strong> Fermez Archicad et cliquez sur <em>Put my add-on back</em>. Cela marche toujours, même après une coupure de courant.',
    '<strong>"GitHub\'s request limit is used up" or "no GitHub token".</strong> Click <em>Settings</em> and paste a new token: tokens expire after the time you chose.':
        '<strong>« GitHub\'s request limit is used up » ou « no GitHub token ».</strong> Cliquez sur <em>Settings</em> et collez un nouveau jeton : les jetons expirent après la durée que vous avez choisie.',
    '<strong>The black window closes at once or says Python was not found.</strong> Do step 1 again with <em>Add python.exe to PATH</em> ticked.':
        '<strong>La fenêtre noire se ferme aussitôt ou indique que Python est introuvable.</strong> Refaites l\'étape 1 en cochant <em>Add python.exe to PATH</em>.',

    // Update or remove it
    'Update or remove it': 'Mettre à jour ou supprimer',
    'Updating': 'Mise à jour',
    'The runner keeps itself up to date: when the runner on GitHub is newer than yours, it updates itself between two tests and starts again. Your answers and your token are kept. An older runner cannot do this yet: download it again once (step 2) and extract it over the old folder.':
        'Le runner se tient lui-même à jour : quand le runner sur GitHub est plus récent que le vôtre, il se met à jour entre deux tests et redémarre. Vos réponses et votre jeton sont conservés. Un runner plus ancien ne le fait pas encore : téléchargez-le une fois à nouveau (étape 2) et extrayez-le par-dessus l\'ancien dossier.',
    'Removing it': 'Suppression',
    'Close Archicad and the runner\'s window.': 'Fermez Archicad et la fenêtre du runner.',
    'Open the runner\'s folder, click the address bar, type <code>cmd</code> and press Enter.':
        'Ouvrez le dossier du runner, cliquez dans la barre d\'adresse, tapez <code>cmd</code> et appuyez sur Entrée.',
    'Type <code>python tapir_test_runner.py uninstall</code> and press Enter. It puts your Tapir back and removes the token, the logon task and the runner\'s files.':
        'Tapez <code>python tapir_test_runner.py uninstall</code> et appuyez sur Entrée. Cela remet votre Tapir en place et supprime le jeton, la tâche d\'ouverture de session et les fichiers du runner.',
    'Delete the folder, and delete the token on <a href="https://github.com/settings/tokens">GitHub</a>.':
        'Supprimez le dossier, et supprimez le jeton sur <a href="https://github.com/settings/tokens">GitHub</a>.',

    '<strong>On a Mac:</strong> right-click <code>Start Tapir Test Runner.command</code> and choose <em>Open</em>, then <em>Open</em> again: macOS asks this once for a file downloaded from the internet. It needs Python 3.10 or newer from python.org, which comes with the window toolkit; if it is missing, the download page opens. The questions are the same, and the last ones offer to open the runner when you log in to macOS.':
        '<strong>Sur un Mac :</strong> faites un clic droit sur <code>Start Tapir Test Runner.command</code> et choisissez <em>Open</em>, puis <em>Open</em> encore : macOS le demande une fois pour un fichier téléchargé depuis internet. Il faut Python 3.10 ou plus récent de python.org, qui inclut la boîte à outils des fenêtres ; s\'il manque, la page de téléchargement s\'ouvre. Les questions sont les mêmes, et les dernières proposent d\'ouvrir le runner à l\'ouverture de session macOS.',

    // Next step
    'Next step': 'Étape suivante',
    'Questions?': 'Des questions ?',
    'Ask on Discord': 'Demander sur Discord',
    'Testers, developers and the maintainers answer there. Or open an issue on GitHub.':
        'Les testeurs, les développeurs et les mainteneurs y répondent. Ou ouvrez une issue sur GitHub.',
    'Join Discord': 'Rejoindre Discord',
    'See what needs testing': 'Voir ce qui attend un test',

    // The drawn setup questions and the desktop of its own
    '<strong>A desktop of its own (Windows):</strong> press Enter. Archicad then tests on a desktop of its own, so it never takes the focus or covers your work.':
        '<strong>Un bureau à part (Windows) :</strong> appuyez sur Entrée. Archicad teste alors sur un bureau à part, sans jamais prendre le focus ni couvrir votre travail.',
    '<strong>The setup questions.</strong> <b>⏎</b> is Enter, which takes the suggestion in square brackets; type <code>y</code> only where you want something else.':
        '<strong>Les questions de l\'installation.</strong> <b>⏎</b> est la touche Entrée, qui accepte la suggestion entre crochets ; tapez <code>y</code> seulement là où vous voulez autre chose.',
    'What the setup window looks like': 'À quoi ressemble la fenêtre d\'installation',

    // The runner works on macOS too
    'Windows 10 or 11, or macOS.': 'Windows 10 ou 11, ou macOS.',
    // Drawings
    'Where to look first':
        'Où regarder d\'abord',
    '<strong>The log says what is wrong.</strong> Its last lines name the problem and the button that fixes it, most often <em>Put my add-on back</em>.':
        '<strong>Le journal dit ce qui ne va pas.</strong> Ses dernières lignes nomment le problème et le bouton qui le corrige, le plus souvent <em>Put my add-on back</em>.',
    '<strong>On the runner\'s own desktop.</strong> <em>Show Archicad</em> takes you there to answer Archicad\'s question; this window takes you back.':
        '<strong>Sur le bureau propre au runner.</strong> <em>Show Archicad</em> vous y emmène pour répondre à la question d\'Archicad ; cette fenêtre vous ramène.',
    // Links to How Tapir works (dev/), the page for developers
    'Where your test fits, from a pull request to its release, is on <a href="../dev/#pr">How Tapir works</a>.':
        'La place de votre test, d\'une pull request à sa publication, est décrite dans <a href="../dev/#pr">Comment fonctionne Tapir</a>.',
});
