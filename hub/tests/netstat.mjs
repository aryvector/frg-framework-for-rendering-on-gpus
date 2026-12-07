// Gate 4 without the debugging port: start frg-hub.exe, list LISTENING sockets of it and of every process under it.
// node netstat.mjs <frg-hub.exe> <scratch course copy> <scratch progress> <settings file>
import { spawn, spawnSync } from 'node:child_process';
const [hub, course, progress, settings] = process.argv.slice(2);
const env = { ...process.env, FRG_PROGRESS_DIR: progress, FRG_HUB_SETTINGS: settings };
delete env.WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS;
const child = spawn(hub, ['--course', course], { env, stdio: 'ignore' });
await new Promise((r) => setTimeout(r, 8000));
const ps = spawnSync('powershell', ['-NoProfile', '-Command',
  'Get-CimInstance Win32_Process | Select-Object ProcessId,ParentProcessId,Name | ConvertTo-Json']).stdout.toString();
const all = JSON.parse(ps);
const tree = new Set([child.pid]);
for (let grew = true; grew;) { grew = false; for (const p of all) if (tree.has(p.ParentProcessId) && !tree.has(p.ProcessId)) { tree.add(p.ProcessId); grew = true; } }
const names = all.filter((p) => tree.has(p.ProcessId)).map((p) => p.ProcessId + ' ' + p.Name);
const lines = spawnSync('netstat', ['-ano']).stdout.toString().split(/\r?\n/);
const listen = lines.filter((l) => /LISTENING/.test(l) && tree.has(Number(l.trim().split(/\s+/).pop())));
const any = lines.filter((l) => /(TCP|UDP)/.test(l) && tree.has(Number(l.trim().split(/\s+/).pop())));
console.log('frg-hub.exe PID ' + child.pid + ' and the processes under it:\n  ' + names.join('\n  '));
console.log('LISTENING sockets of these processes: ' + (listen.length ? '\n  ' + listen.join('\n  ') : 'none'));
console.log('any TCP/UDP lines of these processes: ' + (any.length ? '\n  ' + any.join('\n  ') : 'none'));
spawnSync('taskkill', ['/PID', String(child.pid), '/T', '/F']);
process.exit(listen.length ? 1 : 0);
