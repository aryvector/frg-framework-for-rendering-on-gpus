// FRG Hub end to end, Phase 2: the Checks panel on Lesson 01, run on a scratch copy of the course.
//   Stop during a build (no cl.exe or test program left), 409 for a second run, a run on the fresh copy (missing
//   functions, failures with [open], the page's status box), then the reference answer laid over the copy and a run
//   that passes, then a verbose run (records nothing). Screenshots at 1280 and 1920, light and dark.
//
//   node e2e-checks.mjs --hub <frg-hub.exe> --course <scratch copy> --progress <scratch folder> --answer <answer folder> --out <folder>
//
// Never point --course or --progress at your own course: the runs build in it and record results.
// --answer is a lesson's answer folder (reference/lessons/01/answer): its include/ is copied over the copy's frg/include/.
import { spawn, spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { chromium } from 'playwright-core';

const arg = (n) => { const i = process.argv.indexOf(n); return i > 0 ? process.argv[i + 1] : undefined; };
const HUB = arg('--hub'), COURSE = arg('--course'), PROGRESS = arg('--progress'), ANSWER = arg('--answer'), OUT = arg('--out');
if (!HUB || !COURSE || !PROGRESS || !ANSWER || !OUT) {
  console.error('usage: node e2e-checks.mjs --hub <exe> --course <scratch copy> --progress <scratch folder> --answer <answer folder> --out <folder>');
  process.exit(2);
}
const SHOTS = path.join(OUT, 'shots');
fs.mkdirSync(SHOTS, { recursive: true });
fs.rmSync(PROGRESS, { recursive: true, force: true });
fs.mkdirSync(PROGRESS, { recursive: true });
const PORT = 9222, CDP = 'http://127.0.0.1:' + PORT;
const LESSON = 'lessons/01-unique-handle.html';
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const log = (s) => { console.log(s); fs.appendFileSync(path.join(OUT, 'e2e-checks-log.txt'), s + '\n'); };
fs.writeFileSync(path.join(OUT, 'e2e-checks-log.txt'), '');

let pass = 0, fail = 0;
function check(name, ok, detail) {
  if (ok) { pass++; log('  PASS  ' + name); }
  else { fail++; log('  FAIL  ' + name + (detail !== undefined ? ': ' + detail : '')); }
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
// Every running program with one of these names: [{name, pid}] (tasklist).
function procs(names) {
  const out = spawnSync('tasklist', ['/FO', 'CSV', '/NH']).stdout.toString();
  return out.split(/\r?\n/).map((l) => l.split('","')).filter((c) => c.length > 2)
    .map((c) => ({ name: c[0].replace(/^"/, ''), pid: +c[1] })).filter((p) => names.includes(p.name.toLowerCase()));
}
const BUILD = ['cl.exe', 'link.exe', 'frgtests.exe', 'missingreport.exe', 'mspdbsrv.exe'];

// --- the app ---------------------------------------------------------------------------------------------------------
await until(async () => { try { await fetch(CDP + '/json/version'); return false; } catch (e) { return true; } }, 15000);
const env = Object.fromEntries(Object.entries(process.env).filter(([k]) => !/^path$/i.test(k)));   // Windows: Path or PATH
const child = spawn(HUB, ['--course', COURSE], {
  stdio: 'ignore',
  env: { ...env, WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS: '--remote-debugging-port=' + PORT,
         FRG_PROGRESS_DIR: PROGRESS, FRG_HUB_SETTINGS: path.join(OUT, 'settings-checks-run.json'),
         // Windows' own find.exe and findstr before any Unix ones a test shell put first (TestEngine.bat calls find)
         // and no VS Code, so no test starts it: /hub/api/open then answers with its hint
         PATH: ['C:\\Windows\\System32'].concat(process.env.PATH.split(';').filter((d) => !/Microsoft VS Code/i.test(d))).join(';') },
});
const browser = await until(() => chromium.connectOverCDP(CDP), 30000);
if (!browser) throw new Error('the app did not open its debugging port');
const page = await until(() => browser.contexts()[0].pages().find((p) => p.url().startsWith('http://frg.localhost/')), 15000);
// the app's first page fully loaded, frame included, so its own first load cannot land after the test's first goto
await until(async () => (await page.evaluate(() => document.readyState === 'complete').catch(() => false)) &&
  page.frames().every((f) => f === page.mainFrame() || f.url().startsWith('http://frg.localhost/')), 15000);
await page.setViewportSize({ width: 1280, height: 800 });
await page.evaluate(() => { localStorage.setItem('frg-theme', 'light'); localStorage.removeItem('frg-hub-panel-h'); localStorage.removeItem('frg-hub-panel-open'); });
await page.goto('http://frg.localhost/hub/shell.html#/' + LESSON);
await page.reload();   // from shell.html#/hub/home.html the goto above only changes the hash
const frameOf = () => page.frames().find((f) => f.parentFrame() === page.mainFrame());
async function lessonFrame() {
  return until(async () => { const f = frameOf(); return f && f.url().includes('01-unique-handle') && (await f.locator('#frg-status').count()) ? f : null; }, 15000);
}
let lf = await lessonFrame();
check('lesson 01 opens in the frame', !!lf);

async function shot(name, w, h) {
  await page.setViewportSize({ width: w, height: h });
  await sleep(600);
  await page.screenshot({ path: path.join(SHOTS, name + '.png') });
}
async function theme(t) {   // the page's own button, as a learner does; the shell follows
  const now = await page.evaluate(() => document.documentElement.getAttribute('data-theme'));
  if (now !== t) { await lf.locator('#theme-toggle').click(); await until(async () => (await page.evaluate(() => document.documentElement.getAttribute('data-theme'))) === t); }
  await sleep(300);
}
async function shots4(state) {
  for (const t of ['light', 'dark']) {
    await theme(t);
    await shot(`hub-${t}-lesson-01-${state}-1280`, 1280, 800);
    await shot(`hub-${t}-lesson-01-${state}-1920`, 1920, 1080);
  }
  await theme('light');
  await page.setViewportSize({ width: 1280, height: 800 });
}
const text = (sel) => page.locator(sel).textContent();
const outText = () => page.locator('#console').textContent();
async function waitFinished(ms) {
  await until(async () => /running/.test(await page.locator('#result').getAttribute('class')), 10000, 100);   // this run, not the last one
  return until(async () => (await page.locator('#stop-btn').isHidden()) && /^result (passed|failed|ended)$/.test(await page.locator('#result').getAttribute('class')), ms, 500);
}

// --- the panel before any run ------------------------------------------------------------------------------------------
const h0 = await page.locator('#panel').evaluate((e) => Math.round(e.getBoundingClientRect().height));
check('default panel height at 1280 x 800 leaves the lesson readable (' + h0 + ' px, 200 to 260)', h0 >= 200 && h0 <= 260, h0);
check('the panel names the lesson: "Lesson 01 · engine tests"', (await text('#pctx')) === 'Lesson 01 · engine tests', await text('#pctx'));
check('Run tests is there, Stop is not', await page.locator('#run-btn').isVisible() && await page.locator('#stop-btn').isHidden());
check('idle: "No run yet for Lesson 01" and what runs (frg\\TestEngine.bat 1 upto)', /No run yet for Lesson 01/.test(await text('#result')) && /frg\\TestEngine\.bat 1 upto/.test(await text('#result')), await text('#result'));
await page.locator('#mode-btn').click();
const items = await page.locator('#mode-menu [data-mode]').allTextContents();
check('the run menu offers 4 ways (upto, one, verbose, sanitize)', items.length === 4 && /and the ones before/.test(items[0]) && /Does not tick the lesson/.test(items[2]), JSON.stringify(items));
await shot('hub-light-lesson-01-menu-1280', 1280, 800);
await page.keyboard.press('Escape');
check('Escape closes the menu', await page.locator('#mode-menu').isHidden());

// --- 1. Stop during a build: no cl.exe or test program is left -----------------------------------------------------
// Lesson 01's build takes about 10 s here, too short to be sure of four screenshots and a Stop while it builds. Lesson
// 151 "and the ones before" builds every lesson's tests: long enough. Its page is the last engine lesson.
log('Run A: Lesson 151 and the ones before; screenshots while it builds, then Stop');
const L151 = 'lessons/151-the-denoiser-pass.html';
await lf.evaluate((u) => { location.href = '/' + u; }, L151);
lf = await until(async () => { const f = frameOf(); return f && f.url().includes('151-') && (await f.locator('#frg-status').count()) ? f : null; }, 15000);
check('Lesson 151: the panel names it', !!(await until(async () => (await text('#pctx')) === 'Lesson 151 · engine tests')), await text('#pctx'));
const before0 = procs(BUILD);
await page.locator('#run-btn').click();
check('Run tests shows Stop and "Running lessons 151 and earlier"', !!(await until(async () => await page.locator('#stop-btn').isVisible())) && /Running lessons 151 and earlier/.test(await text('#mode-chip')), await text('#mode-chip'));
const building = await until(() => procs(['cl.exe']).filter((p) => !before0.some((b) => b.pid === p.pid)).length > 0, 120000, 200);
const during = procs(BUILD).filter((p) => !before0.some((b) => b.pid === p.pid));
check('a cl.exe of this run is running (the build has started)', !!building, JSON.stringify(during));
check('the output shows the build line live', !!(await until(async () => /building with cl/.test(await outText()), 10000)), await outText());
const shotsFrom = Date.now();
for (const t of ['light', 'dark']) {
  await theme(t);
  await shot(`hub-${t}-lesson-151-running-1280`, 1280, 800);
  await shot(`hub-${t}-lesson-151-running-1920`, 1920, 1080);
}
await theme('light');
await page.setViewportSize({ width: 1280, height: 800 });
check('the run was still going after the running screenshots (' + Math.round((Date.now() - shotsFrom) / 1000) + ' s)', await page.locator('#stop-btn').isVisible() && /Running · \d+:\d\d/.test(await text('#result .r-title')), await text('#result .r-title'));
const second = await page.evaluate(async () => { const r = await fetch('/hub/api/run', { method: 'POST', body: JSON.stringify({ kind: 'engine', id: '1' }) }); return { status: r.status, body: await r.text() }; });
check('a second run while one runs: 409 "a check is running"', second.status === 409 && /check is running/.test(second.body), JSON.stringify(second));
await page.locator('#stop-btn').click();
const stopped = await waitFinished(30000);
await sleep(1500);
const after = procs(BUILD).filter((p) => !before0.some((b) => b.pid === p.pid));
const leftBuild = after.filter((p) => p.name.toLowerCase() !== 'mspdbsrv.exe');
check('Stop ends the run: "Stopped after ..."', !!stopped && /Stopped after/.test(await text('#result')), await text('#result'));
check('no cl.exe, link.exe or test program of this run is left', leftBuild.length === 0, JSON.stringify(after));
fs.writeFileSync(path.join(OUT, 'stop-tasklist.txt'),
  'Build programs before Run (not this run\'s):\n' + JSON.stringify(before0) + '\n\nNew ones while it built, before Stop:\n' + JSON.stringify(during) +
  '\n\nNew ones 1.5 s after Stop:\n' + JSON.stringify(after) + '\n(mspdbsrv.exe, if listed, is the compiler\'s shared PDB server: cl starts it apart from the build, and it ends itself.)\n');
check('Stop during the build recorded nothing (progress/results/ is empty)', !fs.existsSync(path.join(PROGRESS, 'results')) || fs.readdirSync(path.join(PROGRESS, 'results')).length === 0);
await lf.evaluate((u) => { location.href = '/' + u; }, LESSON);
lf = await lessonFrame();
check('back on Lesson 01, the panel shows its idle state (the stopped run was Lesson 151\'s)', /No run yet for Lesson 01/.test(await text('#result')), await text('#result'));

// --- 2. the fresh copy: no function of Lesson 01 written yet ----------------------------------------------------------
log('Run B: the fresh copy (nothing written yet)');
await page.locator('#run-btn').click();
check('Run B: "Running lessons 01 and earlier"', !!(await until(async () => /Running lessons 01 and earlier/.test(await text('#mode-chip')))), await text('#mode-chip'));
const doneB = await waitFinished(15 * 60000);
check('Run B finishes', !!doneB);
const outB = await outText();
fs.writeFileSync(path.join(OUT, 'run-b-output.txt'), outB);
const recB = readJson(path.join(PROGRESS, 'results', 'engine-01.json'));
check('the tests recorded progress/results/engine-01.json, status fail', !!recB && recB.status === 'fail', JSON.stringify(recB && { status: recB.status, passed: recB.passed, failed: recB.failed }));
check('the output names the lesson\'s missing functions (waiting for ...)', /waiting/.test(outB) && /UniqueHandle/.test(outB), outB.slice(-600));
const titleB = await text('#result .r-title');
check('one result line: "Lesson 01: ' + (recB && recB.passed) + ' of ' + (recB && recB.passed + recB.failed) + ' pass" (red)',
  !!recB && titleB === `Lesson 01: ${recB.passed} of ${recB.passed + recB.failed} pass` && (await page.locator('#result .r-title.fail').count()) === 1, titleB);
const fails = await page.locator('#result .r-fails li').count();
const opens = await page.locator('#result .r-fails li a.open-link').count();
check('the recorded failures are listed by short name, each with [open] (' + fails + ')', !!recB && fails === recB.errors.length && opens === fails && fails > 0, fails + ' ' + opens);
const refused = await page.evaluate(async () => {
  const r = await fetch('/hub/api/open', { method: 'POST', body: JSON.stringify({ path: 'C:\\Windows\\win.ini', line: 1 }) });
  return { status: r.status, body: await r.text() };
});
check('POST /hub/api/open refuses a file outside the course (400)', refused.status === 400 && /not inside the course/.test(refused.body), JSON.stringify(refused));
// [open] and the page's own links go through POST /hub/api/open (caught here, so VS Code is not started by the test)
await page.evaluate(() => {
  window.__opened = [];
  const real = window.__realFetch = window.fetch;
  window.fetch = (u, o) => {
    if (String(u).endsWith('/hub/api/open')) { window.__opened.push(JSON.parse(o.body)); return Promise.resolve(new Response('{"ok":true}')); }
    return real(u, o);
  };
});
await page.locator('#result .r-fails li a.open-link').first().click();
let opened = await until(() => page.evaluate(() => window.__opened.length && window.__opened[0]));
const marker = fs.readFileSync(path.join(COURSE, 'frg', 'include', 'Core', 'UniqueHandle.hpp'), 'utf8').split('\n').findIndex((l) => l.includes('YOUR IMPLEMENTATION GOES HERE')) + 1;
check('[open] of a waiting test asks /hub/api/open for frg/include/Core/UniqueHandle.hpp at "YOUR IMPLEMENTATION GOES HERE" (line ' + marker + ')',
  !!opened && opened.path === 'frg/include/Core/UniqueHandle.hpp' && opened.line === marker && marker > 0, JSON.stringify(opened));
const realOpen = await page.evaluate(async () => {   // to the app itself: inside the copy, but code is left off PATH in this run
  const r = await window.__realFetch('/hub/api/open', { method: 'POST', body: JSON.stringify({ path: 'frg/include/Core/UniqueHandle.hpp', line: 3 }) });
  return { status: r.status, body: await r.text() };
});
check('POST /hub/api/open with code not on PATH: 503 and the hint to install VS Code', realOpen.status === 503 && /Install VS Code/.test(realOpen.body), JSON.stringify(realOpen));
const testFile = path.join(COURSE, 'frg', 'tests', 'Test01UniqueHandle.cpp').replace(/\\/g, '/');
await lf.evaluate((href) => { const a = document.createElement('a'); a.className = 'frg-vscode'; a.href = href; a.id = 'hub-test-vscode'; a.textContent = 'open in VS Code at line 12'; document.querySelector('#frg-status').append(a); }, 'vscode://file/' + encodeURI(testFile) + ':12');
await lf.locator('#hub-test-vscode').click();
opened = await until(() => page.evaluate(() => window.__opened.length > 1 && window.__opened[1]));
check('a page\'s a.frg-vscode link goes to /hub/api/open with path and line', !!opened && opened.path === testFile && opened.line === 12, JSON.stringify(opened));
await lf.evaluate(() => document.getElementById('hub-test-vscode').remove());
const pageB = await until(async () => { const c = await lf.locator('#frg-status').getAttribute('class'); return /normal/.test(c) && (await lf.locator('#frg-status .frg-errblock').count()) ? c : null; }, 10000);
check('the page\'s status box shows the failing run (as the record says)', !!pageB, await lf.locator('#frg-status').getAttribute('class'));
await page.reload();   // also takes away the fetch catcher above
lf = await lessonFrame();

// the failed state for the screenshots: the same run shown again (C runs once more on the fresh copy, with 'one')
log('Run C: the fresh copy again, for the failed screenshots');
await page.locator('#mode-btn').click();
await page.locator('#mode-menu [data-mode="one"]').click();
check('choosing "Only Lesson 01" changes the chip', /Only Lesson 01/.test(await text('#mode-chip')), await text('#mode-chip'));
await page.locator('#run-btn').click();
check('Run C finishes', !!(await waitFinished(15 * 60000)));
check('Run C: one result line in red', (await page.locator('#result .r-title.fail').count()) === 1, await text('#result .r-title'));
await shots4('failed');
await page.locator('#panel-btn').click();
await sleep(400);
check('closed panel shows the result in its bar', /Lesson 01: \d+ of \d+ pass/.test(await text('#closed-result')) && await page.locator('#closed-result').isVisible(), await text('#closed-result'));
await shot('hub-light-lesson-01-failed-closed-1280', 1280, 800);
await page.locator('#panel-btn').click();
await sleep(400);

// --- 3. the reference answer laid over the copy: the run passes ------------------------------------------------------
log('Run D: the reference answer for Lesson 01 laid over the copy');
const copied = [];
(function lay(from, to) {
  for (const e of fs.readdirSync(from, { withFileTypes: true })) {
    const a = path.join(from, e.name), b = path.join(to, e.name);
    if (e.isDirectory()) { fs.mkdirSync(b, { recursive: true }); lay(a, b); } else { fs.copyFileSync(a, b); copied.push(b); }
  }
})(path.join(ANSWER, 'include'), path.join(COURSE, 'frg', 'include'));
log('  laid over: ' + copied.join(', '));
await page.locator('#mode-btn').click();
await page.locator('#mode-menu [data-mode="upto"]').click();
await page.locator('#run-btn').click();
check('Run D finishes', !!(await waitFinished(15 * 60000)));
const recD = readJson(path.join(PROGRESS, 'results', 'engine-01.json'));
fs.writeFileSync(path.join(OUT, 'run-d-output.txt'), await outText());
const titleD = await text('#result .r-title');
check('the tests recorded engine-01.json, status pass', !!recD && recD.status === 'pass', JSON.stringify(recD && { status: recD.status, passed: recD.passed, failed: recD.failed }));
check('passing line: "Lesson 01: N of N pass" (green)', !!recD && titleD === `Lesson 01: ${recD.passed} of ${recD.passed} pass` && (await page.locator('#result .r-title.pass').count()) === 1, titleD);
check('the output ends "N of N passing."', /(\d+) of \1 passing\./.test(await outText()));
const green = await until(async () => /green/.test(await lf.locator('#frg-status').getAttribute('class')), 10000);
check('the page turns green (its own 3 s poll of the record)', !!green, await lf.locator('#frg-status').getAttribute('class'));
await shots4('passed');

// --- 4. verbose: records nothing, and says so --------------------------------------------------------------------------
log('Run E: verbose');
const mtime = fs.statSync(path.join(PROGRESS, 'results', 'engine-01.json')).mtimeMs;
await page.locator('#mode-btn').click();
await page.locator('#mode-menu [data-mode="verbose"]').click();
await page.locator('#run-btn').click();
check('Run E finishes', !!(await waitFinished(15 * 60000)));
check('verbose: the panel says it records nothing', /records nothing/.test(await text('#result')), await text('#result'));
check('verbose: engine-01.json is not written', fs.statSync(path.join(PROGRESS, 'results', 'engine-01.json')).mtimeMs === mtime);
await shot('hub-light-lesson-01-verbose-1280', 1280, 800);

await browser.close().catch(() => {});
spawnSync('taskkill', ['/PID', String(child.pid), '/T', '/F']);
log('\n  ' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
