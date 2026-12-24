/*
 * annotate.js — highlight-and-ask on every course page (docs/NOTES.html says how to use it).
 *
 *   ask       select text inside one block, press Ask, type a question, Save
 *   restore   on load, every saved note is marked again where it was made
 *   lost      a note whose text is no longer on the page is listed at the top of the page, still usable
 *   copy      "Copy for AI": the lesson and step, the whole paragraph, the marked text and the question
 *   overview  docs/QUESTIONS.html: every note on every page, with filters and links back
 *
 * The notes are saved by the course server, one file per page, in NOTEBOOK/annotations/<key>.json. Without the server
 * (a page opened from its file) this script does nothing.
 */
(function () {
  'use strict';
  var PROMPT_FIRST_LINE = 'I am studying a GPU programming course (Vulkan, C++). Answer briefly, at the level of this lesson.';
  var SERVER = /^(https?|frg):$/.test(location.protocol);   // OpenCourse, or FRG Hub (frg: on Linux)
  var SITE = window.FRG_SITE || { items: [], docs: [], parts: {}, catalogues: [] };
  var ROOT = (function () {
    var s = document.querySelector('script[src$="annotate.js"]');
    return s ? s.src.replace(/assets\/annotate\.js(\?.*)?$/, '') : '';
  })();
  var main = document.querySelector('main');
  if (!main) return;

  // --- small helpers ------------------------------------------------------------------------------------------------
  function el(tag, cls, text) { var e = document.createElement(tag); if (cls) e.className = cls; if (text != null) e.textContent = text; return e; }
  function button(label, cls) { var b = el('button', 'frg-btn' + (cls ? ' ' + cls : ''), label); b.type = 'button'; return b; }
  function squash(s) { return String(s == null ? '' : s).replace(/\s+/g, ' ').trim(); }
  // The site index holds titles as HTML text (an apostrophe is &#x27;): a textarea turns that back into plain text.
  function decode(s) { var t = document.createElement('textarea'); t.innerHTML = s; return t.value; }
  function sentence(s) { return /[.?!]$/.test(s) ? s : s + '.'; }
  function now() { return new Date().toISOString().slice(0, 19); }
  function pageOf(href) {                                      // lessons/57-workgroups-and-shared-memory.html
    var h = href.split('#')[0].split('?')[0];
    return h.indexOf(ROOT) === 0 ? decodeURIComponent(h.slice(ROOT.length)) : '';
  }
  function keyOf(page) {                                       // lessons--57-workgroups-and-shared-memory
    var parts = page.replace(/\.html$/, '').split('/');
    var stem = parts.pop();
    return (parts.length ? parts.join('-') : 'top') + '--' + stem;
  }
  // L57 for a lesson, M3 for a maths day, the whole name otherwise (chapter-1-1): no two pages share a label.
  function labelOf(page) {
    var stem = page.replace(/\.html$/, '').split('/').pop();
    var m = /^lessons\//.test(page) && /^(\d+)/.exec(stem);
    if (m) return 'L' + m[1];
    m = /^math-weekends\//.test(page) && /^(M\d+)-/.exec(stem);
    return m ? m[1] : stem;
  }
  var PAGE = pageOf(location.href);
  var KEY = keyOf(PAGE);
  var LABEL = labelOf(PAGE);
  var keyOk = /^[A-Za-z0-9_-]{1,120}$/.test(KEY);              // the server's own rule (NoteKey in frgcourse.cpp)

  var notes = [];                // this page's
  var broken = false;            // this page's file could not be read: show what we can, save nothing

  // Every page's notes: { key: [records] }, or { key: null } for a file that is not a list of notes. The server sends
  // each file's text as it is, and each is parsed alone, so a broken file stops only its own page.
  function load() {
    return fetch(ROOT + 'api/notes', { cache: 'no-store' }).then(function (r) {
      if (!r.ok) throw new Error('the course server answered ' + r.status);
      return r.json();
    }).then(function (files) {
      var all = {};
      Object.keys(files).forEach(function (k) {
        var v = null; try { v = JSON.parse(files[k]); } catch (e) {}
        all[k] = Array.isArray(v) ? v : null;
      });
      return all;
    });
  }
  function unreadable(key) { return 'NOTEBOOK/annotations/' + key + '.json is not a list of notes, so nothing on its page is saved: mend it or move it away'; }

  // Every change reads the page's notes from the server again, applies itself, and writes the whole array back. A
  // second tab on the same page then never loses the first tab's notes.
  function change(apply) {
    if (broken) return Promise.reject(new Error(unreadable(KEY)));
    return load().then(function (all) {
      if (all[KEY] === null) { broken = true; throw new Error(unreadable(KEY)); }
      var list = (all[KEY] || []).slice();
      var result = apply(list);
      return fetch(ROOT + 'api/notes/' + KEY, { method: 'POST', body: JSON.stringify(list) }).then(function (r) {
        if (!r.ok) return r.text().then(function (t) { throw new Error(t || 'the course server answered ' + r.status); });
        notes = list;
        sync();
        return result;
      });
    }, function () {
      throw new Error('the course server did not answer: is the OpenCourse window still open?');
    });
  }

  // --- the text of the page ---------------------------------------------------------------------------------------
  // Text that the course draws around the lesson (status, buttons, the rail, these notes' own boxes) is left out, so
  // the page's text is the same on every load.
  var SKIP = 'script, style, button, textarea, input, select, svg, .rail, .top-nav, #frg-status, .frg-check, .frg-verdict, ' +
             '.frg-note-ui, #frg-notes-all';
  var BLOCK = 'p, li, td, pre, h3';
  function textNodes(scope) {
    var out = [];
    var walk = document.createTreeWalker(scope, NodeFilter.SHOW_TEXT, { acceptNode: function (n) {
      return n.parentElement.closest(SKIP) ? NodeFilter.FILTER_REJECT : NodeFilter.FILTER_ACCEPT; } });
    var n; while ((n = walk.nextNode())) out.push(n);
    return out;
  }
  function anchorFor(node) {                                   // the enclosing step, else the heading above
    var e = node.nodeType === 1 ? node : node.parentElement;
    var bite = e.closest('.bite[id]');
    if (bite && main.contains(bite)) return bite.id;
    var heads = main.querySelectorAll('h2[id]'), id = '';
    for (var i = 0; i < heads.length; ++i)
      if (heads[i].compareDocumentPosition(e) & Node.DOCUMENT_POSITION_FOLLOWING) id = heads[i].id; else break;
    return id;
  }
  // The text nodes an anchor covers: a step's own, or a heading's up to the next heading; the whole page without one.
  function scopeNodes(anchor) {
    var a = anchor ? document.getElementById(anchor) : null;
    if (!a || !main.contains(a)) return textNodes(main);
    if (!a.matches('h2')) return textNodes(a);
    var heads = Array.prototype.slice.call(main.querySelectorAll('h2[id]'));
    var next = heads[heads.indexOf(a) + 1];
    return textNodes(main).filter(function (n) {
      return (a.compareDocumentPosition(n) & Node.DOCUMENT_POSITION_FOLLOWING) &&
             !(next && (next.compareDocumentPosition(n) & Node.DOCUMENT_POSITION_FOLLOWING));
    });
  }
  function joined(nodes) {
    var text = '', starts = [];
    for (var i = 0; i < nodes.length; ++i) { starts.push(text.length); text += nodes[i].data; }
    return { text: text, starts: starts, nodes: nodes };
  }
  function blockText(block) {
    var t = joined(textNodes(block)).text;
    return block.matches('pre') ? t.replace(/\s+$/, '') : squash(t);
  }
  function blockOf(node) { var e = node.nodeType === 1 ? node : node.parentElement; return e ? e.closest(BLOCK) : null; }

  // --- marks ----------------------------------------------------------------------------------------------------
  function marksOf(id) { return main.querySelectorAll('mark.frg-note[data-note="' + CSS.escape(id) + '"]'); }
  function paint(r) {
    var marks = marksOf(r.id);
    for (var i = 0; i < marks.length; ++i) {
      marks[i].classList.toggle('answered', !!r.answer);
      marks[i].title = r.id + (r.answer ? ' (answered)' : ' (open)') + ': ' + r.question;
    }
  }
  // Marks the text from offset a to offset b of a joined scope, one <mark> per text node it crosses.
  function wrap(j, a, b, r) {
    var first = true;
    for (var i = j.nodes.length - 1; i >= 0; --i) {
      var n = j.nodes[i], s = j.starts[i], e = s + n.data.length;
      if (e <= a || s >= b) continue;
      var from = Math.max(a, s) - s, to = Math.min(b, e) - s;
      var piece = n;
      if (to < piece.data.length) piece.splitText(to);
      if (from > 0) piece = piece.splitText(from);
      if (!/\S/.test(piece.data) && piece.parentElement.matches('tr, tbody, table, ul, ol')) continue;
      var m = document.createElement('mark');
      m.className = 'frg-note'; m.dataset.note = r.id;
      piece.parentNode.insertBefore(m, piece); m.appendChild(piece);
      first = false;
    }
    if (first) return false;
    var m0 = marksOf(r.id)[0];                                 // the first piece carries the id, and takes the focus
    m0.id = 'note-' + r.id; m0.tabIndex = 0; m0.setAttribute('role', 'button');
    paint(r);
    return true;
  }
  function common(a, b, fromEnd) {
    var n = 0, i = a.length - 1, k = b.length - 1;
    if (fromEnd) { while (i >= 0 && k >= 0 && a.charAt(i) === b.charAt(k)) { ++n; --i; --k; } }
    else { while (n < a.length && n < b.length && a.charAt(n) === b.charAt(n)) ++n; }
    return n;
  }
  // Finds the note's quote in its anchor (then anywhere on the page). Of several copies, the one whose surroundings
  // match the saved prefix and suffix best.
  function place(r) {
    if (!r.quote) return false;
    var tries = [scopeNodes(r.anchor), textNodes(main)];
    for (var t = 0; t < tries.length; ++t) {
      var j = joined(tries[t]), best = -1, score = -1, at = j.text.indexOf(r.quote);
      while (at >= 0) {
        var sc = common(j.text.slice(Math.max(0, at - 30), at), r.prefix || '', true) +
                 common(j.text.slice(at + r.quote.length, at + r.quote.length + 30), r.suffix || '', false);
        if (sc > score) { score = sc; best = at; }
        at = j.text.indexOf(r.quote, at + 1);
      }
      if (best >= 0) return wrap(j, best, best + r.quote.length, r);
    }
    return false;
  }
  function unmark(id) {
    var marks = marksOf(id);
    for (var i = 0; i < marks.length; ++i) {
      var m = marks[i], p = m.parentNode;
      while (m.firstChild) p.insertBefore(m.firstChild, m);
      p.removeChild(m); p.normalize();
    }
  }

  // --- notes that lost their place --------------------------------------------------------------------------------
  var lostBox = null;
  function showLost(list) {
    if (lostBox) { lostBox.parentNode.removeChild(lostBox); lostBox = null; }
    if (!list.length) return;
    lostBox = el('div', 'frg-note-ui frg-note-lost');
    lostBox.appendChild(el('strong', null, 'Notes that lost their place'));
    lostBox.appendChild(el('p', null, 'The text these notes marked is no longer on this page (the page has changed since). ' +
      'They are kept: open one to read, copy, answer or delete it.'));
    var ul = el('ul');
    list.forEach(function (r) {
      var li = el('li'); li.id = 'note-' + r.id;
      var b = button('Open ' + r.id, 'small');
      b.addEventListener('click', function () { openNote(r, b); });
      li.appendChild(b);
      li.appendChild(document.createTextNode(' ' + r.question + ' '));
      li.appendChild(el('q', null, r.quote));
      ul.appendChild(li);
    });
    lostBox.appendChild(ul);
    var status = document.getElementById('frg-status');
    var h1 = main.querySelector('h1');
    var after = status && main.contains(status) ? status : h1;
    if (after) after.parentNode.insertBefore(lostBox, after.nextSibling); else main.insertBefore(lostBox, main.firstChild);
  }
  // Marks every note in the list that has no mark yet, removes marks of notes no longer in it, and repaints the rest.
  function sync() {
    unmarkPending();
    var ids = {};
    notes.forEach(function (r) { ids[r.id] = true; if (marksOf(r.id).length) paint(r); else place(r); });
    var marks = main.querySelectorAll('mark.frg-note'), gone = {};
    for (var i = 0; i < marks.length; ++i) if (!ids[marks[i].dataset.note]) gone[marks[i].dataset.note] = true;
    Object.keys(gone).forEach(unmark);
    refreshLost();
  }
  function lostNotes() { return notes.filter(function (r) { return !marksOf(r.id).length; }); }

  // --- the popover ------------------------------------------------------------------------------------------------
  var pop = null, popFor = null, popReturn = null, popDirty = false;
  function closePop(force) {
    if (!pop) return true;
    if (popDirty && !force && !window.confirm('Close without saving? What you typed is lost.')) return false;
    if (popFor && popFor.isNew) unmarkPending();              // a new note that was never saved leaves no mark
    pop.parentNode.removeChild(pop); pop = null; popFor = null; popDirty = false;
    if (popReturn && document.contains(popReturn)) popReturn.focus();
    popReturn = null;
    return true;
  }
  function placePop(rect) {
    var w = Math.min(400, document.documentElement.clientWidth - 16);
    pop.style.width = w + 'px';
    pop.style.left = Math.max(8, Math.min(window.scrollX + rect.left, window.scrollX + document.documentElement.clientWidth - w - 8)) + 'px';
    // Below the text, or above it when only above is there room for the whole box.
    var h = pop.offsetHeight, below = window.innerHeight - rect.bottom - 8;
    var above = h + 8 <= rect.top && h > below;
    pop.style.top = (window.scrollY + (above ? rect.top - h - 8 : rect.bottom + 8)) + 'px';
  }
  function passageOf(r) {
    var m = marksOf(r.id)[0];
    var b = m && blockOf(m);
    // A note that lost its place has only the text saved around it: say so, rather than pass a cut fragment as the passage.
    return b ? blockText(b) : '(this passage has since changed; the text around the highlight was) ...' + squash((r.prefix || '') + r.quote + (r.suffix || '')) + '...';
  }
  function promptFor(r, question) {
    return PROMPT_FIRST_LINE + '\n\n' + r.heading + '\n\nPassage:\n> ' + passageOf(r).replace(/\n/g, '\n> ') +
           '\n\nHighlighted: "' + squash(r.quote) + '"\n\nMy question: ' + question + '\n';
  }
  function copyText(text) {
    if (navigator.clipboard && navigator.clipboard.writeText) return navigator.clipboard.writeText(text);
    return new Promise(function (ok, fail) {
      var t = el('textarea'); t.value = text; t.style.position = 'fixed'; t.style.opacity = '0';
      document.body.appendChild(t); t.select();
      var done = false; try { done = document.execCommand('copy'); } catch (e) {}
      document.body.removeChild(t);
      if (done) ok(); else fail(new Error('copy refused'));
    });
  }
  // r is a saved note, or a new one (r.isNew) that is not saved until Save is pressed.
  function openNote(r, from, rect) {
    if (!closePop()) return;
    popFor = r; popReturn = from || null;
    pop = el('div', 'frg-note-ui frg-note-pop');
    pop.setAttribute('role', 'dialog'); pop.setAttribute('aria-label', 'Note ' + r.id);
    var head = el('div', 'frg-note-head');
    head.appendChild(el('strong', null, r.id));
    head.appendChild(el('span', 'frg-note-state', r.isNew ? 'new' : r.answer ? 'answered' : 'open'));
    var x = button('×', 'small frg-note-close'); x.setAttribute('aria-label', 'Close');
    x.addEventListener('click', function () { closePop(); });
    head.appendChild(x);
    pop.appendChild(head);
    pop.appendChild(el('q', 'frg-note-quote', squash(r.quote).length > 160 ? squash(r.quote).slice(0, 157) + '...' : squash(r.quote)));

    var qId = 'frg-note-q', aId = 'frg-note-a';
    var ql = el('label', null, 'Your question'); ql.htmlFor = qId;
    var q = el('textarea'); q.id = qId; q.rows = 3; q.value = r.question || '';
    pop.appendChild(ql); pop.appendChild(q);

    var row1 = el('div', 'frg-note-row');
    var copy = button('Copy for AI');
    var said = el('span', 'frg-note-said'); said.setAttribute('aria-live', 'polite');
    copy.addEventListener('click', function () {
      copyText(promptFor(r, q.value.trim())).then(function () { said.textContent = 'Copied. Paste it into an AI chat.'; },
        function () { said.textContent = 'This browser refused to copy.'; });
    });
    row1.appendChild(copy); row1.appendChild(said);
    pop.appendChild(row1);

    var al = el('label', null, 'Answer'); al.htmlFor = aId;
    var a = el('textarea'); a.id = aId; a.rows = 5; a.value = r.answer || '';
    a.placeholder = 'Paste the answer here, then Save.';
    pop.appendChild(al); pop.appendChild(a);

    var err = el('p', 'frg-note-error'); err.setAttribute('role', 'alert');
    var row2 = el('div', 'frg-note-row');
    var save = button('Save', 'frg-note-save');
    var del = button(r.isNew ? 'Cancel' : 'Delete', 'frg-note-delete');
    row2.appendChild(save); row2.appendChild(del);
    pop.appendChild(row2); pop.appendChild(err);

    q.addEventListener('input', function () { popDirty = true; });
    a.addEventListener('input', function () { popDirty = true; });
    // The note as this box opened it. A save or delete that finds it changed since (by another tab) writes nothing:
    // the other tab's text is shown, this box keeps its own, and the next press goes ahead.
    var base = { question: r.question || '', answer: r.answer || '' };
    function changedElsewhere(rec) { return !r.isNew && (rec.question !== base.question || (rec.answer || '') !== base.answer); }
    function conflict(rec, again) {
      var e = new Error('changed elsewhere');
      e.newer = { question: rec.question, answer: rec.answer || '' }; e.again = again;
      return e;
    }
    function fail(e) {
      save.disabled = false; del.disabled = false;
      if (!e.newer) { err.textContent = 'Not saved: ' + sentence(e.message) + ' What you typed is still here; press Save again.'; return; }
      base = e.newer;
      err.textContent = 'Nothing changed: another tab changed this note since you opened it. It now says: question "' +
        e.newer.question + '"; answer "' + (e.newer.answer || '(none)') + '". Your text is still here: keep what you want, then press ' +
        e.again + ' again.';
    }
    save.addEventListener('click', function () {
      var question = q.value.trim(), answer = a.value.trim();
      if (!question) { err.textContent = 'Write a question first.'; q.focus(); return; }
      err.textContent = ''; save.disabled = true; del.disabled = true;
      change(function (list) {
        var at = -1;
        for (var i = 0; i < list.length; ++i) if (list[i].id === r.id) at = i;
        var rec = at >= 0 ? list[at] : null;
        if (rec && changedElsewhere(rec)) throw conflict(rec, 'Save');
        if (!rec) {
          if (r.isNew) {
            // Numbered after the highest number on the page, so an id is never given twice, even after a delete.
            var n = 0; list.forEach(function (x) { n = Math.max(n, x.n || 0); });
            rec = { id: LABEL + '-Q' + (n + 1), n: n + 1, page: PAGE, quote: r.quote, prefix: r.prefix, suffix: r.suffix,
                    anchor: r.anchor, heading: r.heading, question: '', answer: '', created: now(), answered: '' };
          } else rec = r;                                      // deleted in another tab: saved again from here
          list.push(rec);
        }
        if (rec.answer !== answer) rec.answered = answer ? now() : '';
        rec.question = question; rec.answer = answer;
        return rec;
      }).then(function (rec) {
        var wasNew = !!r.isNew;
        popDirty = false;
        closePop(true);
        var m = document.getElementById('note-' + rec.id);
        openNote(rec, m);
        if (pop) pop.querySelector('.frg-note-said').textContent = wasNew ? 'Saved as ' + rec.id + '.' : 'Saved.';
      }, fail);
    });
    del.addEventListener('click', function () {
      if (r.isNew) { unmarkPending(); popDirty = false; closePop(true); return; }
      if (!window.confirm('Delete ' + r.id + '? Its question and answer are removed from NOTEBOOK/annotations/.')) return;
      save.disabled = true; del.disabled = true;
      var m = marksOf(r.id)[0], back = m ? blockOf(m) : null;   // the mark goes: the focus returns to its paragraph
      change(function (list) {
        for (var i = list.length - 1; i >= 0; --i) if (list[i].id === r.id) {
          if (changedElsewhere(list[i])) throw conflict(list[i], 'Delete');
          list.splice(i, 1);
        }
      }).then(function () {
        if (back && document.contains(back)) { if (!back.hasAttribute('tabindex')) back.setAttribute('tabindex', '-1'); popReturn = back; }
        popDirty = false; closePop(true);
      }, fail);
    });
    pop.addEventListener('keydown', function (e) {
      if (e.key === 'Escape') { e.stopPropagation(); closePop(); return; }
      if (e.key !== 'Tab') return;                             // Tab goes round the box until it is closed
      var f = Array.prototype.filter.call(pop.querySelectorAll('button, textarea'), function (x) { return !x.disabled; });
      if (e.shiftKey && document.activeElement === f[0]) { e.preventDefault(); f[f.length - 1].focus(); }
      else if (!e.shiftKey && document.activeElement === f[f.length - 1]) { e.preventDefault(); f[0].focus(); }
    });

    document.body.appendChild(pop);
    placePop(rect || (from ? from.getBoundingClientRect() : main.getBoundingClientRect()));
    (r.isNew || !r.answer ? q : copy).focus({ preventScroll: true });
  }
  function refreshLost() { showLost(lostNotes()); }

  // --- asking -----------------------------------------------------------------------------------------------------
  var ask = null, pending = null;
  function hideAsk() { if (ask) { ask.parentNode.removeChild(ask); ask = null; } }
  function unmarkPending() { if (pending) { unmark(pending); pending = null; } }
  function showAsk(rect, text, onAsk) {
    hideAsk();
    ask = el('div', 'frg-note-ui frg-note-ask');
    if (onAsk) {
      var b = button('Ask');
      b.addEventListener('mousedown', function (e) { e.preventDefault(); });   // keep the selection while pressing
      b.addEventListener('click', function () { var go = onAsk; hideAsk(); go(); });
      ask.appendChild(b);
    } else ask.appendChild(el('span', null, text));
    document.body.appendChild(ask);
    ask.style.left = Math.max(8, Math.min(window.scrollX + rect.right - 20, window.scrollX + document.documentElement.clientWidth - 220)) + 'px';
    ask.style.top = (window.scrollY + rect.bottom + 6) + 'px';
  }
  function heading(node) {
    var item = null;
    for (var i = 0; i < SITE.items.length; ++i) if (SITE.items[i].url === PAGE) item = SITE.items[i];
    var h1 = main.querySelector('h1'), title = '';
    if (item) title = decode(item.title);
    else if (h1) { var c = h1.cloneNode(true), e = c.querySelectorAll('.emoji'); for (var k = 0; k < e.length; ++k) e[k].remove(); title = squash(c.textContent); }
    if (!title) title = squash(document.title);
    var parts = [/^lessons\//.test(PAGE) && item ? 'Lesson ' + title : title];
    var e2 = node.nodeType === 1 ? node : node.parentElement;
    var heads = main.querySelectorAll('h2'), h2 = null;
    for (var j = 0; j < heads.length; ++j) if (heads[j].compareDocumentPosition(e2) & Node.DOCUMENT_POSITION_FOLLOWING) h2 = heads[j]; else break;
    if (h2) parts.push(squash(h2.textContent));
    var bite = e2.closest('.bite[data-title]');
    if (bite) parts.push(bite.dataset.title);
    return parts.filter(Boolean).join(' > ');
  }
  function onSelect() {
    if (broken) { hideAsk(); return; }
    var sel = window.getSelection();
    if (!sel || sel.isCollapsed || !sel.rangeCount) { hideAsk(); return; }
    var range = sel.getRangeAt(0);
    if (!main.contains(range.commonAncestorContainer)) { hideAsk(); return; }
    var rect = range.getBoundingClientRect();
    // The blocks of the text actually selected. A triple-click ends at the start of the next block, which counts for
    // nothing here.
    var start = null, many = false, any = textNodes(main);
    for (var x = 0; x < any.length; ++x) {
      var t = any[x];
      if (!range.intersectsNode(t)) continue;
      var piece = t.data.slice(t === range.startContainer ? range.startOffset : 0, t === range.endContainer ? range.endOffset : t.data.length);
      if (!/\S/.test(piece)) continue;
      var blk = blockOf(t);
      if (!start) start = blk || t; else if (blk !== start) many = true;
    }
    if (!start) { hideAsk(); return; }
    // shortcut: one block per highlight, upgrade if multi-paragraph highlights are wanted
    if (many || !start.matches || !start.matches(BLOCK)) { showAsk(rect, 'Select within one paragraph'); return; }
    var anchor = anchorFor(start);
    var j = joined(scopeNodes(anchor)), a = -1, b = -1;
    for (var i = 0; i < j.nodes.length; ++i) {
      var n = j.nodes[i];
      if (!range.intersectsNode(n)) continue;
      var s = n === range.startContainer ? range.startOffset : 0;
      var e = n === range.endContainer ? range.endOffset : n.data.length;
      if (a < 0) a = j.starts[i] + s;
      b = j.starts[i] + e;
    }
    if (a < 0) { hideAsk(); return; }
    while (a < b && /\s/.test(j.text.charAt(a))) ++a;          // the quote without white space at its ends
    while (b > a && /\s/.test(j.text.charAt(b - 1))) --b;
    if (a >= b) { hideAsk(); return; }
    for (var k = 0; k < j.nodes.length; ++k) {                 // one note per piece of text
      var s2 = j.starts[k], e2 = s2 + j.nodes[k].data.length;
      if (e2 > a && s2 < b && j.nodes[k].parentElement.closest('mark.frg-note')) { showAsk(rect, 'This text already has a note: press its mark'); return; }
    }
    var quote = j.text.slice(a, b);
    var r = { isNew: true, id: '', quote: quote, prefix: j.text.slice(Math.max(0, a - 30), a), suffix: j.text.slice(b, b + 30),
              anchor: anchor, heading: heading(start), question: '', answer: '' };
    showAsk(rect, '', function () {
      var n = 0; notes.forEach(function (x) { n = Math.max(n, x.n || 0); });
      r.id = LABEL + '-Q' + (n + 1) + '?';                     // what it will be called; Save gives the final id
      pending = r.id; wrap(j, a, b, r);
      sel.removeAllRanges();
      var m = document.getElementById('note-' + r.id);
      openNote(r, m, m ? m.getBoundingClientRect() : rect);
    });
  }

  // --- the overview page: docs/QUESTIONS.html ------------------------------------------------------------------------
  function overview(box) {
    box.classList.add('frg-note-all');
    if (!SERVER) { box.appendChild(el('p', 'frg-note-error', 'Open the course with OpenCourse to see your questions: they are kept by the course server.')); return; }
    box.appendChild(el('p', null, 'Loading your questions...'));
    load().then(function (all) {
      box.textContent = '';
      var order = {}, titles = {}, i = 0;
      // The map and the Hub, then reading order with each part's catalogue after the part's last page, then the docs.
      var pages = [{ url: 'START-HERE.html', title: 'Start here (the map)' }, { url: 'HUB.html', title: 'Hub' }];
      SITE.items.forEach(function (it, n) {
        pages.push(it);
        var next = SITE.items[n + 1];
        if (!next || next.part !== it.part) (SITE.catalogues || []).forEach(function (c) { if (c.part === it.part) pages.push(c); });
      });
      pages.concat(SITE.docs || []).forEach(function (it) {
        var k = keyOf(it.url); if (!(k in order)) { order[k] = i++; titles[k] = decode(it.title); }
      });
      var keys = Object.keys(all).sort(function (x, y) {
        var a = x in order ? order[x] : 1e9, b = y in order ? order[y] : 1e9;
        return a !== b ? a - b : (x < y ? -1 : x > y ? 1 : 0);
      });
      var rows = [], unread = [];
      keys.forEach(function (k) { if (all[k] === null) unread.push(k); else all[k].forEach(function (r) { rows.push({ key: k, r: r }); }); });
      if (unread.length) box.appendChild(el('p', 'frg-note-error', 'Not shown: ' + unread.map(function (k) { return 'NOTEBOOK/annotations/' + k + '.json'; }).join(', ') + ', which ' + (unread.length > 1 ? 'are' : 'is') + ' not a list of notes.'));
      if (!rows.length) { box.appendChild(el('p', null, 'No questions yet. Select some text on any course page and press Ask.')); return; }
      var open = rows.filter(function (x) { return !x.r.answer; }).length;
      var filter = el('div', 'frg-filter'), list = el('div');
      var modes = [['all', 'All', rows.length], ['open', 'Open', open], ['answered', 'Answered', rows.length - open]];
      var mode = 'all';
      modes.forEach(function (m) {
        var b = button(m[1]); b.dataset.mode = m[0];
        b.appendChild(el('span', null, String(m[2])));
        b.addEventListener('click', function () { mode = m[0]; draw(); });
        filter.appendChild(b);
      });
      box.appendChild(filter); box.appendChild(list);
      function draw() {
        Array.prototype.forEach.call(filter.children, function (b) { b.classList.toggle('on', b.dataset.mode === mode); b.setAttribute('aria-pressed', b.dataset.mode === mode ? 'true' : 'false'); });
        list.textContent = '';
        var last = null, ul = null;
        rows.forEach(function (x) {
          var r = x.r;
          if (mode === 'open' && r.answer) return;
          if (mode === 'answered' && !r.answer) return;
          if (x.key !== last) {
            last = x.key;
            var page = r.page || '';
            var h = el('h3', null, titles[x.key] || page || x.key);
            list.appendChild(h);
            ul = el('ul', 'frg-note-list'); list.appendChild(ul);
          }
          var li = el('li', r.answer ? 'answered' : 'open');
          var a = el('a', 'frg-note-id', r.id);
          if (r.page) a.href = ROOT + r.page + '#note-' + encodeURIComponent(r.id);
          li.appendChild(a);
          li.appendChild(el('span', 'frg-note-state', r.answer ? 'answered' : 'open'));
          li.appendChild(el('div', 'frg-note-question', r.question));
          var qt = squash(r.quote);
          li.appendChild(el('q', 'frg-note-quote', qt.length > 80 ? qt.slice(0, 80) + '...' : qt));
          if (r.answer) li.appendChild(el('div', 'frg-note-answer', r.answer));
          ul.appendChild(li);
        });
        if (!list.firstChild) list.appendChild(el('p', null, mode === 'open' ? 'No open questions.' : 'No answered questions yet.'));
      }
      draw();
    }, function (e) { box.textContent = ''; box.appendChild(el('p', 'frg-note-error', 'Could not load your questions: ' + sentence(e.message))); });
  }

  // --- start --------------------------------------------------------------------------------------------------------
  var overviewBox = document.getElementById('frg-notes-all');
  if (overviewBox) overview(overviewBox);                     // says what to do when there is no server
  if (!SERVER || !keyOk) return;

  load().then(function (data) {
    if (data[KEY] === null) {
      broken = true;
      var p = el('p', 'frg-note-ui frg-note-error', sentence(unreadable(KEY)) + ' It must hold a list, [ ... ], written by the course.');
      main.insertBefore(p, main.firstChild);
      return;
    }
    notes = data[KEY] || [];
    notes.forEach(place);
    refreshLost();
    var m = /^#note-(.+)$/.exec(location.hash);
    if (m) {
      var id = decodeURIComponent(m[1]), target = document.getElementById('note-' + id), rec = null;
      notes.forEach(function (r) { if (r.id === id) rec = r; });
      if (target && rec) {
        for (var d = target.parentElement; d; d = d.parentElement) if (d.tagName === 'DETAILS') d.open = true;
        target.scrollIntoView({ block: 'center' });
        var b = target.tagName === 'LI' ? target.querySelector('button') : target;
        openNote(rec, b);
      }
    }
  }, function (e) {
    var p = el('p', 'frg-note-ui frg-note-error', 'Your notes could not be loaded: ' + sentence(e.message));
    main.insertBefore(p, main.firstChild);
    broken = true;
  });

  document.addEventListener('mouseup', function (e) {
    if (e.target.closest && e.target.closest('.frg-note-ui')) return;
    setTimeout(onSelect, 0);                                   // after the browser has settled the selection
  });
  document.addEventListener('keyup', function (e) {
    if (e.shiftKey && /^(Arrow|Home|End|Page)/.test(e.key) && !(e.target.closest && e.target.closest('.frg-note-ui'))) onSelect();
  });
  document.addEventListener('mousedown', function (e) {
    if (ask && !ask.contains(e.target)) hideAsk();
    if (pop && !pop.contains(e.target) && !(e.target.closest && e.target.closest('mark.frg-note')) && !popDirty) closePop();
  });
  function markOf(t) { return t.closest ? t.closest('mark.frg-note') : null; }
  function openMark(m) {
    var id = m.dataset.note, rec = null;
    notes.forEach(function (r) { if (r.id === id) rec = r; });
    if (rec) openNote(rec, m);
  }
  main.addEventListener('click', function (e) {
    var m = markOf(e.target);
    if (!m) return;
    var sel = window.getSelection();
    if (sel && !sel.isCollapsed) return;                       // the end of a drag that selects, not a press
    if (e.target.closest('a')) return;                         // a link inside the mark still goes where it says
    openMark(m);
  });
  main.addEventListener('keydown', function (e) {
    var m = markOf(e.target);
    if (m && (e.key === 'Enter' || e.key === ' ')) { e.preventDefault(); openMark(m); }
  });
  document.addEventListener('keydown', function (e) { if (e.key === 'Escape') { hideAsk(); if (pop) closePop(); } });
})();
