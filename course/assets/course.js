/* Shared page behaviour. No dependencies, no build step. */
(function () {
  // --- theme -------------------------------------------------------------
  // Light unless you chose dark. Opened through OpenCourse every page shares one
  // origin, so one choice holds for the whole site.
  let saved = null;
  try { saved = localStorage.getItem('frg-theme'); } catch (e) {}
  document.documentElement.setAttribute('data-theme', saved === 'dark' ? 'dark' : 'light');

  function makeToggle() {
    const b = document.createElement('button');
    b.id = 'theme-toggle';
    b.type = 'button';
    const paint = () => {
      const dark = document.documentElement.getAttribute('data-theme') === 'dark';
      b.textContent = dark ? '\u2600' : '\u263D';
      b.setAttribute('aria-label', dark ? 'Switch to light' : 'Switch to dark');
      b.title = b.getAttribute('aria-label');
    };
    b.addEventListener('click', () => {
      const dark = document.documentElement.getAttribute('data-theme') === 'dark';
      const next = dark ? 'light' : 'dark';
      document.documentElement.setAttribute('data-theme', next);
      try { localStorage.setItem('frg-theme', next); } catch (e) {}
      document.dispatchEvent(new CustomEvent('frg-theme', { detail: next }));
      paint();
    });
    paint();
    document.body.appendChild(b);
  }
  makeToggle();

  // --- Windows or Linux ----------------------------------------------------
  // The pages hold the course's commands and folders as Windows has them. On Linux they are shown as Linux has them
  // (RunApps.bat 56a: ./RunApps.sh 56a), and of two recordings of one run (.os-windows, .os-linux) course.css shows
  // yours. The button at the bottom changes sides; the first visit follows the browser.
  const osPage = !/\/WINDOWS-SETUP\.html$|\/LINUX-SETUP\.html$/.test(location.pathname);   // each for one system: as written
  let os = null;
  try { os = localStorage.getItem('frg-os'); } catch (e) {}
  if (os !== 'linux' && os !== 'windows') os = /Linux/.test(navigator.platform) && !/Android/.test(navigator.userAgent) ? 'linux' : 'windows';
  const FOLDERS = 'frg|Apps|apps|tools|shadertool|shader-specs|subject|testing|build|Source|docs|lessons|originals|fixit|progress|practice';
  // One piece of text in Linux's form; code: it stands in a code element, where a \ can be a folder's.
  function linuxText(s, code) {
    s = s.replace(/VerifyWindows\.bat/g, 'VerifyLinux.sh')
         .replace(/([\w.\\-]*)\b(FixIt|GetNewLessons|JudgeTests|OpenCourse|RunApps|RunProject|clean|shadertool|CheckSetup|Review|TestEngine|build|run|VerifyCoopMat|VerifyLinux)\.(bat\b|sh\b)/g,
           (m, dir, name, ext) => ext === 'sh' && !/VerifyLinux/.test(name) ? m : (dir ? dir.replace(/\\/g, '/') : code ? './' : '') + name + '.sh');
    if (!code) return s;
    return s.replace(new RegExp('(^|[\\s"\'=(])((?:' + FOLDERS + ')\\\\(?:[\\w.<>-]+\\\\)*[\\w.<>-]*)', 'g'), (m, before, path) => before + path.replace(/\\/g, '/'))
         .replace(/(Build\/app)\.exe\b/g, '$1').replace(/^set (\w+=\S)/gm, 'export $1').replace(/%TEMP%/g, '/tmp');
  }
  const asWritten = new Map();   // text node: its text as the page was written
  function showOs(root) {
    document.documentElement.setAttribute('data-os', os);
    if (!osPage) return;
    asWritten.forEach((text, n) => { if (n.isConnected) n.nodeValue = text; else asWritten.delete(n); });
    if (os !== 'linux') return;
    const walk = document.createTreeWalker(root, NodeFilter.SHOW_TEXT, { acceptNode: n =>
      /\.bat\b|\\|%TEMP%|\bset /.test(n.nodeValue) && !n.parentElement.closest('script, style, .os-windows, .os-linux')
        ? NodeFilter.FILTER_ACCEPT : NodeFilter.FILTER_REJECT });
    for (let n = walk.nextNode(); n; n = walk.nextNode()) {
      const text = linuxText(n.nodeValue, !!n.parentElement.closest('code, pre'));
      if (text !== n.nodeValue) { asWritten.set(n, n.nodeValue); n.nodeValue = text; }
    }
  }
  window.FRGOsText = s => os === 'linux' ? linuxText(s, true) : s;   // for the commands course-ui.js writes
  showOs(document.body);
  if (osPage) {
    const b = document.createElement('button');
    b.id = 'os-toggle';
    b.type = 'button';
    const paint = () => { b.title = 'Commands and outputs for ' + (os === 'linux' ? 'Linux. Switch to Windows' : 'Windows. Switch to Linux'); b.setAttribute('aria-label', b.title); };
    b.addEventListener('click', () => {
      os = os === 'linux' ? 'windows' : 'linux';
      try { localStorage.setItem('frg-os', os); } catch (e) {}
      showOs(document.body); paint();
      document.dispatchEvent(new CustomEvent('frg-os', { detail: os }));
    });
    paint();
    document.body.appendChild(b);
  }

  // --- the course interface: status, toolbar, Hub -------------------------
  // Loaded in order, relative to this file, so it works at any page depth.
  (function loadUi() {
    const here = document.currentScript ? document.currentScript.src : '';
    const base = here.replace(/course\.js(\?.*)?$/, '');
    ['status.js', 'site-nav.js', 'course-ui.js', 'annotate.js'].forEach(function (f) {
      const s = document.createElement('script'); s.src = base + f; s.async = false;
      document.head.appendChild(s);
    });
  })();

  const main = document.querySelector('main');
  if (!main) return;

  // --- sidebar highlighting ---------------------------------------------
  // The sidebar itself is generated into the HTML, so it works without this.
  const toc = document.querySelector('.toc');
  if (toc) {
    const links = toc.querySelectorAll('a');
    const heads = main.querySelectorAll('h2[id], h3[id]');
    const seen = new IntersectionObserver(entries => {
      entries.forEach(e => {
        if (!e.isIntersecting) return;
        links.forEach(a => a.classList.toggle('here',
          a.getAttribute('href') === '#' + e.target.id));
      });
    }, { rootMargin: '-70px 0px -70% 0px' });
    heads.forEach(h => seen.observe(h));
  }

  // --- reading progress --------------------------------------------------
  const bar = document.getElementById('progress');
  if (bar) {
    const update = () => {
      const max = document.body.scrollHeight - window.innerHeight;
      bar.style.width = max > 0 ? (window.scrollY / max * 100) + '%' : '0';
    };
    window.addEventListener('scroll', update, { passive: true });
    update();
  }

  // --- find on page, bound to "/" ---------------------------------------
  const find = document.getElementById('find');
  if (!find) return;
  const input = find.querySelector('input');
  // Only the marks this search made: a note's mark (annotate.js) stays.
  const clear = () => main.querySelectorAll('mark:not(.frg-note)').forEach(m => {
    const parent = m.parentNode;
    m.replaceWith(document.createTextNode(m.textContent));
    parent.normalize();
  });
  document.addEventListener('keydown', e => {
    if (e.key === '/' && document.activeElement !== input && !/^(INPUT|TEXTAREA|SELECT)$/.test(document.activeElement.tagName)) {
      e.preventDefault(); find.style.display = 'block'; input.focus(); input.select();
    } else if (e.key === 'Escape') {
      find.style.display = 'none'; input.value = ''; clear();
    }
  });
  input.addEventListener('input', () => {
    clear();
    const q = input.value.trim();
    if (q.length < 2) return;
    const walk = document.createTreeWalker(main, NodeFilter.SHOW_TEXT);
    const hits = [];
    let n;
    while ((n = walk.nextNode())) {
      if (n.parentElement.closest('pre, script, style, mark:not(.frg-note), .frg-note-ui')) continue;
      const i = n.textContent.toLowerCase().indexOf(q.toLowerCase());
      if (i >= 0) hits.push([n, i]);
    }
    hits.reverse().forEach(([node, i]) => {
      const after = node.splitText(i);
      after.splitText(q.length);
      const m = document.createElement('mark');
      m.textContent = after.textContent;
      after.replaceWith(m);
    });
    const first = main.querySelector('mark');
    if (first) first.scrollIntoView({ block: 'center' });
  });
})();

