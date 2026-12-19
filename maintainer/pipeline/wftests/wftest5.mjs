// Offline test of the WIN6 switches in frg-lesson-batch.js (porter, sheet, gate, leanReview).
import { readFileSync } from 'node:fs'
const src = readFileSync(process.argv[2], 'utf8').replace(/^export const meta/m, 'const meta')
const run = new Function('args', 'agent', 'parallel', 'log', 'phase', `return (async () => {${src}})()`)
const ok = (c, m) => { if (!c) { console.log('FAIL', m); process.exitCode = 1 } else console.log('ok  ', m) }

async function trial(args, behave) {
  const calls = []
  const agent = async (prompt, opts) => { calls.push({ label: opts.label, prompt, model: opts.model }); return behave(opts.label) }
  const parallel = thunks => Promise.all(thunks.map(t => t().catch(() => null)))
  const out = await run(args, agent, parallel, () => {}, () => {})
  return { out, calls, labels: calls.map(c => c.label) }
}
const mk = (gateFails, gateAgainFails) => label => {
  if (label.startsWith('port')) return { ok: 9, notOk: 0, report: 'x' }
  if (label.startsWith('write') || label.startsWith('evidence')) return { status: 'done', summary: 's', needs: [] }
  if (label.startsWith('gate fix')) return { status: 'done', fixed: ['R0-1'], disputed: [], needs: [] }
  if (label.endsWith('again')) return { ok: 9, notOk: gateAgainFails, report: 'x' }
  if (label.startsWith('gate')) return { ok: 9, notOk: gateFails, report: 'x' }
  if (label.startsWith('review')) return { E: 0, G: 0, S: 1, worst: [] }
}

// All four on, gate fails once: port, write, gate, gate fix, gate again, review; clean.
const on = { lessons: [71], shader: [71], porter: true, sheet: true, gate: true, leanReview: true }
let t = await trial(on, mk(2, 0))
ok(t.labels.join() === 'port 71,write 71,gate 71,gate fix 71,gate 71 again,review 71', 'order ' + t.labels.join())
ok(t.out.clean.join() === '71', 'clean')
ok(t.calls[0].model === 'sonnet' && t.calls[2].model === 'sonnet' && t.calls[4].model === 'sonnet', 'porter and gate runners on Sonnet')
ok(t.calls[1].model === undefined && t.calls[3].model === undefined, 'writer and gate fixer inherit (Opus)')
ok(t.calls[1].prompt.includes('EXAMPLE-SHEET.md') && t.calls[1].prompt.includes('evidence/INDEX.md'), 'writer prompt has both overrides')
ok(t.calls[2].prompt.includes('R = 0.') && t.calls[4].prompt.includes('R = 0b.'), 'gate runs are rounds 0 and 0b')
ok(t.calls[5].prompt.includes('RUNS-r0*') && t.calls[5].model === 'sonnet', 'lean review prompt, Sonnet')

// Gate passes: no gate fix.
t = await trial(on, mk(0, 0))
ok(t.labels.join() === 'port 71,write 71,gate 71,review 71', 'gate pass skips fixer: ' + t.labels.join())

// Gate fixer blocked: lesson returned blocked, not reviewed.
t = await trial(on, l => l.startsWith('gate fix') ? { status: 'blocked', fixed: [], disputed: [], needs: ['q'] } : mk(1, 0)(l))
ok(t.out.needCoordinator[0]?.where === 'gate fix' && !t.labels.includes('review 71'), 'blocked gate fix stops before review')

// Porter dies (null): the writer still runs.
t = await trial(on, l => l.startsWith('port') ? null : mk(0, 0)(l))
ok(t.labels.includes('write 71') && t.out.clean.join() === '71', 'dead porter is not fatal')

// Written / continued lessons: no porter, no gate.
t = await trial({ ...on, written: [71] }, mk(1, 0))
ok(!t.labels.some(l => l.startsWith('port') || l.startsWith('gate')), 'written lesson: no port, no gate')
t = await trial({ ...on, cont: { 71: 'x.jsonl' } }, mk(0, 0))
ok(!t.labels.some(l => l.startsWith('port')), 'continued writer: no porter')

// Switches off: the old prompts, no new stages.
t = await trial({ lessons: [71], shader: [71] }, mk(0, 0))
ok(t.labels.join() === 'write 71,review 71', 'off: old order ' + t.labels.join())
ok(!t.calls[0].prompt.includes('OVERRIDE') && !t.calls[1].prompt.includes('RUNS-r0'), 'off: old prompts')

// split (12 Dec): evidence writer between porter and page writer; Opus for both; not for continued or written lessons.
const sp = { lessons: [72], porter: true, sheet: true, gate: true, split: true }
t = await trial(sp, mk(0, 0))
ok(t.labels.join() === 'port 72,evidence 72,write 72,gate 72,review 72', 'split order ' + t.labels.join())
ok(t.calls[1].model === undefined && t.calls[2].model === undefined, 'evidence and page writers inherit (Opus)')
ok(t.calls[1].prompt.includes('EVIDENCE.md') && t.calls[1].prompt.includes('runs half'), 'evidence prompt')
ok(t.calls[2].prompt.includes('SPLIT, the page half') && t.calls[2].prompt.includes('EXAMPLE-SHEET.md'), 'page prompt has split + sheet')
t = await trial(sp, l => l.startsWith('evidence') ? { status: 'blocked', summary: 's', needs: ['q'] } : mk(0, 0)(l))
ok(t.out.needCoordinator[0]?.where === 'evidence' && !t.labels.includes('write 72'), 'blocked evidence stops before page writer')
t = await trial(sp, l => l.startsWith('evidence') ? null : mk(0, 0)(l))
ok(t.out.needCoordinator[0]?.where === 'evidence', 'dead evidence writer -> failed')
t = await trial({ ...sp, cont: { 72: 'x.jsonl' } }, mk(0, 0))
ok(!t.labels.some(l => l.startsWith('evidence')) && !t.calls.find(c => c.label === 'write 72').prompt.includes('SPLIT'), 'continued writer: no split')
t = await trial({ ...sp, written: [72] }, mk(0, 0))
ok(!t.labels.some(l => l.startsWith('evidence')), 'written lesson: no evidence writer')
