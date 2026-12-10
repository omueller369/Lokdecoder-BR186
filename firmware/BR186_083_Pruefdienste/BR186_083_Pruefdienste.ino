#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>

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


Preferences net;
String ssids[5], passwords[5];
bool netOK=false, stationEnabled=true, pending=true, trying=false, wasConnected=false, mdns=false;
int active=-1, nextProfile=0;
unsigned long due=0, started=0;
String hostname="br186";
String esc(String v){v.replace("\\","\\\\");v.replace("\"","\\\"");v.replace("\r","\\r");v.replace("\n","\\n");v.replace("\t","\\t");return v;}
String q(String v){return "\""+esc(v)+"\"";}
void networkStatus(){
 String j="{\"enabled\":"+String(stationEnabled?1:0)+",\"ssid\":"+q(WiFi.status()==WL_CONNECTED?WiFi.SSID():String(""))+",\"ip\":"+q(WiFi.status()==WL_CONNECTED?WiFi.localIP().toString():String(""))+",\"rssi\":"+String(WiFi.status()==WL_CONNECTED?WiFi.RSSI():0)+",\"trying\":"+String(trying?1:0)+",\"host\":"+q(hostname)+",\"profiles\":[";
 for(int i=0;i<5;i++){if(i)j+=',';j+=q(ssids[i]);}j+="]}";
 server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",j);
}
void scheduleNetwork(){pending=true;due=millis()+1000;nextProfile=0;}
bool scanning=false;
String scanResult="{\"state\":\"idle\",\"networks\":[]}";
void scanTick(){
 if(!scanning)return;
 int n=WiFi.scanComplete();
 if(n==WIFI_SCAN_RUNNING)return;
 scanning=false;
 if(n<0){scanResult="{\"state\":\"error\",\"networks\":[]}";WiFi.scanDelete();return;}
 scanResult="{\"state\":\"done\",\"networks\":[";
 bool first=true;
 for(int i=0;i<n;i++){
  String name=WiFi.SSID(i);if(!name.length())continue;
  bool valid=true;for(unsigned k=0;k<name.length();k++)if((uint8_t)name[k]<32)valid=false;
  if(!valid)continue;
  if(!first)scanResult+=',';first=false;
  scanResult+="{\"ssid\":"+q(name)+",\"rssi\":"+String(WiFi.RSSI(i))+",\"open\":"+String(WiFi.encryptionType(i)==WIFI_AUTH_OPEN?1:0)+"}";
 }
 scanResult+="]}";WiFi.scanDelete();
}
void scanStatus(){server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",scanning?String("{\"state\":\"running\",\"networks\":[]}"):scanResult);}
void scanStart(){
 if(!scanning){
  if(trying){server.send(409,"text/plain","Verbindungsversuch aktiv. Bitte kurz warten.");return;}
  WiFi.scanDelete();int n=WiFi.scanNetworks(true,false);scanning=true;
  if(n==WIFI_SCAN_FAILED){scanning=false;scanResult="{\"state\":\"error\",\"networks\":[]}";}
 }
 scanStatus();
}
void networkTick(){
 if(scanning)return;
 unsigned long now=millis();
 if(pending){if((int32_t)(now-due)<0)return;pending=false;WiFi.disconnect(false,false);trying=false;wasConnected=false;active=-1;due=now+500;return;}
 if(!stationEnabled)return;
 if(WiFi.status()==WL_CONNECTED && WiFi.localIP()!=IPAddress(0,0,0,0)){
  if(!wasConnected){wasConnected=true;trying=false;Serial.print("Heimnetz IP: ");Serial.println(WiFi.localIP());if(!mdns){mdns=MDNS.begin(hostname.c_str());if(mdns)MDNS.addService("http","tcp",80);}}
  return;
 }
 if(wasConnected){wasConnected=false;trying=false;nextProfile=0;due=now+1000;}
 if(trying){if(now-started<15000)return;WiFi.disconnect(false,false);trying=false;due=now+500;return;}
 if((int32_t)(now-due)<0)return;
 while(nextProfile<5 && !ssids[nextProfile].length())nextProfile++;
 if(nextProfile>=5){nextProfile=0;due=now+30000;return;}
 active=nextProfile++;WiFi.begin(ssids[active].c_str(),passwords[active].c_str());started=now;trying=true;
}
void networkSet(){
 if(scanning){server.send(409,"text/plain","WLAN-Suche aktiv. Bitte warten.");return;}
 if(!netOK){server.send(500,"text/plain","Flash nicht verfuegbar");return;}
 String action=server.arg("action");
 if(action=="mode") {bool enabled=server.arg("enabled")=="1";if(!net.putBool("enabled",enabled)){server.send(500,"text/plain","Speicherfehler");return;}stationEnabled=enabled;}
 else if(action=="retry"){}
 else if(action=="save"||action=="delete"){
  String slot=server.arg("slot");if(slot.length()!=1||slot[0]<'0'||slot[0]>'4'){server.send(400,"text/plain","Ungueltiger Platz");return;}int i=slot.toInt();
  String a=action=="delete"?String(""):server.arg("ssid"), b=action=="delete"?String(""):server.arg("pw");
  if(action=="save"&&(a.length()<1||a.length()>32||(b.length()!=0&&b.length()<8)||b.length()>63)){server.send(400,"text/plain","SSID 1-32 Bytes, Passwort leer oder 8-63 Bytes");return;}
  for(unsigned k=0;k<a.length();k++)if((uint8_t)a[k]<32){server.send(400,"text/plain","Ungueltige SSID");return;}
  String key="p"+String(i);String blob=a+"\n"+b;
  if(net.putString(key.c_str(),blob)!=blob.length()){server.send(500,"text/plain","Speicherfehler");return;}ssids[i]=a;passwords[i]=b;
 }else{server.send(400,"text/plain","Unbekannter Befehl");return;}
 scheduleNetwork();networkStatus();
}
void networkStart(){
 netOK=net.begin("br186net",false);if(netOK){stationEnabled=net.getBool("enabled",true);for(int i=0;i<5;i++){String key="p"+String(i);String v=net.getString(key.c_str(),"");int pos=v.indexOf('\n');if(pos>=0){ssids[i]=v.substring(0,pos);passwords[i]=v.substring(pos+1);}}}
 WiFi.persistent(false);WiFi.setHostname(hostname.c_str());WiFi.mode(WIFI_AP_STA);WiFi.setAutoReconnect(false);
 scheduleNetwork();
}

