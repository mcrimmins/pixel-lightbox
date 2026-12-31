// The web pages, stored in flash. PAGE_HOME is the normal page, PAGE_SETUP is shown on the setup network.
#pragma once
#include <Arduino.h>

#define PAGE_STYLE R"css(<meta name=viewport content="width=device-width,initial-scale=1"><style>
:root{color-scheme:light dark;--bg:#f4f5f7;--card:#fff;--ink:#1c2230;--soft:#5b6475;--line:#d5dae3;--go:#1f5fbf;--ok:#1d7a3e;--bad:#b3261e}
@media(prefers-color-scheme:dark){:root{--bg:#12151c;--card:#1c212b;--ink:#eceff5;--soft:#a3adbf;--line:#343c4b;--go:#8ab4f8;--ok:#7fd49b;--bad:#ff9d95}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.5 system-ui,sans-serif}
main{max-width:34rem;margin:0 auto;padding:1.25rem 1rem 3rem}h1{font-size:1.4rem;margin:0}h2{font-size:1.05rem;margin:0 0 .6rem}
section{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:1rem;margin-top:1rem}
#clock{font-size:2.6rem;font-weight:600;line-height:1.2;font-variant-numeric:tabular-nums}
dl{display:grid;grid-template-columns:auto 1fr;gap:.3rem 1rem;margin:0}dt{color:var(--soft)}dd{margin:0;text-align:right;overflow-wrap:anywhere}
label{display:block;margin:.8rem 0 .25rem;font-weight:500}input,select,button{font:inherit;width:100%;padding:.65rem;border-radius:8px;border:1px solid var(--line);background:var(--bg);color:var(--ink)}
button{background:var(--go);color:var(--card);border:0;font-weight:600;margin-top:1rem;cursor:pointer}button.alt{background:none;color:var(--go);border:1px solid var(--line)}button:disabled{opacity:.5}
.hint{color:var(--soft);font-size:.9rem;margin:.3rem 0 0}.ok{color:var(--ok)}.bad{color:var(--bad)}[role=status]{min-height:1.5em;margin:.8rem 0 0;font-weight:500}progress{width:100%;margin-top:.8rem}
.row{display:grid;grid-template-columns:1fr 1.5fr;gap:.4rem .5rem;padding:.7rem 0;border-bottom:1px solid var(--line)}.row div{grid-column:1/3;display:flex;gap:.6rem;align-items:center}.row div span{white-space:nowrap;font-size:.9rem;color:var(--soft);min-width:2.6rem}.row button{margin:0;width:auto;padding:.4rem .8rem}
#see{display:block;width:100%;max-width:18rem;margin:0 auto;border-radius:10px;background:#000;aspect-ratio:1}input[type=range]{padding:0;accent-color:var(--go)}input[type=color]{height:2.8rem;padding:.25rem}
.tick{display:flex;gap:.6rem;align-items:center;font-weight:400}.tick input{width:1.2rem;height:1.2rem;flex:none}.two{display:grid;grid-template-columns:1fr 1fr;gap:0 1rem}summary{cursor:pointer;font-weight:500;margin-top:1rem}
</style>)css"

static const char PAGE_HOME[] PROGMEM = R"html(<!doctype html><html lang=en><head><meta charset=utf-8><title>Lightbox</title>)html" PAGE_STYLE R"html(</head><body><main>
<h1>Lightbox</h1>
<section><div id=clock>--:--</div><div id=date class=hint></div></section>
<section><h2>Matrix</h2><canvas id=see width=320 height=320 role=img aria-label="What the matrix is showing"></canvas><p class=hint id=live style="text-align:center">Connecting…</p>
<label class=tick><input id=on type=checkbox> Matrix on</label>
<label for=bright>Brightness <output id=bv></output></label><input id=bright type=range min=4 max=100 step=1>
<label class=tick><input id=auto type=checkbox> Dim by itself when the room is dark</label>
<label for=scene>Showing</label><select id=scene></select><p class=hint id=nx></p><button id=resume class=alt hidden>Go back to the schedule now</button><p class=bad id=heat style="font-weight:600;margin:.6rem 0 0"></p><div id=artpick hidden><label for=art>Which drawing</label><select id=art><option value=255>All of them in turn</option></select></div>
<button id=skip class=alt hidden>Next animation</button>
<details><summary>What's in the mix</summary><p class=hint>Played in random order. None comes up again until all have had a turn.</p><label for=mixs>Each one stays for</label><select id=mixs><option value=30>30 seconds</option><option value=60>1 minute</option><option value=120>2 minutes</option><option value=300>5 minutes</option><option value=900>15 minutes</option></select><div id=mixb class=two style="margin-top:.4rem"></div></details>
<label class=tick><input id=festive type=checkbox> Dress up for holidays</label>
<details><summary>Clock colors</summary><div class=two><div><label for=hour id=hl>Hours</label><input id=hour type=color></div><div><label for=minute id=ml>Minutes</label><input id=minute type=color></div></div>
<label class=tick><input id=drift type=checkbox> Let the colors change slowly</label></details>
<details><summary>Picture sideways or backwards?</summary><label for=turn>Turn the picture</label><select id=turn><option value=0>Not turned</option><option value=1>A quarter turn right</option><option value=2>Upside down</option><option value=3>A quarter turn left</option></select>
<label class=tick><input id=mirror type=checkbox> Mirror it</label></details><p id=lmsg role=status></p></section>
<section><h2>Weather</h2><div id=wnow style="font-size:1.4rem;font-weight:600">Getting the weather…</div><p class=hint id=wmore></p><p class=bad id=walert style="font-weight:600;margin:.4rem 0 0"></p><dl id=days style="margin-top:.6rem"></dl><p class=hint id=wbad></p>
<label class=tick><input id=alerts type=checkbox> Show serious alerts over other pictures</label>
<details><summary>Weather screens</summary><p class=hint>What the weather picture goes through. Some only appear when they matter.</p><div id=wxs></div></details>
<details><summary>Place and contact</summary><div class=two><div><label for=lat>Latitude</label><input id=lat></div><div><label for=lon>Longitude</label><input id=lon></div></div>
<label for=contact>Contact email (optional)</label><input id=contact type=email maxlength=63 autocomplete=email><p class=hint>The National Weather Service asks programs to say who to contact if they cause trouble. It is sent only to them.</p><button id=move class=alt>Save</button><p id=wmsg role=status></p></details></section>
<section><h2>Daily schedule</h2><label class=tick><input id=plan type=checkbox> Follow the schedule</label><p class=hint>Anything you pick by hand stays until the next start time.</p>
<div id=rows></div><button id=add class=alt>Add a time</button><button id=keep>Save the schedule</button><button id=std class=alt>Go back to the standard schedule</button><p id=plmsg role=status></p></section>
<section><h2>Pixel art</h2><p class=hint>Draw a picture, turn a photo into one, or add a GIF, and keep it on the lightbox.</p><button id=draw class=alt>Draw or add a GIF</button></section>
<section><h2>Pong</h2><p class=hint>Your phone is the paddle and the game is on the lightbox. A second phone can join.</p><button id=pong class=alt>Play Pong</button></section>
<section><h2>Sensors</h2><dl id=sens></dl></section>
<section><h2>Status</h2><dl id=info></dl><p id=note class=hint></p><details id=hist><summary>History</summary><dl id=hrows></dl></details></section>
<section><h2>Matrix power</h2><p class=hint>The matrix dims itself to stay under this limit. Raise it one step at a time, and check that no wire or plug gets warm during the white test.</p>
<label for=limit>Limit</label><select id=limit><option value=1000>1 A</option><option value=1500>1.5 A</option><option value=2000>2 A</option><option value=2500>2.5 A</option><option value=3000>3 A</option></select>
<label for=pw2>Update password</label><input id=pw2 type=password autocomplete=current-password><button id=lim class=alt>Save the limit</button>
<button id=test class=alt>White test for 1 minute</button><p id=pmsg role=status></p></section>
<section><h2>Update the firmware</h2>
<form id=f><label for=file>Firmware file (.bin)</label><input id=file type=file accept=.bin required>
<label for=pw>Update password</label><input id=pw type=password autocomplete=current-password required>
<button id=go>Upload and restart</button><progress id=bar max=100 value=0 hidden></progress>
<p id=msg role=status></p></form>
<p class=hint>If a new version crashes or can't get online, the lightbox goes back to the old one by itself.</p></section>
<section><h2>Restart</h2><p class=hint>Uses the same update password as above.</p><button id=re class=alt>Restart the lightbox</button><p id=remsg role=status></p></section>
<script>
const $=i=>document.getElementById(i);let last=null,busy=false;$('pong').onclick=()=>location.href='/pong';
function row(k,v,to){const a=document.createElement('dt'),b=document.createElement('dd');a.textContent=k;b.textContent=v;$(to||'info').append(a,b)}
function ago(s){const d=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);return(d?d+' d ':'')+(d||h?h+' h ':'')+m+' min'}
let ver='';async function load(){try{const c=new AbortController(),t=setTimeout(()=>c.abort(),4000);const s=await(await fetch('/api/status',{signal:c.signal,cache:'no-store'})).json();clearTimeout(t);last=s;
if(ver&&s.version!==ver){try{sessionStorage.setItem('new',s.version)}catch(e){}location.reload();return new Promise(()=>{})}ver=s.version;
$('clock').textContent=s.time||'Setting clock…';$('date').textContent=s.date;$('info').textContent='';$('sens').textContent='';row('Inside the box',s.tempF==null?'--':s.tempF+' °F','sens');row('Light',s.lux==null?'--':s.lux+' lux','sens');row('Sound',s.soundDb==null?'--':'about '+s.soundDb+' dB','sens');
row('Version',s.version);row('Wi-Fi',s.ssid+' ('+s.rssi+' dBm)');row('Address',s.ip);row('Running for',ago(s.uptime));row('Last start',s.reset);row('Free memory',Math.round(s.heap/1024)+' KB (lowest '+Math.round(s.heapMin/1024)+' KB)');
lights(s.light);$('note').textContent=s.trial?'New version on trial. It is kept after a minute of running well.':s.undone?'The last update did not work and was undone.':'';return s}
catch(e){$('note').textContent='Not answering. Trying again…';return null}}
setInterval(()=>{if(!busy)load()},5000);load();
let touched=0,testing=false;const mine=()=>Date.now()-touched<2500,ticks=['on','auto','drift','mirror','plan','alerts','festive'],picks=['bright','scene','hour','minute','turn','art','mixs'];
const SC=['Big clock','Time and temperature','Weather','Starfield','Plasma','Fire','Color rain','Game of life','Mix of animations','Nightlight','Nothing (dark)','Sound bars','Sound pulse','My pixel art','Holiday or season','Aurora','Ocean waves','Clouds','Kaleidoscope','Lava lamp','Ripples','Fireflies','Bouncing balls','Sparkles','Fireworks','Tunnel','Planets','Fish tank','Falling sand','Snake','Maze','Helix','Green code'],MIX=[3,15,4,14,16,5,17,6,18,7,19,20,21,22,23,24,25,26,27,28,29,30,31,32],ORDER=[0,1,2,8,14,13,11,12,15,16,17,3,19,20,21,26,27,4,5,6,18,25,22,23,24,28,29,30,31,32,7,9,10],fill=s=>ORDER.forEach(i=>s.add(new Option(SC[i],i)));fill($('scene'));
$('draw').onclick=()=>location.href='/draw';fetch('/api/art',{cache:'no-store'}).then(r=>r.json()).then(a=>{const v=$('art').value;a.list.forEach(d=>$('art').add(new Option(d.name,d.slot)));$('art').value=artNow??v}).catch(()=>{});let artNow=null;
const WX=['Time and temperature','Weather now','High and low','Temperature for the next 16 hours','Chance of rain, from 20%','Wind, from 15 mph','Freeze tonight, at 32 °F or below','Dew point, in monsoon season','Next sunrise or sunset','Moon'];
WX.forEach((n,i)=>{const l=document.createElement('label'),c=document.createElement('input');l.className='tick';c.type='checkbox';c.id='wx'+i;c.onchange=()=>{let m=0;WX.forEach((_,k)=>{if($('wx'+k).checked)m|=1<<k});put({wx:m})};l.append(c,' '+n);$('wxs').append(l)});
MIX.forEach((n,i)=>{const l=document.createElement('label'),c=document.createElement('input');l.className='tick';c.type='checkbox';c.id='mx'+i;c.onchange=()=>{let m=0;MIX.forEach((_,k)=>{if($('mx'+k).checked)m+=2**k});if(!m){c.checked=true;return}put({mix:m})};l.append(c,' '+SC[n]);$('mixb').append(l)});$('skip').onclick=()=>put({skip:1});
$('resume').onclick=async()=>{await put({resume:1});touched=0;$('resume').hidden=true;setTimeout(load,500)};
const clk=m=>(Math.floor(m/60)%12||12)+':'+String(m%60).padStart(2,'0')+(m<720?' AM':' PM');
function planRow(p){const d=document.createElement('div'),t=document.createElement('input'),s=document.createElement('select'),b=document.createElement('div'),r=document.createElement('input'),o=document.createElement('span'),x=document.createElement('button');
d.className='row';t.type='time';t.value=String(Math.floor(p[0]/60)).padStart(2,'0')+':'+String(p[0]%60).padStart(2,'0');t.setAttribute('aria-label','Start time');fill(s);s.value=p[1];s.setAttribute('aria-label','What to show');r.type='range';r.min=4;r.max=100;r.value=p[2];r.setAttribute('aria-label','Brightness');o.textContent=p[2]+'%';r.oninput=()=>o.textContent=r.value+'%';x.textContent='Remove';x.className='alt';x.type='button';x.onclick=()=>d.remove();b.append(r,o,x);d.append(t,s,b);$('rows').append(d)}
function rows(l){$('rows').textContent='';l.forEach(planRow)}
async function getPlan(){try{rows(await(await fetch('/api/plan',{cache:'no-store'})).json())}catch(e){setTimeout(getPlan,3000)}}getPlan();
$('add').onclick=()=>planRow([720,0,50]);
async function savePlan(o){try{const r=await fetch('/api/plan',{method:'POST',headers:{'X-Lightbox':'1'},body:new URLSearchParams(o)});if(!r.ok)return say('plmsg',await r.text(),'bad');rows(await r.json());$('plan').checked=true;say('plmsg','Schedule saved.','ok');touched=0;setTimeout(load,600)}catch(e){say('plmsg','No answer. Try again.','bad')}}
$('keep').onclick=()=>{const l=[...$('rows').children].map(d=>{const i=d.querySelectorAll('input'),[h,m]=i[0].value.split(':');return(+h*60+ +m)+':'+d.querySelector('select').value+':'+i[1].value});if(l.some(v=>v.startsWith('NaN')))return say('plmsg','Every line needs a start time.','bad');savePlan({items:l.join(';')})};$('std').onclick=()=>savePlan({standard:1});
$('hist').ontoggle=async()=>{if(!$('hist').open)return;try{const l=await(await fetch('/api/history',{cache:'no-store'})).json();$('hrows').textContent='';for(const e of l)row(e[0]?new Date(e[0]*1000).toLocaleString([],{month:'short',day:'numeric',hour:'numeric',minute:'2-digit'}):'(clock not set)',e[1],'hrows')}catch(e){}};
try{const v=sessionStorage.getItem('new');if(v){sessionStorage.removeItem('new');say('msg','Back online, running version '+v+'.','ok')}}catch(e){}
let filled=false;
async function wx(o){try{const r=await fetch('/api/weather',o||{cache:'no-store'});if(!r.ok){say('wmsg',await r.text(),'bad');return false}const w=await r.json();$('wnow').textContent=w.ok?w.temp+' °F, '+w.text:w.problem?'No weather right now':'Getting the weather…';
$('wmore').textContent=w.ok?w.place+' (station '+w.station+')'+(w.wind>=0?' · Wind '+w.wind+' mph':'')+(w.humidity>=0?' · Humidity '+w.humidity+'%':''):'';$('walert').textContent=w.alerts.join(' · ');$('wbad').textContent=w.problem?w.problem+'. It keeps trying by itself.':'';
$('days').textContent='';for(const d of w.days)row(d[0],d[1]+' °F, '+d[2]+(d[3]?' ('+d[3]+'% rain)':''),'days');if(!filled||o){filled=true;$('lat').value=w.lat;$('lon').value=w.lon;$('contact').value=w.contact}return true}catch(e){return false}}
$('move').onclick=async()=>{if(await wx({method:'POST',headers:{'X-Lightbox':'1'},body:new URLSearchParams({lat:parseFloat($('lat').value),lon:parseFloat($('lon').value),contact:$('contact').value.trim()})}))say('wmsg','Saved. New weather can take a minute.','ok')};setInterval(()=>{if(!busy&&!document.hidden)wx()},15000);wx();
function names(){const t=$('scene').value=='1';$('artpick').hidden=$('scene').value!=='13';$('skip').hidden=$('scene').value!=='8';$('hl').textContent=t?'Time':'Hours';$('ml').textContent=t?'Temperature':'Minutes';$('hour').disabled=$('minute').disabled=$('drift').checked}
function lights(l){if(mine())return;for(const k of ticks)$(k).checked=l[k];for(const k of picks)$(k).value=l[k];WX.forEach((_,i)=>$('wx'+i).checked=l.wx>>i&1);MIX.forEach((_,i)=>$('mx'+i).checked=Math.floor(l.mix/2**i)%2===1);$('resume').hidden=!l.held;$('heat').textContent=['','The box is warm, so the matrix is dimmed.','The box is too hot. The matrix is off until it cools down.','No temperature reading, so the power limit stays at 1 A.'][l.heat];artNow=l.art;if($('art').selectedIndex<0)$('art').value=255;$('bv').textContent=l.bright+'%';nx(l);if(document.activeElement!==$('limit')&&!$('pw2').value)$('limit').value=l.limit;names()}
function nx(l){$('nx').textContent=l.next==null?'':'Until '+clk(l.next)+', then '+SC[l.nextScene]+'.'}
let want=null,sending=false;
async function put(o){touched=Date.now();want={...want,...o};if(sending)return;sending=true;while(want){const b=want;want=null;try{const c=new AbortController(),t=setTimeout(()=>c.abort(),5000);const r=await fetch('/api/light',{method:'POST',signal:c.signal,headers:{'X-Lightbox':'1'},body:new URLSearchParams(b)});clearTimeout(t);if(r.ok){nx(await r.json());say('lmsg','')}else say('lmsg',await r.text(),'bad')}catch(e){say('lmsg','No answer. Try that again.','bad')}}sending=false}
for(const k of ticks)$(k).onchange=()=>{put({[k]:$(k).checked?1:0});names()};
for(const k of picks)$(k).oninput=()=>{if(k==='scene')$('on').checked=$(k).value!=='10';put({[k]:$(k).value});$('bv').textContent=$('bright').value+'%';names()};
$('lim').onclick=async()=>{if(!$('pw2').value){say('pmsg','Type the update password first.','bad');$('pw2').focus();return}try{const r=await fetch('/api/light',{method:'POST',headers:{'X-Lightbox':'1','X-Lightbox-Password':$('pw2').value},body:new URLSearchParams({limit:$('limit').value})});
if(r.ok){say('pmsg','Limit saved.','ok');$('pw2').value='';$('limit').blur()}else say('pmsg',await r.text(),'bad')}catch(e){say('pmsg','No answer. Try again.','bad')}};
$('test').onclick=async()=>{try{const r=await fetch('/api/light',{method:'POST',headers:{'X-Lightbox':'1'},body:new URLSearchParams({test:testing?0:1})});if(r.ok)white((await r.json()).test)}catch(e){say('pmsg','No answer. Try again.','bad')}};
function white(t){testing=t;$('test').textContent=t?'Stop the white test':'White test for 1 minute'}
function paint(b){const g=$('see').getContext('2d');g.fillStyle='#000';g.fillRect(0,0,320,320);for(let i=0;i<256;i++){const r=b[i*3],e=b[i*3+1],u=b[i*3+2],m=r|e|u;g.fillStyle=m&&b[768]?'rgb('+r+','+e+','+u+')':'#15171c';g.fillRect(i%16*20+2,(i>>4)*20+2,16,16)}
const ma=b[771]*256+b[772];$('live').textContent=(b[768]||b[773]?'Showing now, at '+b[770]+'% brightness, about '+(ma/1000).toFixed(1)+' A':'Matrix is off');white(!!b[773]);
if(!mine()){$('on').checked=!!b[768];$('bright').value=b[769];$('bv').textContent=b[769]+'%'}}
let sock=null,heard=0;function live(){if(document.hidden||sock||!location.hostname)return;const w=sock=new WebSocket('ws://'+location.hostname+':81/');heard=Date.now();w.binaryType='arraybuffer';w.onmessage=e=>{heard=Date.now();if(e.data.byteLength===782)paint(new Uint8Array(e.data))};w.onclose=()=>{if(sock===w){sock=null;$('live').textContent='Live picture is not connected. Trying again…'}}}
setInterval(()=>{if(sock&&Date.now()-heard>14000){const w=sock;sock=null;w.close()}live()},2000);addEventListener('pagehide',()=>{if(sock){const w=sock;sock=null;w.close()}});document.addEventListener('visibilitychange',()=>{if(document.hidden){if(sock){const w=sock;sock=null;w.close()}}else live()});live();
function say(id,t,c){$(id).textContent=t;$(id).className=c||''}
const wait=ms=>new Promise(r=>setTimeout(r,ms));
async function back(id,old){for(let i=0;i<40;i++){await wait(2000);const s=await load();if(s&&s.uptime<old){say(id,'Back online, running version '+s.version+'.','ok');return}}
say(id,'It has not come back yet. Look at the small screen, then reload this page.','bad')}
async function piece(file,id,at){const c=new AbortController(),t=setTimeout(()=>c.abort(),12000);try{
const r=await fetch('/api/update',{method:'POST',signal:c.signal,headers:{'Content-Type':'application/octet-stream','X-Lightbox-Password':$('pw').value,'X-Upload':id,'X-At':at,'X-Total':file.size},body:await file.slice(at,at+16384).arrayBuffer()});
const b=await r.text();if(!r.ok)throw{stop:b};return JSON.parse(b)}finally{clearTimeout(t)}}
$('f').onsubmit=async e=>{e.preventDefault();const file=$('file').files[0];if(!file)return;busy=true;$('go').disabled=true;$('bar').hidden=false;$('bar').value=0;
const t0=Date.now(),up0=last?last.uptime:1e9,id=Math.random().toString(36).slice(2);let at=0,miss=0,done=false,bad='';say('msg','Uploading…');
while(!done&&!bad){try{const r=await piece(file,id,at);at=r.next;done=r.done;miss=0;$('bar').value=100*at/file.size;say('msg','Uploading… '+Math.floor(100*at/file.size)+'%')}
catch(x){if(x&&x.stop)bad=x.stop;else if(at+16384>=file.size&&miss>=3)done=true;else if(++miss>30)bad='Lost touch with the lightbox. The version it had is still installed. Move it closer to the router and try again.';
else{say('msg','The lightbox isn\'t answering, trying again… ('+Math.floor(100*at/file.size)+'% done)');await wait(Math.min(500*miss,3000))}}}
if(bad)say('msg',bad,'bad');else{say('msg','Installed. Restarting…');await back('msg',up0+(Date.now()-t0)/1000)}
busy=false;$('go').disabled=false;$('bar').hidden=true};
$('re').onclick=async()=>{if(!$('pw').value){say('remsg','Type the update password above first.','bad');$('pw').focus();return}
const old=last?last.uptime:1e9;try{const r=await fetch('/api/restart',{method:'POST',headers:{'X-Lightbox-Password':$('pw').value}});
if(r.ok){say('remsg','Restarting…');busy=true;await back('remsg',old);busy=false}else say('remsg',await r.text(),'bad')}catch(e){say('remsg','No answer. Try again.','bad')}};
</script></main></body></html>)html";

