# Reference apps

Each app lesson's two finished apps, written against the engine's API the way each README asks — proof that the
assignment can be done as written, and that `RunApps` accepts the result. They are answers, so they live here, not in the
course.

- `NNa/Source/` and `NNb/Source/` — the app as a learner has it after the app's last step, written from the step-marked
  answer (`lessons/NN/answer/a` and `b`) by `../tools/make_reference_apps.py`, which empties each folder first.
- `exerciser/main.cpp` — every part of the object layer, built the way `RunApps` builds an app.
- `lesson58/`, `lesson62/`, `lesson97/`, `lesson120/`, `lesson121/`, `lesson122/` — older single apps, no longer run as
  apps: their shaders are what the measurements of Lessons 62, 97, 120, 121 and 122 (`lessons/NN/renders/`) read.

Run them on Linux with `../run_reference_apps.sh <course root> [lesson or app ...]`, and on Windows with
`..\VerifyReferenceApps.bat <course folder> [lesson or app ...]`, or as test 22 of `VerifyWindows.bat --references <this bundle>`.
Both copy the course to a scratch folder, put the reference engine and these apps into it, and run the real `RunApps`.
