const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const root=path.resolve(__dirname,'..');
const flow=JSON.parse(fs.readFileSync(path.join(root,'node-red','flow.json')));
const orig=fs.readFileSync(path.join(root,'..','diagram.json'));
const updated=JSON.parse(fs.readFileSync(path.join(root,'diagram.json')));
const buzzer=updated.parts.find(p=>p.id==='buzzer');
assert.equal(buzzer.attrs.volume,'1.0');
buzzer.attrs.volume=JSON.parse(orig).parts.find(p=>p.id==='buzzer').attrs.volume;
assert.deepEqual(updated,JSON.parse(orig),'only simulated buzzer volume may differ');
const circuit=JSON.parse(orig);assert.equal(circuit.parts.length,9);assert.equal(circuit.connections.length,20);
assert.ok(!fs.readFileSync(path.join(root,'wokwi.toml'),'utf8').includes('[[chip]]'));
const ids=new Set(flow.map(n=>n.id));assert.equal(ids.size,flow.length);for(const n of flow)for(const id of (n.wires||[]).flat())assert.ok(ids.has(id));
const fn=id=>new Function('msg','flow',flow.find(x=>x.id===id).func);
const mem={};const ctx={get:(k,s)=>mem[(s||'disk')+':'+k],set:(k,v,s)=>mem[(s||'disk')+':'+k]=v};
const st=fn('pg-store'),co=fn('pg-cmd'),csv=fn('pg-csv');
const t={boot_id:'boot1',source:'HC_SR04',a:100,b:100,fsm:'IDLE',ready:true,in:0,out:0,current:0,max:3,status:'AVAILABLE'};
assert.equal(co({payload:'IN'},ctx),null);
assert.equal(st({topic:'lab/telemetry',payload:t,retain:true},ctx),null);
assert.equal(st({topic:'lab/telemetry',payload:t},ctx).payload.online,true);
assert.equal(st({topic:'lab/telemetry',payload:{...t,current:99}},ctx),null);
let command=co({payload:'IN'},ctx);assert.ok(command.payload.endsWith('|IN'));assert.equal(co({payload:'OUT'},ctx),null);
let id=command.payload.split('|')[0];st({topic:'lab/ack',payload:{id,ok:true,reason:'STARTED'}},ctx);assert.equal(ctx.get('pgPending','memory'),null);
let run={...t,run_id:id,scenario:'IN',state:'COMPLETED',in:1,current:1,before_in:0,before_out:0,expected_in:1,expected_out:0,verdict:'PASS'};
st({topic:'lab/run',payload:run},ctx);st({topic:'lab/run',payload:run},ctx);assert.equal(ctx.get('pgRuns').length,1);assert.ok(csv({},ctx).payload.includes('"PASS"'));
st({topic:'lab/telemetry',payload:{...t,ready:false}},ctx);assert.equal(co({payload:'IN'},ctx),null);
st({topic:'lab/telemetry',payload:{...t,source:'AUTO_TEST'}},ctx);assert.equal(co({payload:'RESET'},ctx),null);assert.ok(co({payload:'STOP'},ctx).payload.endsWith('|STOP'));
console.log('PASS: original diagram, flow wiring, offline/retained guards, command/ACK, deduplication, CSV, busy/ready guards.');



