"""Fail a pull request that weakens an existing check to make it pass, or edits generated docs.

On 7-9 Dec 2026 the bots merged pull requests whose checks had been made to pass instead of the
command being fixed: rows deleted, "either outcome" expectAny cases, version and language gates
without evidence, tolerances widened. This compares every changed file of
archicad-addon/Test/checks/ that already exists on the base (a new check is not compared) with
the base's copy and reports, naming the file and the row:

  (a) fewer assertion rows: expectation objects with a "path" or an "expr", in "expect" and in the
      cases of "expectAny", of "steps" and "teardown" (a deleted check file has none);
  (b) a new gate: an "expectAny", a row reading the Archicad version or language (a variable saved
      from "version" or "languageCode", e.g. ${acVersion}), a new "skipInLanguage" language, a
      new "skip", or a raised "minArchicad";
  (c) a wider tolerance: an "approx" row whose "tol" (default 1e-3, as the runner reads it) grew,
      or an exact numeric "eq" turned into "approx";
  (d) a removed step (by its "id", else its place).

and (e) a change to the docs the weekly release generates: docs/llms-full.txt, docs/commands/**
and docs/limits/index.md.

    python tools/check_guardrails.py --base <ref> [--head <ref>] [--approved]
    python tools/check_guardrails.py --compare <base.json> <head.json> [--any-change]

With --approved (the pull request is labelled check-change-approved, which only a maintainer
sets) the findings are printed as a notice and it exits 0. --compare compares two check files;
--any-change also fails when an existing expectation was changed or removed at all, not only
weakened (auto-merge leaves such a bot pull request to a person). Standard library only; reads
git, never the network.
"""

import argparse
import collections
import json
import re
import subprocess
import sys

CHECKS = 'archicad-addon/Test/checks/'
GENERATED_DOCS = re.compile (r'^docs/(llms-full\.txt|commands/.*|limits/index\.md)$')
STEP_LISTS = ('steps', 'teardown')
DEFAULT_TOL = 1e-3          # the runner's default for "approx" (tapir_test_runner.compare)
GATE_PATHS = re.compile (r'(^|\.)(version|languageCode|language)$')
GATE_NAMES = ('acVersion', 'language', 'languageCode')
VAR = re.compile (r'\$\{([A-Za-z_][A-Za-z0-9_]*)\}')
LABEL = 'check-change-approved'


# --- reading a check ---------------------------------------------------------------------------

def steps_of (spec):
    """(list name, index, step) of every step and teardown step."""
    for key in STEP_LISTS:
        items = spec.get (key) if isinstance (spec, dict) else None
        if isinstance (items, list):
            for i, step in enumerate (items):
                if isinstance (step, dict):
                    yield key, i, step


def step_key (key, i, step):
    """A step's name in a finding: its id, else its place."""
    sid = step.get ('id')
    return f'{key} "{sid}"' if isinstance (sid, str) and sid else f'{key}[{i}]'


def rows_of (step):
    """(where, rule) of every expectation of a step: its "expect" and its "expectAny" cases."""
    for n, rule in enumerate (step.get ('expect') or []):
        if isinstance (rule, dict):
            yield f'expect[{n}]', rule
    for a, either in enumerate (step.get ('expectAny') or []):
        if not isinstance (either, dict):
            continue
        for c, case in enumerate (either.get ('cases') or []):
            for n, rule in enumerate (case if isinstance (case, list) else []):
                if isinstance (rule, dict):
                    yield f'expectAny[{a}] case {c + 1} [{n}]', rule


def is_assertion (rule):
    return 'path' in rule or 'expr' in rule


def target (rule):
    """What a row reads: its path or its expression."""
    return rule.get ('path') if 'path' in rule else 'expr ' + str (rule.get ('expr'))


def assertions (spec, renamed=None):
    """Every assertion row: [(step name, where, rule)], a renamed step under its base name."""
    renamed = renamed or {}
    return [(renamed.get (step_key (k, i, s), step_key (k, i, s)), where, rule)
            for k, i, s in steps_of (spec) for where, rule in rows_of (s) if is_assertion (rule)]


def align (base, head):
    """The base's steps the head no longer has, and {head step name: base step name} for a step
    whose id changed. Steps are matched by id first; the steps left over in each list are paired in
    order with the next left-over step of the head that sends the same command (a step reworded in
    place), and a base step that finds none is removed."""
    removed, renamed = [], {}
    for key in STEP_LISTS:
        b = [(step_key (k, i, s), s) for k, i, s in steps_of (base) if k == key]
        h = [(step_key (k, i, s), s) for k, i, s in steps_of (head) if k == key]
        names = collections.Counter (n for n, _ in h)
        left_b = []
        for n, s in b:
            if names[n] > 0:
                names[n] -= 1
            else:
                left_b.append ((n, s))
        base_names = collections.Counter (n for n, _ in b)
        left_h = []
        for n, s in h:
            if base_names[n] > 0:
                base_names[n] -= 1
            else:
                left_h.append ((n, s))
        at = 0
        for n, s in left_b:
            j = next ((j for j in range (at, len (left_h)) if left_h[j][1].get ('command') == s.get ('command')), None)
            if j is None:
                removed.append (n)
            else:
                renamed[left_h[j][0]] = n
                at = j + 1
    return removed, renamed


