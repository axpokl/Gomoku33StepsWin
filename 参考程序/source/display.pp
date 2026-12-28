(**********************************************************************
    This file is part of ax_pokl run time library
    Copyright (c) 2014 by ax_pokl

    This unit is similar as unit Graph in Free Pascal run time library

    See the file COPYING.FPC, included in this distribution,
    for details about the copyright.
    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

    这个文件是ax_pokl运行时库的一部分
    版权所有（c）2014年ax_pokl

    本Display单元库类似于Free Pascal中的单元库Graph

    版权信息请参考COPYING.FPC。
 **********************************************************************
    说明概要
    更新时间：2014-04-29 21:47:42
    可以使用{$APPTYPE GUI}关闭控制台
    请勿使用readln();等语句以免窗口没有响应
    本单元库为简化和优化Graph单元库而写
    通过直接调用Win32 GDI方式执行函数，速度略有所提升
    支持任意大小窗口，24位RGB真彩色
    支持字符串文本屏幕输出；允许更改字体大小，颜色，粗细
    支持简单数学绘图，如：画点，画线，画矩形，画椭圆等
    支持键盘，鼠标事件的获取和发送
    支持BMP位图读入，快速复制屏幕和位图
    支持各种类型音频文件播放，可同时播放多个音频文件
 **********************************************************************
    窗口函数
    CreateWin();           显示窗口
    CloseWin();            关闭窗口
    GetWidth();            获取窗口宽度
    GetHeight();           获取窗口高度
    GetSize();             获取窗口大小
    GetScrWidth();         获取屏幕宽度
    GetScrHeight();        获取屏幕高度
    GetScrSize();          获取屏幕大小
    GetBorderTitle();      获取边标题框高度
    GetBorderWidth();      获取边框宽度
    GetBorderHeight();     获取边框高度
    GetBorderSize();       获取边框大小
    GetWinPosX();          获取窗口横坐标
    GetWinPosY();          获取窗口纵坐标
    GetHwnd();             获取窗口句柄（调试用）
    GetScr();              获取屏幕句柄（调试用）
    颜色函数
    GetBGColor();          获取背景颜色
    SetFGColor();          设置前景颜色
    GetBGColor();          获取背景颜色
    SetFGColor();          设置前景颜色
    字体函数
    SetFontWidth();        设置字体宽度
    SetFontHeight();       设置字体长度
    SetFontSize();         设置字体大小
    SetFontWeight();       设置字体字重（粗体）
    SetFontLtalic();       设置字体斜体
    SetFontUnderLine();    设置字体下划线
    SetFontStrikeOut();    设置字体删除线
    SetFontCharSet();      设置字体字符集
    SetFontName();         设置字体名称
    文字输出函数
    DrawText();            输出文本活动宽度
    DrawTextln();          输出文本行活动宽度
    DrawTextw();           输出文本固定宽度
    DrawTextlnw();         输出文本行固定宽度
    绘图函数
    GetPixel();            获取像素点
    SetPixel();            设置像素点
    Line();                画线（坐标）
    LineTo();              画线（向量）
    Bar();                 画矩形（坐标）
    BarTo();               画矩形（向量）
    Ellipse();             画椭圆（画饼图）
    Circle();              画圆（画圆饼）
    位图函数
    LoadBMP();             从文件获取位图（请先释放位图）
    CopyBMP();             从位图复制位图（坐标）
    CopyBMPTo();           从位图复制位图（向量）
    GetBMP();              从屏幕截取位图（坐标）
    GetBMPTo();            从屏幕截取位图（向量）
    DrawBMP();             画位图到屏幕（支持背景透明）
    ReleaseBMP();          释放位图
    GetScrBMP();           获取屏幕位图（调试用）
    鼠标键盘信息函数
    PreesKey();            按下键盘按键
    DownKey();             按住键盘按键
    UpKey();               弹起键盘按键
    PreesMouse();          按下鼠标按键
    DownMouse();           按住鼠标按键
    UpMouse();             弹起鼠标按键
    WheelMouse();          滚动鼠标滚轮
    MoveMouse();           移动鼠标相对
    MoveMouseAbs();        移动鼠标绝对
    MoveMouseWin();        移动鼠标窗口
    MoveMousePos();        移动鼠标绘图
    SendMsg();             发送信息
    NextMsg();             下条信息
    IsMsg();               判断信息
    GetMsg();              获取信息
    WaitMsg();             等待信息
    IsKey();               判断键盘按键
    GetKey();              获取键盘按键
    WaitKey();             等待键盘按键
    IsMouse();             判断鼠标按键
    GetMouse();            获取鼠标按键
    WaitMouse();           等待鼠标按键
    IsMouseLeft();         获取鼠标左键按键
    WaitMouseLeft();       等待鼠标左键按键
    IsMouseMiddle();       判断鼠标中键按键
    WaitMouseMiddle();     等待鼠标中键按键
    IsMouseRight();        判断鼠标右键按键
    WaitMouseRight();      等待鼠标右键按键
    IsMouseWheel();        判断鼠标滚轮按键
    WaitMouseWheel();      等待鼠标滚轮按键
    IsMouseMove();         判断鼠标移动
    GetMouseMove();        获取鼠标移动位置
    WaitMouseMove();       等待鼠标移动位置
    GetMouseAbs();         获取鼠标绝对位置
    GetMouseWin();         获取鼠标窗口位置
    GetMousePos();         获取鼠标绘图位置
    时间及控制函数
    NewThread();           新线程
    GetTime();             窗口建立时间
    Delay();               等待时间
    Sound();               扬声器发音
    SoundDelay();          扬声器发音并等待
    音频函数
    LoadAudio();           从文件获取音频
    PlayAudio();           播放音频
    PlayAudioRepeat();     重复播放音频
    PlayMusic();           播放音乐
    PlayMusicRepeat();     重复播放音乐
    PlaySound();           播放声效
    PlaySoundRepeat();     重复播放声效
    StopAudio();           停止播放音频
    GetAudioVolume();      获取音频音量
    SetAudioVolume();      设置音频音量
 **********************************************************************
    参数  说明       类型           说明
    w     宽度       integer        不建议使用负数
    h     高度       integer        不建议使用负数
    c     颜色       longword       4字节AGBR（透明+蓝绿红）
    cbg   背景颜色   longword       画刷颜色
    cfg   前景颜色   longword       画笔颜色
    x     横坐标     integer        不建议使用负数
    y     纵坐标     integer        不建议使用负数
    pos   位置       longword       x*$10000+y
    wx    对象宽度   integer        不建议使用负数
    hy    对象高度   integer        不建议使用负数
    x1    左坐标     integer        不建议使用负数
    y1    上坐标     integer        不建议使用负数
    x2    右坐标     integer        不建议使用负数
    y2    下坐标     integer        不建议使用负数
    r     半径       integer        不建议使用负数
    rx    横半径     integer        不建议使用负数
    ry    纵半径     integer        不建议使用负数
    sa    起始弧度   real|integer   real=integer/2/pi
    ea    终结弧度   real|integer   real=integer/2/pi
    s     字符串     string         pchar=@s[1]
    k     键盘按键   byte           详见Windows单元库及key.inc
    m     鼠标按键   byte           详见Windows单元库及key.inc
    t     时间       longword|real  longword=real*1000
    hz    频率       longword       不能使用负数
    b     位图       pbitmap        详见type
    a     音频       paudio         详见type
    v     音量       byte           0到100
 **********************************************************************)

unit Display;

interface // 接口

uses Windows;

// Const 常量

const PI=3.1415926535897932384626433832795028841971694;
{$I color.inc}
{$I key.inc}
const BUFFSIZE=4096;           //缓冲区大小
const DELAYTIMEKEY=20;         //默认按键时长
      DELAYTIMEDEFAULT=1000;   //默认等待时长
      DELAYTIMEMIN=1;          //默认最短等待时长
