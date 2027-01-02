from pathlib import Path
import csv,json,html
p=Path('map/v140')
with (p/'本轮逐节点结果.csv').open(encoding='utf-8-sig') as f:h,*data=csv.reader(f)
assert len(data)==2102 and all(len(v)==len(h) for v in data)
blocks=[];inside=False
for line in (p/'最终统计.md').read_text(encoding='utf-8-sig').splitlines():
 if line.startswith('## 逐点文件'):break
 if line.startswith('|'):
  if line.startswith('|---'):continue
  tag='td' if inside else 'th'
  if not inside:blocks.append('<div class="scroll"><table>');inside=True
  blocks.append('<tr>'+''.join('<'+tag+'>'+html.escape(t.strip())+'</'+tag+'>' for t in line.strip('|').split('|'))+'</tr>')
 else:
  if inside:blocks.append('</table></div>');inside=False
  if line.startswith('## '):blocks.append('<h2>'+html.escape(line[3:])+'</h2>')
  elif line and not line.startswith('#'):blocks.append('<p>'+html.escape(line.replace('**',''))+'</p>')
page="""<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>五子棋 · v140 补白验收</title>
<style>
*{box-sizing:border-box}body{margin:0 auto;max-width:1160px;padding:24px 18px 80px;background:#f4f6f5;color:#182e30;font:15px/1.6 "Microsoft YaHei",sans-serif}
header{background:#113e40;padding:24px;border-radius:14px;color:white}h1{margin:4px 0 10px;font-size:26px}h2{font-size:19px;margin-top:30px}header a{color:#ccf4dd;margin-right:20px}a{color:#08655a}
.scroll{overflow:auto;border-radius:9px;border:1px solid #d3dfdc}table{border-collapse:collapse;width:100%;background:white;white-space:nowrap;font-variant-numeric:tabular-nums}td,th{text-align:right;padding:8px 13px;border-bottom:1px solid #e3eae7}td:first-child,th:first-child{text-align:left}th{background:#deece8;color:#194840;position:sticky;top:0}tr:hover td{background:#eef6ee}input,select,button{border:1px solid #baccc8;border-radius:6px;background:white;padding:9px;font:inherit}button{cursor:pointer}button:hover{background:#d8ece6}.bar{display:flex;gap:8px;flex-wrap:wrap;align-items:center;margin:12px 0}.bar input{flex:1;min-width:190px}.detail{white-space:normal;text-align:left;max-width:88vw;background:#ebf1ef;padding:18px;line-height:2}.detail b{color:#135d50}.ok{color:#067245;font-weight:600}.wait{color:#924d14}#list{max-height:540px}small{color:#bbded5}#explore{scroll-margin-top:12px}
</style><header><small>GOMOKU　/　V140</small><h1>原谱限手与白防验收</h1><a href="#explore">查本轮入口</a><a href="#summary">看完整统计</a><a href="剩余全部.csv">剩余明细 CSV</a><a href="补证总表.csv">补证总表 CSV</a></header>
<div id="top"></div><section id="explore"><h2>按编号或路线查入口</h2><p>点击编号查看原路线、白防、替代招和验收记录。手数从黑 H8 起算，空白项表示没有对应结果。</p>
<div class="bar"><select id="kind" aria-label="状态"><option value="">全部状态</option><option value="left">仅剩余</option></select><select id="cap" aria-label="继承限"><option value="">全部继承限</option></select><input id="search" placeholder="例如 24870 或 H8 G7 I7"><button id="clear">清除</button></div>
<div class="scroll" id="list"><table><thead><tr><th>编号</th><th>结论</th><th>原局部限</th><th>继承限</th><th>原招报胜</th><th>替代招</th><th>已验上界</th><th>比原限多几手</th></tr></thead><tbody id="body"></tbody></table></div>
<div class="bar"><button id="prev">上一页</button><span id="total"></span><button id="next">下一页</button></div></section>
<section id="summary">REPORT</section><a href="#explore">返回入口查询</a>
<script>
const [H,D]=DATA,$=id=>document.getElementById(id);
for(let [id,i] of [['kind',1],['cap',4]]) for(let x of [...new Set(D.map(v=>v[i]))].sort())$(id).add(new Option(x,x));
let page=0;
function render(){let k=$('kind').value,c=$('cap').value,q=$('search').value.trim().toUpperCase();
let rows=D.filter(r=>(!k||(k==='left'?r[1]!=='限内通过':k===r[1]))&&(!c||r[4]===c)&&(!q||r[0]===q||r[22].includes(q)||r[24].includes(q)));
$('body').replaceChildren();$('total').textContent=rows.length+' 个入口　'+(rows.length?page+1:0)+' / '+Math.ceil(rows.length/50)+' 页';
$('prev').disabled=!page;$('next').disabled=50*(page+1)>=rows.length;
for(let r of rows.slice(page*50,page*50+50)){
 let tr=$('body').insertRow(),button=document.createElement('button');button.textContent=r[0];tr.insertCell().append(button);
 for(let i of [1,3,4,5,19,7,8]){let cell=tr.insertCell();cell.textContent=r[i]||'—';if(i===1)cell.className=r[1]==='限内通过'?'ok':'wait'}
 let more=$('body').insertRow();more.hidden=true;let td=more.insertCell();td.colSpan=8;td.className='detail';
 for(let i of [22,24,2,25,6,18,19,23,10,11,12,13,14,15,16,17,20,21])if(r[i]){let b=document.createElement('b');b.textContent=H[i]+'　';td.append(b,document.createTextNode(r[i]),document.createElement('br'))}
 button.onclick=()=>more.hidden=!more.hidden;
} $('list').scrollTop=0}
for(let id of ['kind','cap','search'])$(id).oninput=()=>{page=0;render()};
$('prev').onclick=()=>{page--;render()};$('next').onclick=()=>{page++;render()};$('clear').onclick=()=>{for(let id of ['kind','cap','search'])$(id).value='';page=0;render()};
for(let x of Array.from($('summary').children).slice(0,5))$('top').append(x);render()
</script></html>""".replace('REPORT',''.join(blocks)).replace('DATA',json.dumps([h,data],ensure_ascii=False).replace('</','<\\/'))
(p/'验收查询.html').write_text(page,encoding='utf8')
