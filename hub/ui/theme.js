/* The theme of every hub page: the course pages' own choice (frg-theme in localStorage, the same origin), kept in step
   when a page in the frame changes it. */
(function () {
  'use strict';
  function apply() {
    var t = null;
    try { t = localStorage.getItem('frg-theme'); } catch (e) {}
    document.documentElement.setAttribute('data-theme', t === 'dark' ? 'dark' : 'light');
  }
  apply();
  window.addEventListener('storage', function (e) { if (e.key === 'frg-theme' || e.key === null) apply(); });
  // A POST to the app, its answer as JSON: { ok: false, error } when the app does not answer, { ok } when the answer is
  // not JSON. Every hub page loads this file, so this is the one copy.
  window.FRGPost = function (url, body) {
    return fetch(url, { method: 'POST', body: JSON.stringify(body) }).then(function (r) {
      return r.json().catch(function () { return { ok: r.ok }; });
    }).catch(function () { return { ok: false, error: 'FRG Hub did not answer.' }; });
  };
  // The pages write the course's commands and folders as Windows has them. On Linux a script is its .sh twin, started from
  // the course folder: frg\TestEngine.bat 1 is frg/TestEngine.sh 1, RunApps.bat 56a is ./RunApps.sh 56a.
  window.FRGLinux = /Linux/.test(navigator.platform);
  window.FRGCmd = function (s) {
    if (!window.FRGLinux) return s;
    return s.replace(/[\w.\\-]*\.bat\b/g, function (m) {
      m = m.replace(/\.bat$/, '.sh');
      return m.indexOf('\\') < 0 ? './' + m : m;
    }).replace(/\\/g, '/');
  };
  document.addEventListener('DOMContentLoaded', function () {
    document.querySelectorAll('[data-cmd]').forEach(function (e) { e.textContent = window.FRGCmd(e.textContent); });
  });
  window.FRGHubTheme = {
    apply: apply,
    set: function (t) {
      try { localStorage.setItem('frg-theme', t); } catch (e) {}
      apply();
    }
  };
})();
