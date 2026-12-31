"""Validate each archived file before building. Generated build outputs are ignored."""
from pathlib import Path
import hashlib
base=Path(__file__).resolve().parent.parent
index=(base/'SHA256SUMS.txt').read_text('utf8').splitlines()
seen=set()
for row in index:
    digest,rel=row.split('  ',1)
    p=(base/rel).resolve()
    if base not in p.parents or p in seen or hashlib.sha256(p.read_bytes()).hexdigest()!=digest:
        raise ValueError('file mismatch: '+rel)
    seen.add(p)
if len(index)<30:raise ValueError('incomplete list')
print('FILES PASS',len(seen))
