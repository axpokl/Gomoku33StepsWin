from pathlib import Path
S=Path('oldversion/v107')
for file,parts in [('second.h',20),('all.h',40)]:
 p=(S/file).read_text()
 if 'parallel7(' in p:continue
 p=p.replace('static void load7(void){','#include "parallel.h"\nstatic void load7(void){')
 p=p[:p.index(' int cut=0;')]+' parallel7('+str(parts)+');\n'+p[p.index('free(tr.v);free(seen);'):]
 (S/file).write_text(p,encoding='ascii')

