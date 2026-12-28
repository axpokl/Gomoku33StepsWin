from pathlib import Path
base=Path('oldversion/v109/archive.py').read_text(encoding='utf-8-sig')
exec(base[:base.index('refs=set()')])
D=M/'v112'
data=[D/'cap112.bin',*sorted(D.glob('proof112_??.dat'))]
assert len(data)==21
batch('v112','proof',data)
exec(base[base.index('def pack(job):'):])

