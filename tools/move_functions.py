"""Move whole C++ definitions between files verbatim, and carry pull requests along (#3214).

The refactor of the add-on splits its largest source files without stopping anyone's work. This
tool does the mechanical part, so no definition is retyped:

    python tools/move_functions.py list archicad-addon/Sources/ElementCommands.cpp
    python tools/move_functions.py move <src.cpp> <dest.cpp> <name> [<name> ...]
    gh pr diff 1234 > pr.diff
    python tools/move_functions.py touched pr.diff
    python tools/move_functions.py port pr.diff

list     prints the top-level definitions of a file: line, kind and qualified name.
move     cuts the named definitions (a function, a member function `Class::Name`, a class, a
         variable), each with the comment directly above it, out of <src> and appends them to <dest>
         unchanged, inside the same namespaces. A new <dest> starts with <src>'s #include lines.
         A name matches a definition's qualified name, or its last part when that is unique.
         A definition inside a top-level #if block takes its #if lines along (an #else
         alternative stays where it is, so each configuration still has one definition).
         Afterwards it warns about moved names <src> still uses: they need a declaration in a
         header, or their callers move too. The add-on's CMake collects Sources/ recursively, so
         a new file under archicad-addon/Sources/ needs no build file change.
touched  reads a unified diff (an open pull request's `gh pr diff`) and prints the definitions of
         the current files that its changes touch, so a refactor step can leave them alone.
port     applies a unified diff whose definitions have since moved: each hunk's old text is
         looked up in every source file under archicad-addon/Sources/ and replaced where it is
         found exactly once. Hunks already applied are skipped; the others are reported.

Standard library only.
"""

import argparse
import re
import sys
from pathlib import Path

SOURCES = Path('archicad-addon/Sources')
SOURCE_SUFFIXES = ('.cpp', '.hpp', '.h', '.c')


# --- reading C++ ---------------------------------------------------------------------------------

def Mask (text):
    """The text with comments, string and character literals (raw strings too) and preprocessor
    lines blanked out: same length, newlines kept, so positions stay valid and only code is left.
    Returns the masked text and the (start, end) spans of the preprocessor lines."""
    out = list (text)
    pp = []
    i, n = 0, len (text)
    lineStart = True

    def blank (a, b):
        for k in range (a, b):
            if out[k] != '\n':
                out[k] = ' '

    while i < n:
        c = text[i]
        if lineStart and c in ' \t':
            i += 1
            continue
        if lineStart and c == '#':
            j = i
            while j < n:
                end = text.find ('\n', j)
                end = n if end < 0 else end
                if end > 0 and text[end - 1] == '\\':
                    j = end + 1
                    continue
                break
            start = text.rfind ('\n', 0, i) + 1
            pp.append ((start, end))
            blank (i, end)
            i = end
            continue
        lineStart = False
        if c == '\n':
            lineStart = True
            i += 1
        elif text.startswith ('//', i):
            end = text.find ('\n', i)
            end = n if end < 0 else end
            blank (i, end)
            i = end
        elif text.startswith ('/*', i):
            end = text.find ('*/', i + 2)
            end = n if end < 0 else end + 2
            blank (i, end)
            i = end
        elif c == 'R' and i + 1 < n and text[i + 1] == '"' and (i == 0 or not (text[i - 1].isalnum () or text[i - 1] == '_') or text[i - 1] in 'LuU8'):
            m = re.match (r'R"([^()\\\s]{0,16})\(', text[i:])
            if not m:
                i += 1
                continue
            close = ')' + m.group (1) + '"'
            end = text.find (close, i + m.end ())
            end = n if end < 0 else end + len (close)
            blank (i + 2, end - 1)
            i = end
        elif c in '"\'':
            if c == "'" and re.search (r'(?<![\w.])\.?\d[\w.\']*$', text[max (0, i - 40):i]) and i + 1 < n and text[i + 1].isalnum ():
                i += 1  # a digit separator (1'000), not a char literal (U'A')
                continue
            j = i + 1
            while j < n and text[j] != c and text[j] != '\n':
                j += 2 if text[j] == '\\' else 1
            blank (i + 1, min (j, n))
            i = j + 1
        else:
            i += 1

    # Count only the first branch of each #if: code in #else/#elif branches is blanked too, since
    # both branches of a conditional may open the same brace (a loop written two ways).
    stack = []  # per open #if: where its skipped branch began, or None while in the first branch
    for s, e in pp:
        word = text[s:e].strip ().lstrip ('#').strip ().split (maxsplit=1)
        word = word[0] if word else ''
        if word.startswith ('if'):
            stack.append (None)
        elif word in ('else', 'elif') and stack:
            if stack[-1] is None:
                stack[-1] = e
        elif word == 'endif' and stack:
            skipFrom = stack.pop ()
            if skipFrom is not None and not any (x is not None for x in stack):
                blank (skipFrom, s)
    return ''.join (out), pp


