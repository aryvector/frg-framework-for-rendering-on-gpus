// FRG Hub end to end, Projects and Export: on a scratch copy of the course with the reference answers laid over it (as
// e2e-kinds.mjs lays them) and a scratch progress folder in which every engine lesson has passed (TestEngine.bat run on
// that copy first). A project from each template, built and run offscreen (and one in a window), to-dos and notes, the
// home page's list, the export gate, the export itself (destination from the real folder picker), then the export built
// and run on its own with the course folder renamed away.
//
//   node e2e-projects.mjs --hub <frg-hub.exe> --course <scratch copy> --progress <scratch folder> --out <folder>
//
// Never point --course or --progress at your own course: this test makes projects in it and renames it for a while.
import { spawn, spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { chromium } from 'playwright-core';

const arg = (n) => { const i = process.argv.indexOf(n); return i > 0 ? process.argv[i + 1] : undefined; };
const HUB = arg('--hub'), COURSE = arg('--course'), PROGRESS = arg('--progress'), OUT = arg('--out');
if (!HUB || !COURSE || !PROGRESS || !OUT) {
  console.error('usage: node e2e-projects.mjs --hub <exe> --course <scratch copy> --progress <scratch folder> --out <folder>');
  process.exit(2);
}
if (/[\\/]course[\\/]?$/i.test(COURSE)) { console.error('  --course ends in "course": use a scratch copy under another name'); process.exit(2); }
const HERE = path.dirname(new URL(import.meta.url).pathname.replace(/^\/(?=[A-Za-z]:)/, ''));
const SHOTS = path.join(OUT, 'shots');
fs.mkdirSync(SHOTS, { recursive: true });
// A new folder each run: the folder dialog opens in the folder it last gave, and typing the folder it is already in
// leaves it open. The ones from runs before go.
for (const d of fs.existsSync(OUT) ? fs.readdirSync(OUT) : []) if (d.startsWith('export dest (b)')) fs.rmSync(path.join(OUT, d), { recursive: true, force: true });
const DEST = path.join(OUT, 'export dest (b) ' + Date.now());
fs.mkdirSync(DEST, { recursive: true });
fs.rmSync(path.join(COURSE, 'Projects'), { recursive: true, force: true });
const PORT = 9222, CDP = 'http://127.0.0.1:' + PORT;
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const LOG = path.join(OUT, 'e2e-projects-log.txt');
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
const readJson = (f) => { try { return JSON.parse(fs.readFileSync(f, 'utf8')); } catch (e) { return null; } };
const today = (() => { const d = new Date(), p = (n) => String(n).padStart(2, '0'); return d.getFullYear() + '-' + p(d.getMonth() + 1) + '-' + p(d.getDate()); })();
const cleanEnv = Object.fromEntries(Object.entries(process.env).filter(([k]) => k !== 'NoDefaultCurrentDirectoryInExePath'));

// --- before the app: every engine lesson passed (from the run on this copy), the course helper built ---------------------
const results = path.join(PROGRESS, 'results');
const engines = fs.existsSync(results) ? fs.readdirSync(results).filter((f) => /^engine-\d+\.json$/.test(f)) : [];
const passed = engines.filter((f) => (readJson(path.join(results, f)) || {}).status === 'pass');
log('Engine records in the scratch progress folder: ' + passed.length + ' of ' + engines.length + ' pass');
const helper = spawnSync('cmd.exe', ['/d', '/c', 'tools\\course\\frgcourse.bat help'], { cwd: COURSE, encoding: 'utf8', env: { ...cleanEnv, FRG_PROGRESS_DIR: PROGRESS } });
log('  course helper: exit ' + helper.status);

await until(async () => { try { await fetch(CDP + '/json/version'); return false; } catch (e) { return true; } }, 15000);
const env = Object.fromEntries(Object.entries(process.env).filter(([k]) => !/^path$/i.test(k)));
const child = spawn(HUB, ['--course', COURSE], { stdio: 'ignore', env: { ...env, WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS: '--remote-debugging-port=' + PORT,
  FRG_PROGRESS_DIR: PROGRESS, FRG_HUB_SETTINGS: path.join(OUT, 'settings-projects-run.json'),
  PATH: ['C:\\Windows\\System32'].concat(process.env.PATH.split(';').filter((d) => !/Microsoft VS Code/i.test(d))).join(';') } });
const browser = await until(() => chromium.connectOverCDP(CDP), 30000);
if (!browser) throw new Error('the app did not open its debugging port');
const page = await until(() => browser.contexts()[0].pages().find((p) => p.url().startsWith('http://frg.localhost/')), 15000);
await until(async () => (await page.evaluate(() => document.readyState === 'complete').catch(() => false)) &&
  page.frames().every((f) => f === page.mainFrame() || f.url().startsWith('http://frg.localhost/')), 15000);
await page.setViewportSize({ width: 1280, height: 800 });
await page.evaluate(() => { localStorage.setItem('frg-theme', 'light'); localStorage.removeItem('frg-hub-panel-h'); localStorage.removeItem('frg-hub-panel-open');
  localStorage.removeItem('frg-hub-app-window'); });
const frameOf = () => page.frames().find((f) => f.parentFrame() === page.mainFrame());
const text = (sel) => page.locator(sel).textContent();
const outText = () => page.locator('#console').textContent();
async function open(url, part, sel = 'h1') {
  await page.goto('http://frg.localhost/hub/shell.html#/' + url);
  await page.reload();
  return until(async () => { const x = frameOf(); return x && x.url().includes(part) && (await x.locator(sel).count()) ? x : null; }, 15000);
}
async function finish(ms) {
  await until(async () => /running/.test(await page.locator('#result').getAttribute('class')), 15000, 100);
  return until(async () => (await page.locator('#stop-btn').isHidden()) && /^result (passed|failed|ended)$/.test(await page.locator('#result').getAttribute('class')), ms, 500);
}
async function shot(name, theme) {
  if (theme) { await page.evaluate((t) => { localStorage.setItem('frg-theme', t); }, theme); await page.reload(); await sleep(1200); }
  await sleep(500);
  await page.screenshot({ path: path.join(SHOTS, name + '.png') });
}
async function pictures() {
  await until(async () => (await page.locator('#result .r-pics img').count()) > 0, 5000);
  return page.locator('#result .r-pics img').evaluateAll((imgs) => Promise.all(imgs.map((i) => i.decode().then(() => i.naturalWidth, () => 0))));
}
const save = async (name) => fs.writeFileSync(path.join(OUT, name + '-output.txt'), await outText());
const api = (u, body) => page.evaluate(async ([u, body]) => {
  const r = await fetch(u, body === undefined ? {} : { method: 'POST', body: JSON.stringify(body) });
  return { status: r.status, body: (await r.text()).slice(0, 4000) };
}, [u, body]);

try {
  // --- app 56a passed first: the "copy an app lesson's app" template offers only finished apps -------------------------------
  let f = await open('hub/projects.html', 'projects.html', '#make');
  check('Projects: the top bar\'s Projects button is on, the list says none yet, Make the project is there',
    await page.locator('#projects-btn.on').count() === 1 && /None yet/.test(await f.locator('#list').textContent()), await f.locator('#list').textContent());
  check('Projects is one of the hub\'s own pages: no Checks panel', await page.evaluate(() => document.body.classList.contains('own-page')));
  log('App 56a (to copy it later)');
  const started = await api('/hub/api/run', { kind: 'app', id: '56a' });
  check('POST /hub/api/run app 56a starts', started.status === 200, started.body);
  const runId = JSON.parse(started.body).run;
  check('app 56a finishes and passes', !!(await until(async () => {
    const r = await api('/hub/api/runs/' + runId + '?from=999999999'); const v = JSON.parse(r.body); return v.done && v.exit === 0;
  }, 30 * 60000, 1000)));
  f = await open('hub/projects.html', 'projects.html', '#make');
  await until(async () => (await f.locator('#app option').count()) > 0, 5000);
  check('the app template offers App 56a, now that it passed', (await f.locator('#app').textContent()).includes('App 56a') &&
    !(await f.locator('#app-card input').isDisabled()), await f.locator('#app').textContent());

  // --- names the page refuses before the app does -----------------------------------------------------------------------
  for (const [n, why] of [['CON', /device/], ['1abc', /starts with a letter/], ['a.b', /starts with a letter/], ['x'.repeat(41), null]]) {
    await f.locator('#name').fill(n);
    const help = await f.locator('#name-help').textContent();
    if (why) check('the name "' + n.slice(0, 12) + '" is refused as you type: ' + help, why.test(help) && (await f.locator('#name').getAttribute('aria-invalid')) === 'true', help);
    else check('the name field keeps 40 characters at most', (await f.locator('#name').inputValue()).length === 40);
  }
  const bad = await api('/hub/api/projects/new', { name: 'LPT1', template: 'window', date: today });
  check('the app refuses LPT1 itself too (400)', bad.status === 400, bad.status + ' ' + bad.body);

  // --- one project from each template, built and run offscreen ------------------------------------------------------------
  const made = [['Win1', 'window', 'Window'], ['Pic1', 'picture', 'Picture'], ['Copy56', 'app', 'Postcard']];
  for (const [name, tpl] of made) {
    f = await open('hub/projects.html', 'projects.html', '#make');
    await f.locator('#name').fill(name);
    await f.locator('.tpl-card:has(input[value="' + tpl + '"])').click();
    await f.locator('#make').click();
    f = await until(async () => { const x = frameOf(); return x && x.url().includes('project.html?name=' + name) && await x.locator('#open').isVisible() ? x : null; }, 15000);
    check(name + ': made from "' + tpl + '", its page opened', !!f);
    const pj = readJson(path.join(COURSE, 'Projects', name, 'project.json'));
    check(name + ': project.json (idea, made today), NOTES.md and Source\\main.cpp on disk', pj && pj.status === 'idea' && pj.created === today &&
      fs.existsSync(path.join(COURSE, 'Projects', name, 'NOTES.md')) && fs.existsSync(path.join(COURSE, 'Projects', name, 'Source', 'main.cpp')), JSON.stringify(pj));
    check(name + ': the crumbs say "Project ' + name + '", the panel shows "Build and run" and "In a window"',
      (await text('#title')) === 'Project ' + name && await page.locator('#kind-btns [data-kind="project"]').isVisible() &&
      await page.locator('#app-window').isVisible() && !(await page.evaluate(() => document.body.classList.contains('own-page'))), await text('#title'));
    await page.locator('#kind-btns [data-kind="project"]').click();
    check(name + ': Build and run finishes', !!(await finish(20 * 60000)));
    await save('project-' + name);
    check(name + ': "Project ' + name + ': built and ran", the three stages in the output', (await text('#result .r-title')) === 'Project ' + name + ': built and ran' &&
      /\[1\/3\] building the framework/.test(await outText()) && /Your project .* built and ran/.test(await outText()), await text('#result .r-title'));
    const pics = await pictures();
    check(name + ': its picture shows, alone (a project has no finished picture to compare)', pics.length === 1 && pics[0] > 0, JSON.stringify(pics));
  }
  check('a second project with the same name, in other letter case, is refused (409)',
    (await api('/hub/api/projects/new', { name: 'wIN1', template: 'window', date: today })).status === 409);
  await shot('project-light-1280');

  // --- in a window: the run lasts until the window is closed -----------------------------------------------------------------
  log('Win1 in a window');
  f = await open('hub/project.html?name=Win1', 'project.html', '#open:visible');
  await page.locator('#app-window').click();
  await page.locator('#kind-btns [data-kind="project"]').click();
  const exe = path.join(COURSE, 'Projects', 'Win1', 'Build', 'app.exe').toLowerCase();
  const closed = await until(() => {
    const r = spawnSync('powershell.exe', ['-NoProfile', '-Command', "$p = Get-Process app -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.ToLower() -eq '" +
      exe.replace(/'/g, "''") + "' -and $_.MainWindowHandle -ne 0 }; if ($p) { Start-Sleep 3; [void]$p[0].CloseMainWindow(); 'closed' }"], { encoding: 'utf8' });
    return /closed/.test(r.stdout);
  }, 10 * 60000, 1000);
  check('the window opened, and closing it ends the run', !!closed && !!(await finish(60000)));
  await save('project-Win1-window');
  check('in a window: "running the app in a window", built and ran', /running the app in a window/.test(await outText()) && (await text('#result .r-title')) === 'Project Win1: built and ran', await text('#result .r-title'));
  await page.locator('#app-window').click();

  // --- to-dos, status and notes on Pic1 --------------------------------------------------------------------------------------
  log('Pic1: status, to-dos, notes');
  f = await open('hub/project.html?name=Pic1', 'project.html', '#open:visible');
  for (const t of ['first', 'second', 'third']) { await f.locator('#todo-text').fill(t); await f.locator('#todo-add button').click(); }
  await f.locator('#todos li[data-i="1"] .todo-tick').click();
  await f.locator('#todos li[data-i="2"] [data-act="up"]').click();
  await f.locator('#todos li[data-i="0"] [data-act="del"]').click();
  await f.locator('#status [data-status="building"]').click();
  const want = [{ text: 'third', done: false }, { text: 'second', done: true }];
  const pj = await until(() => { const v = readJson(path.join(COURSE, 'Projects', 'Pic1', 'project.json')); return v && v.status === 'building' && JSON.stringify((v.todos || []).map((t) => ({ text: t.text, done: t.done }))) === JSON.stringify(want) ? v : null; }, 8000);
  check('add three, tick the second, move the third up, delete the first, status Building: project.json has it', !!pj,
    fs.readFileSync(path.join(COURSE, 'Projects', 'Pic1', 'project.json'), 'utf8'));
  check('the page counts "1 of 2 open"', (await f.locator('#todo-count').textContent()) === '1 of 2 open', await f.locator('#todo-count').textContent());
  const note = '# Pic1\n\nRings: try a spiral next.\nThe rings\' count is --rings.';
  await f.locator('#notes').fill(note);
  check('notes: "Saved" shows, NOTES.md holds the text', !!(await until(async () => (await f.locator('#saved').textContent()) === 'Saved' &&
    fs.readFileSync(path.join(COURSE, 'Projects', 'Pic1', 'NOTES.md'), 'utf8') === note, 8000)), fs.readFileSync(path.join(COURSE, 'Projects', 'Pic1', 'NOTES.md'), 'utf8'));
  await f.evaluate(() => {   // Open in VS Code: the requests are caught here, so VS Code is not started by the test
    window.__opened = [];
    const real = window.fetch;
    window.fetch = (u, o) => String(u).endsWith('/hub/api/open') ? (window.__opened.push(JSON.parse(o.body).path), Promise.resolve(new Response('{"ok":true}'))) : real(u, o);
  });
  await f.locator('#open').click();
  const opened = await until(() => f.evaluate(() => window.__opened.length >= 2 && window.__opened));
  check('Open in VS Code: the project folder, then its main.cpp', JSON.stringify(opened) === JSON.stringify(['Projects/Pic1', 'Projects/Pic1/Source/main.cpp']), JSON.stringify(opened));
  const realOpen = await api('/hub/api/open', { path: 'Projects/Pic1/../../../Windows/win.ini' });
  check('the open route still refuses a path out of the course', realOpen.status === 400 || realOpen.status === 404, realOpen.status);
  await shot('project-todos-light-1280');
  await shot('project-todos-dark-1280', 'dark');
  await page.evaluate(() => localStorage.setItem('frg-theme', 'light'));

  // --- Home lists them ---------------------------------------------------------------------------------------------------------
  f = await open('hub/home.html', 'home.html', '#proj-list li');
  await until(async () => (await f.locator('#proj-list li').count()) === 4, 5000);
  const home = await f.locator('#proj-list').textContent();
  check('Home: "Your projects" lists the three, Pic1 Building with 1 to-do open', /Copy56/.test(home) && /Win1/.test(home) && /Pic1.*1 to-do open.*Building/.test(home) &&
    (await f.locator('#proj-sum').textContent()) === '1 to-do open', home);
  await shot('home-light-1280');

  // --- export: the gate, then the export itself ---------------------------------------------------------------------------------
  log('Export');
  const hidden = path.join(results, 'engine-88.json'), aside = path.join(OUT, 'engine-88.json.aside');
  const had88 = fs.existsSync(hidden);
  if (had88) fs.renameSync(hidden, aside);
  f = await open('hub/export.html', 'export.html', '#go');
  await until(async () => /not passed yet/.test(await f.locator('#go').textContent()), 5000);
  check('with Lesson 88 not passed: the button says "Lesson 88 not passed yet" and is off; nothing to choose',
    (await f.locator('#go').textContent()).includes('Lesson 88 not passed yet') && await f.locator('#go').isDisabled() && await f.locator('#form').isHidden(), await f.locator('#go').textContent());
  const refused = await api('/hub/api/export', { apps: ['56a'], projects: [], zip: false, date: today });
  check('POST /hub/api/export is refused (409) while Lesson 88 has not passed', refused.status === 409 && /Lesson 88/.test(refused.body), refused.body);
  await shot('export-gate-light-1280');
  if (had88) fs.renameSync(aside, hidden);
  f = await open('hub/export.html', 'export.html', '#go');
  const ready = await until(async () => (await f.locator('#go').textContent()) === 'Export' && !(await f.locator('#form').isHidden()), 5000);
  check('every engine lesson passed: Export is on; lesson-56a and the three projects are offered', !!ready &&
    (await f.locator('#apps input').count()) === 1 && (await f.locator('#projects input').count()) === 3, await f.locator('#gate').textContent());
  check('Export is a page with the Checks panel', !(await page.evaluate(() => document.body.classList.contains('own-page'))) && (await text('#pctx')) === 'Export');
  await f.locator('#go').click();
  check('without a folder chosen: "Choose where the export goes first."', /Choose where the export goes first/.test(await f.locator('#job').textContent()));
  const picker = spawn('powershell.exe', ['-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', path.join(HERE, 'pick-folder.ps1'), '-ProcessId', String(child.pid),
    '-Folder', DEST, '-Title', 'Choose where the export goes'], { stdio: 'pipe' });
  let pickOut = ''; picker.stdout.on('data', (d) => { pickOut += d; }); picker.stderr.on('data', (d) => { pickOut += d; });
  const pickEnd = new Promise((r) => picker.on('exit', r));
  await sleep(1500);   // the script loads UI Automation first
  await f.locator('#browse').click();
  const got = await until(async () => (await f.locator('#dest').textContent()) === DEST, 40000);
  await Promise.race([pickEnd, sleep(5000)]);
  check('the folder picker gave the destination (' + pickOut.trim() + ')', !!got, await f.locator('#dest').textContent() + ' | ' + await f.locator('#job').textContent() + ' | ' + pickOut);
  await f.locator('#zip').check();
  await shot('export-ready-light-1280');
  await f.locator('#go').click();
  check('the export\'s check runs in the panel', !!(await until(async () => /The export/i.test(await text('#mode-chip')) || /running/.test(await page.locator('#result').getAttribute('class')), 20000)));
  const ended = await until(async () => /^job (ok|bad)$/.test(await f.locator('#job').getAttribute('class')), 40 * 60000, 1000);
  await save('export');
  const jobText = await f.locator('#job').textContent();
  const folder = path.join(DEST, 'FRG-export-' + today), zip = folder + '.zip';
  check('the export passed its check and is in the chosen folder, with its .zip', !!ended && /^job ok$/.test(await f.locator('#job').getAttribute('class')) &&
    fs.existsSync(path.join(folder, 'build.bat')) && fs.existsSync(zip), jobText + ' | ' + (await outText()).slice(-1500));
  check('the panel: "The export builds and runs", and the check\'s picture', (await text('#result .r-title')) === 'The export builds and runs' && (await pictures()).length === 1, await text('#result .r-title'));
  await shot('export-done-light-1280');
  const all = [];
  (function walk(d) { for (const e of fs.readdirSync(d, { withFileTypes: true })) { const x = path.join(d, e.name); if (e.isDirectory()) walk(x); else all.push(path.relative(folder, x).replace(/\\/g, '/')); } })(folder);
  check('the export holds FRG, third_party with the licences, the README, LICENSE, CMake files and four apps',
    ['README.md', 'LICENSE', 'CMakeLists.txt', 'build.bat', 'frg/CMakeLists.txt', 'frg/include/Frg.hpp', 'frg/src/Reference/refimpl.cpp', 'frg/cmake/FrgApp.cmake',
     'third_party/glm/LICENSE.txt', 'third_party/glfw/LICENSE.md', 'third_party/stb_image.h', 'apps/lesson-56a/CMakeLists.txt', 'apps/Win1/Source/main.cpp',
     'apps/Pic1/Source/Shaders/picture.comp', 'apps/Copy56/Source/main.cpp'].every((x) => all.includes(x)), all.length + ' files');
  check('and nothing of the course: no tests, doctest, lesson pages, progress, notes, build folders',
    !all.some((x) => /^frg\/tests\/|doctest|^lessons\/|progress\/|NOTES\.md$|project\.json$|^build\/|^install\//.test(x)), all.filter((x) => /tests|doctest|lessons|progress|NOTES|project\.json|^build\/|^install\//.test(x)).slice(0, 5));
  check('the projects\' own files stay in the course (nothing moved)', fs.existsSync(path.join(COURSE, 'Projects', 'Pic1', 'NOTES.md')));
} catch (e) {
  check('the test ran to the end', false, e.stack);
}
await browser.close().catch(() => {});
spawnSync('taskkill', ['/PID', String(child.pid), '/T', '/F']);

// --- the export on its own: a copy built and run with the course folder renamed away -----------------------------------------
const folder = path.join(DEST, 'FRG-export-' + today);
if (fs.existsSync(folder)) {
  log('The export on its own, the course folder renamed away');
  const alone = path.join(OUT, 'alone (x)'), copy = path.join(alone, 'FRG-export-' + today), away = COURSE + '-away';
  fs.rmSync(alone, { recursive: true, force: true });
  fs.cpSync(folder, copy, { recursive: true });
  fs.renameSync(COURSE, away);
  try {
    const b = spawnSync('cmd.exe', ['/d', '/c', 'build.bat check'], { cwd: copy, encoding: 'utf8', env: cleanEnv, maxBuffer: 64 << 20 });
    fs.writeFileSync(path.join(OUT, 'alone-build-output.txt'), b.stdout + b.stderr);
    check('build.bat check in a copy, without the course: exit 0 and PASS', b.status === 0 && /PASS: FRG built/.test(b.stdout), b.stdout.slice(-1500));
    const cache = fs.readFileSync(path.join(copy, 'build', 'CMakeCache.txt'), 'utf8');
    check('its CMake cache names no course folder', !cache.toLowerCase().includes(COURSE.toLowerCase()));
    const outDir = path.join(alone, 'run (out)');
    const exe = path.join(copy, 'build', 'apps', 'Copy56', 'Release', 'Copy56.exe');
    const r = spawnSync(exe, ['--frames', '3', '--output_folder', outDir, '--output_image', path.join(outDir, 'p.png')], { cwd: process.env.SystemRoot, encoding: 'utf8' });
    check('an example app (Copy56) runs offscreen from elsewhere: exit 0, its picture written', r.status === 0 && fs.existsSync(path.join(outDir, 'p.png')), r.status + ' ' + (r.stdout || '').slice(-400));
  } finally {
    fs.renameSync(away, COURSE);
  }
}
log('\n  ' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
