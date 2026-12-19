export const meta = {
  name: 'frg-lesson-batch',
  description: 'FRG course: write, review, fix and re-check a range of lessons (WIN5 briefs), four lessons at a time',
  whenToUse: 'Only after the learner says "Start working on x-x lessons". args: {lessons: [NN, ...] biggest page first, shader: [NN, ...], written?: [NN, ...] writer already done, reviewed?: {NN: {E, G}} start at fix round 1, startRound?: {NN: r} a reviewed lesson starts at fix round r, cont?: {NN: cut-off writer (for a reviewed lesson: fixer) transcript}, workers?: 4, rounds?: 3, checkModel?: "sonnet", runner?: true (fixers edit, a runner runs the checks), runModel?: "sonnet", porter?, sheet?, gate?, leanReview?, split?, batchIO?: WIN6 trial switches (off by default; batchIO = fewer, bigger reads and edits for writers, fixers and reviewers), writeModel?: "sonnet" (writer only), coordEdits?: fixers make factual edits to coordinator files, portOnly?: run only the porters, ported?: [NN] porter already ran}',
  phases: [
    { title: 'Port', detail: 'porter:true only: the mechanical runs before the writer (WIN6-PORTER.md)' },
    { title: 'Evidence', detail: 'split:true only: the runs half of the writer, EVIDENCE.md' },
    { title: 'Write', detail: 'one writer per lesson (WIN5-BRIEF.md)' },
    { title: 'Gate', detail: 'gate:true only: the standard checks before review, one fixer if any fails' },
    { title: 'Review', detail: 'one independent reviewer per lesson (WIN5-REVIEW.md)' },
    { title: 'Fix', detail: 'fresh fixer per round, from NN-WRITER.md and NN-REVIEW.md' },
    { title: 'Run', detail: 'runner per round: the standard checks plus the fixer\'s run list (WIN5-RUNNER.md)' },
    { title: 'Re-check', detail: 'fresh re-checker per round: only the findings and the touched lines' },
  ],
}

// Runs in the background; the coordinator (main session) handles every lesson returned as blocked or escalated.
const A = args || {}
const LESSONS = (A.lessons || []).map(n => String(n).padStart(2, '0'))
const SHADER = new Set((A.shader || []).map(n => String(n).padStart(2, '0')))
const WORKERS = A.workers || 4            // learner 6 Dec (after the 5-hour limit): 4 at once, not 6
const ROUNDS = A.rounds || 3
// Learner 6 Dec: reviewers and re-checkers on Sonnet; writers and fixers keep the session model (Opus).
const CHECK_MODEL = A.checkModel || 'sonnet'
// Learner 7 Dec: mechanical runs on Sonnet with exact steps. Fixers edit and write a run list; a runner runs the
// standard checks and that list (WIN5-RUNNER.md); the re-checker reads the runner's table. runner: false = old way.
const RUNNER = A.runner !== false
const RUN_MODEL = A.runModel || 'sonnet'
// Lessons whose writer already finished outside this run (e.g. resumed after a usage limit): start at the review.
const WRITTEN = new Set((A.written || []).map(n => String(n).padStart(2, '0')))
// Lessons whose writer was cut off (usage limit): {NN: transcript .jsonl of the cut-off writer}. The new writer continues.
const CONT = Object.fromEntries(Object.entries(A.cont || {}).map(([n, p]) => [String(n).padStart(2, '0'), p]))
// Lessons already written AND reviewed before this run: {NN: {E, G}} from NN-REVIEW.md. They start at fix round 1;
// for them, cont{NN} is the cut-off FIXER's transcript, not a writer's.
const REVIEWED = Object.fromEntries(Object.entries(A.reviewed || {}).map(([n, v]) => [String(n).padStart(2, '0'), v]))
// Reviewed lessons whose earlier fix rounds are done: {NN: r} starts at fix round r (reviewed{NN} then holds the E and
// G still open, and cont{NN} is round r's cut-off fixer).
const START = Object.fromEntries(Object.entries(A.startRound || {}).map(([n, v]) => [String(n).padStart(2, '0'), Number(v)]))
// WIN6 trial (learner 9 Dec, Lesson 71 first): each off unless set. porter: a Sonnet porter does the mechanical runs
// before the writer (maintainer/briefs/WIN6-PORTER.md); sheet: the writer reads maintainer/briefs/EXAMPLE-SHEET.md instead of Lesson 01
// three ways and lesson.py's docstring; gate: the runner's standard checks (round 0) run before the review, and one
// fixer clears what fails; leanReview: the reviewer skips the brief's steps and the old page in full.
const PORTER = !!A.porter, SHEET = !!A.sheet, GATE = !!A.gate, LEAN = !!A.leanReview
// split (learner 12 Dec, Lesson 72 first): the writer's work in two fresh Opus agents, so neither carries the other's
// tool output: an evidence writer (ports, runs, causes, EVIDENCE.md), then a page writer (steps 5, 6, 8, 9).
const SPLIT = !!A.split
// WIN7 (learner 14 Dec). writeModel: the writer's model (default: the session's, Opus); the fixer stays Opus.
// coordEdits: fixers may make factual edits to the coordinator's files themselves (blocked 71, 73, 75).
// portOnly: run only the porters (port ahead of the batches); ported: [NN] porter already ran, skip it.
const WRITE_MODEL = A.writeModel
const COORD_EDITS = !!A.coordEdits
const PORT_ONLY = !!A.portOnly
const PORTED = new Set((A.ported || []).map(n => String(n).padStart(2, '0')))
if (!LESSONS.length) throw new Error('args.lessons is empty: pass the range the learner named, biggest page first')
// 102-154: the learner decided the app lessons' shape on 14 Dec (WIN5-BRIEF.md, "App lessons from 83").
const out_ = LESSONS.filter(n => Number(n) > 154 || Number(n) < 41)
if (out_.length) throw new Error('lessons outside 41-154 (' + out_.join(', ') + ')')

