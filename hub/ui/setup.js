/* Setup: each tool the course needs, from the last CheckSetup run (GET /hub/api/setup), with the fix from
   docs/WINDOWS-SETUP.md (on Linux: the install command). The check runs through the app's runner (kind setup) when this page opens and the last one is
   from before FRG Hub started; "Show my GPU" runs shadertool --info (kind gpu). */
(function () {
  'use strict';
  var hub = window.parent !== window ? window.parent.FRGHub : null;
  var $ = function (id) { return document.getElementById(id); };
  function esc(s) { return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;'); }
  // the guide's addresses as links: the shell opens https:// links in the default browser
  function linked(s) { return esc(s).replace(/\b((?:[a-z0-9-]+\.)+(?:com|org)(?:\/[\w\/#.-]*[\w\/#-])?)/g, '<a href="https://$1">$1</a>'); }
  var ICONS = { check: '<path d="m5.5 12.5 4 4 9-9"/>', x: '<path d="m6.5 6.5 11 11M17.5 6.5l-11 11"/>',
                alert: '<circle cx="12" cy="12" r="8.5"/><path d="M12 7.5v5.5M12 16.2v.3"/>' };
  function icon(n) { return '<svg class="ic" viewBox="0 0 24 24" aria-hidden="true">' + ICONS[n] + '</svg>'; }
  var lead = $('lead'), buttons = [$('check'), $('gpu')], busy = false;

  function checkedText(s) {
    if (!s.checked) return '';
    var at = new Date(s.checked * 1000);
    return ' Checked ' + (at.toDateString() === new Date().toDateString() ? 'today at ' + at.toTimeString().slice(0, 5) : at.toLocaleString()) +
      (s.current ? '.' : ', before FRG Hub was started.');
  }
  function render(s) {
    var rows = s.rows || [], miss = rows.filter(function (r) { return r.state === 'missing' && !r.optional; });
    if (!busy) {
      lead.className = 'p-lead' + (miss.length ? ' fail' : '');
      lead.innerHTML = !s.checked ? 'Not checked yet. Press Check again.'
        : miss.length ? icon('alert') + '<span>' + esc(miss.map(function (r) { return r.tool; }).join(', ')) + (miss.length === 1 ? ' is' : ' are') +
          ' missing. The lessons that need ' + (miss.length === 1 ? 'it' : 'them') + ' cannot build until ' + (miss.length === 1 ? 'it is' : 'they are') + ' installed.' + esc(checkedText(s)) + '</span>'
        : 'Every tool the lessons need is found.' + esc(checkedText(s));
    }
    $('rows').innerHTML = rows.map(function (r) {
      var cls = r.state === 'ok' ? 'ok' : r.state === 'unknown' ? 'skip' : r.optional ? 'opt' : 'miss';
      var badge = cls === 'ok' ? icon('check') + 'OK' : cls === 'skip' ? 'Not checked' : cls === 'opt' ? 'Not found' : icon('x') + 'Missing';
      return '<li class="su-row ' + cls + '"><span class="su-badge">' + badge + '</span><span class="su-tool">' + esc(r.tool) +
        (r.optional ? ' <span class="su-optional">optional</span>' : '') + '</span><span class="su-found">' + esc(r.found) + '</span>' +
        (r.fix && cls !== 'skip' ? '<p class="su-fix">' + linked(r.fix) + '</p>' : '') + '</li>';
    }).join('');
  }
  function load() {
    return fetch('/hub/api/setup', { cache: 'no-store' }).then(function (r) { return r.json(); }).then(function (s) { render(s); return s; });
  }

  // One run at a time in the whole app: a check already running in the Checks panel answers 409.
  function run(kind) {
    if (busy) return;
    busy = true;
    buttons.forEach(function (b) { b.disabled = true; });
    lead.className = 'p-lead';
    lead.innerHTML = '<span class="spin" aria-hidden="true"></span><span>' + (kind === 'setup' ? 'Checking the tools…' : 'Asking the GPU for its name…') + '</span>';
    fetch('/hub/api/run', { method: 'POST', body: JSON.stringify({ kind: kind }) }).then(function (r) { return r.json(); }).then(function (r) {
      if (!r.ok) {
        end(kind, null, /^A check is running/.test(r.error || '') ? 'A check is running in a lesson\'s Checks panel. Wait for it to end, then press ' +
          (kind === 'setup' ? 'Check again.' : 'Show my GPU.') : r.error || 'Could not start it.');
        return;
      }
      $('out-box').hidden = false;
      $('out').textContent = '';
      $('out-cmd').textContent = r.command;
      poll(kind, r.run, 0, '');
    }).catch(function () { end(kind, null, 'FRG Hub did not answer.'); });
  }
  function poll(kind, id, from, text) {
    fetch('/hub/api/runs/' + id + '?from=' + from, { cache: 'no-store' }).then(function (r) { return r.ok ? r.json() : { done: true, lost: true }; }).then(function (v) {
      if (v.text) {
        text += v.text;
        var out = $('out'), stick = out.scrollTop + out.clientHeight >= out.scrollHeight - 24;
        out.textContent = text;
        if (stick) out.scrollTop = out.scrollHeight;
      }
      if (!v.done) { setTimeout(function () { poll(kind, id, v.next, text); }, 250); return; }
      end(kind, v, v.lost ? 'The run is not known any more.' : v.stopped ? 'It was stopped.' : '', text);
    }).catch(function () { setTimeout(function () { poll(kind, id, from, text); }, 1000); });
  }
  function end(kind, v, problem, text) {
    busy = false;
    buttons.forEach(function (b) { b.disabled = false; });
    if (kind === 'gpu' && v && !problem) {
      var m = /^device\s*:\s*(.+)$/m.exec(text || '');
      $('gpu-line').hidden = false;
      $('gpu-line').innerHTML = m ? 'Your GPU: <strong>' + esc(m[1].trim()) + '</strong>' : 'The GPU check did not name a GPU. The output says why.';
    }
    load().then(function () {
      if (problem) { lead.className = 'p-lead fail'; lead.innerHTML = icon('alert') + '<span>' + esc(problem) + '</span>'; }
    });
    if (kind === 'setup' && hub) hub.refreshSetup();
  }
  if (window.FRGLinux) $('guide').href = '/docs/LINUX-SETUP.html';
  $('check').onclick = function () { run('setup'); };
  $('gpu').onclick = function () { run('gpu'); };

  // the last check is from before this start of FRG Hub (or there is none): check now, a new install shows at once
  load().then(function (s) { if (!s.current) run('setup'); }).catch(function () {});
})();
