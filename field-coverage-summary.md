A command can set **3100 of 3140** fields of the Archicad element types by name (99 %); 36 more can be read but not set yet, so 100 % can be read or set (3906 fields in all): ✏️ 3100 key, written, 👁️ 36 key, read, 🔧 4 generic only, ⛔ 322 refused (proven), ➖ 352 not needed, 🔒 92 read only. On Archicad 29 and 30, GetElementFields and SetElementFields reach every field by its path.

**Measured** on Archicad 30 3001 by `archicad-addon/Test/FieldAudit/field_round_trip_audit.py`: of the 104 fields written through their own key, 95 took effect (91 %) and 5 silently did not (success without a warning); through SetElementFields, 651 of 883 took effect (74 %).

| Element type | Can set | Read or set | Fields | ✏️ | 👁️ | 🔧 | ⛔ | ➖ | 🔒 |
|---|---|---|---|---|---|---|---|---|---|
| [`API_StairType`](#api_stairtype) | 100 % | 100 % | 833 | 751 |  |  | 30 | 42 | 10 |
| [`API_RailingType`](#api_railingtype) | 100 % | 100 % | 228 | 169 |  |  | 24 | 8 | 27 |
| [`API_ShellType`](#api_shelltype) | 93 % | 100 % | 189 | 158 | 12 |  | 18 | 1 |  |
| [`API_CurtainWallType`](#api_curtainwalltype) | 100 % | 100 % | 187 | 82 |  |  | 24 | 71 | 10 |
| [`API_RailingNodeType`](#api_railingnodetype) | 97 % | 100 % | 133 | 112 | 3 |  | 5 |  | 13 |
| [`API_AngleDimensionType`](#api_angledimensiontype) | 100 % | 100 % | 113 | 60 |  |  | 13 | 36 | 4 |
| [`API_RoofType`](#api_rooftype) | 100 % | 100 % | 108 | 95 |  |  | 6 | 7 |  |
| [`API_LabelType`](#api_labeltype) | 100 % | 100 % | 107 | 94 |  |  |  | 11 | 2 |
| [`API_InteriorElevationType`](#api_interiorelevationtype) | 99 % | 100 % | 102 | 73 | 1 |  | 10 | 14 | 4 |
| [`API_DimensionType`](#api_dimensiontype) | 100 % | 100 % | 101 | 69 |  |  | 22 | 9 | 1 |
| [`API_CutPlaneType`](#api_cutplanetype) | 97 % | 100 % | 99 | 74 | 2 |  | 6 | 17 |  |
| [`API_ElevationType`](#api_elevationtype) | 97 % | 100 % | 99 | 74 | 2 |  | 6 | 17 |  |
| [`API_LevelDimensionType`](#api_leveldimensiontype) | 100 % | 100 % | 89 | 75 |  |  | 14 |  |  |
| [`API_RailingSegmentType`](#api_railingsegmenttype) | 98 % | 100 % | 81 | 48 | 1 |  | 16 | 6 | 10 |
| [`API_MorphType`](#api_morphtype) | 100 % | 100 % | 72 | 68 |  |  | 3 | 1 |  |
| [`API_HatchType`](#api_hatchtype) | 100 % | 100 % | 70 | 60 |  |  | 9 | 1 |  |
| [`API_RadialDimensionType`](#api_radialdimensiontype) | 100 % | 100 % | 65 | 57 |  |  | 8 |  |  |
| [`API_WallType`](#api_walltype) | 100 % | 100 % | 65 | 61 |  |  | 1 | 3 |  |
| [`API_BeamType`](#api_beamtype) | 100 % | 100 % | 63 | 60 |  |  | 2 |  | 1 |
| [`API_ColumnType`](#api_columntype) | 100 % | 100 % | 57 | 53 |  |  | 1 |  | 3 |
| [`API_DrawingType`](#api_drawingtype) | 100 % | 100 % | 57 | 40 |  |  | 8 | 9 |  |
| [`API_SlabType`](#api_slabtype) | 100 % | 100 % | 50 | 43 |  |  | 5 | 2 |  |
| [`API_StairStructureType`](#api_stairstructuretype) | 100 % | 100 % | 47 | 41 |  |  |  | 5 | 1 |
| [`API_DoorType`](#api_doortype) | 100 % | 100 % | 46 | 45 |  |  |  | 1 |  |
| [`API_WindowType`](#api_windowtype) | 100 % | 100 % | 46 | 45 |  |  |  | 1 |  |
| [`API_RailingPatternType`](#api_railingpatterntype) | 0 % | 0 % | 45 |  |  |  | 34 | 7 | 4 |
| [`API_ZoneType`](#api_zonetype) | 100 % | 100 % | 45 | 44 |  |  | 1 |  |  |
| [`API_CWFrameType`](#api_cwframetype) | 100 % | 100 % | 43 | 16 |  |  | 18 | 9 |  |
| [`API_MeshType`](#api_meshtype) | 100 % | 100 % | 42 | 37 |  |  | 1 | 4 |  |
| [`API_LampType`](#api_lamptype) | 100 % | 100 % | 41 | 36 |  |  |  | 5 |  |
| [`API_ObjectType`](#api_objecttype) | 100 % | 100 % | 41 | 36 |  |  |  | 5 |  |
| [`API_SkylightType`](#api_skylighttype) | 100 % | 100 % | 38 | 37 |  |  | 1 |  |  |
| [`API_TextType`](#api_texttype) | 100 % | 100 % | 32 | 31 |  |  |  |  | 1 |
| [`API_CameraType`](#api_cameratype) | 100 % | 100 % | 30 | 26 |  |  | 4 |  |  |
| [`API_ArcType`](#api_arctype) | 100 % | 100 % | 24 | 22 |  |  | 1 | 1 |  |
| [`API_CWPanelType`](#api_cwpaneltype) | 73 % | 73 % | 24 | 11 |  | 4 | 5 | 4 |  |
| [`API_CircleType`](#api_circletype) | 100 % | 100 % | 24 | 22 |  |  | 1 | 1 |  |
| [`API_CWSegmentType`](#api_cwsegmenttype) | 100 % | 100 % | 23 | 3 |  |  | 17 | 3 |  |
| [`API_DetailType`](#api_detailtype) | 95 % | 100 % | 22 | 19 | 1 |  |  | 2 |  |
| [`API_WorksheetType`](#api_worksheettype) | 95 % | 100 % | 22 | 19 | 1 |  |  | 2 |  |
| [`API_BeamSegmentType`](#api_beamsegmenttype) | 100 % | 100 % | 21 | 19 |  |  |  | 2 |  |
| [`API_HotlinkType`](#api_hotlinktype) | 100 % | 100 % | 21 | 20 |  |  |  | 1 |  |
| [`API_ColumnSegmentType`](#api_columnsegmenttype) | 100 % | 100 % | 20 | 18 |  |  |  | 2 |  |
| [`API_PictureType`](#api_picturetype) | 100 % | 100 % | 20 | 14 |  |  |  | 6 |  |
| [`API_LineType`](#api_linetype) | 100 % | 100 % | 19 | 18 |  |  | 1 |  |  |
| [`API_PolyLineType`](#api_polylinetype) | 100 % | 100 % | 19 | 19 |  |  |  |  |  |
| [`API_RailingBalusterSetType`](#api_railingbalustersettype) | 94 % | 100 % | 18 | 15 | 1 |  |  | 2 |  |
| [`API_SplineType`](#api_splinetype) | 100 % | 100 % | 17 | 16 |  |  | 1 |  |  |
| [`API_RailingRailEndType`](#api_railingrailendtype) | 93 % | 100 % | 16 | 14 | 1 |  |  | 1 |  |
| [`API_RailingRailConnectionType`](#api_railingrailconnectiontype) | 100 % | 100 % | 13 | 11 |  |  | 1 | 1 |  |
| [`API_StairTreadType`](#api_stairtreadtype) | 100 % | 100 % | 13 | 8 |  |  | 1 | 4 |  |
| [`API_ChangeMarkerType`](#api_changemarkertype) | 100 % | 100 % | 12 | 11 |  |  |  | 1 |  |
| [`API_CamSetType`](#api_camsettype) | 100 % | 100 % | 11 | 9 |  |  |  | 2 |  |
| [`API_RailingPanelType`](#api_railingpaneltype) | 100 % | 100 % | 11 | 10 |  |  |  | 1 |  |
| [`API_StairRiserType`](#api_stairrisertype) | 100 % | 100 % | 11 | 7 |  |  |  | 4 |  |
| [`API_CWJunctionType`](#api_cwjunctiontype) | 0 % | 100 % | 10 |  | 5 |  |  | 5 |  |
| [`API_CWAccessoryType`](#api_cwaccessorytype) | 0 % | 100 % | 8 |  | 5 |  |  | 3 |  |
| [`API_RailingInnerPostType`](#api_railinginnerposttype) | 100 % | 100 % | 8 | 7 |  |  |  | 1 |  |
| [`API_RailingHandrailType`](#api_railinghandrailtype) | 100 % | 100 % | 6 | 5 |  |  |  | 1 |  |
| [`API_RailingRailType`](#api_railingrailtype) | 100 % | 100 % | 6 | 5 |  |  |  | 1 |  |
| [`API_SectElemType`](#api_sectelemtype) | 0 % | 0 % | 5 |  |  |  |  | 4 | 1 |
| [`API_HotspotType`](#api_hotspottype) | 100 % | 100 % | 4 | 4 |  |  |  |  |  |
| [`API_RailingBalusterType`](#api_railingbalustertype) | 0 % | 0 % | 4 |  |  |  | 3 | 1 |  |
| [`API_RailingPostType`](#api_railingposttype) | 100 % | 100 % | 4 | 2 |  |  | 1 | 1 |  |
| [`API_RailingToprailType`](#api_railingtoprailtype) | 100 % | 100 % | 3 | 2 |  |  |  | 1 |  |
| [`API_RailingFinishType`](#api_railingfinishtype) | 0 % | 100 % | 2 |  | 1 |  |  | 1 |  |
| [`API_ExternalElemType`](#api_externalelemtype) | 0 % | 0 % | 1 |  |  |  |  | 1 |  |

Fields of the Archicad 30 DevKit; an estimate read from the code, updated 2026-12-31 00:44 UTC.
