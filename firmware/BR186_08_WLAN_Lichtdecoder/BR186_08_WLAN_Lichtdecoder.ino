#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

WebServer server(80);
Preferences prefs;
const int pins[]={25,26,18,19,13,14};
int out[6]={};
int cfg[]={40,100,30,40,20,0}; // normal, fern, rot, rangier, kabine, kabinenmodus
const char* keys[]={"normal","fern","rot","rang","kab","mode"};
bool f[12]={};
bool w1=true,w2=true,r1=true,r2=true;
int dir=1,speed=0;
bool ready=false,storage=false;

void applyLights(){
 int white=f[3]?cfg[3]:f[7]?cfg[1]:cfg[0];
 out[0]=f[0]&&(f[3]||dir==1)&&(!f[11]||w1)?white:0;
 out[1]=f[0]&&(f[3]||dir==2)&&(!f[11]||w2)?white:0;
 out[2]=f[1]&&!f[3]&&dir==2&&r1?cfg[2]:0;
 out[3]=f[1]&&!f[3]&&dir==1&&r2?cfg[2]:0;
 for(int i=0;i<2;i++) out[4+i]=f[5]&&(cfg[5]==3||cfg[5]==i+1||(cfg[5]==0&&speed==0&&dir==i+1))?cfg[4]:0;
 if(ready) for(int i=0;i<6;i++) ledcWrite(pins[i],(out[i]*255+50)/100);
}
const char PAGE[] PROGMEM=R"HTML(<!doctype html><html lang="de"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>BR 186 V0.8</title><style>
*{box-sizing:border-box}body{background:#10151c;color:#eee;font:16px system-ui;max-width:680px;margin:auto;padding:16px}h1{margin-bottom:0}small,p{color:#b4c1ce}section{background:#202832;border-radius:12px;padding:16px;margin:12px 0}button,select{background:#394553;color:white;border:1px solid #536171;border-radius:8px;padding:12px;font:inherit;cursor:pointer}button.on{background:#245c42;border-color:#48d597}button:disabled{opacity:.45}nav,.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}.grid{grid-template-columns:repeat(2,1fr)}label{display:block;margin:12px 0}input[type=range]{width:100%;accent-color:#d6ad46}input[type=checkbox]{accent-color:#48d597;width:20px;height:20px;vertical-align:middle}output{float:right}meter{width:100%;height:16px}.stop{background:#a52d35;width:100%;margin-top:8px}svg{width:100%;max-height:230px} [hidden]{display:none!important}#status{color:#48d597}.warn{color:#ffb36b!important}
</style><h1>BR 186</h1><p>ESP32 Lokdecoder · V0.8 · Lichtbetrieb</p><p id="status">Verbindung wird aufgebaut …</p><svg id="loc" viewBox="0 0 340 190"></svg><nav><button onclick="tab(0)">Steuerung</button><button onclick="tab(1)">Konfiguration</button><button onclick="tab(2)">Diagnose</button></nav>
<div id="t0"><section><label>Simulierte Fahrstufe <output id="sv">0</output><input id="speed" type="range" min="0" max="14" value="0" onchange="cmd('speed',this.value)"></label><div class="grid"><button id="d1" onclick="cmd('dir',1)">← FS 1</button><button id="d2" onclick="cmd('dir',2)">FS 2 →</button></div><button class="stop" onclick="cmd('speed',0)">STOPP (Simulation)</button></section><section><div class="grid" id="func"></div><p>Motor und Sound: noch nicht verfügbar (F2, F4, F8, F9, F10).</p></section><section><h3>Betriebsart</h3><div class="grid"><button onclick="cmd('preset',1)">Lokleerfahrt</button><button onclick="cmd('preset',2)">Zugfahrt</button></div><div id="enable"></div><small>Spitzenlichtfreigaben wirken bei eingeschaltetem F11.</small></section></div>
<div id="t1" hidden><section><h3>Helligkeit</h3><div id="sliders"></div><label>Führerstandsmodus <select id="mode" onchange="cmd('c5',this.value)"><option value="0">Automatik im Stillstand</option><option value="1">Nur FS 1</option><option value="2">Nur FS 2</option><option value="3">Beide</option></select></label><div class="grid"><button onclick="cmd('save',1)">Speichern</button><button onclick="cmd('defaults',1)">Standardwerte</button></div><p id="saveinfo">Änderungen wirken sofort; Speichern übernimmt sie dauerhaft.</p></section></div>
<div id="t2" hidden><section><h3>GPIO-Diagnose</h3><div id="diag"></div><p id="sys"></p><p>DCC und Motorendstufe nicht angeschlossen. Angezeigt werden PWM-Sollwerte, keine Strommessungen.</p></section></div>
<script>
const $=id=>document.getElementById(id);const funcs=[[0,'Spitzenlicht'],[1,'Schlusslicht'],[3,'Rangierlicht'],[5,'Führerstand'],[7,'Fernlicht'],[11,'Einzelabschaltung']];const en=['w1','w2','r1','r2'];const names=['Spitzenlicht FS 1','Spitzenlicht FS 2','Schlusslicht FS 1','Schlusslicht FS 2','Führerstand 1','Führerstand 2'];const pins=[25,26,18,19,13,14];const cn=['Spitzenlicht','Fernlicht','Schlusslicht','Rangierlicht','Führerstandslicht'];let busy=false;
$('func').innerHTML=funcs.map(([n,t])=>`<button id="f${n}" onclick="cmd('f${n}',this.classList.contains('on')?0:1)">F${n} · ${t}</button>`).join('');$('enable').innerHTML=en.map((k,i)=>`<label><input type="checkbox" id="${k}" onchange="cmd('${k}',this.checked?1:0)"> ${names[i]} freigeben</label>`).join('');$('sliders').innerHTML=cn.map((n,i)=>`<label>${n}<output id="v${i}"></output><input id="c${i}" type="range" min="0" max="100" oninput="$('v${i}').textContent=this.value+' %'" onchange="cmd('c${i}',this.value)"></label>`).join('');$('diag').innerHTML=names.map((n,i)=>`<label>G${pins[i]} · ${n}<output id="o${i}"></output><meter id="m${i}" min="0" max="100"></meter></label>`).join('');
function tab(n){for(let i=0;i<3;i++)$('t'+i).hidden=i!==n}function draw(o){$('loc').innerHTML=[0,1].map(i=>{let x=85+170*i;let lamps=[[0,24],[-32,112],[32,112]].map(([dx,y])=>`<circle cx="${x+dx}" cy="${y}" r="7" fill="${o[i]?'#fff1b0':'#555'}"/>`).join('');let reds=[-16,16].map(dx=>`<circle cx="${x+dx}" cy="112" r="5" fill="${o[i+2]?'#ff3030':'#652c2c'}"/>`).join('');return `<rect x="${x-55}" y="5" width="110" height="155" rx="13" fill="#b9bec2"/><rect x="${x-48}" y="39" width="96" height="42" rx="5" fill="${o[i+4]?'#ffe09b':'#607b8b'}"/><rect x="${x-50}" y="90" width="100" height="53" fill="#bd3035"/>${lamps}${reds}<text x="${x}" y="138" fill="white" text-anchor="middle">186</text><text x="${x}" y="180" fill="white" text-anchor="middle">FS ${i+1}</text>`}).join('')}
function render(s){$('status').textContent='Decoder online';$('status').className='';funcs.forEach(([n,t])=>{$('f'+n).classList.toggle('on',!!s.f[n]);$('f'+n).textContent=`F${n} · ${t}: ${s.f[n]?'EIN':'AUS'}`});en.forEach((k,i)=>$(k).checked=!!s.en[i]);[1,2].forEach(i=>$('d'+i).classList.toggle('on',s.dir===i));if(document.activeElement!==$('speed'))$('speed').value=s.speed;$('sv').textContent=s.speed+' / 14';for(let i=0;i<5;i++){if(document.activeElement!==$('c'+i)){$('c'+i).value=s.cfg[i];$('v'+i).textContent=s.cfg[i]+' %'}}$('mode').value=s.cfg[5];s.out.forEach((v,i)=>{$('o'+i).textContent=v+' %';$('m'+i).value=v});$('sys').textContent=`Laufzeit: ${s.sec} s · RAM: ${s.ram} Bytes · WLAN-Clients: ${s.clients}`;draw(s.out)}
async function request(url,opts){let r=await fetch(url,opts);if(!r.ok)throw Error(await r.text());return r.json()}async function update(){if(busy)return;busy=true;try{render(await request('/status',{cache:'no-store'}))}catch(e){$('status').textContent='Verbindung unterbrochen';$('status').className='warn'}finally{busy=false}}async function cmd(k,v){if(busy){setTimeout(()=>cmd(k,v),100);return}busy=true;try{render(await request('/set',{method:'POST',body:new URLSearchParams({k,v})}));if(k==='save')$('saveinfo').textContent='Konfiguration gespeichert.';else if(k==='defaults')$('saveinfo').textContent='Standardwerte aktiv, noch nicht gespeichert.';else if(k.startsWith('c'))$('saveinfo').textContent='Geändert, noch nicht gespeichert.'}catch(e){$('status').textContent='Fehler: '+e.message;$('status').className='warn'}finally{busy=false}}setInterval(update,1000);update();
</script></html>)HTML";
String status(){String s="{\"f\":[";for(int i=0;i<12;i++){if(i)s+=',';s+=f[i]?"1":"0";}s+="],\"en\":[";bool en[]={w1,w2,r1,r2};for(int i=0;i<4;i++){if(i)s+=',';s+=en[i]?"1":"0";}s+="],\"cfg\":[";for(int i=0;i<6;i++){if(i)s+=',';s+=String(cfg[i]);}s+="],\"out\":[";for(int i=0;i<6;i++){if(i)s+=',';s+=String(out[i]);}s+="],\"dir\":"+String(dir)+",\"speed\":"+String(speed)+",\"sec\":"+String(millis()/1000)+",\"ram\":"+String(ESP.getFreeHeap())+",\"clients\":"+String(WiFi.softAPgetStationNum())+"}";return s;}
void sendStatus(){server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",status());}
void handleSet(){String k=server.arg("k"),v=server.arg("v");if(v.length()==0||v.length()>3){server.send(400,"text/plain","Invalid value");return;}for(unsigned i=0;i<v.length();i++)if(!isDigit(v[i])){server.send(400,"text/plain","Invalid value");return;}int n=v.toInt();bool ok=true;
 if(k=="dir"&&(n==1||n==2))dir=n;
 else if(k=="speed"&&n<=14)speed=n;
 else if(k=="preset"&&(n==1||n==2)){f[0]=true;f[1]=n==1;f[3]=false;f[11]=false;w1=w2=true;if(n==1)r1=r2=true;}
 else if(k=="defaults"&&n==1){int d[]={40,100,30,40,20,0};for(int i=0;i<6;i++)cfg[i]=d[i];}
 else if(k=="save"&&n==1){bool saved=storage;if(storage)for(int i=0;i<6;i++)if(prefs.putInt(keys[i],cfg[i])!=4)saved=false;if(!saved){server.send(500,"text/plain","Flash save failed");return;}}
 else if(k=="w1"&&n<=1)w1=n;else if(k=="w2"&&n<=1)w2=n;else if(k=="r1"&&n<=1)r1=n;else if(k=="r2"&&n<=1)r2=n;
 else if(k.length()==2&&k[0]=='c'&&k[1]>='0'&&k[1]<='5'){int i=k[1]-'0';if(n<=(i==5?3:100))cfg[i]=n;else ok=false;}
 else if(n<=1&&(k=="f0"||k=="f1"||k=="f3"||k=="f5"||k=="f7"||k=="f11"))f[k.substring(1).toInt()]=n;
 else ok=false;
 if(!ok){server.send(400,"text/plain","Invalid command");return;}applyLights();sendStatus();}
void setup(){Serial.begin(115200);for(int p:pins){pinMode(p,OUTPUT);digitalWrite(p,LOW);}ready=true;for(int p:pins){if(!ledcAttach(p,5000,8))ready=false;else ledcWrite(p,0);}if(!ready){Serial.println("PWM initialization failed; outputs off");return;}storage=prefs.begin("br186",false);if(storage)for(int i=0;i<6;i++)cfg[i]=constrain(prefs.getInt(keys[i],cfg[i]),0,i==5?3:100);applyLights();WiFi.mode(WIFI_AP);if(!WiFi.softAP("BR186-Decoder","BR186-Test2026")){Serial.println("WLAN failed");ready=false;return;}server.on("/",HTTP_GET,[]{server.send_P(200,"text/html; charset=utf-8",PAGE);});server.on("/status",HTTP_GET,sendStatus);server.on("/set",HTTP_POST,handleSet);server.begin();Serial.println("BR186 V0.8 ready");Serial.println(WiFi.softAPIP());}
void loop(){if(ready)server.handleClient();delay(2);}