#include "engine.hpp"
#include <gdiplus.h>
#include <windowsx.h>
#include <commdlg.h>
#include <cmath>
#include <thread>
#include <mmsystem.h>
using namespace Gdiplus;
const int WIDTH=1220,HEIGHT=816,S=46,X=80,Y=127;
struct Theme{int ink,paper,wood,grid,button,accent,soft;const wchar_t* name;};
const Theme themes[]={
 {0x153F3E,0xF5F3EC,0xE6BE88,0x805D39,0xDFE8E3,0x9D4B22,0xF0D2A8,L"榧木"},
 {0x254669,0xEAF1F7,0xCADCE6,0x607C8F,0xD6E3F0,0x87401F,0xE6F0F9,L"青瓷"},
 {0x5A3043,0xF7F0ED,0xE9C7BE,0x8B5F59,0xEADDE1,0x8A324F,0xF6DDD9,L"樱霞"},
 {0x35452D,0xF3F4EB,0xC9D3AD,0x586443,0xE1E7D5,0x814B1E,0xE2EBCF,L"竹青"}
};
const int Gold=0xE4A04F,White=0xFFFFFF,Muted=0x607371;
int skin=0,aiTime=2;
const int millis[]={100,300,600,1000,2000,5000,10000,30000};
const int cmdList[]={24,4,3,30,31,32,33,34,35,36,37,38,39,40,41,20,21,42,43,44,25};
const int BX=785,BY=443,BW=132,BH=45,GAP=7;
bool soundOn=true,ai=true,review=false,reference=false,silent=false;
unsigned ticket=0;
wstring alert;
int oldTarget[225]{},rapfiTarget[2][225]{};
int parseCell(string p){
 if(p.size()<2||p.size()>3||p[0]<'A'||p[0]>'O')return -1;
 int n=atoi(p.c_str()+1);return n<1||n>15?-1:p[0]-'A'+15*(n-1);
}
void readReference(){
 auto p=book.page(0);
 ifstream f("map/v86/wl_v74_fix2_h8_33_mono_fast_few_sym_same_rapfi.csv");
 string line;
 while(getline(f,line)){
  int id,ply,target;
  if(sscanf(line.c_str(),"%d,%*d,%d,%*[^,],%*[^,],%*d,%d",&id,&ply,&target)!=3||ply!=3)continue;
  for(int w=0;w<225;w++)if(p.link[w]/8==id)oldTarget[w]=target;
 }
 for(auto path:{"map/v121/opening_white4.csv","map/v121/opening_deep.csv"}){
  ifstream data(path);getline(data,line);
  while(getline(data,line)){
   istringstream src(line);string col[10];for(auto&c:col)getline(src,c,',');
   bool deep=col[5]=="fixed"||col[5]=="free";int j=col[0]=="Hua"?0:1;
   if(col[deep?7:6]!="B"||(col[5]=="free"&&col[6]!=col[4]))continue;
   int z=parseCell(col[3]),v=atoi(col[deep?8:7].c_str());
   if(z<0||v<7||v>31||v%2==0)continue;
   auto page=book.page(j?1080:1977);if(page.move[z]!=parseCell(col[4]))continue;
   int&best=rapfiTarget[j][z];if(!best||best>v)best=v;
  }
 }
}
wstring opening(int w){
 if(w<0||w==112)return L"";
 int a=abs(w%15-7),b=abs(w/15-7);
 return a+b==1?L"花月":a==1&&b==1?L"浦月":L"白 2";
}
void sound(const wchar_t *name){
 if(!soundOn||silent)return;
 mciSendStringW(L"close moveSound",nullptr,0,nullptr);
 auto open=wstring(L"open \"参考程序\\sound\\")+name+L".mp3\" type mpegvideo alias moveSound";
 if(!mciSendStringW(open.c_str(),nullptr,0,nullptr))mciSendStringW(L"play moveSound",nullptr,0,nullptr);
}

