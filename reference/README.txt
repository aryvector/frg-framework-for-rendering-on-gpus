Maintainer folder: what the course is built and checked from. NOT for learners: it holds the answers.
Start at maintainer/README.md (in the repo root's maintainer folder). extract_refs.py rebuilds reference shaders from
build transcripts if needed.

engine_reference/ — the implementation the engine's tests are proven against (1250 of 1250 passing, 12 November).
Reconstructed after Lesson 95 from the build transcripts (every creation, append and in-place edit replayed in order)
and the record of Lessons 91-94. ApiVersion's four constexpr bodies were written fresh; the originals left no trace.
Run against it: VerifyReferenceApps.bat <course folder> builds a copy of the course with it as the learner's engine
and runs TestEngine.bat 151 upto there (VerifyWindows test 22).

SPEC VERIFICATION (28 September)
  spec_checks.txt     every spec check, 42 of them (12 November): each spec in shader-specs/ against the lesson's
                      current answer; the 7 November app-lesson checks are in spec_checks_retired.txt (RunApps judges those)
  verify_specs.cpp    runs the list: builds the measuring programs with cl, compiles the reference engine once, checks
                      images only if made during this run
  VerifySpecs.bat     builds and runs it (VerifyWindows test 24)

FIXITS
  fixits/<id>/        each fixit's fixed files; verify_fixits.py <course folder> proves the shipped version fails and the
                      fixed one passes (run it through maintainer/tools/heavy.py)

PROBES (diagnostics for a GPU this machine does not have)
  probes/meshlaunch/  Lesson 90b: which task workgroups a mesh draw runs, for twelve launch shapes (24 November, for the
                      RX 9070 XT drawing no plot past about 16384). ProbeMeshLaunch.bat <course folder>; see its README.md

REFERENCE APPS
  reference_apps/     each app lesson's two finished apps (NNa/Source, NNb/Source, written by tools/make_reference_apps.py),
                      the engine exerciser, and six older single apps kept only for their shaders (see its README.md)
  VerifyReferenceApps.bat  puts them through the course's RunApps.bat on a scratch copy of the course (VerifyWindows test 22)
