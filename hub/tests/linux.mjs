// FRG Hub end to end on Linux: starts the real app on a scratch copy of the course and drives its window through
// WebKitWebDriver (webdriver.mjs). Prints PASS or FAIL per check; screenshots go to <out>/shots.
//
//   node linux.mjs --hub <frg-hub> --course <scratch copy> --reference <reference folder> --out <scratch folder>
//
// The copy must hold the reference engine (reference/engine_reference over frg/), so the engine's lessons pass.
// Never point --course at your own course: the test ticks lessons, writes notes, results and a project, and exports.
import fs from 'node:fs';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { sleep, startApp, until } from './webdriver.mjs';

const arg = (n) => { const i = process.argv.indexOf(n); return i > 0 ? path.resolve(process.argv[i + 1]) : undefined; };
const HUB = arg('--hub'), COURSE = arg('--course'), REF = arg('--reference'), OUT = arg('--out');
if (!HUB || !COURSE || !REF || !OUT) { console.error('usage: node linux.mjs --hub <frg-hub> --course <scratch copy> --reference <folder> --out <folder>'); process.exit(2); }
const PROGRESS = path.join(OUT, 'progress'), SHOTS = path.join(OUT, 'shots'), ENV = { FRG_HUB_SETTINGS: path.join(OUT, 'settings.json'), FRG_PROGRESS_DIR: PROGRESS };
delete process.env.FRG_NO_RECORD;
fs.rmSync(OUT, { recursive: true, force: true });
fs.mkdirSync(SHOTS, { recursive: true });
fs.mkdirSync(path.join(PROGRESS, 'results'), { recursive: true });
fs.writeFileSync(path.join(OUT, 'shader-files.json'), '{"02": "my shaders/ok02.frag"}');   // the app's own file: the choice for Lesson 02
const read = (f) => { try { return fs.readFileSync(f, 'utf8'); } catch (e) { return ''; } };
const result = (name) => { try { return JSON.parse(read(path.join(PROGRESS, 'results', name + '.json'))).status; } catch (e) { return 'no result'; } };
let pass = 0, fail = 0;
function check(name, ok, detail) {
  if (ok) { pass++; console.log('  PASS  ' + name); } else { fail++; console.log('  FAIL  ' + name + ': ' + String(detail).slice(0, 600)); }
}

let app = await startApp(HUB, ['--course', COURSE], ENV);
const shot = async (name) => fs.writeFileSync(path.join(SHOTS, name + '.png'), await app.shot());
async function open(url) {
  await app.top();
  await app.js('location.hash = "#/" + arguments[0]; location.reload();', url);
  await sleep(400);
  const ok = await until(async () => { await app.top(); return app.js('var f = document.getElementById("page"); return document.readyState === "complete" && f.contentWindow.location.pathname === "/" + arguments[0] && f.contentDocument.readyState === "complete";', url); }, 15000);
  await sleep(400);
  return ok;
}
const inPage = (code, ...a) => app.js('var w = document.getElementById("page").contentWindow, d = w.document;' + code, ...a);
const out = () => app.text('#console');
async function finish(ms = 180000) {
  await until(() => app.js('return /running/.test(document.getElementById("result").className)'), 8000, 50);
  await until(() => app.js('return document.getElementById("stop-btn").hidden && /(passed|failed|ended)/.test(document.getElementById("result").className)'), ms, 250);
  return (await app.text('#result .r-title') || '').trim();
}
const press = async (css) => { await app.top(); await until(() => app.js('var e = document.querySelector(arguments[0]); return e && !e.disabled && e.offsetParent', css), 8000); await app.js('document.querySelector(arguments[0]).click()', css); };

