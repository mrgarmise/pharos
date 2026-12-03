#pragma once
static const char UI[] PROGMEM=R"HTML(<!doctype html><html lang=en><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1"><title>Pharos controls</title>
<style>body{font:1rem system-ui;background:#202322;color:#faecd2;max-width:42rem;margin:auto;padding:1rem}
h1,h2{font-family:Georgia,serif}fieldset{margin:.7rem 0;border:1px solid #927e5d}label,button,select{margin:.35rem}
input[type=range]{width:min(70%,22rem)}button,select,input{padding:.4rem}output{font:inherit}</style>
<h1>Pharos</h1><p id=status>Connecting…</p><button onclick="post(3)">Master off</button>
<p>Press the roof to turn on. Levels are saved locally.</p><section id=zones></section>
<label>Estimated warmth <input id=k type=range min=1800 max=4000 step=50 onchange="post(1,+value)"> <output id=kd></output></label>
<h2>Presets</h2><select id=p><option>1<option>2<option>3</select><button onclick="post(4,p.selectedIndex)">Save current</button>
<button onclick="post(5,p.selectedIndex)">Recall</button><h2>Daily schedules</h2>
<button onclick="post(7,Math.floor(Date.now()/60000)-new Date().getTimezoneOffset())">Set lamp clock from browser</button>
<section id=rules></section><button onclick="post(8,1)">Arm while master is on</button><button onclick="post(8,0)">Disarm</button>
<p>Manual changes disarm schedules. From 10 pm to 7 am scheduled levels are capped.</p>
<label>Night limit (‰, 0–200) <input id=cap type=number min=0 max=200 onchange="post(9,+value)"></label>
<h2>Encoder direction</h2><select id=rev onchange="post(10,selectedIndex)"><option>Standard<option>Reverse roof<option>Reverse wheel<option>Reverse both</select>
<h2>Diagnostics</h2><p id=diag></p><p id=msg role=status></p>
<script>
const nonce='@NONCE@', $=id=>document.getElementById(id);
for(const [i,name] of ['Radiance','Beacon','Ember'].entries()){
 $('zones').insertAdjacentHTML('beforeend','<fieldset><legend>'+name+'</legend><label>Enable <input id=en'+i+' type=checkbox onchange="post(2,'+i+',+checked)"></label><label>Level <input id=l'+i+' type=range min=0 max=1000 onchange="post(0,'+i+',+value)"> <output id=v'+i+'></output></label></fieldset>');}
for(let i=0;i<2;i++) $('rules').insertAdjacentHTML('beforeend','<fieldset><legend>Rule '+(i+1)+'</legend><input id=t'+i+' aria-label="Local time" type=time><select aria-label="Preset" id=r'+i+'><option>Disabled<option>Preset 1<option>Preset 2<option>Preset 3</select><button onclick="rule('+i+')">Save rule</button></fieldset>');
function rule(i){const t=$('t'+i).value.split(':').map(Number);if(t.length===2)post(6,i,t[0]*60+t[1],$('r'+i).selectedIndex)}
async function post(op,a=0,b=0,c=0){try{let r=await fetch('/change',{method:'POST',headers:{'X-Pharos':nonce},body:new URLSearchParams({op,a,b,c})});if(!r.ok)throw Error(r.status);$('msg').textContent='Command queued';setTimeout(refresh,100)}catch(e){$('msg').textContent='Command failed: '+e}}
let init=true;async function refresh(){try{let d=await(await fetch('/state',{cache:'no-store'})).json();
$('status').textContent=(d.master?'On':'Off')+' · '+['Radiance','Beacon','Ember'][d.zone]+' selected · '+(d.night?'night mode · ':'')+(d.armed?'schedules armed':'schedules disarmed');
for(let i=0;i<3;i++){if(document.activeElement!==$('l'+i))$('l'+i).value=d.level[i];$('v'+i).value=(d.level[i]/10)+'%';$('en'+i).checked=!!(d.mask&(1<<i))}
if(document.activeElement!==$('k'))$('k').value=d.k;$('kd').value=d.k+' K';
if(init){$('cap').value=d.cap;$('rev').selectedIndex=d.reverse;for(let i=0;i<2;i++){let [m,s]=d.rules[i];$('t'+i).value=[Math.floor(m/60),m%60].map(v=>String(v).padStart(2,'0')).join(':');$('r'+i).selectedIndex=s}init=false}
$('diag').textContent='Plate '+d.temp+' °C · fault '+['clear','sensor','overtemperature','DAC bus','storage','thermostat'][d.fault]+' · faults this boot '+d.count+' · DAC '+d.dac.join('/')+' · clock '+(d.minute<0?'unset':String(Math.floor(d.minute/60)).padStart(2,'0')+':'+String(d.minute%60).padStart(2,'0'))+' · recent fault codes '+d.log.join(', ');
}catch{$('status').textContent='Connection lost; physical controls remain available'}}
refresh();setInterval(refresh,1800)
</script></html>)HTML";
