// Circle-walk stress profile: teleport to a spot, walk in circles (forward + alternating
// left/right), so every direction around the player streams fresh tiles while rendering.
// Repeats for several spots; prints per-window frame stats, hottest functions, and keeps
// window.__tileAudit snapshots. Usage:
//   node circles.mjs [--url URL] [--secs 12] [--spots "x,z;..."] [--hour 23] [--out DIR]
import { spawn } from 'node:child_process';
import fs from 'node:fs'; import os from 'node:os'; import path from 'node:path';
const a = process.argv.slice(2); const arg = (k, d) => { const i = a.indexOf(k); return i >= 0 ? a[i + 1] : d; };
const URL_ = arg('--url', 'http://127.0.0.1:8799/index.html'), SECS = Number(arg('--secs', 12)), HOUR = Number(arg('--hour', -1));
const SPOTS = (arg('--spots', '0,0;-529,-38;-5,-680;-330,-316;-747,-201;-1809,1138')).split(';').map(q => q.split(',').map(Number));
const OUT = arg('--out', '/src/tmp/prof/circles'); fs.mkdirSync(OUT, { recursive: true });
const CHROME = process.env.CHROME || (process.platform === 'darwin' ? '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome' : '/usr/bin/chromium');
const ANGLE = process.env.CHROME_ANGLE || (process.platform === 'darwin' ? 'metal' : 'vulkan');
const sleep = ms => new Promise(r => setTimeout(r, ms));
const prof = fs.mkdtempSync(path.join(os.tmpdir(), 'gtprof-chrome-'));
const chromeArgs = ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${prof}`, '--window-size=1280,720',
  `--use-angle=${ANGLE}`, '--enable-gpu', '--ignore-gpu-blocklist', '--no-first-run', '--no-default-browser-check', '--disable-extensions',
  '--mute-audio', '--autoplay-policy=no-user-gesture-required', '--disable-background-timer-throttling', '--disable-renderer-backgrounding',
  '--disable-backgrounding-occluded-windows'];
if (process.platform !== 'darwin') chromeArgs.push('--no-sandbox');
chromeArgs.push('about:blank');
const proc = spawn(CHROME, chromeArgs, { detached: true, stdio: ['ignore', 'ignore', 'pipe'] });
const port = await new Promise((res, rej) => { let buf = ''; proc.stderr.on('data', d => { buf += d; const m = buf.match(/DevTools listening on ws:\/\/[^:]+:(\d+)/); if (m) res(m[1]); }); setTimeout(() => rej(new Error('no devtools')), 15000); });
const kill = () => { try { process.kill(-proc.pid, 'SIGKILL'); } catch {} fs.rmSync(prof, { recursive: true, force: true }); };
process.on('exit', kill);
let page; for (let i = 0; i < 100 && !page; i++) { try { page = (await (await fetch(`http://127.0.0.1:${port}/json/list`)).json()).find(t => t.type === 'page'); } catch {} if (!page) await sleep(50); }
const ws = new WebSocket(page.webSocketDebuggerUrl); await new Promise(r => ws.onopen = r);
let seq = 0; const pend = new Map();
ws.onmessage = e => { const m = JSON.parse(e.data); if (m.id && pend.has(m.id)) { pend.get(m.id)(m); pend.delete(m.id); } };
const send = (method, params = {}) => new Promise(r => { const i = ++seq; pend.set(i, r); ws.send(JSON.stringify({ id: i, method, params })); });
const ev = async expr => { const r = await send('Runtime.evaluate', { expression: expr, awaitPromise: true, returnByValue: true }); return r.result?.result?.value; };
const t0 = Date.now(); const log = (...m) => console.log(`[${((Date.now() - t0) / 1000).toFixed(1)}s]`, ...m);
await send('Page.enable'); await send('Network.enable'); await send('Network.setBypassServiceWorker', { bypass: true }); await send('Network.setCacheDisabled', { cacheDisabled: true });
await send('Page.navigate', { url: URL_ });
let ok = false; for (let i = 0; i < 1800 && !ok; i++) { ok = await ev('!!(window.Module && Module._wasm_state && (Module._wasm_state() & 512))').catch(() => false); if (!ok) await sleep(100); }
if (!ok) throw new Error('engine never ready');
await ev('Module._wasm_set_mobile(0); Module._wasm_set_quality(2); 1');
if (HOUR >= 0) await ev(`Module._wasm_dev_hour(${HOUR}); 1`);
log('engine ready; multiDraw:', await ev(`(() => { try { const g = GL.currentContext.GLctx; const e = g.getExtension('WEBGL_multi_draw'); const i = g.getExtension('WEBGL_multi_draw_instanced'); return 'multi=' + !!e + ' instanced=' + !!i; } catch (e) { return '' + e; } })()`));
await sleep(1000);
await send('Profiler.enable'); await send('Profiler.setSamplingInterval', { interval: 200 });
await ev('window.__ft = []; window.__ta = []; (function f(t){ __ft.push(t); requestAnimationFrame(f); })(performance.now()); setInterval(() => { if (window.__tileAudit) __ta.push([performance.now(), __tileAudit]); }, 500); 1');

