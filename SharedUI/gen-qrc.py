#!/usr/bin/env python3
"""Regenerate SharedUI.qrc from the files in this folder.

Run after adding or removing a QML file or icon:  python SharedUI/gen-qrc.py
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parent
FOLDERS = ("theme", "foundation", "components", "controls", "assets")

files = sorted(
    p.relative_to(ROOT).as_posix()
    for folder in FOLDERS
    for p in (ROOT / folder).rglob("*")
    if p.is_file() and (p.suffix in (".qml", ".png") or p.name == "qmldir")
)
lines = ["<RCC>", '  <qresource prefix="/SharedUI">']
lines += [f"    <file>{f}</file>" for f in files]
lines += ["  </qresource>", "</RCC>", ""]
(ROOT / "SharedUI.qrc").write_text("\n".join(lines), encoding="utf-8", newline="\n")
print(f"SharedUI.qrc: {len(files)} files")