const FONTWIDTHDEFAULT=10;     //默认字体宽度
      FONTHEIGHTDEFAULT=20;    //默认字体高度
const MAXSOUNDNUM=1024;        //最大声音数量
      MAXAUDIONUM=16;          //最大音频数量
const MINHZ=100;               //最小频率
      MAXHZ=15000;             //最大频率
const _mdn:array[0..2] of longword=   //鼠标按下常量
      (MOUSEEVENTF_LEFTDOWN,MOUSEEVENTF_RIGHTDOWN,MOUSEEVENTF_MIDDLEDOWN);
const _mup:array[0..2] of longword=   //鼠标弹起常量
      (MOUSEEVENTF_LEFTUP,MOUSEEVENTF_RIGHTUP,MOUSEEVENTF_MIDDLEUP);

// Type 数据类型

type bitmap=              //位图类型
       record
       Handle:hbitmap;    //位图句柄
       DC:hdc;            //位图屏幕
       Width:longword;    //位图宽度
       Height:longword;   //位图长度
       Color:longword;    //位图背景颜色
       FileName:string;   //位图文件名
       end;
type pbitmap=^bitmap;     //位图指针
type audio=               //音频类型
       record
       ID:longint;        //音频句柄
       Volume:byte;       //音频音量
       FileName:string;   //音频文件名
       end;
type paudio=^audio;       //音频指针

// Internal Variable 内部变量

var _hw:hWnd;               //窗口句柄
    _dc:hDC;                //屏幕句柄

var _w,_h,_x,_y:integer;    //窗口高度宽度坐标
    _cbg,_cfg:longword;     //背景前景颜色

var _wc:wndClass;           //窗口注册结构
    _ms:msg;                //消息
    _main:bitmap;           //屏幕位图结构
    _pmain:pbitmap;         //屏幕位图指针
    _b:pbitmap;             //临时位图指针

var _pe:hPen;               //画笔
    _br:hBrush;             //画刷

var _tid:longword;         //线程句柄

var _fx,_fy:integer;        //文字输出位置
    _fw,_fh,_fwg:integer;   //字体长宽粗细
    _flt,_fud,              //字体斜体下划线
    _fsk,_fcs:longword;     //字体删除线字符集
    _ffn:string;             //字体名称
    _fn:hFont;              //字体结构
    _strz:size;             //字符串大小

var _hz:longword;           //临时频率变量
    _t:longword;            //临时时间变量
    _tbegin:longword;       //窗口建立时间

var _sn:longword;           //最大声音句柄
    _sp:byte;               //当前声音下标
    _shz:array[0..MAXSOUNDNUM-1]of longword;  //当前播放声音频率数组
    _st:array[0..MAXSOUNDNUM-1]of longword;   //当前播放声音时间数组

var _pli:shortint;          //当前音频数组下标
    _an:longword;           //最大音频句柄
    _ap:shortint;           //当前音频下标
    _v:byte;                //全局音量
    _al:array[0..MAXAUDIONUM]of longword;  //当前播放音频句柄数组
    _aa:array[0..MAXAUDIONUM]of string;    //当前播放音频文件名数组
    _av:array[0..MAXAUDIONUM]of byte;      //当前播放音频音量数组

// Functions Interface 函数接口

function i2s(i:longint):string;inline;
function i2s(i:longword):string;inline;
function s2pc(s:string):pchar;inline;

procedure CreateWin(w,h:integer;cfg,cbg:longword);
procedure CreateWin(w,h:integer;c:longword);
procedure CreateWin(w,h:integer);
procedure CreateWin();
procedure CloseWin();
procedure SetTitle(s:string);
function GetWidth():integer;
function GetHeight():integer;
function GetScrWidth():integer;
function GetScrHeight():integer;
function GetScrSize():longword;
function GetBorderTitle():integer;
function GetBorderWidth():integer;
function GetBorderHeight():integer;
function GetBorderSize():longword;
function GetWinPosX():integer;
function GetWinPosY():integer;
function GetHwnd():longword;
function GetScr():longword;

function GetBGColor():longword;
procedure SetBGColor(c:longword);
function GetFGColor():longword;
procedure SetFGColor(c:longword);

procedure SetFontWidth(w:integer);
procedure SetFontHeight(h:integer);
procedure SetFontSize(w,h:integer);
procedure SetFontWeight(wg:integer);
procedure SetFontLtalic(lt:longword);
procedure SetFontUnderLine(ud:longword);
procedure SetFontStrikeOut(sk:longword);
procedure SetFontCharSet(cs:longword);
procedure SetFontName(s:string);
procedure GetStringSize(s:string);
function GetStringWidth(s:string):longword;
function GetStringHeight(s:string):longword;

procedure DrawTextXY(s:string;x,y:integer;cfg,cbg:longword);
procedure DrawTextXY(s:string;x,y:integer;c:longword);
procedure DrawTextXY(s:string;x,y:integer);
procedure DrawText(s:string;cfg,cbg:longword);
procedure DrawText(s:string;c:longword);
procedure DrawText(s:string);
procedure DrawTextlnXY(s:string;x,y:integer;cfg,cbg:longword);
procedure DrawTextlnXY(s:string;x,y:integer;c:longword);
procedure DrawTextlnXY(s:string;x,y:integer);
procedure DrawTextln(s:string;cfg,cbg:longword);
procedure DrawTextln(s:string;c:longword);
procedure DrawTextln(s:string);
procedure DrawTextln();
procedure DrawTextXYw(s:string;x,y:integer;cfg,cbg:longword);
procedure DrawTextXYw(s:string;x,y:integer;c:longword);
procedure DrawTextXYw(s:string;x,y:integer);
procedure DrawTextw(s:string;cfg,cbg:longword);
procedure DrawTextw(s:string;c:longword);
procedure DrawTextw(s:string);
procedure DrawTextlnXYw(s:string;x,y:integer;cfg,cbg:longword);
procedure DrawTextlnXYw(s:string;x,y:integer;c:longword);
procedure DrawTextlnXYw(s:string;x,y:integer);
procedure DrawTextlnw(s:string;cfg,cbg:longword);
procedure DrawTextlnw(s:string;c:longword);
procedure DrawTextlnw(s:string);

function GetPixel(x,y:integer):longword;
procedure SetPixel(x,y:integer;c:longword);
procedure SetPixel(x,y:integer);
procedure Line(x1,y1,x2,y2:integer;c:longword);
procedure Line(x1,y1,x2,y2:integer);
procedure LineTo(x,y,w,h:integer;c:longword);
procedure LineTo(x,y,w,h:integer);
procedure Bar(x1,y1,x2,y2:integer;cfg,cbg:longword);
procedure Bar(x1,y1,x2,y2:integer;c:longword);
procedure Bar(x1,y1,x2,y2:integer);
procedure BarTo(x,y,w,h:integer;cfg,cbg:longword);
procedure BarTo(x,y,w,h:integer;c:longword);
procedure BarTo(x,y,w,h:integer);
procedure Ellipse(x,y,rx,ry:integer;sa,ea:real;cfg,cbg:longword);
procedure Ellipse(x,y,rx,ry:integer;sa,ea:real;c:longword);
procedure Ellipse(x,y,rx,ry:integer;sa,ea:real);
procedure Ellipse(x,y,rx,ry:integer;sa,ea:integer;cfg,cbg:longword);
procedure Ellipse(x,y,rx,ry:integer;sa,ea:integer;c:longword);
procedure Ellipse(x,y,rx,ry:integer;sa,ea:integer);
procedure Ellipse(x,y,rx,ry:integer;cfg,cbg:longword);
procedure Ellipse(x,y,rx,ry:integer;c:longword);
procedure Ellipse(x,y,rx,ry:integer);
procedure Circle(x,y,r:integer;sa,ea:real;cfg,cbg:longword);
procedure Circle(x,y,r:integer;sa,ea:real;c:longword);
procedure Circle(x,y,r:integer;sa,ea:real);
procedure Circle(x,y,r:integer;sa,ea:integer;cfg,cbg:longword);
procedure Circle(x,y,r:integer;sa,ea:integer;c:longword);
procedure Circle(x,y,r:integer;sa,ea:integer);
procedure Circle(x,y,r:integer;cfg,cbg:longword);
procedure Circle(x,y,r:integer;c:longword);
procedure Circle(x,y,r:integer);

