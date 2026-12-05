import {createScene} from "./scene.js";
const $=id=>document.getElementById(id);
const buttons=[...document.querySelectorAll("[data-run]")];
let running=false,cancelled=false,scene=null,lastPos=-4,lastA=100,lastB=100,lastBoth=false;
const fmt=t=>t?new Date(t*1000).toLocaleString("vi-VN"):"—";
const localDay=()=>{const d=new Date();return [d.getFullYear(),String(d.getMonth()+1).padStart(2,"0"),String(d.getDate()).padStart(2,"0")].join("-")};
const delay=ms=>new Promise(r=>setTimeout(r,ms));
async function api(path,body){
 const r=await fetch(path,body===undefined?{cache:"no-store"}:{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(body)});
 const data=await r.json();if(!r.ok)throw Error(data.error||r.status);return data;
}
function rows(id,data,cols){
 const body=$(id);body.replaceChildren();
 if(!data.length){let tr=body.insertRow(),td=tr.insertCell();td.colSpan=cols.length;td.textContent="Chưa có dữ liệu";return}
 for(const row of data){let tr=body.insertRow();for(const f of cols){const td=tr.insertCell(),v=f(row);if(v instanceof Node)td.append(v);else td.textContent=v??"—"}}
}
function pill(id,text,ok){$(id).textContent=text;$(id).className="pill "+(ok?"live":"bad")}
async function refresh(){
 try{
 const r=await api("/api/state"),s=r.snapshot;
 pill("connection",r.live?"ESP32 LIVE":r.mqtt?"MQTT kết nối · chờ ESP32":"MQTT chưa kết nối",r.live);
 if(running||r.serial_recent)pill("bridge",r.serial_recent?"Firmware ACK gần đây":"Chờ ACK",r.serial_recent);
 if(s){
 for(const [key,field] of [["in","incoming"],["out","outgoing"],["current","current"],["max","capacity"]])$(key).textContent=s[field];
 $("updated").textContent=(r.live?"LIVE · ":"Dữ liệu lưu gần nhất · ")+fmt(s.ts);
 $("status").textContent={AVAILABLE:"Còn chỗ",MAX:"Đạt giới hạn",OVER_LIMIT:"Vượt giới hạn"}[s.status]||s.status;
 $("capacityText").textContent=s.current+" / "+s.capacity+" người"+(r.live?"":" · chưa xác nhận live");
 $("bar").style.width=Math.min(100,100*s.current/s.capacity)+"%";$("bar").className=s.status==="OVER_LIMIT"?"over":s.status==="MAX"?"full":"";
 }
 rows("eventRows",r.events,[x=>fmt(x.ts),x=>x.event,x=>x.incoming,x=>x.outgoing,x=>x.current,x=>x.consistent?"Khớp":"Lệch dữ liệu gốc"]);
 rows("cmdRows",r.commands,[x=>fmt(x.ts),x=>x.action,x=>x.value,x=>"Broker ACK"]);
 rows("alertRows",r.alerts,[x=>fmt(x.started),x=>x.ended?fmt(x.ended):"Đang mở / chưa có trạng thái kết thúc",x=>x.peak,x=>x.capacity,x=>{
 if(x.acknowledged)return "Đã xác nhận "+fmt(x.acknowledged);
 const b=document.createElement("button");b.textContent="Xác nhận";b.onclick=async()=>{try{await api("/api/alert/ack",{id:x.id});await refresh()}catch(e){$("commandLog").textContent=e.message}};return b;
 }]);
 }catch(e){pill("connection","Lỗi API",false)}
 finally{setTimeout(refresh,1000)}
}
// Scenario geometry is expressed only as virtual distance inputs, not counts.
// Dwell per frame plus firmware acknowledgement avoids skipped transitions.
function distances(x){return [Math.abs(x+1.5)<=.48?25:100,Math.abs(x-1.5)<=.48?25:100]}
async function send(x,override=null,wait=280){
 if(cancelled)throw Error("Đã dừng");
 const [a,b]=override||distances(x);
 $("step").textContent="Đang gửi tín hiệu...";
 await api("/api/frame",{a,b});
 lastPos=x;lastA=a;lastB=b;lastBoth=override?.[0]===25&&override?.[1]===25;scene?.update(x,a,b,lastBoth);
 $("distA").textContent=a+" cm";$("distB").textContent=b+" cm";$("step").textContent="ESP32 ACK";
 pill("bridge","Firmware đã ACK",true);
 await delay(wait);
}
async function pass(reverse=false){
 const seq=[-4,-3,-2.4,-1.5,-1.5,-.65,0,.65,1.5,1.5,2.4,3,4];
 if(reverse)seq.reverse();for(const x of seq)await send(x);
}
function lock(on){running=on;buttons.forEach(b=>b.disabled=on);$("real").disabled=on;$("stop").disabled=!on}
async function run(kind){
 if(running)return;cancelled=false;lock(true);
 $("simLog").textContent="Đang gửi khoảng cách vào firmware. Không tự thay đổi số đếm.";
 try{
 await send(-4,[100,100],350);
 if(kind==="in")await pass();
 if(kind==="out")await pass(true);
 if(kind==="three"||kind==="over")for(let i=0;i<(kind==="three"?3:4);i++)await pass();
 if(kind==="turn"){for(const x of [-3,-1.5,-1.5,-3,-4])await send(x);$("simLog").textContent="A đã kích hoạt, chờ firmware timeout 30 giây.";for(let i=0;i<33;i++)await send(-4,[100,100],1000)}
 if(kind==="timeout"){await send(-1.5,[25,100]);for(let i=0;i<33;i++)await send(-1.5,[25,100],1000);await send(-4,[100,100])}
 if(kind==="both"){await send(-1.5,[25,25],650);await send(-4,[100,100])}
 $("simLog").textContent="Hoàn tất chuỗi tín hiệu. Đối chiếu kết quả MQTT và Wokwi; ACK không phải chứng nhận đếm đúng.";
 }catch(e){$("simLog").textContent=e.message;try{await api("/api/frame",{a:100,b:100});lastA=lastB=100;lastBoth=false;scene?.update(lastPos,100,100);$("distA").textContent=$("distB").textContent="100 cm"}catch(_){}}
 finally{lock(false)}
}
buttons.forEach(b=>b.onclick=()=>run(b.dataset.run));
$("stop").onclick=()=>{cancelled=true;$("simLog").textContent="Dừng sau frame đang chờ ACK, sau đó làm rảnh hai vùng."};
$("real").onclick=async()=>{try{await api("/api/frame",{real:true});$("simLog").textContent="Đã trả về đọc HC-SR04 Wokwi. Dùng slider Wokwi."}catch(e){$("simLog").textContent=e.message}};
async function sendCmd(action,value){
 try{const r=await api("/api/command",{action,value});$("commandLog").textContent=r.note}catch(e){$("commandLog").textContent=e.message}
}
$("setMax").onclick=()=>sendCmd("max",Number($("newMax").value));
$("reset").onclick=()=>{if(confirm("Reset bộ đếm ESP32 về 0? Nhật ký SQLite được giữ lại."))sendCmd("reset",0)};
async function loadReport(){
 const day=$("day").value;if(!day)return;
 try{
 const r=await api("/api/report?day="+encodeURIComponent(day));$("csv").href="/api/export.csv?day="+encodeURIComponent(day);
 const sum=k=>r.hours.reduce((n,h)=>n+h[k],0),m=Math.max(1,...r.hours.flatMap(h=>[h.incoming,h.outgoing]));
 $("reportInfo").textContent="Lượt vào: "+sum("incoming")+" · lượt ra: "+sum("outgoing")+" · đỉnh ghi nhận: "+(r.peak??"—")+" · mẫu trực tiếp: "+r.samples;
 $("chart").replaceChildren();
 r.hours.forEach(h=>{const d=document.createElement("div");d.className="hour";d.title=h.hour+":00 — Vào "+h.incoming+", ra "+h.outgoing;const bars=document.createElement("div");bars.className="bars";for(const k of ["incoming","outgoing"]){const i=document.createElement("i");i.style.height=(100*h[k]/m)+"%";bars.append(i)}const lab=document.createElement("small");lab.textContent=h.hour;d.append(bars,lab);$("chart").append(d)});
 }catch(e){$("reportInfo").textContent=e.message}
}
$("day").value=localDay();$("load").onclick=loadReport;$("day").onchange=loadReport;
lock(false);refresh();loadReport();
createScene($("scene")).then(s=>{scene=s;scene.update(lastPos,lastA,lastB,lastBoth)});
