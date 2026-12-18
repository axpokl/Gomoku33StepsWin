#include "book.h"
#include "replay.h"
#include "search.h"
#include "audit.h"
int main(int argc,char **argv){
 init();setbuf(stdout,NULL);
 if(argc==2&&!strcmp(argv[1],"audit"))return audit_outputs();
 return search_main(argc,argv);
}
