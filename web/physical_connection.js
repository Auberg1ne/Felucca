/* SPDX-License-Identifier: GPL-3.0-only */
/* USB-MIDI default read-only policy; exact transaction grants only. Existing editor Link and dev identity remain owners. */
(() => {
  const leases = new Map(); // At most four port identities, including unfinished closes.
  const error = (code, message = code) => Object.assign(new Error(message), { code });
  function allowed([cmd, a]) {
    if (!Array.isArray(a) || a.length > 10 || !a.every(x => Number.isInteger(x) && x >= 0 && x < 128)) return false;
    if ([1, 4, 15, 25, 27].includes(cmd)) return a.length === 0;
    if (cmd === 5 || cmd === 2) return a.length === 2 && a[0] <= 1;
    if (cmd === 10) return a.length === 1;
    if (cmd === 9) return a.length === 2 && a[0] === 2 && a[1] < 4;
    if (cmd === 29) return a.length === 1 && a[0] < 4;
    if (cmd === 31) return a.length === 2 && a[0] < 4;
    if (cmd !== 82 || a[1] !== 1 || a[2] !== 1 || !(a[3] + 128 * a[4])) return false;
    return (a[0] === 0 && a.length === 7 && [118, 119].includes(a[5] + 128 * a[6])) ||
      (a[0] === 1 && a.length === 8 && a[5] < 4) || (a[0] === 3 && a.length === 6 && a[5] < 4) || (a[0] === 5 && a.length === 5);
  }
  function mutationShape([cmd,a]) {
    if(!Array.isArray(a)||a.length>10||!a.every(x=>Number.isInteger(x)&&x>=0&&x<128))return false;
    if(cmd===27)return a.length===1&&a[0]<4;
    if(cmd===3)return a.length===4&&a[0]===1&&[0,1,3,4,5,6,7,8,9,10,11,24].includes(a[1]);
    return cmd===82&&a.length===10&&a[0]===2&&a[1]===1&&a[2]===1&&(a[3]+128*a[4])>0&&a[5]<4&&globalThis.CGParameters?.TRACK_IDS.includes(a[6]+128*a[7]);
  }
  function readOnlyLink(Link, send, alive, permit=()=>false, transmitted=()=>{}) {
    let pending = 0, closed = false;
    const link = new Link(bytes => {
      if (closed || !alive()) throw error('CLOSED');
      const r=[bytes[4],bytes.slice(5,-1)],write=!allowed(r);
      if(write&&(!mutationShape(r)||!permit(r)))throw error('READ_ONLY');
      if(write)transmitted(r);
      send(bytes);
    }, { timeout: 800 });
    return Object.freeze({
      get idle() { return link.idle; },
      get lastSent() { return link.lastSent; },
      hasQueued(key){return link.hasQueued(key);},
      get cur(){return link.cur?{key:link.cur.key}:null;},
      request(r) {
        if (closed || !alive()) return Promise.reject(error('CLOSED'));
        if (!Array.isArray(r) || (!allowed(r)&&(!mutationShape(r)||!permit(r)))) return Promise.reject(error('READ_ONLY', 'Physical writes are not authorized'));
        if (pending >= 4) return Promise.reject(error('BUSY'));
        pending++;
        return link.request([r[0], [...r[1]]], { timeout: 800, retries: 0 }).then(a => {
          if (closed || !alive()) throw error('CLOSED');
          if (!Array.isArray(a) || a.length > 658 || !a.every(x => Number.isInteger(x) && x >= 0 && x < 128)) throw error('MALFORMED');
          return a;
        }).finally(() => pending--);
      },
      receive(bytes) {
        if (closed || !alive()) return;
        if(!bytes || bytes[0]!==240 || bytes[1]!==125 || bytes[2]!==70 || bytes[3]!==76)return;
        if (bytes.length > 664) { link.close(); closed = true; return; }
        if (bytes.length >= 6 && bytes[0] === 240 && bytes[bytes.length - 1] === 247 &&
            !Array.from(bytes).slice(1, -1).every(x => Number.isInteger(x) && x >= 0 && x < 128)) { link.close(); closed = true; return; }
        link.receive(bytes);
      },
      close() { closed = true; link.close(); },
    });
  }
  // Ports are explicitly chosen by the user. No enumeration, fallback or auto-connect here.
  async function attach(d, input, output, Link, active, phase, signal) {
    if (!active() || signal.aborted) throw error('CANCELLED');
    const ports=[input,output];
    if(!ports.every(p=>p&&typeof p.id==='string'&&p.id.length<=256&&typeof p.open==='function'&&typeof p.close==='function')||typeof output.send!=='function')throw error('UNSUPPORTED','Invalid MIDI ports');
    const keys=['input:'+input.id,'output:'+output.id];
    if(keys.some(k=>leases.has(k))||leases.size+2>4)throw error('BUSY','Previous port operation still closing; retry explicitly or reload');
    keys.forEach(k=>leases.set(k,d));
    phase('opening');
    const opens=[input,output].map(port=>Promise.resolve().then(()=>port.open()));
    let cleanup;
    d.cleanup=()=>cleanup ||= Promise.allSettled([input,output].map((port,i)=>opens[i].catch(()=>{}).then(async()=>{
      if(leases.get(keys[i])!==d)return;
      if(port===input)port.onmidimessage=null;
      d.link?.close();
      try{await port.close();}finally{if(leases.get(keys[i])===d)leases.delete(keys[i]);}
    })));
    try {
      await new Promise((resolve,reject)=>{
        let settled=false;
        const done=e=>{if(settled)return;settled=true;clearTimeout(timer);signal.removeEventListener('abort',cancel);e?reject(e):resolve();};
        const cancel=()=>done(error('CANCELLED'));
        const timer=setTimeout(()=>done(error('TIMEOUT','MIDI opening timed out')),2000);
        signal.addEventListener('abort',cancel,{once:true});
        Promise.all(opens).then(()=>done(!active()||signal.aborted?error('CANCELLED'):null),done);
      });
      if(!active()||signal.aborted)throw error('CANCELLED');
      d.link=readOnlyLink(Link,bytes=>output.send(bytes),active,r=>d.edits?.permit(r)===true,r=>d.edits?.transmitted(r));
      input.onmidimessage=e=>{if(active())d.link.receive(e.data);};
    } catch(e) {void d.cleanup();throw e;}
  }
  function validateInfo(info) {
    if (!/^FELUCCA [\x20-\x7e]{1,32}$/.test(info.version || '') || !Number.isInteger(info.nengines) || info.nengines < 1 || info.nengines > 32 ||
        !Number.isInteger(info.pcount) || info.pcount < 1 || info.pcount > 119 || !Number.isInteger(info.gcount) || info.gcount < 1 || info.gcount > 64 ||
        !Number.isInteger(info.pe0) || info.pe0 < 0 || info.pe0 + 8 !== info.pcount || !Number.isInteger(info.nstep) || info.nstep<1 || info.nstep>64 || !Number.isInteger(info.ntrk) || info.ntrk < 1 || info.ntrk > 4 ||
        (info.engineOnly!=null&&(!Number.isInteger(info.engineOnly)||info.engineOnly<0||info.engineOnly>=info.nengines)) || info.engines?.length !== info.nengines || !info.engines.every(s => typeof s === 'string' && s.length <= 16) || info.stable?.unsupported)
      throw error('UNSUPPORTED', 'Unsupported or malformed device identity');
    // Legacy protocols lack correlated stable snapshots: do not infer native119 support.
    if (info.stable?.count !== 119) throw error('UNSUPPORTED', 'U4.1 physical synchronization requires advertised stable-ID119; legacy parsing is preserved');
    return info;
  }
  const capabilities = (info, samples = null) => Object.freeze({
    transport: 'USB-MIDI SysEx', readOnly: true, parameters: info.stable?.count ?? info.pcount,
    tracks: info.ntrk, grain: info.engines.includes('GRAIN')&&(info.engineOnly==null||info.engineOnly===info.engines.indexOf('GRAIN')) ? 'supported' : 'unsupported',
    personalities: 'unknown: no explicit discovery field', fx: 'descriptor-derived', grainstorm: 'unknown: no protocol field',
    storage: samples ? 'metadata available' : 'temporarily unavailable', userSlots: samples?.nslots ?? null,
    sampleUpload: 'unavailable until U4.3', firmwareWrites: 'unsupported by this backend',
  });
  globalThis.CGPhysical = Object.freeze({ allowed, readOnlyLink, attach, validateInfo, capabilities });
})();
