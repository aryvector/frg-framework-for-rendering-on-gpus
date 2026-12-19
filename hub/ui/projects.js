/* Projects: the learner's own apps (GET /hub/api/projects) and a new one (POST /hub/api/projects/new). The app checks
   every name again; the page only says early what it will refuse. */
(function () {
  'use strict';
  var $ = function (id) { return document.getElementById(id); };
  var post = window.FRGPost;   // theme.js
  var hub = window.parent !== window ? window.parent.FRGHub : null;
  function esc(s) { return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;'); }
  var STATUS = { idea: 'Idea', building: 'Building', done: 'Done' };
  var NAME = /^[A-Za-z][A-Za-z0-9_-]{0,39}$/, DEVICE = /^(con|prn|aux|nul|com\d|lpt\d)$/i;
  var names = [];

  function today() { var d = new Date(), p = function (n) { return (n < 10 ? '0' : '') + n; }; return d.getFullYear() + '-' + p(d.getMonth() + 1) + '-' + p(d.getDate()); }
  function nameProblem(n) {
    if (!n) return 'Give it a name.';
    if (!NAME.test(n)) return 'A name starts with a letter, then letters, digits, _ and -, 40 at most.';
    if (DEVICE.test(n)) return n + ' is a name Windows keeps for a device. Choose another.';
    if (names.some(function (x) { return x.toLowerCase() === n.toLowerCase(); })) return 'There is a project ' + n + ' already.';
    return '';
  }
  function say(text, bad) { $('msg').textContent = text; $('msg').classList.toggle('bad', !!bad); }

  function load() {
    fetch('/hub/api/projects', { cache: 'no-store' }).then(function (r) { return r.json(); }).then(function (v) {
      var list = v.projects || [];
      names = list.map(function (p) { return p.name; });
      $('count').textContent = list.length ? list.length + (list.length === 1 ? ' project' : ' projects') : '';
      $('list').innerHTML = list.length ? list.map(function (p) {
        var open = p.open ? p.open + ' to-do' + (p.open === 1 ? '' : 's') + ' open' : p.todos ? 'every to-do done' : 'no to-dos';
        return '<li><a href="/hub/project.html?name=' + encodeURIComponent(p.name) + '"><span class="pj-name">' + esc(p.name) + '</span>' +
          '<span class="pj-meta">' + esc(open) + '</span><span class="pj-badge ' + esc(p.status) + '">' + esc(STATUS[p.status] || p.status) + '</span></a></li>';
      }).join('') : '';
      if (!list.length) $('list').outerHTML = '<p class="pj-none" id="list">None yet. Make one below: it starts as a small app that builds and runs.</p>';
      var passed = (v.apps || []).filter(function (a) { return a.passed; });
      $('app').innerHTML = passed.map(function (a) { return '<option value="' + esc(a.id) + '">App ' + esc(a.id) + '</option>'; }).join('');
      var radio = document.querySelector('#app-card input');
      radio.disabled = !passed.length;
      $('app').hidden = !passed.length;
      $('app-text').textContent = passed.length ? 'Your own finished app from an app lesson, copied to change freely.'
        : 'Open once you pass an app lesson, such as Lesson 56: its app can be copied here.';
    }).catch(function () { say('Could not read your projects.', true); });
  }

  $('name').addEventListener('input', function () {
    var p = this.value && nameProblem(this.value);
    this.setAttribute('aria-invalid', p ? 'true' : 'false');
    $('name-help').classList.toggle('bad', !!p);
    $('name-help').innerHTML = p ? esc(p) : 'A letter first, then letters, digits, <code>_</code> and <code>-</code>, 40 at most. It is the folder\'s name.';
  });
  $('app').addEventListener('change', function () { document.querySelector('#app-card input').checked = true; });
  $('new').addEventListener('submit', function (e) {
    e.preventDefault();
    var name = $('name').value.trim(), problem = nameProblem(name);
    if (problem) { say(problem, true); $('name').focus(); return; }
    var t = document.querySelector('input[name="template"]:checked').value;
    var body = { name: name, template: t, date: today() };
    if (t === 'app') body.app = $('app').value;
    $('make').disabled = true;
    say('Making ' + name + '…');
    post('/hub/api/projects/new', body).then(function (r) {
      $('make').disabled = false;
      if (!r.ok) { say(r.error || 'Could not make the project.', true); return; }
      location.href = '/hub/project.html?name=' + encodeURIComponent(r.name);
    });
  });
  if (hub && /[?&]new=1/.test(location.search)) $('name').focus();
  load();
})();
