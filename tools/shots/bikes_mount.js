// Two-wheeler mount check (DEV.md): at each spot dump, stand beside the nearest parked two-wheelers, press the real F key, ride, count bails.
// Never spawns anything. Every line should end "rides, bails 0"; "nearest drawn-only" should stay well beyond arm's reach.
const M = Module, sleep = ms => new Promise(r => setTimeout(r, ms)), out = [], w = M._malloc(64);
const key = async (code, k, ms) => { const e = t => window.dispatchEvent(new KeyboardEvent(t, { code, key: k, bubbles: true })); e('keydown'); await sleep(ms); e('keyup'); };
const mode = () => (M._wasm_state() >> 2) & 7;
const dump = () => { let u = new Uint8Array(M.HEAPF32.buffer), p = M._wasm_debug_dump(), t = ''; while (u[p]) t += String.fromCharCode(u[p++]); return JSON.parse(t); };
const tot = { tried: 0, rode: 0, bails: 0 }, kinds = {};
for (const [x, z] of [[-123.9, 331.3], [-89.9, 186], [-150, 262], [-480, 620], [-250, 350]]) {
  M._wasm_dev_tp(x, z, 0); await sleep(1800);
  let d = dump(); const hx = d.hero.x, hz = d.hero.z, far = v => Math.hypot(v.x - hx, v.z - hz);
  const two = d.vehicles.filter(v => v.driver < 0 && v.kind >= 12 && v.mode == 0).sort((a, b) => far(a) - far(b));
  const ghost = d.standIns.filter(v => v.parkedSpot >= 0).map(far).sort((a, b) => a - b)[0];
  out.push(`${d.hero.street} (${hx.toFixed(0)},${hz.toFixed(0)}): parked two-wheelers <25 m ${two.length}, cars ${d.vehicles.filter(v => v.driver < 0 && v.kind < 12).length}, nearest drawn-only ${ghost ? ghost.toFixed(1) + ' m' : 'none'}`);
  const pick = [...new Map(two.map(v => [v.kind, v])).values()].concat(two.slice(0, 1)).slice(0, 3);  // one of each kind first
  for (const v of pick) {
    if (mode() != 0) break;
    const s = Math.sin(v.yaw), c = Math.cos(v.yaw); let ok = false;
    for (const k of [1.3, -1.3]) { M._wasm_dev_hero_at(v.x - s * k, v.z + c * k); await sleep(180); M._wasm_dev_enter_why(v.id, w); if (M.HEAPF32[(w >> 2)] == v.id && !dump().hero.ground.includes('water')) { ok = true; break; } }
    tot.tried++; const b0 = M._wasm_dev_bails();
    await key('KeyF', 'f', 90); await sleep(300); if (mode() == 0 && v.locked) await key('KeyF', 'f', 90);
    for (let i = 0; i < 16 && mode() != 3; i++) await sleep(150);
    const on = mode() == 3; await key('KeyW', 'w', 900); await sleep(200);
    const b = M._wasm_dev_bails() - b0, why = b ? dump().player.lastBail : ''; tot.rode += on; tot.bails += b; kinds[v.name] = (kinds[v.name] || 0) + (on ? 1 : 0);
    out.push(`   ${v.name} at (${v.x.toFixed(1)},${v.z.toFixed(1)}) offered ${ok}: ${on ? 'rides' : 'NOT TAKEN mode ' + mode()}, bails ${b} ${why}`);
    if (mode() == 3) { await key('Space', ' ', 500); await key('KeyF', 'f', 90); for (let i = 0; i < 12 && mode() != 0; i++) await sleep(150); }
    else if (mode() != 0) await sleep(2500);
  }
}
out.push(`TOTAL tried ${tot.tried}, rode ${tot.rode}, bails ${tot.bails}; by type ${JSON.stringify(kinds)}`);
return out.join('\n');