class Definition:
    def __init__ (self, start, end, kind, name, scopes, guards, line):
        self.start, self.end = start, end  # the span cut by 'move': its comment, the code, the line end
        self.kind, self.name, self.scopes, self.line = kind, name, scopes, line
        self.guards = guards  # the #if lines it is inside (each in its first branch)
        self.guarded = bool (guards)


def _Name (head):
    """The kind and qualified name of a top-level item from the code before its body."""
    head = ' '.join (head.split ())
    m = re.match (r'(?:template\s*<.*?>\s*)?(?:typedef\s+)?(class|struct|union|enum(?:\s+class)?)\s+([\w:]+)', head)
    if m and '(' not in head.split (m.group (2), 1)[0]:
        return m.group (1).split ()[0], m.group (2)
    depth = 0
    for k, ch in enumerate (head):
        if ch == '<':
            depth += 1
        elif ch == '>':
            depth -= 1
        elif ch == '(' and depth <= 0:
            m = re.search (r'((?:[\w~]+\s*::\s*)*(?:operator\s*\S+?|~?\w+))\s*$', head[:k])
            if m:
                return 'function', re.sub (r'\s+', '', m.group (1))
            break
    m = re.search (r'([\w:]+)\s*(?:\[[^\]]*\]\s*)*(?:=.*)?$', head.split ('{')[0].rstrip (';').strip ())
    return 'variable', m.group (1) if m else head[:40]


def Parse (text):
    """The top-level definitions of a source file, in order."""
    code, pp = Mask (text)
    lineOf = _LineIndex (text)
    items = []
    scopes = []          # [(name, depth)] of the enclosing namespaces
    depth = paren = 0
    start = None
    i, n = 0, len (code)
    while i < n:
        c = code[i]
        scopeDepth = scopes[-1][1] if scopes else 0
        if start is None and depth == scopeDepth and not c.isspace () and c != '}':
            start = i
        if c in '()' and depth == scopeDepth:  # only a head's parentheses: an #if inside a body may split some
            paren += 1 if c == '(' else -1
        elif c == '{':
            if start is not None and depth == scopeDepth and paren == 0:
                m = re.fullmatch (r'\s*(?:inline\s+)?namespace\s*([\w:]*)\s*', code[start:i])
                if m:
                    depth += 1
                    scopes.append ((m.group (1), depth))
                    start = None
                    i += 1
                    continue
            depth += 1
        elif c == '}':
            depth -= 1
            if depth < scopeDepth:
                if not scopes:
                    raise ValueError (f'unbalanced braces at line {lineOf (i)}')
                scopes.pop ()
                start = None
            elif depth == scopeDepth and paren == 0 and start is not None:
                j = i + 1
                while j < n and code[j] in ' \t\r\n':
                    j += 1
                end = j + 1 if j < n and code[j] == ';' else i + 1
                items.append ((start, end, list (scopes)))
                start = None
                paren = 0
                i = end
                continue
        elif c == ';' and start is not None and depth == scopeDepth and paren == 0:
            items.append ((start, i + 1, list (scopes)))
            start = None
            paren = 0
        i += 1
    if depth != 0 or scopes:
        where = f'the definition at line {lineOf (start)}' if start is not None else f'namespace {scopes[-1][0] or "{"}' if scopes else 'the file'
        raise ValueError (f'unbalanced braces from {where} to the end of the file (an #if that splits a brace?)')

    spans = [(s, e) for s, e, _ in items]
    directives = []  # (position, the #if lines open there): top-level preprocessor lines only
    open_ = []
    for s, e in pp:
        if any (a <= s < b for a, b in spans):
            continue  # inside a definition
        line = text[s:e].strip ()
        word = line.lstrip ('#').strip ().split (maxsplit=1)
        word = word[0] if word else ''
        if word.startswith ('if'):
            open_.append (line)
        elif word == 'endif' and open_:
            open_.pop ()
        directives.append ((s, list (open_)))

    result = []
    for (s, e, sc), prev in zip (items, [None] + items[:-1]):
        head = code[s:e].split ('{', 1)[0]
        kind, name = _Name (head)
        guards = []
        for pos, chain in directives:
            if pos < s:
                guards = chain
        lineStart = text.rfind ('\n', 0, s) + 1
        begin = _CommentAbove (text, lineStart, prev[1] if prev else 0)
        lineEnd = text.find ('\n', e)
        end = lineEnd + 1 if lineEnd >= 0 and not text[e:lineEnd].strip () else e
        result.append (Definition (begin, end, kind, name, [x for x, _ in sc], guards, lineOf (s)))
    return result


