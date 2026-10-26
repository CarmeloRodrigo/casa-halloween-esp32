import fs from 'node:fs';
import vm from 'node:vm';
import assert from 'node:assert/strict';
const english=process.env.UI_LANGUAGE==='en';
const source=fs.readFileSync(new URL(english?'../src/home_ui_en.h':'../src/home_ui.h',import.meta.url),'utf8');
const script=source.match(/<script>([\s\S]*?)<\/script>/)[1];
const elements=new Map();
function parse(html){
  for(const match of html.matchAll(/<(button|div|span|p)\b([^>]*)>/g)){
    const attrs=Object.fromEntries([...match[2].matchAll(/([\w-]+)="([^"]*)"/g)].map(m=>[m[1],m[2]]));
    if(!attrs.id)continue;
    const el={attrs,tag:match[1],disabled:false,textContent:'',listeners:{},
      addEventListener(type,fn){this.listeners[type]=fn},
      setAttribute(key,value){this.attrs[key]=value}};
    Object.defineProperty(el,'innerHTML',{set:parse});elements.set(attrs.id,el);
  }
}
parse(source.slice(0,source.indexOf('<script>')));
let live={scene:0,intro:false,message:'La casita está dormida',lights:Array(7).fill(false)};
let fail=false,delayed=false,releasePoll;
const calls=[];
const context=vm.createContext({document:{getElementById:id=>{assert(elements.has(id),'Missing '+id);return elements.get(id)},querySelectorAll:selector=>[...elements.values()].filter(e=>e.tag==='button')},URLSearchParams,AbortController,setTimeout,clearTimeout,setInterval:()=>0,
  fetch:async(path,options)=>{
    calls.push({path,body:options.body});
    if(fail)throw new Error('Offline');
    if(path==='/api/live'&&delayed){const old=structuredClone(live);await new Promise(r=>releasePoll=r);return{ok:true,json:async()=>old}}
    if(path==='/api/manual'){
      live.scene=0;live.intro=false;
      live.lights[Number(options.body.get('target'))]=options.body.get('enabled')==='1';
    }
    if(path==='/api/scene'){live.scene=Number(options.body.get('id'));live.intro=true;live.lights.fill(false)}
    if(path==='/api/live/off'){live.scene=0;live.intro=false;live.lights.fill(false)}
    return{ok:true,json:async()=>structuredClone(live)};
  }});
vm.runInContext(script,context);
await new Promise(r=>setImmediate(r));
for(let i=0;i<7;i++){
  await elements.get('light'+i).listeners.click();
  assert.equal(calls.at(-1).path,'/api/manual');
  assert.equal(calls.at(-1).body.get('target'),String(i));
  assert.equal(calls.at(-1).body.get('enabled'),'1');
  assert.equal(elements.get('light'+i).attrs['aria-pressed'],'true');
  await elements.get('light'+i).listeners.click();
  assert.equal(calls.at(-1).body.get('enabled'),'0');
}
for(let i=1;i<=4;i++){
  await elements.get('scene'+i).listeners.click();
  assert.equal(calls.at(-1).path,'/api/scene');
  assert.equal(calls.at(-1).body.get('id'),String(i));
  assert.equal(elements.get('scene'+i).attrs['aria-pressed'],'true');
}
// A manual action interrupts the active story without another confirmation or save.
await elements.get('light4').listeners.click();
assert.equal(live.scene,0);assert(live.lights[4]);
await elements.get('off').listeners.click();
assert(live.lights.every(on=>!on));assert.equal(calls.at(-1).path,'/api/live/off');
// An old polling response must not undo feedback from a newer tap.
delayed=true;
const polling=vm.runInContext('refresh()',context);
await new Promise(r=>setImmediate(r));
await elements.get('light0').listeners.click();
releasePoll();await polling;
assert.equal(elements.get('light0').attrs['aria-pressed'],'true');
delayed=false;fail=true;
await elements.get('scene1').listeners.click();
assert(!elements.get('scene1').disabled);assert.match(elements.get('status').textContent,english?/I cannot find/:/No encuentro/);
assert(!calls.some(c=>c.path==='/api/settings'),'Play never overwrites setup');
assert.match(source,/href="\/setup"/);
console.log('PASS: seven direct toggles, four stories, interruption, blackout, polling race, network errors and setup separation.');
