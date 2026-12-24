// Lesson 46: a page shown by Microsoft Edge (Chromium), headless, through its DevTools protocol; called by measure46.py.
//   node edge46.mjs EDGE JOBS.json
// JOBS.json: [{url, selector, width, dpr, out}, ...]. For each: a page `width` by 800 page pixels with `dpr` device
// pixels for each page pixel, opened at `url`; the last element `selector` matches is captured as the browser drew it
// into `out` (a PNG, in device pixels). Prints one JSON line: [{width}] in page pixels, and the browser's version.
import { spawn } from 'node:child_process';
import { mkdtempSync, readFileSync, writeFileSync, existsSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';

const [edge, jobsFile] = process.argv.slice(2);
const jobs = JSON.parse(readFileSync(jobsFile, 'utf8'));
const profile = mkdtempSync(join(tmpdir(), 'edge46-'));
const browser = spawn(edge, ['--headless', '--remote-debugging-port=0', `--user-data-dir=${profile}`,
                             '--no-first-run', '--disable-gpu', 'about:blank'], { stdio: 'ignore' });
const sleep = ms => new Promise(r => setTimeout(r, ms));
const portFile = join(profile, 'DevToolsActivePort');
for (let i = 0; i < 200 && !existsSync(portFile); ++i) await sleep(50);
const port = readFileSync(portFile, 'utf8').split('\n')[0].trim();
const version = (await (await fetch(`http://127.0.0.1:${port}/json/version`)).json()).Browser;

async function open() {   // a new tab, and a function that sends one command to it and waits for its answer
    const t = await (await fetch(`http://127.0.0.1:${port}/json/new?about:blank`, { method: 'PUT' })).json();
    const ws = new WebSocket(t.webSocketDebuggerUrl);
    await new Promise(r => ws.addEventListener('open', r, { once: true }));
    let id = 0; const waiting = new Map(), events = [];
    ws.addEventListener('message', m => {
        const d = JSON.parse(m.data);
        if (d.id && waiting.has(d.id)) { waiting.get(d.id)(d); waiting.delete(d.id); } else if (d.method) events.push(d.method);
    });
    const send = (method, params = {}) => new Promise((r, f) => {
        waiting.set(++id, d => d.error ? f(new Error(`${method}: ${d.error.message}`)) : r(d.result));
        ws.send(JSON.stringify({ id, method, params }));
    });
    return { t, ws, send, events };
}

const results = [];
try {
    for (const j of jobs) {
        const { t, ws, send, events } = await open();
        await send('Page.enable');
        await send('Emulation.setDeviceMetricsOverride', { width: j.width, height: 800, deviceScaleFactor: j.dpr, mobile: false });
        await send('Page.navigate', { url: j.url });
        for (let i = 0; i < 400 && !events.includes('Page.loadEventFired'); ++i) await sleep(25);
        if (!events.includes('Page.loadEventFired')) throw new Error(`no load event: ${j.url}`);
        // the element in the middle of the window once the fonts are in (no later reflow), in page coordinates
        const r = await send('Runtime.evaluate', { returnByValue: true, awaitPromise: true, expression:
            `(async () => { await document.fonts.ready;
                            const all = document.querySelectorAll(${JSON.stringify(j.selector)}); const e = all[all.length - 1];
                            e.scrollIntoView({block: 'center', behavior: 'instant'}); await new Promise(r => requestAnimationFrame(() => requestAnimationFrame(r)));
                            const b = e.getBoundingClientRect();
                            return {x: b.x + scrollX, y: b.y + scrollY, width: b.width, height: b.height}; })()` });
        const b = r.result.value;
        const shot = await send('Page.captureScreenshot', { format: 'png', captureBeyondViewport: false,
                                                            clip: { x: b.x, y: b.y, width: b.width, height: b.height, scale: 1 } });
        writeFileSync(j.out, Buffer.from(shot.data, 'base64'));
        results.push({ width: b.width });
        ws.close();
        await fetch(`http://127.0.0.1:${port}/json/close/${t.id}`);
    }
} finally {
    browser.kill();
    await sleep(500);
    try { rmSync(profile, { recursive: true, force: true }); } catch {}
}
console.log(JSON.stringify({ version, results }));