const wstring modes[]={L"当前手数",L"总手数",L"剩余手数"};
const wstring tacticsText[]={L"棋谱应手",L"VC5",L"VCF",L"VCT"};
const wstring players[]={L"执白挑战",L"执黑练习",L"双人研究"};
HWND window;
float scale=1,ox=0,oy=0;
int human=0,labels=0,hover=-1,button=-1;
bool overlay=false,thinking=false;
vector<State> trail(1),forwardMoves;
State& game(){return trail.back();}
Clock::time_point tick=Clock::now();
double seconds(){return chrono::duration<double>(Clock::now()-tick).count();}
mt19937 rng(33);
struct Hint{int cap=0,rank=0,kind=0,black=-1;};
Hint hints[225];
void analyze(){
 fill_n(hints,225,Hint{});auto&s=game();
 if(!s.in||s.winner||s.ply()%2==0)return;
 for(int z=0;z<225;z++)if(!s.board[z]){
  State tmp=s;tmp.play(z);int m=tmp.expected;
  if(overlay)tmp.play(m);
  hints[z]={tmp.cap,tmp.group,tmp.kind,m};
 }
}
wstring fmt(double v,int digits=2){
 wchar_t b[48];swprintf(b,48,L"%.*f",digits,v);return b;
}
Color col(int c){return Color(255,(c>>16)&255,(c>>8)&255,c&255);}
struct Painter{
 Graphics& g;
 const Theme& theme=themes[skin];int Ink=theme.ink,Paper=theme.paper;
 void rect(float x,float y,float w,float h,int c,float r=0){
  SolidBrush b(col(c));if(!r){g.FillRectangle(&b,x,y,w,h);return;}
  GraphicsPath p;r*=2;
  p.AddArc(x,y,r,r,180,90);p.AddArc(x+w-r,y,r,r,270,90);
  p.AddArc(x+w-r,y+h-r,r,r,0,90);p.AddArc(x,y+h-r,r,r,90,90);p.CloseFigure();
  g.FillPath(&b,&p);
 }
 void circle(float x,float y,float r,int c){SolidBrush b(col(c));g.FillEllipse(&b,x-r,y-r,2*r,2*r);}
 void line(float x,float y,float a,float b,int c,float w=1){Pen p(col(c),w);g.DrawLine(&p,x,y,a,b);}
 void text(wstring t,float x,float y,float size,int c,bool bold=false,int align=0){
  Gdiplus::Font f(L"Microsoft YaHei UI",size,bold?FontStyleBold:FontStyleRegular,UnitPixel);
  SolidBrush b(col(c));StringFormat sf;sf.SetLineAlignment(StringAlignmentCenter);
  sf.SetAlignment(align==1?StringAlignmentCenter:align==2?StringAlignmentFar:StringAlignmentNear);
  sf.SetFormatFlags(StringFormatFlagsNoWrap);g.DrawString(t.c_str(),-1,&f,PointF(x,y),&sf,&b);
 }
 void mark(float x,float y,float r,int k,int c){
  Pen p(col(c),2);
  if(k==1)g.DrawEllipse(&p,x-r,y-r,2*r,2*r);
  if(k==2)g.DrawRectangle(&p,x-r,y-r,2*r,2*r);
  if(k==3){PointF a[]={{x-r,y},{x,y+r},{x+r,y},{x,y-r}};g.DrawPolygon(&p,a,4);}
 }
 void stone(int x,int y,int i,Move m){
  bool dark=i%2==0;
  circle(x+1,y+2,20,0x926135);
  LinearGradientBrush b(Point(x-8,y-20),Point(x+9,y+18),col(dark?0x454E51:0xFFFFFF),col(dark?0x10181D:0xDDD8CA));
  g.FillEllipse(&b,x-20,y-20,40,40);
  int cap=m.cap;
  if(reference&&i>=1&&i<=2&&m.cap&&oldTarget[game().moves[1].at])cap=oldTarget[game().moves[1].at];
  int val=labels==0?i+1:labels==1?cap:cap-(i+1);
  if(dark||!m.rank)circle(x,y,13,dark?0xE6E3D7:0x394947);
  int color=dark?0:m.rank?(67+min(19,m.rank-1)*6)*0x010101:White;
  text(labels&&!m.cap?L"–":to_wstring(val),x,y-1,val>99?12:16,color,true,1);
  if(m.kind)mark(x+14,y-14,5,m.kind,0xBD431A);
 }