const summarize = (P, ft, label) => {
  const d = ft.slice(1).map((t, i) => t - ft[i]).sort((p, q) => p - q), Q = p => d[Math.floor(p * (d.length - 1))].toFixed(1);
  const by = new Map(P.nodes.map(n => [n.id, n])), par = new Map(); P.nodes.forEach(n => (n.children || []).forEach(c => par.set(c, n.id)));
  const self = {}, tot = {}; let all = 0, idle = 0;
  P.samples.forEach((id, i) => {
    const dt = P.timeDeltas[i] / 1000; all += dt; let n = by.get(id), nm = n.callFrame.functionName || '(anon)';
    if (nm === '(idle)') { idle += dt; return; }
    self[nm] = (self[nm] || 0) + dt; const seen = new Set();
    for (let k = id; k !== undefined; k = par.get(k)) { const m = by.get(k).callFrame.functionName; if (!seen.has(m)) { seen.add(m); tot[m] = (tot[m] || 0) + dt; } }
  });
  const N = ft.length - 1, top = (o, n) => Object.entries(o).filter(([k]) => !/^\((root|program|idle)\)$/.test(k)).sort((p, q) => q[1] - p[1]).slice(0, n).map(([k, v]) => `${(v / N).toFixed(2)} ${k.replace(/\(.*/, '').slice(0, 44)}`).join(' | ');
  console.log(`\n== ${label}: ${N} frames, mean ${(d.reduce((p, q) => p + q, 0) / N).toFixed(1)} ms p50 ${Q(.5)} p95 ${Q(.95)} p99 ${Q(.99)} max ${Q(1)}, over 20 ms ${(100 * d.filter(t => t > 20).length / N).toFixed(0)}%, CPU ${((all - idle) / N).toFixed(1)} ms a frame`);
  console.log(' self ms/frame: ' + top(self, 14)); console.log(' total ms/frame: ' + top(tot, 30));
};

const results = [];
let spotNo = 0;
for (const [x, z] of SPOTS) {
  spotNo++;
  const ta0 = await ev('__ta.length');
  await ev('__ft.length = 0; 1');
  await send('Profiler.start');
  await ev(`Module._wasm_dev_tp(${x},${z},0); 1`);  // teleport: blocking ring stream lands here
  const walk = async dir => ev(`Module._wasm_key(2,${dir ? 1 : 0},0); Module._wasm_key(3,${dir ? 0 : 1},0); 1`);
  await ev('Module._wasm_key(0,1,0); 1');  // walk forward
  for (let s = 0; s < SECS; s++) { await sleep(1000); await walk(s % 2 === 0); }  // circle left/right by the second
  await ev('Module._wasm_key(0,0,0); Module._wasm_key(2,0,0); Module._wasm_key(3,0,0); 1');
  const { result: { profile: P } } = await send('Profiler.stop');
  const ft = await ev('__ft');
  const ta = await ev('__ta');
  summarize(P, ft, `spot ${spotNo} (${x},${z}) circles${HOUR >= 0 ? ` hour ${HOUR}` : ''}`);
  results.push({ spot: [x, z], frames: ft, tileAudit: ta.slice(ta0) });
  fs.writeFileSync(path.join(OUT, `spot${spotNo}.json`), JSON.stringify({ spot: [x, z], frames: ft, tileAudit: ta.slice(ta0) }));
  fs.writeFileSync(path.join(OUT, `spot${spotNo}.cpuprofile`), JSON.stringify(P));
  if ((ta.slice(ta0).length)) console.log(' last tileAudit:', ta.slice(ta0).at(-1)[1]);
}
console.log('\nlast tileAudit overall:', await ev('window.__tileAudit || "(none)"'));
ws.close(); kill(); process.exit(0);
