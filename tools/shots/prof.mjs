#!/usr/bin/env node
// Profile the GTAms intro panorama: node prof.mjs [--url URL] [--secs 30] [--size 1280x720] [--out DIR]
// or real play: --play "x,z;x,z" [--at 5,120]: walks at each spot for 8 s, once at each of those seconds after
// loading, and prints frame times and the hottest functions of each window (needs function names:
// WEB_OUT=tmp/prof EMXX_EXTRA=--profiling-funcs ./build.sh wasm, then serve tmp/prof).
import { spawn } from 'node:child_process';
import fs from 'node:fs'; import os from 'node:os'; import path from 'node:path';
const a = process.argv.slice(2); const arg = (k, d) => { const i = a.indexOf(k); return i >= 0 ? a[i + 1] : d; };
const NOTRACE = a.includes('--notrace');
const URL_ = arg('--url', 'http://127.0.0.1:8799/index.html'), SECS = Number(arg('--secs', 30));
const [W, H] = arg('--size', '1280x720').split('x').map(Number), OUT = arg('--out', path.join(os.tmpdir(), 'gtprof', 'out'));
fs.mkdirSync(OUT, { recursive: true });
const CHROME = process.env.CHROME || (process.platform === 'darwin' ? '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome' : '/usr/bin/chromium');
const ANGLE = process.env.CHROME_ANGLE || (process.platform === 'darwin' ? 'metal' : 'vulkan');  // macOS: Metal; Linux/containers: Vulkan (Mesa/RADV)
const sleep = ms => new Promise(r => setTimeout(r, ms));
const prof = fs.mkdtempSync(path.join(os.tmpdir(), 'gtprof-chrome-'));
const chromeArgs = ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${prof}`, `--window-size=${W},${H}`,
  `--use-angle=${ANGLE}`, '--enable-gpu', '--ignore-gpu-blocklist', '--no-first-run', '--no-default-browser-check', '--disable-extensions',
  '--mute-audio', '--autoplay-policy=no-user-gesture-required', '--disable-background-timer-throttling', '--disable-renderer-backgrounding',
  '--disable-backgrounding-occluded-windows'];
if (process.platform !== 'darwin') chromeArgs.push('--no-sandbox');  // inside a container there is no sandbox user
chromeArgs.push('about:blank');
const proc = spawn(CHROME, chromeArgs, { detached: true, stdio: ['ignore', 'ignore', 'pipe'] });
const port = await new Promise((res, rej) => { let buf = ''; proc.stderr.on('data', d => { buf += d; const m = buf.match(/DevTools listening on ws:\/\/[^:]+:(\d+)/); if (m) res(m[1]); }); setTimeout(() => rej(new Error('no devtools')), 15000); });
const kill = () => { try { process.kill(-proc.pid, 'SIGKILL'); } catch {} fs.rmSync(prof, { recursive: true, force: true }); };
process.on('exit', kill);
let page; for (let i = 0; i < 100 && !page; i++) { try { page = (await (await fetch(`http://127.0.0.1:${port}/json/list`)).json()).find(t => t.type === 'page'); } catch {} if (!page) await sleep(50); }
const ws = new WebSocket(page.webSocketDebuggerUrl); await new Promise(r => ws.onopen = r);
let seq = 0; const pend = new Map(), listeners = [];
ws.onmessage = e => { const m = JSON.parse(e.data); if (m.id && pend.has(m.id)) { pend.get(m.id)(m); pend.delete(m.id); } else if (m.method) listeners.forEach(f => f(m)); };
const send = (method, params = {}) => new Promise(r => { const i = ++seq; pend.set(i, r); ws.send(JSON.stringify({ id: i, method, params })); });
const ev = async expr => { const r = await send('Runtime.evaluate', { expression: expr, awaitPromise: true, returnByValue: true }); return r.result?.result?.value; };
const t0 = Date.now(); const log = (...m) => console.log(`[${((Date.now() - t0) / 1000).toFixed(1)}s]`, ...m);
await send('Page.enable'); await send('Network.enable'); await send('Network.setBypassServiceWorker', { bypass: true }); await send('Network.setCacheDisabled', { cacheDisabled: true });
await send('Emulation.setDeviceMetricsOverride', { width: W, height: H, deviceScaleFactor: 1, mobile: false });
await send('Page.navigate', { url: URL_ });
let ok = false; for (let i = 0; i < 1800 && !ok; i++) { ok = await ev('!!(window.Module && Module._wasm_state && (Module._wasm_state() & 512))').catch(() => false); if (!ok) await sleep(100); }
if (!ok) throw new Error('engine never ready');
await ev('Module._wasm_set_mobile(0); Module._wasm_set_quality(2); 1');
log('engine ready; state', await ev('Module._wasm_state()'), 'GL', await ev(`(() => { try { const g = GL.currentContext.GLctx; const d = g.getExtension('WEBGL_debug_renderer_info'); return g.getParameter(d.UNMASKED_RENDERER_WEBGL); } catch (e) { return '?'; } })()`));
await sleep(1000);
const PLAY = arg('--play', '');
if (PLAY) {
  await send('Profiler.enable'); await send('Profiler.setSamplingInterval', { interval: 200 });
  await ev('window.__ft = []; (function f(t){ __ft.push(t); requestAnimationFrame(f); })(performance.now()); 1');
  const T0 = Date.now(), spots = PLAY.split(';').map(q => q.split(',').map(Number));
  for (const at of arg('--at', '5,120').split(',').map(Number)) {
    await sleep(Math.max(0, at * 1000 - (Date.now() - T0)));
    for (const [x, z] of spots) {
      await ev(`Module._wasm_dev_tp(${x},${z},0); 1`); await sleep(2500);
      await ev('Module._wasm_key(0,1,0); window.__s = performance.now(); 1'); await send('Profiler.start'); await sleep(8000);
      const { result: { profile: P } } = await send('Profiler.stop');
      const f = await ev('Module._wasm_key(0,0,0); __ft.filter(t => t >= __s)');
      const d = f.slice(1).map((t, i) => t - f[i]).sort((p, q) => p - q), Q = p => d[Math.floor(p * (d.length - 1))].toFixed(1);
      const by = new Map(P.nodes.map(n => [n.id, n])), par = new Map(); P.nodes.forEach(n => (n.children || []).forEach(c => par.set(c, n.id)));
      const self = {}, tot = {}; let all = 0, idle = 0;
      P.samples.forEach((id, i) => {
        const dt = P.timeDeltas[i] / 1000; all += dt; let n = by.get(id), nm = n.callFrame.functionName || '(anon)';
        if (nm === '(idle)') { idle += dt; return; }
        self[nm] = (self[nm] || 0) + dt; const seen = new Set();
        for (let k = id; k !== undefined; k = par.get(k)) { const m = by.get(k).callFrame.functionName; if (!seen.has(m)) { seen.add(m); tot[m] = (tot[m] || 0) + dt; } }
      });
      const N = f.length - 1, top = (o, n) => Object.entries(o).filter(([k]) => !/^\((root|program)\)$/.test(k)).sort((p, q) => q[1] - p[1]).slice(0, n).map(([k, v]) => `${(v / N).toFixed(2)} ${k.replace(/\(.*/, '').slice(0, 46)}`).join(' | ');
      console.log(`\n== ${at} s after loading at ${x},${z}: ${N} frames, mean ${(d.reduce((p, q) => p + q, 0) / N).toFixed(1)} ms p50 ${Q(.5)} p95 ${Q(.95)} max ${Q(1)}, over 20 ms ${(100 * d.filter(t => t > 20).length / N).toFixed(0)}%, CPU ${((all - idle) / N).toFixed(1)} ms a frame`);
      console.log(' self ms/frame: ' + top(self, 14)); console.log(' total ms/frame: ' + top(tot, 34));
    }
  }
  ws.close(); kill(); process.exit(0);
}
// frame-time hook + heap probe
await ev(`window.__ft = []; window.__heap = []; (function f(t){ __ft.push(t); requestAnimationFrame(f); })(performance.now()); 
  window.__hp = setInterval(() => __heap.push([performance.now(), (performance.memory||{}).usedJSHeapSize||0, wasmMemory ? wasmMemory.buffer.byteLength : 0]), 250); 1`);