def gate_variables (spec):
    """Variables saved from the Archicad version or language (`"save": {"acVersion": "version"}`)."""
    names = set (GATE_NAMES)
    for _, _, step in steps_of (spec):
        save = step.get ('save')
        if isinstance (save, dict):
            for name, path in save.items ():
                if isinstance (path, str) and GATE_PATHS.search (path):
                    names.add (name)
    return names


def uses (rule, names):
    """The gate variables a row reads, in any of its values."""
    text = json.dumps (rule, sort_keys=True)
    return sorted (set (VAR.findall (text)) & names)


def tol_of (rule):
    tol = rule.get ('tol', DEFAULT_TOL)
    return tol if isinstance (tol, (int, float)) and not isinstance (tol, bool) else DEFAULT_TOL


def is_number (value):
    return isinstance (value, (int, float)) and not isinstance (value, bool)


def version (value):
    try:
        return tuple (int (p) for p in str (value).split ('.'))
    except ValueError:
        return None


# --- comparing two copies ----------------------------------------------------------------------

def compare (name, base, head):
    """The findings of a changed check file: base and head are its parsed JSON (head None when
    the file was deleted)."""
    findings = []
    if head is None:
        n = len (assertions (base))
        return [f'{name}: deleted, with its {n} assertion row(s)'] if n else [f'{name}: deleted']
    if not isinstance (head, dict):
        return [f'{name}: not a check object']
    base = base if isinstance (base, dict) else {}

    # (d) removed steps; a step whose id changed is paired with the head's step in its place
    removed, renamed = align (base, head)
    findings.extend (f'{name}: {key}: step removed' for key in removed)

    # (a) fewer assertion rows
    base_rows, head_rows = assertions (base), assertions (head, renamed)
    if len (head_rows) < len (base_rows):
        left = collections.Counter ((s, target (r)) for s, _, r in head_rows)
        missing = []
        for s, where, r in base_rows:
            if left[(s, target (r))] > 0:
                left[(s, target (r))] -= 1
            else:
                missing.append (f'{s} {where} ({target (r)})')
        findings.append (f'{name}: {len (head_rows)} assertion row(s), the base has {len (base_rows)}'
                         + (': gone ' + '; '.join (missing[:20]) + (' ...' if len (missing) > 20 else '') if missing else ''))

    # (b) new gates
    base_any = collections.Counter ((step_key (k, i, s), json.dumps (e, sort_keys=True))
                                    for k, i, s in steps_of (base) for e in s.get ('expectAny') or [])
    for k, i, s in steps_of (head):
        key = renamed.get (step_key (k, i, s), step_key (k, i, s))
        for a, either in enumerate (s.get ('expectAny') or []):
            sig = (key, json.dumps (either, sort_keys=True))
            if base_any[sig] > 0:
                base_any[sig] -= 1
            else:
                what = either.get ('name') if isinstance (either, dict) else None
                findings.append (f'{name}: {step_key (k, i, s)} expectAny[{a}]: new or changed expectAny'
                                 + (f' ("{what}")' if what else '') + ': one expectation for every version and language')
    base_names, head_names = gate_variables (base), gate_variables (head)
    gated = collections.Counter ((s, json.dumps (r, sort_keys=True)) for s, _, r in base_rows if uses (r, base_names))
    for s, where, r in head_rows:
        found = uses (r, head_names)
        if not found:
            continue
        sig = (s, json.dumps (r, sort_keys=True))
        if gated[sig] > 0:
            gated[sig] -= 1
        else:
            findings.append (f'{name}: {s} {where} ({target (r)}): reads ' + ', '.join ('${' + v + '}' for v in found)
                             + ': a version or language gate')
    skip_base = base.get ('skipInLanguage') if isinstance (base.get ('skipInLanguage'), dict) else {}
    skip_head = head.get ('skipInLanguage') if isinstance (head.get ('skipInLanguage'), dict) else {}
    for lang in sorted (set (map (str.upper, map (str, skip_head))) - set (map (str.upper, map (str, skip_base)))):
        findings.append (f'{name}: skipInLanguage {lang}: new language gate')
    if head.get ('skip') and not base.get ('skip'):
        findings.append (f'{name}: skip: the check is taken out')
    b, h = version (base.get ('minArchicad', 0)), version (head.get ('minArchicad', 0))
    if b is not None and h is not None and h > b:
        findings.append (f'{name}: minArchicad {base.get ("minArchicad", "none")} -> {head.get ("minArchicad")}: a version gate')

    # (c) wider tolerances: rows paired by step and what they read, in order
    pool = collections.defaultdict (list)
    for s, where, r in base_rows:
        pool[(s, target (r))].append (r)
    for s, where, r in head_rows:
        olds = pool.get ((s, target (r)))
        if not olds:
            continue
        old = olds.pop (0)
        if 'approx' in r and 'approx' in old and tol_of (r) > tol_of (old):
            findings.append (f'{name}: {s} {where} ({target (r)}): tol {tol_of (old):g} -> {tol_of (r):g}')
        elif 'approx' in r and 'eq' in old and is_number (old['eq']):
            findings.append (f'{name}: {s} {where} ({target (r)}): eq {old["eq"]} -> approx with tol {tol_of (r):g}')
    return findings


