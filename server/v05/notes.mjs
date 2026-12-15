import {createCanvas,GlobalFonts} from '@napi-rs/canvas';
import {randomInt} from 'node:crypto';
import * as z from 'zod/v4';

export function render(text, height) {
  const font=['Noto Sans CJK SC','Microsoft YaHei','Noto Sans SC','Noto Sans CJK JP'].find(f=>GlobalFonts.families.some(x=>x.family===f));
  if(!font) throw Error('请在服务端安装 Noto Sans CJK SC 字体并重启');
  const canvas=createCanvas(320,height), c=canvas.getContext('2d');
  for(let size=height===64?22:24;size>=20;size-=2){
    c.font='normal '+size+'px "'+font+'"';
    const lines=[];
    for(const p of text.trim().split(/\r?\n/)){
      let line='';
      for(const ch of p){
        if(c.measureText(line+ch).width>294){lines.push(line);line='';}
        line+=ch;
      }
      lines.push(line);
    }
    const step=size+(height===64?6:10);
    if(lines.length*step>height-6)continue;
    c.textAlign='center';c.textBaseline='middle';c.fillStyle='white';
    lines.forEach((l,i)=>c.fillText(l,160,height/2+(i-(lines.length-1)/2)*step));
    const rgba=c.getImageData(0,0,320,height).data, buf=Buffer.alloc(height*40);
    for(let i=0;i<320*height;i++)if(rgba[i*4+3]>=100)buf[i>>3]|=128>>(i&7);
    if(!buf.some(Boolean)) throw Error('没有可显示的文字');
    return buf;
  }
  throw Error('文字或换行过多，请缩短后重试');
}
let id=randomInt(1,0x7fffffff), note=null;
export function clear(){id=(id+1)>>>0||1;note=null;}
export function registerNotes(server,faces,setFace){
  const duration=z.number().int().min(0).max(3600).default(15).describe('显示秒数，0 表示保留到触摸或替换');
  const text=z.string().trim().min(1).max(100);
  function show({text,duration,face}){
    const height=face?64:240;
    let data;
    try {data=render(text,height);}catch(e){return {isError:true,content:[{type:'text',text:e.message}]};}
    if(face)setFace(faces[face]);else clear();
    note={data,height,duration};
    return {content:[{type:'text',text:'已保存最新留言，等待设备读取。'}]};
  }
  server.registerTool('show_text',{description:'显示全屏中文留言，替换旧留言。',inputSchema:z.object({text,duration})},show);
  server.registerTool('show_message',{description:'设定表情并在屏幕底部显示短字幕。',inputSchema:z.object({text,duration,face:z.enum(['normal','happy','shy','sad','auto'])})},show);
  server.registerTool('clear_text',{description:'清除留言，保留表情',inputSchema:z.object({})},async()=>{
    clear();return {content:[{type:'text',text:'已清除服务端留言。'}]};
  });
}
export function pollNote(req,res,face){
  if(note && req.headers['x-note-dismissed']===String(id))clear();
  res.setHeader('Cache-Control','no-store');
  if(req.headers['x-note-version']===String(id)){res.writeHead(204);return res.end();}
  const head=Buffer.alloc(12);
  head.writeUInt32LE(id);head.writeUInt32LE(note?.duration??0,4);
  head[8]=face+1;head[9]=note?.height??0;
  const data=note?Buffer.concat([head,note.data]):head;
  res.writeHead(200,{'Content-Type':'application/octet-stream','Content-Length':data.length});
  res.end(data);
}
