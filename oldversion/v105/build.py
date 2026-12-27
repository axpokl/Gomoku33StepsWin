from pathlib import Path
here=Path(__file__).resolve().parent
def old(f):return (here.parent/'v104'/f).read_text('ascii')
def make(f,s):(here/f).write_text(s,encoding='ascii')
s=old('policy.c').replace('"extensions.h"','"../v104/extensions.h"')
s=s.replace('static void loadpool4(void){','#include "extra.h"\nstatic void loadpool4(void){').replace('extra104();','extra104();add5();')
s=s.replace('t>=initial4&&!direct4[t].total','t>=initial4&&!direct4[t].total&&!(t>=start5&&one4[t])')
s=s.replace('s.origin==3?', 's.origin==4?"hunt":s.origin==3?')
s=s.replace('D4 "', 'V5 "').replace('V5 "scratch_choices','D4 "scratch_choices')
make('policy.c',s)
for name in ['count.c','paths.c']:
 make(name,old(name).replace('D4 "', 'V5 "'))
s=old('stats.py').replace("D=Path('map/v104')","D=Path('map/v105')").replace("old=bykey('../v103","old=bykey('../v104").replace('==149522','==15298')
make('stats.py',s)