def _CommentAbove (text, lineStart, floor):
    """Where the comment directly above a definition starts (no blank line in between)."""
    begin = lineStart
    while begin > floor:
        prevStart = text.rfind ('\n', 0, begin - 1) + 1
        line = text[prevStart:begin].strip ()
        if line.startswith (('//', '/*', '*')) or line.endswith ('*/'):
            begin = prevStart
        else:
            break
    return max (begin, floor)


def _LineIndex (text):
    starts = [0] + [m.end () for m in re.finditer ('\n', text)]

    def lineOf (pos):
        lo, hi = 0, len (starts)
        while lo + 1 < hi:
            mid = (lo + hi) // 2
            if starts[mid] <= pos:
                lo = mid
            else:
                hi = mid
        return lo + 1
    return lineOf


def Find (definitions, name):
    exact = [d for d in definitions if d.name == name]
    if not exact and '::' not in name:
        exact = [d for d in definitions if d.name.split ('::')[-1] == name]
    if not exact:
        raise KeyError (f'no definition named {name}')
    if len (exact) > 1:
        lines = ', '.join (str (d.line) for d in exact)
        raise KeyError (f'{name} is ambiguous (lines {lines}); give it as Class::Name')
    return exact[0]


# --- move ---------------------------------------------------------------------------------------

def Move (src, dest, names):
    """Cuts the named definitions out of src and appends them to dest; returns the warnings."""
    text = src.read_text (encoding='utf-8')
    definitions = Parse (text)
    chosen = []
    for name in names:
        d = Find (definitions, name)
        if d not in chosen:
            chosen.append (d)
    chosen.sort (key=lambda d: d.start)

    blocks = []
    for d in chosen:
        piece = text[d.start:d.end]
        if not piece.endswith ('\n'):
            piece += '\n'
        if d.guards:  # it keeps its #if: the same code is compiled in the same configurations
            piece = ''.join (g + '\n' for g in d.guards) + piece + '#endif\n' * len (d.guards)
        if blocks and blocks[-1][0] == d.scopes:
            blocks[-1][1].append (piece)
        else:
            blocks.append ((d.scopes, [piece]))

    remaining = text
    for d in reversed (chosen):
        before, after = remaining[:d.start], remaining[d.end:]
        if before.endswith ('\n\n') and after.startswith ('\n'):
            after = after[1:]
        remaining = before + after
    remaining = re.sub (r'\n{3,}', '\n\n', remaining)

    if dest.exists ():
        target = dest.read_text (encoding='utf-8')
    else:
        _, pp = Mask (text)
        includes = [text[s:e].strip () for s, e in pp if text[s:e].lstrip ().startswith ('#include')]
        header = [text[s:e].strip () for s, e in pp if text[s:e].strip () == '#pragma once']
        target = '\n'.join (header + includes) + '\n' if includes or header else ''
    target = target.rstrip ('\n') + '\n' if target.strip () else ''
    for scopes, pieces in blocks:
        body = '\n'.join (pieces)
        for scope in reversed (scopes):
            body = f'namespace {scope} {{\n\n{body}\n}}\n' if scope else f'namespace {{\n\n{body}\n}}\n'
        target += ('\n' if target else '') + body
    dest.parent.mkdir (parents=True, exist_ok=True)
    dest.write_text (target, encoding='utf-8', newline='')
    src.write_text (remaining, encoding='utf-8', newline='')

    for d in chosen:  # the guarantee: every definition arrives exactly as it left
        if text[d.start:d.end].rstrip ('\n') not in target:  # its text, without the #if lines
            raise AssertionError (f'{d.name} did not arrive verbatim in {dest}')

    warnings = []
    headers = ''.join (Mask (h.read_text (encoding='utf-8'))[0] for h in src.parent.rglob ('*') if h.suffix in ('.hpp', '.h'))

    def Declared (name):
        return re.search (r'\b' + re.escape (name) + r'\s*\(', headers) is not None

    def FileLocal (d, source):
        return source[d.start:d.end].lstrip ().startswith ('static ') or '' in d.scopes

    remainingCode, _ = Mask (remaining)
    movedCode = Mask (''.join (text[d.start:d.end] for d in chosen))[0]
    for d in chosen:  # moved, but still called where it was
        if d.kind == 'function' and '::' not in d.name and re.search (r'\b' + re.escape (d.name) + r'\s*\(', remainingCode):
            if FileLocal (d, text):
                warnings.append (f'{src} still calls {d.name}, which is file-local: move its callers too, or make it shared')
            elif not Declared (d.name):
                warnings.append (f'{src} still calls {d.name}: declare it in a header, or move its callers too')
    for d in Parse (remaining):  # left behind, but called by what moved
        if d.kind == 'function' and '::' not in d.name and re.search (r'\b' + re.escape (d.name) + r'\s*\(', movedCode):
            if FileLocal (d, remaining):
                warnings.append (f'the moved code calls {d.name}, which is file-local in {src}: move it too, or make it shared')
            elif not Declared (d.name):
                warnings.append (f'the moved code calls {d.name}, which no header declares: move it too, or declare it')
    return chosen, list (dict.fromkeys (warnings))


