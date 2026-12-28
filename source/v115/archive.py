from pathlib import Path
base=Path('oldversion/v109/archive.py').read_text(encoding='utf-8-sig')
exec(base[:base.index('refs=set()')])
D=M/'v115'
data=[D/'cap115.bin',*sorted(D.glob('proof115_??.dat'))]
assert len(data)==21
batch('v115','proof',data)
exec(base[base.index('def pack(job):'):])

