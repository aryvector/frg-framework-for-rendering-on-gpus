/* The shell around the course pages: top bar, course tree drawer, Checks panel, and the course page in an iframe.
   The page's files are not changed: the shell only reads the page's address and title, and adds one click listener
   to the page's document to send links to other sites to the default browser. */
(function () {
  'use strict';
  // The shell never shows inside its own frame (a page that links to "/" lands here).
  if (window.top !== window.self) { location.replace('/hub/home.html'); return; }

  var frame = document.getElementById('page');
  var panel = document.getElementById('panel');
  var tree = document.getElementById('tree');
  var scrim = document.getElementById('scrim');
  var toastEl = document.getElementById('toast');
  var HOME = '/hub/home.html';
  var SITE = window.FRG_SITE || { items: [], parts: {} };   // the course's index of every page (assets/site-nav.js)
  var S = window.FRGStatus;                                  // the course's rule for a lesson's state (assets/status.js)
  var progress = {};                                         // GET /api/progress, read again after each run and page
  var shaders = {};                                          // the shader file chosen per lesson, saved by the app

  function store(k, v) { try { if (v === undefined) return localStorage.getItem(k); localStorage.setItem(k, v); } catch (e) {} return null; }
  var post = window.FRGPost;   // theme.js
  var toastTimer = null;
  function toast(text) {
    toastEl.textContent = text;
    toastEl.classList.add('on');
    clearTimeout(toastTimer);
    toastTimer = setTimeout(function () { toastEl.classList.remove('on'); }, 4500);
  }

  // --- no course folder yet: the first-launch page; a run still going (after a reload, or started by the setup page) is
  // shown in the panel ---------------------------------------------------------------------------------------------------
  function adoptRunning() {
    return fetch('/hub/api/state', { cache: 'no-store' }).then(function (r) { return r.json(); }).then(function (s) {
      if (!s.course) { location.replace('/hub/welcome.html'); return; }
      shaders = s.shaders || {};
      var r = s.run, a = r && r.asked;
      if (r && !r.done && a && a.kind && !(run && run.id === r.run)) {
        watch({ id: r.run, kind: a.kind, arg: a.id || '', num: parseInt(a.id, 10) || 0, mode: a.mode || (a.kind === 'engine' ? 'upto' : ''),
                file: a.file || '', command: r.command, page: null });
      }
    }).catch(function () {});
  }
  adoptRunning().then(function () { render(); });

  // --- the page in the frame, kept in the shell's address (#/lessons/01-....html#section) -----------------------------
  // Not url.origin: that is "null" for the frg: address the app has on Linux.
  function sameOrigin(u) { return u.protocol === location.protocol && u.host === location.host; }
  function wanted() {
    var h = '', u = null;
    try { h = decodeURI(location.hash.slice(1)); } catch (e) {}
    // as the URL parser reads it (it drops a tab or a line break, so "/<tab>/x" would be "//x"): this app's address only
    try { u = /^\//.test(h) ? new URL(h, location.href) : null; } catch (e) {}
    return u && sameOrigin(u) ? u.pathname + u.search + u.hash : HOME;
  }
  frame.src = wanted();
  // The hub's own pages have no Checks panel, except a project's (Build and run) and Export (its check's output).
  var PANEL_PAGES = /^\/hub\/(project|export)\.html$/;
  function ownPage(pathname) { return pathname.indexOf('/hub/') === 0 && !PANEL_PAGES.test(pathname); }
  function go(url) {
    if (ownPage(new URL(url, location.href).pathname)) document.body.classList.add('own-page');   // no panel while it loads
    frame.contentWindow.location.href = url;
  }

  function frameLocation() { try { return frame.contentWindow.location; } catch (e) { return null; } }
  function sync() {
    var l = frameLocation(); if (!l || l.protocol === 'about:') return;
    var here = l.pathname + l.search + l.hash;
    history.replaceState(null, '', '#' + encodeURI(here));
    var own = l.pathname.indexOf('/hub/') === 0;
    document.body.classList.toggle('own-page', ownPage(l.pathname));
    var d = frame.contentDocument;
    var title = (d && d.title || '').replace(/\s+[—-]\s+FRG$/, '');
    if (l.pathname === '/hub/project.html') title = 'Project ' + (new URLSearchParams(l.search).get('name') || '');
    document.getElementById('title').textContent = own ? (l.pathname === HOME ? '' : title) : title;
    document.getElementById('home-btn').classList.toggle('on', l.pathname === HOME);
    document.getElementById('projects-btn').classList.toggle('on', /^\/hub\/(projects?|export)\.html$/.test(l.pathname));
    document.getElementById('settings-btn').classList.toggle('on', l.pathname === '/hub/settings.html');
    document.getElementById('setup-badge').classList.toggle('on', l.pathname === '/hub/setup.html');
    document.title = title && !own ? title + ' — FRG Hub' : 'FRG Hub';
    current = own ? null : itemAt(l.pathname.slice(1));
    if (current) { treeOpen['p' + current.part] = treeOpen['p' + current.part + 'c' + current.chapter] = 1; }
    layoutTree();
    renderTree();
  }
  // "Part 1 · Chapter 3 / <the page's title>" and the lesson's state mark, for a page in the course's index
  function renderCrumbs() {
    var path = document.getElementById('crumb-path');
    path.hidden = document.getElementById('crumb-sep').hidden = !current;
    path.textContent = current ? 'Part ' + current.part + ' · Chapter ' + current.chapter : '';
    document.getElementById('crumb-state').innerHTML = current && current.kind === 'lesson' ? stateMark(markOf(current)) : '';
  }

  // A file of the course in VS Code, at a line (POST /hub/api/open checks it is inside the course folder).
  function openFile(path, line) {
    post('/hub/api/open', line ? { path: path, line: line } : { path: path }).then(function (r) {
      if (!r.ok) toast(r.error || 'Could not open it in VS Code.');
    });
  }
  // The pages' "open in VS Code" links: vscode://file/<path>:<line>, as course-ui.js writes them.
  function openVscodeLink(url) {
    if (url.host !== 'file') { toast('This link does not open from FRG Hub: ' + url.href); return; }
    var p = url.pathname, line;
    try { p = decodeURI(p); } catch (e) {}
    p = p.replace(/^\/(?=[A-Za-z]:)/, '');
    var m = /:(\d+)(?::\d+)?$/.exec(p);
    if (m) { line = +m[1]; p = p.slice(0, m.index); }
    openFile(p, line);
  }

  // Links: same app stays in the frame; https goes to the default browser; vscode:// opens the file in VS Code.
  function onClick(e) {
    closeMenu();
    if (e.defaultPrevented || e.button !== 0) return;
    var a = e.target && e.target.closest ? e.target.closest('a[href]') : null;
    if (!a) return;
    var url;
    try { url = new URL(a.getAttribute('href'), frame.contentDocument.baseURI); } catch (err) { return; }
    if (url.protocol === 'javascript:' || url.protocol === 'blob:' || url.protocol === 'data:') return;
    if (sameOrigin(url)) {
      if (a.target && a.target !== '_self') { e.preventDefault(); go(url.href); }
      return;
    }
    e.preventDefault();
    if (url.protocol === 'vscode:') {
      openVscodeLink(url);
    } else if (url.protocol === 'https:') {
      post('/hub/api/open-url', { url: url.href }).then(function (r) {
        toast(r.ok ? 'Opened ' + url.host + ' in your browser.' : (r.error || 'Could not open the browser.'));
      });
    } else {
      toast('This link does not open from FRG Hub: ' + url.href);
    }
  }

  frame.addEventListener('load', function () {
    toastEl.classList.remove('on');                  // a message about the last page goes with it
    sync();
    var w = frame.contentWindow, d = frame.contentDocument;
    lesson = lessonOf(w);
    info = null;
    fixits = fixitsOf(d);
    project = projectOf();
    projectFiles = [];
    render();
    if (project) {
      var askedP = project;
      fetch('/hub/api/projects/' + encodeURIComponent(project), { cache: 'no-store' }).then(function (x) { return x.json(); }).then(function (v) {
        if (project === askedP) { projectFiles = v.files || []; render(); }
      }).catch(function () {});
    }
    refreshProgress();
    if (pendingAsk && lesson) startRun(askFor(pendingAsk.kind, pendingAsk.id));   // Run on Home: on the lesson's page
    pendingAsk = null;
    if (!document.body.classList.contains('own-page') && !(run && !run.done)) adoptRunning().then(function () { render(); });
    if (lesson) {
      var asked = lesson;
      fetch('/hub/api/lesson/' + lesson.num, { cache: 'no-store' }).then(function (x) { return x.json(); }).then(function (v) {
        if (lesson === asked) { info = v; render(); }
      }).catch(function () {});
    }
    if (!w || !d) return;
    w.addEventListener('hashchange', sync);
    d.addEventListener('click', onClick, true);
    d.addEventListener('frg-theme', function () { if (window.FRGHubTheme) window.FRGHubTheme.apply(); });
    d.addEventListener('keydown', function (e) { if (e.key === 'Escape') closeTree(); });
  });

  // --- top bar ----------------------------------------------------------------------------------------------------
  document.getElementById('home-btn').onclick = function () { go(HOME); };
  document.getElementById('projects-btn').onclick = function () { go('/hub/projects.html'); };
  document.getElementById('settings-btn').onclick = function () { go('/hub/settings.html'); };

  document.getElementById('setup-badge').onclick = function () { go('/hub/setup.html'); };

  // --- the setup badge: the last CheckSetup result (GET /hub/api/setup), checked again on the setup page ---------------
  function refreshSetup() {
    fetch('/hub/api/setup', { cache: 'no-store' }).then(function (r) { return r.json(); }).then(function (s) {
      var b = document.getElementById('setup-badge');
      var state = s.checked == null ? '' : s.missing ? 'bad' : 'ok';
      b.className = 'setup-badge ' + state + (b.classList.contains('on') ? ' on' : '');
      b.innerHTML = (state ? icon(state === 'ok' ? 'check' : 'alert') : '') + '<span>' +
        (state === 'ok' ? 'Setup: ready' : state ? 'Setup: ' + s.missing + ' missing' : 'Setup: not checked') + '</span>';
      b.title = s.checked == null ? 'Open the setup page: it checks the tools the course needs'
        : 'Checked ' + new Date(s.checked * 1000).toLocaleString() + '. Open the setup page.';
    }).catch(function () {});
  }
  refreshSetup();

  // --- course tree: parts, chapters and pages from the course's index, each lesson with its state. Pinned beside the page
  // when the page keeps 1000 px (below that a lesson's step list collapses), else a drawer over it. The hub's own pages
  // (Home, Setup, Settings) are narrow and centred: the tree is a drawer there. Ctrl+K stays the page's own tree. ---------
  var TREE_W = 272;
  var treeBtn = document.getElementById('tree-btn'), treeBody = document.getElementById('tree-body'), find = document.getElementById('tree-find');
  var bodyEl = document.querySelector('.shell .body');
  var current = null;                                                      // the page's item in the index, or null
  var treeOpen = {};                                                       // {p1: 1, p1c3: 1}: the open parts and chapters
  try { treeOpen = JSON.parse(store('frg-hub-tree-open') || '{}') || {}; } catch (e) {}
  function wide() { return !document.body.classList.contains('own-page') && innerWidth - TREE_W >= 1000; }
  function layoutTree() {
    var pin = wide() && store('frg-hub-tree-hidden') !== '1';
    bodyEl.classList.toggle('pinned', pin);
    if (wide()) { tree.classList.remove('open'); scrim.classList.remove('on'); }
    tree.toggleAttribute('inert', !pin && !tree.classList.contains('open'));   // a closed drawer is not in the Tab order
    treeBtn.setAttribute('aria-pressed', String(pin || tree.classList.contains('open')));
    treeBtn.setAttribute('aria-label', wide() ? (pin ? 'Hide the course tree' : 'Show the course tree') : 'Course tree');
  }
  function openTree() { tree.classList.add('open'); scrim.classList.add('on'); layoutTree(); find.focus(); }
  function closeTree() {
    if (!tree.classList.contains('open')) return;
    var had = tree.contains(document.activeElement);
    tree.classList.remove('open'); scrim.classList.remove('on'); layoutTree();
    if (had) treeBtn.focus();
  }
  treeBtn.onclick = function () {
    if (wide()) { store('frg-hub-tree-hidden', bodyEl.classList.contains('pinned') ? '1' : '0'); layoutTree(); }
    else if (tree.classList.contains('open')) closeTree(); else openTree();
  };
  document.getElementById('tree-close').onclick = closeTree;
  scrim.onclick = closeTree;
  document.addEventListener('keydown', function (e) { if (e.key === 'Escape') closeTree(); });

  function itemAt(url) { for (var i = 0; i < SITE.items.length; i++) if (SITE.items[i].url === url) return SITE.items[i]; return null; }
  // done | red (passed before, failing now) | fail (failing, never passed) | none
  function markOf(it) {
    if (!S) return 'none';
    var st = S.stateOf(it, progress);
    return st.state === 'green' ? 'done' : st.state === 'red' ? 'red' : st.failing.length ? 'fail' : 'none';
  }
  var MARK_LABEL = { done: 'Complete', red: 'Passed before, failing now', fail: 'Failing', none: 'Not complete' };
  function stateMark(m, here) {
    var inner = m === 'done' ? '<path class="tick" d="m5 8.2 2 2 4-4.2"/>' : m === 'red' || m === 'fail' ? '<path class="tick" d="M8 4.8v3.6M8 10.6v.4"/>'
      : here ? '<circle class="dot" cx="8" cy="8" r="2.6"/>' : '';
    return '<svg class="st st-' + m + (here && m === 'none' ? ' st-here' : '') + '" viewBox="0 0 16 16" role="img" aria-label="' + MARK_LABEL[m] + '">' +
      '<circle class="ring" cx="8" cy="8" r="6.6"/>' + inner + '</svg>';
  }
  function numOf(it) { return it.kind === 'lesson' ? pad2(it.num) : it.kind === 'maths' ? 'M' + it.num : ''; }
  function shortTitle(it) { return it.title.replace(/^(?:\d+|M\d+)\.\s+/, '').replace(/^Engine: /, '').replace(/ · Part \d+$/, ''); }
  function itemRow(it) {
    var here = current === it;
    return '<a class="t-row t-item' + (here ? ' here' : '') + (it.kind !== 'lesson' ? ' t-extra' : '') + '" href="/' + esc(it.url) + '" data-url="' + esc(it.url) + '"' +
      (here ? ' aria-current="page"' : '') + ' title="' + esc(it.title) + '">' + stateMark(markOf(it), here) +
      '<span class="t-num">' + esc(numOf(it)) + '</span><span class="t-label">' + esc(shortTitle(it)) + '</span></a>';
  }
  function chevron(open) { return '<svg class="ic chev" viewBox="0 0 24 24" aria-hidden="true"><path d="' + (open ? 'm6.5 9.5 5.5 5.5 5.5-5.5' : 'm9.5 6.5 5.5 5.5-5.5 5.5') + '"/></svg>'; }
  function renderTree() {
    var items = SITE.items, lessons = items.filter(function (it) { return it.kind === 'lesson'; });
    var done = function (list) { return list.filter(function (it) { var m = markOf(it); return m === 'done' || m === 'red'; }).length; };
    document.getElementById('tree-sum').textContent = lessons.length ? done(lessons) + ' of ' + lessons.length + ' done' : '';
    var q = find.value.trim().toLowerCase(), html = '';
    if (!items.length) {
      html = '<p class="t-empty">This course folder has no index of its lessons (assets/site-nav.js).</p>';
    } else if (q) {
      var words = q.split(/\s+/);
      var hits = items.filter(function (it) { var t = (numOf(it) + ' ' + it.title).toLowerCase(); return words.every(function (w) { return t.indexOf(w) >= 0; }); });
      html = hits.length ? hits.slice(0, 60).map(itemRow).join('') : '<p class="t-empty">No lesson has "' + esc(q) + '" in its title.</p>';
    } else {
      var parts = {};
      items.forEach(function (it) { var p = parts[it.part] = parts[it.part] || {}; (p[it.chapter] = p[it.chapter] || []).push(it); });
      Object.keys(parts).sort(function (a, b) { return a - b; }).forEach(function (p) {
        var all = [].concat.apply([], Object.keys(parts[p]).map(function (c) { return parts[p][c]; }));
        var pl = all.filter(function (it) { return it.kind === 'lesson'; }), open = !!treeOpen['p' + p];
        html += '<button type="button" class="t-row t-part" data-open="p' + p + '" aria-expanded="' + open + '">' + chevron(open) +
          '<span class="t-label">Part ' + esc(p) + ' · ' + esc(SITE.parts[p] || '') + '</span><span class="t-count">' + done(pl) + ' of ' + pl.length + '</span></button>';
        if (!open) return;
        Object.keys(parts[p]).sort(function (a, b) { return a - b; }).forEach(function (c) {
          var list = parts[p][c], k = 'p' + p + 'c' + c, co = !!treeOpen[k], n = done(list);
          var bad = list.some(function (it) { var m = markOf(it); return m === 'red' || m === 'fail'; });
          html += '<button type="button" class="t-row t-chap" data-open="' + k + '" aria-expanded="' + co + '">' + chevron(co) +
            '<span class="t-label">Chapter ' + esc(c) + '</span><span class="t-count">' +
            (n === list.length && !bad ? '<svg class="ic mini pass" viewBox="0 0 24 24" role="img" aria-label="All complete"><path d="m5.5 12.5 4 4 9-9"/></svg>' : n + ' of ' + list.length) + '</span></button>';
          if (co) html += list.map(itemRow).join('');
        });
      });
    }
    var top = treeBody.scrollTop;
    treeBody.innerHTML = html;
    treeBody.scrollTop = top;
    renderCrumbs();
  }
  treeBody.addEventListener('click', function (e) {
    var b = e.target.closest('[data-open]'), a = e.target.closest('a[data-url]');
    if (b) {
      var k = b.getAttribute('data-open');
      if (treeOpen[k]) delete treeOpen[k]; else treeOpen[k] = 1;
      store('frg-hub-tree-open', JSON.stringify(treeOpen));
      renderTree();
      var again = treeBody.querySelector('[data-open="' + k + '"]'); if (again) again.focus();
    } else if (a && e.button === 0) {
      e.preventDefault();                          // the shell's own link would leave the shell: the page goes in the frame
      go('/' + a.getAttribute('data-url'));
      closeTree();
    }
  });
  find.addEventListener('input', renderTree);
  find.addEventListener('keydown', function (e) {
    if (e.key === 'Escape' && find.value) { e.stopPropagation(); find.value = ''; renderTree(); }
    if (e.key === 'Enter') { var first = treeBody.querySelector('a[data-url]'); if (first) first.click(); }
  });
  function refreshProgress() {
    return fetch('/api/progress', { cache: 'no-store' }).then(function (r) { return r.json(); }).then(function (p) {
      var was = JSON.stringify(progress);
      progress = p || {};
      if (JSON.stringify(progress) !== was) renderTree();
    }).catch(function () {});
  }
  // the pages tick lessons themselves (Mark complete, a run's record): read again while the tree is in sight
  setInterval(function () { if (!document.hidden && (bodyEl.classList.contains('pinned') || tree.classList.contains('open'))) refreshProgress(); }, 4000);

  // --- Checks panel: open or closed, and its height, kept between runs of the app ---------------------------------------
  var panelBtn = document.getElementById('panel-btn');
  var chev = document.getElementById('panel-chev');
  var MIN_H = 120;
  function maxH() { return Math.max(MIN_H, panel.parentNode.clientHeight - 200); }   // the page keeps at least 200 px
  function setHeight(h) { panel.style.setProperty('--panel-h', Math.round(Math.min(maxH(), Math.max(MIN_H, h))) + 'px'); }
  function setOpen(open) {
    panel.classList.toggle('closed', !open);
    panelBtn.setAttribute('aria-expanded', String(open));
    panelBtn.setAttribute('aria-label', open ? 'Hide the Checks panel' : 'Show the Checks panel');
    chev.setAttribute('d', open ? 'm6.5 9.5 5.5 5.5 5.5-5.5' : 'm6.5 14.5 5.5-5.5 5.5 5.5');
    store('frg-hub-panel-open', open ? '1' : '0');
  }
  var savedH = parseInt(store('frg-hub-panel-h'), 10);
  // Not dragged yet: 30% of the window, 200 to 300 px (240 at 800 px high), so the lesson above stays readable; kept
  // so as the window changes size, until the panel is dragged.
  function defaultH() { return Math.min(300, Math.max(200, Math.round(innerHeight * 0.3))); }
  setHeight(savedH > 0 ? savedH : defaultH());
  setOpen(store('frg-hub-panel-open') !== '0');
  panelBtn.onclick = function () { setOpen(panel.classList.contains('closed')); };

  var resize = document.getElementById('resize');
  resize.addEventListener('pointerdown', function (e) {
    e.preventDefault();
    resize.setPointerCapture(e.pointerId);
    document.body.classList.add('dragging');
    var bottom = panel.getBoundingClientRect().bottom;
    function move(ev) { setHeight(bottom - ev.clientY); }
    function up() {
      resize.removeEventListener('pointermove', move);
      resize.removeEventListener('pointerup', up);
      resize.removeEventListener('pointercancel', up);
      document.body.classList.remove('dragging');
      store('frg-hub-panel-h', String(panel.getBoundingClientRect().height | 0));
    }
    resize.addEventListener('pointermove', move);
    resize.addEventListener('pointerup', up);
    resize.addEventListener('pointercancel', up);
  });
  window.addEventListener('resize', function () {
    var h = parseInt(getComputedStyle(panel).getPropertyValue('--panel-h'), 10);
    if (!(parseInt(store('frg-hub-panel-h'), 10) > 0)) setHeight(defaultH());
    else if (h > maxH()) setHeight(h);
    closeMenu();
    layoutTree();
  });

  // --- Checks panel: running a lesson's checks ------------------------------------------------------------------------
  // One run at a time (the app answers 409 to a second). The output is read every 250 ms from GET /hub/api/runs/<run>.
  // When it ends, the result comes from what the scripts recorded (GET /api/progress), as the page's own status box
  // reads it; a script that records nothing (fixit, judge, review, clean) is judged by its exit code.
  // What the page can run comes from GET /hub/api/lesson/<NN> (the files on disk) and, for warm-up fixits, from the
  // page's own markup (<div id="fixit-09a">): Lesson 11 warms up with 09a, so a fixit is never derived from the number.
  var $ = function (id) { return document.getElementById(id); };
  var pctx = $('pctx'), resultEl = $('result'), out = $('console'), pbody = $('panel-body'), closedRes = $('closed-result');
  var runSplit = $('run-split'), runBtn = $('run-btn'), modeBtn = $('mode-btn'), menu = $('mode-menu'), stopBtn = $('stop-btn'), chip = $('mode-chip');
  var kindBtns = $('kind-btns'), fixitBtns = $('fixit-btns'), openBtn = $('open-btn'), moreBtn = $('more-btn');
  var MODES = [
    { k: 'upto', label: 'Lesson N and the ones before', chip: 'Lessons: N and earlier', running: 'Running lessons N and earlier' },
    { k: 'one', label: 'Only Lesson N', chip: 'Only Lesson N', running: 'Running Lesson N' },
    { k: 'verbose', label: 'With file and line', note: 'Shows where each check failed. Does not tick the lesson.', chip: 'With file and line', running: 'Running Lesson N with file and line' },
    { k: 'sanitize', label: 'Memory check (slower)', note: 'Finds the line that wrote where it should not, after a crash.', chip: 'Memory check', running: 'Running Lesson N with the memory check' }
  ];
  var WORD = { upto: ' upto', one: '', verbose: ' verbose', sanitize: ' sanitize' };
  var CMD = window.FRGCmd;     // theme.js: a course command in this system's form
  var MORE = [
    { k: 'review', label: 'Review my code', note: 'clang-tidy reads your engine code and suggests changes. It fails nothing.', code: CMD('frg\\Review.bat') },
    { k: 'clean-dry', label: 'What Clean would remove', note: 'Lists the build output only; removes nothing.', code: CMD('clean.bat --dry-run') },
    { k: 'clean', label: 'Clean build output', note: 'Removes build folders and pictures. Your code and shader files stay.', code: CMD('clean.bat') }
  ];
  var ICONS = {
    check: '<path d="m5.5 12.5 4 4 9-9"/>', x: '<path d="m6.5 6.5 11 11M17.5 6.5l-11 11"/>',
    alert: '<circle cx="12" cy="12" r="8.5"/><path d="M12 7.5v5.5M12 16.2v.3"/>',
    open: '<path d="M13.5 4.5h6v6M19.5 4.5l-8 8M17.5 13.5v5a1 1 0 0 1-1 1h-11a1 1 0 0 1-1-1v-11a1 1 0 0 1 1-1h5"/>',
    play: '<path d="M8 5.8v12.4a.8.8 0 0 0 1.2.7l9.6-6.2a.8.8 0 0 0 0-1.4L9.2 5.1A.8.8 0 0 0 8 5.8z" fill="currentColor" stroke="none"/>',
    wrench: '<path d="M14.5 5.5a4 4 0 0 0 4.9 4.9l-8.8 8.8a2 2 0 0 1-2.8-2.8l8.8-8.8a4 4 0 0 0-2.1-2.1z"/>',
    file: '<path d="M6.5 3.5h7l4 4v13h-11zM13.5 3.5v4h4"/>'
  };
  function icon(name, cls) { return '<svg class="ic ' + (cls || '') + '" viewBox="0 0 24 24" aria-hidden="true">' + ICONS[name] + '</svg>'; }
  function esc(s) { return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;'); }
  function pad2(n) { return (n < 10 ? '0' : '') + n; }
  function stampOf(d) {   // the local time as Progress.hpp writes it: 2026-12-07T14:32:05
    return d.getFullYear() + '-' + pad2(d.getMonth() + 1) + '-' + pad2(d.getDate()) + 'T' + pad2(d.getHours()) + ':' + pad2(d.getMinutes()) + ':' + pad2(d.getSeconds());
  }
  function clock(ms) { var s = Math.max(0, Math.round(ms / 1000)); return Math.floor(s / 60) + ':' + pad2(s % 60); }
  function modeOf(k) { return MODES.filter(function (m) { return m.k === k; })[0] || MODES[0]; }
  function withN(text, num) { return text.replace(/N/g, pad2(num)); }
  // the page a run belongs to: a project's page with its name (they share one file)
  function pagePath() { var l = frameLocation(); return l ? l.pathname + (l.pathname === '/hub/project.html' ? l.search : '') : ''; }
  function projectOf() {
    var l = frameLocation();
    return l && l.pathname === '/hub/project.html' ? new URLSearchParams(l.search).get('name') || null : null;
  }
  function exportPage() { var l = frameLocation(); return !!l && l.pathname === '/hub/export.html'; }

  var mode = 'upto';
  var lesson = null;   // the page's lesson from the course's own index (FRG_SITE): {num, type, key}, or null
  var info = null;     // what that lesson can run (GET /hub/api/lesson/<NN>), once it has answered
  var fixits = [];     // the fixits the page shows, from its markup
  var appWindow = store('frg-hub-app-window') === '1';
  var run = null;      // the latest run this window started or found running
  var project = null;  // the project whose page is open (its name), or null
  var projectFiles = [];

  function lessonOf(w) {
    try {
      var items = w.FRG_SITE && w.FRG_SITE.items, here = w.location.pathname.slice(1);
      for (var i = 0; items && i < items.length; i++) if (items[i].url === here && items[i].kind === 'lesson') return items[i];
    } catch (e) {}
    return null;
  }
  function fixitsOf(d) {
    var ids = [];
    try {
      [].forEach.call(d.querySelectorAll('[id^="fixit-"]'), function (el) {
        var m = /^fixit-(\d{1,3}[a-z])$/.exec(el.id);
        if (m && ids.indexOf(m[1]) < 0) ids.push(m[1]);
      });
    } catch (e) {}
    return ids;
  }
  function hasEngine() { return !!lesson && (lesson.type === 'engine' || !!(info && info.engine)); }
  // The shader file for a lesson: the last one chosen (the app saves it in shader-files.json), else yours.frag (as
  // Lesson 02's page says).
  function shaderFileOf(num) { return shaders[pad2(num)] || 'yours.frag'; }
  function shaderFile() { return lesson ? shaderFileOf(lesson.num) : 'yours.frag'; }
  // A run as the panel's own button would ask for it: the shader file, the window switch and the engine's way included.
  function askFor(kind, id) {
    var ask = { kind: kind, id: String(id) };
    if (kind === 'shader') ask.file = shaderFile();
    if ((kind === 'app' || kind === 'project') && appWindow) ask.mode = 'window';
    if (kind === 'engine') ask.mode = mode;
    return ask;
  }
  var pendingAsk = null;   // a run Home asked for, started when its lesson's page has loaded
  // For the hub's own pages in the frame (same origin): Home's Run and Open, the setup page's badge update.
  window.FRGHub = {
    go: go,
    toast: toast,
    refreshSetup: refreshSetup,
    shaderFile: shaderFileOf,
    runAt: function (url, kind, id) { pendingAsk = { kind: kind, id: id }; go(url); },
    // the export page's check, started by POST /hub/api/export: its output shows in the panel
    watchRun: function (id, kind, command) {
      watch({ id: id, kind: kind, arg: '', num: 0, mode: '', file: '', command: command, page: pagePath(), start: Date.now() });
    }
  };
  function lessonFiles() {
    if (project) return projectFiles;
    if (!info) return [];
    var f = [];
    if (info.engine) f = f.concat(info.engine.files);
    (info.apps || []).forEach(function (a) { f = f.concat(a.files); });
    if (info.testing) f = f.concat(info.testing.files);
    if (info.shader) f.push(shaderFile());
    return f;
  }

  // The output: each whole line coloured by what it says, and "file(line)" from MSVC (or "file.frag:12" from the shader
  // compiler, "file.cpp:12:5" from GCC) made a link.
  var FILE_LINE = /([A-Za-z]:[\\/][^:*?"<>|()\r\n]*?\.(?:cpp|hpp|h|c|inl)|[\w.\\/-]+\.(?:cpp|hpp|h|c|inl))\((\d+)(?:,\d+)?\)|((?:[A-Za-z]:)?(?:[\w.\\/-]+|\/[^:*?"<>|()\r\n]*?)\.(?:frag|vert|comp|mesh|task|rgen|rmiss|rchit|rahit|rint|rcall|cpp|hpp|h|c|inl)):(\d+)(?::\d+)?/g;
  function lineClass(l) {
    var m;
    if (/^Lesson \d+ · |^Fixit \d+[a-z] - |^\[\d\/\d\] /.test(l)) return 'head';
    if (/^\s*(FAILED|CRASHED|FAIL)\b|^BUILD FAILED|\berror (C|LNK)\d+|: (fatal )?error: |undefined reference to|^ERROR: |Not yet\b/.test(l)) return 'failed';
    if (/^\s*waiting\b/.test(l)) return 'wait';
    if ((m = /^\s*(\d+) of (\d+) passing\./.exec(l))) return m[1] === m[2] ? 'sum-ok' : 'sum-fail';
    if (/^\s*PASS\b|All five stages passed/.test(l)) return 'sum-ok';
    return '';
  }
  function lineNode(l) {
    var span = document.createElement('span'), at = 0, m;
    span.className = 'cl ' + lineClass(l);
    FILE_LINE.lastIndex = 0;
    while ((m = FILE_LINE.exec(l))) {
      var file = m[1] || m[3], line = m[2] || m[4];
      span.appendChild(document.createTextNode(l.slice(at, m.index)));
      var a = document.createElement('a');
      a.className = 'out-link'; a.href = '#'; a.textContent = m[0];
      a.title = 'Open in VS Code';
      // TestEngine builds in frg\; every other script works from the course folder
      a.setAttribute('data-path', /^([A-Za-z]:|\/)/.test(file) || !run || run.kind !== 'engine' || !/\.(cpp|hpp|h|c|inl)$/.test(file) ? file : 'frg/' + file);
      a.setAttribute('data-line', line);
      span.appendChild(a);
      at = m.index + m[0].length;
    }
    span.appendChild(document.createTextNode(l.slice(at) + '\n'));
    return span;
  }
  function addOutput(text) {
    if (!text) return;
    run.text += text;    // kept whole, to show it again after a page without this run was open
    appendLines(text);
  }
  // The panel draws the last MAX_LINES lines only. A whole engine run is far below it; 8 MB of short lines would be
  // some 100 000 lines, and that many in the page makes it slow. run.text still keeps the whole output.
  var MAX_LINES = 5000;
  function appendLines(text) {
    var stick = out.scrollTop + out.clientHeight >= out.scrollHeight - 24;
    var lines = (run.partial + text).split('\n');
    run.partial = lines.pop();
    var frag = document.createDocumentFragment(), skip = lines.length - MAX_LINES;
    lines.forEach(function (l, i) {
      l = l.replace(/\r$/, '');
      var h = /^Lesson (\d+) · /.exec(l);
      if (h) run.suites.push({ num: +h[1], fail: false });
      else if (run.suites.length && /^\s*(FAILED|CRASHED|waiting)\b/.test(l)) run.suites[run.suites.length - 1].fail = true;
      if (i >= skip) frag.appendChild(lineNode(l));
    });
    out.insertBefore(frag, run.tail);
    var note = out.querySelector('.cut'), extra = out.childElementCount - (note ? 1 : 0) - MAX_LINES;
    if (extra > 0 || skip > 0) {
      if (!note) {
        note = document.createElement('span');
        note.className = 'cl sub cut';
        note.textContent = 'Only the last ' + MAX_LINES + ' lines are shown here.\n';
        out.insertBefore(note, out.firstChild);
      }
      for (; extra > 0; extra--) out.removeChild(note.nextElementSibling);
    }
    run.tail.data = run.partial.replace(/\r$/, '');
    if (stick) out.scrollTop = out.scrollHeight;
  }
  function clearOutput(message) {
    out.textContent = '';
    out.classList.toggle('empty', !!message);
    if (message) { var p = document.createElement('p'); p.textContent = message; out.appendChild(p); }
  }

  function watch(r) {
    run = r;
    r.next = 0; r.partial = ''; r.text = ''; r.suites = []; r.done = false;
    r.start = r.start || Date.now();
    r.stamp = stampOf(new Date(r.start - 2000));
    clearOutput('');
    r.tail = document.createTextNode('');
    out.appendChild(r.tail);
    render();
    poll(r);
  }
  function poll(r) {
    if (run !== r) return;
    fetch('/hub/api/runs/' + r.id + '?from=' + r.next, { cache: 'no-store' }).then(function (res) {
      return res.ok ? res.json() : { done: true, lost: true };
    }).then(function (v) {
      if (run !== r) return;
      if (v.text) addOutput(v.text);
      if (v.next !== undefined) r.next = v.next;
      if (!v.done) { renderTitle(); setTimeout(function () { poll(r); }, 250); return; }
      if (r.partial) addOutput('\n');
      r.done = true; r.exit = v.exit; r.stopped = v.stopped; r.lost = v.lost; r.picture = !!v.picture; r.end = Date.now();
      fetch('/api/progress', { cache: 'no-store' }).then(function (x) { return x.json(); }).catch(function () { return {}; }).then(function (p) {
        progress = p || {};
        renderTree();
        if (r.kind === 'setup') refreshSetup();
        if (run !== r) return;
        r.results = (p && p.results) || {};
        render();
      });
    }).catch(function () { setTimeout(function () { poll(r); }, 1000); });
  }

  // ask: {kind, id?, mode?, file?}, one line of the runner's table
  function startRun(ask, from) {
    if (from) from.disabled = true;
    post('/hub/api/run', ask).then(function (r) {
      if (from) from.disabled = false;
      if (!r.ok) { toast(r.error || 'Could not start the check.'); return; }
      watch({ id: r.run, kind: ask.kind, arg: ask.id || '', num: parseInt(ask.id, 10) || 0, mode: ask.mode || '', file: ask.file || '',
              command: r.command, page: pagePath(), start: Date.now() });
      stopBtn.focus();
    });
  }
  runBtn.onclick = function () {
    if (!hasEngine()) return;
    startRun({ kind: 'engine', id: String(lesson.num), mode: mode }, runBtn);
  };
  stopBtn.onclick = function () {
    stopBtn.disabled = true;
    post('/hub/api/stop', {}).then(function (r) {
      stopBtn.disabled = false;
      if (!r.ok) toast(r.error || 'Could not stop it.');
    });
  };
  // The buttons render() makes: shader, apps, judge, fixits, the shader file and the window switch.
  panel.addEventListener('click', function (e) {
    var b = e.target.closest('button[data-kind]');
    if (b) {
      startRun(askFor(b.getAttribute('data-kind'), b.getAttribute('data-id') || ''), b);
      return;
    }
    if (e.target.closest('#app-window')) {
      appWindow = !appWindow;
      store('frg-hub-app-window', appWindow ? '1' : '0');
      render();
      return;
    }
    if (e.target.closest('#shader-file')) {
      var asked = lesson;
      post('/hub/api/browse-shader', { lesson: pad2(asked.num) }).then(function (r) {   // the app saves the choice at once
        if (!r.ok) { toast(r.error || 'Could not open the file picker.'); return; }
        if (r.file) shaders[pad2(asked.num)] = r.file;
        if (r.file && lesson === asked) render();
      });
    }
  });

  // One menu at a time, above the button that opened it: how to run the tests, the files to open, more checks.
  var menuFrom = null;
  function closeMenu() {
    if (menu.hidden) return;
    menu.hidden = true;
    if (menuFrom) menuFrom.setAttribute('aria-expanded', 'false');
    menuFrom = null;
  }
  function openMenu(btn, label, html) {
    if (menuFrom === btn) { closeMenu(); return; }
    closeMenu();
    menu.innerHTML = html;
    menu.setAttribute('aria-label', label);
    menu.hidden = false;
    var b = btn.getBoundingClientRect();
    menu.style.left = Math.max(8, Math.min(b.left, innerWidth - menu.offsetWidth - 8)) + 'px';
    menu.style.bottom = (innerHeight - b.top + 6) + 'px';
    btn.setAttribute('aria-expanded', 'true');
    menuFrom = btn;
    (menu.querySelector('[aria-checked="true"]') || menu.querySelector('button')).focus();
  }
  function item(attr, value, label, note, code, checked) {
    var radio = checked !== undefined;
    return '<button type="button" role="' + (radio ? 'menuitemradio' : 'menuitem') + '" class="menu-item" ' + attr + '="' + esc(value) + '"' +
      (radio ? ' aria-checked="' + checked + '"' : '') + '><span class="menu-check">' + (checked ? icon('check') : '') + '</span>' +
      '<span class="menu-text"><span class="menu-label">' + esc(label) + '</span>' + (note ? '<span class="menu-note">' + esc(note) + '</span>' : '') +
      (code ? '<code>' + esc(code) + '</code>' : '') + '</span></button>';
  }
  modeBtn.onclick = function (e) {
    e.stopPropagation();
    openMenu(modeBtn, 'How to run the tests', MODES.map(function (m) {
      return item('data-mode', m.k, withN(m.label, lesson.num), m.note, CMD('frg\\TestEngine.bat ') + lesson.num + WORD[m.k], m.k === mode);
    }).join(''));
  };
  openBtn.onclick = function (e) {
    e.stopPropagation();
    var files = lessonFiles();
    openMenu(openBtn, 'Open in VS Code', (files.length > 1 ? item('data-open', '*', 'All ' + files.length + ' files', 'Each opens in VS Code.') : '') +
      files.map(function (f) { return item('data-open', f, f.split('/').pop(), f); }).join(''));
  };
  moreBtn.onclick = function (e) {
    e.stopPropagation();
    openMenu(moreBtn, 'More checks', MORE.map(function (m) { return item('data-more', m.k, m.label, m.note, m.code); }).join(''));
  };
  menu.onclick = function (e) {
    var it = e.target.closest('.menu-item');
    if (!it) return;
    var from = menuFrom;
    closeMenu();
    if (it.hasAttribute('data-mode')) { mode = it.getAttribute('data-mode'); render(); runBtn.focus(); return; }
    if (it.hasAttribute('data-open')) {
      var f = it.getAttribute('data-open'), files = f === '*' ? lessonFiles() : [f];
      files.reduce(function (p, x) { return p.then(function (ok) { return ok && post('/hub/api/open', { path: x }).then(function (r) {
        if (!r.ok) toast(r.error || 'Could not open it in VS Code.');
        return r.ok;
      }); }); }, Promise.resolve(true));
      if (from) from.focus();
      return;
    }
    var k = it.getAttribute('data-more');
    startRun(k === 'review' ? { kind: 'review' } : { kind: 'clean', mode: k === 'clean-dry' ? 'dry' : '' });
  };
  document.addEventListener('click', function (e) { if (!menu.contains(e.target)) closeMenu(); });
  document.addEventListener('keydown', function (e) { if (e.key === 'Escape' && !menu.hidden) { var f = menuFrom; closeMenu(); if (f) f.focus(); } });

  // [open] and file(line) links in the panel
  panel.addEventListener('click', function (e) {
    var a = e.target.closest('a[data-path]');
    if (!a) return;
    e.preventDefault();
    var p = a.getAttribute('data-path'), find = a.getAttribute('data-find');
    if (!find) { openFile(p, +a.getAttribute('data-line') || undefined); return; }
    // the line of the file that says where the code goes (the course serves its own files, so read it from there)
    fetch('/' + p.split(/[\\\/]/).map(encodeURIComponent).join('/'), { cache: 'no-store' })
      .then(function (r) { return r.ok ? r.text() : ''; }).catch(function () { return ''; })
      .then(function (t) { var i = t.split('\n').findIndex(function (l) { return l.indexOf(find) >= 0; }); openFile(p, i >= 0 ? i + 1 : undefined); });
  });

  // --- what the panel shows --------------------------------------------------------------------------------------------
  function renderTitle() {
    var t = resultEl.querySelector('.r-title.running span:last-child');
    if (t && run) t.textContent = 'Running · ' + clock(Date.now() - run.start);
  }
  function openLink(path, line, label) {
    return '<a class="open-link" href="#" data-path="' + esc(path) + '"' + (line ? ' data-line="' + esc(line) + '"' : '') +
      ' title="Open ' + esc(path) + (line ? ', line ' + esc(line) : '') + ' in VS Code">' + icon('open') + '<span>' + esc(label) + '</span></a>';
  }
  function baseName(p) { return String(p).split(/[\\/]/).pop(); }
  function fresh(r, key) { var x = r.results && r.results[key]; return x && typeof x.time === 'string' && x.time >= r.stamp ? x : null; }
  function tookAt(r) {
    var took = 'took ' + clock(r.end - r.start).replace(/^0:(\d\d)$/, function (s, n) { return +n + ' s'; });
    return 'Today at ' + new Date(r.end).toTimeString().slice(0, 5) + ' · ' + took;
  }
  // A record's failures by short name; [open] goes to the line that failed, or, for a test still waiting for a function,
  // to the file where that function is written ("waiting for X, in Core/UniqueHandle.hpp", as tools/MissingReport.cpp
  // names it: a header under frg/include/, or src/... under frg/).
  function failItems(x, prefix) {
    return (x.errors || []).map(function (e) {
      var w = /, in ([\w\/.-]+\.(?:hpp|h|cpp))$/.exec((e.detail || '').split('\n')[0]);
      var where = w && (/^src\//.test(w[1]) ? 'frg/' + w[1] : 'frg/include/' + w[1]);
      var link = e.file ? openLink(e.file, e.line, baseName(e.file) + (e.line ? ':' + e.line : ''))
        : where ? openLink(where, 0, baseName(where)).replace('<a ', '<a data-find="YOUR IMPLEMENTATION GOES HERE" ') : '';
      var first = (e.detail || '').split('\n')[0];
      var detail = first && (/^waiting for /.test(first) || x.kind !== 'engine') ? '<span class="rf-detail">' + esc(first) + '</span>' : '';
      return '<li><span class="rf-name">' + esc(prefix) + esc(e.title) + '</span>' + detail + link + '</li>';
    }).join('');
  }

  // The result of a finished engine run, from the records it wrote (each record's time is after the run started).
  function finishedEngine(r) {
    var fresh = Object.keys(r.results || {}).filter(function (k) {
      var x = r.results[k];
      return /^engine-\d+$/.test(k) && x && typeof x.time === 'string' && x.time >= r.stamp;
    }).map(function (k) { return r.results[k]; }).sort(function (a, b) { return a.lesson - b.lesson; });
    var mine = fresh.filter(function (x) { return x.lesson === r.num; })[0];
    var at = tookAt(r);
    if (!mine) {
      if (r.mode === 'verbose') {
        return { cls: r.exit === 0 ? 'pass' : 'fail', title: r.exit === 0 ? 'Lesson ' + pad2(r.num) + ': every check passes' : 'Lesson ' + pad2(r.num) + ': some checks fail',
                 text: at + ' · a run with file and line records nothing, so the page keeps its last result. The output shows each check\'s file and line.' };
      }
      if (r.exit === 0) return { cls: '', title: 'Finished', text: at + ' · nothing new was recorded.' };
      return { cls: 'fail', title: 'The tests did not run', text: at + ' · exit code ' + r.exit + '. The output says why: a build error names its file and line.' };
    }
    var total = mine.passed + mine.failed, pass = mine.status === 'pass';
    var others = fresh.filter(function (x) { return x !== mine; });
    var bad = others.filter(function (x) { return x.status !== 'pass'; });
    var before = !others.length ? '' : bad.length ? ' · ' + (bad.length === 1 ? 'Lesson ' : 'Lessons ') + bad.map(function (x) { return pad2(x.lesson); }).join(', ') + ' fail' + (bad.length === 1 ? 's' : '') + ' too'
      : ' · the lessons before all pass';
    var res = { cls: pass ? 'pass' : 'fail', title: 'Lesson ' + pad2(r.num) + ': ' + mine.passed + ' of ' + total + ' pass',
                text: at + (pass ? ' · Lesson ' + pad2(r.num) + ' is complete. The page shows it.' : before) };
    if (pass) {
      res.list = '<ol class="r-suites" aria-label="Lessons in this run">' + fresh.map(function (x, i) {
        var ok = x.status === 'pass';
        // escaped too: the numbers come from the records' files, not from the app
        return '<li style="--i:' + i + '">' + icon(ok ? 'check' : 'x', ok ? 'pass' : 'fail') + '<span class="rs-name">Lesson ' + esc(pad2(x.lesson)) + '</span>' +
          '<span class="rs-txt">' + esc(ok ? 'all ' + x.passed + ' pass' : x.passed + ' of ' + (x.passed + x.failed)) + '</span></li>';
      }).join('') + '</ol>';
      return res;
    }
    var failing = [mine].concat(bad), many = failing.length > 1;
    res.list = '<ul class="r-fails" aria-label="Failing tests">' + failing.map(function (x) {
      return failItems(x, many ? 'Lesson ' + pad2(x.lesson) + ' · ' : '');
    }).join('') + '</ul>';
    return res;
  }

  // What a run is, in words: "Lesson 02's shader", "App 56a", "Fixit 09a", ...
  function nameOf(r) {
    return r.kind === 'shader' ? 'Lesson ' + pad2(r.num) + '\'s shader' : r.kind === 'app' ? 'App ' + r.arg : r.kind === 'fixit' ? 'Fixit ' + r.arg
      : r.kind === 'judge' ? 'Your tests for Lesson ' + pad2(r.num) : r.kind === 'review' ? 'The review' : r.kind === 'clean' ? (r.mode === 'dry' ? 'What Clean would remove' : 'Clean')
      : r.kind === 'setup' ? 'The setup check' : r.kind === 'gpu' ? 'The GPU check' : r.kind === 'project' ? 'Project ' + r.arg
      : r.kind === 'export' ? 'The export\'s check' : 'The check';
  }
  // The result of any other run: its record if it wrote one (shader-NN, app-NNx), else its exit code.
  function finishedOther(r) {
    var at = tookAt(r), name = nameOf(r);
    var key = r.kind === 'shader' ? 'shader-' + pad2(r.num) : r.kind === 'app' ? 'app-' + pad2(r.num) + r.arg.replace(/^\d+/, '') : '';
    var rec = key && fresh(r, key);
    if (rec) {
      var pass = rec.status === 'pass', total = (rec.passed || 0) + (rec.failed || 0);
      return { cls: pass ? 'pass' : 'fail', title: name + ': ' + (total ? rec.passed + ' of ' + total + ' pass' : pass ? 'passes' : 'does not pass yet'),
               text: at + (pass ? ' · the page shows it.' : ' · the output says what to look at.'),
               list: pass ? '' : '<ul class="r-fails" aria-label="Failing checks">' + failItems(rec, '') + '</ul>' };
    }
    if (r.kind === 'review' || r.kind === 'clean' || r.kind === 'setup' || r.kind === 'gpu') {
      return { cls: r.exit === 0 ? 'pass' : 'fail', title: name + (r.exit === 0 ? ': finished' : ': ended with exit code ' + r.exit),
               text: at + (r.kind === 'review' ? ' · suggestions only: none of them fails a test.' : r.mode === 'dry' ? ' · nothing was removed.'
                 : r.kind === 'clean' ? ' · your code and shader files were not touched.' : ' · the setup page shows what it found.') };
    }
    if (r.kind === 'project') {   // nothing is graded: built and ran, or where it stopped
      return r.exit === 0 ? { cls: 'pass', title: name + ': built and ran', text: at + ' · its log and picture are in ' + CMD('Projects\\' + r.arg + '\\Output\\RunProject') + '.' }
        : { cls: 'fail', title: name + ': did not run to the end', text: at + ' · exit code ' + r.exit + '. The output says where it stopped: a build error names its file and line.' };
    }
    if (r.kind === 'export') {
      return r.exit === 0 ? { cls: 'pass', title: 'The export builds and runs', text: at + ' · it is copied to the folder you chose: the page above says where.' }
        : { cls: 'fail', title: 'The export did not build', text: at + ' · exit code ' + r.exit + '. Nothing was copied; the output says why.' };
    }
    if (r.exit === 0) return { cls: 'pass', title: name + ': passes', text: at + (r.kind === 'fixit' || r.kind === 'judge' ? ' · this check records nothing; the output is the result.' : '') };
    return { cls: 'fail', title: name + ': not yet', text: at + ' · exit code ' + r.exit + '. The output says why.' };
  }

  // "Yours" beside the lesson's finished picture (the first in the page's "What you will have at the end"; for an app,
  // the one named after it). A picture to compare by eye: the spec decides pass or fail.
  function picturesHtml(r) {
    if (!r.picture) return '';
    var ref = '';
    try {
      var imgs = [].slice.call(frame.contentDocument.querySelectorAll('.outcome-box figure.render img'));
      var named = r.kind === 'app' && imgs.filter(function (i) { return (i.getAttribute('src') || '').indexOf(r.arg) >= 0; })[0];
      if (r.kind !== 'fixit' && imgs.length) ref = (named || imgs[0]).src;
    } catch (e) {}
    return '<div class="r-pics"><figure><img src="/hub/api/picture/' + r.id + '" alt="Your picture, from this run"><figcaption>Yours</figcaption></figure>' +
      (ref ? '<figure><img src="' + esc(ref) + '" alt="The lesson\'s finished picture"><figcaption>The lesson\'s finished picture</figcaption></figure>' : '') +
      '</div>' + (ref ? '<p class="r-text">To compare by eye: the checks decide pass or fail.</p>' : '');
  }

  // The buttons for what this page can run (not while a run is going: Stop is the only action then).
  var WINDOW_BTN = '<button type="button" class="btn quiet" id="app-window" aria-pressed="AP" title="Built with GLFW and shown in a window while it draws">In a window</button>';
  function kindButtonsHtml() {
    if (project) {
      return '<button type="button" class="btn primary" data-kind="project" data-id="' + esc(project) + '">' + icon('play') + '<span>Build and run</span></button>' +
        WINDOW_BTN.replace('AP', appWindow);
    }
    if (!lesson || !info) return '';
    var h = '';
    if (info.shader) {
      h += '<button type="button" class="btn primary" data-kind="shader" data-id="' + lesson.num + '">' + icon('play') + '<span>Check shader</span></button>' +
        '<button type="button" class="btn quiet file-chip" id="shader-file" title="Choose another shader file">' + icon('file') + '<span>' + esc(shaderFile()) + '</span></button>';
    }
    (info.apps || []).forEach(function (a) {
      h += '<button type="button" class="btn primary" data-kind="app" data-id="' + esc(a.id) + '">' + icon('play') + '<span>Run app ' + esc(a.id) + '</span></button>';
    });
    if ((info.apps || []).length) h += WINDOW_BTN.replace('AP', appWindow);
    if (info.testing) h += '<button type="button" class="btn primary" data-kind="judge" data-id="' + lesson.num + '">' + icon('play') + '<span>Judge my tests</span></button>';
    return h;
  }
  function whatRuns() {
    var c = [];
    if (project) return [CMD('RunProject.bat ') + project + (appWindow ? ' window' : '')];
    if (exportPage()) return [CMD('build.bat') + ' check, in the export\'s own folder'];
    if (hasEngine()) c.push(chip.title);
    if (info && info.shader) c.push(CMD('shadertool.bat') + ' --file "' + shaderFile() + '" --check ' + info.shader.spec + ' --verbose');
    (info && info.apps || []).forEach(function (a) { c.push(CMD('RunApps.bat ') + a.id + (appWindow ? ' window' : '')); });
    if (info && info.testing) c.push(CMD('JudgeTests.bat ') + lesson.num);
    fixits.forEach(function (f) { c.push(CMD('FixIt.bat ') + f); });
    return c;
  }
  function kindsText() {
    var k = [];
    if (project) return 'your project';
    if (exportPage()) return 'its check';
    if (hasEngine()) k.push('engine tests');
    if (info && info.shader) k.push('shader');
    if (info && info.apps && info.apps.length) k.push('apps');
    if (info && info.testing) k.push('testing');
    return k.join(', ');
  }

  function render() {
    var running = run && !run.done;
    var r = run && (running || run.page === null || run.page === pagePath()) ? run : null;
    var engine = hasEngine(), kinds = kindsText();
    var any = !!kinds || fixits.length > 0;
    pbody.classList.toggle('with-result', !!r || any);
    pctx.textContent = project ? 'Project ' + project : exportPage() ? 'Export' : lesson && kinds ? 'Lesson ' + pad2(lesson.num) + ' · ' + kinds : '';
    runSplit.hidden = !engine || running;
    stopBtn.hidden = !running;
    kindBtns.innerHTML = running ? '' : kindButtonsHtml();
    fixitBtns.innerHTML = running ? '' : fixits.map(function (f) {
      return '<button type="button" class="btn" data-kind="fixit" data-id="' + f + '" title="' + CMD('FixIt.bat ') + f + '">' + icon('wrench') + '<span>Run fixit ' + f + '</span></button>';
    }).join('');
    openBtn.hidden = running || !lessonFiles().length;
    moreBtn.hidden = running;
    var engineRun = running && r.kind === 'engine';
    chip.hidden = !(running || engine);
    if (engineRun || (!running && engine)) {
      var m = modeOf(running ? r.mode : mode), num = running ? r.num : lesson.num;
      chip.textContent = withN(running ? m.running : m.chip, num);
      chip.title = running ? r.command : CMD('frg\\TestEngine.bat ') + num + WORD[m.k];
    } else if (running) {
      chip.textContent = 'Running: ' + nameOf(r).replace(/^\w/, function (c) { return c.toLowerCase(); });
      chip.title = r.command;
    }
    closedRes.className = 'closed-result';
    closedRes.innerHTML = '';
    if (!r) {
      if (!any) {
        closeMenu();
        clearOutput('This page has no checks of its own. Review my code and Clean are under the … button.');
        return;
      }
      clearOutput('The output appears here while a check runs.');
      resultEl.className = 'result idle';
      var what = whatRuns();
      resultEl.innerHTML = '<p class="r-title">' + (lesson ? 'No run yet for Lesson ' + pad2(lesson.num) : 'No run yet') + '</p>' +
        '<p class="r-text">' + (project ? 'Build and run builds your framework and this project, then runs it: offscreen, or in a window until you close it. Nothing here is graded.'
          : exportPage() ? 'Export builds the export in a folder of its own and runs its first app. Its output shows here.' : engine ?'Run tests builds your engine, then checks Lesson ' + pad2(lesson.num) + (mode === 'upto' ? ' and the lessons before it' : '') +
        '. The tests record the result in the course folder, and the page shows it.' : 'Each button runs one of the course\'s scripts. The output shows here, and the result beside it.') + '</p>' +
        (what.length ? '<p class="r-cmd"><span>What runs</span>' + what.map(function (c) { return '<code>' + esc(c) + '</code>'; }).join('') + '</p>' : '');
      return;
    }
    if (r.tail.parentNode !== out) {   // another page's message took the output's place: show the run's output again
      clearOutput('');
      out.appendChild(r.tail);
      r.partial = ''; r.suites = [];
      appendLines(r.text);
    }
    if (running) {
      resultEl.className = 'result running';
      var rows = r.kind !== 'engine' ? '' : r.suites.map(function (s, i) {
        var last = i === r.suites.length - 1;
        var ic = last ? '<span class="spin" aria-hidden="true"></span>' : icon(s.fail ? 'x' : 'check', s.fail ? 'fail' : 'pass');
        return '<li class="' + (last ? 'run' : '') + '">' + ic + '<span class="rs-name">Lesson ' + pad2(s.num) + '</span><span class="rs-txt">' +
          (last ? 'running…' : s.fail ? 'fails' : 'passes') + '</span></li>';
      }).join('');
      var doing = r.kind === 'engine' ? 'Building, then each lesson in turn. A lesson with no FAILED line has passed.'
        : r.kind === 'app' ? 'Five stages: the framework, the app, its shaders, the run, the picture.' + (r.mode === 'window' ? ' A window opens while it draws.' : '')
        : r.kind === 'shader' ? 'Compiling ' + r.file + ', drawing it, then the spec\'s checks.'
        : r.kind === 'project' ? 'Three stages: the framework, the project, the run.' + (r.mode === 'window' ? ' A window opens: close it to end the run.' : '')
        : r.kind === 'export' ? 'CMake builds FRG and the apps, installs FRG, then the first app runs for three frames.'
        : nameOf(r) + ': the output shows each stage.';
      resultEl.innerHTML = '<p class="r-title running"><span class="spin" aria-hidden="true"></span><span>Running · ' + clock(Date.now() - r.start) + '</span></p>' +
        '<p class="r-text">' + esc(doing) + '</p>' + (rows ? '<ol class="r-suites">' + rows + '</ol>' : '');
      return;
    }
    if (!r.results) { resultEl.className = 'result'; resultEl.innerHTML = '<p class="r-title">Reading the result…</p>'; return; }
    var f = r.stopped ? { cls: '', title: 'Stopped after ' + clock(r.end - r.start), text: 'The run was stopped. Nothing it had not recorded yet is kept.' }
      : r.lost ? { cls: '', title: 'The run is not known', text: 'FRG Hub keeps only its latest run. Press Run to start again.' }
      : r.kind === 'engine' ? finishedEngine(r) : finishedOther(r);
    resultEl.className = 'result ' + (f.cls === 'pass' ? 'passed' : f.cls === 'fail' ? 'failed' : 'ended');
    resultEl.innerHTML = '<p class="r-title ' + f.cls + '">' + (f.cls ? icon(f.cls === 'pass' ? 'check' : 'alert') : '') + '<span>' + esc(f.title) + '</span></p>' +
      '<p class="r-text">' + esc(f.text) + '</p>' + (r.stopped || r.lost ? '' : picturesHtml(r)) + (f.list || '');
    // the pictures and their captions in sight, also in a low panel (the result column scrolls on its own)
    var pics = resultEl.querySelector('.r-pics');
    if (pics) {
      var below = pics.getBoundingClientRect().bottom - resultEl.getBoundingClientRect().bottom + 12;
      if (below > 0) resultEl.scrollTop += below;
    }
    closedRes.className = 'closed-result ' + f.cls;
    closedRes.innerHTML = (f.cls ? icon(f.cls === 'pass' ? 'check' : 'alert') : '') + '<span>' + esc(f.title) + '</span>';
  }
  render();
})();
