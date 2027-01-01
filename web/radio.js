// World radio: real internet stations, the car radio of the game unless the player chose otherwise. Loaded by index.html at
// the first key or touch; a station is contacted only when it can be heard, the directory only when the panel opens.
// The game's own radio stays for the title menu, offline play and dead stations. The directory is Radio Browser (radio-browser.info: open, no key), the sound is one
// plain <audio> element, so the browser fetches and decodes it away from the game's thread. No server of ours is involved.
// Only https streams in MP3 or AAC are used: GitHub Pages blocks http, and these two play in every browser.
window.WorldRadio = function (host) {
  'use strict';
  const API = ['de1', 'fi1', 'de2'].map(function (h) { return 'https://' + h + '.api.radio-browser.info/json/'; });
  const DAY = 864e5, CACHE = 'gtams_radio_dir', SAVE = 'gtams_radio';
  const COUNTRIES = [['NL', 'Netherlands'], ['BE', 'Belgium'], ['DE', 'Germany'], ['GB', 'United Kingdom'], ['FR', 'France'], ['ES', 'Spain'],
    ['IT', 'Italy'], ['PT', 'Portugal'], ['IE', 'Ireland'], ['PL', 'Poland'], ['CH', 'Switzerland'], ['AT', 'Austria'], ['SE', 'Sweden'], ['DK', 'Denmark'],
    ['GR', 'Greece'], ['TR', 'Turkey'], ['UA', 'Ukraine'], ['MA', 'Morocco'], ['SR', 'Suriname'], ['CW', 'Curaçao'], ['US', 'United States'], ['CA', 'Canada'],
    ['MX', 'Mexico'], ['BR', 'Brazil'], ['AR', 'Argentina'], ['CO', 'Colombia'], ['JM', 'Jamaica'], ['CU', 'Cuba'], ['ZA', 'South Africa'], ['NG', 'Nigeria'],
    ['EG', 'Egypt'], ['IN', 'India'], ['ID', 'Indonesia'], ['JP', 'Japan'], ['KR', 'South Korea'], ['AU', 'Australia'], ['NZ', 'New Zealand']];
  // What a new player hears, in this order: popular stations of the directory that send https, MP3 and need no address of ours.
  const START = [['NPO 3FM', 'https://icecast.omroep.nl/3fm-bb-mp3', 'NL', 'Netherlands', 'pop, alternative'],
    ['Sky Radio', 'https://www.mp3streams.nl/zender/skyradio/stream/8-mp3-128', 'NL', 'Netherlands', 'hits'],
    ['Radio 538', 'https://playerservices.streamtheworld.com/api/livestream-redirect/RADIO538.mp3', 'NL', 'Netherlands', 'dance, hits'],
    ['Sublime', 'https://playerservices.streamtheworld.com/api/livestream-redirect/SUBLIME.mp3', 'NL', 'Netherlands', 'soul, jazz'],
    ['KINK', 'https://playerservices.streamtheworld.com/api/livestream-redirect/KINK.mp3', 'NL', 'Netherlands', 'alternative rock'],
    ['NPO Klassiek', 'https://icecast.omroep.nl/radio4-bb-mp3', 'NL', 'Netherlands', 'classical'],
    ['SomaFM Groove Salad', 'https://ice6.somafm.com/groovesalad-128-mp3', 'US', 'United States', 'ambient, downtempo']
  ].map(function (s) { return { name: s[0], url: s[1], cc: s[2], country: s[3], genre: s[4], rate: 0 }; });
  const BY = [['name', 'Name'], ['tag', 'Genre'], ['country', 'Country'], ['state', 'City or region'], ['language', 'Language']];

  function load(key, or) { try { return JSON.parse(localStorage.getItem(key)) || or; } catch (_) { return or; } }
  function store(key, v) { try { localStorage.setItem(key, JSON.stringify(v)); } catch (_) {} }
  const mine = Object.assign({ fav: [], bad: {}, vol: 0.7, view: 'world', online: false, off: false, chose: false }, load(SAVE, {}));
  // Online is the default. Whoever went back to the game's own radio keeps that (older saves: a station played before, now
  // not online), and a browser that asks to save data gets it too.
  if (!mine.online && !mine.chose && !mine.last && !(navigator.connection && navigator.connection.saveData)) mine.online = true;
  const save = function () { store(SAVE, mine); };
  // A station that failed is left out for three days, then it gets another chance.
  Object.keys(mine.bad).forEach(function (u) { if (Date.now() - mine.bad[u] > 3 * DAY) delete mine.bad[u]; });

  // ---- directory ----
  const probe = document.createElement('audio');
  const plays = function (codec) { return codec === 'MP3' ? !!probe.canPlayType('audio/mpeg') : /^AAC/.test(codec) && !!(probe.canPlayType('audio/aac') || probe.canPlayType('audio/mp4; codecs="mp4a.40.2"')); };
  function trim(list) {
    const seen = {}, out = [];
    list.forEach(function (s) {
      const url = s.url_resolved || s.url || '', name = (s.name || '').replace(/\s+/g, ' ').trim().slice(0, 60);
      if (!name || s.hls || !/^https:\/\//.test(url) || !plays(s.codec) || seen[url] || seen[name.toLowerCase()]) return;
      seen[url] = seen[name.toLowerCase()] = 1;
      out.push({ id: s.stationuuid, name: name, url: url, cc: s.countrycode || '', country: (s.country || '').replace(/^The /, '').slice(0, 40),
        genre: (s.tags || '').split(',').slice(0, 2).join(', ').slice(0, 40), rate: s.bitrate || 0 });
    });
    return out;
  }
  async function ask(query) {
    const all = load(CACHE, {}), hit = all[query];
    if (hit && Date.now() - hit.t < DAY) return hit.l;
    for (let i = 0; i < API.length; i++) {
      const stop = new AbortController(), timer = setTimeout(function () { stop.abort(); }, 7000);
      try {
        const res = await fetch(API[i] + 'stations/search?hidebroken=true&is_https=true&order=clickcount&reverse=true&' + query, { signal: stop.signal });
        if (!res.ok) throw new Error(res.status);
        const l = trim(await res.json());
        API.unshift(API.splice(i, 1)[0]);
        all[query] = { t: Date.now(), l: l };
        const keys = Object.keys(all).sort(function (a, b) { return all[b].t - all[a].t; });
        keys.slice(20).forEach(function (k) { delete all[k]; });
        store(CACHE, all);
        return l;
      } catch (_) {} finally { clearTimeout(timer); }
    }
    if (hit) return hit.l;  // an old list is better than none
    throw new Error('directory');
  }
  // The most played station of every country, the Netherlands first.
  async function world() {
    const got = await Promise.all([ask('limit=300'), ask('countrycode=NL&limit=40')]), seen = {};
    return got[1].slice(0, 1).concat(got[0]).filter(function (s) { return s.cc && !mine.bad[s.url] && !seen[s.cc] && (seen[s.cc] = 1); });
  }

  // ---- player ----
  const au = new Audio();
  au.preload = 'none';
  let online = false, cur = null, queue = [], quiet = true, away = false, idle = true, gain = 0, heardAt = 0, state = 'off', title = '';
  let fails = 0, again = false, lastT = 0, movedAt = 0, startedAt = 0, timer = 0, run = 0;
  let streak = [], trying = false, retry = 0, turn = 0;  // stations that failed one after another; a silent try while the game's own radio plays
  function halt() {
    run++;
    clearInterval(timer);
    au.pause();
    au.removeAttribute('src');
    au.load();  // drops the connection, so a silent radio uses no data
  }
  function connect() {
    halt();
    const me = run;
    state = 'tuning';
    lastT = 0;
    movedAt = startedAt = Date.now();
    tell();
    au.src = cur.url;
    au.volume = mine.vol * gain;
    timer = setInterval(watch, 1000);
    au.play().catch(function (e) {
      if (me !== run) return;
      if (e.name === 'NotAllowedError') fallBack('');
      else if (e.name !== 'AbortError') lost();
    });
    draw();
  }
  function watch() {
    const now = Date.now();
    if (au.currentTime > lastT + 0.2) {
      lastT = au.currentTime;
      movedAt = now;
      if (state !== 'on') {
        state = 'on';
        fails = 0;
        streak = [];
        turn = 0;
        tell();
        mine.last = cur;
        save();
        if (trying) {  // the network is back
          trying = false;
          clearInterval(retry);
          online = true;
          tell();
        }
        note(line(cur));
        draw();
        titles(run);
      } else if (now - startedAt > 30000) again = false;
    } else if (now - movedAt > 8000) lost();
  }
  // The stream broke: one new try if it had been playing, otherwise on to the next station.
  function lost() {
    if (!cur || quiet) return;
    if (state === 'on' && !again) { again = true; connect(); return; }
    halt();
    if (trying) { trying = false; cur = null; state = 'off'; return; }
    if (navigator.onLine === false || ++fails > 2) { fallBack('No internet radio now: game radio'); return; }
    streak.push(cur.url);
    mine.bad[cur.url] = Date.now();
    save();
    step(true);
  }
  // No network: the game's own radio takes over, and the last station that played, then the next of the list, is tried
  // without a word until one sounds; only the open panel says so. The choice for online radio stays. Three failures in a row are the network's fault, not the stations'.
  function fallBack(text) {
    streak.forEach(function (u) { delete mine.bad[u]; });
    streak = [];
    fails = 0;
    save();
    quit();
    if (text && isOpen) note(text);
    clearInterval(retry);
    retry = setInterval(tryAgain, 40000);
  }
  function tryAgain() {
    if (online || cur || quiet || navigator.onLine === false) return;
    const l = (mine.last ? [mine.last] : []).concat(queue, START);
    trying = true;
    cur = l[turn++ % l.length];
    title = '';
    connect();
  }
  window.addEventListener('online', function () { if (mine.online) setTimeout(tryAgain, 2000); });
  au.addEventListener('error', function () { if (cur && au.getAttribute('src')) lost(); });
  au.addEventListener('ended', function () { if (cur) lost(); });
  function play(s, list, silent) {
    if (list) queue = list.slice();
    cur = s;
    trying = false;
    clearInterval(retry);
    mine.online = true;
    mine.off = false;
    save();
    title = '';
    again = false;
    online = true;
    tell();
    if (!silent) note(line(s));  // at once, before the first sound
    if (quiet) { state = 'tuning'; draw(); } else connect();
    if (s.id && !silent) fetch(API[0] + 'url/' + s.id).catch(function () {});  // the directory counts plays, that is its popularity order
  }
  // The next station of the list. After the last one the radio is off, and the next press starts again at the first;
  // a station that is skipped because it failed (skip) goes round instead.
  function step(skip) {
    const l = queue.filter(function (s) { return (cur && s.url === cur.url) || !mine.bad[s.url]; });
    const at = l.findIndex(function (s) { return cur && s.url === cur.url; });
    if (!skip && l.length && at === l.length - 1) { off(); return; }
    const s = l[(at + 1) % l.length];
    if (!s || mine.bad[s.url]) { fallBack('No station plays now: game radio'); return; }
    play(s, null, skip);  // a skipped one says nothing, the next is named when it sounds
  }
  // B in the game: through My stations when there are any, otherwise through the list last played.
  function cycle() {
    fails = 0;
    const good = mine.fav.filter(function (s) { return !mine.bad[s.url]; });
    if (good.length) queue = good;
    step();
  }
  // Off, but still online: the game's own radio stays quiet.
  function off() {
    cur = null;
    state = 'off';
    halt();
    mine.off = true;
    save();
    tell();
    note('Radio off');
    draw();
  }
  // The player chooses the game's own radio.
  function stop() {
    clearInterval(retry);
    mine.online = false;
    mine.chose = true;
    save();
    quit();
  }
  // At the start of a game: go on with what was chosen last time.
  function resume() {
    if (!mine.online) return;
    const first = mine.last || START.find(function (s) { return !mine.bad[s.url]; }) || START[0];
    queue = [first].concat(START.filter(function (s) { return s.url !== first.url; }));  // so that B has somewhere to go
    if (mine.off) { online = true; tell(); draw(); }
    else play(first, null, true);
  }
  function quit() {
    online = trying = false;
    cur = null;
    state = 'off';
    halt();
    tell();
    draw();
  }
  // Muted, or the player is away: the connection closes, and opens again afterwards.
  function hush(on) { away = on; settle(); }
  function settle() {
    const on = away || idle;
    if (on === quiet) return;
    quiet = on;
    if (!cur) return;
    if (on) { halt(); if (trying) { trying = false; cur = null; } state = cur ? 'tuning' : 'off'; } else connect();
  }

  // What the engine must know: 0 its own radio, 1 online, 2 a station is being tried in the panel.
  // While another station is sought after a failure, the game's own radio fills the silence.
  function tell() { host.playing(online && !(fails && state === 'tuning' && !isOpen) ? (isOpen && cur ? 2 : 1) : 0, online && !!cur); }
  // The stream is the car radio: it follows the engine's own loudness for it, so it fades when the player walks away and
  // stops when the car burns or sinks. In the open panel it always sounds. Five silent seconds close the connection.
  setInterval(function () {
    if (!online && !cur && !mine.online) return;
    const want = isOpen ? 1 : host.level(), now = Date.now();
    gain += (want - gain) * (want ? 0.35 : 0.6);  // paused, or out of earshot: gone in a moment
    if (want < 0.01 && gain < 0.03) gain = 0;
    au.volume = mine.vol * gain;
    au.muted = gain === 0;
    if (want > 0) heardAt = now;
    const was = idle;
    idle = now - heardAt > 5000;
    if (was !== idle) settle();
  }, 100);

  // ---- artist and title: some stations send them between the sound; reading them takes a second short request ----
  async function titles(me) {
    while (me === run && cur) {
      const stopIt = new AbortController(), cut = setTimeout(function () { stopIt.abort(); }, 6000);
      let t = null;
      try {
        const res = await fetch(cur.url, { headers: { 'Icy-MetaData': '1' }, signal: stopIt.signal }), gap = +res.headers.get('icy-metaint');
        if (gap > 0 && gap < 70000) {
          const rd = res.body.getReader();
          let buf = new Uint8Array(0), need = gap + 1;
          while (buf.length < need) {
            const x = await rd.read();
            if (x.done) break;
            const j = new Uint8Array(buf.length + x.value.length);
            j.set(buf);
            j.set(x.value, buf.length);
            buf = j;
            if (buf.length > gap) need = gap + 1 + buf[gap] * 16;
          }
          const m = new TextDecoder().decode(buf.slice(gap + 1, need)).match(/StreamTitle='(.*?)';/);
          t = m ? m[1].trim().slice(0, 90) : '';
        }
      } catch (_) {}
      clearTimeout(cut);
      stopIt.abort();
      if (t === null || me !== run) return;  // this station does not allow it: do not ask again
      if (t && t !== title) { title = t; note(t); draw(); }
      await new Promise(function (r) { setTimeout(r, 45000); });
    }
  }

  // ---- screen ----
  const css = document.createElement('style');
  css.textContent =
    '#wr-note{position:absolute;left:50%;bottom:calc(58px + var(--safe-bottom));transform:translateX(-50%);max-width:min(440px,70%);padding:7px 12px;border-radius:6px;background:var(--surface-scrim);color:var(--ink);font:600 .84rem/1.3 var(--font-ui);z-index:20;pointer-events:none;opacity:0;transition:opacity .3s;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}' +
    '#wr-note.on{opacity:1}' +
    '#wr .modal-dialog{display:flex;flex-direction:column;overflow:hidden;font-family:var(--font-ui)}' +
    '#wr .wr-row{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin-bottom:10px}' +
    '#wr .wr-switch button{flex:1}' +
    '#wr .wr-now{flex:1 1 200px;min-width:0}#wr .wr-now b,#wr .wr-now span{display:block;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}#wr .wr-now span{color:var(--ink-muted);font-size:.84rem}' +
    '#wr select,#wr input[type=search]{min-height:44px;padding:0 10px;border:2px solid var(--border);border-radius:6px;background:var(--elev);color:var(--ink);font:500 16px var(--font-ui);user-select:text;-webkit-user-select:text}' +
    '#wr input[type=search]{flex:1 1 150px;min-width:0}#wr input[type=range]{width:110px;min-height:44px;accent-color:var(--accent)}' +
    '#wr ul{flex:1 1 auto;min-height:120px;overflow-y:auto;margin:0;padding:0;list-style:none;touch-action:pan-y;border-top:1px solid var(--border-dim)}' +
    '#wr li{display:flex;border-bottom:1px solid rgba(166,159,142,.25)}#wr li button{min-height:46px;border:0;background:none;color:var(--ink);font:inherit;text-align:left;cursor:pointer}' +
    '#wr li .wr-go{flex:1;min-width:0;padding:5px 8px}#wr li small{display:block;color:var(--ink-muted);font-size:.8rem;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}' +
    '#wr li .wr-star{width:48px;text-align:center;font-size:1.25rem;color:var(--ink-muted)}#wr li .wr-star[aria-pressed=true]{color:var(--accent)}' +
    '#wr li.on .wr-go{color:var(--accent)}#wr li button:hover{background:var(--elev)}#wr p{margin:10px 0 0;color:var(--ink-muted);font-size:.8rem;line-height:1.4}';
  document.head.appendChild(css);
  function el(tag, props, kids) {
    const e = Object.assign(document.createElement(tag), props || {});
    (kids || []).forEach(function (k) { e.appendChild(k); });
    return e;
  }
  const btn = function (text, fn) { return el('button', { type: 'button', className: 'rail-btn', textContent: text, onclick: fn }); };
  const nowB = el('b'), nowS = el('span'), bNext = btn('Next', function () { fails = 0; step(); });
  // The switch: the game's own radio, or online (the last station heard, else the first of the list).
  const bGame = btn('Game radio', function () { stop(); });
  const bOnline = btn('Online radio', function () {
    if (cur && !trying) return;
    fails = 0;
    if (mine.last) play(mine.last, shown.length ? shown : [mine.last]);
    else play(START[0], START);
  });
  const vol = el('input', { type: 'range', min: 0, max: 1, step: 0.05, value: mine.vol, ariaLabel: 'Radio volume', oninput: function () { mine.vol = +vol.value; save(); } });
  const view = el('select', { ariaLabel: 'Stations', onchange: function () { mine.view = view.value; save(); find.value = ''; show(); } });
  [['world', 'Top of the world'], ['start', 'Starting stations'], ['fav', 'My stations']].concat(COUNTRIES).forEach(function (c) { view.appendChild(el('option', { value: c[0], textContent: c[1] })); });
  view.value = mine.view;
  const by = el('select', { ariaLabel: 'Search by', onchange: function () { search(); } });
  BY.forEach(function (c) { by.appendChild(el('option', { value: c[0], textContent: c[1] })); });
  const find = el('input', { type: 'search', placeholder: 'Search, or paste a stream link', ariaLabel: 'Search stations', maxLength: 200, oninput: function () { clearTimeout(typing); typing = setTimeout(search, 500); } });
  const list = el('ul'), skipped = btn('', function () { mine.bad = {}; save(); show(); });
  const bClose = btn('Close', function () { open(false); });
  let typing = 0, shown = [], asked = 0, isOpen = false;
  const panel = el('div', { id: 'wr', className: 'modal-backdrop is-hidden', role: 'dialog', ariaLabel: 'Radio', onclick: function (e) { if (e.target === panel) open(false); } }, [
    el('div', { className: 'modal-dialog' }, [
      el('div', { className: 'modal-head' }, [el('h2', { textContent: 'Radio' }), bClose]),
      el('div', { className: 'wr-row wr-switch' }, [bGame, bOnline]),
      el('div', { className: 'wr-row' }, [el('div', { className: 'wr-now' }, [nowB, nowS]), vol, bNext]),
      el('div', { className: 'wr-row' }, [view, by, find]),
      list,
      el('div', { className: 'wr-row', style: 'margin:8px 0 0' }, [skipped]),
      el('p', { textContent: 'You hear the station in cars and on scooters and motorbikes, like the game radio; here you can try it. It comes live from the internet: about 60 MB an hour. The station and the radio-browser.info directory see your internet address, as with any website. Game radio uses no internet. B goes through My stations (☆), then off.' })
    ])
  ]);
  const toast = el('div', { id: 'wr-note', role: 'status' });
  host.stage.appendChild(toast);
  host.stage.appendChild(panel);
  let fade = 0;
  function note(t) {
    toast.textContent = '♪ ' + t;
    toast.classList.add('on');
    clearTimeout(fade);
    fade = setTimeout(function () { toast.classList.remove('on'); }, 5000);
  }
  function line(s) { return [s.name, s.country, s.genre].filter(Boolean).join(' · '); }
  function draw() {
    nowB.textContent = cur ? cur.name : online ? 'Off' : 'Game radio';
    nowS.textContent = !cur ? (online ? 'B or a station below turns it on again' : mine.online ? 'Online radio comes back by itself when it can' : 'Switch to online radio, or pick a station below') : state === 'tuning' ? 'Tuning in…' : title || [cur.country, cur.genre].filter(Boolean).join(' · ') || 'On air';
    bGame.setAttribute('aria-pressed', online ? 'false' : 'true');
    bOnline.setAttribute('aria-pressed', online ? 'true' : 'false');
    bNext.disabled = !online || !queue.length;
    const n = Object.keys(mine.bad).length;
    skipped.style.display = n ? '' : 'none';
    skipped.textContent = 'Retry ' + n + ' station' + (n > 1 ? 's' : '') + ' that failed';
    list.childNodes.forEach(function (li) { li.classList.toggle('on', !!cur && li.dataset.url === cur.url); });
  }
  function fill(l, empty) {
    shown = l;
    list.textContent = '';
    if (!l.length) list.appendChild(el('li', { textContent: empty, style: 'padding:14px 8px' }));
    l.forEach(function (s) {
      const isFav = function () { return mine.fav.findIndex(function (f) { return f.url === s.url; }); };
      const star = el('button', { type: 'button', className: 'wr-star', ariaLabel: 'Keep in My stations' });
      const paint = function () { const on = isFav() >= 0; star.textContent = on ? '★' : '☆'; star.setAttribute('aria-pressed', on ? 'true' : 'false'); };
      star.onclick = function () { const i = isFav(); if (i >= 0) mine.fav.splice(i, 1); else mine.fav.push(s); save(); paint(); };
      paint();
      const li = el('li', {}, [el('button', { type: 'button', className: 'wr-go', onclick: function () { fails = 0; play(s, shown); } }, [
        el('span', { textContent: s.name }), el('small', { textContent: [s.country, s.genre, s.rate ? s.rate + ' kbit/s' : ''].filter(Boolean).join(' · ') || s.url })]), star]);
      li.dataset.url = s.url;
      list.appendChild(li);
    });
    list.scrollTop = 0;
    draw();
  }
  async function from(get) {
    const me = ++asked;
    fill([], 'Loading stations…');
    try {
      const l = (await get()).filter(function (s) { return !mine.bad[s.url]; });
      if (me !== asked) return;
      fill(l, 'No stations found');
    } catch (_) { if (me === asked) fill([], 'The station directory does not answer. Your own stations still work.'); }
  }
  function show() {
    if (view.value === 'fav') { asked++; fill(mine.fav.slice(), 'Press ☆ at a station to keep it here'); }
    else if (view.value === 'start') { asked++; fill(START); }
    else from(view.value === 'world' ? world : function () { return ask('countrycode=' + view.value + '&limit=60'); });
  }
  function search() {
    const q = find.value.trim();
    if (/^https:\/\/\S+\.\S+/.test(q)) { asked++; fill([{ name: q.replace(/^https:\/\//, '').slice(0, 60), url: q, country: '', genre: '' }]); return; }
    if (q.length < 2) { if (!q) show(); return; }
    from(function () { return ask(by.value + '=' + encodeURIComponent(q.toLowerCase()) + '&limit=60'); });
  }
  function open(on) {
    isOpen = on;
    if (on) heardAt = Date.now(), idle = false, settle();
    tell();
    panel.classList.toggle('is-hidden', !on);
    host.opened(on);
    if (on) { if (!shown.length) show(); draw(); bClose.focus(); } else if (document.activeElement) document.activeElement.blur();
  }
  draw();
  return {
    open: open, hush: hush, resume: resume,
    // QUIT in the game calls this (index.html gtamsRadioOff): close the stream at once.
    stopStream: quit,
    // Called inside a key or touch: Safari lets a player make sound later only after such a moment.
    unlock: function () { if (!au.getAttribute('src')) au.load(); },
    next: cycle,
    get isOpen() { return isOpen; },
    get on() { return online; },
    get debug() { return { cur: cur, state: state, online: online, trying: trying, pref: mine.online, title: title, t: au.currentTime, bad: Object.keys(mine.bad).length, n: shown.length }; }
  };
};