def changed_expectations (name, base, head):
    """Expectations of the base that the head no longer has as they were (changed or removed),
    and file-level gates that changed: what makes an existing check's change need a person."""
    if head is None:
        return [f'{name}: deleted']
    if not isinstance (head, dict):
        return [f'{name}: not a check object']
    removed, renamed = align (base, head)
    out = [f'{name}: {key}: step removed' for key in removed]
    left = collections.Counter ((s, json.dumps (r, sort_keys=True)) for s, _, r in assertions (head, renamed))
    for s, where, r in assertions (base):
        sig = (s, json.dumps (r, sort_keys=True))
        if left[sig] > 0:
            left[sig] -= 1
        else:
            out.append (f'{name}: {s} {where} ({target (r)}): changed or removed')
    head_any = collections.Counter ((renamed.get (step_key (k, i, s), step_key (k, i, s)), json.dumps (e, sort_keys=True))
                                    for k, i, s in steps_of (head) for e in s.get ('expectAny') or [])
    for k, i, s in steps_of (base):
        for a, either in enumerate (s.get ('expectAny') or []):
            sig = (step_key (k, i, s), json.dumps (either, sort_keys=True))
            if head_any[sig] > 0:
                head_any[sig] -= 1
            else:
                out.append (f'{name}: {step_key (k, i, s)} expectAny[{a}]: changed or removed')
    for key in ('skipInLanguage', 'skip', 'minArchicad'):
        if base.get (key) != head.get (key):
            out.append (f'{name}: {key} changed')
    return out


# --- git ---------------------------------------------------------------------------------------

def git (*args):
    return subprocess.run (['git', *args], capture_output=True, text=True, encoding='utf-8', check=True).stdout


def read_at (ref, path):
    try:
        return json.loads (git ('show', f'{ref}:{path}'))
    except subprocess.CalledProcessError:
        return None
    except ValueError:
        return 'unparsable'


def check_refs (base, head):
    """Findings of the change from the merge base of base and head to head."""
    merge_base = git ('merge-base', base, head).strip ()
    findings = []
    for line in git ('diff', '--name-status', '-M', merge_base, head).splitlines ():
        parts = line.split ('\t')
        status, paths = parts[0], parts[1:]
        old, new = paths[0], paths[-1]
        for path in {old, new}:
            if GENERATED_DOCS.match (path):
                findings.append (f'{path}: generated by the weekly release; change its generator or source instead')
        if status.startswith ('A') or not old.startswith (CHECKS) or not old.endswith ('.json'):
            continue
        before = read_at (merge_base, old)
        if not isinstance (before, dict):
            continue
        if status.startswith ('D') or not new.startswith (CHECKS):
            after = None
        else:
            after = read_at (head, new)
            if after == 'unparsable':
                findings.append (f'{new}: not valid JSON')
                continue
        findings.extend (compare (new if after is not None else old, before, after))
    return findings


def load (path):
    try:
        with open (path, encoding='utf-8') as f:
            return json.load (f)
    except FileNotFoundError:
        return None


def main (argv=None):
    p = argparse.ArgumentParser (description=__doc__.split ('\n')[0])
    p.add_argument ('--base', help='the base ref (compared from its merge base with --head)')
    p.add_argument ('--head', default='HEAD')
    p.add_argument ('--approved', action='store_true', help=f'labelled {LABEL}: report, do not fail')
    p.add_argument ('--compare', nargs=2, metavar=('BASE_JSON', 'HEAD_JSON'))
    p.add_argument ('--any-change', action='store_true', help='with --compare: fail on any changed expectation')
    args = p.parse_args (argv)

    if args.compare:
        base, head = load (args.compare[0]), load (args.compare[1])
        if not isinstance (base, dict):
            print ('the base has no such check: nothing to compare')
            return 0
        findings = compare (args.compare[1], base, head)
        if args.any_change:
            findings += [f for f in changed_expectations (args.compare[1], base, head) if f not in findings]
    elif args.base:
        findings = check_refs (args.base, args.head)
    else:
        p.error ('give --base or --compare')

    if not findings:
        print ('No existing check is weakened and no generated doc is changed.')
        return 0
    if args.approved:
        print (f'::notice::{len (findings)} guardrail finding(s), approved with the {LABEL} label:')
        print ('\n'.join ('  ' + f for f in findings))
        return 0
    for f in findings:
        print (f'::error::{f}')
    print (f'\n{len (findings)} guardrail finding(s). Fix the command, not the check (CLAUDE.md, "Checks: never weaken '
           f'to pass"). A maintainer who has the evidence sets the {LABEL} label and re-runs this job.')
    return 1


if __name__ == '__main__':
    sys.exit (main ())
