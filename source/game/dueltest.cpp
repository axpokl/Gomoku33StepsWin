// Headless checks for the real background worker, board orientation and both mate signs.
#include "main.cpp"

void position(initializer_list<int> line){
 panel::stop();State s;
 for(int m:line)s.play(m);
 require(!s.in&&!s.winner);trail.assign(1,s);
}
void finishScan(){
 auto start=Clock::now();MSG msg;
 while(duel::view.running){
  while(PeekMessageW(&msg,window,0,0,PM_REMOVE))DispatchMessageW(&msg);
  require(Clock::now()-start<chrono::seconds(8));Sleep(1);
 }
 panel::stop();require(duel::view.tested==225-game().ply());
 printf("ply=%d local=%d candidates=%d engine=%d/%d elapsed_ms=%.1f\n",game().ply(),duel::view.tested,duel::wins(),duel::view.done,duel::view.queued,chrono::duration<double,milli>(Clock::now()-start).count());
}
void mate(int z,int total){
 int move=-1,found=0;
 auto stats=panel::run(game(),{{z,226}},Clock::now()+chrono::seconds(4),panel::generation,[&](int x,int m,int n){
  require(x==z&&m!=z&&!game().board[m]);move=m;found=n;
 },true);
 printf("Rapfi ply=%d point=%d response=%d mate_ply=%d expected=%d searched=%d\n",game().ply(),z,move,found,total,stats.done);
 require(stats.done==1&&found==total);
}
int main(){
 setbuf(stdout,nullptr);human=2;ai=true;soundOn=false;
 tactics::init();openCompact(book);readReference();applyPublished(book);
 WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.lpszClassName=L"G33DuelTest";wc.hInstance=GetModuleHandleW(NULL);
 require(RegisterClassW(&wc));window=CreateWindowW(wc.lpszClassName,L"",0,0,0,0,0,HWND_MESSAGE,nullptr,wc.hInstance,nullptr);
 require(window);
 try{
  position({108,0,109,2,110,4});
  analyze();finishScan();
  require(duel::view.done>0&&duel::visible(107)&&duel::visible(111)&&duel::wins()>=2);
  for(int z:{107,111}){
   auto c=duel::view.cell[z];require(!c.engine&&c.total==9&&c.distance(6)==3&&duel::label(c,6,2)==L"3"&&duel::label(c,6,1)==L"9");
  }
  mate(111,9);
  position({108,0,109,2,110,4,111});analyze();finishScan();mate(6,9);
  for(int z=0;z<225;z++)if(!game().board[z])require(duel::visible(z)&&duel::view.cell[z].distance(7)==1);
  position({0,108,2,109,4,110,6,111,33});analyze();finishScan();
  for(int z:{107,112}){auto c=duel::view.cell[z];require(!c.black()&&c.total==10&&c.distance(9)==1);}
  position({0,108,2,109,4,110,6,111});analyze();finishScan();require(!duel::wins());
  // A real move after ply 33 can still complete a line in a free game.
  State late;
  for(int j=0;j<13;j++){late.play(15*(j/6)+2*(j%6));late.play(210-15*(j/6)+2*(j%6));}
  for(int m:{108,121,109,123,110,125,111,127})late.play(m);
  require(late.ply()==34&&!late.in&&!late.winner);trail.assign(1,late);ai=false;analyze();finishScan();
  require(duel::view.cell[107].total==35&&duel::view.cell[112].distance(34)==1);
  position({111});ai=true;analyze();unsigned old=panel::generation;
  position({111,0});analyze();SendMessageW(window,duel::MATE,old,47|(19<<8)|(7<<16));
  require(!duel::view.cell[47].engine);finishScan();
  printf("two_player_ok=1 late_win=35 stale_ignored=1\n");
 }catch(...){panel::stop();return 2;}
 DestroyWindow(window);
}
