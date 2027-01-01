// High-speed repro v2: logs frame times, the adaptive-resolution probe (_wasm_dev_perf: scale,
// gpuMs, lite), and tile-audit snapshots every 100 ms around repeated nitro accelerations.
// Usage: node highspeed2.mjs [--url URL] [--size 1280x720] [--spots "x,z,yaw;..."] [--out DIR]
import { spawn } from 'node:child_process';
import fs from 'node:fs'; import os from 'node:os'; import path from 'node:path';
const a = process.argv.slice(2); const arg = (k, d) => { const i = a.indexOf(k); return i >= 0 ? a[i + 1] : d; };
const URL_ = arg('--url', 'http://127.0.0.1:8799/index.html'), SIZE = arg('--size', '1280x720');
const [W, H] = SIZE.split('x').map(Number);
const GHOST = a.includes('--ghost');
const SPOTS = (arg('--spots', '215,-288,3.14159;-100,-288,0')).split(';').map(q => q.split(',').map(Number));
const OUT = arg('--out', '/src/tmp/prof/highspeed2'); fs.mkdirSync(OUT, { recursive: true });
const CHROME = process.env.CHROME || (process.platform === 'darwin' ? '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome' : '/usr/bin/chromium');
const ANGLE = process.env.CHROME_ANGLE || (process.platform === 'darwin' ? 'metal' : 'vulkan');
const sleep = ms => new Promise(r => setTimeout(r, ms));
const prof = fs.mkdtempSync(path.join(os.tmpdir(), 'gtprof-chrome-'));
const chromeArgs = ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${prof}`, `--window-size=${W},${H}`,
  `--use-angle=${ANGLE}`, '--enable-gpu', '--ignore-gpu-blocklist', '--no-first-run', '--no-default-browser-check', '--disable-extensions',
  '--mute-audio', '--autoplay-policy=no-user-gesture-required', '--disable-background-timer-throttling', '--disable-renderer-backgrounding',
  '--disable-backgrounding-occluded-windows'];
if (process.platform !== 'darwin') chromeArgs.push('--no-sandbox');
chromeArgs.push('about:blank');
const proc = spawn(CHROME, chromeArgs, { detached: true, stdio: ['ignore', 'ignore', 'pipe'] });
const port = await new Promise((res, rej) => { let buf = ''; proc.stderr.on('data', d => { buf += d; const m = buf.match(/DevTools listening on ws:\/\/[^:]+:(\d+)/); if (m) res(m[1]); }); setTimeout(() => rej(new Error('no devtools')), 90000); });
const kill = () => { try { process.kill(-proc.pid, 'SIGKILL'); } catch {} fs.rmSync(prof, { recursive: true, force: true }); };
process.on('exit', kill);
let page; for (let i = 0; i < 100 && !page; i++) { try { page = (await (await fetch(`http://127.0.0.1:${port}/json/list`)).json()).find(t => t.type === 'page'); } catch {} if (!page) await sleep(50); }
const ws = new WebSocket(page.webSocketDebuggerUrl); await new Promise(r => ws.onopen = r);
let seq = 0; const pend = new Map();
ws.onmessage = e => { const m = JSON.parse(e.data); if (m.id && pend.has(m.id)) { pend.get(m.id)(m); pend.delete(m.id); } };
const send = (method, params = {}) => new Promise(r => { const i = ++seq; pend.set(i, r); ws.send(JSON.stringify({ id: i, method, params })); });
const ev = async expr => { const r = await send('Runtime.evaluate', { expression: expr, awaitPromise: true, returnByValue: true }); return r.result?.result?.value; };
const log = (...m) => console.log(...m);
await send('Page.enable'); await send('Network.enable'); await send('Network.setBypassServiceWorker', { bypass: true }); await send('Network.setCacheDisabled', { cacheDisabled: true });
await send('Emulation.setDeviceMetricsOverride', { width: W, height: H, deviceScaleFactor: 1, mobile: false });
await send('Page.navigate', { url: URL_ });
let ok = false; for (let i = 0; i < 2400 && !ok; i++) { ok = await ev('!!(window.Module && Module._wasm_state && (Module._wasm_state() & 512))').catch(() => false); if (!ok) await sleep(100); }
if (!ok) throw new Error('engine never ready');
await ev('Module._wasm_set_mobile(0); Module._wasm_set_quality(2); 1');
log('engine ready; build', await ev('fetch("version.json").then(r => r.json()).then(v => v.build)'), 'size', SIZE, GHOST ? 'GHOST' : '');
if (GHOST) await ev('Module._wasm_dev_ghost(1); 1');
await sleep(800);
await ev(`window.__ft = []; window.__dbg = []; (function f(t){ __ft.push(t); requestAnimationFrame(f); })(performance.now());
  setInterval(() => { const pf = Module._wasm_dev_perf ? Module._wasm_dev_perf() : 0; __dbg.push([performance.now(), pf & 0xfff, (pf >> 12) & 0x3ff, (pf >> 22) & 1, window.__tileAudit || "", (window.wasmMemory ? wasmMemory.buffer.byteLength : 0)]); }, 100); 1`);

