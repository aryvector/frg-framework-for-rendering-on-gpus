const { JSDOM } = require('jsdom');
const base = process.env.BASE; const sleep = ms => new Promise(r => setTimeout(r, ms));
let n = 0, bad = 0; const t = (name, ok, got) => { ++n; console.log(ok ? '    ok  ' : '    FAIL', name, ok ? '' : '— got ' + got); if (!ok) ++bad; };
const store = {};
// Expected counts come from the pages themselves — never hard-coded, so a new lesson cannot
// break the test (it did: the counts were written for 110 pages and 39 engine lessons).
const fs = require('fs'), path = require('path'); const course = process.env.COURSE;
const pages = fs.readdirSync(path.join(course, 'lessons')).filter(f => /^\d+-.*\.html$/.test(f));
const kinds = pages.map(f => (fs.readFileSync(path.join(course, 'lessons', f), 'utf8').match(/<div class="eyebrow">([^<]*)<\/div>/) || ['', ''])[1]);
const nMaths = fs.readdirSync(path.join(course, 'math-weekends')).filter(f => /^M\d+-.*\.html$/.test(f)).length;
const nEngine = kinds.filter(k => /Engine/.test(k)).length;
const nShader = kinds.filter(k => /[Ss]hader/.test(k)).length;          // "Engine and shader" counts in both
const both = pages.filter((f, i) => /Engine and shader/.test(kinds[i])).map(f => 'L' + f.split('-')[0]);
const nReviews = fs.existsSync(path.join(course, 'reviews')) ? fs.readdirSync(path.join(course, 'reviews')).filter(f => /\.html$/.test(f)).length : 0;
const nPractice = fs.existsSync(path.join(course, 'practice')) ? fs.readdirSync(path.join(course, 'practice')).filter(f => /\.html$/.test(f)).length : 0;
const nAll = pages.length + nMaths + nReviews + nPractice;
async function open(path) {
  const dom = await JSDOM.fromURL(base + path, { runScripts: 'dangerously', resources: 'usable', pretendToBeVisual: true,
    beforeParse(w) { w.fetch = (u, o) => fetch(new URL(u, w.location.href), o); w.matchMedia = () => ({ matches: false });
      w.HTMLElement.prototype.scrollIntoView = () => {}; w.IntersectionObserver = class { observe() {} };
      Object.defineProperty(w, 'localStorage', { value: { getItem: k => (k in store ? store[k] : null), setItem: (k, v) => { store[k] = String(v); } } }); } });
  await sleep(1500); return dom.window;
}
(async () => {
  let w = await open('HUB.html'); const d = w.document;
  t('the Hub sits in the page shell, like every page', !!d.querySelector('.shell > main.hub-page') && !!d.querySelector('.shell > nav.toc'), '');
  const counts = [...d.querySelectorAll('[data-filter]')].map(b => b.textContent.replace(/\s+/g, ' ').trim());
  t('filter buttons with counts', counts.join(' | ') === `All ${nAll} | Engine ${nEngine} | Shader ${nShader} | Maths ${nMaths} | Reviews ${nReviews} | Practice ${nPractice}`, counts.join(' | '));
  t('All shows every row', d.querySelectorAll('tr.frg-row').length === nAll, d.querySelectorAll('tr.frg-row').length);
  d.querySelector('[data-filter="engine"]').click(); await sleep(100);
  const rows = [...d.querySelectorAll('tr.frg-row')].map(r => r.id);
  t(`Engine shows ${nEngine} rows`, rows.length === nEngine, rows.length);
  t(`including the ${both.length} engine-and-shader lessons`, both.length > 0 && both.every(b => rows.includes(b)), both.filter(b => !rows.includes(b)));
  t('and no maths day', !rows.some(r => r.startsWith('M')), rows.filter(r => r.startsWith('M')));
  t('every row shown is an engine lesson', rows.every(r => /^L/.test(r)) && [...d.querySelectorAll('tr.frg-row td:nth-child(2) a')].every(a => /Engine: /.test(a.textContent)), [...d.querySelectorAll('tr.frg-row td:nth-child(2) a')].map(a => a.textContent).filter(x => !/Engine: /.test(x)).slice(0, 3));
  d.querySelector('[data-filter="maths"]').click(); await sleep(100);
  t('Maths shows every maths day', d.querySelectorAll('tr.frg-row').length === nMaths, d.querySelectorAll('tr.frg-row').length + ' vs ' + nMaths);
  if (nReviews) {
    d.querySelector('[data-filter="review"]').click(); await sleep(100);
    t('Reviews shows every review page', d.querySelectorAll('tr.frg-row').length === nReviews, d.querySelectorAll('tr.frg-row').length + ' vs ' + nReviews);
    d.querySelector('[data-filter="maths"]').click(); await sleep(100);
  }
  const heads = [...d.querySelectorAll('#hub h2')].map(h => h.id);
  // maths day k belongs to part ceil(k / 4): exactly those parts show
  const mathsParts = [...new Set(fs.readdirSync(path.join(course, 'math-weekends')).map(f => /^M(\d+)-.*\.html$/.exec(f)).filter(Boolean).map(m => 'part-' + Math.ceil(+m[1] / 4)))].sort();
  t('only the parts with maths days show', JSON.stringify(heads.slice().sort()) === JSON.stringify(mathsParts), heads.join(' ') + ' vs ' + mathsParts.join(' '));
  // A part with nothing under the filter must disappear. Every part now has a maths day, so check it where it always holds:
  // practice pages, which practice/placement.json gives to some parts only.
  const practiceFile = path.join(course, 'practice', 'placement.json');
  if (fs.existsSync(practiceFile) && d.querySelector('[data-filter="practice"]')) {
    const practiceParts = [...new Set(JSON.parse(fs.readFileSync(practiceFile, 'utf8')).map(r => 'part-' + r.part))].sort();
    d.querySelector('[data-filter="practice"]').click(); await sleep(100);
    const shown = [...d.querySelectorAll('#hub h2')].map(h => h.id).sort();
    t('a part with nothing under the filter disappears', JSON.stringify(shown) === JSON.stringify(practiceParts) && shown.length < 6, shown.join(' ') + ' vs ' + practiceParts.join(' '));
    d.querySelector('[data-filter="maths"]').click(); await sleep(100);
  }
  t('the sidebar follows the filter', d.querySelectorAll('#hub-toc a[href^="#part-"]').length === heads.length, d.querySelectorAll('#hub-toc a[href^="#part-"]').length + ' vs ' + heads.length);
  w.close();
  w = await open('HUB.html');
  t('the filter is remembered', w.document.querySelector('[data-filter].on').getAttribute('data-filter') === 'maths', w.document.querySelector('[data-filter].on').getAttribute('data-filter'));
  w.close();
  console.log(`  Hub: ${n - bad} of ${n} passing`); process.exit(bad ? 1 : 0);
})();
