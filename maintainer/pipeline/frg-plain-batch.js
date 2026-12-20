export const meta = {
  name: 'frg-plain-batch',
  description: 'FRG course, brief D: plain-language pass over a batch of lesson pages (edit, check, fix, run)',
  whenToUse: 'Brief D only, after maintainer/tools/plainprep.py has run for every lesson of the batch. args: {repo: repo root, lessons: [NN, ...] biggest page first, workers?: 6}',
  phases: [
    { title: 'Edit', detail: 'one Opus editor per lesson (maintainer/briefs/PLAIN-EDITOR.md)' },
    { title: 'Check', detail: 'one Sonnet checker per lesson and round (PLAIN-CHECKER.md)', model: 'sonnet' },
    { title: 'Fix', detail: 'a fresh Opus editor for the checker\'s findings, round 2 only' },
    { title: 'Run', detail: 'one Sonnet runner per lesson: plaincheck, build, traces, scans, words', model: 'sonnet' },
  ],
}

// Runs in the background; the coordinator (main session) handles every lesson not returned "clean", then runs the
// batch's end checks and commits. Models (learner 19 Dec): Opus for the editors, Sonnet for checkers and runners.
const A = args || {}
const LESSONS = (A.lessons || []).map(n => String(n).padStart(2, '0'))
const WORKERS = Math.min(A.workers || 6, 6)       // at most 6 agents at once (WORKING-RULES.md)
if (!LESSONS.length) throw new Error('args.lessons is empty')
const R = A.repo ? A.repo.replace(/\\/g, '/') : '.'
const RP = `${R}/work/reports/plainD`
const SP = `${R}/work/scratch/plainD`
// Lessons 76 and 79 run on the AMD card (RULES.md section 8); the rest on lavapipe.
const ENV = nn => (nn === '76' || nn === '79') ? 'maintainer/env-amd.sh' : 'maintainer/env.sh'
// Trace faults from before this pass (maintainer/README.md, "Where things stand"); their output before the pass is in
// work/scratch/plainD/traces-before/NN.txt for the coordinator to compare.
const KNOWN_TRACE = new Set(['10', '29', '38', '40', '46', '79'])

const COMMON = nn =>
  ` Repo: ${R} (work in Git Bash, from the repo root, after \`source ${ENV(nn)}\`). Python only from existing script ` +
  `files (never \`python -c\`, \`python -\` or a heredoc). No git command that changes anything, no commit. Do not ` +
  `mention AI or assistants in any file. If you cannot go on (a tool fails, a rule cannot be kept), stop and return ` +
  `status "blocked" with what blocks you.`

const EDIT = {
  type: 'object',
  properties: {
    status: { type: 'string', enum: ['done', 'blocked'] },
    requiredBefore: { type: 'integer' }, requiredAfter: { type: 'integer' },
    candidatesBefore: { type: 'integer' }, candidatesAfter: { type: 'integer' },
    plaincheck: { type: 'string', description: '"same", or its lines with the reason for each' },
    needs: { type: 'array', items: { type: 'string' }, description: 'only decisions the coordinator must make, with evidence; an empty array when there are none' },
  },
  required: ['status', 'requiredBefore', 'requiredAfter', 'candidatesBefore', 'candidatesAfter', 'plaincheck', 'needs'],
}
const CHECK = {
  type: 'object',
  properties: {
    findings: { type: 'integer' },
    items: { type: 'array', items: { type: 'string' }, description: 'one line each: line, what was lost or changed' },
    plaincheck: { type: 'string' },
  },
  required: ['findings', 'items', 'plaincheck'],
}
const RUN = {
  type: 'object',
  properties: {
    ok: { type: 'integer' }, notOk: { type: 'integer' },
    traces: { type: 'string', description: 'the last line traces.py printed' },
    required: { type: 'integer' }, limit: { type: 'integer' },
    report: { type: 'string', description: 'the not-ok rows, word for word; empty if none' },
  },
  required: ['ok', 'notOk', 'traces', 'required', 'limit', 'report'],
}

const editPrompt = nn =>
  `You are the editor for Lesson ${nn} in the plain-language pass of the FRG course. Read ` +
  `maintainer/briefs/PLAIN-EDITOR.md whole and follow it exactly, with NN = ${nn}. Edit only ` +
  `reference/lessons/${nn}/lesson.md and write only your report ${RP}/${nn}-editor.md.` + COMMON(nn)

const checkPrompt = (nn, r) =>
  `You are the checker for Lesson ${nn} in the plain-language pass of the FRG course` +
  (r === 1 ? '' : ', round 2') + `. Read maintainer/briefs/PLAIN-CHECKER.md whole and follow its steps exactly, ` +
  `with NN = ${nn}` +
  (r === 1
    ? `. The editor's report ${RP}/${nn}-editor.md is not evidence: check the diff yourself.`
    : `, with two changes: write the diff to ${SP}/${nn}.r2.diff and your report to ${RP}/${nn}-checker2.md. ` +
      `Since the first check (${RP}/${nn}-checker.md) the editor fixed its findings and may have cut words to keep ` +
      `the reading length from growing. Confirm each earlier finding is fixed, and look hardest at words removed: a ` +
      `cause ("since", "because", "so"), a qualifier, a "which one", a condition or a number's context dropped is a ` +
      `finding. The diff is against the original page, so check every changed passage.`) +
  ` A re-wrap alone is not a finding. Change no file except the diff and your report.` + COMMON(nn)

