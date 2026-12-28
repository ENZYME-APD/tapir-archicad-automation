/* हिन्दी: the Help test page (test/index.html). See ../README.md.
   Command names, file names, code, button and menu names of the runner window, and texts the runner or Windows shows stay English. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'A change that passes goes out in the next Monday\'s release. The <a href="../roadmap/">Roadmap</a> shows what is coming, and <a href="../community/#bots">How fixes happen</a> follows a change from a report to a release.':
        'जो बदलाव पास होता है, वह अगले सोमवार की रिलीज़ में आता है। <a href="../roadmap/">रोडमैप</a> बताता है कि क्या आ रहा है, और <a href="../community/#bots">बग कैसे ठीक होते हैं</a> एक बदलाव को रिपोर्ट से रिलीज़ तक दिखाता है।',
    'Help test Tapir in your own Archicad | Tapir':
        'अपने Archicad में Tapir को टेस्ट करने में मदद करें | Tapir',
    'Set up the Tapir test runner on Windows: it tries new Tapir features and fixes in your own Archicad while it is closed, puts your Tapir back and posts the result on GitHub.':
        'Windows पर Tapir test runner सेट करें: आपका Archicad बंद रहने के दौरान यह उसी में Tapir के नए features और fixes आज़माता है, आपका Tapir वापस लगा देता है और नतीजा GitHub पर पोस्ट करता है।',
    '<a href="../">Tapir</a> / <a href="../community/">Community</a> / Help test':
        '<a href="../">Tapir</a> / <a href="../community/">समुदाय</a> / टेस्ट में मदद',
    'Help test <em>Tapir.</em>':
        'Tapir की <em>टेस्टिंग में मदद करें।</em>',
    'The Tapir test runner tries new features and fixes in your own Archicad, by itself, and tells the developers whether they work. You don\'t need to know programming, and setting it up takes about 15 minutes, once.':
        'Tapir test runner आपके अपने Archicad में नए features और fixes ख़ुद आज़माता है, और डेवलपर्स को बताता है कि वे काम करते हैं या नहीं। आपको programming जानने की ज़रूरत नहीं है, और इसे सेट करने में लगभग 15 मिनट लगते हैं, सिर्फ़ एक बार।',

    // What it does
    'What it does on your <em>computer.</em>':
        'यह आपके <em>कंप्यूटर पर क्या करता है।</em>',
    'It only works while Archicad is closed, and it never opens your own projects.':
        'यह सिर्फ़ तभी काम करता है जब Archicad बंद हो, और आपके अपने प्रोजेक्ट कभी नहीं खोलता।',
    '<b>Closed</b><strong>Only while Archicad is closed</strong><span>It never touches an Archicad you have open, so it never gets in the way of your work.</span>':
        '<b>बंद</b><strong>सिर्फ़ जब Archicad बंद हो</strong><span>आपका खुला हुआ Archicad यह कभी नहीं छूता, इसलिए यह आपके काम में कभी रुकावट नहीं डालता।</span>',
    '<b>Empty</b><strong>A new, empty project</strong><span>It starts Archicad with an untitled project, tries the new Tapir version for a minute or two and closes Archicad again.</span>':
        '<b>खाली</b><strong>एक नया, खाली प्रोजेक्ट</strong><span>यह Archicad को एक untitled प्रोजेक्ट के साथ शुरू करता है, एक-दो मिनट नया Tapir संस्करण आज़माता है और फिर Archicad बंद कर देता है।</span>',
    '<b>Restored</b><strong>Your Tapir put back</strong><span>Afterwards your own Tapir is back exactly as it was. Nothing in your Archicad installation changes.</span>':
        '<b>वापस</b><strong>आपका Tapir वापस</strong><span>बाद में आपका अपना Tapir ठीक वैसा ही वापस होता है जैसा पहले था। आपके Archicad installation में कुछ नहीं बदलता।</span>',
    '<b>Public</b><strong>Results on GitHub</strong><span>It posts each result, pass or fail, on GitHub under your name, so the developers see it.</span>':
        '<b>सार्वजनिक</b><strong>नतीजे GitHub पर</strong><span>यह हर नतीजा, पास हो या फ़ेल, आपके नाम से GitHub पर पोस्ट करता है, ताकि डेवलपर्स उसे देख सकें।</span>',
    'What you need':
        'आपको क्या चाहिए',
    'Archicad 26 or newer, any versions you have installed.':
        'Archicad 26 या नया, आपके इंस्टॉल किए हुए कोई भी संस्करण।',
    'A free <a href="https://github.com/signup">GitHub account</a>.':
        'एक मुफ़्त <a href="https://github.com/signup">GitHub account</a>।',
    'Python, a free program the runner is written in. Step 1 installs it.':
        'Python, एक मुफ़्त program जिसमें runner लिखा गया है। चरण 1 में यह इंस्टॉल होता है।',
    '<strong class="callout-label"><span aria-hidden="true">⚠</span> Good to know</strong> The runner installs Tapir versions that are still being tested, built from public pull requests. If you can, use it under a Windows user of its own, not the one your live projects are open under.':
        '<strong class="callout-label"><span aria-hidden="true">⚠</span> ध्यान दें</strong> Runner ऐसे Tapir संस्करण इंस्टॉल करता है जिनकी अभी टेस्टिंग चल रही है, और जो सार्वजनिक pull requests से build किए गए हैं। हो सके तो इसे एक अलग Windows user के तहत चलाएँ, उस user के तहत नहीं जिसमें आपके live प्रोजेक्ट खुले रहते हैं।',

    // Set it up
    'Set it up':
        'सेट करें',
    'Set it <em>up.</em>':
        'इसे <em>सेट करें।</em>',
    'Three steps, once. After that, one double-click opens the runner.':
        'तीन चरण, सिर्फ़ एक बार। उसके बाद, एक double-click से runner खुल जाता है।',
    'Install Python':
        'Python इंस्टॉल करें',
    'Go to <a href="https://www.python.org/downloads/windows/">python.org</a>, click the top <em>Download Python 3.x</em> button and open the downloaded file. On its first screen, tick <em>Add python.exe to PATH</em> at the bottom: this matters. Click <em>Install Now</em>, and close it when it says <em>Setup was successful</em>.':
        '<a href="https://www.python.org/downloads/windows/">python.org</a> पर जाएँ, सबसे ऊपर वाले <em>Download Python 3.x</em> बटन पर क्लिक करें और डाउनलोड की गई फ़ाइल खोलें। उसकी पहली screen पर नीचे <em>Add python.exe to PATH</em> पर tick लगाएँ: यह ज़रूरी है। <em>Install Now</em> पर क्लिक करें, और जब यह <em>Setup was successful</em> दिखाए तो उसे बंद कर दें।',
    'Already have Python 3.10 or newer? Skip this step.':
        'Python 3.10 या नया पहले से है? यह चरण छोड़ दें।',
    'Download the test runner':
        'Test runner डाउनलोड करें',
    'Download the runner, right-click the ZIP and choose <em>Extract All…</em>, and pick a place you will find again, for example your <em>Documents</em> folder.':
        'Runner डाउनलोड करें, ZIP पर right-click करके <em>Extract All…</em> चुनें, और ऐसी जगह चुनें जो आपको फिर से मिल जाए, जैसे आपका <em>Documents</em> folder।',
    'The runner is also in Tapir\'s <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/archive/refs/heads/main.zip">source code</a>, as the folder <code>tools/community-test-runner</code>.':
        'Runner, Tapir के <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/archive/refs/heads/main.zip">source code</a> में भी है, <code>tools/community-test-runner</code> folder के रूप में।',
    'Start it':
        'इसे शुरू करें',
    'Double-click <code>Start Tapir Test Runner.bat</code> in that folder. If Windows shows <em>Windows protected your PC</em>, click <em>More info</em>, then <em>Run anyway</em>: Windows shows this for any file downloaded from the internet that is not from the Store.':
        'उस folder में <code>Start Tapir Test Runner.bat</code> पर double-click करें। अगर Windows <em>Windows protected your PC</em> दिखाए, तो <em>More info</em> पर क्लिक करें, फिर <em>Run anyway</em> पर: इंटरनेट से डाउनलोड की गई हर उस फ़ाइल के लिए Windows यह दिखाता है जो Store से नहीं आई है।',
    'A black window asks a few questions. Press Enter to accept the suggestion shown in square brackets:':
        'एक काली window कुछ सवाल पूछती है। Square brackets में दिखाया गया सुझाव मानने के लिए Enter दबाएँ:',
    '<strong>Archicad versions:</strong> press Enter to test every Archicad it found, or type the ones you want, for example <code>29,30</code>.':
        '<strong>Archicad संस्करण:</strong> मिले हुए हर Archicad को टेस्ट करने के लिए Enter दबाएँ, या जिन्हें आप चाहते हैं वे टाइप करें, जैसे <code>29,30</code>।',
    '<strong>GitHub token:</strong> press Enter to open the GitHub page and sign in. Type <code>Tapir test runner</code> as the note, choose an expiration (90 days is fine), leave only <em>public_repo</em> ticked and click <em>Generate token</em>. Copy the code that starts with <code>ghp_</code>, right-click in the black window to paste it and press Enter. Nothing appears while you paste; that is normal.':
        '<strong>GitHub token:</strong> GitHub का पेज खोलने के लिए Enter दबाएँ और sign in करें। Note में <code>Tapir test runner</code> टाइप करें, एक expiration चुनें (90 दिन ठीक है), सिर्फ़ <em>public_repo</em> पर tick रहने दें और <em>Generate token</em> पर क्लिक करें। <code>ghp_</code> से शुरू होने वाला code कॉपी करें, उसे paste करने के लिए काली window में right-click करें और Enter दबाएँ। Paste करते समय कुछ नहीं दिखता; यह सामान्य है।',
    '<strong>Forks:</strong> press Enter.':
        '<strong>Forks:</strong> Enter दबाएँ।',
    '<strong>Start with Windows:</strong> type <code>y</code> if the runner should open by itself when you log on, so it tests whenever your computer is on and Archicad is closed.':
        '<strong>Windows के साथ शुरू करें:</strong> अगर आप चाहते हैं कि log on करते ही runner अपने आप खुल जाए, तो <code>y</code> टाइप करें, ताकि जब भी आपका कंप्यूटर चालू हो और Archicad बंद हो, यह टेस्ट करता रहे।',
    '<strong>Claude Code skill:</strong> press Enter. That one is for developers.':
        '<strong>Claude Code skill:</strong> Enter दबाएँ। वह डेवलपर्स के लिए है।',
    'Then the runner\'s window opens. From now on, double-clicking <code>Start Tapir Test Runner.bat</code> opens it directly.':
        'फिर runner की window खुल जाती है। अब से <code>Start Tapir Test Runner.bat</code> पर double-click करने से यह सीधे खुलती है।',

    // Use it
    'Use it':
        'इस्तेमाल करें',
    'Using the <em>window.</em>':
        'Window का <em>इस्तेमाल।</em>',
    'A list of the changes waiting on GitHub at the top, a row of buttons, and a log at the bottom that says what is happening.':
        'सबसे ऊपर GitHub पर इंतज़ार कर रहे बदलावों की सूची, फिर बटनों की एक पंक्ति, और सबसे नीचे एक log जो बताता है कि क्या हो रहा है।',
    'The list and the buttons':
        'सूची और बटन',
    '<strong>The list</strong> shows the changes (<em>pull requests</em>) waiting for a test, which Archicad versions are ready and the last results. Gray rows are ones you can\'t test; that\'s fine.':
        '<strong>सूची</strong> टेस्ट का इंतज़ार कर रहे बदलाव (<em>pull requests</em>), कौन-से Archicad संस्करण तैयार हैं और पिछले नतीजे दिखाती है। ग्रे rows वे हैं जिन्हें आप टेस्ट नहीं कर सकते; यह ठीक है।',
    '<strong>Find, Label and State</strong> above the list shorten it to what you are looking for, for example what is <em>Ready to test</em>. They only change what you see: automatic testing tests the rest too. <em>Reset filters</em> shows everything again.':
        'सूची के ऊपर <strong>Find, Label और State</strong> उसे उतना छोटा कर देते हैं जितना आप ढूँढ रहे हैं, जैसे जो टेस्ट के लिए तैयार है (<em>Ready to test</em>)। ये सिर्फ़ वह बदलते हैं जो आपको दिखता है: अपने आप टेस्टिंग बाकी को भी टेस्ट करती है। <em>Reset filters</em> फिर से सब कुछ दिखाता है।',
    '<strong>Automatic testing:</strong> every 15 minutes it tests what the developers marked for testing. Tick <em>Pause automatic testing</em> to stop that. Twice a day everything marked for testing is merged into one <em>Combined test build</em>, which it tests in one go: each change gets its own result from it. Once a day it also tests the current Tapir itself with every check, so a failure that was already there is not blamed on a change.':
        '<strong>अपने आप टेस्टिंग:</strong> हर 15 मिनट में यह वह टेस्ट करता है जिसे डेवलपर्स ने टेस्टिंग के लिए चिह्नित किया है। इसे रोकने के लिए <em>Pause automatic testing</em> पर tick लगाएँ। दिन में दो बार, टेस्टिंग के लिए चिह्नित सब कुछ एक <em>Combined test build</em> में जोड़ा जाता है, जिसे यह एक ही बार में टेस्ट करता है: हर बदलाव को उससे अपना अलग नतीजा मिलता है। दिन में एक बार यह मौजूदा Tapir को भी हर जाँच के साथ टेस्ट करता है, ताकि जो गड़बड़ी पहले से थी उसका दोष किसी बदलाव पर न आए।',
    '<strong>Test selected</strong> tests the rows you clicked (hold Ctrl for several); <strong>Test everything due</strong> tests what is marked, now.':
        '<strong>Test selected</strong> उन rows को टेस्ट करता है जिन पर आपने क्लिक किया (कई चुनने के लिए Ctrl दबाए रखें); <strong>Test everything due</strong> जो चिह्नित है उसे अभी टेस्ट करता है।',
    '<strong>Stop now</strong> ends the running test at once: the Archicad the runner started is closed, your own Tapir is put back and nothing is posted. The line next to it shows what the test is doing and how far it is.':
        '<strong>Stop now</strong> चल रहे test को तुरंत रोक देता है: runner का शुरू किया हुआ Archicad बंद हो जाता है, आपका अपना Tapir वापस लग जाता है और कुछ भी post नहीं होता। इसके बगल की line दिखाती है कि test क्या कर रहा है और कितना हो चुका है।',
    '<strong>Put my add-on back</strong> restores your own Tapir after a test that was interrupted.':
        '<strong>Put my add-on back</strong> बीच में रुके किसी टेस्ट के बाद आपका अपना Tapir वापस लगा देता है।',
    '<strong>Try selected by hand</strong> is for changes an automatic test can\'t check, such as a new dialog or menu: their Checks column says <em>try</em>. Archicad starts where you can see it, with the change loaded, and the runner shows what to try. Try it, quit Archicad (your own Tapir is back at once), then click <em>It works</em> or <em>Something is wrong</em> and say what you saw.':
        '<strong>Try selected by hand</strong> उन बदलावों के लिए है जिन्हें कोई automatic test जाँच नहीं सकता, जैसे नया dialog या menu: उनके Checks कॉलम में <em>try</em> लिखा होता है। Archicad बदलाव के साथ वहाँ खुलता है जहाँ आप उसे देख सकें, और runner बताता है कि क्या आज़माना है। उसे आज़माएँ, Archicad बंद करें (आपका अपना Tapir तुरंत वापस आ जाता है), फिर <em>It works</em> या <em>Something is wrong</em> पर क्लिक करें और बताएँ कि आपने क्या देखा।',
    '<strong>Try it again</strong> when a row\'s Last column starts with <em>try again</em>: the change was updated after you tried it, and a try counts only for what you tried. GitHub also mentions you on the pull request.':
        'जब किसी पंक्ति का Last कॉलम <em>try again</em> से शुरू हो, तो <strong>उसे फिर से आज़माएँ</strong>: आपके आज़माने के बाद बदलाव अपडेट हुआ है, और कोई आज़माइश सिर्फ़ उसी के लिए गिनी जाती है जो आपने आज़माया था। GitHub भी pull request पर आपको mention करता है।',
    '<strong>Post results on GitHub:</strong> untick it to try the runner without posting anything.':
        '<strong>Post results on GitHub:</strong> कुछ भी पोस्ट किए बिना runner आज़माने के लिए इसका tick हटा दें।',
    '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Close Archicad</strong> Tests only run while Archicad is closed. While it is open, the log says <em>AC30 is open - skipped</em>, on purpose.':
        '<strong class="callout-label"><span aria-hidden="true">ⓘ</span> Archicad बंद करें</strong> टेस्ट सिर्फ़ तभी चलते हैं जब Archicad बंद हो। जब यह खुला होता है, तो log में जानबूझकर <em>AC30 is open - skipped</em> लिखा आता है।',
    'Reading the results':
        'नतीजे पढ़ना',
    '<code>#1088 AC30 PASS 12/12</code>: every check passed in Archicad 30.':
        '<code>#1088 AC30 PASS 12/12</code>: Archicad 30 में हर check पास हुआ।',
    '<code>#1088 AC30 FAIL 10/12</code>: two checks failed, listed below it. That is useful for the developers, not a problem on your side.':
        '<code>#1088 AC30 FAIL 10/12</code>: दो checks फ़ेल हुए, जो उसके नीचे दिए हैं। यह डेवलपर्स के लिए उपयोगी है, आपकी तरफ़ की कोई समस्या नहीं।',
    '<code>skipped: no finished AC30 build</code>: GitHub has not finished building the change for every Archicad version yet. It is tested in a later round.':
        '<code>skipped: no finished AC30 build</code>: GitHub ने अभी तक हर Archicad संस्करण के लिए यह बदलाव build करना पूरा नहीं किया है। इसे बाद के किसी round में टेस्ट किया जाएगा।',
    '<code>skipped: no check files</code>: the change has no checks yet.':
        '<code>skipped: no check files</code>: इस बदलाव में अभी कोई checks नहीं हैं।',
    '<code>skipped: already reported</code>: you already tested this exact version.':
        '<code>skipped: already reported</code>: आप ठीक यही संस्करण पहले ही टेस्ट कर चुके हैं।',
    '<code>tried AC30 WORKS</code> or <code>tried AC30 PROBLEM</code>: what someone found when they tried the change by hand.':
        '<code>tried AC30 WORKS</code> या <code>tried AC30 PROBLEM</code>: किसी ने बदलाव को हाथ से आज़माकर क्या पाया।',

    // If something goes wrong
    'If something goes wrong':
        'अगर कुछ गड़बड़ हो',
    'If something goes <em>wrong.</em>':
        'अगर कुछ <em>गड़बड़ हो।</em>',
    'Most problems are a question Archicad asks, which the runner can\'t answer for you.':
        'ज़्यादातर समस्याएँ Archicad के पूछे किसी सवाल की वजह से होती हैं, जिसका जवाब runner आपकी जगह नहीं दे सकता।',
    '<strong>Nothing seems to happen.</strong> Read the last line of the log. <em>0 marked \'needs-test\'</em> means there is nothing to test yet; you can still select a row and click <em>Test selected</em>. <em>Archicad 30 is open</em> means the tests wait until you close it.':
        '<strong>कुछ होता नहीं दिखता।</strong> Log की आख़िरी पंक्ति पढ़ें। <em>0 marked \'needs-test\'</em> का मतलब है कि अभी टेस्ट करने के लिए कुछ नहीं है; फिर भी आप एक row चुनकर <em>Test selected</em> पर क्लिक कर सकते हैं। <em>Archicad 30 is open</em> का मतलब है कि टेस्ट तब तक रुके रहेंगे जब तक आप Archicad बंद नहीं करते।',
    "<strong>You can't see Archicad, but Task Manager shows it running.</strong> The runner starts Archicad on a desktop of its own, so it never covers your work. When Archicad stops there at a question, the runner asks whether to show it; you can also click <em>Show Archicad</em>. Answer or close it there, click <em>Back to my desktop</em>, then <em>Put my add-on back</em>. If you'd rather see Archicad all the time, click <em>Settings</em> and answer <code>n</code> to <em>Start Archicad on a desktop of its own</em>.":
        "<strong>आपको Archicad नहीं दिखता, पर Task Manager में वह चलता दिखता है।</strong> Runner Archicad को अपने अलग desktop पर चलाता है, ताकि वह आपके काम को कभी न ढके। जब Archicad वहाँ किसी सवाल पर रुक जाता है, तो runner पूछता है कि क्या उसे दिखाना है; आप <em>Show Archicad</em> पर भी क्लिक कर सकते हैं। वहाँ उसका जवाब दें या उसे बंद करें, <em>Back to my desktop</em> पर क्लिक करें, फिर <em>Put my add-on back</em> पर। अगर आप Archicad को हमेशा देखना चाहते हैं, तो <em>Settings</em> पर क्लिक करें और <em>Start Archicad on a desktop of its own</em> का जवाब <code>n</code> दें।",
    "<strong>You closed Archicad in Task Manager.</strong> That's fine: click <em>Put my add-on back</em> afterwards, so your own Tapir loads next time.":
        "<strong>आपने Archicad को Task Manager में बंद किया।</strong> कोई बात नहीं: उसके बाद <em>Put my add-on back</em> पर क्लिक करें, ताकि अगली बार आपका अपना Tapir लोड हो।",
    "<strong>The benchmark says the project is not untitled.</strong> It only runs in a new, empty project: open Archicad, choose <em>File &gt; New</em>, and don't save it. The project's name in your language (<em>Untitled</em>, <em>Ohne Titel</em>, …) doesn't matter.":
        "<strong>Benchmark कहता है कि project untitled नहीं है।</strong> यह सिर्फ़ नए, खाली project में चलता है: Archicad खोलें, <em>File &gt; New</em> चुनें और उसे save न करें। आपकी भाषा में project का नाम (<em>Untitled</em>, <em>Ohne Titel</em>, …) मायने नहीं रखता।",
    '<strong>Archicad asks a question when the runner starts it</strong>, for example a licence message, or that it can\'t read the template. The runner closes that Archicad, puts your own Tapir back and writes the question and the template\'s file into the log. To answer it, double-click that template file, answer, and quit Archicad. <strong>After a crash</strong> Archicad keeps your unsaved work and offers to open it at its next start; declining deletes it for good. So the runner does not start an Archicad with such work waiting, and says so in a warning: start that Archicad yourself, open the recovered project and save it.':
        '<strong>runner के शुरू करने पर Archicad कोई सवाल पूछता है</strong>, जैसे कोई licence message, या कि वह template नहीं पढ़ सकता। runner उस Archicad को बंद करता है, आपका अपना Tapir वापस लगाता है और सवाल व template की file log में लिखता है। जवाब देने के लिए उस template file पर double-click करें, जवाब दें और Archicad बंद करें। <strong>crash के बाद</strong> Archicad आपका बिना save किया काम रखता है और अगली बार शुरू होने पर उसे खोलने की पेशकश करता है; मना करने पर वह हमेशा के लिए मिट जाता है। इसलिए ऐसा काम बाकी होने पर runner उस Archicad को शुरू नहीं करता और एक चेतावनी में यह बताता है: उस Archicad को खुद शुरू करें, recover किया गया project खोलें और उसे save करें।',
    '<strong>The log says "did not quit" or "stopped".</strong> Close Archicad yourself without saving the untitled project, then click <em>Put my add-on back</em>.':
        '<strong>Log में "did not quit" या "stopped" लिखा है।</strong> Untitled प्रोजेक्ट को save किए बिना Archicad ख़ुद बंद करें, फिर <em>Put my add-on back</em> पर क्लिक करें।',
    '<strong>The log says "has no Add-On Manager settings yet".</strong> Open that Archicad, choose <em>Options &gt; Add-On Manager</em>, close it and quit Archicad. The next test finds its add-on list.':
        '<strong>Log में "has no Add-On Manager settings yet" लिखा है।</strong> उस Archicad को खोलें, <em>Options &gt; Add-On Manager</em> चुनें, dialog बंद करें और Archicad से बाहर निकलें। अगला test उसकी add-on list ढूँढ लेगा।',
    '<strong>The runner seems stuck</strong>, for example on <em>Testing ...</em> while the time next to the progress bar stands still. Close the runner, start it again and click <em>Put my add-on back</em> if you can. Then attach <code>runner-log.txt</code> and any <code>hang-….txt</code> from <code>%LOCALAPPDATA%\\TapirRunner</code> (on a Mac <code>~/.local/share/TapirRunner</code>) to your report: they say what the runner was doing.':
        '<strong>Runner अटका हुआ लगता है</strong>, जैसे <em>Testing ...</em> पर, जबकि progress bar के पास का समय आगे नहीं बढ़ता। Runner बंद करें, फिर से शुरू करें और हो सके तो <em>Put my add-on back</em> पर क्लिक करें। फिर <code>%LOCALAPPDATA%\\TapirRunner</code> (Mac पर <code>~/.local/share/TapirRunner</code>) से <code>runner-log.txt</code> और हर <code>hang-….txt</code> अपनी report के साथ जोड़ें: इनमें लिखा है कि runner क्या कर रहा था।',
    '<strong>Archicad crashed.</strong> Send the crash report if you like, then click <em>Put my add-on back</em>. The result on GitHub notes the crash.':
        '<strong>Archicad crash हो गया।</strong> चाहें तो crash report भेजें, फिर <em>Put my add-on back</em> पर क्लिक करें। GitHub पर नतीजे में crash दर्ज होता है।',
    '<strong>Your own Tapir is missing in Archicad.</strong> Close Archicad and click <em>Put my add-on back</em>. This always works, even after a power cut.':
        '<strong>Archicad में आपका अपना Tapir नहीं दिख रहा।</strong> Archicad बंद करें और <em>Put my add-on back</em> पर क्लिक करें। यह हमेशा काम करता है, बिजली जाने के बाद भी।',
    '<strong>"GitHub\'s request limit is used up" or "no GitHub token".</strong> Click <em>Settings</em> and paste a new token: tokens expire after the time you chose.':
        '<strong>"GitHub\'s request limit is used up" या "no GitHub token"।</strong> <em>Settings</em> पर क्लिक करें और नया token paste करें: tokens आपकी चुनी हुई अवधि के बाद expire हो जाते हैं।',
    '<strong>The black window closes at once or says Python was not found.</strong> Do step 1 again with <em>Add python.exe to PATH</em> ticked.':
        '<strong>काली window तुरंत बंद हो जाती है या कहती है कि Python नहीं मिला।</strong> <em>Add python.exe to PATH</em> पर tick लगाकर चरण 1 फिर से करें।',

    // Update or remove it
    'Update or remove it':
        'अपडेट करें या हटाएँ',
    'Updating':
        'अपडेट करना',
    'The runner keeps itself up to date: when the runner on GitHub is newer than yours, it updates itself between two tests and starts again. Your answers and your token are kept. An older runner cannot do this yet: download it again once (step 2) and extract it over the old folder.':
        'runner खुद को अपने-आप नया रखता है: जब GitHub पर runner आपके वाले से नया होता है, तो वह दो tests के बीच खुद को update करके फिर से शुरू होता है। आपके जवाब और आपका token बने रहते हैं। पुराना runner अभी ऐसा नहीं कर सकता: इसे एक बार फिर से डाउनलोड करें (चरण 2) और पुराने folder के ऊपर extract करें।',
    'Removing it':
        'हटाना',
    'Close Archicad and the runner\'s window.':
        'Archicad और runner की window बंद करें।',
    'Open the runner\'s folder, click the address bar, type <code>cmd</code> and press Enter.':
        'Runner का folder खोलें, address bar पर क्लिक करें, <code>cmd</code> टाइप करें और Enter दबाएँ।',
    'Type <code>python tapir_test_runner.py uninstall</code> and press Enter. It puts your Tapir back and removes the token, the logon task and the runner\'s files.':
        '<code>python tapir_test_runner.py uninstall</code> टाइप करें और Enter दबाएँ। यह आपका Tapir वापस लगा देता है और token, logon task और runner की फ़ाइलें हटा देता है।',
    'Delete the folder, and delete the token on <a href="https://github.com/settings/tokens">GitHub</a>.':
        'Folder डिलीट करें, और <a href="https://github.com/settings/tokens">GitHub</a> पर token भी डिलीट करें।',

    '<strong>On a Mac:</strong> right-click <code>Start Tapir Test Runner.command</code> and choose <em>Open</em>, then <em>Open</em> again: macOS asks this once for a file downloaded from the internet. It needs Python 3.10 or newer from python.org, which comes with the window toolkit; if it is missing, the download page opens. The questions are the same, and the last ones offer to open the runner when you log in to macOS.':
        '<strong>Mac पर:</strong> <code>Start Tapir Test Runner.command</code> पर राइट-क्लिक करें और <em>Open</em> चुनें, फिर दोबारा <em>Open</em>: इंटरनेट से डाउनलोड की गई फ़ाइल के लिए macOS यह एक बार पूछता है। इसके लिए python.org से Python 3.10 या नया चाहिए, जिसमें विंडो टूलकिट शामिल होता है; अगर यह नहीं है, तो डाउनलोड पेज खुल जाता है। सवाल वही हैं, और आख़िरी सवाल macOS में लॉग इन करने पर रनर खोलने की पेशकश करते हैं।',

    // Next step
    'Next step':
        'अगला क़दम',
    'Questions?':
        'कोई सवाल?',
    'Ask on Discord':
        'Discord पर पूछें',
    'Testers, developers and the maintainers answer there. Or open an issue on GitHub.':
        'वहाँ टेस्टर्स, डेवलपर्स और maintainers जवाब देते हैं। या GitHub पर एक issue खोलें।',
    'Join Discord':
        'Discord से जुड़ें',
    'See what needs testing':
        'देखें क्या टेस्ट करना है',

    // The drawn setup questions and the desktop of its own
    '<strong>A desktop of its own (Windows):</strong> press Enter. Archicad then tests on a desktop of its own, so it never takes the focus or covers your work.':
        '<strong>अपना अलग desktop (Windows):</strong> Enter दबाएँ। तब Archicad अलग desktop पर test करता है, इसलिए वह कभी focus नहीं लेता और आपके काम को नहीं ढकता।',
    '<strong>The setup questions.</strong> <b>⏎</b> is Enter, which takes the suggestion in square brackets; type <code>y</code> only where you want something else.':
        '<strong>Setup के सवाल।</strong> <b>⏎</b> Enter है, जो square brackets में दिया सुझाव मान लेता है; <code>y</code> सिर्फ़ वहीं टाइप करें जहाँ आपको कुछ और चाहिए।',
    'What the setup window looks like': 'Setup window ऐसा दिखता है',

    // The runner works on macOS too
    'Windows 10 or 11, or macOS.': 'Windows 10 या 11, या macOS।',
    // Drawings
    'Where to look first':
        'पहले कहाँ देखें',
    '<strong>The log says what is wrong.</strong> Its last lines name the problem and the button that fixes it, most often <em>Put my add-on back</em>.':
        '<strong>लॉग बताता है कि क्या गड़बड़ है।</strong> उसकी आखिरी पंक्तियाँ समस्या और उसे ठीक करने वाला बटन बताती हैं, अक्सर <em>Put my add-on back</em>।',
    '<strong>On the runner\'s own desktop.</strong> <em>Show Archicad</em> takes you there to answer Archicad\'s question; this window takes you back.':
        '<strong>runner के अपने डेस्कटॉप पर।</strong> <em>Show Archicad</em> आपको वहाँ ले जाता है ताकि आप Archicad के सवाल का जवाब दें; यह विंडो आपको वापस लाती है।',
    // Links to How Tapir works (dev/), the page for developers
    'Where your test fits, from a pull request to its release, is on <a href="../dev/#pr">How Tapir works</a>.':
        'Pull request से release तक, आपका test कहाँ आता है, यह <a href="../dev/#pr">Tapir कैसे काम करता है</a> पर है।',
});
