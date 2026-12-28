from pathlib import Path
base=Path('oldversion/v109/archive.py').read_text(encoding='utf-8-sig')
exec(base[:base.index('refs=set()')])
D=M/'v110'
for folder,name in [(D,'proof10'),(D/'ms25','proof25')]:
 data=[folder/'cap110.bin',*sorted(folder.glob('proof110_??.dat'))]
 assert len(data)==21
 batch('v110',name,data)
exec(base[base.index('def pack(job):'):])

