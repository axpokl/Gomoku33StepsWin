import fs from "node:fs/promises";
import {Workbook,SpreadsheetFile,FileBlob} from "@oai/artifact-tool";
import assert from "node:assert/strict";
const D=JSON.parse(await fs.readFile("inputs.json","utf8"));
const book=Workbook.create({defaultFont:"Microsoft YaHei"});
const names=["验证总览","限手分析","拓展记录","父局面回推","前三手分布","待验明细","新增叶子","白二全表","口径与核对"];
const tabs=names.map(n=>book.worksheets.add(n));
const [summary,time,stage,parent,opening,work,win,root,note]=tabs;
const navy="#17324B",teal="#08675F",ink="#17354F",red="#943822",rust="#FFF0E5",green="#DC F3EE".replace(" ",""),pale="#EFF5FA",gray="#455E73";
const cell=(s,a)=>s.getRange(a), col=i=>String.fromCharCode(65+i);
const num='#,##0',pc='0.00%',sm='0.0000%';
function block(s,a,values){cell(s,a).values=values}
function row(s,n,v){s.getRangeByIndexes(n-1,1,1,v.length).values=[v]}
function f(s,a,eq){cell(s,a).formulas=[['='+eq]]}
function span(s,a,message,height=23,color=gray,bg=null,bold=false){
 const t=cell(s,a);t.merge();cell(s,a.split(':')[0]).values=[[message]];
 t.format.font={name:'Microsoft YaHei',size:10,color,bold};t.format.verticalAlignment="center";t.format.rowHeight=height;
 if(bg)t.format.fill=bg
}
function heading(s,r,label,last="I"){span(s,"B"+r+":"+last+r,label,25,"#FFFFFF",teal,true)}
function start(s,widths,last,headline,subtitle,freeze=0){
 s.showGridLines=false;
 const end=col(widths.length);
 const box=cell(s,"B1:"+end+last);
 box.format.font={name:'Microsoft YaHei',size:10,color:ink};
 box.format.rowHeight=21;box.format.verticalAlignment="center";
 cell(s,'A1').format.columnWidth=2.4;cell(s,"B1").format.rowHeight=8;
 widths.forEach((w,i)=>{cell(s,col(i+1)+"1").format.columnWidth=w});
 span(s,"B2:"+end+"2",headline,33,navy,null,true);
 cell(s,'B2').format.font={name:"Microsoft YaHei",size:18,color:navy,bold:true};
 span(s,"B3:"+end+"3",s.name+"    /    "+subtitle,25,gray,pale);
 cell(s,"B4").format.rowHeight=9;
 if(freeze)s.freezePanes.freezeRows(freeze)
}
function head(s,r,labels){
 row(s,r,labels);
 const a=s.getRangeByIndexes(r-1,1,1,labels.length);
 a.format.fill=navy;a.format.font={name:'Microsoft YaHei',bold:true,size:10,color:"#FFFFFF"};
 a.format.rowHeight=28;a.format.verticalAlignment="center";a.format.horizontalAlignment="center"
}
function total(s,n,last){
 let t=cell(s,"B"+n+":"+last+n);t.format.fill=green;t.format.font={name:"Microsoft YaHei",size:10,color:teal,bold:true};t.format.rowHeight=24
}
function data(s,r,values,style=true){
 if(!values.length)return;
 let region=s.getRangeByIndexes(r-1,1,values.length,values[0].length);
 region.values=values;
 if(style&&values.length<260) for(let j=1;j<values.length;j+=2)s.getRangeByIndexes(r-1+j,1,1,values[j].length).format.fill="#F0F6FA";
 return region
}
function filt(s,name,end,n){
 const t=s.tables.add("B5:"+end+n,true,name);
 t.style="TableStyleMedium2";t.showFilterButton=true;t.showBandedRows=true
}
function band(s,z){cell(s,z).format.fill=rust;cell(s,z).format.font={name:'Microsoft YaHei',bold:true,color:red,size:10}}
function check(s,addr,val){const v=cell(s,addr).values[0][0];if(typeof val==='number'?Math.abs(v-val)>1e-7||typeof v!=='number':v!==val)throw Error(s.name+addr+" actual "+v+" wanted "+val)}
const numeric=(s,a,fmt=num)=>cell(s,a).setNumberFormat(fmt);
function noteLine(s,r,line,last='I'){span(s,"B"+r+":"+last+r,line,23,gray)}
function sums(s,n,letters,first,last){for(const l of letters)f(s,l+n,'SUM('+l+first+':'+l+last+')')}
function mixGrid(s,offset,key,rows,grand=true){
 const title=[key,'条数','本地通过','报胜待验','白防反例','未确认待查','引擎未确认','本地未过'];
 head(s,offset,title);
 const start=offset+1,end=offset+rows.length;
 data(s,start,rows.map(([l,...a])=>[l,null,...a,null,null]));
 for(let j=start;j<=end;j++){
  f(s,"C"+j,"SUM(D"+j+":G"+j+")");
  f(s,"H"+j,"F"+j+"+G"+j);
  f(s,"I"+j,"E"+j+"+H"+j);
 }
 numeric(s,"C"+start+":I"+(end+(grand?1:0)));
 if(grand){row(s,end+1,["合计"]);sums(s,end+1,"CDEFGHI",start,end);total(s,end+1,"I")}
 return end
}
const widths=[22,15,15,16,16,16,16,16];
start(summary,widths,35,"五子棋叶子验证进度","v136 原谱限手试验。按应手入口计数，黑先 H8。总手数包括双方落子。");
start(time,widths,39,"手数还够不够","5,076 个复算入口。总限手从 H8 算起，剩余手数从固定黑招落下后算起。",6);
start(stage,[20,15,15,14,16,17,18,17],37,"分轮扩展与叶子验证","通过数以本地回放、原谱限手与固定黑招核对都合格为准。");
start(parent,[17,16,15,16,18,20,16,17],29,"从叶子回推到 H8","只有所有合法白招均通过，父局面才能通过。局部缺口按所属父页计数，包含尚未完成的下层链接。",5);
start(opening,[23,15,15,16,16,16,16,16],5+D.byop.length,"按前三手定位未过分支","仅含本轮复算入口，按实际坐标记录。可筛选开局，按引擎未确认条数从多到少排列。",5);
start(work,[12,24,20,17,10,11,10,13,12,15,17,113],5+D.details.length,"未通过的叶子及原路线","每行一个入口。H8 为黑一，末手是固定黑招。黑胜和白防列留空表示没有相应证据。",5);
start(win,[13,10,15,15,17,16,17,98],105,"本轮新增通过的 100 个叶子","测试第 6 和第 7 轮。保留原招与原限手，局部证明已回放，未合并到对战谱。",5);
start(root,[16,15,18,19,20,22],229,"H8 后所有白二落点","目标包含首手 H8。白二合格须覆盖全部后续防守。已证总手数空白表示仍有未解决的下游白防。",5);
start(note,[30,17,17,17,17,17,17,17],37,"统计定义与核对依据","用任务编号核对交集。入口、子树新末端、父局面和对战谱分别统计。");
const old=D.old, pub=D.pub;
head(summary,5,["统计范围","总数","通过","待处理","通过率","达标依据","",""]);
summary.mergeCells("G5:I5");cell(summary,'G5').values=[["达标依据"]]
row(summary,6,["v136 原谱叶入口"]);row(summary,7,["严格限手专项"]);row(summary,8,["本次 Rapfi 复算"]);row(summary,9,["v134 对战发布谱"]);
for(let [r,t,y,note] of [
 [6,"'拓展记录'!F6","C6-E6","原始叶入口逐个核对，扩展后仍按原入口计一次。"],
 [7,"'拓展记录'!E14","'拓展记录'!F14","只统计首次未过和继承更紧限手后重开的入口。"],
 [8,"C17","D17+E17","仅核引擎是否在手数内报黑胜。通过后还需本地证明。"],
 [9,"'拓展记录'!E11","'拓展记录'!G11","对战压缩谱独立回放，按 v134 自身策略计算。"]
]){
 f(summary,'C'+r,t);f(summary,'D'+r,y);f(summary,'E'+r,r==6?"I17":"C"+r+"-D"+r);f(summary,'F'+r,"D"+r+"/C"+r);
 span(summary,"G"+r+":I"+r,note,35,gray);cell(summary,"G"+r+":I"+r).format.wrapText=true;
}
numeric(summary,"C6:E9");numeric(summary,"F6:F9",sm);total(summary,6,'I');cell(summary,"B6:I6").format.rowHeight=38;band(summary,"E6:E8");
span(summary,"B10:I10","白二 224 个入口中，8 个已按目标通过。仍有 216 个待补，H8 全部防守尚未通过。",24,red,"#FEF1E7",true);
heading(summary,12,"本轮固定黑招复算结果，按来源分组");
mixGrid(summary,13,"入口来源",D.groups);
noteLine(summary,18,"“报胜待验”指 Rapfi 已报限内黑胜但缺本地全防证明。白防反例与限内未确认两栏合计为引擎未确认。");
heading(summary,20,"剩余入口的处理顺序");
head(summary,21,["需要处理的情况","条数","占待处理","固定黑招后还缺什么","", "", "", ""]);
summary.mergeCells('E21:I21');
['引擎报胜待本地证明','已有白防反例','引擎未确认，待深搜','合计'].forEach((t,j)=>{
 let r=22+j;row(summary,r,[t]);f(summary,"C"+r,["E17","F17","G17","SUM(C22:C24)"][j]);f(summary,'D'+r,'C'+r+'/$E$6');
 span(summary,'E'+r+':I'+r,["补全真实白防，检查短杀预算和每个后代的限手。","白棋有一条防线可以拖过局部目标，应回到上层选招。","仍需要更深搜索或反例。限时无结果不能判断胜负。","累计仍未通过的原谱叶入口。"][j],24)
});
numeric(summary,"C22:C25");numeric(summary,"D22:D25",pc);total(summary,25,'I');band(summary,'B23:C23');
heading(summary,27,"本轮重点");
noteLine(summary,28,'');f(summary,'B28','"本轮新增通过 "&\'拓展记录\'!D30&" 个叶子，另有 "&D16&" 个开局经加深复核通过。合计比上轮多 "&D17&" 个入口。"');
noteLine(summary,29,'');f(summary,'B29','"剩余 2 至 6 手的 "&SUM(\'限手分析\'!C6:C8)&" 个入口中，"&SUM(\'限手分析\'!F6:F8)&" 个已有白防反例。逐档数字见限手分析。"');
noteLine(summary,30,"计数保留不同走法、对称方向和共享入口。总入口通过率不能换算成整盘胜率。");
noteLine(summary,31,"未通过的 4,968 条可在“待验明细”按编号、开局、固定黑招和白防筛选。");
mixGrid(time,5,'剩余手数',D.depth);
heading(time,22,'按原总限手分组');
mixGrid(time,23,"原总限手",D.cap);
noteLine(time,35,"有白防反例的 444 条中，余两手的 210 条、余四手的 1 条、余六手的 233 条均有实盘防点。");
noteLine(time,36,"最后一手固定黑招之后才开始算剩余手数。举例：已走 19 手，限第 21 手赢，只剩白二十与黑二十一。");
noteLine(time,37,"手数不够仅针对固定路线与对应上限。若在更早一层换招，需要重新补全白方所有应手。");
mixGrid(opening,5,"前三手",D.byop,false);
filt(opening,"OpeningCounts","I",5+D.byop.length);
head(work,5,['编号','处理状态','入口来源','前三手','已走','总限手','剩余','引擎总手数','白防反例','候选差值','末次节点预算','完整走法，H8 开始，末尾为固定黑招']);
data(work,6,D.details,false);
filt(work,'PendingLeaves','M',5+D.details.length);
numeric(work,"L6:L"+(5+D.details.length));numeric(work,"K6:K"+(5+D.details.length),'+0;-0;0');
cell(work,'M6:M'+(5+D.details.length)).format.font={name:"Consolas",size:10,color:navy};
head(win,5,['任务编号','轮次','原总限手','验证总上限','展开父页','短杀回放','旧证明引用','完整路线']);
data(win,6,D.new,false);filt(win,'NewPasses','I',105);
cell(win,'I6:I105').format.font={size:10,name:'Consolas',color:navy};numeric(win,'F6:H105');
head(root,5,['白二','黑三','目标手数','已证总手数','剩余总手数','回推结果']);
data(root,6,D.starts.map(x=>[...x,null,null]),false);
for(let i=6;i<=229;i++){
 f(root,"F"+i,'IF(E'+i+'>0,E'+i+'-1,"")');
 f(root,"G"+i,'IF(E'+i+'>0,IF(E'+i+'<=D'+i+',"达标","超过原限"),"待补白防")')
}
filt(root,'StartsAll','G',229);
head(parent,5,['已落手数','父页数','白防全通过','尚未通过','父页通过率','合法白防入口','未通过白防','白防缺口率']);
const jEnd=5+D.roll.length,jT=jEnd+1;
data(parent,6,D.roll.map(([ply,q,done,gap,def])=>[ply,q,done,null,null,def,gap,null]));
for(let j=6;j<=jT;j++){
 f(parent,"E"+j,'C'+j+'-D'+j);
 f(parent,"F"+j,'D'+j+'/C'+j);
 f(parent,"I"+j,'H'+j+'/G'+j);
}
row(parent,jT,['合计']);sums(parent,jT,"CDGH",6,jEnd);total(parent,jT,"I");
for(let c of ['F','I'])numeric(parent,c+'6:'+c+jT,pc);
numeric(parent,'C6:E'+jT);numeric(parent,'G6:H'+jT);
heading(parent,21,'根局面与白二的验收情况');
head(parent,22,['范围','合法白二','已通过','仍缺证明','通过率','说明','','']);
parent.mergeCells("G22:I22");row(parent,23,["黑一 H8 后"]);
f(parent,"C23","G6");f(parent,"D23","COUNT('白二全表'!E6:E229)");f(parent,"E23","C23-D23");f(parent,"F23","D23/C23");numeric(parent,"F23",pc);
span(parent,'G23:I23','还缺一个白防，H8 就不能通过。',26,red,rust,true);
noteLine(parent,25,"同一个未通过的叶子会影响多个祖先。每层的未通过白防数可相加为父页缺口数，不能当作独立叶子数。");
noteLine(parent,26,"各父页按完整白防回推。对称代表与实际入口分别计数，224 个白二包含所有旋转镜像方向。");
head(stage,5,["阶段","父页数","白防入口","继续链接","叶入口","已验证","未通过","通过率"]);
row(stage,6,["v90 原表初验",old.parents,old.edges,null,null,old.verified,old.missing]);
f(stage,'F6','E10');f(stage,'E6','D6-F6');f(stage,'I6','G6/F6');
row(stage,7,["v136 原表回填"]);f(stage,'C7','C6');f(stage,'D7','D6');f(stage,'E7','E6');f(stage,'F7','F6');f(stage,'G7',"'验证总览'!D6");f(stage,'H7',"'验证总览'!E6");f(stage,'I7','G7/F7');total(stage,7,'I');
row(stage,8,["v134 对战谱",pub.parents,pub.edges,pub.links]);f(stage,'F8','E11');f(stage,'G8','G11');f(stage,'H8','F8-G8');f(stage,'I8','G8/F8');
head(stage,9,['旧表复算','直接成五','VCF','全部叶入口','VCT','初次通过','初次缺口','分类复核']);
row(stage,10,["v90 初验",old.five,old.vcf,old.leaves,old.vct,null,null,null]);
row(stage,11,["v134 回放",pub.five,pub.vcf,pub.leaves,pub.vct,null,pub.missing,null]);
for(let i of [10,11])f(stage,'G'+i,'C'+i+'+D'+i+'+F'+i);
f(stage,'H10','H6');f(stage,'I10','G10+H10-E10');f(stage,'I11','G11+H11-E11');
head(stage,13,["严格限手专项","初验缺口","收紧后新增","待验证合计","已通过","未通过","通过率","核对差额"]);
row(stage,14,["入口去重",null,D.extra]);f(stage,'C14','H10');f(stage,'E14','C14+D14');f(stage,'F14','E25');f(stage,'G14','E14-F14');f(stage,'H14','F14/E14');f(stage,'I14',"G14-'验证总览'!I17");total(stage,14,'I');
noteLine(stage,15,"收紧局部与继承限手后，813 个曾通过的旧叶重新进入验证。20,199 个专项通过入口包括首轮复用、直接短杀和扩展树。");
heading(stage,16,"七轮候选与通过结果");
head(stage,17,['轮次','候选数','暂缓','通过数','展开父页','短杀回放','引用旧谱','候选通过率']);
data(stage,18,D.rounds.map(([n,k,win,p,t,r])=>[n,k,null,win,p,t,r,null]));
for(let k=18;k<=24;k++){f(stage,'D'+k,'C'+k+'-E'+k);f(stage,'I'+k,'E'+k+'/C'+k)}
row(stage,25,['合计']);sums(stage,25,'CDEFGH',18,24);f(stage,'I25','E25/C25');total(stage,25,'I');
head(stage,27,['本轮扩展','尝试旧叶','本地通过','仍待处理','实际通过率','新增父页','短杀回放','引用旧谱']);
for(let z=0;z<2;z++){
 let i=28+z;
 row(stage,i,['第 '+(6+z)+' 轮',D.entered[z]]);
 f(stage,'D'+i,'E'+(23+z));f(stage,'E'+i,'C'+i+'-D'+i);
 for(let n=0;n<3;n++)f(stage,col(n+6)+i,col(n+5)+(23+z))
}
row(stage,30,['两轮合计']);sums(stage,30,'CDEGHI',28,29);
for(let j=28;j<=30;j++)f(stage,'F'+j,'D'+j+'/C'+j);
total(stage,30,'I');
for(let val of ['C6:H8','C10:I11','C14:G14','C18:H25','C28:E30','G28:I30'])numeric(stage,val);
for(let val of ['I6:I8','H14','I18:I25','F28:F30'])numeric(stage,val,sm);
noteLine(stage,32,"旧表首次验证以外，试验在原谱入口上回填结果。各轮的短杀回放包括展开产生的新防点，不能与原先入口相加。");
noteLine(stage,33,"v134 有独立的短杀完整回放。它采用单独的黑招和局部手数，根上限为 33 手。");
noteLine(stage,34,"原表成五、VCF、VCT 分别指当场成五、连续冲四、其他连续威胁杀法。分类复核差额等于 0 表示计数吻合。");
heading(note,5,"手数不足和原限复查");
head(note,6,["局部限手比较","数量","占复查数","含义","","","",""]);note.mergeCells("E6:I6");
row(note,7,["进入局部限手复查"]);f(note,'C7',"'验证总览'!C15");f(note,'D7','C7/$C$7');
span(note,"E7:I7","应手或内部局面不满足原谱局部上限。",22);
const sumRange=(s,r,col1,col2)=>cell(s,col1+r+":"+col2+r);
for(let k=0;k<2;k++){
 row(note,8+k,[k?'表面达标，内层待复查':'入口候选已超手']);
 f(note,"C"+(k+8),k?'SUM(C14:C17)':'SUM(C18:C21)');f(note,"D"+(k+8),"C"+(k+8)+"/$C$7");
 span(note,"E"+(k+8)+":I"+(k+8),k?'总上限不比入口慢，仍缺局部限手一致的后续。':'本地候选的总上限高于该入口目标。差值不能当作必需放宽的手数。',27)
}
band(note,'B8:C8');numeric(note,"D7:D9",pc);
heading(note,12,"118 条复查记录，按本地候选上限减入口限手分组");
head(note,13,["总手数差","入口数","占比","诊断","","","",""]);note.mergeCells("E13:I13");
data(note,14,D.over);numeric(note,"B14:B21",'+0" 手";-0" 手";0" 手"');
for(let i=14;i<=21;i++){
 f(note,'D'+i,'C'+i+'/$C$7');
 span(note,'E'+i+':I'+i,i<=16?'入口比目标快，仍未通过下层原限检查。':i==17?'入口与目标相同，仍需检查下层限手。':'候选比入口目标慢。可在待验明细按候选差值筛选。',21);
}
numeric(note,"D14:D21",pc);
heading(note,23,"数据范围与计数核对");
[
 "复算分类以最后一次固定黑招的限内结果为准，保留原招上下文。八个旧开局按更紧的第 31 手复查。",
 "进入引擎名单的白防反例有 444 条。末手超时、未找到变化、没有胜负值都不能单独判定为手数不足。",
 "旧叶总数取 v90 版本的原入口。收紧旧限后从初验通过数中划回 813 条，再按每个原入口的最终状态计数。",
 "v134 的叶入口按白防实际进入末端的次数计算。镜像共享的局面仍按各入口计，数据来自对战谱回放。",
 "初次短杀复算中有 37 次计时超标。失败尝试可能随后重算成功，不能再把 37 次全部加进未过数。",
 "短杀回放门槛为至多 12 手、5,000 节点、单次 10 毫秒，并满足每条路径的总上限。无引擎胜值时胜手数留空。",
 "待验明细的候选差值只适用于局部原限复查。正数代表候选超手，负数代表节省。手数包含首手 H8。",
 "第一次搜索的数量来自 v135 的 baseline 和 inherited。逐轮结果来自 v136 的 accepted、audit 与 pending。",
 "引擎明细来自全部复算5076、raw_recheck 与 opening31。反例来自 two_ply、six_ply 和补充的短限搜索。",
 "新增叶子来自 round6、round7 的输入、回放及新通过的叶子表。开局回推依据 parents 和 root。",
 "v134 对战数据取自 replay.log，全谱未解决、超过节点预算和超过单次时限均为零。"
].forEach((str,j)=>noteLine(note,j+24,str));
const s=summary;
for(let i=14;i<=17;i++)cell(s,'G'+i+':I'+i).format.horizontalAlignment='right';
for(let r of [5,21]){let label=r==5?'验收依据':'还缺什么';let c=r==5?'G':'E';cell(s,c+r).values=[[label]]}
f(summary,'C6',"'拓展记录'!F6");f(summary,'C7',"'拓展记录'!E14");f(summary,'D7',"'拓展记录'!F14");
s.getRange("B6:I9").format.rowHeight=36;
numeric(summary,'F6:F9',sm);numeric(stage,'I6:I8',sm);
for(const r of [16,20])cell(summary,"B"+r+":I"+r).format.rowHeight=24;
for(const r of [6,7,8,9])cell(summary,"B"+r+":F"+r).format.verticalAlignment="center";
f(summary,'B10','"白二 "&TEXT(\'父局面回推\'!C23,"0")&" 个入口中，"&TEXT(\'父局面回推\'!D23,"0")&" 个已按目标通过，余 "&TEXT(\'父局面回推\'!E23,"0")&" 个待补。H8 仍缺完整证明。"');
cell(summary,'B10:I10').format.rowHeight=29;
for(let j=6;j<=9;j++)cell(s,'B'+j).format.font.bold=true;
cell(stage,'B9:I9').format.rowHeight=28;
const target="v136_原谱叶子验证统计.xlsx";
cell(summary,'B6:B9').format.font={size:11,color:navy,bold:true,name:'Microsoft YaHei'};
cell(summary,'F6:F9').setNumberFormat("0.0000%");
cell(summary,'B23:C23').format.font.bold=true;
cell(time,'F6:F8').format.fill=rust;
cell(time,'F6:F8').format.font={size:10,color:red,bold:true};
cell(stage,"B5:I5").format.rowHeight=29;
cell(work,"B5:M5").format.rowHeight=31;
cell(note,"C8").format.fill=rust;

