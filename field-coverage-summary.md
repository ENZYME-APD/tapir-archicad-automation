**3630 of 3630** fields of the Archicad element types that a command can write or read have a command key of their own (100 %; 3906 fields in all): ✏️ 2324 key, written, 👁️ 1306 key, read, ⛔ 4 refused (proven), ➖ 171 not needed, 🔒 101 read only. On Archicad 29 and 30, GetElementFields and SetElementFields reach every field by its path.

**Measured** on Archicad 30 3001 by `archicad-addon/Test/FieldAudit/field_round_trip_audit.py`: of the 104 fields written through their own key, 95 took effect (91 %) and 5 silently did not (success without a warning); through SetElementFields, 651 of 883 took effect (74 %).

| Element type | With a key | Fields | ✏️ | 👁️ | 🔧 | ⛔ | ➖ | 🔒 |
|---|---|---|---|---|---|---|---|---|
| [`API_StairType`](#api_stairtype) | 100 % | 833 | 357 | 424 |  |  | 42 | 10 |
| [`API_RailingType`](#api_railingtype) | 100 % | 228 | 115 | 86 |  |  |  | 27 |
| [`API_ShellType`](#api_shelltype) | 100 % | 189 | 112 | 76 |  |  | 1 |  |
| [`API_CurtainWallType`](#api_curtainwalltype) | 100 % | 187 | 53 | 76 |  |  | 48 | 10 |
| [`API_RailingNodeType`](#api_railingnodetype) | 100 % | 133 | 78 | 39 |  |  |  | 16 |
| [`API_AngleDimensionType`](#api_angledimensiontype) | 100 % | 113 | 59 | 14 |  |  | 36 | 4 |
| [`API_RoofType`](#api_rooftype) | 100 % | 108 | 79 | 28 |  |  | 1 |  |
| [`API_LabelType`](#api_labeltype) | 100 % | 107 | 94 |  |  |  | 11 | 2 |
| [`API_InteriorElevationType`](#api_interiorelevationtype) | 100 % | 102 | 22 | 71 |  |  | 4 | 5 |
| [`API_DimensionType`](#api_dimensiontype) | 100 % | 101 | 69 | 22 |  |  | 9 | 1 |
| [`API_CutPlaneType`](#api_cutplanetype) | 100 % | 99 | 72 | 20 |  |  | 6 | 1 |
| [`API_ElevationType`](#api_elevationtype) | 100 % | 99 | 72 | 20 |  |  | 6 | 1 |
| [`API_LevelDimensionType`](#api_leveldimensiontype) | 100 % | 89 | 75 | 14 |  |  |  |  |
| [`API_RailingSegmentType`](#api_railingsegmenttype) | 100 % | 81 | 19 | 51 |  |  |  | 11 |
| [`API_MorphType`](#api_morphtype) | 100 % | 72 | 55 | 16 |  |  | 1 |  |
| [`API_HatchType`](#api_hatchtype) | 100 % | 70 | 56 | 13 |  |  | 1 |  |
| [`API_RadialDimensionType`](#api_radialdimensiontype) | 100 % | 65 | 57 | 8 |  |  |  |  |
| [`API_WallType`](#api_walltype) | 100 % | 65 | 61 | 4 |  |  |  |  |
| [`API_BeamType`](#api_beamtype) | 100 % | 63 | 55 | 7 |  |  |  | 1 |
| [`API_ColumnType`](#api_columntype) | 100 % | 57 | 48 | 6 |  |  |  | 3 |
| [`API_DrawingType`](#api_drawingtype) | 100 % | 57 | 40 | 16 |  |  | 1 |  |
| [`API_SlabType`](#api_slabtype) | 100 % | 50 | 30 | 19 |  |  | 1 |  |
| [`API_StairStructureType`](#api_stairstructuretype) | 100 % | 47 | 12 | 34 |  |  |  | 1 |
| [`API_DoorType`](#api_doortype) | 100 % | 46 | 40 | 6 |  |  |  |  |
| [`API_WindowType`](#api_windowtype) | 100 % | 46 | 40 | 6 |  |  |  |  |
| [`API_RailingPatternType`](#api_railingpatterntype) | 100 % | 45 | 4 | 37 |  |  |  | 4 |
| [`API_ZoneType`](#api_zonetype) | 100 % | 45 | 43 | 2 |  |  |  |  |
| [`API_CWFrameType`](#api_cwframetype) | 100 % | 43 | 9 | 34 |  |  |  |  |
| [`API_MeshType`](#api_meshtype) | 100 % | 42 | 36 | 6 |  |  |  |  |
| [`API_LampType`](#api_lamptype) | 100 % | 41 | 36 | 5 |  |  |  |  |
| [`API_ObjectType`](#api_objecttype) | 100 % | 41 | 36 | 5 |  |  |  |  |
| [`API_SkylightType`](#api_skylighttype) | 100 % | 38 | 37 | 1 |  |  |  |  |
| [`API_TextType`](#api_texttype) | 100 % | 32 | 31 |  |  |  |  | 1 |
| [`API_CameraType`](#api_cameratype) | 100 % | 30 | 17 | 13 |  |  |  |  |
| [`API_ArcType`](#api_arctype) | 100 % | 24 | 22 | 1 |  | 1 |  |  |
| [`API_CWPanelType`](#api_cwpaneltype) | 100 % | 24 | 13 | 9 |  |  | 2 |  |
| [`API_CircleType`](#api_circletype) | 100 % | 24 | 22 | 1 |  | 1 |  |  |
| [`API_CWSegmentType`](#api_cwsegmenttype) | 100 % | 23 |  | 23 |  |  |  |  |
| [`API_DetailType`](#api_detailtype) | 100 % | 22 | 14 | 8 |  |  |  |  |
| [`API_WorksheetType`](#api_worksheettype) | 100 % | 22 | 14 | 8 |  |  |  |  |
| [`API_BeamSegmentType`](#api_beamsegmenttype) | 100 % | 21 | 19 | 2 |  |  |  |  |
| [`API_HotlinkType`](#api_hotlinktype) | 100 % | 21 | 20 | 1 |  |  |  |  |
| [`API_ColumnSegmentType`](#api_columnsegmenttype) | 100 % | 20 | 17 | 3 |  |  |  |  |
| [`API_PictureType`](#api_picturetype) | 100 % | 20 | 13 | 7 |  |  |  |  |
| [`API_LineType`](#api_linetype) | 100 % | 19 | 18 |  |  | 1 |  |  |
| [`API_PolyLineType`](#api_polylinetype) | 100 % | 19 | 19 |  |  |  |  |  |
| [`API_RailingBalusterSetType`](#api_railingbalustersettype) | 100 % | 18 | 15 | 2 |  |  |  | 1 |
| [`API_SplineType`](#api_splinetype) | 100 % | 17 | 15 | 1 |  | 1 |  |  |
| [`API_RailingRailEndType`](#api_railingrailendtype) | 100 % | 16 | 14 | 1 |  |  |  | 1 |
| [`API_RailingRailConnectionType`](#api_railingrailconnectiontype) | 100 % | 13 | 3 | 10 |  |  |  |  |
| [`API_StairTreadType`](#api_stairtreadtype) | 100 % | 13 | 7 | 6 |  |  |  |  |
| [`API_ChangeMarkerType`](#api_changemarkertype) | 100 % | 12 | 11 | 1 |  |  |  |  |
| [`API_CamSetType`](#api_camsettype) | 100 % | 11 | 9 | 2 |  |  |  |  |
| [`API_RailingPanelType`](#api_railingpaneltype) | 100 % | 11 | 10 | 1 |  |  |  |  |
| [`API_StairRiserType`](#api_stairrisertype) | 100 % | 11 | 6 | 5 |  |  |  |  |
| [`API_CWJunctionType`](#api_cwjunctiontype) | 100 % | 10 |  | 10 |  |  |  |  |
| [`API_CWAccessoryType`](#api_cwaccessorytype) | 100 % | 8 |  | 8 |  |  |  |  |
| [`API_RailingInnerPostType`](#api_railinginnerposttype) | 100 % | 8 | 7 | 1 |  |  |  |  |
| [`API_RailingHandrailType`](#api_railinghandrailtype) | 100 % | 6 | 5 | 1 |  |  |  |  |
| [`API_RailingRailType`](#api_railingrailtype) | 100 % | 6 | 5 | 1 |  |  |  |  |
| [`API_SectElemType`](#api_sectelemtype) | 100 % | 5 |  | 4 |  |  |  | 1 |
| [`API_HotspotType`](#api_hotspottype) | 100 % | 4 | 4 |  |  |  |  |  |
| [`API_RailingBalusterType`](#api_railingbalustertype) | 100 % | 4 |  | 4 |  |  |  |  |
| [`API_RailingPostType`](#api_railingposttype) | 100 % | 4 | 2 | 2 |  |  |  |  |
| [`API_RailingToprailType`](#api_railingtoprailtype) | 100 % | 3 | 1 | 2 |  |  |  |  |
| [`API_RailingFinishType`](#api_railingfinishtype) | 100 % | 2 |  | 2 |  |  |  |  |
| [`API_ExternalElemType`](#api_externalelemtype) | 0 % | 1 |  |  |  |  | 1 |  |

Fields of the Archicad 30 DevKit; an estimate read from the code, updated 2026-12-12 05:57 UTC.