// Paths in the prompts: under args.repo (the repo root, absolute) when given, else relative to the agents' working
// folder, which is the repo root (the folder that holds maintainer/ and course/). Every Bash call sources maintainer/env.sh.
const ROOT = String(A.repo || '').replace(/\\/g, '/').replace(/\/+$/, '')
const P = ROOT ? ROOT + '/' : ''
const T = `${P}maintainer/tools`, BR = `${P}maintainer/briefs`, RP = `${P}work/reports`, SC = `${P}work/scratch`
const NO_COORD = 'No coordinator answers you during this run. Where a brief says to ask or tell the coordinator, ' +
  'do everything that does not depend on the answer, write the question with its evidence in your report, and ' +
  'return status "blocked". Never guess a decision that the briefs reserve for the coordinator or the learner.'
// 8 Dec: two agents ended their turn to wait for a background run (or a Monitor) and were made to hand back mid-work.
const WAIT = ' Never end your turn while a run you started is still going: in this workflow your turn ending is your ' +
  'hand-back, and the run dies with it. Run commands in the foreground (Bash timeout up to 600000 ms). A run that can ' +
  'take longer: start it in the background with its output in a file and a last line "EXIT <code>", e.g. ' +
  '`(cmd > SCR/x.log 2>&1; echo "EXIT $?" >> SCR/x.log)`, then wait for it with foreground calls of ' +
  `\`python3 ${T}/waitfor.py SCR/x.log "EXIT " 540\`, repeated in the same turn until it prints "done". ` +
  'Do not use Monitor or run_in_background to wait.' +
  // 12 Dec: the learner plays games while batches run; heavy.py starts its command on a hidden desktop.
  ' Any run that opens a window (an app\'s --window, RunApps.bat ... window, a window.py) goes through ' +
  `\`python3 ${T}/heavy.py\`, never straight: heavy.py runs it on a hidden desktop, so no window reaches the screen.`
// batchIO (learner 12 Dec, Lessons 73-75 first): every tool call re-sends the agent's whole context, so fewer, bigger
// calls. In Lesson 72 the page writer spent 42 of its 93 Bash calls on small reads and a fixer 52 calls on single edits.
const IO = !!A.batchIO
const IO_RULE = ' FEWER CALLS (each tool call re-sends your whole context, so the number of calls is the cost): read ' +
  'a file once, in one call, whole or in large ranges (200 lines or more), not grep, then sed -n, then cat of the same ' +
  'file; grep only to find where to read, across many files in one call. Make several changes in one call: one Edit ' +
  'whose old text spans nearby changes, or, for changes spread over a file, one Python script file in SCR that makes ' +
  'them all (each old text asserted to occur exactly once, a backup first) run once. Run a check once after a group ' +
  'of changes, not after each change.'