function LoadBMP(s:string;c:longword):pbitmap;
function LoadBMP(s:string):pbitmap;
function CopyBMP(b:pbitmap;x1,y1,x2,y2,w,h:integer;c:longword):pbitmap;
function CopyBMP(b:pbitmap;x1,y1,x2,y2,w,h:integer):pbitmap;
function CopyBMP(b:pbitmap;x1,y1,x2,y2:integer;c:longword):pbitmap;
function CopyBMP(b:pbitmap;x1,y1,x2,y2:integer):pbitmap;
function CopyBMPTo(b:pbitmap;x,y,wx,hy,w,h:integer;c:longword):pbitmap;
function CopyBMPTo(b:pbitmap;x,y,wx,hy,w,h:integer):pbitmap;
function CopyBMPTo(b:pbitmap;x,y,wx,hy:integer;c:longword):pbitmap;
function CopyBMPTo(b:pbitmap;x,y,wx,hy:integer):pbitmap;
function CopyBMP(b:pbitmap;w,h:integer;c:longword):pbitmap;
function CopyBMP(b:pbitmap;w,h:integer):pbitmap;
function CopyBMP(b:pbitmap;c:longword):pbitmap;
function CopyBMP(b:pbitmap):pbitmap;
function GetBMP(x1,y1,x2,y2,w,h:integer;c:longword):pbitmap;
function GetBMP(x1,y1,x2,y2,w,h:integer):pbitmap;
function GetBMP(x1,y1,x2,y2:integer;c:longword):pbitmap;
function GetBMP(x1,y1,x2,y2:integer):pbitmap;
function GetBMPTo(x,y,wx,hy,w,h:integer;c:longword):pbitmap;
function GetBMPTo(x,y,wx,hy,w,h:integer):pbitmap;
function GetBMPTo(x,y,wx,hy:integer;c:longword):pbitmap;
function GetBMPTo(x,y,wx,hy:integer):pbitmap;
function GetBMP(w,h:integer;c:longword):pbitmap;
function GetBMP(w,h:integer):pbitmap;
function GetBMP(c:longword):pbitmap;
function GetBMP():pbitmap;
procedure DrawBMP(b:pbitmap;x,y,w,h:integer;c:longword);
procedure DrawBMP(b:pbitmap;x,y,w,h:integer);
procedure DrawBMP(b:pbitmap;x,y:integer;c:longword);
procedure DrawBMP(b:pbitmap;x,y:integer);
procedure DrawBMP(b:pbitmap;c:longword);
procedure DrawBMP(b:pbitmap);
procedure DrawBMP(s:string;x,y,w,h:integer;c:longword);
procedure DrawBMP(s:string;x,y,w,h:integer);
procedure DrawBMP(s:string;x,y:integer;c:longword);
procedure DrawBMP(s:string;x,y:integer);
procedure DrawBMP(s:string;c:longword);
procedure DrawBMP(s:string);
procedure ReleaseBMP(b:pbitmap);
function GetScrBMP():pbitmap;

procedure PressKey(k:byte;t:longword);
procedure PressKey(k:byte;t:real);
procedure PressKey(k:byte);
procedure DownKey(k:byte);
procedure UpKey(k:byte);
procedure PressMouse(m:byte;t:longword);
procedure PressMouse(m:byte;t:real);
procedure PressMouse(m:byte);
procedure DownMouse(m:byte);
procedure UpMouse(m:byte);
procedure WheelMouse(wl:integer);
procedure MoveMouse(x,y:integer);
procedure MoveMouseAbs(x,y:integer);
procedure MoveMouseWin(x,y:integer);
procedure MoveMousePos(x,y:integer);
procedure MoveMouse(pos:longword);
procedure MoveMouseAbs(pos:longword);
procedure MoveMouseWin(pos:longword);
procedure MoveMousePos(pos:longword);
procedure SendMsg();
function NextMsg():boolean;
function IsMsg(uM:array of longword):boolean;
function GetMsg(uM:array of longword):qword;
function WaitMsg(uM:array of longword):qword;
function IsMsg(uM:longword):boolean;
function GetMsg(uM:longword):qword;
function WaitMsg(uM:longword):qword;
function IsKey():boolean;
function GetKey():longword;
function WaitKey():longword;
function IsKey(k:longword):boolean;
procedure WaitKey(k:longword);
function IsMouse():boolean;
function GetMouse():longword;
function WaitMouse():longword;
function IsMouse(m:longword):boolean;
procedure WaitMouse(m:longword);
function IsMouseLeft():boolean;
procedure WaitMouseLeft();
function IsMouseMiddle():boolean;
procedure WaitMouseMiddle();
function IsMouseRight():boolean;
procedure WaitMouseRight();
function IsMouseWheel():boolean;
procedure WaitMouseWheel();
function IsMouseMove():boolean;
function GetMouseMove():longword;
function WaitMouseMove():longword;
function GetMouseAbsX():integer;
function GetMouseWinX():integer;
function GetMousePosX():integer;
function GetMouseAbsY():integer;
function GetMouseWinY():integer;
function GetMousePosY():integer;

function NewThread(th:pointer):longword;
function GetTime():longword;
procedure Delay(t:longword);
procedure Delay(t:real);
procedure Delay();
procedure Sound(hz:longword;t:longword);
procedure Sound(hz:longword;t:real);
procedure Sound(hz:longword);
procedure SoundDelay(hz:longword;t:longword);
procedure SoundDelay(hz:longword;t:real);
procedure SoundDelay(hz:longword);

function LoadAudio(s:string):paudio;
procedure PlayAudio(a:paudio;s:string);
procedure PlayAudio(a:paudio);
procedure PlayAudioRepeat(a:paudio);
procedure PlayMusic(a:paudio;s:string);
procedure PlayMusic(a:paudio);
procedure PlayMusicRepeat(a:paudio);
procedure PlaySound(a:paudio;s:string);
procedure PlaySound(a:paudio);
procedure PlaySoundRepeat(a:paudio);
procedure PlayAudio(sa:string;s:string);
procedure PlayAudio(sa:string);
procedure PlayAudioRepeat(sa:string);
procedure PlayMusic(sa:string;s:string);
procedure PlayMusic(sa:string);
procedure PlayMusicRepeat(sa:string);
procedure PlaySound(sa:string;s:string);
procedure PlaySound(sa:string);
procedure PlaySoundRepeat(sa:string);
procedure StopAudio(a:paudio);
procedure StopAudio(sa:string);
function GetVolume():byte;
procedure SetVolume(v:byte);
function GetAudioVolume(a:paudio):byte;
function GetAudioVolume(i:byte):byte;
procedure SetAudioVolume(a:paudio;v:byte);
procedure SetAudioVolume(s:string;v:byte);
procedure SetAudioVolume(i:byte;v:byte);

implementation // 实现

// External Function 外部函数（Windows API）

function mciSendString(
lpszCommand:LPCTSTR;
lpszReturnString:LPTSTR;
cchReturn:LONGWORD;
hwndCallback:HANDLE)
:DWORD;cdecl;
external 'winmm.dll'
name 'mciSendStringA';