const ui=flow.find(n=>n.id==='pg-3d').format;
const docker=JSON.parse(fs.readFileSync(path.join(root,'node-red','flow.docker.json'))).find(n=>n.id==='pg-3d').format;
assert.equal(ui,docker);
assert.ok(flow.find(n=>n.id==='pg-store').wires[0].includes('pg-3d'));
assert.ok(flow.find(n=>n.id==='pg-ui').format.includes('Kiểm thử tự động'));
const script=ui.match(/<script>([\s\S]*?)<\/script>/)[1].trim();
assert.ok(script.startsWith('export default {'),'FlowFuse requires a single default export');
const component=new Function(script.replace('export default','return'))();
assert.equal(typeof component.unmounted,'function');
const isolated={};
for(const [name,fn] of Object.entries(component.methods)){
  isolated[name]=new Function('return ('+fn.toString().replace(new RegExp('^'+name+'\\('),'function '+name+'(')+')')();
}
const data={online:true,now:2000,telemetry:{...t,source:'AUTO_TEST'},run:{boot_id:'boot1',run_id:'r1',state:'RUNNING',received_at:1800,x:-40,x2:40,visible:true,second:true}};
let pose=isolated.pg3Pose(data);
assert.equal(pose.people[0].x,-40*.035);
assert.equal(pose.people[1].x,40*.035);
assert.deepEqual(isolated.pg3Pose({...data,online:false}).people,[null,null]);
assert.deepEqual(isolated.pg3Pose({...data,now:5000}).people,[null,null]);
assert.deepEqual(isolated.pg3Pose({...data,run:{...data.run,boot_id:'old'}}).people,[null,null]);
assert.deepEqual(isolated.pg3Pose({...data,telemetry:{...t,source:'HC_SR04'}}).people,[null,null]);
assert.deepEqual(isolated.pg3Pose({...data,run:{...data.run,state:'COMPLETED'}}).people,[null,null]);
assert.equal(isolated.pg3Pose({...data,run:{...data.run,x:NaN}}).people[0],null);
const point=isolated.pg3Project(1,1,1,900,500,-.4,.6,1);assert.ok(Object.values(point).every(Number.isFinite));
const mock={createLinearGradient:()=>({addColorStop(){}}),createRadialGradient:()=>({addColorStop(){}})};
let fills=0;for(const k of ['clearRect','fillRect','beginPath','arc','moveTo','lineTo','closePath','stroke','strokeText','fillText'])mock[k]=()=>{};mock.fill=()=>fills++;
isolated.pg3Draw(mock,900,500,pose,[{visible:true,x:-1.4,z:0,dir:1,moving:true},{visible:true,x:1.4,z:.28,dir:-1,moving:true}],{yaw:-28,pitch:35,zoom:100},2000);assert.ok(fills>100);
console.log('PASS: independent 3D widget, FlowFuse-compatible component methods, projection and data guards.');
for(const file of ['flow.json','flow.docker.json']){
  const nodes=JSON.parse(fs.readFileSync(path.join(root,'node-red',file)));
  const prefix=nodes.find(n=>n.type==='ui-base').path;
  const health=nodes.find(n=>n.id==='pgHealthIn');
  const csvRoute=nodes.find(n=>n.id==='pgCsvIn');
  assert.equal(health.url,'/people-gate-api/health');
  assert.equal(csvRoute.url,'/people-gate-api/export.csv');
  assert.ok(!nodes.filter(n=>n.type==='http in').some(n=>n.url===prefix||n.url.startsWith(prefix+'/')),'API must not be inside Dashboard router');
  assert.ok(nodes.find(n=>n.id==='pg-ui').format.includes('href="'+csvRoute.url+'"'));
  const h=new Function('msg','flow',nodes.find(n=>n.id==='pg-health').func)({},ctx);
  assert.equal(h.payload.app,'people-gate-v3');
  assert.equal(h.headers['Content-Type'],'application/json');
  const c=new Function('msg','flow',nodes.find(n=>n.id==='pg-csv').func)({},ctx);
  assert.ok(c.headers['Content-Type'].startsWith('text/csv'));
}
assert.ok(fs.readFileSync(path.join(root,'start.ps1'),'utf8').includes('http://127.0.0.1:11880/people-gate-api/health'));
console.log('PASS: isolated HTTP API paths, matching launcher and CSV links, JSON and CSV responses.');

assert.equal(isolated.pg3ShouldAlarm(true,3,3),false);
assert.equal(isolated.pg3ShouldAlarm(true,4,3),true);
assert.equal(isolated.pg3ShouldAlarm(false,4,3),false);
assert.equal(isolated.pg3ShouldAlarm(true,2,3),false);
for(let i=1;i<=4;i++){
  const pending={...data,run:{...data.run,direction:1,entry_no:i,entry_confirmed:false}};
  const confirmed={...pending,run:{...pending.run,entry_confirmed:true}};
  assert.equal(isolated.pg3Pose(pending).people[0].text,'Khách #'+i+' · chờ');
  assert.equal(isolated.pg3Pose(confirmed).people[0].text,'Khách #'+i);
  assert.equal(isolated.pg3Pose(confirmed).people[0].confirmed,true);
}
assert.equal(isolated.pg3EntryLabel({direction:-1},0).text,'Khách ra');
assert.equal(isolated.pg3EntryLabel({direction:0},0).confirmed,false);
assert.ok(ui.includes('AudioContext')&&ui.includes('frequency.value=1000'));
console.log('PASS: alarm threshold, offline guard, sequential entry labels and confirmation.');