// 14 Dec: review was 24% of the agents' cost (Trial 3) with 62 calls a lesson; same idea for reviewers and re-checkers.
const REVIEW_IO_RULE = ' FEWER CALLS (each tool call re-sends your whole context, so the number of calls is the ' +
  'cost): read a file once, in one call, whole or in large ranges (200 lines or more), not grep, then sed -n, then ' +
  'cat of the same file; grep only to find where to read, across many files in one call. Put the commands you need ' +
  'to check findings into one Python script file in SCR and run it once, not one small command each. Write the ' +
  'report in one Write call at the end (a later section: one Edit).'
const COORD_RULE = nn => ' COORDINATOR FILES (learner 14 Dec): when a finding needs an edit to a file WIN5-BRIEF.md lists as ' +
  '"The coordinator\'s" and the edit is factual (a comment, a test\'s description text, a README or expected.spec ' +
  'line, a header comment, a winport header line), make it yourself instead of blocking: back up first; grep every ' +
  'copy across the course and the bundle (the answer, engine_reference, sim/chunks.json, fixits) and change each the ' +
  'same way; put the checks it needs in your run list (reftest.py NN or TestEngine.bat NN after a test file, ' +
  'verify_fixits after a fixit, RunApps after an Apps/ file); append one line per edit to ' +
  `${RP}/win/${nn}-COORD.md under "## Fixer edits" (file:line, old -> new, why). Still blocked: a change to ` +
  'what a test checks, to an answer\'s behaviour (code other than comments), to a tool, a .bat file or lesson.py, ' +
  'and any decision the briefs reserve for the coordinator or the learner.'

const WRITER = {
  type: 'object',
  properties: {
    status: { type: 'string', enum: ['done', 'blocked'] },
    summary: { type: 'string', description: 'the brief\'s hand-back, at most 8 lines' },
    needs: { type: 'array', items: { type: 'string' }, description: 'questions for the coordinator, with evidence' },
  },
  required: ['status', 'summary', 'needs'],
}
const REVIEW = {
  type: 'object',
  properties: {
    E: { type: 'integer' }, G: { type: 'integer' }, S: { type: 'integer' },
    worst: { type: 'array', items: { type: 'string' } },
  },
  required: ['E', 'G', 'S', 'worst'],
}
const FIX = {
  type: 'object',
  properties: {
    status: { type: 'string', enum: ['done', 'blocked'] },
    fixed: { type: 'array', items: { type: 'string' } },
    disputed: { type: 'array', items: { type: 'string' }, description: 'id: why, with evidence' },
    needs: { type: 'array', items: { type: 'string' } },
  },
  required: ['status', 'fixed', 'disputed', 'needs'],
}
const RUN = {
  type: 'object',
  properties: {
    ok: { type: 'integer' }, notOk: { type: 'integer', description: 'FAIL + TIMEOUT + BROKEN + REFUSED rows' },
    report: { type: 'string' },
  },
  required: ['ok', 'notOk', 'report'],
}
const RECHECK = {
  type: 'object',
  properties: {
    openE: { type: 'integer' }, openG: { type: 'integer' },
    open: { type: 'array', items: { type: 'string' }, description: 'ids still open, each with one line why' },
    newFindings: { type: 'array', items: { type: 'string' }, description: 'faults the fixes brought in (E/G ids)' },
  },
  required: ['openE', 'openG', 'open', 'newFindings'],
}

