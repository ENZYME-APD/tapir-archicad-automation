"""Tests of tools/move_functions.py: definitions move verbatim, and pull requests follow them."""

import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert (0, str (Path (__file__).resolve ().parents[1]))
import move_functions as mf  # noqa: E402

SOURCE = '''#include "A.hpp"
#include <vector>

static int Helper (int x)
{
    return x + 1;  // a brace in a comment: {
}

// The schema of Foo, with braces in a raw string.
GS::Optional<GS::UniString> FooCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object", "pattern": "^[a-z]{2}$"
    })";
}

GS::ObjectState FooCommand::Execute (const GS::ObjectState& parameters) const
{
    const char open = '{';
    const char32_t upper = U'A';
    const int million = 1'000'000;
#ifdef ServerMainVers_2700
    for (int i = 0; i < 2; ++i) {
#else
    for (int i = 0; i < 3; ++i) {
#endif
        Helper (i);
    }
    return {};
}

namespace {

struct Point { double x, y; };

double Length (const Point& p)
{
    return p.x * p.x + p.y * p.y;
}

}

#ifdef ServerMainVers_2800
void NewOnly ()
{
}
#else
void NewOnly ()
{
    // the older Archicad's version
}
#endif
'''


class ParseTest (unittest.TestCase):
    def test_finds_every_top_level_definition (self):
        names = [(d.kind, d.name) for d in mf.Parse (SOURCE)]
        self.assertEqual (names, [
            ('function', 'Helper'),
            ('function', 'FooCommand::GetInputParametersSchema'),
            ('function', 'FooCommand::Execute'),
            ('struct', 'Point'),
            ('function', 'Length'),
            ('function', 'NewOnly'),  # the first branch; the #else one is not counted twice
        ])

    def test_a_comment_directly_above_belongs_to_the_definition (self):
        schema = mf.Find (mf.Parse (SOURCE), 'GetInputParametersSchema')
        self.assertTrue (SOURCE[schema.start:].startswith ('// The schema of Foo'))

    def test_namespaces_and_if_blocks_are_recorded (self):
        defs = {d.name: d for d in mf.Parse (SOURCE)}
        self.assertEqual (defs['Length'].scopes, [''])
        self.assertEqual (defs['NewOnly'].guards, ['#ifdef ServerMainVers_2800'])
        self.assertEqual (defs['FooCommand::Execute'].guards, [])

    def test_an_ambiguous_name_needs_its_class (self):
        text = 'void A::Run ()\n{\n}\n\nvoid B::Run ()\n{\n}\n'
        with self.assertRaises (KeyError):
            mf.Find (mf.Parse (text), 'Run')
        self.assertEqual (mf.Find (mf.Parse (text), 'B::Run').line, 5)


class MoveTest (unittest.TestCase):
    def setUp (self):
        self.dir = tempfile.TemporaryDirectory ()
        self.addCleanup (self.dir.cleanup)
        self.src = Path (self.dir.name) / 'Foo.cpp'
        self.src.write_text (SOURCE, encoding='utf-8')
        self.dest = Path (self.dir.name) / 'Elements' / 'FooCommands.cpp'

    def test_definitions_arrive_verbatim_and_leave_the_source (self):
        chosen, warnings = mf.Move (self.src, self.dest, ['GetInputParametersSchema', 'FooCommand::Execute'])
        moved = self.dest.read_text (encoding='utf-8')
        left = self.src.read_text (encoding='utf-8')
        for d in chosen:
            self.assertIn (SOURCE[d.start:d.end].rstrip ('\n'), moved)
            self.assertNotIn (SOURCE[d.start:d.end].rstrip ('\n'), left)
        self.assertTrue (moved.startswith ('#include "A.hpp"\n#include <vector>\n'))
        self.assertIn ('static int Helper', left)
        self.assertEqual ([d.name for d in mf.Parse (left)], ['Helper', 'Point', 'Length', 'NewOnly'])
        # Execute calls the file-local Helper that stays behind: it would not compile in its new file
        self.assertEqual (len (warnings), 1)
        self.assertIn ('the moved code calls Helper, which is file-local', warnings[0])

    def test_a_moved_helper_still_called_is_reported (self):
        _, warnings = mf.Move (self.src, self.dest, ['Helper'])
        self.assertTrue (any ('still calls Helper, which is file-local' in w for w in warnings), warnings)

    def test_moving_a_function_with_its_file_local_helpers_warns_about_nothing (self):
        _, warnings = mf.Move (self.src, self.dest, ['Helper', 'FooCommand::Execute'])
        self.assertEqual (warnings, [])

    def test_namespace_and_if_go_along (self):
        mf.Move (self.src, self.dest, ['Length', 'NewOnly'])
        moved = self.dest.read_text (encoding='utf-8')
        self.assertIn ('namespace {\n\ndouble Length', moved)
        self.assertIn ('#ifdef ServerMainVers_2800\nvoid NewOnly ()\n{\n}\n#endif\n', moved)
        left = self.src.read_text (encoding='utf-8')
        self.assertIn ('// the older Archicad\'s version', left)  # the #else alternative stays
        self.assertEqual ([d.name for d in mf.Parse (moved)], ['Length', 'NewOnly'])

    def test_appends_to_an_existing_file (self):
        self.dest.parent.mkdir ()
        self.dest.write_text ('#include "FooCommands.hpp"\n\nvoid Existing ()\n{\n}\n', encoding='utf-8')
        mf.Move (self.src, self.dest, ['Helper'])
        self.assertEqual ([d.name for d in mf.Parse (self.dest.read_text (encoding='utf-8'))], ['Existing', 'Helper'])


