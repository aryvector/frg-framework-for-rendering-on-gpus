// FRG Hub's look in direction 4, in the real window (WebView2 over its debugging port), on a scratch copy of the course.
//   node look.mjs --hub <frg-hub.exe> --course <scratch copy> --progress <scratch folder> --out <folder>
// Run 1 (--course): Lesson 11 with a failed run in the panel (the fresh copy: nothing written yet, "Only Lesson 11"),
//   Home, Settings; light and dark; 1280 x 800 and 1920 x 1080. The contrast of every text on every hub surface (the
//   shell, its menu and tree drawer, Home, Settings): AA is 4.5, large text 3. The window's title bar (its icon).
// Run 2 (no course folder): the first-launch page, the same.
// Course pages inside the frame are the course's own and are not measured here.
import { spawn, spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { chromium } from 'playwright-core';

const arg = (n) => { const i = process.argv.indexOf(n); return i > 0 ? process.argv[i + 1] : undefined; };
const HUB = arg('--hub'), COURSE = arg('--course'), PROGRESS = arg('--progress'), OUT = arg('--out');
if (!HUB || !COURSE || !PROGRESS || !OUT) {
  console.error('usage: node look.mjs --hub <exe> --course <scratch copy> --progress <scratch folder> --out <folder>');
  process.exit(2);
}
const HERE = path.dirname(fileURLToPath(import.meta.url));
const SHOTS = path.join(OUT, 'shots');
fs.mkdirSync(SHOTS, { recursive: true });
fs.rmSync(PROGRESS, { recursive: true, force: true });
fs.mkdirSync(PROGRESS, { recursive: true });
const PORT = 9222, CDP = 'http://127.0.0.1:' + PORT;
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const LOG = path.join(OUT, 'look-log.txt');
fs.writeFileSync(LOG, '');
const log = (s) => { console.log(s); fs.appendFileSync(LOG, s + '\n'); };
let pass = 0, fail = 0;
function check(name, ok, detail) {
  if (ok) { pass++; log('  PASS  ' + name); } else { fail++; log('  FAIL  ' + name + (detail !== undefined ? ': ' + detail : '')); }
}
async function until(fn, ms = 8000, every = 150) {
  const end = Date.now() + ms;
  for (;;) {
    try { const v = await fn(); if (v) return v; } catch (e) { /* not yet */ }
    if (Date.now() > end) return null;
    await sleep(every);
  }
}

// Every text run's colour against the first background under it that is mostly opaque. Inputs: their value and their
// placeholder. Returns the pairs seen (colour, background, ratio, large, a sample) and how many runs were measured.
function measure() {
  const rgb = (c) => { const m = c.match(/[\d.]+/g).map(Number); return c.startsWith('color(') ? m.slice(0, 3).map((v) => v * 255).concat(m.slice(3)) : m; };
  const lum = (c) => { const m = rgb(c); const f = (v) => (v /= 255) <= 0.03928 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4;
    return 0.2126 * f(m[0]) + 0.7152 * f(m[1]) + 0.0722 * f(m[2]); };
  const alpha = (c) => { const m = rgb(c); return m.length > 3 ? +m[3] : 1; };
  const bgOf = (el) => { for (let e = el; e; e = e.parentElement) { const b = getComputedStyle(e).backgroundColor; if (alpha(b) > 0.5) return b; } return 'rgb(255, 255, 255)'; };
  const ratio = (a, b) => { const x = lum(a), y = lum(b); return (Math.max(x, y) + 0.05) / (Math.min(x, y) + 0.05); };
  const pairs = {}; let runs = 0;
  const add = (el, color, s, text) => {
    const bg = bgOf(el), r = ratio(color, bg);
    const large = parseFloat(s.fontSize) >= 24 || (parseFloat(s.fontSize) >= 18.66 && +s.fontWeight >= 700);
    const k = color + ' on ' + bg + (large ? ' (large)' : '');
    runs++;
    if (!pairs[k]) pairs[k] = { color, bg, ratio: +r.toFixed(2), large, need: large ? 3 : 4.5, n: 0, sample: text.replace(/[A-Za-z]:\\Users\\[^\\]+/g, 'C:\\Users\\...').slice(0, 40), where: el.tagName.toLowerCase() + (typeof el.className === 'string' && el.className ? '.' + el.className.trim().split(/\s+/).join('.') : '') };
    pairs[k].n++;
  };
  for (const el of document.body.querySelectorAll('*')) {
    if (el.closest('svg, iframe, img, .r-pics img')) continue;
    const s = getComputedStyle(el);
    if (s.visibility === 'hidden' || +s.opacity === 0 || !el.getClientRects().length) continue;
    if (el.closest('[hidden]') || el.closest(':disabled')) continue;   // disabled controls are exempt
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

const report = [];   // one block per surface and theme
async function contrast(where, target) {
  const m = await target.evaluate(measure);
  const bad = m.pairs.filter((p) => p.ratio < p.need);
  const min = Math.min(...m.pairs.map((p) => p.ratio));
  report.push(where + ': ' + m.runs + ' text runs, ' + m.pairs.length + ' colour pairs, lowest ' + min.toFixed(2) + ', ' + bad.length + ' below AA\n' +
    m.pairs.sort((a, b) => a.ratio - b.ratio).map((p) => '    ' + p.ratio.toFixed(2).padStart(5) + (p.ratio < p.need ? ' FAIL' : '  ok ') + '  ' + p.color + ' on ' + p.bg +
      (p.large ? ' (large)' : '') + '  x' + p.n + '  ' + p.where + ' "' + p.sample + '"').join('\n'));
  check(where + ': every text at AA (' + m.runs + ' runs, lowest ' + min.toFixed(2) + ')', bad.length === 0 && m.runs > 0,
    bad.map((p) => p.ratio + ' ' + p.where + ' "' + p.sample + '"').join('; '));
}

async function start(args, settings) {
  await until(async () => { try { await fetch(CDP + '/json/version'); return false; } catch (e) { return true; } }, 15000);
  const env = Object.fromEntries(Object.entries(process.env).filter(([k]) => !/^path$/i.test(k)));
  const child = spawn(HUB, args, { stdio: 'ignore', env: { ...env, WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS: '--remote-debugging-port=' + PORT,
    FRG_PROGRESS_DIR: PROGRESS, FRG_HUB_SETTINGS: settings,
    PATH: ['C:\\Windows\\System32'].concat(process.env.PATH.split(';').filter((d) => !/Microsoft VS Code/i.test(d))).join(';') } });
  const browser = await until(() => chromium.connectOverCDP(CDP), 30000);
  if (!browser) throw new Error('the app did not open its debugging port');
  const page = await until(() => browser.contexts()[0].pages().find((p) => p.url().startsWith('http://frg.localhost/')), 15000);
  // the app's first page fully loaded, frame included, so its own first load cannot land after the test's first goto
  await until(async () => (await page.evaluate(() => document.readyState === 'complete').catch(() => false)) &&
    page.frames().every((f) => f === page.mainFrame() || f.url().startsWith('http://frg.localhost/')), 15000);
  return { child, browser, page };
}
async function shot(page, name, w, h) {
  await page.setViewportSize({ width: w, height: h });
  await sleep(600);
  await page.screenshot({ path: path.join(SHOTS, name + '.png') });
}
const themeOf = (page) => page.evaluate(() => document.documentElement.getAttribute('data-theme'));

// --- Run 1 --------------------------------------------------------------------------------------------------------
log('Run 1: --course on the scratch copy');
let { child, browser, page } = await start(['--course', COURSE], path.join(OUT, 'settings-look-run1.json'));
await page.setViewportSize({ width: 1280, height: 800 });
await page.evaluate(() => { localStorage.setItem('frg-theme', 'light'); localStorage.removeItem('frg-hub-panel-h'); localStorage.removeItem('frg-hub-panel-open'); });
await page.goto('http://frg.localhost/hub/shell.html#/lessons/11-memory-allocator.html');
await page.reload();
const frameOf = () => page.frames().find((f) => f.parentFrame() === page.mainFrame());
let lf = await until(async () => { const f = frameOf(); return f && f.url().includes('11-memory') && (await f.locator('#frg-status').count()) ? f : null; }, 15000);
check('lesson 11 opens in the frame', !!lf);
check('Lesson 11\'s warm-up button is "Run fixit 09a" (from the page\'s markup)', !!(await until(async () => /Run fixit 09a/.test(await page.locator('#fixit-btns').textContent()))));
check('the Checks bar has Run tests, Open in VS Code and the … button',
  await page.locator('#run-btn').isVisible() && !!(await until(() => page.locator('#open-btn').isVisible())) && await page.locator('#more-btn').isVisible());
await page.locator('#mode-btn').click();
await page.locator('#mode-menu [data-mode="one"]').click();
await page.locator('#run-btn').click();
await until(async () => /running/.test(await page.locator('#result').getAttribute('class')), 10000, 100);
const done = await until(async () => (await page.locator('#stop-btn').isHidden()) && /^result (passed|failed|ended)$/.test(await page.locator('#result').getAttribute('class')), 15 * 60000, 500);
check('the run of Lesson 11 on the fresh copy ends red ("Lesson 11: 0 of N pass")', !!done && /^Lesson 11: \d+ of \d+ pass$/.test(await page.locator('#result .r-title').textContent()) &&
  (await page.locator('#result .r-title.fail').count()) === 1, await page.locator('#result').textContent());

for (const t of ['light', 'dark']) {
  if ((await themeOf(page)) !== t) {
    await lf.locator('#theme-toggle').click();
    await until(async () => (await themeOf(page)) === t);
  }
  await sleep(400);
  check(t + ': the shell follows the page (' + t + ')', (await themeOf(page)) === t);
  await page.setViewportSize({ width: 1280, height: 800 });
  await sleep(400);
  await contrast(t + ' · shell, Lesson 11 failed', page);
  await page.locator('#mode-btn').click();
  await sleep(300);   // the menu's open animation: measure it at rest
  await contrast(t + ' · shell, the run menu open', page);
  await page.keyboard.press('Escape');
  await page.locator('#open-btn').click();
  await contrast(t + ' · shell, the Open in VS Code menu open', page);
  await page.keyboard.press('Escape');
  // Phase 4: at 1280 the page keeps 1000 px beside the tree, so it is pinned; narrower, it is a drawer
  check(t + ': at 1280 the course tree is pinned beside the page', (await page.locator('.body.pinned #tree').isVisible()));
  await contrast(t + ' · shell, the tree pinned', page);
  await page.setViewportSize({ width: 1180, height: 800 });
  await sleep(400);
  await page.locator('#tree-btn').click();
  await sleep(400);
  await contrast(t + ' · shell, the tree drawer open (1180 px)', page);
  await page.locator('#tree-close').click();
  await page.setViewportSize({ width: 1280, height: 800 });
  await sleep(400);
  await shot(page, `hub-${t}-lesson-11-failed-1280`, 1280, 800);
  await shot(page, `hub-${t}-lesson-11-failed-1920`, 1920, 1080);
}
// A project with a to-do of each kind and a note, for the project pages below (made in the scratch copy's Projects\)
await page.evaluate(async () => {
  const post = (u, b) => fetch(u, { method: 'POST', body: JSON.stringify(b) });
  await post('/hub/api/projects/new', { name: 'LookProject', template: 'window', date: '2026-12-19' });
  await post('/hub/api/projects/LookProject/state', { status: 'building', todos: [{ text: 'Open', done: false }, { text: 'Done one', done: true }] });
  await post('/hub/api/projects/LookProject/notes', { text: '# LookProject\n\nA note.' });
});
// Home, Settings and Projects from the top bar, a project's page and Export (the gate shut) by address; the theme set
// from the shell (the pages follow localStorage)
for (const [btn, name, file] of [['#home-btn', 'home', 'home.html'], ['#settings-btn', 'settings', 'settings.html'], ['#projects-btn', 'projects', 'projects.html'],
  ['hub/project.html?name=LookProject', 'project', 'project.html?name=LookProject'], ['hub/export.html', 'export', 'export.html']]) {
  if (btn.startsWith('#')) await page.locator(btn).click(); else await frameOf().evaluate((u) => { location.href = '/' + u; }, btn);
  const f = await until(async () => { const x = frameOf(); return x && x.url().endsWith('/hub/' + file) && (await x.locator('.p-title').count()) ? x : null; }, 10000);
  await sleep(800);   // the page's own data (projects, the export's gate)
  check(name + ' opens in the frame', !!f);
  for (const t of ['light', 'dark']) {
    await page.evaluate((th) => window.FRGHubTheme.set(th), t);
    await until(async () => (await f.evaluate(() => document.documentElement.getAttribute('data-theme'))) === t);
    await page.setViewportSize({ width: 1280, height: 800 });
    await sleep(500);
    await contrast(t + ' · ' + name, f);
    await contrast(t + ' · shell around ' + name, page);
    await shot(page, `hub-${t}-${name}-1280`, 1280, 800);
    await shot(page, `hub-${t}-${name}-1920`, 1920, 1080);
  }
}
await page.evaluate(() => window.FRGHubTheme.set('light'));
await page.setViewportSize({ width: 1280, height: 800 });

// The window's title bar with its icon: the screen under the window, captured by Windows (WebView2 cannot see it).
const ps = spawnSync('powershell', ['-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', path.join(HERE, 'window-shot.ps1'),
  '-ProcessId', String(child.pid), '-Out', path.join(SHOTS, 'hub-window-titlebar.png'), '-Exe', HUB, '-IconOut', path.join(SHOTS, 'hub-exe-icon.png')], { encoding: 'utf8' });
log('  window-shot: ' + (ps.stdout || '').trim().replace(/\r?\n/g, ' | ') + (ps.stderr ? ' ERR ' + ps.stderr.trim().slice(0, 300) : ''));
check('the title bar was captured', fs.existsSync(path.join(SHOTS, 'hub-window-titlebar.png')));
await browser.close().catch(() => {});
spawnSync('taskkill', ['/PID', String(child.pid), '/T', '/F']);

// --- Run 2: first launch --------------------------------------------------------------------------------------------
log('Run 2: no course folder: the first-launch page');
({ child, browser, page } = await start([], path.join(OUT, 'settings-look-run2-none.json')));
await until(async () => page.url().endsWith('/hub/welcome.html'), 10000);
check('first launch shows welcome.html', page.url().endsWith('/hub/welcome.html'), page.url());
for (const t of ['light', 'dark']) {
  await page.evaluate((th) => { localStorage.setItem('frg-theme', th); }, t);
  await page.reload();
  await until(async () => (await themeOf(page)) === t);
  await page.setViewportSize({ width: 1280, height: 800 });
  await page.locator('#course-path').fill('');   // the suggested folder holds this machine's user name: not in the shots
  await sleep(500);
  await contrast(t + ' · first launch (empty field: the placeholder)', page);
  await shot(page, `hub-${t}-welcome-1280`, 1280, 800);
  await shot(page, `hub-${t}-welcome-1920`, 1920, 1080);
  await page.locator('#course-path').fill('C:\\no-such-folder');
  await until(async () => (await page.locator('#check').textContent()).length > 0, 5000);
  await contrast(t + ' · first launch (a folder typed, refused)', page);
}
await page.evaluate(() => localStorage.setItem('frg-theme', 'light'));
await browser.close().catch(() => {});
spawnSync('taskkill', ['/PID', String(child.pid), '/T', '/F']);

fs.writeFileSync(path.join(OUT, 'contrast.txt'), report.join('\n\n') + '\n');
log('\n  contrast per surface: ' + path.join(OUT, 'contrast.txt'));
log('  ' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
