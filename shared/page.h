#pragma once
static const char PAGE[] PROGMEM=R"RING(<!doctype html><html lang="zh"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>年轮 · 读色唱机</title><style>
*{box-sizing:border-box}body{background:#f0f3ef;color:#1d3430;font:15px/1.6 system-ui;margin:auto;max-width:990px;padding:20px}header,section,article{display:flex;align-items:center;gap:10px;justify-content:space-between}header{margin:10px 0 18px}h1,h2,p{margin:0}h1{font-size:23px}h2{font-size:17px;margin-bottom:10px}small,summary{color:#557369}main{display:grid;grid-template-columns:1fr 1fr;gap:14px}div,details{background:white;padding:20px;border-radius:19px;min-width:0}article{background:#173e38;border-radius:19px;color:white;padding:20px;margin-bottom:14px}#disc{width:112px;height:112px;display:grid;place-items:center;border-radius:50%;background:#94bdba;border:10px double #ffffff66;box-shadow:0 0 0 5px #fff2;text-shadow:0 1px 5px #123;font-size:26px;font-weight:700}button,input,select{font:inherit;max-width:100%;accent-color:#12745c}button,select{border:none;border-radius:10px;padding:9px 13px;background:#e4efe8;color:#164538;cursor:pointer}button:active,button.active{background:#177a62;color:white}#stop{background:#ba323f;color:white;font-weight:bold}label{display:grid;grid-template-columns:6em 1fr 3em;gap:6px;margin:15px 0}input{min-width:0}output{text-align:right}section{flex-wrap:wrap;margin:8px 0}pre{max-height:200px;overflow:auto;background:#163e38;color:#ceffdd;padding:12px;border-radius:12px;font-size:13px;white-space:pre-wrap}details{margin:14px 0}summary{cursor:pointer;font-weight:bold}#msg{font-size:14px;color:#af4323;min-height:24px}#notes{display:grid;grid-template-columns:repeat(7,1fr);gap:5px;padding:0}#notes select{width:100%;padding:5px 0}#notes span{text-align:center;border-top:6px solid;border-radius:4px}button:disabled{opacity:.45}@media(max-width:700px){main{grid-template-columns:1fr}body{padding:12px}#disc{width:82px;height:82px;font-size:19px}article{padding:14px}h1{font-size:20px}}
</style>
<header><span><small id="board">RINGWOOD</small><h1>年轮读色唱机</h1></span><button id="stop" onclick="cmd('stop')">立即停止</button></header>
<article><span><b id="link">连接中</b><p id="rgb">RGB —</p><p id="drive">等待数据</p></span><span id="disc">—</span></article>
<main><div><h2>转盘</h2><section><button id="auto" onclick="cmd('auto')">有色自动</button><button id="manual" onclick="cmd('manual')">手动转动</button></section><span id="mot"></span><small id="motorInfo"></small></div>
<div><h2>音量与补光</h2><span id="aud"></span><small id="sensorInfo"></small></div></main>
<section><small id="nv">—</small><button onclick="cmd('save')">保存到音频板</button></section><p id="msg" role="status"></p>
<div><h2>七色音阶</h2><div id="notes"></div><small>颜色饱和度越高，发声越响。无色时自动模式停转，手动模式保持转动。</small></div>
<details><summary>白平衡与识别门限</summary>
<p>先调补光，再放置同材质白纸。保持读头距离固定，确认 C 未饱和后校准。</p>
<section><button onclick="cmd('white')">采集白纸</button><button onclick="cmd('reset')">重置白平衡</button></section>
<span id="cal"></span><input type="checkbox" id="invert" onchange="cmd('invert',+this.checked)"> 补光低电平有效
<p id="raw"></p></details>
<details id="logs"><summary>本板日志与同步</summary><p id="sync"></p><pre id="log"></pre><a href="/log" download="ring.log">保存日志</a></details>
<details><summary>本板 OTA 升级</summary><p id="target"></p><p>先停止转盘。选择对应的 .ota 文件，上传期间保持供电，重启后重新连接。</p>
<input type="file" accept=".ota" id="file"><button id="go">上传并重启</button><p id="result"></p></details>
<script>
const $=x=>document.getElementById(x),names=['红','橙','黄','绿','青','蓝','紫'],ns=['哆','来','咪','发','嗦','拉','西'],colors=['e94153','ff8937','ffcc33','40b872','09bec7','4070dc','9858d0'];
let busy=false,local='',hold=0,stopped=false;
function text(id,v){$(id).textContent=v}
async function post(path,body){
 const r=await fetch(path,{method:'POST',headers:{'X-Ring':'1'},body});let t=await r.text();if(!r.ok)throw Error(t);return t
}
async function cmd(k,v=0){hold=Date.now()+700;try{text('msg',await post('/control',new URLSearchParams({k,v})))}catch(e){text('msg',e.message)}}
const sliders=[['mot','speed','目标 RPM',1,33],['aud','volume','主音量 %',0,100],['aud','led','补光 %',0,100],['cal','sat','饱和度 %',5,95],['cal','floor','清光下限',1,15000]];
for(let [parent,k,name,min,max] of sliders)$(parent).insertAdjacentHTML('beforeend','<label>'+name+'<input id="'+k+'" type="range" min="'+min+'" max="'+max+'"><output id="'+k+'V"></output></label>');
for(let [,k] of sliders){$(k).oninput=()=>text(k+'V',$(k).value);$(k).onchange=()=>cmd(k,$(k).value)}
names.forEach((v,i)=>{let e=document.createElement('span');e.style.borderColor='#'+colors[i];e.innerHTML=v+'<br><select id="n'+i+'">'+ns.map((x,j)=>'<option value="'+j+'">'+x+'</option>').join('')+'</select>';$('notes').append(e);$('n'+i).onchange=()=>cmd('map',10*i+Number($('n'+i).value))})
let lastLog=0;
async function poll(){
 if(busy)return;
 try{
 let s=await (await fetch('/state',{signal:AbortSignal.timeout(2500)})).json();
 local=s.role=='A'?'音频板':'电机板';stopped=s.mode==1&&!s.motor;
 text('board','RINGWOOD / '+local);text('target','当前升级目标为'+local);
 text('link',s.online?(s.busy?'正在维护':s.mode==1?'已停止':s.mode==2?'双板在线 · 自动':'双板在线 · 手动'):'双板离线 · 请检查供电');
 let valid=s.role=='A'||s.online,b=valid?s.band:-1;
 text('rgb',valid?'RGB '+s.rgb.join(' / ')+'　C '+s.c:'等待读色');
 text('drive',s.role=='A'&&!s.online?'电机离线':!s.driver?'驱动故障':s.motor?'转动中':'转盘停止');
 text('disc',b<0?'—':names[b]+' '+ns[s.map[b]]);$('disc').style.background=b<0?'#789c98':'#'+colors[b];
 text('motorInfo',(!s.online&&s.role=='A')?'未连接':s.mag?'实测 '+(s.actual/10).toFixed(1)+' RPM':'无有效磁编码器反馈');
 text('sensorInfo',valid?((s.audio?'扬声器就绪':'音频故障')+'　'+(s.sensor?s.irq?'中断读色':'轮询读色':'未找到传感器')):'传感器离线');
 text('raw','原始 RGB '+s.raw.join('/')+'　H '+s.h+'°　饱和度 '+s.depth+'%');
 text('sync','本板运行 '+Math.floor(s.ms/1000)+' 秒，心跳往返 '+s.rtt+' ms，对端时差估计 '+s.offset+' ms');
 text('nv',!valid?'等待同步':s.pending?'同步中':s.saved?'配置已保存':'当前配置在内存中');
 for(let [i,k] of ['stop','auto','manual'].entries())$(k).classList.toggle('active',s.mode===i+1);
 if(valid&&Date.now()>hold&&!s.pending){
 for(let [,k] of sliders)if(document.activeElement!==$(k)){$(k).value=s[k];text(k+'V',s[k])}
 $('invert').checked=s.invert;s.map.forEach((v,i)=>{if(document.activeElement!==$('n'+i))$('n'+i).value=v})
 }
 if($('logs').open&&Date.now()-lastLog>2000){lastLog=Date.now();text('log',await (await fetch('/log')).text());$('log').scrollTop=1e6}
 }catch(e){text('link','页面失联 · 正在重试');stopped=false}
 finally{setTimeout(poll,500)}
}
$('go').onclick=async()=>{
 if(!stopped)return text('result','请先点击立即停止，等待状态更新');
 if(!$('file').files.length)return text('result','请选择文件');
 let f=new FormData();f.append('firmware',$('file').files[0]);busy=true;$('go').disabled=true;
 try{text('result','上传中…');text('result',await post('/ota',f))}catch(e){text('result',e.message)}
 finally{busy=false;$('go').disabled=false;setTimeout(poll,4000)}
};poll()
</script></html>)RING";
