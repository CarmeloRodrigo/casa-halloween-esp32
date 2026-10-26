// Local UI preview only. It simulates the ESP32; it does not control LEDs.
import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..');
const english=process.env.UI_LANGUAGE==='en';
const defaults=()=>({enabled:true,plEnabled:true,wsEnabled:true,cycleColors:true,plBrightness:160,wsBrightness:70,houseMode:1,groupSize:3,interval:850,
  props:[{color:'#24FF18',brightness:200,mode:3,enabled:true},{color:'#FF5808',brightness:230,mode:2,enabled:true},{color:'#FFD078',brightness:200,mode:1,enabled:true},{color:'#FFD078',brightness:200,mode:1,enabled:true},{color:'#1260FF',brightness:200,mode:4,enabled:true}],
  floors:[{color:'#FF740C',count:13,enabled:true},{color:'#8D32FF',count:13,enabled:true}]});
let state=defaults();
let live={scene:0,intro:false,message:'Vista de prueba: sin LED conectados',lights:Array(7).fill(true)};
let started=0,night=[];
function currentLive(){
  const t=Date.now()-started;
  if(live.scene===1){live.lights=[false,false,t>1400,t>3500,t>600,t>5700,t>5700];live.intro=t<7500}
  if(live.scene===2){live.lights=[t>1900,t>400,t>4400,t>4400,t>3600,t>6100,t>6100];live.intro=t<7900}
  if(live.scene===3){live.lights=[t>100,t>100,t>100,t>100,t>100,t>1500,t>1500];live.intro=t<3000}
  if(live.scene===4){live.lights=t<4000?[...night]:Array(7).fill(false);live.intro=t<4000;if(!live.intro)live.scene=0}
  live.message=english?(live.scene?(live.intro?'The story is starting…':'The windows are playing'):'Tap a light to play'):(live.scene?(live.intro?'La historia está empezando…':'Las ventanas están jugando'):'Toca una luz para jugar');
  return live;
}
http.createServer(async(req,res)=>{
  res.setHeader('Cache-Control','no-store');
  if(req.url==='/'||req.url==='/setup'){
    const source=fs.readFileSync(path.join(root,req.url==='/'?(english?'src/home_ui_en.h':'src/home_ui.h'):(english?'src/web_ui_en.h':'src/web_ui.h')),'utf8');
    res.setHeader('Content-Type','text/html; charset=utf-8');
    return res.end(source.split('R"HTML(')[1].split(')HTML";')[0]);
  }
  if(req.method==='POST'){
    let body='';for await(const chunk of req)body+=chunk;
    const args=new URLSearchParams(body);
    currentLive();
    if(req.url==='/api/scene'){night=[...live.lights];live.scene=Number(args.get('id'));live.intro=true;started=Date.now()}
    if(req.url==='/api/manual'){live.scene=0;live.intro=false;live.lights[Number(args.get('target'))]=args.get('enabled')==='1'}
    if(req.url==='/api/live/off'){live.scene=0;live.intro=false;live.lights.fill(false)}
    if(req.url==='/api/off')state.enabled=false;
    if(req.url==='/api/defaults')state=defaults();
    if(req.url==='/api/settings'){
      const next=structuredClone(state);
      for(const key of ['enabled','plEnabled','wsEnabled','cycleColors'])next[key]=args.get(key)==='1';
      for(const key of ['plBrightness','wsBrightness','houseMode','groupSize','interval'])next[key]=Number(args.get(key));
      for(const [type,list,prefix] of [['props',next.props,'p'],['floors',next.floors,'f']]){
        list.forEach((item,i)=>Object.keys(item).forEach(key=>{
          const val=args.get(prefix+i+'_'+key);
          if(val===null)throw new Error('Missing field '+prefix+i+'_'+key);
          item[key]=key==='enabled'?val==='1':key==='color'?val:Number(val);
        }));
      }
      state=next;
    }
  }
  if(['/api/live','/api/live/off','/api/manual','/api/scene'].includes(req.url)){
    res.setHeader('Content-Type','application/json');return res.end(JSON.stringify(currentLive()));
  }
  if(req.url.startsWith('/api/')){
    res.setHeader('Content-Type','application/json');return res.end(JSON.stringify(state));
  }
  res.writeHead(404);res.end();
}).listen(8765,'127.0.0.1',()=>console.log('UI preview (simulated ESP32): http://127.0.0.1:8765'));
