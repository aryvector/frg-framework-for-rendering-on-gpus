/* Home: where to continue, the checks that fail now (each with Run and Open), the setup state and the progress per part.
   From GET /api/progress, the course's own index (FRG_SITE, assets/site-nav.js) and its rule for a lesson's state
   (FRGStatus, assets/status.js): the same data and rule as the course's own pages. */
(function () {
  'use strict';
  var SITE = window.FRG_SITE || { items: [], parts: {} }, S = window.FRGStatus;
  var hub = window.parent !== window ? window.parent.FRGHub : null;   // the shell around this page (same origin)
  var $ = function (id) { return document.getElementById(id); };
  function esc(s) { return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;'); }
  function pad2(n) { return (n < 10 ? '0' : '') + n; }
  var ICONS = {
    play: '<path d="M8 5.8v12.4a.8.8 0 0 0 1.2.7l9.6-6.2a.8.8 0 0 0 0-1.4L9.2 5.1A.8.8 0 0 0 8 5.8z" fill="currentColor" stroke="none"/>',
    code: '<path d="m8.5 7.5-4.5 4.5 4.5 4.5M15.5 7.5l4.5 4.5-4.5 4.5M13.5 5l-3 14"/>',
    check: '<path d="m5.5 12.5 4 4 9-9"/>', alert: '<circle cx="12" cy="12" r="8.5"/><path d="M12 7.5v5.5M12 16.2v.3"/>',
    wrench: '<path d="M14.7 6.3a1 1 0 0 0 0 1.4l1.6 1.6a1 1 0 0 0 1.4 0l3.3-3.3a6 6 0 0 1-7.9 7.9l-6.4 6.4a2.1 2.1 0 0 1-3-3l6.4-6.4a6 6 0 0 1 7.9-7.9z"/>'
  };
  function icon(n) { return '<svg class="ic" viewBox="0 0 24 24" aria-hidden="true">' + ICONS[n] + '</svg>'; }
  function say(text) { if (hub) hub.toast(text); }

  function itemAt(url) { return SITE.items.filter(function (it) { return it.url === url; })[0] || null; }
  function lessonItem(num) { return SITE.items.filter(function (it) { return it.kind === 'lesson' && it.num === num; })[0] || null; }
  function nameOf(it) {
    var t = it.title.replace(/^(?:\d+|M\d+)\.\s+/, '').replace(/^Engine: /, '').replace(/ · Part \d+$/, '');
    return it.kind === 'lesson' ? pad2(it.num) + ' · ' + t : it.kind === 'maths' ? 'M' + it.num + ' · ' + t : t;
  }
  var MONTHS = ['January', 'February', 'March', 'April', 'May', 'June', 'July', 'August', 'September', 'October', 'November', 'December'];
  // a record's local time, 2026-12-07T14:32:05, as "today 14:32" or "4 December"
  function when(stamp) {
    var m = /^(\d{4})-(\d\d)-(\d\d)T(\d\d):(\d\d)/.exec(stamp || '');
    if (!m) return '';
    var d = new Date(), today = d.getFullYear() === +m[1] && d.getMonth() + 1 === +m[2] && d.getDate() === +m[3];
    return today ? 'today ' + m[4] + ':' + m[5] : +m[3] + ' ' + MONTHS[+m[2] - 1] + (d.getFullYear() === +m[1] ? '' : ' ' + m[1]);
  }

  // --- Continue: the rule of assets/resume.html, shown in words; its button goes through resume.html itself ----------
  function renderContinue(p) {
    var s = p.session || {}, it = null, step = '';
    if (s.page) {
      it = itemAt(s.page);
      step = s.section ? 'At "' + s.section.replace(/^sec-/, '').replace(/-/g, ' ') + '"' : 'At the top of the page';
      // the section's own heading, read from the page (same origin), in place of its id
      if (s.section) fetch('/' + s.page, { cache: 'no-store' }).then(function (r) { return r.text(); }).then(function (t) {
        var h = new DOMParser().parseFromString(t, 'text/html').getElementById(s.section);
        if (h && h.textContent.trim()) $('cont-step').textContent = 'At "' + h.textContent.trim().replace(/\s+/g, ' ') + '"';
      }).catch(function () {});
    } else if (S) {
      it = S.nextUnfinished(SITE.items, p);
      step = it ? 'The first page that is not complete yet' : '';
    }
    $('cont-where').textContent = it ? 'Part ' + it.part + ' · Chapter ' + it.chapter : s.page ? 'The last page you read' : '';
    $('cont-title').textContent = it ? nameOf(it) : s.page ? s.page.split('/').pop().replace(/\.html$/, '') : 'Every page is complete';
    $('cont-step').textContent = it || s.page ? step : 'The map shows them all.';
    var last = $('cont-last'), st = it && S && it.requires.length ? S.stateOf(it, p) : null, bad = st && st.failing[0];
    last.hidden = !st || (!bad && !st.complete);
    if (bad) {
      var r = bad.record;
      last.className = 'cont-last fail';
      last.innerHTML = icon('alert') + '<span>Last run: ' + (r.passed + r.failed ? r.passed + ' of ' + (r.passed + r.failed) + ' pass' : 'fails') + '</span>';
    } else if (st && st.complete) {
      last.className = 'cont-last pass';
      last.innerHTML = icon('check') + '<span>Complete</span>';
    }
  }

  // --- the checks that fail now, newest first: every record whose latest run failed ---------------------------------------
  var failing = [];
  var KIND = { engine: 'Engine tests', shader: 'Shader spec', judge: 'Your tests' };
  function renderFailing(p) {
    var res = p.results || {};
    failing = Object.keys(res).map(function (k) { return res[k]; }).filter(function (r) { return r && r.status === 'fail' && r.lesson > 0; })
      .sort(function (a, b) { return String(b.time || '') < String(a.time || '') ? -1 : 1; });
    $('fail-count').hidden = !failing.length;
    $('fail-count').textContent = failing.length;
    if (!failing.length) { $('fail-list').innerHTML = '<li class="fl-none">Nothing fails now.</li>'; return; }
    $('fail-list').innerHTML = failing.map(function (r, i) {
      var it = lessonItem(r.lesson), total = (r.passed || 0) + (r.failed || 0);
      var kind = r.kind === 'app' ? 'App ' + pad2(r.lesson) + (r.app || '') : KIND[r.kind] || r.kind;
      var sub = [kind, total ? r.passed + ' of ' + total + ' pass' : '', when(r.time), r.firstPassed ? 'passed before, on ' + when(r.firstPassed) : '']
        .filter(Boolean).join(' · ');
      var runs = it && /^(engine|shader|app)$/.test(r.kind);
      return '<li><span class="fl-dot" aria-hidden="true"></span><span class="fl-main"><span class="fl-title">' + esc(it ? nameOf(it) : 'Lesson ' + pad2(r.lesson)) +
        '</span><span class="fl-sub">' + esc(sub) + '</span></span>' +
        (runs ? '<button type="button" class="btn small" data-run="' + i + '" title="Opens the lesson and runs this check in the Checks panel">' + icon('play') + '<span>Run</span></button>' : '') +
        '<button type="button" class="btn small" data-open="' + i + '" title="Opens the failing file in VS Code">' + icon('code') + '<span>Open</span></button></li>';
    }).join('');
  }
  function idOf(r) { return r.kind === 'app' ? pad2(r.lesson) + (r.app || '') : String(r.lesson); }
  var post = window.FRGPost;   // theme.js
  // Open: the first failure's file and line if the record has one, else the files this check is about.
  function openFor(r) {
    var e = (r.errors || []).filter(function (x) { return x.file; })[0];
    var files = e ? Promise.resolve([{ path: e.file, line: e.line }])
      : fetch('/hub/api/lesson/' + r.lesson, { cache: 'no-store' }).then(function (x) { return x.json(); }).then(function (info) {
        var f = r.kind === 'engine' ? info.engine && info.engine.files : r.kind === 'shader' ? [hub ? hub.shaderFile(r.lesson) : 'yours.frag']
          : r.kind === 'app' ? (info.apps || []).filter(function (a) { return a.id === idOf(r); }).map(function (a) { return a.files; })[0]
          : info.testing && info.testing.files;
        return (f || []).map(function (path) { return { path: path }; });
      });
    files.then(function (list) {
      if (!list.length) { say('This check names no file to open.'); return; }
      list.reduce(function (p, x) { return p.then(function (ok) { return ok && post('/hub/api/open', x).then(function (res) {
        if (!res.ok) say(res.error || 'Could not open it in VS Code.');
        return res.ok;
      }); }); }, Promise.resolve(true));
    }).catch(function () { say('Could not read what this lesson has.'); });
  }
  $('fail-list').addEventListener('click', function (e) {
    var b = e.target.closest('button');
    if (!b) return;
    var r = failing[+(b.getAttribute('data-run') || b.getAttribute('data-open'))];
    if (!r) return;
    if (b.hasAttribute('data-open')) { openFor(r); return; }
    var it = lessonItem(r.lesson);
    if (hub && it) hub.runAt('/' + it.url, r.kind, idOf(r));
  });

  // --- progress per part: the lessons complete by the course's own rule ---------------------------------------------------
  function renderParts(p) {
    var parts = {}, done = 0, all = 0;
    SITE.items.forEach(function (it) {
      if (it.kind !== 'lesson') return;
      var x = parts[it.part] = parts[it.part] || { done: 0, all: 0 };
      x.all++; all++;
      if (S && S.stateOf(it, p).complete) { x.done++; done++; }
    });
    $('prog-sum').textContent = all ? done + ' of ' + all + ' lessons' : '';
    $('parts').innerHTML = Object.keys(parts).sort(function (a, b) { return a - b; }).map(function (k) {
      var x = parts[k], pct = x.all ? Math.round(100 * x.done / x.all) : 0;
      return '<li><span class="pt-num">Part ' + esc(k) + '</span><span class="pt-title">' + esc(SITE.parts[k] || '') + '</span>' +
        '<span class="pt-bar" role="img" aria-label="' + x.done + ' of ' + x.all + ' lessons complete"><span style="width:' + pct + '%"></span></span>' +
        '<span class="pt-count">' + x.done + ' of ' + x.all + '</span></li>';
    }).join('') || '<li class="fl-none">This course folder has no index of its lessons.</li>';
  }

  // --- setup: the last CheckSetup result (the setup page runs it) ---------------------------------------------------------
  function renderSetup(s) {
    var rows = s.rows || [], miss = rows.filter(function (r) { return r.state === 'missing' && !r.optional; });
    var opt = rows.filter(function (r) { return r.state === 'missing' && r.optional; });
    var at = s.checked ? new Date(s.checked * 1000) : null;
    var checked = at ? 'Checked ' + (at.toDateString() === new Date().toDateString() ? 'today at ' + at.toTimeString().slice(0, 5) : at.getDate() + ' ' + MONTHS[at.getMonth()]) +
      (s.current ? '.' : ', before FRG Hub was started.') : '';
    var head = !at ? '<span class="su-state">Not checked yet</span>'
      : miss.length ? '<span class="su-state bad">' + icon('alert') + miss.length + ' missing</span>'
      : '<span class="su-state ok">' + icon('check') + 'Ready</span>';
    var text = !at ? 'The setup page checks the tools the course needs.'
      : miss.length ? 'Missing: ' + miss.map(function (r) { return r.tool; }).join(', ') + '.'
      : 'Every tool the lessons need is found.' + (opt.length ? ' Not found: ' + opt.map(function (r) { return r.tool; }).join(', ') + ' (optional).' : '');
    $('setup-line').innerHTML = head + '<span class="su-text">' + esc(text) + (checked ? '<br>' + esc(checked) : '') + '</span>' +
      '<a class="btn small" href="/hub/setup.html">' + icon('wrench') + '<span>Open setup</span></a>';
  }

  // --- your projects: each one's status and its open to-dos (GET /hub/api/projects) ---------------------------------------
  var STATUS = { idea: 'Idea', building: 'Building', done: 'Done' };
  function renderProjects(v) {
    var list = v.projects || [], open = list.reduce(function (n, p) { return n + (p.open || 0); }, 0);
    $('proj-sum').textContent = list.length ? open + ' to-do' + (open === 1 ? '' : 's') + ' open' : '';
    $('proj-list').innerHTML = list.map(function (p) {
      var todo = p.open ? p.open + ' to-do' + (p.open === 1 ? '' : 's') + ' open' : p.todos ? 'every to-do done' : 'no to-dos';
      return '<li><a href="/hub/project.html?name=' + encodeURIComponent(p.name) + '"><span class="pj-name">' + esc(p.name) + '</span>' +
        '<span class="pj-meta">' + esc(todo) + '</span><span class="pj-badge ' + esc(p.status) + '">' + esc(STATUS[p.status] || p.status) + '</span></a></li>';
    }).join('') + '<li><a href="/hub/projects.html' + (list.length ? '' : '?new=1') + '"><span class="pj-meta">' +
      (list.length ? 'All projects, a new one, and Export FRG' : 'None yet. Your own apps, built with your framework: make one') + '</span></a></li>';
  }
  fetch('/hub/api/projects', { cache: 'no-store' }).then(function (r) { return r.json(); }).then(renderProjects).catch(function () {});

  var last = '';
  function load() {
    fetch('/api/progress', { cache: 'no-store' }).then(function (r) { return r.text(); }).then(function (t) {
      if (t === last) return;
      last = t;
      var p = JSON.parse(t);
      renderContinue(p);
      renderFailing(p);
      renderParts(p);
    }).catch(function () {});
  }
  load();
  setInterval(function () { if (!document.hidden) load(); }, 4000);   // a run on another page, or a tick, shows here
  fetch('/hub/api/setup', { cache: 'no-store' }).then(function (r) { return r.json(); }).then(renderSetup).catch(function () {});
})();
