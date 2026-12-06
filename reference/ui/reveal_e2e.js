const { JSDOM } = require('jsdom');
const base = process.env.BASE; const sleep = ms => new Promise(r => setTimeout(r, ms));
let n = 0, bad = 0; const t = (name, ok, got) => { ++n; console.log(ok ? '    ok  ' : '    FAIL', name, ok ? '' : '— got ' + got); if (!ok) ++bad; };
async function open(path, scripts = 'dangerously') {
  const dom = await JSDOM.fromURL(base + path, { runScripts: scripts || undefined, resources: scripts ? 'usable' : undefined, pretendToBeVisual: true,
    beforeParse(w) { w.fetch = (u, o) => fetch(new URL(u, w.location.href), o); w.matchMedia = () => ({ matches: false });
      w.HTMLElement.prototype.scrollIntoView = () => {}; w.IntersectionObserver = class { observe() {} }; } });
  await sleep(1500); return dom.window;
}
const hold = async (w, b, ms) => { b.dispatchEvent(new w.Event('pointerdown', { bubbles: true, cancelable: true })); await sleep(ms); b.dispatchEvent(new w.Event('pointerup')); await sleep(30); };
(async () => {
  let w = await open('lessons/31-frame-pacing.html'); const d = w.document;
  const hard = [...d.querySelectorAll('.practice .frg-answer')].find(x => x.querySelector('.frg-hint'));
  const hint = hard.querySelector('.frg-hint'), full = hard.querySelector('.frg-full');
  const visible = e => { for (let x = e; x && x !== hard; x = x.parentElement) if (x.hidden) return false; return true; };
  t('at first: neither hint nor answer shows', !visible(hint) && !visible(full), `${visible(hint)} ${visible(full)}`);
  let b = hard.querySelector('.frg-hold');
  t('the first button asks for a hint', /hint/i.test(b.textContent), b.textContent);
  b.dispatchEvent(new w.MouseEvent('click', { bubbles: true, cancelable: true })); await sleep(50);
  t('a plain click does nothing', !visible(hint), visible(hint));
  await hold(w, b, 300);
  t('a short press does nothing', !visible(hint), visible(hint));
  await hold(w, b, 950);
  t('a full hold shows the hint', visible(hint), visible(hint));
  t('but not the answer', !visible(full), visible(full));
  b = hint.querySelector('.frg-hold');
  t('the hint offers a second hold for the answer', b && /full answer/i.test(b.textContent), b && b.textContent);
  await hold(w, b, 300);
  t('a short second press does nothing', !visible(full), visible(full));
  await hold(w, b, 950);
  t('a second full hold shows the answer', visible(full), visible(full));
  const simple = [...d.querySelectorAll('.practice .frg-answer')].find(x => !x.querySelector('.frg-hint'));
  const sb = simple.querySelector('.frg-hold'), sbody = simple.querySelector('.frg-reveal');
  t('no collapsible box is left behind, so no browser can label it', d.querySelectorAll('.practice details').length === 0, d.querySelectorAll('.practice details').length);
  t('a Check yourself answer has a single hold', /the answer/i.test(sb.textContent), sb.textContent);
  sb.dispatchEvent(new w.KeyboardEvent('keydown', { key: ' ', bubbles: true })); await sleep(950); sb.dispatchEvent(new w.KeyboardEvent('keyup', { key: ' ' })); await sleep(30);
  t('holding Space reveals it', !sbody.hidden, sbody.hidden);
  w.close();
  w = await open('lessons/31-frame-pacing.html', null);
  const nd = [...w.document.querySelectorAll('.practice details')].find(x => x.querySelector('.frg-hint'));
  t('with no script, the answers keep their ordinary click-to-open', nd && nd.querySelector('summary') && !nd.querySelector('.frg-hold'), '');
  w.close();
  console.log(`  hold to reveal: ${n - bad} of ${n} passing`); process.exit(bad ? 1 : 0);
})();
