/*
 * course-ui.js — the course's shared interface.
 *
 *   status    a panel under each lesson's title: green, red with its errors, or a
 *             "Mark complete" button; the same state in the toolbar, the Hub and the map
 *   toolbar   Ctrl+K (or the ☰ button): search every page, and the whole site as a tree
 *   hub       HUB.html: every lesson, its state, and your code as it was when it passed
 *   session   where you are, so OpenCourse can bring you back
 *
 * Opened through OpenCourse, it talks to the course server and updates live. Opened as a
 * file it still works: ticks are kept in this browser, and the tools' results are not seen.
 */
(function () {
  'use strict';
  var SITE = window.FRG_SITE || { items: [], docs: [], parts: {} };
  var S = window.FRGStatus;
  var SERVER = /^(https?|frg):$/.test(location.protocol);   // OpenCourse, or FRG Hub (frg: on Linux)
  var ROOT = (function () {
    var s = document.querySelector('script[src$="course-ui.js"]');
    return s ? s.src.replace(/assets\/course-ui\.js(\?.*)?$/, '') : '';
  })();
  var progress = { results: {}, manual: {}, session: {} };
  var lastJson = '';

  // --- small helpers ----------------------------------------------------------
  function esc(s) {
    return String(s == null ? '' : s).replace(/[&<>"']/g, function (c) {
      return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c];
    });
  }
  function el(tag, cls, html) { var e = document.createElement(tag); if (cls) e.className = cls; if (html != null) e.innerHTML = html; return e; }
  function url(rel) { return ROOT + rel; }
  function here() {
    var h = location.href.split('#')[0].split('?')[0];
    return h.indexOf(ROOT) === 0 ? decodeURIComponent(h.slice(ROOT.length)) : '';
  }
  function when(t) { return t ? String(t).replace('T', ' ').slice(0, 16) : ''; }
  function vscode(path, line) { return 'vscode://file/' + encodeURI(path) + (line ? ':' + line : ''); }
  function itemFor(rel) { for (var i = 0; i < SITE.items.length; ++i) if (SITE.items[i].url === rel) return SITE.items[i]; return null; }
  function keyForStem(stem) {
    var m = /^(\d+)-/.exec(stem); if (m) return 'L' + S.pad(+m[1]);
    m = /^M(\d+)-/.exec(stem); return m ? 'M' + (+m[1]) : null;
  }
  function itemByKey(k) { for (var i = 0; i < SITE.items.length; ++i) if (SITE.items[i].key === k) return SITE.items[i]; return null; }
  function rerun(item, kind, app) {
    var n = S.pad(item.num);
    return window.FRGOsText(kind === 'engine' ? 'frg\\TestEngine.bat ' + item.num + ' upto'
      : kind === 'app' || kind === 'app1' ? 'RunApps.bat ' + item.num + (app || '')
      : 'shadertool.bat <your shader> --check shader-specs/lesson' + n + '.spec');
  }
  var KIND = { engine: 'tests', app: 'apps', app1: 'app', shader: 'shader spec' };
  // An app lesson's two apps are reported one by one, by their folder's name: "app 56a".
  function kindLabel(item, c) { return c.kind === 'app' ? 'app ' + S.pad(item.num) + c.app : KIND[c.kind]; }

  // --- progress: from the server, or this browser -------------------------------
  function localManual() { try { return JSON.parse(localStorage.getItem('frg-manual') || '{}'); } catch (e) { return {}; } }
  function load(then) {
    if (!SERVER) { progress = { results: {}, manual: localManual(), session: {} }; then(true); return; }
    fetch(url('api/progress'), { cache: 'no-store' }).then(function (r) { return r.text(); }).then(function (t) {
      try { progress = JSON.parse(t); } catch (e) { then(false); return; }
      // Only results and ticks count as a change. The session is saved as you scroll, and
      // counting it made everything re-render every few seconds.
      var sig = JSON.stringify([progress.results, progress.manual]);
      var changed = sig !== lastJson; lastJson = sig;
      then(changed);
    }).catch(function () { then(false); });
  }
  function mark(key, done) {
    var body = { done: done, time: new Date().toISOString().slice(0, 19) };
    if (!SERVER) {
      var m = localManual(); if (done) m[key] = body; else delete m[key];
      try { localStorage.setItem('frg-manual', JSON.stringify(m)); } catch (e) {}
      load(function () { renderAll(); });
      return;
    }
    fetch(url('api/mark/' + key), { method: 'POST', body: JSON.stringify(body) }).then(function () { load(function () { renderAll(); }); });
  }

  // --- the status panel on a lesson or maths page --------------------------------
  function errorsHtml(item, checks) {
    return checks.map(function (c) {
      var r = c.record, errs = (r && r.errors) || [];
      var list = errs.slice(0, 12).map(function (e) {
        var where = e.file ? ' <a class="frg-vscode" href="' + esc(vscode(e.file, e.line)) + '">open in VS Code' + (e.line ? ' at line ' + e.line : '') + '</a>' : '';
        return '<li><strong>' + esc(e.title) + '</strong>' + where + (e.detail ? '<pre>' + esc(e.detail) + '</pre>' : '') + '</li>';
      }).join('');
      var more = errs.length > 12 ? '<li>… and ' + (errs.length - 12) + ' more — the command shows them all.</li>' : '';
      return '<div class="frg-errblock"><div class="frg-errhead">' + esc(kindLabel(item, c)) + ': ' + (c.kind === 'app' ? 'not passing' : (r ? r.failed : 0) + ' failing') + ', last run ' + esc(when(r && r.time)) + '</div>' +
             '<ul>' + list + more + '</ul><div class="frg-rerun">Rerun: <code>' + esc(rerun(item, c.kind, c.app)) + '</code></div></div>';
    }).join('');
  }
  function renderPanel() {
    var item = itemFor(here());
    if (!item) return;
    var main = document.querySelector('main'), h1 = main && main.querySelector('h1');
    if (!h1) return;
    var box = document.getElementById('frg-status');
    if (!box) { box = el('div'); box.id = 'frg-status'; h1.parentNode.insertBefore(box, h1.nextSibling); }
    var st = S.stateOf(item, progress);
    var reqs = item.requires.length ? item.requires.map(function (k) { return KIND[k]; }).join(' and ') : '';
    // "your tests pass", "your shader spec passes": the verb agrees with what is named
    var passVerb = (item.requires.length > 1 || item.requires[0] === 'engine' || item.requires[0] === 'app') ? ' pass' : ' passes';   // app1: one app, passes
    var html;
    if (st.state === 'red') {
      html = '<div class="frg-line"><span class="frg-dot red"></span><strong>Passed on ' + esc(when(st.passedAt)) + ', but the latest run failed.</strong> Still ticked — fix it and rerun to turn it green.</div>' +
             errorsHtml(item, st.broken);
    } else if (st.state === 'green') {
      html = '<div class="frg-line"><span class="frg-dot green"></span><strong>Complete</strong> — ' +
             (st.auto ? 'your ' + esc(reqs) + ' passed on ' + esc(when(st.passedAt)) : 'marked on ' + esc(when(st.passedAt))) +
             '. <a href="' + esc(url('HUB.html#' + item.key)) + '">Your code in the Hub</a>' +
             (st.marked && !st.auto ? ' <button type="button" class="frg-btn" data-unmark>Unmark</button>' : '') + '</div>';
    } else {
      html = '<div class="frg-line"><span class="frg-dot"></span>' +
             (reqs ? 'Ticks itself when your ' + esc(reqs) + passVerb + (SERVER ? '' : ' — open the course with OpenCourse to see results') + ', or ' : 'Nothing to run here — ') +
             '<button type="button" class="frg-btn" data-mark>Mark complete</button></div>' +
             (st.failing.length ? '<div class="frg-sub">Your latest run is not passing yet:</div>' + errorsHtml(item, st.failing) : '');
    }
    // A git pull changed the tests or spec a result was judged against: it may no longer hold.
    html += st.stale.map(function (c) {
      return '<div class="frg-sub">The course has changed the ' + esc(kindLabel(item, c)) + (c.kind === 'app' ? '\'s checks' : '') +
             ' since your run on ' + esc(when(c.record.time)) + '. Run <code>' + esc(rerun(item, c.kind, c.app)) + '</code> again to see where you stand.</div>';
    }).join('');
    box.className = 'frg-status ' + st.state;
    box.innerHTML = html;
    var b = box.querySelector('[data-mark]'); if (b) b.onclick = function () { mark(item.key, true); };
    var u = box.querySelector('[data-unmark]'); if (u) u.onclick = function () { mark(item.key, false); };
  }

  // --- the map's ticks ---------------------------------------------------------------
  function renderMap() {
    var boxes = document.querySelectorAll('.lesson-check');
    if (!boxes.length) return;
    var done = 0, total = 0;
    Array.prototype.forEach.call(boxes, function (cb) {
      var item = itemByKey(keyForStem(cb.getAttribute('data-key') || ''));
      if (!item) return;
      var st = S.stateOf(item, progress); ++total; if (st.complete) ++done;
      cb.checked = st.complete;
      var row = cb.closest('.map-row'); if (row) { row.classList.remove('frg-green', 'frg-red'); if (st.state !== 'normal') row.classList.add('frg-' + st.state); }
      cb.title = [st.state === 'red' ? 'Passed before, failing now — see the lesson page' : (st.auto ? 'Completed by your checks' : ''),
                  st.stale.length ? 'the course has changed its checks since your run: run them again' : ''].filter(Boolean).join(' · ');
      cb.onclick = function (ev) { if (st.auto) { ev.preventDefault(); return; } mark(item.key, cb.checked); };
    });
    var t = document.getElementById('progress-text'), f = document.getElementById('progress-fill');
    if (t) t.textContent = done + ' of ' + total + ' complete';
    if (f) f.style.width = (total ? 100 * done / total : 0) + '%';
    var note = document.getElementById('progress-note');
    if (note) note.textContent = 'Lessons tick themselves when their tests, spec or app pass; tick the rest here or on their pages. ' +
      (SERVER ? 'Kept in the course folder, in progress/.' : 'Opened as a file, ticks are kept in this browser; open the course with OpenCourse to see your results.');
    var reset = document.getElementById('progress-reset'); if (reset) reset.style.display = 'none';
  }

  // --- the Hub -------------------------------------------------------------------------
  function renderHub() {
    var hub = document.getElementById('hub');
    if (!hub) return;
    var counts = { green: 0, red: 0, normal: 0 };
    var parts = {};
    // Keep open code viewers open across a live update — otherwise a result arriving closes them.
    var openViews = Array.prototype.map.call(hub.querySelectorAll('.frg-code:not([hidden])'), function (c) { return c.id; });
    SITE.items.forEach(function (it) { (parts[it.part] = parts[it.part] || []).push(it); });
    var html = '';
    var filter = (function () { try { return localStorage.getItem('frg-hub-filter') || 'all'; } catch (e) { return 'all'; } })();
    var shows = function (it) { return filter === 'all' || it.type === filter || (it.type === 'both' && (filter === 'engine' || filter === 'shader')); };
    var countOf = function (f) { return SITE.items.filter(function (it) { return f === 'all' || it.type === f || (it.type === 'both' && (f === 'engine' || f === 'shader')); }).length; };
    var toc = document.getElementById('hub-toc');
    if (toc) toc.innerHTML = '<h4>Hub</h4><a href="' + esc(url('START-HERE.html')) + '">← The map</a>' +
      Object.keys(parts).sort(function (a, b) { return a - b; }).filter(function (p) { return parts[p].some(shows); }).map(function (p) {
        return '<a href="#part-' + esc(p) + '">Part ' + esc(p) + ' · ' + esc(SITE.parts[p] || '') + '</a>'; }).join('');
    Object.keys(parts).sort(function (a, b) { return a - b; }).forEach(function (p) {
      if (!parts[p].some(shows)) return;
      html += '<h2 id="part-' + esc(p) + '">Part ' + esc(p) + ' · ' + esc(SITE.parts[p] || '') + '</h2><table class="frg-hub"><tr><th></th><th>Lesson</th><th>State</th><th>Your code</th></tr>';
      parts[p].forEach(function (it) {
        if (!shows(it)) return;
        var st = S.stateOf(it, progress); counts[st.state]++;
        var files = [], seen = {};
        st.checks.forEach(function (c) { ((c.record && c.record.files) || []).forEach(function (f) { if (!seen[f.path]) { seen[f.path] = 1; files.push(f); } }); });
        var code = files.map(function (f, i) {
          return '<div class="frg-file"><a href="' + esc(vscode(f.path)) + '" title="Open in VS Code">' + esc(f.rel) + '</a> ' +
                 '<button type="button" class="frg-btn small" data-view="' + esc(it.key + '-' + i) + '">view</button>' +
                 '<pre class="frg-code" id="code-' + esc(it.key + '-' + i) + '" hidden>' + esc(f.content) + '</pre></div>';
        }).join('');
        var label = st.state === 'red' ? 'failing since it passed' : (st.complete ? (st.auto ? 'passed ' : 'marked ') + esc(when(st.passedAt)) : (st.failing.length ? 'not passing yet' : ''));
        var tick = it.requires.length && st.auto ? '' : '<input type="checkbox" class="frg-tick" data-key="' + esc(it.key) + '"' + (st.marked ? ' checked' : '') + ' title="Mark complete by hand">';
        html += '<tr id="' + esc(it.key) + '" class="frg-row ' + st.state + '"><td>' + tick + '</td><td><span class="frg-dot ' + st.state + '"></span><a href="' + esc(url(it.url)) + '">' + esc(it.title) + '</a></td>' +
                '<td>' + label + '</td><td>' + (code || (it.requires.length ? '<span class="frg-muted">appears when it passes</span>' : '')) + '</td></tr>';
      });
      html += '</table>';
    });
    var TYPES = [['all', 'All'], ['engine', 'Engine'], ['shader', 'Shader'], ['testing', 'Testing'], ['maths', 'Maths'], ['review', 'Reviews'], ['practice', 'Practice']];
    var bar = '<div class="frg-filter" role="group" aria-label="Show">' + TYPES.map(function (t) {
      return '<button type="button" class="frg-btn' + (filter === t[0] ? ' on' : '') + '" data-filter="' + t[0] + '">' + t[1] + ' <span>' + countOf(t[0]) + '</span></button>';
    }).join('') + '</div>';
    hub.innerHTML = bar + '<p class="frg-summary"><span class="frg-dot green"></span>' + counts.green + ' complete · <span class="frg-dot red"></span>' + counts.red +
                    ' failing since they passed · ' + counts.normal + ' to go' + (SERVER ? '' : ' — open the course with OpenCourse to see your results here') + '</p>' + html;
    Array.prototype.forEach.call(hub.querySelectorAll('[data-filter]'), function (b) {
      b.onclick = function () { try { localStorage.setItem('frg-hub-filter', b.getAttribute('data-filter')); } catch (e) {} renderHub(); };
    });
    Array.prototype.forEach.call(hub.querySelectorAll('[data-view]'), function (b) {
      b.onclick = function () { var c = document.getElementById('code-' + b.getAttribute('data-view')); c.hidden = !c.hidden; b.textContent = c.hidden ? 'view' : 'hide'; };
    });
    Array.prototype.forEach.call(hub.querySelectorAll('.frg-tick'), function (cb) { cb.onchange = function () { mark(cb.getAttribute('data-key'), cb.checked); }; });
    openViews.forEach(function (id) {
      var c = document.getElementById(id); if (!c) return;
      c.hidden = false; var b = hub.querySelector('[data-view="' + id.slice(5) + '"]'); if (b) b.textContent = 'hide';
    });
    if (location.hash) { var t = document.getElementById(location.hash.slice(1)); if (t && !hub.dataset.scrolled) { hub.dataset.scrolled = '1'; t.scrollIntoView({ block: 'center' }); t.classList.add('frg-flash'); } }
  }

  // --- the toolbar: Ctrl+K, search and the tree ---------------------------------------
  var drawer = null, searchLoaded = false;
  function openParts() { try { return JSON.parse(localStorage.getItem('frg-tree-open') || '{}'); } catch (e) { return {}; } }
  function saveOpenParts() {
    var o = {};
    Array.prototype.forEach.call(drawer.querySelectorAll('#frg-tree details[data-part]'), function (d) { if (d.open) o[d.getAttribute('data-part')] = 1; });
    try { localStorage.setItem('frg-tree-open', JSON.stringify(o)); } catch (e) {}
  }
  function tree() {
    var cur = here(), parts = {}, remembered = openParts();
    SITE.items.forEach(function (it) { var p = parts[it.part] = parts[it.part] || {}; (p[it.chapter] = p[it.chapter] || []).push(it); });
    var html = '<a class="frg-top" href="' + esc(url('START-HERE.html')) + '">Start here — the map</a><a class="frg-top" href="' + esc(url('HUB.html')) + '">Hub — your progress and code</a>';
    Object.keys(parts).sort(function (a, b) { return a - b; }).forEach(function (p) {
      var open = parts[p] && Object.keys(parts[p]).some(function (w) { return parts[p][w].some(function (it) { return it.url === cur; }); });
      html += '<details data-part="' + esc(p) + '"' + (open || remembered[p] ? ' open' : '') + '><summary>Part ' + esc(p) + ' · ' + esc(SITE.parts[p] || '') + '</summary>';
      Object.keys(parts[p]).sort(function (a, b) { return a - b; }).forEach(function (w) {
        html += '<div class="frg-chapter">Chapter ' + esc(w) + '</div>';
        parts[p][w].forEach(function (it) {
          var st = S.stateOf(it, progress);
          html += '<a class="frg-item' + (it.url === cur ? ' current' : '') + '" data-key="' + esc(it.key) + '" href="' + esc(url(it.url)) + '"><span class="frg-dot ' + st.state + '"></span>' + esc(it.title) + '</a>';
        });
      });
      (SITE.catalogues || []).filter(function (c) { return String(c.part) === String(p); }).forEach(function (c) {
        html += '<div class="frg-chapter">Catalogue</div><a class="frg-item' + (c.url === cur ? ' current' : '') + '" href="' + esc(url(c.url)) + '">🧰 ' + esc(c.title) + '</a>';
      });
      html += '</details>';
    });
    html += '<details data-part="docs"' + (remembered.docs ? ' open' : '') + '><summary>Docs</summary>' + SITE.docs.map(function (d) {
      return '<a class="frg-item' + (d.url === cur ? ' current' : '') + '" href="' + esc(url(d.url)) + '">' + esc(d.title) + '</a>';
    }).join('') + '</details>';
    return html;
  }
  function search(q) {
    var out = document.getElementById('frg-results');
    var words = q.toLowerCase().split(/\s+/).filter(function (w) { return w.length > 1; });
    if (!words.length) { out.innerHTML = ''; document.getElementById('frg-tree').hidden = false; return; }
    document.getElementById('frg-tree').hidden = true;
    if (!window.FRG_SEARCH) {
      out.innerHTML = '<div class="frg-muted">Loading the index…</div>';
      if (!searchLoaded) { searchLoaded = true; var s = document.createElement('script'); s.src = url('assets/site-search.js'); s.onload = function () { search(document.getElementById('frg-q').value); }; document.head.appendChild(s); }
      return;
    }
    var hits = [];
    window.FRG_SEARCH.forEach(function (pg) {
      pg.sections.forEach(function (sec) {
        var t = pg.title.toLowerCase(), h = sec.h.toLowerCase(), x = sec.t.toLowerCase(), score = 0;
        for (var i = 0; i < words.length; ++i) {
          var w = words[i], inT = t.indexOf(w) >= 0, inH = h.indexOf(w) >= 0, inX = x.indexOf(w) >= 0;
          if (!inT && !inH && !inX) return;
          score += (inT ? 2 : 0) + (inH ? 3 : 0) + (inX ? 1 : 0);
        }
        // lessons and maths days before docs: the status log summarises every lesson and would otherwise win
        score += /^lessons\//.test(pg.url) ? 4 : (/^math-weekends\//.test(pg.url) ? 3 : 0);
        hits.push({ pg: pg, sec: sec, score: score });
      });
    });
    hits.sort(function (a, b) { return b.score - a.score; });
    var rx = new RegExp('(' + words.map(function (w) { return w.replace(/[.*+?^${}()|[\]\\]/g, '\\$&'); }).join('|') + ')', 'gi');
    out.innerHTML = hits.slice(0, 40).map(function (hh) {
      var text = hh.sec.t, i = text.toLowerCase().indexOf(words[0]);
      var snip = text.slice(Math.max(0, i - 60), i + 140);
      return '<a class="frg-hit" href="' + esc(url(hh.pg.url) + (hh.sec.id ? '#' + hh.sec.id : '')) + '"><div class="frg-hit-t">' + esc(hh.pg.title) +
             (hh.sec.h ? ' <span>› ' + esc(hh.sec.h) + '</span>' : '') + '</div><div class="frg-hit-s">' + esc(snip).replace(rx, '<mark>$1</mark>') + '</div></a>';
    }).join('') || '<div class="frg-muted">Nothing found.</div>';
  }
  function openDrawer() {
    if (!drawer) {
      drawer = el('div', 'frg-drawer');
      drawer.innerHTML = '<div class="frg-drawer-head"><input id="frg-q" type="search" placeholder="Search every page…" autocomplete="off">' +
                         '<button type="button" class="frg-close" aria-label="Close">×</button></div><div id="frg-results"></div><nav id="frg-tree"></nav>' +
                         '<div class="frg-foot">Ctrl+K opens and closes · Esc closes</div>';
      document.body.appendChild(drawer);
      drawer.querySelector('.frg-close').onclick = closeDrawer;
      drawer.querySelector('#frg-q').oninput = function (e) { search(e.target.value); };
      drawer.querySelector('#frg-q').onkeydown = function (e) { if (e.key === 'Enter') { var f = drawer.querySelector('.frg-hit'); if (f) location.href = f.href; } };
    }
    var treeEl = drawer.querySelector('#frg-tree');
    if (!treeEl.hasChildNodes()) {
      treeEl.innerHTML = tree();
      treeEl.addEventListener('toggle', saveOpenParts, true);     // remember what you open or close
    } else {
      updateTreeDots();
    }
    drawer.classList.add('open');
    setTimeout(function () { drawer.querySelector('#frg-q').focus(); var c = drawer.querySelector('.frg-item.current'); if (c) c.scrollIntoView({ block: 'center' }); }, 30);
  }
  function updateTreeDots() {
    if (!drawer) return;
    Array.prototype.forEach.call(drawer.querySelectorAll('#frg-tree .frg-item[data-key]'), function (a) {
      var it = itemByKey(a.getAttribute('data-key')), dot = a.querySelector('.frg-dot');
      if (it && dot) dot.className = 'frg-dot ' + S.stateOf(it, progress).state;
    });
  }
  function closeDrawer() { if (drawer) drawer.classList.remove('open'); }
  function toggleDrawer() { if (drawer && drawer.classList.contains('open')) closeDrawer(); else openDrawer(); }
  var menu = el('button', 'frg-menu', '\u2630'); menu.type = 'button'; menu.title = 'Search and site map (Ctrl+K)'; menu.onclick = toggleDrawer;
  document.body.appendChild(menu);
  document.addEventListener('keydown', function (e) {
    if ((e.ctrlKey || e.metaKey) && (e.key === 'k' || e.key === 'K')) { e.preventDefault(); toggleDrawer(); }
    else if (e.key === 'Escape') closeDrawer();
  });

  // --- session: where you are, for OpenCourse to bring you back ------------------------
  var sessionTimer = null;
  function section() {
    var hs = document.querySelectorAll('main h2[id], main h3[id]'), best = '';
    for (var i = 0; i < hs.length; ++i) if (hs[i].getBoundingClientRect().top < 120) best = hs[i].id;
    return best;
  }
  function saveSession() {
    if (!SERVER) return;
    var page = here(); if (!page || page.indexOf('assets/') === 0) return;
    var body = { page: page, section: section(), theme: document.documentElement.getAttribute('data-theme'), time: new Date().toISOString().slice(0, 19) };
    fetch(url('api/session'), { method: 'POST', body: JSON.stringify(body), keepalive: true }).catch(function () {});
  }
  function queueSession() { clearTimeout(sessionTimer); sessionTimer = setTimeout(saveSession, 800); }
  window.addEventListener('scroll', queueSession, { passive: true });
  document.addEventListener('frg-theme', queueSession);

  // --- answers open only when held: a hint first, then the answer ------------------------
  // Every answer box in a practice block becomes hold-to-reveal, so a stray click or a
  // mis-tap while scrolling cannot open it. Harder problems written with a hint
  // (.frg-hint, .frg-full) open in two stages. Without this script the boxes still open
  // with an ordinary click, so nothing is ever locked away.
  var HOLD_MS = 800;
  function holdButton(label, onDone) {
    var b = el('button', 'frg-hold', '<span class="frg-hold-fill"></span><span class="frg-hold-text">' + esc(label) + '</span>');
    b.type = 'button'; b.setAttribute('aria-label', label + ' — press and hold');
    b.title = 'Press and hold';
    var timer = null;
    function start(e) {
      if (timer || (e && e.repeat)) return;
      if (e && e.type === 'pointerdown' && e.button !== undefined && e.button !== 0) return;
      b.classList.add('holding');
      timer = setTimeout(function () { timer = null; b.classList.remove('holding'); onDone(); }, HOLD_MS);
    }
    function stop() { if (timer) { clearTimeout(timer); timer = null; } b.classList.remove('holding'); }
    b.addEventListener('pointerdown', function (e) { e.preventDefault(); start(e); });
    ['pointerup', 'pointerleave', 'pointercancel', 'blur'].forEach(function (t) { b.addEventListener(t, stop); });
    b.addEventListener('keydown', function (e) { if (e.key === ' ' || e.key === 'Enter') { e.preventDefault(); start(e); } });
    b.addEventListener('keyup', function (e) { if (e.key === ' ' || e.key === 'Enter') stop(); });
    b.addEventListener('contextmenu', function (e) { e.preventDefault(); });     // a long press on a phone
    b.addEventListener('click', function (e) { e.preventDefault(); });          // a click alone does nothing
    return b;
  }
  // An engine step's help: a hint, then the pseudocode, then my code, each opened by its own press-and-hold,
  // in that order. Without this script the <details> still opens with a click and shows all three.
  function makeStagedReveal() {
    Array.prototype.forEach.call(document.querySelectorAll('details.frg-staged'), function (d) {
      var stages = Array.prototype.slice.call(d.querySelectorAll(':scope > .frg-reveal-stage'));
      var box = el('div', 'frg-answer frg-stages'); box.dataset.hold = '1';
      stages.forEach(function (s) { s.hidden = true; box.appendChild(s); });
      d.parentNode.replaceChild(box, d);
      function offer(i) {
        if (i >= stages.length) return;
        var b = holdButton(stages[i].dataset.hold || 'Hold to show', function () {
          b.remove(); stages[i].hidden = false; offer(i + 1);
        });
        box.insertBefore(b, stages[i]);
      }
      offer(0);
    });
  }
  function makeHoldToReveal() {
    Array.prototype.forEach.call(document.querySelectorAll('.practice details:not(.frg-staged)'), function (d) {
      var summary = d.querySelector('summary'), hint = d.querySelector(':scope > .frg-hint'), full = d.querySelector(':scope > .frg-full');
      var staged = !!(hint && full);
      // The collapsible box becomes a plain container: a <details> keeps a browser-drawn
      // label ("Details") in some browsers even with its summary hidden.
      var box = el('div', 'frg-answer'); box.dataset.hold = '1';
      var body = el('div', 'frg-reveal'); body.hidden = true;
      while (summary.nextSibling) body.appendChild(summary.nextSibling);
      box.appendChild(body);
      d.parentNode.replaceChild(box, d);
      d = box;
      if (!staged) {
        var one = holdButton('Hold to show the answer', function () { one.remove(); body.hidden = false; });
        d.insertBefore(one, body);
        return;
      }
      var h = body.querySelector('.frg-hint'), f = body.querySelector('.frg-full');
      f.hidden = true;
      var second = holdButton('Hold to show the full answer', function () { second.remove(); f.hidden = false; });
      h.appendChild(second);
      var first = holdButton('Hold for a hint', function () { first.remove(); body.hidden = false; });
      d.insertBefore(first, body);
    });
  }
  // --- questions answered with a number, checked here, nothing saved -----------------------
  // Each .frg-question carries its answer and tolerance; the box gets a field and a Check
  // button. Without this script the question still reads, and the hint and the worked
  // answer still open with a click.
  function makeQuestions() {
    Array.prototype.forEach.call(document.querySelectorAll('.frg-question'), function (q) {
      var answer = parseFloat(q.dataset.answer), tol = parseFloat(q.dataset.tol);
      var row = el('div', 'frg-check', '');
      var input = document.createElement('input');
      input.type = 'text'; input.inputMode = 'decimal'; input.autocomplete = 'off';
      input.setAttribute('aria-label', 'Your answer, a number');
      var button = el('button', 'frg-check-button', 'Check');
      button.type = 'button';
      var verdict = el('span', 'frg-verdict', '');
      verdict.setAttribute('role', 'status');
      function check() {
        var x = parseFloat(input.value.replace(',', '.'));
        if (isNaN(x)) { verdict.textContent = 'Type a number.'; verdict.className = 'frg-verdict'; return; }
        var right = Math.abs(x - answer) <= tol;
        verdict.textContent = right ? 'Right.' : 'Not yet: work it again, or hold for a hint.';
        verdict.className = 'frg-verdict ' + (right ? 'right' : 'wrong');
      }
      button.addEventListener('click', check);
      input.addEventListener('keydown', function (e) { if (e.key === 'Enter') { e.preventDefault(); check(); } });
      row.appendChild(input); row.appendChild(button); row.appendChild(verdict);
      var details = q.querySelector(':scope > details');
      q.insertBefore(row, details);
    });
  }
  makeQuestions();
  makeStagedReveal();
  makeHoldToReveal();

  // --- everything, now and whenever the tools record something new --------------------
  function renderAll() {
    renderPanel(); renderMap(); renderHub();
    updateTreeDots();     // in place: rebuilding the tree closed every branch you had opened
  }
  load(function () { renderAll(); saveSession(); });
  document.addEventListener('frg-os', renderAll);   // its commands follow the Windows or Linux button
  if (SERVER) setInterval(function () { load(function (changed) { if (changed) renderAll(); }); }, 3000);
  window.FRGCourse = { renderAll: renderAll, state: function () { return progress; } };
})();