function timeGetTime()
:longword;cdecl;
external 'winmm.dll';

function TransparentBlt(
hdcd:HDC;xd,yd,wd,hd:longint;
hdcs:HDC;xs,ys,ws,hs:longint;
c:longword):DWORD;cdecl;
external 'Msimg32.dll';

// Inline Function 内联函数

function arcsin(x:real):real;inline;
begin arcsin:=2*arctan(x/(1+sqrt(1-x*x)));end;
function arccos(x:real):real;inline;
begin arccos:=pi/2-arcsin(x);end;
function max(x,y:integer):integer;inline;
begin if x>y then max:=x else max:=y;end;
function min(x,y:integer):integer;inline;
begin if x<y then min:=x else min:=y;end;
function i2s(i:longint):string;inline;
begin str(i,i2s);end;
function i2s(i:longword):string;inline;
begin str(i,i2s);end;
function s2pc(s:string):pchar;inline;
begin s:=s+#0;s2pc:=@s[1];end;

// Internal Function 内部函数

procedure SendString(s:string);
begin
mciSendString(s2pc(s),nil,0,0);
end;

procedure SoundThread();
begin
repeat
if _st[(_sn+1) mod MAXSOUNDNUM]<>0 then
begin _sn:=(_sn+1) mod MAXSOUNDNUM;SoundDelay(_shz[_sn],_st[_sn]);end;
Delay(DELAYTIMEMIN);
until false;
end;

function WndProc(hW:HWnd;uM:Uint;wP:WParam;lP:LParam):LResult;stdcall;
var ps:PAINTSTRUCT;
begin
WndProc:=0;
case uM of
WM_CREATE:
begin
NewThread(@SoundThread);
SetFontSize(FONTWIDTHDEFAULT,FONTHEIGHTDEFAULT);
_tbegin:=GetTime();
_v:=100;
end;
WM_PAINT:begin BeginPaint(_hw, &ps);EndPaint(_hw, &ps);end;
//WM_KEYDOWN:if wP=K_ESCAPE then halt();
WM_SIZE:begin _w:=lP mod $10000;_h:=lP div $10000;end;
WM_CLOSE:halt();
//WM_DESTROY:halt();
else WndProc:=DefWindowProc(hW,uM,wP,lP);
end;
end;

function WinRegister():ATOM;
begin
with _wc do
begin
style:=CS_HREDRAW or CS_VREDRAW;
lpfnWndProc:=@WndProc;
cbClsExtra:=0;
cbWndExtra:=0;
hInstance:=MainInstance;
hIcon:=LoadIcon(MainInstance,IDI_APPLICATION);
hCursor:=LoadCursor(MainInstance,IDC_ARROW);
hbrBackground:=GetStockObject(WHITE_BRUSH);
lpszMenuName:=nil;
lpszClassName:='CreateWin';
end;
WinRegister:=RegisterClass(_wc);
end;

function WinCreate():HWND;
begin
_w:=_w+GetBorderWidth()*2;
_h:=_h+GetBorderHeight()*2+GetBorderTitle();
_hw:=CreateWindow(
'CreateWin','Display unit default title',
WS_SYSMENU or WS_SIZEBOX,
_x,_y,_w,_h,
0,0,MainInstance,nil);
if _hw<>0 then
begin ShowWindow(_hw,SW_SHOW);UpdateWindow(_hw);end;
WinCreate:=_hw;
end;

procedure WinInit();
begin
WinRegister;
WinCreate;
_dc:=GetDC(_hw);
_main.Handle:=_hw;
_main.DC:=_dc;
_main.Width:=_w;
_main.Height:=_h;
_pmain:=@_main;
end;

// Unit Function 单元库函数

procedure CreateWin(w,h:integer;cfg,cbg:longword);
begin
_w:=w;
_h:=h;
_x:=(GetScrWidth()-_w) div 2;
_y:=(GetScrHeight()-_h) div 2;
_cbg:=cbg;
_cfg:=cfg;
WinInit();
SetBkMode(_dc,TRANSPARENT);
Bar(0,0,w,h,cfg,cbg);
end;
procedure CreateWin(w,h:integer;c:longword);
begin CreateWin(w,h,$FFFFFF,c);end;
procedure CreateWin(w,h:integer);
begin CreateWin(w,h,0);end;
procedure CreateWin();
begin CreateWin(GetScrWidth() div 2,GetScrHeight() div 2);end;
procedure CloseWin();
begin ReleaseBMP(_pmain);DestroyWindow(_hw);end;
procedure SetTitle(s:string);
begin SetWindowText(_hw,s2pc(s));end;
function GetWidth():integer;
begin GetWidth:=_w;end;
function GetHeight():integer;
begin GetHeight:=_h;end;
function GetScrWidth():integer;
begin GetScrWidth:=GetSystemMetrics(SM_CXSCREEN);end;
function GetScrHeight():integer;
begin GetScrHeight:=GetSystemMetrics(SM_CYSCREEN);end;
function GetScrSize():longword;
begin GetScrSize:=GetScrWidth()*$10000+GetScrHeight();end;
function GetBorderTitle():integer;
begin GetBorderTitle:=GetSystemMetrics(SM_CYCAPTION);end;
function GetBorderWidth():integer;
begin GetBorderWidth:=GetSystemMetrics(SM_CXFRAME);end;
function GetBorderHeight():integer;
begin GetBorderHeight:=GetSystemMetrics(SM_CYFRAME);end;
function GetBorderSize():longword;
begin GetBorderSize:=GetBorderWidth()*$10000+GetBorderHeight();end;
function GetWinPosX():integer;var rt:RECT;
begin GetWindowRect(_hw,rt);GetWinPosX:=rt.Left;end;
function GetWinPosY():integer;var rt:RECT;
begin GetWindowRect(_hw,rt);GetWinPosY:=rt.Top;end;
function GetHwnd():longword;
begin GetHwnd:=_hw;end;
function GetScr():longword;
begin GetScr:=_dc;end;

function GetBGColor():longword;
begin GetBGColor:=_cbg;end;
procedure SetBGColor(c:longword);
begin _cbg:=c;end;
function GetFGColor():longword;
begin GetFGColor:=_cfg;end;
procedure SetFGColor(c:longword);
begin _cfg:=c;end;
procedure SetPenColor(c:longword);
begin
DeleteObject(_pe);
if c=TRANSPARENT then _pe:=GetStockObject(NULL_PEN)
else _pe:=CreatePen(PS_SOLID,1,c);
SelectObject(_dc,_pe);
end;
procedure SetBrushColor(c:longword);
begin
DeleteObject(_br);
if c=TRANSPARENT then _br:=GetStockObject(NULL_BRUSH)
else _br:=CreateSolidBrush(c);
SelectObject(_dc,_br);
end;

procedure SetFont();
begin
DeleteObject(_fn);
_fn:=CreateFont(
_fh,_fw,0,0,_fwg,
_flt,_fud,_fsk,_fcs,
OUT_DEFAULT_PRECIS,
ClIP_DEFAULT_PRECIS,
DEFAULT_QUALITY,
FF_DONTCARE,
s2pc(_ffn));
SelectObject(_dc,_fn);
end;
procedure SetFontWidth(w:integer);
begin _fw:=w;SetFont();end;
procedure SetFontHeight(h:integer);
begin _fh:=h;SetFont();end;
procedure SetFontSize(w,h:integer);
begin _fh:=h;_fw:=w;SetFont();end;
procedure SetFontWeight(wg:integer);
begin _fwg:=wg;SetFont();end;
procedure SetFontLtalic(lt:longword);
begin _flt:=lt;SetFont();end;
procedure SetFontUnderLine(ud:longword);
begin _fud:=ud;SetFont();end;
procedure SetFontStrikeOut(sk:longword);
begin _fsk:=sk;SetFont();end;
procedure SetFontCharSet(cs:longword);
begin _fcs:=cs;SetFont();end;
procedure SetFontName(s:string);
begin _ffn:=s;SetFont();end;
procedure GetStringSize(s:string);
begin GetTextExtentPoint(_dc,s2pc(s),length(s),_strz);end;
function GetStringWidth(s:string):longword;
begin GetStringSize(s);GetStringWidth:=_strz.cx;end;
function GetStringHeight(s:string):longword;
begin GetStringSize(s);GetStringHeight:=_strz.cy;end;

