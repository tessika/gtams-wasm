#!/usr/bin/env node
// Fast low-res scenery screenshots of the WASM game (DEV.md §1.5).
//
// One headless Chrome keeps the game booted in the background; each shot call just connects to it,
// warps, builds the tiles in range and grabs the frame (about 1-2 s a view). The boot (~20 s) is
// paid once, by `start` or by the first shot call.
//
//   node tools/shots/shot.mjs start [--url URL] [--size WxH] [--idle MIN]   boot the session
//   node tools/shots/shot.mjs [options] <out_prefix> VIEW [VIEW ...]         shoot (starts a session if none)
//   node tools/shots/shot.mjs status | stop
//
// VIEW is x,z,yaw[,hour] (the player warps there, the game camera looks along yaw: -1.5708 north,
// 0 east, 3.1416 west) or cam:ex,ey,ez,tx,ty,tz[,hour[,fov]] (a fixed camera at eye e looking at
// target t; fov in radians, default 1). Writes <out_prefix>_0.png, _1.png, ...
// Shot options:
//   --hour H       hour for views without one (default 13)
//   --showcase     facade showcase on (view it with -157,-755,-1.571); --no-showcase turns it off
//   --scale R      downscale the saved image by R (0.1-1, e.g. 0.5 gives 320x180 from 640x360)
//   --width PX     or: the saved image width in pixels (height keeps the aspect)
//   --jpeg [Q]     save JPEG (quality Q, default 80) instead of PNG; much smaller files
//   --game         keep the HUD, hero, people and traffic for these views (default: scenery only)
//   --eval JS      run JS after each view settles, before its capture; `view` is the view index (with
//                  --game, e.g. Module._wasm_spawn_cop() parks a police car 6.5 m ahead; a warp clears it)
//   --once         no session: boot a private Chrome, shoot, kill it (slow, ~25 s)
//   --timeout S    hard limit for the call (default 30 + 3 s a view, or 90 when it has to boot)
//   --verbose      timings per step
// Session options (start, or the first shot call): --url (default http://127.0.0.1:8777/index.html),
// --size (default 640x360), --idle MIN (Chrome is killed after MIN minutes without a shot, default 30),
// --swiftshader (CPU GL; only if the Metal path fails).
// The session reloads the page by itself when the served build (version.json) changes.
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';

const STATE_DIR = path.join(os.tmpdir(), 'gtams-shot');
const STATE = path.join(STATE_DIR, 'session.json');
const CHROME = process.env.CHROME || (process.platform === 'darwin' ? '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome' : '/usr/bin/chromium');
const sleep = ms => new Promise(r => setTimeout(r, ms));
const T0 = Date.now();

// ---------------- arguments ----------------
const args = process.argv.slice(2);
const opt = { url: 'http://127.0.0.1:8777/index.html', size: '640x360', hour: 13, timeout: 0, idle: 30, showcase: null, scale: 1, width: 0, jpeg: 0, game: false, once: false, swiftshader: false, verbose: false };
const pos = [];
for (let i = 0; i < args.length; i++) {
  const a = args[i];
  if (a === '--url') opt.url = args[++i];
  else if (a === '--size') opt.size = args[++i];
  else if (a === '--hour') opt.hour = Number(args[++i]);
  else if (a === '--timeout') opt.timeout = Number(args[++i]);
  else if (a === '--idle') opt.idle = Number(args[++i]);
  else if (a === '--showcase') opt.showcase = true;
  else if (a === '--no-showcase') opt.showcase = false;
  else if (a === '--scale') opt.scale = Number(args[++i]);
  else if (a === '--width') opt.width = Number(args[++i]);
  else if (a === '--jpeg') opt.jpeg = /^\d+$/.test(args[i + 1] || '') ? Number(args[++i]) : 80;
  else if (a === '--game') opt.game = true;
  else if (a === '--eval') opt.eval = args[++i];
  else if (a === '--once') opt.once = true;
  else if (a === '--swiftshader') opt.swiftshader = true;
  else if (a === '--verbose' || a === '-v') opt.verbose = true;
  else if (a === '-h' || a === '--help') { console.log(fs.readFileSync(new URL(import.meta.url), 'utf8').split("\n").slice(1, 30).map(l => l.replace(/^\/\/ ?/, '')).join('\n')); process.exit(0); }
  else pos.push(a);
}
const log = (...m) => opt.verbose && console.log(`[${((Date.now() - T0) / 1000).toFixed(1)}s]`, ...m);
const cmd = pos[0];

