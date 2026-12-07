// FRG Hub end to end, Phase 1 (Phase 2's runs: e2e-checks.mjs): starts the real app on a scratch copy of the course and drives its window through
// WebView2's debugging port (playwright-core). Prints PASS or FAIL per check; screenshots go to <out>/shots.
//
//   node e2e.mjs --hub <frg-hub.exe> --course <scratch course copy> --progress <scratch progress folder> --out <folder>
//
// Never point --course or --progress at your own course: the test ticks lessons, saves a session and writes notes.
import { spawn, spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { chromium } from 'playwright-core';

const arg = (n) => { const i = process.argv.indexOf(n); return i > 0 ? process.argv[i + 1] : undefined; };
const HUB = arg('--hub'), COURSE = arg('--course'), PROGRESS = arg('--progress'), OUT = arg('--out');
if (!HUB || !COURSE || !PROGRESS || !OUT) {
  console.error('usage: node e2e.mjs --hub <exe> --course <scratch copy> --progress <scratch folder> --out <folder>');
  process.exit(2);
}
const SHOTS = path.join(OUT, 'shots');
fs.mkdirSync(SHOTS, { recursive: true });
fs.mkdirSync(PROGRESS, { recursive: true });
const PORT = 9222, CDP = 'http://127.0.0.1:' + PORT;
const LESSON = 'lessons/01-unique-handle.html';
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

let pass = 0, fail = 0;
function check(name, ok, detail) {
  if (ok) { pass++; console.log('  PASS  ' + name); }
  else { fail++; console.log('  FAIL  ' + name + (detail !== undefined ? ': ' + detail : '')); }
}
async function until(fn, ms = 8000) {
  const end = Date.now() + ms;
  for (;;) {
    try { const v = await fn(); if (v) return v; } catch (e) { /* not yet */ }
    if (Date.now() > end) return null;
    await sleep(150);
  }
}
const readText = (f) => { try { return fs.readFileSync(f, 'utf8'); } catch (e) { return null; } };

// --- the app ---------------------------------------------------------------------------------------------------------
async function portFree() { return until(async () => { try { await fetch(CDP + '/json/version'); return false; } catch (e) { return true; } }, 15000); }
async function startHub(args, settingsFile) {
  await portFree();
  const child = spawn(HUB, args, {
    stdio: 'ignore',
    env: { ...process.env, WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS: '--remote-debugging-port=' + PORT,
           FRG_PROGRESS_DIR: PROGRESS, FRG_HUB_SETTINGS: settingsFile },
  });
  const browser = await until(() => chromium.connectOverCDP(CDP), 30000);
  if (!browser) throw new Error('the app did not open its debugging port');
  const page = await until(() => browser.contexts()[0].pages().find((p) => p.url().startsWith('http://frg.localhost/')), 15000);
  // the app's first page fully loaded, frame included, so its own first load cannot land after the test's first goto
  await until(async () => (await page.evaluate(() => document.readyState === 'complete').catch(() => false)) &&
    page.frames().every((f) => f === page.mainFrame() || f.url().startsWith('http://frg.localhost/')), 15000);
  return { child, browser, page };
}
async function stopHub(h) {
  await h.browser.close().catch(() => {});
  spawnSync('taskkill', ['/PID', String(h.child.pid), '/T', '/F']);
}
function listening(pid) {
  const out = spawnSync('netstat', ['-ano']).stdout.toString();
  return out.split(/\r?\n/).filter((l) => /LISTENING/.test(l) && l.trim().split(/\s+/).pop() === String(pid));
}
async function shot(page, name, width, height) {
  await page.setViewportSize({ width, height });
  await sleep(500);
  await page.screenshot({ path: path.join(SHOTS, name + '.png') });
}
const frameOf = (page) => page.frames().find((f) => f.parentFrame() === page.mainFrame());
async function lessonFrame(page) {
  return until(async () => {
    const f = frameOf(page);
    if (!f || !f.url().includes('01-unique-handle')) return null;
    return (await f.locator('#frg-status').count()) ? f : null;
  }, 15000);
}

// === Run 1: --course <copy>; nothing may be saved ===================================================================
const S1 = path.join(OUT, 'settings-course-run.json');
fs.rmSync(S1, { force: true });
// what an earlier run of this test left in the scratch copy: its note would cover the paragraph it selects
fs.rmSync(path.join(COURSE, 'NOTEBOOK', 'annotations', 'lessons--01-unique-handle.json'), { force: true });
fs.rmSync(path.join(PROGRESS, 'manual', 'L01.json'), { force: true });
console.log('Run 1: --course on the scratch copy');
let h = await startHub(['--course', COURSE], S1);
let page = h.page;
await page.setViewportSize({ width: 1280, height: 800 });
await page.evaluate(() => { localStorage.setItem('frg-theme', 'light'); localStorage.removeItem('frg-hub-panel-h'); localStorage.removeItem('frg-hub-panel-open'); });
await page.goto('http://frg.localhost/hub/shell.html');

check('the window shows the shell at http://frg.localhost/hub/shell.html', page.url().startsWith('http://frg.localhost/hub/shell.html'), page.url());
const home = await until(() => { const f = frameOf(page); return f && f.url().endsWith('/hub/home.html') ? f : null; });
check('the shell shows home.html in its frame', !!home);
const sockets = listening(h.child.pid);
check('no listening socket of the app (netstat -ano, PID ' + h.child.pid + ')', sockets.length === 0, sockets.join(' | '));
fs.writeFileSync(path.join(OUT, 'netstat-run1.txt'), 'frg-hub.exe PID ' + h.child.pid + '\nLISTENING lines of that PID:\n' + sockets.join('\n') + '\n(end)\n');

// lesson 01, reached the way a learner does: Home -> The map -> lesson 01
await home.locator('a[href="/START-HERE.html"]').click();
const map = await until(() => { const f = frameOf(page); return f && f.url().endsWith('/START-HERE.html') ? f : null; });
check('Home: The map opens START-HERE.html in the frame', !!map);
await map.locator('a[href*="01-unique-handle"]').first().click();
let lf = await lessonFrame(page);
check('lesson 01 opens in the frame, with its status box', !!lf, frameOf(page) && frameOf(page).url());
check('the shell address keeps the page (#/' + LESSON + ')', decodeURI(new URL(page.url()).hash).startsWith('#/' + LESSON), page.url());
const crumb = await page.locator('#title').textContent();
check('the top bar shows the page title', /UniqueHandle/.test(crumb), crumb);

// the page's own bottom controls stay visible with the panel open
async function bottomControlsVisible() {
  const shell = await page.evaluate(() => {
    const f = document.getElementById('page').getBoundingClientRect(), p = document.getElementById('panel').getBoundingClientRect();
    return { frameBottom: f.bottom, panelTop: p.top, panelOpen: !document.getElementById('panel').classList.contains('closed') };
  });
  const inner = await lf.evaluate(() => ['#theme-toggle', '.frg-menu'].map((s) => {
    const e = document.querySelector(s); if (!e) return { s, ok: false };
    const r = e.getBoundingClientRect(), x = r.left + r.width / 2, y = r.top + r.height / 2;
    return { s, ok: r.bottom <= innerHeight && r.top >= 0 && document.elementFromPoint(x, y) === e, bottom: r.bottom, h: innerHeight };
  }));
  return { shell, inner, ok: shell.panelOpen && shell.frameBottom <= shell.panelTop + 1 && inner.every((i) => i.ok) };
}
for (const [w, hgt] of [[1280, 800], [1920, 1080]]) {
  await page.setViewportSize({ width: w, height: hgt });
  await sleep(400);
  const v = await bottomControlsVisible();
  check('panel open at ' + w + ' px: the page\'s theme button and tree button are visible, not covered', v.ok, JSON.stringify(v));
}
await shot(page, 'hub-light-lesson-01-1280', 1280, 800);
await shot(page, 'hub-light-lesson-01-1920', 1920, 1080);
await page.setViewportSize({ width: 1280, height: 800 });

// ticks: Mark complete, through POST /api/mark/L01
await lf.locator('#frg-status [data-mark]').click();
const marked = await until(() => readText(path.join(PROGRESS, 'manual', 'L01.json')));
check('Mark complete writes progress/manual/L01.json', !!marked && marked.includes('"done":true'), marked);
const green = await until(async () => /\bgreen\b|\bdone\b|\bmarked\b/.test(await lf.locator('#frg-status').getAttribute('class')) || (await lf.locator('#frg-status [data-unmark]').count()) > 0);
check('the status box shows the lesson ticked', !!green, await lf.locator('#frg-status').getAttribute('class'));
await lf.locator('#frg-status [data-unmark]').click();
const unmarked = await until(() => !fs.existsSync(path.join(PROGRESS, 'manual', 'L01.json')));
check('Unmark removes it again', !!unmarked);

// the page's own Ctrl+K tree
await lf.locator('main h1').click();
await page.keyboard.press('Control+K');
const drawer = await until(async () => (await lf.locator('.frg-drawer.open').count()) > 0);
check('Ctrl+K in the page opens the page\'s own tree', !!drawer);
await shot(page, 'hub-light-lesson-01-ctrl-k-1280', 1280, 800);
await page.keyboard.press('Escape');
check('Escape closes it', !!(await until(async () => (await lf.locator('.frg-drawer.open').count()) === 0)));
check('the shell\'s tree drawer stayed closed (Ctrl+K belongs to the page)', !(await page.locator('#tree.open').count()));

// theme: the page's own button; the shell follows
await lf.locator('#theme-toggle').click();
const dark = await until(async () => (await page.evaluate(() => document.documentElement.getAttribute('data-theme'))) === 'dark');
check('the page\'s theme button turns the page dark and the shell follows', !!dark && (await lf.evaluate(() => document.documentElement.getAttribute('data-theme'))) === 'dark');
const panelBg = await page.evaluate(() => getComputedStyle(document.getElementById('panel')).backgroundColor);
check('the shell repaints in its dark colours, direction 4 (panel ' + panelBg + ')', panelBg === 'rgb(14, 14, 14)', panelBg);
await shot(page, 'hub-dark-lesson-01-1280', 1280, 800);
await shot(page, 'hub-dark-lesson-01-1920', 1920, 1080);
await page.setViewportSize({ width: 1280, height: 800 });

// session: scroll to a section; Home -> Continue comes back to it
await lf.evaluate(() => document.getElementById('sec-part-2-where-the-code-goes').scrollIntoView());
await lf.evaluate(() => window.scrollBy(0, 1));
const session = await until(() => { const t = readText(path.join(PROGRESS, 'session.json')); return t && t.includes('sec-part-2') ? t : null; });
check('scrolling saves progress/session.json with the page, section and theme', !!session && session.includes('"page":"' + LESSON + '"') && session.includes('"theme":"dark"'), session);
await page.locator('#home-btn').click();
const home2 = await until(() => { const f = frameOf(page); return f && f.url().endsWith('/hub/home.html') ? f : null; });
check('Home shows home.html and hides the Checks panel', !!home2 && !(await page.locator('#panel').isVisible()));
await shot(page, 'hub-dark-home-1280', 1280, 800);
await home2.locator('a[href="/assets/resume.html"]').click();
const resumed = await until(() => { const f = frameOf(page); return f && f.url().endsWith(LESSON + '#sec-part-2-where-the-code-goes') ? f : null; }, 10000);
check('Continue brings the page and section back (session resume)', !!resumed, frameOf(page) && frameOf(page).url());

// notes: select a paragraph, Ask, Save; the file appears; the mark comes back after a reload
lf = await lessonFrame(page);
const para = lf.locator('main p').nth(3);
await para.scrollIntoViewIfNeeded();
await para.click({ clickCount: 3 });
const askBtn = await until(async () => (await lf.locator('.frg-note-ask button').count()) > 0);
check('selecting a paragraph shows the page\'s Ask button', !!askBtn);
if (askBtn) {
  await lf.locator('.frg-note-ask button').click();
  await lf.locator('.frg-note-pop textarea').first().fill('Why is the handle moved and not copied? (hub test)');
  await lf.locator('.frg-note-save').click();
  const noteFile = path.join(COURSE, 'NOTEBOOK', 'annotations', 'lessons--01-unique-handle.json');
  const note = await until(() => { const t = readText(noteFile); return t && t.includes('(hub test)') ? t : null; });
  check('Save writes NOTEBOOK/annotations/lessons--01-unique-handle.json in the course copy', !!note);
  await lf.evaluate(() => location.reload());
  lf = await lessonFrame(page);
  const restored = lf && await until(async () => (await lf.locator('mark.frg-note').count()) > 0);
  check('after a reload the note is marked on the page again (GET /api/notes)', !!restored);
}

// Checks panel: collapse, open, resize; height kept after a reload; the reload keeps the page
await page.evaluate(() => window.FRGHubTheme.set('light'));
await sleep(300);
const hOpen = await page.locator('#panel').evaluate((e) => e.getBoundingClientRect().height);
await page.locator('#panel-btn').click();
await sleep(400);
const hClosed = await page.locator('#panel').evaluate((e) => e.getBoundingClientRect().height);
check('the panel collapses to its bar (' + hOpen + ' -> ' + hClosed + ' px)', hClosed < 50 && hOpen > 200);
await shot(page, 'hub-light-lesson-01-panel-closed-1280', 1280, 800);
await page.locator('#panel-btn').click();
await sleep(400);
const box = await page.locator('#resize').boundingBox();
await page.mouse.move(box.x + box.width / 2, box.y + box.height / 2);
await page.mouse.down();
await page.mouse.move(box.x + box.width / 2, box.y - 120, { steps: 8 });
await page.mouse.up();
await sleep(300);
const hDragged = await page.locator('#panel').evaluate((e) => Math.round(e.getBoundingClientRect().height));
check('dragging the panel edge up makes it taller (' + hOpen + ' -> ' + hDragged + ' px)', Math.abs(hDragged - (hOpen + 120)) <= 4, hDragged);
await page.reload();
lf = await lessonFrame(page);
await sleep(500);
const hReload = await page.locator('#panel').evaluate((e) => Math.round(e.getBoundingClientRect().height));
check('after a reload the panel keeps its height (localStorage)', Math.abs(hReload - hDragged) <= 1, hReload);
check('after a reload the frame shows the same page (the URL hash)', !!lf && lf.url().includes(LESSON), lf && lf.url());

// links: vscode:// goes to /hub/api/open, which opens only files inside the course; a plain http:// link to another site never loads in the window
async function clickLink(href) {
  await lf.evaluate((u) => { const a = document.createElement('a'); a.href = u; a.id = 'hub-test-link'; a.textContent = 'test'; document.querySelector('main').prepend(a); }, href);
  await lf.locator('#hub-test-link').click();
  const t = await until(async () => { const s = await page.locator('#toast.on').textContent().catch(() => ''); return s || null; }, 4000);
  await lf.evaluate(() => document.getElementById('hub-test-link').remove());
  return t;
}
let t = await clickLink('vscode://file/C:/Windows/win.ini:3');
check('a vscode:// link to a file outside the course is refused and says so (POST /hub/api/open is 400)', /not inside the course/.test(t || ''), t);
await sleep(300);
t = await clickLink('http://example.com/');
check('an http:// link to another site does not open and says so', /does not open/.test(t || '') && lf.url().includes(LESSON), t);
const api = await page.evaluate(async () => {
  const p = (u, b) => fetch(u, { method: 'POST', body: JSON.stringify(b) }).then((r) => r.status);
  return { http: await p('/hub/api/open-url', { url: 'http://example.com/' }), file: await p('/hub/api/open-url', { url: 'file:///C:/Windows/win.ini' }),
           course: await p('/hub/api/course', { path: 'C:\\' }) };
});
check('open-url refuses http:// and file:// (400)', api.http === 400 && api.file === 400, JSON.stringify(api));
await page.evaluate(() => { location.href = 'https://example.com/'; }).catch(() => {});
await sleep(1500);
check('the window refuses a top-level address that is not frg.localhost (on_navigation)', page.url().startsWith('http://frg.localhost/'), page.url());

// settings: shown in the frame; --course means nothing is saved
await page.locator('#settings-btn').click();
const sf = await until(() => { const f = frameOf(page); return f && f.url().endsWith('/hub/settings.html') ? f : null; });
await until(async () => (await sf.locator('#course').textContent()).length > 0);
check('Settings: Change is turned off and says nothing is saved (--course)', await sf.locator('#change').isDisabled() && /Nothing is saved/.test(await sf.locator('#course-msg').textContent()));
const codeRow = await until(async () => { const s = await sf.locator('#code').textContent(); return s || null; });
check('Settings: "Open files with" says whether VS Code is found (' + codeRow + ')', /VS Code is (found|not found)/.test(codeRow || ''), codeRow);
const saveTry = await page.evaluate(async (c) => (await fetch('/hub/api/course', { method: 'POST', body: JSON.stringify({ path: c }) })).status, COURSE);
check('POST /hub/api/course with --course answers 409 (nothing saved)', saveTry === 409, saveTry);
await shot(page, 'hub-light-settings-1280', 1280, 800);
await sf.locator('[data-theme-value="dark"]').click();
check('Settings: Dark turns the shell dark', !!(await until(async () => (await page.evaluate(() => document.documentElement.getAttribute('data-theme'))) === 'dark')));
await shot(page, 'hub-dark-settings-1280', 1280, 800);
await sf.locator('[data-theme-value="light"]').click();

// an iframe sent to another site directly is blocked by the shell's frame-src 'self'
const fr = frameOf(page);
await fr.evaluate(() => { location.href = 'https://example.com/'; }).catch(() => {});
await sleep(1500);
const frUrl = frameOf(page) ? frameOf(page).url() : '';
check('the frame cannot load another site (Content-Security-Policy frame-src \'self\')', !frUrl.startsWith('https://example.com'), frUrl);

await stopHub(h);
check('Run 1 with --course created no settings file', !fs.existsSync(S1));

// === Run 2: first launch, no settings file ==========================================================================
console.log('Run 2: first launch');
const S2 = path.join(OUT, 'settings-first-launch.json');
fs.rmSync(S2, { force: true });
h = await startHub([], S2);
page = h.page;
await page.setViewportSize({ width: 1280, height: 800 });
await page.evaluate(() => localStorage.setItem('frg-theme', 'light'));
await page.reload();
check('first launch shows welcome.html', page.url().endsWith('/hub/welcome.html'), page.url());
const before = await page.evaluate(async () => (await fetch('/api/progress')).status);
check('before a folder is set, /api/progress does not answer (404)', before === 404, before);
const input = page.locator('#course-path');
await input.fill(PROGRESS);
const refused = await until(async () => /no START-HERE/.test(await page.locator('#check').textContent()));
check('a folder without START-HERE.html is refused', !!refused && await page.locator('#continue').isDisabled(), await page.locator('#check').textContent());
await shot(page, 'hub-light-first-launch-refused-1280', 1280, 800);
await input.fill(COURSE);
const ok = await until(async () => /Found START-HERE/.test(await page.locator('#check').textContent()));
check('the course copy is accepted', !!ok && !(await page.locator('#continue').isDisabled()));
await shot(page, 'hub-light-first-launch-1280', 1280, 800);
await page.evaluate(() => localStorage.setItem('frg-theme', 'dark'));
await page.reload();
await input.fill(COURSE);
await until(async () => /Found START-HERE/.test(await page.locator('#check').textContent()));
await shot(page, 'hub-dark-first-launch-1280', 1280, 800);
await page.locator('#continue').click();
const toShell = await until(() => page.url().includes('/hub/shell.html'));
check('Continue saves the folder and opens the shell', !!toShell, page.url());
const saved = readText(S2);
check('the settings file holds the course folder', !!saved && JSON.parse(saved).course === COURSE, saved);
await page.evaluate(() => localStorage.setItem('frg-theme', 'light'));
await stopHub(h);

// === Run 3: --course with a settings file present: it stays byte for byte the same ===================================
console.log('Run 3: --course leaves the settings file as it was');
const bytesBefore = fs.readFileSync(S2);
const mtimeBefore = fs.statSync(S2).mtimeMs;
h = await startHub(['--course', COURSE], S2);
page = h.page;
await page.evaluate(async (c) => fetch('/hub/api/course', { method: 'POST', body: JSON.stringify({ path: c }) }), COURSE);
await stopHub(h);
check('--course saved nothing: the settings file is unchanged', fs.readFileSync(S2).equals(bytesBefore) && fs.statSync(S2).mtimeMs === mtimeBefore);

console.log('\n  ' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