procedure DrawTextXY(s:string;x,y:integer;cfg,cbg:longword);
begin SetBkColor(_dc,cbg);SetBkMode(_dc,OPAQUE);DrawTextXY(s,x,y,cfg);SetBkMode(_dc,TRANSPARENT);end;
procedure DrawTextXY(s:string;x,y:integer;c:longword);
begin
SetTextColor(_dc,c);
TextOut(_dc,x,y,s2pc(s),length(s));
_fx:=x+GetStringWidth(s);
end;
procedure DrawTextXY(s:string;x,y:integer);
begin DrawTextXY(s,x,y,_cfg);end;
procedure DrawText(s:string;cfg,cbg:longword);
begin DrawTextXY(s,_fx,_fy,cfg,cbg);end;
procedure DrawText(s:string;c:longword);
begin DrawTextXY(s,_fx,_fy,c);end;
procedure DrawText(s:string);
begin DrawTextXY(s,_fx,_fy);end;
procedure DrawTextlnXY(s:string;x,y:integer;cfg,cbg:longword);
begin DrawTextXY(s,x,y,cfg,cbg);_fx:=0;_fy:=y+GetStringHeight(s);end;
procedure DrawTextlnXY(s:string;x,y:integer;c:longword);
begin DrawTextXY(s,x,y,c);_fx:=0;_fy:=y+_fh;end;
procedure DrawTextlnXY(s:string;x,y:integer);
begin DrawTextlnXY(s,x,y,_cfg);end;
procedure DrawTextln(s:string;cfg,cbg:longword);
begin DrawTextlnXY(s,_fx,_fy,cfg,cbg);end;
procedure DrawTextln(s:string;c:longword);
begin DrawTextlnXY(s,_fx,_fy,c);end;
procedure DrawTextln(s:string);
begin DrawTextlnXY(s,_fx,_fy);end;
procedure DrawTextln();
begin DrawTextln('');end;
procedure DrawTextXYw(s:string;x,y:integer;cfg,cbg:longword);
begin
SetBkColor(_dc,cbg);SetBkMode(_dc,OPAQUE);
DrawTextXYw(s,x,y,cfg);SetBkMode(_dc,TRANSPARENT);
end;
procedure DrawTextXYw(s:string;x,y:integer;c:longword);
var fi:byte;
begin
SetTextColor(_dc,c);
_fx:=x;
for fi:=1 to length(s) do
begin TextOut(_dc,_fx,y,@s[fi],1);_fx:=_fx+GetStringWidth(s[fi]);end;
end;
procedure DrawTextXYw(s:string;x,y:integer);
begin DrawTextXYw(s,x,y,_cfg);end;
procedure DrawTextw(s:string;cfg,cbg:longword);
begin DrawTextXYw(s,_fx,_fy,cfg,cbg);end;
procedure DrawTextw(s:string;c:longword);
begin DrawTextXYw(s,_fx,_fy,c);end;
procedure DrawTextw(s:string);
begin DrawTextXYw(s,_fx,_fy);end;
procedure DrawTextlnXYw(s:string;x,y:integer;cfg,cbg:longword);
begin DrawTextXYw(s,x,y,cfg,cbg);_fx:=0;_fy:=y+GetStringHeight(s);end;
procedure DrawTextlnXYw(s:string;x,y:integer;c:longword);
begin DrawTextXYw(s,x,y,c);_fx:=0;_fy:=y+_fh;end;
procedure DrawTextlnXYw(s:string;x,y:integer);
begin DrawTextlnXYw(s,x,y,_cfg);end;
procedure DrawTextlnw(s:string;cfg,cbg:longword);
begin DrawTextlnXYw(s,_fx,_fy,cfg,cbg);end;
procedure DrawTextlnw(s:string;c:longword);
begin DrawTextlnXYw(s,_fx,_fy,c);end;
procedure DrawTextlnw(s:string);
begin DrawTextlnXYw(s,_fx,_fy);end;

function GetPixel(x,y:integer):longword;
begin GetPixel:=Windows.GetPixel(_dc,x,y);end;
procedure SetPixel(x,y:integer;c:longword);
begin Windows.SetPixel(_dc,x,y,c);end;
procedure SetPixel(x,y:integer);
begin SetPixel(x,y,_cfg);end;
procedure Line(x1,y1,x2,y2:integer;c:longword);
begin
SetPenColor(c);
Windows.MoveToEx(_dc,x1,y1,nil);
Windows.LineTo(_dc,x2,y2);
end;
procedure Line(x1,y1,x2,y2:integer);
begin Line(x1,y1,x2,y2,_cfg);end;
procedure LineTo(x,y,w,h:integer;c:longword);
begin Line(x,y,x+w,y+h,c);end;
procedure LineTo(x,y,w,h:integer);
begin Line(x,y,x+w,y+h);end;
procedure Bar(x1,y1,x2,y2:integer;cfg,cbg:longword);
var lpRect:RECT;
begin
lpRect.left:=x1;
lpRect.top:=y1;
lpRect.right:=x2;
lpRect.bottom:=y2;
SetBrushColor(cbg);
Windows.FillRect(_dc,lpRect,_br);
Bar(x1,y1,x2,y2,cfg);
end;
procedure Bar(x1,y1,x2,y2:integer;c:longword);
begin
Line(x1,y1,x1,y2,c);
Line(x1,y2,x2,y2,c);
Line(x2,y2,x2,y1,c);
Line(x2,y1,x1,y1,c);
end;
procedure Bar(x1,y1,x2,y2:integer);
begin Bar(x1,y1,x2,y2,_cfg);end;
procedure BarTo(x,y,w,h:integer;cfg,cbg:longword);
begin Bar(x,y,x+w,y+h,cfg,cbg);end;
procedure BarTo(x,y,w,h:integer;c:longword);
begin Bar(x,y,x+w,y+h,c);end;
procedure BarTo(x,y,w,h:integer);
begin Bar(x,y,x+w,y+h);end;
procedure Ellipse(x,y,rx,ry:integer;sa,ea:real;cfg,cbg:longword);
begin
SetPenColor(cfg);
SetBrushColor(cbg);
Windows.Pie(_dc,x-rx,y-ry,x+rx,y+ry,
x+round(cos(sa)*rx),y+round(sin(sa)*ry),
x+round(cos(ea)*rx),y+round(sin(ea)*ry));
end;
procedure Ellipse(x,y,rx,ry:integer;sa,ea:real;c:longword);
begin Ellipse(x,y,rx,ry,sa,ea,c,TRANSPARENT);end;
procedure Ellipse(x,y,rx,ry:integer;sa,ea:real);
begin Ellipse(x,y,rx,ry,sa,ea,_cfg);end;
procedure Ellipse(x,y,rx,ry:integer;sa,ea:integer;cfg,cbg:longword);
begin Ellipse(x,y,rx,ry,2*pi*sa/360,2*pi*ea/360,cfg,cbg);end;
procedure Ellipse(x,y,rx,ry:integer;sa,ea:integer;c:longword);
begin Ellipse(x,y,rx,ry,2*pi*sa/360,2*pi*ea/360,c);end;
procedure Ellipse(x,y,rx,ry:integer;sa,ea:integer);
begin Ellipse(x,y,rx,ry,2*pi*sa/360,2*pi*ea/360);end;
procedure Ellipse(x,y,rx,ry:integer;cfg,cbg:longword);
begin Ellipse(x,y,rx,ry,0,2*pi,cfg,cbg);end;
procedure Ellipse(x,y,rx,ry:integer;c:longword);
begin Ellipse(x,y,rx,ry,0,2*pi,c);end;
procedure Ellipse(x,y,rx,ry:integer);
begin Ellipse(x,y,rx,ry,0,2*pi);end;
procedure Circle(x,y,r:integer;sa,ea:real;cfg,cbg:longword);
begin Ellipse(x,y,r,r,sa,ea,cfg,cbg);end;
procedure Circle(x,y,r:integer;sa,ea:real;c:longword);
begin Ellipse(x,y,r,r,sa,ea,c);end;
procedure Circle(x,y,r:integer;sa,ea:real);
begin Ellipse(x,y,r,r,sa,ea);end;
procedure Circle(x,y,r:integer;sa,ea:integer;cfg,cbg:longword);
begin Ellipse(x,y,r,r,sa,ea,cfg,cbg);end;
procedure Circle(x,y,r:integer;sa,ea:integer;c:longword);
begin Ellipse(x,y,r,r,sa,ea,c);end;
procedure Circle(x,y,r:integer;sa,ea:integer);
begin Ellipse(x,y,r,r,sa,ea);end;
procedure Circle(x,y,r:integer;cfg,cbg:longword);
begin Ellipse(x,y,r,r,cfg,cbg);end;
procedure Circle(x,y,r:integer;c:longword);
begin Ellipse(x,y,r,r,c);end;
procedure Circle(x,y,r:integer);
begin Ellipse(x,y,r,r);end;