// V1 test and pantograph simulation; no servo PWM is emitted.
int testSeconds=2, testStep=-1;
unsigned long testStart=0;
bool panto[2]={false,false};
const int servoPins[2]={32,33}; // reserved, not configured as outputs
void applyLights(){
 int white=f[3]?cfg[3]:f[7]?cfg[1]:cfg[0];
 out[0]=f[0]&&(f[3]||dir==1)&&(!f[11]||w1)?white:0;
 out[1]=f[0]&&(f[3]||dir==2)&&(!f[11]||w2)?white:0;
 out[2]=f[1]&&!f[3]&&dir==2&&r1?cfg[2]:0;
 out[3]=f[1]&&!f[3]&&dir==1&&r2?cfg[2]:0;
 for(int i=0;i<2;i++) out[4+i]=f[5]&&(cfg[5]==3||cfg[5]==i+1||(cfg[5]==0&&speed==0&&dir==i+1))?cfg[4]:0;
 if(testStep>=0){
  for(int i=0;i<6;i++)out[i]=0;
  int end=testStep/3, phase=testStep%3;
  out[4+end]=100;
  out[(phase==1?2:0)+end]=phase==0?40:100;
 }
 if(ready) for(int i=0;i<6;i++) ledcWrite(pins[i],(out[i]*255+50)/100);
}
void testTick(){
 if(testStep<0)return;
 int step=(millis()-testStart)/(1000UL*testSeconds);
 if(speed!=0||step>=6)step=-1;
 if(step!=testStep){testStep=step;applyLights();}
}
const char PAGE[] PROGMEM=R"HTML(<!doctype html><html lang="de"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>BR 186 V0.8.3</title><style>
*{box-sizing:border-box}body{background:#10151c;color:#eee;font:16px system-ui;max-width:680px;margin:auto;padding:16px}h1{margin-bottom:0}small,p{color:#b4c1ce}section{background:#202832;border-radius:12px;padding:16px;margin:12px 0}button,select{background:#394553;color:white;border:1px solid #536171;border-radius:8px;padding:12px;font:inherit;cursor:pointer}button.on{background:#245c42;border-color:#48d597}button:disabled{opacity:.45}nav,.grid{display:grid;grid-template-columns:repeat(2,1fr);gap:8px}.grid{grid-template-columns:repeat(2,1fr)}label{display:block;margin:12px 0}input[type=range]{width:100%;accent-color:#d6ad46}input[type=checkbox]{accent-color:#48d597;width:20px;height:20px;vertical-align:middle}output{float:right}meter{width:100%;height:16px}.stop{background:#a52d35;width:100%;margin-top:8px}svg{width:100%;max-height:230px} [hidden]{display:none!important}#status{color:#48d597}.warn{color:#ffb36b!important}
</style><h1>BR 186</h1><p>ESP32 Lokdecoder · V0.8.3 · Lichtbetrieb</p><p id="status">Verbindung wird aufgebaut …</p><svg id="loc" viewBox="0 0 340 190"></svg><nav><button onclick="tab(0)">Steuerung</button><button onclick="tab(1)">Konfiguration</button><button onclick="tab(2)">Diagnose</button><button onclick="tab(3)">Netzwerk</button><button onclick="tab(4)">Prüfdienste</button><button onclick="tab(5)">Pantografen</button></nav>
<div id="t0"><section><label>Simulierte Fahrstufe <output id="sv">0</output><input id="speed" type="range" min="0" max="14" value="0" onchange="cmd('speed',this.value)"></label><div class="grid"><button id="d1" onclick="cmd('dir',1)">← FS 1</button><button id="d2" onclick="cmd('dir',2)">FS 2 →</button></div><button class="stop" onclick="cmd('speed',0)">STOPP (Simulation)</button></section><section><div class="grid" id="func"></div><p>Motor und Sound: noch nicht verfügbar (F2, F4, F8, F9, F10).</p></section><section><h3>Betriebsart</h3><div class="grid"><button onclick="cmd('preset',1)">Lokleerfahrt</button><button onclick="cmd('preset',2)">Zugfahrt</button></div><div id="enable"></div><small>Spitzenlichtfreigaben wirken bei eingeschaltetem F11.</small></section></div>
<div id="t1" hidden><section><label>V1-Prüfdauer je Schritt (Sekunden) <select id="testsec" onchange="cmd('testsec',this.value)"></select></label></section><section><h3>Helligkeit</h3><div id="sliders"></div><label>Führerstandsmodus <select id="mode" onchange="cmd('c5',this.value)"><option value="0">Automatik im Stillstand</option><option value="1">Nur FS 1</option><option value="2">Nur FS 2</option><option value="3">Beide</option></select></label><div class="grid"><button onclick="cmd('save',1)">Speichern</button><button onclick="cmd('defaults',1)">Standardwerte</button></div><p id="saveinfo">Änderungen wirken sofort; Speichern übernimmt sie dauerhaft.</p></section></div>
<div id="t2" hidden><section><h3>GPIO-Diagnose</h3><div id="diag"></div><p id="sys"></p><p>DCC und Motorendstufe nicht angeschlossen. Angezeigt werden PWM-Sollwerte, keine Strommessungen.</p></section></div>
<div id="t3" hidden><section><h3>WLAN-Netzwerk</h3><p id="netstate"></p><label><input id="sta" type="checkbox" onchange="netcmd({action:'mode',enabled:this.checked?1:0})"> Heimnetz aktivieren (AP + STA)</label><p>Direktzugang: BR186-Decoder / 192.168.4.1 bleibt aktiv.</p><button onclick="netcmd({action:'retry'})">Neu verbinden</button></section><section><h3>WLAN-Profile (Priorität 1–5)</h3><div id="profiles"></div><label>Speicherplatz <select id="slot"><option value="0">1</option><option value="1">2</option><option value="2">3</option><option value="3">4</option><option value="4">5</option></select></label><h3>Verfügbare WLAN-Netzwerke</h3><button id="scanbtn" onclick="startScan()">WLAN suchen / aktualisieren</button><p id="scanmsg" role="status">Netzwerksuche starten.</p><label>Netzwerk auswählen <select id="found" onchange="chooseNet()" style="width:100%"><option value="">Bitte WLAN suchen</option></select></label><label><input type="checkbox" id="manual" onchange="manualMode()"> SSID manuell eingeben</label><label id="manualrow" hidden>SSID <input id="ssid" maxlength="32" autocomplete="off"></label><label>WLAN-Passwort <input id="pw" type="password" maxlength="63" autocomplete="new-password"></label><button onclick="saveNet()">Profil speichern / ersetzen</button><p id="netmsg"></p><small>Nur vertrauenswürdige Netze verwenden. Zugangsdaten werden unverschlüsselt im Flash gespeichert. DHCP aktiv.</small></section></div>
<div id="t4" hidden><section><h3>V1-Dienst</h3><p id="teststate">Bereit</p><button id="teststart" onclick="cmd('test',1)">Lichttest starten</button><button class="stop" onclick="cmd('test',0)">Prüfung abbrechen</button><p>Nur bei Fahrstufe 0. Lichtgruppen werden automatisch geprüft.</p></section><section><h3>Bremssoundtest / Sifa-Test</h3><p>Geplant – Audiohardware noch nicht angeschlossen.</p></section></div>
<div id="t5" hidden><section><h3>Pantografen – Simulation</h3><p>Vier Pantografen, zwei Servo-Gruppen. Keine physische Ansteuerung.</p><div id="pantocontrol"></div><button onclick="cmd('pall',0)">Alle senken</button><p>GPIO 32 und 33 vorläufig reserviert.</p></section></div><script>
const $=id=>document.getElementById(id);const funcs=[[0,'Spitzenlicht'],[1,'Schlusslicht'],[3,'Rangierlicht'],[5,'Führerstand'],[7,'Fernlicht'],[11,'Einzelabschaltung']];const en=['w1','w2','r1','r2'];const names=['Spitzenlicht FS 1','Spitzenlicht FS 2','Schlusslicht FS 1','Schlusslicht FS 2','Führerstand 1','Führerstand 2'];const pins=[25,26,18,19,13,14];const cn=['Spitzenlicht','Fernlicht','Schlusslicht','Rangierlicht','Führerstandslicht'];let busy=false;
$('func').innerHTML=funcs.map(([n,t])=>`<button id="f${n}" onclick="cmd('f${n}',this.classList.contains('on')?0:1)">F${n} · ${t}</button>`).join('');$('enable').innerHTML=en.map((k,i)=>`<label><input type="checkbox" id="${k}" onchange="cmd('${k}',this.checked?1:0)"> ${names[i]} freigeben</label>`).join('');$('sliders').innerHTML=cn.map((n,i)=>`<label>${n}<output id="v${i}"></output><input id="c${i}" type="range" min="0" max="100" oninput="$('v${i}').textContent=this.value+' %'" onchange="cmd('c${i}',this.value)"></label>`).join('');$('diag').innerHTML=names.map((n,i)=>`<label>G${pins[i]} · ${n}<output id="o${i}"></output><meter id="m${i}" min="0" max="100"></meter></label>`).join('');
for(let i=1;i<=10;i++)$('testsec').add(new Option(i,i));
$('pantocontrol').innerHTML=[0,1].map(i=>`<h3>Servo ${i+1} · Pantografengruppe ${i+1}</h3><p id="ps${i}"></p><div class="grid"><button onclick="cmd('p${i}',1)">Heben</button><button onclick="cmd('p${i}',0)">Senken</button></div>`).join('');
function tab(n){for(let i=0;i<6;i++)$('t'+i).hidden=i!==n;if(n===3){netUpdate();if(!autoScan){autoScan=true;startScan()}}}
function netRender(s){$('sta').checked=!!s.enabled;$('netstate').textContent=s.ip?`Verbunden: ${s.ssid} · IP: ${s.ip} · ${s.rssi} dBm · http://${s.host}.local`:s.trying?'Verbindungsversuch läuft …':'Kein Heimnetz verbunden';$('profiles').replaceChildren();s.profiles.forEach((v,i)=>{let l=document.createElement('p');l.textContent=`${i+1}: ${v||'frei'} `;if(v){let b=document.createElement('button');b.textContent='Löschen';b.onclick=()=>{if(confirm('Profil löschen?'))netcmd({action:'delete',slot:i})};l.append(b)}$('profiles').append(l)})}
let netBusy=false;async function netUpdate(){if(netBusy)return;try{netRender(await request('/network',{cache:'no-store'}))}catch(e){$('netstate').textContent='Netzwerkstatus nicht erreichbar'}}
async function netcmd(data){if(netBusy)return;netBusy=true;try{netRender(await request('/network',{method:'POST',body:new URLSearchParams(data)}));$('netmsg').textContent='Übernommen. WLAN verbindet sich neu.';if(data.action==='save')$('pw').value=''}catch(e){$('netmsg').textContent='Fehler: '+e.message}finally{netBusy=false}}
let scanBusy=false, autoScan=false, found=[];
function manualMode(){let m=$('manual').checked;$('manualrow').hidden=!m;$('found').disabled=m;if(!m)chooseNet()}
function chooseNet(){let i=$('found').value;$('ssid').value=i===''?'':found[Number(i)].ssid;$('pw').value=''}
async function startScan(){
 if(scanBusy)return;scanBusy=true;$('scanbtn').disabled=true;$('scanmsg').textContent='WLAN-Suche läuft …';
 try{
  let s=await request('/scan',{method:'POST'});
  for(let i=0;s.state==='running'&&i<40;i++){await new Promise(r=>setTimeout(r,750));s=await request('/scan',{cache:'no-store'})}
  if(s.state!=='done')throw Error('Suche nicht abgeschlossen. Bitte erneut versuchen.');
  let previous=$('ssid').value;let map=new Map();s.networks.sort((a,b)=>b.rssi-a.rssi).forEach(n=>{if(!map.has(n.ssid))map.set(n.ssid,n)});found=[...map.values()];
  $('found').replaceChildren(new Option('Netzwerk auswählen …',''));
  found.forEach((n,i)=>$('found').add(new Option(`${n.ssid} · ${n.rssi} dBm · ${n.open?'offen':'geschützt'}`,String(i))));
  let index=found.findIndex(n=>n.ssid===previous);if(index>=0)$('found').value=String(index);
  if(!$('manual').checked&&index<0){$('ssid').value='';$('pw').value=''}
  $('scanmsg').textContent=found.length?`${found.length} Netzwerke gefunden.`:'Keine sichtbaren Netzwerke gefunden.';
 }catch(e){$('scanmsg').textContent='Suche: '+e.message}finally{scanBusy=false;$('scanbtn').disabled=false}
}
function saveNet(){if(scanBusy){$('netmsg').textContent='Bitte WLAN-Suche abwarten.';return}if(!$('ssid').value){$('netmsg').textContent='Bitte Netzwerk auswählen oder SSID manuell eingeben.';return}netcmd({action:'save',slot:$('slot').value,ssid:$('ssid').value,pw:$('pw').value})}setInterval(()=>{if(!$('t3').hidden)netUpdate()},2000);
function draw(o){$('loc').innerHTML=[0,1].map(i=>{let x=85+170*i;let lamps=[[0,24],[-32,112],[32,112]].map(([dx,y])=>`<circle cx="${x+dx}" cy="${y}" r="7" fill="${o[i]?'#fff1b0':'#555'}"/>`).join('');let reds=[-16,16].map(dx=>`<circle cx="${x+dx}" cy="112" r="5" fill="${o[i+2]?'#ff3030':'#652c2c'}"/>`).join('');return `<rect x="${x-55}" y="5" width="110" height="155" rx="13" fill="#b9bec2"/><rect x="${x-48}" y="39" width="96" height="42" rx="5" fill="${o[i+4]?'#ffe09b':'#607b8b'}"/><rect x="${x-50}" y="90" width="100" height="53" fill="#bd3035"/>${lamps}${reds}<text x="${x}" y="138" fill="white" text-anchor="middle">186</text><text x="${x}" y="180" fill="white" text-anchor="middle">FS ${i+1}</text>`}).join('')}
function render(s){$('status').textContent='Decoder online';$('status').className='';funcs.forEach(([n,t])=>{$('f'+n).classList.toggle('on',!!s.f[n]);$('f'+n).textContent=`F${n} · ${t}: ${s.f[n]?'EIN':'AUS'}`});en.forEach((k,i)=>$(k).checked=!!s.en[i]);[1,2].forEach(i=>$('d'+i).classList.toggle('on',s.dir===i));if(document.activeElement!==$('speed'))$('speed').value=s.speed;$('sv').textContent=s.speed+' / 14';for(let i=0;i<5;i++){if(document.activeElement!==$('c'+i)){$('c'+i).value=s.cfg[i];$('v'+i).textContent=s.cfg[i]+' %'}}$('mode').value=s.cfg[5];s.out.forEach((v,i)=>{$('o'+i).textContent=v+' %';$('m'+i).value=v});$('sys').textContent=`Laufzeit: ${s.sec} s · RAM: ${s.ram} Bytes · WLAN-Clients: ${s.clients}`;draw(s.out);$('testsec').value=s.testsec;$('testsec').disabled=s.test>=0;$('teststart').disabled=s.speed!==0||s.test>=0;$('teststate').textContent=s.test<0?'Bereit / kein Test aktiv':`Schritt ${s.test+1}/6: ${['Spitzenlicht FS 1','Schlusslicht FS 1','Fernlicht FS 1','Spitzenlicht FS 2','Schlusslicht FS 2','Fernlicht FS 2'][s.test]}`;s.panto.forEach((v,i)=>$('ps'+i).textContent=v?'Gehoben (Simulation)':'Gesenkt (Simulation)')}
async function request(url,opts){let r=await fetch(url,opts);if(!r.ok)throw Error(await r.text());return r.json()}async function update(){if(busy)return;busy=true;try{render(await request('/status',{cache:'no-store'}))}catch(e){$('status').textContent='Verbindung unterbrochen';$('status').className='warn'}finally{busy=false}}async function cmd(k,v){if(busy){setTimeout(()=>cmd(k,v),100);return}busy=true;try{render(await request('/set',{method:'POST',body:new URLSearchParams({k,v})}));if(k==='save')$('saveinfo').textContent='Konfiguration gespeichert.';else if(k==='defaults')$('saveinfo').textContent='Standardwerte aktiv, noch nicht gespeichert.';else if(k.startsWith('c')||k==='testsec')$('saveinfo').textContent='Geändert, noch nicht gespeichert.'}catch(e){$('status').textContent='Fehler: '+e.message;$('status').className='warn'}finally{busy=false}}setInterval(update,1000);update();
</script></html>)HTML";
String status(){String s="{\"f\":[";for(int i=0;i<12;i++){if(i)s+=',';s+=f[i]?"1":"0";}s+="],\"en\":[";bool en[]={w1,w2,r1,r2};for(int i=0;i<4;i++){if(i)s+=',';s+=en[i]?"1":"0";}s+="],\"cfg\":[";for(int i=0;i<6;i++){if(i)s+=',';s+=String(cfg[i]);}s+="],\"out\":[";for(int i=0;i<6;i++){if(i)s+=',';s+=String(out[i]);}s+="],\"dir\":"+String(dir)+",\"speed\":"+String(speed)+",\"sec\":"+String(millis()/1000)+",\"ram\":"+String(ESP.getFreeHeap())+",\"clients\":"+String(WiFi.softAPgetStationNum())+",\"test\":"+String(testStep)+",\"testsec\":"+String(testSeconds)+",\"panto\":["+String(panto[0]?1:0)+","+String(panto[1]?1:0)+"]}";return s;}
void sendStatus(){server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",status());}
void handleSet(){String k=server.arg("k"),v=server.arg("v");if(v.length()==0||v.length()>3){server.send(400,"text/plain","Invalid value");return;}for(unsigned i=0;i<v.length();i++)if(!isDigit(v[i])){server.send(400,"text/plain","Invalid value");return;}int n=v.toInt();bool ok=true;
 if(k=="test"&&n<=1){if(n==1){if(speed!=0||testStep>=0){server.send(409,"text/plain","Stillstand erforderlich / Test aktiv");return;}testStart=millis();testStep=0;}else testStep=-1;}
 else if(k=="testsec"&&n>=1&&n<=10){if(testStep>=0){server.send(409,"text/plain","Test aktiv");return;}testSeconds=n;}
 else if(k=="p0"&&n<=1)panto[0]=n;
 else if(k=="p1"&&n<=1)panto[1]=n;
 else if(k=="pall"&&n==0)panto[0]=panto[1]=false;
 else if(k=="dir"&&(n==1||n==2))dir=n;
 else if(k=="speed"&&n<=14){speed=n;if(speed!=0)testStep=-1;}
 else if(k=="preset"&&(n==1||n==2)){f[0]=true;f[1]=n==1;f[3]=false;f[11]=false;w1=w2=true;if(n==1)r1=r2=true;}
 else if(k=="defaults"&&n==1){int d[]={40,100,30,40,20,0};for(int i=0;i<6;i++)cfg[i]=d[i];testSeconds=2;testStep=-1;}
 else if(k=="save"&&n==1){bool saved=storage;if(storage)for(int i=0;i<6;i++)if(prefs.putInt(keys[i],cfg[i])!=4)saved=false;if(storage&&prefs.putInt("testsec",testSeconds)!=4)saved=false;if(!saved){server.send(500,"text/plain","Flash save failed");return;}}
 else if(k=="w1"&&n<=1)w1=n;else if(k=="w2"&&n<=1)w2=n;else if(k=="r1"&&n<=1)r1=n;else if(k=="r2"&&n<=1)r2=n;
 else if(k.length()==2&&k[0]=='c'&&k[1]>='0'&&k[1]<='5'){int i=k[1]-'0';if(n<=(i==5?3:100))cfg[i]=n;else ok=false;}
 else if(n<=1&&(k=="f0"||k=="f1"||k=="f3"||k=="f5"||k=="f7"||k=="f11"))f[k.substring(1).toInt()]=n;
 else ok=false;
 if(!ok){server.send(400,"text/plain","Invalid command");return;}applyLights();sendStatus();}
void setup(){Serial.begin(115200);for(int p:pins){pinMode(p,OUTPUT);digitalWrite(p,LOW);}ready=true;for(int p:pins){if(!ledcAttach(p,5000,8))ready=false;else ledcWrite(p,0);}if(!ready){Serial.println("PWM initialization failed; outputs off");return;}storage=prefs.begin("br186",false);if(storage)for(int i=0;i<6;i++)cfg[i]=constrain(prefs.getInt(keys[i],cfg[i]),0,i==5?3:100);if(storage)testSeconds=constrain(prefs.getInt("testsec",2),1,10);applyLights();networkStart();if(!WiFi.softAP("BR186-Decoder","BR186-Test2026")){Serial.println("WLAN failed");ready=false;return;}server.on("/",HTTP_GET,[]{server.send_P(200,"text/html; charset=utf-8",PAGE);});server.on("/status",HTTP_GET,sendStatus);server.on("/set",HTTP_POST,handleSet);server.on("/network",HTTP_GET,networkStatus);server.on("/network",HTTP_POST,networkSet);server.on("/scan",HTTP_GET,scanStatus);server.on("/scan",HTTP_POST,scanStart);server.begin();Serial.println("BR186 V0.8.3 ready");Serial.println(WiFi.softAPIP());}
void loop(){if(ready){testTick();server.handleClient();scanTick();networkTick();testTick();}delay(2);}