from pathlib import Path
s=Path('oldversion/v107')
def src(n):return (s/n).read_text('ascii')
def write(n,t):(s/n).write_text(t,encoding='ascii')
d=src('direct.h').replace('h<20;h++','h<40;h++').replace('D7 "cut_%02d.csv",h','D7 "%s_%02d.csv",h<20?"cut":"long",h%20').replace('D7 "cut_%02d.proof",h','D7 "%s_%02d.proof",h<20?"cut":"long",h%20').replace('d<=g[i].d[w]','d<=(h<20?g[i].d[w]:33)').replace('D7 "direct.csv"','D4 "direct.csv"')
write('all.h',src('second.h').replace(src('direct.h'),d))
assert 'long' in src('all.h') and 'h<20?"cut":"long"' in src('all.h')
s0=src('select.c').replace('"second.h"','"all.h"').replace('#define D4 "map/v107/refine/"','#define D4 "map/v107/final/"')
write('final.c',s0)
write('verify.c',src('audit.c').replace('"select.c"','"final.c"'))
write('route.c',src('lines.c').replace('"audit.c"','"verify.c"'))
write('total.py',src('stats.py').replace("map/v107'","map/v107/final'").replace('../v106/optimized/','../../v106/optimized/'))

