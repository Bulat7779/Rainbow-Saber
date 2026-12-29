#pragma once
// The control page is embedded in the firmware.
static const char PANEL[] PROGMEM = R"RSWEB(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#090c12"><meta name="apple-mobile-web-app-capable" content="yes">
<title>Rainbow Saber</title>
<style>
*{box-sizing:border-box}body{margin:0;color:#f5f7fb;background:#090c12;font:15px system-ui,sans-serif;color-scheme:dark}
main{width:min(100%,520px);margin:auto;padding:20px 16px max(24px,env(safe-area-inset-bottom))}
header,.row,.battery,.tools{display:flex;align-items:center;justify-content:space-between;gap:8px}
h1,h2,p{margin:0}h1{font-size:19px;font-style:italic;letter-spacing:-.7px}h1:before{display:inline-block;content:"";width:20px;height:15px;transform:skew(-20deg);background:linear-gradient(90deg,#38edff 26%,transparent 26% 37%,#8373ff 37% 63%,transparent 63% 74%,#ff657e 74%);margin-right:10px}
h2{font-size:21px;letter-spacing:-.5px}.muted,small,footer{font-size:12px;color:#a6afc0}
#link{color:#f5bf69;font-size:12px}#link:before{content:'●';margin-right:6px}#link.live{color:#68f7bb}
.battery{margin:19px 0 12px;font-variant-numeric:tabular-nums}.track{flex:1;background:#242a36;height:6px;border-radius:6px;max-width:185px;overflow:hidden}
#fill{height:100%;background:#68f7bb}#alert{color:#ffc077;font-size:13px;line-height:1.5}
section{margin:14px 0;background:linear-gradient(135deg,#171e29,#11151f 65%);border:1px solid #29313e;border-radius:22px;padding:15px 16px 16px;position:relative;overflow:hidden}
button,input{font:inherit;touch-action:manipulation;cursor:pointer}button{border:none;background:#242c3a;color:#ecf0fa;border-radius:12px;padding:0;min-height:44px}
button:disabled,input:disabled{opacity:.5;cursor:default}button:active{transform:scale(.97)}
.switch{display:flex;align-items:center;gap:9px;padding:0 12px;min-width:98px;justify-content:space-between;font-size:13px;font-weight:600;border-radius:24px}
.switch:after{content:'';height:14px;width:14px;background:currentColor;border-radius:50%}
.switch[aria-pressed=true]{color:#090c12;background:var(--ink)}
.strip{height:5px;margin:12px 1px 9px;border-radius:5px;background:var(--paint);box-shadow:0 0 15px var(--ink)}
#c .strip{background:repeating-linear-gradient(90deg,transparent 0 10px,#141923 10px 14px),var(--paint)}
.palette{display:grid;grid-template-columns:repeat(8,1fr);margin:2px -4px 8px}
.palette button,.custom{background:none;display:grid;place-items:center;position:relative}
.palette button:before,.custom span{content:'';display:grid;place-items:center;background:var(--sw);width:27px;height:27px;border-radius:50%}
.palette [aria-pressed=true]:before,.custom.selected span{outline:2px solid #fff;outline-offset:3px}
.custom span{background:conic-gradient(#ff5446,#ffe471,#2affad,#1bc5ff,#bd60ff,#ff5446);font-size:18px;color:black;font-weight:700}
.custom input{position:absolute;inset:0;width:100%;height:100%;opacity:0}
.custom:focus-within span{outline:2px solid white;outline-offset:3px}
.tools{font-size:13px;color:#c1cada}.tools output{color:white;font-weight:600;min-width:42px;text-align:right}
input[type=range]{width:100%;height:38px;accent-color:var(--ink);margin:0}
.modes{display:grid;grid-template-columns:repeat(4,1fr);gap:5px}.modes button{min-width:0;font-size:clamp(11px,3.2vw,13px);color:#bfcbdd}
.modes [aria-pressed=true]{color:var(--ink);background:#0b0f16;box-shadow:inset 0 0 0 1px var(--ink)}
#stop{width:100%;height:49px;color:#ffc6cb;font-weight:600;border:1px solid #5a313d;background:#25161e}
footer{line-height:1.6;text-align:center;margin-top:12px}
@media(max-width:360px){main{padding:14px 10px}section{padding:12px}.palette button:before,.custom span{width:23px;height:23px}}
</style></head>
<body><main>
<header><h1>Rainbow Saber</h1><span id="link" role="status">Connecting</span></header>
<div class="battery"><small>Battery</small><div class="track"><div id="fill"></div></div><b id="pct">—</b><small id="volts">— V</small></div>
<p id="alert" role="status"></p><div id="zones"></div>
<button id="stop" disabled>Lights off</button>
<footer>Charge is estimated from voltage.<br>Use the physical switch to disconnect power.</footer>
</main><script>
'use strict';
const $=id=>document.getElementById(id);
const demo=location.protocol==='file:' || location.pathname.endsWith('/Demo.html');
const swatches=['FF364B','FF701F','FFCC32','35EA92','19DBFF','9862FF','FFFFFF'];
const names=['Red','Orange','Yellow','Green','Blue','Violet','White'];
let data={bOn:1,bColor:'19DBFF',bLevel:55,bMode:0,cOn:1,cColor:'FF701F',cLevel:55,cMode:3,mv:3910,pct:66,ready:1,trip:0,pwm:1};
let linked=demo, busy=false, queue={}, dragging='', notice='', stopping=false, stopFailed=false;
const ui={};
for(const id of ['b','c']){
 const label=id==='b'?'Blade':'Chain';
 const el=document.createElement('section'); el.id=id;
 el.innerHTML='<div class="row"><h2>'+label+'</h2><button class="switch" aria-label="'+label+'"></button></div><div class="strip"></div><div class="palette"></div><div class="tools"><span>Brightness</span><output></output></div><input type="range" min="1" max="100" aria-label="Brightness • '+label+'"><div class="modes"></div>';
 $('zones').append(el);
 const get=s=>el.querySelector(s), pal=get('.palette'), power=get('.switch'), range=get('[type=range]'), out=get('output');
 power.onclick=()=>send(id+'On',1-data[id+'On']);
 const colors=swatches.map((hex,i)=>{
  const btn=document.createElement('button');btn.style.setProperty('--sw','#'+hex);
  btn.setAttribute('aria-label',names[i]);btn.onclick=()=>send(id+'Color',hex);pal.append(btn);return btn;
 });
 const custom=document.createElement('label');
 custom.className='custom';custom.innerHTML='<span>+</span><input type="color" aria-label="Custom color • '+label+'">';pal.append(custom);
 const picker=get('[type=color]');
 picker.onchange=()=>send(id+'Color',picker.value.slice(1).toUpperCase());
 range.oninput=()=>{dragging=id;out.textContent=range.value+' %'};
 range.onchange=()=>{dragging='';send(id+'Level',Number(range.value))};
 range.onpointercancel=range.onblur=()=>{if(dragging===id){dragging='';paint()}};
 const modes=['Color','Rainbow','Pulse',id==='b'?'Sparks':'Ember'].map((m,i)=>{
  const btn=document.createElement('button');btn.textContent=m;
  btn.onclick=()=>send(id+'Mode',i);get('.modes').append(btn);return btn;
 });
 ui[id]={el,power,range,out,colors,modes,picker,custom};
}
function paint(){
 $('link').textContent=demo?'Demo':linked?'Online':'Offline';
 $('link').className=linked&&!demo?'live':'';
 const valid=linked&&data.pct>=0;
 $('pct').textContent=valid?'≈ '+data.pct+' %':'—';
 $('fill').style.width=(valid?data.pct:0)+'%';
 $('fill').style.background=data.pct<20?'#ff785f':'#68f7bb';
 $('volts').textContent=valid?(data.mv/1000).toFixed(2)+' V':'— V';
 $('alert').textContent=demo?'Preview mode. Battery readings and controls are simulated.':
 stopping?'Turning lights off…':
 stopFailed?'Shutdown unconfirmed. Check the lights and switch off S0.':
 !linked?'Connect to the board Wi-Fi. Retrying…':
 !data.pwm?'RGB output error. Disconnect power.':
 !valid?'Invalid reading. Check the GPIO34 divider.':
 data.trip?'Protection triggered. Turn off power and check the battery.':
 !data.ready?'Low voltage. Controls locked.':notice;
 $('stop').disabled=!linked||stopping;
 for(const id of ['b','c']){
  const {el,power,range,out,colors,modes,picker,custom}=ui[id];
  const hex=data[id+'Color'], on=!!data[id+'On'], mode=data[id+'Mode'];
  const rgb=hex.match(/../g).map(s=>parseInt(s,16));
  const readable=rgb.reduce((l,v,i)=>l+v*[.21,.72,.07][i],0)>=145?'#'+hex:
    'rgb('+rgb.map(v=>Math.round(140+.45*v)).join(',')+')';
  const ink=mode===3&&id==='c'?'#ff8735':mode===1?'#98acff':readable;
  el.style.setProperty('--ink',ink); el.style.setProperty('--paint',mode===1?'linear-gradient(90deg,#f36,#fc4,#2fa,#39f,#d5f)':'#'+(mode===3&&id==='c'?'FF8735':hex));
  el.querySelector('.strip').style.opacity=on?String(.35+.0065*data[id+'Level']):'.15';
  el.querySelectorAll('button,input').forEach(e=>e.disabled=!linked||stopping);
  power.disabled=!linked||stopping||(!on&&!data.ready);
  power.textContent=!linked?'—':on?'On':'Off';
  power.setAttribute('aria-pressed',String(linked&&on));
  if(dragging!==id){range.value=data[id+'Level'];out.textContent=range.value+' %'}
  if(document.activeElement!==picker) picker.value='#'+hex;
  custom.classList.toggle('selected',!swatches.includes(hex)&&mode===0);
  colors.forEach((b,i)=>b.setAttribute('aria-pressed',String(swatches[i]===hex&&mode===0)));
  modes.forEach((b,i)=>b.setAttribute('aria-pressed',String(mode===i)));
 }
}
function send(key,value){
 if(!linked||stopping)return;
 if(key==='off'){queue={};dragging='';stopping=!demo;paint()}
 // Move replaced commands to the end. Color resets Mode on the device.
 delete queue[key];
 queue[key]=value;
 if(demo){
   if(key==='off')data.bOn=data.cOn=0;
   else {data[key]=value;if(key.endsWith('Color'))data[key[0]+'Mode']=0}
   queue={};paint();return;
 }
 sync();
}
async function sync(){
 if(demo||busy)return;
 busy=true;
 const key=Object.keys(queue)[0], value=queue[key];
 if(key)delete queue[key];
 const ctl=new AbortController(),timer=setTimeout(()=>ctl.abort(),3000);
 try{
  const res=await fetch(key?'/set':'/state',{cache:'no-store',signal:ctl.signal,...(key?{
   method:'POST',headers:{'X-Saber':'1','Content-Type':'application/x-www-form-urlencoded'},body:key+'='+encodeURIComponent(value)
  }:{})});
  if(!res.ok&&res.status!==409)throw Error();
  const next=await res.json();
  if(!Number.isInteger(next.mv)||!('cColor' in next))throw Error();
  data=next;linked=true;notice=res.status===409?'Controls locked.':'';
  if(key==='off'||(!data.bOn&&!data.cOn))stopFailed=false;
 }catch(e){
  linked=false;dragging='';
  if(key==='off')stopFailed=true;
  // Preserve a pending blackout even if the request ahead of it failed.
  queue=queue.off?{off:1}:{};
 }finally{
  if(key==='off')stopping=false;
  clearTimeout(timer);busy=false;paint();if(Object.keys(queue).length)sync()
 }
}
$('stop').onclick=()=>send('off',1);
paint();sync();setInterval(()=>{if(!document.hidden)sync()},1500);
document.addEventListener('visibilitychange',()=>{if(!document.hidden)sync()});
</script></body></html>)RSWEB";