const writePrompt = nn =>
  `You write Lesson ${nn} of the FRG course${SHADER.has(nn) ? ' (kind: Shader)' : ''}. Your brief is ` +
  `${BR}/WIN5-BRIEF.md: read it whole before anything else and follow it step by step. ` +
  `The batch plan's items for your lesson are in ${BR}/BATCH-PLAN.md. If ${RP}/win/${nn}-COORD.md ` +
  `exists, read it before you start: it holds the coordinator's answers for your lesson, and they bind you. ` +
  `${NO_COORD}${WAIT} When done, your report ${RP}/win/${nn}-WRITER.md exists; return its hand-back.` +
  (SHEET ? ` OVERRIDE of "Read first" items 2 and 3: read ${BR}/EXAMPLE-SHEET.md instead (the worked examples ` +
    `and lesson.py's directives, condensed, each excerpt with its file and lines). Open a full example page or ` +
    `lesson.py only for a question the sheet does not answer, and then only the lines you need.` : '') +
  (PORTER ? ` OVERRIDE of steps 1, 2, 4 and 7: a porter already ran them (${BR}/WIN6-PORTER.md). Read ` +
    `${SC}/style4w-${nn}/evidence/INDEX.md first. Done for you: step 1 whole; step 2's vuidcheck, checkstage ` +
    `and sh2py outputs; step 3's runs of every script sh2py converted (each .py is in the bundle's renders/ with its ` +
    `new .out, the diff in evidence/renders/); step 4's sim in ` +
    `SCR/sim.win with cmpsim.out; step 7's verify_fixits run (broken.txt and fixed.txt are new). Do not rerun what ` +
    `INDEX.md lists as complete; rerun only what you change. Still yours: give every difference its cause; port what ` +
    `INDEX.md lists as not run (NEEDS-PORT, UNKNOWN, mutations.py); delete the .sh files and fix page links and ` +
    `.noship; copy the new sim into lessons/${nn}/sim once compared; fixit page.md; steps 5, 6, 8 and 9. A porter ` +
    `row that failed or looks wrong: rerun it yourself and say so in your report.` : '') +
  (CONT[nn] && !REVIEWED[nn] ? ` CONTINUATION: an earlier writer did part of this lesson and was cut off by a usage limit. Do not ` +
    `start over. After the brief, run \`python3 ${T}/laststeps.py ${CONT[nn]} 60\` to see its last steps, then read ` +
    `its scratch ${SC}/style4w-${nn}/ and ${RP}/win/${nn}-WRITER.md if it exists. Its background ` +
    `runs died with it: check each output is complete before you use it, and rerun what is not. Its edits to the ` +
    `bundle and course are live: check them against the brief (backups are in its scratch) and finish the steps it ` +
    `had not done. Say in your report which steps you took over and which you redid.` : '') +
  (SPLIT && !CONT[nn] ? ` SPLIT, the page half (this overrides any "still yours" list above): an evidence writer ` +
    `did the runs half before you. Read ${SC}/style4w-${nn}/evidence/EVIDENCE.md after INDEX.md: for every ` +
    `platform-bound statement of the old page, the Windows value with its file:line (or why it goes); the cause of ` +
    `every Linux/Windows difference; the scripts renamed (old -> new); what cannot be verified here. Do not rerun a ` +
    `script, the sim or the fixit unless you change it; a number EVIDENCE.md lacks, find in renders/*.out, sim/ or ` +
    `fixits/${nn}a/ yourself (grep, read the lines). Yours: step 5 (with the page links to the renamed scripts), step ` +
    `6, step 7's page.md, step 8, and step 9 (append to ${nn}-WRITER.md, which the evidence writer started). If ` +
    `EVIDENCE.md is missing or a row is plainly wrong, do that part yourself and say so in your report.` : '') +
  (IO ? IO_RULE : '')