/* --- Second edition (3 November 2026): moving around a lesson ----------------------------------------------------
 *   the step rail   which step you are on, which you have done (ticked, remembered in this browser), how many tests
 *                   pass after each, and where to carry on
 *   terms           a word taught in another step or lesson links to where it is taught, with its meaning on hover:
 *                   back to an earlier lesson, or ahead to a later one, which the card says is still to come;
 *                   following one leaves a "Back to ..." button to return to where you were
 *   keys            j and k: next and previous step
 */
(function () {
  const main = document.querySelector('main');
  if (!main) return;
  const here = document.currentScript ? document.currentScript.src : '';
  const ROOT = here.replace(/assets\/course\.js(\?.*)?$/, '');
  const PAGE = location.pathname.replace(/^.*?\/((?:lessons|reviews|math-weekends|practice|docs)\/[^/]+)$/, '$1');
  const store = {
    get(k, d) { try { const v = localStorage.getItem(k); return v === null ? d : JSON.parse(v); } catch (e) { return d; } },
    set(k, v) { try { localStorage.setItem(k, JSON.stringify(v)); } catch (e) {} },
  };

  // --- the rail ----------------------------------------------------------------------------------------------------
  const rail = document.querySelector('.rail');
  const steps = Array.from(main.querySelectorAll('.bite[id]'));
  const doneKey = 'frg-steps:' + PAGE;
  let done = store.get(doneKey, {});
  function paintDone() {
    if (rail) rail.querySelectorAll('li[data-step]').forEach(li => li.classList.toggle('done', !!done[li.dataset.step]));
    main.querySelectorAll('.step-next button[data-step]').forEach(b => {
      const on = !!done[b.dataset.step];
      b.setAttribute('aria-pressed', on ? 'true' : 'false');
      b.textContent = on ? 'Done' : 'Mark this step done';
    });
    const resume = rail && rail.querySelector('.rail-resume');
    if (resume) {
      const next = steps.find(s => !done[s.id]);
      if (next && Object.keys(done).length) {
        resume.style.display = '';
        resume.href = '#' + next.id;
        resume.textContent = 'Carry on from ' + (next.dataset.title || next.id);
      } else resume.style.display = 'none';
    }
  }
  function toggle(id) { done[id] = !done[id]; if (!done[id]) delete done[id]; store.set(doneKey, done); paintDone(); }
  if (rail) {
    rail.querySelectorAll('li[data-step] .tick').forEach(t => t.addEventListener('click', () => toggle(t.closest('li').dataset.step)));
    const button = rail.querySelector('.rail-toggle');
    if (button) button.addEventListener('click', () => {
      const open = rail.classList.toggle('open');
      button.setAttribute('aria-expanded', open ? 'true' : 'false');
    });
    rail.querySelectorAll('.rail-body a').forEach(a => a.addEventListener('click', () => rail.classList.remove('open')));
    // The step on screen: the last heading above the top third of the window.
    const marks = Array.from(main.querySelectorAll('h2[id], .bite[id]'));
    const links = new Map(Array.from(rail.querySelectorAll('li a[href^="#"]')).map(a => [a.getAttribute('href').slice(1), a.closest('li')]));
    const label = rail.querySelector('.rail-toggle .now');
    function spy() {
      const line = window.innerHeight / 3;
      let current = null;
      for (const m of marks) { if (m.getBoundingClientRect().top <= line) current = m; else break; }
      rail.querySelectorAll('li.here').forEach(li => li.classList.remove('here'));
      const li = current && links.get(current.id);
      if (li) { li.classList.add('here'); if (label) label.textContent = li.querySelector('.t').textContent; }
    }
    window.addEventListener('scroll', spy, { passive: true });
    spy();
  }
  main.querySelectorAll('.step-next button[data-step]').forEach(b => b.addEventListener('click', () => toggle(b.dataset.step)));
  paintDone();

  // --- keys ------------------------------------------------------------------------------------------------------
  document.addEventListener('keydown', e => {
    if (e.ctrlKey || e.metaKey || e.altKey || /^(INPUT|TEXTAREA|SELECT)$/.test(document.activeElement.tagName)) return;
    if (e.key !== 'j' && e.key !== 'k') return;
    const line = 30;
    const tops = steps.map(s => s.getBoundingClientRect().top);
    let target = null;
    if (e.key === 'j') target = steps.find((s, i) => tops[i] > line + 5);
    else for (let i = steps.length - 1; i >= 0; --i) if (tops[i] < line - 5) { target = steps[i]; break; }
    if (target) { e.preventDefault(); target.scrollIntoView({ block: 'start' }); history.replaceState(null, '', '#' + target.id); }
  });

  // --- the way back -----------------------------------------------------------------------------------------------
  const back = store.get('frg-way-back', null);
  if (back && back.to === location.pathname && back.from !== location.pathname) {
    const a = document.createElement('a');
    a.id = 'way-back'; a.className = 'show'; a.href = back.href;
    a.textContent = '↩ Back to ' + back.label;
    a.addEventListener('click', () => store.set('frg-way-back', null));
    document.body.appendChild(a);
  }
  function whereAmI() {
    const heads = steps.length ? steps : Array.from(main.querySelectorAll('h2[id]'));
    let current = null;
    for (const s of heads) { if (s.getBoundingClientRect().top <= window.innerHeight / 3) current = s; else break; }
    const h1 = document.querySelector('h1');
    const page = (document.querySelector('.top-nav span') || {}).textContent || (h1 ? h1.textContent : document.title);
    const lesson = page.split(' · ')[0];
    return { href: location.pathname + (current ? '#' + current.id : ''), label: lesson + (current && current.dataset.title ? ', ' + current.dataset.title : '') };
  }

  // --- terms ---------------------------------------------------------------------------------------------------------
  // assets/terms.js (tools/make_terms.py) lists every <dfn> in the course: the word, its other forms, where it is taught,
  // and what it means. Its first mention in each step of a later page becomes a link back; the defining step is left alone.
  const s = document.createElement('script');
  s.src = ROOT + 'assets/terms.js';
  s.onload = () => linkTerms(window.FRG_TERMS || {});
  document.head.appendChild(s);
  // The lesson number of a path such as lessons/21-pipeline-builder.html; 0 for any other page.
  function lessonOf(path) { const m = /lessons\/(\d+)-/.exec(path || ''); return m ? parseInt(m[1], 10) : 0; }
  function linkTerms(terms) {
    const forms = [];
    for (const key in terms) for (const f of terms[key].forms) forms.push([f, key]);
    if (!forms.length) return;
    forms.sort((a, b) => b[0].length - a[0].length);
    const esc = x => x.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
    // A space in a form matches any run of white space: a term can be broken across two lines of the page's source.
    const pattern = new RegExp('\\b(' + forms.map(f => esc(f[0]).replace(/ /g, '\\s+')).join('|') + ')\\b', 'i');
    const keyOf = new Map(forms.map(f => [f[0].toLowerCase(), f[1]]));
    const scopes = steps.length ? steps : [main];
    for (const scope of scopes) {
      const linked = new Set();
      const walk = document.createTreeWalker(scope, NodeFilter.SHOW_TEXT, { acceptNode(n) {
        return n.parentElement.closest('pre, code, a, dfn, h1, h2, h3, h4, summary, svg, .rail, .term-card, .no-term, script, style, button, .frg-note, .frg-note-ui')
          ? NodeFilter.FILTER_REJECT : NodeFilter.FILTER_ACCEPT; } });
      const nodes = []; let n;
      while ((n = walk.nextNode())) nodes.push(n);
      for (let node of nodes) {
        let m;
        while (node && (m = pattern.exec(node.textContent))) {
          const key = keyOf.get(m[1].toLowerCase().replace(/\s+/g, ' '));
          const t = terms[key];
          const target = (t.url || '').split('#');
          const samePage = target[0] === PAGE;
          if (linked.has(key) || (samePage && scope.contains(document.getElementById(target[1])))) {
            const rest = node.splitText(m.index + m[1].length); node = rest; continue;
          }
          linked.add(key);
          const word = node.splitText(m.index);
          const rest = word.splitText(m[1].length);
          const a = document.createElement('a');
          a.className = 'term'; a.textContent = word.textContent;
          a.href = ROOT + t.url; a.dataset.term = key;
          word.replaceWith(a);
          node = rest;
        }
      }
    }
    let card = null;
    function show(a) {
      const t = terms[a.dataset.term];
      if (!card) { card = document.createElement('div'); card.className = 'term-card'; card.setAttribute('role', 'tooltip'); document.body.appendChild(card); }
      card.innerHTML = '';
      const b = document.createElement('strong'); b.textContent = t.word; card.appendChild(b);
      card.appendChild(document.createTextNode(': ' + t.def));
      const from = document.createElement('span'); from.className = 'from';
      const go = document.createElement('a'); go.href = a.href;
      go.textContent = (lessonOf(t.url) > lessonOf(PAGE) ? 'Still to come: taught in ' : 'Taught in ') + t.where;
      from.appendChild(go); card.appendChild(from);
      const r = a.getBoundingClientRect();
      card.style.left = Math.max(8, Math.min(window.scrollX + r.left, window.scrollX + document.documentElement.clientWidth - 376)) + 'px';
      card.style.top = (window.scrollY + r.bottom + 6) + 'px';
      card.style.display = 'block';
    }
    function hide() { if (card) card.style.display = 'none'; }
    main.addEventListener('mouseover', e => { const a = e.target.closest('a.term'); if (a) show(a); });
    main.addEventListener('mouseout', e => { if (e.target.closest('a.term') && !(e.relatedTarget && e.relatedTarget.closest('.term-card'))) hide(); });
    main.addEventListener('focusin', e => { const a = e.target.closest('a.term'); if (a) show(a); });
    main.addEventListener('focusout', hide);
    document.addEventListener('keydown', e => { if (e.key === 'Escape') hide(); });
    document.addEventListener('click', e => {
      const a = e.target.closest('a.term, .term-card a');
      if (!a) return;
      const w = whereAmI();
      store.set('frg-way-back', { from: location.pathname, to: new URL(a.href, location.href).pathname, href: w.href, label: w.label });
    });
  }
})();
