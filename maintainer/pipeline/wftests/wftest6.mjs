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
// batchIO + rounds 1 (12 Dec, Lessons 73-75): IO rule in writer, gate fixer and fixer; none in porter, runner,
// reviewer, re-checker; one fix round only, then escalate; every running agent gets the hidden-desktop line.
const io = { lessons: [73], porter: true, sheet: true, gate: true, batchIO: true, rounds: 1 }
const open = l => l.startsWith('review') ? { E: 1, G: 0, S: 0, worst: [] }
  : l.startsWith('fix') ? { status: 'done', fixed: ['E1'], disputed: [], needs: [] }
  : l.startsWith('run') ? { ok: 9, notOk: 0, report: 'x' }
  : l.startsWith('re-check') ? { openE: 1, openG: 0, open: ['E1'], newFindings: [] } : mk(1, 0)(l)
let t = await trial(io, open)
ok(t.labels.join() === 'port 73,write 73,gate 73,gate fix 73,gate 73 again,review 73,fix 73 r1,run 73 r1,re-check 73 r1', 'order ' + t.labels.join())
ok(t.out.needCoordinator[0]?.status === 'escalate', 'still open after round 1 -> escalate')
const has = l => t.calls.find(c => c.label === l).prompt.includes('FEWER CALLS')
ok(has('write 73') && has('gate fix 73') && has('fix 73 r1'), 'IO rule in writer, gate fixer, fixer')
ok(has('review 73') && has('re-check 73 r1'), 'IO rule (14 Dec) in reviewer and re-checker')
ok(!has('port 73') && !has('gate 73') && !has('run 73 r1'), 'IO rule nowhere else')
ok(!t.calls.some(c => c.prompt.includes('COORDINATOR FILES')), 'coordEdits off: no coordinator-file rule')
ok(t.calls.find(c => c.label === 'write 73').model === undefined, 'writeModel unset: writer inherits the session model')
const hid = l => t.calls.find(c => c.label === l).prompt.includes('hidden desktop')
ok(['port 73', 'write 73', 'gate 73', 'gate fix 73', 'fix 73 r1', 'run 73 r1'].every(hid), 'hidden-desktop line in every running agent')
t = await trial({ ...io, batchIO: false }, open)
ok(!t.calls.some(c => c.prompt.includes('FEWER CALLS')), 'batchIO off: no IO rule')
// WIN7 switches (14 Dec): writeModel, coordEdits, portOnly, ported, range 41-154.
t = await trial({ ...io, writeModel: 'sonnet', coordEdits: true }, open)
ok(t.calls.find(c => c.label === 'write 73').model === 'sonnet', 'writeModel sonnet: writer on Sonnet')
ok(t.calls.find(c => c.label === 'fix 73 r1').model === undefined, 'writeModel: fixer still inherits (Opus)')
const co = l => t.calls.find(c => c.label === l).prompt.includes('COORDINATOR FILES')
ok(co('fix 73 r1') && co('gate fix 73'), 'coordEdits: rule in fixer and gate fixer')
ok(!co('write 73') && !co('review 73') && !co('run 73 r1') && !co('port 73'), 'coordEdits: nowhere else')
ok(t.calls.find(c => c.label === 'fix 73 r1').prompt.includes('reports/win/73-COORD.md under'), 'coordEdits: names the lesson\'s COORD.md')
t = await trial({ lessons: [81, 83], portOnly: true }, open)
ok(t.labels.join() === 'port 81,port 83', 'portOnly: porters only ' + t.labels.join())
ok(t.out.clean.join() === '81,83' && !t.out.needCoordinator.length, 'portOnly: ported counts as done')
t = await trial({ lessons: [81, 83], portOnly: true, ported: [83] }, open)
ok(t.labels.join() === 'port 81', 'portOnly + ported: skips the ported one')
t = await trial({ ...io, lessons: [83], ported: [83] }, open)
ok(t.labels[0] === 'write 83' && t.calls[0].prompt.includes('OVERRIDE of steps 1, 2, 4 and 7'), 'ported: no porter, writer keeps the porter override')
t = await trial({ ...io, lessons: [154] }, open)
ok(t.labels[0] === 'port 154', '154 allowed')
let threw = false
try { await trial({ ...io, lessons: [155] }, open) } catch { threw = true }
ok(threw, '155 refused')
