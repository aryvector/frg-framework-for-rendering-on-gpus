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
  window.FRGHubTheme = {
    apply: apply,
    set: function (t) {
      try { localStorage.setItem('frg-theme', t); } catch (e) {}
      apply();
    }
  };
})();
