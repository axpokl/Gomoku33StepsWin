from pathlib import Path
base=Path('oldversion/v109/archive.py').read_text(encoding='utf-8-sig')
exec(base[:base.index('refs=set()')])
D=M/'v114'
data=[D/'cap114.bin',*sorted(D.glob('proof114_??.dat'))]
assert len(data)==21
batch('v114','proof',data)
exec(base[base.index('def pack(job):'):])