function LoadBMP(s:string;c:longword):pbitmap;
begin LoadBMP:=LoadBMP(s);LoadBMP^.Color:=c;end;
function LoadBMP(s:string):pbitmap;
var fbmp:file of word;w,h,c:word;b:bitmap;
begin
LoadBMP:=getmem(BUFFSIZE);
LoadBMP^.FileName:=s;
assign(fbmp,s);
reset(fbmp);
seek(fbmp,$09);read(fbmp,w);LoadBMP^.Width:=w;read(fbmp,w);LoadBMP^.Width:=LoadBMP^.Width+w*$10000;
seek(fbmp,$0B);read(fbmp,h);LoadBMP^.Height:=h;read(fbmp,h);LoadBMP^.Height:=LoadBMP^.Height+h*$10000;
seek(fbmp,$19);read(fbmp,c);LoadBMP^.Color:=c;read(fbmp,c);LoadBMP^.Color:=LoadBMP^.Color+c*$10000;
close(fbmp);
LoadBMP^.Handle:=LoadImage(0,s2pc(s),IMAGE_BITMAP,0,0,LR_LOADFROMFILE);
LoadBMP^.DC:=CreateCompatibleDC(_dc);
SelectObject(LoadBMP^.DC,LoadBMP^.Handle);
end;
function CopyBMP(b:pbitmap;x1,y1,x2,y2,w,h:integer;c:longword):pbitmap;
begin
CopyBMP:=getmem(BUFFSIZE);
CopyBMP^.Handle:=CopyImage(b^.Handle,IMAGE_BITMAP,0,0,LR_COPYRETURNORG);
if CopyBMP^.Handle=0 then
  CopyBMP^.Handle:=CreateCompatibleBitmap(b^.DC,b^.Width,b^.Height);
CopyBMP^.DC:=CreateCompatibleDC(b^.DC);
SelectObject(CopyBMP^.DC,CopyBMP^.Handle);
StretchBlt(CopyBMP^.DC,0,0,w,h,b^.DC,x1,y1,x2-x1,y2-y1,SRCCOPY);
CopyBMP^.Width:=w;
CopyBMP^.Height:=h;
CopyBMP^.Color:=c;
end;
function CopyBMP(b:pbitmap;x1,y1,x2,y2,w,h:integer):pbitmap;
begin CopyBMP:=CopyBMP(b,x1,y1,x2,y2,w,h,b^.Color);end;
function CopyBMP(b:pbitmap;x1,y1,x2,y2:integer;c:longword):pbitmap;
begin CopyBMP:=CopyBMP(b,x1,y1,x2,y2,x2-x1,y2-y1,c);end;
function CopyBMP(b:pbitmap;x1,y1,x2,y2:integer):pbitmap;
begin CopyBMP:=CopyBMP(b,x1,y1,x2,y2,b^.Color);end;
function CopyBMPTo(b:pbitmap;x,y,wx,hy,w,h:integer;c:longword):pbitmap;
begin CopyBMPTo:=CopyBMP(b,x,y,x+wx,y+hy,w,h,c);end;
function CopyBMPTo(b:pbitmap;x,y,wx,hy,w,h:integer):pbitmap;
begin CopyBMPTo:=CopyBMPTo(b,x,y,wx,hy,w,h,b^.Color);end;
function CopyBMPTo(b:pbitmap;x,y,wx,hy:integer;c:longword):pbitmap;
begin CopyBMPTo:=CopyBMPTo(b,x,y,wx,hy,wx,hy,c);end;
function CopyBMPTo(b:pbitmap;x,y,wx,hy:integer):pbitmap;
begin CopyBMPTo:=CopyBMPTo(b,x,y,wx,hy,b^.Color);end;
function CopyBMP(b:pbitmap;w,h:integer;c:longword):pbitmap;
begin CopyBMP:=CopyBMP(b,0,0,b^.Width,b^.Height,w,h,c);end;
function CopyBMP(b:pbitmap;w,h:integer):pbitmap;
begin CopyBMP:=CopyBMP(b,w,h,b^.Color);end;
function CopyBMP(b:pbitmap;c:longword):pbitmap;
begin CopyBMP:=CopyBMP(b,b^.Width,b^.Height,c);end;
function CopyBMP(b:pbitmap):pbitmap;
begin CopyBMP:=CopyBMP(b,b^.Color);end;
function GetBMP(x1,y1,x2,y2,w,h:integer;c:longword):pbitmap;
begin GetBMP:=CopyBMP(_pmain,x1,y1,x2,y2,w,h,c);end;
function GetBMP(x1,y1,x2,y2,w,h:integer):pbitmap;
begin GetBMP:=CopyBMP(_pmain,x1,y1,x2,y2,w,h);end;
function GetBMP(x1,y1,x2,y2:integer;c:longword):pbitmap;
begin GetBMP:=CopyBMP(_pmain,x1,y1,x2,y2,c);end;
function GetBMP(x1,y1,x2,y2:integer):pbitmap;
begin GetBMP:=CopyBMP(_pmain,x1,y1,x2,y2);end;
function GetBMPTo(x,y,wx,hy,w,h:integer;c:longword):pbitmap;
begin GetBMPTo:=CopyBMPTo(_pmain,x,y,wx,hy,w,h,c);end;
function GetBMPTo(x,y,wx,hy,w,h:integer):pbitmap;
begin GetBMPTo:=CopyBMPTo(_pmain,x,y,wx,hy,w,h);end;
function GetBMPTo(x,y,wx,hy:integer;c:longword):pbitmap;
begin GetBMPTo:=CopyBMPTo(_pmain,x,y,wx,hy,c);end;
function GetBMPTo(x,y,wx,hy:integer):pbitmap;
begin GetBMPTo:=CopyBMPTo(_pmain,x,y,wx,hy);end;
function GetBMP(w,h:integer;c:longword):pbitmap;
begin GetBMP:=CopyBMP(_pmain,w,h,c);end;
function GetBMP(w,h:integer):pbitmap;
begin GetBMP:=CopyBMP(_pmain,w,h);end;
function GetBMP(c:longword):pbitmap;
begin GetBMP:=CopyBMP(_pmain,c);end;
function GetBMP():pbitmap;
begin GetBMP:=CopyBMP(_pmain);end;
procedure DrawBMP(b:pbitmap;x,y,w,h:integer;c:longword);
begin TransparentBlt(_pmain^.DC,x,y,w,h,b^.DC,0,0,b^.Width,b^.Height,b^.Color);end;
procedure DrawBMP(b:pbitmap;x,y,w,h:integer);
begin DrawBMP(b,x,y,w,h,b^.Color);end;
procedure DrawBMP(b:pbitmap;x,y:integer;c:longword);
begin DrawBMP(b,x,y,b^.Width,b^.Height,c);end;
procedure DrawBMP(b:pbitmap;x,y:integer);
begin DrawBMP(b,x,y,b^.Color);end;
procedure DrawBMP(b:pbitmap;c:longword);
begin DrawBMP(b,0,0,c);end;
procedure DrawBMP(b:pbitmap);
begin DrawBMP(b,0,0);end;
procedure DrawBMP(s:string;x,y,w,h:integer;c:longword);
begin _b:=LoadBMP(s,c);DrawBMP(_b,x,y,w,h,c);ReleaseBMP(_b);end;
procedure DrawBMP(s:string;x,y,w,h:integer);
begin _b:=LoadBMP(s);DrawBMP(_b,x,y,w,h);ReleaseBMP(_b);end;
procedure DrawBMP(s:string;x,y:integer;c:longword);
begin _b:=LoadBMP(s,c);DrawBMP(_b,x,y,c);ReleaseBMP(_b);end;
procedure DrawBMP(s:string;x,y:integer);
begin _b:=LoadBMP(s);DrawBMP(_b,x,y);ReleaseBMP(_b);end;
procedure DrawBMP(s:string;c:longword);
begin _b:=LoadBMP(s,c);DrawBMP(_b,c);ReleaseBMP(_b);end;
procedure DrawBMP(s:string);
begin _b:=LoadBMP(s);DrawBMP(_b);ReleaseBMP(_b);end;
procedure ReleaseBMP(b:pbitmap);
begin DeleteObject(b^.Handle);ReleaseDC(b^.Handle,b^.DC);end;
function GetScrBMP():pbitmap;
begin GetScrBMP:=_pmain;end;

