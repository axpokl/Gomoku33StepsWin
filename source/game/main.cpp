#include "engine.hpp"
#include <gdiplus.h>
#include <windowsx.h>
#include <commdlg.h>
#include <cmath>
using namespace Gdiplus;
const int WIDTH=1152,HEIGHT=816,S=46,X=80,Y=127;
const int Ink=0x163D3C,Gold=0xE4A04F,Paper=0xF5F3EC,White=0xFFFFFF,Muted=0x667975;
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
  int val=labels==0?i+1:labels==1?m.cap:m.cap-(i+1);
  if(dark||!m.rank)circle(x,y,13,dark?0xE6E3D7:0x394947);
  int color=dark?0:m.rank?(67+min(19,m.rank-1)*6)*0x010101:White;
  text(labels&&!m.cap?L"–":to_wstring(val),x,y-1,val>99?12:16,color,true,1);
  if(m.kind)mark(x+14,y-14,5,m.kind,0xBD431A);
 }
 void row(int y,wstring title,wstring value){
  text(title,804,y,15,Muted);text(value,1094,y,16,Ink,true,2);
 }
 void draw(){
  g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
  auto&s=game();int ply=s.ply();
  rect(0,0,WIDTH,HEIGHT,Paper);
  rect(24,17,43,43,Ink,11);text(L"33",45,37,21,0xF5D59B,true,1);
  text(L"天元棋室",78,35,25,Ink,true);text(L"自由五子棋    /    15 × 15",233,39,15,Muted);
  text(players[human]+L"    ·    "+(s.in?L"v121  证明谱":L"自由对弈"),740,38,16,Ink,true,2);
  rect(22,78,744,733,0xBD9768,18);rect(22,74,744,733,0xE5BC85,18);
  for(int i=0;i<15;i++){
   int x=X+S*i,y=Y+S*i;
   line(x,Y,x,Y+14*S,0x815E39,i==0||i==14?1.8f:1);
   line(X,y,X+14*S,y,0x815E39,i==0||i==14?1.8f:1);
   text(wstring(1,L'A'+i),x,95,15,0x61492C,true,1);
   text(to_wstring(i+1),47,y,15,0x61492C,true,1);
  }
  for(int z:{48,56,112,168,176})circle(X+z%15*S,Y+z/15*S,4,0x664323);
  for(int z=0;z<225;z++){
   int x=X+z%15*S,y=Y+z/15*S;auto a=hints[z];
   if(overlay&&a.cap){
    circle(x,y,14,0xEED0A5);
    int value=labels==0?ply+1:labels==1?a.cap:a.cap-ply-1;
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
  rect(781,18,349,159,Ink,17);
  wstring status=s.winner==1?L"黑棋获胜":s.winner==8?L"白棋获胜":s.winner?L"和棋":thinking?L"正在计算":ply%2?L"轮到白棋":L"轮到黑棋";
  circle(812,51,9,ply%2?White:0x090D10);
  text(status,832,50,19,White,true);text(L"第 "+to_wstring(ply)+L" 手",1105,50,16,0xC7DAD2,false,2);
  text(s.in?(s.winner?L"第 "+to_wstring(ply)+L" 手成五":L"最迟 "+to_wstring(s.cap)+L" 手黑胜"):L"已脱谱",801,101,29,0xFAD38F,true);
  text(s.in?(s.winner?L"对局结束":L"剩余上限  "+to_wstring(s.cap-ply)+L" 手     ·     "+tacticsText[s.kind]):L"Rapfi 辅助    ·    无证明保证",803,146,16,0xC7DAD2);
  rect(781,191,349,277,White,15);
  text(L"局面分析",803,219,19,Ink,true);
  text(s.in?(s.kind?L"本地算杀":L"棋谱查询"):L"自由模式",1096,219,14,Muted,false,2);
  row(258,L"当前应手",s.group?L"默认 "+to_wstring(s.group)+(s.matches?L"   /   "+to_wstring(s.matches)+L" 点":L""):L"非默认");
  row(292,L"末段算杀",s.len?to_wstring(s.len)+L" 手   /   "+to_wstring(s.nodes)+L" 节点":s.kind==1?L"直接成五":L"—");
  row(326,L"算杀用时",s.len?fmt(s.ms,3)+L" ms":L"—");
  line(805,347,1100,347,0xE6EAE8);
  row(374,L"白方最长用时",fmt(max(s.whitePeak,ply%2&&!s.winner?seconds():0.0))+L" s");
  row(409,L"黑方本手用时",fmt(!(ply%2)&&!s.winner?seconds()*1000:s.blackMs,3)+L" ms");
  for(int k=1;k<=3;k++){mark(818+(k-1)*100,443,6,k,0xB34E22);text(tacticsText[k],831+(k-1)*100,442,14,Muted,true);}
  rect(781,482,349,129,White,15);text(L"最近着法",803,505,16,Ink,true);
  wstring seq;
  for(int i=max(0,ply-6);i<ply;i++)seq+=(i%2?L"○":L"●")+coordName(s.moves[i].at)+L" ";
  text(seq.empty()?L"尚未落子":seq,801,540,15,Ink,true);
  wstring tip=L"悬停查看白防与黑棋应手";
  if(s.winner)tip=L"新局重新挑战，或悔棋研究其他防点";
  else if(!s.in)tip=L"脱谱后电脑使用 Rapfi 选招";
  else if(hover>=0&&hints[hover].cap){
   auto a=hints[hover];tip=coordName(hover)+L" → "+coordName(a.black)+L"    "+to_wstring(a.cap)+L" 手    "+(a.rank?L"默认 "+to_wstring(a.rank):L"非默认");
  }else if(s.expected>=0)tip=L"推荐黑棋    "+coordName(s.expected);
  text(tip,802,582,15,0x9C4A1A,true);
  wstring names[]={modes[labels]+L"  ↻",overlay?L"隐藏全盘":L"全盘提示",L"悔棋",L"重做",L"新局",L"对局说明"};
  for(int i=0;i<6;i++){
   int x=781+i%2*180,y=624+i/2*61;
   rect(x,y,169,50,i==button?0xDDB076:i==4?Ink:0xE2E7E1,11);
   text(names[i],x+84,y+24,17,i==4&&i!=button?White:Ink,true,1);
  }
 }
};
void refresh(){
 hover=-1;tick=Clock::now();analyze();InvalidateRect(window,nullptr,FALSE);
}
void play(int m,double elapsed){
 State s=game();bool black=s.ply()%2==0;auto start=Clock::now();
 s.play(m);if(black)s.blackMs=elapsed*1000+chrono::duration<double,milli>(Clock::now()-start).count();
 else s.whitePeak=max(s.whitePeak,elapsed);
 trail.push_back(move(s));forwardMoves.clear();refresh();
}
bool computer(){return !game().winner&&human!=2&&(game().ply()%2==human);}
void reply(){
 if(!computer())return;
 thinking=true;InvalidateRect(window,nullptr,FALSE);UpdateWindow(window);
 auto start=Clock::now();auto&s=game();
 int m=s.in?(s.ply()%2?s.whiteChoice(rng):s.expected):rapfi(s);
 thinking=false;
 if(m<0){human=2;MessageBoxW(window,L"Rapfi 未返回合法走法，转为双人研究。",L"脱谱",MB_OK);return;}
 play(m,chrono::duration<double>(Clock::now()-start).count());
}
void resetGame(){trail.assign(1,State{});forwardMoves.clear();refresh();reply();}
void history(bool redo){
 do{
  if(redo){if(forwardMoves.empty())break;trail.push_back(move(forwardMoves.back()));forwardMoves.pop_back();}
  else{if(trail.size()<=size_t(human==0?2:1))break;forwardMoves.push_back(move(trail.back()));trail.pop_back();}
 }while(computer());
 refresh();
}
void saveGame(bool writing){
 wchar_t file[1024]={};OPENFILENAMEW f{sizeof(f)};f.hwndOwner=window;f.lpstrFile=file;f.nMaxFile=1024;
 f.lpstrFilter=L"天元棋局 (*.g33)\0*.g33\0\0";f.lpstrDefExt=L"g33";f.lpstrInitialDir=_wgetenv(L"GOMOKU_ROOT");
 f.Flags=OFN_NOCHANGEDIR|(writing?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
 if(!(writing?GetSaveFileNameW(&f):GetOpenFileNameW(&f)))return;
 if(writing){
  ofstream out(file);out<<"G33\n";for(auto m:game().moves)out<<m.at<<"\n";out.close();require(bool(out));
 }else{
  ifstream fIn(file);string str;fIn>>str;require(str=="G33");
  vector<State> temp(1);
  while(fIn>>str){require(str.size()<=3&&str.find_first_not_of("0123456789")==string::npos);State a=temp.back();a.play(stoi(str));temp.push_back(move(a));}
  require(fIn.eof());trail.swap(temp);forwardMoves.clear();human=2;refresh();
 }
}
void action(int cmd){
 if(cmd<3){human=cmd;resetGame();}
 if(cmd==3)saveGame(true);
 if(cmd==4)saveGame(false);
 if(cmd==5){human=0;reply();}
 if(cmd>=10&&cmd<=12){labels=cmd-10;InvalidateRect(window,nullptr,FALSE);}
 if(cmd==20)action(10+(labels+1)%3);
 if(cmd==21){overlay=!overlay;analyze();InvalidateRect(window,nullptr,FALSE);}
 if(cmd==22||cmd==23)history(cmd==23);
 if(cmd==24)resetGame();
 if(cmd==25)MessageBoxW(window,
 L"自由五子棋  ·  15 × 15\n黑先，无禁手。五连或长连获胜，每落一子计一手。\n\n"
 L"执白挑战电脑的 H8 策略，执黑可自由落子，双人模式可逐手研究。读档后可从对局菜单恢复电脑执黑。\n\n"
 L"当前手数为落子序号，总手数为当时的黑胜上界，剩余手数从该子落下后算起。全盘提示显示下一手白棋各点，标记表示黑应手后的杀法。\n\n"
 L"黑子黑字。白子灰字按黑应手覆盖点数从多到少排列，默认 1 最深，非默认用白字。组号只代表频次。\n\n"
 L"○ VC5 直接成五    □ VCF 连续冲四    ◇ VCT 连续威胁\n"
 L"算杀数据属于最近一次叶子搜索。谱内沿证明谱和本地算杀树落子。脱谱后电脑调用 Rapfi，不计入证明。\n\n"
 L"N 新局    Z 悔棋    Y 重做    Tab 切换手数    H 全盘提示",L"天元棋室  /  对局说明",MB_OK);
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
 for(int k=0;k<6;k++){
  int a=781+k%2*180,b=624+k/2*61;
  if(x>=a&&x<a+169&&y>=b&&y<b+50)button=k;
 }
}
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l){
 try{switch(msg){
 case WM_PAINT:{
  PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);
  if(r.right&&r.bottom){
   scale=min(r.right/float(WIDTH),r.bottom/float(HEIGHT));ox=(r.right-WIDTH*scale)/2;oy=(r.bottom-HEIGHT*scale)/2;
   Bitmap buf(r.right,r.bottom);
   {Graphics g(&buf);g.Clear(col(Paper));g.TranslateTransform(ox,oy);g.ScaleTransform(scale,scale);Painter{g}.draw();}
   Graphics out(dc);out.DrawImage(&buf,0,0);
  }
  EndPaint(h,&ps);return 0;}
 case WM_ERASEBKGND:return 1;
 case WM_MOUSEMOVE:{int a=hover,b=button;locate(l);if(a!=hover||b!=button)InvalidateRect(h,nullptr,FALSE);return 0;}
 case WM_LBUTTONDOWN:
  locate(l);
  if(button>=0)action(20+button);
  else if(hover>=0&&!game().winner&&!game().board[hover]&&!computer()){play(hover,seconds());reply();}
  return 0;
 case WM_COMMAND:action(LOWORD(w)-100);return 0;
 case WM_KEYDOWN:
  if(w=='N')action(24);if(w=='Z')action(22);if(w=='Y')action(23);if(w=='H')action(21);if(w==VK_TAB)action(20);return 0;
 case WM_TIMER:if(!game().winner){RECT r{LONG(ox+780*scale),LONG(oy+352*scale),LONG(ox+1120*scale),LONG(oy+429*scale)};InvalidateRect(h,&r,FALSE);}return 0;
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }}catch(...){thinking=false;MessageBoxW(h,L"棋局、文件或算杀校验失败，已停止本次操作。",L"天元棋室",MB_ICONERROR);}
 return DefWindowProcW(h,msg,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int show){
 SetProcessDPIAware();GdiplusStartupInput input;ULONG_PTR token;
 if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 1;
 try{
  book.open();tactics::init();
  if(wcsstr(args,L"--preview")){
   State s;s.play(112);
   for(int i=0;i<10&&!s.winner;i++)s.play(s.ply()%2?s.whiteChoice(rng):s.expected);
   trail.back()=s;analyze();
   Bitmap image(WIDTH,HEIGHT);{Graphics g(&image);Painter{g}.draw();}
   CLSID cls;CLSIDFromString(L"{557cf406-1a04-11d3-9a73-0000f81ef32e}",&cls);
   return image.Save(L"preview.png",&cls,nullptr)==Ok?0:3;
  }
  WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=proc;wc.lpszClassName=L"Tianyuan33";
  wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIcon(nullptr,IDI_APPLICATION);RegisterClassW(&wc);
  float k=min(1.2f,min((GetSystemMetrics(SM_CXSCREEN)-70)/float(WIDTH),(GetSystemMetrics(SM_CYSCREEN)-140)/float(HEIGHT)));
  RECT area{0,0,LONG(WIDTH*k),LONG(HEIGHT*k)};AdjustWindowRect(&area,WS_OVERLAPPEDWINDOW,TRUE);
  window=CreateWindowW(wc.lpszClassName,L"天元棋室   ·   Gomoku 33",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,area.right-area.left,area.bottom-area.top,nullptr,menuBar(),instance,nullptr);
  require(window);resetGame();
  if(wcsstr(args,L"--smoke")){
   require(game().ply()==1);
   scale=1;ox=oy=0;SendMessageW(window,WM_LBUTTONDOWN,0,MAKELPARAM(X,Y));
   require(game().ply()==3&&game().moves[1].at==0);
   action(22);require(game().ply()==1);action(23);require(game().ply()==3);
   action(21);action(20);require(overlay&&labels==1);
   while(!game().winner){int w=game().whiteChoice(rng);require(hints[w].cap>0);play(w,0.1);reply();}
   require(game().winner==1&&game().ply()<=33);
   action(2);require(!game().ply());play(111,0);require(!game().in);
   action(22);require(game().in);action(23);require(!game().in);
   DestroyWindow(window);return 0;
  }
  ShowWindow(window,show);SetTimer(window,1,250,nullptr);
  MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 }catch(...){if(wcsstr(args,L"--smoke"))return 9;MessageBoxW(nullptr,L"请从项目根目录运行 Play.bat 并检查棋谱。",L"天元棋室",MB_ICONERROR);return 2;}
 GdiplusShutdown(token);return 0;
}
