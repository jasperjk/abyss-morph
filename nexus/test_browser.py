import os,sys,subprocess,threading,json
from pathlib import Path
os.chdir(Path(__file__).resolve().parent)
sys.path.insert(0,str(Path.cwd()))
from REMOTE import Relay,Server,Handler
s=Server(('127.0.0.1',0),Handler)
s.relay=Relay()
threading.Thread(target=s.serve_forever,daemon=True).start()
js=r"""
const {chromium}=require('playwright'), assert=require('node:assert/strict');
const {port,keys}=JSON.parse(require('fs').readFileSync(0,'utf8'));
const base='http://127.0.0.1:'+port;
(async()=>{
 const browser=await chromium.launch({channel:'chrome',headless:true,args:['--disable-background-networking','--disable-gpu','--mute-audio']});
 try{
 const ctx=await browser.newContext({permissions:[],serviceWorkers:'block'});let errors=[];
 await ctx.addInitScript(()=>Object.defineProperty(navigator,'requestMIDIAccess',{value:()=>{throw Error('MIDI unavailable in test')}}));
 await ctx.route('**/*',r=>r.request().url().startsWith(base+'/')||r.request().url().startsWith('file:')?r.continue():r.abort());
 ctx.on('page',p=>p.on('pageerror',e=>errors.push(e.name)));
 let p=await ctx.newPage();p.setDefaultTimeout(4500);
 await p.goto(base+'/desktop#'+keys.desktop);await p.waitForFunction(()=>document.querySelector('#remoteStatus').textContent.includes('WAITING'),null,{timeout:5000});
 assert(!(await p.locator('#remoteArm').isChecked()));await p.close();
 console.log('PASS desktop relay pairing disarmed, MIDI disabled');
 const api=async (path,data,key=keys.desktop)=>fetch(base+'/api/'+path,{method:'POST',headers:{'Content-Type':'application/json',Authorization:'Bearer '+key},body:JSON.stringify(data)});
 assert.equal((await api('state',{},'invalid')).status,403);
 const chain=['FX1','FX2','AMP','CAB','DEL','MOD','REV','EQ'];
 let state={slot:53,armed:false,revision:'demo1',chain,blocks:Object.fromEntries(chain.map(n=>[n,false])),details:Object.fromEntries(chain.map(n=>[n,{title:n,variant:0,params:[{label:'Mix',display:'50%',editable:true,t:.5,min:0,max:100,decimals:0,unit:'%'}]}]))};
 assert((await api('publish',{state})).ok);
 p=await ctx.newPage();p.setDefaultTimeout(5000);await p.setViewportSize({width:390,height:844});
 await p.goto(base+'/#'+keys.phone);
 await p.locator('#chain .tile').first().waitFor();assert.equal(await p.locator('#chain .tile').count(),8);
 assert.equal(await p.locator('#slot').textContent(),'P54');assert(await p.locator('#toggle').isDisabled());
 for(let w of [360,390,430]){await p.setViewportSize({width:w,height:844});assert(await p.evaluate(()=>document.documentElement.scrollWidth<=innerWidth))}
 await p.locator('#chain .tile').last().click();
 state.armed=true;state.revision='demo2';assert((await api('publish',{state})).ok);
 await p.locator('#toggle').click();
 let cmd=(await (await api('take',{})).json()).command;assert.deepEqual(cmd.action,{kind:'toggle',name:'EQ',on:true});
 await api('result',{id:cmd.id,result:'VERIFIED mock'});
 state.armed=false;state.blocks.EQ=true;state.revision='demo3';await api('publish',{state});
 await p.waitForFunction(()=>document.querySelector('#toggle').disabled&&document.querySelector('#status').textContent.includes('VIEW ONLY'),null,{timeout:5000});
 assert.deepEqual(errors,[]);console.log('PASS phone link, P54 mock, eight controls, view only, EQ command, disarm, unauthorized rejection, Chrome',browser.version());
 }finally{await browser.close()}
})().catch(e=>{console.log(e.name,e.message.split('\n')[0].replace(/#.*/,'').slice(0,130));process.exitCode=1});
"""
try:

 r=subprocess.run(['node','-e',js],input=json.dumps(dict(port=s.server_port,keys=s.relay.keys)),text=True,timeout=28,capture_output=True)
 print(r.stdout.strip())
 if r.returncode: raise SystemExit('Browser check failed. Check Node, Playwright and Chrome.')
finally:
 s.shutdown();s.server_close()
