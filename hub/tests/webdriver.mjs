// A small WebDriver client for the Linux end-to-end test (linux.mjs): WebKitGTK has no debugging port as WebView2 has, but
// its WebKitWebDriver starts the app and drives its window. Plain fetch, no package needed.
import { spawn } from 'node:child_process';

export const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
export async function until(fn, ms = 10000, step = 150) {
  const end = Date.now() + ms;
  for (;;) {
    try { const v = await fn(); if (v) return v; } catch (e) { if (Date.now() > end) console.log('    (' + String(e.message).slice(0, 200) + ')'); }
    if (Date.now() > end) return null;
    await sleep(step);
  }
}
const ELEMENT = 'element-6066-11e4-a52e-4f735466cecf';

export async function startApp(binary, args, env, port = 4467) {
  const driver = spawn('WebKitWebDriver', ['--port=' + port], { stdio: 'ignore', env: { ...process.env, ...env, TAURI_WEBVIEW_AUTOMATION: 'true' } });
  const base = 'http://127.0.0.1:' + port;
  const send = async (method, path, body) => {
    const r = await fetch(base + path, { method, headers: body === undefined ? {} : { 'Content-Type': 'application/json' }, body: body === undefined ? undefined : JSON.stringify(body) });
    const v = (await r.json()).value;
    if (!r.ok) throw new Error(v && (v.error + ': ' + v.message));
    return v;
  };
  if (!await until(() => send('GET', '/status'), 10000)) throw new Error('WebKitWebDriver did not start');
  let s;
  try {
    s = await send('POST', '/session', { capabilities: { alwaysMatch: { 'webkitgtk:browserOptions': { binary, args } } } });
  } catch (e) { driver.kill(); throw e; }
  const at = '/session/' + s.sessionId;
  const app = {
    js: (code, ...a) => send('POST', at + '/execute/sync', { script: code, args: a }),
    // code answers through done(value)
    jsAsync: (code, ...a) => send('POST', at + '/execute/async', { script: 'var done = arguments[arguments.length - 1];' + code, args: a }),
    url: () => send('GET', at + '/url'),
    goto: (u) => send('POST', at + '/url', { url: u }),
    top: () => send('POST', at + '/frame', { id: null }),
    frame: async (css) => { await app.top(); await send('POST', at + '/frame', { id: await app.find(css) }); },
    find: (css) => send('POST', at + '/element', { using: 'css selector', value: css }),
    click: async (css) => send('POST', at + '/element/' + (await app.find(css))[ELEMENT] + '/click', {}),
    type: async (css, text) => send('POST', at + '/element/' + (await app.find(css))[ELEMENT] + '/value', { text }),
    // a chord such as ['\uE009', 'k'] (Control+K)
    keys: async (keys) => {
      await send('POST', at + '/actions', { actions: [{ type: 'key', id: 'k', actions: [...keys.map((value) => ({ type: 'keyDown', value })), ...[...keys].reverse().map((value) => ({ type: 'keyUp', value }))] }] });
      await send('DELETE', at + '/actions');
    },
    text: (css) => app.js('var e = document.querySelector(arguments[0]); return e ? e.textContent : null;', css),
    shot: async () => Buffer.from(await send('GET', at + '/screenshot'), 'base64'),
    size: (width, height) => send('POST', at + '/window/rect', { width, height }),
    stop: async () => { await send('DELETE', at).catch(() => {}); driver.kill(); },
  };
  return app;
}
