/* 中文 (简体): the API limits page (limits/index.html). The Evidence column (headers and function names)
   stays English. See ../README.md. */
(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({
    'What the Archicad API can\'t do | Tapir': 'Archicad API 做不到的事 | Tapir',
    'What people ask for that Graphisoft\'s Archicad API does not offer, such as undo or the clipboard, each with what to do instead and the DevKit evidence.':
        '大家提出、而 Graphisoft 的 Archicad API 并未提供的功能，例如撤销或剪贴板，每项都附有替代办法和 DevKit 中的依据。',
    '<a href="../">Tapir</a> / <a href="../docs/">Docs</a> / API limits': '<a href="../">Tapir</a> / <a href="../docs/">文档</a> / API 限制',
    'What the Archicad API <em>can\'t do.</em>': 'Archicad API <em>做不到的事。</em>',
    'Tapir uses the Archicad API that Graphisoft publishes for add-ons, and covers all of it that can be a JSON command. What that API does not offer, Tapir cannot offer either. This page lists what people ask for that is not in it, with what to do instead.':
        'Tapir 使用 Graphisoft 为插件发布的 Archicad API，并覆盖了其中所有能做成 JSON 命令的部分。这个 API 没有提供的，Tapir 也无法提供。本页列出大家想要但 API 中没有的功能，以及可以改用的办法。',

    // The list
    'The <em>list.</em>': '<em>清单。</em>',
    'It is also what Tapir would like the Archicad API to offer, and the list Tapir sends to Graphisoft. Every row was checked in the headers of the Archicad API DevKits of Archicad 25 to 30, the versions Tapir is built for; the Evidence column names the headers and functions.':
        '这也是 Tapir 希望 Archicad API 提供的功能，以及 Tapir 发给 Graphisoft 的清单。每一行都在 Archicad 25 到 30（Tapir 所构建的版本）的 Archicad API DevKit 头文件中核实过；“依据”一列列出了相关的头文件和函数。',
    'What people want': '大家想要的',
    'Status': '状态',
    'What to do instead': '替代办法',
    'Evidence': '依据',
    'Issue': 'Issue',
    'Not possible': '无法实现',
    'Partly possible': '部分可行',
    'Workaround': '有变通办法',
    'Nothing yet': '暂无',
    'Not documented': '无文档说明',
    'Most Tapir commands change the model in an undo step, so the user can undo them in Archicad; the command reference says which cannot be undone. Save the project with <a href="../archicad-addon/#SaveProject">SaveProject</a> before a script that may need to be taken back.':
        '大多数 Tapir 命令在一个撤销步骤中修改模型，因此用户可以在 Archicad 中撤销它们；命令参考注明了哪些无法撤销。在运行可能需要撤回的脚本之前，先用 <a href="../archicad-addon/#SaveProject">SaveProject</a> 保存项目。',
    'Found something else the Archicad API cannot do? Say so in an issue, with the DevKit headers you checked, and it is added here. <a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues/new/choose">Open an issue</a>':
        '发现了 Archicad API 做不到的其他事情？请在 issue 中说明，并写出你查过的 DevKit 头文件，它就会被添加到这里。<a href="https://github.com/ENZYME-APD/tapir-archicad-automation/issues/new/choose">提交 issue</a>',

    // The rows: written by tools/generate_limits_page.py from docs/limits/rows/. Do not edit below this line.

    // Elements
    'Elements': '元素',
    'Explode an element into its parts, as Edit &gt; Reshape &gt; Explode into Current View does':
        '像 Edit &gt; Reshape &gt; Explode into Current View 那样把元素分解为各个部分',
    'Anchor the sill or header of a window or door to the project zero or to a reference level':
        '将窗或门的窗台或过梁定位到项目零点或参考标高',
    'Anchor it to a story with <code>verticalLink</code> <code>SillToStory</code> or <code>HeaderToStory</code> in <a href="../archicad-addon/#ModifyWindows">ModifyWindows</a> or <a href="../archicad-addon/#ModifyDoors">ModifyDoors</a>, and work out the height from the story level (<a href="../archicad-addon/#GetStories">GetStories</a>).':
        '用 <a href="../archicad-addon/#ModifyWindows">ModifyWindows</a> 或 <a href="../archicad-addon/#ModifyDoors">ModifyDoors</a> 中的 <code>verticalLink</code> <code>SillToStory</code> 或 <code>HeaderToStory</code> 将其锚定到楼层，再根据楼层标高（<a href="../archicad-addon/#GetStories">GetStories</a>）算出高度。',
    'A camera with a name of its own, or an axonometric camera': '有自己名称的相机，或轴测相机',
    'Name the Camera Set the camera is in. For an axonometric view, set the 3D window with <a href="../archicad-addon/#Set3DProjectionSettings">Set3DProjectionSettings</a>.':
        '为相机所在的 Camera Set 命名。要得到轴测视图，请用 <a href="../archicad-addon/#Set3DProjectionSettings">Set3DProjectionSettings</a> 设置 3D 窗口。',
    'Move a camera, or make it a two-point perspective': '移动相机，或把它设为两点透视',
    'Place a new camera where it should be with <a href="../archicad-addon/#CreateCameras">CreateCameras</a> and delete the old one with <a href="../archicad-addon/#DeleteElements">DeleteElements</a>; set the two-point perspective in Archicad’s Camera Settings. <a href="../archicad-addon/#ModifyCameras">ModifyCameras</a> changes the height, view cone, roll angle, sun, pen and wait frames of a camera.':
        '用 <a href="../archicad-addon/#CreateCameras">CreateCameras</a> 在需要的位置放置新相机，并用 <a href="../archicad-addon/#DeleteElements">DeleteElements</a> 删除旧相机；两点透视请在 Archicad 的相机设置中设定。<a href="../archicad-addon/#ModifyCameras">ModifyCameras</a> 可更改相机的高度、视锥、滚转角、太阳、笔和等待帧。',
    'Rename a Camera Set, or make another Camera Set the active one': '重命名 Camera Set，或让另一个 Camera Set 成为活动的',
    'Rename it and make it active in Archicad. <a href="../archicad-addon/#CreateCameraSets">CreateCameraSets</a> names a new Camera Set and makes it the active one (<code>isActive</code>).':
        '请在 Archicad 中重命名并激活它。<a href="../archicad-addon/#CreateCameraSets">CreateCameraSets</a> 为新的 Camera Set 命名并使其成为活动的（<code>isActive</code>）。',
    'Remove one direction of a trim between two roofs or shells that trim each other': '只删除两个相互修剪的屋顶或壳体之间修剪的一个方向',
    'Remove the trim with <a href="../archicad-addon/#RemoveElementTrims">RemoveElementTrims</a>, which removes both directions, then trim the other direction again with <a href="../archicad-addon/#TrimElements">TrimElements</a>.':
        '用 <a href="../archicad-addon/#RemoveElementTrims">RemoveElementTrims</a> 删除修剪（会删除两个方向），然后用 <a href="../archicad-addon/#TrimElements">TrimElements</a> 重新修剪另一个方向。',
    'Switch a mesh\'s cover fill to the fill of its surface material (Vectorial 3D Hatch)':
        '将网面的覆盖填充切换为其表面材质的填充（矢量 3D 填充图案）',
    'Read it as <code>floorFill.use3DHatching</code> with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and set it in the Mesh Settings dialog.':
        '用 <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 读取 <code>floorFill.use3DHatching</code>，并在网面设置对话框中设置。',
    'Read or set the joint type (Vertical Cut and the others) and the dx offset of a stair structure':
        '读取或设置楼梯结构的连接类型（Vertical Cut 等）和 dx 偏移',
    'Change the baseline of an existing stair (move a flight end, a landing or a winder) and keep its GUID':
        '更改现有楼梯的基线（移动梯段端点、休息平台或转角踏步），并保留其 GUID',
    'Recreate the stair on the new baseline with <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a>, which keeps its settings, Element ID, classifications, categories, properties and solid element operations, and returns the old and the new GUID. Its labels are lost.':
        '用 <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a> 在新基线上重新创建楼梯，它会保留楼梯的设置、Element ID、分类、类别、属性和实体元素操作，并返回旧的和新的 GUID。楼梯的标签会丢失。',
    'Set the left and right boundaries or the walking line of a stair (a custom outline, or a walking line off the middle of the flight)':
        '设置楼梯的左右边界或行走线（自定义轮廓，或不在梯段中间的行走线）',
    'Archicad lays them out from the baseline and the flight width: change the baseline with <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a> or the flight width with <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>. The walking line stays in the middle of the flight. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them.':
        'Archicad 根据基线和梯段宽度生成它们：用 <a href="../archicad-addon/#RecreateStairs">RecreateStairs</a> 更改基线，或用 <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> 更改梯段宽度。行走线始终位于梯段中间。<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 可以读取它们。',
    'Show the stair numbering or the UP/DOWN text in the reflected ceiling plan display of a stair':
        '在楼梯的反射天花平面图显示中显示编号或 UP/DOWN 文本',
    'Set them in the stair settings in Archicad. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> answers an error that names the setting Archicad kept and puts the stair back as it was, and <a href="../archicad-addon/#CreateStairs">CreateStairs</a> refuses such a new stair; the break line and the floor plan display are written.':
        '请在 Archicad 的楼梯设置中设置。<a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> 会返回一个错误，指出 Archicad 保留的设置，并将楼梯恢复原样；折断线和平面图显示会被写入。<a href="../archicad-addon/#CreateStairs">CreateStairs</a> 会拒绝这样的新楼梯。',
    'Read or change the GDL parameters of the symbols of a placed stair (grid, break mark, walking line, numbering, UP/DOWN text, description)':
        '读取或更改已放置楼梯的符号(网格、折断标记、行走线、编号、UP/DOWN 文本、说明)的 GDL 参数',
    'Change them in the stair settings in Archicad. For new stairs, set them in the Stair tool defaults with <a href="../archicad-addon/#SetStairSymbolParametersOfDefaults">SetStairSymbolParametersOfDefaults</a> before <a href="../archicad-addon/#CreateStairs">CreateStairs</a>; <a href="../archicad-addon/#GetStairSymbolParametersOfDefaults">GetStairSymbolParametersOfDefaults</a> reads those defaults.':
        '请在 Archicad 的楼梯设置中更改。对于新楼梯，请在 <a href="../archicad-addon/#CreateStairs">CreateStairs</a> 之前用 <a href="../archicad-addon/#SetStairSymbolParametersOfDefaults">SetStairSymbolParametersOfDefaults</a> 在楼梯工具的默认设置中设置；<a href="../archicad-addon/#GetStairSymbolParametersOfDefaults">GetStairSymbolParametersOfDefaults</a> 读取这些默认设置。',
    'Turn off the finishes of a stair (finishVisible false)': '关闭楼梯的饰面（finishVisible false）',
    'Hide the treads and risers of each part with visible false in treads and risers of <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>; the stair keeps finishVisible true. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> with finishVisible false answers an error and puts the stair back as it was, and <a href="../archicad-addon/#CreateStairs">CreateStairs</a> refuses such a new stair.':
        '用 <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> 的 treads 和 risers 中的 visible false 隐藏每个部分的踏板和踢板；楼梯保持 finishVisible true。带 finishVisible false 的 <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> 会返回错误并将楼梯恢复原样。<a href="../archicad-addon/#CreateStairs">CreateStairs</a> 会拒绝这样的新楼梯。',
    'Set the uniform stringers of a stair (uniformLeftRightSideSupports), a connection line pen of its own in a monolithic structure symbol, or the side fill, surface uniform drainings or bottom oversize of a monolithic structure':
        '设置楼梯的统一梯梁（uniformLeftRightSideSupports）、整体结构符号中连接线自己的画笔，或整体结构的侧面填充、表面、统一排水或底部加大量',
    'Archicad sets these itself: it turns uniformLeftRightSideSupports off when one stringer of a flight or landing is changed alone (change both with the same values in structures of <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>), draws the connection line with the connection detail line pen (give connectionDetailLinePen), and takes the side fill and surface of a monolith from its building material and surfaces. <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> and <a href="../archicad-addon/#SetElementFields">SetElementFields</a> answer such a value as an error, and <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> puts the stair back as it was.':
        '这些由 Archicad 自己设置：单独更改梯段或平台的一侧梯梁时，它会关闭 uniformLeftRightSideSupports（请在 <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> 的 structures 中用相同的值同时更改两侧），用连接细部线的画笔绘制连接线（请给出 connectionDetailLinePen），并从整体结构的建筑材料和表面中取得其侧面填充和表面。<a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> 和 <a href="../archicad-addon/#SetElementFields">SetElementFields</a> 对这样的值返回错误，<a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> 会将楼梯恢复原样。',
    'Read which slab or stair edge a railing is linked to, or link a railing to one': '读取栏杆关联到哪个楼板或楼梯的边缘，或将栏杆关联到某个边缘',
    'Read the slab\'s outline with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and create a static railing along the edge with <a href="../archicad-addon/#CreateRailings">CreateRailings</a>. When the slab changes, delete the railing and create it again.':
        '用 <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 读取楼板的轮廓，再用 <a href="../archicad-addon/#CreateRailings">CreateRailings</a> 沿该边缘创建静态栏杆。楼板改变时，删除栏杆并重新创建。',
    'List the hidden top rail of a railing segment with the segment’s other components': '列出栏杆段中已隐藏的顶部扶手以及该段的其他构件',
    'Keep the top rail’s id from <a href="../archicad-addon/#GetSubelementsOfHierarchicalElements">GetSubelementsOfHierarchicalElements</a> before hiding it: <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> still take that id.':
        '在隐藏顶部扶手之前，用 <a href="../archicad-addon/#GetSubelementsOfHierarchicalElements">GetSubelementsOfHierarchicalElements</a> 记下它的 id：<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 和 <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> 仍然接受这个 id。',
    'Set the top and bottom offsets of the panels and baluster sets of a railing pattern, its baluster model, the inner post model of a railing’s default segment, or inner posts that do not stretch with their pattern':
        '设置栏杆图案中面板和栏杆柱组的顶部和底部偏移、其栏杆柱模型、栏杆默认段的中间立柱模型，或不随图案伸缩的中间立柱',
    'For the inner post model, change the pattern of segment 0 with <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> (segments[].pattern.innerPost): the default segment’s inner post model follows it. Nothing yet for the others.':
        '对于中间立柱模型，请用 <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> 更改段 0 的图案 (segments[].pattern.innerPost)：默认段的中间立柱模型会跟随它。其他项目暂无办法。',
    'Set the direct fillet of a railing node’s rail connection models': '设置栏杆节点的栏杆连接模型的直接圆角',
    'Nothing yet: <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> sets the other settings of the rail connection models and reports the direct fillet as not kept.':
        '暂无办法：<a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> 会设置连接模型的其他参数，并报告直接圆角未被保留。',
    'Set the handrail models of a railing’s default segment, the models of the rails and handrails added to a segment, or show a segment’s default rail or handrail through its model':
        '设置栏杆默认分段的扶手模型、分段中新增栏杆和扶手的模型，或通过模型显示分段的默认栏杆或扶手',
    'Change the rails and handrails a segment has with <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> (<code>segments[].rails</code> and <code>handrails</code>), and its default rail and handrail models with <code>railModel</code> and <code>handrailModel</code>.':
        '用 <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a>（<code>segments[].rails</code> 和 <code>handrails</code>）修改分段已有的栏杆和扶手，用 <code>railModel</code> 和 <code>handrailModel</code> 修改其默认模型。',
    'Choose the library part of the rail ends or rail connections of a railing node model': '选择节点模型的栏杆端部或栏杆连接的库部件',
    'Create the railing from a favorite or from a railing that already uses that library part, with <code>favoriteName</code> or <code>templateElementId</code> of <a href="../archicad-addon/#CreateRailings">CreateRailings</a>.':
        '从收藏夹或已使用该库部件的栏杆创建栏杆，使用 <a href="../archicad-addon/#CreateRailings">CreateRailings</a> 的 <code>favoriteName</code> 或 <code>templateElementId</code>。',
    'Give the default segment of a railing on a Right reference line a lateral offset with the sign written':
        '为参考线在右侧的栏杆默认分段设置与所写符号相同的横向偏移',
    'Write the offset with the opposite sign: Archicad stores it negated on a Right reference line. <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> reports the stored value.':
        '请用相反的符号写入偏移：参考线在右侧时 Archicad 以相反符号保存。<a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> 会返回保存的值。',
    'Turn off the automatic story visibility of a railing, so the stories it is shown on can be set':
        '关闭栏杆的自动楼层可见性，以便设置它显示在哪些楼层',
    'Set a label’s optimised position, “use text pen as uniform pen” of a symbol label, or a perpendicular text direction':
        '设置标签的优化位置、符号标签的“use text pen as uniform pen”，或垂直的文字方向',
    'Set the text direction (parallel, horizontal, vertical or a custom angle) with textWay in <a href="../archicad-addon/#CreateLabels">CreateLabels</a> and <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a>. When the symbol label’s library part has a parameter for the other two, set it with <a href="../archicad-addon/#SetGDLParametersOfElements">SetGDLParametersOfElements</a>; otherwise set them in the Label tool settings or a favorite, and create the labels with favoriteName.':
        '用 <a href="../archicad-addon/#CreateLabels">CreateLabels</a> 和 <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a> 中的 textWay 设置文字方向（平行、水平、垂直或自定义角度）。如果符号标签的库部件有对应另外两项的参数，请用 <a href="../archicad-addon/#SetGDLParametersOfElements">SetGDLParametersOfElements</a> 设置；否则请在标签工具设置或某个收藏中设置，并用 favoriteName 创建标签。',
    'Set the offset of a Symbol label’s symbol, link it to another home story, turn its All Relevant Stories off again, or switch its light on':
        '设置符号标签的符号偏移、将其链接到另一个主楼层、再次关闭其“所有相关楼层”，或打开其灯光',
    'Set the symbol’s mirroring, angle, level, size, fixed hotspot, fixed angle and the stories it is shown on with symbolStyle in <a href="../archicad-addon/#CreateLabels">CreateLabels</a> and <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a>, and the offset and the home story in the label’s settings in Archicad. The two commands fail an item that gives them, and ModifyLabels puts the label back as it was.':
        '用 <a href="../archicad-addon/#CreateLabels">CreateLabels</a> 和 <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a> 中的 symbolStyle 设置符号的镜像、角度、标高、尺寸、固定热点、固定角度以及显示它的楼层，在 Archicad 的标签设置中设置偏移和主楼层。这两个命令会使给出它们的项失败，ModifyLabels 会把标签恢复原样。',
    'Set the Floor Plan Display, Show Projection, uncut and overhead lines or the cut line type of a mesh':
        '设置网面的 Floor Plan Display、Show Projection、未剖切线和上方线，或剖切线的线型',
    'Read or set the floor plan symbol of a railing: its break mark, which symbol components it shows, their 2D attributes and the symbol overrides':
        '读取或设置栏杆的平面图符号：其折断线、显示哪些符号构件、它们的二维属性以及符号覆盖',
    'Give a curtain wall panel class whose panels are library part objects an outer, inner or edge surface':
        '为面板是库部件对象的幕墙面板类设置外侧、内侧或边缘表面',
    'Set the surfaces in the curtain wall panel settings in Archicad. <a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a> answers an error that names the surface Archicad did not keep and puts the curtain wall back as it was; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> tells such a class by its <code>hasLibraryPart</code>.':
        '请在 Archicad 的幕墙面板设置中设置表面。<a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a> 会返回一个错误，指出 Archicad 未保留的表面，并将幕墙恢复原样；<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 通过 <code>hasLibraryPart</code> 标明这样的类。',
    'Make a curtain wall panel class whose panels are generic panels, without a library part':
        '创建一个幕墙面板类，其面板是不带库部件的通用面板',
    'Keep the library part the panel classes of a new curtain wall have: it is Archicad\'s plain panel. <a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a> sets its thickness, or gives the class another library part; for a Generic class it answers an error and puts the curtain wall back as it was.':
        '保留新幕墙的面板类所带的库部件：它就是 Archicad 的普通面板。<a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a> 可设置其厚度，或为该类指定其他库部件；对于 Generic 类，该命令返回错误并将幕墙恢复原状。',
    'Create a radial dimension of an arc, a circle, a curved wall or a curved slab edge': '为圆弧、圆、弧形墙或弧形楼板边缘创建半径标注',
    'Place the radial dimension in Archicad and read it with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a>, which returns how Archicad stored it. Those readings are what a create command needs.':
        '在 Archicad 中放置半径标注，再用 <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 读取它，它会返回 Archicad 存储该标注的方式。创建命令需要的正是这些读数。',
    'Move a window or door into another wall': '把窗或门移到另一面墙中',
    'Delete it and create it in the other wall with <a href="../archicad-addon/#CreateWindows">CreateWindows</a> or <a href="../archicad-addon/#CreateDoors">CreateDoors</a>; a favorite (<code>favoriteName</code>) gives it the same settings.':
        '删除它，然后用 <a href="../archicad-addon/#CreateWindows">CreateWindows</a> 或 <a href="../archicad-addon/#CreateDoors">CreateDoors</a> 在另一面墙中重新创建；收藏夹（<code>favoriteName</code>）可赋予它相同的设置。',
    'Turn a straight or trapezoid wall into a polygonal one, or back': '将直墙或梯形墙变为多边形墙，或反过来',
    'Create the new wall with <a href="../archicad-addon/#CreateWalls">CreateWalls</a> (<code>geometryType</code> <code>Polygonal</code> and <code>polygonOutline</code>) and delete the old one with <a href="../archicad-addon/#DeleteElements">DeleteElements</a>. <a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> changes the outline of a wall that is already polygonal.':
        '用 <a href="../archicad-addon/#CreateWalls">CreateWalls</a>（<code>geometryType</code> <code>Polygonal</code> 和 <code>polygonOutline</code>）创建新墙，再用 <a href="../archicad-addon/#DeleteElements">DeleteElements</a> 删除旧墙。对于已经是多边形的墙，<a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> 可以修改其轮廓。',
    'Move a skylight onto another roof or shell': '把天窗移到另一个屋顶或壳体上',
    'Delete it and create it on the other roof or shell with <a href="../archicad-addon/#CreateSkylights">CreateSkylights</a>.':
        '删除它，然后用 <a href="../archicad-addon/#CreateSkylights">CreateSkylights</a> 在另一个屋顶或壳体上重新创建。',
    'Turn an automatic zone into a manual one': '把自动区域改为手动区域',
    'Delete the zone and create it again as a manual zone, from its polygon, with <a href="../archicad-addon/#CreateZones">CreateZones</a>.':
        '删除该区域，然后用 <a href="../archicad-addon/#CreateZones">CreateZones</a> 按其多边形重新创建为手动区域。',
    'Test whether an automatic zone would find a closed boundary at a point, without placing one':
        '在不放置区域的情况下，检查自动区域在某一点能否找到闭合边界',
    'Place the zone with <a href="../archicad-addon/#CreateZones">CreateZones</a> (<code>geometry.referencePosition</code>), see whether Archicad accepts it, and delete it again. A script can estimate gaps beforehand from the walls and columns of <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and their <code>zoneRel</code>, but that is its own guess, not Archicad\'s answer.':
        '用 <a href="../archicad-addon/#CreateZones">CreateZones</a>（<code>geometry.referencePosition</code>）放置区域，看 Archicad 是否接受，然后再将其删除。脚本可以事先根据 <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 中的墙和柱及其 <code>zoneRel</code> 估计缺口，但那只是它自己的猜测，不是 Archicad 的答案。',
    'Change the height of a slanted curtain wall': '修改倾斜幕墙的高度',
    'Create it again with <a href="../archicad-addon/#CreateCurtainWalls">CreateCurtainWalls</a>, with its <code>angle</code> and the new <code>height</code>.':
        '用 <a href="../archicad-addon/#CreateCurtainWalls">CreateCurtainWalls</a> 重新创建，给出其 <code>angle</code> 和新的 <code>height</code>。',
    'Change the surface of a curtain wall’s corner frames, or flip its default junction and accessory':
        '修改幕墙转角框架的表面，或翻转其默认连接件和附件',
    'The surface is kept when the corner frames’ library part has one of its own: give them such a frame part first (<code>cornerFrameClass.libraryPart</code> of <a href="../archicad-addon/#ModifyCurtainWalls">ModifyCurtainWalls</a>), then <code>cornerFrame.surfaceId</code>. Flip the junction and accessory in the curtain wall’s settings in Archicad.':
        '当转角框架的库部件带有自己的表面时，表面会被保留：请先为其指定这样的框架部件（<a href="../archicad-addon/#ModifyCurtainWalls">ModifyCurtainWalls</a> 的 <code>cornerFrameClass.libraryPart</code>），再设置 <code>cornerFrame.surfaceId</code>。连接件和附件请在 Archicad 的幕墙设置中翻转。',
    'Change where a curtain wall’s boundary frames sit or how its junctions are placed': '修改幕墙边界框架的位置或其连接件的放置方式',
    'Change them in the curtain wall’s settings in Archicad; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them.':
        '请在 Archicad 的幕墙设置中修改；<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 可读取它们。',
    'Move the lines or the arc of an angle dimension': '移动角度标注的线或弧',
    'Delete it and create it again with <a href="../archicad-addon/#CreateAngleDimensions">CreateAngleDimensions</a>.':
        '删除它，然后用 <a href="../archicad-addon/#CreateAngleDimensions">CreateAngleDimensions</a> 重新创建。',
    'Change the Static dimension checkbox or the layered element options (total, core, reference line) of a linear dimension':
        '更改线性标注的“静态标注”复选框或多层构件选项（总厚度、核心、参考线）',
    'For a static dimension, give coordinates as its witness points in <a href="../archicad-addon/#CreateAssociativeDimensions">CreateAssociativeDimensions</a>; for an associative one, give elements. Change the layered element options in Archicad, in the Dimension Settings of the selected dimensions.':
        '要得到静态标注，请在 <a href="../archicad-addon/#CreateAssociativeDimensions">CreateAssociativeDimensions</a> 中以坐标作为标注点；要得到关联标注，请给出构件。多层构件选项请在 Archicad 中所选标注的标注设置里更改。',
    'Give the texts of a level or radial dimension a leader line': '为标高标注或半径标注的文字添加引线',
    'Read the text height, text pen and font of a Dimension favorite': '读取标注收藏夹的文字高度、文字画笔和字体',
    'Place a dimension with the favorite in Archicad and read its text settings with <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a>. <a href="../archicad-addon/#GetFavoriteSettings">GetFavoriteSettings</a> returns the favorite\'s line pen, marker and text placement.':
        '请在 Archicad 中用该收藏夹放置一个标注，再用 <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 读取其文字设置。<a href="../archicad-addon/#GetFavoriteSettings">GetFavoriteSettings</a> 返回收藏夹的线条画笔、标记和文字位置。',
    'Set the position or the offset of a stair\'s walking line': '设置楼梯行走线的位置或偏移',
    'Read or set how a grid element is shown in sections, elevations and interior elevations: its vertical extent and its markers at the top and bottom':
        '读取或设置轴网元素在剖面、立面和室内立面中的显示方式：其竖向范围以及顶部和底部的标记',
    'Select the grid elements in Archicad and set it for all of them at once in their settings dialog.':
        '在 Archicad 中选择这些轴网元素，并在其设置对话框中一次性为所有元素设置。',
    'Set the hole defaults of a beam: the shape, contour, size and level its new holes start from':
        '设置梁的洞口默认值：新洞口起始的形状、轮廓、尺寸和标高',
    'Place the holes themselves with holes in <a href="../archicad-addon/#CreateBeams">CreateBeams</a> and <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a>, each with its own shape, size and contour. The two commands fail an item with holeDefaults and name the fields; ModifyBeams puts the beam back.':
        '用 <a href="../archicad-addon/#CreateBeams">CreateBeams</a> 和 <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a> 中的 holes 直接放置洞口，每个洞口都有自己的形状、尺寸和轮廓。这两个命令会让带 holeDefaults 的条目失败并指出字段；ModifyBeams 会把梁恢复原状。',
    'Set the default edge type of a shell, or turn the profile of an extruded shell in its plane':
        '设置壳体的默认边类型，或在其平面内旋转拉伸壳体的轮廓',
    'Set them in the Shell Settings in Archicad. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads both (defaultEdgeType, shapeDirection); <a href="../archicad-addon/#CreateShells">CreateShells</a> and <a href="../archicad-addon/#ModifyShells">ModifyShells</a> fail an item that gives them and name the fields; ModifyShells puts the shell back.':
        '请在 Archicad 的壳体设置中设置。<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 可读取两者（defaultEdgeType、shapeDirection）；<a href="../archicad-addon/#CreateShells">CreateShells</a> 和 <a href="../archicad-addon/#ModifyShells">ModifyShells</a> 会让给出它们的条目失败并指出字段；ModifyShells 会把壳体恢复原状。',
    'Set the contour line weight of a hatch': '设置填充的轮廓线粗细',
    'Give the contour a pen with the weight you need with contourPenIndex in <a href="../archicad-addon/#CreateHatches">CreateHatches</a> or <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a>. Both fail an item with contourPenWeight and name it; ModifyHatches puts the hatch back.':
        '用 <a href="../archicad-addon/#CreateHatches">CreateHatches</a> 或 <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a> 中的 contourPenIndex 给轮廓指定一支所需粗细的画笔。两者都会让带 contourPenWeight 的条目失败并指出它；ModifyHatches 会把填充恢复原状。',
    'Make the treads of a stair custom, or give them a custom vertical offset': '把楼梯的踏板设为自定义，或给它们自定义的竖向偏移',
    'Edit the treads in Archicad. The offset of the treads (offset in treads) and their library part (libraryPartGuid) are set with <a href="../archicad-addon/#CreateStairs">CreateStairs</a> and <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a>; the two commands fail an item with isCustom or zOffset in treads and name the fields; ModifyStairs puts the stair back.':
        '请在 Archicad 中编辑踏板。踏板的偏移（treads 中的 offset）及其库部件（libraryPartGuid）可用 <a href="../archicad-addon/#CreateStairs">CreateStairs</a> 和 <a href="../archicad-addon/#ModifyStairs">ModifyStairs</a> 设置；这两个命令会让 treads 中带 isCustom 或 zOffset 的条目失败并指出字段；ModifyStairs 会把楼梯恢复原状。',
    'Read the voltage drop of an electrical circuit in volts or percent': '以伏特或百分比读取电路的电压降',
    'Work it out yourself from the circuit\'s <code>demandLoad</code>, <code>voltage</code> and <code>estimatedCableLength</code> in <a href="../archicad-addon/#GetElectricalCircuits">GetElectricalCircuits</a> and the <code>crossSectionalArea</code> of its wiring type in <a href="../archicad-addon/#GetElectricalProjectSettings">GetElectricalProjectSettings</a>; for one phase about 2 × length × current (<code>demandLoad</code> / <code>voltage</code>) × 0.0175 / area volts for copper. The <code>voltageDrop</code> Archicad gives is not one.':
        '自行计算：用 <a href="../archicad-addon/#GetElectricalCircuits">GetElectricalCircuits</a> 中电路的 <code>demandLoad</code>、<code>voltage</code> 和 <code>estimatedCableLength</code>，以及 <a href="../archicad-addon/#GetElectricalProjectSettings">GetElectricalProjectSettings</a> 中其布线类型的 <code>crossSectionalArea</code>；单相铜线约为 2 × 长度 × 电流 (<code>demandLoad</code> / <code>voltage</code>) × 0.0175 / 截面积 伏特。Archicad 给出的 <code>voltageDrop</code> 并不是电压降。',
    'Give a line, arc, circle, spline or polyline a pen weight of its own, overriding the weight of its pen':
        '给直线、圆弧、圆、样条曲线或多段线设置自己的笔宽，替代其画笔的笔宽',
    'Give it a pen that has the weight wanted, with <code>linePenIndex</code> of <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> or of the commands that create it; the weight of each pen is set in the project’s pen set. <a href="../archicad-addon/#CreatePolylines">CreatePolylines</a> fails a polyline given a <code>penWeightMm</code> Archicad does not keep.':
        '用 <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> 或创建它的命令的 <code>linePenIndex</code> 给它一支具有所需笔宽的画笔；每支画笔的笔宽在项目的画笔集中设置。<a href="../archicad-addon/#CreatePolylines">CreatePolylines</a> 会让 Archicad 不保留其 <code>penWeightMm</code> 的多段线失败。',
    'Arrowheads on a circle': '在圆上加箭头',
    'Draw an arc with <a href="../archicad-addon/#CreateArcs">CreateArcs</a>, or a polyline, with the arrowheads: a circle has no ends. <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> answers an error for a circle given <code>startArrow</code>, <code>endArrow</code> or <code>linkedArrowAttributes</code> that Archicad did not keep, and puts the circle back.':
        '用 <a href="../archicad-addon/#CreateArcs">CreateArcs</a> 画带箭头的圆弧，或画多段线：圆没有端点。对 Archicad 没有保留其 <code>startArrow</code>, <code>endArrow</code> 或 <code>linkedArrowAttributes</code> 的圆，<a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> 返回错误，并将圆恢复原样。',
    'Change a placed railing pattern, post or baluster on its own: its library part, frame, distribution or position':
        '单独更改栏杆中已放置的图案、立柱或栏杆柱：其库部件、框架、分布或位置',
    'Change the model Archicad makes them from with <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a>: <code>segments[].pattern</code> (or <code>defaultSegment.pattern</code>) for the patterns and balusters of a segment, <code>nodes[].post</code> for the posts of a node.':
        '用 <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> 更改 Archicad 生成它们所依据的模型：段的图案和栏杆柱用 <code>segments[].pattern</code>（或 <code>defaultSegment.pattern</code>），节点的立柱用 <code>nodes[].post</code>。',
    'Distort the cover fill of a roof or shell, or set the inner radius of a radial one': '扭曲屋顶或壳体的覆盖填充，或设置径向填充的内半径',
    'Set the orientation type and the other cover fill settings with floorFill in <a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> or <a href="../archicad-addon/#ModifyShells">ModifyShells</a>, which answer an error naming <code>matrix00</code>–<code>matrix11</code> or <code>innerRadius</code> when Archicad did not keep them, with the rest of the item written, and distort the fill in Archicad.':
        '用 <a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> 或 <a href="../archicad-addon/#ModifyShells">ModifyShells</a> 的 floorFill 设置方向类型和其他覆盖填充设置；Archicad 未保留时它们会返回指明 <code>matrix00</code>&ndash;<code>matrix11</code> 或 <code>innerRadius</code> 的错误，并写入给出的其余设置；请在 Archicad 中扭曲填充。',
    'Set the text layer, the default text, the leader line points or the 3D placement of a dimension, or its measured value':
        '设置尺寸标注文字的图层、默认文字、引线点或三维位置，或其测量值',
    'The text of a dimension is on the dimension\'s layer: move the dimension to another layer with <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> (layerIndex). Write a witness point\'s own text with the dimension commands, and a leader line where Archicad has one (linear and angle dimensions). <a href="../archicad-addon/#SetElementFields">SetElementFields</a> answers an error naming each of these fields, and the dimension reads back as it was.':
        '尺寸标注的文字位于尺寸标注的图层上：将尺寸标注移到另一个图层（SetDetailsOfElements 的 layerIndex）。用尺寸标注命令写入测量点自己的文字，在 Archicad 有引线的地方（线性和角度标注）写入引线。<a href="../archicad-addon/#SetElementFields">SetElementFields</a> 返回一个指名这些字段的错误，尺寸标注保持原样。',
    'Hide the arrowhead of the leader line of a dimension text or a label in Archicad 29':
        '在 Archicad 29 中隐藏尺寸标注文字或标签的引线箭头',
    'Switch the arrowhead off in the settings dialog in Archicad, or make it small with <code>arrowSize</code> of <a href="../archicad-addon/#ModifyAngleDimensions">ModifyAngleDimensions</a> or <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a>. Both fail an item that gives <code>arrowVisible</code> <code>false</code> and Archicad does not keep it, naming it.':
        '在 Archicad 的设置对话框中关闭箭头，或用 <a href="../archicad-addon/#ModifyAngleDimensions">ModifyAngleDimensions</a> 或 <a href="../archicad-addon/#ModifyLabels">ModifyLabels</a> 的 <code>arrowSize</code> 将其缩小。如果 Archicad 未保留 <code>arrowVisible</code> <code>false</code>，两者都会使该项失败并指出它。',
    'Set the GDL parameters of a railing\'s posts, for example after changing their library part':
        '设置栏杆立柱的 GDL 参数，例如在更换其库部件之后',
    'Set the posts up in Archicad in one railing or a Railing favorite, and create the railings from it with <a href="../archicad-addon/#CreateRailings">CreateRailings</a> (<code>favoriteName</code> or <code>templateElementId</code>). <a href="../archicad-addon/#GetGDLParametersOfElements">GetGDLParametersOfElements</a> reads the parameters of the placed posts.':
        '在 Archicad 中用一个栏杆或栏杆收藏夹设置好立柱，再用 <a href="../archicad-addon/#CreateRailings">CreateRailings</a>（<code>favoriteName</code> 或 <code>templateElementId</code>）由它创建栏杆。<a href="../archicad-addon/#GetGDLParametersOfElements">GetGDLParametersOfElements</a> 可读取已放置立柱的参数。',
    'Give one edge of a shell its own surface': '为壳体的一条边指定单独的表面',
    'Set the side surface of the whole shell with sideMaterial in <a href="../archicad-addon/#ModifyShells">ModifyShells</a>. <a href="../archicad-addon/#ModifyShells">ModifyShells</a> answers an error for edgeMaterials that Archicad did not keep, with the rest of the item written.':
        '用 <a href="../archicad-addon/#ModifyShells">ModifyShells</a> 的 sideMaterial 设置整个壳体的侧面表面。对于 Archicad 未保留的 edgeMaterials，<a href="../archicad-addon/#ModifyShells">ModifyShells</a> 会返回错误，并写入给出的其余设置。',
    'Switch a railing node between static and associative (<code>isStatic</code>)':
        '在静态和关联之间切换栏杆节点（<code>isStatic</code>）',
    'Nothing: a railing <a href="../archicad-addon/#CreateRailings">CreateRailings</a> makes is static; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads <code>isStatic</code> of each node.':
        '无：<a href="../archicad-addon/#CreateRailings">CreateRailings</a> 创建的栏杆是静态的；<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 读取每个节点的 <code>isStatic</code>。',
    'In Archicad 26, change one node or segment of a placed railing (its post offset, visible post count, rail end and rail connection models, height or offsets)':
        '在 Archicad 26 中更改已放置栏杆的单个节点或分段（立柱偏移、可见立柱数、扶手端部和扶手连接模型、高度或偏移）',
    'Change it by hand in the settings of the railing in Archicad 26, or use Archicad 28 or later, which keeps it. <a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> says when Archicad 26 kept nothing and leaves the railing as it was.':
        '在 Archicad 26 中手动在栏杆设置里更改，或使用会保留这些值的 Archicad 28 或更高版本。Archicad 26 未保留任何值时，<a href="../archicad-addon/#ModifyRailings">ModifyRailings</a> 会说明，并保持栏杆原样。',
    'Set linkToSettings.newCreationMode of an existing roof or shell': '设置现有屋顶或壳体的 linkToSettings.newCreationMode',
    'Set the home story link with linkToSettings.homeStoryDifference in <a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> or <a href="../archicad-addon/#ModifyShells">ModifyShells</a>: newCreationMode only tells Archicad how to read the home story of an element being created. Both answer an error for a newCreationMode Archicad did not keep, with the rest of the item written.':
        '用 <a href="../archicad-addon/#ModifyRoofs">ModifyRoofs</a> 或 <a href="../archicad-addon/#ModifyShells">ModifyShells</a> 的 linkToSettings.homeStoryDifference 设置与所属楼层的链接：newCreationMode 只告诉 Archicad 如何读取正在创建的元素的所属楼层。对于 Archicad 未保留的 newCreationMode，两者都会返回错误，并写入给出的其余设置。',
    'Set a camera\'s Bezier direction in its path, or make it the active camera of the path':
        '设置相机在其路径中的贝塞尔方向，或将其设为路径的活动相机',
    'Archicad computes the Bezier direction from the cameras of the path: place the cameras with <a href="../archicad-addon/#CreateCameras">CreateCameras</a>, and <a href="../archicad-addon/#GetCameras">GetCameras</a> reads it. <a href="../archicad-addon/#SetElementFields">SetElementFields</a> answers an error naming each of these fields, and the camera reads back as it was.':
        'Archicad 根据路径中的相机计算贝塞尔方向：用 <a href="../archicad-addon/#CreateCameras">CreateCameras</a> 放置相机，<a href="../archicad-addon/#GetCameras">GetCameras</a> 读取它。<a href="../archicad-addon/#SetElementFields">SetElementFields</a> 返回一个指名这些字段的错误，相机保持原样。',
    'Change the creation mode of the home story link (linkToSettings.newCreationMode) of a placed beam, column, mesh or zone':
        '更改已放置的梁、柱、网面或区域的主楼层链接创建模式（linkToSettings.newCreationMode）',
    'It is an instruction for creating an element. Set the home story with <code>linkToSettings.homeStoryDifference</code> in <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a>, <a href="../archicad-addon/#ModifyColumns">ModifyColumns</a>, <a href="../archicad-addon/#ModifyMeshes">ModifyMeshes</a> or <a href="../archicad-addon/#ModifyZones">ModifyZones</a>, which Archicad keeps. These commands fail an item that gives <code>newCreationMode</code>, naming it, and put the element back.':
        '它是创建元素时的指令。请用 <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a>、<a href="../archicad-addon/#ModifyColumns">ModifyColumns</a>、<a href="../archicad-addon/#ModifyMeshes">ModifyMeshes</a> 或 <a href="../archicad-addon/#ModifyZones">ModifyZones</a> 的 <code>linkToSettings.homeStoryDifference</code> 设置主楼层，Archicad 会保留它。这些命令会使给出 <code>newCreationMode</code> 的项失败并指出它，并将元素恢复原样。',
    'Always show the reference axis of a beam on the floor plan, whatever the Model View Options say':
        '无论 Model View Options 如何设置，始终在平面图上显示梁的参考轴',
    'Show the axis through the Model View Options, and hide it on single beams with <code>showReferenceAxis</code> <code>HideAlways</code> of <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a>. <code>ShowAlways</code> fails, naming the setting.':
        '通过 Model View Options 显示参考轴，并用 <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a> 的 <code>showReferenceAxis</code> <code>HideAlways</code> 在个别梁上隐藏它。<code>ShowAlways</code> 会失败并指出该设置。',
    'Set the junction order (sequence) of a beam': '设置梁的连接顺序（sequence）',
    'Archicad numbers it itself. <a href="../archicad-addon/#ModifyBeams">ModifyBeams</a> fails an item that gives <code>junctionSequence</code>, naming it, and puts the beam back; set the junction priority of the beams\' building materials instead.':
        'Archicad 会自行编号。<a href="../archicad-addon/#ModifyBeams">ModifyBeams</a> 会使给出 <code>junctionSequence</code> 的项失败并指出它，并将梁恢复原样；请改为设置建筑材料的相交优先级。',
    'Set the connection priority (wallConnPriority) of a wall': '设置墙的连接优先级（wallConnPriority）',
    'Set the intersection priority of the wall\'s building material or composite, or <code>useCompositePriority</code> in <a href="../archicad-addon/#ModifyWalls">ModifyWalls</a>. <a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> fails an item that gives <code>connectionPriority</code>, naming it, and puts the wall back.':
        '请设置墙的建筑材料或复合结构的相交优先级，或 <a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> 的 <code>useCompositePriority</code>。<a href="../archicad-addon/#ModifyWalls">ModifyWalls</a> 会使给出 <code>connectionPriority</code> 的项失败并指出它，并将墙恢复原样。',
    'Let a skylight inherit the gables of its roof (wallCutUsing)': '让天窗继承其屋顶的山墙（wallCutUsing）',
    'Not possible through the API: <a href="../archicad-addon/#ModifySkylights">ModifySkylights</a> fails an item that changes <code>wallCutUsing</code>, naming it, and puts the skylight back. Windows and doors take it in <a href="../archicad-addon/#ModifyWindows">ModifyWindows</a> and <a href="../archicad-addon/#ModifyDoors">ModifyDoors</a>.':
        '无法通过 API 实现：<a href="../archicad-addon/#ModifySkylights">ModifySkylights</a> 会使更改 <code>wallCutUsing</code> 的项失败并指出它，并将天窗恢复原样。窗和门可在 <a href="../archicad-addon/#ModifyWindows">ModifyWindows</a> 和 <a href="../archicad-addon/#ModifyDoors">ModifyDoors</a> 中设置。',
    'Add a marker to a skylight that is already placed without one': '为已放置且没有标记的天窗添加标记',
    'Create the skylight with its marker: <code>markerLibraryPartName</code> or <code>favoriteName</code> of <a href="../archicad-addon/#CreateSkylights">CreateSkylights</a>. A marker that is there can be changed with <a href="../archicad-addon/#SetMarkerLibraryPartOfElements">SetMarkerLibraryPartOfElements</a> and <a href="../archicad-addon/#SetMarkerParametersOfElements">SetMarkerParametersOfElements</a>.':
        '创建天窗时就带上标记：使用 <a href="../archicad-addon/#CreateSkylights">CreateSkylights</a> 的 <code>markerLibraryPartName</code> 或 <code>favoriteName</code>。已有的标记可用 <a href="../archicad-addon/#SetMarkerLibraryPartOfElements">SetMarkerLibraryPartOfElements</a> 和 <a href="../archicad-addon/#SetMarkerParametersOfElements">SetMarkerParametersOfElements</a> 更改。',
    'Set the distortion (matrix) or the inner radius of the cover fill orientation of a slab': '设置楼板覆盖填充方向的变形（矩阵）或内半径',
    'Set the orientation type with <code>floorFill.orientation.type</code> in <a href="../archicad-addon/#ModifySlabs">ModifySlabs</a>, and the distortion in Archicad. <a href="../archicad-addon/#ModifySlabs">ModifySlabs</a> fails an item that gives a matrix, an origin or an inner radius Archicad does not keep, naming them, and puts the slab back.':
        '请用 <a href="../archicad-addon/#ModifySlabs">ModifySlabs</a> 的 <code>floorFill.orientation.type</code> 设置方向类型，在 Archicad 中设置变形。<a href="../archicad-addon/#ModifySlabs">ModifySlabs</a> 会使给出 Archicad 不保留的矩阵、原点或内半径的项失败并指出它们，并将楼板恢复原样。',
    'Give the fill of a hatch or the cover fill of a morph a circular distortion (inner radius)':
        '给填充或变形体的覆盖填充设置圆形变形（内半径）',
    'Set the circular distortion in Archicad. <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a> and <a href="../archicad-addon/#ModifyMorphs">ModifyMorphs</a> write the rest of the orientation (type, origin, matrix) and fail an item that gives <code>innerRadius</code>, naming it, and put the element back.':
        '请在 Archicad 中设置圆形变形。<a href="../archicad-addon/#ModifyHatches">ModifyHatches</a> 和 <a href="../archicad-addon/#ModifyMorphs">ModifyMorphs</a> 会写入方向的其余部分（类型、原点、矩阵），并使给出 <code>innerRadius</code> 的项失败并指出它，将元素恢复原样。',
    'Set the leader line points, the text or the layer of the area text of a hatch': '设置填充面积文字的引线点、文字或图层',
    'Archicad writes the area itself and keeps the area text on the hatch\'s layer. Show it, its pen, size and leader line with <code>showArea</code>, <code>areaTextPen</code>, <code>areaTextSize</code> and <code>areaTextLeaderLine</code> in <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a>, and move the text in Archicad. <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a> fails an item that gives <code>areaTextLeaderPoints</code>, <code>areaTextContent</code> or <code>areaTextLayerId</code>, naming them, and puts the hatch back.':
        'Archicad 会自行写入面积，并将面积文字放在填充的图层上。请用 <a href="../archicad-addon/#ModifyHatches">ModifyHatches</a> 的 <code>showArea</code>、<code>areaTextPen</code>、<code>areaTextSize</code> 和 <code>areaTextLeaderLine</code> 显示它并设置其画笔、大小和引线，在 Archicad 中移动文字。<a href="../archicad-addon/#ModifyHatches">ModifyHatches</a> 会使给出 <code>areaTextLeaderPoints</code>、<code>areaTextContent</code> 或 <code>areaTextLayerId</code> 的项失败并指出它们，并将填充恢复原样。',
    'Hide the cover fill or the contour of a morph on its home story': '在主楼层上隐藏变形体的覆盖填充或轮廓',
    'Show the morph on other stories with the rest of <code>showFill</code> and <code>showContour</code> in <a href="../archicad-addon/#ModifyMorphs">ModifyMorphs</a>. <a href="../archicad-addon/#ModifyMorphs">ModifyMorphs</a> fails an item that gives <code>showOnHome</code> false, naming it, and puts the morph back.':
        '请用 <a href="../archicad-addon/#ModifyMorphs">ModifyMorphs</a> 中 <code>showFill</code> 和 <code>showContour</code> 的其余项在其他楼层显示变形体。<a href="../archicad-addon/#ModifyMorphs">ModifyMorphs</a> 会使给出 <code>showOnHome</code> 为 false 的项失败并指出它，并将变形体恢复原样。',
    'Move or reshape a curtain wall’s frames, panels or segments one by one, rename their classes, change their flags, or make a segment an arc':
        '逐个移动或改变幕墙框架、面板或分段的形状，重命名其类别，修改其标志，或将分段改为弧形',
    'Change the curtain wall’s reference line, patterns and classes (<a href="../archicad-addon/#ModifyCurtainWalls">ModifyCurtainWalls</a>, <a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a>), or edit them in Archicad; <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them.':
        '请修改幕墙的参考线、图案和类别（<a href="../archicad-addon/#ModifyCurtainWalls">ModifyCurtainWalls</a>、<a href="../archicad-addon/#ModifyCurtainWallClasses">ModifyCurtainWallClasses</a>），或在 Archicad 中编辑；<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 可读取它们。',

    // Design options
    'Design options': '设计选项',
    'Read which design option, or the Main Model, is the default that new elements go to':
        '读取新元素默认放入哪个设计选项（或 Main Model）',
    'Create a temporary element, read its design option with <a href="../archicad-addon/#GetDesignOptionForElements">GetDesignOptionForElements</a>, then move it to the Main Model with <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a> (a null GUID as <code>designOptionId</code>) and delete it with <a href="../archicad-addon/#DeleteElements">DeleteElements</a>; an element in an option that is not shown cannot be deleted. Set the default with <a href="../archicad-addon/#SetDefaultDesignOption">SetDefaultDesignOption</a>.':
        '创建一个临时元素，用 <a href="../archicad-addon/#GetDesignOptionForElements">GetDesignOptionForElements</a> 读取它的设计选项，然后用 <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a> 把它移到 Main Model（<code>designOptionId</code> 用空 GUID），再用 <a href="../archicad-addon/#DeleteElements">DeleteElements</a> 删除它；位于未显示选项中的元素无法删除。用 <a href="../archicad-addon/#SetDefaultDesignOption">SetDefaultDesignOption</a> 设置默认选项。',
    'Read or change which design options the current window shows, as the eye icons of the Design Options palette do':
        '读取或更改当前窗口显示哪些设计选项，就像 Design Options 面板中的眼睛图标那样',
    'Work with saved views: read and set the combination a View Map view shows with <a href="../archicad-addon/#GetDesignOptionCombinationOfViews">GetDesignOptionCombinationOfViews</a> and <a href="../archicad-addon/#SetDesignOptionCombinationOfViews">SetDesignOptionCombinationOfViews</a>, and the options of a combination with <a href="../archicad-addon/#SetActiveDesignOptionsInCombinations">SetActiveDesignOptionsInCombinations</a>.':
        '请使用保存的视图：用 <a href="../archicad-addon/#GetDesignOptionCombinationOfViews">GetDesignOptionCombinationOfViews</a> 和 <a href="../archicad-addon/#SetDesignOptionCombinationOfViews">SetDesignOptionCombinationOfViews</a> 读取和设置 View Map 视图显示的组合，用 <a href="../archicad-addon/#SetActiveDesignOptionsInCombinations">SetActiveDesignOptionsInCombinations</a> 设置组合中的选项。',
    'Duplicate a design option or a design option set, as the duplicate button of the Design Options palette does':
        '复制设计选项或设计选项集，就像 Design Options 面板中的复制按钮那样',
    'Create the set and its options with <a href="../archicad-addon/#CreateDesignOptionSets">CreateDesignOptionSets</a> and <a href="../archicad-addon/#CreateDesignOptions">CreateDesignOptions</a>. For the elements, list them with <a href="../archicad-addon/#GetElementsOfDesignOptions">GetElementsOfDesignOptions</a>, copy them with <a href="../archicad-addon/#CopyElements">CopyElements</a> and move the copies to the new option with <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a>.':
        '用 <a href="../archicad-addon/#CreateDesignOptionSets">CreateDesignOptionSets</a> 和 <a href="../archicad-addon/#CreateDesignOptions">CreateDesignOptions</a> 创建选项集及其选项。对于元素，用 <a href="../archicad-addon/#GetElementsOfDesignOptions">GetElementsOfDesignOptions</a> 列出它们，用 <a href="../archicad-addon/#CopyElements">CopyElements</a> 复制，再用 <a href="../archicad-addon/#MoveElementsToDesignOptions">MoveElementsToDesignOptions</a> 把副本移到新选项中。',
    'Lock or colour the passive elements of design options, as the Design Options palette does':
        '锁定或着色设计选项中的被动元素，就像 Design Options 面板那样',

    // Navigator and views
    'Navigator and views': '导航器与视图',
    'Rely on the 3D window keeping exactly the size that was set': '依赖三维窗口准确保持所设置的大小',
    'Read the size again with <a href="../archicad-addon/#Get3DWindowSettings">Get3DWindowSettings</a> in a call of its own after <a href="../archicad-addon/#Set3DWindowSettings">Set3DWindowSettings</a>, and use the size you read. It can be one pixel off, most often after the first resize.':
        '在 <a href="../archicad-addon/#Set3DWindowSettings">Set3DWindowSettings</a> 之后，用单独的一次调用通过 <a href="../archicad-addon/#Get3DWindowSettings">Get3DWindowSettings</a> 重新读取大小，并使用读到的大小。它可能相差一个像素，多发生在第一次调整大小之后。',
    'Tell whether an element is cut by the 3D window\'s cutaway or a section plane': '判断一个构件是否被 3D 窗口的剖切或剖面平面切割',
    '<a href="../archicad-addon/#Get3DModelBodiesOfElements">Get3DModelBodiesOfElements</a> tells whether an element has bodies in the 3D model at all; a cut element that keeps a body is listed as present.':
        '<a href="../archicad-addon/#Get3DModelBodiesOfElements">Get3DModelBodiesOfElements</a> 可判断构件在 3D 模型中是否有实体；被切割但仍保留实体的构件显示为存在。',
    'Add an item to a publisher set': '向发布集（publisher set）添加项目',
    'Add the items in Archicad\'s Organizer, then publish the set with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.':
        '在 Archicad 的 Organizer 中添加项目，然后用 <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> 发布该集。',
    'Rename a publisher set': '重命名发布器集',
    'Rename the set in Archicad\'s Organizer. <a href="../archicad-addon/#GetPublisherSets">GetPublisherSets</a> reads the names, and <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> publishes a set by its name.':
        '在 Archicad 的管理器中重命名该集。<a href="../archicad-addon/#GetPublisherSets">GetPublisherSets</a> 读取名称，<a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> 按名称发布一个集。',
    'Change, rename or create a stored Model View Options combination': '修改、重命名或新建已保存的 Model View Options 组合',
    'Read the combinations with <a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a>; change the options of the current window with <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a>.':
        '用 <a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a> 读取这些组合；用 <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a> 修改当前窗口的选项。',
    'Identify a Model View Options combination by an id that stays the same when it is renamed':
        '用重命名后仍保持不变的 ID 来识别 Model View Options 组合',
    'Use its name: <a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a> and <a href="../archicad-addon/#FindModelViewOption">FindModelViewOption</a> take it and give the index <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a> takes. They leave <code>modelViewOptionId</code> out, as there is none.':
        '请使用其名称：<a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a> 和 <a href="../archicad-addon/#FindModelViewOption">FindModelViewOption</a> 接受名称，并返回 <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a> 使用的索引。由于没有 ID，它们不返回 <code>modelViewOptionId</code>。',
    'Change which railing components the floor plan shows (Model View Options &gt; Railing Options)':
        '更改平面图中显示的栏杆组件（Model View Options &gt; Railing Options）',
    'Save a combination with the wanted components in Archicad and switch the window to it with <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a> (modelViewOptionIndex). <a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a> reads them.':
        '在 Archicad 中保存包含所需组件的组合，然后用 <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a>（modelViewOptionIndex）将窗口切换到该组合。<a href="../archicad-addon/#GetModelViewOptionDetails">GetModelViewOptionDetails</a> 可读取它们。',
    'Create, change or import a dimension standard (Options &gt; Project Preferences &gt; Dimensions)':
        '新建、修改或导入尺寸标准 (Options &gt; Project Preferences &gt; Dimensions)',
    'Read the dimension standards with <a href="../archicad-addon/#GetDimensionStandards">GetDimensionStandards</a> (from Archicad 27) and make them in Archicad by hand. A view takes an existing one by name with <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a>.':
        '用 <a href="../archicad-addon/#GetDimensionStandards">GetDimensionStandards</a> 读取尺寸标准 (Archicad 27 起)，并在 Archicad 中手动创建。视图可用 <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a> 按名称使用已有的尺寸标准。',
    'Change the name, ID or settings of one segment of an Interior Elevation of several segments':
        '只修改多段室内立面中某一段的名称、ID 或设置',
    'Change the segment in Archicad\'s Interior Elevation Settings. <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> changes the segment of an Interior Elevation of one segment, and the settings of the Interior Elevation itself.':
        '在 Archicad 的室内立面设置中修改该段。<a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> 可修改只有一段的室内立面的该段，以及室内立面本身的设置。',
    'Change the pen, font, size, text size or visibility of an Interior Elevation\'s common marker':
        '更改室内立面图公共标记的画笔、字体、大小、文字大小或可见性',
    'Set them in Archicad\'s Interior Elevation Settings. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads them; <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> refuses a change of them and puts the Interior Elevation back as it was.':
        '请在 Archicad 的室内立面图设置中设置它们。<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 可读取它们；<a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> 会拒绝对它们的更改，并将室内立面图恢复原样。',
    'Read or set the floor plan cut plane or the structural analytical model settings saved in a view':
        '读取或设置视图中保存的平面图剖切面或结构分析模型设置',
    'Set them in the view\'s View Settings in Archicad. The project\'s floor plan cut plane can be set with <a href="../archicad-addon/#SetProjectPreferences">SetProjectPreferences</a>.':
        '请在 Archicad 中该视图的 View Settings 里设置。项目的平面图剖切面可以用 <a href="../archicad-addon/#SetProjectPreferences">SetProjectPreferences</a> 设置。',
    'Change a view’s own (custom) Model View Options, or switch a view from a combination to custom ones':
        '修改视图自有的（自定义）Model View Options，或将视图从组合切换为自定义选项',
    'Give the view a stored combination with <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a>. For a new view with custom options, set them in the window with <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a> and create the view with <a href="../archicad-addon/#CloneProjectMapItemToViewMap">CloneProjectMapItemToViewMap</a>: it stores the options of the window.':
        '用 <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a> 为视图指定已保存的组合。若要新建带自定义选项的视图，先用 <a href="../archicad-addon/#SetViewOptions">SetViewOptions</a> 在窗口中设置选项，再用 <a href="../archicad-addon/#CloneProjectMapItemToViewMap">CloneProjectMapItemToViewMap</a> 创建视图：视图会保存窗口的选项。',
    'Tell a clone folder of the View Map from a normal folder': '区分 View Map 中的克隆文件夹和普通文件夹',
    'Read the View Map with <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a>: a clone folder is an item of type <code>UndefinedItem</code> that has a <code>sourceNavigatorItemId</code>, the Project Map folder it clones. Normal folders are <code>FolderItem</code>. Archicad has no flag for it, so this rule comes from what Archicad reports, not from the API.':
        '用 <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> 读取 View Map：克隆文件夹是类型为 <code>UndefinedItem</code> 且带有 <code>sourceNavigatorItemId</code>（它所克隆的 Project Map 文件夹）的项目。普通文件夹为 <code>FolderItem</code>。Archicad 没有对应的标志，因此这条规则来自 Archicad 返回的内容，而非 API。',
    'Change the settings of an existing Layout Book subset (prefix, numbering style, start at, ...)':
        '更改 Layout Book 中现有子集的设置（前缀、编号样式、起始值、...）',
    'Read the subset with <a href="../archicad-addon/#GetLayoutSubsetSettings">GetLayoutSubsetSettings</a>, create a subset with the new settings with <a href="../archicad-addon/#CreateLayoutSubset">CreateLayoutSubset</a> and move the layouts into it with <a href="../archicad-addon/#MoveNavigatorItem">MoveNavigatorItem</a>. Then delete the old, empty subset with <a href="../archicad-addon/#DeleteNavigatorItems">DeleteNavigatorItems</a> (from Archicad 29 on; in older versions delete it in Archicad).':
        '用 <a href="../archicad-addon/#GetLayoutSubsetSettings">GetLayoutSubsetSettings</a> 读取子集，用 <a href="../archicad-addon/#CreateLayoutSubset">CreateLayoutSubset</a> 按新设置创建子集，再用 <a href="../archicad-addon/#MoveNavigatorItem">MoveNavigatorItem</a> 把布图移入其中。然后用 <a href="../archicad-addon/#DeleteNavigatorItems">DeleteNavigatorItems</a> 删除旧的空子集（Archicad 29 起；更早的版本请在 Archicad 中删除）。',
    'Rename a master layout': '重命名主布图',
    'Rename it by hand in the Navigator’s Layout Book. <a href="../archicad-addon/#SetLayoutSettings">SetLayoutSettings</a> fails and names the name it kept; it does change the master’s size and margins, and the names of layouts. <a href="../archicad-addon/#CreateLayout">CreateLayout</a> gives a new master layout its name (<code>masterLayoutName</code>).':
        '请在导航器的 Layout Book 中手动重命名。<a href="../archicad-addon/#SetLayoutSettings">SetLayoutSettings</a> 会失败，并说明保留的名称；它可以更改主布图的尺寸和页边距以及布图的名称。<a href="../archicad-addon/#CreateLayout">CreateLayout</a> 可为新的主布图命名（<code>masterLayoutName</code>）。',
    'Make a folder in the Project Map, or move a section, elevation, worksheet or detail into one (Archicad 30)':
        '在 Project Map 中新建文件夹，或将剖面、立面、工作表或详图移入其中（Archicad 30）',
    'Make the folders and move the viewpoints in Archicad’s Navigator. <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> reads them (type <code>FolderItem</code>), <a href="../archicad-addon/#RenameNavigatorItem">RenameNavigatorItem</a> renames them and <a href="../archicad-addon/#CloneProjectMapItemToViewMap">CloneProjectMapItemToViewMap</a> clones them to the View Map.':
        '请在 Archicad 的导航器中创建文件夹并移动视点。<a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> 可读取它们（类型 <code>FolderItem</code>），<a href="../archicad-addon/#RenameNavigatorItem">RenameNavigatorItem</a> 可重命名它们，<a href="../archicad-addon/#CloneProjectMapItemToViewMap">CloneProjectMapItemToViewMap</a> 可将它们克隆到 View Map。',
    'Make a 3D style the current one': '将某个 3D 样式设为当前样式',
    'Give a view the 3D style with <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a> (<code>d3styleName</code>) and open that view with <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> (<code>navigatorItemId</code>, from Archicad 27).':
        '用 <a href="../archicad-addon/#SetViewSettings">SetViewSettings</a>（<code>d3styleName</code>）为某个视图指定该 3D 样式，再用 <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a>（<code>navigatorItemId</code>，Archicad 27 起）打开该视图。',
    'Set the shadow fill, its pens or the uncut surface fill type of the marked distant area of a Section, an Elevation or an Interior Elevation':
        '设置剖面图、立面图或室内立面图标记远景区域的阴影填充、其画笔或未剖切表面的填充类型',
    'Set them in the Section, Elevation or Interior Elevation Settings in Archicad. <a href="../archicad-addon/#SetSectionsAndElevationsDetails">SetSectionsAndElevationsDetails</a> and <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> write them, read them back and refuse them, putting the element back as it was.':
        '请在 Archicad 的剖面图、立面图或室内立面图设置中设置。<a href="../archicad-addon/#SetSectionsAndElevationsDetails">SetSectionsAndElevationsDetails</a> 和 <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> 会写入、读回并拒绝它们，并将元素恢复原样。',
    'Turn a segment of a Section, an Elevation or an Interior Elevation off, or put it in drawing mode':
        '关闭剖面图、立面图或室内立面图的某个分段，或将其置于图纸模式',
    '<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> and <a href="../archicad-addon/#GetSectionsAndElevationsDetails">GetSectionsAndElevationsDetails</a> read them (isActive, isInDrawingMode); <a href="../archicad-addon/#SetSectionsAndElevationsDetails">SetSectionsAndElevationsDetails</a> and <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> write them, read them back and refuse them, putting the element back as it was. intendedPlanConnectivity sets a Section or Elevation to a static drawing.':
        '<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 和 <a href="../archicad-addon/#GetSectionsAndElevationsDetails">GetSectionsAndElevationsDetails</a> 读取它们（isActive、isInDrawingMode）；<a href="../archicad-addon/#SetSectionsAndElevationsDetails">SetSectionsAndElevationsDetails</a> 和 <a href="../archicad-addon/#SetInteriorElevationsDetails">SetInteriorElevationsDetails</a> 会写入、读回并拒绝它们，并将元素恢复原样。intendedPlanConnectivity 可将剖面图或立面图设为静态图纸。',

    // Project and files
    'Project and files': '项目与文件',
    'Undo or redo, as Edit &gt; Undo does': '像 Edit &gt; Undo 那样撤销或重做',
    'Copy and paste through the clipboard': '通过剪贴板复制和粘贴',
    'In a project, copy 2D elements to another view with <a href="../archicad-addon/#CopyElementsToDatabase">CopyElementsToDatabase</a>. Between projects, save the elements as a module with <a href="../archicad-addon/#SaveAsModuleFile">SaveAsModuleFile</a>, place it in the other project with <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> and <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a>, and, to keep plain elements, <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>.':
        '在同一项目中，用 <a href="../archicad-addon/#CopyElementsToDatabase">CopyElementsToDatabase</a> 把 2D 元素复制到另一个视图。在项目之间，用 <a href="../archicad-addon/#SaveAsModuleFile">SaveAsModuleFile</a> 把元素保存为模块，用 <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> 和 <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a> 将其放入另一个项目；如要保留为普通元素，再用 <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>。',
    'Merge a file into the project, as File &gt; Interoperability &gt; Merge does':
        '像 File &gt; Interoperability &gt; Merge 那样把文件合并到项目中',
    'Place the file as a hotlink with <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> and <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a>, then <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>.':
        '用 <a href="../archicad-addon/#CreateHotlinkNodes">CreateHotlinkNodes</a> 和 <a href="../archicad-addon/#CreateHotlinkInstances">CreateHotlinkInstances</a> 把文件作为热链接放入，然后用 <a href="../archicad-addon/#BreakHotlinkNodes">BreakHotlinkNodes</a>。',
    'Save a copy of a Teamwork (BIMcloud) project as a current-version .pln and keep working in the shared project, or open a shared project from a script':
        '将 Teamwork（BIMcloud）项目另存为当前版本的 .pln 副本，同时继续在共享项目中工作，或从 script 打开共享项目',
    'Back the project up as an archive with <a href="../archicad-addon/#SaveProjectAsArchive">SaveProjectAsArchive</a>, which keeps the shared project open; with <code>includeLibraryParts</code> false the archive leaves out the full library and stays small, and on Archicad 27 it still held every library part placed in the project (151 MB instead of 1049 MB, in about 45 s). Do not use <a href="../archicad-addon/#SaveProject">SaveProject</a> with <code>projectPath</code> in a Teamwork project: the window switches to the new .pln while Archicad still behaves and reports as Teamwork, and the shared project has to be opened again from BIMcloud by hand. Open shared projects in Archicad, with Open/Join Teamwork Project.':
        '用 <a href="../archicad-addon/#SaveProjectAsArchive">SaveProjectAsArchive</a> 将项目备份为存档，共享项目会保持打开；<code>includeLibraryParts</code> 为 false 时，存档不包含完整的库、文件较小，而在 Archicad 27 中它仍包含项目中放置的所有库部件（151 MB 而不是 1049 MB，约 45 秒）。不要在 Teamwork 项目中使用带 <code>projectPath</code> 的 <a href="../archicad-addon/#SaveProject">SaveProject</a>：窗口会切换到新的 .pln，而 Archicad 仍按 Teamwork 运行并如此报告，必须手动从 BIMcloud 重新打开共享项目。请在 Archicad 中用 Open/Join Teamwork Project 打开共享项目。',
    'Open an archive (.pla) from a script without a dialog': '从脚本打开存档（.pla）而不出现对话框',
    '<a href="../archicad-addon/#OpenProject">OpenProject</a> opened archives without a dialog, with the library parts inside the archive, in Archicad 30 on Windows. Other versions and macOS are not tested with these settings: have someone at Archicad there who can answer its dialog for the archive’s library parts, if it appears.':
        '在 Windows 版 Archicad 30 中，<a href="../archicad-addon/#OpenProject">OpenProject</a> 使用存档内的库部件打开了存档，没有出现对话框。其他版本和 macOS 尚未用这些设置测试：在那里请安排有人守在 Archicad 前，以便在出现关于存档库部件的对话框时作答。',
    'Delete one offset modifier of a profile': '删除轮廓的某一个偏移修改器',
    'Rebuild the profile with <a href="../archicad-addon/#CreateProfiles">CreateProfiles</a>\' <code>replaceSkins</code> and <code>newSkins</code>, which drops every modifier, then add the ones to keep again with <code>newProfileModifiers</code> (Archicad 27 and later).':
        '用 <a href="../archicad-addon/#CreateProfiles">CreateProfiles</a> 的 <code>replaceSkins</code> 和 <code>newSkins</code> 重建轮廓（这会删除所有修改器），然后用 <code>newProfileModifiers</code> 重新添加要保留的修改器（Archicad 27 及以后）。',
    'Import an IFC translator from a file into the project, or export one to a file': '将 IFC 转换器从文件导入项目，或将其导出到文件',
    'Keep the office translator in the project template, so new projects have it, and bring it into older projects once with Import… in the IFC Translators dialog. A script can check that a project has it with <a href="../archicad-addon/#GetIFCExportTranslators">GetIFCExportTranslators</a> and export with it by name with <a href="../archicad-addon/#IFCFileOperation">IFCFileOperation</a>.':
        '把事务所的转换器放在项目模板中，让新项目都带有它；对旧项目，在 IFC Translators 对话框中用 Import… 导入一次。脚本可以用 <a href="../archicad-addon/#GetIFCExportTranslators">GetIFCExportTranslators</a> 检查项目中是否有它，并用 <a href="../archicad-addon/#IFCFileOperation">IFCFileOperation</a> 按名称使用它导出。',
    'Read the settings of an IFC translator, such as its type mapping and property mapping, for example to check them as the IFC conformity check of the Missing BIM Data report does':
        '读取 IFC 转换器的设置，例如其类型映射和属性映射，以便像“缺失 BIM 数据”报告的 IFC 合规性检查那样检查它们',
    'Check what the translator gives the elements instead: their IFC type with <a href="../archicad-addon/#GetIFCTypeOfElements">GetIFCTypeOfElements</a>, and from Archicad 28 the properties and classification references the preview translator maps to them with <a href="../archicad-addon/#GetIFCPropertiesOfElements">GetIFCPropertiesOfElements</a> and <a href="../archicad-addon/#GetIFCClassificationReferencesOfElements">GetIFCClassificationReferencesOfElements</a>. <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> shows whether the properties a mapping needs exist in the project.':
        '改为检查转换器给元素的结果：用 <a href="../archicad-addon/#GetIFCTypeOfElements">GetIFCTypeOfElements</a> 读取它们的 IFC 类型；从 Archicad 28 起，用 <a href="../archicad-addon/#GetIFCPropertiesOfElements">GetIFCPropertiesOfElements</a> 和 <a href="../archicad-addon/#GetIFCClassificationReferencesOfElements">GetIFCClassificationReferencesOfElements</a> 读取预览转换器为它们映射的属性和分类引用。映射所需的属性是否存在于项目中，可用 <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> 查看。',
    'Find the graphic override rules, Interactive Schedules and SAF translators that refer to a property or classification that no longer exists, as the Missing BIM Data report does':
        '找出引用已不存在的属性或分类的图形覆盖规则、交互式清单和 SAF 转换器，就像“缺失 BIM 数据”报告那样',
    'For graphic override rules (from Archicad 27): read the criterion of each rule with <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> (includeCriterion) and compare the properties and classifications it tests with <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> and <a href="../archicad-addon/#GetAllClassificationSystems">GetAllClassificationSystems</a>. For Interactive Schedules and SAF translators: nothing yet.':
        '图形覆盖规则（从 Archicad 27 起）：用 <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a>（includeCriterion）读取每条规则的条件，并将其检查的属性和分类与 <a href="../archicad-addon/#GetAllProperties">GetAllProperties</a> 和 <a href="../archicad-addon/#GetAllClassificationSystems">GetAllClassificationSystems</a> 的结果比较。交互式清单和 SAF 转换器：暂无办法。',
    'Export and import, all at once, the settings that the dialogs of Archicad save as XML (properties, classifications, the Layout Book, graphic overrides, Model View Options, IFC and DWG translators), to keep several projects in sync':
        '一次性导出和导入 Archicad 对话框保存为 XML 的设置（属性、分类、图册、图形覆盖、模型视图选项、IFC 和 DWG 转换器），以便让多个项目保持同步',
    'Copy what the API can write, one kind at a time, in one script run against each project: properties and classifications from their XML files with <a href="../archicad-addon/#ImportPropertiesXml">ImportPropertiesXml</a> and <a href="../archicad-addon/#ImportClassificationsXml">ImportClassificationsXml</a>; attributes from another project with <a href="../archicad-addon/#ImportAttributesFromProject">ImportAttributesFromProject</a>; graphic override rules with <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> and <a href="../archicad-addon/#CreateGraphicOverrideRules">CreateGraphicOverrideRules</a>; Project Info with <a href="../archicad-addon/#GetProjectInfoFields">GetProjectInfoFields</a> and <a href="../archicad-addon/#SetProjectInfoField">SetProjectInfoField</a>; Favorites with <a href="../archicad-addon/#ExportFavorites">ExportFavorites</a> and <a href="../archicad-addon/#ImportFavorites">ImportFavorites</a>. The Layout Book, Model View Options and the translators: nothing yet.':
        '在对每个项目运行的一个脚本中，逐类复制 API 能写入的内容：用 <a href="../archicad-addon/#ImportPropertiesXml">ImportPropertiesXml</a> 和 <a href="../archicad-addon/#ImportClassificationsXml">ImportClassificationsXml</a> 从 XML 文件导入属性和分类；用 <a href="../archicad-addon/#ImportAttributesFromProject">ImportAttributesFromProject</a> 从另一个项目导入属性；用 <a href="../archicad-addon/#GetGraphicOverrideRules">GetGraphicOverrideRules</a> 和 <a href="../archicad-addon/#CreateGraphicOverrideRules">CreateGraphicOverrideRules</a> 复制图形覆盖规则；用 <a href="../archicad-addon/#GetProjectInfoFields">GetProjectInfoFields</a> 和 <a href="../archicad-addon/#SetProjectInfoField">SetProjectInfoField</a> 复制项目信息；用 <a href="../archicad-addon/#ExportFavorites">ExportFavorites</a> 和 <a href="../archicad-addon/#ImportFavorites">ImportFavorites</a> 复制收藏夹。图册、模型视图选项和转换器：暂无办法。',
    'Be told cheaply that the model was edited, without reacting to zooming, orbiting or selecting':
        '以很小的开销得知模型已被编辑，而不对缩放、环绕或选择做出反应',
    'Poll <a href="../archicad-addon/#GetElementChangesSince">GetElementChangesSince</a> with a stamp from <a href="../archicad-addon/#CaptureElementState">CaptureElementState</a>, or have the changes of just the elements you need sent to you with <a href="../archicad-addon/#SetElementNotificationClient">SetElementNotificationClient</a> (<code>elementsToObserve</code>); its <code>notifyOnNewElement</code> reports new elements on a model of any size.':
        '用 <a href="../archicad-addon/#CaptureElementState">CaptureElementState</a> 的时间戳定期调用 <a href="../archicad-addon/#GetElementChangesSince">GetElementChangesSince</a>，或用 <a href="../archicad-addon/#SetElementNotificationClient">SetElementNotificationClient</a>（<code>elementsToObserve</code>）只接收你需要的元素的更改；它的 <code>notifyOnNewElement</code> 能在任何规模的模型上报告新元素。',
    'Read or write the text of the Project Notes palette (File &gt; Info &gt; Project Notes)':
        '读取或写入项目笔记面板的文本（File &gt; Info &gt; Project Notes）',
    'Keep the text in File &gt; Info &gt; Project Info, where people can read and edit it too: in its Notes field with <a href="../archicad-addon/#SetProjectNotes">SetProjectNotes</a> and <a href="../archicad-addon/#GetProjectNotes">GetProjectNotes</a> (at most 1023 bytes), or in a custom field of its own made with <a href="../archicad-addon/#CreateProjectInfoFields">CreateProjectInfoFields</a>, written with <a href="../archicad-addon/#SetProjectInfoField">SetProjectInfoField</a> and read with <a href="../archicad-addon/#GetProjectInfoFields">GetProjectInfoFields</a>.':
        '把文本保存在 File &gt; Info &gt; Project Info 中，人们也能在那里阅读和编辑：用 <a href="../archicad-addon/#SetProjectNotes">SetProjectNotes</a> 和 <a href="../archicad-addon/#GetProjectNotes">GetProjectNotes</a> 存入其 Notes 字段（最多 1023 字节），或存入用 <a href="../archicad-addon/#CreateProjectInfoFields">CreateProjectInfoFields</a> 创建的专用自定义字段，用 <a href="../archicad-addon/#SetProjectInfoField">SetProjectInfoField</a> 写入，用 <a href="../archicad-addon/#GetProjectInfoFields">GetProjectInfoFields</a> 读取。',
    'Close the last open project in Archicad 26, as File &gt; Close does in later versions':
        '像后续版本的 File &gt; Close 那样，在 Archicad 26 中关闭最后一个打开的项目',
    'Replace the project with <a href="../archicad-addon/#OpenProject">OpenProject</a> or <a href="../archicad-addon/#NewProject">NewProject</a>, or quit with <a href="../archicad-addon/#QuitArchicad">QuitArchicad</a>. <a href="../archicad-addon/#CloseProject">CloseProject</a> fails there and says the project is still open.':
        '用 <a href="../archicad-addon/#OpenProject">OpenProject</a> 或 <a href="../archicad-addon/#NewProject">NewProject</a> 替换项目，或用 <a href="../archicad-addon/#QuitArchicad">QuitArchicad</a> 退出。在那里 <a href="../archicad-addon/#CloseProject">CloseProject</a> 会失败，并说明项目仍然打开。',
    'Export the 3D view to an FBX file (one mesh per element, embedded textures) without the Save 3D dialog':
        '不经过“保存 3D”对话框，将 3D 视图导出为 FBX 文件（每个元素一个网格，嵌入纹理）',
    'Save the FBX by hand with File &gt; Save As in the 3D window and its FBX options. A script can read each element’s mesh with <a href="../archicad-addon/#Get3DGeometryOfElements">Get3DGeometryOfElements</a> and write a file itself, with the surface of each face but no textures.':
        '在 3D 窗口中用“文件 &gt; 另存为”及其 FBX 选项手动保存 FBX。脚本可以用 <a href="../archicad-addon/#Get3DGeometryOfElements">Get3DGeometryOfElements</a> 读取每个元素的网格并自行写出文件，带有每个面的表面，但不含纹理。',

    // Documents and publishing
    'Documents and publishing': '文档与发布',
    'Read the rows of an Interactive Schedule': '读取 Interactive Schedule 的行',
    'Build the list yourself: find the elements with <a href="../archicad-addon/#GetElementsByType">GetElementsByType</a> and read their values with <a href="../archicad-addon/#GetPropertyValuesOfElements">GetPropertyValuesOfElements</a> or <a href="../archicad-addon/#GetQuantitiesOfElements">GetQuantitiesOfElements</a>. The <a href="../scripts/">built-in scripts</a> Room Finishes Schedule and Material Take-Off build such lists.':
        '自己生成清单：用 <a href="../archicad-addon/#GetElementsByType">GetElementsByType</a> 查找元素，再用 <a href="../archicad-addon/#GetPropertyValuesOfElements">GetPropertyValuesOfElements</a> 或 <a href="../archicad-addon/#GetQuantitiesOfElements">GetQuantitiesOfElements</a> 读取它们的值。<a href="../scripts/">内置脚本</a> Room Finishes Schedule 和 Material Take-Off 就会生成这样的清单。',
    'Export an Interactive Schedule': '导出 Interactive Schedule',
    'Put the schedule in a publisher set in Archicad once, then publish that set with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.':
        '先在 Archicad 中把该清单放进一个发布集（只需一次），然后用 <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> 发布该集。',
    'Choose the output format (PDF, DWG, DXF …) of a publisher set per call': '每次调用时选择发布集的输出格式（PDF、DWG、DXF …）',
    'Make one publisher set per format in Archicad’s Organizer once, then publish the one you need with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>; its answer lists the files written (<code>writtenFiles</code>).':
        '在 Archicad 的 Organizer 中为每种格式各建一个发布集（只需一次），然后用 <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> 发布需要的那个；它的返回结果会列出写出的文件（<code>writtenFiles</code>）。',
    'Know which files a Publisher Set will write, or overwrite, before publishing it': '在发布之前了解发布器集将写入或覆盖哪些文件',
    '<a href="../archicad-addon/#GetPublisherSets">GetPublisherSets</a> gives the set\'s folder and <a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> its items in their order, so a script can find missing and duplicate items and look for files whose name contains an item\'s name or ID. To be sure nothing is overwritten, publish into an empty folder. <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> lists the files it wrote.':
        '<a href="../archicad-addon/#GetPublisherSets">GetPublisherSets</a> 给出发布器集的文件夹，<a href="../archicad-addon/#GetNavigatorItemTree">GetNavigatorItemTree</a> 按顺序给出其中的项目，因此脚本可以找出缺失和重复的项目，并查找名称中包含项目名称或 ID 的文件。要确保不覆盖任何内容，请发布到空文件夹。<a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> 会列出已写入的文件。',
    'Create a revision Change without placing a Change Marker, or change the ID or description of an existing Change':
        '在不放置 Change Marker 的情况下创建修订 Change，或更改现有 Change 的 ID 或说明',
    'Create the Change together with its first marker with <a href="../archicad-addon/#CreateChangeMarkers">CreateChangeMarkers</a> (createChange). To change an existing Change, use Archicad’s Change Manager.':
        '用 <a href="../archicad-addon/#CreateChangeMarkers">CreateChangeMarkers</a>（createChange）在创建第一个标记的同时创建 Change。要更改现有的 Change，请使用 Archicad 的 Change Manager。',
    'Set the custom scheme fields of a revision Change': '设置修订 Change 的自定义方案字段',
    'Fill them in Archicad’s Change Manager; <a href="../archicad-addon/#GetRevisionChanges">GetRevisionChanges</a> reads them back.':
        '请在 Archicad 的 Change Manager 中填写；<a href="../archicad-addon/#GetRevisionChanges">GetRevisionChanges</a> 可以读回它们。',
    'Add elements to a revision Change, or remove them from it': '向修订 Change 添加元素，或从中移除元素',
    'Add them in Archicad’s Change Manager; <a href="../archicad-addon/#GetRevisionChangesOfElements">GetRevisionChangesOfElements</a> reads which Changes an element belongs to.':
        '请在 Archicad 的 Change Manager 中添加；<a href="../archicad-addon/#GetRevisionChangesOfElements">GetRevisionChangesOfElements</a> 可以读取元素属于哪些 Change。',
    'Create a revision Issue (transmittal set), issue or reopen it, or add layouts to it':
        '创建修订 Issue（transmittal set），发布或重新打开它，或向其中添加布图',
    'Create, issue and reopen Issues in Archicad’s Issue Manager. <a href="../archicad-addon/#ModifyRevisionIssues">ModifyRevisionIssues</a> changes the ID, description and custom fields of an open Issue, and <a href="../archicad-addon/#ExecuteAppCommand">ExecuteAppCommand</a> with “Add to Current Transmittal Set” adds the layout of the current window to the open Issue.':
        '请在 Archicad 的 Issue Manager 中创建、发布和重新打开 Issue。<a href="../archicad-addon/#ModifyRevisionIssues">ModifyRevisionIssues</a> 可以更改打开的 Issue 的 ID、说明和自定义字段，<a href="../archicad-addon/#ExecuteAppCommand">ExecuteAppCommand</a> 配合“Add to Current Transmittal Set”可以把当前窗口的布图添加到打开的 Issue 中。',
    'Set the boundary pen of a Detail or Worksheet marker, or give it an Element ID': '设置详图或工作表标记的边界笔，或给它一个元素 ID',
    'Set the pen in Archicad’s Detail or Worksheet Settings. <a href="../archicad-addon/#ModifyDetailMarkers">ModifyDetailMarkers</a> sets the marker symbol’s pen (<code>markerPenIndex</code>) and the reference ID (<code>id</code>).':
        '请在 Archicad 的详图或工作表设置中设置笔。<a href="../archicad-addon/#ModifyDetailMarkers">ModifyDetailMarkers</a> 设置标记符号的笔（<code>markerPenIndex</code>）和参照 ID（<code>id</code>）。',
    'Save a picture of a window with a chosen line weight, so thin dotted and dashed lines stay visible':
        '以选定的线宽保存窗口的图片，使细的点线和虚线保持可见',
    'Choose the size of the picture with <code>width</code>, <code>height</code> or <code>resolution</code> of <a href="../archicad-addon/#SaveCurrentWindowAsImage">SaveCurrentWindowAsImage</a> (a 2D window gives at most 4000 pixels on the longer side); for print quality, publish an image or a PDF with <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a>.':
        '用 <a href="../archicad-addon/#SaveCurrentWindowAsImage">SaveCurrentWindowAsImage</a> 的 <code>width</code>、<code>height</code> 或 <code>resolution</code> 选择图片大小（2D 窗口的长边最多 4000 像素）；需要打印质量时，用 <a href="../archicad-addon/#PublishPublisherSet">PublishPublisherSet</a> 发布图片或 PDF。',
    'Read the Drawing Manager status of a drawing placed on a master layout': '读取放置在主布局上的图纸在 Drawing Manager 中的状态',
    'Check it in the Drawing Manager of Archicad. <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> still reads the source and path of the drawing, and leaves out its <code>status</code>.':
        '请在 Archicad 的 Drawing Manager 中查看。<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 仍会读取图纸的来源和路径，但不返回其 <code>status</code>。',
    'Make Archicad check whether a drawing’s source changed since its last update (the Drawing Manager’s Check Status)':
        '让 Archicad 检查图纸的来源自上次更新以来是否已更改（Drawing Manager 的检查状态）',
    'After changing a source view, call <a href="../archicad-addon/#UpdateDrawings">UpdateDrawings</a> for its drawings. The <code>status</code> that <a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> reads is the one Archicad last worked out: it stays UpToDate after an update until someone presses Check Status in the Drawing Manager.':
        '更改来源视图后，请对其图纸调用 <a href="../archicad-addon/#UpdateDrawings">UpdateDrawings</a>。<a href="../archicad-addon/#GetDetailsOfElements">GetDetailsOfElements</a> 读取的 <code>status</code> 是 Archicad 最后一次得出的状态：更新后它会一直保持 UpToDate，直到有人在 Drawing Manager 中按下检查状态。',
    'Set the bounds, page offset, sort index or multi-page flag of a placed Drawing': '设置已放置图纸的边界、页面偏移、排序索引或多页标志',
    'Archicad computes them from the Drawing\'s source and placement: set the position, angle, ratio and clip polygon with <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a>. <a href="../archicad-addon/#SetElementFields">SetElementFields</a> answers an error naming each of them, and the Drawing reads back as it was.':
        'Archicad 根据图纸的来源和放置计算这些值：用 <a href="../archicad-addon/#SetDetailsOfElements">SetDetailsOfElements</a> 设置位置、角度、比例和裁剪多边形。<a href="../archicad-addon/#SetElementFields">SetElementFields</a> 返回一个指名每个字段的错误，图纸保持原样。',

    // Library parts and GDL
    'Library parts and GDL': '库部件与 GDL',
    'Run a 2D GDL script given as text, as <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> does with a 3D script':
        '运行以文本给出的 2D GDL 脚本，就像 <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> 对 3D 脚本所做的那样',
    'Save the script in a library part with <a href="../archicad-addon/#CreateLibraryParts">CreateLibraryParts</a> (or <a href="../archicad-addon/#SetLibraryPartScripts">SetLibraryPartScripts</a>), then draw its 2D symbol with <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a>.':
        '用 <a href="../archicad-addon/#CreateLibraryParts">CreateLibraryParts</a>（或 <a href="../archicad-addon/#SetLibraryPartScripts">SetLibraryPartScripts</a>）把脚本保存到库部件中，再用 <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a> 绘制它的 2D 符号。',
    'Get the error message and the line number when a GDL script fails': 'GDL 脚本失败时获取错误信息和行号',
    'Check whether the script runs with <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a> (3D) or <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a> (2D). To see the error, open the library part in Archicad’s GDL editor with <a href="../archicad-addon/#OpenLibraryPartInEditor">OpenLibraryPartInEditor</a> (from Archicad 27).':
        '用 <a href="../archicad-addon/#InterpretGDLScript3D">InterpretGDLScript3D</a>（3D）或 <a href="../archicad-addon/#GetLibraryPart2DPrimitives">GetLibraryPart2DPrimitives</a>（2D）检查脚本能否运行。要查看错误，用 <a href="../archicad-addon/#OpenLibraryPartInEditor">OpenLibraryPartInEditor</a> 在 Archicad 的 GDL 编辑器中打开该库部件（Archicad 27 起）。',

    // Archicad's interface
    'Archicad\'s interface': 'Archicad 的界面',
    'Read the text of the Session Report window': '读取 Session Report 窗口中的文本',
    'Open the window for the user with <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> and windowType \'Report\' (from Archicad 26).':
        '用 <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> 并设置 windowType \'Report\' 为用户打开该窗口（Archicad 26 起）。',
    'Close a window or tab of Archicad, such as a layout, section or worksheet': '关闭 Archicad 的窗口或标签页，例如图册布局、剖面图或工作表',
    'Close it in Archicad. A script can switch to another window with <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a>; <a href="../archicad-addon/#CloseWindows">CloseWindows</a> says the window cannot be closed.':
        '请在 Archicad 中关闭它。脚本可以用 <a href="../archicad-addon/#ChangeWindow">ChangeWindow</a> 切换到其他窗口；<a href="../archicad-addon/#CloseWindows">CloseWindows</a> 会说明该窗口无法关闭。',
    'Get the outcome of an Action Center check': '获取 Action Center 检查的结果',
    'Run the check with <a href="../archicad-addon/#RunActionCenterChecks">RunActionCenterChecks</a>; Archicad shows the Action Center when it found an issue. For the hotlink check, read the state of each source with <a href="../archicad-addon/#GetHotlinkSourceStatus">GetHotlinkSourceStatus</a> (from Archicad 27).':
        '用 <a href="../archicad-addon/#RunActionCenterChecks">RunActionCenterChecks</a> 运行检查；发现问题时 Archicad 会显示 Action Center。对于热链接检查，用 <a href="../archicad-addon/#GetHotlinkSourceStatus">GetHotlinkSourceStatus</a> 读取每个源的状态（Archicad 27 起）。',
    'Load a new add-on (.apx or .bundle) while Archicad runs, from an add-on or a script':
        '在 Archicad 运行时，从插件或脚本中加载新的插件（.apx 或 .bundle）',
    'Add it in Archicad\'s Add-On Manager (Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add). An add-on that is already loaded is replaced only after Archicad quits, as the Tapir Installer does when it updates Tapir.':
        '请在 Archicad 的 Add-On Manager 中添加（Options &gt; Add-On Manager &gt; Edit List of Available Add-Ons &gt; Add）。已加载的插件只有在 Archicad 退出后才能被替换，Tapir Installer 更新 Tapir 时就是这样做的。',
    'Let a script list the texts and buttons of the dialog Archicad is waiting in': '让脚本列出 Archicad 正在等待的对话框中的文字和按钮',
    'While such a dialog is open, commands are refused with error 4001, whose message names the dialog (<code>there is an open modal dialog: Work Environment</code>): show that to the user. With <a href="../archicad-addon/#SetDialogAutoClose">SetDialogAutoClose</a> turned on beforehand, Archicad closes its dialogs with their default button instead of waiting.':
        '此类对话框打开时，命令会被拒绝并返回错误 4001，其消息会指出对话框名称（<code>there is an open modal dialog: Work Environment</code>）：请将其显示给用户。如果事先打开 <a href="../archicad-addon/#SetDialogAutoClose">SetDialogAutoClose</a>，Archicad 会用默认按钮关闭其对话框，而不是等待。',
});