// ---------------- Chrome process ----------------
const alive = pid => { try { process.kill(pid, 0); return true; } catch { return false; } };
const killGroup = pid => { try { process.kill(-pid, 'SIGKILL'); } catch {} try { process.kill(pid, 'SIGKILL'); } catch {} };
const readState = () => { try { const s = JSON.parse(fs.readFileSync(STATE, 'utf8')); return alive(s.pid) ? s : null; } catch { return null; } };
function stopSession(s) {
  if (!s) return false;
  killGroup(s.pid);
  if (s.watchdog && s.watchdog !== process.pid) try { process.kill(s.watchdog, 'SIGKILL'); } catch {}
  try { fs.rmSync(s.prof, { recursive: true, force: true }); } catch {}
  try { if (JSON.parse(fs.readFileSync(STATE, 'utf8')).pid === s.pid) fs.rmSync(STATE); } catch {}
  return true;
}
async function launchChrome() {
  const [W, H] = opt.size.split('x').map(Number);
  fs.mkdirSync(STATE_DIR, { recursive: true });
  const prof = fs.mkdtempSync(path.join(STATE_DIR, 'prof-'));  // fresh profile: no stale service-worker cache
  const angle = process.platform === 'darwin' ? 'metal' : 'vulkan';  // macOS: Metal; Linux/containers: Vulkan (Mesa/RADV)
  const gl = opt.swiftshader ? ['--use-angle=swiftshader', '--enable-unsafe-swiftshader'] : [`--use-angle=${angle}`, '--enable-gpu', '--ignore-gpu-blocklist'];
  const ns = process.platform === 'darwin' ? [] : ['--no-sandbox'];  // inside a container there is no sandbox user
  const proc = spawn(CHROME, ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${prof}`, `--window-size=${W},${H}`, ...gl, ...ns,
    '--no-first-run', '--no-default-browser-check', '--disable-extensions', '--mute-audio', '--autoplay-policy=no-user-gesture-required',
    '--disable-background-timer-throttling', '--disable-renderer-backgrounding', '--disable-backgrounding-occluded-windows', 'about:blank'],
    { stdio: 'ignore', detached: true });
  proc.unref();
  let port = 0;
  for (let i = 0; i < 200 && !port; i++) {
    try { port = Number(fs.readFileSync(path.join(prof, 'DevToolsActivePort'), 'utf8').split('\n')[0]); } catch {}
    if (!port) await sleep(50);
  }
  const s = { pid: proc.pid, port, prof, W, H, url: opt.url };
  if (!port) { stopSession(s); throw new Error('Chrome did not start'); }
  return s;
}

// ---------------- DevTools protocol ----------------
async function connect(port) {
  let page;
  for (let i = 0; i < 100 && !page; i++) {
    try { page = (await (await fetch(`http://127.0.0.1:${port}/json/list`)).json()).find(t => t.type === 'page'); } catch {}
    if (!page) await sleep(50);
  }
  if (!page) throw new Error('no page target');
  const ws = new WebSocket(page.webSocketDebuggerUrl);
  await new Promise((r, j) => { ws.onopen = r; ws.onerror = () => j(new Error('DevTools connection failed')); });
  let seq = 0;
  const pend = new Map();
  ws.onmessage = e => { const m = JSON.parse(e.data); if (m.id && pend.has(m.id)) { pend.get(m.id)(m); pend.delete(m.id); } };
  const send = (method, params = {}) => new Promise(r => { const i = ++seq; pend.set(i, r); ws.send(JSON.stringify({ id: i, method, params })); });
  const ev = async expr => {
    const r = await send('Runtime.evaluate', { expression: expr, awaitPromise: true, returnByValue: true });
    if (r.result?.exceptionDetails) throw new Error('page: ' + (r.result.exceptionDetails.exception?.description || r.result.exceptionDetails.text));
    return r.result?.result?.value;
  };
  // Resolves after n rendered frames (the engine draws on rAF).
  const frames = n => ev(`new Promise(r => { let k = 0; const f = () => (++k >= ${n} ? r(k) : requestAnimationFrame(f)); requestAnimationFrame(f); })`);
  return { send, ev, frames, close: () => ws.close() };
}
const servedBuild = async url => { try { return (await (await fetch(new URL('version.json', url), { cache: 'no-store' })).json()).build || '?'; } catch { return '?'; } };

