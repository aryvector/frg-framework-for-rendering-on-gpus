// The course interface, end to end, against a server whose progress folder the caller filled
// with real tools' records: shader-02 passed then failed, engine-123 passed then failed.
const { JSDOM } = require('jsdom');
const base = process.env.BASE;
let n = 0, bad = 0;
const t = (name, ok, got) => { ++n; if (!ok) { ++bad; console.log('    FAIL', name, '— got', got); } };
async function open(path) {
  const dom = await JSDOM.fromURL(base + path, { runScripts: 'dangerously', resources: 'usable', pretendToBeVisual: true,
    beforeParse(w) { w.fetch = (u, o) => fetch(new URL(u, w.location.href), o); w.matchMedia = () => ({ matches: false });
                     w.HTMLElement.prototype.scrollIntoView = () => {}; w.IntersectionObserver = class { observe() {} }; } });
  await new Promise(r => setTimeout(r, 1500)); return dom.window;
}
(async () => {
  let w = await open('lessons/02-what-is-a-shader.html');
  let st = w.document.getElementById('frg-status');
  t('lesson 2 is red after its regression', st.className.includes('red'), st.className);
  t('its failing check is listed', /requested orange/.test(st.textContent), st.textContent.slice(0, 80));
  t('the theme is light by default', w.document.documentElement.getAttribute('data-theme') === 'light', w.document.documentElement.getAttribute('data-theme'));
  w.close();
  w = await open('lessons/94-the-shader-binding-table.html');
  st = w.document.getElementById('frg-status');
  t('lesson 123 is red', st.className.includes('red'), st.className);
  const link = st.querySelector('.frg-vscode');
  t('with a VS Code link to the failing line', link && /Test123ShaderBindingTable\.cpp:\d+$/.test(link.getAttribute('href')), link && link.getAttribute('href'));
  w.document.dispatchEvent(new w.KeyboardEvent('keydown', { key: 'k', ctrlKey: true }));
  const d = w.document.querySelector('.frg-drawer');
  t('Ctrl+K opens the drawer', d && d.classList.contains('open'), !!d);
  t('the tree shows lesson 123 red', d.querySelector('.frg-item.current .frg-dot.red') !== null, d.querySelector('.frg-item.current') && d.querySelector('.frg-item.current').innerHTML.slice(0, 60));
  const q = d.querySelector('#frg-q'); q.value = 'binding table stride'; q.dispatchEvent(new w.Event('input'));
  await new Promise(r => setTimeout(r, 2500));
  const first = d.querySelector('.frg-hit .frg-hit-t');
  t('search finds lesson 123 first', first && /^94\./.test(first.textContent), first && first.textContent);
  w.close();
  w = await open('HUB.html');
  t('the Hub lists every lesson and maths day', w.document.querySelectorAll('.frg-hub tr.frg-row').length >= 110, w.document.querySelectorAll('.frg-hub tr.frg-row').length);
  t('the Hub shows both regressions', /2 failing since they passed/.test(w.document.querySelector('.frg-summary').textContent), w.document.querySelector('.frg-summary').textContent);
  const v = w.document.querySelector('#L02 [data-view]'); if (v) v.click();
  t("the Hub shows lesson 2's code", v && !w.document.getElementById('code-L02-0').hidden, !!v);
  w.close();
  w = await open('START-HERE.html');
  t('the map keeps a red lesson ticked', w.document.getElementById('ck-02-what-is-a-shader').checked, false);
  w.close();
  w = await open('lessons/05-instance.html');
  w.document.querySelector('#frg-status [data-mark]').click();
  await new Promise(r => setTimeout(r, 800));
  t('Mark complete turns a lesson green', w.document.getElementById('frg-status').className.includes('green'), w.document.getElementById('frg-status').className);
  w.close();
  const p = await (await fetch(base + 'api/progress')).json();
  t('the mark reaches the progress folder', !!p.manual.L05, Object.keys(p.manual));
  t('the session is recorded', !!p.session.page, p.session);
  const r = await fetch(base + '../../etc/passwd'); t('the server refuses paths outside the course', r.status === 404, r.status);
  console.log(`  course interface, end to end: ${n - bad} of ${n} passing`);
  process.exit(bad ? 1 : 0);
})();
