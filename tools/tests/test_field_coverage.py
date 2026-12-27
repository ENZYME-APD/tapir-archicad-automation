"""Tests of tools/generate_field_coverage.py; no Archicad and no repository files needed.

The report says which element settings have a command key of their own, so a matching rule that
counts too much hides a gap, and one that counts too little sends people after settings Tapir
already has. Each test is one rule, on a small made-up DevKit and add-on.

    python -m unittest discover tools/tests
"""

import json
import pathlib
import sys
import tempfile
import textwrap
import unittest
import xml.etree.ElementTree as ET

TOOLS = pathlib.Path (__file__).resolve ().parent.parent
sys.path.insert (0, str (TOOLS))

import generate_field_coverage as fc  # noqa: E402

HEADER = '''
struct API_Coord { double x; double y; };
struct API_StoryVisibility { bool showOnHome; bool showAllAbove; };
struct API_ShellBaseType { short pen; short buildingMaterial; };
struct API_PartType { short pen; double size; };
struct API_WallType { short contPen; double thickness; double height; API_Coord begC; API_StoryVisibility visibility; short sequence; };
using API_DoorType = API_WallType;
struct API_RoofType { API_ShellBaseType shellBase; double angle; };
struct API_ShellType { API_ShellBaseType shellBase; };
struct API_StairType { API_PartType part[2]; double width; };
union API_Element {
    API_Elem_Head header;
    API_WallType wall;
    API_DoorType door;
    API_RoofType roof;
    API_ShellType shell;
    API_StairType stair;
};
'''


def table (rows, union_members=None):
    lines = ['#if defined (ServerMainVers_3000) && !defined (ServerMainVers_3100)', 'namespace ElementFields {']
    for struct, path, read_only in rows:
        lines.append (f'    {{ "{path}", TF_OFF ({struct}, {path}), TF_SIZE ({struct}, {path}), FieldKind::Real, '
                      f'{"true" if read_only else "false"}, nullptr, 0, {{  }} }},')
    for struct, member in union_members or (('API_WallType', 'wall'), ('API_DoorType', 'door'), ('API_RoofType', 'roof'),
                                            ('API_ShellType', 'shell'), ('API_StairType', 'stair')):
        lines.append (f'        case X: {{ static const FieldTable table = {{ "{struct}", "{member}", F, 1 }}; return &table; }}')
    lines += ['}', '#else', '#endif']
    return '\n'.join (lines)


ROWS = [
    ('API_WallType', 'contPen', False), ('API_WallType', 'thickness', False), ('API_WallType', 'height', False),
    ('API_WallType', 'begC.x', False), ('API_WallType', 'begC.y', False),
    ('API_WallType', 'visibility.showOnHome', False), ('API_WallType', 'visibility.showAllAbove', False),
    ('API_WallType', 'sequence', True),
    ('API_DoorType', 'thickness', False),
    ('API_RoofType', 'shellBase.pen', False), ('API_RoofType', 'shellBase.buildingMaterial', False), ('API_RoofType', 'angle', False),
    ('API_ShellType', 'shellBase.pen', False),
    ('API_StairType', 'part[0].pen', False), ('API_StairType', 'part[1].pen', False), ('API_StairType', 'part[0].size', False),
    ('API_StairType', 'width', False),
]

# A railing holds its default node, and the node its rail end models; all three are element structs of their own.
RAILING_HEADER = '''
struct API_RailingRailEndType { API_Guid symbID; short type; double arcAngle; };
struct API_RailingNodeType { API_RailingRailEndType defRailEnd; API_RailingRailEndType defHandrailEnd[2]; double elevation; };
struct API_RailingType { API_RailingNodeType defNode; double height; };
union API_Element {
    API_Elem_Head header;
    API_RailingType railing;
    API_RailingNodeType railingNode;
    API_RailingRailEndType railingRailEnd;
};
'''
RAILING_MEMBERS = (('API_RailingType', 'railing'), ('API_RailingNodeType', 'railingNode'), ('API_RailingRailEndType', 'railingRailEnd'))
RAILING_ROWS = [(struct, path, False) for struct, paths in (
    ('API_RailingType', ['defNode.defRailEnd.type', 'defNode.defRailEnd.arcAngle', 'defNode.defHandrailEnd[0].type',
                         'defNode.defHandrailEnd[1].type', 'defNode.defHandrailEnd[0].arcAngle', 'defNode.elevation', 'height']),
    ('API_RailingNodeType', ['defRailEnd.type', 'defRailEnd.arcAngle', 'defHandrailEnd[0].type', 'defHandrailEnd[0].arcAngle', 'elevation']),
    ('API_RailingRailEndType', ['type', 'arcAngle'])) for path in paths]