// Loads (or reloads) the game page and waits for the engine: wasm_state bit 9 = boot finished.
async function bootPage(c, s) {
  await c.send('Page.enable');
  await c.send('Network.enable');
  await c.send('Network.setBypassServiceWorker', { bypass: true });
  await c.send('Network.setCacheDisabled', { cacheDisabled: true });
  await c.send('Emulation.setDeviceMetricsOverride', { width: s.W, height: s.H, deviceScaleFactor: 1, mobile: false });
  // Hide the page chrome (rails, buttons) so only the canvas shows. Registered per connection.
  await c.send('Page.addScriptToEvaluateOnNewDocument', { source: `addEventListener('DOMContentLoaded', () => { const st = document.createElement('style');
    st.textContent = 'body > *:not(canvas):not(#canvas):not(script) { visibility: hidden !important; } canvas, #canvas { visibility: visible !important; }';
    document.head.appendChild(st); });` });
  s.build = await servedBuild(s.url);
  log('loading', s.url, 'build', s.build);
  await c.send('Page.navigate', { url: s.url });
  let ok = false;
  for (let i = 0; i < 1200 && !ok; i++) {
    ok = await c.ev('!!(window.Module && Module._wasm_state && (Module._wasm_state() & 512))').catch(() => false);
    if (!ok) await sleep(100);
  }
  if (!ok) throw new Error('engine never became ready');
  // A 640x360 page looks like a phone to the engine (mobile preset); ask for the desktop look.
  await c.ev('Module._wasm_set_mobile(0); Module._wasm_set_quality(2); Module._wasm_set_vibe(2); 1');
  s.dev = await c.ev('!!Module._wasm_dev_settle');
  s.showcase = false;
  s.renderer = await c.ev(`(() => { try { const g = GL.currentContext.GLctx; const d = g.getExtension('WEBGL_debug_renderer_info'); return d ? g.getParameter(d.UNMASKED_RENDERER_WEBGL) : '?'; } catch (e) { return '?'; } })()`);
  log('engine ready; GL:', s.renderer, '; dev shot exports:', s.dev);
  if (!s.dev) console.error('shot: this build has no _wasm_dev_settle/_wasm_dev_shot; shots wait longer and show the HUD');
}

// ---------------- views ----------------
function parseViews(list) {
  return list.map(v => {
    const bad = () => { throw new Error('bad view: ' + v); };
    if (v.startsWith('cam:')) {
      const [ex, ey, ez, tx, ty, tz, hour, fov] = v.slice(4).split(',').map(Number);
      if (![ex, ey, ez, tx, ty, tz].every(Number.isFinite)) bad();
      // The player still warps under the camera, so the streamer keeps that spot loaded.
      return { cam: [ex, ey, ez, tx, ty, tz, Number.isFinite(fov) ? fov : 1], x: ex, z: ez, yaw: Math.atan2(tz - ez, tx - ex), hour: Number.isFinite(hour) ? hour : opt.hour, src: v };
    }
    const [x, z, yaw, hour] = v.split(',').map(Number);
    if (![x, z, yaw].every(Number.isFinite)) bad();
    return { x, z, yaw, hour: Number.isFinite(hour) ? hour : opt.hour, src: v };
  });
}
async function shoot(c, s, out, views) {
  // The size override dies with the connection that set it: without this the page shrinks to Chrome's own window (a black band below).
  await c.send('Emulation.setDeviceMetricsOverride', { width: s.W, height: s.H, deviceScaleFactor: 1, mobile: false });
  await c.frames(6);
  if (s.dev) await c.ev(`Module._wasm_dev_shot(${opt.game ? 0 : 1}); 1`);
  if (opt.showcase !== null && opt.showcase !== s.showcase) {
    await c.ev(`Module._wasm_dev_facade_showcase && Module._wasm_dev_facade_showcase(${opt.showcase ? 1 : 0}); 1`);
    s.showcase = opt.showcase;
  }
  let n = 0;
  for (const v of views) {
    const t = Date.now();
    if (v.cam && !s.dev) throw new Error('cam: views need a build with _wasm_dev_cam');
    await c.ev(`Module._wasm_set_vibe(2); Module._wasm_dev_tp(${v.x},${v.z},${v.yaw}); Module._wasm_dev_hour(${v.hour});
      ${s.dev ? `Module._wasm_dev_cam(${v.cam ? v.cam.join(',') : '0,0,0,0,0,0,0'});` : ''} 1`);
    if (s.dev) {
      // Every tile in near range built in one blocking call; a few frames for camera, sky and fades.
      await c.ev('Module._wasm_dev_settle()');
      await c.frames(4);
      const left = await c.ev('Module._wasm_dev_settle()');
      await c.frames(2);
      log('settled, tiles missing:', left);
    } else {
      await c.frames(150);  // older builds: the streamer adds ~4.5 ms of tiles per frame
    }
    if (opt.eval) {  // after each view has settled; `view` is its index (0, 1, ...)
      const er = await c.ev(`(async (view) => { ${opt.eval}; })(${n})`); if (er !== undefined && er !== null) console.log(er);
      await c.frames(6);
    }
    // The session renders at its --size; the capture is downscaled by the compositor (no extra tools).
    const k = Math.min(1, Math.max(0.05, opt.width > 0 ? opt.width / s.W : opt.scale || 1));
    const shot = { format: opt.jpeg ? 'jpeg' : 'png', ...(opt.jpeg ? { quality: Math.min(100, opt.jpeg) } : {}) };
    shot.clip = { x: 0, y: 0, width: s.W, height: s.H, scale: k };  // always clip: a scaled capture otherwise leaves the next one cropped
    const r = await c.send('Page.captureScreenshot', shot);
    if (!r.result?.data) throw new Error('screenshot failed: ' + JSON.stringify(r.error || r));
    const file = `${out}_${n++}.${opt.jpeg ? 'jpg' : 'png'}`;
    fs.writeFileSync(file, Buffer.from(r.result.data, 'base64'));
    console.log(`${file}  ${v.src}  ${((Date.now() - t) / 1000).toFixed(1)}s`);
  }
  if (s.dev) await c.ev('Module._wasm_dev_cam(0,0,0,0,0,0,0); 1');
}

