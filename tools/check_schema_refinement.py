"""Compare main's schemas with the proposed merge for both schema commands.

Read C++ schemas with generate_addon_docs.py and write a JSON report of changed
validation rules, descriptions, and added definition names.
"""

import argparse
from concurrent.futures import ThreadPoolExecutor
from io import BytesIO
import json
from pathlib import Path
import subprocess
import sys
import tarfile
from tempfile import TemporaryDirectory

import schemas


def run(command, repo, env=None):
    result = subprocess.run(command, cwd=repo, env=env, capture_output=True, timeout=900)
    if result.returncode:
        raise ValueError(result.stderr.decode("utf-8", errors="replace").strip())
    return result.stdout


def git(repo, *args, env=None):
    return run(["git", "-c", "core.hooksPath=/dev/null", *args], repo, env)


def snapshot(repo, ref, directory, env, extra_paths=()):
    """Read a revision's schemas using this checkout's documentation generator."""
    archive = git(repo, "archive", ref, "archicad-addon/Sources", "archicad-addon/devkits.json", *extra_paths, env=env)
    with tarfile.open(fileobj=BytesIO(archive)) as tar:
        if any(not (member.isfile() or member.isdir()) for member in tar.getmembers()):
            raise ValueError("Source snapshots must contain only regular files and directories")
        tar.extractall(directory, filter="data")
    tools = directory / "tools"
    tools.mkdir()
    (tools / "generate_addon_docs.py").write_bytes((Path(__file__).parent / "generate_addon_docs.py").read_bytes())
    docs = directory / "docs/archicad-addon"
    docs.mkdir(parents=True)
    run([sys.executable, "-I", "tools/generate_addon_docs.py"], directory)
    return schemas.load_snapshot(docs)


def validate(repo, base, head, *, input_options=False):
    """Compare base with the proposed merge and return differences and commit IDs."""
    tree = git(repo, "merge-tree", "--write-tree", base, head).decode().splitlines()[0]
    with TemporaryDirectory(prefix="tapir-schema-") as temporary:
        directory = Path(temporary)
        paths = ()
        if input_options:
            # Only the manual schema action needs Grasshopper. Use the trusted
            # checkout's generator and read only data from the synthetic tree.
            import generate_gh_input_options as options

            paths = (options.TOOL_SETTINGS.as_posix(), options.OUTPUT.as_posix())
        with ThreadPoolExecutor(max_workers=2) as pool:
            before = pool.submit(snapshot, repo, base, directory / "base", None)
            after = pool.submit(snapshot, repo, tree, directory / "candidate", None, paths)
            baseline, candidate = before.result(), after.result()
        annotations = []
        changes = list(schemas.compare(baseline, candidate, annotation_changes=annotations))
        generated = {}
        if input_options and not changes:
            source = directory / "candidate"
            expected = options.render(options.build(source, commands=candidate[1]))
            current = (source / options.OUTPUT).read_text(encoding="utf-8")
            generated["input_options"] = None if current == expected else expected
    return {
        **generated,
        "base": base,
        "head": head,
        "tree": tree,
        "commands": len(baseline[1]),
        "definitions": len(baseline[0]),
        "added_definitions": sorted(candidate[0].keys() - baseline[0].keys()),
        "structural_differences": changes,
        "annotation_differences": annotations,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", required=True)
    parser.add_argument("--head", required=True)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--input-options", action="store_true", help="Report any required Grasshopper table refresh")
    args = parser.parse_args()
    report = validate(Path.cwd(), args.base, args.head, input_options=args.input_options)
    args.out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"Compared {report['commands']} commands and {report['definitions']} existing definitions.")
    for change in report["structural_differences"]:
        print(change)
    return int(bool(report["structural_differences"]))


if __name__ == "__main__":
    sys.exit(main())