class DiffTest (unittest.TestCase):
    DIFF = '''diff --git a/archicad-addon/Sources/Foo.cpp b/archicad-addon/Sources/Foo.cpp
--- a/archicad-addon/Sources/Foo.cpp
+++ b/archicad-addon/Sources/Foo.cpp
@@ -18,3 +18,3 @@ GS::ObjectState FooCommand::Execute
 {
-    const char open = '{';
+    const char open = '[';
     const char32_t upper = U'A';
'''

    def setUp (self):
        self.dir = tempfile.TemporaryDirectory ()
        self.addCleanup (self.dir.cleanup)
        self.root = Path (self.dir.name)
        self.sources = self.root / mf.SOURCES
        self.sources.mkdir (parents=True)
        (self.sources / 'Foo.cpp').write_text (SOURCE, encoding='utf-8')

    def test_touched_names_the_definitions_a_pull_request_changes (self):
        touched = mf.Touched (self.root, mf.ReadDiff (self.DIFF))
        self.assertEqual ([name for _, name in touched], ['FooCommand::Execute'])

    def test_port_follows_a_moved_definition (self):
        mf.Move (self.sources / 'Foo.cpp', self.sources / 'Elements' / 'Foo2.cpp', ['FooCommand::Execute'])
        applied, skipped, failed = mf.Port (self.root, mf.ReadDiff (self.DIFF))
        self.assertEqual ((len (applied), skipped, failed), (1, [], []))
        self.assertIn ("const char open = '[';", (self.sources / 'Elements' / 'Foo2.cpp').read_text (encoding='utf-8'))
        applied, skipped, failed = mf.Port (self.root, mf.ReadDiff (self.DIFF))
        self.assertEqual ((applied, len (skipped), failed), ([], 1, []))  # a second run changes nothing

    def test_port_never_applies_a_merged_hunk_to_a_copy_elsewhere (self):
        # The review of #3286: git already merged the hunk; an identical old block in another file
        # must not be edited as well.
        foo = self.sources / 'Foo.cpp'
        foo.write_text (SOURCE.replace ("const char open = '{';", "const char open = '[';"), encoding='utf-8')
        copy = self.sources / 'Copy.cpp'
        copy.write_text ("void Other ()\n{\n    const char open = '{';\n    const char32_t upper = U'A';\n}\n", encoding='utf-8')
        before = copy.read_text (encoding='utf-8')
        applied, skipped, failed = mf.Port (self.root, mf.ReadDiff (self.DIFF.replace ('@@ -18,3 +18,3 @@ GS::ObjectState FooCommand::Execute\n {\n', '@@ -18,2 +18,2 @@\n')))
        self.assertEqual ((applied, len (skipped), failed), ([], 1, []))
        self.assertEqual (copy.read_text (encoding='utf-8'), before)

    def test_port_reports_a_hunk_applied_elsewhere_whose_old_text_is_also_left (self):
        mf.Move (self.sources / 'Foo.cpp', self.sources / 'Elements' / 'Foo2.cpp', ['FooCommand::Execute'])
        moved = self.sources / 'Elements' / 'Foo2.cpp'
        moved.write_text (moved.read_text (encoding='utf-8').replace ("'{'", "'['"), encoding='utf-8')
        (self.sources / 'Copy.cpp').write_text ("void Other ()\n{\n    const char open = '{';\n    const char32_t upper = U'A';\n}\n", encoding='utf-8')
        diff = self.DIFF.replace ('@@ -18,3 +18,3 @@ GS::ObjectState FooCommand::Execute\n {\n', '@@ -18,2 +18,2 @@\n')
        applied, skipped, failed = mf.Port (self.root, mf.ReadDiff (diff))
        self.assertEqual ((applied, skipped, len (failed)), ([], [], 1))

    def test_port_writes_nothing_outside_the_sources (self):
        diff = self.DIFF.replace ('archicad-addon/Sources/Foo.cpp', 'tools/Foo.cpp')
        applied, skipped, failed = mf.Port (self.root, mf.ReadDiff (diff))
        self.assertEqual ((applied, failed), ([], []))
        self.assertIn ('outside', skipped[0])

    def test_port_reports_a_hunk_it_cannot_place (self):
        (self.sources / 'Foo.cpp').write_text (SOURCE.replace ("U'A'", "U'B'"), encoding='utf-8')
        applied, skipped, failed = mf.Port (self.root, mf.ReadDiff (self.DIFF))
        self.assertEqual ((applied, skipped, len (failed)), ([], [], 1))


class RealSourcesTest (unittest.TestCase):
    def test_every_add_on_source_file_parses (self):
        root = Path (__file__).resolve ().parents[2]
        files = mf.SourceFiles (root)
        self.assertTrue (files)
        for f in files:
            with self.subTest (file=f.name):
                mf.Parse (f.read_text (encoding='utf-8'))


if __name__ == '__main__':
    unittest.main ()