const evidencePrompt = nn =>
  `You do the runs half of Lesson ${nn} of the FRG course${SHADER.has(nn) ? ' (kind: Shader)' : ''}. A page writer ` +
  `rewrites the page after you, from what you leave. Your brief is ${BR}/WIN5-BRIEF.md: read "This machine", ` +
  `"Fences", "The steps" 1 to 4 and 7, "Known for 41-101" and "DECIDED BY THE LEARNER" (not "The text": you write ` +
  `no page text). If ${RP}/win/${nn}-COORD.md exists, read it: it binds you. A porter ran the mechanical part ` +
  `(${BR}/WIN6-PORTER.md): read ${SC}/style4w-${nn}/evidence/INDEX.md first and do not rerun what it ` +
  `lists as complete (if it is missing, do steps 1 to 4 yourself). Yours: port and run every script INDEX.md lists ` +
  `as not run or failed (UNKNOWN, NEEDS-PORT left, mutations.py) as step 3 says, into the bundle's renders/ with its ` +
  `.out; delete each .sh it replaces and fix renders/.noship; give every difference between the Linux and the ` +
  `Windows outputs its cause; read cmpsim and copy the new sim into lessons/${nn}/sim once compared (step 4). Do not ` +
  `edit lesson.md, diagrams.py, traces.cpp, variants.py or the fixit's page.md. Then write ` +
  `${SC}/style4w-${nn}/evidence/EVIDENCE.md, as short tables (one line a row): (1) every platform-bound ` +
  `statement of the old page (linux-lines/${nn}.txt, plus each number, count, size, version and quoted output in ` +
  `lesson.md and the fixit's page.md): the old text with its line, then the Windows value with its file:line, or ` +
  `"goes: why"; (2) each difference by cause; (3) scripts old -> new name, what each measures, shipped or .noship; ` +
  `(4) what cannot be verified here; (5) what the page writer must decide. Start ${RP}/win/${nn}-WRITER.md ` +
  `with step 9's items that are yours (scripts converted, differences by cause, cmpsim). ${NO_COORD}${WAIT} Return ` +
  `the hand-back in at most 8 lines.`

const reviewPrompt = nn =>
  `You review Lesson ${nn} of the FRG course${SHADER.has(nn) ? ' (kind: Shader)' : ''}. You did not write it. ` +
  `Your brief is ${BR}/WIN5-REVIEW.md (it tells you which parts of WIN5-BRIEF.md to read). ` +
  `Write ${RP}/win/${nn}-REVIEW.md as the brief says and return the counts and the worst three.` +
  (LEAN ? ` To keep your context small: of WIN5-BRIEF.md read only "This machine", "The text", "Known for 41-101" ` +
    `and "DECIDED BY THE LEARNER" (skip "Read first" and "The steps"); read section 1 of ` +
    `${BR}/EXAMPLE-SHEET.md for the eight rules if maintainer/RULES.md is long. Do not read SCR/old.html or ` +
    `SCR/lesson.md.linux whole: words.py gives the reading change, and grep them for a passage you need. Read ` +
    `${SC}/style4w-${nn}/evidence/INDEX.md and ${RP}/win/${nn}-RUNS-r0*.md if they exist (the ` +
    `porter's runs and the gate's checks): start from them instead of rerunning.` : '') +
  (IO ? REVIEW_IO_RULE : '')

const fixPrompt = (nn, r) =>
  `You fix Lesson ${nn} of the FRG course after its review (round ${r}). You are the writer's successor: ` +
  `read ${BR}/WIN5-BRIEF.md (its rules bind you), then ${RP}/win/${nn}-WRITER.md and ` +
  `${RP}/win/${nn}-REVIEW.md (the findings and every Re-check section). Fix every open E and G finding; ` +
  `take an S where it is right. Dispute a finding only with evidence (file:line or a run). ` +
  (RUNNER
    ? `Run only what you need to decide a fix (one trace, a grep, one script). Do NOT run the brief's step 8 list, ` +
      `build_one.py or traces.py over the whole lesson: a runner does that after you (${BR}/WIN5-RUNNER.md, ` +
      `"The standard checks"). Anything else a fix needs checked (a renders script you changed and its .out, ` +
      `verify_fixits after an answer or fixit change, resim, cmpsim, ship_one, checkstage) goes in ` +
      `${RP}/win/${nn}-RUNLIST-r${r}.md, one item per line: the exact command, then " -> expect: " and what ` +
      `it must print. A command there must not edit files (the runner refuses those): do every edit yourself. `
    : `Rerun what each fix touches (build_one.py ${nn} at least, and the checks the brief names for that kind of ` +
      `change). `) +
  `Back up before ` +
  `every change, as the brief says. Append "## Fixes, round ${r}" to ${nn}-WRITER.md: per finding id, what you ` +
  `changed (file:line) or why not. If ${RP}/win/${nn}-COORD.md exists, read it before you fix: it holds ` +
  `the coordinator's answers, and they bind you. ${NO_COORD}${WAIT}` +
  (r === (START[nn] || 1) && REVIEWED[nn] && CONT[nn] ? ` CONTINUATION: an earlier fixer of this round was cut ` +
    `off (a usage limit, or it handed back blocked or mid-work). Do not start over. Run \`python3 ${T}/laststeps.py ${CONT[nn]} 60\` to see its last steps; its edits ` +
    `are live (backups in ${SC}/style4w-${nn}/), and its background runs died with it. Check what it ` +
    `changed against the review, finish what it had not done, and rerun the checks.` : '') +
  (IO ? IO_RULE : '') + (COORD_EDITS ? COORD_RULE(nn) : '')

