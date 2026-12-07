// Same answers as the old server: runs the same requests against frgcourse.exe (over its localhost port) and
// frg-hub.exe --api (the hub's route functions, no window), each on its own copy of tests/fixture, then compares the
// answers byte for byte and the two folders file for file.
//
//   node compare.mjs --frgcourse <frgcourse.exe> --hub <frg-hub.exe> --out <scratch folder>
//
// frgcourse.exe is built with the course's own tools\course\frgcourse.bat inside a scratch copy of the course.
// Exit 0 when nothing differs.
import { spawn, spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const arg = (n) => { const i = process.argv.indexOf(n); return i > 0 ? process.argv[i + 1] : undefined; };
const FRGCOURSE = arg('--frgcourse'), HUB = arg('--hub'), OUT = arg('--out');
if (!FRGCOURSE || !HUB || !OUT) { console.error('usage: node compare.mjs --frgcourse <exe> --hub <exe> --out <folder>'); process.exit(2); }

const here = path.dirname(fileURLToPath(import.meta.url));
const A = path.join(OUT, 'frgcourse'), B = path.join(OUT, 'hub');
for (const d of [A, B]) {
  fs.rmSync(d, { recursive: true, force: true });            // the script's own scratch
  fs.cpSync(path.join(here, 'fixture'), d, { recursive: true });
  // made here, not kept in git: a folder named like a result, a result over 256 KB, a note over 8 MiB
  fs.mkdirSync(path.join(d, 'progress/results/folder.json'));
  fs.writeFileSync(path.join(d, 'progress/results/engine-99.json'), '{"big":"' + 'x'.repeat(300 * 1024) + '"}');
  fs.writeFileSync(path.join(d, 'NOTEBOOK/annotations/lessons--99-big.json'), '[' + '"y",'.repeat(2.2 * 1024 * 1024) + '"z"]');
}

// --- frgcourse.exe serve, on the copy A ---
const server = spawn(FRGCOURSE, ['serve', '8321', '--no-open'], { cwd: A, env: { ...process.env, FRG_PROGRESS_DIR: path.join(A, 'progress') } });
const base = await new Promise((ok, fail) => {
  let out = '';
  server.stdout.on('data', (b) => { out += b; const m = /http:\/\/localhost:\d+\//.exec(out); if (m) ok(m[0].slice(0, -1)); });
  server.on('exit', (c) => fail(new Error('frgcourse exited ' + c + ': ' + out)));
  setTimeout(() => fail(new Error('frgcourse did not start: ' + out)), 15000);
});

async function viaServer(method, p, body, origin) {
  const headers = origin ? { Origin: origin.replace('{server}', base) } : {};
  const r = await fetch(base + p, { method, body: method === 'POST' ? body : undefined, headers, redirect: 'manual' });
  return { status: r.status, type: r.headers.get('content-type'), body: Buffer.from(await r.arrayBuffer()) };
}
function viaHub(method, p, body, origin) {
  const args = ['--course', B, '--api', method, p];
  if (origin) args.push('--origin', origin.replace('{server}', 'http://frg.localhost'));
  const r = spawnSync(HUB, args, { input: body || '', env: { ...process.env, FRG_PROGRESS_DIR: path.join(B, 'progress') }, maxBuffer: 64 << 20 });
  if (r.status !== 0) throw new Error('frg-hub --api failed: ' + r.stderr);
  const j = JSON.parse(r.stdout.toString());
  return { status: j.status, type: j.type, body: Buffer.from(j.body, 'hex') };
}

// {server} is each side's own address: the request comes from its own pages.
const STEPS = [
  ['GET', '/api/progress'],
  ['GET', '/api/notes'],
  ['POST', '/api/mark/L05', '{"done":true,"time":"2026-12-07T10:00:00"}'],
  ['POST', '/api/mark/L06', '{"done":true}'],
  ['POST', '/api/mark/L06', '{"done":false}'],
  ['POST', '/api/mark/L02', '{"done":false,"time":"x"}'],
  ['POST', '/api/mark/L99', '{"done":false}'],
  ['POST', '/api/mark/bad.key', '{"done":true}'],
  ['POST', '/api/mark/..%2Fx', '{"done":true}'],
  ['POST', '/api/mark/L07', 'no brace'],
  ['POST', '/api/mark/' + 'k'.repeat(41), '{}'],
  ['POST', '/api/session', '{"page":"lessons/03-glsl-fluency.html","section":"step-2","theme":"dark","time":"2026-12-07T10:01:00"}', '{server}'],
  ['POST', '/api/session', '{"page":"' + 'p'.repeat(5000) + '"}'],
  ['POST', '/api/session', 'x'],
  ['POST', '/api/notes/lessons--01-unique-handle', '  [{"id":"n1","text":"caf\u00e9 \u2713 \\"q\\"\\n","tab":"\t"}]\r\n', '{server}'],
  ['POST', '/api/notes/lessons--02-what-is-a-shader', ' [ \r\n ] '],
  ['POST', '/api/notes/top--START-HERE', '[]'],
  ['POST', '/api/notes/lessons--03-new', '[1,2,3]'],
  ['POST', '/api/notes/bad.key', '[1]'],
  ['POST', '/api/notes/a%5Cb', '[1]'],
  ['POST', '/api/notes/k', '{"not":"a list"}'],
  ['POST', '/api/notes/k', '['],
  ['POST', '/api/session', '{"page":"evil"}', 'https://evil.example'],
  ['GET', '/api/progress', '', 'https://evil.example'],
  ['GET', '/api/progress'],
  ['GET', '/api/notes'],
  ['GET', '/START-HERE.html'],
  ['GET', '/no-such-file.html'],
];
// Static paths that leave the folder: the hub refuses them (404). frgcourse.cpp's answer is reported, not compared.
const ESCAPES = ['//Windows/win.ini', '/%5CWindows%5Cwin.ini', '/..%2F..%2Fx', '/C:/Windows/win.ini'];

let diffs = 0;
const log = [];
for (const [m, p, body, origin] of STEPS) {
  const a = await viaServer(m, p, body, origin);
  const b = viaHub(m, p, body, origin);
  const same = a.status === b.status && a.body.equals(b.body) && a.type === b.type;
  if (!same) diffs++;
  const show = (r) => r.status + ' ' + r.type + ' ' + r.body.length + ' bytes';
  log.push((same ? 'SAME  ' : 'DIFF  ') + m + ' ' + p.slice(0, 60) + (origin ? ' (Origin ' + origin + ')' : '') +
           (same ? '  -> ' + show(a) : '\n        frgcourse: ' + show(a) + ' ' + JSON.stringify(a.body.toString().slice(0, 200)) +
                                       '\n        hub:       ' + show(b) + ' ' + JSON.stringify(b.body.toString().slice(0, 200))));
}

// The two folders after the writes, file for file.
function files(root) {
  const out = new Map();
  (function walk(d) {
    for (const e of fs.readdirSync(d, { withFileTypes: true })) {
      const f = path.join(d, e.name);
      if (e.isDirectory()) { out.set(path.relative(root, f).replaceAll('\\', '/') + '/', null); walk(f); }
      else out.set(path.relative(root, f).replaceAll('\\', '/'), fs.readFileSync(f));
    }
  })(root);
  return out;
}
const fa = files(A), fb = files(B);
for (const k of new Set([...fa.keys(), ...fb.keys()])) {
  const x = fa.get(k), y = fb.get(k);
  const same = fa.has(k) && fb.has(k) && (x === null ? y === null : y !== null && x.equals(y));
  if (!same) { diffs++; log.push('DIFF  file ' + k + (fa.has(k) ? '' : ' (only in hub copy)') + (fb.has(k) ? '' : ' (only in frgcourse copy)')); }
}
log.push('SAME  files: ' + fa.size + ' entries in each copy compared byte for byte' + (diffs ? '' : ''));

log.push('', 'Paths that leave the folder (not compared; the hub must answer 404):');
for (const p of ESCAPES) {
  const a = await viaServer('GET', p), b = viaHub('GET', p);
  if (b.status !== 404) diffs++;
  log.push('  ' + p + '  frgcourse: ' + a.status + ' (' + a.body.length + ' bytes)  hub: ' + b.status);
}

server.kill();
log.push('', diffs ? diffs + ' difference(s)' : 'No difference.');
console.log(log.join('\n'));
process.exit(diffs ? 1 : 0);