static const char PAGE_SETUP[] PROGMEM = R"html(<!doctype html><html lang=en><head><meta charset=utf-8><title>Lightbox setup</title>)html" PAGE_STYLE R"html(</head><body><main>
<h1>Set up the lightbox</h1>
<section><form id=f><label for=net>Your Wi-Fi network</label><select id=net><option value="">Looking for networks…</option></select>
<div id=other hidden><label for=name>Network name</label><input id=name maxlength=32 autocapitalize=off autocorrect=off></div>
<p class=hint>Only 2.4 GHz networks work.</p>
<label for=pass>Wi-Fi password</label><input id=pass type=password maxlength=63 autocomplete=off>
<label for=admin>Choose an update password</label><input id=admin type=password maxlength=63 autocomplete=new-password>
<p class=hint id=ah>8 or more letters, numbers or symbols. You'll need it to install new versions. Use one you don't use anywhere else.</p>
<label style="font-weight:400"><input id=show type=checkbox style="width:auto"> Show passwords</label>
<button id=go>Connect</button><button id=scan type=button class=alt>Look again</button><p id=msg role=status></p></form></section>
<script>
const $=i=>document.getElementById(i),wait=ms=>new Promise(r=>setTimeout(r,ms));let has=false;
function say(t,c){$('msg').textContent=t;$('msg').className=c||''}
async function nets(again){for(let i=0;i<15;i++){try{const r=await(await fetch('/api/networks'+(again&&!i?'?again=1':''))).json();has=r.hasPassword;
if(has)$('ah').textContent='Leave this empty to keep the current one, or type a new one (8 or more characters).';
if(!r.scanning){const s=$('net');s.textContent='';for(const n of r.networks){const o=new Option(n.ssid+(n.rssi<-80?' (weak)':''),n.ssid);s.add(o)}s.add(new Option('Another network…','\u0000'));pick();return}}catch(e){}await wait(1500)}
say('Could not list networks. Tap Look again.','bad')}
function pick(){$('other').hidden=$('net').value!=='\u0000'}
$('net').onchange=pick;$('scan').onclick=()=>nets(true);$('show').onchange=e=>{for(const i of['pass','admin'])$(i).type=e.target.checked?'text':'password'};
$('f').onsubmit=async e=>{e.preventDefault();const ssid=$('net').value==='\u0000'?$('name').value:$('net').value;
if(!ssid)return say('Choose a network first.','bad');const a=$('admin').value;
if(!(has&&!a)&&!/^[!-~]{8,63}$/.test(a))return say('The update password needs 8 or more characters, with no spaces or accents.','bad');
$('go').disabled=true;say('Connecting. This can take half a minute…');
try{const r=await fetch('/api/wifi',{method:'POST',headers:{'X-Lightbox':'1'},body:new URLSearchParams({ssid,pass:$('pass').value,admin:a})});if(!r.ok){say(await r.text(),'bad');$('go').disabled=false;return}}catch(e){}
for(let i=0;i<30;i++){await wait(1500);try{const j=await(await fetch('/api/join',{cache:'no-store'})).json();
if(j.state==='ok'){say('Connected. Put your phone back on your own Wi-Fi, then open http://'+j.ip+' or http://lightbox.local','ok');return}
if(j.state==='failed'){say(j.error,'bad');$('go').disabled=false;nets();return}}catch(e){}}
say('Lost touch with the lightbox. Look at its small screen: if it shows the time, it worked.');$('go').disabled=false};
nets();
</script></main></body></html>)html";