# --- diffs: touched and port --------------------------------------------------------------------

class Hunk:
    def __init__ (self, path, old, new, oldStart):
        self.path, self.old, self.new, self.oldStart = path, old, new, oldStart


def ReadDiff (text):
    """The hunks of a unified diff: the old and new text of each (context included)."""
    hunks = []
    path = None
    lines = text.splitlines (keepends=True)
    i = 0
    while i < len (lines):
        line = lines[i]
        if line.startswith ('+++ '):
            target = line[4:].strip ().split ('\t')[0]
            path = None if target == '/dev/null' else re.sub (r'^b/', '', target)
            i += 1
            continue
        m = re.match (r'@@ -(\d+)(?:,\d+)? \+\d+(?:,\d+)? @@', line)
        if m and path:
            old, new = [], []
            i += 1
            while i < len (lines) and not lines[i].startswith (('@@', 'diff --git', '--- ', '+++ ')):
                body = lines[i]
                if body.startswith ('\\'):
                    i += 1
                    continue
                tag, rest = body[:1], body[1:]
                if tag in (' ', ''):
                    old.append (rest)
                    new.append (rest)
                elif tag == '-':
                    old.append (rest)
                elif tag == '+':
                    new.append (rest)
                i += 1
            hunks.append (Hunk (path, ''.join (old), ''.join (new), int (m.group (1))))
            continue
        i += 1
    return hunks


def SourceFiles (root):
    return sorted (p for p in (root / SOURCES).rglob ('*') if p.suffix in SOURCE_SUFFIXES and p.is_file ())


def Touched (root, hunks):
    """(file, definition name) of every definition the hunks change, where it is now."""
    found = []
    files = SourceFiles (root)
    for h in hunks:
        if Path (h.path).suffix not in SOURCE_SUFFIXES:
            continue
        candidates = [root / h.path] + [f for f in files if f != root / h.path]
        for f in candidates:
            if not f.exists ():
                continue
            text = f.read_text (encoding='utf-8')
            pos = text.find (h.old) if h.old.strip () else -1
            if pos < 0:
                continue
            try:
                definitions = Parse (text)
            except ValueError:
                found.append ((f, '(file not parsed)'))
                break
            for d in definitions:
                if d.start < pos + len (h.old) and pos < d.end:
                    found.append ((f, d.name))
            break
    unique = []
    for item in found:
        if item not in unique:
            unique.append (item)
    return unique


