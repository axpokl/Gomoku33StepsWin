from pathlib import Path
s=Path('source/v136/farm.hpp').read_text()
s=s[s.index('Choice mate('):s.index('Board decode130')].replace('Choice mate(','Choice probe142(').replace('int frame=0','int frame,int sorted,vector<string> seq').replace('transform(frame,x)','transform(frame,sorted?x:z(seq[n]))').replace('if(!strncmp(line,"ERROR"','raw142<<line;if(!strncmp(line,"ERROR"')
Path('source/v142/trace.hpp').write_text(s)