try {
  // --- the shell and a lesson ------------------------------------------------------------------------------------
  check('the window shows the shell, with Home in its frame', (await app.url()).startsWith('frg://localhost/hub/shell.html') && !!await until(() => inPage('return w.location.pathname === "/hub/home.html"')), await app.url());
  await inPage('d.querySelector(\'a[href="/START-HERE.html"]\').click()');
  check('Home: The map opens START-HERE.html in the frame', await until(() => inPage('return w.location.pathname === "/START-HERE.html"')), await inPage('return w.location.href'));
  check('Lesson 01 opens in the frame, with its status box', await open('lessons/01-unique-handle.html') && await until(() => inPage('return !!d.querySelector("#frg-status [data-mark]")')), await inPage('return w.location.href'));
  check('the top bar names the page', /UniqueHandle/.test(await app.text('#title')), await app.text('#title'));
  await inPage('d.querySelector("#frg-status [data-mark]").click()');
  check('Mark complete writes manual/L01.json', await until(() => read(path.join(PROGRESS, 'manual', 'L01.json')).includes('"done":true')), 'no file');
  await until(() => inPage('return !!d.querySelector("#frg-status [data-unmark]")'));
  await inPage('d.querySelector("#frg-status [data-unmark]").click()');
  check('Unmark removes it', await until(() => !fs.existsSync(path.join(PROGRESS, 'manual', 'L01.json'))), 'still there');
  const note = await app.jsAsync('fetch("/api/notes/lessons--01-unique-handle", { method: "POST", body: arguments[0] }).then(function (r) { return r.status; }).then(done, done)', '[{"id":"n1","text":"caf\u00e9"}]');
  check('a note is saved in NOTEBOOK/annotations', note === 200 && read(path.join(COURSE, 'NOTEBOOK/annotations/lessons--01-unique-handle.json')).includes('caf\u00e9'), note);
  await inPage('d.getElementById("theme-toggle").click()');
  check('the page\'s theme button changes the shell too', await until(() => app.js('return document.documentElement.getAttribute("data-theme") === "dark"')), 'light');
  await shot('lesson-01-dark');
  await inPage('d.getElementById("theme-toggle").click()');
  const chip = await app.js('return document.getElementById("mode-chip").title');
  check('What runs is the Linux command', chip === 'frg/TestEngine.sh 1 upto', chip);
  const commands = await inPage('return d.body.innerText');
  check('the page itself shows Linux commands, no .bat', /TestEngine\.sh 1/.test(commands) && !/TestEngine\.bat/.test(commands), (commands.match(/.*\.bat.*/g) || ['no .sh']).slice(0, 4).join(' | '));

  // --- the engine: pass, a compiler error with its link, Stop -----------------------------------------------------
  await press('#run-btn');
  let title = await finish();
  check('engine Lesson 01 passes and is recorded', /^Lesson 01: (\d+) of \1 pass$/.test(title) && result('engine-01') === 'pass', title + ' ' + (await out()).slice(-500));
  await shot('engine-01-passed');
  const broken = path.join(COURSE, 'frg/src/Core/Broken.cpp');
  fs.mkdirSync(path.dirname(broken), { recursive: true });
  fs.writeFileSync(broken, 'int f()\n{\n    return nothing_here;\n}\n');
  await press('#run-btn');
  title = await finish();
  const link = await app.js('var a = document.querySelector("#console .out-link[data-path*=Broken]"); return a && [a.getAttribute("data-path"), a.getAttribute("data-line")];');
  check('a compiler error fails, and links to frg/src/Core/Broken.cpp, line 3', link && link[0] === 'frg/src/Core/Broken.cpp' && link[1] === '3', JSON.stringify(link) + title + (await out()).slice(-500));
  await shot('engine-01-broken');
  fs.rmSync(broken);
  await open('lessons/11-memory-allocator.html');
  spawnSync('touch', [path.join(COURSE, 'frg/src/Reference/refimpl.cpp')]);
  await press('#run-btn');
  const compiling = () => spawnSync('pgrep', ['-f', 'cc1plus.*refimpl']).stdout.toString().trim();
  await until(() => compiling(), 20000, 50);
  const second = await app.jsAsync('fetch("/hub/api/run", { method: "POST", body: JSON.stringify({ kind: "engine", id: "1" }) }).then(function (r) { return r.status; }).then(done, done)');
  check('a second run while one runs: 409', second === 409, second);
  await press('#stop-btn');
  title = await finish(15000);
  await sleep(500);
  check('Stop ends the build and leaves no compiler running', /stopped/i.test(title) && !compiling(), title + ' ' + compiling());

  // --- every other kind of check ----------------------------------------------------------------------------------
  // every engine lesson passed, for the fixits, the judge and Export
  for (let n = 1; n <= 151; ++n) { const f = path.join(PROGRESS, 'results', 'engine-' + String(n).padStart(2, '0') + '.json'); if (!fs.existsSync(f) || n > 1) fs.writeFileSync(f, '{"kind":"engine","lesson":' + n + ',"status":"pass"}'); }
  fs.mkdirSync(path.join(COURSE, 'my shaders'), { recursive: true });
  fs.copyFileSync(path.join(REF, 'l02_ok.frag'), path.join(COURSE, 'my shaders', 'ok02.frag'));
  await open('lessons/02-what-is-a-shader.html');
  await press('#kind-btns [data-kind="shader"]');
  title = await finish();
  check('a shader check passes, from a folder with a space in its name', /Lesson 02's shader/.test(title) && result('shader-02') === 'pass', title + (await out()).slice(-500));
  check('its picture shows', await until(() => app.js('var i = document.querySelector("#result .r-pics img"); return i && i.naturalWidth > 0')), 'no picture');
  await shot('shader-02-passed');

  fs.cpSync(path.join(REF, 'reference_apps/56a/Source'), path.join(COURSE, 'Apps/56a/Source'), { recursive: true });
  await open('lessons/56-the-dispatch-model.html');
  await press('#kind-btns [data-kind="app"][data-id="56a"]');
  title = await finish();
  check('app 56a: all five stages', /All five stages passed/.test(await out()) && result('app-56a') === 'pass', title + (await out()).slice(-600));
  await shot('app-56a-passed');
  const fixit = await app.js('var b = document.querySelector("#fixit-btns [data-kind=fixit]"); return b && b.getAttribute("data-id")');
  await press('#fixit-btns [data-kind="fixit"]');
  title = await finish();
  check('its fixit ' + fixit + ' runs and is judged', new RegExp('^Fixit ' + fixit).test(await out()) && /Not yet|PASS/.test(await out()), title + (await out()).slice(-400));
  await open('lessons/52-testing-ask-before-you-test.html');
  if (await app.js('return !!document.querySelector("#kind-btns [data-kind=judge]")')) {
    await press('#kind-btns [data-kind="judge"]');
    title = await finish();
    check('Lesson 52 is judged, all four stages', /\[4\/4\]/.test(await out()) && /bug 07/.test(await out()), title + (await out()).slice(-400));
  } else check('Lesson 52 has Judge my tests', false, await inPage('return w.location.href') + await app.text('#pctx'));

  // --- setup, settings, a project, the export ---------------------------------------------------------------------
  await open('hub/setup.html');
  const rows = await until(() => inPage('var r = d.querySelectorAll(".su-row.ok"); return r.length >= 4 && d.getElementById("rows").innerText'), 60000);
  check('the setup page checks the tools: all found', !!rows, await inPage('return d.body.innerText'));
  await until(() => inPage('return !d.getElementById("gpu").disabled'), 20000);
  await inPage('d.getElementById("gpu").click()');
  check('Show my GPU names it', await until(() => inPage('return /^Your GPU: \\S/.test(d.getElementById("gpu-line").textContent)'), 60000), await inPage('return d.body.innerText'));
  await shot('setup');
  await open('hub/settings.html');
  check('Settings says Linux', await until(() => inPage('return / · Linux$/.test(d.getElementById("about").textContent)')), await inPage('return d.body.innerText'));
  const made = await app.jsAsync('fetch("/hub/api/projects/new", { method: "POST", body: JSON.stringify({ name: "Pic1", template: "picture", date: "2026-12-24" }) }).then(function (r) { return r.text(); }).then(done, done)');
  check('a project is made from a template', /"ok":true/.test(made) && fs.existsSync(path.join(COURSE, 'Projects/Pic1/Source/main.cpp')), made);
  const started = await app.jsAsync('fetch("/hub/api/run", { method: "POST", body: JSON.stringify({ kind: "project", id: "Pic1" }) }).then(function (r) { return r.json(); }).then(done, done)');
  const ran = await until(async () => { const v = await app.jsAsync('fetch("/hub/api/runs/" + arguments[0] + "?from=0").then(function (r) { return r.json(); }).then(done, done)', started.run); return v.done && v; }, 120000, 300);
  check('the project builds, runs and draws its picture (' + started.command + ')', started.command === './RunProject.sh Pic1' && ran && ran.exit === 0 && ran.picture, JSON.stringify(ran));
  const exportState = await app.jsAsync('fetch("/hub/api/export").then(function (r) { return r.json(); }).then(done, done)');
  check('Export opens when every engine lesson passed', exportState.ready === true, exportState.message);

  // --- a link to another site and a change of address stay out of the window ---------------------------------------
  await app.top();
  await app.js('location.href = "https://example.com/"').catch(() => {});
  await sleep(1500);
  check('the window does not leave the app', (await app.url()).startsWith('frg://localhost/'), await app.url());
} catch (e) { check('the test ran to its end', false, e.stack); }
await app.stop();
check('closing the app leaves no process', await until(() => spawnSync('pgrep', ['-f', '^' + HUB + ' --course ' + COURSE]).status !== 0), 'still running after 10 s');

// --- the first launch: the course folder is asked for, and saved ------------------------------------------------------
app = await startApp(HUB, [], ENV);
try {
  check('first launch: the welcome page', await until(async () => (await app.url()).endsWith('/hub/welcome.html')), await app.url());
  await until(() => app.js('return !!document.getElementById("course-path")'));
  await app.js('document.getElementById("course-path").value = ""');
  await app.type('#course-path', COURSE);
  await sleep(1000);   // the answer for the folder typed last
  check('a course folder is recognised', await until(() => app.js('return !document.getElementById("continue").disabled')), await app.text('#check'));
  await shot('welcome');
  await app.js('document.getElementById("continue").click()');
  check('Continue saves it and opens the shell', await until(async () => (await app.url()).includes('/hub/shell.html')) && read(ENV.FRG_HUB_SETTINGS).includes(COURSE), await app.url());
} catch (e) { check('the first launch ran to its end', false, e.stack); }
await app.stop();
console.log('\n  ' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