await book.recalculate();
const expected=1390631;
function verifyCells(wb){
 const get=n=>wb.worksheets.getItem(n);
 const q=get(names[0]);for(let [a,v] of Object.entries({C6:1395599,D6:expected,E6:4968,C7:25167,D7:20199,E7:4968,C8:5076,D8:4364,E8:712,C9:89303932,D9:89303932,E9:0,C17:5076,D17:108,E17:4256,F17:444,G17:268,H17:712,I17:4968,C25:4968,D25:1}))check(q,a,v);
 for(let i of [20,33])for(let [c,k] of Object.entries({C:5076,D:108,E:4256,F:444,G:268,H:712,I:4968}))check(get(names[1]),c+i,k);
 for(let [a,v] of Object.entries({F6:1395599,G6:1371245,H6:24354,E10:1395599,E11:89303932,I10:0,I11:0,E14:25167,F14:20199,G14:4968,I14:0,E25:20199,C30:253,D30:100,E30:153,G30:466,H30:69631,I30:27153}))check(get(names[2]),a,v);
 check(get(names[3]),'D19',5268);check(get(names[3]),'D23',8);check(get(names[3]),'E23',216);
 check(get(names[8]),'C8',51);check(get(names[8]),'C9',67);
 for(let [idx,n,source] of [[5,4968,D.details],[6,100,D.new],[7,224,D.starts]]){
   const sheet=get(names[idx]);for(let k of [0,Math.floor(n/2),n-1])check(sheet,"B"+(k+6),source[k][0]);
 }
}
console.log("calc",cell(summary,"C6:F9").values,cell(stage,"C14:H14").values,cell(time,"B20:I20").values);verifyCells(book);assert(cell(summary,'B29').values[0][0].includes('445'));
console.log("calculated",cell(summary,'B6:F9').values);
const out=await SpreadsheetFile.exportXlsx(book);
await out.save(target);
const reopened=await SpreadsheetFile.importXlsx(await FileBlob.load(target));verifyCells(reopened);
for(let j=0;j<names.length;j++){
 const sh=reopened.worksheets.getItem(names[j]);let which=['B2:I25','B5:I20','B5:I15','B5:I20','B5:I9','B5:L9','B5:H9','B5:G10','B5:I14'][j];
 const snap=await reopened.render({sheetName:sh.name,range:which,scale:.7,format:'png'});
 await fs.writeFile("preview"+j+".png",new Uint8Array(await snap.arrayBuffer()));
}
console.log('Verified '+target,cell(reopened.worksheets.getItem(names[0]),'D6').formulas);