procedure PressMouse(m:byte;t:longword);
begin DownMouse(m);Delay(t);UpMouse(m);end;
procedure PressMouse(m:byte;t:real);
begin DownMouse(m);Delay(t);UpMouse(m);end;
procedure PressMouse(m:byte);
begin PressMouse(m,DELAYTIMEKEY);end;
procedure DownMouse(m:byte);
begin mouse_event(_mdn[m],0,0,0,0);end;
procedure UpMouse(m:byte);
begin mouse_event(_mup[m],0,0,0,0);end;
procedure MoveMouse(x,y:integer);
begin MoveMouseAbs(x+GetMouseAbsX,y+GetMouseAbsY);end;
procedure MoveMouseAbs(x,y:integer);
begin SetCursorPos(x,y);end;
procedure MoveMouseWin(x,y:integer);
begin MoveMouseAbs(x+GetWinPosX,y+GetWinPosY);end;
procedure MoveMousePos(x,y:integer);
begin MoveMouseWin(x+GetBorderWidth,y+GetBorderHeight+GetBorderTitle);end;
procedure MoveMouse(pos:longword);
begin MoveMouse(pos div $10000,pos mod $10000);end;
procedure MoveMouseWin(pos:longword);
begin MoveMouseWin(pos div $10000,pos mod $10000);end;
procedure MoveMouseAbs(pos:longword);
begin MoveMouseAbs(pos div $10000,pos mod $10000);end;
procedure MoveMousePos(pos:longword);
begin MoveMousePos(pos div $10000,pos mod $10000);end;
procedure WheelMouse(wl:integer);
begin mouse_event($0800,0,0,dword(wl),0);end;
procedure PressKey(k:byte;t:longword);
begin DownKey(k);Delay(t);UpKey(k);end;
procedure PressKey(k:byte;t:real);
begin DownKey(k);Delay(t);UpKey(k);end;
procedure PressKey(k:byte);
begin PressKey(k,DELAYTIMEKEY);end;
procedure DownKey(k:byte);
begin keybd_event(k,MapVirtualKey(k,0),0,0);end;
procedure UpKey(k:byte);
begin keybd_event(k,MapVirtualKey(k,0),2,0);end;
procedure SendMsg();
begin TranslateMessage(_ms);DispatchMessage(_ms);end;
function NextMsg():boolean;
begin NextMsg:=GetMessage(_ms,0,0,0);SendMsg();end;
function IsMsg(uM:array of longword):boolean;
var mi:integer;
begin
IsMsg:=false;
for mi:=0 to length(uM)-1 do
if _ms.message=uM[mi] then IsMsg:=true;
end;
function GetMsg(uM:array of longword):qword;
begin
if not IsMsg(uM) then GetMsg:=0
else GetMsg:=_ms.wParam*$100000000+_ms.lParam;
end;
function WaitMsg(uM:array of longword):qword;
begin
repeat NextMsg() until IsMsg(uM);
WaitMsg:=_ms.wParam*$100000000+_ms.lParam;
end;
function IsMsg(uM:longword):boolean;
begin IsMsg:=IsMsg([uM]);end;
function GetMsg(uM:longword):qword;
begin GetMsg:=GetMsg([uM]);end;
function WaitMsg(uM:longword):qword;
begin WaitMsg:=WaitMsg([uM]);end;
function IsKey():boolean;
begin IsKey:=IsMsg(WM_KEYDOWN);end;
function GetKey():longword;
begin GetKey:=GetMsg(WM_KEYDOWN) div $100000000;end;
function WaitKey():longword;
begin WaitKey:=WaitMsg(WM_KEYDOWN) div $100000000;end;
function IsKey(k:longword):boolean;
begin if IsKey() and (GetKey()=k) then IsKey:=true else IsKey:=false;end;
procedure WaitKey(k:longword);
begin repeat until WaitKey()=k;end;
function IsMouse():boolean;
begin IsMouse:=IsMsg([WM_LBUTTONDOWN,WM_MBUTTONDOWN,WM_RBUTTONDOWN]);end;
function GetMouse():longword;
begin GetMouse:=GetMsg([WM_LBUTTONDOWN,WM_MBUTTONDOWN,WM_RBUTTONDOWN]) div $100000000;end;
function WaitMouse():longword;
begin WaitMouse:=WaitMsg([WM_LBUTTONDOWN,WM_MBUTTONDOWN,WM_RBUTTONDOWN]) div $100000000;end;
function IsMouse(m:longword):boolean;
begin if IsMouse() and (GetMouse=m) then IsMouse:=true else IsMouse:=false;end;
procedure WaitMouse(m:longword);
begin repeat until WaitMouse()=m;end;
function IsMouseLeft():boolean;
begin IsMouseLeft:=IsMsg(WM_LBUTTONDOWN);end;
procedure WaitMouseLeft();
begin WaitMsg(WM_LBUTTONDOWN);end;
function IsMouseMiddle():boolean;
begin IsMouseMiddle:=IsMsg(WM_MBUTTONDOWN);end;
procedure WaitMouseMiddle();
begin WaitMsg(WM_MBUTTONDOWN);end;
function IsMouseRight():boolean;
begin IsMouseRight:=IsMsg(WM_RBUTTONDOWN);end;
procedure WaitMouseRight();
begin WaitMsg(WM_RBUTTONDOWN);end;
function IsMouseWheel():boolean;
begin IsMouseWheel:=IsMsg(WM_MOUSEWHEEL);end;
procedure WaitMouseWheel();
begin WaitMsg(WM_MOUSEWHEEL);end;
function IsMouseMove():boolean;
begin IsMouseMove:=IsMsg(WM_MOUSEMOVE);end;
function GetMouseMove():longword;
begin GetMouseMove:=GetMsg(WM_MOUSEMOVE) mod $100000000;end;
function WaitMouseMove():longword;
begin WaitMouseMove:=WaitMsg(WM_MOUSEMOVE) mod $100000000;end;
function GetMouseAbsX():integer;var p:point;
begin GetCursorPos(@p);GetMouseAbsX:=p.x;end;
function GetMouseWinX():integer;
begin GetMouseWinX:=GetMouseAbsX-GetWinPosX;end;
function GetMousePosX():integer;
begin GetMousePosX:=GetMouseWinX-GetBorderWidth;end;
function GetMouseAbsY():integer;var p:point;
begin GetCursorPos(@p);GetMouseAbsY:=p.y;end;
function GetMouseWinY():integer;
begin GetMouseWinY:=GetMouseAbsY-GetWinPosY;end;
function GetMousePosY():integer;
begin GetMousePosY:=GetMouseWinY-GetBorderHeight-GetBorderTitle;end;

