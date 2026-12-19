/* Export FRG: open when every engine lesson passes (GET /hub/api/export says which do not). POST /hub/api/export
   writes the export in the app's own temporary folder and starts its check (build.bat check), whose output shows in
   the Checks panel; when it passes, the app copies it to the chosen folder (and zips it). The page reads the job's
   state until then. */
(function () {
  'use strict';
  var $ = function (id) { return document.getElementById(id); };
  var post = window.FRGPost;   // theme.js
  var hub = window.parent !== window ? window.parent.FRGHub : null;
  function esc(s) { return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;'); }
  var ICONS = { check: '<path d="m5.5 12.5 4 4 9-9"/>', alert: '<circle cx="12" cy="12" r="8.5"/><path d="M12 7.5v5.5M12 16.2v.3"/>' };
  function icon(n) { return '<svg class="ic" viewBox="0 0 24 24" aria-hidden="true">' + ICONS[n] + '</svg>'; }
  function today() { var d = new Date(), p = function (n) { return (n < 10 ? '0' : '') + n; }; return d.getFullYear() + '-' + p(d.getMonth() + 1) + '-' + p(d.getDate()); }
  $('date').textContent = today();

  var state = null, filled = false, watching = null;
  function picked(list) { return [].slice.call($(list).querySelectorAll('input:checked')).map(function (i) { return i.value; }); }
  function job(text, cls) { $('job').className = 'job ' + (cls || ''); $('job').innerHTML = text; }

  function renderJob(j) {
    if (!j) return;
    var running = j.state === 'checking' || j.state === 'copying';
    $('go').disabled = running || !state.ready;
    if (j.state === 'checking') job('Building the export in a folder of its own, then running its first app. The Checks panel below shows the output.');
    else if (j.state === 'copying') job('The check passed. Copying the export to the folder you chose…');
    else if (j.state === 'done') job('Done: <code>' + esc(j.folder) + '</code>' + (j.zip ? '<br>and <code>' + esc(j.zip) + '</code>' : '') +
      '<br><span class="pick-sub">Its README.md says how to build it and how to start a new app.</span>', 'ok');
    else if (j.state === 'failed') job(esc(j.error || 'The export did not pass its check.') + '<br><span class="pick-sub">Nothing was copied, and nothing of yours was changed.</span>', 'bad');
    if (running && !watching) watching = setInterval(load, 1000);
    if (!running && watching) { clearInterval(watching); watching = null; }
  }
  function pickItem(value, label, sub) {
    return '<li><label><input type="checkbox" value="' + esc(value) + '" checked><span><code>' + esc(label) + '</code>' +
      (sub ? ' <span class="pick-sub">' + esc(sub) + '</span>' : '') + '</span></label></li>';
  }
  function render() {
    var g = $('gate');
    if (!state.ready) {
      g.className = 'gate bad';
      g.innerHTML = icon('alert') + '<div><p class="gate-title">Export opens when every engine lesson passes.</p>' +
        '<p class="gate-text">The button below names the ones still to go. Run their tests from each lesson\'s page; this page reads the results again when you come back.</p></div>';
    } else {
      g.className = 'gate ok';
      g.innerHTML = icon('check') + '<div><p class="gate-title">All ' + state.lessons + ' engine lessons pass.</p>' +
        '<p class="gate-text">Your framework is complete: it can go out on its own.</p></div>';
    }
    $('form').hidden = !state.ready;
    $('dest').textContent = state.dest || 'No folder chosen';
    $('dest').parentNode.title = state.dest || '';
    if (!filled && state.ready) {   // the choices are filled once: a later read keeps what the learner ticked
      filled = true;
      var apps = (state.apps || []).filter(function (a) { return a.passed; });
      $('apps').innerHTML = apps.map(function (a) { return pickItem(a.id, 'lesson-' + a.id, ''); }).join('');
      $('projects').innerHTML = (state.projects || []).map(function (p) { return pickItem(p.name, p.name, ''); }).join('');
      $('apps-head').hidden = !apps.length;
      $('projects-head').hidden = !(state.projects || []).length;
      if (!apps.length && !(state.projects || []).length) $('what-help').textContent = 'There is no app to put in yet: pass an app lesson, or make a project.';
    }
    $('go').disabled = !state.ready;
    $('go').textContent = state.ready ? 'Export' : state.message;   // the button says what is missing
    renderJob(state.job);
  }
  function load() {
    return fetch('/hub/api/export', { cache: 'no-store' }).then(function (r) { return r.json(); }).then(function (v) { state = v; render(); })
      .catch(function () { $('gate').innerHTML = '<p class="gate-title">Could not read your results.</p>'; });
  }

  $('browse').onclick = function () {
    $('browse').disabled = true;
    post('/hub/api/export/browse', {}).then(function (r) {
      $('browse').disabled = false;
      if (!r.ok) { job(esc(r.error || 'Could not open the folder picker.'), 'bad'); return; }
      state.dest = r.path || null;
      $('dest').textContent = r.path || 'No folder chosen';
      $('dest').parentNode.title = r.path || '';
    });
  };
  $('go').onclick = function () {
    var body = { apps: picked('apps'), projects: picked('projects'), zip: $('zip').checked, date: today() };
    if (!state.dest) { job('Choose where the export goes first.', 'bad'); $('browse').focus(); return; }
    if (!body.apps.length && !body.projects.length) { job('Choose at least one app: the check builds the export and runs one of them.', 'bad'); return; }
    $('go').disabled = true;
    job('Writing the export…');
    post('/hub/api/export', body).then(function (r) {
      if (!r.ok) { $('go').disabled = false; job(esc(r.error || 'Could not start the export.'), 'bad'); return; }
      if (hub) hub.watchRun(r.run, 'export', r.command);
      load();
    });
  };
  load();
})();
