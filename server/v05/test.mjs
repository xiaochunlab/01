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
  const notes=(extra={})=>get('/api/device/notes',{headers:{authorization:'Bearer '+DEVICE_TOKEN,...extra}});
  const call=(name,args)=>rpc('tools/call',{name,arguments:args});
  const frame=async()=>Buffer.from(await (await notes()).arrayBuffer());
  assert.equal((await get('/api/device/notes')).status,401);
  await call('show_text',{text:'宝宝，辛苦啦！\n\n记得喝口水呀。',duration:0});
  const full=await frame();
  assert.equal(full.length,9612);assert.equal(full[9],240);assert.equal(full.readUInt32LE(4),0);
  const id=String(full.readUInt32LE());
  assert.equal((await notes({'X-Note-Version':id})).status,204);
  assert.equal((await notes({'X-Note-Dismissed':id})).headers.get('content-length'),'12');
  await call('show_message',{text:'今天也要开心呀！',face:'happy',duration:15});
  const strip=await frame();
  assert.equal(strip.length,2572);assert.equal(strip[8],2);assert.equal(strip.readUInt32LE(4),15);
  assert.equal((await notes({'X-Note-Dismissed':id})).headers.get('content-length'),'2572');
  assert.equal((await call('show_message',{face:'happy',text:'字'.repeat(90)})).isError,true);
  await call('clear_text',{});
  assert.equal((await frame()).length,12);
  await call('show_text',{text:'试试自动切换'});
  await call('set_face',{face:'auto'});
  assert.equal((await frame()).length,12);
  if(process.env.PREVIEW){
    const {createCanvas}=await import('@napi-rs/canvas');
    const c=createCanvas(320,240),ctx=c.getContext('2d');
    for(let i=0;i<76800;i++){
      ctx.fillStyle=full[12+(i>>3)]&(128>>(i&7))?'#71c4ff':'#112233';
      ctx.fillRect(i%320,i/320|0,1,1);
    }
    (await import('node:fs')).writeFileSync('preview.png',c.toBuffer('image/png'));
  }
});