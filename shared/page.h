#pragma once
static const char PAGE[] PROGMEM=R"RING(<!doctype html><html lang="zh"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>年轮 · 读色唱机</title><style>
*{box-sizing:border-box}body{background:#f0f3ef;color:#1d3430;font:15px/1.6 system-ui;margin:auto;max-width:990px;padding:20px}header,section,article{display:flex;align-items:center;gap:10px;justify-content:space-between}header{margin:10px 0 18px}h1,h2,p{margin:0}h1{font-size:23px}h2{font-size:17px;margin-bottom:10px}small,summary{color:#557369}main{display:grid;grid-template-columns:1fr 1fr;gap:14px}div,details{background:white;padding:20px;border-radius:19px;min-width:0}article{background:#173e38;border-radius:19px;color:white;padding:20px;margin-bottom:14px}#disc{width:112px;height:112px;display:grid;place-items:center;border-radius:50%;background:#94bdba;border:10px double #ffffff66;box-shadow:0 0 0 5px #fff2;text-shadow:0 1px 5px #123;font-size:26px;font-weight:700}button,input,select{font:inherit;max-width:100%;accent-color:#12745c}button,select{border:none;border-radius:10px;padding:9px 13px;background:#e4efe8;color:#164538;cursor:pointer}button:active,button.active{background:#177a62;color:white}#stop{background:#ba323f;color:white;font-weight:bold}label{display:grid;grid-template-columns:6em 1fr 3em;gap:6px;margin:15px 0}input{min-width:0}output{text-align:right}section{flex-wrap:wrap;margin:8px 0}pre{max-height:200px;overflow:auto;background:#163e38;color:#ceffdd;padding:12px;border-radius:12px;font-size:13px;white-space:pre-wrap}details{margin:14px 0}summary{cursor:pointer;font-weight:bold}#msg{font-size:14px;color:#af4323;min-height:24px}#notes{display:grid;grid-template-columns:repeat(7,1fr);gap:5px;padding:0}#notes select{width:100%;padding:5px 0}#notes span{text-align:center;border-top:6px solid;border-radius:4px}button:disabled{opacity:.45}@media(max-width:700px){main{grid-template-columns:1fr}body{padding:12px}#disc{width:82px;height:82px;font-size:19px}article{padding:14px}h1{font-size:20px}}
#pitches{padding:0}.pitch{display:grid;grid-template-columns:65px minmax(135px,1fr) 108px 78px;gap:12px;padding:9px 0;border-top:1px solid #e1eee9;align-items:center}.pitch label{display:flex;gap:7px;margin:0;font-weight:700}.pitch input{width:100%;font:600 16px monospace;text-align:center;border:1px solid #c5dcd4;background:white;border-radius:8px;padding:8px 0}.pitch output{font:600 15px monospace;color:#157363}.pitch section{display:grid;grid-template-columns:37px 1fr 37px;margin:0;gap:4px}.pitch button{padding:8px 6px}.pitch button:disabled{opacity:.45}.pitch small{font-size:12px}.tuner{margin-top:14px}.tuner>small{display:block;margin:4px 0 10px}
@media(max-width:550px){body{padding:10px}.tuner{padding:12px}.pitch{grid-template-columns:48px 1fr 60px;gap:4px}.pitch label{gap:3px}.pitch output{grid-column:2;grid-row:2;text-align:center;font-size:12px}.pitch section{grid-template-columns:32px 1fr 32px}.pitch button{font-size:14px}.pitch input{font-size:15px}}
#presets{display:grid;grid-template-columns:repeat(auto-fit,minmax(88px,1fr));gap:7px}#presets button{padding:13px 5px;font-weight:600;border-radius:12px}#presets button.active{background:#175b51;color:white}#presets button.active:before{content:"♪ "}#patchName{font-weight:600;color:#176752}
.level{display:grid;grid-template-columns:40px minmax(0,1fr) 40px;gap:8px;align-items:center;margin:12px 0 16px}
.level label{display:block;grid-column:1 / 3;margin:0}
.level output{font-variant-numeric:tabular-nums;font-weight:600;text-align:center;color:#12745c}
.level input{width:100%;margin:0}
.level button{padding:0;height:40px;font:600 22px/1 system-ui;touch-action:manipulation}
.level button:disabled{opacity:.4}
#effects small{display:block;margin:6px 0}#logs p{color:#315447;margin-top:8px}
#logs pre{overflow-wrap:anywhere}#result{margin-top:8px}#target{max-width:100%}
</style>
<header><span><small id="board">RINGWOOD  /  STEP</small><h1>年轮读色唱机</h1></span><button id="stop" onclick="cmd('stop')">立即停止</button></header>
<article><span><b id="link">连接中</b><p id="rgb">RGB —</p><p id="drive">等待数据</p></span><span id="disc">—</span></article>
<main><div><h2>转盘</h2><section><button id="auto" onclick="cmd('auto')">有色自动</button><button id="manual" onclick="cmd('manual')">手动转动</button></section><span id="mot"></span><small id="motorInfo"></small></div>
<div><h2>音量与补光</h2><span id="aud"></span><section><span>播放音区</span><select id="octave" onchange="cmd('octave',+this.value)"><option value="0">基频 ×1</option><option value="1">高八度 ×2</option></select></section><small id="sensorInfo"></small></div></main>
<section><small id="nv">—</small><button onclick="cmd('save')">保存到音频板</button></section><p id="msg" role="status"></p>
<div><h2>七色音阶</h2><div id="notes"></div><small>自动模式遇到留白时，上一音延续 1.5 秒后淡出，连续无色超过 4 秒才停转。途中读到任一有效颜色就重新计时。停转后连续 2 帧同色自动启动。按「立即停止」后需手动恢复自动模式。</small></div>
<div class="tuner"><section><h2>♫ 声音预设</h2><span id="patchName">空灵</span></section>
<section id="presets"></section><small id="soundInfo"></small>
<small>切换预设会替换七个基频和音色，并回到原音区。颜色映射和主音量保持不变。</small></div>
<details id="effects"><summary>三段均衡 · 延迟与混响</summary>
<small>低、中、高频各可调 ±6 dB。延迟和混响按当前音色的原始效果缩放，100% 保留原声。</small>
<span id="eq"></span><button id="fxreset" onclick="cmd('fxreset')">恢复原始效果</button>
<small id="dsp"></small></details>
<div class="tuner"><section><h2>七音调频 · Hz</h2><button id="standard" onclick="cmd('standard')">恢复标准音阶</button></section>
<small>输入基频 65–2000 Hz，精确到 0.01 Hz。− / + 每次调整 1 Hz。右侧显示实际播放频率。恢复标准音阶会切回原音。</small>
<span id="pitches"></span><small id="listenHint">请先停止转盘再试听。</small></div>
<details><summary>白平衡与识别门限</summary>
<p>先调补光，再放置同材质白纸。保持读头距离固定，确认 C 未饱和后校准。浅色贴纸建议从 12% 开始，白纸应保持无音。</p>
<section><button onclick="cmd('white')">采集白纸</button><button onclick="cmd('reset')">重置白平衡</button></section>
<span id="cal"></span><input type="checkbox" id="invert" onchange="cmd('invert',+this.checked)"> 补光低电平有效
<p id="raw"></p><p id="reason"></p></details>
<details id="logs"><summary>双板日志与 UART 状态</summary>
<p id="sync"></p><p id="counters"></p><p id="memory"></p>
<pre id="log"></pre><a href="/log" download="ring.log">保存日志</a></details>
<details><summary>固件升级 · 两块板</summary>
<p>先点击立即停止。一次只选一块板，上传期间保持两板供电和接线。音频板经 UART 传输，需要几分钟。</p>
<section><label for="target">目标板</label><select id="target"><option value="firmware">电机板 · STEP.ota</option><option value="audio">音频板 · audio.ota</option></select></section>
<input type="file" accept=".ota" id="file"><button id="go">上传并重启目标板</button><p id="result" role="status"></p></details>
<script>
const $=x=>document.getElementById(x),names=['红','橙','黄','绿','青','蓝','紫'],ns=['哆','来','咪','发','嗦','拉','西'],colors=['e94153','ff8937','ffcc33','40b872','09bec7','4070dc','9858d0'];
let busy=false,hold=0,stopped=false,online=false;
function text(id,v){$(id).textContent=v}
async function post(path,body){
 const r=await fetch(path,{method:'POST',headers:{'X-Ring':'1'},body});let t=await r.text();if(!r.ok)throw Error(t);return t
}
async function cmd(k,v=0){hold=Date.now()+700;try{text('msg',await post('/control',new URLSearchParams({k,v})))}catch(e){text('msg',e.message)}}
const sliders=[['mot','speed','目标 RPM',1,33],['aud','volume','主音量 %',0,100],['aud','led','补光 %',0,100],['cal','sat','饱和度 %',5,95],['cal','floor','清光下限',1,15000]];
sliders.push(['eq','low','低频 dB',-6,6],['eq','mid','中频 dB',-6,6],['eq','high','高频 dB',-6,6],
 ['eq','echo','延迟 %',0,100],['eq','room','混响 %',0,100]);
const levels=new Map();
for(const [parent,k,name,min,max] of sliders){
 if(parent==='cal'){
  $(parent).insertAdjacentHTML('beforeend','<label>'+name+'<input id="'+k+'" type="range" min="'+min+'" max="'+max+'"><output id="'+k+'V"></output></label>');
  $(k).oninput=()=>text(k+'V',$(k).value);
  $(k).onchange=()=>cmd(k,$(k).value);
  continue;
 }
 const row=document.createElement('span');
 row.className='level';
 row.innerHTML='<label for="'+k+'">'+name+'</label><output for="'+k+'" id="'+k+'V">—</output>'+
  '<button type="button" disabled id="'+k+'Down" aria-label="'+name+' 减 1">−</button>'+
  '<input disabled id="'+k+'" type="range" step="1" min="'+min+'" max="'+max+'">'+
  '<button type="button" disabled id="'+k+'Up" aria-label="'+name+' 加 1">+</button>';
 $(parent).append(row);
 const input=$(k),down=$(k+'Down'),up=$(k+'Up');
 let sending=false,queued=null,ready=false;
 function draw(){
  const value=input.valueAsNumber;
  text(k+'V',ready?value:'—');
  down.disabled=!ready||value<=min;
  up.disabled=!ready||value>=max;
  input.disabled=!ready;
 }
 async function commit(){
  draw();
  // Keep rapid taps in order. Only the latest absolute target needs sending.
  queued=input.valueAsNumber;
  if(sending)return;
  sending=true;
  try{
   while(queued!==null&&ready){
    const target=queued;queued=null;
    await cmd(k,target);
   }
  }finally{sending=false;hold=Date.now()+700}
 }
 down.onclick=()=>{input.stepDown();commit()};
 up.onclick=()=>{input.stepUp();commit()};
 input.oninput=draw;
 input.onchange=commit;
 levels.set(k,(enabled,value,sync)=>{
  if(!enabled){ready=false;queued=null;draw();return}
  if(!ready||(!sending&&sync&&document.activeElement!==input))input.value=value;
  ready=true;draw();
 });
}
names.forEach((v,i)=>{let e=document.createElement('span');e.style.borderColor='#'+colors[i];e.innerHTML=v+'<br><select id="n'+i+'">'+ns.map((x,j)=>'<option value="'+j+'">'+x+'</option>').join('')+'</select>';$('notes').append(e);$('n'+i).onchange=()=>cmd('map',10*i+Number($('n'+i).value))})
const styles=['空灵','流行','古典','嘻哈','欧美','R&B','八音盒'];
const character=['D 大调五声 · 柔和起音，轻盈回声','G 大调五声 · 清晰短音','C 大调 · 标准音阶，温和泛音','A 蓝调音阶 · 短促低音','E 混合利底亚 · 明亮开放','F 小调 · 柔和长音','高音区五声 · 轻巧钟声'];
styles.forEach((name,i)=>{
 const button=document.createElement('button');button.textContent=name;
 button.id='patch'+i;button.disabled=true;
 button.onclick=()=>cmd('style',i);
 $('presets').append(button);
});
for(let i=0;i<7;i++){
 const id='hz'+i;
 const row=document.createElement('span');row.className='pitch';
 row.innerHTML='<label for="'+id+'">'+ns[i]+' <small>'+(i+1)+'</small></label><section><button disabled aria-label="'+ns[i]+' 减 1 Hz">−</button><input disabled type="number" inputmode="decimal" min="65" max="2000" step="0.01" id="'+id+'"><button disabled aria-label="'+ns[i]+' 加 1 Hz">+</button></section><output id="freq'+i+'">—</output><button disabled id="hear'+i+'">▶ 试听</button>';
 $('pitches').append(row);
 const input=$(id);
 function tune(delta){
  const hz=input.valueAsNumber;
  if(!Number.isFinite(hz)||hz<65||hz>2000){
   text('msg','请输入 65 至 2000 Hz');input.value=input.dataset.last;return;
  }
  const hundredths=Math.max(6500,Math.min(200000,Math.round(hz*100)+delta));
  input.value=(hundredths/100).toFixed(2);
  cmd(id,hundredths);
 }
 input.onchange=()=>tune(0);
 input.onkeydown=e=>{if(e.key==='Enter')input.blur()};
 input.previousElementSibling.onclick=()=>tune(-100);
 input.nextElementSibling.onclick=()=>tune(100);
 $('hear'+i).onclick=()=>cmd('listen',i);
}
let lastLog=0;
async function poll(){
 if(busy)return;
 try{
 let s=await (await fetch('/state',{signal:AbortSignal.timeout(2500)})).json();
 online=!!s.online;
 stopped=!s.busy&&!s.motor&&(!online||(!s.pending&&s.mode==1));
 text('board','RINGWOOD / STEP  ·  Ring-Audio');
 text('link',s.busy?'正在维护':!online?'UART 离线 · 检查 TX、RX 和共地':s.mode==1?'已停止':s.mode==2?'UART 在线 · 自动':'UART 在线 · 手动');
 let valid=online,b=valid?s.band:-1;
 text('rgb',valid?'RGB '+s.rgb.join(' / ')+'　C '+s.c:'等待读色');
 text('drive',!online?'电机已停 · 等待音频板':!s.driver?'驱动故障':s.motor?'转动中':s.mode==2&&b<0?'已停转 · 等待颜色':'转盘停止');
 text('disc',b<0?'—':names[b]+' '+ns[s.map[b]]);$('disc').style.background=b<0?'#789c98':'#'+colors[b];
 text('motorInfo',s.mag?'实测 '+(s.actual/10).toFixed(1)+' RPM':'无有效磁编码器反馈');
 text('sensorInfo',valid?((s.audio?'扬声器就绪':'音频故障')+'　'+(s.sensor?s.irq?'中断读色':'轮询读色':'未找到传感器')):'传感器离线');
 text('raw','原始 RGB '+s.raw.join('/')+'　H '+s.h+'°　饱和度 '+s.depth+'%');
 const cutoff=s.sat;
 let reason=!valid||!s.sensor?'无读数':s.c<s.floor?'光线过暗':s.c>=20300?'过曝':s.depth<cutoff?'饱和度不足':b<0?'等待颜色稳定':'有效颜色';
 text('reason',reason+'　启动 ≥ '+s.sat+'%　低于 ' +cutoff+'% 持续超过 4 秒停转');
 const kib=n=>Math.round(n/1024)+' KiB';
 text('sync','STEP 已运行 '+Math.floor(s.ms/1000)+' 秒 · '+(online?'UART 往返 '+s.rtt+' ms · 对端时差估计 '+s.offset+' ms':'UART 未连接'));
 text('counters','电机板断联 '+s.drops+' 次，坏帧 '+s.bad+(online?' · 音频板断联 '+s.remoteDrops+' 次，坏帧 '+s.remoteBad+' · 读色帧 '+s.frame+' · I²C 错误 '+s.ioErrors+' · 音频写入错误 '+s.pcmErrors:''));
 text('memory','电机板内部剩余 '+kib(s.stepHeap)+(online?' · 音频板内部剩余 '+kib(s.heap)+'，最低 '+kib(s.minHeap)+'，最大连续块 '+kib(s.largest)+'，PSRAM 剩余 '+kib(s.psram):''));
 text('dsp',!online?'等待音频板':!s.audio?'音频未就绪':s.external===1?'延迟缓存使用 PSRAM':s.external===2?'延迟缓存使用内部 RAM':'延迟缓存不可用，仅输出干声');
 text('nv',!valid?'等待同步':s.pending?'同步中':s.saved?'配置已保存':'当前配置在内存中');
 for(let [i,k] of ['stop','auto','manual'].entries())$(k).classList.toggle('active',s.mode===i+1);
 const tunable=valid&&s.tunable&&!s.busy;
 for(const button of document.querySelectorAll("button[onclick^='cmd']:not(#stop)"))button.disabled=!tunable;
 for(const id of ['auto','manual','fxreset','invert','sat','floor'])$(id).disabled=!tunable;
 for(let j=0;j<7;j++)$('n'+j).disabled=!tunable;
 styles.forEach((name,i)=>{
  const b=$('patch'+i);b.disabled=!tunable;
  b.classList.toggle('active',tunable&&i===s.style);b.setAttribute('aria-pressed',String(!!tunable&&i===s.style));
 });
 text('patchName',tunable?styles[s.style]+(s.custom?' · 已微调':''):'等待同步');
 text('soundInfo',tunable?character[s.style]:'');
 const hear=tunable&&s.audio&&s.mode==1&&(!s.online||!s.motor);
 $('standard').disabled=$('octave').disabled=!tunable;
 text('listenHint',!tunable?'请检查双板连接和固件版本':hear?'试听 0.85 秒，音量上限 30%，转盘保持停止。':'请先点击立即停止再试听。');
 s.hz100.forEach((v,i)=>{
  const input=$('hz'+i);
  input.disabled=input.previousElementSibling.disabled=input.nextElementSibling.disabled=!tunable;
  $('hear'+i).disabled=!hear;
  text('freq'+i,tunable?(v*(s.octave?2:1)/100).toFixed(2)+' Hz':'—');
  if(tunable&&Date.now()>hold&&!s.pending&&document.activeElement!==input){
   input.dataset.last=input.value=(v/100).toFixed(2);
  }
 });
 for(const [k,render] of levels)render(valid&&!s.busy,s[k],Date.now()>hold&&!s.pending);
 if(valid&&Date.now()>hold&&!s.pending){
 for(let [,k] of sliders)if(!levels.has(k)&&document.activeElement!==$(k)){$(k).value=s[k];text(k+'V',s[k])}
 if(document.activeElement!==$('octave'))$('octave').value=s.octave;
 $('invert').checked=s.invert;s.map.forEach((v,i)=>{if(document.activeElement!==$('n'+i))$('n'+i).value=v})
 }
 if($('logs').open&&Date.now()-lastLog>2000){lastLog=Date.now();text('log',await (await fetch('/log')).text());$('log').scrollTop=1e6}
 }catch(e){
  for(const render of levels.values())render(false);
  for(const el of document.querySelectorAll('button:not(#stop):not(#go), main select, #notes select, .pitch input'))el.disabled=true;
  text('link','页面失联 · 正在重试');online=stopped=false
 }
 finally{if(!busy)setTimeout(poll,500)}
}
$('go').onclick=async()=>{
 if(busy)return;
 if(!stopped)return text('result','请先点击立即停止，等待状态更新');
 if(!$('file').files.length)return text('result','请选择文件');
 const target=$('target').value,file=$('file').files[0];
 if(target==='audio'&&!online)return text('result','请先连接音频板 UART');
 const header=new Uint8Array(await file.slice(0,4).arrayBuffer());
 if(String.fromCharCode(...header)!==(target==='audio'?'RW1A':'RW1S'))return text('result','文件和目标板不匹配');
 let f=new FormData();f.append(target,file);busy=true;$('go').disabled=$('target').disabled=true;
 try{text('result',target==='audio'?'正在经 UART 写入音频板，请保持页面打开…':'正在写入电机板…');text('result',await post('/ota',f))}catch(e){text('result',e.message)}
 finally{busy=false;$('go').disabled=$('target').disabled=false;setTimeout(poll,4000)}
};poll()
</script></html>)RING";