// ---------------- watchdog: kills an idle or orphaned session ----------------
if (cmd === '__watchdog') {
  const pid = Number(pos[1]), idleMin = Number(pos[2]);
  for (;;) {
    await sleep(15000);
    if (!alive(pid)) process.exit(0);
    let s = null;
    try { s = JSON.parse(fs.readFileSync(STATE, 'utf8')); } catch {}
    if (!s || s.pid !== pid) { killGroup(pid); process.exit(0); }
    if (Date.now() - fs.statSync(STATE).mtimeMs > idleMin * 60000) { stopSession(s); process.exit(0); }
  }
}

// ---------------- commands ----------------
let hardTimer;
const hardLimit = (sec, onFire) => {
  clearTimeout(hardTimer);
  hardTimer = setTimeout(() => { console.error(`shot: hard timeout after ${sec}s`); onFire(); process.exit(2); }, sec * 1000);
  hardTimer.unref();
};
const saveState = s => fs.writeFileSync(STATE, JSON.stringify(s));

async function startSession() {
  const s = await launchChrome();
  let ok = false;
  hardLimit(opt.timeout || 90, () => { if (!ok) stopSession(s); });
  try {
    saveState(s);
    const c = await connect(s.port);
    await bootPage(c, s);
    c.close();
    const wd = spawn(process.execPath, [new URL(import.meta.url).pathname, '__watchdog', String(s.pid), String(opt.idle)], { stdio: 'ignore', detached: true });
    wd.unref();
    s.watchdog = wd.pid;
    saveState(s);
    ok = true;
    console.log(`session up in ${((Date.now() - T0) / 1000).toFixed(1)}s: build ${s.build}, ${s.W}x${s.H}, ${s.renderer}; stops after ${opt.idle} min idle`);
    return s;
  } catch (e) { stopSession(s); throw e; }
}

try {
  if (cmd === 'stop') { console.log(stopSession(readState()) ? 'stopped' : 'no session'); process.exit(0); }
  if (cmd === 'status') {
    const s = readState();
    console.log(s ? `running: pid ${s.pid}, build ${s.build}, ${s.W}x${s.H}, ${s.url}, ${s.renderer}` : 'no session');
    process.exit(0);
  }
  if (cmd === 'start') {
    stopSession(readState());
    await startSession();
    process.exit(0);
  }
  const [out, ...viewArgs] = pos;
  if (!out || !viewArgs.length) { console.error('usage: node tools/shots/shot.mjs [options] <out_prefix> x,z,yaw[,hour] ... (--help)'); process.exit(1); }
  const views = parseViews(viewArgs);

  if (opt.once) {
    const s = await launchChrome();
    hardLimit(opt.timeout || 90, () => stopSession(s));
    for (const sig of ['SIGINT', 'SIGTERM', 'SIGHUP']) process.on(sig, () => { stopSession(s); process.exit(130); });
    try {
      const c = await connect(s.port);
      await bootPage(c, s);
      await shoot(c, s, out, views);
    } finally { stopSession(s); }
  } else {
    let s = readState();
    if (s && args.includes('--url') && opt.url !== s.url) { stopSession(s); s = null; }
    if (!s) { console.log('no session: booting one (~20 s, once)'); s = await startSession(); }
    hardLimit(opt.timeout || 30 + 3 * views.length, () => {});
    const c = await connect(s.port);
    // A new build on the server: reload so shots never show a stale bundle.
    const b = await servedBuild(s.url);
    if (b !== s.build) {
      console.log(`build changed (${s.build} -> ${b}): reloading the session`);
      hardLimit(90 + 3 * views.length, () => {});
      await bootPage(c, s);
    }
    await shoot(c, s, out, views);
    saveState(s);  // also marks activity for the idle watchdog
    c.close();
  }
  console.log(`done: ${views.length} view(s) in ${((Date.now() - T0) / 1000).toFixed(1)}s`);
  process.exit(0);
} catch (e) {
  console.error('shot: ' + (e.message || e));
  process.exit(2);
}
