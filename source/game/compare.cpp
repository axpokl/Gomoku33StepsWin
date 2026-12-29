#define _WIN32_WINNT 0x0A00
#include "engine.hpp"
#include "compact.hpp"
int main(){
 Book tiny;auto s=Clock::now();openCompact(tiny);printf("load_ms=%.2f\n",chrono::duration<double,milli>(Clock::now()-s).count());
 book.open();int rows=0,defenses=0;
 for(int id=0;id<int(book.entries.size());id++){
  require(!!book.entries[id]==!!tiny.entries[id]);if(!book.entries[id])continue;
  auto p=book.page(id),q=tiny.page(id);rows++;
  for(int w=0;w<225;w++){
   require(p.cap[w]==q.cap[w]&&p.link[w]==q.link[w]&&p.rank[w]==q.rank[w]&&p.freq[w]==q.freq[w]);
   if(p.cap[w]){defenses++;require(p.move[w]==q.move[w]);}
  }
 }
 printf("rows=%d defenses=%d differences=0\n",rows,defenses);
}
