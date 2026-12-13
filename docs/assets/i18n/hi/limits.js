/* हिन्दी: the API limits page (limits/index.html). The Evidence column (headers and function names)
   stays English. See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'What the Archicad API can\'t do | Tapir': 'Archicad API क्या नहीं कर सकता | Tapir',
    'What people ask for that Graphisoft\'s Archicad API does not offer, such as undo or the clipboard, each with what to do instead and the DevKit evidence.':
        'लोग जो माँगते हैं पर Graphisoft का Archicad API नहीं देता, जैसे undo या clipboard, हर एक के साथ उसकी जगह क्या करें और DevKit का सबूत।',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / API limits': '<a href="../">Tapir</a> / <a href="../docs/">दस्तावेज़</a> / API की सीमाएँ',
    'What the Archicad API <em>can\'t do.</em>': 'Archicad API <em>क्या नहीं कर सकता।</em>',
    'Tapir uses the Archicad API that Graphisoft publishes for add-ons, and covers all of it that can be a JSON command. What that API does not offer, Tapir cannot offer either. This page lists what people ask for that is not in it, with what to do instead.':
        'Tapir वह Archicad API इस्तेमाल करता है जो Graphisoft add-ons के लिए प्रकाशित करता है, और उसका हर वह हिस्सा cover करता है जो JSON command बन सकता है। जो वह API नहीं देता, वह Tapir भी नहीं दे सकता। यह पेज बताता है कि लोग क्या माँगते हैं जो उसमें नहीं है, और उसकी जगह क्या करें।',

    // The list
    'The <em>list.</em>': '<em>सूची।</em>',
    'It is also what Tapir would like the Archicad API to offer, and the list Tapir sends to Graphisoft. Every row was checked in the headers of the Archicad API DevKits of Archicad 25 to 30, the versions Tapir is built for; the Evidence column names the headers and functions.':
        'यह वह भी है जो Tapir चाहता है कि Archicad API दे, और वह सूची जो Tapir Graphisoft को भेजता है। हर row को Archicad 25 से 30 तक, जिन versions के लिए Tapir build होता है, उनके Archicad API DevKits के headers में जाँचा गया है; सबूत वाला column उन headers और functions के नाम बताता है।',
    'What people want': 'लोग क्या चाहते हैं',
    'Status': 'स्थिति',
    'What to do instead': 'उसकी जगह क्या करें',
    'Evidence': 'सबूत',
    'Issue': 'Issue',
    'Not possible': 'संभव नहीं',
    'Partly possible': 'आंशिक रूप से संभव',
    'Workaround': 'Workaround',
    'Nothing yet': 'अभी कुछ नहीं',
    'Not documented': 'Documentation में नहीं',
    'Most Tapir commands change the model in an undo step, so the user can undo them in Archicad; the command reference says which cannot be undone. Save the project with <a href="../archicad-addon/#SaveProject">SaveProject</a> before a script that may need to be taken back.':
        'ज़्यादातर Tapir commands model को एक undo step में बदलते हैं, इसलिए user उन्हें Archicad में undo कर सकता है; command reference बताता है कि किन्हें undo नहीं किया जा सकता। जिस script को शायद वापस लेना पड़े, उससे पहले <a href="../archicad-addon/#SaveProject">SaveProject</a> से project save करें।',
    'Found something else the Archicad API cannot do? Say so in an issue, with the DevKit headers you checked, and it is added here. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues/new/choose">Open an issue</a>':
        'कुछ और मिला जो Archicad API नहीं कर सकता? जाँचे गए DevKit headers के साथ एक issue में बताएँ, और उसे यहाँ जोड़ा जाएगा। <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues/new/choose">Issue खोलें</a>',

    // The rows: written by tools/generate_limits_page.py from docs/limits/rows/. Do not edit below this line.

    // Elements
    'Elements': 'Elements',
    'Explode an element into its parts, as Edit &gt; Reshape &gt; Explode into Current View does':
        'किसी element को उसके हिस्सों में तोड़ना, जैसे Edit &gt; Reshape &gt; Explode into Current View करता है',
    'Anchor the sill or header of a window or door to the project zero or to a reference level':
        'Window या door के sill या header को project zero या किसी reference level से anchor करना',
    'Anchor it to a story with <code>verticalLink</code> <code>SillToStory</code> or <code>HeaderToStory</code> in <a href="../archicad-addon/#ModifyWindows">ModifyWindows</a> or <a href="../archicad-addon/#ModifyDoors">ModifyDoors</a>, and work out the height from the story level (<a href="../archicad-addon/#GetStories">GetStories</a>).':
        '<a href="../archicad-addon/#ModifyWindows">ModifyWindows</a> या <a href="../archicad-addon/#ModifyDoors">ModifyDoors</a> में <code>verticalLink</code> <code>SillToStory</code> या <code>HeaderToStory</code> से इसे किसी story से anchor करें, और ऊँचाई story level (<a href="../archicad-addon/#GetStories">GetStories</a>) से निकालें।',
    'A camera with a name of its own, or an axonometric camera': 'अपने नाम वाला camera, या axonometric camera',
    'Name the Camera Set the camera is in. For an axonometric view, set the 3D window with <a href="../archicad-addon/#Set3DProjectionSettings">Set3DProjectionSettings</a>.':
        'जिस Camera Set में camera है, उसका नाम रखें। Axonometric view के लिए <a href="../archicad-addon/#Set3DProjectionSettings">Set3DProjectionSettings</a> से 3D window सेट करें।',
    'Move a camera, or make it a two-point perspective': 'किसी कैमरे को हिलाना, या उसे दो-बिंदु परिप्रेक्ष्य बनाना',
    'Place a new camera where it should be with <a href="../archicad-addon/#CreateCameras">CreateCameras</a> and delete the old one with <a href="../archicad-addon/#DeleteElements">DeleteElements</a>; set the two-point perspective in Archicad’s Camera Settings. <a href="../archicad-addon/#ModifyCameras">ModifyCameras</a> changes the height, view cone, roll angle, sun, pen and wait frames of a camera.':
        '<a href="../archicad-addon/#CreateCameras">CreateCameras</a> से नया कैमरा सही जगह रखें और पुराने को <a href="../archicad-addon/#DeleteElements">DeleteElements</a> से हटाएँ; दो-बिंदु परिप्रेक्ष्य Archicad की Camera Settings में सेट करें। <a href="../archicad-addon/#ModifyCameras">ModifyCameras</a> कैमरे की ऊँचाई, व्यू कोन, रोल कोण, सूर्य, पेन और प्रतीक्षा फ़्रेम बदलता है।',
    'Rename a Camera Set, or make another Camera Set the active one':
        'किसी Camera Set का नाम बदलना, या किसी दूसरे Camera Set को सक्रिय बनाना',
    'Rename it and make it active in Archicad. <a href="../archicad-addon/#CreateCameraSets">CreateCameraSets</a> names a new Camera Set and makes it the active one (<code>isActive</code>).':
        'Archicad में उसका नाम बदलें और उसे सक्रिय करें। <a href="../archicad-addon/#CreateCameraSets">CreateCameraSets</a> नए Camera Set को नाम देता है और उसे सक्रिय बनाता है (<code>isActive</code>)।',
    'Remove one direction of a trim between two roofs or shells that trim each other':
        'एक-दूसरे को trim करने वाली दो roofs या shells के बीच trim की केवल एक दिशा हटाना',
    'Remove the trim with <a href="../archicad-addon/#RemoveElementTrims">RemoveElementTrims</a>, which removes both directions, then trim the other direction again with <a href="../archicad-addon/#TrimElements">TrimElements</a>.':
        '<a href="../archicad-addon/#RemoveElementTrims">RemoveElementTrims</a> से trim हटाएँ, जो दोनों दिशाएँ हटाता है, फिर दूसरी दिशा को <a href="../archicad-addon/#TrimElements">TrimElements</a> से दोबारा trim करें।',
    'Switch a mesh\'s cover fill to the fill of its surface material (Vectorial 3D Hatch)':
        'मेश के कवर फ़िल को उसके सरफ़ेस मटेरियल के फ़िल (Vectorial 3D Hatch) पर बदलना',
    'Read it as <code>floorFill.use3DHatching</code> with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and set it in the Mesh Settings dialog.':
        'इसे <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> से <code>floorFill.use3DHatching</code> के रूप में पढ़ें और Mesh Settings डायलॉग में सेट करें।',
    'Read or set the joint type (Vertical Cut and the others) and the dx offset of a stair structure':
        'Stair structure का joint type (Vertical Cut और बाकी) और dx offset पढ़ना या सेट करना',
    'Change the baseline of an existing stair (move a flight end, a landing or a winder) and keep its GUID':
        'किसी मौजूदा stair की baseline बदलना (flight का सिरा, landing या winder खिसकाना) और उसका GUID बनाए रखना',
    'Recreate the stair on the new baseline with <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a>, which keeps its settings, Element ID, classifications, categories, properties and solid element operations, and returns the old and the new GUID. Its labels are lost.':
        '<a href="../archicad-addon/#RecreateStairs">RecreateStairs</a> से stair को नई baseline पर दोबारा बनाएँ, जो उसकी settings, Element ID, classifications, categories, properties और solid element operations बनाए रखता है, और पुराना और नया GUID लौटाता है। उसके labels खो जाते हैं।',
    'Set the left and right boundaries or the walking line of a stair (a custom outline, or a walking line off the middle of the flight)':
        'किसी stair की बाईं और दाईं boundaries या walking line तय करना (अपनी outline, या flight के बीच से हटी walking line)',
    'Archicad lays them out from the baseline and the flight width: change the baseline with <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a> or the flight width with <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>. The walking line stays in the middle of the flight. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them.':
        'Archicad इन्हें baseline और flight width से बनाता है: baseline <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a> से या flight width <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> से बदलें। walking line flight के बीच में ही रहती है। <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> इन्हें पढ़ता है।',
    'Show the stair numbering or the UP/DOWN text in the reflected ceiling plan display of a stair':
        'सीढ़ी के रिफ्लेक्टेड सीलिंग प्लान प्रदर्शन में उसकी नंबरिंग या UP/DOWN टेक्स्ट दिखाना',
    'Set them in the stair settings in Archicad. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> answers an error that names the setting Archicad kept and puts the stair back as it was, and <a href="../archicad-addon/#CreateStairs">CreateStairs</a> refuses such a new stair; the break line and the floor plan display are written.':
        'इन्हें Archicad में सीढ़ी की सेटिंग में सेट करें। <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> एक त्रुटि देता है जो उस सेटिंग का नाम बताती है जिसे Archicad ने नहीं बदला, और सीढ़ी को पहले जैसा कर देता है; ब्रेक लाइन और फ़्लोर प्लान प्रदर्शन लिखे जाते हैं। <a href="../archicad-addon/#CreateStairs">CreateStairs</a> ऐसी नई सीढ़ी को अस्वीकार करता है।',
    'Turn off the finishes of a stair (finishVisible false)': 'सीढ़ी की फ़िनिश बंद करना (finishVisible false)',
    'Hide the treads and risers of each part with visible false in treads and risers of <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>; the stair keeps finishVisible true. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> with finishVisible false answers an error and puts the stair back as it was, and <a href="../archicad-addon/#CreateStairs">CreateStairs</a> refuses such a new stair.':
        'हर भाग के ट्रेड और राइज़र को <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> के treads और risers में visible false से छिपाएँ; सीढ़ी finishVisible true रखती है। finishVisible false के साथ <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> एक त्रुटि देता है और सीढ़ी को पहले जैसा कर देता है। <a href="../archicad-addon/#CreateStairs">CreateStairs</a> ऐसी नई सीढ़ी को अस्वीकार करता है।',
    'Set the uniform stringers of a stair (uniformLeftRightSideSupports), a connection line pen of its own in a monolithic structure symbol, or the side fill, surface uniform drainings or bottom oversize of a monolithic structure':
        'सीढ़ी के एकसमान स्ट्रिंगर (uniformLeftRightSideSupports), मोनोलिथिक संरचना प्रतीक में कनेक्शन लाइन का अपना पेन, या मोनोलिथिक संरचना का साइड फ़िल, सतह एकसमान ड्रेनिंग या नीचे का ओवरसाइज़ सेट करना',
    'Archicad sets these itself: it turns uniformLeftRightSideSupports off when one stringer of a flight or landing is changed alone (change both with the same values in structures of <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>), draws the connection line with the connection detail line pen (give connectionDetailLinePen), and takes the side fill and surface of a monolith from its building material and surfaces. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> and <a href="../archicad-addon/#SetElementFields">SetElementFields</a> answer such a value as an error, and <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> puts the stair back as it was.':
        'Archicad इन्हें स्वयं सेट करता है: किसी फ़्लाइट या लैंडिंग का एक स्ट्रिंगर अकेले बदलने पर वह uniformLeftRightSideSupports बंद कर देता है (दोनों को <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> के structures में समान मानों से बदलें), कनेक्शन लाइन को कनेक्शन डिटेल लाइन के पेन से बनाता है (connectionDetailLinePen दें), और मोनोलिथिक संरचना का साइड फ़िल और सतह उसके बिल्डिंग मटेरियल और सतहों से लेता है। <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> और <a href="../archicad-addon/#SetElementFields">SetElementFields</a> ऐसे मान पर त्रुटि देते हैं, और <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> सीढ़ी को पहले जैसा कर देता है।',
    'Read which slab or stair edge a railing is linked to, or link a railing to one':
        'पढ़ना कि railing किस slab या stair के किनारे से जुड़ी है, या railing को किसी किनारे से जोड़ना',
    'Read the slab\'s outline with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and create a static railing along the edge with <a href="../archicad-addon/#CreateRailings">CreateRailings</a>. When the slab changes, delete the railing and create it again.':
        '<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> से slab की outline पढ़ें और <a href="../archicad-addon/#CreateRailings">CreateRailings</a> से किनारे के साथ एक static railing बनाएँ। जब slab बदले, railing हटाकर फिर से बनाएँ।',
    'List the hidden top rail of a railing segment with the segment’s other components':
        'Railing segment की छिपी हुई top rail को segment के बाकी components के साथ सूची में दिखाना',
    'Keep the top rail’s id from <a href="../archicad-addon/#GetSubelementsOfHierarchicalElements">GetSubelementsOfHierarchicalElements</a> before hiding it: <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> still take that id.':
        'Top rail को छिपाने से पहले <a href="../archicad-addon/#GetSubelementsOfHierarchicalElements">GetSubelementsOfHierarchicalElements</a> से उसकी id रख लें: <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> और <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> उस id को अब भी लेते हैं।',
    'Set the top and bottom offsets of the panels and baluster sets of a railing pattern, its baluster model, the inner post model of a railing’s default segment, or inner posts that do not stretch with their pattern':
        'रेलिंग पैटर्न के पैनलों और बैलस्टर सेटों के ऊपरी और निचले ऑफ़सेट, उसका बैलस्टर मॉडल, रेलिंग के डिफ़ॉल्ट सेगमेंट का इनर पोस्ट मॉडल, या ऐसे इनर पोस्ट जो अपने पैटर्न के साथ नहीं खिंचते, सेट करना',
    'For the inner post model, change the pattern of segment 0 with <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> (segments[].pattern.innerPost): the default segment’s inner post model follows it. Nothing yet for the others.':
        'इनर पोस्ट मॉडल के लिए, <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> से सेगमेंट 0 का पैटर्न बदलें (segments[].pattern.innerPost): डिफ़ॉल्ट सेगमेंट का इनर पोस्ट मॉडल उसी का अनुसरण करता है। बाकी के लिए अभी कुछ नहीं।',
    'Set the direct fillet of a railing node’s rail connection models':
        'किसी रेलिंग नोड के रेल कनेक्शन मॉडलों का डायरेक्ट फ़िलेट सेट करना',
    'Nothing yet: <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> sets the other settings of the rail connection models and reports the direct fillet as not kept.':
        'अभी कुछ नहीं: <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> कनेक्शन मॉडलों की बाकी सेटिंग्स सेट करता है और बताता है कि डायरेक्ट फ़िलेट नहीं रखा गया।',
    'Set the handrail models of a railing’s default segment, the models of the rails and handrails added to a segment, or show a segment’s default rail or handrail through its model':
        'किसी रेलिंग के डिफ़ॉल्ट सेगमेंट के हैंडरेल मॉडल, सेगमेंट में जोड़ी गई रेलों और हैंडरेलों के मॉडल सेट करना, या मॉडल से सेगमेंट की डिफ़ॉल्ट रेल या हैंडरेल दिखाना',
    'Change the rails and handrails a segment has with <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> (<code>segments[].rails</code> and <code>handrails</code>), and its default rail and handrail models with <code>railModel</code> and <code>handrailModel</code>.':
        'सेगमेंट की रेलें और हैंडरेल <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> (<code>segments[].rails</code> और <code>handrails</code>) से बदलें, और उसके डिफ़ॉल्ट मॉडल <code>railModel</code> और <code>handrailModel</code> से।',
    'Choose the library part of the rail ends or rail connections of a railing node model':
        'किसी नोड मॉडल के रेल सिरों या रेल कनेक्शनों का लाइब्रेरी पार्ट चुनना',
    'Create the railing from a favorite or from a railing that already uses that library part, with <code>favoriteName</code> or <code>templateElementId</code> of <a href="../archicad-addon/#CreateRailings">CreateRailings</a>.':
        'रेलिंग को किसी फ़ेवरिट से या ऐसी रेलिंग से बनाएँ जो वह लाइब्रेरी पार्ट पहले से इस्तेमाल करती है, <a href="../archicad-addon/#CreateRailings">CreateRailings</a> के <code>favoriteName</code> या <code>templateElementId</code> से।',
    'Give the default segment of a railing on a Right reference line a lateral offset with the sign written':
        'दाईं रेफ़रेंस लाइन वाली रेलिंग के डिफ़ॉल्ट सेगमेंट को लिखे गए चिह्न के साथ लैटरल ऑफ़सेट देना',
    'Write the offset with the opposite sign: Archicad stores it negated on a Right reference line. <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> reports the stored value.':
        'ऑफ़सेट उल्टे चिह्न के साथ लिखें: दाईं रेफ़रेंस लाइन पर Archicad उसे उल्टा सहेजता है। <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> सहेजा गया मान बताता है।',
    'Turn off the automatic story visibility of a railing, so the stories it is shown on can be set':
        'रेलिंग की स्वचालित स्टोरी दृश्यता बंद करना, ताकि वे स्टोरी तय की जा सकें जिन पर वह दिखती है',
    'Set a label’s optimised position, “use text pen as uniform pen” of a symbol label, or a perpendicular text direction':
        'किसी label की optimised position, symbol label का “use text pen as uniform pen”, या perpendicular text direction सेट करना',
    'Set the text direction (parallel, horizontal, vertical or a custom angle) with textWay in <a href="../archicad-addon/#CreateLabels">CreateLabels</a> and <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a>. When the symbol label’s library part has a parameter for the other two, set it with <a href="../archicad-addon/#SetGDLParametersOfElements">SetGDLParametersOfElements</a>; otherwise set them in the Label tool settings or a favorite, and create the labels with favoriteName.':
        'Text direction (parallel, horizontal, vertical या custom angle) <a href="../archicad-addon/#CreateLabels">CreateLabels</a> और <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a> में textWay से सेट करें। अगर symbol label के library part में बाकी दोनों के लिए parameter है, तो उसे <a href="../archicad-addon/#SetGDLParametersOfElements">SetGDLParametersOfElements</a> से सेट करें; नहीं तो उन्हें Label tool settings या किसी favorite में सेट करें, और labels को favoriteName से बनाएँ।',
    'Set the offset of a Symbol label’s symbol, link it to another home story, turn its All Relevant Stories off again, or switch its light on':
        'Symbol label के symbol का offset सेट करना, उसे किसी दूसरी home story से link करना, उसका All Relevant Stories फिर से बंद करना, या उसकी light चालू करना',
    'Set the symbol’s mirroring, angle, level, size, fixed hotspot, fixed angle and the stories it is shown on with symbolStyle in <a href="../archicad-addon/#CreateLabels">CreateLabels</a> and <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a>, and the offset and the home story in the label’s settings in Archicad. The two commands fail an item that gives them, and ModifyLabels puts the label back as it was.':
        'Symbol की mirroring, angle, level, size, fixed hotspot, fixed angle और जिन stories पर वह दिखता है, उन्हें <a href="../archicad-addon/#CreateLabels">CreateLabels</a> और <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a> में symbolStyle से सेट करें, और offset व home story को Archicad में label की settings में। ये दोनों commands इन्हें देने वाले item को fail करते हैं, और ModifyLabels label को पहले जैसा वापस रख देता है।',
    'Set the Floor Plan Display, Show Projection, uncut and overhead lines or the cut line type of a mesh':
        'मेश का Floor Plan Display, Show Projection, बिना कटी और ऊपर की रेखाएँ या कट रेखा का प्रकार तय करना',
    'Read or set the floor plan symbol of a railing: its break mark, which symbol components it shows, their 2D attributes and the symbol overrides':
        'रेलिंग का floor plan symbol पढ़ना या सेट करना: उसका break mark, वह कौन-से symbol components दिखाती है, उनके 2D attributes और symbol overrides',
    'Give a curtain wall panel class whose panels are library part objects an outer, inner or edge surface':
        'ऐसी कर्टन वॉल पैनल क्लास को बाहरी, भीतरी या किनारे की सतह देना जिसके पैनल लाइब्रेरी पार्ट ऑब्जेक्ट हैं',
    'Set the surfaces in the curtain wall panel settings in Archicad. <a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a> answers an error that names the surface Archicad did not keep and puts the curtain wall back as it was; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> tells such a class by its <code>hasLibraryPart</code>.':
        'Archicad में कर्टन वॉल की पैनल सेटिंग्स में सतहें सेट करें। <a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a> एक त्रुटि देता है जो उस सतह का नाम बताती है जिसे Archicad ने नहीं रखा, और कर्टन वॉल को पहले जैसा कर देता है; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> ऐसी क्लास को उसके <code>hasLibraryPart</code> से पहचानता है।',
    'Create a radial dimension of an arc, a circle, a curved wall or a curved slab edge':
        'किसी arc, circle, curved wall या curved slab edge का radial dimension बनाना',
    'Place the radial dimension in Archicad and read it with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a>, which returns how Archicad stored it. Those readings are what a create command needs.':
        'Radial dimension को Archicad में रखें और <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> से पढ़ें, जो बताता है कि Archicad ने उसे कैसे store किया। Create command को यही readings चाहिए।',
    'Set the profile modifier values, or the stretched width and height, of a wall, beam or column that uses a profile':
        'Profile इस्तेमाल करने वाली wall, beam या column के profile modifier values, या stretched width और height set करना',
    'Read them with <a href="../archicad-addon/#GetProfileValuesOfElements">GetProfileValuesOfElements</a>. To change them, change the profile with <a href="../archicad-addon/#CreateProfiles">CreateProfiles</a> (a copy for these elements, or the profile itself), or set them in the settings of the element in Archicad.':
        'इन्हें <a href="../archicad-addon/#GetProfileValuesOfElements">GetProfileValuesOfElements</a> से पढ़ें। बदलने के लिए profile को <a href="../archicad-addon/#CreateProfiles">CreateProfiles</a> से बदलें (इन elements के लिए एक copy, या profile खुद), या Archicad में element की settings में set करें।',
    'Move a window or door into another wall': 'किसी window या door को दूसरी wall में ले जाना',
    'Delete it and create it in the other wall with <a href="../archicad-addon/#CreateWindows">CreateWindows</a> or <a href="../archicad-addon/#CreateDoors">CreateDoors</a>; a favorite (<code>favoriteName</code>) gives it the same settings.':
        'उसे हटाएँ और <a href="../archicad-addon/#CreateWindows">CreateWindows</a> या <a href="../archicad-addon/#CreateDoors">CreateDoors</a> से दूसरी wall में फिर से बनाएँ; एक favorite (<code>favoriteName</code>) उसे वही settings देता है।',
    'Turn a straight or trapezoid wall into a polygonal one, or back':
        'सीधी या ट्रेपेज़ॉइड दीवार को बहुभुज दीवार में बदलना, या वापस',
    'Create the new wall with <a href="../archicad-addon/#CreateWalls">CreateWalls</a> (<code>geometryType</code> <code>Polygonal</code> and <code>polygonOutline</code>) and delete the old one with <a href="../archicad-addon/#DeleteElements">DeleteElements</a>. <a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> changes the outline of a wall that is already polygonal.':
        'नई दीवार <a href="../archicad-addon/#CreateWalls">CreateWalls</a> (<code>geometryType</code> <code>Polygonal</code> और <code>polygonOutline</code>) से बनाएँ और पुरानी को <a href="../archicad-addon/#DeleteElements">DeleteElements</a> से हटाएँ। जो दीवार पहले से बहुभुज है, उसकी रूपरेखा <a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> बदलता है।',
    'Move a skylight onto another roof or shell': 'किसी skylight को दूसरी roof या shell पर ले जाना',
    'Delete it and create it on the other roof or shell with <a href="../archicad-addon/#CreateSkylights">CreateSkylights</a>.':
        'उसे हटाएँ और <a href="../archicad-addon/#CreateSkylights">CreateSkylights</a> से दूसरी roof या shell पर फिर से बनाएँ।',
    'Turn an automatic zone into a manual one': 'किसी automatic zone को manual zone में बदलना',
    'Delete the zone and create it again as a manual zone, from its polygon, with <a href="../archicad-addon/#CreateZones">CreateZones</a>.':
        'Zone को हटाएँ और <a href="../archicad-addon/#CreateZones">CreateZones</a> से उसके polygon से manual zone के रूप में फिर से बनाएँ।',
    'Change the height of a slanted curtain wall': 'किसी slanted curtain wall की height बदलना',
    'Create it again with <a href="../archicad-addon/#CreateCurtainWalls">CreateCurtainWalls</a>, with its <code>angle</code> and the new <code>height</code>.':
        '<a href="../archicad-addon/#CreateCurtainWalls">CreateCurtainWalls</a> से उसे उसके <code>angle</code> और नई <code>height</code> के साथ फिर से बनाएँ।',
    'Change the surface of a curtain wall’s corner frames, or flip its default junction and accessory':
        'किसी curtain wall के corner frames का surface बदलना, या उसके default junction और accessory को flip करना',
    'Change them in the curtain wall’s settings in Archicad; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them.':
        'इन्हें Archicad में curtain wall की settings में बदलें; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> इन्हें पढ़ता है।',
    'Change where a curtain wall’s boundary frames sit or how its junctions are placed, or the panel connection hole depth of a placed frame':
        'किसी curtain wall के boundary frames की जगह या उसके junctions की placement बदलना, या किसी placed frame के panel connection hole की depth बदलना',
    'Change them in the curtain wall’s or the frame’s settings in Archicad; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them.':
        'इन्हें Archicad में curtain wall या frame की settings में बदलें; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> इन्हें पढ़ता है।',
    'Move the lines or the arc of an angle dimension': 'किसी angle dimension की lines या arc को खिसकाना',
    'Delete it and create it again with <a href="../archicad-addon/#CreateAngleDimensions">CreateAngleDimensions</a>.':
        'उसे हटाएँ और <a href="../archicad-addon/#CreateAngleDimensions">CreateAngleDimensions</a> से फिर से बनाएँ।',
    'Change the Static dimension checkbox or the layered element options (total, core, reference line) of a linear dimension':
        'किसी linear dimension का Static dimension checkbox या layered element options (total, core, reference line) बदलना',
    'For a static dimension, give coordinates as its witness points in <a href="../archicad-addon/#CreateAssociativeDimensions">CreateAssociativeDimensions</a>; for an associative one, give elements. Change the layered element options in Archicad, in the Dimension Settings of the selected dimensions.':
        'Static dimension के लिए <a href="../archicad-addon/#CreateAssociativeDimensions">CreateAssociativeDimensions</a> में witness points के रूप में coordinates दें; associative dimension के लिए elements दें। Layered element options को Archicad में, चुने गए dimensions की Dimension Settings में बदलें।',
    'Give the texts of a level or radial dimension a leader line':
        'किसी level या radial dimension के texts को leader line देना',
    'Set the position or the offset of a stair\'s walking line':
        'किसी stair की walking line की position या offset सेट करना',
    'Read or set how a grid element is shown in sections, elevations and interior elevations: its vertical extent and its markers at the top and bottom':
        'Sections, elevations और interior elevations में grid element कैसे दिखता है, यह पढ़ना या set करना: उसका vertical extent और ऊपर व नीचे के markers',
    'Select the grid elements in Archicad and set it for all of them at once in their settings dialog.':
        'Archicad में grid elements select करें और उनके settings dialog में सभी के लिए एक साथ set करें।',
    'Set the hole defaults of a beam: the shape, contour, size and level its new holes start from':
        'Beam के hole defaults सेट करना: नए holes किस shape, contour, size और level से शुरू हों',
    'Place the holes themselves with holes in <a href="../archicad-addon/#CreateBeams">CreateBeams</a> and <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a>, each with its own shape, size and contour. The two commands fail an item with holeDefaults and name the fields; ModifyBeams puts the beam back.':
        'Holes खुद <a href="../archicad-addon/#CreateBeams">CreateBeams</a> और <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a> में holes से रखें, हर एक का अपना shape, size और contour। दोनों commands holeDefaults वाले item को fail करते हैं और fields का नाम बताते हैं; ModifyBeams beam को पहले जैसा कर देता है।',
    'Set the default edge type of a shell, or turn the profile of an extruded shell in its plane':
        'Shell का default edge type सेट करना, या extruded shell के profile को उसके plane में घुमाना',
    'Set them in the Shell Settings in Archicad. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads both (defaultEdgeType, shapeDirection); <a href="../archicad-addon/#CreateShells">CreateShells</a> and <a href="../archicad-addon/#ModifyShells">ModifyShells</a> fail an item that gives them and name the fields; ModifyShells puts the shell back.':
        'इन्हें Archicad की Shell Settings में सेट करें। <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> दोनों पढ़ता है (defaultEdgeType, shapeDirection); <a href="../archicad-addon/#CreateShells">CreateShells</a> और <a href="../archicad-addon/#ModifyShells">ModifyShells</a> इन्हें देने वाले item को fail करते हैं और fields का नाम बताते हैं; ModifyShells shell को पहले जैसा कर देता है।',
    'Set the contour line weight of a hatch': 'Hatch की contour line की मोटाई सेट करना',
    'Give the contour a pen with the weight you need with contourPenIndex in <a href="../archicad-addon/#CreateHatches">CreateHatches</a> or <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a>. Both fail an item with contourPenWeight and name it; ModifyHatches puts the hatch back.':
        '<a href="../archicad-addon/#CreateHatches">CreateHatches</a> या <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a> में contourPenIndex से contour को ज़रूरी मोटाई वाला pen दें। दोनों contourPenWeight वाले item को fail करते हैं और उसका नाम बताते हैं; ModifyHatches hatch को पहले जैसा कर देता है।',
    'Make the treads of a stair custom, or give them a custom vertical offset':
        'Stair के treads को custom बनाना, या उन्हें अपना vertical offset देना',
    'Edit the treads in Archicad. The offset of the treads (offset in treads) and their library part (libraryPartGuid) are set with <a href="../archicad-addon/#CreateStairs">CreateStairs</a> and <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>; the two commands fail an item with isCustom or zOffset in treads and name the fields; ModifyStairs puts the stair back.':
        'Treads को Archicad में edit करें। Treads का offset (treads में offset) और उनका library part (libraryPartGuid) <a href="../archicad-addon/#CreateStairs">CreateStairs</a> और <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> से सेट होते हैं; दोनों commands treads में isCustom या zOffset वाले item को fail करते हैं और fields का नाम बताते हैं; ModifyStairs stair को पहले जैसा कर देता है।',
    'Read the voltage drop of an electrical circuit in volts or percent':
        'किसी electrical circuit का voltage drop volts या percent में पढ़ना',
    'Work it out yourself from the circuit\'s <code>demandLoad</code>, <code>voltage</code> and <code>estimatedCableLength</code> in <a href="../archicad-addon/#GetElectricalCircuits">GetElectricalCircuits</a> and the <code>crossSectionalArea</code> of its wiring type in <a href="../archicad-addon/#GetElectricalProjectSettings">GetElectricalProjectSettings</a>; for one phase about 2 × length × current (<code>demandLoad</code> / <code>voltage</code>) × 0.0175 / area volts for copper. The <code>voltageDrop</code> Archicad gives is not one.':
        'इसे खुद निकालें: <a href="../archicad-addon/#GetElectricalCircuits">GetElectricalCircuits</a> से circuit का <code>demandLoad</code>, <code>voltage</code> और <code>estimatedCableLength</code>, और <a href="../archicad-addon/#GetElectricalProjectSettings">GetElectricalProjectSettings</a> से उसके wiring type का <code>crossSectionalArea</code> लें; single phase में copper के लिए लगभग 2 × length × current (<code>demandLoad</code> / <code>voltage</code>) × 0.0175 / area volts। Archicad जो <code>voltageDrop</code> देता है, वह voltage drop नहीं है।',
    'Give a line, arc, circle, spline or polyline a pen weight of its own, overriding the weight of its pen':
        'किसी रेखा, चाप, वृत्त, स्प्लाइन या पॉलीलाइन को उसकी अपनी पेन मोटाई देना, जो उसके पेन की मोटाई की जगह ले',
    'Give it a pen that has the weight wanted, with <code>linePenIndex</code> of <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> or of the commands that create it; the weight of each pen is set in the project’s pen set. <a href="../archicad-addon/#CreatePolylines">CreatePolylines</a> fails a polyline given a <code>penWeightMm</code> Archicad does not keep.':
        'उसे वह पेन दें जिसकी मोटाई चाहिए, <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> या उसे बनाने वाले कमांड के <code>linePenIndex</code> से; हर पेन की मोटाई प्रोजेक्ट के पेन सेट में तय होती है। <a href="../archicad-addon/#CreatePolylines">CreatePolylines</a> उस पॉलीलाइन को विफल करता है जिसका <code>penWeightMm</code> Archicad नहीं रखता।',
    'Arrowheads on a circle': 'वृत्त पर तीर के सिरे',
    'Draw an arc with <a href="../archicad-addon/#CreateArcs">CreateArcs</a>, or a polyline, with the arrowheads: a circle has no ends. <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> answers an error for a circle given <code>startArrow</code>, <code>endArrow</code> or <code>linkedArrowAttributes</code> that Archicad did not keep, and puts the circle back.':
        'तीर के सिरों के साथ <a href="../archicad-addon/#CreateArcs">CreateArcs</a> से एक चाप, या एक पॉलीलाइन बनाएँ: वृत्त के कोई सिरे नहीं होते। <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> उस वृत्त के लिए त्रुटि देता है जिसके <code>startArrow</code>, <code>endArrow</code> या <code>linkedArrowAttributes</code> Archicad ने नहीं रखे, और वृत्त को पहले जैसा कर देता है।',
    'Change a placed railing pattern, post or baluster on its own: its library part, frame, distribution or position':
        'रेलिंग के रखे गए पैटर्न, पोस्ट या बालस्टर को अकेले बदलना: उसका लाइब्रेरी पार्ट, फ़्रेम, वितरण या स्थिति',
    'Change the model Archicad makes them from with <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a>: <code>segments[].pattern</code> (or <code>defaultSegment.pattern</code>) for the patterns and balusters of a segment, <code>nodes[].post</code> for the posts of a node.':
        'Archicad जिस मॉडल से इन्हें बनाता है उसे <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> से बदलें: किसी सेगमेंट के पैटर्न और बालस्टर के लिए <code>segments[].pattern</code> (या <code>defaultSegment.pattern</code>), किसी नोड की पोस्ट के लिए <code>nodes[].post</code>।',
    'Distort the cover fill of a roof or shell, or set the inner radius of a radial one':
        'छत या शेल के कवर फ़िल को विकृत करना, या रेडियल फ़िल की भीतरी त्रिज्या तय करना',
    'Set the orientation type and the other cover fill settings with floorFill in <a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> or <a href="../archicad-addon/#ModifyShells">ModifyShells</a>, which answer an error naming <code>matrix00</code>–<code>matrix11</code> or <code>innerRadius</code> when Archicad did not keep them and put the element back, and distort the fill in Archicad.':
        '<a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> या <a href="../archicad-addon/#ModifyShells">ModifyShells</a> में floorFill से ओरिएंटेशन प्रकार और कवर फ़िल की बाकी सेटिंग तय करें, जो Archicad के न रखने पर <code>matrix00</code>&ndash;<code>matrix11</code> या <code>innerRadius</code> का नाम लेकर त्रुटि देते हैं और तत्व को पहले जैसा कर देते हैं; फ़िल को Archicad में विकृत करें।',
    'Give one edge of a shell its own surface': 'शेल के किसी एक किनारे को अपनी अलग सतह देना',
    'Set the side surface of the whole shell with sideMaterial in <a href="../archicad-addon/#ModifyShells">ModifyShells</a>. <a href="../archicad-addon/#ModifyShells">ModifyShells</a> answers an error for edgeMaterials that Archicad did not keep and puts the shell back.':
        'पूरे शेल की किनारे वाली सतह <a href="../archicad-addon/#ModifyShells">ModifyShells</a> में sideMaterial से तय करें। Archicad जो edgeMaterials नहीं रखता, उनके लिए <a href="../archicad-addon/#ModifyShells">ModifyShells</a> त्रुटि देता है और शेल को पहले जैसा कर देता है।',
    'Switch a railing node between static and associative (<code>isStatic</code>)':
        'रेलिंग नोड को स्थिर और संबद्ध के बीच बदलना (<code>isStatic</code>)',
    'Nothing: a railing <a href="../archicad-addon/#CreateRailings">CreateRailings</a> makes is static; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads <code>isStatic</code> of each node.':
        'कुछ नहीं: <a href="../archicad-addon/#CreateRailings">CreateRailings</a> से बनी रेलिंग स्थिर होती है; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> हर नोड का <code>isStatic</code> पढ़ता है।',
    'Set linkToSettings.newCreationMode of an existing roof or shell':
        'मौजूदा छत या शेल का linkToSettings.newCreationMode तय करना',
    'Set the home story link with linkToSettings.homeStoryDifference in <a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> or <a href="../archicad-addon/#ModifyShells">ModifyShells</a>: newCreationMode only tells Archicad how to read the home story of an element being created. Both answer an error for a newCreationMode Archicad did not keep and put the element back.':
        '<a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> या <a href="../archicad-addon/#ModifyShells">ModifyShells</a> में linkToSettings.homeStoryDifference से होम स्टोरी का लिंक तय करें: newCreationMode केवल Archicad को बताता है कि बनाए जा रहे तत्व की होम स्टोरी कैसे पढ़ी जाए। Archicad जो newCreationMode नहीं रखता, उसके लिए दोनों त्रुटि देते हैं और तत्व को पहले जैसा कर देते हैं।',
    'Move or reshape a curtain wall’s frames, panels or segments one by one, rename their classes, change their flags or library part, or make a segment an arc':
        'किसी curtain wall के frames, panels या segments को एक-एक करके हिलाना या उनका आकार बदलना, उनकी classes का नाम बदलना, उनके flags या library part बदलना, या किसी segment को arc बनाना',
    'Change the curtain wall’s reference line, patterns and classes (<a href="../archicad-addon/#ModifyCurtainWalls">ModifyCurtainWalls</a>, <a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a>), or edit them in Archicad; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them.':
        'curtain wall की reference line, patterns और classes बदलें (<a href="../archicad-addon/#ModifyCurtainWalls">ModifyCurtainWalls</a>, <a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a>) या उन्हें Archicad में edit करें; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> इन्हें पढ़ता है।',

    // Design options
    'Design options': 'Design options',
    'Read which design option, or the Main Model, is the default that new elements go to':
        'पढ़ना कि नए elements डिफ़ॉल्ट रूप से किस design option में, या Main Model में, जाते हैं',
    'Create a temporary element, read its design option with <a href="../archicad-addon/#GetDesignOptionForElements">GetDesignOptionForElements</a>, then move it to the Main Model with <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a> (a null GUID as <code>designOptionId</code>) and delete it with <a href="../archicad-addon/#DeleteElements">DeleteElements</a>; an element in an option that is not shown cannot be deleted. Set the default with <a href="../archicad-addon/#SetDefaultDesignOption">SetDefaultDesignOption</a>.':
        'एक अस्थायी element बनाएँ, <a href="../archicad-addon/#GetDesignOptionForElements">GetDesignOptionForElements</a> से उसका design option पढ़ें, फिर <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a> से उसे Main Model में ले जाएँ (<code>designOptionId</code> के रूप में null GUID) और <a href="../archicad-addon/#DeleteElements">DeleteElements</a> से delete करें; जो option नहीं दिख रहा, उसके element को delete नहीं किया जा सकता। डिफ़ॉल्ट <a href="../archicad-addon/#SetDefaultDesignOption">SetDefaultDesignOption</a> से सेट करें।',
    'Read or change which design options the current window shows, as the eye icons of the Design Options palette do':
        'पढ़ना या बदलना कि current window कौन-से design options दिखाती है, जैसे Design Options palette के eye icons करते हैं',
    'Work with saved views: read and set the combination a View Map view shows with <a href="../archicad-addon/#GetDesignOptionCombinationOfViews">GetDesignOptionCombinationOfViews</a> and <a href="../archicad-addon/#SetDesignOptionCombinationOfViews">SetDesignOptionCombinationOfViews</a>, and the options of a combination with <a href="../archicad-addon/#SetActiveDesignOptionsInCombinations">SetActiveDesignOptionsInCombinations</a>.':
        'Saved views के साथ काम करें: View Map view जो combination दिखाता है, उसे <a href="../archicad-addon/#GetDesignOptionCombinationOfViews">GetDesignOptionCombinationOfViews</a> और <a href="../archicad-addon/#SetDesignOptionCombinationOfViews">SetDesignOptionCombinationOfViews</a> से पढ़ें और सेट करें, और किसी combination के options <a href="../archicad-addon/#SetActiveDesignOptionsInCombinations">SetActiveDesignOptionsInCombinations</a> से।',
    'Duplicate a design option or a design option set, as the duplicate button of the Design Options palette does':
        'किसी design option या design option set को duplicate करना, जैसे Design Options palette का duplicate button करता है',
    'Create the set and its options with <a href="../archicad-addon/#CreateDesignOptionSets">CreateDesignOptionSets</a> and <a href="../archicad-addon/#CreateDesignOptions">CreateDesignOptions</a>. For the elements, list them with <a href="../archicad-addon/#GetElementsOfDesignOptions">GetElementsOfDesignOptions</a>, copy them with <a href="../archicad-addon/#CopyElements">CopyElements</a> and move the copies to the new option with <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a>.':
        'Set और उसके options <a href="../archicad-addon/#CreateDesignOptionSets">CreateDesignOptionSets</a> और <a href="../archicad-addon/#CreateDesignOptions">CreateDesignOptions</a> से बनाएँ। Elements के लिए, उन्हें <a href="../archicad-addon/#GetElementsOfDesignOptions">GetElementsOfDesignOptions</a> से list करें, <a href="../archicad-addon/#CopyElements">CopyElements</a> से copy करें और copies को <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a> से नए option में ले जाएँ।',
    'Lock or colour the passive elements of design options, as the Design Options palette does':
        'Design options के passive elements को lock करना या रंगना, जैसे Design Options palette करता है',

    // Navigator and views
    'Navigator and views': 'Navigator और views',
    'Add an item to a publisher set': 'किसी publisher set में item जोड़ना',
    'Add the items in Archicad\'s Organizer, then publish the set with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.':
        'Archicad के Organizer में items जोड़ें, फिर <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> से set को publish करें।',
    'Rename a publisher set': 'किसी publisher set का नाम बदलना',
    'Rename the set in Archicad\'s Organizer. <a href="../archicad-addon/#GetPublisherSets">GetPublisherSets</a> reads the names, and <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> publishes a set by its name.':
        'Set का नाम Archicad के Organizer में बदलें। <a href="../archicad-addon/#GetPublisherSets">GetPublisherSets</a> नाम पढ़ता है, और <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> किसी set को उसके नाम से publish करता है।',
    'Change, rename or create a stored Model View Options combination':
        'Model View Options का कोई saved combination बदलना, उसका नाम बदलना या नया बनाना',
    'Read the combinations with <a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a>; change the options of the current window with <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a>.':
        'Combinations को <a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a> से पढ़ें; मौजूदा window के options <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a> से बदलें।',
    'Create, change or import a dimension standard (Options &gt; Project Preferences &gt; Dimensions)':
        'Dimension standard बनाना, बदलना या import करना (Options &gt; Project Preferences &gt; Dimensions)',
    'Read the dimension standards with <a href="../archicad-addon/#GetDimensionStandards">GetDimensionStandards</a> (from Archicad 27) and make them in Archicad by hand. A view takes an existing one by name with <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a>.':
        'Dimension standards को <a href="../archicad-addon/#GetDimensionStandards">GetDimensionStandards</a> से पढ़ें (Archicad 27 से) और उन्हें Archicad में हाथ से बनाएँ। कोई view किसी मौजूदा standard को उसके नाम से <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a> के ज़रिए लेता है।',
    'Change the name, ID or settings of one segment of an Interior Elevation of several segments':
        'कई segments वाले Interior Elevation के सिर्फ़ एक segment का नाम, ID या settings बदलना',
    'Change the segment in Archicad\'s Interior Elevation Settings. <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> changes the segment of an Interior Elevation of one segment, and the settings of the Interior Elevation itself.':
        'Segment को Archicad की Interior Elevation Settings में बदलें। <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> एक segment वाले Interior Elevation का segment, और Interior Elevation की अपनी settings बदलता है।',
    'Change the pen, font, size, text size or visibility of an Interior Elevation\'s common marker':
        'किसी इंटीरियर एलिवेशन के कॉमन मार्कर का पेन, फ़ॉन्ट, आकार, टेक्स्ट आकार या दृश्यता बदलना',
    'Set them in Archicad\'s Interior Elevation Settings. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them; <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> refuses a change of them and puts the Interior Elevation back as it was.':
        'इन्हें Archicad में इंटीरियर एलिवेशन सेटिंग्स में सेट करें। <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> इन्हें पढ़ता है; <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> इनका बदलाव अस्वीकार करता है और इंटीरियर एलिवेशन को पहले जैसा कर देता है।',
    'Read or set the floor plan cut plane or the structural analytical model settings saved in a view':
        'किसी view में saved floor plan cut plane या structural analytical model settings पढ़ना या सेट करना',
    'Set them in the view\'s View Settings in Archicad. The project\'s floor plan cut plane can be set with <a href="../archicad-addon/#SetProjectPreferences">SetProjectPreferences</a>.':
        'इन्हें Archicad में view की View Settings में सेट करें। Project का floor plan cut plane <a href="../archicad-addon/#SetProjectPreferences">SetProjectPreferences</a> से सेट किया जा सकता है।',
    'Tell a clone folder of the View Map from a normal folder':
        'View Map के clone folder को सामान्य folder से अलग पहचानना',
    'Read the View Map with <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a>: a clone folder is an item of type <code>UndefinedItem</code> that has a <code>sourceNavigatorItemId</code>, the Project Map folder it clones. Normal folders are <code>FolderItem</code>. Archicad has no flag for it, so this rule comes from what Archicad reports, not from the API.':
        '<a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> से View Map पढ़ें: clone folder वह item है जिसका type <code>UndefinedItem</code> है और जिसमें <code>sourceNavigatorItemId</code> है, यानी Project Map का वह folder जिसे वह clone करता है। सामान्य folders <code>FolderItem</code> होते हैं। Archicad में इसके लिए कोई flag नहीं है, इसलिए यह नियम Archicad जो लौटाता है उससे आता है, API से नहीं।',
    'Change the settings of an existing Layout Book subset (prefix, numbering style, start at, ...)':
        'किसी मौजूदा Layout Book subset की settings बदलना (prefix, numbering style, start at, ...)',
    'Read the subset with <a href="../archicad-addon/#GetLayoutSubsetSettings">GetLayoutSubsetSettings</a>, create a subset with the new settings with <a href="../archicad-addon/#CreateLayoutSubset">CreateLayoutSubset</a> and move the layouts into it with <a href="../archicad-addon/#MoveNavigatorItem">MoveNavigatorItem</a>. The old, empty subset is deleted in Archicad.':
        '<a href="../archicad-addon/#GetLayoutSubsetSettings">GetLayoutSubsetSettings</a> से subset पढ़ें, <a href="../archicad-addon/#CreateLayoutSubset">CreateLayoutSubset</a> से नई settings वाला subset बनाएँ और <a href="../archicad-addon/#MoveNavigatorItem">MoveNavigatorItem</a> से layouts उसमें ले जाएँ। पुराना, खाली subset Archicad में delete किया जाता है।',
    'Make a folder in the Project Map, or move a section, elevation, worksheet or detail into one (Archicad 30)':
        'Project Map में folder बनाना, या उसमें section, elevation, worksheet या detail ले जाना (Archicad 30)',
    'Make the folders and move the viewpoints in Archicad’s Navigator. <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> reads them (type <code>FolderItem</code>), <a href="../archicad-addon/#RenameNavigatorItem">RenameNavigatorItem</a> renames them and <a href="../archicad-addon/#CloneProjectMapItemToViewMap">CloneProjectMapItemToViewMap</a> clones them to the View Map.':
        'Folders Archicad के Navigator में बनाएँ और viewpoints वहीं ले जाएँ। <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> उन्हें पढ़ता है (type <code>FolderItem</code>), <a href="../archicad-addon/#RenameNavigatorItem">RenameNavigatorItem</a> उनका नाम बदलता है और <a href="../archicad-addon/#CloneProjectMapItemToViewMap">CloneProjectMapItemToViewMap</a> उन्हें View Map में clone करता है।',
    'Make a 3D style the current one': 'किसी 3D style को current style बनाना',
    'Give a view the 3D style with <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a> (<code>d3styleName</code>) and open that view with <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> (<code>navigatorItemId</code>, from Archicad 27).':
        '<a href="../archicad-addon/#SetViewSettings">SetViewSettings</a> (<code>d3styleName</code>) से किसी view को वह 3D style दें और <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> (<code>navigatorItemId</code>, Archicad 27 से) से वह view खोलें।',
    'Set the shadow fill, its pens or the uncut surface fill type of the marked distant area of a Section, an Elevation or an Interior Elevation':
        'किसी सेक्शन, एलिवेशन या इंटीरियर एलिवेशन के चिह्नित दूरस्थ क्षेत्र का शैडो फ़िल, उसके पेन या बिना कटी सतहों के फ़िल का प्रकार सेट करना',
    'Set them in the Section, Elevation or Interior Elevation Settings in Archicad. <a href="../archicad-addon/#SetSectionsAndElevationsDetails">SetSectionsAndElevationsDetails</a> and <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> write them, read them back and refuse them, putting the element back as it was.':
        'इन्हें Archicad में सेक्शन, एलिवेशन या इंटीरियर एलिवेशन सेटिंग्स में सेट करें। <a href="../archicad-addon/#SetSectionsAndElevationsDetails">SetSectionsAndElevationsDetails</a> और <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> इन्हें लिखते हैं, वापस पढ़ते हैं और अस्वीकार करते हैं, और एलिमेंट को पहले जैसा कर देते हैं।',
    'Turn a segment of a Section, an Elevation or an Interior Elevation off, or put it in drawing mode':
        'किसी सेक्शन, एलिवेशन या इंटीरियर एलिवेशन के सेगमेंट को बंद करना या ड्रॉइंग मोड में रखना',
    '<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and <a href="../archicad-addon/#GetSectionsAndElevationsDetails">GetSectionsAndElevationsDetails</a> read them (isActive, isInDrawingMode); <a href="../archicad-addon/#SetSectionsAndElevationsDetails">SetSectionsAndElevationsDetails</a> and <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> write them, read them back and refuse them, putting the element back as it was. intendedPlanConnectivity sets a Section or Elevation to a static drawing.':
        '<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> और <a href="../archicad-addon/#GetSectionsAndElevationsDetails">GetSectionsAndElevationsDetails</a> इन्हें पढ़ते हैं (isActive, isInDrawingMode); <a href="../archicad-addon/#SetSectionsAndElevationsDetails">SetSectionsAndElevationsDetails</a> और <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> इन्हें लिखते हैं, वापस पढ़ते हैं और अस्वीकार करते हैं, और एलिमेंट को पहले जैसा कर देते हैं। intendedPlanConnectivity किसी सेक्शन या एलिवेशन को स्थिर ड्रॉइंग बनाता है।',

    // Project and files
    'Project and files': 'Project और files',
    'Undo or redo, as Edit &gt; Undo does': 'Undo या redo, जैसे Edit &gt; Undo करता है',
    'Copy and paste through the clipboard': 'Clipboard से copy और paste',
    'In a project, copy 2D elements to another view with <a href="../archicad-addon/#CopyElementsToDatabase">CopyElementsToDatabase</a>. Between projects, save the elements as a module with <a href="../archicad-addon/#SaveAsModuleFile">SaveAsModuleFile</a>, place it in the other project with <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> and <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a>, and, to keep plain elements, <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>.':
        'एक project के अंदर, 2D elements को <a href="../archicad-addon/#CopyElementsToDatabase">CopyElementsToDatabase</a> से दूसरे view में copy करें। Projects के बीच, elements को <a href="../archicad-addon/#SaveAsModuleFile">SaveAsModuleFile</a> से module के रूप में save करें, उसे <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> और <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a> से दूसरे project में रखें, और साधारण elements रखने के लिए <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a> चलाएँ।',
    'Merge a file into the project, as File &gt; Interoperability &gt; Merge does':
        'किसी file को project में merge करना, जैसे File &gt; Interoperability &gt; Merge करता है',
    'Place the file as a hotlink with <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> and <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a>, then <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>.':
        'File को <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> और <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a> से hotlink के रूप में रखें, फिर <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a> चलाएँ।',
    'Save a copy of a Teamwork (BIMcloud) project as a current-version .pln and keep working in the shared project, or open a shared project from a script':
        'Teamwork (BIMcloud) project की एक copy current version की .pln के रूप में save करना और shared project में काम जारी रखना, या script से shared project खोलना',
    'Back the project up as an archive with <a href="../archicad-addon/#SaveProjectAsArchive">SaveProjectAsArchive</a>, which keeps the shared project open; with <code>includeLibraryParts</code> false the archive leaves out the full library and stays small, and on Archicad 27 it still held every library part placed in the project (151 MB instead of 1049 MB, in about 45 s). Do not use <a href="../archicad-addon/#SaveProject">SaveProject</a> with <code>projectPath</code> in a Teamwork project: the window switches to the new .pln while Archicad still behaves and reports as Teamwork, and the shared project has to be opened again from BIMcloud by hand. Open shared projects in Archicad, with Open/Join Teamwork Project.':
        'Project का backup <a href="../archicad-addon/#SaveProjectAsArchive">SaveProjectAsArchive</a> से archive के रूप में लें, इससे shared project खुला रहता है; <code>includeLibraryParts</code> false होने पर archive में पूरी library नहीं जाती और वह छोटा रहता है, फिर भी Archicad 27 में उसमें project में रखे सभी library parts थे (1049 MB की जगह 151 MB, लगभग 45 s में)। Teamwork project में <code>projectPath</code> के साथ <a href="../archicad-addon/#SaveProject">SaveProject</a> का उपयोग न करें: window नई .pln पर चली जाती है जबकि Archicad Teamwork की तरह ही चलता और report करता रहता है, और shared project को BIMcloud से हाथ से फिर खोलना पड़ता है। Shared projects को Archicad में Open/Join Teamwork Project से खोलें।',
    'Open an archive (.pla) from a script without a dialog': 'Script से बिना dialog के archive (.pla) खोलना',
    'Open the archive with <a href="../archicad-addon/#OpenProject">OpenProject</a> while someone is at Archicad to answer its dialog for the archive\'s library parts (read them from the archive, extract them into a folder, or pick a library).':
        'Archive को <a href="../archicad-addon/#OpenProject">OpenProject</a> से तब खोलें जब कोई Archicad पर हो जो archive के library parts के बारे में उसके dialog का उत्तर दे (उन्हें archive से पढ़ें, किसी folder में extract करें, या कोई library चुनें)।',
    'Delete one offset modifier of a profile': 'Profile का एक offset modifier delete करना',
    'Rebuild the profile with <a href="../archicad-addon/#CreateProfiles">CreateProfiles</a>\' <code>replaceSkins</code> and <code>newSkins</code>, which drops every modifier, then add the ones to keep again with <code>newProfileModifiers</code> (Archicad 27 and later).':
        '<a href="../archicad-addon/#CreateProfiles">CreateProfiles</a> के <code>replaceSkins</code> और <code>newSkins</code> से profile दोबारा बनाएँ, जो हर modifier हटा देता है, फिर जिन्हें रखना है उन्हें <code>newProfileModifiers</code> से फिर जोड़ें (Archicad 27 और बाद में)।',
    'Import an IFC translator from a file into the project, or export one to a file':
        'किसी file से IFC translator को project में import करना, या उसे file में export करना',
    'Keep the office translator in the project template, so new projects have it, and bring it into older projects once with Import… in the IFC Translators dialog. A script can check that a project has it with <a href="../archicad-addon/#GetIFCExportTranslators">GetIFCExportTranslators</a> and export with it by name with <a href="../archicad-addon/#IFCFileOperation">IFCFileOperation</a>.':
        'Office का translator project template में रखें, ताकि नए projects में वह हो, और पुराने projects में उसे एक बार IFC Translators dialog के Import… से लाएँ। Script <a href="../archicad-addon/#GetIFCExportTranslators">GetIFCExportTranslators</a> से जाँच सकती है कि project में वह है, और <a href="../archicad-addon/#IFCFileOperation">IFCFileOperation</a> से उसके नाम से उसी के साथ export कर सकती है।',
    'Read the settings of an IFC translator, such as its type mapping and property mapping, for example to check them as the IFC conformity check of the Missing BIM Data report does':
        'किसी IFC ट्रांसलेटर की सेटिंग्स पढ़ना, जैसे उसकी टाइप मैपिंग और प्रॉपर्टी मैपिंग, उदाहरण के लिए उन्हें वैसे जाँचने के लिए जैसे Missing BIM Data रिपोर्ट की IFC अनुरूपता जाँच करती है',
    'Check what the translator gives the elements instead: their IFC type with <a href="../archicad-addon/#GetIFCTypeOfElements">GetIFCTypeOfElements</a>, and from Archicad 28 the properties and classification references the preview translator maps to them with <a href="../archicad-addon/#GetIFCPropertiesOfElements">GetIFCPropertiesOfElements</a> and <a href="../archicad-addon/#GetIFCClassificationReferencesOfElements">GetIFCClassificationReferencesOfElements</a>. <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> shows whether the properties a mapping needs exist in the project.':
        'इसके बजाय जाँचें कि ट्रांसलेटर एलिमेंट्स को क्या देता है: <a href="../archicad-addon/#GetIFCTypeOfElements">GetIFCTypeOfElements</a> से उनका IFC टाइप, और Archicad 28 से <a href="../archicad-addon/#GetIFCPropertiesOfElements">GetIFCPropertiesOfElements</a> और <a href="../archicad-addon/#GetIFCClassificationReferencesOfElements">GetIFCClassificationReferencesOfElements</a> से वे प्रॉपर्टीज़ और क्लासिफ़िकेशन रेफ़रेंस जो प्रीव्यू ट्रांसलेटर उन्हें मैप करता है। किसी मैपिंग को जिन प्रॉपर्टीज़ की ज़रूरत है वे प्रोजेक्ट में हैं या नहीं, यह <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> दिखाता है।',
    'Find the graphic override rules, Interactive Schedules and SAF translators that refer to a property or classification that no longer exists, as the Missing BIM Data report does':
        'वे ग्राफ़िक ओवरराइड नियम, इंटरैक्टिव शेड्यूल और SAF ट्रांसलेटर ढूँढना जो किसी ऐसी प्रॉपर्टी या क्लासिफ़िकेशन का हवाला देते हैं जो अब मौजूद नहीं है, जैसे Missing BIM Data रिपोर्ट करती है',
    'For graphic override rules (from Archicad 27): read the criterion of each rule with <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> (includeCriterion) and compare the properties and classifications it tests with <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> and <a href="../archicad-addon/#GetAllClassificationSystems">GetAllClassificationSystems</a>. For Interactive Schedules and SAF translators: nothing yet.':
        'ग्राफ़िक ओवरराइड नियमों के लिए (Archicad 27 से): <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> (includeCriterion) से हर नियम की शर्त पढ़ें और वह जिन प्रॉपर्टीज़ और क्लासिफ़िकेशन को जाँचती है उनकी तुलना <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> और <a href="../archicad-addon/#GetAllClassificationSystems">GetAllClassificationSystems</a> से करें। इंटरैक्टिव शेड्यूल और SAF ट्रांसलेटर के लिए: अभी कुछ नहीं।',
    'Export and import, all at once, the settings that the dialogs of Archicad save as XML (properties, classifications, the Layout Book, graphic overrides, Model View Options, IFC and DWG translators), to keep several projects in sync':
        'वे सेटिंग्स जिन्हें Archicad के डायलॉग XML के रूप में सहेजते हैं (प्रॉपर्टीज़, क्लासिफ़िकेशन, लेआउट बुक, ग्राफ़िक ओवरराइड, मॉडल व्यू ऑप्शंस, IFC और DWG ट्रांसलेटर), एक साथ एक्सपोर्ट और इंपोर्ट करना, ताकि कई प्रोजेक्ट एक जैसे रहें',
    'Copy what the API can write, one kind at a time, in one script run against each project: properties and classifications from their XML files with <a href="../archicad-addon/#ImportPropertiesXml">ImportPropertiesXml</a> and <a href="../archicad-addon/#ImportClassificationsXml">ImportClassificationsXml</a>; attributes from another project with <a href="../archicad-addon/#ImportAttributesFromProject">ImportAttributesFromProject</a>; graphic override rules with <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> and <a href="../archicad-addon/#CreateGraphicOverrideRules">CreateGraphicOverrideRules</a>; Project Info with <a href="../archicad-addon/#GetProjectInfoFields">GetProjectInfoFields</a> and <a href="../archicad-addon/#SetProjectInfoField">SetProjectInfoField</a>; Favorites with <a href="../archicad-addon/#ExportFavorites">ExportFavorites</a> and <a href="../archicad-addon/#ImportFavorites">ImportFavorites</a>. The Layout Book, Model View Options and the translators: nothing yet.':
        'API जो लिख सकता है उसे एक-एक प्रकार करके, हर प्रोजेक्ट पर चलने वाली एक स्क्रिप्ट में कॉपी करें: प्रॉपर्टीज़ और क्लासिफ़िकेशन उनकी XML फ़ाइलों से <a href="../archicad-addon/#ImportPropertiesXml">ImportPropertiesXml</a> और <a href="../archicad-addon/#ImportClassificationsXml">ImportClassificationsXml</a> से; एट्रिब्यूट्स किसी दूसरे प्रोजेक्ट से <a href="../archicad-addon/#ImportAttributesFromProject">ImportAttributesFromProject</a> से; ग्राफ़िक ओवरराइड नियम <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> और <a href="../archicad-addon/#CreateGraphicOverrideRules">CreateGraphicOverrideRules</a> से; प्रोजेक्ट इन्फ़ो <a href="../archicad-addon/#GetProjectInfoFields">GetProjectInfoFields</a> और <a href="../archicad-addon/#SetProjectInfoField">SetProjectInfoField</a> से; फ़ेवरिट्स <a href="../archicad-addon/#ExportFavorites">ExportFavorites</a> और <a href="../archicad-addon/#ImportFavorites">ImportFavorites</a> से। लेआउट बुक, मॉडल व्यू ऑप्शंस और ट्रांसलेटर: अभी कुछ नहीं।',
    'Be told cheaply that the model was edited, without reacting to zooming, orbiting or selecting':
        'Zoom, orbit या select पर प्रतिक्रिया दिए बिना, कम खर्च में जानना कि model edit हुआ है',
    'Poll <a href="../archicad-addon/#GetElementChangesSince">GetElementChangesSince</a> with a stamp from <a href="../archicad-addon/#CaptureElementState">CaptureElementState</a>, or have the changes of just the elements you need sent to you with <a href="../archicad-addon/#SetElementNotificationClient">SetElementNotificationClient</a> (<code>elementsToObserve</code>); its <code>notifyOnNewElement</code> reports new elements on a model of any size.':
        '<a href="../archicad-addon/#CaptureElementState">CaptureElementState</a> के stamp के साथ <a href="../archicad-addon/#GetElementChangesSince">GetElementChangesSince</a> को बार-बार चलाएँ, या <a href="../archicad-addon/#SetElementNotificationClient">SetElementNotificationClient</a> (<code>elementsToObserve</code>) से केवल उन elements के बदलाव मँगाएँ जिनकी आपको ज़रूरत है; इसका <code>notifyOnNewElement</code> किसी भी आकार के model पर नए elements बताता है।',

    // Documents and publishing
    'Documents and publishing': 'Documents और publishing',
    'Read the rows of an Interactive Schedule': 'किसी Interactive Schedule की rows पढ़ना',
    'Build the list yourself: find the elements with <a href="../archicad-addon/#GetElementsByType">GetElementsByType</a> and read their values with <a href="../archicad-addon/#GetPropertyValuesOfElements">GetPropertyValuesOfElements</a> or <a href="../archicad-addon/#GetQuantitiesOfElements">GetQuantitiesOfElements</a>. The <a href="../scripts/">built-in scripts</a> Room Finishes Schedule and Material Take-Off build such lists.':
        'सूची ख़ुद बनाएँ: <a href="../archicad-addon/#GetElementsByType">GetElementsByType</a> से elements ढूँढें और उनकी values <a href="../archicad-addon/#GetPropertyValuesOfElements">GetPropertyValuesOfElements</a> या <a href="../archicad-addon/#GetQuantitiesOfElements">GetQuantitiesOfElements</a> से पढ़ें। <a href="../scripts/">Built-in scripts</a> Room Finishes Schedule और Material Take-Off ऐसी सूचियाँ बनाते हैं।',
    'Export an Interactive Schedule': 'किसी Interactive Schedule को export करना',
    'Put the schedule in a publisher set in Archicad once, then publish that set with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.':
        'Archicad में schedule को एक बार किसी publisher set में डालें, फिर उस set को <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> से publish करें।',
    'Choose the output format (PDF, DWG, DXF …) of a publisher set per call':
        'हर call पर publisher set का output format (PDF, DWG, DXF …) चुनना',
    'Make one publisher set per format in Archicad’s Organizer once, then publish the one you need with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>; its answer lists the files written (<code>writtenFiles</code>).':
        'Archicad के Organizer में एक बार हर format के लिए एक publisher set बनाएँ, फिर जिसकी ज़रूरत हो उसे <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> से publish करें; उसका जवाब लिखी गई files की सूची देता है (<code>writtenFiles</code>)।',
    'Create a revision Change without placing a Change Marker, or change the ID or description of an existing Change':
        'Change Marker रखे बिना revision Change बनाना, या किसी मौजूदा Change का ID या description बदलना',
    'Create the Change together with its first marker with <a href="../archicad-addon/#CreateChangeMarkers">CreateChangeMarkers</a> (createChange). To change an existing Change, use Archicad’s Change Manager.':
        '<a href="../archicad-addon/#CreateChangeMarkers">CreateChangeMarkers</a> (createChange) से Change को उसके पहले marker के साथ बनाएँ। किसी मौजूदा Change को बदलने के लिए Archicad का Change Manager इस्तेमाल करें।',
    'Set the custom scheme fields of a revision Change': 'Revision Change के custom scheme fields सेट करना',
    'Fill them in Archicad’s Change Manager; <a href="../archicad-addon/#GetRevisionChanges">GetRevisionChanges</a> reads them back.':
        'इन्हें Archicad के Change Manager में भरें; <a href="../archicad-addon/#GetRevisionChanges">GetRevisionChanges</a> इन्हें वापस पढ़ता है।',
    'Add elements to a revision Change, or remove them from it':
        'Revision Change में elements जोड़ना, या उसमें से हटाना',
    'Add them in Archicad’s Change Manager; <a href="../archicad-addon/#GetRevisionChangesOfElements">GetRevisionChangesOfElements</a> reads which Changes an element belongs to.':
        'इन्हें Archicad के Change Manager में जोड़ें; <a href="../archicad-addon/#GetRevisionChangesOfElements">GetRevisionChangesOfElements</a> पढ़ता है कि कोई element किन Changes से जुड़ा है।',
    'Set the boundary pen of a Detail or Worksheet marker, or give it an Element ID':
        'किसी Detail या Worksheet मार्कर का सीमा पेन सेट करना, या उसे Element ID देना',
    'Set the pen in Archicad’s Detail or Worksheet Settings. <a href="../archicad-addon/#ModifyDetailMarkers">ModifyDetailMarkers</a> sets the marker symbol’s pen (<code>markerPenIndex</code>) and the reference ID (<code>id</code>).':
        'पेन Archicad की Detail या Worksheet Settings में सेट करें। <a href="../archicad-addon/#ModifyDetailMarkers">ModifyDetailMarkers</a> मार्कर प्रतीक का पेन (<code>markerPenIndex</code>) और संदर्भ ID (<code>id</code>) सेट करता है।',
    'Save a picture of a window at a chosen resolution or line weight, so thin dotted and dashed lines stay visible':
        'Window की picture चुने हुए resolution या line weight पर save करना, ताकि पतली dotted और dashed lines दिखती रहें',
    'Zoom in first with <a href="../archicad-addon/#SetZoom">SetZoom</a> or <a href="../archicad-addon/#ZoomToElements">ZoomToElements</a>, or make the Archicad window larger, then save with <a href="../archicad-addon/#SaveCurrentWindowAsImage">SaveCurrentWindowAsImage</a>; for print quality, publish an image or a PDF with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.':
        'पहले <a href="../archicad-addon/#SetZoom">SetZoom</a> या <a href="../archicad-addon/#ZoomToElements">ZoomToElements</a> से zoom in करें, या Archicad window बड़ी करें, फिर <a href="../archicad-addon/#SaveCurrentWindowAsImage">SaveCurrentWindowAsImage</a> से save करें; print quality के लिए <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> से image या PDF publish करें।',
    'Read the Drawing Manager status of a drawing placed on a master layout':
        'master layout पर रखी drawing का Drawing Manager status पढ़ना',
    'Check it in the Drawing Manager of Archicad. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> still reads the source and path of the drawing, and leaves out its <code>status</code>.':
        'इसे Archicad के Drawing Manager में देखें। <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> drawing का source और path फिर भी पढ़ता है, और उसका <code>status</code> छोड़ देता है।',

    // Library parts and GDL
    'Library parts and GDL': 'Library parts और GDL',
    'Run a 2D GDL script given as text, as <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> does with a 3D script':
        'Text के रूप में दी गई 2D GDL script चलाना, जैसे <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> 3D script के साथ करता है',
    'Save the script in a library part with <a href="../archicad-addon/#CreateLibraryParts">CreateLibraryParts</a> (or <a href="../archicad-addon/#SetLibraryPartScripts">SetLibraryPartScripts</a>), then draw its 2D symbol with <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a>.':
        'Script को <a href="../archicad-addon/#CreateLibraryParts">CreateLibraryParts</a> (या <a href="../archicad-addon/#SetLibraryPartScripts">SetLibraryPartScripts</a>) से एक library part में save करें, फिर <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a> से उसका 2D symbol बनाएँ।',
    'Get the error message and the line number when a GDL script fails':
        'GDL script fail होने पर error message और line number पाना',
    'Check whether the script runs with <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> (3D) or <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a> (2D). To see the error, open the library part in Archicad’s GDL editor with <a href="../archicad-addon/#OpenLibraryPartInEditor">OpenLibraryPartInEditor</a> (from Archicad 27).':
        '<a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> (3D) या <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a> (2D) से जाँचें कि script चलती है या नहीं। Error देखने के लिए <a href="../archicad-addon/#OpenLibraryPartInEditor">OpenLibraryPartInEditor</a> से library part को Archicad के GDL editor में खोलें (Archicad 27 से)।',

    // Archicad's interface
    'Archicad\'s interface': 'Archicad का interface',
    'Read the text of the Session Report window': 'Session Report window का text पढ़ना',
    'Open the window for the user with <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> and windowType \'Report\' (from Archicad 26).':
        'User के लिए window को <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> और windowType \'Report\' से खोलें (Archicad 26 से)।',
    'Close a window or tab of Archicad, such as a layout, section or worksheet':
        'Archicad की कोई window या tab बंद करना, जैसे layout, section या worksheet',
    'Close it in Archicad. A script can switch to another window with <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a>; <a href="../archicad-addon/#CloseWindows">CloseWindows</a> says the window cannot be closed.':
        'उसे Archicad में बंद करें। Script <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> से दूसरी window पर जा सकता है; <a href="../archicad-addon/#CloseWindows">CloseWindows</a> बताता है कि window बंद नहीं की जा सकती।',
    'Get the outcome of an Action Center check': 'Action Center check का नतीजा पाना',
    'Run the check with <a href="../archicad-addon/#RunActionCenterChecks">RunActionCenterChecks</a>; Archicad shows the Action Center when it found an issue. For the hotlink check, read the state of each source with <a href="../archicad-addon/#GetHotlinkSourceStatus">GetHotlinkSourceStatus</a> (from Archicad 27).':
        'Check को <a href="../archicad-addon/#RunActionCenterChecks">RunActionCenterChecks</a> से चलाएँ; कोई समस्या मिलने पर Archicad Action Center दिखाता है। Hotlink check के लिए, हर source की स्थिति <a href="../archicad-addon/#GetHotlinkSourceStatus">GetHotlinkSourceStatus</a> से पढ़ें (Archicad 27 से)।',
    'Load a new add-on (.apx or .bundle) while Archicad runs, from an add-on or a script':
        'Archicad चलते समय, किसी add-on या script से नया add-on (.apx या .bundle) load करना',
    'Add it in Archicad\'s Add-On Manager (Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add). An add-on that is already loaded is replaced only after Archicad quits, as the Tapir Installer does when it updates Tapir.':
        'इसे Archicad के Add-On Manager में जोड़ें (Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add)। पहले से load हुआ add-on, Archicad बंद होने के बाद ही बदला जाता है, जैसा Tapir Installer Tapir को update करते समय करता है।',
});