static const char PAGE_PONG[] PROGMEM = R"html(<!doctype html><html lang=en><head><meta charset=utf-8><title>Lightbox Pong</title>)html" PAGE_STYLE R"html(<style>
html,body{height:100%;overscroll-behavior:none}main{display:flex;flex-direction:column;height:100dvh;padding:1rem}header{display:flex;justify-content:space-between;align-items:center}header a{color:var(--go);padding:.4rem 0}
#sc{display:grid;grid-template-columns:1fr 1fr;gap:1rem;text-align:center;margin:.5rem 0}#sc b{display:block;font-size:2.6rem;line-height:1.1}#sc>div{border-bottom:4px solid;padding-bottom:.3rem}#a{border-color:#ff961e!important}#b{border-color:#3296ff!important}
#pad{flex:1;min-height:9rem;margin-top:.6rem;border:2px solid var(--line);border-radius:14px;background:var(--card);position:relative;touch-action:none;user-select:none;-webkit-user-select:none;-webkit-touch-callout:none;display:flex;align-items:center;justify-content:center;color:var(--soft);text-align:center;padding:1rem;cursor:ew-resize}
#bar{position:absolute;bottom:1.2rem;height:1.1rem;width:25%;border-radius:.5rem;left:37.5%;background:var(--line);pointer-events:none}
</style></head><body><main><header><h1>Pong</h1><a href="/" id=back>Back to the lightbox</a></header>
<div id=sc><div id=a><span id=an>Orange</span><b id=as>0</b></div><div id=b><span id=bn>Blue</span><b id=bs>0</b></div></div>
<p id=msg role=status>Connecting…</p><p class=hint id=lag></p>
<div id=opts><label for=skill>How good is the lightbox?</label><select id=skill><option value=0>Easy</option><option value=1 selected>Normal</option><option value=2>Hard</option></select></div>
<button id=go disabled>Play</button><button id=quit class=alt hidden>Stop playing and go back</button>
<div id=pad><span id=tip>First to 5 wins</span><div id=bar></div></div></main>
<script>
const $=i=>document.getElementById(i),id=crypto.getRandomValues(new Uint8Array(4));id[0]|=1;
let w=null,heard=0,playing=false,side=255,st=0,hits=-1,pos=128,sent=-1,joinAt=0,seq=0,out=[],lags=[],sentAt=0;
const tx=a=>{if(w&&w.readyState===1)w.send(new Uint8Array(a))},join=()=>{joinAt=Date.now();tx([1,...id])},text=(i,t)=>{if($(i).textContent!==t)$(i).textContent=t};
function live(){if(document.hidden||w)return;const s=w=new WebSocket('ws://'+location.hostname+':81/pong');heard=Date.now();s.binaryType='arraybuffer';
s.onopen=()=>{heard=Date.now();sent=-1;out=[];if(playing)join()};s.onmessage=e=>{heard=Date.now();const b=new Uint8Array(e.data);if(b.length===8)show(b);else if(b.length===1)got(b[0])};s.onclose=()=>{if(w===s){w=null;text('msg','Lost the connection. Trying again…');$('go').disabled=true}}}
setInterval(()=>{if(w&&Date.now()-heard>8000){const s=w;w=null;s.close()}live()},1000);
document.addEventListener('visibilitychange',()=>{if(document.hidden){if(w){const s=w;w=null;s.close()}}else live()});
// Up to 3 positions may be on their way. After that the newest waits its turn, so old ones never pile up.
function move(){const t=Date.now();if(side>1||pos===sent||(out.length>2&&t-sentAt<250))return;if(out.length>2)out=[];sent=pos;sentAt=t;seq=seq+1&255;out.push([seq,performance.now()]);tx([2,pos,seq])}
function got(n){const i=out.findIndex(o=>o[0]===n);if(i<0)return;lags.push(performance.now()-out[i][1]);out.splice(0,i+1);if(lags.length>=40){const l=lags.sort((a,b)=>a-b);text('lag','Delay to the lightbox and back: usually '+Math.round(l[20])+' ms, at worst '+Math.round(l[39])+' ms');lags=[]}move()}
function away(){playing=false;tx([4]);$('msg').textContent='Going back…';setTimeout(()=>location.href='/',80)}
$('back').onclick=e=>{e.preventDefault();away()};addEventListener('pagehide',()=>{if(w){const s=w;w=null;s.close()}});
function show(b){st=b[0];side=b[7];const n=(b[3]&1)+(b[3]>>1&1),mine=side<2,win=b[6];
if(playing&&!mine&&Date.now()-joinAt>1500){playing=false}
text('as',''+b[1]);text('bs',''+b[2]);const name=(s,c)=>side===s?c+' (you)':st&&!(b[3]>>s&1)?c+' (lightbox)':c;text('an',name(0,'Orange'));text('bn',name(1,'Blue'));
if(document.activeElement!==$('skill'))$('skill').value=b[4];
const full=!mine&&st&&n===2,over=mine&&st===4;$('go').hidden=mine&&!over;$('go').disabled=full;text('go',over?'Play again':n===1&&!mine?'Join the game':'Play');
$('quit').hidden=!mine;$('opts').hidden=mine&&!over||n===2||n===1&&!mine;$('bar').style.background=mine?(side?'#3296ff':'#ff961e'):'var(--line)';
text('tip',mine&&!over?'Slide your finger left and right here':'First to 5 wins');
text('msg',over?(win===side?'You won!':n===2?'The other player won.':'The lightbox won.'):mine?(st===1?'Get ready. You are the '+(side?'blue paddle at the top.':'orange paddle at the bottom.'):'Look at the lightbox and play.'):full?'Two people are playing. Wait for a turn.':n===1?'Someone is playing. Join to take the other side.':'Ready when you are.');
if(mine&&hits>=0&&b[5]!==hits&&navigator.vibrate)navigator.vibrate(15);hits=b[5]}
$('go').onclick=()=>{if(side<2&&st===4)tx([3]);else{playing=true;tx([5,+$('skill').value]);join()}};
$('quit').onclick=away;$('skill').onchange=()=>tx([5,+$('skill').value]);
function at(e){const r=$('pad').getBoundingClientRect(),m=r.width*.125;pos=Math.round(255*Math.min(1,Math.max(0,(e.clientX-r.left-m)/(r.width-2*m))));$('bar').style.left=pos/255*75+'%'}
$('pad').onpointerdown=e=>{e.preventDefault();$('pad').setPointerCapture(e.pointerId);at(e);move()};$('pad').onpointermove=e=>{at(e);move()};
addEventListener('keydown',e=>{const d=e.key==='ArrowLeft'?-22:e.key==='ArrowRight'?22:0;if(d&&side<2){e.preventDefault();pos=Math.min(255,Math.max(0,pos+d));$('bar').style.left=pos/255*75+'%'}});
setInterval(move,20);live();
</script></body></html>)html";

