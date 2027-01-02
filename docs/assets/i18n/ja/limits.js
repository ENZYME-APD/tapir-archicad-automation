/* 日本語: the API limits page (limits/index.html). The Evidence column (headers and function names)
   stays English. See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'What the Archicad API can\'t do | Tapir': 'Archicad API にできないこと | Tapir',
    'What people ask for that Graphisoft\'s Archicad API does not offer, such as undo or the clipboard, each with what to do instead and the DevKit evidence.':
        '求められているのに Graphisoft の Archicad API が提供していないもの（元に戻す、クリップボードなど）を、代わりにできることと DevKit での根拠とともにまとめています。',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / API limits': '<a href="../">Tapir</a> / <a href="../docs/">ドキュメント</a> / API の限界',
    'What the Archicad API <em>can\'t do.</em>': 'Archicad API に<em>できないこと。</em>',
    'Tapir uses the Archicad API that Graphisoft publishes for add-ons, and covers all of it that can be a JSON command. What that API does not offer, Tapir cannot offer either. This page lists what people ask for that is not in it, with what to do instead.':
        'Tapir は Graphisoft がアドオン向けに公開している Archicad API を使い、そのうち JSON コマンドにできるものはすべてカバーしています。その API にないものは、Tapir でも提供できません。このページでは、求められているのに API にないものと、代わりにできることをまとめています。',

    // The list
    'The <em>list.</em>': '<em>一覧。</em>',
    'It is also what Tapir would like the Archicad API to offer, and the list Tapir sends to Graphisoft. Every row was checked in the headers of the Archicad API DevKits of Archicad 25 to 30, the versions Tapir is built for; the Evidence column names the headers and functions.':
        'これは Tapir が Archicad API に望むものでもあり、Tapir が Graphisoft に送る一覧でもあります。各行は、Tapir がビルドされている Archicad 25〜30 の Archicad API DevKit のヘッダーで確認しました。「根拠」列にそのヘッダーと関数を記しています。',
    'What people want': '求められていること',
    'Status': '状況',
    'What to do instead': '代わりにできること',
    'Evidence': '根拠',
    'Issue': 'Issue',
    'Not possible': '不可能',
    'Partly possible': '一部可能',
    'Workaround': '回避策あり',
    'Nothing yet': 'まだなし',
    'Not documented': 'ドキュメントなし',
    'Most Tapir commands change the model in an undo step, so the user can undo them in Archicad; the command reference says which cannot be undone. Save the project with <a href="../archicad-addon/#SaveProject">SaveProject</a> before a script that may need to be taken back.':
        'ほとんどの Tapir コマンドはモデルを 1 つの取り消し単位で変更するので、ユーザーは Archicad で元に戻せます。元に戻せないコマンドはコマンドリファレンスに書かれています。取り消す必要があるかもしれないスクリプトの前に、<a href="../archicad-addon/#SaveProject">SaveProject</a> でプロジェクトを保存してください。',
    'Found something else the Archicad API cannot do? Say so in an issue, with the DevKit headers you checked, and it is added here. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues/new/choose">Open an issue</a>':
        'Archicad API にできないことをほかにも見つけましたか？確認した DevKit のヘッダーを添えて issue で知らせてください。ここに追加します。<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues/new/choose">issue を作成</a>',

    // The rows: written by tools/generate_limits_page.py from docs/limits/rows/. Do not edit below this line.

    // Elements
    'Elements': '要素',
    'Explode an element into its parts, as Edit &gt; Reshape &gt; Explode into Current View does':
        'Edit &gt; Reshape &gt; Explode into Current View のように要素を部品に分解する',
    'Anchor the sill or header of a window or door to the project zero or to a reference level':
        '窓やドアの下端または上端を、プロジェクトゼロまたは参照レベルに固定する',
    'Anchor it to a story with <code>verticalLink</code> <code>SillToStory</code> or <code>HeaderToStory</code> in <a href="../archicad-addon/#ModifyWindows">ModifyWindows</a> or <a href="../archicad-addon/#ModifyDoors">ModifyDoors</a>, and work out the height from the story level (<a href="../archicad-addon/#GetStories">GetStories</a>).':
        '<a href="../archicad-addon/#ModifyWindows">ModifyWindows</a> または <a href="../archicad-addon/#ModifyDoors">ModifyDoors</a> の <code>verticalLink</code> に <code>SillToStory</code> または <code>HeaderToStory</code> を指定してフロアに固定し、高さはフロアのレベル（<a href="../archicad-addon/#GetStories">GetStories</a>）から計算してください。',
    'A camera with a name of its own, or an axonometric camera': '独自の名前を持つカメラ、またはアクソメのカメラ',
    'Name the Camera Set the camera is in. For an axonometric view, set the 3D window with <a href="../archicad-addon/#Set3DProjectionSettings">Set3DProjectionSettings</a>.':
        'カメラが入っている Camera Set に名前を付けてください。アクソメのビューには、<a href="../archicad-addon/#Set3DProjectionSettings">Set3DProjectionSettings</a> で 3D ウィンドウを設定します。',
    'Move a camera, or make it a two-point perspective': 'カメラを移動する、または2点透視にする',
    'Place a new camera where it should be with <a href="../archicad-addon/#CreateCameras">CreateCameras</a> and delete the old one with <a href="../archicad-addon/#DeleteElements">DeleteElements</a>; set the two-point perspective in Archicad’s Camera Settings. <a href="../archicad-addon/#ModifyCameras">ModifyCameras</a> changes the height, view cone, roll angle, sun, pen and wait frames of a camera.':
        '<a href="../archicad-addon/#CreateCameras">CreateCameras</a> で新しいカメラを目的の位置に置き、古いものを <a href="../archicad-addon/#DeleteElements">DeleteElements</a> で削除してください。2点透視は Archicad のカメラ設定で設定します。<a href="../archicad-addon/#ModifyCameras">ModifyCameras</a> はカメラの高さ、視野角、ロール角、太陽、ペン、待機フレームを変更します。',
    'Rename a Camera Set, or make another Camera Set the active one': 'Camera Set の名前を変える、または別の Camera Set をアクティブにする',
    'Rename it and make it active in Archicad. <a href="../archicad-addon/#CreateCameraSets">CreateCameraSets</a> names a new Camera Set and makes it the active one (<code>isActive</code>).':
        'Archicad で名前を変えてアクティブにしてください。<a href="../archicad-addon/#CreateCameraSets">CreateCameraSets</a> は新しい Camera Set に名前を付け、アクティブにします（<code>isActive</code>）。',
    'Remove one direction of a trim between two roofs or shells that trim each other':
        '互いにトリムし合う 2 つの屋根またはシェルの間のトリムを、片方向だけ削除する',
    'Remove the trim with <a href="../archicad-addon/#RemoveElementTrims">RemoveElementTrims</a>, which removes both directions, then trim the other direction again with <a href="../archicad-addon/#TrimElements">TrimElements</a>.':
        '<a href="../archicad-addon/#RemoveElementTrims">RemoveElementTrims</a> でトリムを削除し（両方向が削除されます）、もう一方の方向を <a href="../archicad-addon/#TrimElements">TrimElements</a> で再びトリムしてください。',
    'Switch a mesh\'s cover fill to the fill of its surface material (Vectorial 3D Hatch)':
        'メッシュのカバー塗りつぶしを表面材質の塗りつぶし（ベクトル3Dハッチング）に切り替える',
    'Read it as <code>floorFill.use3DHatching</code> with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and set it in the Mesh Settings dialog.':
        '<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> で <code>floorFill.use3DHatching</code> として読み取り、メッシュ設定ダイアログで設定してください。',
    'Read or set the joint type (Vertical Cut and the others) and the dx offset of a stair structure':
        '階段構造の接合タイプ（Vertical Cut など）と dx オフセットを読み取る、または設定する',
    'Change the baseline of an existing stair (move a flight end, a landing or a winder) and keep its GUID':
        '既存の階段の基準線を変更し（階段の端、踊り場、回り段を移動）、GUID はそのまま保つ',
    'Recreate the stair on the new baseline with <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a>, which keeps its settings, Element ID, classifications, categories, properties and solid element operations, and returns the old and the new GUID. Its labels are lost.':
        '<a href="../archicad-addon/#RecreateStairs">RecreateStairs</a> で新しい基準線上に階段を作り直してください。設定、要素 ID、分類、カテゴリ、プロパティ、ソリッド要素操作は保たれ、古い GUID と新しい GUID が返されます。ラベルは失われます。',
    'Set the left and right boundaries or the walking line of a stair (a custom outline, or a walking line off the middle of the flight)':
        '階段の左右の境界線または歩行線を設定する（独自の輪郭、または階段の中央から外れた歩行線）',
    'Archicad lays them out from the baseline and the flight width: change the baseline with <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a> or the flight width with <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>. The walking line stays in the middle of the flight. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them.':
        'Archicad は基準線と階段幅からこれらを配置します。基準線は <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a> で、階段幅は <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> で変更してください。歩行線は階段の中央に残ります。<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> で読み取れます。',
    'Show the stair numbering or the UP/DOWN text in the reflected ceiling plan display of a stair':
        '階段の天井伏図表示で、番号付けまたは UP/DOWN テキストを表示する',
    'Set them in the stair settings in Archicad. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> answers an error that names the setting Archicad kept and puts the stair back as it was, and <a href="../archicad-addon/#CreateStairs">CreateStairs</a> refuses such a new stair; the break line and the floor plan display are written.':
        'Archicad の階段設定で設定してください。<a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> は Archicad が保持した設定を示すエラーを返し、階段を元の状態に戻します。切断線と平面図表示は書き込まれます。<a href="../archicad-addon/#CreateStairs">CreateStairs</a> はそのような新しい階段を拒否します。',
    'Read or change the GDL parameters of the symbols of a placed stair (grid, break mark, walking line, numbering, UP/DOWN text, description)':
        '配置済みの階段のシンボル(グリッド、切断記号、歩行線、番号付け、UP/DOWN テキスト、説明)の GDL パラメータを読み取る、または変更する',
    'Change them in the stair settings in Archicad. For new stairs, set them in the Stair tool defaults with <a href="../archicad-addon/#SetStairSymbolParametersOfDefaults">SetStairSymbolParametersOfDefaults</a> before <a href="../archicad-addon/#CreateStairs">CreateStairs</a>; <a href="../archicad-addon/#GetStairSymbolParametersOfDefaults">GetStairSymbolParametersOfDefaults</a> reads those defaults.':
        'Archicad の階段設定で変更してください。新しい階段には、<a href="../archicad-addon/#CreateStairs">CreateStairs</a> の前に <a href="../archicad-addon/#SetStairSymbolParametersOfDefaults">SetStairSymbolParametersOfDefaults</a> で階段ツールのデフォルトに設定します。<a href="../archicad-addon/#GetStairSymbolParametersOfDefaults">GetStairSymbolParametersOfDefaults</a> はそのデフォルトを読み取ります。',
    'Turn off the finishes of a stair (finishVisible false)': '階段の仕上げをオフにする（finishVisible false）',
    'Hide the treads and risers of each part with visible false in treads and risers of <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>; the stair keeps finishVisible true. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> with finishVisible false answers an error and puts the stair back as it was, and <a href="../archicad-addon/#CreateStairs">CreateStairs</a> refuses such a new stair.':
        '<a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> の treads と risers で各部分の踏面と蹴上を visible false にして非表示にしてください。階段は finishVisible true のままです。finishVisible false を指定した <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> はエラーを返し、階段を元の状態に戻します。<a href="../archicad-addon/#CreateStairs">CreateStairs</a> はそのような新しい階段を拒否します。',
    'Set the uniform stringers of a stair (uniformLeftRightSideSupports), a connection line pen of its own in a monolithic structure symbol, or the side fill, surface uniform drainings or bottom oversize of a monolithic structure':
        '階段の左右均一の側桁（uniformLeftRightSideSupports）、一体構造シンボルの接続線独自のペン、または一体構造の側面塗りつぶし・表面・均一な排水・下部の余裕寸法を設定する',
    'Archicad sets these itself: it turns uniformLeftRightSideSupports off when one stringer of a flight or landing is changed alone (change both with the same values in structures of <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>), draws the connection line with the connection detail line pen (give connectionDetailLinePen), and takes the side fill and surface of a monolith from its building material and surfaces. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> and <a href="../archicad-addon/#SetElementFields">SetElementFields</a> answer such a value as an error, and <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> puts the stair back as it was.':
        'これらは Archicad 自身が設定します。階段や踊り場の側桁を片方だけ変更すると uniformLeftRightSideSupports をオフにし（<a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> の structures で両方を同じ値で変更してください）、接続線は接続詳細線のペンで描き（connectionDetailLinePen を指定してください）、一体構造の側面塗りつぶしと表面は躯体材料と表面から取ります。<a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> と <a href="../archicad-addon/#SetElementFields">SetElementFields</a> はそのような値にエラーを返し、<a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> は階段を元の状態に戻します。',
    'Read which slab or stair edge a railing is linked to, or link a railing to one':
        '手すりがどのスラブまたは階段のエッジに関連付けられているかを読み取る、または手すりをエッジに関連付ける',
    'Read the slab\'s outline with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and create a static railing along the edge with <a href="../archicad-addon/#CreateRailings">CreateRailings</a>. When the slab changes, delete the railing and create it again.':
        '<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> でスラブの輪郭を読み取り、<a href="../archicad-addon/#CreateRailings">CreateRailings</a> でそのエッジに沿って静的な手すりを作成してください。スラブが変わったら、手すりを削除して作成し直します。',
    'List the hidden top rail of a railing segment with the segment’s other components':
        '手すりセグメントの非表示のトップレールを、セグメントの他の構成要素と一緒に一覧にする',
    'Keep the top rail’s id from <a href="../archicad-addon/#GetSubelementsOfHierarchicalElements">GetSubelementsOfHierarchicalElements</a> before hiding it: <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> still take that id.':
        'トップレールを非表示にする前に、<a href="../archicad-addon/#GetSubelementsOfHierarchicalElements">GetSubelementsOfHierarchicalElements</a> でその id を控えておいてください。<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> と <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> はその id を引き続き受け付けます。',
    'Set the top and bottom offsets of the panels and baluster sets of a railing pattern, its baluster model, the inner post model of a railing’s default segment, or inner posts that do not stretch with their pattern':
        '手すりパターンのパネルと手すり子セットの上下オフセット、その手すり子モデル、手すりのデフォルトセグメントの中間支柱モデル、またはパターンとともに伸縮しない中間支柱を設定する',
    'For the inner post model, change the pattern of segment 0 with <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> (segments[].pattern.innerPost): the default segment’s inner post model follows it. Nothing yet for the others.':
        '中間支柱モデルは、<a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> でセグメント 0 のパターンを変更してください (segments[].pattern.innerPost)。デフォルトセグメントの中間支柱モデルはそれに従います。その他はまだ方法がありません。',
    'Set the direct fillet of a railing node’s rail connection models': '手すりノードのレール接続モデルのダイレクトフィレットを設定する',
    'Nothing yet: <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> sets the other settings of the rail connection models and reports the direct fillet as not kept.':
        'まだ方法はありません。<a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> は接続モデルのほかの設定を行い、ダイレクトフィレットは保持されなかったと報告します。',
    'Set the handrail models of a railing’s default segment, the models of the rails and handrails added to a segment, or show a segment’s default rail or handrail through its model':
        '手すりの既定セグメントのハンドレールモデル、セグメントに追加したレールとハンドレールのモデルを設定する、またはモデルからセグメントの既定のレールやハンドレールを表示する',
    'Change the rails and handrails a segment has with <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> (<code>segments[].rails</code> and <code>handrails</code>), and its default rail and handrail models with <code>railModel</code> and <code>handrailModel</code>.':
        'セグメントのレールとハンドレールは <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a>（<code>segments[].rails</code> と <code>handrails</code>）で、既定のモデルは <code>railModel</code> と <code>handrailModel</code> で変更してください。',
    'Choose the library part of the rail ends or rail connections of a railing node model':
        'ノードモデルのレール端部やレール接続のライブラリ部品を選ぶ',
    'Create the railing from a favorite or from a railing that already uses that library part, with <code>favoriteName</code> or <code>templateElementId</code> of <a href="../archicad-addon/#CreateRailings">CreateRailings</a>.':
        'お気に入り、またはその部品をすでに使っている手すりから、<a href="../archicad-addon/#CreateRailings">CreateRailings</a> の <code>favoriteName</code> か <code>templateElementId</code> で手すりを作成してください。',
    'Give the default segment of a railing on a Right reference line a lateral offset with the sign written':
        '基準線が右の手すりの既定セグメントに、書いた符号のまま横方向オフセットを与える',
    'Write the offset with the opposite sign: Archicad stores it negated on a Right reference line. <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> reports the stored value.':
        'オフセットは逆の符号で書いてください。基準線が右のとき Archicad は符号を反転して保存します。<a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> は保存された値を返します。',
    'Turn off the automatic story visibility of a railing, so the stories it is shown on can be set':
        '手すりのフロア表示の自動設定をオフにして、表示するフロアを指定できるようにする',
    'Set a label’s optimised position, “use text pen as uniform pen” of a symbol label, or a perpendicular text direction':
        'ラベルの最適化された位置、シンボルラベルの「use text pen as uniform pen」、または直交する文字方向を設定する',
    'Set the text direction (parallel, horizontal, vertical or a custom angle) with textWay in <a href="../archicad-addon/#CreateLabels">CreateLabels</a> and <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a>. When the symbol label’s library part has a parameter for the other two, set it with <a href="../archicad-addon/#SetGDLParametersOfElements">SetGDLParametersOfElements</a>; otherwise set them in the Label tool settings or a favorite, and create the labels with favoriteName.':
        '文字方向（平行、水平、垂直、任意の角度）は、<a href="../archicad-addon/#CreateLabels">CreateLabels</a> と <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a> の textWay で設定できます。シンボルラベルのライブラリ部品にほかの 2 つのためのパラメータがあれば、<a href="../archicad-addon/#SetGDLParametersOfElements">SetGDLParametersOfElements</a> で設定してください。なければラベルツールの設定かお気に入りで設定し、favoriteName を指定してラベルを作成してください。',
    'Set the offset of a Symbol label’s symbol, link it to another home story, turn its All Relevant Stories off again, or switch its light on':
        'シンボルラベルのシンボルのオフセットを設定する、別の基準フロアにリンクする、「関連するすべてのフロア」を再びオフにする、またはそのライトをオンにする',
    'Set the symbol’s mirroring, angle, level, size, fixed hotspot, fixed angle and the stories it is shown on with symbolStyle in <a href="../archicad-addon/#CreateLabels">CreateLabels</a> and <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a>, and the offset and the home story in the label’s settings in Archicad. The two commands fail an item that gives them, and ModifyLabels puts the label back as it was.':
        'シンボルの反転、角度、高さ、サイズ、固定ホットスポット、固定角度、表示するフロアは、<a href="../archicad-addon/#CreateLabels">CreateLabels</a> と <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a> の symbolStyle で設定し、オフセットと基準フロアは Archicad のラベル設定で設定します。2つのコマンドはそれらを指定した項目を失敗させ、ModifyLabels はラベルを元の状態に戻します。',
    'Set the Floor Plan Display, Show Projection, uncut and overhead lines or the cut line type of a mesh':
        'メッシュの Floor Plan Display、Show Projection、切断されない線と上方の線、または切断線の線種を設定する',
    'Read or set the floor plan symbol of a railing: its break mark, which symbol components it shows, their 2D attributes and the symbol overrides':
        '手すりの平面図シンボルを読み取る、または設定する：切断線、表示するシンボル構成要素、その2D属性、シンボルの上書き',
    'Give a curtain wall panel class whose panels are library part objects an outer, inner or edge surface':
        'パネルがライブラリ部品オブジェクトであるカーテンウォールのパネルクラスに、外側・内側・エッジの表面を設定する',
    'Set the surfaces in the curtain wall panel settings in Archicad. <a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a> answers an error that names the surface Archicad did not keep and puts the curtain wall back as it was; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> tells such a class by its <code>hasLibraryPart</code>.':
        'Archicad のカーテンウォールのパネル設定で表面を設定してください。<a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a> は Archicad が保持しなかった表面を示すエラーを返し、カーテンウォールを元の状態に戻します。<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> はそのようなクラスを <code>hasLibraryPart</code> で示します。',
    'Make a curtain wall panel class whose panels are generic panels, without a library part':
        'ライブラリ部品を使わない汎用パネルのカーテンウォールパネルクラスを作る',
    'Keep the library part the panel classes of a new curtain wall have: it is Archicad\'s plain panel. <a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a> sets its thickness, or gives the class another library part; for a Generic class it answers an error and puts the curtain wall back as it was.':
        '新しいカーテンウォールのパネルクラスが持つライブラリ部品をそのまま使います。これが Archicad の単純なパネルです。<a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a> で厚さを設定したり、クラスに別のライブラリ部品を割り当てたりできます。Generic のクラスにはエラーを返し、カーテンウォールを元に戻します。',
    'Create a radial dimension of an arc, a circle, a curved wall or a curved slab edge':
        '円弧、円、曲面壁、またはスラブの曲線エッジに半径寸法を作成する',
    'Place the radial dimension in Archicad and read it with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a>, which returns how Archicad stored it. Those readings are what a create command needs.':
        'Archicad で半径寸法を配置し、<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> で読み取ってください。Archicad がどのように保存したかが返されます。作成コマンドに必要なのは、この読み取った値です。',
    'Move a window or door into another wall': '窓またはドアを別の壁に移動する',
    'Delete it and create it in the other wall with <a href="../archicad-addon/#CreateWindows">CreateWindows</a> or <a href="../archicad-addon/#CreateDoors">CreateDoors</a>; a favorite (<code>favoriteName</code>) gives it the same settings.':
        '削除してから、<a href="../archicad-addon/#CreateWindows">CreateWindows</a> または <a href="../archicad-addon/#CreateDoors">CreateDoors</a> で別の壁に作成し直してください。お気に入り（<code>favoriteName</code>）で同じ設定にできます。',
    'Turn a straight or trapezoid wall into a polygonal one, or back': '直線または台形の壁を多角形の壁に変える、またはその逆',
    'Create the new wall with <a href="../archicad-addon/#CreateWalls">CreateWalls</a> (<code>geometryType</code> <code>Polygonal</code> and <code>polygonOutline</code>) and delete the old one with <a href="../archicad-addon/#DeleteElements">DeleteElements</a>. <a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> changes the outline of a wall that is already polygonal.':
        '<a href="../archicad-addon/#CreateWalls">CreateWalls</a>（<code>geometryType</code> <code>Polygonal</code> と <code>polygonOutline</code>）で新しい壁を作成し、古い壁を <a href="../archicad-addon/#DeleteElements">DeleteElements</a> で削除します。すでに多角形の壁の輪郭は <a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> で変更できます。',
    'Move a skylight onto another roof or shell': '天窓を別の屋根またはシェルに移動する',
    'Delete it and create it on the other roof or shell with <a href="../archicad-addon/#CreateSkylights">CreateSkylights</a>.':
        '削除してから、<a href="../archicad-addon/#CreateSkylights">CreateSkylights</a> で別の屋根またはシェルに作成し直してください。',
    'Turn an automatic zone into a manual one': '自動ゾーンを手動ゾーンに変える',
    'Delete the zone and create it again as a manual zone, from its polygon, with <a href="../archicad-addon/#CreateZones">CreateZones</a>.':
        'ゾーンを削除し、<a href="../archicad-addon/#CreateZones">CreateZones</a> でそのポリゴンから手動ゾーンとして作成し直してください。',
    'Test whether an automatic zone would find a closed boundary at a point, without placing one':
        'ゾーンを配置せずに、ある点で自動ゾーンが閉じた境界を見つけられるかを調べる',
    'Place the zone with <a href="../archicad-addon/#CreateZones">CreateZones</a> (<code>geometry.referencePosition</code>), see whether Archicad accepts it, and delete it again. A script can estimate gaps beforehand from the walls and columns of <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and their <code>zoneRel</code>, but that is its own guess, not Archicad\'s answer.':
        '<a href="../archicad-addon/#CreateZones">CreateZones</a>（<code>geometry.referencePosition</code>）でゾーンを配置し、Archicad が受け付けるかを確認してから削除します。スクリプトは <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> の壁と柱、およびその <code>zoneRel</code> から隙間を事前に推定できますが、それはスクリプト自身の推測であり、Archicad の答えではありません。',
    'Change the height of a slanted curtain wall': '傾斜したカーテンウォールの高さを変更する',
    'Create it again with <a href="../archicad-addon/#CreateCurtainWalls">CreateCurtainWalls</a>, with its <code>angle</code> and the new <code>height</code>.':
        '<a href="../archicad-addon/#CreateCurtainWalls">CreateCurtainWalls</a> で、<code>angle</code> と新しい <code>height</code> を指定して作成し直してください。',
    'Change the surface of a curtain wall’s corner frames, or flip its default junction and accessory':
        'カーテンウォールのコーナーフレームの表面を変更する、または既定のジャンクションとアクセサリを反転する',
    'The surface is kept when the corner frames’ library part has one of its own: give them such a frame part first (<code>cornerFrameClass.libraryPart</code> of <a href="../archicad-addon/#ModifyCurtainWalls">ModifyCurtainWalls</a>), then <code>cornerFrame.surfaceId</code>. Flip the junction and accessory in the curtain wall’s settings in Archicad.':
        'コーナーフレームのライブラリ部品が独自の表面を持つ場合、表面は保持されます。まずそのようなフレーム部品を指定し（<a href="../archicad-addon/#ModifyCurtainWalls">ModifyCurtainWalls</a> の <code>cornerFrameClass.libraryPart</code>）、次に <code>cornerFrame.surfaceId</code> を指定してください。ジャンクションとアクセサリの反転は Archicad のカーテンウォール設定で行ってください。',
    'Change where a curtain wall’s boundary frames sit or how its junctions are placed':
        'カーテンウォールの境界フレームの位置やジャンクションの配置方法を変更する',
    'Change them in the curtain wall’s settings in Archicad; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them.':
        'Archicad のカーテンウォールの設定で変更してください。<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> で読み取れます。',
    'Move the lines or the arc of an angle dimension': '角度寸法の線または円弧を移動する',
    'Delete it and create it again with <a href="../archicad-addon/#CreateAngleDimensions">CreateAngleDimensions</a>.':
        '削除してから、<a href="../archicad-addon/#CreateAngleDimensions">CreateAngleDimensions</a> で作成し直してください。',
    'Change the Static dimension checkbox or the layered element options (total, core, reference line) of a linear dimension':
        '直線寸法の「静的寸法」チェックボックスまたは複層要素のオプション（全体、コア、基準線）を変更する',
    'For a static dimension, give coordinates as its witness points in <a href="../archicad-addon/#CreateAssociativeDimensions">CreateAssociativeDimensions</a>; for an associative one, give elements. Change the layered element options in Archicad, in the Dimension Settings of the selected dimensions.':
        '静的寸法にするには、<a href="../archicad-addon/#CreateAssociativeDimensions">CreateAssociativeDimensions</a> で寸法点に座標を指定し、関連付け寸法にするには要素を指定してください。複層要素のオプションは、Archicad で選択した寸法の寸法設定で変更してください。',
    'Give the texts of a level or radial dimension a leader line': 'レベル寸法または半径寸法のテキストに引出線を付ける',
    'Read the text height, text pen and font of a Dimension favorite': '寸法のお気に入りの文字の高さ、ペン、フォントを読み取る',
    'Place a dimension with the favorite in Archicad and read its text settings with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a>. <a href="../archicad-addon/#GetFavoriteSettings">GetFavoriteSettings</a> returns the favorite\'s line pen, marker and text placement.':
        'Archicad でお気に入りを使って寸法を配置し、その文字設定を <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> で読み取ってください。<a href="../archicad-addon/#GetFavoriteSettings">GetFavoriteSettings</a> はお気に入りの線のペン、マーカー、文字の配置を返します。',
    'Set the position or the offset of a stair\'s walking line': '階段の歩行線の位置またはオフセットを設定する',
    'Read or set how a grid element is shown in sections, elevations and interior elevations: its vertical extent and its markers at the top and bottom':
        '断面図、立面図、展開図でのグリッド要素の表示を読み取る、または設定する：鉛直方向の範囲と上端・下端のマーカー',
    'Select the grid elements in Archicad and set it for all of them at once in their settings dialog.':
        'Archicad でグリッド要素を選択し、その設定ダイアログですべてに一度に設定してください。',
    'Set the hole defaults of a beam: the shape, contour, size and level its new holes start from':
        '梁の開口の既定値を設定する：新しい開口の形状、輪郭、サイズ、高さ',
    'Place the holes themselves with holes in <a href="../archicad-addon/#CreateBeams">CreateBeams</a> and <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a>, each with its own shape, size and contour. The two commands fail an item with holeDefaults and name the fields; ModifyBeams puts the beam back.':
        '<a href="../archicad-addon/#CreateBeams">CreateBeams</a> と <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a> の holes で開口そのものを配置してください。開口ごとに形状、サイズ、輪郭を指定できます。両コマンドは holeDefaults を含む項目を失敗とし、そのフィールドを示します。ModifyBeams は梁を元に戻します。',
    'Set the default edge type of a shell, or turn the profile of an extruded shell in its plane':
        'シェルの既定のエッジタイプを設定する、または押し出しシェルのプロファイルをその平面内で回転する',
    'Set them in the Shell Settings in Archicad. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads both (defaultEdgeType, shapeDirection); <a href="../archicad-addon/#CreateShells">CreateShells</a> and <a href="../archicad-addon/#ModifyShells">ModifyShells</a> fail an item that gives them and name the fields; ModifyShells puts the shell back.':
        'Archicad のシェル設定で設定してください。<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> は両方（defaultEdgeType、shapeDirection）を読み取ります。<a href="../archicad-addon/#CreateShells">CreateShells</a> と <a href="../archicad-addon/#ModifyShells">ModifyShells</a> はそれらを指定した項目を失敗とし、フィールドを示します。ModifyShells はシェルを元に戻します。',
    'Set the contour line weight of a hatch': 'ハッチングの輪郭線の太さを設定する',
    'Give the contour a pen with the weight you need with contourPenIndex in <a href="../archicad-addon/#CreateHatches">CreateHatches</a> or <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a>. Both fail an item with contourPenWeight and name it; ModifyHatches puts the hatch back.':
        '<a href="../archicad-addon/#CreateHatches">CreateHatches</a> または <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a> の contourPenIndex で、必要な太さのペンを輪郭に指定してください。両方とも contourPenWeight を含む項目を失敗とし、それを示します。ModifyHatches はハッチングを元に戻します。',
    'Make the treads of a stair custom, or give them a custom vertical offset': '階段の踏板をカスタムにする、または独自の垂直オフセットを与える',
    'Edit the treads in Archicad. The offset of the treads (offset in treads) and their library part (libraryPartGuid) are set with <a href="../archicad-addon/#CreateStairs">CreateStairs</a> and <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>; the two commands fail an item with isCustom or zOffset in treads and name the fields; ModifyStairs puts the stair back.':
        'Archicad で踏板を編集してください。踏板のオフセット（treads の offset）とそのライブラリパーツ（libraryPartGuid）は <a href="../archicad-addon/#CreateStairs">CreateStairs</a> と <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> で設定できます。両コマンドは treads に isCustom または zOffset を含む項目を失敗とし、フィールドを示します。ModifyStairs は階段を元に戻します。',
    'Read the voltage drop of an electrical circuit in volts or percent': '電気回路の電圧降下をボルトまたはパーセントで読む',
    'Work it out yourself from the circuit\'s <code>demandLoad</code>, <code>voltage</code> and <code>estimatedCableLength</code> in <a href="../archicad-addon/#GetElectricalCircuits">GetElectricalCircuits</a> and the <code>crossSectionalArea</code> of its wiring type in <a href="../archicad-addon/#GetElectricalProjectSettings">GetElectricalProjectSettings</a>; for one phase about 2 × length × current (<code>demandLoad</code> / <code>voltage</code>) × 0.0175 / area volts for copper. The <code>voltageDrop</code> Archicad gives is not one.':
        '<a href="../archicad-addon/#GetElectricalCircuits">GetElectricalCircuits</a> の回路の <code>demandLoad</code>、<code>voltage</code>、<code>estimatedCableLength</code> と、<a href="../archicad-addon/#GetElectricalProjectSettings">GetElectricalProjectSettings</a> の配線タイプの <code>crossSectionalArea</code> から自分で計算します。単相・銅線ならおよそ 2 × 長さ × 電流 (<code>demandLoad</code> / <code>voltage</code>) × 0.0175 / 断面積 ボルトです。Archicad が返す <code>voltageDrop</code> は電圧降下ではありません。',
    'Give a line, arc, circle, spline or polyline a pen weight of its own, overriding the weight of its pen':
        '線、円弧、円、スプライン、ポリラインに、ペンの太さに代わる独自のペンの太さを付ける',
    'Give it a pen that has the weight wanted, with <code>linePenIndex</code> of <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> or of the commands that create it; the weight of each pen is set in the project’s pen set. <a href="../archicad-addon/#CreatePolylines">CreatePolylines</a> fails a polyline given a <code>penWeightMm</code> Archicad does not keep.':
        '<a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> または作成コマンドの <code>linePenIndex</code> で、目的の太さのペンを付けてください。各ペンの太さはプロジェクトのペンセットで設定します。<a href="../archicad-addon/#CreatePolylines">CreatePolylines</a> は、Archicad が保持しない <code>penWeightMm</code> を指定したポリラインを失敗にします。',
    'Arrowheads on a circle': '円に矢印を付ける',
    'Draw an arc with <a href="../archicad-addon/#CreateArcs">CreateArcs</a>, or a polyline, with the arrowheads: a circle has no ends. <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> answers an error for a circle given <code>startArrow</code>, <code>endArrow</code> or <code>linkedArrowAttributes</code> that Archicad did not keep, and puts the circle back.':
        '矢印付きの円弧を <a href="../archicad-addon/#CreateArcs">CreateArcs</a> で、またはポリラインで描いてください。円には端がありません。<a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> は、Archicad が保持しなかった <code>startArrow</code>, <code>endArrow</code> または <code>linkedArrowAttributes</code> を指定した円にエラーを返し、円を元に戻します。',
    'Change a placed railing pattern, post or baluster on its own: its library part, frame, distribution or position':
        '配置済みの手すりのパターン、支柱、手すり子を単独で変更する: ライブラリパーツ、フレーム、配分、位置',
    'Change the model Archicad makes them from with <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a>: <code>segments[].pattern</code> (or <code>defaultSegment.pattern</code>) for the patterns and balusters of a segment, <code>nodes[].post</code> for the posts of a node.':
        'Archicad が生成元とするモデルを <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> で変更します: セグメントのパターンと手すり子は <code>segments[].pattern</code> (または <code>defaultSegment.pattern</code>)、ノードの支柱は <code>nodes[].post</code>。',
    'Distort the cover fill of a roof or shell, or set the inner radius of a radial one':
        '屋根またはシェルの表面塗りつぶしを変形する、または放射状の内側半径を設定する',
    'Set the orientation type and the other cover fill settings with floorFill in <a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> or <a href="../archicad-addon/#ModifyShells">ModifyShells</a>, which answer an error naming <code>matrix00</code>–<code>matrix11</code> or <code>innerRadius</code> when Archicad did not keep them, with the rest of the item written, and distort the fill in Archicad.':
        '<a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> または <a href="../archicad-addon/#ModifyShells">ModifyShells</a> の floorFill で方向タイプとその他の表面塗りつぶし設定を指定してください。Archicad が保持しなかった場合は <code>matrix00</code>&ndash;<code>matrix11</code> または <code>innerRadius</code> を名指しするエラーを返し、指定された他の設定は書き込みます。変形は Archicad で行ってください。',
    'Set the text layer, the default text, the leader line points or the 3D placement of a dimension, or its measured value':
        '寸法のテキストのレイヤー、既定テキスト、引出線の点、3D配置、または測定値を設定する',
    'The text of a dimension is on the dimension\'s layer: move the dimension to another layer with <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> (layerIndex). Write a witness point\'s own text with the dimension commands, and a leader line where Archicad has one (linear and angle dimensions). <a href="../archicad-addon/#SetElementFields">SetElementFields</a> answers an error naming each of these fields, and the dimension reads back as it was.':
        '寸法のテキストは寸法のレイヤーにあります。寸法を別のレイヤーに移動してください（SetDetailsOfElementsのlayerIndex）。測定点の独自テキストは寸法コマンドで、引出線はArchicadが持つ場所（直線寸法と角度寸法）で書き込みます。<a href="../archicad-addon/#SetElementFields">SetElementFields</a>はこれらの各フィールドを名指すエラーを返し、寸法は元のままです。',
    'Hide the arrowhead of the leader line of a dimension text or a label in Archicad 29':
        'Archicad 29 で寸法テキストまたはラベルの引出線の矢印を非表示にする',
    'Switch the arrowhead off in the settings dialog in Archicad, or make it small with <code>arrowSize</code> of <a href="../archicad-addon/#ModifyAngleDimensions">ModifyAngleDimensions</a> or <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a>. Both fail an item that gives <code>arrowVisible</code> <code>false</code> and Archicad does not keep it, naming it.':
        'Archicad の設定ダイアログで矢印をオフにするか、<a href="../archicad-addon/#ModifyAngleDimensions">ModifyAngleDimensions</a> または <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a> の <code>arrowSize</code> で小さくしてください。Archicad が <code>arrowVisible</code> の <code>false</code> を保持しない場合、どちらもその名前を示して項目を失敗させます。',
    'Set the GDL parameters of a railing\'s posts, for example after changing their library part':
        '手すりの支柱の GDL パラメータを設定する（ライブラリパーツを変更した後など）',
    'Set the posts up in Archicad in one railing or a Railing favorite, and create the railings from it with <a href="../archicad-addon/#CreateRailings">CreateRailings</a> (<code>favoriteName</code> or <code>templateElementId</code>). <a href="../archicad-addon/#GetGDLParametersOfElements">GetGDLParametersOfElements</a> reads the parameters of the placed posts.':
        'Archicad で 1 つの手すり、または手すりのお気に入りに支柱を設定し、そこから <a href="../archicad-addon/#CreateRailings">CreateRailings</a>（<code>favoriteName</code> または <code>templateElementId</code>）で手すりを作成します。<a href="../archicad-addon/#GetGDLParametersOfElements">GetGDLParametersOfElements</a> は配置済みの支柱のパラメータを読み取ります。',
    'Give one edge of a shell its own surface': 'シェルの1つのエッジに独自の表面を付ける',
    'Set the side surface of the whole shell with sideMaterial in <a href="../archicad-addon/#ModifyShells">ModifyShells</a>. <a href="../archicad-addon/#ModifyShells">ModifyShells</a> answers an error for edgeMaterials that Archicad did not keep, with the rest of the item written.':
        'シェル全体の側面の表面は <a href="../archicad-addon/#ModifyShells">ModifyShells</a> の sideMaterial で指定してください。Archicad が保持しなかった edgeMaterials には <a href="../archicad-addon/#ModifyShells">ModifyShells</a> がエラーを返し、指定された他の設定は書き込みます。',
    'Switch a railing node between static and associative (<code>isStatic</code>)':
        '手すりのノードを静的と関連付けの間で切り替える (<code>isStatic</code>)',
    'Nothing: a railing <a href="../archicad-addon/#CreateRailings">CreateRailings</a> makes is static; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads <code>isStatic</code> of each node.':
        'なし: <a href="../archicad-addon/#CreateRailings">CreateRailings</a> で作成した手すりは静的です。<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> は各ノードの <code>isStatic</code> を読み取ります。',
    'In Archicad 26, change one node or segment of a placed railing (its post offset, visible post count, rail end and rail connection models, height or offsets)':
        'Archicad 26 で、配置済みの手すりの1つのノードまたはセグメントを変更する (支柱オフセット、表示する支柱の数、レール端部とレール接続のモデル、高さやオフセット)',
    'Change it by hand in the settings of the railing in Archicad 26, or use Archicad 28 or later, which keeps it. <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> says when Archicad 26 kept nothing and leaves the railing as it was.':
        'Archicad 26 では手すりの設定で手動で変更するか、値を保持する Archicad 28 以降を使います。<a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> は Archicad 26 が何も保持しなかったときにそれを伝え、手すりを元のままにします。',
    'Set linkToSettings.newCreationMode of an existing roof or shell':
        '既存の屋根またはシェルの linkToSettings.newCreationMode を設定する',
    'Set the home story link with linkToSettings.homeStoryDifference in <a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> or <a href="../archicad-addon/#ModifyShells">ModifyShells</a>: newCreationMode only tells Archicad how to read the home story of an element being created. Both answer an error for a newCreationMode Archicad did not keep, with the rest of the item written.':
        'ホームストーリーへのリンクは <a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> または <a href="../archicad-addon/#ModifyShells">ModifyShells</a> の linkToSettings.homeStoryDifference で指定してください。newCreationMode は作成中の要素のホームストーリーの読み方を Archicad に伝えるだけです。Archicad が保持しなかった newCreationMode には両方ともエラーを返し、指定された他の設定は書き込みます。',
    'Set a camera\'s Bezier direction in its path, or make it the active camera of the path':
        'パス内のカメラのベジェ方向を設定する、またはそれをパスのアクティブなカメラにする',
    'Archicad computes the Bezier direction from the cameras of the path: place the cameras with <a href="../archicad-addon/#CreateCameras">CreateCameras</a>, and <a href="../archicad-addon/#GetCameras">GetCameras</a> reads it. <a href="../archicad-addon/#SetElementFields">SetElementFields</a> answers an error naming each of these fields, and the camera reads back as it was.':
        'Archicadはベジェ方向をパスのカメラから計算します。<a href="../archicad-addon/#CreateCameras">CreateCameras</a>でカメラを配置し、<a href="../archicad-addon/#GetCameras">GetCameras</a>で読み取ります。<a href="../archicad-addon/#SetElementFields">SetElementFields</a>はこれらの各フィールドを名指すエラーを返し、カメラは元のままです。',
    'Change the creation mode of the home story link (linkToSettings.newCreationMode) of a placed beam, column, mesh or zone':
        '配置済みの梁、柱、メッシュ、ゾーンのホームストーリーリンクの作成モード（linkToSettings.newCreationMode）を変更する',
    'It is an instruction for creating an element. Set the home story with <code>linkToSettings.homeStoryDifference</code> in <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a>, <a href="../archicad-addon/#ModifyColumns">ModifyColumns</a>, <a href="../archicad-addon/#ModifyMeshes">ModifyMeshes</a> or <a href="../archicad-addon/#ModifyZones">ModifyZones</a>, which Archicad keeps. These commands fail an item that gives <code>newCreationMode</code>, naming it, and put the element back.':
        'これは要素作成時の指示です。ホームストーリーは <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a>、<a href="../archicad-addon/#ModifyColumns">ModifyColumns</a>、<a href="../archicad-addon/#ModifyMeshes">ModifyMeshes</a>、<a href="../archicad-addon/#ModifyZones">ModifyZones</a> の <code>linkToSettings.homeStoryDifference</code> で設定してください（Archicad はこれを保持します）。これらのコマンドは <code>newCreationMode</code> を指定した項目をその名前を示して失敗させ、要素を元に戻します。',
    'Always show the reference axis of a beam on the floor plan, whatever the Model View Options say':
        'Model View Options に関係なく、平面図に梁の基準軸を常に表示する',
    'Show the axis through the Model View Options, and hide it on single beams with <code>showReferenceAxis</code> <code>HideAlways</code> of <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a>. <code>ShowAlways</code> fails, naming the setting.':
        '軸は Model View Options で表示し、個々の梁では <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a> の <code>showReferenceAxis</code> の <code>HideAlways</code> で非表示にしてください。<code>ShowAlways</code> は設定名を示して失敗します。',
    'Set the junction order (sequence) of a beam': '梁の接合順序（sequence）を設定する',
    'Archicad numbers it itself. <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a> fails an item that gives <code>junctionSequence</code>, naming it, and puts the beam back; set the junction priority of the beams\' building materials instead.':
        'Archicad が自動で番号を付けます。<a href="../archicad-addon/#ModifyBeams">ModifyBeams</a> は <code>junctionSequence</code> を指定した項目をその名前を示して失敗させ、梁を元に戻します。代わりにビルディングマテリアルの交差優先度を設定してください。',
    'Set the connection priority (wallConnPriority) of a wall': '壁の接続優先度（wallConnPriority）を設定する',
    'Set the intersection priority of the wall\'s building material or composite, or <code>useCompositePriority</code> in <a href="../archicad-addon/#ModifyWalls">ModifyWalls</a>. <a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> fails an item that gives <code>connectionPriority</code>, naming it, and puts the wall back.':
        '壁のビルディングマテリアルや複合構造の交差優先度、または <a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> の <code>useCompositePriority</code> を設定してください。<a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> は <code>connectionPriority</code> を指定した項目をその名前を示して失敗させ、壁を元に戻します。',
    'Let a skylight inherit the gables of its roof (wallCutUsing)': '天窓に屋根の切妻を継承させる（wallCutUsing）',
    'Not possible through the API: <a href="../archicad-addon/#ModifySkylights">ModifySkylights</a> fails an item that changes <code>wallCutUsing</code>, naming it, and puts the skylight back. Windows and doors take it in <a href="../archicad-addon/#ModifyWindows">ModifyWindows</a> and <a href="../archicad-addon/#ModifyDoors">ModifyDoors</a>.':
        'API では不可能です：<a href="../archicad-addon/#ModifySkylights">ModifySkylights</a> は <code>wallCutUsing</code> を変更する項目をその名前を示して失敗させ、天窓を元に戻します。窓とドアは <a href="../archicad-addon/#ModifyWindows">ModifyWindows</a> と <a href="../archicad-addon/#ModifyDoors">ModifyDoors</a> で受け付けます。',
    'Add a marker to a skylight that is already placed without one': 'マーカーなしで配置済みの天窓にマーカーを追加する',
    'Create the skylight with its marker: <code>markerLibraryPartName</code> or <code>favoriteName</code> of <a href="../archicad-addon/#CreateSkylights">CreateSkylights</a>. A marker that is there can be changed with <a href="../archicad-addon/#SetMarkerLibraryPartOfElements">SetMarkerLibraryPartOfElements</a> and <a href="../archicad-addon/#SetMarkerParametersOfElements">SetMarkerParametersOfElements</a>.':
        '天窓を最初からマーカー付きで作成します：<a href="../archicad-addon/#CreateSkylights">CreateSkylights</a> の <code>markerLibraryPartName</code> または <code>favoriteName</code>。既存のマーカーは <a href="../archicad-addon/#SetMarkerLibraryPartOfElements">SetMarkerLibraryPartOfElements</a> と <a href="../archicad-addon/#SetMarkerParametersOfElements">SetMarkerParametersOfElements</a> で変更できます。',
    'Set the distortion (matrix) or the inner radius of the cover fill orientation of a slab':
        'スラブのカバー塗りつぶしの方向の変形（マトリクス）や内半径を設定する',
    'Set the orientation type with <code>floorFill.orientation.type</code> in <a href="../archicad-addon/#ModifySlabs">ModifySlabs</a>, and the distortion in Archicad. <a href="../archicad-addon/#ModifySlabs">ModifySlabs</a> fails an item that gives a matrix, an origin or an inner radius Archicad does not keep, naming them, and puts the slab back.':
        '方向のタイプは <a href="../archicad-addon/#ModifySlabs">ModifySlabs</a> の <code>floorFill.orientation.type</code> で、変形は Archicad で設定してください。<a href="../archicad-addon/#ModifySlabs">ModifySlabs</a> は Archicad が保持しないマトリクス、原点、内半径を指定した項目をそれらの名前を示して失敗させ、スラブを元に戻します。',
    'Give the fill of a hatch or the cover fill of a morph a circular distortion (inner radius)':
        '塗りつぶしやモーフのカバー塗りつぶしに円形の変形（内半径）を与える',
    'Set the circular distortion in Archicad. <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a> and <a href="../archicad-addon/#ModifyMorphs">ModifyMorphs</a> write the rest of the orientation (type, origin, matrix) and fail an item that gives <code>innerRadius</code>, naming it, and put the element back.':
        '円形の変形は Archicad で設定してください。<a href="../archicad-addon/#ModifyHatches">ModifyHatches</a> と <a href="../archicad-addon/#ModifyMorphs">ModifyMorphs</a> は方向の他の部分（タイプ、原点、マトリクス）を書き込み、<code>innerRadius</code> を指定した項目をその名前を示して失敗させ、要素を元に戻します。',
    'Set the leader line points, the text or the layer of the area text of a hatch':
        '塗りつぶしの面積テキストの引出線の点、テキスト、レイヤーを設定する',
    'Archicad writes the area itself and keeps the area text on the hatch\'s layer. Show it, its pen, size and leader line with <code>showArea</code>, <code>areaTextPen</code>, <code>areaTextSize</code> and <code>areaTextLeaderLine</code> in <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a>, and move the text in Archicad. <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a> fails an item that gives <code>areaTextLeaderPoints</code>, <code>areaTextContent</code> or <code>areaTextLayerId</code>, naming them, and puts the hatch back.':
        'Archicad は面積を自動で書き込み、面積テキストを塗りつぶしのレイヤーに置きます。表示、ペン、サイズ、引出線は <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a> の <code>showArea</code>、<code>areaTextPen</code>、<code>areaTextSize</code>、<code>areaTextLeaderLine</code> で設定し、テキストの移動は Archicad で行ってください。<a href="../archicad-addon/#ModifyHatches">ModifyHatches</a> は <code>areaTextLeaderPoints</code>、<code>areaTextContent</code>、<code>areaTextLayerId</code> を指定した項目をそれらの名前を示して失敗させ、塗りつぶしを元に戻します。',
    'Hide the cover fill or the contour of a morph on its home story': 'モーフのカバー塗りつぶしや輪郭をホームストーリーで非表示にする',
    'Show the morph on other stories with the rest of <code>showFill</code> and <code>showContour</code> in <a href="../archicad-addon/#ModifyMorphs">ModifyMorphs</a>. <a href="../archicad-addon/#ModifyMorphs">ModifyMorphs</a> fails an item that gives <code>showOnHome</code> false, naming it, and puts the morph back.':
        '<a href="../archicad-addon/#ModifyMorphs">ModifyMorphs</a> の <code>showFill</code> と <code>showContour</code> の他の項目でモーフを他のストーリーに表示してください。<a href="../archicad-addon/#ModifyMorphs">ModifyMorphs</a> は <code>showOnHome</code> を false にした項目をその名前を示して失敗させ、モーフを元に戻します。',
    'Move or reshape a curtain wall’s frames, panels or segments one by one, rename their classes, change their flags, or make a segment an arc':
        'カーテンウォールのフレーム、パネル、セグメントを個別に移動・変形する、クラス名を変更する、フラグを変更する、またはセグメントを円弧にする',
    'Change the curtain wall’s reference line, patterns and classes (<a href="../archicad-addon/#ModifyCurtainWalls">ModifyCurtainWalls</a>, <a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a>), or edit them in Archicad; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them.':
        'カーテンウォールの基準線、パターン、クラスを変更する（<a href="../archicad-addon/#ModifyCurtainWalls">ModifyCurtainWalls</a>、<a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a>）か、Archicad で編集してください。<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> で読み取れます。',

    // Design options
    'Design options': 'デザインオプション',
    'Read which design option, or the Main Model, is the default that new elements go to':
        '新しい要素が入る既定のデザインオプション（または Main Model）がどれかを読み取る',
    'Create a temporary element, read its design option with <a href="../archicad-addon/#GetDesignOptionForElements">GetDesignOptionForElements</a>, then move it to the Main Model with <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a> (a null GUID as <code>designOptionId</code>) and delete it with <a href="../archicad-addon/#DeleteElements">DeleteElements</a>; an element in an option that is not shown cannot be deleted. Set the default with <a href="../archicad-addon/#SetDefaultDesignOption">SetDefaultDesignOption</a>.':
        '一時的な要素を作成し、<a href="../archicad-addon/#GetDesignOptionForElements">GetDesignOptionForElements</a> でそのデザインオプションを読み取ってから、<a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a> で Main Model に移動し（<code>designOptionId</code> に null GUID を指定）、<a href="../archicad-addon/#DeleteElements">DeleteElements</a> で削除してください。表示されていないオプションの要素は削除できません。既定は <a href="../archicad-addon/#SetDefaultDesignOption">SetDefaultDesignOption</a> で設定できます。',
    'Read or change which design options the current window shows, as the eye icons of the Design Options palette do':
        'Design Options パレットの目のアイコンのように、現在のウィンドウに表示するデザインオプションを読み取る、または変更する',
    'Work with saved views: read and set the combination a View Map view shows with <a href="../archicad-addon/#GetDesignOptionCombinationOfViews">GetDesignOptionCombinationOfViews</a> and <a href="../archicad-addon/#SetDesignOptionCombinationOfViews">SetDesignOptionCombinationOfViews</a>, and the options of a combination with <a href="../archicad-addon/#SetActiveDesignOptionsInCombinations">SetActiveDesignOptionsInCombinations</a>.':
        '保存したビューを使ってください。View Map のビューが表示する組み合わせは <a href="../archicad-addon/#GetDesignOptionCombinationOfViews">GetDesignOptionCombinationOfViews</a> と <a href="../archicad-addon/#SetDesignOptionCombinationOfViews">SetDesignOptionCombinationOfViews</a> で読み取り・設定でき、組み合わせのオプションは <a href="../archicad-addon/#SetActiveDesignOptionsInCombinations">SetActiveDesignOptionsInCombinations</a> で設定できます。',
    'Duplicate a design option or a design option set, as the duplicate button of the Design Options palette does':
        'Design Options パレットの複製ボタンのように、デザインオプションまたはデザインオプションセットを複製する',
    'Create the set and its options with <a href="../archicad-addon/#CreateDesignOptionSets">CreateDesignOptionSets</a> and <a href="../archicad-addon/#CreateDesignOptions">CreateDesignOptions</a>. For the elements, list them with <a href="../archicad-addon/#GetElementsOfDesignOptions">GetElementsOfDesignOptions</a>, copy them with <a href="../archicad-addon/#CopyElements">CopyElements</a> and move the copies to the new option with <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a>.':
        'セットとそのオプションは <a href="../archicad-addon/#CreateDesignOptionSets">CreateDesignOptionSets</a> と <a href="../archicad-addon/#CreateDesignOptions">CreateDesignOptions</a> で作成します。要素は <a href="../archicad-addon/#GetElementsOfDesignOptions">GetElementsOfDesignOptions</a> で一覧にし、<a href="../archicad-addon/#CopyElements">CopyElements</a> でコピーして、<a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a> でコピーを新しいオプションに移動してください。',
    'Lock or colour the passive elements of design options, as the Design Options palette does':
        'Design Options パレットのように、デザインオプションのパッシブ要素をロックする、または色付けする',

    // Navigator and views
    'Navigator and views': 'ナビゲータとビュー',
    'Rely on the 3D window keeping exactly the size that was set': '3D ウィンドウが設定したサイズを正確に保つことを前提にする',
    'Read the size again with <a href="../archicad-addon/#Get3DWindowSettings">Get3DWindowSettings</a> in a call of its own after <a href="../archicad-addon/#Set3DWindowSettings">Set3DWindowSettings</a>, and use the size you read. It can be one pixel off, most often after the first resize.':
        '<a href="../archicad-addon/#Set3DWindowSettings">Set3DWindowSettings</a> の後、別の呼び出しで <a href="../archicad-addon/#Get3DWindowSettings">Get3DWindowSettings</a> を使ってサイズを読み直し、読み取ったサイズを使用します。特に最初のサイズ変更の後は、1 ピクセルずれることがあります。',
    'Tell whether an element is cut by the 3D window\'s cutaway or a section plane': '要素が3Dウィンドウの3D切断や断面平面で切られているかを知る',
    '<a href="../archicad-addon/#Get3DModelBodiesOfElements">Get3DModelBodiesOfElements</a> tells whether an element has bodies in the 3D model at all; a cut element that keeps a body is listed as present.':
        '<a href="../archicad-addon/#Get3DModelBodiesOfElements">Get3DModelBodiesOfElements</a> は要素が3Dモデルにボディを持つかどうかを返します。切断されてもボディが残る要素は「存在する」と示されます。',
    'Add an item to a publisher set': 'パブリッシャーセット（publisher set）に項目を追加する',
    'Add the items in Archicad\'s Organizer, then publish the set with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.':
        'Archicad の Organizer で項目を追加し、<a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> でそのセットをパブリッシュします。',
    'Rename a publisher set': 'パブリッシャーセットの名前を変更する',
    'Rename the set in Archicad\'s Organizer. <a href="../archicad-addon/#GetPublisherSets">GetPublisherSets</a> reads the names, and <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> publishes a set by its name.':
        'セットの名前は Archicad の Organizer で変更します。<a href="../archicad-addon/#GetPublisherSets">GetPublisherSets</a> で名前を読み取り、<a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> で名前を指定してセットをパブリッシュできます。',
    'Change, rename or create a stored Model View Options combination':
        '保存済みの Model View Options の組み合わせを変更、名前変更、または作成する',
    'Read the combinations with <a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a>; change the options of the current window with <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a>.':
        '組み合わせは <a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a> で読み取れます。現在のウィンドウのオプションは <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a> で変更できます。',
    'Identify a Model View Options combination by an id that stays the same when it is renamed':
        '名前を変更しても変わらない ID で Model View Options の組み合わせを識別する',
    'Use its name: <a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a> and <a href="../archicad-addon/#FindModelViewOption">FindModelViewOption</a> take it and give the index <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a> takes. They leave <code>modelViewOptionId</code> out, as there is none.':
        '名前を使ってください。<a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a> と <a href="../archicad-addon/#FindModelViewOption">FindModelViewOption</a> は名前を受け取り、<a href="../archicad-addon/#SetViewOptions">SetViewOptions</a> が使うインデックスを返します。ID は存在しないため、<code>modelViewOptionId</code> は返しません。',
    'Change which railing components the floor plan shows (Model View Options &gt; Railing Options)':
        '平面図に表示する手摺りの構成要素を変更する（Model View Options &gt; Railing Options）',
    'Save a combination with the wanted components in Archicad and switch the window to it with <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a> (modelViewOptionIndex). <a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a> reads them.':
        'Archicad で必要な構成要素の組み合わせを保存し、<a href="../archicad-addon/#SetViewOptions">SetViewOptions</a>（modelViewOptionIndex）でウィンドウをその組み合わせに切り替えます。<a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a> で読み取れます。',
    'Create, change or import a dimension standard (Options &gt; Project Preferences &gt; Dimensions)':
        '寸法標準を作成、変更、またはインポートする (Options &gt; Project Preferences &gt; Dimensions)',
    'Read the dimension standards with <a href="../archicad-addon/#GetDimensionStandards">GetDimensionStandards</a> (from Archicad 27) and make them in Archicad by hand. A view takes an existing one by name with <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a>.':
        '寸法標準は <a href="../archicad-addon/#GetDimensionStandards">GetDimensionStandards</a> で読み取り (Archicad 27 以降)、Archicad で手作業で作成します。ビューには <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a> で既存の寸法標準を名前で指定できます。',
    'Change the name, ID or settings of one segment of an Interior Elevation of several segments':
        '複数のセグメントからなる展開図の、1 つのセグメントだけの名前、ID、設定を変更する',
    'Change the segment in Archicad\'s Interior Elevation Settings. <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> changes the segment of an Interior Elevation of one segment, and the settings of the Interior Elevation itself.':
        'Archicad の展開図設定でセグメントを変更します。<a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> は、セグメントが 1 つの展開図のセグメントと、展開図自体の設定を変更します。',
    'Change the pen, font, size, text size or visibility of an Interior Elevation\'s common marker':
        '展開図の共通マーカーのペン、フォント、サイズ、テキストサイズ、表示を変更する',
    'Set them in Archicad\'s Interior Elevation Settings. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them; <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> refuses a change of them and puts the Interior Elevation back as it was.':
        'Archicadの展開図設定で設定してください。<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a>はそれらを読み取ります。<a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a>はその変更を拒否し、展開図を元の状態に戻します。',
    'Read or set the floor plan cut plane or the structural analytical model settings saved in a view':
        'ビューに保存された平面図の切断面、または構造解析モデルの設定を読み取る、または設定する',
    'Set them in the view\'s View Settings in Archicad. The project\'s floor plan cut plane can be set with <a href="../archicad-addon/#SetProjectPreferences">SetProjectPreferences</a>.':
        'Archicad でそのビューの View Settings から設定してください。プロジェクトの平面図の切断面は <a href="../archicad-addon/#SetProjectPreferences">SetProjectPreferences</a> で設定できます。',
    'Change a view’s own (custom) Model View Options, or switch a view from a combination to custom ones':
        'ビュー固有の（カスタム）Model View Options を変更する、またはビューを組み合わせからカスタムに切り替える',
    'Give the view a stored combination with <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a>. For a new view with custom options, set them in the window with <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a> and create the view with <a href="../archicad-addon/#CloneProjectMapItemToViewMap">CloneProjectMapItemToViewMap</a>: it stores the options of the window.':
        '<a href="../archicad-addon/#SetViewSettings">SetViewSettings</a> でビューに保存済みの組み合わせを設定します。カスタムオプションを持つ新しいビューは、<a href="../archicad-addon/#SetViewOptions">SetViewOptions</a> でウィンドウにオプションを設定し、<a href="../archicad-addon/#CloneProjectMapItemToViewMap">CloneProjectMapItemToViewMap</a> でビューを作成します。ビューにはウィンドウのオプションが保存されます。',
    'Tell a clone folder of the View Map from a normal folder': 'View Map のクローンフォルダを通常のフォルダと見分ける',
    'Read the View Map with <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a>: a clone folder is an item of type <code>UndefinedItem</code> that has a <code>sourceNavigatorItemId</code>, the Project Map folder it clones. Normal folders are <code>FolderItem</code>. Archicad has no flag for it, so this rule comes from what Archicad reports, not from the API.':
        '<a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> で View Map を読み取ってください。クローンフォルダは、タイプが <code>UndefinedItem</code> で <code>sourceNavigatorItemId</code>（クローン元の Project Map フォルダ）を持つ項目です。通常のフォルダは <code>FolderItem</code> です。Archicad にはこれを示すフラグがないため、このルールは API ではなく Archicad が返す内容に基づいています。',
    'Change the settings of an existing Layout Book subset (prefix, numbering style, start at, ...)':
        '既存の Layout Book のサブセットの設定（接頭辞、番号スタイル、開始番号、...）を変更する',
    'Read the subset with <a href="../archicad-addon/#GetLayoutSubsetSettings">GetLayoutSubsetSettings</a>, create a subset with the new settings with <a href="../archicad-addon/#CreateLayoutSubset">CreateLayoutSubset</a> and move the layouts into it with <a href="../archicad-addon/#MoveNavigatorItem">MoveNavigatorItem</a>. Then delete the old, empty subset with <a href="../archicad-addon/#DeleteNavigatorItems">DeleteNavigatorItems</a> (from Archicad 29 on; in older versions delete it in Archicad).':
        '<a href="../archicad-addon/#GetLayoutSubsetSettings">GetLayoutSubsetSettings</a> でサブセットを読み取り、<a href="../archicad-addon/#CreateLayoutSubset">CreateLayoutSubset</a> で新しい設定のサブセットを作成して、<a href="../archicad-addon/#MoveNavigatorItem">MoveNavigatorItem</a> でレイアウトをそこに移動してください。その後、古い空のサブセットを <a href="../archicad-addon/#DeleteNavigatorItems">DeleteNavigatorItems</a> で削除してください（Archicad 29 以降。それより前のバージョンでは Archicad で削除します）。',
    'Rename a master layout': 'マスターレイアウトの名前を変更する',
    'Rename it by hand in the Navigator’s Layout Book. <a href="../archicad-addon/#SetLayoutSettings">SetLayoutSettings</a> fails and names the name it kept; it does change the master’s size and margins, and the names of layouts. <a href="../archicad-addon/#CreateLayout">CreateLayout</a> gives a new master layout its name (<code>masterLayoutName</code>).':
        'ナビゲータの Layout Book で手動で変更してください。<a href="../archicad-addon/#SetLayoutSettings">SetLayoutSettings</a> は失敗し、残った名前を伝えます。マスターのサイズと余白、レイアウトの名前は変更できます。新しいマスターレイアウトの名前は <a href="../archicad-addon/#CreateLayout">CreateLayout</a> で付けられます（<code>masterLayoutName</code>）。',
    'Make a folder in the Project Map, or move a section, elevation, worksheet or detail into one (Archicad 30)':
        'Project Map にフォルダを作る、または断面図・立面図・ワークシート・詳細図をフォルダに移動する（Archicad 30）',
    'Make the folders and move the viewpoints in Archicad’s Navigator. <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> reads them (type <code>FolderItem</code>), <a href="../archicad-addon/#RenameNavigatorItem">RenameNavigatorItem</a> renames them and <a href="../archicad-addon/#CloneProjectMapItemToViewMap">CloneProjectMapItemToViewMap</a> clones them to the View Map.':
        'フォルダの作成とビューポイントの移動は Archicad のナビゲータで行ってください。<a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> はそれらを読み取り（タイプ <code>FolderItem</code>）、<a href="../archicad-addon/#RenameNavigatorItem">RenameNavigatorItem</a> は名前を変更し、<a href="../archicad-addon/#CloneProjectMapItemToViewMap">CloneProjectMapItemToViewMap</a> は View Map に複製します。',
    'Make a 3D style the current one': '3D スタイルを現在のスタイルにする',
    'Give a view the 3D style with <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a> (<code>d3styleName</code>) and open that view with <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> (<code>navigatorItemId</code>, from Archicad 27).':
        '<a href="../archicad-addon/#SetViewSettings">SetViewSettings</a>（<code>d3styleName</code>）でビューにその 3D スタイルを設定し、<a href="../archicad-addon/#ChangeWindow">ChangeWindow</a>（<code>navigatorItemId</code>、Archicad 27 以降）でそのビューを開いてください。',
    'Set the shadow fill, its pens or the uncut surface fill type of the marked distant area of a Section, an Elevation or an Interior Elevation':
        '断面図、立面図、展開図のマークした遠景領域の影の塗りつぶし、そのペン、切断されていない面の塗りつぶしの種類を設定する',
    'Set them in the Section, Elevation or Interior Elevation Settings in Archicad. <a href="../archicad-addon/#SetSectionsAndElevationsDetails">SetSectionsAndElevationsDetails</a> and <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> write them, read them back and refuse them, putting the element back as it was.':
        'Archicadの断面図、立面図、展開図の設定で設定してください。<a href="../archicad-addon/#SetSectionsAndElevationsDetails">SetSectionsAndElevationsDetails</a>と<a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a>はこれらを書き込み、読み戻して拒否し、要素を元に戻します。',
    'Turn a segment of a Section, an Elevation or an Interior Elevation off, or put it in drawing mode':
        '断面図、立面図、展開図のセグメントをオフにする、または図面モードにする',
    '<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and <a href="../archicad-addon/#GetSectionsAndElevationsDetails">GetSectionsAndElevationsDetails</a> read them (isActive, isInDrawingMode); <a href="../archicad-addon/#SetSectionsAndElevationsDetails">SetSectionsAndElevationsDetails</a> and <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> write them, read them back and refuse them, putting the element back as it was. intendedPlanConnectivity sets a Section or Elevation to a static drawing.':
        '<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a>と<a href="../archicad-addon/#GetSectionsAndElevationsDetails">GetSectionsAndElevationsDetails</a>がこれらを読み取ります（isActive、isInDrawingMode）。<a href="../archicad-addon/#SetSectionsAndElevationsDetails">SetSectionsAndElevationsDetails</a>と<a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a>はこれらを書き込み、読み戻して拒否し、要素を元に戻します。intendedPlanConnectivityで断面図や立面図を静的図面にできます。',

    // Project and files
    'Project and files': 'プロジェクトとファイル',
    'Undo or redo, as Edit &gt; Undo does': 'Edit &gt; Undo のように元に戻す、またはやり直す',
    'Copy and paste through the clipboard': 'クリップボードを使ったコピーと貼り付け',
    'In a project, copy 2D elements to another view with <a href="../archicad-addon/#CopyElementsToDatabase">CopyElementsToDatabase</a>. Between projects, save the elements as a module with <a href="../archicad-addon/#SaveAsModuleFile">SaveAsModuleFile</a>, place it in the other project with <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> and <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a>, and, to keep plain elements, <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>.':
        'プロジェクト内では、<a href="../archicad-addon/#CopyElementsToDatabase">CopyElementsToDatabase</a> で 2D 要素を別のビューにコピーします。プロジェクト間では、<a href="../archicad-addon/#SaveAsModuleFile">SaveAsModuleFile</a> で要素をモジュールとして保存し、<a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> と <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a> で別のプロジェクトに配置し、通常の要素として残すには <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a> を使います。',
    'Merge a file into the project, as File &gt; Interoperability &gt; Merge does':
        'File &gt; Interoperability &gt; Merge のようにファイルをプロジェクトに結合する',
    'Place the file as a hotlink with <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> and <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a>, then <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>.':
        '<a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> と <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a> でファイルをホットリンクとして配置し、続けて <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a> を使います。',
    'Save a copy of a Teamwork (BIMcloud) project as a current-version .pln and keep working in the shared project, or open a shared project from a script':
        'Teamwork（BIMcloud）プロジェクトのコピーを現行バージョンの .pln として保存し、共有プロジェクトで作業を続ける、または script から共有プロジェクトを開く',
    'Back the project up as an archive with <a href="../archicad-addon/#SaveProjectAsArchive">SaveProjectAsArchive</a>, which keeps the shared project open; with <code>includeLibraryParts</code> false the archive leaves out the full library and stays small, and on Archicad 27 it still held every library part placed in the project (151 MB instead of 1049 MB, in about 45 s). Do not use <a href="../archicad-addon/#SaveProject">SaveProject</a> with <code>projectPath</code> in a Teamwork project: the window switches to the new .pln while Archicad still behaves and reports as Teamwork, and the shared project has to be opened again from BIMcloud by hand. Open shared projects in Archicad, with Open/Join Teamwork Project.':
        '<a href="../archicad-addon/#SaveProjectAsArchive">SaveProjectAsArchive</a> でプロジェクトをアーカイブとしてバックアップしてください。共有プロジェクトは開いたままです。<code>includeLibraryParts</code> を false にするとアーカイブに完全なライブラリが含まれず小さくなりますが、Archicad 27 ではプロジェクトに配置されたライブラリ部品はすべて含まれていました（1049 MB ではなく 151 MB、約 45 秒）。Teamwork プロジェクトでは <code>projectPath</code> 付きの <a href="../archicad-addon/#SaveProject">SaveProject</a> を使わないでください。ウィンドウは新しい .pln に切り替わりますが、Archicad は Teamwork として動作・報告し続け、共有プロジェクトを BIMcloud から手動で開き直す必要があります。共有プロジェクトは Archicad の Open/Join Teamwork Project で開いてください。',
    'Open an archive (.pla) from a script without a dialog': 'スクリプトからダイアログなしでアーカイブ（.pla）を開く',
    '<a href="../archicad-addon/#OpenProject">OpenProject</a> opened archives without a dialog, with the library parts inside the archive, in Archicad 30 on Windows. Other versions and macOS are not tested with these settings: have someone at Archicad there who can answer its dialog for the archive’s library parts, if it appears.':
        'Windows の Archicad 30 では、<a href="../archicad-addon/#OpenProject">OpenProject</a> はアーカイブ内のライブラリ部品を使い、ダイアログなしでアーカイブを開きました。他のバージョンと macOS はこの設定では未検証です。アーカイブのライブラリ部品についてのダイアログが表示された場合に答えられる人が Archicad の前にいるようにしてください。',
    'Delete one offset modifier of a profile': 'プロファイルのオフセット修正値を 1 つだけ削除する',
    'Rebuild the profile with <a href="../archicad-addon/#CreateProfiles">CreateProfiles</a>\' <code>replaceSkins</code> and <code>newSkins</code>, which drops every modifier, then add the ones to keep again with <code>newProfileModifiers</code> (Archicad 27 and later).':
        '<a href="../archicad-addon/#CreateProfiles">CreateProfiles</a> の <code>replaceSkins</code> と <code>newSkins</code> でプロファイルを作り直し（すべての修正値が削除されます）、残したいものを <code>newProfileModifiers</code> で追加し直してください（Archicad 27 以降）。',
    'Import an IFC translator from a file into the project, or export one to a file':
        'IFC トランスレータをファイルからプロジェクトに読み込む、またはファイルに書き出す',
    'Keep the office translator in the project template, so new projects have it, and bring it into older projects once with Import… in the IFC Translators dialog. A script can check that a project has it with <a href="../archicad-addon/#GetIFCExportTranslators">GetIFCExportTranslators</a> and export with it by name with <a href="../archicad-addon/#IFCFileOperation">IFCFileOperation</a>.':
        '事務所のトランスレータをプロジェクトテンプレートに入れておけば、新しいプロジェクトにはそれが入ります。古いプロジェクトには、IFC Translators ダイアログの Import… で一度だけ読み込んでください。スクリプトは <a href="../archicad-addon/#GetIFCExportTranslators">GetIFCExportTranslators</a> でプロジェクトにそれがあるかを確認し、<a href="../archicad-addon/#IFCFileOperation">IFCFileOperation</a> で名前を指定してそのトランスレータで書き出せます。',
    'Read the settings of an IFC translator, such as its type mapping and property mapping, for example to check them as the IFC conformity check of the Missing BIM Data report does':
        'IFC トランスレータの設定（タイプマッピングやプロパティマッピングなど）を読み取り、例えば「不足している BIM データ」レポートの IFC 適合性チェックのように確認する',
    'Check what the translator gives the elements instead: their IFC type with <a href="../archicad-addon/#GetIFCTypeOfElements">GetIFCTypeOfElements</a>, and from Archicad 28 the properties and classification references the preview translator maps to them with <a href="../archicad-addon/#GetIFCPropertiesOfElements">GetIFCPropertiesOfElements</a> and <a href="../archicad-addon/#GetIFCClassificationReferencesOfElements">GetIFCClassificationReferencesOfElements</a>. <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> shows whether the properties a mapping needs exist in the project.':
        '代わりに、トランスレータが要素に与えるものを確認します。<a href="../archicad-addon/#GetIFCTypeOfElements">GetIFCTypeOfElements</a> で IFC タイプを、Archicad 28 以降は <a href="../archicad-addon/#GetIFCPropertiesOfElements">GetIFCPropertiesOfElements</a> と <a href="../archicad-addon/#GetIFCClassificationReferencesOfElements">GetIFCClassificationReferencesOfElements</a> でプレビュートランスレータが割り当てるプロパティと分類参照を読み取ります。マッピングに必要なプロパティがプロジェクトにあるかは <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> でわかります。',
    'Find the graphic override rules, Interactive Schedules and SAF translators that refer to a property or classification that no longer exists, as the Missing BIM Data report does':
        '存在しなくなったプロパティや分類を参照しているグラフィックオーバーライドルール、インタラクティブ一覧表、SAF トランスレータを、「不足している BIM データ」レポートのように見つける',
    'For graphic override rules (from Archicad 27): read the criterion of each rule with <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> (includeCriterion) and compare the properties and classifications it tests with <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> and <a href="../archicad-addon/#GetAllClassificationSystems">GetAllClassificationSystems</a>. For Interactive Schedules and SAF translators: nothing yet.':
        'グラフィックオーバーライドルール（Archicad 27 以降）：<a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a>（includeCriterion）で各ルールの条件を読み取り、条件が調べるプロパティと分類を <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> と <a href="../archicad-addon/#GetAllClassificationSystems">GetAllClassificationSystems</a> の結果と比べます。インタラクティブ一覧表と SAF トランスレータ：まだ方法はありません。',
    'Export and import, all at once, the settings that the dialogs of Archicad save as XML (properties, classifications, the Layout Book, graphic overrides, Model View Options, IFC and DWG translators), to keep several projects in sync':
        'Archicad のダイアログが XML として保存する設定（プロパティ、分類、レイアウトブック、グラフィックオーバーライド、モデル表示オプション、IFC と DWG のトランスレータ）を一度にエクスポート・インポートし、複数のプロジェクトをそろえる',
    'Copy what the API can write, one kind at a time, in one script run against each project: properties and classifications from their XML files with <a href="../archicad-addon/#ImportPropertiesXml">ImportPropertiesXml</a> and <a href="../archicad-addon/#ImportClassificationsXml">ImportClassificationsXml</a>; attributes from another project with <a href="../archicad-addon/#ImportAttributesFromProject">ImportAttributesFromProject</a>; graphic override rules with <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> and <a href="../archicad-addon/#CreateGraphicOverrideRules">CreateGraphicOverrideRules</a>; Project Info with <a href="../archicad-addon/#GetProjectInfoFields">GetProjectInfoFields</a> and <a href="../archicad-addon/#SetProjectInfoField">SetProjectInfoField</a>; Favorites with <a href="../archicad-addon/#ExportFavorites">ExportFavorites</a> and <a href="../archicad-addon/#ImportFavorites">ImportFavorites</a>. The Layout Book, Model View Options and the translators: nothing yet.':
        'API が書き込めるものを、種類ごとに、各プロジェクトで実行する 1 つのスクリプトでコピーします。プロパティと分類は XML ファイルから <a href="../archicad-addon/#ImportPropertiesXml">ImportPropertiesXml</a> と <a href="../archicad-addon/#ImportClassificationsXml">ImportClassificationsXml</a> で、属性は別のプロジェクトから <a href="../archicad-addon/#ImportAttributesFromProject">ImportAttributesFromProject</a> で、グラフィックオーバーライドルールは <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> と <a href="../archicad-addon/#CreateGraphicOverrideRules">CreateGraphicOverrideRules</a> で、プロジェクト情報は <a href="../archicad-addon/#GetProjectInfoFields">GetProjectInfoFields</a> と <a href="../archicad-addon/#SetProjectInfoField">SetProjectInfoField</a> で、お気に入りは <a href="../archicad-addon/#ExportFavorites">ExportFavorites</a> と <a href="../archicad-addon/#ImportFavorites">ImportFavorites</a> で。レイアウトブック、モデル表示オプション、トランスレータ：まだ方法はありません。',
    'Be told cheaply that the model was edited, without reacting to zooming, orbiting or selecting':
        'ズーム、オービット、選択には反応せずに、モデルが編集されたことを低コストで知る',
    'Poll <a href="../archicad-addon/#GetElementChangesSince">GetElementChangesSince</a> with a stamp from <a href="../archicad-addon/#CaptureElementState">CaptureElementState</a>, or have the changes of just the elements you need sent to you with <a href="../archicad-addon/#SetElementNotificationClient">SetElementNotificationClient</a> (<code>elementsToObserve</code>); its <code>notifyOnNewElement</code> reports new elements on a model of any size.':
        '<a href="../archicad-addon/#CaptureElementState">CaptureElementState</a> のスタンプを使って <a href="../archicad-addon/#GetElementChangesSince">GetElementChangesSince</a> を定期的に呼び出すか、<a href="../archicad-addon/#SetElementNotificationClient">SetElementNotificationClient</a>（<code>elementsToObserve</code>）で必要な要素だけの変更を受け取ります。その <code>notifyOnNewElement</code> は、どんな規模のモデルでも新しい要素を知らせます。',
    'Read or write the text of the Project Notes palette (File &gt; Info &gt; Project Notes)':
        'プロジェクトノートパレットのテキストを読み書きする（File &gt; Info &gt; Project Notes）',
    'Keep the text in File &gt; Info &gt; Project Info, where people can read and edit it too: in its Notes field with <a href="../archicad-addon/#SetProjectNotes">SetProjectNotes</a> and <a href="../archicad-addon/#GetProjectNotes">GetProjectNotes</a> (at most 1023 bytes), or in a custom field of its own made with <a href="../archicad-addon/#CreateProjectInfoFields">CreateProjectInfoFields</a>, written with <a href="../archicad-addon/#SetProjectInfoField">SetProjectInfoField</a> and read with <a href="../archicad-addon/#GetProjectInfoFields">GetProjectInfoFields</a>.':
        'テキストは、人も読んで編集できるFile &gt; Info &gt; Project Infoに保存してください。<a href="../archicad-addon/#SetProjectNotes">SetProjectNotes</a>と<a href="../archicad-addon/#GetProjectNotes">GetProjectNotes</a>でそのNotesフィールドに（最大1023バイト）、または<a href="../archicad-addon/#CreateProjectInfoFields">CreateProjectInfoFields</a>で作成した専用のカスタムフィールドに保存し、<a href="../archicad-addon/#SetProjectInfoField">SetProjectInfoField</a>で書き込み、<a href="../archicad-addon/#GetProjectInfoFields">GetProjectInfoFields</a>で読み取ります。',
    'Close the last open project in Archicad 26, as File &gt; Close does in later versions':
        '後のバージョンの File &gt; Close のように、Archicad 26 で最後に開いているプロジェクトを閉じる',
    'Replace the project with <a href="../archicad-addon/#OpenProject">OpenProject</a> or <a href="../archicad-addon/#NewProject">NewProject</a>, or quit with <a href="../archicad-addon/#QuitArchicad">QuitArchicad</a>. <a href="../archicad-addon/#CloseProject">CloseProject</a> fails there and says the project is still open.':
        '<a href="../archicad-addon/#OpenProject">OpenProject</a> または <a href="../archicad-addon/#NewProject">NewProject</a> でプロジェクトを置き換えるか、<a href="../archicad-addon/#QuitArchicad">QuitArchicad</a> で終了します。そこでは <a href="../archicad-addon/#CloseProject">CloseProject</a> は失敗し、プロジェクトがまだ開いていると伝えます。',
    'Export the 3D view to an FBX file (one mesh per element, embedded textures) without the Save 3D dialog':
        '「3D を保存」ダイアログなしで 3D ビューを FBX ファイルに書き出す（要素ごとに 1 つのメッシュ、テクスチャを埋め込み）',
    'Save the FBX by hand with File &gt; Save As in the 3D window and its FBX options. A script can read each element’s mesh with <a href="../archicad-addon/#Get3DGeometryOfElements">Get3DGeometryOfElements</a> and write a file itself, with the surface of each face but no textures.':
        '3D ウィンドウで［ファイル］&gt;［名前を付けて保存］と FBX オプションを使い、FBX を手作業で保存してください。スクリプトは <a href="../archicad-addon/#Get3DGeometryOfElements">Get3DGeometryOfElements</a> で各要素のメッシュを読み、自分でファイルを書けます。各面の表面材質は含まれますが、テクスチャは含まれません。',

    // Documents and publishing
    'Documents and publishing': '図面とパブリッシュ',
    'Read the rows of an Interactive Schedule': 'Interactive Schedule の行を読み取る',
    'Build the list yourself: find the elements with <a href="../archicad-addon/#GetElementsByType">GetElementsByType</a> and read their values with <a href="../archicad-addon/#GetPropertyValuesOfElements">GetPropertyValuesOfElements</a> or <a href="../archicad-addon/#GetQuantitiesOfElements">GetQuantitiesOfElements</a>. The <a href="../scripts/">built-in scripts</a> Room Finishes Schedule and Material Take-Off build such lists.':
        '一覧を自分で作ります。<a href="../archicad-addon/#GetElementsByType">GetElementsByType</a> で要素を探し、<a href="../archicad-addon/#GetPropertyValuesOfElements">GetPropertyValuesOfElements</a> または <a href="../archicad-addon/#GetQuantitiesOfElements">GetQuantitiesOfElements</a> で値を読み取ります。<a href="../scripts/">組み込みスクリプト</a>の Room Finishes Schedule と Material Take-Off はこのような一覧を作ります。',
    'Export an Interactive Schedule': 'Interactive Schedule を書き出す',
    'Put the schedule in a publisher set in Archicad once, then publish that set with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.':
        'Archicad で一度だけ一覧表をパブリッシャーセットに入れておき、そのセットを <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> でパブリッシュします。',
    'Choose the output format (PDF, DWG, DXF …) of a publisher set per call':
        '呼び出しごとにパブリッシャーセットの出力形式（PDF、DWG、DXF …）を選ぶ',
    'Make one publisher set per format in Archicad’s Organizer once, then publish the one you need with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>; its answer lists the files written (<code>writtenFiles</code>).':
        'Archicad の Organizer で形式ごとにパブリッシャーセットを一度作っておき、必要なものを <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> でパブリッシュしてください。その応答に、書き出されたファイルの一覧（<code>writtenFiles</code>）が含まれます。',
    'Know which files a Publisher Set will write, or overwrite, before publishing it':
        '発行する前に、発行セットが書き出す（または上書きする）ファイルを知る',
    '<a href="../archicad-addon/#GetPublisherSets">GetPublisherSets</a> gives the set\'s folder and <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> its items in their order, so a script can find missing and duplicate items and look for files whose name contains an item\'s name or ID. To be sure nothing is overwritten, publish into an empty folder. <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> lists the files it wrote.':
        '<a href="../archicad-addon/#GetPublisherSets">GetPublisherSets</a> はセットのフォルダを、<a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> はその項目を順番に返します。スクリプトは、欠けている項目や重複した項目を見つけ、項目の名前または ID を含む名前のファイルを探せます。確実に上書きを避けるには、空のフォルダに発行してください。<a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> は書き出したファイルの一覧を返します。',
    'Create a revision Change without placing a Change Marker, or change the ID or description of an existing Change':
        'Change Marker を配置せずにリビジョンの Change を作成する、または既存の Change の ID や説明を変更する',
    'Create the Change together with its first marker with <a href="../archicad-addon/#CreateChangeMarkers">CreateChangeMarkers</a> (createChange). To change an existing Change, use Archicad’s Change Manager.':
        '<a href="../archicad-addon/#CreateChangeMarkers">CreateChangeMarkers</a>（createChange）で、最初のマーカーと一緒に Change を作成してください。既存の Change を変更するには、Archicad の Change Manager を使います。',
    'Set the custom scheme fields of a revision Change': 'リビジョンの Change のカスタムスキームのフィールドを設定する',
    'Fill them in Archicad’s Change Manager; <a href="../archicad-addon/#GetRevisionChanges">GetRevisionChanges</a> reads them back.':
        'Archicad の Change Manager で入力してください。<a href="../archicad-addon/#GetRevisionChanges">GetRevisionChanges</a> で読み戻せます。',
    'Add elements to a revision Change, or remove them from it': 'リビジョンの Change に要素を追加する、または Change から取り除く',
    'Add them in Archicad’s Change Manager; <a href="../archicad-addon/#GetRevisionChangesOfElements">GetRevisionChangesOfElements</a> reads which Changes an element belongs to.':
        'Archicad の Change Manager で追加してください。要素がどの Change に属しているかは <a href="../archicad-addon/#GetRevisionChangesOfElements">GetRevisionChangesOfElements</a> で読み取れます。',
    'Create a revision Issue (transmittal set), issue or reopen it, or add layouts to it':
        'リビジョンの Issue（transmittal set）を作成する、発行または再オープンする、またはレイアウトを追加する',
    'Create, issue and reopen Issues in Archicad’s Issue Manager. <a href="../archicad-addon/#ModifyRevisionIssues">ModifyRevisionIssues</a> changes the ID, description and custom fields of an open Issue, and <a href="../archicad-addon/#ExecuteAppCommand">ExecuteAppCommand</a> with “Add to Current Transmittal Set” adds the layout of the current window to the open Issue.':
        'Issue の作成、発行、再オープンは Archicad の Issue Manager で行ってください。<a href="../archicad-addon/#ModifyRevisionIssues">ModifyRevisionIssues</a> は開いている Issue の ID、説明、カスタムフィールドを変更し、<a href="../archicad-addon/#ExecuteAppCommand">ExecuteAppCommand</a> に「Add to Current Transmittal Set」を指定すると、現在のウィンドウのレイアウトが開いている Issue に追加されます。',
    'Set the boundary pen of a Detail or Worksheet marker, or give it an Element ID':
        '詳細図マーカーやワークシートマーカーの境界ペンを設定する、または要素IDを付ける',
    'Set the pen in Archicad’s Detail or Worksheet Settings. <a href="../archicad-addon/#ModifyDetailMarkers">ModifyDetailMarkers</a> sets the marker symbol’s pen (<code>markerPenIndex</code>) and the reference ID (<code>id</code>).':
        'ペンは Archicad の詳細図設定またはワークシート設定で設定してください。<a href="../archicad-addon/#ModifyDetailMarkers">ModifyDetailMarkers</a> はマーカー記号のペン（<code>markerPenIndex</code>）と参照ID（<code>id</code>）を設定します。',
    'Save a picture of a window with a chosen line weight, so thin dotted and dashed lines stay visible':
        '細い点線や破線が見えるように、選んだ線の太さでウィンドウの画像を保存する',
    'Choose the size of the picture with <code>width</code>, <code>height</code> or <code>resolution</code> of <a href="../archicad-addon/#SaveCurrentWindowAsImage">SaveCurrentWindowAsImage</a> (a 2D window gives at most 4000 pixels on the longer side); for print quality, publish an image or a PDF with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.':
        '<a href="../archicad-addon/#SaveCurrentWindowAsImage">SaveCurrentWindowAsImage</a> の <code>width</code>、<code>height</code>、<code>resolution</code> で画像の大きさを選びます（2D ウィンドウの長辺は最大 4000 ピクセル）。印刷品質が必要なら、<a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> で画像または PDF をパブリッシュします。',
    'Read the Drawing Manager status of a drawing placed on a master layout':
        'マスタレイアウトに配置された図面の Drawing Manager のステータスを読む',
    'Check it in the Drawing Manager of Archicad. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> still reads the source and path of the drawing, and leaves out its <code>status</code>.':
        'Archicad の Drawing Manager で確認してください。<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> は図面のソースとパスは読みますが、<code>status</code> は返しません。',
    'Make Archicad check whether a drawing’s source changed since its last update (the Drawing Manager’s Check Status)':
        '図面のソースが前回の更新以降に変わったかを Archicad に確認させる（Drawing Manager のステータス確認）',
    'After changing a source view, call <a href="../archicad-addon/#UpdateDrawings">UpdateDrawings</a> for its drawings. The <code>status</code> that <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads is the one Archicad last worked out: it stays UpToDate after an update until someone presses Check Status in the Drawing Manager.':
        'ソースビューを変更したら、その図面に対して <a href="../archicad-addon/#UpdateDrawings">UpdateDrawings</a> を呼び出してください。<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> が読む <code>status</code> は Archicad が最後に判定したもので、更新後は Drawing Manager でステータス確認が押されるまで UpToDate のままです。',
    'Set the bounds, page offset, sort index or multi-page flag of a placed Drawing':
        '配置された図面の境界、ページオフセット、並べ替えインデックス、または複数ページフラグを設定する',
    'Archicad computes them from the Drawing\'s source and placement: set the position, angle, ratio and clip polygon with <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a>. <a href="../archicad-addon/#SetElementFields">SetElementFields</a> answers an error naming each of them, and the Drawing reads back as it was.':
        'Archicadはこれらを図面のソースと配置から計算します。位置、角度、比率、切り抜きポリゴンは<a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a>で設定してください。<a href="../archicad-addon/#SetElementFields">SetElementFields</a>はそれぞれを名指すエラーを返し、図面は元のままです。',

    // Library parts and GDL
    'Library parts and GDL': 'ライブラリパーツとGDL',
    'Run a 2D GDL script given as text, as <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> does with a 3D script':
        '<a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> が3Dスクリプトで行うように、テキストで渡した2D GDLスクリプトを実行する',
    'Save the script in a library part with <a href="../archicad-addon/#CreateLibraryParts">CreateLibraryParts</a> (or <a href="../archicad-addon/#SetLibraryPartScripts">SetLibraryPartScripts</a>), then draw its 2D symbol with <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a>.':
        '<a href="../archicad-addon/#CreateLibraryParts">CreateLibraryParts</a>（または <a href="../archicad-addon/#SetLibraryPartScripts">SetLibraryPartScripts</a>）でスクリプトをライブラリパーツに保存し、<a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a> でその2Dシンボルを描画します。',
    'Get the error message and the line number when a GDL script fails': 'GDLスクリプトが失敗したときに、エラーメッセージと行番号を取得する',
    'Check whether the script runs with <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> (3D) or <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a> (2D). To see the error, open the library part in Archicad’s GDL editor with <a href="../archicad-addon/#OpenLibraryPartInEditor">OpenLibraryPartInEditor</a> (from Archicad 27).':
        '<a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a>（3D）または <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a>（2D）でスクリプトが実行できるか確認します。エラーを見るには、<a href="../archicad-addon/#OpenLibraryPartInEditor">OpenLibraryPartInEditor</a> でライブラリパーツをArchicadのGDLエディタで開きます（Archicad 27以降）。',

    // Archicad's interface
    'Archicad\'s interface': 'Archicad のインターフェース',
    'Read the text of the Session Report window': 'Session Report ウィンドウのテキストを読み取る',
    'Open the window for the user with <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> and windowType \'Report\' (from Archicad 26).':
        '<a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> に windowType \'Report\' を指定して、ユーザーのためにウィンドウを開きます（Archicad 26 以降）。',
    'Close a window or tab of Archicad, such as a layout, section or worksheet':
        'レイアウト、断面図、ワークシートなど、Archicad のウィンドウやタブを閉じる',
    'Close it in Archicad. A script can switch to another window with <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a>; <a href="../archicad-addon/#CloseWindows">CloseWindows</a> says the window cannot be closed.':
        'Archicad で閉じてください。スクリプトは <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> で別のウィンドウに切り替えられます。<a href="../archicad-addon/#CloseWindows">CloseWindows</a> はそのウィンドウを閉じられないことを返します。',
    'Get the outcome of an Action Center check': 'Action Center のチェック結果を取得する',
    'Run the check with <a href="../archicad-addon/#RunActionCenterChecks">RunActionCenterChecks</a>; Archicad shows the Action Center when it found an issue. For the hotlink check, read the state of each source with <a href="../archicad-addon/#GetHotlinkSourceStatus">GetHotlinkSourceStatus</a> (from Archicad 27).':
        '<a href="../archicad-addon/#RunActionCenterChecks">RunActionCenterChecks</a> でチェックを実行します。問題が見つかると Archicad が Action Center を表示します。ホットリンクのチェックでは、<a href="../archicad-addon/#GetHotlinkSourceStatus">GetHotlinkSourceStatus</a> で各ソースの状態を読み取れます（Archicad 27 以降）。',
    'Load a new add-on (.apx or .bundle) while Archicad runs, from an add-on or a script':
        'Archicad の実行中に、アドオンやスクリプトから新しいアドオン（.apx または .bundle）を読み込む',
    'Add it in Archicad\'s Add-On Manager (Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add). An add-on that is already loaded is replaced only after Archicad quits, as the Tapir Installer does when it updates Tapir.':
        'Archicad の Add-On Manager で追加してください（Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add）。すでに読み込まれているアドオンは、Archicad を終了した後でなければ置き換えられません。Tapir Installer も Tapir を更新するときにそうしています。',
    'Let a script list the texts and buttons of the dialog Archicad is waiting in':
        'Archicad が待機しているダイアログのテキストとボタンをスクリプトで一覧にする',
    'While such a dialog is open, commands are refused with error 4001, whose message names the dialog (<code>there is an open modal dialog: Work Environment</code>): show that to the user. With <a href="../archicad-addon/#SetDialogAutoClose">SetDialogAutoClose</a> turned on beforehand, Archicad closes its dialogs with their default button instead of waiting.':
        'そのようなダイアログが開いている間、コマンドはエラー 4001 で拒否され、そのメッセージにダイアログの名前が含まれます（<code>there is an open modal dialog: Work Environment</code>）。これをユーザーに表示してください。事前に <a href="../archicad-addon/#SetDialogAutoClose">SetDialogAutoClose</a> をオンにしておくと、Archicad は待機せずに既定のボタンでダイアログを閉じます。',
});