const recheckPrompt = (nn, r) =>
  `You re-check Lesson ${nn} of the FRG course (round ${r}). Your brief is ${BR}/WIN5-REVIEW.md, section ` +
  `"Cost" and its re-check rule: check only the findings in ${RP}/win/${nn}-REVIEW.md that are still open ` +
  `and the lines each fix touched (listed under "## Fixes, round ${r}" in ${RP}/win/${nn}-WRITER.md). ` +
  `A fix that brings in a new fault is a new finding. ` +
  (RUNNER
    ? `Then read ${RP}/win/${nn}-RUNS-r${r}.md (the runner's table): every row not OK is an open finding ` +
      `with id R${r}-<row>: E for a FAIL, TIMEOUT or BROKEN check, G for a REFUSED item. A row whose "expect" is ` +
      `itself wrong is not a finding: say why. No such file: finding E R${r}-0 "no runner report". `
    : '') +
  `Append "## Re-check ${r}" to ${nn}-REVIEW.md and return the counts still open.` +
  (IO ? REVIEW_IO_RULE : '')

const runPrompt = (nn, r) =>
  `You run the checks for Lesson ${nn} of the FRG course after fix round ${r}. Your brief is ` +
  `${BR}/WIN5-RUNNER.md: read it whole and follow it to the letter, with NN = ${nn} and R = ${r}. ` +
  `Do not judge, do not fix, edit no file except your report. Return the counts and the report path.${WAIT}`

const portPrompt = nn =>
  `You are the porter for Lesson ${nn} of the FRG course. Your brief is ${BR}/WIN6-PORTER.md: read it whole and ` +
  `follow it to the letter, with NN = ${nn}. Judge nothing and edit no page, tool or course file. Return the counts ` +
  `and the path of INDEX.md.${WAIT}`

const gateFixPrompt = (nn, r) =>
  `You fix Lesson ${nn} of the FRG course before its review. You are the writer's successor: read ` +
  `${BR}/WIN5-BRIEF.md (its rules bind you), then ${RP}/win/${nn}-WRITER.md and the runner's table ` +
  `${RP}/win/${nn}-RUNS-r${r}.md. Fix every row that is not OK (or show with evidence that its "expect" is ` +
  `wrong). Change nothing else. Back up before every change. Append "## Gate fixes" to ${nn}-WRITER.md: per row, what ` +
  `you changed (file:line). Do not rerun the standard checks yourself: a runner does that after you. ${NO_COORD}${WAIT}` +
  (IO ? IO_RULE : '') + (COORD_EDITS ? COORD_RULE(nn) : '')

