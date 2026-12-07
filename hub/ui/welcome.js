/* First launch: ask for the course folder once. The app accepts a folder only if it holds START-HERE.html. */
(function () {
  'use strict';
  var input = document.getElementById('course-path');
  var check = document.getElementById('check');
  var cont = document.getElementById('continue');
  var TICK = '<svg class="ic" viewBox="0 0 24 24" aria-hidden="true"><path d="m5.5 12.5 4 4 9-9"/></svg>';
  var ALERT = '<svg class="ic" viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="8.5"/><path d="M12 7.5v5.5M12 16.2v.3"/></svg>';

  function post(url, body) {
    return fetch(url, { method: 'POST', body: JSON.stringify(body) }).then(function (r) { return r.json(); })
      .catch(function () { return { ok: false, error: 'FRG Hub did not answer.' }; });
  }
  function show(kind, text) {
    check.className = 'first-check' + (kind ? ' ' + kind : '');
    check.innerHTML = (kind === 'ok' ? TICK : kind === 'bad' ? ALERT : '') + '<span></span>';
    check.lastChild.textContent = text;
  }

  var asked = 0;
  function test() {
    var path = input.value.trim(), n = ++asked;
    cont.disabled = true;
    if (!path) { show('', ''); return; }
    post('/hub/api/course', { path: path, check: true }).then(function (r) {
      if (n !== asked) return;                       // an older answer, after the field changed again
      if (r.ok) { show('ok', 'Found START-HERE.html. This is a course folder.'); cont.disabled = false; }
      else show('bad', r.error || 'This is not a course folder.');
    });
  }
  var timer = null;
  input.addEventListener('input', function () { clearTimeout(timer); timer = setTimeout(test, 250); });

  document.getElementById('browse').onclick = function () {
    post('/hub/api/browse', {}).then(function (r) { if (r.path) { input.value = r.path; test(); } });
  };
  function save() {
    if (cont.disabled) return;
    cont.disabled = true;
    post('/hub/api/course', { path: input.value.trim() }).then(function (r) {
      if (r.ok) location.replace('/hub/shell.html');
      else { show('bad', r.error || 'Could not save the folder.'); cont.disabled = false; }
    });
  }
  cont.onclick = save;
  input.addEventListener('keydown', function (e) { if (e.key === 'Enter') save(); });

  fetch('/hub/api/state', { cache: 'no-store' }).then(function (r) { return r.json(); }).then(function (s) {
    var p = s.course || s.suggest;
    if (p && !input.value) { input.value = p; test(); }
    input.focus();
  });
})();