const fixPrompt = nn =>
  `You are the editor for Lesson ${nn} in the plain-language pass of the FRG course, second round. Read ` +
  `maintainer/briefs/PLAIN-EDITOR.md whole (its rules bind you; you continue an earlier editor's work), then ` +
  `${RP}/${nn}-editor.md and the checker's findings ${RP}/${nn}-checker.md. Follow the brief's "A second round". ` +
  `Edit only reference/lessons/${nn}/lesson.md and add to ${RP}/${nn}-editor.md.` + COMMON(nn)

const runPrompt = nn =>
  `You are the runner for Lesson ${nn} in the plain-language pass of the FRG course. Judge nothing and edit no ` +
  `page, tool or course file. In Git Bash, from the repo root ${R}, run \`source ${ENV(nn)}\`, then each command ` +
  `below in order, and note each one's result. Do not stop at a failure: run them all.\n` +
  `1. python maintainer/tools/plaincheck.py work/backups/plainD/${nn}.lesson.md reference/lessons/${nn}/lesson.md` +
  `   -- OK if it prints "plaincheck: same".\n` +
  `2. python maintainer/tools/heavy.py python maintainer/tools/build_one.py ${nn} 2>&1 | tail -8` +
  `   -- OK if it shows "prose rules on ... 0 faults", "0 texts outside their frame, 0 text collisions" and ` +
  `"signatures: all found".\n` +
  `3. python maintainer/tools/heavy.py python maintainer/tools/traces.py ${nn} 2>&1 | tail -3` +
  `   -- OK if the last line is "ALL HOLD"` +
  (KNOWN_TRACE.has(nn) ? ` (this lesson had trace faults before the pass: if not ALL HOLD, save the whole output ` +
    `to ${SP}/traces-after/${nn}.txt and report it not OK; the coordinator compares)` : '') + `.\n` +
  `4. python maintainer/tools/style4/blockscan.py ${nn} | tail -2   -- OK if it prints "${nn}: ok".\n` +
  `5. python maintainer/tools/style4/leaks.py ${nn} | tail -2   -- OK if its count of answer lines is the same as in ` +
  `${SP}/leaks/${nn}.txt (recorded before the pass).\n` +
  `6. python maintainer/tools/style4/words.py course/lessons/${nn}-*.html | tail -1   -- OK if "required" is at ` +
  `most the "required" in ${SP}/words/${nn}.txt.\n` +
  `7. python maintainer/tools/longsent.py ${nn}   -- for the record, always OK.\n` +
  `Write ${RP}/${nn}-runs.md: a table with one row per command (number, OK or NOT OK, the deciding output line). ` +
  `Return the counts, traces' last line, the required words and the limit, and the not-OK rows word for word.` +
  COMMON(nn)

async function lesson(nn) {
  const out = { lesson: nn }
  const e = await agent(editPrompt(nn), { label: `edit ${nn}`, phase: 'Edit', schema: EDIT })
  if (!e) return { ...out, status: 'failed', where: 'edit' }
  out.edit = e
  if (e.status === 'blocked') return { ...out, status: 'blocked', where: 'edit', needs: e.needs }
  const c1 = await agent(checkPrompt(nn, 1), { label: `check ${nn}`, phase: 'Check', schema: CHECK, model: 'sonnet' })
  if (!c1) return { ...out, status: 'failed', where: 'check' }
  out.check = c1
  if (c1.findings > 0) {
    const f = await agent(fixPrompt(nn), { label: `fix ${nn}`, phase: 'Fix', schema: EDIT })
    if (!f) return { ...out, status: 'failed', where: 'fix' }
    out.fix = f
    if (f.status === 'blocked') return { ...out, status: 'blocked', where: 'fix', needs: f.needs }
    const c2 = await agent(checkPrompt(nn, 2), { label: `re-check ${nn}`, phase: 'Check', schema: CHECK, model: 'sonnet' })
    if (!c2) return { ...out, status: 'failed', where: 're-check' }
    out.check2 = c2
  }
  const run = await agent(runPrompt(nn), { label: `run ${nn}`, phase: 'Run', schema: RUN, model: 'sonnet' })
  if (!run) return { ...out, status: 'failed', where: 'run' }
  out.run = run
  const real = a => (a || []).filter(n => !/^\s*(None|Nothing)\b/i.test(n)).length
  const open = (out.check2 ? out.check2.findings : 0) + run.notOk + real(e.needs) + real(out.fix && out.fix.needs)
  return { ...out, status: open > 0 ? 'escalate' : 'clean' }
}

// A pool of WORKERS loops: no more than WORKERS lessons at once, queue order kept (biggest page first).
let next = 0
const results = []
await parallel(Array.from({ length: Math.min(WORKERS, LESSONS.length) }, () => async () => {
  while (next < LESSONS.length) {
    const nn = LESSONS[next++]
    log(`${nn}: started`)
    const res = await lesson(nn).catch(err => ({ lesson: nn, status: 'failed', where: String(err) }))
    results.push(res)
    log(`${nn}: ${res.status}`)
  }
}))
results.sort((a, b) => LESSONS.indexOf(a.lesson) - LESSONS.indexOf(b.lesson))
return {
  clean: results.filter(r => r.status === 'clean').map(r => r.lesson),
  needCoordinator: results.filter(r => r.status !== 'clean'),
  all: results,
}
