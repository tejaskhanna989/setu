/* Each page's one moment: the verdict assembling, the terminal running, the menu choosing, the boot screen. */
window.SetuPages = {

/* ================= 1. Check: the verdict assembles ================= */
check({ A, save, reduce, $, $$, applyTailor }) {
  const { GPUS, wifiOf, BRANDS } = window.SetuData;
  const form = $('#checker');
  // restore saved answers
  for (const k of ['form', 'brand', 'gpu', 'ram', 'net', 'wifi']) if (A[k]) { const i = form.querySelector(`input[name="${k}"][value="${A[k]}"]`); if (i) i.checked = true; }
  const wifiBox = $('#wifi-pick');
  const syncWifi = () => { wifiBox.hidden = A.net !== 'wifi'; };
  syncWifi();

  const ICON = {
    yes: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"><path d="M5 12.5l4.5 4.5L19 7.5"/></svg>',
    try: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round"><path d="M9 3h6M10 3v6l-5.5 9.5A1.6 1.6 0 0 0 5.9 21h12.2a1.6 1.6 0 0 0 1.4-2.5L14 9V3"/><path d="M7.5 15h9"/></svg>',
    ask: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round"><path d="M9.2 9a3 3 0 1 1 4.3 2.7c-.9.4-1.5 1.2-1.5 2.2v.6"/><circle cx="12" cy="18.4" r=".6" fill="currentColor"/></svg>',
    no: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="3" stroke-linecap="round"><path d="M7 7l10 10M17 7L7 17"/></svg>',
    wait: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="8" stroke-dasharray="3 3.3"/></svg>',
  };
  const STATE = { w: 'Works', x: 'Experimental', t: 'Not tested yet', n: "Won't work", u: 'Unknown' };
  const igpu = () => A.gpu === 'intel-igpu' || A.gpu === 'amd-apu';

  const rows = () => {
    const out = [];
    const g = GPUS[A.gpu];
    out.push(['Graphics', g ? { s: g.s, b: g.label, t: g.text } : null]);
    const mem = { lt8: { s: 'n', b: 'Under 8 GB', t: 'Setu needs 8 GB or more.' },
      8: igpu() ? { s: 'x', b: '8 GB', t: 'Enough to try. With built-in graphics, 8 GB is new in 0.6.6 and experimental; 12 GB or more is smoother.' } : { s: 'w', b: '8 GB', t: 'The minimum. 16 GB is smoother.' },
      12: { s: 'w', b: '12 GB', t: igpu() ? 'Good for built-in graphics.' : 'Enough. 16 GB is recommended.' },
      16: { s: 'w', b: '16 GB', t: 'Recommended.' }, 32: { s: 'w', b: '32 GB or more', t: 'More than enough.' } }[A.ram];
    out.push(['Memory', mem ? { ...mem, t: mem.t + (mem.s !== 'n' ? ' macOS sees a little less than your PC has: Setu keeps some for itself.' : '') } : null]);
    let net = null;
    if (A.net === 'ethernet') net = { s: 'w', b: 'Ethernet', t: 'Almost any Ethernet port works, inside macOS and for an online install.' };
    if (A.net === 'phone') net = { s: 'x', b: 'Phone over USB', t: 'Experimental. Android: turn on USB tethering. iPhone: turn on Personal Hotspot, and it must already trust this PC. Plug the phone in before you start the PC.' };
    if (A.net === 'none') net = { s: 'x', b: 'No internet', t: "Use a stick of 32 GB or more: macOS is copied onto it, so the install needs no internet. macOS may ask for internet the first time it starts; that isn't tested yet." };
    if (A.net === 'wifi') {
      const w = wifiOf(A.wifi);
      if (w && w.g === 'works') net = { s: 'w', b: w.name, t: "Works in macOS's own Wi-Fi menu. With a 32 GB stick the install needs no internet, and you join Wi-Fi afterwards from macOS." };
      else if (w && w.g === 'exp') net = { s: 'x', b: w.name, t: "Experimental. It should show up in macOS's own Wi-Fi menu; send a log if it doesn't." + (A.wifi === 'bcm4350' ? ' WPA2 networks only.' : '') };
      else if (w && A.wifi === 'unknown') net = { s: 'u', b: 'Wi-Fi card unknown', t: 'Find its name in Device Manager → Network adapters, then pick it above.' };
      else if (w) net = { s: 'n', b: w.name, t: "No driver for this card yet. Use Ethernet, a phone over USB, or a 32 GB stick so the install needs no internet. Inside macOS you'd have no internet." };
    }
    out.push(['Internet', net]);
    let pc = null;
    if (A.form && A.brand) {
      const b = BRANDS[A.brand];
      const name = `${b.name === 'another brand' ? 'A' : b.name} ${A.form}`.trim();
      if (A.form === 'laptop' && A.gpu === 'nv-new') pc = { s: 'w', b: name, t: 'Switch the laptop to use only the NVIDIA GPU. Step 2 shows where. Touchpad, battery, lid and brightness keys are on by default; real sleep isn\'t here yet.' };
      else if (A.form === 'laptop') pc = { s: 'w', b: name, t: "Touchpad, battery, lid and brightness keys are on by default. Real sleep isn't here yet." };
      else pc = { s: 'w', b: name, t: 'On a desktop, plug the monitor into the graphics card, not the motherboard, if you have one.' };
    }
    out.push(['This PC', pc]);
    return out;
  };

  const verdict = r => {
    const [g, m, n, pc] = r.map(x => x[1]);
    if (!g || !m || !n || !pc) return { tone: 'wait', h: 'Answer the questions', sub: 'Your verdict builds here as you go. Nothing leaves this browser.' };
    if (g.s === 'n') return { tone: 'no', h: 'Not on this PC yet', sub: GPUS[A.gpu].text + ' Another PC with a supported graphics card will work.' };
    if (m.s === 'n') return { tone: 'no', h: 'Not on this PC yet', sub: 'Setu needs 8 GB of memory or more. If you add memory, check again.' };
    if (g.s === 't' || g.s === 'u') return { tone: 'ask', h: 'Not known yet. Ask first', sub: 'Your graphics aren\'t on the tested list. Post your PC model in #help on Discord before you start, and we\'ll tell you what we know.' };
    const exp = r.filter(x => x[1].s === 'x').map(x => x[0].toLowerCase());
    if (g.s === 'w' && !exp.length) return { tone: 'yes', h: 'Yes. This PC should run macOS', sub: 'It will be slower than a real Mac: macOS is translated as it runs.' };
    if (g.s === 'w') return { tone: 'yes', h: 'Yes, with one experimental part', sub: `Your ${exp.join(' and ')} ${exp.length > 1 ? 'are' : 'is'} experimental. Everything else is on the supported list. It will be slower than a real Mac.` };
    return { tone: 'try', h: 'Worth a try. Experimental here', sub: 'It should reach the macOS desktop, but slower, and some apps may draw wrong. Back up first, and send a log if something breaks.' };
  };

  const box = $('#verdict');
  let assembled = false;
  const render = (animate) => {
    const r = rows(), v = verdict(r);
    box.dataset.tone = v.tone;
    const complete = v.tone !== 'wait';
    box.innerHTML = `<div class="vhead"><div class="seal${complete && animate ? ' stamp' : ''}" aria-hidden="true">${ICON[v.tone]}</div>
      <div><h2 id="verdict-h">${v.h}</h2><p class="vsub">${v.sub}</p></div></div>
      <ul class="vrows">${r.map(([k, x]) => x
        ? `<li class="v-in${animate ? '' : ' shown'}"><span class="k">${k}</span><span class="v"><b><i class="dot ${x.s}" aria-hidden="true"></i>${x.b}<span class="sr">: ${STATE[x.s]}</span></b><span>${x.t}</span></span></li>`
        : `<li class="pending v-in shown"><span class="k">${k}</span><span class="v">Not answered yet</span></li>`).join('')}</ul>
      <div class="vfoot">${complete && v.tone !== 'no'
        ? `<a class="btn btn-hot" href="prepare.html">Next: get your PC ready</a><p>Your answers are saved in this browser. The next pages show only what applies to your PC.</p>`
        : complete ? `<a class="btn btn-line" href="reference.html#hardware">See the full hardware list</a><a class="btn btn-line" href="https://discord.gg/M66z9fPJy5">Ask in Discord</a>`
        : `<p>${['form', 'brand', 'gpu', 'ram', 'net'].filter(k => A[k] && (k !== 'net' || A.net !== 'wifi' || A.wifi)).length} of 5 answered.</p>`}</div>`;
    if (animate) {
      // the head stamps, then each finding settles in, one after the other
      const items = [...box.querySelectorAll('.v-in:not(.shown)')];
      items.forEach((li, i) => setTimeout(() => li.classList.add('shown'), reduce ? 0 : 380 + i * 260));
    }
  };
  const done = () => verdict(rows()).tone !== 'wait';
  render(false);
  if (done()) assembled = true;
  form.addEventListener('change', e => {
    const t = e.target; if (!t.name) return;
    A[t.name] = t.value;
    if (t.name === 'net' && t.value !== 'wifi') delete A.wifi;
    save(); syncWifi(); applyTailor();
    const first = !assembled && done();
    render(first);
    if (first) {
      assembled = true;
      const r = box.getBoundingClientRect();
      if (r.top > innerHeight - 160 || r.top < 60) box.scrollIntoView({ behavior: reduce ? 'auto' : 'smooth', block: 'start' });
    }
  });
  $('#reset').addEventListener('click', () => {
    for (const k of ['form', 'brand', 'gpu', 'ram', 'net', 'wifi']) delete A[k];
    save(); form.reset(); syncWifi(); applyTailor(); assembled = false; render(false);
    scrollTo({ top: 0, behavior: reduce ? 'auto' : 'smooth' });
  });
},

/* ================= 2. Prepare: three small films, each ends on the state you want ================= */
prepare({ reduce, $, $$ }) {
  const FILMS = {
    'disk-anim': [[0, 600, 'Disk Management: C: fills the disk.'], [1, 1700, 'Shrink Volume… → type 40960'], [2, 500, 'Shrink'], [3, 1600, 'A 40 GB block appears, Unallocated.'], [null, 0, '40 GB of unallocated space. Leave it empty.']],
    'fw-anim': [[0, 700, 'Security tab'], [1, 600, '↓ to Secure Boot'], [2, 700, ''], [3, 900, 'Enter: choose a value'], [4, 900, 'Disabled'], [5, 700, 'Disabled'], [6, 1100, 'F10: Save & Exit'], [7, 700, 'Yes'], [null, 0, 'Secure Boot: Disabled. The PC restarts.']],
    'tool-anim': [[0, 900, 'C: takes the whole disk.'], [1, 700, 'Grab the right edge of C:'], [2, 1500, 'Drag it left: 40 GB opens up after it.'], [3, 900, 'Apply'], [4, 1400, 'It may finish during a restart.'], [null, 0, '40 GB unallocated after C:. Leave it empty.']],
    'gpu-anim': [[0, 1300, 'Hybrid: the built-in GPU drives the screen.'], [null, 0, 'NVIDIA only: the NVIDIA GPU drives the screen. Restart to apply.']],
  };
  Object.entries(FILMS).forEach(([id, steps]) => {
    const fig = document.getElementById(id); if (!fig) return;
    const cap = $('.anim-cap', fig); let run = 0;
    const play = async () => {
      if (reduce) return;
      const me = ++run;
      for (const [st, ms, text] of steps) {
        if (me !== run) return;
        if (st === null) fig.removeAttribute('data-s'); else fig.dataset.s = st;
        if (text) cap.textContent = text;
        await new Promise(r => setTimeout(r, ms));
      }
    };
    $('.replay', fig).addEventListener('click', play);
    if (reduce) { $('.replay', fig).hidden = true; return; }
    const io = new IntersectionObserver(es => { if (es[0].isIntersecting) { io.disconnect(); play(); } }, { threshold: .55 });
    io.observe(fig);
  });
},

/* ================= 3. Make the stick: the terminal runs the create ================= */
stick({ A, reduce, $ }) {
  const term = $('#term'), state = $('#term-state');
  let timer = [], runId = 0;
  const esc = s => s.replace(/&/g, '&amp;').replace(/</g, '&lt;');
  const os = () => document.documentElement.dataset.os || 'windows';
  const script = () => {
    const win = os() === 'windows';
    const disk = win ? 'disk1' : '/dev/sdb';
    const stick = `PHILIPS · 62.9 GB · ${disk}`;
    const prompt = win ? 'PS C:\\Users\\you\\Downloads\\setu-0.6.6> ' : 'you@pc:~/Downloads/setu-0.6.6$ ';
    const cmd = win ? '.\\setu.exe create' : 'sudo ./setu create';
    const R = '<span class="r">│</span>';
    const L = [];
    L.push({ type: 'cmd', prompt, cmd });
    L.push({ html: `<span class="r">┌</span>  <span class="c">Setu 0.6.6</span>` }, { html: R });
    L.push({ menu: 'Which stick?', items: [stick, 'Look again'], pick: 0, start: 0 });
    L.push({ menu: 'Installer', items: ['Offline · macOS is copied to the stick now (about 18 GB). The install needs no internet.', 'Online · Small and quick to make. The install downloads macOS, so the PC needs internet.'], pick: 0, start: 0, short: ['Offline', 'Online'] });
    L.push({ html: `<span class="ok">◇</span>  <span class="c">Review</span>` });
    L.push({ html: `${R}  <span class="dim">Stick     </span> ${esc(stick)}` }, { html: `${R}  <span class="dim">Installer </span> Offline` }, { html: `${R}  <span class="dim">macOS     </span> 27.2 (26B123)` }, { html: `${R}  <span class="dim">Mac       </span> Mac mini M2` }, { html: `${R}  <span class="dim">Download  </span> 25.6 GB` });
    L.push({ html: `<span class="r">├────────────────────────────────────────</span>` });
    L.push({ html: `<span class="warnl">▲</span>  Everything on PHILIPS will be erased.` }, { html: R });
    L.push({ menu: 'Create the installer?', items: ['Erase and create (downloads 25.6 GB)', 'Change something', 'Quit'], pick: 0, start: 2 });
    for (const [label, size, ms] of [['Downloading macOS', '25.6 GB', 2400], ['Verifying', '25.6 GB', 1000], ['Downloading firmware', '', 700], ['Preparing and signing the boot files', '', 900], [win ? 'Erasing disk1 (PHILIPS)' : 'Erasing /dev/sdb (PHILIPS)', '', 500], ['Writing boot files', '', 700], ['Preparing the translation cache', '', 900], ['Checking the macOS image', '', 800], ['Copying macOS to the stick and checking it', '', 2000], ['Writing firmware', '', 500]])
      L.push({ phase: label, size, ms, idx: L.filter(x => x.phase).length });
    L.push({ html: R }, { html: `<span class="act">●</span>  Offline: the install needs no internet.` }, { html: R });
    L.push({ html: `<span class="r">└</span>  <span class="ok">Done.</span> Check it any time with <span class="c">\`setu status\`</span>.` });
    L.push({ html: '', end: prompt });
    return L;
  };

  const sv = $('.stickviz'), PH = 10;
  const viz = (k, label, busy) => {
    if (!sv) return;
    sv.style.setProperty('--k', k.toFixed(4));
    $('.sv-phase', sv).textContent = label; $('.sv-pct', sv).textContent = Math.round(k * 100) + '%';
    sv.classList.toggle('busy', !!busy); sv.classList.toggle('done', k >= 1);
  };
  const bar = (k, w = 26) => { const f = Math.round(k * w); return `<span class="bar">${'━'.repeat(f)}</span><span class="r">${'─'.repeat(w - f)}</span>`; };
  const run = (instant) => {
    const id = ++runId; timer.forEach(clearTimeout); timer = [];
    const L = script(); let out = []; term.innerHTML = '';
    const paint = (extra = '') => { term.innerHTML = out.join('\n') + (extra ? '\n' + extra : ''); term.scrollTop = term.scrollHeight; };
    if (instant) {
      for (const l of L) {
        if (l.type === 'cmd') out.push(`<span class="p">${esc(l.prompt)}</span><span class="c">${esc(l.cmd)}</span>`);
        else if (l.menu) out.push(`<span class="ok">◇</span>  <span class="c">${esc(l.menu)}</span>`, `<span class="r">│</span>  <span class="dim">${esc((l.short || l.items)[l.pick])}</span>`, '<span class="r">│</span>');
        else if (l.phase) out.push(`<span class="ok">◇</span>  ${esc(l.phase)}${l.size ? ` <span class="dim">· ${l.size}</span>` : ''}`);
        else if (l.end) out.push(`<span class="p">${esc(l.end)}</span><span class="cursor"></span>`);
        else out.push(l.html);
      }
      paint(); state.textContent = 'Finished'; viz(1, 'Done: the stick is ready', false); return;
    }
    const wait = ms => new Promise(r => timer.push(setTimeout(r, ms)));
    const alive = () => id === runId;
    (async () => {
      state.textContent = 'Running'; viz(0, 'Waiting for your answers', false);
      for (const l of L) {
        if (!alive()) return;
        if (l.type === 'cmd') {
          for (let i = 0; i <= l.cmd.length; i++) { if (!alive()) return; paint(`<span class="p">${esc(l.prompt)}</span><span class="c">${esc(l.cmd.slice(0, i))}</span><span class="cursor"></span>`); await wait(55); }
          out.push(`<span class="p">${esc(l.prompt)}</span><span class="c">${esc(l.cmd)}</span>`); await wait(400);
        } else if (l.menu) {
          // the menu, with the cursor moving to the choice
          const draw = at => [`<span class="act">◆</span>  <span class="c">${esc(l.menu)}</span>`, ...l.items.map((it, i) => `<span class="r">│</span>  ${i === at ? `<span class="act">●</span> <span class="sel">${esc(it)}</span>` : `<span class="dim">○ ${esc(it)}</span>`}`)].join('\n');
          let at = l.start; paint(draw(at)); await wait(900);
          while (at !== l.pick) { if (!alive()) return; at += at > l.pick ? -1 : 1; paint(draw(at)); await wait(420); }
          await wait(500);
          out.push(`<span class="ok">◇</span>  <span class="c">${esc(l.menu)}</span>`, `<span class="r">│</span>  <span class="dim">${esc((l.short || l.items)[l.pick])}</span>`, '<span class="r">│</span>'); paint(); await wait(250);
        } else if (l.phase) {
          const steps = Math.max(6, Math.round(l.ms / 80));
          for (let s = 0; s <= steps; s++) {
            if (!alive()) return;
            const k = s / steps;
            viz((l.idx + k) / PH, l.phase, true);
            paint(`<span class="act">◒</span>  ${esc(l.phase)}\n<span class="r">│</span>  ${bar(k)} ${String(Math.round(k * 100)).padStart(3)}%`);
            await wait(l.ms / steps);
          }
          out.push(`<span class="ok">◇</span>  ${esc(l.phase)}${l.size ? ` <span class="dim">· ${l.size}</span>` : ''}`); paint(); await wait(120);
        } else if (l.end) { out.push(`<span class="p">${esc(l.end)}</span><span class="cursor"></span>`); paint(); }
        else { out.push(l.html); paint(); await wait(110); }
      }
      if (alive()) { state.textContent = 'Finished'; viz(1, 'Done: the stick is ready', false); }
    })();
  };
  $('#replay').addEventListener('click', () => run(reduce));
  $('#skip').addEventListener('click', () => run(true));
  document.addEventListener('os', () => run(true));
  if (reduce) run(true);
  else {
    run(true); // show the finished run until it's on screen, then play it
    const io = new IntersectionObserver(es => { if (es[0].isIntersecting) { io.disconnect(); run(false); } }, { threshold: .35 });
    io.observe(term);
  }
},

/* ================= 4. Install: a film of the whole install, then a celebration ================= */
install({ A, save, reduce, $, $$ }) {
  const film = $('#bootfilm');
  if (film) {
    const cap = $('.film-cap', film), dots = $$('.film-dots li', film), order = ['fw', 'menu', 'boot', 'inst', 'setup'];
    const fwItems = $$('.fwm li', film), tile = $('.tile', film), sheet = $('.sheet', film), nets = $$('.sheet li', film), menu = $('.bootmenu', film);
    const keys = { w: $('[data-k="w"]', film), enter: $('[data-k="enter"]', film) };
    const steps = $$('.bsteps li', film), bar = $('.ibar', film), pct = $('.ipct', film);
    let stick = A.stick === 'online' ? 'online' : 'offline', run = 0;
    const scene = sc => { film.dataset.scene = sc; const i = order.indexOf(sc); dots.forEach((d, j) => { d.classList.toggle('on', j === i); d.classList.toggle('past', j < i); }); };
    const say = t => { cap.textContent = t; };
    const setStick = v => { stick = v; A.stick = v; save(); $$('[data-stick]', film).forEach(b => b.setAttribute('aria-pressed', b.dataset.stick === v)); };
    const wait = ms => new Promise(r => setTimeout(r, ms));
    const press = async (k, ms = 420) => { keys[k].classList.add('press'); await wait(ms); keys[k].classList.remove('press'); };
    const play = async () => {
      const me = ++run, ok = () => me === run;
      film.classList.add('playing');
      sheet.classList.remove('open'); menu.classList.remove('wifi'); tile.classList.remove('go');
      fwItems.forEach((li, i) => li.classList.toggle('on', i === 0));
      steps.forEach(li => li.classList.remove('in')); bar.style.setProperty('--p', 0); pct.textContent = '0%';
      scene('fw'); say(`Tap ${document.querySelector('[data-fill="boot-key"]')?.textContent || 'the boot key'} at power-on: the PC's own boot menu.`);
      await wait(1100); if (!ok()) return;
      fwItems.forEach((li, i) => li.classList.toggle('on', i === 1)); say('Pick the stick: the entry starting with UEFI:');
      await wait(1300); if (!ok()) return;
      scene('menu'); say("Setu's menu, with Install macOS already chosen.");
      await wait(1400); if (!ok()) return;
      if (stick === 'online') {
        await press('w'); if (!ok()) return;
        sheet.classList.add('open'); menu.classList.add('wifi'); say('Online stick: W opens Wi-Fi. Pick your network.');
        for (let i = 1; i < nets.length - 1; i++) { await wait(600); if (!ok()) return; nets.forEach((n, j) => n.classList.toggle('on', j === i)); }
        await wait(600); say('Type the password, then Enter.'); await press('enter'); await wait(700); if (!ok()) return;
        sheet.classList.remove('open'); menu.classList.remove('wifi'); say('Connected. Back to Install macOS.');
        await wait(1100); if (!ok()) return;
      } else { say('Offline stick: nothing to set up. Just press Enter.'); await wait(900); if (!ok()) return; }
      await press('enter', 500); tile.classList.add('go'); await wait(450); if (!ok()) return;
      scene('boot'); say('Setu starts the PC, one named step at a time.');
      for (const li of steps) { await wait(330); if (!ok()) return; li.classList.add('in'); }
      await wait(900); if (!ok()) return;
      scene('inst'); say('Pick the empty space and confirm (steps 3 and 4). Then it installs.');
      const t0 = performance.now(), D = 3600;
      await new Promise(res => { const f = t => { if (!ok()) return res(); const k = Math.min(1, (t - t0) / D), e = k < .5 ? 2 * k * k : 1 - Math.pow(-2 * k + 2, 2) / 2; bar.style.setProperty('--p', e.toFixed(4)); pct.textContent = Math.round(e * 100) + '%'; k < 1 ? requestAnimationFrame(f) : res(); }; requestAnimationFrame(f); });
      await wait(600); if (!ok()) return;
      scene('setup'); say('macOS starts and asks its setup questions. You made it.');
      film.classList.remove('playing');
    };
    $$('[data-stick]', film).forEach(b => b.addEventListener('click', () => { setStick(b.dataset.stick); if (!reduce) play(); }));
    setStick(stick);
    scene('menu');
    $('.replay', film).addEventListener('click', () => reduce ? null : play());
    if (reduce) $('.replay', film).hidden = true;
    else { const io = new IntersectionObserver(es => { if (es[0].isIntersecting) { io.disconnect(); play(); } }, { threshold: .5 }); io.observe(film); }
  }
  // the celebration: confetti in the pillar's colours, once, when you reach the end
  const cel = $('#celebrate');
  if (cel) {
    const burst = $('.burst', cel), C = ['#FF7A1A', '#FFC53D', '#FFD27A', '#4ADE80', '#8FA2FF', '#FFEED2'];
    if (!reduce) for (let i = 0; i < 46; i++) {
      const a = Math.random() * Math.PI * 2, r = 120 + Math.random() * 260, el = document.createElement('i');
      el.style.cssText = `--x:${(Math.cos(a) * r).toFixed(0)}px;--y:${(Math.sin(a) * r * .7 - 60).toFixed(0)}px;--r:${(Math.random() * 720 - 360).toFixed(0)}deg;--s:${(5 + Math.random() * 6).toFixed(1)}px;--c:${C[i % C.length]};--d:${(1.1 + Math.random() * .9).toFixed(2)}s;--w:${(Math.random() * .25).toFixed(2)}s`;
      burst.append(el);
    }
    const io = new IntersectionObserver(es => { if (es[0].isIntersecting) { io.disconnect(); cel.classList.add('go'); document.querySelector('.rail')?.classList.add('complete'); } }, { threshold: .6 });
    io.observe(cel);
  }
},

/* ================= Help: point at the line where it stopped ================= */
help({ $, $$, reduce }) {
  const list = $('#boot-steps'), panel = $('#step-detail');
  if (!list) return;
  const btns = $$('button', list);
  const show = b => {
    btns.forEach(x => { x.setAttribute('aria-expanded', x === b); x.parentElement.classList.toggle('here', x === b); });
    const src = document.getElementById(b.dataset.for);
    panel.innerHTML = src.innerHTML; panel.hidden = false;
    // lines after the chosen one fade: this is where it stopped
    let after = false; btns.forEach(x => { x.style.opacity = after ? .35 : 1; if (x === b) after = true; });
    btns.forEach(x => { const g = x.querySelector('.g'); g.textContent = x === b ? '●' : (x.style.opacity === '1' ? '✓' : ''); });
  };
  btns.forEach(b => b.addEventListener('click', () => { show(b); if (innerWidth < 1020) panel.scrollIntoView({ behavior: reduce ? 'auto' : 'smooth', block: 'nearest' }); }));
  const pre = btns.find(b => '#' + b.dataset.for === location.hash) || btns.find(b => b.dataset.for === 'st-gpu');
  show(pre);
},
};
