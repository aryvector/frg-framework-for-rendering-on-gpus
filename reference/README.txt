Maintainer bundle: reference shaders for the course's specs. NOT for learners.
Kept outside the course zip so the answers are not shipped, and outside the
scratch directory so a container reset cannot take them. extract_refs.py rebuilds
more of them from the build transcripts if needed.

engine_reference/ — the implementation the engine's tests are proven
against (1250 of 1250 passing, 12 November). Reconstructed after Lesson 95 from the build transcripts (every
creation, append and in-place edit replayed in order) and this conversation
(Lessons 91-94). ApiVersion's four constexpr bodies were written fresh; the
originals left no trace. Run: engine_reference/verify_engine.sh <course root>

SPEC VERIFICATION (28 September) — one verifier for Linux and Windows
  spec_checks.txt     every spec check, 42 of them (12 November): each spec in shader-specs/ against the lesson's
                      current answer; the 7 November app-lesson checks are in spec_checks_retired.txt (RunApps judges those)
  verify_specs.cpp    runs the list: builds the measuring programs (g++ or cl), reference engine compiled once, images checked
                      only if made during this run
  verify_specs.sh     Linux: builds and runs it                 VerifySpecs.bat   Windows: the same (VerifyWindows test 24)
  (verify_all_specs.sh, the older bash verifier, was retired on 28 September, once this one passed 147 of 147 on Windows too)
  check_spec_or.sh    Linux: shadertool's "requires A or B" / "forbids A or B" lines (23 November, for discard: OpTerminateInvocation
                      up to glslang 15.3, OpDemoteToHelperInvocation from 15.4), 4 cases per glslangValidator given, 3 bad lines

PROBES (diagnostics for a GPU this machine does not have)
  probes/meshlaunch/  Lesson 90b: which task workgroups a mesh draw runs, for twelve launch shapes (24 November, for the
                      RX 9070 XT drawing no plot past about 16384). ProbeMeshLaunch.bat <course folder> on Windows,
                      probe.sh on Linux; see its README.md

REFERENCE APPS
  reference_apps/     each app lesson's two finished apps (NNa/Source, NNb/Source, written by tools/make_reference_apps.py),
                      the engine exerciser, and six older single apps kept only for their shaders (see its README.md)
  run_reference_apps.sh   Linux: puts them through the course's RunApps.sh on a scratch copy of the course
  VerifyReferenceApps.bat Windows: the same (VerifyWindows test 22)