function NewThread(th:pointer):longword;
begin _tid:=_tid+1;NewThread:=CreateThread(nil,0,th,nil,0,_tid);end;
function GetTime():longword;
begin GetTime:=timeGetTime();
if GetTime>=_tbegin then GetTime:=GetTime-_tbegin
else GetTime:=$100000000-_tbegin+GetTime;end;
procedure Delay(t:longword);
begin Sleep(t);end;
procedure Delay(t:real);
begin Delay(longword(round(t*1000)));end;
procedure Delay();
begin Delay(DELAYTIMEDEFAULT);end;
procedure Sound(hz:longword;t:longword);
begin _sp:=(_sp+1) mod MAXSOUNDNUM;_shz[_sp]:=hz;_st[_sp]:=t;end;
procedure Sound(hz:longword;t:real);
begin Sound(hz,longword(round(t*1000)));end;
procedure Sound(hz:longword);
begin Sound(hz,DELAYTIMEDEFAULT);end;
procedure SoundDelay(hz:longword;t:longword);
begin if (hz<MINHZ) or (hz>MAXHZ) then Delay(t) else Windows.Beep(hz,t);end;
procedure SoundDelay(hz:longword;t:real);
begin SoundDelay(hz,longword(round(t*1000)));end;
procedure SoundDelay(hz:longword);
begin SoundDelay(hz,DELAYTIMEDEFAULT);end;

function LoadAudio(s:string):paudio;
begin
_an:=_an+1;
LoadAudio:=getmem(BUFFSIZE);
LoadAudio^.ID:=_an;
LoadAudio^.FileName:=s;
LoadAudio^.Volume:=100;
end;
procedure PlayAudio(a:paudio;s:string);
begin
_ap:=MAXAUDIONUM;
if _al[_ap]<>0 then SendString('close snd'+i2s(_ap));
_al[_ap]:=a^.ID;
_aa[_ap]:=a^.FileName;
_av[_ap]:=a^.Volume;
SendString('open '+a^.FileName+' alias snd'+i2s(_ap));
SendString('play snd'+i2s(_ap)+s);
SendString('setaudio snd'+i2s(_ap)+' volume to '+i2s(a^.Volume*_v div 10));
end;
procedure PlayAudio(a:paudio);
begin PlayAudio(a,'');end;
procedure PlayAudioRepeat(a:paudio);
begin PlayAudio(a,' Repeat');end;
procedure PlayMusic(a:paudio;s:string);
begin
_ap:=MAXAUDIONUM;
if _aa[_ap]<>a^.FileName then
  begin
  SendString('close snd'+i2s(_ap));
  _al[_ap]:=a^.ID;
  _aa[_ap]:=a^.FileName;
  _av[_ap]:=a^.Volume;
  SendString('open '+a^.FileName+' alias snd'+i2s(_ap));
  SendString('play snd'+i2s(_ap)+s);
  SendString('setaudio snd'+i2s(_ap)+' volume to '+i2s(a^.Volume*_v div 10));
  end;
end;
procedure PlayMusic(a:paudio);
begin PlayMusic(a,'');end;
procedure PlayMusicRepeat(a:paudio);
begin PlayMusic(a,' Repeat');end;
procedure PlaySound(a:paudio;s:string);
begin
for _pli:=_ap to _ap+MAXAUDIONUM do if _al[_pli mod MAXAUDIONUM]=0 then break;
_ap:=_pli mod MAXAUDIONUM;
if _al[_ap]<>0 then SendString('close snd'+i2s(_ap));
_al[_ap]:=a^.ID;
_aa[_ap]:=a^.FileName;
_av[_ap]:=a^.Volume;
SendString('open '+a^.FileName+' alias snd'+i2s(_ap));
SendString('play snd'+i2s(_ap)+s);
SendString('setaudio snd'+i2s(_ap)+' volume to '+i2s(a^.Volume*_v div 10));
_ap:=_ap+1;
end;
procedure PlaySound(a:paudio);
begin PlaySound(a,'');end;
procedure PlaySoundRepeat(a:paudio);
begin PlaySound(a,' Repeat');end;
procedure PlayAudio(sa:string;s:string);
begin PlayAudio(LoadAudio(sa),s);end;
procedure PlayAudio(sa:string);
begin PlayAudio(sa,'');end;
procedure PlayAudioRepeat(sa:string);
begin PlayAudio(sa,' Repeat');end;
procedure PlayMusic(sa:string;s:string);
begin PlayMusic(LoadAudio(sa),s);end;
procedure PlayMusic(sa:string);
begin PlayMusic(sa,'');end;
procedure PlayMusicRepeat(sa:string);
begin PlayMusic(sa,' Repeat');end;
procedure PlaySound(sa:string;s:string);
begin PlaySound(LoadAudio(sa),s);end;
procedure PlaySound(sa:string);
begin PlaySound(sa,'');end;
procedure PlaySoundRepeat(sa:string);
begin PlaySound(sa,' Repeat');end;
procedure StopAudio(a:paudio);
begin
for _pli:=0 to MAXAUDIONUM do if _al[_pli]=a^.ID then
begin SendString('close snd'+i2s(_pli));_al[_pli]:=0;end;
end;
procedure StopAudio(sa:string);
begin
for _pli:=0 to MAXAUDIONUM do if _aa[_pli]=sa then
begin SendString('close snd'+i2s(_pli));_aa[_pli]:='';end;
end;
function GetVolume():byte;
begin GetVolume:=_v;end;
procedure SetVolume(v:byte);
begin
_v:=v;
for _pli:=0 to MAXAUDIONUM do if _al[_pli]<>0 then
SendString('setaudio snd'+i2s(_pli)+' volume to '+i2s(_av[_pli]*_v div 10));
end;
function GetAudioVolume(a:paudio):byte;
begin GetAudioVolume:=a^.Volume;end;
function GetAudioVolume(i:byte):byte;
begin GetAudioVolume:=_av[i];end;
procedure SetAudioVolume(a:paudio;v:byte);
begin
a^.Volume:=v;
for _pli:=0 to MAXAUDIONUM do if _al[_pli]=a^.ID then
SendString('setaudio snd'+i2s(_pli)+' volume to '+i2s(v*_v div 10));
end;
procedure SetAudioVolume(s:string;v:byte);
begin
for _pli:=0 to MAXAUDIONUM do if _aa[_pli]=s then
SendString('setaudio snd'+i2s(_pli)+' volume to '+i2s(v*_v div 10));
end;
procedure SetAudioVolume(i:byte;v:byte);
begin
SendString('setaudio snd'+i2s(i)+' volume to '+i2s(v*_v div 10));
end;

end.
