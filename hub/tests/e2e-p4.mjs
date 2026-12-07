// FRG Hub end to end, Phase 4: Home (the dashboard), the setup page, the top bar and the course tree, in the real window
// (WebView2 over its debugging port), on a scratch copy of the course with made-up results in a scratch progress folder.
//   Home: Continue, the failing checks newest first with Run and Open, progress per part, setup state, the three links.
//   Setup: the check runs by itself (CheckSetup through the runner), one row per tool, the badge follows; Show my GPU.
//   Top bar: setup badge, "Part · Chapter / title" and the lesson's state. Tree: states from the course's own rule,
//   pinned when the page keeps 1000 px, a drawer otherwise; find; hide and show. A result arriving while it is open.
//   P3 test items: the shader file kept after a forced kill; at 1280 x 800 both pictures and captions in sight.
//   Screenshots, light and dark, 1280 and 1920: home, setup, tree pinned, tree drawer, and one page of each kind with
//   no layout broken. Contrast AA of every hub surface.
//
//   node e2e-p4.mjs --hub <frg-hub.exe> --course <scratch copy> --progress <scratch folder> --reference <reference folder> --out <folder>
//
// Never point --course or --progress at your own course: this test writes results, a shader and builds in it.
import { spawn, spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';
import { fileURLToPath } from 'node:url';
import { chromium } from 'playwright-core';

const arg = (n) => { const i = process.argv.indexOf(n); return i > 0 ? process.argv[i + 1] : undefined; };
const HUB = arg('--hub'), COURSE = arg('--course'), PROGRESS = arg('--progress'), REF = arg('--reference'), OUT = arg('--out');
if (!HUB || !COURSE || !PROGRESS || !REF || !OUT) {
  console.error('usage: node e2e-p4.mjs --hub <exe> --course <scratch copy> --progress <scratch folder> --reference <reference folder> --out <folder>');
  process.exit(2);
}
if (/[\\/]course[\\/]?$/i.test(COURSE)) { console.error('  --course ends in "course": use a scratch copy under another name'); process.exit(2); }
const HERE = path.dirname(fileURLToPath(import.meta.url));
const SHOTS = path.join(OUT, 'shots');
fs.mkdirSync(SHOTS, { recursive: true });
fs.rmSync(PROGRESS, { recursive: true, force: true });
for (const f of ['setup.json', 'shader-files.json']) fs.rmSync(path.join(OUT, f), { force: true });   // beside the settings file
const SETTINGS = path.join(OUT, 'settings-p4-run.json');
const PORT = 9222, CDP = 'http://127.0.0.1:' + PORT;
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const LOG = path.join(OUT, 'e2e-p4-log.txt');
fs.writeFileSync(LOG, '');
const log = (s) => { console.log(s); fs.appendFileSync(LOG, s + '\n'); };
let pass = 0, fail = 0;
function check(name, ok, detail) {
  if (ok) { pass++; log('  PASS  ' + name); } else { fail++; log('  FAIL  ' + name + (detail !== undefined ? ': ' + String(detail).slice(0, 600) : '')); }
}
async function until(fn, ms = 8000, every = 150) {
  const end = Date.now() + ms;
  for (;;) {
    try { const v = await fn(); if (v) return v; } catch (e) { /* not yet */ }
    if (Date.now() > end) return null;
    await sleep(every);
  }
}

// --- the course's own index and rule, read here to know what the hub must show -----------------------------------------
const box = { window: {} };
box.self = box.window;
vm.runInNewContext(fs.readFileSync(path.join(COURSE, 'assets', 'site-nav.js'), 'utf8') + '\n' + fs.readFileSync(path.join(COURSE, 'assets', 'status.js'), 'utf8'), box);
const SITE = box.window.FRG_SITE, ST = box.window.FRGStatus;
const item = (key) => SITE.items.find((i) => i.key === key);

// --- made-up results: a lesson that passed before and fails now (11, newest), a first failure (shader 09), an older app
// failure (56b), passes and manual ticks ------------------------------------------------------------------------------------
const pad = (n) => String(n).padStart(2, '0');
const stamp = (d) => d.getFullYear() + '-' + pad(d.getMonth() + 1) + '-' + pad(d.getDate()) + 'T' + pad(d.getHours()) + ':' + pad(d.getMinutes()) + ':' + pad(d.getSeconds());
const ago = (min) => stamp(new Date(Date.now() - min * 60000));
const put = (rel, v) => { fs.mkdirSync(path.dirname(path.join(PROGRESS, rel)), { recursive: true }); fs.writeFileSync(path.join(PROGRESS, rel), JSON.stringify(v) + '\n'); };
const rec = (kind, lesson, status, passed, failed, time, firstPassed, errors = [], app = '') =>
  ({ kind, lesson, ...(app ? { app } : {}), status, time, firstPassed, passed, failed, errors, files: [] });
const T11 = path.join(COURSE, 'frg', 'tests', 'Test11Allocator.cpp').replace(/\\/g, '/');
put('results/engine-01.json', rec('engine', 1, 'pass', 12, 0, ago(3000), ago(3000)));
put('results/engine-05.json', rec('engine', 5, 'pass', 9, 0, ago(2000), ago(2000)));
put('results/engine-11.json', rec('engine', 11, 'fail', 21, 2, ago(5), ago(1500), [{ title: 'Adjacent free ranges merge back into one', detail: 'list.RangeCount() == 1u', file: T11, line: 122 }]));
put('results/shader-09.json', rec('shader', 9, 'fail', 9, 1, ago(40), null, [{ title: 'lit side faces the light', detail: '', file: '', line: 0 }]));
put('results/app-56a.json', rec('app', 56, 'pass', 5, 0, ago(1700), ago(1700), [], 'a'));
put('results/app-56b.json', rec('app', 56, 'fail', 3, 2, ago(1600), null, [], 'b'));
for (const k of ['L02', 'L03', 'L04', 'M1']) put('manual/' + k + '.json', { done: true, time: ago(2500) });
put('session.json', { page: 'lessons/11-memory-allocator.html', section: 'sec-part-1-the-problem', theme: 'light' });
const progressNow = () => {
  const p = { results: {}, manual: {} };
  for (const sub of ['results', 'manual']) for (const f of fs.readdirSync(path.join(PROGRESS, sub))) p[sub][f.replace(/\.json$/, '')] = JSON.parse(fs.readFileSync(path.join(PROGRESS, sub, f), 'utf8'));
  return p;
};
const lessons = SITE.items.filter((i) => i.kind === 'lesson');
const doneLessons = () => { const p = progressNow(); return lessons.filter((i) => ST.stateOf(i, p).complete).length; };
log('Results written to ' + PROGRESS + ': ' + doneLessons() + ' of ' + lessons.length + ' lessons complete by the course\'s rule');
// the reference shader for Lesson 02, for the file choice and the pictures
fs.mkdirSync(path.join(COURSE, 'shaders'), { recursive: true });
fs.copyFileSync(path.join(REF, 'l02_ok.frag'), path.join(COURSE, 'shaders', 'ok02.frag'));

// --- the app --------------------------------------------------------------------------------------------------------------
const env = Object.fromEntries(Object.entries(process.env).filter(([k]) => !/^path$/i.test(k)));
const APP_PATH = ['C:\\Windows\\System32'].concat(process.env.PATH.split(';').filter((d) => !/Microsoft VS Code/i.test(d))).join(';');
async function start() {
  const free = await until(async () => { try { await fetch(CDP + '/json/version'); return false; } catch (e) { return true; } }, 15000);
  if (!free) throw new Error('port ' + PORT + ' is in use: close what uses it (not a window of the learner\'s)');
  const child = spawn(HUB, ['--course', COURSE], { stdio: 'ignore', env: { ...env, WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS: '--remote-debugging-port=' + PORT,
    FRG_PROGRESS_DIR: PROGRESS, FRG_HUB_SETTINGS: SETTINGS, PATH: APP_PATH } });
  const browser = await until(() => chromium.connectOverCDP(CDP), 30000);
  if (!browser) throw new Error('the app did not open its debugging port');
  // wait for the shell itself: the app's own first move to Home must not land after the test's first goto
  const page = await until(() => browser.contexts()[0].pages().find((p) => p.url().startsWith('http://frg.localhost/hub/shell.html')), 15000);
  // and for its first page (Home) to be loaded: the URL shows shell.html before the shell has finished loading
  await until(async () => { const f = page.frames().find((x) => x.parentFrame() === page.mainFrame());
    return f && f.url().startsWith('http://frg.localhost/hub/home.html') && (await f.evaluate(() => document.readyState === 'complete').catch(() => false)); }, 15000);
  return { child, browser, page };
}
let { child, browser, page } = await start();
await page.setViewportSize({ width: 1280, height: 800 });
await page.evaluate(() => { localStorage.setItem('frg-theme', 'light'); ['frg-hub-panel-h', 'frg-hub-panel-open', 'frg-hub-tree-hidden', 'frg-hub-tree-open', 'frg-hub-app-window', 'frg-hub-shader-02'].forEach((k) => localStorage.removeItem(k)); });
const frameOf = () => page.frames().find((f) => f.parentFrame() === page.mainFrame());
const text = async (sel, f = page) => ((await f.locator(sel).first().textContent({ timeout: 3000 }).catch(() => '')) || '').replace(/\s+/g, ' ').trim();
async function open(url, ready = 'body') {
  await page.goto('http://frg.localhost/hub/shell.html#/' + url);
  await page.reload();
  return until(async () => { const x = frameOf(); return x && x.url().includes(url) && (await x.locator(ready).count()) ? x : null; }, 15000);
}
async function shot(name, w, h) {
  await page.setViewportSize({ width: w, height: h });
  await sleep(600);
  await page.screenshot({ path: path.join(SHOTS, name + '.png') });
}
async function theme(t) {
  await page.evaluate((th) => window.FRGHubTheme.set(th), t);
  await until(async () => (await page.evaluate(() => document.documentElement.getAttribute('data-theme'))) === t);
  const f = frameOf();
  const frameTheme = () => f.evaluate(() => document.documentElement.getAttribute('data-theme')).catch(() => null);
  // course pages read the theme when they load (in the app it is set on the Settings page, so the next page loads with it)
  if (f && !(await until(async () => (await frameTheme()) === t, 1500))) {
    await f.evaluate(() => location.reload()).catch(() => {});
    await until(async () => (await frameTheme()) === t, 8000);
    await sleep(600);
  }
  if (f) check('the page in the frame is ' + t + ' too', (await frameTheme()) === t, String(await frameTheme()));
  await sleep(300);
}
// A screen copy of the window by Windows (PrintWindow), and the colour at some points of it
function screenCopy(name, probe) {
  const r = spawnSync('powershell', ['-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', path.join(HERE, 'window-shot.ps1'), '-ProcessId', String(child.pid),
    '-Out', path.join(SHOTS, name + '.png'), '-Full'].concat(probe ? ['-Probe', probe] : []), { encoding: 'utf8' });
  return (r.stdout || '') + (r.stderr || '');
}
// layout: the frame's page has no sideways scroll, the panel bar holds its buttons on one line
async function layoutOk(f) {
  const inner = await f.evaluate(() => ({ sw: document.documentElement.scrollWidth, w: innerWidth }));
  const bar = await page.evaluate(() => { const b = document.querySelector('.pbar'); return b && b.offsetParent ? { sw: b.scrollWidth, w: b.clientWidth } : null; });
  const fw = await page.evaluate(() => document.getElementById('page').getBoundingClientRect().width);
  return { ok: inner.sw <= inner.w + 1 && (!bar || bar.sw <= bar.w + 1), inner, bar, frameWidth: Math.round(fw) };
}

// Every text run's colour against the first background under it that is mostly opaque (as look.mjs).
function measure() {
  const rgb = (c) => { const m = c.match(/[\d.]+/g).map(Number); return c.startsWith('color(') ? m.slice(0, 3).map((v) => v * 255).concat(m.slice(3)) : m; };
  const lum = (c) => { const m = rgb(c); const f = (v) => (v /= 255) <= 0.03928 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4;
    return 0.2126 * f(m[0]) + 0.7152 * f(m[1]) + 0.0722 * f(m[2]); };
  const alpha = (c) => { const m = rgb(c); return m.length > 3 ? +m[3] : 1; };
  const bgOf = (el) => { for (let e = el; e; e = e.parentElement) { const b = getComputedStyle(e).backgroundColor; if (alpha(b) > 0.5) return b; } return 'rgb(255, 255, 255)'; };
  const ratio = (a, b) => { const x = lum(a), y = lum(b); return (Math.max(x, y) + 0.05) / (Math.min(x, y) + 0.05); };
  const pairs = {}; let runs = 0;
  const add = (el, color, s, txt) => {
    const bg = bgOf(el), r = ratio(color, bg);
    const large = parseFloat(s.fontSize) >= 24 || (parseFloat(s.fontSize) >= 18.66 && +s.fontWeight >= 700);
    const k = color + ' on ' + bg + (large ? ' (large)' : '');
    runs++;
    if (!pairs[k]) pairs[k] = { color, bg, ratio: +r.toFixed(2), large, need: large ? 3 : 4.5, n: 0, sample: txt.replace(/[A-Za-z]:\\Users\\[^\\]+/g, 'C:\\Users\\...').slice(0, 40), where: el.tagName.toLowerCase() + (typeof el.className === 'string' && el.className ? '.' + el.className.trim().split(/\s+/).join('.') : '') };
    pairs[k].n++;
  };
  for (const el of document.body.querySelectorAll('*')) {
    if (el.closest('svg, iframe, img')) continue;
    const s = getComputedStyle(el);
    if (s.visibility === 'hidden' || +s.opacity === 0 || !el.getClientRects().length) continue;
    if (el.closest('[hidden]') || el.closest(':disabled') || el.closest('[inert]')) continue;
    if (el.tagName === 'INPUT') {
      if (el.value) add(el, s.color, s, el.value);
      else if (el.placeholder) add(el, getComputedStyle(el, '::placeholder').color, s, el.placeholder);
      continue;
    }
    const own = [...el.childNodes].filter((n) => n.nodeType === 3 && n.textContent.trim()).map((n) => n.textContent.trim()).join(' ');
    if (own) add(el, s.color, s, own);
  }
  return { runs, pairs: Object.values(pairs) };
}
const report = [];
async function contrast(where, target) {
  const m = await target.evaluate(measure);
  const bad = m.pairs.filter((p) => p.ratio < p.need);
  const min = Math.min(...m.pairs.map((p) => p.ratio));
  report.push(where + ': ' + m.runs + ' text runs, ' + m.pairs.length + ' colour pairs, lowest ' + min.toFixed(2) + ', ' + bad.length + ' below AA\n' +
    m.pairs.sort((a, b) => a.ratio - b.ratio).map((p) => '    ' + p.ratio.toFixed(2).padStart(5) + (p.ratio < p.need ? ' FAIL' : '  ok ') + '  ' + p.color + ' on ' + p.bg +
      (p.large ? ' (large)' : '') + '  x' + p.n + '  ' + p.where + ' "' + p.sample + '"').join('\n'));
  check(where + ': every text at AA (' + m.runs + ' runs, lowest ' + min.toFixed(2) + ')', bad.length === 0 && m.runs > 0, bad.map((p) => p.ratio + ' ' + p.where + ' "' + p.sample + '"').join('; '));
}

// --- 1. Home ----------------------------------------------------------------------------------------------------------------
log('Home');
let home = await open('hub/home.html', '#parts li');
check('Home opens in the frame with its parts list', !!home);
await until(async () => (await home.locator('#fail-list li').count()) === 3, 6000);
check('Continue: the session\'s page, "Part 1 · Chapter 3" and "11 · The memory allocator"',
  (await text('#cont-where', home)) === 'Part 1 · Chapter 3' && (await text('#cont-title', home)) === '11 · The memory allocator', await text('.cont-card', home));
check('Continue: the section\'s own heading, read from the page', !!(await until(async () => /^At "Part 1 · The problem"$/.test(await text('#cont-step', home)), 5000)), await text('#cont-step', home));
check('Continue: "Last run: 21 of 23 pass" in the fail colour', (await text('#cont-last', home)) === 'Last run: 21 of 23 pass' && /fail/.test(await home.locator('#cont-last').getAttribute('class')));
check('Continue goes through the course\'s own rule (assets/resume.html)', (await home.locator('.cont-card a.btn').getAttribute('href')) === '/assets/resume.html');
const titles = await home.locator('#fail-list .fl-title').allTextContents();
check('Failing now: 3, newest first (11, then shader 09, then app 56b)', (await text('#fail-count', home)) === '3' &&
  JSON.stringify(titles) === JSON.stringify(['11 · The memory allocator', '09 · Lighting from scratch', '56 · The dispatch model']), JSON.stringify(titles));
const subs = await home.locator('#fail-list .fl-sub').allTextContents();
check('Failing now: what failed, how much, when, and "passed before" for 11', /^Engine tests · 21 of 23 pass · today \d\d:\d\d · passed before, on /.test(subs[0]) &&
  /^Shader spec · 9 of 10 pass · today/.test(subs[1]) && /^App 56b · 3 of 5 pass · /.test(subs[2]), JSON.stringify(subs));
check('each failing check has Run and Open', (await home.locator('#fail-list [data-run]').count()) === 3 && (await home.locator('#fail-list [data-open]').count()) === 3);
const want = doneLessons();
check('Your progress: "' + want + ' of ' + lessons.length + ' lessons", by the course\'s rule', (await text('#prog-sum', home)) === want + ' of ' + lessons.length + ' lessons', await text('#prog-sum', home));
const partRows = await home.locator('#parts li').count();
const p1 = await text('#parts li:first-child .pt-count', home);
const p1want = (() => { const p = progressNow(); const l = lessons.filter((i) => i.part === 1); return l.filter((i) => ST.stateOf(i, p).complete).length + ' of ' + l.length; })();
check('progress per part: ' + Object.keys(SITE.parts).length + ' parts, Part 1 "' + p1want + '"', partRows === Object.keys(SITE.parts).length && p1 === p1want, partRows + ' ' + p1);
check('links: the map, all lessons, my questions', (await home.locator('.links a[href="/START-HERE.html"]').count()) === 1 && (await home.locator('.links a[href="/HUB.html"]').count()) === 1 &&
  (await home.locator('.links a[href="/docs/QUESTIONS.html"]').count()) === 1);
check('setup: not checked yet, on Home and on the badge', /^Not checked yet/.test(await text('#setup-line', home)) &&
  !!(await until(async () => (await text('#setup-badge')) === 'Setup: not checked', 4000)), (await text('#setup-line', home)) + ' | ' + (await text('#setup-badge')));
check('Home: no Checks panel; the tree is a drawer, closed', !(await page.locator('#panel').isVisible()) && !(await page.locator('.body.pinned').count()) && !(await page.locator('#tree').isVisible()));

// Open: the failure's file and line (VS Code is off PATH in this test: the hint, and the request is the right one)
const asked = [];
page.on('request', (r) => { if (r.url().endsWith('/hub/api/open')) asked.push(r.postData()); });
await home.locator('#fail-list [data-open="0"]').click();
await until(() => asked.length >= 1, 4000);
check('Open on 11: POST /hub/api/open with the record\'s file and line 122', asked[0] && JSON.parse(asked[0]).line === 122 && JSON.parse(asked[0]).path === T11, asked[0]);
check('... VS Code missing: the shell shows the hint', !!(await until(async () => /code command is not found/.test(await text('#toast')), 4000)), await text('#toast'));
await home.locator('#fail-list [data-open="1"]').click();
await until(() => asked.length >= 2, 4000);
check('Open on shader 09 (no file in the record): the lesson\'s shader file, yours.frag', asked[1] && JSON.parse(asked[1]).path === 'yours.frag', asked[1]);

// --- 2. Setup: the check runs when the page opens; the badge follows without a reload -----------------------------------
log('Setup');
await page.locator('#setup-badge').click();
const setupF = await until(async () => { const x = frameOf(); return x && x.url().endsWith('/hub/setup.html') ? x : null; });
check('the badge opens the setup page', !!setupF);
check('the check starts by itself (no check since this start)', !!(await until(async () => /Checking the tools/.test(await text('#lead', setupF)), 4000)), await text('#lead', setupF));
const ended = await until(async () => !(await setupF.locator('#check').isDisabled()) && (await setupF.locator('.su-row').count()) === 5 && !/Checking/.test(await text('#lead', setupF)), 120000, 300);
const rows = await setupF.locator('.su-row').evaluateAll((els) => els.map((e) => ({ cls: e.className.replace('su-row ', ''), tool: e.querySelector('.su-tool').textContent, found: e.querySelector('.su-found').textContent })));
log('  rows: ' + JSON.stringify(rows).replace(/[A-Za-z]:\\\\Users\\\\[^\\\\]+/g, 'C:\\Users\\...'));
const where = (exe) => spawnSync('where', [exe], { env: { ...env, PATH: APP_PATH }, encoding: 'utf8' }).status === 0;
const wantRows = { 'C++ compiler': 'ok', CMake: where('cmake') ? 'ok' : 'miss', 'Vulkan SDK': process.env.VULKAN_SDK ? 'ok' : 'miss', glslangValidator: where('glslangValidator') ? 'ok' : 'miss', 'VS Code optional': 'opt' };
check('five rows, as this machine is (VS Code off the app\'s PATH: "Not found", optional)', !!ended && rows.length === 5 && rows.every((r) => wantRows[r.tool.trim()] === r.cls), JSON.stringify(rows.map((r) => r.tool + ':' + r.cls)));
check('the check was saved beside the settings file (setup.json)', fs.existsSync(path.join(OUT, 'setup.json')));
const missingNow = rows.filter((r) => r.cls === 'miss').length;
const badgeWant = missingNow ? 'Setup: ' + missingNow + ' missing' : 'Setup: ready';
check('the badge says "' + badgeWant + '" without a reload', !!(await until(async () => (await text('#setup-badge')) === badgeWant, 5000)), await text('#setup-badge'));
check('the page says to restart the app after installing a tool', /close FRG Hub and start it again/.test(await text('.p-foot', setupF)));
check('the optional row shows its fix with a link (https)', (await setupF.locator('.su-row.opt .su-fix').count()) === 1 || (await setupF.locator('.su-row.opt').count()) === 0);
log('  ' + screenCopy('setup-after-check-screen-copy-1280').trim().replace(/\r?\n/g, ' | '));
for (const t of ['light', 'dark']) {
  await theme(t);
  await page.setViewportSize({ width: 1280, height: 800 });
  await contrast(t + ' · setup page', setupF);
  await contrast(t + ' · shell around setup (badge)', page);
  await shot(`hub-${t}-setup-1280`, 1280, 800);
  await shot(`hub-${t}-setup-1920`, 1920, 1080);
}
await theme('light');
await page.setViewportSize({ width: 1280, height: 800 });
// Show my GPU: shadertool.bat --info, from the fixed table (its first run builds shadertool)
await setupF.locator('#gpu').click();
const gpu = await until(async () => !(await setupF.locator('#gpu-line').isHidden()) && !(await setupF.locator('#gpu').isDisabled()), 10 * 60000, 1000);
const gpuLine = await text('#gpu-line', setupF), outCmd = await text('#out-cmd', setupF);
check('Show my GPU runs "shadertool.bat --info" and names the GPU', !!gpu && outCmd === 'shadertool.bat --info' && /^Your GPU: \S/.test(gpuLine), outCmd + ' | ' + gpuLine);
fs.writeFileSync(path.join(OUT, 'gpu-output.txt'), await setupF.locator('#out').textContent());
for (const t of ['light', 'dark']) { await theme(t); await contrast(t + ' · setup page with the GPU output', setupF); }
await theme('light');

// --- 3. Home again: the setup state -----------------------------------------------------------------------------------------
home = await open('hub/home.html', '#parts li');
check('Home: the setup state from the check (' + (missingNow ? missingNow + ' missing' : 'Ready') + ', checked today)',
  !!(await until(async () => new RegExp('^' + (missingNow ? missingNow + ' missing' : 'Ready') + '.*Checked today at').test(await text('#setup-line', home)), 4000)), await text('#setup-line', home));
await page.locator('#tree-btn').click();
check('Home: the tree button opens the drawer (a scrim over the page)', !!(await until(async () => (await page.locator('#tree.open').count()) === 1 && (await page.locator('#scrim.on').count()) === 1)));
check('... the find field has the focus', await page.evaluate(() => document.activeElement && document.activeElement.id === 'tree-find'));
await page.keyboard.press('Escape');
check('... Escape closes it and the focus goes back to the tree button', !!(await until(async () => (await page.locator('#tree.open').count()) === 0)) &&
  await page.evaluate(() => document.activeElement && document.activeElement.id === 'tree-btn'));
for (const t of ['light', 'dark']) {
  await theme(t);
  await page.setViewportSize({ width: 1280, height: 800 });
  await contrast(t + ' · home (with results)', home);
  await contrast(t + ' · shell around home', page);
  await shot(`hub-${t}-home-1280`, 1280, 800);
  await shot(`hub-${t}-home-1920`, 1920, 1080);
  await page.setViewportSize({ width: 1280, height: 800 });
  await page.locator('#tree-btn').click();
  await sleep(400);
  await contrast(t + ' · shell, the tree drawer open', page);
  await shot(`hub-${t}-tree-drawer-1280`, 1280, 800);
  await shot(`hub-${t}-tree-drawer-1920`, 1920, 1080);
  await page.keyboard.press('Escape');
  await sleep(300);
}
await theme('light');
await page.setViewportSize({ width: 1280, height: 800 });

// --- 4. Top bar and tree on a lesson ---------------------------------------------------------------------------------------
log('Top bar and tree');
let lf = await open('lessons/11-memory-allocator.html', '#frg-status');
check('lesson 11 opens', !!lf);
await until(async () => (await page.locator('.t-item.here').count()) === 1, 5000);
check('top bar: "Part 1 · Chapter 3 / ..." and the title', (await text('#crumb-path')) === 'Part 1 · Chapter 3' && /memory allocator/i.test(await text('#title')), (await text('#crumb-path')) + ' / ' + (await text('#title')));
check('top bar: the lesson\'s state, "Passed before, failing now"', (await page.locator('#crumb-state svg').getAttribute('aria-label')) === 'Passed before, failing now');
const layout = await page.evaluate(() => ({ pinned: !!document.querySelector('.body.pinned'), tree: document.getElementById('tree').getBoundingClientRect().width, frame: document.getElementById('page').getBoundingClientRect().width }));
check('1280 px: the tree is pinned and the page keeps 1000 px (' + JSON.stringify(layout) + ')', layout.pinned && layout.tree === 272 && layout.frame >= 1000);
for (const k of ['p1c1', 'p1c2']) await page.locator('[data-open="' + k + '"]').click();   // chapters 1 and 2 open too
check('a click opens a chapter (aria-expanded true)', (await page.locator('[data-open="p1c2"]').getAttribute('aria-expanded')) === 'true');
const mark = (key) => page.locator('.t-item[data-url="' + item(key).url + '"] svg').getAttribute('class');
const p0 = progressNow();
const expectMark = (key) => { const s = ST.stateOf(item(key), p0); return 'st st-' + (s.state === 'green' ? 'done' : s.state === 'red' ? 'red' : s.failing.length ? 'fail' : 'none'); };
const marks = {};
for (const k of ['L01', 'L02', 'L05', 'L09', 'L11']) marks[k] = await mark(k).catch(() => 'not shown');
check('tree states by the course\'s rule: 01 done, 02 done (ticked), 05 done, 09 failing, 11 red', ['L01', 'L02', 'L05', 'L09', 'L11'].every((k) => marks[k] === expectMark(k)) &&
  marks.L01 === 'st st-done' && marks.L09 === 'st st-fail' && marks.L11 === 'st st-red', JSON.stringify(marks));
check('tree: Part 1 is open on the page\'s chapter, the page is marked "here"', (await page.locator('.t-item.here').getAttribute('data-url')) === item('L11').url &&
  (await page.locator('[data-open="p1c3"]').getAttribute('aria-expanded')) === 'true');
const sumWant = doneLessons() + ' of ' + lessons.length + ' done';
check('tree head: "' + sumWant + '"', (await text('#tree-sum')) === sumWant, await text('#tree-sum'));
// a result arriving while the tree is in sight (written as a script would), seen with a screen copy too
put('results/shader-03.json', rec('shader', 3, 'fail', 1, 3, ago(0), ago(2400)));
check('a new result shows in the tree within 5 s (03 turns red)', !!(await until(async () => (await mark('L03')) === 'st st-red', 7000)), await mark('L03'));
log('  ' + screenCopy('tree-result-arrived-screen-copy-1280').trim().replace(/\r?\n/g, ' | '));
fs.rmSync(path.join(PROGRESS, 'results', 'shader-03.json'));
// a click in the tree opens the page in the frame
await page.locator('.t-item[data-url="' + item('L02').url + '"]').click();
check('a click in the tree opens Lesson 02 in the frame; the top bar follows', !!(await until(async () => { const x = frameOf(); return x && x.url().includes(item('L02').url) && /Chapter 1/.test(await text('#crumb-path')); }, 8000)));
await page.locator('#tree-find').fill('allocator');
const hits = await page.locator('#tree-body .t-item').evaluateAll((a) => a.map((x) => x.getAttribute('data-url')));
check('find "allocator": only matching pages, 11 among them', hits.length > 0 && hits.includes(item('L11').url) && hits.length < 10, JSON.stringify(hits));
await page.locator('#tree-find').press('Escape');
check('Escape in the find field clears it; the tree is back', (await page.locator('#tree-find').inputValue()) === '' && (await page.locator('.t-part').count()) === Object.keys(SITE.parts).length);
await page.locator('#tree-btn').click();
check('the tree button hides the pinned tree; the page gets the room', !!(await until(async () => !(await page.locator('.body.pinned').count()) && (await page.evaluate(() => document.getElementById('page').getBoundingClientRect().width)) === 1280)));
await page.reload();
check('... still hidden after a reload', !!(await until(async () => (await page.locator('#page').count()) && !(await page.locator('.body.pinned').count()) && !(await page.locator('#tree').isVisible()), 6000)));
await page.locator('#tree-btn').click();
check('... and shown again', !!(await until(async () => (await page.locator('.body.pinned').count()) === 1)));
await page.setViewportSize({ width: 1180, height: 800 });
check('1180 px (the page would keep 908): a drawer, closed', !!(await until(async () => !(await page.locator('.body.pinned').count()) && !(await page.locator('#tree').isVisible()))));
await page.setViewportSize({ width: 1280, height: 800 });
lf = await open('lessons/11-memory-allocator.html', '#frg-status');
await until(async () => (await page.locator('.t-item.here').count()) === 1, 5000);
for (const t of ['light', 'dark']) {
  await theme(t);
  await page.setViewportSize({ width: 1280, height: 800 });
  await contrast(t + ' · shell, the tree pinned (Lesson 11)', page);
  await shot(`hub-${t}-tree-pinned-1280`, 1280, 800);
  await shot(`hub-${t}-tree-pinned-1920`, 1920, 1080);
}
// the theme changed with a real click on the page's own button: the screen copy shows the shell's tree dark, then light
await page.setViewportSize({ width: 1280, height: 800 });
await theme('light');
await lf.locator('#theme-toggle').click();
await until(async () => (await page.evaluate(() => document.documentElement.getAttribute('data-theme'))) === 'dark');
await sleep(800);
const probe = screenCopy('theme-dark-after-click-screen-copy', '140,420');
const probed = (/probe \S+ (#\w{6})/.exec(probe) || [])[1];
check('a real click on the page\'s theme button: the screen copy shows the tree dark (' + probed + ')', probed === '#0e0e0e', probe);
await lf.locator('#theme-toggle').click();
await sleep(800);
const probe2 = (/probe \S+ (#\w{6})/.exec(screenCopy('theme-light-after-click-screen-copy', '140,420')) || [])[1];
check('... and light again (' + probe2 + ')', probe2 === '#f6f4ee');

// --- 5. Run from Home: the lesson opens and its check starts in the panel -----------------------------------------------------
log('Run from Home');
home = await open('hub/home.html', '#fail-list [data-run]');
await home.locator('#fail-list [data-run="0"]').click();
check('Run on 11: Lesson 11 opens and "frg\\TestEngine.bat 11 upto" runs in the panel', !!(await until(async () => {
  const x = frameOf(); return x && x.url().includes('11-memory-allocator') && !(await page.locator('#stop-btn').isHidden()) && (await page.locator('#mode-chip').getAttribute('title')) === 'frg\\TestEngine.bat 11 upto';
}, 15000)), await page.locator('#mode-chip').getAttribute('title'));
await page.locator('#stop-btn').click();
check('... Stop ends it', !!(await until(async () => /^Stopped after/.test(await text('#result .r-title')), 30000)));

// --- 6. The shader file: written when chosen, kept after a forced kill -----------------------------------------------------------
log('Shader file choice');
lf = await open('lessons/02-what-is-a-shader.html', '.outcome-box');
await until(async () => (await page.locator('#shader-file').count()) === 1, 6000);
await page.locator('#shader-file').click();
const picked = spawnSync('powershell', ['-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', path.join(HERE, 'pick.ps1'), '-ProcessId', String(child.pid),
  '-File', path.join(COURSE, 'shaders', 'ok02.frag')], { encoding: 'utf8' });
log('  pick.ps1: ' + (picked.stdout || '').trim() + (picked.stderr ? ' ERR ' + picked.stderr.trim().slice(0, 300) : ''));
check('the chip shows the chosen file', !!(await until(async () => (await text('#shader-file')) === 'shaders/ok02.frag', 8000)), await text('#shader-file'));
const saved = (() => { try { return JSON.parse(fs.readFileSync(path.join(OUT, 'shader-files.json'), 'utf8')); } catch (e) { return null; } })();
check('... written at once beside the settings file (shader-files.json: {"02": "shaders/ok02.frag"})', saved && saved['02'] === 'shaders/ok02.frag', JSON.stringify(saved));
await browser.close().catch(() => {});
spawnSync('taskkill', ['/PID', String(child.pid), '/T', '/F']);   // a forced kill, right after the choice
await sleep(1500);
({ child, browser, page } = await start());
await page.setViewportSize({ width: 1280, height: 800 });
await page.evaluate(() => localStorage.removeItem('frg-hub-shader-02'));   // only the app's own file can keep it now
lf = await open('lessons/02-what-is-a-shader.html', '.outcome-box');
check('after a forced kill and a new start the chip still shows shaders/ok02.frag', !!(await until(async () => (await text('#shader-file')) === 'shaders/ok02.frag', 8000)),
  JSON.stringify({ chip: await text('#shader-file'), url: page.url(), frame: lf && lf.url(), panel: (await text('#panel')).slice(0, 160) }));

// --- 7. At 1280 x 800 both pictures and their captions are in sight when the check ends -------------------------------------------
log('Pictures at 1280 x 800');
await page.evaluate(() => { localStorage.removeItem('frg-hub-panel-h'); });
lf = await open('lessons/02-what-is-a-shader.html', '.outcome-box');
await until(async () => (await page.locator('[data-kind="shader"]').count()) === 1, 6000);
await page.locator('[data-kind="shader"]').click();
await until(async () => /running/.test(await page.locator('#result').getAttribute('class')), 15000, 100);
const shaderDone = await until(async () => (await page.locator('#stop-btn').isHidden()) && /^result (passed|failed|ended)$/.test(await page.locator('#result').getAttribute('class')), 5 * 60000, 500);
await until(async () => (await page.locator('#result .r-pics img').count()) === 2, 5000);
await sleep(500);
const seen = await page.evaluate(() => {
  const res = document.getElementById('result').getBoundingClientRect(), panel = document.getElementById('panel').getBoundingClientRect();
  return { panelH: Math.round(panel.height), caps: [...document.querySelectorAll('#result .r-pics figcaption')].map((c) => { const r = c.getBoundingClientRect(); return { t: c.textContent, top: Math.round(r.top), bottom: Math.round(r.bottom), inside: r.top >= res.top - 1 && r.bottom <= res.bottom + 1 }; }) };
});
check('shader 02 passes with shaders/ok02.frag', !!shaderDone && (await page.locator('#result .r-title.pass').count()) === 1, await text('#result .r-title'));
check('panel ' + seen.panelH + ' px: "Yours" and "The lesson\'s finished picture" are both in sight', seen.caps.length === 2 && seen.caps.every((c) => c.inside), JSON.stringify(seen));
await shot('hub-' + (await page.evaluate(() => document.documentElement.getAttribute('data-theme'))) + '-lesson-02-pictures-1280x800', 1280, 800);   // the theme it really is in
log('  ' + screenCopy('pictures-1280x800-screen-copy').trim().replace(/\r?\n/g, ' | '));

// --- 8. One page of each kind in the shell, light and dark, 1280 and 1920: no sideways scroll, the panel bar on one line --------------
log('One page of each kind');
const KINDS = [['engine', 'L11'], ['shader', 'L02'], ['app', 'L56'], ['testing', 'L52'], ['maths', 'M1'], ['review', 'R1.1'], ['start-here', 'START-HERE.html'], ['hub', 'HUB.html']];
for (const [kind, key] of KINDS) {
  const url = item(key) ? item(key).url : key;
  const f = await open(url, 'body');
  await sleep(800);
  for (const t of ['light', 'dark']) {
    await theme(t);
    for (const [w, h] of [[1280, 800], [1920, 1080]]) {
      await shot(`hub-${t}-page-${kind}-${w}`, w, h);
      const l = await layoutOk(f);
      check(`${kind} (${url}) ${t} ${w}: no sideways scroll, panel bar on one line, page ${l.frameWidth} px`, l.ok && l.frameWidth >= 1000, JSON.stringify(l));
    }
  }
  await theme('light');
  await page.setViewportSize({ width: 1280, height: 800 });
}

await browser.close().catch(() => {});
spawnSync('taskkill', ['/PID', String(child.pid), '/T', '/F']);
fs.writeFileSync(path.join(OUT, 'contrast-p4.txt'), report.join('\n\n') + '\n');
log('\n  contrast per surface: ' + path.join(OUT, 'contrast-p4.txt'));
log('  ' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
