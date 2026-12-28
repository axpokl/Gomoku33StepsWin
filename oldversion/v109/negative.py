import os,subprocess,shutil,csv
from pathlib import Path
p=Path('map/v109/negative')
p.mkdir()
src=Path('map/v109')
test=p/'map/v109';test.mkdir(parents=True)
game=p/'map/v108';game.mkdir()
def run(name):
 proc=subprocess.run([str(Path('judge109.exe').resolve()),'108'],cwd=p,capture_output=True,text=True)
 assert proc.returncode==2,(name,proc.stdout,proc.stderr)
 print(name,proc.returncode,(proc.stderr.strip() or 'rejected by worker'),flush=True)
try:
 play=game/'play_00.csv'
 cap=test/'cap108.bin'
 shutil.copyfile('map/v108/play_00.csv',play)
 shutil.copyfile(src/'cap108.bin',cap)
 for f in src.glob('proof108_*.dat'):os.link(f,test/f.name)
 with play.open('r+b')as f:
  head=f.readline();line=f.readline();f.seek(len(head));f.write(line.replace(b'0,1,33',b'0,1,31'))
 run("lower root limit")
 with play.open('r+b')as f:
  f.seek(len(head));f.write(line.replace(b'a1:130001:6',b'a1:130001:0'))
 run('wrong link direction')
 with play.open('r+b')as f:f.seek(len(head));f.write(line)
 with cap.open('r+b')as f:f.write(bytes([0]))
 run('omit legal defense')
 shutil.copyfile(src/'cap108.bin',cap)
 # Replace the hard link with a private file before mutation.
 a=test/'proof108_00.dat';a.unlink();shutil.copyfile(src/a.name,a)
 import struct
 with a.open('r+b')as f:
  while True:
   k,n=struct.unpack('<ii',f.read(8))
   start=f.tell();buf=f.read(n)
   if n>=4 and buf[0]>=64 and buf[1]>0:break
  f.seek(start);f.write(bytes([255]))
 run('illegal leaf status')
 with a.open('r+b')as f:
  f.seek(start);f.write(buf);f.seek(start+3);f.write(bytes([255]))
 run('invalid VCT attack')
 with a.open('r+b')as f:f.truncate(start+1)
 run('truncated proof')
finally:
 for q in test.glob('proof*.dat'):q.unlink()
 for q in [play,cap]:
  if q.exists():q.unlink()
 for q in [test,game,p/'map',p]:q.rmdir()