async function lesson(nn) {
  const out = { lesson: nn, rounds: [] }
  const fresh = !(WRITTEN.has(nn) || REVIEWED[nn])
  if ((PORTER || PORT_ONLY) && fresh && !CONT[nn] && !PORTED.has(nn)) {
    // A porter that dies is not fatal: the writer then finds no INDEX.md and does the steps itself.
    out.port = await agent(portPrompt(nn), { label: `port ${nn}`, phase: 'Port', schema: RUN, model: RUN_MODEL })
  }
  if (PORT_ONLY) return { ...out, status: out.port ? 'ported' : 'failed', where: out.port ? undefined : 'port' }
  if (SPLIT && fresh && !CONT[nn]) {
    const ev = await agent(evidencePrompt(nn), { label: `evidence ${nn}`, phase: 'Evidence', schema: WRITER })
    if (!ev) return { ...out, status: 'failed', where: 'evidence' }
    out.evidence = ev
    if (ev.status === 'blocked') return { ...out, status: 'blocked', where: 'evidence', needs: ev.needs }
  }
  const w = !fresh
    ? { status: 'done', summary: `written before this run: ${RP}/win/${nn}-WRITER.md`, needs: [] }
    : await agent(writePrompt(nn), { label: `write ${nn}`, phase: 'Write', schema: WRITER, model: WRITE_MODEL })
  if (!w) return { ...out, status: 'failed', where: 'write' }
  out.writer = w
  if (w.status === 'blocked') return { ...out, status: 'blocked', where: 'write', needs: w.needs }
  if (GATE && fresh) {
    let g = await agent(runPrompt(nn, '0'), { label: `gate ${nn}`, phase: 'Gate', schema: RUN, model: RUN_MODEL })
    out.gate = [g]
    if (g && g.notOk > 0) {
      const f = await agent(gateFixPrompt(nn, '0'), { label: `gate fix ${nn}`, phase: 'Gate', schema: FIX })
      if (!f) return { ...out, status: 'failed', where: 'gate fix' }
      if (f.status === 'blocked') return { ...out, status: 'blocked', where: 'gate fix', needs: f.needs, fix: f }
      g = await agent(runPrompt(nn, '0b'), { label: `gate ${nn} again`, phase: 'Gate', schema: RUN, model: RUN_MODEL })
      out.gate.push(f, g)
    }
  }
  const rv = REVIEWED[nn]
    ? { E: REVIEWED[nn].E, G: REVIEWED[nn].G, S: 0, worst: [`reviewed before this run: ${RP}/win/${nn}-REVIEW.md`] }
    : await agent(reviewPrompt(nn), { label: `review ${nn}`, phase: 'Review', schema: REVIEW, model: CHECK_MODEL })
  if (!rv) return { ...out, status: 'failed', where: 'review' }
  out.review = rv
  let open = rv.E + rv.G
  for (let r = START[nn] || 1; open > 0 && r <= ROUNDS; r++) {
    const f = await agent(fixPrompt(nn, r), { label: `fix ${nn} r${r}`, phase: 'Fix', schema: FIX })
    if (!f) return { ...out, status: 'failed', where: `fix r${r}` }
    if (f.status === 'blocked') return { ...out, status: 'blocked', where: `fix r${r}`, needs: f.needs, fix: f }
    // A runner that dies is not fatal: the re-checker then finds no runner report and opens E R<r>-0.
    const run = RUNNER ? await agent(runPrompt(nn, r), { label: `run ${nn} r${r}`, phase: 'Run', schema: RUN, model: RUN_MODEL }) : null
    const c = await agent(recheckPrompt(nn, r), { label: `re-check ${nn} r${r}`, phase: 'Re-check', schema: RECHECK, model: CHECK_MODEL })
    if (!c) return { ...out, status: 'failed', where: `re-check r${r}` }
    out.rounds.push({ fix: f, run, recheck: c })
    open = c.openE + c.openG
    log(`${nn}: round ${r}, ${c.openE} E and ${c.openG} G open`)
  }
  return { ...out, status: open > 0 ? 'escalate' : 'clean' }
}

// A pool of WORKERS loops, so no more than WORKERS lessons (one agent each) run at once; queue order is kept.
let next = 0
const results = []
await parallel(Array.from({ length: Math.min(WORKERS, LESSONS.length) }, () => async () => {
  while (next < LESSONS.length) {
    const nn = LESSONS[next++]
    log(`${nn}: started`)
    const res = await lesson(nn).catch(e => ({ lesson: nn, status: 'failed', where: String(e) }))
    results.push(res)
    log(`${nn}: ${res.status}`)
  }
}))
results.sort((a, b) => LESSONS.indexOf(a.lesson) - LESSONS.indexOf(b.lesson))
return {
  clean: results.filter(r => r.status === 'clean' || r.status === 'ported').map(r => r.lesson),
  needCoordinator: results.filter(r => r.status !== 'clean' && r.status !== 'ported'),
  all: results,
}
