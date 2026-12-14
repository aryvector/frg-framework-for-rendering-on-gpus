/*
 * status.js — the one rule for a lesson's state, shared by every page and the Hub.
 *
 * A lesson requires the checks that exist for it: "engine" (its tests), "app" (RunApps:
 * both of the lesson's apps, a and b, each recorded on its own) or, for a lesson with a
 * spec but no app, "shader" (shadertool --check). Maths days require nothing and are
 * ticked by hand.
 *
 *   green   every required check has passed at least once, or you marked it complete
 *   red     it was green, and the latest run of a required check failed (it stays ticked)
 *   normal  otherwise; a first attempt's failures are still shown, just not in red
 *
 * stale lists the checks whose tests or spec the course has changed since their last run (a git pull): the state
 * stays as it was, and the page asks for a rerun.
 */
(function (root, factory) {
  if (typeof module === 'object' && module.exports) module.exports = factory();
  else root.FRGStatus = factory();
}(typeof self !== 'undefined' ? self : this, function () {
  function pad(n) { return (n < 10 ? '0' : '') + n; }

  /** @param item  {key: 'L05'|'M3', num, requires: ['engine', ...]}
   *  @param progress  what /api/progress returns: {results, manual, session} */
  function stateOf(item, progress) {
    var results = (progress && progress.results) || {};
    var manual = (progress && progress.manual) || {};
    var now = (progress && progress.checksNow) || {};
    var reqs = item.requires || [];
    var checks = [];
    reqs.forEach(function (kind) {
      // An app lesson's two apps are two checks: app-56a and app-56b.
      (kind === 'app' ? ['a', 'b'] : ['']).forEach(function (app) {
        // "app1": a lesson that still has its one older app, recorded as app-NN.
        var key = (kind === 'app1' ? 'app' : kind) + '-' + pad(item.num) + app;
        var r = results[key] || null;
        // stale: the course has changed this check's tests or spec since the run (the run recorded their fingerprint,
        // the server reports today's). A result from before fingerprints were recorded is never called stale.
        var stale = !!(r && r.checks && typeof now[key] === 'string' && now[key] !== r.checks);
        checks.push({ kind: kind, app: app, record: r, passedEver: !!(r && r.firstPassed), failingNow: !!(r && r.status === 'fail'), stale: stale });
      });
    });
    var marked = !!manual[item.key];
    var allPassed = checks.length > 0 && checks.every(function (c) { return c.passedEver; });
    var complete = allPassed || marked;
    var broken = checks.filter(function (c) { return c.passedEver && c.failingNow; });
    var failing = checks.filter(function (c) { return c.failingNow; });
    var passedAt = checks.map(function (c) { return c.record && c.record.firstPassed; }).filter(Boolean).sort();
    return {
      state: broken.length ? 'red' : (complete ? 'green' : 'normal'),
      complete: complete,
      marked: marked,
      auto: allPassed,
      checks: checks,
      broken: broken,
      failing: failing,
      stale: checks.filter(function (c) { return c.stale; }),
      passedAt: passedAt.length ? passedAt[passedAt.length - 1] : (marked && manual[item.key].time) || null
    };
  }

  /** The first item, in reading order, that is not complete — or null. */
  function nextUnfinished(items, progress) {
    for (var i = 0; i < items.length; ++i) if (!stateOf(items[i], progress).complete) return items[i];
    return null;
  }

  return { stateOf: stateOf, nextUnfinished: nextUnfinished, pad: pad };
}));