 void draw(){
  g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
  auto&s=game();int ply=s.ply();
  rect(0,0,WIDTH,HEIGHT,Paper);
  rect(24,17,43,43,Ink,11);text(L"33",45,37,21,0xF5D59B,true,1);
  text(L"五子棋33步必胜",78,35,25,Ink,true);text(L"自由规则    /    15 × 15",310,39,15,Muted);
  text(players[human]+L"    ·    "+(s.in?L"谱内":L"自由对弈"),740,38,16,Ink,true,2);
  rect(22,78,744,733,theme.grid,18);rect(22,74,744,733,theme.wood,18);
  for(int i=0;i<15;i++){
   int x=X+S*i,y=Y+S*i;
   line(x,Y,x,Y+14*S,theme.grid,i==0||i==14?1.8f:1);
   line(X,y,X+14*S,y,theme.grid,i==0||i==14?1.8f:1);
   text(wstring(1,L'A'+i),x,95,15,theme.grid,true,1);
   text(to_wstring(i+1),47,y,15,theme.grid,true,1);
  }
  for(int z:{48,56,112,168,176})circle(X+z%15*S,Y+z/15*S,4,theme.grid);
  for(int z=0;z<225;z++){
   int x=X+z%15*S,y=Y+z/15*S;auto a=hints[z];
   if(overlay&&a.cap){
    circle(x,y,14,theme.soft);
    int cap=reference&&ply==1&&oldTarget[z]?oldTarget[z]:a.cap;
    int value=labels==0?ply+1:labels==1?cap:cap-ply-1;
    text(to_wstring(value),x,y,14,(58+min(19,max(0,a.rank-1))*5)*0x010101,true,1);
    mark(x+13,y-13,4,a.kind,0xA34221);
   }
   if(hover==z&&!s.board[z]&&!s.winner){circle(x,y,17,ply%2?White:Ink);circle(x,y,4,Gold);}
  }
  for(int i=0;i<ply;i++){auto m=s.moves[i];stone(X+m.at%15*S,Y+m.at/15*S,i,m);}
  if(ply){
   int z=s.moves.back().at,x=X+z%15*S,y=Y+z/15*S;
   for(int a:{-1,1})for(int b:{-1,1}){
    line(x+a*21,y+b*21,x+a*13,y+b*21,0xB84013,3);
    line(x+a*21,y+b*21,x+a*21,y+b*13,0xB84013,3);
   }
  }

  int w2=ply>1?s.moves[1].at:ply==1?hover:-1;
  bool onOpening=s.in&&w2>=0&&w2!=112&&ply<=3;
  rect(BX,18,410,126,Ink,16);
  wstring status=s.winner==1?L"黑棋获胜":s.winner==8?L"白棋获胜":s.winner?L"和棋":thinking?L"AI 正在计算":ply%2?L"轮到白棋":L"轮到黑棋";
  circle(809,46,9,ply%2?White:0x101010);
  text(status,826,44,18,White,true);text(L"第 "+to_wstring(ply)+L" 手   /   "+(review?L"复盘":players[human]),1177,45,15,0xE5E8E4,false,2);
  text(s.in?(s.winner?L"第 "+to_wstring(ply)+L" 手成五":L"最迟 "+to_wstring(s.cap)+L" 手黑胜"):L"自由对弈",802,84,25,0xFAD38F,true);
  text(s.in?tacticsText[s.kind]:ai?L"Rapfi":L"手动",1177,84,18,White,true,2);
  wstring detail=s.in?L"剩余上限 "+to_wstring(s.cap-ply)+L" 手    ·    v121 实战谱":L"已脱谱，本局无手数保证";
  if(onOpening){
   detail=opening(w2)+L"   "+coordName(w2);
   if(oldTarget[w2])detail+=L"    原谱目标 "+to_wstring(oldTarget[w2])+L" 手";
   detail+=L"    证明 "+to_wstring(ply==1?hints[w2].cap:s.cap)+L" 手";
  }
  text(detail,804,120,15,0xE4EBDD,true);
  rect(BX,155,410,214,White,14);
  text(L"局面分析",802,180,18,Ink,true);
  for(int k=1;k<=3;k++){mark(966+(k-1)*78,181,5,k,theme.accent);text(tacticsText[k],977+(k-1)*78,180,14,Muted,true);}
  auto metric=[&](int x,int y,wstring key,wstring val){
   text(key,x,y,14,Muted);text(val,x+171,y,15,Ink,true,2);
  };
  metric(802,218,L"应手",s.group?L"默认 "+to_wstring(s.group)+(s.matches?L" / "+to_wstring(s.matches)+L" 点":L""):L"非默认");
  metric(1000,218,L"搜索节点",s.len?to_wstring(s.nodes):L"—");
  metric(802,250,L"算杀长度",s.len?to_wstring(s.len)+L" 手":s.kind==1?L"成五":L"—");
  metric(1000,250,L"算杀用时",s.len?fmt(s.ms,3)+L" ms":L"—");
  line(803,270,1175,270,0xE2E8E6);
  metric(802,292,L"白方最长",fmt(max(s.whitePeak,ply%2&&!s.winner&&!review?seconds():0.0))+L" s");
  metric(1000,292,L"黑方本手",fmt(!(ply%2)&&!s.winner&&!review?seconds()*1000:s.blackMs,1)+L" ms");
  wstring seq;
  for(int i=max(0,ply-7);i<ply;i++)seq+=(i%2?L"○":L"●")+coordName(s.moves[i].at)+L"  ";
  text(seq.empty()?L"点击棋盘开始":seq,802,336,15,Ink,true);
  rect(BX,379,410,52,theme.button,10);
  wstring tip=review?L"复盘中，可另走分支或点继续":L"悬停查看白防与黑棋应手";
  if(s.winner)tip=L"棋局结束，可重玩或回退复盘";
  else if(!s.in)tip=ai?L"脱谱使用 Rapfi，限时 "+to_wstring(millis[aiTime])+L" ms":L"AI 已关，双方手动落子";
  else if(hover>=0&&hints[hover].cap){
   auto a=hints[hover];tip=coordName(hover)+L" → "+coordName(a.black)+L"    证明 "+to_wstring(a.cap)+L" 手    "+(a.rank?L"默认 "+to_wstring(a.rank):L"非默认");
  }else if(s.expected>=0)tip=L"推荐黑棋    "+coordName(s.expected);
  if(s.in&&ply>=3&&ply<=5){
   auto&op=ply==3?s:trail.at(3);int j=op.parent==1977?0:op.parent==1080?1:-1;
   int z=ply==3?hover:s.moves[3].at;
   if(j>=0&&z>=0&&(ply!=3||hints[z].cap)){
    int r=rapfiTarget[j][op.local(z)];
    if(r)tip=coordName(z)+L"    Rapfi 候选 "+to_wstring(r)+L" 手    证明 "+to_wstring(ply==3?hints[z].cap:s.cap)+L" 手";
   }
  }
  if(!alert.empty())tip=alert;
  text(tip,990,404,15,theme.accent,true,1);
  const wstring names[]={L"新建",L"还原",L"保存",L"回到开局",L"退两手",L"退一手",L"到末尾",L"进两手",L"进一手",
   L"重玩",review?L"继续":L"暂停",players[human],
   ai?L"AI 算杀  开":L"AI 算杀  关",to_wstring(millis[aiTime])+L" ms",soundOn?L"音效  开":L"音效  关",
   modes[labels],overlay?L"隐藏提示":L"全盘提示",reference?L"原谱参考":L"证明手数",
   wstring(L"皮肤 · ")+theme.name,L"提示一步",L"对局说明"};
  for(int i=0;i<21;i++){
   int x=BX+i%3*(BW+GAP),y=BY+i/3*(BH+GAP);
   bool dim=(i>=3&&i<=5&&!ply)||(i>=6&&i<=8&&forwardMoves.empty());
   bool active=(i==0||i==11||(i==12&&ai)||(i==14&&soundOn)||(i==16&&overlay)||(i==17&&reference)||(i==10&&review));
   int c=dim?0x95A19E:button==i?0x29312D:active?White:Ink;
   rect(x,y,BW,BH,dim?0xEAECE9:button==i?0xEEC98D:active?Ink:theme.button,9);
   bool nav=i>=3&&i<=8;
   if(nav){
    int dir=i<6?-1:1,n=i%3==1?2:1;
    for(int k=0;k<n;k++){
     int q=x+22+dir*k*6;
     line(q,y+22,q-dir*6,y+16,c,2);line(q,y+22,q-dir*6,y+28,c,2);
    }
    if(i%3==0)line(x+22+dir*4,y+15,x+22+dir*4,y+29,c,2);
   }
   text(names[i],x+BW/2+(nav?10:0),y+21,16,c,true,1);
  }
 }
};

