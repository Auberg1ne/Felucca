/* SPDX-License-Identifier: GPL-3.0-only */
/* Local preparation only. No transport authority, device handle or implicit audio startup. */
(()=>{
 const LIMIT=Object.freeze({file:16*1024*1024,frames:1500000,seconds:30,channels:2,rate:22050,payload:81408,header:480});
 const BLOCKED='Physical upload BLOCKED: native handlers do not enforce GRAINSTORM/live-owner quiescence. Separate firmware approval required. No sample commands will be sent.';
 const fail=s=>{throw new Error(s);};
 function wavMeta(buffer){
  if(!(buffer instanceof ArrayBuffer)||buffer.byteLength>LIMIT.file||buffer.byteLength<44)fail('WAV file size invalid (limit16MiB)');
  const b=new Uint8Array(buffer),v=new DataView(buffer),str=(o,n)=>String.fromCharCode(...b.subarray(o,o+n));
  if(str(0,4)!=='RIFF'||str(8,4)!=='WAVE'||v.getUint32(4,true)!==b.length-8)fail('Invalid/truncated RIFF WAV');
  let fmt,data;
  for(let o=12;o<b.length;){
   if(o+8>b.length)fail('Truncated WAV chunk');const n=v.getUint32(o+4,true),at=o+8,end=at+n;
   if(end>b.length)fail('Truncated WAV data');const id=str(o,4);
   if(id==='fmt '){if(fmt||n<16)fail('Invalid/duplicate WAV format');const tag=v.getUint16(at,true),channels=v.getUint16(at+2,true),rate=v.getUint32(at+4,true),bits=v.getUint16(at+14,true);
    if(!((tag===1&&[8,16,24,32].includes(bits))||(tag===3&&[32,64].includes(bits)))||channels<1||channels>2||rate<8000||rate>192000)fail('Supported import: PCM/float WAV, mono/stereo,8–192kHz');
    const frame=channels*(bits/8);if(v.getUint16(at+12,true)!==frame||v.getUint32(at+8,true)!==rate*frame)fail('Invalid WAV alignment');fmt={tag,channels,rate,bits,frame};
   }else if(id==='data'){if(data||!fmt)fail('WAV requires one fmt before data');data={offset:at,length:n};}
   else if(id==='smpl'&&n>=36&&v.getUint32(at+28,true))fail('WAV loop metadata not supported; explicit loop conversion required');
   o=end+(n&1);if(o>b.length)fail('Missing WAV pad byte');
  }
  if(!fmt||!data||!data.length||data.length%fmt.frame)fail('Empty or partial WAV frame');
  const frames=data.length/fmt.frame,seconds=frames/fmt.rate;
  if(frames>LIMIT.frames||seconds>LIMIT.seconds)fail('Local decode limit:30seconds /1,500,000 frames');
  return {...fmt,...data,frames,seconds};
 }
 function make(E){
  function decode(buffer){const meta=wavMeta(buffer),w=E.parseWav(buffer);for(const x of w.x)if(!Number.isFinite(x)||Math.abs(x)>1)fail('Nonfinite or out-of-range float audio; no silent clipping');
   const raw=Float64Array.from(E.resample(w.x,w.sr,LIMIT.rate));if(!raw.length)fail('Empty converted audio');return {meta,raw};}
  function prepare(raw,a,b,name,root=60,normalize=false){
   if(!(raw instanceof Float64Array)||raw.length>LIMIT.seconds*LIMIT.rate||!Number.isInteger(a)||!Number.isInteger(b)||a<0||b>raw.length||a>=b||!Number.isInteger(root)||root<0||root>127)fail('Invalid trim/root');
   if(!/^[\x20-\x7e]{1,8}$/.test(name)||!name.trim())fail('Name requires1–8 printable ASCII characters');
   const n=b-a;if(Math.ceil(n/2)>LIMIT.payload)fail('Trim exceeds80KiB per-upload ceiling including512B overhead; audio was not truncated');
   let peak=0;for(let i=a;i<b;i++){const x=raw[i];if(!Number.isFinite(x)||Math.abs(x)>1)fail('Invalid audio');peak=Math.max(peak,Math.abs(x));}
   const gain=normalize&&peak?30000/(32768*peak):1,pcm=new Int16Array(n);
   for(let i=0;i<n;i++)pcm[i]=Math.max(-32768,Math.min(32767,Math.trunc(raw[a+i]*32768*gain)));
   const result=E.buildSlot(name,[{s:pcm,root}]);validate(result.hdr,result.data);
   return {...result,pcm,decoded:decodePCM(result.hdr,result.data),samples:n,seconds:n/LIMIT.rate,rate:LIMIT.rate,normalization:normalize,fade:false};
  }
  function validate(h,d){
   if(!(h instanceof Uint8Array)||h.length!==480||!(d instanceof Uint8Array)||!d.length||d.length>LIMIT.payload)fail('Invalid FSMP lengths');
   const v=new DataView(h.buffer,h.byteOffset,h.byteLength);
   if(v.getUint32(0,true)!==0x504d5346||v.getUint16(4,true)!==1||h[6]<1||h[6]>16||h[7]||v.getUint32(16,true)!==d.length||v.getUint32(20,true)!==E.crc32(d)||v.getUint32(24,true)||v.getUint32(28,true))fail('Invalid FSMP header/CRC or unsupported reserved format');
   for(let j=0;j<h[6];j++){const o=32+j*28,off=v.getUint32(o,true),n=v.getUint32(o+4,true),ls=v.getUint32(o+8,true),le=v.getUint32(o+12,true),rate=v.getUint32(o+16,true),root=v.getInt16(o+20,true);
    if(!n||off>d.length||Math.ceil(n/2)>d.length-off||ls>le||le>=n||!rate||rate>262144||root<0||root>2032||h[o+24]>88||h[o+25]>h[o+26]||h[o+26]>127||h[o+27]>1)fail('Invalid FSMP zone');
   }return true;
  }
  function decodePCM(h,d){validate(h,d);const v=new DataView(h.buffer,h.byteOffset,h.byteLength),n=v.getUint32(36,true),off=v.getUint32(32,true),out=new Int16Array(n);let pred=0,idx=0;
   for(let i=0;i<n;i++){const code=(d[off+(i>>1)]>>((i&1)*4))&15,step=E.IMA_STEP[idx];let vd=step>>3;if(code&4)vd+=step;if(code&2)vd+=step>>1;if(code&1)vd+=step>>2;pred=Math.max(-32768,Math.min(32767,pred+(code&8?-vd:vd)));idx=Math.max(0,Math.min(88,idx+E.IMA_IDX[code&7]));out[i]=pred;}return out;
  }
  return Object.freeze({decode,prepare,validate,decodePCM});
 }
 globalThis.CGSampleLab=Object.freeze({LIMIT,BLOCKED,physicalUploadAvailable:false,wavMeta,make});
})();
