# FRG Hub

FRG Hub is a desktop app for taking the FRG course on Windows and Linux. It is one window that shows the course pages, runs the
course's checks when you press a button, and shows their output, results and pictures. You still write your code in
VS Code.

The app is built with Tauri 2. Tauri makes a small Windows program in Rust that shows web pages in WebView2, the web
view that is part of Windows 11, or in WebKitGTK on Linux. The hub's own pages are plain HTML, JavaScript and CSS, with
no framework.

The text below is written for Windows. [On Linux](#on-linux) says what is different there.

This file is for two readers: you, the learner, and whoever maintains the app later. You do not need to know Rust to
build and use it.

## Contents

- [What it does](#what-it-does)
- [What it never does](#what-it-never-does)
- [Build and run it while it is in development](#build-and-run-it-while-it-is-in-development)
- [Where its settings and files are](#where-its-settings-and-files-are)
- [Switches for tests and development](#switches-for-tests-and-development)
- [Run the tests](#run-the-tests)
- [Libraries](#libraries)
- [Build the installer](#build-the-installer)
- [On Linux](#on-linux)
- [Known limits](#known-limits)
- [Files in hub/](#files-in-hub)

## What it does

- **Reading.** Each course page opens inside the hub's window, in a frame, exactly as the course ships it. The page's
  own controls (theme, its Ctrl+K tree, ticks, its status box) work as they do in the browser.
- **Checks panel.** A panel at the bottom of a lesson, like VS Code's terminal. It shows the buttons that fit the
  lesson:
  - engine lesson: **Run tests**, with a menu: "Lesson NN and the ones before" (the default), "Only Lesson NN",
    "With file and line" (verbose) and "Memory check (slower)" (sanitize);
  - shader lesson: **Check shader**, with a file chip. The chip opens a file picker in the course folder. The default
    file is `yours.frag`, and the app keeps your choice for each lesson;
  - app lesson: **Run app** for NNa and for NNb, and an **In a window** tick box;
  - testing lesson: **Judge my tests**;
  - the warm-up: **Run fixit NNx**. The fixit's id is read from the page, not from the lesson number (Lesson 11's page
    warms up with 09a);
  - **Open in VS Code**: a menu with the lesson's own files;
  - the **…** menu: Review, Clean (dry run) and Clean;
  - **Stop**, while a check runs.

  The output shows live. When the check ends, the panel shows one result line ("Lesson 01: 1 of 12 pass") and the
  failing tests by short name, each with **[open]**, which opens the file at the line in VS Code. A compiler error's
  `file(line)` is a link too. The panel's height is kept. The panel is hidden on the hub's own pages.
- **Pictures.** After a shader check, an app run or a shader fixit, the panel shows "Yours" beside "The lesson's
  finished picture" (the picture from the page). It is there to compare by eye. The spec decides pass or fail.
- **Home.** Continue (the course's own rule for where you left off), the checks that fail now (newest first, each with
  Run and Open), your progress per part, the setup state, and links to the map (`START-HERE.html`), all lessons
  (`HUB.html`) and your questions (`docs/QUESTIONS.html`).
- **Setup page.** It runs `frg\CheckSetup.bat` once by itself after each start of the app, and shows one row per tool:
  C++ compiler, CMake, Vulkan SDK, glslangValidator, and VS Code (optional). A missing tool shows its fix, taken from
  `docs/WINDOWS-SETUP.md`. **Check again** runs the check again. **Show my GPU** runs `shadertool.bat --info` and
  shows your GPU's name. After you install a tool, close FRG Hub and start it again: a program that is already open
  does not see what an installer changed.
- **Projects.** Your own apps, built with the framework you write in the course. **Projects** in the top bar lists
  them, each with its status and its open to-dos, and makes a new one: a name (a letter, then letters, digits, `_`
  and `-`, 40 at most; not a name Windows keeps for a device, such as `CON` or `COM1`; not a name a project already
  has) and what it starts from: an **empty window app**, an **offscreen picture app**, or a **copy of an app
  lesson's app** that you passed (your `Apps\NNx\Source`). A project is a folder `Projects\NAME\` in the course
  folder (git ignores it): its code in `Source\`, its status and to-dos in `project.json`, your notes in `NOTES.md`.
  The project's page sets its status (idea, building, done), keeps its to-do list (add, tick, move up or down,
  delete) and its notes (saved as you type), lists its files, and opens the folder and its `main.cpp` in VS Code. The
  Checks panel under it has **Build and run** (`RunProject.bat NAME`, the first, second and fourth stages of
  `RunApps.bat`: your framework, the project, the run) and **In a window**; the output, the picture and Stop work as
  for an app lesson. Nothing in a project is graded or recorded. Home lists your projects too.
- **Export.** **Export FRG**, on the Projects page, makes your finished framework a folder of its own,
  `FRG-export-<date>`: FRG's headers and code, GLM, GLFW and stb_image with their licences, a CMake build for the
  library (it also installs FRG as a CMake package), a `build.bat`, the apps you choose (app lessons' apps you passed,
  as `apps\lesson-NNx`, and your projects), a README (what FRG is, how to build it, how to start a new app, the
  licences) and an MIT `LICENSE`. The course's pages, tests, progress and notes are not in it. It opens only when
  every engine lesson's tests have passed, by the results the course recorded; until then its button says which have
  not ("Lessons 88, 104 not passed yet"). The folder it goes in comes only from the Windows folder picker. The export
  is first written to a folder of the app's own in `%TEMP%`, built there and checked (`build.bat check`: FRG and the
  apps build, then the first app runs offscreen and must draw its picture), with the output in the Checks panel. Only
  then is it copied to the chosen folder, next to what is there (a second export the same day is
  `FRG-export-<date>-2`), and zipped if you asked. If the check fails, nothing is copied.
- **Top bar.** The tree button, Home, Projects, where you are ("Part 1 · Chapter 3 / title") with the lesson's state, the setup
  badge ("Setup: ready", "Setup: N missing" or "Setup: not checked") and Settings.
- **Course tree.** Parts, chapters and lessons, each with its state (done, failing, or failing after it passed once),
  and a find field. The tree stays open at the side when the window leaves the page at least 1000 px. Otherwise it is
  a drawer. The tree button hides or shows it, and the app keeps that choice. The hub has no Ctrl+K of its own: the
  pages keep theirs.
- **Notes.** The pages' own notes (highlights and questions) work as in the browser, and are saved in the course's
  `NOTEBOOK\annotations\`. The hub has no second notes tool.
- **First launch and Settings.** On the first start the app asks for the course folder once: the folder that holds
  `START-HERE.html`. It suggests one if it finds it at or above the app's own folder. **Browse…** opens the Windows
  folder picker. Settings can change the folder later, set the theme (light or dark, the same as the pages), and
  says whether VS Code's `code` command is found.
- **Links.** A link to an `https://` site opens in your default browser. Other links to other sites do not open. The
  window itself only ever shows the app's own address.

## What it never does

- **It opens no network port.** The pages load from `http://frg.localhost/`, an address that the app answers itself,
  inside the program (a custom protocol). No other program and no website can reach it. `tests/netstat.mjs` checks
  that the app and its WebView2 processes have no listening socket. (WebView2 itself does make outgoing connections
  to Microsoft. The tests saw them. Nothing listens.)
- **It changes no course file.** No page, script or source file under `course/` is edited, and nothing is added to the
  pages. The app writes only what the course's own helper (`OpenCourse.bat`) also writes: your ticks
  (`progress\manual\`), where you left off (`progress\session.json`) and your notes (`NOTEBOOK\annotations\`). Check
  results are written by the course's scripts, never by the app. Besides those it writes only your projects,
  `Projects\NAME\` (made from a template or from your own app, then `project.json` and `NOTES.md`), each file written
  beside the old one and then renamed over it, and an export, only into the folder you chose in the folder picker.
  An export or a new project copies files from inside the course folder only: it does not follow a junction or a
  link out of it.
- **It runs only the commands in this table.** A page asks for a kind, an id, a mode and maybe a file. The app checks
  each of them, then builds the command line from the table. Anything else is refused. The command runs in the
  course folder through `cmd.exe /d /s /c`, with no window and no input. One check runs at a time, because the
  scripts share their build folders.

| Kind | What the page may send | Command (in the course folder) |
|---|---|---|
| engine | a lesson number, 1 to 3 digits; mode `upto` (the default), `one`, `verbose` or `sanitize` | `frg\TestEngine.bat N upto`, `frg\TestEngine.bat N`, `frg\TestEngine.bat N verbose`, `frg\TestEngine.bat N sanitize` |
| engine-all | nothing | `frg\TestEngine.bat` |
| app | an app such as `56a`, `56b` or `56`; mode `window` | `RunApps.bat 56a`, `RunApps.bat 56a window` |
| fixit | a fixit such as `09a` | `FixIt.bat 09a` |
| judge | a lesson number | `JudgeTests.bat N` |
| shader | a lesson number and a file (default `yours.frag`) | `shadertool.bat --file "<file>" --check shader-specs/lessonNN.spec --verbose` |
| setup | nothing | `frg\CheckSetup.bat` |
| gpu | nothing | `shadertool.bat --info` |
| review | nothing | `frg\Review.bat` |
| clean | mode `dry` | `clean.bat`, `clean.bat --dry-run` |
| project | a project's name (the rule above); mode `window` | `RunProject.bat NAME`, `RunProject.bat NAME window` |
| export | nothing: the page cannot ask for it. The app starts it after `POST /hub/api/export` | `build.bat check`, in the export's own folder in `%TEMP%` |

Notes on the table:

- The lesson number goes to the script without leading zeros (`frg\TestEngine.bat 1` for Lesson 01): the script adds
  them itself. The spec name keeps two digits (`lesson02.spec`).
- A shader file must be inside the course folder, end in a shader extension (`.frag`, `.vert`, `.comp`, `.mesh`,
  `.task`, `.rgen`, `.rmiss`, `.rchit`, `.rahit`, `.rint`, `.rcall`) and hold none of `" & | < > ^ % !` and no
  control character (such as a line break).
- The app sets `TERM_PROGRAM=frg-hub` for the run (without it, `CheckSetup.bat` waits for a key at its end) and
  passes the progress folder as `FRG_PROGRESS_DIR`.
- **Stop** runs `taskkill /PID <pid> /T /F`, which also ends the programs the script started.
- Besides the table and `taskkill`, the app starts only VS Code: `code -g "<file>:<line>"`, for a file inside the
  course folder. It runs `code` by the full path where it found it on PATH, so a `code.bat` in the course folder
  never runs.
- The pages get no direct access to the app's Rust code (no Tauri commands). Everything goes through the
  `http://frg.localhost/` address. A request that writes, and every API request, is refused if it says it comes from
  another site (its `Origin` header must be `http://frg.localhost` or missing).
- Every answer says `X-Content-Type-Options: nosniff`, and every page gets a content security policy
  (`connect-src 'self'; form-action 'self'`), so a page can send requests only to the app. The text files the lessons
  link to (`.out`, `.sh`, `.py`, `.cpp`, `.c`, `.comp`, `.log`, as well as `.md`, `.txt`, `.spec`) are shown as plain
  text in the window, not saved as downloads.

## Build and run it while it is in development

To use the app, build the setup program and install it (see [Build the installer](#build-the-installer)). To work on
the app, build it from source and start it from its folder, as below.

You need:

- Rust, with its MSVC toolchain. Install it with rustup from rust-lang.org. It uses the Visual Studio Build Tools the
  course already needs. This machine has cargo 1.98.1.
- WebView2. It is part of Windows 11.
- The course's own tools (Build Tools, Vulkan SDK, a Vulkan driver), for the checks the app runs.

In a Command Prompt, from the repo folder:

```
cd hub\src-tauri
cargo build
target\debug\frg-hub.exe
```

The first `cargo build` downloads the Rust libraries it needs, so it needs the internet once. On the first start the
app asks for the course folder. Pick the repo's `course` folder.

To open a given course folder and save nothing in the settings:

```
target\debug\frg-hub.exe --course C:\path\to\a\course-copy
```

A debug build (the one `cargo build` makes) reads the pages in `hub\ui\` from disk. So a change to a page, a script
or a style in `hub\ui\` needs no rebuild: start the app again. A change to the Rust code in `hub\src-tauri\src\`
needs `cargo build`. A debug build is a console program: it prints to the terminal it was started from, or opens a
console window of its own. A release build has no console.

## Where its settings and files are

The app's identifier is `org.frg.hub`. Its own files are kept out of the course:

| File | What it holds |
|---|---|
| `%APPDATA%\org.frg.hub\settings.json` | the course folder, `{"course": "..."}` |
| `%APPDATA%\org.frg.hub\setup.json` | the output of the last finished setup check, with its time, for the setup page and the badge |
| `%APPDATA%\org.frg.hub\shader-files.json` | the shader file you chose per lesson, such as `{"02": "shaders/mine.frag"}` |
| `%LOCALAPPDATA%\org.frg.hub\` | WebView2's own folder for the app: the theme, the panel's height and whether the tree is hidden |
| `%LOCALAPPDATA%\FRG Hub\` | the installed program (`frg-hub.exe`) and its `uninstall.exe` |
| `%TEMP%\frg-hub-export-<time>\` | the last export, as it was built and checked before it was copied to your folder. The next export removes it |

The installed app and a debug build use the same `%APPDATA%\org.frg.hub\` and `%LOCALAPPDATA%\org.frg.hub\` (a debug
build started with `FRG_HUB_SETTINGS` uses another settings file).

A folder counts as a course folder only if it holds `START-HERE.html`. In the course folder, the scripts write your
results to `progress\results\`, and the app writes the ticks, the session and the notes as listed above.

## Switches for tests and development

| Switch | What it does | Works in |
|---|---|---|
| `--course <folder>` | uses this course folder and saves nothing. Settings cannot change the folder in this mode. A folder without `START-HERE.html` stops the app with a message | every build |
| `FRG_PROGRESS_DIR` (environment variable) | keeps progress in another folder instead of `<course>\progress`, as the course's own tools do. The app passes it on to every check it runs | every build |
| `--selftest <course folder>` | runs the route functions and the runner without a window, and prints `PASS` or `FAIL` per case (see the tests below) | debug builds only |
| `FRG_HUB_SETTINGS` (environment variable) | uses another settings file. `setup.json` and `shader-files.json` then go beside it. The tests use it so that they never touch your real settings. An app started with it is not held to "one FRG Hub at a time", so a test can run while your own FRG Hub is open | debug builds only |
| `--api <METHOD> <path>` | sends one request through the route functions and prints the answer (for `tests/compare.mjs`) | debug builds only |

The end-to-end tests also set `WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS=--remote-debugging-port=9222` for the app they
start. That opens a debugging port on this machine while the test runs. Never set it when you use the app.

## Run the tests

Rules for every test that starts the app:

- Use the **debug** build (`cargo build`). The tests rely on `FRG_HUB_SETTINGS`, which a release build ignores.
- Use a **scratch copy** of the course, never your own course: the tests tick lessons, write results, lay answers over
  the code, build and clean. Use a new copy for each suite. `e2e-kinds.mjs` and `e2e-p4.mjs` refuse a folder named
  `course`, so give the copy another name.
- Run **one app test at a time**. They all use port 9222. Check that the port is free first
  (`netstat -ano | findstr :9222` shows no LISTENING line). The window opens and moves by itself while a test runs.
- Install the test tool once: in `hub\tests`, run `npm install`. It needs Node; this machine has Node v24.20.0.
- The tests that run checks need the course's tools on this machine (Build Tools, Vulkan SDK, a Vulkan driver).

The commands below are for Git Bash, as the test runs used. Start from the repo folder:

```
export PATH="/c/Windows/System32:$PATH"
REPO="$(cygpath -w "$(pwd)")"
HUB="$REPO\hub\src-tauri\target\debug\frg-hub.exe"
T='C:\tmp\hub-test'
```

`C:\Windows\System32` must come first on PATH: the course scripts call Windows' `find`, and Git Bash's own `find` has
another meaning. `C:\tmp\hub-test` is only an example: any scratch folder works.

Make a scratch copy of the course (here named `copy1`; change the name for each copy):

```
TU="$(cygpath -u "$T")"
mkdir -p "$TU"
git ls-files -co --exclude-standard course > "$TU/files.txt"
/usr/bin/tar -cf - -T "$TU/files.txt" --transform "s,^course/,copy1/," | /usr/bin/tar -xf - -C "$TU"
```

`/usr/bin/tar` is Git Bash's own `tar`. With `C:\Windows\System32` first on PATH, a plain `tar` is Windows' `tar`,
which stops with "Option --transform is not supported".

The suites, with what each expects (the numbers are from the runs of 19 December 2026, FRG Hub 0.2.0):

| Suite | Command | Expected |
|---|---|---|
| unit tests | `cd hub/src-tauri && cargo test` | `43 passed; 0 failed`. No window, no port |
| self-test | `FRG_HUB_SETTINGS="$T\sel\settings.json" FRG_PROGRESS_DIR="$T\sel\progress" "$HUB" --selftest "$T\copy1"` | `102 passed, 0 failed`, exit code 0. Its fixture goes to a new folder in `%TEMP%`. It also runs `frg\TestEngine.bat list` and `frg\CheckSetup.bat` in the copy |
| reading and the old API (`e2e.mjs`) | `node e2e.mjs --hub "$HUB" --course "$T\copy2" --progress "$T\progress2" --out "$T\out2"` | `44 passed, 0 failed`. The window opens three times |
| engine checks on Lesson 01 (`e2e-checks.mjs`) | `node e2e-checks.mjs --hub "$HUB" --course "$T\copy3" --progress "$T\progress3" --answer "$REPO\reference\lessons\01\answer" --out "$T\out3"` | `40 passed, 0 failed`, about 3 minutes. It lays Lesson 01's answer over the copy |
| every kind of check (`e2e-kinds.mjs`) | `node e2e-kinds.mjs --hub "$HUB" --course "$T\copy4" --progress "$T\progress4" --reference "$REPO\reference" --out "$T\out4"` | `44 passed, 0 failed`. It lays reference answers over the copy and builds the course helper first |
| home, setup, top bar, tree (`e2e-p4.mjs`) | `node e2e-p4.mjs --hub "$HUB" --course "$T\copy5" --progress "$T\progress5" --reference "$REPO\reference" --out "$T\out5"` | `135 passed, 0 failed` |
| projects and export (`e2e-projects.mjs`) | first, on a copy with the reference engine laid over it (as `e2e-kinds.mjs` lays it), `frg\TestEngine.bat` in a Command Prompt with `FRG_PROGRESS_DIR` set to `$T\progress9`, so every engine lesson has passed; then `node e2e-projects.mjs --hub "$HUB" --course "$T\copy9" --progress "$T\progress9" --out "$T\out9"` | `52 passed, 0 failed`, about 3 minutes after the engine run (about 2 minutes). It makes a project from each template, builds and runs them (one in a window, closed by the test), and exports through the real folder dialog. It then renames the copy away for a while, to build the export without the course |
| look and contrast (`look.mjs`) | `node look.mjs --hub "$HUB" --course "$T\copy6" --progress "$T\progress6" --out "$T\out6"` | `49 passed, 0 failed`, and `0 below AA` on every block of `out6\contrast.txt` (Projects, a project and Export included) |
| no listening socket (`netstat.mjs`) | `node netstat.mjs "$HUB" "$T\copy7" "$T\progress7" "$T\settings7.json"` | `LISTENING sockets of these processes: none`, exit code 0. It does not use port 9222 |
| same answers as the course helper (`compare.mjs`) | first, in a Command Prompt in a scratch copy, `tools\course\frgcourse.bat help` (it builds the helper); then `node compare.mjs --frgcourse "$T\copy8\tools\course\build\Release\frgcourse.exe" --hub "$HUB" --out "$T\cmp"` | `No difference.`, exit code 0. It uses the fixture in `hub\tests\fixture\`, not the copy |

Run the `node` commands from `hub\tests`. The screenshots go to `<out>\shots\`.

Three helpers in `hub\tests` are used by the tests and are not suites: `pick.ps1` picks a file in the app's real file
dialog, `pick-folder.ps1` a folder in its folder dialog, and `window-shot.ps1` takes a picture of the app's window. `icons.mjs` rebuilds the app icons in
`src-tauri\icons\` from two SVG drawings that are not in the repo.

## Libraries

The rule: nothing beyond the list below without a reason written here.

Rust (`hub/src-tauri/Cargo.toml`; the versions are the ones in `Cargo.lock`):

| Library | Version | Why |
|---|---|---|
| `tauri` | 2.13.0 | the window, WebView2 and the custom protocol that serves the pages with no network port |
| `tauri-build` | 2.8.0 | Tauri's build step (`build.rs`): reads `tauri.conf.json` and puts the icon in the program. Build only |
| `tauri-plugin-dialog` | 2.9.0 | the Windows pickers: the course folder, and the shader file |
| `tauri-plugin-opener` | 2.7.3 | opens an `https://` link in your default browser. It is called as a plain function and adds no commands that pages could call |
| `tauri-plugin-single-instance` | 2.5.5 | one FRG Hub at a time: a second start shows the open window and ends, so two apps never run checks in the same build folders |
| `serde` (with `derive`) | 1.0.229 | reads and writes the settings file |
| `serde_json` | 1.0.157 | JSON for the API answers and the app's own files |

Every other crate in `Cargo.lock` comes in through these. The plan also named `tauri-plugin-window-state`. It is not
used, so the window opens at 1280 x 820 each time and does not remember its size or place.

Tests only (`hub/tests/package.json`): `playwright-core` (`^1.50.0`, 1.65.2 in `package-lock.json`). It drives the
real app window through WebView2's debugging port. The core package downloads no browser.

The pages in `hub/ui/`: none. The fonts (JetBrains Mono, with its licence) are in `hub/ui/fonts/`.

To build the installer: `tauri-cli` (below). Rust and these libraries are needed only to build the app, not to use it.

## Build the installer

The installer is made with Tauri's command-line tool, `tauri-cli`. Install it once with `cargo install tauri-cli`.
This machine has 2.13.0: `cargo tauri --version` prints `tauri-cli 2.13.0`. Node is not needed. (Version 2.11.4 also
builds it, but prints one warning, `STATIC_VCRUNTIME is deprecated`, because it is older than the Tauri libraries.)

In a Command Prompt, from the repo folder:

```
cd hub\src-tauri
set "RUSTFLAGS=--remap-path-prefix=%USERPROFILE%=~"
cargo tauri build
```

The `set` line keeps your Windows user name out of the program. Without it, the program holds the paths of the Rust
libraries' source files (`C:\Users\<you>\.cargo\registry\...`), which Rust keeps for its error messages. With it, those
paths start with `~`. It works when the path of your user folder has no space in it.

The first build downloads NSIS 3.13 (a tool that makes Windows installers) and Tauri's NSIS plugin into
`%LOCALAPPDATA%\tauri\`, so it needs the internet once. A build takes about 2 minutes on this machine, more the first
time. The build prints no warning.

It makes one file, the setup program: `hub\src-tauri\target\release\bundle\nsis\FRG Hub_0.2.0_x64-setup.exe` (about
2.1 MB). Give that file to whoever installs FRG Hub. The program in `target\release\` is not the installed one: the
setup program holds its own copy.

What the setup program does:

- It installs for you only (`"installMode": "currentUser"`), so there is no administrator prompt. The program goes to
  `%LOCALAPPDATA%\FRG Hub\`: `frg-hub.exe` and `uninstall.exe`, nothing else.
- It adds **FRG Hub** to the Start menu. Its last page has a tick box, "Create desktop shortcut". A silent install
  (`/S`) always makes the desktop shortcut. Add `/NS` to make no shortcuts.
- It adds FRG Hub to Windows' list of installed apps (Settings > Apps), with the publisher "FRG". For the uninstaller
  it also keeps the install folder in the registry, under `HKCU\Software\FRG\FRG Hub`.
- WebView2: the setup program checks for it, as Tauri does by default. If it is missing, the setup program downloads
  Microsoft's WebView2 installer and runs it. Windows 11 already has WebView2.

The hub's pages are built into the program: `tauri.conf.json` names `hub\ui\` as `"frontendDist"`, so `cargo tauri
build` puts a copy of every file in it into `frg-hub.exe`. The installed app has no `ui` folder and never reads
`hub\ui\`. After a change in `hub\ui\`, build the installer again. A debug build still reads `hub\ui\` from disk.

The setup program is **not code-signed**. Signing needs a certificate, and this version has none. So when you run the
setup program, Windows SmartScreen may warn that the publisher is unknown. The setup program, the installed program
and the installed-apps entry hold no personal name or e-mail address: the publisher is "FRG" and the copyright is
empty. (The installed-apps entry's paths do name your own Windows user folder, as for any per-user program.)

A release build has no console window, and ignores `FRG_HUB_SETTINGS`, `--api` and `--selftest`: with them it opens its
window as usual and prints nothing. `--course` and `FRG_PROGRESS_DIR` work as in a debug build.

To uninstall, use Settings > Apps > FRG Hub > Uninstall, or run `%LOCALAPPDATA%\FRG Hub\uninstall.exe`. It removes
the program, the Start menu and desktop shortcuts, and the installed-apps entry. It never touches your course folder or
its `progress\`. It keeps your settings (`%APPDATA%\org.frg.hub\`), WebView2's folder (`%LOCALAPPDATA%\org.frg.hub\`)
and the `HKCU\Software\FRG\FRG Hub` key, unless you tick "Delete the application data" (or run it with `/S
/DELETEAPPDATA`). Then it deletes those two folders too. A debug build of the app uses the same WebView2 folder.

Phase 6 tested all of this on this machine, on 7 December 2026: a silent install, FRG Hub started from its Start menu
shortcut, the course folder chosen in the real folder dialog, Lesson 01's **Run tests**, the Setup page, closing the
window, and a silent uninstall. The scratch course copy and its `progress\` were byte for byte the same before and after
the uninstall.

## On Linux

From the repo folder:

```
./install.sh
```

It builds the hub and installs it for you only, with no `sudo`: the program is `~/.local/bin/frg-hub`, and FRG Hub is in
your app menu. The first time takes a few minutes, because it downloads the Rust libraries. It needs Rust (rustup.rs) and
WebKitGTK 4.1; when one is missing, it stops and names it. Run it again after a `git pull` to update. Tested on CachyOS
only.

The first install sets this copy's `course` folder, so the hub does not ask for it. A folder you chose yourself stays.
What differs from Windows:

| | Windows | Linux |
|---|---|---|
| The commands it runs | the table above, through `cmd.exe` | the same table with `.sh` for `.bat`, through `bash` |
| **Stop** | `taskkill /T` | ends the script's process group, so every program it started |
| Its settings | `%APPDATA%\org.frg.hub\` | `~/.config/org.frg.hub/` (or under `XDG_CONFIG_HOME`) |
| The web view's own files | `%LOCALAPPDATA%\org.frg.hub\` | `~/.local/share/org.frg.hub/` |
| An export's build script | `build.bat` | `build.sh` |
| The window's address | `http://frg.localhost/` | `frg://localhost/` |
| Window tests | the `e2e*.mjs` files | `node hub/tests/linux.mjs`, through WebKitWebDriver |

To remove it, run `./install.sh --uninstall`. Your course folder, progress and projects stay, and so do those two folders:
delete them too if you want its settings gone.

## Known limits

- One FRG Hub at a time. Starting it again shows the open window (and restores it if it was minimized). Windows may
  keep a full-screen program, such as a game, in front of it.
- One check at a time. A second one gets "A check is running. Wait for it to end, or press Stop."
- Closing the window ends a check that is still running, with every program it started. If the app is ended some
  other way (Task Manager, a crash), the check's programs can stay until they finish.
- Only the latest run is kept. Its output past 8 MB is not kept. The panel shows the last 5000 lines of it.
- The course folder must be on a drive letter: a network path (`\\server\share`) is refused, as is a file to open
  that is given by such a path. A mapped network drive (`Z:`) works.
- Once a course folder is set, only Settings' **Change** (the folder picker) can change it.
- **Open** and **[open]** need VS Code's `code` command on PATH. If it is missing, the app says how to install it.
- A "With file and line" (verbose) run records nothing, so the page keeps its last result. The panel says so.
- Tested at 100 % display scaling, at 1280 and 1920 px wide, on a machine with every tool installed.
- A project's name and an export's apps are checked by the app; the files inside a project's `Source\` are yours, and
  a project's build error shows in the panel as for an app lesson. Projects are not graded, so the panel says only
  whether the project built and ran.
- Export copies `frg\src` as it is: your framework, whatever else you put in it. Its check builds every app it holds,
  but runs only the first (by name).

## Files in hub/

```
hub/
  README.md        this file
  src-tauri/       the Rust program
    Cargo.toml, Cargo.lock, build.rs, tauri.conf.json, icons/
    src/main.rs      the window, the switches, the Workspace (the one place that knows the course and progress folders)
    src/serve.rs     the protocol handler: routes, path guard, origin check
    src/api.rs       the course's /api/ routes (ported from the course helper) and the hub's /hub/api/ routes
    src/runner.rs    the command table, one run at a time, Stop
    src/open.rs      Open in VS Code
    src/lesson.rs    what a lesson can run and which files are its own
    src/setup.rs     the setup page's rows, from CheckSetup's output
    src/settings.rs  settings.json and shader-files.json
    src/projects.rs  your projects: the name rule, a new project, project.json and NOTES.md
    src/export.rs    Export: the gate, the export written, checked, copied and zipped
    src/selftest.rs  --selftest
  ui/              the hub's own pages: shell.html (the frame, top bar, tree, Checks panel), hub.js, hub.css,
                   tokens.css, theme.js, home, setup, settings, welcome (first launch), projects, project, export,
                   fonts/
  tests/           the test suites above, fixture/ (a tiny course for the self-test and compare.mjs), package.json
```

`hub/src-tauri/target/`, `hub/src-tauri/gen/` and `hub/tests/node_modules/` are build output and are not tracked.
