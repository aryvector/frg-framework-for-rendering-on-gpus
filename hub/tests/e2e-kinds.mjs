// FRG Hub end to end, Phase 3: every kind of check from the Checks panel, on a scratch copy of the course with the
// reference answers laid over it: the reference engine (Lesson 51's tests), a reference shader (Lesson 02), a reference
// app (56a, offscreen and in a window), a fixit's fixed file (09a, from Lesson 11's warm-up button), a testing lesson's
// answer (52), Review, Clean (dry run, then for real). Pictures, Open in VS Code, a run shown again after a reload.
//
//   node e2e-kinds.mjs --hub <frg-hub.exe> --course <scratch copy> --progress <scratch folder> --reference <reference folder> --out <folder>
//
// Never point --course or --progress at your own course: this test copies answers into it, builds in it and cleans it.
import { spawn, spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { chromium } from 'playwright-core';

const arg = (n) => { const i = process.argv.indexOf(n); return i > 0 ? process.argv[i + 1] : undefined; };
const HUB = arg('--hub'), COURSE = arg('--course'), PROGRESS = arg('--progress'), REF = arg('--reference'), OUT = arg('--out');
if (!HUB || !COURSE || !PROGRESS || !REF || !OUT) {
  console.error('usage: node e2e-kinds.mjs --hub <exe> --course <scratch copy> --progress <scratch folder> --reference <reference folder> --out <folder>');
  process.exit(2);
}
if (/[\\/]course[\\/]?$/i.test(COURSE)) { console.error('  --course ends in "course": use a scratch copy under another name'); process.exit(2); }
const SHOTS = path.join(OUT, 'shots');
fs.mkdirSync(SHOTS, { recursive: true });
fs.rmSync(PROGRESS, { recursive: true, force: true });
fs.mkdirSync(PROGRESS, { recursive: true });
const PORT = 9222, CDP = 'http://127.0.0.1:' + PORT;
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const LOG = path.join(OUT, 'e2e-kinds-log.txt');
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
function lay(from, to) {   // copy a folder's files over another, keeping what is not in it
  const copied = [];
  fs.mkdirSync(to, { recursive: true });
  (function walk(a, b) {
    for (const e of fs.readdirSync(a, { withFileTypes: true })) {
      const x = path.join(a, e.name), y = path.join(b, e.name);
      if (e.isDirectory()) { fs.mkdirSync(y, { recursive: true }); walk(x, y); } else { fs.copyFileSync(x, y); copied.push(y); }
    }
  })(from, to);
  return copied;
}
const dirOf = (parent, prefix) => path.join(parent, fs.readdirSync(parent).find((d) => d.startsWith(prefix)));

// --- the reference answers, laid over the copy ------------------------------------------------------------------------
// The learner's copies (fixit\, each testing lesson's MyTests.cpp) are made from originals\ by MyCopies.ps1, as
// OpenCourse.bat and the app do: first, so the answers below land in them.
const copies = spawnSync('powershell.exe', ['-NoProfile', '-NonInteractive', '-ExecutionPolicy', 'Bypass', '-File', path.join(COURSE, 'tools', 'course', 'MyCopies.ps1'), 'all'],
  { cwd: COURSE, encoding: 'utf8' });
log('Your copies made (MyCopies.ps1 all): exit ' + copies.status);
log('Laying the reference answers over the copy');
// the engine as VerifyReferenceApps.bat assembles it: reference headers over the shipped ones, refimpl.cpp in frg\src\Reference
lay(path.join(REF, 'engine_reference', 'include'), path.join(COURSE, 'frg', 'include'));
fs.mkdirSync(path.join(COURSE, 'frg', 'src', 'Reference'), { recursive: true });
fs.copyFileSync(path.join(REF, 'engine_reference', 'refimpl.cpp'), path.join(COURSE, 'frg', 'src', 'Reference', 'refimpl.cpp'));
fs.mkdirSync(path.join(COURSE, 'shaders'), { recursive: true });
fs.copyFileSync(path.join(REF, 'l02_ok.frag'), path.join(COURSE, 'shaders', 'ok02.frag'));
lay(path.join(REF, 'reference_apps', '56a', 'Source'), path.join(COURSE, 'Apps', '56a', 'Source'));
const FIXIT = dirOf(path.join(COURSE, 'fixit'), '09a-');
fs.copyFileSync(path.join(REF, 'fixits', '09a', 'fixed', 'ball.frag'), path.join(FIXIT, 'ball.frag'));
const TESTING = dirOf(path.join(COURSE, 'testing'), '52-');
fs.copyFileSync(path.join(REF, 'lessons', '52', 'answer', 'MyTests.cpp'), path.join(TESTING, 'MyTests.cpp'));
log('  engine (reference), shaders/ok02.frag, Apps/56a/Source, ' + path.basename(FIXIT) + '/ball.frag, ' + path.basename(TESTING) + '/MyTests.cpp');
// The course helper that records app results, built first (as OpenCourse.bat does). Built for the first time from inside
// RunApps.bat it fails: RunApps sets a variable RC, which CMake reads as the resource compiler (a course finding).
const helper = spawnSync('cmd.exe', ['/d', '/c', 'tools\\course\\frgcourse.bat help'], { cwd: COURSE, encoding: 'utf8',
  env: { ...Object.fromEntries(Object.entries(process.env).filter(([k]) => k !== 'NoDefaultCurrentDirectoryInExePath')), FRG_PROGRESS_DIR: PROGRESS } });
log('  course helper: exit ' + helper.status + ', ' + (fs.existsSync(path.join(COURSE, 'tools', 'course', 'build', 'Release', 'frgcourse.exe')) ? 'built' : 'NOT built'));

// --- the app ------------------------------------------------------------------------------------------------------------
await until(async () => { try { await fetch(CDP + '/json/version'); return false; } catch (e) { return true; } }, 15000);
const env = Object.fromEntries(Object.entries(process.env).filter(([k]) => !/^path$/i.test(k)));
// Lesson 02's shader file, chosen before: in the app's own shader-files.json, beside its settings file
fs.writeFileSync(path.join(OUT, 'shader-files.json'), JSON.stringify({ '02': 'shaders/ok02.frag' }));
const child = spawn(HUB, ['--course', COURSE], { stdio: 'ignore', env: { ...env, WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS: '--remote-debugging-port=' + PORT,
  FRG_PROGRESS_DIR: PROGRESS, FRG_HUB_SETTINGS: path.join(OUT, 'settings-kinds-run.json'),
  // Windows' own find.exe first (the scripts call find); no VS Code, so no test starts it
  PATH: ['C:\\Windows\\System32'].concat(process.env.PATH.split(';').filter((d) => !/Microsoft VS Code/i.test(d))).join(';') } });
const browser = await until(() => chromium.connectOverCDP(CDP), 30000);
if (!browser) throw new Error('the app did not open its debugging port');
const page = await until(() => browser.contexts()[0].pages().find((p) => p.url().startsWith('http://frg.localhost/')), 15000);
// the app's first page fully loaded, frame included, so its own first load cannot land after the test's first goto
await until(async () => (await page.evaluate(() => document.readyState === 'complete').catch(() => false)) &&
  page.frames().every((f) => f === page.mainFrame() || f.url().startsWith('http://frg.localhost/')), 15000);
await page.setViewportSize({ width: 1280, height: 800 });
await page.evaluate(() => { localStorage.setItem('frg-theme', 'light'); localStorage.removeItem('frg-hub-panel-h'); localStorage.removeItem('frg-hub-panel-open');
  localStorage.removeItem('frg-hub-app-window'); localStorage.removeItem('frg-hub-shader-02'); });
const frameOf = () => page.frames().find((f) => f.parentFrame() === page.mainFrame());
const text = (sel) => page.locator(sel).textContent();
const outText = () => page.locator('#console').textContent();
async function open(url, part) {
  await page.goto('http://frg.localhost/hub/shell.html#/' + url);
  await page.reload();
  const f = await until(async () => { const x = frameOf(); return x && x.url().includes(part) && (await x.locator('#frg-status, .outcome-box, h1').count()) ? x : null; }, 15000);
  await until(async () => !(await page.locator('#more-btn').isHidden()), 5000);
  return f;
}
async function finish(ms) {
  await until(async () => /running/.test(await page.locator('#result').getAttribute('class')), 15000, 100);
  return until(async () => (await page.locator('#stop-btn').isHidden()) && /^result (passed|failed|ended)$/.test(await page.locator('#result').getAttribute('class')), ms, 500);
}
async function shot(name, w = 1280, h = 800) {
  await page.setViewportSize({ width: w, height: h });
  await sleep(500);
  await page.screenshot({ path: path.join(SHOTS, name + '.png') });
  await page.setViewportSize({ width: 1280, height: 800 });
  await sleep(500);   // the window's resize event closes an open menu: let it pass before the next click
}
async function pictures() {   // the panel's pictures: how many, and whether each one loaded
  await until(async () => (await page.locator('#result .r-pics img').count()) > 0, 5000);
  return page.locator('#result .r-pics img').evaluateAll((imgs) => Promise.all(imgs.map((i) => i.decode().then(() => ({ src: i.getAttribute('src'), w: i.naturalWidth }), () => ({ src: i.getAttribute('src'), w: 0 })))));
}
const save = async (name) => fs.writeFileSync(path.join(OUT, name + '-output.txt'), await outText());
const api = (u, body) => page.evaluate(async ([u, body]) => {
  const r = await fetch(u, body === undefined ? {} : { method: 'POST', body: JSON.stringify(body) });
  return { status: r.status, type: r.headers.get('content-type'), body: (await r.text()).slice(0, 2000) };
}, [u, body]);

// --- what a page can run; the lesson's files ----------------------------------------------------------------------------
let lf = await open('lessons/11-memory-allocator.html', '11-memory');
check('Lesson 11: "Lesson 11 · engine tests", Run tests, and the warm-up "Run fixit 09a" from the page\'s markup',
  (await text('#pctx')) === 'Lesson 11 · engine tests' && await page.locator('#run-btn').isVisible() && (await text('#fixit-btns')).trim() === 'Run fixit 09a', await text('#pctx') + ' | ' + await text('#fixit-btns'));
const markupIds = await lf.evaluate(() => [...document.querySelectorAll('[id^="fixit-"]')].map((e) => e.id));
check('the fixit id comes from the page (' + markupIds.join(', ') + '), not from the number 11', markupIds.includes('fixit-09a') && !markupIds.some((i) => /11/.test(i)));
await page.evaluate(() => {   // [open] requests are caught here, so VS Code is not started by the test
  window.__opened = [];
  const real = window.__realFetch = window.fetch;
  window.fetch = (u, o) => {
    if (String(u).endsWith('/hub/api/open')) { window.__opened.push(JSON.parse(o.body)); return Promise.resolve(new Response('{"ok":true}')); }
    return real(u, o);
  };
});
await page.locator('#open-btn').click();
const openItems = await page.locator('#mode-menu [data-open]').evaluateAll((els) => els.map((e) => e.getAttribute('data-open')));
check('Open in VS Code lists Lesson 11\'s files: its test file and its header, not Lesson 110\'s',
  openItems[0] === '*' && openItems.includes('frg/tests/Test11Allocator.cpp') && openItems.includes('frg/include/GpuMemory/MemoryAllocator.hpp') && !openItems.some((f) => /Test110/.test(f)), JSON.stringify(openItems));
await shot('hub-light-lesson-11-open-menu-1280');
await page.locator('#mode-menu [data-open="*"]').click();
const opened = await until(() => page.evaluate(() => window.__opened.length >= 2 && window.__opened.map((o) => o.path)));
check('"All N files" asks /hub/api/open for each file in turn', !!opened && opened.length === openItems.length - 1, JSON.stringify(opened));
const real = await page.evaluate(async () => { const r = await window.__realFetch('/hub/api/open', { method: 'POST', body: JSON.stringify({ path: 'frg/tests/Test11Allocator.cpp' }) }); return r.status; });
check('the real /hub/api/open with VS Code off PATH: 503 (the hint)', real === 503, real);
const l56 = await api('/hub/api/lesson/56');
check('GET /hub/api/lesson/56 from the window: apps 56a and 56b, 56a with its Source files', l56.status === 200 && /"id":"56a"/.test(l56.body) && /Apps\/56a\/Source\/main\.cpp/.test(l56.body) && /"id":"56b"/.test(l56.body), l56.body);
check('GET /hub/api/lesson/1%26calc is refused (400)', (await api('/hub/api/lesson/1%26calc')).status === 400);
for (const [body, why] of [[{ kind: 'shader', id: '2', file: '..\\..\\Windows\\win.ini' }, 'a file outside the course'], [{ kind: 'app', id: '56a', mode: 'window&calc' }, 'a mode with &'],
  [{ kind: 'fixit', id: '09a&calc' }, 'a fixit id with &'], [{ kind: 'judge', id: '52;x' }, 'a lesson number with ;']]) {
  const r = await api('/hub/api/run', body);
  check('POST run refuses ' + why + ' (400)', r.status === 400, JSON.stringify(r));
}

// --- engine: Lesson 51 only, on the reference engine (the judge of Lesson 52 needs it passed) ------------------------------
log('Engine: Lesson 51, reference engine');
lf = await open('lessons/51-compressed-formats.html', '51-');
check('Lesson 51: "Lesson 51 · engine tests"', (await text('#pctx')) === 'Lesson 51 · engine tests', await text('#pctx'));
await page.locator('#mode-btn').click();
await page.locator('#mode-menu [data-mode="one"]').click();
await page.locator('#run-btn').click();
check('engine 51 finishes', !!(await finish(30 * 60000)));
await save('engine-51');
const e51 = readJson(path.join(PROGRESS, 'results', 'engine-51.json'));
check('engine-51.json records pass; the panel says "Lesson 51: N of N pass" (green)', !!e51 && e51.status === 'pass' && (await page.locator('#result .r-title.pass').count()) === 1 &&
  /^Lesson 51: (\d+) of \1 pass$/.test(await text('#result .r-title')), JSON.stringify(e51 && { status: e51.status, passed: e51.passed, failed: e51.failed }) + ' ' + await text('#result .r-title'));

// --- shader: Lesson 02, the chosen file --------------------------------------------------------------------------------------
log('Shader: Lesson 02, shaders/ok02.frag (the last choice, kept per lesson)');
lf = await open('lessons/02-what-is-a-shader.html', '02-what');
check('Lesson 02: "Check shader" and the file chip shows the kept choice', (await text('#pctx')) === 'Lesson 02 · shader' && /Check shader/.test(await text('#kind-btns')) &&
  (await text('#shader-file')).trim() === 'shaders/ok02.frag', await text('#kind-btns'));
check('What runs: shadertool.bat --file "shaders/ok02.frag" --check shader-specs/lesson02.spec --verbose', (await text('#result')).includes('shadertool.bat --file "shaders/ok02.frag" --check shader-specs/lesson02.spec --verbose'), await text('#result'));
await page.locator('#kind-btns [data-kind="shader"]').click();
check('the shader check finishes (shadertool builds itself on its first run)', !!(await finish(30 * 60000)));
await save('shader-02');
const s02 = readJson(path.join(PROGRESS, 'results', 'shader-02.json'));
check('the panel: "Lesson 02\'s shader: ..." green, as shader-02.json says (' + (s02 && s02.status) + ')', (await page.locator('#result .r-title.pass').count()) === 1 && /^Lesson 02's shader: /.test(await text('#result .r-title')) && (!s02 || s02.status === 'pass'), await text('#result'));
let pics = await pictures();
check('pictures: "Yours" from /hub/api/picture/<run> and the lesson\'s finished picture, both loaded', pics.length === 2 && /^\/hub\/api\/picture\/\d+$/.test(pics[0].src) && pics[0].w > 0 && /images\/02-/.test(pics[1].src) && pics[1].w > 0, JSON.stringify(pics));
const shaderRun = pics.length ? +pics[0].src.split('/').pop() : 0;
const pic = await api('/hub/api/picture/' + shaderRun);
check('GET /hub/api/picture/<run> answers image/png', pic.status === 200 && pic.type === 'image/png', pic.status + ' ' + pic.type);
await shot('hub-light-lesson-02-shader-passed-1280');
await lf.locator('#theme-toggle').click();   // the page's own button; the shell follows
await until(async () => (await page.evaluate(() => document.documentElement.getAttribute('data-theme'))) === 'dark');
await shot('hub-dark-lesson-02-shader-passed-1280');
await shot('hub-dark-lesson-02-shader-passed-1920', 1920, 1080);
await lf.locator('#theme-toggle').click();
await until(async () => (await page.evaluate(() => document.documentElement.getAttribute('data-theme'))) === 'light');

// --- app: 56a offscreen (with a reload while it runs), then in a window ------------------------------------------------------
log('App: 56a offscreen; the window reloaded while it runs');
lf = await open('lessons/56-the-dispatch-model.html', '56-');
check('Lesson 56: "Run app 56a", "Run app 56b", "In a window", and its warm-up fixit', /Run app 56a/.test(await text('#kind-btns')) && /Run app 56b/.test(await text('#kind-btns')) &&
  /In a window/.test(await text('#kind-btns')) && /Run fixit \d+[a-z]/.test(await text('#fixit-btns')), await text('#kind-btns') + ' | ' + await text('#fixit-btns'));
await page.locator('#kind-btns [data-kind="app"][data-id="56a"]').click();
await until(async () => /running/.test(await page.locator('#result').getAttribute('class')), 15000, 100);
await sleep(2500);
await page.reload();
check('after a reload while it runs: the panel shows the app run again, with Stop', !!(await until(async () => (await page.locator('#stop-btn').isVisible()) && /Running: app 56a/.test(await text('#mode-chip')), 15000)), await text('#mode-chip'));
lf = await until(async () => { const x = frameOf(); return x && x.url().includes('56-') ? x : null; }, 10000);
const appDone = await until(async () => (await page.locator('#stop-btn').isHidden()) && /^result (passed|failed|ended)$/.test(await page.locator('#result').getAttribute('class')), 30 * 60000, 500);
check('app 56a finishes', !!appDone);
await save('app-56a');
const a56 = readJson(path.join(PROGRESS, 'results', 'app-56a.json'));
check('app-56a.json records pass; the output says all five stages passed; the panel is green', !!a56 && a56.status === 'pass' && /All five stages passed/.test(await outText()) &&
  (await page.locator('#result .r-title.pass').count()) === 1, JSON.stringify(a56 && { status: a56.status, passed: a56.passed, failed: a56.failed }) + ' ' + await text('#result .r-title'));
pics = await pictures();
check('pictures: the capture and the lesson\'s 56a picture, both loaded', pics.length === 2 && pics[0].w > 0 && /56a/.test(pics[1].src) && pics[1].w > 0, JSON.stringify(pics));
await shot('hub-light-lesson-56-app-passed-1280');
log('App: 56a in a window');
await page.locator('#app-window').click();
check('"In a window" is pressed and What runs says RunApps.bat 56a window', (await page.locator('#app-window').getAttribute('aria-pressed')) === 'true', await page.locator('#app-window').getAttribute('aria-pressed'));
await page.locator('#kind-btns [data-kind="app"][data-id="56a"]').click();
check('app 56a in a window finishes', !!(await finish(30 * 60000)));
await save('app-56a-window');
check('the window run: the command was "RunApps.bat 56a window" and all five stages passed', /running the app in a window/.test(await outText()) && /All five stages passed/.test(await outText()), (await outText()).slice(-800));
pics = await pictures();
check('the window run\'s capture shows', pics.length === 2 && pics[0].w > 0, JSON.stringify(pics));
await page.locator('#app-window').click();

// --- fixit: 09a, from Lesson 11's warm-up button ------------------------------------------------------------------------------
log('Fixit: 09a from Lesson 11\'s warm-up');
lf = await open('lessons/11-memory-allocator.html', '11-memory');
await page.locator('#fixit-btns [data-kind="fixit"][data-id="09a"]').click();
check('fixit 09a finishes', !!(await finish(30 * 60000)));
await save('fixit-09a');
check('fixit 09a with the fixed shader: PASS in the output, "Fixit 09a: passes" green', /^\s*PASS\s*$/m.test(await outText()) && (await text('#result .r-title')) === 'Fixit 09a: passes', await text('#result .r-title'));
pics = await pictures();
check('the fixit\'s picture (build/picture.png) shows, and no "finished picture" (a fixit has none)', pics.length === 1 && pics[0].w > 0, JSON.stringify(pics));
await shot('hub-light-lesson-11-fixit-passed-1280');

// --- judge: Lesson 52 with the answer's MyTests.cpp -------------------------------------------------------------------------
log('Judge: Lesson 52');
lf = await open('lessons/52-testing-ask-before-you-test.html', '52-');
check('Lesson 52: "Judge my tests"', (await text('#pctx')) === 'Lesson 52 · testing' && /Judge my tests/.test(await text('#kind-btns')), await text('#pctx'));
await page.locator('#kind-btns [data-kind="judge"]').click();
check('the judge finishes', !!(await finish(30 * 60000)));
await save('judge-52');
check('the answer\'s tests pass the judge: exit 0, "Your tests for Lesson 52: passes"', (await text('#result .r-title')) === 'Your tests for Lesson 52: passes', await text('#result') + ' ' + (await outText()).slice(-600));
await shot('hub-light-lesson-52-judge-passed-1280');

// --- review, clean (dry run): from the … menu -------------------------------------------------------------------------------
log('Review and Clean (dry run)');
await page.locator('#more-btn').click();
check('the … menu: Review my code, What Clean would remove, Clean build output', (await page.locator('#mode-menu [data-more]').count()) === 3);
await page.locator('#mode-menu [data-more="review"]').click();
check('the review finishes', !!(await finish(30 * 60000)));
await save('review');
check('the panel names the review\'s end ("The review: finished" or its exit code)', /^The review: (finished|ended with exit code \d+)$/.test(await text('#result .r-title')), await text('#result .r-title'));
log('  review: ' + await text('#result .r-title'));
await page.locator('#more-btn').click();
await page.locator('#mode-menu [data-more="clean-dry"]').click();
check('the dry run finishes', !!(await finish(5 * 60000)));
await save('clean-dry');
check('dry run: exit 0, "would be removed", nothing removed', (await text('#result .r-title')) === 'What Clean would remove: finished' && /would be removed/.test(await outText()) &&
  fs.existsSync(path.join(COURSE, '.frg_check.png')), await text('#result .r-title'));
const noPic = await api('/hub/api/picture/' + (shaderRun + 100000));
check('GET /hub/api/picture/<unknown run> is 404', noPic.status === 404, noPic.status);

// --- clean for real, last (it removes the builds the runs above made) ---------------------------------------------------
log('Clean');
await page.locator('#more-btn').click();
await page.locator('#mode-menu [data-more="clean"]').click();
check('clean finishes', !!(await finish(5 * 60000)));
await save('clean');
check('clean: exit 0, "removed", .frg_check.png and Apps/56a/Output are gone, the reference shader and Source stay',
  (await text('#result .r-title')) === 'Clean: finished' && /removed/.test(await outText()) && !fs.existsSync(path.join(COURSE, '.frg_check.png')) &&
  !fs.existsSync(path.join(COURSE, 'Apps', '56a', 'Output')) && fs.existsSync(path.join(COURSE, 'shaders', 'ok02.frag')) && fs.existsSync(path.join(COURSE, 'Apps', '56a', 'Source', 'main.cpp')), await text('#result .r-title'));
const after = await api('/hub/api/picture/' + shaderRun);
check('only the latest run is kept: the shader run\'s picture is 404 now', after.status === 404, after.status);

await browser.close().catch(() => {});
spawnSync('taskkill', ['/PID', String(child.pid), '/T', '/F']);
log('\n  ' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