let spotNo = 0;
for (const [x, z, yaw] of SPOTS) {
  spotNo++;
  await ev(`Module._wasm_dev_tp(${x},${z},${yaw}); 1`);
  await sleep(1800);
  await ev(`Module._wasm_dev_ride(11, ${yaw}); 1`);
  await sleep(700);
  await ev('__ft.length = 0; 1');
  // phase 1: nitro from standstill, 6 s; phase 2: coast 1.5 s, nitro again 6 s
  await ev('Module._wasm_key(0,1,0); Module._wasm_key(13,1,0); 1');
  await sleep(6000);
  await ev('Module._wasm_key(0,0,0); Module._wasm_key(13,0,0); 1');
  await sleep(1500);
  await ev('Module._wasm_key(0,1,0); Module._wasm_key(13,1,0); 1');
  await sleep(6000);
  await ev('Module._wasm_key(0,0,0); Module._wasm_key(13,0,0); 1');
  const ft = await ev('__ft'), dbg = await ev('__dbg');
  const d = ft.slice(1).map((t, i) => t - ft[i]), s = [...d].sort((p, q) => p - q);
  const Q = p => s[Math.floor(p * (s.length - 1))].toFixed(1);
  const spikes = d.map((v, i) => [v, i]).filter(x => x[0] > 20).slice(0, 40);
  const t0 = ft[0];
  const scales = new Set(dbg.map(r => r[1]));
  log(`\n== spot ${spotNo} (${x},${z}): ${ft.length - 1} frames, mean ${(d.reduce((p, q) => p + q, 0) / (ft.length - 1)).toFixed(1)} p50 ${Q(.5)} p95 ${Q(.95)} p99 ${Q(.99)} max ${Q(1)}, >20ms ${spikes.length}`);
  log(' spikes (ms@sec):', spikes.map(([v, i]) => `${v.toFixed(0)}@${((ft[i + 1] - t0) / 1000).toFixed(1)}`).join(' '));
  log(' R.scale values seen (x1000):', [...scales].sort((p, q) => p - q).join(','), ' lite seen:', [...new Set(dbg.map(r => r[3]))].join(','));
  // per-frame engine log (frame CPU ms, near builds, far tiles, far ms)
  const flog = await ev(`(() => { if (!Module._wasm_dev_framelog) return null; const p = Module._wasm_dev_framelog() >> 2, n = Module._wasm_dev_framecount(), m = Math.min(n, 1024), H = Module.HEAPU32 || new Uint32Array(Module.HEAPF32.buffer); const out = []; for (let i = n - m; i < n; i++) { const e = p + (i & 1023) * 4; out.push([H[e] / 100, H[e + 1], H[e + 2], H[e + 3] / 10]); } return { n, out }; })()`);
  if (flog) {
    const fr = flog.out, N = fr.length;
    const hot = fr.map((e, i) => [e, i]).filter(x => x[0][0] > 14).slice(-25);
    log(` engine frames logged ${N}; frames with cpu>14ms: ${fr.filter(e => e[0] > 14).length}; sample (ms, builds, farTiles, farMs) at frames-from-end:`);
    for (const [e, i] of hot) log(`   cpu=${e[0].toFixed(1)} builds=${e[1]} far=${e[2]} farMs=${e[3].toFixed(1)}  (frame ${i - N})`);
    const withBuild = fr.filter(e => e[1] > 0).length, withFar = fr.filter(e => e[2] > 0).length;
    log(` frames with a near build: ${withBuild}/${N}, with far bake: ${withFar}/${N}`);
    fs.writeFileSync(path.join(OUT, `spot${spotNo}_${SIZE}_flog.json`), JSON.stringify(fr));
  }
  // audit progression
  let lastB = -1, lastCur = -1;
  for (const r of dbg) {
    try { const j = JSON.parse(r[4]); if (j.builds !== lastB || (j.far && j.far.cursor !== lastCur)) { log(`  t=${((r[0] - t0) / 1000).toFixed(1)}s builds=${j.builds} assemble=${j.msAssemble} verts=${j.avgVerts} far=${j.far?.cursor}/${j.far?.total} scale=${r[1]} gpu=${(r[2] / 10).toFixed(1)}ms lite=${r[3]}`); lastB = j.builds; lastCur = j.far?.cursor; } } catch {}
  }
  fs.writeFileSync(path.join(OUT, `spot${spotNo}_${SIZE}.json`), JSON.stringify({ spot: [x, z, yaw], frames: ft, dbg, flog }));
}
ws.close(); kill(); process.exit(0);