static const char PAGE_DRAW[] PROGMEM = R"html(<!doctype html><html lang=en><head><meta charset=utf-8><title>Lightbox pixel art</title>)html" PAGE_STYLE R"html(<style>
header{display:flex;justify-content:space-between;align-items:center}header a{color:var(--go);padding:.4rem 0}
#board{display:block;width:100%;max-width:25rem;margin:0 auto;aspect-ratio:1;border-radius:10px;touch-action:none;cursor:crosshair;background:#000}
.bar{display:flex;flex-wrap:wrap;gap:.4rem;margin-top:.7rem}.bar button{width:auto;flex:1 1 auto;margin:0;padding:.55rem .7rem}.bar button[aria-pressed=true]{background:var(--go);color:#fff}
#colors{display:grid;grid-template-columns:repeat(8,1fr);gap:.35rem;margin-top:.7rem}#colors button{margin:0;padding:0;width:100%;aspect-ratio:1;border:2px solid var(--line);border-radius:8px}#colors button[aria-pressed=true]{outline:3px solid var(--go);outline-offset:1px}#colors input{padding:0;height:100%;width:100%;border-radius:8px}
#frames{display:flex;gap:.5rem;margin-top:.7rem;flex-wrap:wrap}canvas.t{width:3.2rem;height:3.2rem;border-radius:6px;background:#000;image-rendering:pixelated;display:block}#frames button{width:auto;margin:0;padding:3px;border:2px solid var(--line);background:none;border-radius:9px}#frames button[aria-pressed=true]{border-color:var(--go)}
.mine{display:flex;flex-wrap:wrap;gap:.5rem .7rem;align-items:center;padding:.6rem 0;border-bottom:1px solid var(--line)}.mine b{flex:1 1 60%;overflow-wrap:anywhere;font-weight:500}.mine button{width:auto;flex:1;margin:0;padding:.45rem .6rem}
</style></head><body><main><header><h1>Pixel art</h1><a href="/">Back to the lightbox</a></header>
<section><canvas id=board width=384 height=384 role=img aria-label="Drawing board, 16 by 16 pixels"></canvas>
<div id=colors></div>
<div class=bar id=tools><button class=alt data-t=pen>Draw</button><button class=alt data-t=rub>Erase</button><button class=alt data-t=fill>Fill</button><button class=alt data-t=pick>Pick color</button></div>
<div class=bar><button class=alt id=undo>Undo</button><button class=alt id=clear>Clear</button><button class=alt id=photo>Use a photo</button></div><input id=file type=file accept="image/*" hidden>
<label class=tick><input id=share type=checkbox checked> Show it on the lightbox while I draw</label></section>
<section><h2>Make it move</h2><p class=hint>Up to 5 pictures, shown one after another.</p><div id=frames></div>
<div class=bar><button class=alt id=addf>Add a picture</button><button class=alt id=delf>Remove this one</button><button class=alt id=play>Play</button></div>
<label for=ms>Speed <output id=msv></output></label><input id=ms type=range min=1 max=20 value=5></section>
<section><h2>Save</h2><label for=name>Name</label><input id=name maxlength=30><button id=save>Save</button><button id=fresh class=alt>Start a new drawing</button><p id=smsg role=status></p></section>
<section><h2>Add a GIF</h2><p class=hint>It is cut to a square and shrunk to 16 by 16, so big, simple shapes work best.</p><button id=gif class=alt>Choose a GIF</button><input id=gfile type=file accept="image/gif" hidden>
<div id=gbox hidden><canvas id=gsee width=256 height=256 role=img aria-label="How the GIF will look" style="display:block;width:100%;max-width:14rem;margin:1rem auto 0;border-radius:10px;background:#000"></canvas><label for=gname>Name</label><input id=gname maxlength=30><button id=gsave>Save the GIF</button></div><p id=gmsg role=status></p></section>
<section><h2>My drawings and GIFs</h2><p class=hint id=room></p><div id=list></div><p id=lmsg role=status></p></section></main>
<script>
const $=i=>document.getElementById(i),N=768,blank=()=>new Uint8Array(N),say=(i,t,c)=>{$(i).textContent=t;$(i).className=c||''},H={'X-Lightbox':'1'};
let fr=[blank()],cur=0,tool='pen',col=[255,60,60],undo=[],slot=-1,dirty=false,playing=0,down=false,lastP=-1;
const PAL=['ff3c3c','ff7a00','ffc800','fff27a','3cdc50','0a8c3c','32d2ff','2864ff','783cff','ff50c8','ffbe96','8c4b1e','ffffff','969696','3c3c3c'];
const rgb=h=>[0,2,4].map(i=>parseInt(h.substr(i,2),16)),hex=a=>[...a].map(v=>v.toString(16).padStart(2,'0')).join('');
function put(cv,f,grid){const g=cv.getContext('2d'),z=cv.width/16;g.fillStyle='#000';g.fillRect(0,0,cv.width,cv.width);for(let i=0;i<256;i++){const r=f[i*3],e=f[i*3+1],b=f[i*3+2];if(!grid&&!(r|e|b))continue;g.fillStyle=r|e|b?'rgb('+r+','+e+','+b+')':'#17191f';const p=grid?1:0;g.fillRect(i%16*z+p,(i>>4)*z+p,z-2*p,z-2*p)}}
function board(){put($('board'),fr[cur],true)}
function strip(){$('frames').textContent='';fr.forEach((f,i)=>{const b=document.createElement('button'),c=document.createElement('canvas');c.className='t';c.width=c.height=64;put(c,f);b.append(c);b.setAttribute('aria-label','Picture '+(i+1));b.setAttribute('aria-pressed',i===cur);b.onclick=()=>{stop();cur=i;undo=[];all()};$('frames').append(b)});$('addf').disabled=fr.length>4;$('delf').disabled=fr.length<2;$('play').disabled=fr.length<2}
function all(){board();strip();send()}
function keep(){undo.push(fr[cur].slice());if(undo.length>60)undo.shift();dirty=true}
function swatches(){const box=$('colors');PAL.forEach(h=>{const b=document.createElement('button');b.style.background='#'+h;b.setAttribute('aria-label','Color #'+h);b.dataset.c=h;b.onclick=()=>color(rgb(h));box.append(b)});const i=document.createElement('input');i.type='color';i.id='own';i.setAttribute('aria-label','Your own color');i.oninput=()=>color(rgb(i.value.slice(1)));box.append(i)}
function color(c){col=[...c];const h=hex(c);document.querySelectorAll('#colors button').forEach(b=>b.setAttribute('aria-pressed',b.dataset.c===h));$('own').value='#'+h;if(tool==='rub'||tool==='pick')use('pen')}
function use(t){tool=t;document.querySelectorAll('#tools button').forEach(b=>b.setAttribute('aria-pressed',b.dataset.t===t))}
document.querySelectorAll('#tools button').forEach(b=>b.onclick=()=>use(b.dataset.t));
const same=(f,i,c)=>f[i*3]===c[0]&&f[i*3+1]===c[1]&&f[i*3+2]===c[2],setp=(f,i,c)=>f.set(c,i*3);
function fill(f,i,c){const o=[...f.slice(i*3,i*3+3)];if(same(f,i,c))return;const q=[i];while(q.length){const k=q.pop();if(!same(f,k,o))continue;setp(f,k,c);const x=k%16;if(x)q.push(k-1);if(x<15)q.push(k+1);if(k>15)q.push(k-16);if(k<240)q.push(k+16)}}
function spot(e){const r=$('board').getBoundingClientRect(),x=Math.floor((e.clientX-r.left)/r.width*16),y=Math.floor((e.clientY-r.top)/r.height*16);return x<0||y<0||x>15||y>15?-1:y*16+x}
function dab(p){const f=fr[cur],c=tool==='rub'?[0,0,0]:col;if(lastP>=0){let x=lastP%16,y=lastP>>4,X=p%16,Y=p>>4,n=Math.max(Math.abs(X-x),Math.abs(Y-y));for(let i=1;i<=n;i++)setp(f,Math.round(y+(Y-y)*i/n)*16+Math.round(x+(X-x)*i/n),c)}setp(f,p,c);lastP=p;board();send()}
$('board').onpointerdown=e=>{e.preventDefault();stop();if(gplay)gstop();const p=spot(e);if(p<0)return;if(tool==='pick'){color([...fr[cur].slice(p*3,p*3+3)]);return}keep();if(tool==='fill'){fill(fr[cur],p,col);all();return}$('board').setPointerCapture(e.pointerId);down=true;lastP=-1;dab(p)};
$('board').onpointermove=e=>{if(!down)return;const p=spot(e);if(p<0)lastP=-1;else if(p!==lastP)dab(p)};
$('board').onpointerup=$('board').onpointercancel=()=>{if(down){down=false;strip()}};
$('undo').onclick=()=>{if(undo.length){fr[cur]=undo.pop();all()}};$('clear').onclick=()=>{keep();fr[cur]=blank();all()};
$('photo').onclick=()=>$('file').click();
$('file').onchange=async()=>{const f=$('file').files[0];$('file').value='';if(!f)return;const u=URL.createObjectURL(f),im=new Image();im.onload=()=>{const s=Math.min(im.naturalWidth,im.naturalHeight);let w=s,src=im,sx=(im.naturalWidth-s)/2,sy=(im.naturalHeight-s)/2;
const c=document.createElement('canvas');c.width=c.height=256;let g=c.getContext('2d');g.imageSmoothingQuality='high';g.drawImage(im,sx,sy,s,s,0,0,256,256);const d=g.getImageData(0,0,256,256).data;keep();const t=fr[cur];
for(let y=0;y<16;y++)for(let x=0;x<16;x++){let a=[0,0,0];for(let j=0;j<16;j++)for(let i=0;i<16;i++){const k=((y*16+j)*256+x*16+i)*4,o=d[k+3]/255;for(let q=0;q<3;q++)a[q]+=d[k+q]*o}setp(t,y*16+x,a.map(v=>Math.round(v/256)))}URL.revokeObjectURL(u);all()};im.onerror=()=>{URL.revokeObjectURL(u);say('smsg','That picture could not be opened.','bad')};im.src=u};
$('addf').onclick=()=>{stop();if(fr.length<5){fr.splice(cur+1,0,fr[cur].slice());cur++;undo=[];dirty=true;all()}};$('delf').onclick=()=>{stop();if(fr.length>1){fr.splice(cur,1);cur=Math.min(cur,fr.length-1);undo=[];dirty=true;all()}};
const ms=()=>Math.round(1000/$('ms').value);function speed(){$('msv').textContent=$('ms').value+' a second'}$('ms').oninput=()=>{speed();dirty=true;if(playing){stop();start()}};
function start(){playing=setInterval(()=>{cur=(cur+1)%fr.length;board();send()},ms());$('play').textContent='Stop'}function stop(){if(playing){clearInterval(playing);playing=0;$('play').textContent='Play';strip()}}$('play').onclick=()=>playing?stop():start();
$('save').onclick=async()=>{stop();$('save').disabled=true;say('smsg','Saving…');try{const r=await fetch('/api/art?'+new URLSearchParams({slot,name:$('name').value,ms:ms()}),{method:'POST',headers:{...H,'Content-Type':'text/plain'},body:fr.map(hex).join('')});if(r.ok){slot=(await r.json()).slot;dirty=false;say('smsg','Saved.','ok');list()}else say('smsg',await r.text(),'bad')}catch(e){say('smsg','No answer. Try again.','bad')}$('save').disabled=false};
function fresh(){stop();fr=[blank()];cur=0;undo=[];slot=-1;dirty=false;$('name').value='';say('smsg','');all()}$('fresh').onclick=()=>{if(sure($('fresh'),dirty))fresh()};
const asked=new WeakMap();function sure(b,need){if(!need||asked.has(b))return asked.delete(b),true;const t=b.textContent;asked.set(b,1);b.textContent='Tap again to be sure';setTimeout(()=>{asked.delete(b);b.textContent=t},3000);return false}
let lists=0;async function list(){const me=++lists;try{const a=await(await fetch('/api/art',{cache:'no-store'})).json();if(me!==lists)return;$('room').textContent=!a.room?'This lightbox has no storage area for drawings.':a.list.length?a.list.filter(d=>!d.clip).length+' of '+a.room+' drawings, '+a.list.filter(d=>d.clip).length+' of '+a.clips+' GIFs.':'None yet.';$('list').textContent='';
for(const d of a.list){if(me!==lists)return;const o=document.createElement('div'),c=document.createElement('canvas'),n=document.createElement('b'),bt=(t,f)=>{const b=document.createElement('button');b.className='alt';b.textContent=t;b.onclick=()=>f(b);o.append(b)};o.className='mine';c.className='t';c.width=c.height=64;n.textContent=d.name;o.append(c,n);
const get=async()=>{const r=await fetch('/api/art?slot='+d.slot,{cache:'no-store'});if(!r.ok)throw 0;return new Uint8Array(await r.arrayBuffer())};
bt('Show',async()=>{try{$('share').checked=false;await fetch('/api/light',{method:'POST',headers:H,body:new URLSearchParams({scene:13,art:d.slot})});say('lmsg','Showing '+d.name+' in a moment.','ok')}catch(e){say('lmsg','No answer. Try again.','bad')}});
if(!d.clip)bt('Edit',async b=>{if(!sure(b,dirty))return;try{const v=await get();stop();fr=[];for(let i=0;i<d.frames;i++)fr.push(v.slice(i*N,i*N+N));cur=0;undo=[];slot=d.slot;dirty=false;$('name').value=d.name;$('ms').value=Math.round(1000/d.ms);speed();say('smsg','');all();scrollTo(0,0)}catch(e){say('lmsg','Could not open it.','bad')}});
bt('Delete',async b=>{if(!sure(b,true))return;try{await fetch('/api/art?remove='+d.slot,{method:'POST',headers:H});if(slot===d.slot){slot=-1;dirty=true}list()}catch(e){say('lmsg','No answer. Try again.','bad')}});
$('list').append(o);try{put(c,(await get()).slice(0,N))}catch(e){}}}catch(e){if(me===lists)setTimeout(list,3000)}}
let w=null,seen=null;function live(){if(document.hidden||w||!$('share').checked)return;const s=w=new WebSocket('ws://'+location.hostname+':81/pong');s.binaryType='arraybuffer';s.onopen=()=>{seen=null;send()};s.onclose=()=>{if(w===s)w=null}}
function send(){push(fr[cur])}function push(f){if(!w||w.readyState!==1||!$('share').checked)return;for(let i=0;i<256;i+=32){const a=f.subarray(i*3,i*3+96);if(seen&&a.every((v,k)=>v===seen[i*3+k]))continue;const m=new Uint8Array(98);m[0]=6;m[1]=i;m.set(a,2);w.send(m)}seen=f.slice()}
setInterval(()=>{if(w&&w.readyState===1&&$('share').checked&&!document.hidden)w.send(new Uint8Array([7]));else live()},1200);
const bye=()=>{if(w){const s=w;w=null;s.close()}};$('share').onchange=()=>$('share').checked?live():bye();document.addEventListener('visibilitychange',()=>document.hidden?bye():live());addEventListener('pagehide',bye);addEventListener('beforeunload',e=>{if(dirty)e.preventDefault()});
// ---- GIFs, read here in the browser and shrunk to 16 by 16 as they are read
function readGif(b){let p=0;const u8=()=>{if(p>=b.length)throw 0;return b[p++]},u16=()=>u8()|u8()<<8;if(String.fromCharCode(...b.slice(0,4))!=='GIF8')throw 0;p=6;const W=u16(),Hh=u16(),fl=u8();p+=2;if(!W||!Hh||W*Hh>4e6)throw 0;
const table=n=>{const t=b.subarray(p,p+3*n);p+=3*n;return t},glob=fl&128?table(2<<(fl&7)):null,side=Math.min(W,Hh),ox=(W-side)/2,oy=(Hh-side)/2;let px=new Uint8Array(W*Hh*4),frames=[],gce={d:0,t:-1,x:0};
const blocks=()=>{const o=[];for(let n;n=u8();p+=n)o.push(b.subarray(p,p+n));let l=0;o.forEach(a=>l+=a.length);const r=new Uint8Array(l);l=0;o.forEach(a=>{r.set(a,l);l+=a.length});return r};
const shrink=()=>{const o=new Uint8Array(N),z=side/16;for(let y=0;y<16;y++)for(let x=0;x<16;x++){const x0=Math.floor(ox+x*z),x1=Math.max(x0+1,Math.floor(ox+(x+1)*z)),y0=Math.floor(oy+y*z),y1=Math.max(y0+1,Math.floor(oy+(y+1)*z)),st=Math.max(1,Math.floor(z/12));let r=0,g=0,l=0,n=0;for(let j=y0;j<y1;j+=st)for(let i=x0;i<x1;i+=st){const k=(j*W+i)*4;n++;if(px[k+3]){r+=px[k];g+=px[k+1];l+=px[k+2]}}o.set([r/n,g/n,l/n].map(Math.round),(y*16+x)*3)}return o};
for(;p<b.length;){const c=u8();if(c===0x3b)break;if(c===0x21){if(u8()===0xf9){u8();const f=u8();gce.d=u16();const t=u8();gce.t=f&1?t:-1;gce.x=f>>2&7;u8()}else blocks();continue}if(c!==0x2c)break;
const x=u16(),y=u16(),w=u16(),h=u16(),f=u8(),pal=f&128?table(2<<(f&7)):glob,min=u8(),data=blocks();if(!pal||!w||!h||min>11||w*h>4e6)throw 0;const before=gce.x===3?px.slice():null;
const out=new Uint8Array(w*h),pre=new Uint16Array(4096),suf=new Uint8Array(4096),stk=new Uint8Array(4097),clr=1<<min;let sz=min+1,next=clr+2,prev=-1,first=0,bits=0,acc=0,n=0;for(let i=0;i<clr;i++)suf[i]=i;
for(let i=0;n<out.length;){while(bits<sz&&i<data.length){acc|=data[i++]<<bits;bits+=8}if(bits<sz)break;const code=acc&(1<<sz)-1;acc>>>=sz;bits-=sz;if(code===clr){sz=min+1;next=clr+2;prev=-1;continue}if(code===clr+1)break;let k=code,s=0;if(prev<0){if(k>=clr)break;first=k;out[n++]=k;prev=k;continue}if(k>next)break;if(k===next){stk[s++]=first;k=prev}while(k>=clr){stk[s++]=suf[k];k=pre[k]}first=k;stk[s++]=k;while(s&&n<out.length)out[n++]=stk[--s];if(next<4096){pre[next]=prev;suf[next++]=first;if(next===1<<sz&&sz<12)sz++}prev=code}
const lines=[];if(f&64){for(const[a,d]of[[0,8],[4,8],[2,4],[1,2]])for(let j=a;j<h;j+=d)lines.push(j)}else for(let j=0;j<h;j++)lines.push(j);
for(let r=0;r<h;r++)for(let i=0;i<w;i++){const q=r*w+i,v=out[q],X=x+i,Y=y+lines[r];if(q>=n||v===gce.t||X>=W||Y>=Hh)continue;const k=(Y*W+X)*4;px[k]=pal[v*3];px[k+1]=pal[v*3+1];px[k+2]=pal[v*3+2];px[k+3]=255}
frames.push({f:shrink(),d:gce.d<2?100:gce.d*10});if(frames.length>1500)break;if(gce.x===2)for(let j=y;j<Math.min(Hh,y+h);j++)px.fill(0,(j*W+x)*4,(j*W+Math.min(W,x+w))*4);else if(before)px=before;gce={d:0,t:-1,x:0}}
if(!frames.length)throw 0;return frames}
function even(l){const T=l.reduce((a,f)=>a+f.d,0),d=l[0].d;if(l.length<=40&&l.every(f=>f.d===d))return{ms:Math.min(5000,d),f:l.map(f=>f.f)};const n=Math.min(40,Math.max(1,Math.round(T/Math.min(...l.map(f=>f.d))))),ms=T/n,o=[];for(let i=0,k=0,end=l[0].d;i<n;i++){while(end<=i*ms+.01&&k<l.length-1)end+=l[++k].d;o.push(l[k].f)}return{ms:Math.max(30,Math.min(5000,Math.round(ms))),f:o}}
function pack(fs){const m=new Map();for(const f of fs)for(let i=0;i<256;i++){const c=[f[i*3],f[i*3+1],f[i*3+2]],k=c[0]<<16|c[1]<<8|c[2];const e=m.get(k);e?e.n++:m.set(k,{c,n:1})}let pal=[...m.values()];if(pal.length>256){const q=new Map();for(const e of pal){const k=e.c.map(v=>v>>3).join(),g=q.get(k)||{s:[0,0,0],n:0};e.c.forEach((v,i)=>g.s[i]+=v*e.n);g.n+=e.n;q.set(k,g)}pal=[...q.values()].sort((a,b)=>b.n-a.n).slice(0,256).map(g=>({c:g.s.map(v=>Math.round(v/g.n))}))}
const o=new Uint8Array(768+fs.length*256),memo=new Map();pal.forEach((e,i)=>o.set(e.c,i*3));fs.forEach((f,j)=>{for(let i=0;i<256;i++){const r=f[i*3],g=f[i*3+1],b=f[i*3+2],k=r<<16|g<<8|b;let v=memo.get(k);if(v===undefined){let bd=1e9;pal.forEach((e,q)=>{const d=(e.c[0]-r)**2+(e.c[1]-g)**2+(e.c[2]-b)**2;if(d<bd){bd=d;v=q}});memo.set(k,v)}o[768+j*256+i]=v}});return o}
let clip=null,gplay=0;$('gif').onclick=()=>$('gfile').click();
function gstop(){clearInterval(gplay);gplay=0;clip=null;$('gbox').hidden=true}
$('gfile').onchange=async()=>{const f=$('gfile').files[0];$('gfile').value='';if(!f)return;stop();gstop();if(f.size>3e7)return say('gmsg','That GIF is too big. Try one under 30 MB.','bad');say('gmsg','Reading it…');await new Promise(r=>setTimeout(r,30));
try{clip=even(readGif(new Uint8Array(await f.arrayBuffer())))}catch(e){return say('gmsg','That file could not be read as a GIF.','bad')}
$('gbox').hidden=false;$('gname').value=f.name.replace(/\.gif$/i,'').slice(0,30);say('gmsg',clip.f.length+(clip.f.length>1?' pictures':' picture')+', ready to save.');let i=0;const st=()=>{put($('gsee'),clip.f[i],true);push(clip.f[i]);i=(i+1)%clip.f.length};st();gplay=setInterval(st,Math.max(60,clip.ms))};
$('gsave').onclick=async()=>{if(!clip)return;$('gsave').disabled=true;const d=pack(clip.f);try{for(let at=0;at<d.length;at+=2048){const part=d.subarray(at,at+2048);say('gmsg','Saving… '+Math.round(100*at/d.length)+'%');const r=await fetch('/api/art?'+new URLSearchParams({clip:1,at,total:d.length,frames:clip.f.length,ms:clip.ms,name:$('gname').value}),{method:'POST',headers:{...H,'Content-Type':'text/plain'},body:hex(part)});if(!r.ok)throw await r.text()}gstop();all();say('gmsg','Saved.','ok');list()}catch(e){say('gmsg',typeof e==='string'?e:'No answer. Try again.','bad')}$('gsave').disabled=false};
swatches();color(col);use('pen');speed();all();list();live();
</script></body></html>)html";