if (!NOTRACE) {
await send('Profiler.enable'); await send('Profiler.setSamplingInterval', { interval: 100 });
await send('Tracing.start', { transferMode: 'ReturnAsStream', traceConfig: { includedCategories: ['devtools.timeline', 'disabled-by-default-devtools.timeline', 'disabled-by-default-devtools.timeline.frame', 'v8.cpu_profiler', 'disabled-by-default-v8.cpu_profiler', 'v8', 'disabled-by-default-v8.gc', 'gpu', 'toplevel', 'blink.user_timing'] } });
await send('Profiler.start');
}
await ev('window.__tk = []; 1');
const st = await ev('performance.now()');
log('capturing', SECS, 's');
await sleep(SECS * 1000);
if (!NOTRACE) {
const { result: { profile } } = await send('Profiler.stop');
const done = new Promise(r => listeners.push(m => m.method === 'Tracing.tracingComplete' && r(m.params)));
await send('Tracing.end'); const { stream } = await done;
const tf = fs.openSync(path.join(OUT, 'trace.json'), 'w');
for (;;) { const { result } = await send('IO.read', { handle: stream, size: 1 << 20 }); fs.writeSync(tf, result.base64Encoded ? Buffer.from(result.data, 'base64') : result.data); if (result.eof) break; }
fs.closeSync(tf); await send('IO.close', { handle: stream });
fs.writeFileSync(path.join(OUT, 'cpu.cpuprofile'), JSON.stringify(profile));
}
const ft = await ev(`__ft.filter(t => t >= ${st})`), heap = await ev('__heap'), tk = await ev('window.__tk || []');
fs.writeFileSync(path.join(OUT, 'frames.json'), JSON.stringify({ start: st, ft, heap, tk }));
log('state after', await ev('Module._wasm_state()'));
// ---- frame stats ----
const d = []; for (let i = 1; i < ft.length; i++) d.push([ft[i] - ft[i - 1], ft[i] - st]);
const s = d.map(x => x[0]).sort((x, y) => x - y), q = p => s[Math.min(s.length - 1, Math.floor(p * s.length))];
console.log(`frames ${d.length}  mean ${(s.reduce((x, y) => x + y, 0) / s.length).toFixed(2)}  p50 ${q(.5).toFixed(2)}  p95 ${q(.95).toFixed(2)}  p99 ${q(.99).toFixed(2)}  max ${s[s.length - 1].toFixed(2)}  >20ms ${s.filter(x => x > 20).length}  >33ms ${s.filter(x => x > 33).length}`);
console.log('spikes >20ms at (s):', d.filter(x => x[0] > 20).slice(0, 80).map(x => `${(x[1] / 1000).toFixed(2)}:${x[0].toFixed(0)}`).join(' '));
console.log('heap/wasm mem first,last:', JSON.stringify(heap[0]), JSON.stringify(heap[heap.length - 1]));
if (tk.length) { // instrumented build: [nowMs, farMs, frameMs, farTiles, streamMs]
  const col = (j) => tk.map(r => r[j]).sort((x, y) => x - y), st2 = (v) => `mean ${(v.reduce((x, y) => x + y, 0) / v.length).toFixed(2)} p50 ${v[v.length >> 1].toFixed(2)} p95 ${v[Math.floor(.95 * v.length)].toFixed(2)} p99 ${v[Math.floor(.99 * v.length)].toFixed(2)} max ${v[v.length - 1].toFixed(2)}`;
  console.log('ticks', tk.length, '| farBackground ms', st2(col(1)), '| frames>3.5ms', tk.filter(r => r[1] > 3.5).length, '>8ms', tk.filter(r => r[1] > 8).length, '| tiles/frame', st2(col(3)), 'total tiles', tk.reduce((x, r) => x + r[3], 0));
  console.log('game.frame ms', st2(col(2)), '| World::stream ms', st2(col(4)), '| tick total', st2(tk.map(r => r[1] + r[2]).sort((x, y) => x - y)));
  const big = tk.filter(r => r[1] + r[2] > 20); console.log('ticks >20ms:', big.length, 'of which far>8:', big.filter(r => r[1] > 8).length, 'stream>8:', big.filter(r => r[4] > 8).length, 'samples:', big.slice(0, 25).map(r => `${((r[0] - st) / 1000).toFixed(1)}s far${r[1].toFixed(0)}/n${r[3]} fr${r[2].toFixed(0)} st${r[4].toFixed(0)}`).join(' '));
  const lastFar = tk.filter(r => r[3] > 0).pop(); console.log('far bake still running at end:', !!lastFar && (lastFar[0] - st) / 1000);
}
console.log('out:', OUT);
ws.close(); kill(); process.exit(0);
