#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Fail if this repository reaches outside its layer. Run from any directory.

  python3 -IB tools/check_layers.py [ROOT]

mARScom-directory is a leaf (LAYERS.md). The check reads every source and build file under
ROOT (default: this checkout) and reports:
  - a Python import that is neither the standard library, a module of this repository, nor
    listed in layers.json python_allowed; or that is listed in python_forbidden;
  - a C or C++ include that is neither a file of this repository, a standard header without
    a directory, nor allowed by layers.json; or that layers.json forbids;
  - the name of another mARScom child or of a legacy source tree in a source or build file.
It covers literal includes and static imports. Dynamic loading, macro includes and link-time
edges need separate review. Exit 0 clean, 1 with one line per violation.
"""
import ast
import json
import re
import sys
from pathlib import Path

INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*([<"])([^">]+)[">]', re.M)
NATIVE = {".h", ".hh", ".hpp", ".c", ".cc", ".cpp", ".cxx", ".inl"}
BUILD_NAMES = {"CMakeLists.txt", "Makefile", "meson.build", "pyproject.toml", "setup.py", "setup.cfg"}
BUILD_SUFFIXES = {".cmake", ".sh", ".mk"}
SKIP_DIRS = {".git", "build", "__pycache__"}


def files(root):
    for path in sorted(root.rglob("*")):
        if path.is_file() and not SKIP_DIRS & set(path.relative_to(root).parts[:-1]):
            yield path


def imports(path):
    for node in ast.walk(ast.parse(path.read_text(), str(path))):
        if isinstance(node, ast.Import):
            for alias in node.names:
                yield alias.name
        elif isinstance(node, ast.ImportFrom) and not node.level:
            yield node.module or ""


def violations(root, policy):
    root = root.resolve()
    paths = list(files(root))
    local = {p.stem for p in paths if p.suffix == ".py"} | {
        p.name for p in root.rglob("*") if p.is_dir() and (p / "__init__.py").exists()}
    native = {p.relative_to(root).as_posix() for p in paths if p.suffix in NATIVE}
    for path in paths:
        name = path.relative_to(root).as_posix()
        source = path.suffix == ".py" or path.suffix in NATIVE
        if not (source or path.name in BUILD_NAMES or path.suffix in BUILD_SUFFIXES):
            continue
        text = path.read_text(errors="replace")
        if name != "tests/test_check_layers.py":  # its fixtures name the siblings
            for word in policy["forbidden_text"]:
                if word.lower() in text.lower():
                    yield f"{name}: names {word}"
        if path.suffix == ".py":
            for module in sorted(set(imports(path))):
                top = module.split(".")[0]
                if top in policy["python_forbidden"]:
                    yield f"{name}: imports {module} (forbidden in this layer)"
                elif not (top in sys.stdlib_module_names or top in local or top in policy["python_allowed"]):
                    yield f"{name}: imports {module} (outside this repository)"
        elif path.suffix in NATIVE:
            for delimiter, target in INCLUDE.findall(text):
                beside = (path.parent / target).resolve()
                if target in policy["include_forbidden"] or target.startswith(
                        tuple(policy["include_forbidden_prefixes"])):
                    yield f"{name}: includes {target} (forbidden in this layer)"
                elif target in native or (beside.is_file() and root in beside.parents):
                    continue
                elif target in policy["include_allowed"] or target.startswith(
                        tuple(policy["include_allowed_prefixes"])):
                    continue
                elif delimiter == "<" and "/" not in target:
                    continue
                else:
                    yield f"{name}: includes {target} (outside this repository)"


def main(argv):
    here = Path(__file__).resolve().parent.parent
    root = Path(argv[1]) if len(argv) > 1 else here
    errors = list(violations(root, json.loads((here / "layers.json").read_text())))
    if errors:
        print("Unapproved layer dependencies:\n" + "\n".join(errors), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
