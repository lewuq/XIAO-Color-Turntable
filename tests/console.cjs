// Run from the repository root with jsdom installed: node tests/console.cjs
const assert=require('node:assert/strict'),fs=require('node:fs'),{JSDOM}=require('jsdom');
const demo=fs.readFileSync('控制台演示.html','utf8'),page=fs.readFileSync('shared/page.h','utf8').split('R"RING(')[1].split(')RING"')[0];
const stub=demo.split('<script>')[1].split('</script>')[0]
async function check(role,html){
 const dom=new JSDOM(html,{runScripts:'dangerously',beforeParse(w){w.setTimeout=()=>0; w.AbortSignal=AbortSignal}})
 const w=dom.window,$=id=>w.document.getElementById(id);
 async function update(){await new Promise(res=>setImmediate(res));w.eval('hold=0'); await w.poll()}
 w.eval("sample.role='"+role+"'");await update()
 for(const [k,init,lo,hi] of [['speed',8,1,33],['volume',32,0,100],['led',65,0,100]]){
  const down=$(k+'Down'),up=$(k+'Up'),range=$(k);
  const expect=val=>{assert.equal(+$(k+'V').textContent,val);assert.equal(range.valueAsNumber,val);assert.equal(w.eval('sample.'+k),val)}
  expect(init);up.click();await update();expect(init+1);
  down.click();await update();expect(init);
  for(let i=0;i<8;i++)up.click();await update();expect(init+8)
  range.value=lo;range.onchange();await update();expect(lo);assert(down.disabled);down.click();await update();expect(lo);
  up.click();await update();expect(lo+1)
  range.value=hi;range.onchange();await update();expect(hi);assert(up.disabled)
  down.click();await update();expect(hi-1)
 }
 w.eval('sample.band=-1;sample.motor=0');await update()
 assert($('drive').textContent.includes('等待颜色'))
 w.eval("sample.band=3;sample.motor=1");await update()
 assert.equal($('drive').textContent,'转动中')
 $('lowDown').click();await update();assert.equal(w.eval('sample.low'),-1)
 $('roomDown').click();await update();assert.equal(w.eval('sample.room'),99)
 $('fxreset').click();await update();assert.equal(w.eval('sample.low'),0);assert.equal(w.eval('sample.room'),100)
 $('stop').click();await update()
 $('patch5').click();await update();assert.equal(w.eval('sample.style'),5);assert.equal($('hz0').value,'174.61')
 $('hz0').nextElementSibling.click();await update();assert.equal($('hz0').value,'175.61')
 assert(!$('hear2').disabled);assert($('memory').textContent.includes('PSRAM'))
 assert($('counters').textContent.includes('音频写入错误'))
 if(role=='S'){
  const file={slice:()=>({arrayBuffer:async()=>Uint8Array.from([82,87,49,65]).buffer})}
  Object.defineProperty($('file'),'files',{value:[file]})
  $('target').value='firmware';await $('go').onclick()
  assert($('result').textContent.includes('不匹配'))
  w.eval("window.fetch=async(path,o)=>{if(path==='/ota')window.formBody=o.body;return {ok:true,text:async()=>'OTA',json:async()=>sample}}")
  $('target').value='audio';await $('go').onclick()
  assert(w.formBody.has('audio'));assert(!w.formBody.has('firmware'))
 w.eval('sample.online=0');await update();assert($('ledUp').disabled&&$('speedDown').disabled)}
 dom.window.close();console.log('PASS '+role+' controls, EQ, note tuning, telemetry and OTA target checks')
}
(async()=>{await check('demo',demo);for(const role of ['S'])await check(role,page.replace('<script>','<script>'+stub+'</script><script>'))})().catch(e=>{console.error(e);process.exitCode=1})