class FieldCoverageTest (unittest.TestCase):

    def run_railing (self, source):
        with tempfile.TemporaryDirectory () as tmp:
            root = pathlib.Path (tmp)
            (root / 'Support' / 'Inc').mkdir (parents=True)
            (root / 'Support' / 'Inc' / 'APIdefs_Elements.h').write_text (RAILING_HEADER, encoding='utf-8')
            sources = root / 'Sources'
            sources.mkdir ()
            (sources / 'ElementFieldTable.cpp').write_text (table (RAILING_ROWS, RAILING_MEMBERS), encoding='utf-8')
            (sources / 'Commands.cpp').write_text (textwrap.dedent (source), encoding='utf-8')
            types = fc.build (root / 'Support', sources, 30)
        return {(t['struct'], f['path']): f['status'] for t in types for f in t['fields']}

    def test_a_model_handed_on_by_a_helper_credits_only_the_member_passed_and_what_the_helper_names (self):
        # ApplyNode gets the railing's defNode, and hands its helper defHandrailEnd[i] only: the helper writes type,
        # so defNode.defHandrailEnd[*].type is written, through the railing and through a node. Its arcAngle, which
        # the helper does not name, and defRailEnd, which no call passes, stay generic only.
        status = self.run_railing ('''
            void ApplyRailEnd (API_RailingRailEndType& railEnd, API_RailingRailEndType& mask, short type)
            {
                railEnd.type = type;
                MaskWholeMember (mask.type);
            }
            void ApplyNode (API_RailingNodeType& node, API_RailingNodeType& mask, short type)
            {
                for (UIndex i = 0; i < 2; ++i)
                    ApplyRailEnd (node.defHandrailEnd[i], mask.defHandrailEnd[i], type);
            }
            void Modify (API_Element& element, API_Element& mask)
            {
                ApplyNode (element.railing.defNode, mask.railing.defNode, 2);
            }
            ''')
        for struct, prefix in (('API_RailingType', 'defNode.'), ('API_RailingNodeType', '')):
            self.assertEqual (status[(struct, prefix + 'defHandrailEnd[0].type')], 'key, written')
            self.assertEqual (status[(struct, prefix + 'defHandrailEnd[0].arcAngle')], 'generic only')
            self.assertEqual (status[(struct, prefix + 'defRailEnd.type')], 'generic only')
            self.assertEqual (status[(struct, prefix + 'defRailEnd.arcAngle')], 'generic only')
        self.assertEqual (status[('API_RailingType', 'defNode.defHandrailEnd[1].type')], 'key, written')
        self.assertEqual (status[('API_RailingRailEndType', 'type')], 'key, written')

    def test_a_helper_of_a_model_type_credits_no_owner_that_no_call_hands_it (self):
        # The helper takes a rail end model, but no code hands it a node's or a railing's: only the rail end
        # element's own fields count, never every struct holding that type. A copy hands over nothing either.
        status = self.run_railing ('''
            void ApplyRailEnd (API_RailingRailEndType& railEnd, short type)
            {
                railEnd.type = type;
            }
            void Modify (API_Element& element, const API_RailingNodeType& node)
            {
                ApplyRailEnd (element.railingRailEnd, 1);
                API_RailingRailEndType copy = node.defRailEnd;
                ApplyRailEnd (Copied (node.defRailEnd), 1);
            }
            ''')
        self.assertEqual (status[('API_RailingRailEndType', 'type')], 'key, written')
        self.assertEqual (status[('API_RailingNodeType', 'defRailEnd.type')], 'generic only')
        self.assertEqual (status[('API_RailingType', 'defNode.defRailEnd.type')], 'generic only')
        self.assertEqual (status[('API_RailingType', 'defNode.defHandrailEnd[0].type')], 'generic only')

    def test_a_range_for_over_a_member_hands_each_model_on (self):
        status = self.run_railing ('''
            static void AddRailEnd (Os& os, const API_RailingRailEndType& railEnd)
            {
                os.Add ("arcAngle", railEnd.arcAngle);
            }
            static void AddNode (Os& os, const API_RailingNodeType& node)
            {
                for (const API_RailingRailEndType& handrailEnd : node.defHandrailEnd)
                    AddRailEnd (os, handrailEnd);
            }
            ''')
        self.assertEqual (status[('API_RailingNodeType', 'defHandrailEnd[0].arcAngle')], 'key, read')
        self.assertEqual (status[('API_RailingNodeType', 'defHandrailEnd[0].type')], 'generic only')
        self.assertEqual (status[('API_RailingNodeType', 'defRailEnd.arcAngle')], 'generic only')

    def run_on (self, source, rules=()):
        with tempfile.TemporaryDirectory () as tmp:
            root = pathlib.Path (tmp)
            (root / 'Support' / 'Inc').mkdir (parents=True)
            (root / 'Support' / 'Inc' / 'APIdefs_Elements.h').write_text (HEADER, encoding='utf-8')
            sources = root / 'Sources'
            sources.mkdir ()
            (sources / 'ElementFieldTable.cpp').write_text (table (ROWS), encoding='utf-8')
            (sources / 'Commands.cpp').write_text (textwrap.dedent (source), encoding='utf-8')
            types = fc.build (root / 'Support', sources, 30, rules)
        return {(t['struct'], f['path']): f['status'] for t in types for f in t['fields']}

    def test_union_access_read_and_write (self):
        status = self.run_on ('''
            void Apply (API_Element& element, double t)
            {
                element.wall.thickness = t;
                double h = element.wall.height;
            }
            ''')
        self.assertEqual (status[('API_WallType', 'thickness')], 'key, written')
        self.assertEqual (status[('API_WallType', 'height')], 'key, read')
        self.assertEqual (status[('API_WallType', 'contPen')], 'generic only')
        self.assertEqual (status[('API_WallType', 'sequence')], 'read only')

    def test_change_mask_is_a_write (self):
        status = self.run_on ('''
            void Apply (API_Element& mask)
            {
                ACAPI_ELEMENT_MASK_SET (mask, API_WallType, contPen);
            }
            ''')
        self.assertEqual (status[('API_WallType', 'contPen')], 'key, written')

    def test_mask_macro_names_the_field_of_each_use (self):
        status = self.run_on ('''
            void Apply (API_Element* mask)
            {
            #define ROOF_MASK_SET(fieldPath) \\
                if (mask != nullptr) { \\
                    ACAPI_ELEMENT_MASK_SET (*mask, API_RoofType, shellBase.fieldPath); \\
                }
                ROOF_MASK_SET (pen)
            #undef ROOF_MASK_SET
            }
            ''')
        self.assertEqual (status[('API_RoofType', 'shellBase.pen')], 'key, written')
        self.assertEqual (status[('API_RoofType', 'shellBase.buildingMaterial')], 'generic only')

    def test_comparison_and_comments_are_not_writes (self):
        status = self.run_on ('''
            bool Same (const API_Element& element, double t)
            {
                // element.wall.height = 1;
                const char* s = "element.wall.contPen = 2";
                return element.wall.thickness == t;
            }
            ''')
        self.assertEqual (status[('API_WallType', 'thickness')], 'key, read')
        self.assertEqual (status[('API_WallType', 'height')], 'generic only')
        self.assertEqual (status[('API_WallType', 'contPen')], 'generic only')

    def test_typed_variable_in_the_same_function (self):
        status = self.run_on ('''
            void Apply (API_Element& element)
            {
                API_WallType& wall = element.wall;
                wall.contPen = 3;
            }
            void Other (API_Element& element)
            {
                double wall = 0;
            }
            ''')
        self.assertEqual (status[('API_WallType', 'contPen')], 'key, written')

    def test_a_name_declared_again_takes_its_new_type (self):
        # Two loops of one function each have a `data` of another type (#3670): an access takes the
        # declaration before it, not the last one of the function.
        status = self.run_on ('''
            static void AddDetails (const API_Element& element)
            {
                for (Int32 i = 0; i < 2; ++i) {
                    const API_PartType& data = element.stair.part[i];
                    Add (data.size);
                }
                const API_ShellBaseType& data = element.roof.shellBase;
                Add (data.buildingMaterial);
            }
            ''')
        self.assertEqual (status[('API_StairType', 'part[0].size')], 'key, read')
        self.assertEqual (status[('API_RoofType', 'shellBase.buildingMaterial')], 'key, read')
        self.assertEqual (status[('API_StairType', 'part[0].pen')], 'generic only')

    def test_a_member_pointer_table_written_through_its_loop_variable (self):
        # The stair rules and symbol tables: {"name", &API_X::field} entries, written by data.*field.member = ...
        status = self.run_on ('''
            struct PartField {
                const char*          name;
                short API_PartType::* member;
            };
            static const PartField PartFields[] = {
                { "pen", &API_PartType::pen }
            };
            void Apply (API_PartType& part, short value)
            {
                for (const PartField& field : PartFields) {
                    part.*field.member = value;
                }
            }
            ''')
        self.assertEqual (status[('API_StairType', 'part[0].pen')], 'key, written')
        self.assertEqual (status[('API_StairType', 'part[1].pen')], 'key, written')
        self.assertEqual (status[('API_StairType', 'part[0].size')], 'generic only')

    def test_an_unnamed_member_pointer_table_and_its_mask_byte (self):
        # const struct {...} sizes[] = {...}: a mask byte set through the pointer is a write; a table only read is a read.
        status = self.run_on ('''
            void Apply (API_PartType& part, API_PartType& mask)
            {
                const struct {
                    const char* key;
                    double API_PartType::* member;
                } sizes[] = {
                    { "size", &API_PartType::size }
                };
                for (const auto& size : sizes) {
                    GetChecked (part.*size.member);
                    *reinterpret_cast<char*> (&(mask.*size.member)) = -1;
                }
            }
            struct PenField { const char* name; short API_PartType::* member; };
            static const PenField PenFields[] = { { "pen", &API_PartType::pen } };
            void Add (const API_PartType& part)
            {
                for (const PenField& field : PenFields) {
                    Add (part.*field.member);
                }
            }
            ''')
        self.assertEqual (status[('API_StairType', 'part[0].size')], 'key, written')
        self.assertEqual (status[('API_StairType', 'part[0].pen')], 'key, read')

    def test_the_mask_of_a_nested_struct_type_and_a_member_name_macro (self):
        status = self.run_on ('''
            #define PART_PEN pen
            void Apply (const GS::ObjectState& os, API_PartType& part, API_PartType& mask)
            {
                if (os.Get ("size", part.size)) {
                    ACAPI_ELEMENT_MASK_SET (mask, API_PartType, size);
                }
                GetPen (os, part.PART_PEN);
                ACAPI_ELEMENT_MASK_SET (mask, API_PartType, PART_PEN);
            }
            ''')
        self.assertEqual (status[('API_StairType', 'part[0].size')], 'key, written')
        self.assertEqual (status[('API_StairType', 'part[0].pen')], 'key, written')

    def test_helper_of_a_nested_struct_type (self):
        # The helper's parameter type is held by roofs and shells: both get its accesses.
        status = self.run_on ('''
            static void ApplyBase (API_ShellBaseType& base, short pen)
            {
                base.pen = pen;
            }
            ''')
        self.assertEqual (status[('API_RoofType', 'shellBase.pen')], 'key, written')
        self.assertEqual (status[('API_ShellType', 'shellBase.pen')], 'key, written')
        self.assertEqual (status[('API_RoofType', 'shellBase.buildingMaterial')], 'generic only')

    def test_helper_handed_an_element_struct_held_by_another_element (self):
        # API_CWFrameType is an element of its own (cwFrame) and the curtain wall's cornerFrameData: a
        # helper's typed parameter counts for the frame element only, so the arguments of its calls say
        # that it reads the curtain wall's, also for a template helper that names no type.
        blank = fc.blank_comments_and_strings (textwrap.dedent ('''
            static void AddFrame (const API_CWFrameType& frame, const char* key)
            {
                Add (key, frame.pen);
            }
            template <typename MemberType>
            static void AddMember (const MemberType& member)
            {
                Add ("flipped", member.flipped);
            }
            static void Details (const API_Element& elem)
            {
                AddFrame (elem.curtainWall.cornerFrameData, "cornerFrame");
                AddMember (elem.curtainWall.junctionData);
                AddMember (elem.curtainWall.zoneRel);
            }
            '''))
        element_members = {('API_CurtainWallType', 'cornerFrameData'): 'API_CWFrameType',
                           ('API_CurtainWallType', 'junctionData'): 'API_CWJunctionType'}
        found = fc.helper_parameters ([blank], 'curtainWall', {'curtainWall': {'API_CurtainWallType'}}, element_members)
        self.assertEqual (sorted ((name, owners) for _, _, _, name, owners in found),
                          [('frame', [('API_CurtainWallType', 'cornerFrameData.')]),
                           ('member', [('API_CurtainWallType', 'junctionData.')])])

    def test_array_elements_match_an_indexed_access (self):
        status = self.run_on ('''
            void Apply (API_Element& element, int i, short pen)
            {
                element.stair.part[i].pen = pen;
            }
            ''')
        self.assertEqual (status[('API_StairType', 'part[0].pen')], 'key, written')
        self.assertEqual (status[('API_StairType', 'part[1].pen')], 'key, written')
        self.assertEqual (status[('API_StairType', 'part[0].size')], 'generic only')

    def test_passing_a_followed_struct_names_none_of_its_fields (self):
        # The helper takes an API_PartType, whose accesses are followed; this helper reads none.
        status = self.run_on ('''
            static void Report (const API_PartType& part) {}
            void Read (const API_Element& element)
            {
                Report (element.stair.part[0]);
            }
            ''')
        self.assertEqual (status[('API_StairType', 'part[0].pen')], 'generic only')

    def test_assigning_a_value_struct_writes_its_members (self):
        # API_Coord and API_StoryVisibility are common types: assigning or handing one over covers its members.
        status = self.run_on ('''
            void Apply (API_Element& element, const API_Coord& c, const API_StoryVisibility& v)
            {
                element.wall.begC = c;
                ReadVisibility (element.wall.visibility);
            }
            ''')
        self.assertEqual (status[('API_WallType', 'begC.x')], 'key, written')
        self.assertEqual (status[('API_WallType', 'begC.y')], 'key, written')
        self.assertEqual (status[('API_WallType', 'visibility.showOnHome')], 'key, read')

    def test_alias_types_share_their_coverage (self):
        status = self.run_on ('''
            void Apply (API_Element& element, double t)
            {
                element.wall.thickness = t;
            }
            ''')
        self.assertEqual (status[('API_DoorType', 'thickness')], 'key, written')

    def test_the_field_commands_do_not_count (self):
        with tempfile.TemporaryDirectory () as tmp:
            root = pathlib.Path (tmp)
            (root / 'Support' / 'Inc').mkdir (parents=True)
            (root / 'Support' / 'Inc' / 'APIdefs_Elements.h').write_text (HEADER, encoding='utf-8')
            sources = root / 'Sources'
            sources.mkdir ()
            (sources / 'ElementFieldTable.cpp').write_text (table (ROWS), encoding='utf-8')
            (sources / 'ElementFieldCommands.cpp').write_text ('void F (API_Element& e) { e.wall.contPen = 1; }', encoding='utf-8')
            types = fc.build (root / 'Support', sources, 30)
        status = {(t['struct'], f['path']): f['status'] for t in types for f in t['fields']}
        self.assertEqual (status[('API_WallType', 'contPen')], 'generic only')

    def test_outputs (self):
        status = self.run_on ('void F (API_Element& e) { e.wall.thickness = 1; }')
        self.assertIn (('API_WallType', 'thickness'), status)
        with tempfile.TemporaryDirectory () as tmp:
            root = pathlib.Path (tmp)
            (root / 'Support' / 'Inc').mkdir (parents=True)
            (root / 'Support' / 'Inc' / 'APIdefs_Elements.h').write_text (HEADER, encoding='utf-8')
            sources = root / 'Sources'
            sources.mkdir ()
            (sources / 'ElementFieldTable.cpp').write_text (table (ROWS), encoding='utf-8')
            types = fc.build (root / 'Support', sources, 30)
            total = fc.write_outputs (types, 30, root / 'out', generated_at='now')
            for name in ('field-coverage.json', 'field-coverage.md', 'field-coverage-summary.md', 'field-coverage-badge.json',
                         'field-coverage.svg', 'field-coverage-dark.svg'):
                self.assertTrue ((root / 'out' / name).is_file (), name)
            # The README's summary images: valid SVG, each with the share a command can set.
            for name in ('field-coverage.svg', 'field-coverage-dark.svg'):
                image = ET.parse (root / 'out' / name).getroot ()
                self.assertTrue (image.tag.endswith ('svg'), name)
                self.assertIn ('can be set', image.get ('aria-label'))
            summary = (root / 'out' / 'field-coverage-summary.md').read_text (encoding='utf-8')
            badge = json.loads ((root / 'out' / 'field-coverage-badge.json').read_text (encoding='utf-8'))
        # The home page reads the share from the start of the message, as it does the API coverage badge's.
        self.assertRegex (badge['message'], r'^\d{1,3} % \(\d+/\d+\)$')
        # The share a command can set, as the page's headline: a key that only reads is not counted.
        self.assertIn (f"({total['key, written']}/", badge['message'])
        self.assertEqual (sum (total.values ()), len (ROWS))
        self.assertIn ('API_WallType', summary)

    def test_measured_results_are_joined_by_struct_and_path (self):
        """The audit's results (#3227) join the static estimate field by field; a skipped probe measured
        nothing and is left out, and the share is of the fields that were written, not of all fields."""
        audit = {'archicad': '30 3001', 'probes': [
            {'pass': 'typed', 'struct': 'API_WallType', 'path': 'thickness', 'fields': ['thickness'], 'result': 'applied',
             'command': 'ModifyWalls', 'key': 'thickness'},
            {'pass': 'typed', 'struct': 'API_WallType', 'path': 'height', 'fields': ['height'], 'result': 'no effect',
             'command': 'ModifyWalls', 'key': 'height', 'silent': True},
            {'pass': 'typed', 'struct': 'API_WallType', 'path': 'contPen', 'fields': ['contPen'], 'result': 'skipped'},
            {'pass': 'generic', 'struct': 'API_WallType', 'path': 'thickness', 'result': 'applied'},
            {'pass': 'generic', 'struct': 'API_WallType', 'path': 'contPen', 'result': 'refused'},
            {'pass': 'generic', 'struct': 'API_WallType', 'path': 'sequence', 'result': 'skipped'},
        ]}
        with tempfile.TemporaryDirectory () as tmp:
            root = pathlib.Path (tmp)
            (root / 'Support' / 'Inc').mkdir (parents=True)
            (root / 'Support' / 'Inc' / 'APIdefs_Elements.h').write_text (HEADER, encoding='utf-8')
            sources = root / 'Sources'
            sources.mkdir ()
            (sources / 'ElementFieldTable.cpp').write_text (table (ROWS), encoding='utf-8')
            (root / 'audit.json').write_text (json.dumps (audit), encoding='utf-8')
            measured, measured_on = fc.read_measured (root / 'audit.json')
            self.assertEqual (fc.read_measured (root / 'missing.json'), ({}, None))
            types = fc.build (root / 'Support', sources, 30, measured=measured)
            fc.write_outputs (types, 30, root / 'out', generated_at='now', measured_on=measured_on)
            output = json.loads ((root / 'out' / 'field-coverage.json').read_text (encoding='utf-8'))
            summary = (root / 'out' / 'field-coverage-summary.md').read_text (encoding='utf-8')
            page = (root / 'out' / 'field-coverage.md').read_text (encoding='utf-8')
        wall = {f['path']: f for t in output['types'] if t['struct'] == 'API_WallType' for f in t['fields']}
        self.assertEqual (wall['thickness']['measured'], {'typed': {'result': 'applied', 'command': 'ModifyWalls', 'key': 'thickness'},
                                                          'generic': 'applied'})
        self.assertTrue (wall['height']['measured']['typed']['silent'])
        self.assertEqual (wall['contPen']['measured'], {'generic': 'refused'})
        self.assertNotIn ('measured', wall['sequence'])
        self.assertEqual (output['measuredOn'], '30 3001')
        self.assertEqual (output['measured'], {'typed': 2, 'typedApplied': 1, 'typedSilent': 1, 'generic': 2, 'genericApplied': 1})
        self.assertIn ('of the 2 fields written through their own key, 1 took effect (50 %) and 1 silently did not', summary)
        self.assertIn ('measured: no effect through ModifyWalls (silent: success without a warning)', page)


    def rules (self, *entries):
        """Rules as read_rules returns them: (struct, paths, reason) each."""
        return [{'struct': s, 'paths': list (p), 'reason': r, 'matched': 0} for s, p, r in entries]

    def test_a_rule_marks_a_generic_only_field_not_needed (self):
        rules = self.rules (('API_WallType', ['contPen'], 'a test reason'))
        status = self.run_on ('void F (API_Element& e) { e.wall.thickness = 1; }', rules)
        self.assertEqual (status[('API_WallType', 'contPen')], 'not needed')
        self.assertEqual (status[('API_WallType', 'height')], 'generic only')
        self.assertEqual (rules[0]['matched'], 1)

    def test_a_prefix_rule_matches_every_field_under_it_and_ignores_indices (self):
        rules = self.rules (('API_WallType', ['begC.*'], 'r'), ('API_StairType', ['part.pen'], 'r'))
        status = self.run_on ('void F () {}', rules)
        self.assertEqual (status[('API_WallType', 'begC.x')], 'not needed')
        self.assertEqual (status[('API_WallType', 'begC.y')], 'not needed')
        self.assertEqual (status[('API_StairType', 'part[0].pen')], 'not needed')
        self.assertEqual (status[('API_StairType', 'part[1].pen')], 'not needed')
        self.assertEqual (status[('API_StairType', 'part[0].size')], 'generic only')

    def test_a_key_wins_over_a_rule_and_the_rule_is_left_unmatched (self):
        # A field that gets a key counts as having one; the unmatched rule is what main () warns about.
        rules = self.rules (('API_WallType', ['thickness'], 'r'))
        status = self.run_on ('void F (API_Element& e) { e.wall.thickness = 1; }', rules)
        self.assertEqual (status[('API_WallType', 'thickness')], 'key, written')
        self.assertEqual (rules[0]['matched'], 0)

    def test_a_rule_leaves_a_read_only_field_read_only (self):
        rules = self.rules (('API_WallType', ['sequence'], 'r'))
        status = self.run_on ('void F () {}', rules)
        self.assertEqual (status[('API_WallType', 'sequence')], 'read only')

    def test_the_share_leaves_out_not_needed_and_read_only_fields (self):
        rules = self.rules (('API_WallType', ['begC.*'], 'two coordinates'))
        with tempfile.TemporaryDirectory () as tmp:
            root = pathlib.Path (tmp)
            (root / 'Support' / 'Inc').mkdir (parents=True)
            (root / 'Support' / 'Inc' / 'APIdefs_Elements.h').write_text (HEADER, encoding='utf-8')
            sources = root / 'Sources'
            sources.mkdir ()
            (sources / 'ElementFieldTable.cpp').write_text (table (ROWS), encoding='utf-8')
            (sources / 'Commands.cpp').write_text ('void F (API_Element& e) { e.wall.thickness = 1; }', encoding='utf-8')
            types = fc.build (root / 'Support', sources, 30, rules)
            fc.write_outputs (types, 30, root / 'out', generated_at='now')
            md = (root / 'out' / 'field-coverage.md').read_text (encoding='utf-8')
            data = json.loads ((root / 'out' / 'field-coverage.json').read_text (encoding='utf-8'))
        # The wall's 8 fields: thickness written, begC.x and begC.y not needed, sequence read only, 4 generic only;
        # the share is 1 of the 8 - 2 - 1 = 5 fields that need a key.
        self.assertIn ('`API_WallType`', md)
        self.assertIn ('wall`: 1 of 5 fields have a key (8 in all)', md)
        self.assertIn ('not needed: two coordinates', md)
        wall = next (t for t in data['types'] if t['struct'] == 'API_WallType')
        self.assertEqual ([f['reason'] for f in wall['fields'] if f['status'] == 'not needed'], ['two coordinates'] * 2)

    def test_read_rules_rejects_a_rule_without_a_reason (self):
        with tempfile.TemporaryDirectory () as tmp:
            path = pathlib.Path (tmp) / 'rules.json'
            path.write_text (json.dumps ({'notNeeded': [{'struct': 'API_WallType', 'paths': ['contPen']}]}), encoding='utf-8')
            with self.assertRaises (SystemExit):
                fc.read_rules (path)
            self.assertEqual (fc.read_rules (pathlib.Path (tmp) / 'missing.json'), [])

    def test_read_rules_merges_a_folder_sorted_and_rejects_a_rule_in_two_files (self):
        with tempfile.TemporaryDirectory () as tmp:
            folder = pathlib.Path (tmp)
            (folder / 'b.json').write_text (json.dumps ({'notNeeded': [{'struct': 'API_WallType', 'paths': ['height'], 'reason': 'b'}]}), encoding='utf-8')
            (folder / 'a.json').write_text (json.dumps ({'notNeeded': [{'struct': 'API_StairType', 'paths': ['part[0].pen'], 'reason': 'a'}]}), encoding='utf-8')
            self.assertEqual ([r['reason'] for r in fc.read_rules (folder)], ['a', 'b'])
            (folder / 'c.json').write_text (json.dumps ({'notNeeded': [{'struct': 'API_StairType', 'paths': ['part.pen'], 'reason': 'c'}]}), encoding='utf-8')
            with self.assertRaises (SystemExit):
                fc.read_rules (folder)

    def refusal_repo (self, root, limits='<tr><td>Give a wall a pen of its own</td></tr>', row='contPen refused'):
        (root / 'docs' / 'limits').mkdir (parents=True)
        (root / 'docs' / 'limits' / 'index.html').write_text (f'<table id="lines">{limits}</table>', encoding='utf-8')
        (root / 'archicad-addon' / 'Test' / 'checks').mkdir (parents=True)
        check = {'title': 't', 'steps': [{'command': 'SetElementFields', 'expect': [{'path': 'executionResults[0].success', 'eq': False, 'name': row}]}]}
        (root / 'archicad-addon' / 'Test' / 'checks' / 'wall_pen.json').write_text (json.dumps (check), encoding='utf-8')

    def write_refusal (self, root, **changes):
        rule = dict ({'struct': 'API_WallType', 'paths': ['contPen'], 'reason': 'Archicad keeps none',
                      'limits': 'Give a wall a pen of its own', 'check': {'file': 'wall_pen.json', 'row': 'contPen refused'}}, **changes)
        (root / 'rules').mkdir (exist_ok=True)
        (root / 'rules' / 'walls.json').write_text (json.dumps ({'notNeeded': [], 'refused': [rule]}), encoding='utf-8')
        return root / 'rules'

    def test_a_proven_refusal_is_its_own_status_and_no_key (self):
        with tempfile.TemporaryDirectory () as tmp:
            root = pathlib.Path (tmp)
            self.refusal_repo (root)
            rules = fc.read_rules (self.write_refusal (root), repo=root)
            anchored = fc.read_rules (self.write_refusal (root, limits='#lines'), repo=root)
        self.assertEqual ([r['kind'] for r in anchored], ['refused'])
        status = self.run_on ('void F (API_Element& e) { e.wall.thickness = 1; }', rules)
        self.assertEqual (status[('API_WallType', 'contPen')], fc.REFUSED)
        self.assertEqual (rules[0]['matched'], 1)
        # A refusal rule wins over a key that writes the field only to fail the item, as Archicad keeps nothing.
        rules[0]['matched'] = 0
        status = self.run_on ('void F (API_Element& e) { e.wall.contPen = 1; }', rules)
        self.assertEqual (status[('API_WallType', 'contPen')], fc.REFUSED)
        self.assertEqual (rules[0]['matched'], 1)

    def test_a_key_wins_over_a_not_needed_rule_but_a_read_key_does_not (self):
        rules = self.rules (('API_WallType', ['thickness'], 'r'))
        status = self.run_on ('void F (const API_Element& e) { double t = e.wall.thickness; }', rules)
        self.assertEqual (status[('API_WallType', 'thickness')], 'not needed')
        self.assertEqual (rules[0]['matched'], 1)

    def test_a_refusal_without_its_evidence_is_an_error (self):
        for changes, repo in (({'limits': 'a row the page does not have'}, {}), ({'limits': '#no-such-anchor'}, {}),
                              ({'check': {'file': 'missing.json', 'row': 'contPen refused'}}, {}),
                              ({'check': {'file': 'wall_pen.json', 'row': 'another row'}}, {}),
                              ({}, {'row': 'a row with another name'}), ({'check': None}, {}), ({'limits': None}, {})):
            with self.subTest (changes=changes, repo=repo), tempfile.TemporaryDirectory () as tmp:
                root = pathlib.Path (tmp)
                self.refusal_repo (root, **repo)
                with self.assertRaises (SystemExit):
                    fc.read_rules (self.write_refusal (root, **changes), repo=root)

    def test_refused_fields_are_counted_on_their_own_and_left_out_of_the_share (self):
        rules = [{'kind': 'refused', 'struct': 'API_WallType', 'paths': ['contPen'], 'reason': 'kept none', 'matched': 0,
                  'limits': 'x', 'check': {'file': 'wall_pen.json', 'row': 'r'}}]
        with tempfile.TemporaryDirectory () as tmp:
            root = pathlib.Path (tmp)
            (root / 'Support' / 'Inc').mkdir (parents=True)
            (root / 'Support' / 'Inc' / 'APIdefs_Elements.h').write_text (HEADER, encoding='utf-8')
            sources = root / 'Sources'
            sources.mkdir ()
            (sources / 'ElementFieldTable.cpp').write_text (table (ROWS), encoding='utf-8')
            (sources / 'Commands.cpp').write_text ('void F (API_Element& e) { e.wall.thickness = 1; }', encoding='utf-8')
            types = fc.build (root / 'Support', sources, 30, rules)
            total = fc.write_outputs (types, 30, root / 'out', generated_at='now')
            md = (root / 'out' / 'field-coverage.md').read_text (encoding='utf-8')
        # The wall's 8 fields: thickness written, contPen refused, sequence read only, 5 generic only: 1 of 6.
        self.assertEqual (total[fc.REFUSED], 1)
        self.assertIn ('wall`: 1 of 6 fields have a key (8 in all)', md)
        self.assertIn ('refused: kept none', md)

    def test_the_repository_rules_name_existing_types_and_give_reasons (self):
        rules = fc.read_rules (fc.RULES)
        for rule in rules:
            self.assertTrue (rule['struct'].startswith ('API_') and rule['struct'].endswith ('Type'), rule['struct'])
            self.assertGreater (len (rule['reason']), 20, rule)

if __name__ == '__main__':
    unittest.main ()
