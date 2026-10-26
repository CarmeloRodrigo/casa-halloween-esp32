// Exercise the actual inline UI script with a small DOM fixture, without an ESP32.
import fs from 'node:fs';
import vm from 'node:vm';
import assert from 'node:assert/strict';
const english=process.env.UI_LANGUAGE==='en';
const html=fs.readFileSync(new URL(english?'../src/web_ui_en.h':'../src/web_ui.h',import.meta.url),'utf8');
const script=html.match(/<script>([\s\S]*?)<\/script>/)[1];
const elements=new Map();
function parse(markup){
  for(const match of markup.matchAll(/<(input|select|output|div|span|p|form|button)\b([^>]*)>/g)){
    const attr=Object.fromEntries([...match[2].matchAll(/([\w-]+)="([^"]*)"/g)].map(m=>[m[1],m[2]]));
    if(!attr.id)continue;
    const el={id:attr.id,type:attr.type||match[1],value:attr.value||'0',checked:false,disabled:false,textContent:'',error:'',listeners:{},min:attr.min,max:attr.max,
      addEventListener(type,fn){this.listeners[type]=fn},setCustomValidity(text){this.error=text},
      querySelectorAll(query){return [...elements.values()].filter(e=>query==='input[type=range]'?e.type==='range':['checkbox','range','number','color','select','button','submit'].includes(e.type))},
      reportValidity(){return [...elements.values()].every(e=>!e.error&&(e.type!=='number'||(Number(e.value)>=Number(e.min)&&Number(e.value)<=Number(e.max))))}};
    Object.defineProperty(el,'innerHTML',{set:parse});elements.set(el.id,el);
  }
}
parse(html.slice(0,html.indexOf('<script>')));
const initial={enabled:true,plEnabled:true,wsEnabled:true,cycleColors:true,plBrightness:160,wsBrightness:70,houseMode:1,groupSize:3,interval:850,
  props:[3,2,1,1,4].map((mode,i)=>({mode,enabled:true,brightness:200,color:['#24FF18','#FF5808','#FFD078','#FFD078','#1260FF'][i]})),
  floors:[13,13].map((count,i)=>({count,enabled:true,color:['#FF740C','#8D32FF','#20FF65'][i]}))};
const calls=[];let fail=false;
const context=vm.createContext({document:{getElementById:id=>{assert(elements.has(id),'Missing element '+id);return elements.get(id)},querySelectorAll:()=>[]},URLSearchParams,AbortController,setTimeout,clearTimeout,console,
  fetch:async(path,options)=>{
    calls.push({path,body:options.body});
    if(fail)throw new Error('Network unavailable');
    return {ok:true,json:async()=>path==='/api/off'?{...initial,enabled:false}:structuredClone(initial)};
  }});
vm.runInContext(script,context);
await new Promise(resolve=>setImmediate(resolve));
assert.equal(elements.get('p4_color').value,'#1260FF');
assert.equal(elements.get('f1_count').value,13);
assert(!elements.has('f2_count'),'No tower controls');
assert.match(elements.get('layout').textContent,/14–26/);
assert(!elements.get('save').disabled);
for(let mode=0;mode<=9;mode++){
  elements.get('houseMode').value=String(mode);
  elements.get('p0_enabled').checked=false;
  elements.get('f1_enabled').checked=false;
  await vm.runInContext('apply(false)',context);
  const call=calls.at(-1);
  assert.equal(call.path,'/api/settings');
  assert.equal(call.body.get('houseMode'),String(mode));
  assert.equal(call.body.get('p0_enabled'),'0');
  assert.equal(call.body.get('f1_enabled'),'0');
  assert.equal(call.body.get('f1_count'),'13'); // Disabled floors retain their physical length.
  assert.equal([...call.body].length,36);
}
await vm.runInContext('apply(true)',context);
assert.equal(calls.at(-1).body.get('save'),'1');
const before=calls.length;
elements.get('f0_count').value='300';
await vm.runInContext('apply(false)',context);
assert.equal(calls.length,before,'Reject a total above 300 before sending');
elements.get('f0_count').value='13';
await elements.get('off').listeners.click();
assert.equal(calls.at(-1).path,'/api/off');
assert.equal(elements.get('enabled').checked,false);
fail=true;
await vm.runInContext('apply(false)',context);
assert(!elements.get('save').disabled,'Unlock controls after network errors');
assert.match(elements.get('status').textContent,english?/Could not apply/:/No se pudo aplicar/);
assert.equal((html.match(/<option value="\d">/g)||[]).length,10);
console.log('PASS: initial scene, 10 programs, 36 settings, independent switches, layout, save, limits, blackout and network errors.');
