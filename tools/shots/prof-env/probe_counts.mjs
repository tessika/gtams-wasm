// Deterministic tile-count probe: teleport to a fixed spot, let the ring build, print the
// audit's per-tile counts (props, solids, verts). Counts are immune to CPU contention, so this
// is comparable across builds even while other jobs run. Usage: node probe_counts.mjs URL
import { spawn } from 'node:child_process';
import fs from 'node:fs'; import os from 'node:os'; import path from 'node:path';
const URL_ = process.argv[2] || 'http://127.0.0.1:8799/index.html';
const CHROME = process.env.CHROME || (process.platform === 'darwin' ? '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome' : '/usr/bin/chromium');
const ANGLE = process.env.CHROME_ANGLE || (process.platform === 'darwin' ? 'metal' : 'vulkan');
const sleep = ms => new Promise(r => setTimeout(r, ms));
const prof = fs.mkdtempSync(path.join(os.tmpdir(), 'gtprof-chrome-'));
const args = ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${prof}`, '--window-size=1280,720',
  `--use-angle=${ANGLE}`, '--enable-gpu', '--ignore-gpu-blocklist', '--no-first-run', '--no-default-browser-check', '--disable-extensions',
  '--mute-audio', '--autoplay-policy=no-user-gesture-required', '--disable-background-timer-throttling', '--disable-renderer-backgrounding'];
if (process.platform !== 'darwin') args.push('--no-sandbox');
args.push('about:blank');
const proc = spawn(CHROME, args, { detached: true, stdio: ['ignore', 'ignore', 'pipe'] });
const port = await new Promise((res, rej) => { let buf = ''; proc.stderr.on('data', d => { buf += d; const m = buf.match(/DevTools listening on ws:\/\/[^:]+:(\d+)/); if (m) res(m[1]); }); setTimeout(() => rej(new Error('no devtools')), 90000); });
const kill = () => { try { process.kill(-proc.pid, 'SIGKILL'); } catch {} fs.rmSync(prof, { recursive: true, force: true }); };
process.on('exit', kill);
let page; for (let i = 0; i < 100 && !page; i++) { try { page = (await (await fetch(`http://127.0.0.1:${port}/json/list`)).json()).find(t => t.type === 'page'); } catch {} if (!page) await sleep(50); }
const ws = new WebSocket(page.webSocketDebuggerUrl); await new Promise(r => ws.onopen = r);
let seq = 0; const pend = new Map();
ws.onmessage = e => { const m = JSON.parse(e.data); if (m.id && pend.has(m.id)) { pend.get(m.id)(m); pend.delete(m.id); } };
const send = (method, params = {}) => new Promise(r => { const i = ++seq; pend.set(i, r); ws.send(JSON.stringify({ id: i, method, params })); });
const ev = async expr => { const r = await send('Runtime.evaluate', { expression: expr, awaitPromise: true, returnByValue: true }); return r.result?.result?.value; };
await send('Page.enable'); await send('Network.enable'); await send('Network.setBypassServiceWorker', { bypass: true });
await send('Page.navigate', { url: URL_ });
let ok = false; for (let i = 0; i < 2400 && !ok; i++) { ok = await ev('!!(window.Module && Module._wasm_state && (Module._wasm_state() & 512))').catch(() => false); if (!ok) await sleep(100); }
if (!ok) throw new Error('engine never ready');
await ev('Module._wasm_set_mobile(0); Module._wasm_set_quality(2); 1');
await sleep(1000);
console.log('build:', await ev('fetch("version.json").then(r => r.json()).then(v => v.build + " " + v.built)'));
for (const [x, z] of [[-1809, 1138], [-529, -38], [0, 0]]) {
  await ev('Module._wasm_tp ? 0 : 0; 1');  // noop
  const before = await ev('(Module._wasm_dev_settle ? 99 : 0), 1'); // settle helper exists in newer builds only
  await ev(`Module._wasm_dev_tp(${x},${z},0); 1`);
  await sleep(6000);  // the blocking 55 m ring plus a little streaming
  const audit = await ev('window.__tileAudit || "(none)"');
  console.log(`after tp(${x},${z}):`, audit);
}
ws.close(); kill(); process.exit(0);
