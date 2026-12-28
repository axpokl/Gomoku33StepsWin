from pathlib import Path
base=Path('oldversion/v109/archive.py').read_text(encoding='utf-8-sig')
exec(base[:base.index('refs=set()')])
D=M/'v113'
data=[D/'cap113.bin',*sorted(D.glob('proof113_??.dat'))]
assert len(data)==21
batch('v113','proof',data)
exec(base[base.index('def pack(job):'):])

