from pathlib import Path
s=Path("oldversion/v107")
def src(n):return (s/n).read_text('ascii')
def write(n,t):(s/n).write_text(t,encoding='ascii')
p=src('loader.h').replace('"trial.h"','"focus.h"').replace('for(int h=0;h<20;h++)','for(int h=0;h<40;h++)')
for name in ['records','plan','engine']:
 p=p.replace('sprintf(fn,D7 "'+name,'sprintf(fn,"%s'+name)
p=p.replace('.csv",h)', '.csv",h<20?"map/v107/":D7,h%20)').replace('.proof",h)', '.proof",h<20?"map/v107/":D7,h%20)')
p=p.replace('D7 "scratch_graph.bin"','"map/v107/scratch_graph.bin"')
write('second.h',p.replace('free(tr.v);free(seen);',(s/'direct.h').read_text()+'free(tr.v);free(seen);'))
p=src('merge.c').replace('map/v107/','map/v107/refine/').replace('"loader.h"','"second.h"')
p=p.replace('a.span<need||(!prior&&a.j>=NG&&firstGap4[a.j]<15&&need)','!prior&&a.j>=NG&&firstGap4[a.j]<15')
write('select.c',p)
write('audit.c',src('count.c').replace('"merge.c"','"select.c"'))
write('lines.c',src('paths.c').replace('"count.c"','"audit.c"'))
write('compare.py',src('stats.py').replace("map/v107'","map/v107/refine'").replace('../v106/optimized/pending_unique.csv','../pending_unique.csv').replace('==40038','==20533'))


