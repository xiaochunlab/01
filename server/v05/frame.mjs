import {render} from './notes.mjs';
const [, , , text, seconds] = process.argv;
const duration = Number(seconds);
if (!text?.trim() || text.length > 100 || !Number.isInteger(duration) || duration < 0 || duration > 3600)
  throw Error('请使用 1 至 100 个字符，显示秒数须为 0 至 3600 的整数');
const header = Buffer.alloc(12);
header.writeUInt32LE(505);
header.writeUInt32LE(duration, 4);
header[8] = 2; // happy after dismissal
header[9] = 240;
const frame = Buffer.concat([header, render(text, 240)]);
let sum = 2166136261;
for (const b of frame) sum = Math.imul(sum ^ b, 16777619) >>> 0;
console.log(sum.toString(16));
console.log(frame.toString('hex'));
console.log('320x240 / ' + frame.length + ' bytes / checksum ' + sum.toString(16));
if (process.argv[2] === 'preview') {
  const {createCanvas} = await import('@napi-rs/canvas');
  const {mkdtempSync, writeFileSync} = await import('node:fs');
  const {tmpdir} = await import('node:os');
  const {join} = await import('node:path');
  const canvas = createCanvas(320,240);
  const ctx = canvas.getContext('2d');
  ctx.fillStyle = '#112233';
  ctx.fillRect(0,0,320,240);
  ctx.fillStyle = '#71c4ff';
  for(let i=0;i<76800;i++)
    if(frame[12+(i>>3)] & (128>>(i&7))) ctx.fillRect(i%320,i/320|0,1,1);
  const path = join(mkdtempSync(join(tmpdir(),'xu01-')), 'preview.png');
  writeFileSync(path,canvas.toBuffer('image/png'));
  console.log(path);
}
