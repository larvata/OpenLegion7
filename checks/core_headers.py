"""Require standard headers or paths inside source/core for direct includes."""
from pathlib import Path
import re
import sys

root = Path(__file__).resolve().parents[1] / "source/core"
standard = {"algorithm", "array", "bit", "charconv", "cmath", "cstdint", "cstdio", "cstdlib", "filesystem",
            "fstream", "functional", "istream", "locale", "memory", "ostream", "optional",
            "vector", "span", "stdexcept", "string", "string_view", "type_traits", "utility"}
errors = []
for path in root.rglob("*"):
    if path.suffix not in {".h", ".hpp", ".cpp", ".inc", ".cc"}:
        continue
    source = re.sub(r"\\\r?\n|/\*.*?\*/", "", path.read_text(), flags=re.S)
    for match in re.finditer(r"^\s*#\s*include(?:_next)?\s*(.*)$", source, re.M):
        target = match[1].strip()
        if target in {f"<{name}>" for name in standard}:
            continue
        if target.startswith('"') and target.endswith('"'):
            if any((base / target[1:-1]).resolve().is_relative_to(root)
                   and (base / target[1:-1]).is_file() for base in (path.parent, root)):
                continue
        errors.append(f"{path}: unexpected core dependency {target}")
if errors:
    sys.exit("\n".join(errors))
