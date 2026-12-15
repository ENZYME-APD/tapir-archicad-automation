"""Every workflow string with an expression in it stays under GitHub's expression limit.

GitHub evaluates a workflow value that holds `${{ }}` as one expression, and an expression may be
at most 21,000 characters. Over that, GitHub rejects the whole workflow file: its runs show as
failed with no jobs, and nothing says why on the pull requests it should have served. The review
prompt of claude_pr_review.yml grew past it on 14 Dec 2026 and no pull request was reviewed until
the prompt moved into a step that holds no expression. This test fails first.

Standard library only: a small reader of the YAML the workflows use (block scalars `|` and `>`,
and one-line values), not a YAML parser.
"""

import pathlib
import re
import unittest

WORKFLOWS = pathlib.Path (__file__).resolve ().parents[2] / '.github' / 'workflows'

# GitHub's limit is 21,000; the margin leaves room for the next few lines of a prompt.
LIMIT = 20000

KEY = re.compile (r'^(\s*)(- )?([A-Za-z0-9_.-]+|"[^"]*"|\'[^\']*\'):(?:\s+(.*))?$')
BLOCK = re.compile (r'^[|>][-+0-9]*\s*(#.*)?$')


def values (text):
    """(line number, key, value) of every value in a workflow's text."""
    lines = text.split ('\n')
    i = 0
    while i < len (lines):
        match = KEY.match (lines[i])
        if not match:
            i += 1
            continue
        indent = len (match.group (1)) + (2 if match.group (2) else 0)
        rest = (match.group (4) or '').strip ()
        if BLOCK.match (rest):
            block = []
            j = i + 1
            while j < len (lines) and (not lines[j].strip () or len (lines[j]) - len (lines[j].lstrip ()) > indent):
                block.append (lines[j])
                j += 1
            while block and not block[-1].strip ():
                block.pop ()
            body = [line for line in block if line.strip ()]
            base = min ((len (line) - len (line.lstrip ()) for line in body), default = 0)
            yield i + 1, match.group (3), '\n'.join (line[base:] for line in block) + '\n'
            i = j
            continue
        if rest:
            yield i + 1, match.group (3), rest
        i += 1


def too_long (text, limit = LIMIT):
    return [(line, key, len (value)) for line, key, value in values (text)
            if '${{' in value and len (value) > limit]


class WorkflowExpressionLengthTest (unittest.TestCase):

    def test_every_workflow_stays_under_the_limit (self):
        files = sorted (WORKFLOWS.glob ('*.yml')) + sorted (WORKFLOWS.glob ('*.yaml'))
        self.assertTrue (files, 'no workflows found in ' + str (WORKFLOWS))
        found = []
        for path in files:
            for line, key, length in too_long (path.read_text (encoding = 'utf-8')):
                found.append (f'{path.name}:{line} {key}: {length} characters')
        self.assertEqual (found, [], 'A value with ${{ }} in it is one expression, and GitHub rejects a workflow '
                          f'whose expression is over 21,000 characters (this test stops at {LIMIT}). Move the '
                          'long text into a step without ${{ }} and hand it on as an output or through env, '
                          'as claude_pr_review.yml does with its prompt:\n' + '\n'.join (found))

    def test_a_long_prompt_with_an_expression_is_found (self):
        prompt = '\n'.join (['            Review ${{ github.repository }} carefully.'] + ['            ' + 'x' * 70] * 400)
        text = ('jobs:\n  review:\n    steps:\n      - name: Review\n        uses: some/action@v1\n'
                '        with:\n          prompt: |\n' + prompt + '\n\n          # a comment\n'
                '          claude_args: |\n            --max-turns 3\n')
        found = too_long (text, limit = 20000)
        self.assertEqual ([(line, key) for line, key, _ in found], [(7, 'prompt')])
        self.assertGreater (found[0][2], 28000)

    def test_a_long_run_script_without_an_expression_is_fine (self):
        script = '\n'.join (['          echo "x"'] * 3000)
        text = '      - name: Write\n        env:\n          NONCE: ${{ steps.pr.outputs.nonce }}\n        run: |\n' + script + '\n'
        self.assertEqual (too_long (text), [])

    def test_one_line_values_are_read (self):
        text = '    env:\n      REPO: ${{ github.repository }}\n'
        self.assertEqual (list (values (text)), [(2, 'REPO', '${{ github.repository }}')])
        self.assertEqual (too_long (text, limit = 10), [(2, 'REPO', len ('${{ github.repository }}'))])


if __name__ == '__main__':
    unittest.main ()