def Port (root, hunks):
    """Applies each hunk where its old text is now; returns (applied, skipped, failed) messages.
    Writes only C++ files under archicad-addon/Sources/. A hunk whose new text is already in its own
    file (git merged it) is skipped; one whose new text is elsewhere while its old text is also found
    is ambiguous and reported, never applied to a copy."""
    applied, skipped, failed = [], [], []
    sources = (root / SOURCES).resolve ()
    files = SourceFiles (root)
    for h in hunks:
        where = f'{h.path} (old line {h.oldStart})'
        own = root / h.path
        if Path (h.path).suffix not in SOURCE_SUFFIXES:
            skipped.append (f'{where}: not a C++ file, left to git')
            continue
        if not own.resolve ().is_relative_to (sources):
            skipped.append (f'{where}: outside {SOURCES}, left to git')
            continue
        if not h.old.strip ():
            skipped.append (f'{where}: adds a new file or only lines without context, left to git')
            continue
        if h.new != h.old and own.exists () and h.new in own.read_text (encoding='utf-8'):
            skipped.append (f'{where}: already applied')
            continue
        hits, newElsewhere = [], []
        for f in [own] + [f for f in files if f != own]:
            if not f.exists ():
                continue
            text = f.read_text (encoding='utf-8')
            count = text.count (h.old)
            if count:
                hits.append ((f, count))
            if h.new != h.old and h.new in text:
                newElsewhere.append (f)
        found = ', '.join (str (f.relative_to (root)) for f, _ in hits)
        if newElsewhere and not hits:
            skipped.append (f'{where}: already applied, in ' + ', '.join (str (f.relative_to (root)) for f in newElsewhere))
            continue
        if newElsewhere:
            failed.append (f'{where}: already applied in {newElsewhere[0].relative_to (root)}, and its old text is also in {found}: check by hand')
            continue
        if len (hits) != 1 or hits[0][1] != 1:
            failed.append (f'{where}: old text found {sum (c for _, c in hits)} times' + (f' (in {found})' if hits else ''))
            continue
        f = hits[0][0]
        text = f.read_text (encoding='utf-8')
        f.write_text (text.replace (h.old, h.new, 1), encoding='utf-8', newline='')
        applied.append (f'{where} -> {f.relative_to (root)}')
    return applied, skipped, failed


# --- command line -------------------------------------------------------------------------------

def main (argv=None):
    parser = argparse.ArgumentParser (description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers (dest='command', required=True)
    p = sub.add_parser ('list')
    p.add_argument ('file', type=Path)
    p = sub.add_parser ('move')
    p.add_argument ('src', type=Path)
    p.add_argument ('dest', type=Path)
    p.add_argument ('names', nargs='+')
    for name in ('touched', 'port'):
        p = sub.add_parser (name)
        p.add_argument ('diff', help='a unified diff file, or - for standard input')
    args = parser.parse_args (argv)
    root = Path.cwd ()

    if args.command == 'list':
        for d in Parse (args.file.read_text (encoding='utf-8')):
            print (f'{d.line:6}  {d.kind:9} {d.name}' + (f'  ({" / ".join (d.guards)})' if d.guards else ''))
        return 0
    if args.command == 'move':
        sources = (root / SOURCES).resolve ()
        for path in (args.src, args.dest):  # the bots may run this: it never writes outside the add-on's sources
            if not (root / path).resolve ().is_relative_to (sources) or path.suffix not in SOURCE_SUFFIXES:
                parser.error (f'{path} is not a C++ file under {SOURCES}')
        chosen, warnings = Move (args.src, args.dest, args.names)
        print (f'moved {len (chosen)} definition(s) from {args.src} to {args.dest}: ' + ', '.join (d.name for d in chosen))
        for w in warnings:
            print ('warning: ' + w)
        return 0
    text = sys.stdin.read () if args.diff == '-' else Path (args.diff).read_text (encoding='utf-8')
    hunks = ReadDiff (text)
    if args.command == 'touched':
        for f, name in Touched (root, hunks):
            print (f'{f.relative_to (root) if f.is_absolute () else f}: {name}')
        return 0
    applied, skipped, failed = Port (root, hunks)
    for line in applied:
        print ('applied: ' + line)
    for line in skipped:
        print ('skipped: ' + line)
    for line in failed:
        print ('FAILED:  ' + line)
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit (main ())
