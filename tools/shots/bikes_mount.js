const M = Module, sleep = ms => new Promise(r => setTimeout(r, ms)), key = (k, d) => M._wasm_key(k, d, 0);
const buf = M._malloc(16 * 64), out = [];
const spots = [[-250,350],[-200,860],[-480,620],[-700,900],[-400,1100],[-900,700],[30,1000],[-1000,1300],[-600,250],[-1200,500]];
const _x = [[-250,350],[-480,620],[-700,900],[-400,1100],[-900,700],[-150,900],[30,1000],[-1000,1300],[-600,250],[-220,620],[-1200,500],[-800,1200]];
for (const [x, z] of spots) {
  M._wasm_dev_tp(x, z, 0); await sleep(3500);
  const n = M._wasm_dev_wetbikes(buf, -64), f = M.HEAPF32.slice(buf >> 2, (buf >> 2) + n * 4);
  for (let i = 0; i < Math.min(n, 5); i++) {
    const bx = f[i*4], bz = f[i*4+1];
    let near = false;
    for (const [ox, oz] of [[1.2,0],[-1.2,0],[0,1.2],[0,-1.2],[1.6,1.6],[-1.6,-1.6]]) {
      M._wasm_dev_hero_at(bx + ox, bz + oz); await sleep(250);
      if (M._wasm_state() & 256) { near = true; break; }
    }
    if (!near) { out.push(`(${bx.toFixed(1)},${bz.toFixed(1)}) not near`); continue; }
    const b0 = M._wasm_dev_bails();
    key(21, 1); await sleep(120); key(21, 0); await sleep(2500);
    const mode = (M._wasm_state() >> 2) & 7;
    const b1 = M._wasm_dev_bails();
    key(0, 1); await sleep(1500); key(0, 0); await sleep(1200);
    const b2 = M._wasm_dev_bails();
    out.push(`(${bx.toFixed(1)},${bz.toFixed(1)}) mode=${mode} bailMount=${b1-b0} bailRide=${b2-b1} why=${b2>b0 ? (p => { const u = new Uint8Array(M.HEAPF32.buffer); let t = ''; while (u[p]) t += String.fromCharCode(u[p++]); return t; })(M._wasm_dev_bail_why()) : '-'}`);
    if (((M._wasm_state() >> 2) & 7) != 0) { key(21, 1); await sleep(120); key(21, 0); await sleep(1500); }
  }
}
return out.join('\n');
