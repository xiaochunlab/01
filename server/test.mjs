import {test} from 'node:test';
import assert from 'node:assert/strict';
import {randomBytes, randomInt} from 'node:crypto';
import {spawn} from 'node:child_process';
import {setTimeout as wait} from 'node:timers/promises';

test('MCP → state → device (loopback only)', async t => {
  const PORT = String(randomInt(30000,49000));
  const GPT01_TOKEN = randomBytes(32).toString('hex');
  const DEVICE_TOKEN = randomBytes(32).toString('hex');
  const child = spawn(process.execPath,['server.mjs'],{
    env:{...process.env,PORT,GPT01_TOKEN,DEVICE_TOKEN},stdio:'inherit'
  });
  t.after(()=>child.kill());
  const get=(path,opts)=>fetch('http://127.0.0.1:'+PORT+path,opts);
  const poll='/api/device/poll';
  for(let i=0;i<100;i++){
    if(await get(poll).catch(()=>null)) break;
    await wait(50);
  }
  assert.equal((await get(poll)).status,401);
  const read=()=>get(poll+'?token='+DEVICE_TOKEN).then(r=>r.text());
  assert.match(await read(),/^\d+,-1$/);
  assert.equal((await get('/api/control?face=1',{method:'POST',headers:{authorization:'Bearer '+DEVICE_TOKEN}})).status,401);
  const rpc=async(method,params)=>{
    const r=await get('/mcp',{method:'POST',headers:{
      'X-Internal-Auth':GPT01_TOKEN,'content-type':'application/json',accept:'application/json, text/event-stream'
    },body:JSON.stringify({jsonrpc:'2.0',id:1,method,params})});
    assert.equal(r.status,200);
    const raw=await r.text();
    return JSON.parse(raw.startsWith('event:') ? raw.match(/^data: *(.*)$/m)[1] : raw).result;
  };
  assert.equal((await rpc('tools/list',{})).tools[0].name,'set_face');
  for (const [n,face] of ['auto','normal','happy','shy','sad','halloween'].entries()) {
    const result=await rpc('tools/call',{name:'set_face',arguments:{face}});
    assert.equal(await read(),result.structuredContent.version+','+(n-1));
  }
});
