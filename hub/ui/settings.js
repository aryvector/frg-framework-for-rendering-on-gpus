/* Settings: the course folder (saved, then the window starts again on it) and the theme. */
(function () {
  'use strict';
  var msg = document.getElementById('course-msg');
  var change = document.getElementById('change');
  function say(text, bad) { msg.hidden = !text; msg.textContent = text; msg.classList.toggle('bad', !!bad); }
  function post(url, body) {
    return fetch(url, { method: 'POST', body: JSON.stringify(body) }).then(function (r) { return r.json(); })
      .catch(function () { return { ok: false, error: 'FRG Hub did not answer.' }; });
  }

  fetch('/hub/api/state', { cache: 'no-store' }).then(function (r) { return r.json(); }).then(function (s) {
    document.getElementById('course').textContent = s.course || '';
    document.getElementById('course').parentNode.title = s.course || '';
    document.getElementById('about').textContent = 'FRG Hub ' + s.version + ' · Windows';
    var code = document.getElementById('code');
    code.innerHTML = s.code
      ? '<svg class="ic ok" viewBox="0 0 24 24" aria-hidden="true"><path d="m5.5 12.5 4 4 9-9"/></svg><span>VS Code is found</span>'
      : '<span class="bad">VS Code is not found. Install it, then start FRG Hub again.</span>';
    if (s.fromCommandLine) {
      change.disabled = true;
      say('Set with --course for this run. Nothing is saved.');
    }
  });

  change.onclick = function () {
    post('/hub/api/browse', {}).then(function (r) {
      if (!r.path) return;
      return post('/hub/api/course', { path: r.path }).then(function (s) {
        if (s.ok) window.top.location.replace('/hub/shell.html');
        else say(s.error || 'Could not change the folder.', true);
      });
    });
  };

  var seg = document.querySelectorAll('[data-theme-value]');
  function paint() {
    var t = document.documentElement.getAttribute('data-theme');
    seg.forEach(function (b) { b.setAttribute('aria-checked', String(b.getAttribute('data-theme-value') === t)); });
  }
  seg.forEach(function (b) { b.onclick = function () { window.FRGHubTheme.set(b.getAttribute('data-theme-value')); paint(); }; });
  window.addEventListener('storage', paint);
  paint();
})();
