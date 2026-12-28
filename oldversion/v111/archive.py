from pathlib import Path
base=Path('oldversion/v109/archive.py').read_text(encoding='utf-8-sig')
exec(base[:base.index('refs=set()')])
D=M/'v111'
data=[D/'cap111.bin',*sorted(D.glob('proof111_??.dat'))]
assert len(data)==21
batch('v111','proof',data)
batch('v110','ms25table',(M/'v110/ms25').glob('*.*'))
exec(base[base.index('def pack(job):'):])

