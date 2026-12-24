/* A project: its status, to-dos and notes (GET /hub/api/projects/<name>; POST .../state and .../notes, which write
   project.json and NOTES.md), its files, Open in VS Code, and Build and run (the Checks panel below runs it). */
(function () {
  'use strict';
  var $ = function (id) { return document.getElementById(id); };
  var post = window.FRGPost;   // theme.js
  var hub = window.parent !== window ? window.parent.FRGHub : null;
  function say(text) { if (hub) hub.toast(text); }
  function esc(s) { return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;'); }
  var ICONS = {
    check: '<path d="m5.5 12.5 4 4 9-9"/>', up: '<path d="m6.5 14.5 5.5-5.5 5.5 5.5"/>', down: '<path d="m6.5 9.5 5.5 5.5 5.5-5.5"/>',
    x: '<path d="m7 7 10 10M17 7 7 17"/>', file: '<path d="M6.5 3.5h7l4 4v13h-11zM13.5 3.5v4h4"/>'
  };
  function icon(n) { return '<svg class="ic" viewBox="0 0 24 24" aria-hidden="true">' + ICONS[n] + '</svg>'; }
  var MONTHS = ['January', 'February', 'March', 'April', 'May', 'June', 'July', 'August', 'September', 'October', 'November', 'December'];
  function dateText(d) { var m = /^(\d{4})-(\d\d)-(\d\d)$/.exec(d || ''); return m ? +m[3] + ' ' + MONTHS[+m[2] - 1] + ' ' + m[1] : ''; }

  var name = new URLSearchParams(location.search).get('name') || '';
  var base = '/hub/api/projects/' + encodeURIComponent(name);
  var p = null;   // the project as the app last answered

  function openPaths(paths) {
    paths.reduce(function (chain, path) { return chain.then(function (ok) { return ok && post('/hub/api/open', { path: path }).then(function (r) {
      if (!r.ok) say(r.error || 'Could not open it in VS Code.');
      return r.ok;
    }); }); }, Promise.resolve(true));
  }

  // --- status and to-dos: one write at a time, in order; a refused write puts back what the app has ----------------------
  var writes = Promise.resolve();
  function saveState(body) {
    writes = writes.then(function () {
      return post(base + '/state', body).then(function (r) {
        if (!r.ok) { say(r.error || 'Could not save it.'); return load(); }
      });
    });
  }
  function renderStatus() {
    [].forEach.call($('status').querySelectorAll('button'), function (b) {
      var on = b.getAttribute('data-status') === p.status;
      b.setAttribute('aria-checked', on ? 'true' : 'false');
      b.tabIndex = on ? 0 : -1;
    });
  }
  $('status').addEventListener('click', function (e) {
    var b = e.target.closest('button[data-status]');
    if (!b || b.getAttribute('data-status') === p.status) return;
    p.status = b.getAttribute('data-status');
    renderStatus();
    saveState({ status: p.status });
  });
  $('status').addEventListener('keydown', function (e) {   // a radio group: the arrows move the choice
    var d = e.key === 'ArrowRight' || e.key === 'ArrowDown' ? 1 : e.key === 'ArrowLeft' || e.key === 'ArrowUp' ? -1 : 0;
    if (!d) return;
    e.preventDefault();
    var all = [].slice.call($('status').querySelectorAll('button')), i = all.indexOf(document.activeElement);
    var next = all[(i + d + all.length) % all.length];
    next.click(); next.focus();
  });

  function renderTodos(focusSel) {
    var open = p.todos.filter(function (t) { return !t.done; }).length, n = p.todos.length;
    $('todo-count').textContent = n ? open + ' of ' + n + ' open' : '';
    $('todos').innerHTML = n ? p.todos.map(function (t, i) {
      return '<li class="' + (t.done ? 'done' : '') + '" data-i="' + i + '">' +
        '<button type="button" class="todo-tick" role="checkbox" aria-checked="' + t.done + '" aria-label="Done: ' + esc(t.text) + '">' + icon('check') + '</button>' +
        '<span class="todo-text">' + esc(t.text) + '</span>' +
        '<button type="button" class="icon-btn" data-act="up" aria-label="Move up" title="Move up"' + (i === 0 ? ' disabled' : '') + '>' + icon('up') + '</button>' +
        '<button type="button" class="icon-btn" data-act="down" aria-label="Move down" title="Move down"' + (i === n - 1 ? ' disabled' : '') + '>' + icon('down') + '</button>' +
        '<button type="button" class="icon-btn" data-act="del" aria-label="Delete" title="Delete">' + icon('x') + '</button></li>';
    }).join('') : '<li class="t-none">No to-dos yet.</li>';
    if (focusSel) { var f = $('todos').querySelector(focusSel); if (f && !f.disabled) f.focus(); else $('todo-text').focus(); }
  }
  $('todo-add').addEventListener('submit', function (e) {
    e.preventDefault();
    var text = $('todo-text').value.replace(/\s+/g, ' ').trim();
    if (!text) return;
    p.todos.push({ text: text, done: false });
    $('todo-text').value = '';
    renderTodos();
    saveState({ todos: p.todos });
  });
  $('todos').addEventListener('click', function (e) {
    var b = e.target.closest('button'), li = b && b.closest('li[data-i]');
    if (!li) return;
    var i = +li.getAttribute('data-i'), act = b.classList.contains('todo-tick') ? 'tick' : b.getAttribute('data-act'), focus = null;
    if (act === 'tick') { p.todos[i].done = !p.todos[i].done; focus = 'li[data-i="' + i + '"] .todo-tick'; }
    else if (act === 'up' && i > 0) { p.todos.splice(i - 1, 0, p.todos.splice(i, 1)[0]); focus = 'li[data-i="' + (i - 1) + '"] [data-act="up"]'; }
    else if (act === 'down' && i < p.todos.length - 1) { p.todos.splice(i + 1, 0, p.todos.splice(i, 1)[0]); focus = 'li[data-i="' + (i + 1) + '"] [data-act="down"]'; }
    else if (act === 'del') { p.todos.splice(i, 1); focus = 'li[data-i="' + Math.min(i, p.todos.length - 1) + '"] .todo-tick'; }
    else return;
    renderTodos(focus);
    saveState({ todos: p.todos });
  });

  // --- notes: saved 700 ms after the last key, and when the page goes ----------------------------------------------------
  var timer = null, dirty = false, saving = false;
  function saved(text, bad) { $('saved').textContent = text; $('saved').classList.toggle('bad', !!bad); }
  function saveNotes() {
    clearTimeout(timer);
    if (!dirty || saving) return;
    dirty = false; saving = true;
    saved('Saving…');
    post(base + '/notes', { text: $('notes').value }).then(function (r) {
      saving = false;
      if (!r.ok) { dirty = true; saved(r.error || 'Not saved', true); return; }
      if (dirty) saveNotes(); else saved('Saved');
    });
  }
  $('notes').addEventListener('input', function () { dirty = true; saved('Not saved yet'); clearTimeout(timer); timer = setTimeout(saveNotes, 700); });
  $('notes').addEventListener('blur', saveNotes);
  addEventListener('pagehide', function () {
    if (!dirty) return;
    fetch(base + '/notes', { method: 'POST', body: JSON.stringify({ text: $('notes').value }), keepalive: true }).catch(function () {});
  });

  $('open').onclick = function () { openPaths([p.folder].concat(p.main ? [p.main] : [])); };
  $('files').addEventListener('click', function (e) {
    var a = e.target.closest('a[data-path]');
    if (!a) return;
    e.preventDefault();
    openPaths([a.getAttribute('data-path')]);
  });

  function load() {
    return fetch(base, { cache: 'no-store' }).then(function (r) { return r.json(); }).then(function (v) {
      if (!v || v.ok === false || !v.name) {
        $('name').textContent = name || 'Project';
        $('sub').textContent = (v && v.error) || 'There is no such project.';
        return;
      }
      p = v;
      document.title = p.name;
      $('name').textContent = p.name;
      $('sub').innerHTML = (p.created ? 'Made ' + esc(dateText(p.created)) + ' · ' : '') + '<code>' + esc(window.FRGCmd(p.folder.replace(/\//g, '\\'))) + '</code>';
      $('actions').hidden = $('body').hidden = false;
      renderStatus();
      renderTodos();
      if (!dirty && !saving) $('notes').value = p.notes;
      $('files').innerHTML = (p.files || []).map(function (f) {
        var short = f.split('/').slice(3).join('/');   // Projects/<name>/Source/...
        return '<li><a href="#" data-path="' + esc(f) + '">' + icon('file') + '<span><strong>' + esc(short) + '</strong></span></a></li>';
      }).join('') || '<li class="fl-none">' + window.FRGCmd('Source\\') + ' is empty.</li>';
    }).catch(function () { $('sub').textContent = 'Could not read the project.'; });
  }
  load();
})();
