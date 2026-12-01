#!/usr/bin/env python3
"""Source-level guard; not a substitute for a Qt runtime test."""
from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'src/app/main.cpp').read_text()
start=s.index('if(diagnose){')
end=s.index('qputenv(',start)
block=s[start:end]
assert 'ssd::collectDiagnostics()' in block
assert 'ssd::diagnosticsJson(report)' in block
assert 'ssd::diagnosticsText(report)' in block
assert 'ssd::Monitor' not in block
assert 'monitor.collect(' not in block
assert '--json requires --diagnose' in s
print('GUI diagnostics source contract: passed (Qt runtime not tested)')
