/* Français: the Troubleshooting page (help/index.html). See ../README.md.
   The menu, palette and button names of Archicad and Tapir stay English, as the add-on shows them. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'Tapir not working in Archicad? Fix it here | Tapir':
        'Tapir ne fonctionne pas dans Archicad ? La solution ici | Tapir',
    '<a href="../">Tapir</a> / <a href="../start/">Get started</a> / Troubleshooting':
        '<a href="../">Tapir</a> / <a href="../start/">Démarrer</a> / Dépannage',
    'Fix a <em>problem.</em>': 'Résoudre un <em>problème.</em>',
    'Tapir does not show up in Archicad, the installer is blocked, or an update did not finish? Pick what you see, follow the checks in order, and you are most likely done in a few minutes.':
        'Tapir n\'apparaît pas dans Archicad, l\'installateur est bloqué ou une mise à jour ne s\'est pas terminée ? Choisissez ce que vous voyez, suivez les vérifications dans l\'ordre, et le problème est très probablement réglé en quelques minutes.',
    'Archicad': 'Archicad',
    'No Tapir menu': 'Pas de menu Tapir',
    'Archicad starts, but there is no <em>Tapir</em> menu and no palette.':
        'Archicad démarre, mais il n\'y a ni menu <em>Tapir</em> ni palette.',
    'See the checks': 'Voir les vérifications',
    'Add-On Manager': 'Add-On Manager',
    'A mark next to Tapir': 'Un signe à côté de Tapir',
    'The Add-On Manager shows Tapir with a warning mark or says it is not loaded.':
        'L\'Add-On Manager affiche Tapir avec un signe d\'avertissement ou indique qu\'il n\'est pas chargé.',
    'Installer': 'Installateur',
    'Installer blocked': 'Installateur bloqué',
    'An antivirus deletes the installer, or Windows will not run it.':
        'Un antivirus supprime l\'installateur, ou Windows refuse de le lancer.',
    'Updates': 'Mises à jour',
    'Update not finished': 'Mise à jour non terminée',
    'Tapir offered an update, but the old version still runs.':
        'Tapir a proposé une mise à jour, mais l\'ancienne version tourne toujours.',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> First</strong> Restart Archicad once. Archicad loads add-ons only when it starts, so a Tapir installed or updated while it ran appears only after a restart.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Avant tout</strong> Redémarrez Archicad une fois. Archicad ne charge les add-ons qu\'à son démarrage : un Tapir installé ou mis à jour pendant qu\'il tournait n\'apparaît qu\'après un redémarrage.',
    'Menu missing': 'Menu absent',
    'No Tapir <em>menu.</em>': 'Pas de <em>menu Tapir.</em>',
    'When Tapir is loaded, Archicad\'s menu bar has a <em>Tapir</em> menu. If it is not there, check these in order.':
        'Quand Tapir est chargé, la barre de menus d\'Archicad contient un menu <em>Tapir</em>. S\'il n\'y est pas, vérifiez ces points dans l\'ordre.',
    'Know what to look for': 'Savoir quoi chercher',
    'The <em>Tapir</em> menu sits in Archicad\'s menu bar, next to Archicad\'s own menus. It opens the palette and every other Tapir command.':
        'Le menu <em>Tapir</em> se trouve dans la barre de menus d\'Archicad, à côté des menus d\'Archicad lui-même. Il ouvre la palette et toutes les autres commandes de Tapir.',
    '<strong>The Tapir menu.</strong> <em>About Tapir...</em> shows the version you have, which helps when you ask for help.':
        '<strong>Le menu Tapir.</strong> <em>About Tapir...</em> affiche votre version, ce qui aide quand vous demandez de l\'aide.',
    'Ask the Add-On Manager': 'Consulter l\'Add-On Manager',
    'Open <em>Options &gt; Add-On Manager</em> and find Tapir in the list (its name there is <em>Tapir Additional JSON Commands</em>). Select it and read the status text Archicad shows for it.':
        'Ouvrez <em>Options &gt; Add-On Manager</em> et trouvez Tapir dans la liste (il y porte le nom <em>Tapir Additional JSON Commands</em>). Sélectionnez-le et lisez le texte d\'état qu\'Archicad affiche pour lui.',
    '<strong>Not in the list:</strong> Tapir is not installed for this Archicad version. <a href="../start/#install">Install it</a>, then restart Archicad.':
        '<strong>Absent de la liste :</strong> Tapir n\'est pas installé pour cette version d\'Archicad. <a href="../start/#install">Installez-le</a>, puis redémarrez Archicad.',
    '<strong>Listed, but not loaded:</strong> see <a href="#add-on-manager">A mark next to Tapir</a> below.':
        '<strong>Dans la liste, mais pas chargé :</strong> voir <a href="#add-on-manager">Un signe à côté de Tapir</a> plus bas.',
    '<strong>Listed and loaded:</strong> Tapir runs, and only its menu is hidden. Go on with step 3.':
        '<strong>Dans la liste et chargé :</strong> Tapir tourne, seul son menu est masqué. Passez à l\'étape 3.',
    'Check the work environment': 'Vérifier l\'environnement de travail',
    'Archicad\'s menu bar comes from the menu scheme of your work environment. An office profile or a scheme saved before Tapir was installed can leave the <em>Tapir</em> menu out.':
        'La barre de menus d\'Archicad vient du schéma de menus de votre environnement de travail. Un profil d\'agence, ou un schéma enregistré avant l\'installation de Tapir, peut omettre le menu <em>Tapir</em>.',
    'Open <em>Options &gt; Work Environment &gt; Menus</em>, find the Tapir commands in the list of commands and add the <em>Tapir</em> menu to the menu bar. Click <em>OK</em>.':
        'Ouvrez <em>Options &gt; Work Environment &gt; Menus</em>, trouvez les commandes Tapir dans la liste des commandes et ajoutez le menu <em>Tapir</em> à la barre de menus. Cliquez sur <em>OK</em>.',
    'To test whether the scheme is the cause, switch for a moment to one of the work environment profiles Archicad comes with (<em>Options &gt; Work Environment &gt; Work Environment Profiles</em>). If the <em>Tapir</em> menu appears there, add it to your own scheme.':
        'Pour savoir si le schéma en est la cause, passez un instant à l\'un des profils d\'environnement de travail fournis avec Archicad (<em>Options &gt; Work Environment &gt; Work Environment Profiles</em>). Si le menu <em>Tapir</em> y apparaît, ajoutez-le à votre propre schéma.',
    'In an office, your BIM manager may look after the work environment profiles: ask them to add the <em>Tapir</em> menu to the office profile.':
        'Dans une agence, c\'est peut-être votre BIM manager qui gère les profils d\'environnement de travail : demandez-lui d\'ajouter le menu <em>Tapir</em> au profil de l\'agence.',
    'Still no menu?': 'Toujours pas de menu ?',
    'Turn off other add-ons in the Add-On Manager for one start, to see whether one of them is in the way. If the menu stays missing, <a href="#ask">ask for help</a> with the details listed there.':
        'Désactivez les autres add-ons dans l\'Add-On Manager le temps d\'un démarrage, pour voir si l\'un d\'eux gêne. Si le menu manque toujours, <a href="#ask">demandez de l\'aide</a> avec les informations indiquées là-bas.',
    'A mark next to <em>Tapir.</em>': 'Un signe à côté de <em>Tapir.</em>',
    'Archicad marks an add-on in <em>Options &gt; Add-On Manager</em> when something about it needs your attention. Select Tapir and read its status text: it says what is wrong.':
        'Archicad signale un add-on dans <em>Options &gt; Add-On Manager</em> quand quelque chose demande votre attention. Sélectionnez Tapir et lisez son texte d\'état : il dit ce qui ne va pas.',
    'It says the add-on is loaded': 'Il indique que l\'add-on est chargé',
    'Then Tapir runs, whatever the mark says. If you cannot find its menu, see <a href="#no-menu">No Tapir menu</a> above.':
        'Alors Tapir tourne, quoi que dise le signe. Si vous ne trouvez pas son menu, voir <a href="#no-menu">Pas de menu Tapir</a> plus haut.',
    'Check that the file matches your Archicad': 'Vérifier que le fichier correspond à votre Archicad',
    'Each Archicad version needs its own Tapir: <code>TapirAddOn_AC30_Win.apx</code> for Archicad 30 on Windows, <code>TapirAddOn_AC29_Mac.zip</code> (unzipped, a <code>.bundle</code>) for Archicad 29 on a Mac, and so on. A file for another version or system is not loaded. The easiest way to get the right one is the <a href="../start/#install">installer</a>, which picks it for you.':
        'Chaque version d\'Archicad a besoin de son propre Tapir : <code>TapirAddOn_AC30_Win.apx</code> pour Archicad 30 sous Windows, <code>TapirAddOn_AC29_Mac.zip</code> (une fois décompressé, un <code>.bundle</code>) pour Archicad 29 sur Mac, et ainsi de suite. Un fichier prévu pour une autre version ou un autre système n\'est pas chargé. Le plus simple pour obtenir le bon est l\'<a href="../start/#install">installateur</a>, qui le choisit pour vous.',
    'Archicad loads by itself only the add-ons in its own add-ons folder, whose name is translated in the language versions: <code>Dodatki</code> in the Polish Archicad, <code>Extensions</code> in the French one. A Tapir copied into an English <code>Add-Ons</code> folder next to it, which another program may have made, is not loaded: move it into the translated folder.':
        'Archicad ne charge de lui-même que les add-ons de son propre dossier d\'add-ons, dont le nom est traduit dans les versions linguistiques : <code>Dodatki</code> dans l\'Archicad polonais, <code>Extensions</code> dans le français. Un Tapir copié dans un dossier anglais <code>Add-Ons</code> à côté, qu\'un autre programme a pu créer, n\'est pas chargé : déplacez-le dans le dossier traduit.',
    'Keep only one Tapir': 'Ne garder qu\'un seul Tapir',
    'Two Tapir entries for the same Archicad (one added by hand and one from the installer, or one installed for you and one for all users) can keep both from loading. In <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, remove every Tapir but one, click <em>OK</em> and restart Archicad. A Tapir installed for all users is removed by running the installer as administrator and choosing <em>Uninstall</em>.':
        'Deux entrées Tapir pour le même Archicad (l\'une ajoutée à la main et l\'autre par l\'installateur, ou l\'une installée pour vous et l\'autre pour tous les utilisateurs) peuvent empêcher les deux de se charger. Dans <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons</em>, retirez tous les Tapir sauf un, cliquez sur <em>OK</em> et redémarrez Archicad. Un Tapir installé pour tous les utilisateurs se retire en lançant l\'installateur en tant qu\'administrateur et en choisissant <em>Désinstaller</em>.',
    'Check that the file is still there': 'Vérifier que le fichier est toujours là',
    'An antivirus can quarantine the add-on file itself, and a file on a network drive or a synced folder (OneDrive, Dropbox) may not be there when Archicad starts. Look in your antivirus\'s quarantine, and keep the add-on on the computer itself: the installer\'s own place, or a plain folder such as <code>C:\\Tapir</code>.':
        'Un antivirus peut mettre en quarantaine le fichier de l\'add-on lui-même, et un fichier sur un lecteur réseau ou dans un dossier synchronisé (OneDrive, Dropbox) peut manquer au démarrage d\'Archicad. Regardez dans la quarantaine de votre antivirus, et gardez l\'add-on sur l\'ordinateur lui-même : à l\'emplacement choisi par l\'installateur, ou dans un simple dossier comme <code>C:\\Tapir</code>.',
    'Install it again': 'Le réinstaller',
    'Close Archicad and run the <a href="../start/#install">installer</a> again, or remove the Tapir entry in the Add-On Manager and add the newly downloaded file. Then start Archicad.':
        'Fermez Archicad et relancez l\'<a href="../start/#install">installateur</a>, ou retirez l\'entrée Tapir dans l\'Add-On Manager et ajoutez le fichier que vous venez de télécharger. Puis démarrez Archicad.',
    'Installer <em>blocked.</em>': 'Installateur <em>bloqué.</em>',
    'The Tapir Installer is a small Python program packed into one file. Some antivirus programs mistake files packed this way for malware. Here is how to check yours and carry on.':
        'L\'installateur de Tapir est un petit programme Python emballé dans un seul fichier. Certains antivirus prennent à tort les fichiers emballés de cette façon pour des logiciels malveillants. Voici comment vérifier le vôtre et continuer.',
    'Check where it came from': 'Vérifier sa provenance',
    'Download Tapir only from this website or from the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">Tapir releases on GitHub</a>. On Windows, right-click the installer, choose <em>Properties &gt; Digital Signatures</em>: the signature of a signed release names SignPath Foundation, which signs Tapir\'s installer. The notes of a release say when its installer is unsigned.':
        'Ne téléchargez Tapir que depuis ce site ou depuis les <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">versions de Tapir sur GitHub</a>. Sous Windows, faites un clic droit sur l\'installateur et choisissez <em>Properties &gt; Digital Signatures</em> : la signature d\'une version signée nomme SignPath Foundation, qui signe l\'installateur de Tapir. Les notes d\'une version indiquent quand son installateur n\'est pas signé.',
    'Allow it, or report the mistake': 'L\'autoriser, ou signaler l\'erreur',
    '<strong>An antivirus deleted it:</strong> restore it from the antivirus\'s quarantine and allow it there, or ask your IT department to. You can also send the file to your antivirus\'s maker as a false detection, so the next release is not flagged.':
        '<strong>Un antivirus l\'a supprimé :</strong> restaurez-le depuis la quarantaine de l\'antivirus et autorisez-le à cet endroit, ou demandez-le à votre service informatique. Vous pouvez aussi envoyer le fichier à l\'éditeur de votre antivirus comme faux positif, pour que la prochaine version ne soit pas signalée.',
    '<strong>Windows says it protected your PC:</strong> this is SmartScreen, for an unsigned installer. Click <em>More info</em>, then <em>Run anyway</em>.':
        '<strong>Windows dit avoir protégé votre PC :</strong> c\'est SmartScreen, pour un installateur non signé. Cliquez sur <em>More info</em>, puis sur <em>Run anyway</em>.',
    '<strong>macOS:</strong> unzip the download and open the app. It is signed and notarized by Apple.':
        '<strong>macOS :</strong> décompressez le téléchargement et ouvrez l\'application. Elle est signée et notariée par Apple.',
    'Or install without the installer': 'Ou installer sans l\'installateur',
    'Download the <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> or <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> file for your Archicad version from the <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">latest release</a> and put it in a folder on your computer (unzip it on a Mac). In Archicad, open <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, choose the file, click <em>OK</em> and restart Archicad. Remove any older Tapir entry first.':
        'Téléchargez le fichier <code>TapirAddOn_AC&lt;version&gt;_Win.apx</code> ou <code>TapirAddOn_AC&lt;version&gt;_Mac.zip</code> de votre version d\'Archicad depuis la <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest">dernière version publiée</a> et placez-le dans un dossier de votre ordinateur (décompressez-le sur Mac). Dans Archicad, ouvrez <em>Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add</em>, choisissez le fichier, cliquez sur <em>OK</em> et redémarrez Archicad. Retirez d\'abord toute ancienne entrée Tapir.',
    'Tapir\'s automatic update runs the same installer, so if it is blocked, update the same way: download the new file and replace the old one while Archicad is closed.':
        'La mise à jour automatique de Tapir lance le même installateur : s\'il est bloqué, mettez à jour de la même façon, en téléchargeant le nouveau fichier et en remplaçant l\'ancien pendant qu\'Archicad est fermé.',
    'Update not <em>finished.</em>': 'Mise à jour non <em>terminée.</em>',
    'Archicad cannot replace an add-on while it runs, so a Tapir update always needs Archicad to close.':
        'Archicad ne peut pas remplacer un add-on pendant qu\'il tourne : une mise à jour de Tapir demande donc toujours de fermer Archicad.',
    'Close every Archicad': 'Fermer tous les Archicad',
    'With <em>Update when Archicad closes</em>, the update waits until the last Archicad that uses the same Tapir is closed, and the next start loads the new version. Archicad is not started again for you.':
        'Avec <em>Update when Archicad closes</em>, la mise à jour attend que le dernier Archicad qui utilise le même Tapir soit fermé, et le démarrage suivant charge la nouvelle version. Archicad n\'est pas relancé pour vous.',
    'Accept the administrator prompt': 'Accepter la demande d\'administrateur',
    'A Tapir installed for all users sits in a folder only an administrator can change. Windows then asks for administrator rights when you choose the update; if you decline, nothing is updated.':
        'Un Tapir installé pour tous les utilisateurs se trouve dans un dossier que seul un administrateur peut modifier. Windows demande alors des droits d\'administrateur quand vous choisissez la mise à jour ; si vous refusez, rien n\'est mis à jour.',
    'Update by hand': 'Mettre à jour à la main',
    'Close Archicad and run the <a href="../start/#install">installer</a>: it replaces Tapir in every Archicad version you select. If the installer is blocked, see <a href="#blocked">Installer blocked</a>.':
        'Fermez Archicad et lancez l\'<a href="../start/#install">installateur</a> : il remplace Tapir dans chaque version d\'Archicad que vous sélectionnez. Si l\'installateur est bloqué, voir <a href="#blocked">Installateur bloqué</a>.',
    'Still stuck': 'Toujours bloqué',
    'Ask for <em>help.</em>': 'Demander de l\'<em>aide.</em>',
    'Send these details with your first message, and the maintainers can answer at once instead of asking back.':
        'Envoyez ces informations dès votre premier message : les mainteneurs pourront répondre tout de suite au lieu de vous les redemander.',
    '<strong>Archicad version, build and language</strong>, from <em>Help &gt; About Archicad</em> (on a Mac, <em>Archicad &gt; About Archicad</em>), for example 30.0.0 (3001) INT.':
        '<strong>La version, le build et la langue d\'Archicad</strong>, dans <em>Help &gt; About Archicad</em> (sur Mac, <em>Archicad &gt; About Archicad</em>), par exemple 30.0.0 (3001) INT.',
    '<strong>Windows or macOS</strong>, and on a Mac whether it has Apple silicon or Intel.':
        '<strong>Windows ou macOS</strong>, et sur Mac, s\'il a une puce Apple silicon ou Intel.',
    '<strong>The Tapir version</strong> from <em>Tapir &gt; About Tapir...</em> or the end of Tapir\'s description in the Add-On Manager, and the name of the file you installed.':
        '<strong>La version de Tapir</strong>, dans <em>Tapir &gt; About Tapir...</em> ou à la fin de la description de Tapir dans l\'Add-On Manager, et le nom du fichier que vous avez installé.',
    '<strong>The status text of Tapir</strong> in <em>Options &gt; Add-On Manager</em>, typed out, and a screenshot. Add the English words if your Archicad is in another language.':
        '<strong>Le texte d\'état de Tapir</strong> dans <em>Options &gt; Add-On Manager</em>, recopié, et une capture d\'écran. Ajoutez le texte anglais si votre Archicad est dans une autre langue.',
    '<strong>Your antivirus</strong> and what it reported, if it was involved.':
        '<strong>Votre antivirus</strong> et ce qu\'il a signalé, s\'il est en cause.',
    '<strong>What you already tried</strong> from this page.':
        '<strong>Ce que vous avez déjà essayé</strong> sur cette page.',
    'Ask on Discord': 'Demander sur Discord',
    'Open an issue on GitHub': 'Ouvrir une issue sur GitHub',
    'Next step': 'Étape suivante',
    'Working again?': 'Tout fonctionne à nouveau ?',
    'Run your first script': 'Lancer votre premier script',
    'Open the Tapir palette, pick a script and run it on your project.':
        'Ouvrez la palette Tapir, choisissez un script et lancez-le sur votre projet.',
    'Read the steps': 'Lire les étapes',
    'Browse scripts': 'Parcourir les scripts',
    'What to do when Tapir does not load in Archicad, its menu is missing, an antivirus blocks the installer or an update does not finish, and what to send when you ask for help.':
        'Que faire quand Tapir ne se charge pas dans Archicad, que son menu manque, qu\'un antivirus bloque l\'installateur ou qu\'une mise à jour ne se termine pas, et quoi envoyer quand vous demandez de l\'aide.',
    'What do you see?': 'Que voyez-vous ?',
    'What the Tapir menu looks like': 'À quoi ressemble le menu Tapir',
    // links between the pages (website link map)
    'The <a href="../downloads/">Downloads</a> page has both installers, and shows how IT staff install Tapir for a whole office.':
        'La page <a href="../downloads/">Téléchargements</a> propose les deux installateurs et montre comment le service informatique installe Tapir pour toute une agence.'
});
