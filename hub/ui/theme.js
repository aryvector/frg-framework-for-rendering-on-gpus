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
  window.FRGHubTheme = {
    apply: apply,
    set: function (t) {
      try { localStorage.setItem('frg-theme', t); } catch (e) {}
      apply();
    }
  };
})();
