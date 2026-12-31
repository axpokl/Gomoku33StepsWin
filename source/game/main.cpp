#define _WIN32_WINNT 0x0A00
#define LIVE_ADVICE
#include "engine.hpp"
#include "published.hpp"
#include "../v134/shortcuts.hpp"
#include "../../map/v134/release.hpp"
#include <map>
#include <gdiplus.h>
#include <windowsx.h>
#include <commdlg.h>
#include <cmath>
#include <thread>
#include <mmsystem.h>
#include "scan.hpp"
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
int skin=0,aiTime=4;
bool nodeTint=false;
int hintGray(int value,int nodes,int peak=33,int low=1);
const int millis[]={100,300,600,1000,2000,5000,10000,30000};
const int cmdList[]={24,4,3,30,31,32,33,34,35,36,37,38,39,40,41,20,21,42,43,44,25};
const int BX=785,BY=443,BW=132,BH=45,GAP=7;
bool soundOn=true,ai=true,review=false,reference=false,silent=false;
unsigned ticket=0;
wstring alert;
int oldTarget[225]{},oldMove[225]{},old4[2][225]{},move5[2][225]{},rapfiTarget[2][225]{};
int parseCell(string p){
 if(p.size()<2||p.size()>3||p[0]<'A'||p[0]>'O')return -1;
 int n=atoi(p.c_str()+1);return n<1||n>15?-1:p[0]-'A'+15*(n-1);
}
void readReference(){
 auto p=book.page(0);
 ifstream f("map/audit/openings.csv");
 string line;getline(f,line);
 while(getline(f,line)){
  istringstream row(line);string col[12];for(auto&c:col)getline(row,c,',');
  int id=atoi(col[1].c_str()),v=atoi(col[7].c_str());
  for(int i:{2,3,4})if(!col[i].empty())col[i][0]=toupper(col[i][0]);
  int w=parseCell(col[2]),b=parseCell(col[3]);
  if(w<0||b<0||v<3||v>33||v%2==0)continue;
  int j=id==1977?0:id==1080?1:-1;
  if(id&&j<0)continue;
  auto page=id?book.page(id):p;
  if(!page.cap[w])continue; // Historical targets survive a change of the current strategy.
  if(!id){oldMove[w]=b;oldTarget[w]=v;}
  else{move5[j][w]=b;old4[j][w]=v;}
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
int human=0,labels=2,hover=-1,button=-1;
int overlay=1; // 0 hidden, 1 all, 2 main defenses
bool thinking=false;
int recommended=-1;
wstring displayNames[]={L"隐藏提示",L"全盘显示",L"主要防点"};
vector<State> trail(1),forwardMoves;
State& game(){return trail.back();}
// Restrict a historical number to its recorded black response.
int referenceCap(const State& op,int white,int black){
 if(!op.in||black<0||white<0)return 0;
 int w=op.local(white),b=op.local(black);
 if(op.parent==0)return oldMove[w]==b?oldTarget[w]:0;
 int j=op.parent==1977?0:op.parent==1080?1:-1;
 return j>=0&&move5[j][w]==b?old4[j][w]:0;
}
Clock::time_point tick=Clock::now();
double seconds(){return chrono::duration<double>(Clock::now()-tick).count();}
mt19937 rng(33);
// before is the number of stones preceding the displayed move, even for previews.
constexpr int moveNumber(int mode,int cap,int before){
 return mode==0?before+1:mode==1?cap:cap?cap-before:0;
}
static_assert(moveNumber(2,33,0)==33&&moveNumber(2,33,31)==2&&moveNumber(2,33,32)==1);
static_assert(moveNumber(0,33,7)==8&&moveNumber(1,33,7)==33&&moveNumber(2,0,7)==0);
#include "duel.hpp"
#include "advice.hpp"
// Longer resistance is better for White. Keep tied best defenses white.
int hintGray(int value,int nodes,int peak,int low){
 if(value>=peak)return 255;
 const int range=max(peak-low,2);
 int delta=clamp(peak-value,0,range);
 int penalty=nodeTint?min(3,effort(nodes))*min(3,42/range):0;
 return max(150,255-(96*delta+range/2)/range-penalty);
}
int branchTone(bool shared,int kind){
 // Three levels of board shading, independent of the candidate's number.
 return kind?2:shared?1:0;
}
int squareColor(int wood,int tone){
 // Tint the active skin, keeping the stone and the grid opaque.
 int strength=tone==2?36:tone?16:0;
 int value=0;
 for(int shift:{0,8,16}){
  int a=(wood>>shift)&255,b=(0x253334>>shift)&255;
  value|=((a*(100-strength)+b*strength+50)/100)<<shift;
 }
 return value;
}

wstring fmt(double v,int digits=2){
 wchar_t b[48];swprintf(b,48,L"%.*f",digits,v);return b;
}
Color col(int c){return Color(255,(c>>16)&255,(c>>8)&255,c&255);}
#include "icons.hpp"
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
 // Keep the default view uniform for equal numbers. Search effort is opt-in.
 void candidate(int x,int y,int value,bool black,int shade=255){
  circle(x,y,12,black?0x262C30:shade*0x010101);
  text(to_wstring(value),x,y-1,13,black?White:0x212121,true,1);
 }
 void stone(int x,int y,int i,Move m){
  bool dark=i%2==0;
  circle(x+1,y+2,20,0x926135);
  LinearGradientBrush b(Point(x-8,y-20),Point(x+9,y+18),col(dark?0x454E51:0xFFFFFF),col(dark?0x10181D:0xDDD8CA));
  g.FillEllipse(&b,x-20,y-20,40,40);
  int cap=game().winner>0&&i+1==game().ply()?i+1:m.cap;
  if(reference&&i>=1&&i<=4&&m.cap){
   int k=i<=2?1:3;
   int black=game().ply()>k+1?game().moves[k+1].at:game().expected;
   int w=game().moves[k].at;
   int v=i==1?oldTarget[w]:referenceCap(trail.at(k),w,black);
   if(v&&m.cap>i+2)cap=v;
  }
  int val=moveNumber(labels,cap,i);
  int color=dark?White:0x193B3A;
  text(labels&&!cap?L"–":to_wstring(val),x,y-1,val>99?12:16,color,true,1);
  if(m.kind)mark(x+14,y-14,5,m.kind,0xBD431A);
 }

 void draw(){
  g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
  auto&s=game();int ply=s.ply();
  rect(0,0,WIDTH,HEIGHT,Paper);
  rect(24,17,43,43,Ink,11);text(L"33",45,37,21,0xF5D59B,true,1);
  text(L"五子棋33步必胜",78,35,25,Ink,true);text(L"自由规则  ·  15 × 15",284,39,14,Muted);
  if(!duel::active()&&recommended>=0&&!(ply%2)){
   circle(457,39,6,0x363C3C);text((s.in?L"唯一黑招  ":L"Rapfi 建议  ")+coordName(recommended),471,38,15,Ink,true);
  }
  text(s.in?L"谱内对局  ·  v134":L"自由对弈  ·  v134",740,38,16,Ink,true,2);
  rect(22,78,744,733,theme.grid,18);rect(22,74,744,733,theme.wood,18);
  int peak=0,low=226,printed[225]{};
  const bool whiteTurn=ply%2&&!s.winner&&overlay;
  if(whiteTurn)for(int z=0;z<225;z++){
   int cap=0,kind=0;bool shared=false;
   if(s.in&&hints[z].cap){
    const auto&a=hints[z];kind=a.kind;shared=display::focus.matches[z];
    int v=reference&&ply<=3?(ply==1?oldTarget[z]:referenceCap(s,z,a.black)):0;
    cap=v&&a.cap>ply+2?v:a.cap;
   }else if(duel::visible(z)){
    auto&c=duel::view.cell[z];cap=c.total;kind=c.kind;
   }
   if(cap<=0)continue;
   printed[z]=cap;peak=max(peak,cap);low=min(low,cap);
   int layer=branchTone(shared,kind);
   if(overlay==1&&layer){
    int x=X+z%15*S,y=Y+z/15*S;
    rect(x-S/2,y-S/2,S,S,squareColor(theme.wood,layer));
   }
  }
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
   const bool blackHint=!duel::active()&&!(ply%2)&&z==recommended&&!s.winner;
   if(duel::visible(z)){
    auto&c=duel::view.cell[z];bool black=!(ply%2);
    auto label=duel::label(c,ply,labels);
    int value=moveNumber(labels,c.total,ply);
    int shade=c.total?hintGray(c.total,c.nodes,peak,low):216;
    circle(x,y,12,black?0x262C30:shade*0x010101);
    text(label,x,y-1,label.size()>2?10:13,black?White:c.total?0x212121:0x687172,true,1);
    mark(x+11,y-11,3.5f,c.kind,0x404040);
    if(c.engine)circle(x-10,y-10,2.5f,0x1F5953);
   }
   if(display::visible(z)){
    int cap=printed[z],value=moveNumber(labels,cap,ply);
    candidate(x,y,value,false,hintGray(cap,a.nodes,peak,low));
    mark(x+11,y-11,3.5f,a.kind,0x404040);
    if(a.estimate)circle(x-10,y-10,2.5f,0x1F5953);
   }
   if(blackHint){
    int val=moveNumber(s.in?labels:0,s.cap,ply);
    candidate(x,y,val,true);
   }
   if(hover==z&&!s.board[z]&&!s.winner){mark(x,y,16,1,0x1E2B2B);if(!blackHint&&!display::visible(z)&&!duel::visible(z))circle(x,y,4,Gold);}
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
  bool freeBoard=duel::active();auto&boardScan=duel::view;
  int pos=freeBoard&&hover>=0&&!s.board[hover]?hover:-1;
  auto point=pos<0?duel::Cell{}:boardScan.cell[pos];
  wstring headline=s.in?L"最迟 "+to_wstring(s.cap)+L" 手黑胜":wstring(L"自由对弈");
  wstring tag=s.in?tacticsText[s.kind]:ai?L"Rapfi":L"手动";
  wstring detail=s.in?L"剩余上限 "+to_wstring(moveNumber(2,s.cap,max(0,ply-1)))+L" 手    ·    已验证实战谱":L"已脱谱，本局无手数保证";
  if(s.winner)headline=L"第 "+to_wstring(ply)+(s.winner<0?L" 手和棋":L" 手成五");
  else if(freeBoard){
   headline=ply%2?L"白棋全盘防守":L"黑杀候选 "+to_wstring(duel::wins())+L" 个";
   tag=boardScan.running?(boardScan.tested?L"Rapfi 计算中":L"本地算杀中"):L"脱谱分析";
   detail=L"本地已查 "+to_wstring(boardScan.tested)+L" / "+to_wstring(225-ply)+L" 点";
   if(boardScan.queued)detail+=L"   ·   Rapfi "+to_wstring(boardScan.done)+L" / "+to_wstring(boardScan.queued)+L" 类";
   if(point.total){
    headline=coordName(pos)+(point.black()?L"  黑杀 ":L"  白杀 ")+to_wstring(point.distance(ply))+L" 手";
    tag=point.engine?L"Rapfi 候选":tacticsText[point.kind];
    detail=L"预计第 "+to_wstring(point.total)+L" 手成五"+(point.reply>=0?L"    对方应手 "+coordName(point.reply):L"");
   }
  }
  text(headline,802,84,25,0xFAD38F,true);
  text(tag,1177,84,18,White,true,2);
  if(onOpening){
   detail=opening(w2)+L"   "+coordName(w2);
   if(oldTarget[w2])detail+=L"    目标 "+coordName(oldMove[w2])+L" / "+to_wstring(oldTarget[w2])+L" 手";
   detail+=L"    证明 "+to_wstring(ply==1?hints[w2].cap:s.cap)+L" 手";
  }
  text(detail,804,120,15,0xE4EBDD,true);
  rect(BX,155,410,214,White,14);
  text(L"局面分析",802,180,18,Ink,true);
  for(int k=1;k<=3;k++){mark(966+(k-1)*78,181,5,k,theme.accent);text(tacticsText[k],977+(k-1)*78,180,14,Muted,true);}
  auto metric=[&](int x,int y,wstring key,wstring val){
   text(key,x,y,14,Muted);text(val,x+171,y,15,Ink,true,2);
  };
  if(freeBoard){
   metric(802,218,L"查看落点",coordName(pos));
   metric(1000,218,L"搜索节点",point.nodes?to_wstring(point.nodes):L"—");
   metric(802,250,L"算杀长度",point.total?to_wstring(point.distance(ply))+L" 手":L"—");
   metric(1000,250,L"算杀用时",point.ms?fmt(point.ms,3)+L" ms":L"—");
  }else{
   if(s.in&&!s.winner&&ply%2){
    auto&f=display::focus;
    bool history=overlay==2&&f.recorded;
    metric(802,218,history?L"旧谱记录":L"主要防点",to_wstring(history?f.shown:display::openingFilter()?52:225-ply-f.covered)+L" / "+to_wstring(225-ply));
   }else metric(802,218,L"黑棋应手",!s.winner&&s.in&&s.expected>=0?coordName(s.expected):L"—");
   metric(1000,218,L"搜索节点",s.len?to_wstring(s.nodes):L"—");
   metric(802,250,L"算杀长度",s.len?to_wstring(s.len)+L" 手":s.kind==1?L"成五":L"—");
   metric(1000,250,L"算杀用时",s.len?fmt(s.ms,3)+L" ms":L"—");
  }
  line(803,270,1175,270,0xE2E8E6);
  metric(802,292,L"白方最长",fmt(max(s.whitePeak,ply%2&&!s.winner&&!review?seconds():0.0))+L" s");
  metric(1000,292,L"黑方本手",fmt(!(ply%2)&&!s.winner&&!review?seconds()*1000:s.blackMs,1)+L" ms");
  wstring seq;
  for(int i=max(0,ply-7);i<ply;i++)seq+=(i%2?L"○":L"●")+coordName(s.moves[i].at)+L"  ";
  text(seq.empty()?L"点击棋盘开始":seq,802,336,15,Ink,true);
  rect(BX,379,410,52,theme.button,10);
  wstring tip=review?L"复盘中，可另走分支或点继续":L"小圆点为候选，悬停看手数和节点";
  if(queued&&scanDone)tip=L"Rapfi 已算 "+to_wstring(scanDone)+L" / "+to_wstring(queued)+L" 类，找到 "+to_wstring(found)+L" 个短杀候选";
  if(s.in&&ply%2&&!s.winner&&overlay==2){
   tip=display::openingFilter()?L"白二主线显示原谱 52 点，按 H 查看全部 224 点":display::focus.recorded?L"显示旧谱中尚需单独处理的防点":L"已隐藏 "+to_wstring(display::focus.covered)+L" 个已验证默认防点，按 H 切换";
  }
  if(s.winner)tip=L"棋局结束，可重玩或回退复盘";
  else if(freeBoard){
   if(pos>=0&&!point.total)tip=boardScan.running?L"该点还没有算出杀法":L"该点未算出杀法，仍可自由落子";
   else if(point.total)tip=point.engine?L"绿点表示 Rapfi 限时算杀结果":L"剩余手数包含当前候选这一步";
   else tip=ply%2?L"数字为黑杀手数，白字前缀表示白胜，? 表示未知":L"显示已算出的黑杀，双方可自由落子";
  }
  else if(!s.in)tip=ai?L"脱谱使用 Rapfi，限时 "+to_wstring(millis[aiTime])+L" ms":L"AI 已关，双方手动落子";
  else if(hover>=0&&hints[hover].cap){
   auto a=hints[hover];auto&f=display::focus;
   wstring type=f.matches[hover]?L"默认":L"主线";
   if(a.kind)type+=L" · "+tacticsText[a.kind];
   if(overlay==2&&f.recorded)type+=display::legacy[hover]?L" · 旧谱":L" · 后补";
   tip=coordName(hover)+L" → "+coordName(a.black)+L"   "+type+L"   剩 "+to_wstring(moveNumber(2,a.cap,ply))+L" 手   总 "+to_wstring(a.cap)+L" 手";
   if(a.nodes&&!(overlay==2&&f.recorded))tip+=L"   "+to_wstring(a.nodes)+L" 节点";
  }else if(s.expected>=0)tip=L"推荐黑棋    "+coordName(s.expected);
  if(s.in&&reference&&ply>=3&&ply<=5){
   auto&op=ply==3?s:trail.at(3);int j=op.parent==1977?0:op.parent==1080?1:-1;
   int z=ply==3?hover:s.moves[3].at;
   if(j>=0&&z>=0&&(ply!=3||hints[z].cap)){
    int w=op.local(z),r=rapfiTarget[j][w];
    if(r)tip=coordName(z)+L"    Rapfi 候选 "+to_wstring(r)+L" 手    证明 "+to_wstring(ply==3?hints[z].cap:s.cap)+L" 手";
    if(reference&&old4[j][w]){
     int now=ply==3?hints[z].black:ply==4?s.expected:s.moves[4].at;
     tip=coordName(z)+L"    旧谱 "+coordName(op.frame[move5[j][w]])+L" / "+to_wstring(old4[j][w])+L" 手    实战 "+coordName(now)+L" / "+to_wstring(ply==3?hints[z].cap:s.cap)+L" 手";
    }
   }
  }
  if(!reference&&hover>=0&&hints[hover].estimate){
   auto a=hints[hover];tip=L"已证 "+coordName(a.black)+L" / "+to_wstring(a.cap)+L" 手   Rapfi 候选 "+coordName(a.other)+L" / "+to_wstring(a.estimate)+L" 手";
  }
  if(!alert.empty()&&pos<0&&!(hover>=0&&hints[hover].cap))tip=alert;
  if(s.in&&whiteTurn&&overlay==1&&!(hover>=0&&hints[hover].cap)&&alert.empty()&&!review){
   const wchar_t* labels[]={L"主线",L"默认",L"短杀"};
   for(int i=0;i<3;i++){
    int x=802+i*77;rect(x,396,16,16,squareColor(theme.wood,i),3);
    text(labels[i],x+22,403,14,Ink,true);
   }
   text(L"越白，防守越强",1178,403,14,Ink,true,2);
  }else text(tip,990,404,15,theme.accent,true,1);
  const wstring names[]={L"新建",L"还原",L"保存",L"回到开局",L"退两手",L"退一手",L"到末尾",L"进两手",L"进一手",
   L"重玩",review?L"继续":L"暂停",players[human],
   ai?L"AI 算杀  开":L"AI 算杀  关",to_wstring(millis[duel::budgetIndex()])+L" ms",soundOn?L"音效  开":L"音效  关",
   modes[labels],s.in&&ply%2&&overlay==2&&display::focus.recorded?L"旧谱记录":displayNames[freeBoard&&overlay?1:overlay],reference?L"原谱参考":L"证明手数",
   wstring(L"皮肤 · ")+theme.name,L"提示一步",L"对局说明"};
  for(int i=0;i<21;i++){
   int x=BX+i%3*(BW+GAP),y=BY+i/3*(BH+GAP);
   bool dim=(i>=3&&i<=5&&!ply)||(i>=6&&i<=8&&forwardMoves.empty());
   bool active=(i==0||i==11||(i==12&&ai)||(i==14&&soundOn)||(i==16&&overlay)||(i==17&&reference)||(i==10&&review));
   int c=dim?0x95A19E:button==i?0x29312D:active?White:Ink;
   rect(x,y,BW,BH,dim?0xEAECE9:button==i?0xEEC98D:active?Ink:theme.button,9);
   int icon=i==10&&review?21:i==14&&!soundOn?22:i==16&&!overlay?23:i==16&&overlay!=1?24:i;
   buttons->draw(g,x+10,y+11,icon,c);
   text(names[i],x+BW/2+13,y+21,names[i].size()>5?14:15,c,true,1);
  }
 }
};

constexpr UINT ENGINE_FINISH=WM_APP+1;
void refresh(){
 hover=-1;alert.clear();tick=Clock::now();analyze();InvalidateRect(window,nullptr,FALSE);
}
void cancel(){
 ++ticket;thinking=false;panel::stop();
}
void play(int m,double elapsed){
 State s=game();bool black=s.ply()%2==0;auto start=Clock::now();
 if(!black&&s.in&&hints[m].cap)s=replies[m];else s.play(m);
 if(human==2&&!s.in)duel::annotate(s);
 if(black)s.blackMs=elapsed*1000+chrono::duration<double,milli>(Clock::now()-start).count();
 else s.whitePeak=max(s.whitePeak,elapsed);
 trail.push_back(move(s));forwardMoves.clear();refresh();
}
bool computer(){return ai&&!review&&!game().winner&&human!=2&&(game().ply()%2==human);}
void reply(bool suggest=false){
 if(thinking||game().winner||(!suggest&&!computer()))return;
 auto&s=game();auto start=Clock::now();alert.clear();
 if(s.in){
  int m=s.ply()%2?recommended:s.expected;
  if(suggest){alert=L"建议落子  "+coordName(m);InvalidateRect(window,nullptr,FALSE);}
  else play(m,chrono::duration<double>(Clock::now()-start).count());
  return;
 }
 if(duel::active()&&suggest){
  int best=duel::preferred(s.ply()%2);
  if(best>=0){alert=L"建议落子  "+coordName(best);InvalidateRect(window,nullptr,FALSE);return;}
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
  ofstream out(file);out<<"G33v2\n";
  for(size_t i=1;i<trail.size();i++){
   auto&s=trail[i];out<<s.moves.back().at<<" "<<(s.in?s.expected:-1)<<" "<<(s.in?s.cap:0)<<"\n";
  }
  out.close();require(bool(out));
 }else{
  ifstream fIn(file);string str;fIn>>str;bool v2=str=="G33v2";require(v2||str=="G33");
  vector<State> temp(1);
  while(fIn>>str){
   require(str.size()<=3&&str.find_first_not_of("0123456789")==string::npos);
   State a=temp.back();
   if(v2&&a.in&&a.ply()%2)simulate(a,stoi(str));else a.play(stoi(str));
   if(v2){
    int choice,limit;require(bool(fIn>>choice>>limit)&&limit>=0&&limit<=33);
    if(a.in&&choice>=0&&a.ply()&&!(a.ply()%2)&&(a.expected!=choice||a.cap>limit)){
     // Never trust stored bounds. Recompute any optional tactical replacement.
     require(acceptProof(a,choice,limit));
    }
   }
   if(a.in)require(a.cap<=temp.back().cap);
   if(!a.in)duel::annotate(a);
   temp.push_back(move(a));
  }
  require(fIn.eof());cancel();review=true;trail.swap(temp);forwardMoves.clear();human=2;refresh();
 }
}

void action(int cmd){
 alert.clear();
 if(cmd<3){human=cmd;resetGame();}
 if(cmd==3)saveGame(true);
 if(cmd==4)saveGame(false);
 if(cmd==5){cancel();human=0;review=false;ai=true;analyze();reply();}
 if(cmd>=10&&cmd<=12)labels=cmd-10;
 if(cmd==20)labels=(labels+1)%3;
 if(cmd==21)overlay=duel::active()?!overlay:(overlay+1)%3;
 if(cmd==47){
  display::preferOriginal=!display::preferOriginal;
  CheckMenuItem(GetMenu(window),147,MF_BYCOMMAND|(display::preferOriginal?MF_CHECKED:MF_UNCHECKED));
  if(game().in&&!game().winner&&game().ply()%2){overlay=2;display::classify();}
  alert=display::preferOriginal?L"旧谱记录模式，仅供对照":L"按当前证明显示主要防点";
 }
 if(cmd==46){
  nodeTint=!nodeTint;
  CheckMenuItem(GetMenu(window),146,MF_BYCOMMAND|(nodeTint?MF_CHECKED:MF_UNCHECKED));
  alert=nodeTint?L"灰度按手数和搜索节点分级":L"手数越长越白，同手数同色";
 }
 if(cmd==22||cmd==23)history(cmd==23,human==2?1:2);
 if(cmd==24||cmd==36)resetGame();
 if(cmd>=30&&cmd<=35)history(cmd>=33,(cmd-30)%3==0?225:(cmd-30)%3==1?2:1);
 if(cmd==37){cancel();review=!review;tick=Clock::now();reply();}
 if(cmd==38){
  cancel();human=(human+1)%3;
  if(human==2)review=false;
  if(computer())review=true;
  tick=Clock::now();
  alert=review&&human!=2?L"模式已切换，点击继续才会自动应手":L"已切换为"+players[human]+L"，棋盘不变";
 }
 if(cmd==39){cancel();ai=!ai;if(!ai&&!game().in)recommended=-1;if(computer()){review=true;alert=L"已开启 AI，按继续恢复自动应手";}}
 if(cmd==38||cmd==39||(cmd==37&&duel::active()))analyze();
 if(cmd==40){
  int&i=duel::budgetIndex();i=(i+1)%8;
  alert=(game().in||human==2?L"全盘分析预算  ":L"脱谱 Rapfi 思考上限  ")+to_wstring(millis[i])+L" ms";
  if(duel::active()||(game().in&&game().ply()%2&&ai))analyze();
 }
 if(cmd==41){soundOn=!soundOn;if(!soundOn)mciSendStringW(L"close moveSound",nullptr,0,nullptr);}
 if(cmd==42){reference=!reference;if(labels==0)labels=1;if(!overlay)overlay=1;}
 if(cmd==43)skin=(skin+1)%4;
 if(cmd==44)reply(true);
 if(cmd>=37&&cmd!=44)sound(L"click");
 InvalidateRect(window,nullptr,FALSE);
 if(cmd==25)MessageBoxW(window,
 L"15 × 15 自由五子棋，黑先，无禁手，长连获胜。\n\n"
 L"新建与重玩会清空棋盘。还原读取 .g33 棋局。模式按钮依次切换执白、执黑、双人。回退与前进会暂停电脑，点击继续恢复，也可直接下出新分支。\n\n"
 L"AI 算杀开关控制自动应手。谱内先验 VCT，再让 Rapfi 寻找短杀。毫秒按钮设置全盘预算，脱谱人机时设置每手限时。提示一步只建议落点。\n\n"
 L"Tab 切换手序、总上界和剩余上界。剩余手数含本手，最后一手显示 1。谱内按 H 切换全盘、主要防点、隐藏提示。主要防点只隐藏通过实盘复核且沿用相同黑招和限手的默认应手，并还原全部对称点。盘面菜单可单独对照补白前的旧谱记录。所有隐藏点仍可落子。按 G 叠加搜索量灰度。双人脱谱按 H 开关提示。原谱参考显示白 2 全部 224 个目标。原谱 52 点按原限，其余按首次补白值。花月、浦月还显示白 4 目标。黑招改变时黑子沿用实战值，悬停可对比旧招。目标尚未全部复验。右上始终显示实际证明上界。\n\n"
 L"○ VC5 成五    □ VCF 连续冲四    ◇ VCT 连续威胁\n"
 L"小圆点是候选，大棋子是已落子。白棋候选中，能把黑胜拖得最久的点为纯白，其余按手数变灰。全盘显示时，原色格为主线，较暗格为默认，最暗格为短杀（含 VC5、VCF 和 VCT）。需要建议时可点“提示一步”。谱内黑色小圆点为唯一黑招。每个白防先算成五和短 VCT，AI 开启时整盘再用约两秒以内试算 Rapfi。小绿点表示有更短候选，复验前不会替代证明。搜索数据取最近一次末段算杀。\n\n"
 L"双人脱谱时，黑棋显示所有已算出杀法的候选，手数含当前这一步。白棋全盘显示含本手的剩余手数，白字前缀表示白胜，? 表示尚未算出。绿点表示 Rapfi 的估计。双方都可以自由落子。\n\n"
 L"右键、悔棋和重做、Page Up / Down 在双人模式每次一手，人机模式两手。滚轮和左右键每次一手，Home / End 跳至首尾。",L"五子棋33步必胜",MB_OK);
}
HMENU menuBar(){
 HMENU bar=CreateMenu(),a=CreatePopupMenu(),b=CreatePopupMenu();
 for(int i=0;i<3;i++)AppendMenuW(a,MF_STRING,100+i,(L"新局 · "+players[i]).c_str());
 AppendMenuW(a,MF_SEPARATOR,0,nullptr);AppendMenuW(a,MF_STRING,103,L"保存棋局");AppendMenuW(a,MF_STRING,104,L"打开棋局");
 AppendMenuW(a,MF_STRING,105,L"电脑接手黑棋");
 for(int i=0;i<3;i++)AppendMenuW(b,MF_STRING,110+i,modes[i].c_str());
 AppendMenuW(b,MF_STRING,121,L"切换防点显示\tH");
 AppendMenuW(b,MF_STRING,147,L"对照补白前的旧谱记录");
 AppendMenuW(b,MF_STRING,146,L"灰度叠加搜索节点数\tG");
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
 case duel::LOCAL:case duel::MATE:case duel::DONE:
  if(w!=panel::generation||!duel::active())return 0;
  if(msg==duel::LOCAL)duel::collect();
  else if(msg==duel::MATE)duel::receive(l&255,(l>>8)&255,(l>>16)&255);
  else{duel::view.done=int(l);duel::view.running=false;}
  InvalidateRect(h,nullptr,FALSE);return 0;
 case panel::REPORT:
  if(w==panel::generation){candidate(l&255,(l>>8)&255,(l>>16)&255);InvalidateRect(h,nullptr,FALSE);}return 0;
 case panel::COMPLETE:
  if(w==panel::generation){scanDone=l&65535;found=l>>16;InvalidateRect(h,nullptr,FALSE);}return 0;
 case ENGINE_FINISH:{
  if(w!=ticket)return 0;
  thinking=false;bool suggest=l>=256;int m=(l&255)-1;
  if(m<0){review=true;alert=L"Rapfi 未返回合法走法，已暂停";}
  else if(suggest){if(game().ply()%2==0)recommended=m;alert=L"Rapfi 建议  "+coordName(m);}
  else{play(m,seconds());sound(L"set");if(ai&&human!=2&&!game().in&&!game().winner&&game().ply()%2==0&&!computer())reply(true);}
  InvalidateRect(h,nullptr,FALSE);return 0;}
 case WM_MOUSEMOVE:{int a=hover,b=button;locate(l);if(a!=hover||b!=button)InvalidateRect(h,nullptr,FALSE);return 0;}
 case WM_LBUTTONDOWN:
  locate(l);
  if(button>=0)action(cmdList[button]);
  else if(hover>=0&&!game().winner&&!game().board[hover]&&!computer()){
   cancel();review=false;play(hover,seconds());reply();if(ai&&human!=2&&!game().in&&!game().winner&&game().ply()%2==0&&!computer())reply(true);sound(L"set");
  }
  return 0;
 case WM_COMMAND:action(LOWORD(w)-100);return 0;
 case WM_RBUTTONDOWN:action(22);return 0;
 case WM_MOUSEWHEEL:{
  static int accum=0;accum+=GET_WHEEL_DELTA_WPARAM(w);
  if(abs(accum)>=WHEEL_DELTA){history(accum<0,abs(accum)/WHEEL_DELTA);accum%=WHEEL_DELTA;}
  return 0;}
 case WM_KEYDOWN:
  if(w==VK_LEFT)action(32);if(w==VK_RIGHT)action(35);if(w==VK_HOME)action(30);if(w==VK_END)action(33);
  if(w==VK_PRIOR)action(22);if(w==VK_NEXT)action(23);
  if(w=='N')action(24);if(w=='Z')action(22);if(w=='Y')action(23);if(w=='H')action(21);if(w=='G')action(46);if(w==VK_TAB)action(20);return 0;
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
  if(GetFileAttributesW((folder+L"\\map\\v134\\game.g33p").c_str())!=INVALID_FILE_ATTRIBUTES)SetCurrentDirectoryW(folder.c_str());
  GetCurrentDirectoryW(4096,root);SetEnvironmentVariableW(L"GOMOKU_ROOT",root);
  silent=wcsstr(args,L"--smoke")||wcsstr(args,L"--preview")||wcsstr(args,L"--bench");
  ButtonImages images;buttons=&images;
  openCompactData(book,"map/v134/game.g33p",release134::pages,release134::raw,release134::bytes,release134::hash);
  tactics::init();shortcuts134::load();bookSearchOrder=shortcuts134::order;
  defaults127::view.load("map/v134/view.g33f",release134::pages);
  readReference();
  if(wcsstr(args,L"--preview")){
   bool black=wcsstr(args,L"--preview-black")!=nullptr;
   human=black?1:0;State s;s.play(112);s.play(97);if(!black)s.play(s.expected);
   if(wcsstr(args,L"--preview-main")){s=State{};s.play(112);overlay=2;labels=2;reference=true;}
   if(wcsstr(args,L"--preview-e5")||wcsstr(args,L"--preview-g7")||wcsstr(args,L"--preview-filter")){
    s=State{};s.play(112);s.play(wcsstr(args,L"--preview-e5")?64:96);s.play(s.expected);
    if(wcsstr(args,L"--preview-filter"))overlay=2;
   }
   if(wcsstr(args,L"--preview-h7")){
    human=1;s=State{};for(int z:{112,52,126,80,127,66,94,110,95,139})s.play(z);
    require(s.in&&s.expected==97&&s.cap==17);
   }
   if(wcsstr(args,L"--preview-outer")){
    human=1;s=State{};for(int z:{112,172,96,140,97,156,124,110,125})s.play(z);
    require(s.in);if(wcsstr(args,L"--preview-outer-main"))overlay=2;
   }
   if(wcsstr(args,L"--preview-short")){
    s=State{};for(int z:{112,52,126,80,127,66,94,110,95})s.play(z);
    require(s.in);
   }
   if(wcsstr(args,L"--preview-duel")){
    human=2;s=State{};for(int z:{108,0,109,2,110}){s.play(z);duel::annotate(s);}
    if(!wcsstr(args,L"--preview-duel-white")){s.play(4);duel::annotate(s);}
   }
   trail.back()=s;analyze();
   Bitmap image(WIDTH,HEIGHT);{Graphics g(&image);Painter{g}.draw();}
   CLSID cls;CLSIDFromString(L"{557cf406-1a04-11d3-9a73-0000f81ef32e}",&cls);
   const wchar_t* path=black?L"source/game/black.png":L"source/game/preview.png";
   if(human==2)path=s.ply()%2?L"source/game/duel_white.png":L"source/game/duel_black.png";
   if(overlay==2)path=L"source/game/symmetry.png";
   if(wcsstr(args,L"--preview-e5"))path=L"source/game/e5.png";
   if(wcsstr(args,L"--preview-g7"))path=L"source/game/g7.png";
   if(wcsstr(args,L"--preview-filter"))path=L"source/game/filter.png";
   if(wcsstr(args,L"--preview-short"))path=L"source/game/short.png";
   if(wcsstr(args,L"--preview-h7"))path=L"source/game/h7.png";
   if(wcsstr(args,L"--preview-outer"))path=overlay==2?L"source/game/outer_main.png":L"source/game/outer.png";
   return image.Save(path,&cls,nullptr)==Ok?0:3;
  }
  WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=proc;wc.lpszClassName=L"Tianyuan33";
  wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIcon(nullptr,IDI_APPLICATION);RegisterClassW(&wc);
  float k=min(1.2f,min((GetSystemMetrics(SM_CXSCREEN)-70)/float(WIDTH),(GetSystemMetrics(SM_CYSCREEN)-140)/float(HEIGHT)));
  RECT area{0,0,LONG(WIDTH*k),LONG(HEIGHT*k)};AdjustWindowRect(&area,WS_OVERLAPPEDWINDOW,TRUE);
  window=CreateWindowW(wc.lpszClassName,L"五子棋33步必胜  ·  v134",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,area.right-area.left,area.bottom-area.top,nullptr,menuBar(),instance,nullptr);
  require(window);resetGame();
  if(wcsstr(args,L"--smoke")){
   require(game().ply()==1&&overlay==1&&recommended>=0&&hints[recommended].cap==33);
   auto shown=[](){int n=0;for(int j=0;j<225;j++)n+=display::visible(j);return n;};
   require(shown()==224&&!display::focus.recorded&&defaults127::view.ready);
   {
    const auto openingPage=book.page(0);
    ofstream log("map/v134/game_openings.csv");
    log<<"point,book_total,shown_total,black3,remaining\n";
    for(int w=0;w<225;w++)if(w!=112){
     int cap=hints[w].cap,m=hints[w].black;
     require(display::visible(w)&&cap>0&&cap<=openingPage.cap[w]&&0<=m&&m<225&&m!=w&&m!=112);
     log<<char('a'+w%15)<<1+w/15<<","<<int(openingPage.cap[w])<<","<<cap<<","<<char('a'+m%15)<<1+m/15<<","<<moveNumber(2,cap,1)<<"\n";
    }
    log.close();require(log.good());
   }
   {
    ofstream test("map/v134/ui_checks.csv");test<<"white2,black3,full,main,default,legacy,a1_main,i9_main,vc5,vcf,vct,max_total\n";
    for(int w:{64,96}){
     State op;op.play(112);op.play(w);op.play(op.expected);
     trail.back()=op;analyze();require(shown()==222);
     int count[4]{},peak=0;
     for(int j=0;j<225;j++)if(hints[j].cap){count[hints[j].kind]++;peak=max(peak,hints[j].cap);}
     require(hintGray(peak,5000,peak,peak-2)==255&&hintGray(peak-2,0,peak,peak-2)<255);
     require(squareColor(themes[0].wood,2)<squareColor(themes[0].wood,1)&&squareColor(themes[0].wood,1)<themes[0].wood);
     action(21);int mainCount=shown(),covered=display::focus.covered;bool a1=display::visible(0),i9=display::visible(128);
     require(mainCount+covered==222&&mainCount>0&&covered>0);
     for(int t:panel::framesOf(op))for(int j=0;j<225;j++)require(display::visible(j)==display::visible(transform(t,j)));
     if(w==96)require(!a1&&i9);
     action(47);int legacyCount=shown();action(47);
     test<<(w==96?"g7,i7":"e5,i9")<<",222,"<<mainCount<<","<<covered<<","<<legacyCount<<","<<a1<<","<<i9<<","<<count[1]<<","<<count[2]<<","<<count[3]<<","<<peak<<"\n";
     action(21);action(21);
    }
    require(test.good());
    // The photographed H4 line must be playable, including the old off-book E10.
    State sample;
    ofstream example("map/v134/example.csv");
    example<<"ply,move,total,remaining\n";
    for(int m:{112,52,126,80,127,66,94,110,95,139,97}){
     if(m==139){
      trail.back()=sample;analyze();require(shown()==216&&hints[m].black==97&&hints[m].cap==17);
     }
     sample.play(m);
     example<<sample.ply()<<","<<char('a'+m%15)<<1+m/15<<","<<sample.cap<<","<<sample.cap-sample.ply()+1<<endl;
     require(sample.in);
    }
    require(sample.cap<=17&&sample.ply()==11&&sample.parent>=0);
    const auto next=book.page(sample.parent);
    ofstream responses("map/v134/h7_replies.csv");
    responses<<"white12,black13,cap\n";
    int tested=0;
    for(int w=0;w<225;w++)if(!sample.board[w]){
     int x=sample.local(w),m=sample.frame[next.move[x]];
     require(next.cap[x]>12&&next.cap[x]<=17&&m!=w&&!sample.board[m]);
     State continuation=sample;continuation.play(w);continuation.play(continuation.expected);
     require(continuation.in&&continuation.cap<=17);
     responses<<char('a'+w%15)<<1+w/15<<","<<char('a'+m%15)<<1+m/15<<","<<int(next.cap[x])<<"\n";tested++;
    }
    require(tested==214&&example&&responses);
    State photo;for(int z:{112,172,96,140,97,156,124,110,125})photo.play(z);
    require(photo.in);trail.back()=photo;analyze();require(shown()==216);
    ofstream distribution("map/v134/all_white10.csv");distribution<<"point,move,cap,remaining,main,default"<<endl;
    action(21);require(shown()<216);
    for(int z=0;z<225;z++)if(hints[z].cap){
     require(!display::focus.matches[z]||!display::visible(z));
     auto&a=hints[z];distribution<<char('a'+z%15)<<1+z/15<<","<<char('a'+a.black%15)<<1+a.black/15<<","<<a.cap<<","<<moveNumber(2,a.cap,9)<<","<<display::visible(z)<<","<<int(display::focus.matches[z])<<endl;
    }
    action(21);action(21);require(shown()==216);
    State home;home.play(112);trail.back()=home;analyze();
   }
   action(21);require(overlay==2&&!display::focus.recorded&&shown()==52);
   action(47);require(display::focus.recorded&&shown()==52);
   for(int z=0;z<225;z++){
    int x=abs(z%15-7),y=abs(z/15-7);
    require(display::visible(z)==(z!=112&&((x<=3&&y<=3)||(x+y==4&&x*y==0))));
    for(int t=0;t<8;t++)require(display::visible(z)==display::visible(transform(t,z)));
   }
   require(!display::visible(17)&&hints[17].cap&&display::visible(52)&&display::visible(64));
   require(oldTarget[52]==21&&oldTarget[64]==21);
   SendMessageW(window,WM_KEYDOWN,'S',0);require(shown()==52);
   action(47);require(!display::focus.recorded&&shown()==52);
   action(21);require(shown()==0);action(21);
   require(overlay==1&&shown()==224);
   action(38);require(human==1&&review&&game().ply()==1);action(38);require(human==2&&game().ply()==1);action(38);require(human==0&&!review&&game().ply()==1);
   scale=1;ox=oy=0;SendMessageW(window,WM_LBUTTONDOWN,0,MAKELPARAM(X,Y));
   require(game().ply()==3&&game().moves[1].at==0&&game().cap==book.page(0).cap[0]&&game().cap<=25);
   SendMessageW(window,WM_RBUTTONDOWN,0,0);require(game().ply()==1);
   SendMessageW(window,WM_MOUSEWHEEL,MAKEWPARAM(0,-120),0);require(game().ply()==2);
   SendMessageW(window,WM_MOUSEWHEEL,MAKEWPARAM(0,120),0);require(game().ply()==1);
   action(34);require(game().ply()==3);
   action(22);require(game().ply()==1);action(23);require(game().ply()==3);
   action(32);require(game().ply()==2&&recommended==game().expected);action(38);action(38);action(38);require(game().ply()==2&&review&&recommended==game().expected);action(35);require(game().ply()==3);
   action(30);require(!game().ply());action(33);require(game().ply()==3);
   action(31);require(game().ply()==1);action(34);require(game().ply()==3);action(37);
   require(oldTarget[97]==31&&oldTarget[96]==33);
   auto count=[](int*a){return count_if(a,a+225,[](int v){return v!=0;});};
   require(count(oldTarget)==224&&count(old4[0])==222&&count(old4[1])==222);
   require(referenceCap(trail.at(1),97,96)==31&&referenceCap(trail.at(1),96,98)==33);
   for(int w:{28,196})require(oldMove[w]==96&&oldTarget[w]==23&&!referenceCap(trail.at(1),w,128));
   for(int k:{96,97,98,111,113,126,127,128})require(oldTarget[k]==(abs(k-112)==1||abs(k-112)==15?31:33));
   action(36);play(97,0);reply();require(game().parent==1977);action(36);play(96,0);reply();require(game().parent==1080);
   require(hintGray(13,0)==hintGray(13,5000));
   action(46);require(hintGray(13,0)>hintGray(13,5000));action(46);
   action(43);action(40);action(41);action(39);require(skin==1&&aiTime==5&&!soundOn&&!ai);
   action(39);action(21);require(overlay==2);
   require(!display::focus.recorded&&shown()<222&&shown()>0);
   require(display::visible(128)&&!display::visible(0));
   action(47);require(display::focus.recorded&&shown()<70&&!display::visible(0)&&!display::visible(128));
   action(47);require(!display::focus.recorded&&shown()<222&&shown()>0);
   for(int w=0;w<225;w++)if(hints[w].cap&&!display::visible(w)){
    int x=game().local(w);auto p=book.page(game().parent);
    require(defaults127::view.covered(game().parent,x)&&game().frame[p.move[x]]==hints[w].black&&p.cap[x]>=hints[w].cap);
   }
   for(int t:panel::framesOf(game()))for(int z=0;z<225;z++)require(display::visible(z)==display::visible(transform(t,z)));
   action(21);require(!overlay);action(21);require(overlay==1&&labels==2);
   while(!game().winner){int w=game().whiteChoice(rng);require(hints[w].cap>0);play(w,0.1);reply();}
   require(game().winner==1&&game().ply()<=33);
   require(moveNumber(2,game().moves.back().cap,game().ply()-1)==1);
   action(36);require(game().ply()==1);action(42);require(reference&&overlay);
   action(2);require(!game().ply()&&recommended==112);
   unsigned oldTicket=ticket;action(38);require(review&&human==0&&game().ply()==0);
   SendMessageW(window,ENGINE_FINISH,oldTicket,113);require(game().ply()==0);
   action(38);action(38);require(human==2&&game().ply()==0&&!review);
   for(int z=0;z<225;z++)if(z!=112){
    State s;s.play(112);s.play(z);trail.back()=s;analyze();
    require(recommended==s.expected&&recommended>=0&&!s.board[recommended]);
   }
   action(2);require(game().ply()==0);play(111,0);require(!game().in);
   action(22);require(game().in);action(23);require(!game().in);
   require(duel::view.tested==224&&duel::visible(112));
   play(0,0);require(game().ply()==2&&!game().in&&duel::view.tested==223);
   SendMessageW(window,WM_RBUTTONDOWN,0,0);require(game().ply()==1);
   SendMessageW(window,WM_KEYDOWN,VK_NEXT,0);require(game().ply()==2);
   SendMessageW(window,WM_KEYDOWN,VK_PRIOR,0);require(game().ply()==1);
   action(23);require(game().ply()==2);action(22);require(game().ply()==1);
   wchar_t tmp[MAX_PATH];require(GetTempFileNameW(L".",L"g33",0,tmp)!=0);
   saveGame(true,tmp);resetGame();saveGame(false,tmp);require(!game().in&&game().ply()==1);
   require(DeleteFileW(tmp));
   action(2);play(112,0);int cuts=0;
   while(!game().winner){
    int old=game().cap;
    int w=0;while(game().board[w])w++;
    play(w,0);require(game().cap<=old);cuts+=game().cap<old;
    play(game().expected,0);require(game().cap<=old);
   }
   require(cuts&&game().winner==1);
   vector<State> saved=trail;
   require(GetTempFileNameW(L".",L"g33",0,tmp)!=0);
   saveGame(true,tmp);saveGame(false,tmp);require(saved.size()==trail.size());
   for(size_t k=0;k<saved.size();k++)require(trail[k].cap==saved[k].cap&&trail[k].board==saved[k].board&&trail[k].in);
   require(DeleteFileW(tmp));
   action(2);for(int m:{108,0,109,2,110,4,111})play(m,0);
   require(!game().in&&game().ply()==7&&duel::view.tested==218);
   for(int i=0;i<225;i++)if(!game().board[i])require(duel::visible(i)&&duel::view.cell[i].distance(7)==1&&duel::label(duel::view.cell[i],7,2)==L"2");
   play(6,0);require(game().ply()==8&&duel::wins()>2&&!game().winner);
   require(duel::visible(107)&&duel::visible(112)&&duel::label(duel::view.cell[107],8,2)==L"1");
   require(duel::view.cell[107].distance(8)==1&&duel::view.cell[112].distance(8)==1);
   require(duel::view.cell[224].distance(8)==3&&duel::view.cell[224].total==11);
   auto stale=panel::generation.load();play(224,0);require(game().ply()==9&&game().moves.back().at==224&&game().moves.back().cap==11);
   SendMessageW(window,duel::MATE,stale,40|(41<<8)|(18<<16));require(!duel::view.cell[40].engine);
   play(20,0);play(107,0);require(game().winner==1&&game().ply()==11&&moveNumber(2,game().moves.back().cap,10)==1);
   DestroyWindow(window);return 0;
  }
  ShowWindow(window,show);UpdateWindow(window);
  if(wcsstr(args,L"--bench")){
   SendMessageW(window,WM_PAINT,0,0);
   require(surface.mem!=nullptr);DestroyWindow(window);return 0;
  }SetTimer(window,1,250,nullptr);
  MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 }catch(...){panel::stop();if(wcsstr(args,L"--smoke")||wcsstr(args,L"--bench"))return 9;MessageBoxW(nullptr,L"请从项目根目录运行 Play.bat 并检查棋谱。",L"五子棋33步必胜",MB_ICONERROR);return 2;}
 GdiplusShutdown(token);return 0;
}
