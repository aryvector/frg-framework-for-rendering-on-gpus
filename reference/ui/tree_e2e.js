const { JSDOM } = require('jsdom');
const fs = require('fs');
const base = process.env.BASE, dir = process.env.FRG_PROGRESS_DIR;
const sleep = ms => new Promise(r => setTimeout(r, ms));
let n = 0, bad = 0;
const t = (name, ok, got) => { ++n; if (!ok) { ++bad; console.log('    FAIL', name, '— got', got); } else console.log('    ok  ', name); };
const store = {};                                 // one localStorage shared by both pages, as one origin gives
async function open(path) {
  const dom = await JSDOM.fromURL(base + path, { runScripts: 'dangerously', resources: 'usable', pretendToBeVisual: true,
    beforeParse(w) { w.fetch = (u, o) => fetch(new URL(u, w.location.href), o); w.matchMedia = () => ({ matches: false });
      w.HTMLElement.prototype.scrollIntoView = () => {}; w.IntersectionObserver = class { observe() {} };
      Object.defineProperty(w, 'localStorage', { value: { getItem: k => (k in store ? store[k] : null), setItem: (k, v) => { store[k] = String(v); }, removeItem: k => { delete store[k]; } } }); } });
  await sleep(1500); return dom.window;
}
const part = (w, p) => w.document.querySelector(`#frg-tree details[data-part="${p}"]`);
(async () => {
  let w = await open('lessons/03-glsl-fluency.html');
  w.document.dispatchEvent(new w.KeyboardEvent('keydown', { key: 'k', ctrlKey: true }));
  t('on a Part 1 lesson, Part 1 opens by itself', part(w, '1').open, part(w, '1').open);
  t('and Part 2 starts closed', !part(w, '2').open, part(w, '2').open);
  part(w, '2').open = true; part(w, '2').dispatchEvent(new w.Event('toggle'));
  for (let i = 0; i < 4; ++i) {                   // scrolling saves the session; the page refreshes every 3 s
    await fetch(base + 'api/session', { method: 'POST', body: JSON.stringify({ page: 'lessons/03-glsl-fluency.html', section: 'sec' + i, time: 'T' + i }) });
    await sleep(1600);
  }
  t('Part 2 is still open after four session saves and several refreshes', part(w, '2').open, part(w, '2').open);
  fs.writeFileSync(dir + '/results/engine-26.json', JSON.stringify({ kind: 'engine', lesson: 21, status: 'pass', time: 'T', firstPassed: 'T', passed: 10, failed: 0, errors: [], files: [] }));
  await sleep(3800);
  const dot = w.document.querySelector('#frg-tree .frg-item[data-key="L26"] .frg-dot');
  t('a new result turns its dot green', dot.className.includes('green'), dot.className);
  t('and Part 2 stays open through that update', part(w, '2').open, part(w, '2').open);
  w.document.dispatchEvent(new w.KeyboardEvent('keydown', { key: 'Escape' }));
  w.document.dispatchEvent(new w.KeyboardEvent('keydown', { key: 'k', ctrlKey: true }));
  t('closing and reopening the drawer keeps Part 2 open', part(w, '2').open, part(w, '2').open);
  w.close();
  w = await open('lessons/05-instance.html');
  w.document.dispatchEvent(new w.KeyboardEvent('keydown', { key: 'k', ctrlKey: true }));
  t('on another page, Part 2 is remembered open', part(w, '2').open, part(w, '2').open);
  part(w, '2').open = false; part(w, '2').dispatchEvent(new w.Event('toggle'));
  t('closing it is remembered too', JSON.parse(store['frg-tree-open'] || '{}')['2'] === undefined, store['frg-tree-open']);
  w.close();
  w = await open('HUB.html');
  fs.writeFileSync(dir + '/results/shader-02.json', JSON.stringify({ kind: 'shader', lesson: 2, status: 'pass', time: 'T', firstPassed: 'T', passed: 4, failed: 0, errors: [], files: [{ path: '/x/a.frag', rel: 'a.frag', content: 'void main(){}' }] }));
  await sleep(3800);
  const v = w.document.querySelector('#L02 [data-view]'); v.click();
  fs.writeFileSync(dir + '/results/engine-27.json', JSON.stringify({ kind: 'engine', lesson: 22, status: 'pass', time: 'T', firstPassed: 'T', passed: 1, failed: 0, errors: [], files: [] }));
  await sleep(3800);
  t("in the Hub, an open code viewer stays open when a result arrives", !w.document.getElementById('code-L02-0').hidden, w.document.getElementById('code-L02-0').hidden);
  w.close();
  console.log(`  tree and Hub: ${n - bad} of ${n} passing`); process.exit(bad ? 1 : 0);
})();