constexpr UINT ENGINE_FINISH=WM_APP+1;
void refresh(){
 hover=-1;alert.clear();tick=Clock::now();analyze();InvalidateRect(window,nullptr,FALSE);
}
void cancel(){
 ++ticket;thinking=false;
}
void play(int m,double elapsed){
 State s=game();bool black=s.ply()%2==0;auto start=Clock::now();
 s.play(m);if(black)s.blackMs=elapsed*1000+chrono::duration<double,milli>(Clock::now()-start).count();
 else s.whitePeak=max(s.whitePeak,elapsed);
 trail.push_back(move(s));forwardMoves.clear();refresh();
}
bool computer(){return ai&&!review&&!game().winner&&human!=2&&(game().ply()%2==human);}
void reply(bool suggest=false){
 if(thinking||game().winner||(!suggest&&!computer()))return;
 auto&s=game();auto start=Clock::now();alert.clear();
 if(s.in){
  int m=s.ply()%2?s.whiteChoice(rng):s.expected;
  if(suggest){alert=L"建议落子  "+coordName(m);InvalidateRect(window,nullptr,FALSE);}
  else play(m,chrono::duration<double>(Clock::now()-start).count());
  return;
 }
 if(!ai){alert=L"脱谱提示需要先打开 AI 算杀";return;}
 thinking=true;unsigned id=++ticket;
 int timeout=millis[aiTime];HWND target=window;
 thread([copy=s,timeout,id,target,suggest](){
  int m=-1;try{m=rapfi(copy,timeout);}catch(...){}
  PostMessageW(target,ENGINE_FINISH,id,(m+1)+(suggest?256:0));
 }).detach();
 InvalidateRect(window,nullptr,FALSE);
}
void resetGame(){
 cancel();review=false;trail.assign(1,State{});forwardMoves.clear();refresh();reply();sound(L"new");
}
void history(bool redo,int n){
 cancel();review=true;
 while(n--){
  if(redo){if(forwardMoves.empty())break;trail.push_back(move(forwardMoves.back()));forwardMoves.pop_back();}
  else{if(trail.size()<=1)break;forwardMoves.push_back(move(trail.back()));trail.pop_back();}
 }
 refresh();sound(redo?L"redo":L"undo");
}
void saveGame(bool writing,const wchar_t* testFile=nullptr){
 wchar_t file[1024]={};OPENFILENAMEW f{sizeof(f)};f.hwndOwner=window;f.lpstrFile=file;f.nMaxFile=1024;
 f.lpstrFilter=L"五子棋33步必胜 (*.g33)\0*.g33\0\0";f.lpstrDefExt=L"g33";f.lpstrInitialDir=_wgetenv(L"GOMOKU_ROOT");
 f.Flags=OFN_NOCHANGEDIR|(writing?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
 if(testFile)wcscpy(file,testFile);else if(!(writing?GetSaveFileNameW(&f):GetOpenFileNameW(&f)))return;
 if(writing){
  ofstream out(file);out<<"G33\n";for(auto m:game().moves)out<<m.at<<"\n";out.close();require(bool(out));
 }else{
  ifstream fIn(file);string str;fIn>>str;require(str=="G33");
  vector<State> temp(1);
  while(fIn>>str){require(str.size()<=3&&str.find_first_not_of("0123456789")==string::npos);State a=temp.back();a.play(stoi(str));temp.push_back(move(a));}
  require(fIn.eof());cancel();review=true;trail.swap(temp);forwardMoves.clear();human=2;refresh();
 }
}

void action(int cmd){
 alert.clear();
 if(cmd<3){human=cmd;resetGame();}
 if(cmd==3)saveGame(true);
 if(cmd==4)saveGame(false);
 if(cmd==5){cancel();human=0;review=false;ai=true;reply();}
 if(cmd>=10&&cmd<=12)labels=cmd-10;
 if(cmd==20)labels=(labels+1)%3;
 if(cmd==21){overlay=!overlay;analyze();}
 if(cmd==22||cmd==23)history(cmd==23,human==2?1:2);
 if(cmd==24||cmd==36)resetGame();
 if(cmd>=30&&cmd<=35)history(cmd>=33,(cmd-30)%3==0?225:(cmd-30)%3==1?2:1);
 if(cmd==37){cancel();review=!review;tick=Clock::now();reply();}
 if(cmd==38){cancel();human=(human+1)%3;review=false;reply();}
 if(cmd==39){cancel();ai=!ai;reply();}
 if(cmd==40){aiTime=(aiTime+1)%8;alert=L"脱谱 Rapfi 思考上限  "+to_wstring(millis[aiTime])+L" ms";}
 if(cmd==41){soundOn=!soundOn;if(!soundOn)mciSendStringW(L"close moveSound",nullptr,0,nullptr);}
 if(cmd==42){reference=!reference;if(labels==0)labels=1;overlay=true;analyze();}
 if(cmd==43)skin=(skin+1)%4;
 if(cmd==44)reply(true);
 if(cmd>=37&&cmd!=44)sound(L"click");
 InvalidateRect(window,nullptr,FALSE);
 if(cmd==25)MessageBoxW(window,
 L"15 × 15 自由五子棋，黑先，无禁手，长连获胜。\n\n"
 L"新建与重玩会清空棋盘。还原读取 .g33 棋局。模式按钮依次切换执白、执黑、双人。回退与前进会暂停电脑，点击继续恢复，也可直接下出新分支。\n\n"
 L"AI 算杀开关控制自动应手。谱内使用本地证明谱和 VCT。脱谱后调用 Rapfi，点击毫秒按钮调整其思考时间。提示一步只建议落点。\n\n"
 L"Tab 切换手序、总上界和剩余上界。H 显示全盘。原谱参考只对有旧记录的开局显示 v86 目标，未列入的点用现有证明上界。目标值不保证可达。右上始终显示实际证明上界。\n\n"
 L"○ VC5 成五    □ VCF 连续冲四    ◇ VCT 连续威胁\n"
 L"白字为非默认，灰字从深到浅表示默认 1 至 20。搜索数据取最近一次末段算杀。\n\n"
 L"滚轮或左右键进退一手，Page Up / Down 进退两手，Home / End 跳至首尾。",L"五子棋33步必胜",MB_OK);
}
HMENU menuBar(){
 HMENU bar=CreateMenu(),a=CreatePopupMenu(),b=CreatePopupMenu();
 for(int i=0;i<3;i++)AppendMenuW(a,MF_STRING,100+i,(L"新局 · "+players[i]).c_str());
 AppendMenuW(a,MF_SEPARATOR,0,nullptr);AppendMenuW(a,MF_STRING,103,L"保存棋局");AppendMenuW(a,MF_STRING,104,L"打开棋局");
 AppendMenuW(a,MF_STRING,105,L"电脑接手黑棋");
 for(int i=0;i<3;i++)AppendMenuW(b,MF_STRING,110+i,modes[i].c_str());
 AppendMenuW(b,MF_STRING,121,L"全盘提示\tH");
 AppendMenuW(bar,MF_POPUP,(UINT_PTR)a,L"对局");AppendMenuW(bar,MF_POPUP,(UINT_PTR)b,L"盘面");
 AppendMenuW(bar,MF_STRING,122,L"悔棋");AppendMenuW(bar,MF_STRING,123,L"重做");AppendMenuW(bar,MF_STRING,125,L"介绍");
 return bar;
}
void locate(LPARAM l){
 float x=(GET_X_LPARAM(l)-ox)/scale,y=(GET_Y_LPARAM(l)-oy)/scale;
 int i=int(round((x-X)/S)),j=int(round((y-Y)/S));hover=button=-1;
 if(unsigned(i)<15&&unsigned(j)<15)hover=i+j*15;
 for(int k=0;k<21;k++){
  int a=BX+k%3*(BW+GAP),b=BY+k/3*(BH+GAP);
  if(x>=a&&x<a+BW&&y>=b&&y<b+BH)button=k;
 }
}
struct Surface {
 HDC mem=nullptr;HBITMAP bitmap=nullptr,prev=nullptr;int w=0,h=0;
 void release(){
  if(mem){SelectObject(mem,prev);DeleteObject(bitmap);DeleteDC(mem);mem=nullptr;}
 }
 void ensure(HDC dc,int width,int height){
  if(mem&&width==w&&height==h)return;
  release();w=width;h=height;mem=CreateCompatibleDC(dc);
  bitmap=CreateCompatibleBitmap(dc,w,h);prev=(HBITMAP)SelectObject(mem,bitmap);
 }
 ~Surface(){release();}
} surface;
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l){
 try{switch(msg){
 case WM_PAINT:{
  PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);
  if(r.right&&r.bottom){
   scale=min(r.right/float(WIDTH),r.bottom/float(HEIGHT));ox=(r.right-WIDTH*scale)/2;oy=(r.bottom-HEIGHT*scale)/2;
   surface.ensure(dc,r.right,r.bottom);
   {Graphics g(surface.mem);g.Clear(col(themes[skin].paper));g.TranslateTransform(ox,oy);g.ScaleTransform(scale,scale);Painter{g}.draw();}
   auto a=ps.rcPaint;BitBlt(dc,a.left,a.top,a.right-a.left,a.bottom-a.top,surface.mem,a.left,a.top,SRCCOPY);
  }
  EndPaint(h,&ps);return 0;}
 case WM_ERASEBKGND:return 1;
 case ENGINE_FINISH:{
  if(w!=ticket)return 0;
  thinking=false;bool suggest=l>=256;int m=(l&255)-1;
  if(m<0){review=true;alert=L"Rapfi 未返回合法走法，已暂停";}
  else if(suggest)alert=L"Rapfi 建议  "+coordName(m);
  else{play(m,seconds());sound(L"set");}
  InvalidateRect(h,nullptr,FALSE);return 0;}
 case WM_MOUSEMOVE:{int a=hover,b=button;locate(l);if(a!=hover||b!=button)InvalidateRect(h,nullptr,FALSE);return 0;}
 case WM_LBUTTONDOWN:
  locate(l);
  if(button>=0)action(cmdList[button]);
  else if(hover>=0&&!game().winner&&!game().board[hover]&&!computer()){
   cancel();review=false;play(hover,seconds());reply();sound(L"set");
  }
  return 0;
 case WM_COMMAND:action(LOWORD(w)-100);return 0;
 case WM_MOUSEWHEEL:action(GET_WHEEL_DELTA_WPARAM(w)<0?32:35);return 0;
 case WM_KEYDOWN:
  if(w==VK_LEFT)action(32);if(w==VK_RIGHT)action(35);if(w==VK_HOME)action(30);if(w==VK_END)action(33);
  if(w==VK_PRIOR)action(31);if(w==VK_NEXT)action(34);
  if(w=='N')action(24);if(w=='Z')action(22);if(w=='Y')action(23);if(w=='H')action(21);if(w==VK_TAB)action(20);return 0;
 case WM_TIMER:if(!game().winner&&!review){RECT r{LONG(ox+780*scale),LONG(oy+272*scale),LONG(ox+1200*scale),LONG(oy+313*scale)};InvalidateRect(h,&r,FALSE);}return 0;
 case WM_DESTROY:cancel();PostQuitMessage(0);return 0;
 }}catch(...){thinking=false;review=true;alert=L"操作失败，请检查棋局或文件";InvalidateRect(h,nullptr,FALSE);return 0;}
 return DefWindowProcW(h,msg,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int show){
 SetProcessDPIAware();GdiplusStartupInput input;ULONG_PTR token;
 if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 1;
 try{
  wchar_t root[4096];DWORD nr=GetModuleFileNameW(nullptr,root,4096);require(nr&&nr<4096);
  wstring folder(root);folder.resize(folder.find_last_of(L"\\/"));
  if(GetFileAttributesW((folder+L"\\map\\v121\\game.book").c_str())!=INVALID_FILE_ATTRIBUTES)SetCurrentDirectoryW(folder.c_str());
  GetCurrentDirectoryW(4096,root);SetEnvironmentVariableW(L"GOMOKU_ROOT",root);
  silent=wcsstr(args,L"--smoke")||wcsstr(args,L"--preview");
  book.open();tactics::init();readReference();
  if(wcsstr(args,L"--preview")){
   State s;s.play(112);s.play(97);s.play(s.expected);
   for(int i=0;i<0&&!s.winner;i++)s.play(s.ply()%2?s.whiteChoice(rng):s.expected);
   trail.back()=s;analyze();
   Bitmap image(WIDTH,HEIGHT);{Graphics g(&image);Painter{g}.draw();}
   CLSID cls;CLSIDFromString(L"{557cf406-1a04-11d3-9a73-0000f81ef32e}",&cls);
   return image.Save(L"preview.png",&cls,nullptr)==Ok?0:3;
  }
  WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=proc;wc.lpszClassName=L"Tianyuan33";
  wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIcon(nullptr,IDI_APPLICATION);RegisterClassW(&wc);
  float k=min(1.2f,min((GetSystemMetrics(SM_CXSCREEN)-70)/float(WIDTH),(GetSystemMetrics(SM_CYSCREEN)-140)/float(HEIGHT)));
  RECT area{0,0,LONG(WIDTH*k),LONG(HEIGHT*k)};AdjustWindowRect(&area,WS_OVERLAPPEDWINDOW,TRUE);
  window=CreateWindowW(wc.lpszClassName,L"五子棋33步必胜",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,area.right-area.left,area.bottom-area.top,nullptr,menuBar(),instance,nullptr);
  require(window);resetGame();
  if(wcsstr(args,L"--smoke")){
   require(game().ply()==1);
   scale=1;ox=oy=0;SendMessageW(window,WM_LBUTTONDOWN,0,MAKELPARAM(X,Y));
   require(game().ply()==3&&game().moves[1].at==0);
   action(22);require(game().ply()==1);action(23);require(game().ply()==3);
   action(32);require(game().ply()==2);action(35);require(game().ply()==3);
   action(30);require(!game().ply());action(33);require(game().ply()==3);
   action(31);require(game().ply()==1);action(34);require(game().ply()==3);action(37);
   require(oldTarget[97]==31&&oldTarget[96]==33);
   for(int k:{96,97,98,111,113,126,127,128})require(oldTarget[k]==(abs(k-112)==1||abs(k-112)==15?31:33));
   action(36);play(97,0);reply();require(game().parent==1977);action(36);play(96,0);reply();require(game().parent==1080);
   action(43);action(40);action(41);action(39);require(skin==1&&aiTime==3&&!soundOn&&!ai);
   action(39);action(21);action(20);require(overlay&&labels==1);
   while(!game().winner){int w=game().whiteChoice(rng);require(hints[w].cap>0);play(w,0.1);reply();}
   require(game().winner==1&&game().ply()<=33);
   action(36);require(game().ply()==1);action(42);require(reference&&overlay);
   action(2);require(!game().ply());play(111,0);require(!game().in);
   action(22);require(game().in);action(23);require(!game().in);
   wchar_t tmp[MAX_PATH];require(GetTempFileNameW(L".",L"g33",0,tmp)!=0);
   saveGame(true,tmp);resetGame();saveGame(false,tmp);require(!game().in&&game().ply()==1);
   require(DeleteFileW(tmp));
   DestroyWindow(window);return 0;
  }
  ShowWindow(window,show);UpdateWindow(window);
  if(wcsstr(args,L"--bench")){
   SendMessageW(window,WM_PAINT,0,0);
   require(surface.mem!=nullptr);DestroyWindow(window);return 0;
  }SetTimer(window,1,250,nullptr);
  MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 }catch(...){if(wcsstr(args,L"--smoke")||wcsstr(args,L"--bench"))return 9;MessageBoxW(nullptr,L"请从项目根目录运行 Play.bat 并检查棋谱。",L"五子棋33步必胜",MB_ICONERROR);return 2;}
 GdiplusShutdown(token);return 0;
}
