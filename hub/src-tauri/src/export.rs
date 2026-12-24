// Export: the finished framework as one standalone folder, FRG-export-<date>, with the apps the learner picks. Open only
// when every engine lesson's tests pass (the results the course recorded). The export is written to a folder of the
// app's own in the temporary folder, built there with its own build.bat or build.sh (check: FRG, the apps, one app run offscreen),
// and only then copied to the folder the learner chose in the folder picker, and zipped if asked. Nothing the learner
// owns is ever deleted; nothing outside the course folder is copied (projects::copy_inside).

use std::path::{Path, PathBuf};
use std::sync::Mutex;

use serde_json::{json, Value};

use crate::{lesson, projects, runner, Workspace};

/// The folder the export folder picker last gave: the only place an export is written to.
pub static DEST: Mutex<Option<PathBuf>> = Mutex::new(None);

/// The export in progress, or the last one: its run (the check), where it was made, where it goes, and how it ended.
#[derive(Clone, Default)]
pub struct Job {
    pub run: u64,
    pub staging: PathBuf,
    pub name: String,
    pub dest: PathBuf,
    pub zip: bool,
    pub state: String, // checking, copying, done, failed
    pub folder: Option<PathBuf>,
    pub zip_file: Option<PathBuf>,
    pub error: Option<String>,
}
static JOB: Mutex<Option<Job>> = Mutex::new(None);

/// The command the check runs, in the export folder (cwd), never one a page sends: the script is the export's own.
pub const CHECK: &str = if cfg!(windows) { "build.bat check" } else { "./build.sh check" };

/// The engine lessons: those with a frg/tests/TestNN*.cpp, sorted.
pub fn engine_lessons(course: &Path) -> Vec<u32> {
    let mut v: Vec<u32> = std::fs::read_dir(course.join("frg").join("tests")).into_iter().flatten().flatten()
        .map(|e| e.file_name().to_string_lossy().into_owned())
        .filter(|n| n.ends_with(".cpp"))
        .filter_map(|n| crate::api::number_after(&n, "Test"))
        .collect();
    v.sort_unstable();
    v.dedup();
    v
}

/// The gate: (lessons whose tests have not passed, lessons that passed before their tests changed). Both empty: open.
pub fn gate(course: &Path, progress: &Path) -> (Vec<u32>, Vec<u32>) {
    let (mut missing, mut stale) = (Vec::new(), Vec::new());
    for n in engine_lessons(course) {
        let rec: Value = std::fs::read(progress.join("results").join(format!("engine-{}.json", lesson::padded(n)))).ok()
            .and_then(|b| serde_json::from_slice(&b).ok()).unwrap_or(Value::Null);
        if rec["status"] != "pass" {
            missing.push(n);
        } else if rec["checks"].as_str().is_some_and(|c| !c.is_empty() && c != crate::api::checks_hash(course, "engine", n, "")) {
            stale.push(n);
        }
    }
    (missing, stale)
}

/// "Lessons 88, 104 not passed yet": the gate in words (up to 12 numbers, then how many more).
pub fn gate_text(missing: &[u32], stale: &[u32]) -> String {
    let names = |v: &[u32]| {
        let mut s = v.iter().take(12).map(|n| lesson::padded(*n)).collect::<Vec<_>>().join(", ");
        if v.len() > 12 {
            s += &format!(" and {} more", v.len() - 12);
        }
        (if v.len() == 1 { "Lesson " } else { "Lessons " }).to_string() + &s
    };
    let mut parts = Vec::new();
    if !missing.is_empty() {
        parts.push(format!("{} not passed yet", names(missing)));
    }
    if !stale.is_empty() {
        parts.push(format!("{}: the tests changed since they passed, so run them again", names(stale)));
    }
    parts.join(". ")
}

/// GET export: the gate, what can go in (app lessons' apps that passed, projects), the destination and the last job.
pub fn state(ws: &Workspace) -> Value {
    let (missing, stale) = gate(&ws.course_root, &ws.progress_dir);
    let list = projects::list(&ws.course_root, &ws.progress_dir);
    let job = JOB.lock().unwrap().clone().map(|j| json!({
        "run": j.run, "state": j.state, "name": j.name, "folder": j.folder, "zip": j.zip_file, "error": j.error,
    }));
    json!({
        "ready": missing.is_empty() && stale.is_empty(),
        "lessons": engine_lessons(&ws.course_root).len(),
        "missing": missing, "stale": stale, "message": gate_text(&missing, &stale),
        "apps": list["apps"], "projects": list["projects"],
        "dest": DEST.lock().unwrap().clone(),
        "job": job,
    })
}

/// What goes into an export, from the course: (from, to), folders or files. GLFW comes from shadertool's copy.
const PARTS: &[(&str, &str)] = &[
    ("frg/include", "frg/include"), ("frg/src", "frg/src"), ("frg/cmake", "frg/cmake"),
    ("frg/third_party/glm", "third_party/glm"), ("shadertool/third_party/glfw", "third_party/glfw"),
];
const FILES: &[(&str, &str)] = &[
    ("frg/CMakeLists.txt", "frg/CMakeLists.txt"), ("frg/third_party/stb_image.h", "third_party/stb_image.h"),
    ("frg/export/CMakeLists.txt", "CMakeLists.txt"), ("frg/export/build.bat", "build.bat"),
    ("frg/export/build.sh", "build.sh"), ("frg/export/README.md", "README.md"), ("frg/export/LICENSE", "LICENSE"),
];

/// Writes the export into `out`: the library, the third-party code, the files at the top, and each app as
/// apps/<name>/ (Source/ and the app CMakeLists.txt). `apps`: (folder in the course, name in the export).
pub fn write(course: &Path, out: &Path, apps: &[(PathBuf, String)]) -> Result<(), String> {
    for (from, to) in PARTS {
        projects::copy_inside(course, &course.join(from), &out.join(to))?;
    }
    let _ = std::fs::remove_file(out.join("frg/src/README.md")); // the course's words about where your code goes
    for (from, to) in FILES {
        copy_file(course, &course.join(from), &out.join(to))?;
    }
    for (src, name) in apps {
        let d = out.join("apps").join(name);
        projects::copy_inside(course, src, &d.join("Source"))?;
        copy_file(course, &course.join("frg/export/app/CMakeLists.txt"), &d.join("CMakeLists.txt"))?;
    }
    Ok(())
}

/// One file of the course, refused if its real path is outside the course folder.
fn copy_file(course: &Path, from: &Path, to: &Path) -> Result<(), String> {
    let root = course.canonicalize().map_err(|e| e.to_string())?;
    let real = from.canonicalize().map_err(|_| format!("{} is missing from the course folder.", from.display()))?;
    if !real.starts_with(&root) || !real.is_file() {
        return Err(format!("{} is not a file inside the course folder.", from.display()));
    }
    std::fs::create_dir_all(to.parent().unwrap_or(Path::new("."))).map_err(|e| e.to_string())?;
    std::fs::copy(&real, to).map(drop).map_err(|e| format!("could not copy {}: {e}", from.display()))
}

/// A date as the page writes it: 2026-12-19.
pub fn valid_date(date: &str) -> bool {
    let d = date.as_bytes();
    d.len() == 10 && d[4] == b'-' && d[7] == b'-' && d.iter().enumerate().all(|(i, c)| i == 4 || i == 7 || c.is_ascii_digit())
}

/// POST export {apps, projects, zip, date}: checks the gate and every name, writes the export in the app's own
/// folder in %TEMP%, and starts its check. The run's output shows in the Checks panel; `finished` takes it from there.
pub fn start(ws: &Workspace, body: &[u8]) -> Result<Value, (u16, String)> {
    let course = &ws.course_root;
    let (missing, stale) = gate(course, &ws.progress_dir);
    if !missing.is_empty() || !stale.is_empty() {
        return Err((409, format!("Export opens when every engine lesson passes. {}.", gate_text(&missing, &stale))));
    }
    let Some(dest) = DEST.lock().unwrap().clone() else { return Err((409, "Choose where the export goes first.".into())) };
    let v: Value = serde_json::from_slice(body).map_err(|_| (400, "bad body".to_string()))?;
    let date = v["date"].as_str().unwrap_or("");
    if !valid_date(date) {
        return Err((400, "The date is written 2026-12-19.".into()));
    }
    let mut apps: Vec<(PathBuf, String)> = Vec::new();
    for a in v["apps"].as_array().into_iter().flatten() {
        let id = a.as_str().unwrap_or("");
        if !runner::numbered(id, "ab", false) || !projects::app_passed(&ws.progress_dir, id) {
            return Err((400, format!("\"{id}\" is not an app lesson's app that passed.")));
        }
        apps.push((course.join("Apps").join(id).join("Source"), format!("lesson-{id}")));
    }
    for p in v["projects"].as_array().into_iter().flatten() {
        let name = p.as_str().unwrap_or("");
        if !projects::valid_name(name) || !projects::folder(course).join(name).join("Source").is_dir() {
            return Err((400, format!("\"{name}\" is not one of your projects.")));
        }
        apps.push((projects::folder(course).join(name).join("Source"), name.to_owned()));
    }
    if apps.is_empty() {
        return Err((400, "Choose at least one app: the check builds the export and runs one of them.".into()));
    }
    let name = format!("FRG-export-{date}");
    let staging = std::env::temp_dir().join(format!("frg-hub-export-{}", crate::setup::now()));
    if let Some(old) = JOB.lock().unwrap().as_ref().filter(|j| j.state != "checking" && j.state != "copying") {
        let _ = std::fs::remove_dir_all(&old.staging); // the app's own folder in %TEMP%, from the export before
    }
    let out = staging.join(&name);
    if let Err(e) = write(course, &out, &apps) {
        let _ = std::fs::remove_dir_all(&staging);
        return Err((500, format!("Could not write the export: {e}")));
    }
    let asked = json!({ "kind": "export", "id": "", "mode": "" });
    let run = runner::start_in(ws, &out, CHECK, asked, Some(out.join("build/check/check.png"))).map_err(|e| {
        let _ = std::fs::remove_dir_all(&staging);
        (if e == runner::BUSY { 409 } else { 500 }, e)
    })?;
    *JOB.lock().unwrap() = Some(Job { run, staging, name, dest, zip: v["zip"] == true, state: "checking".into(), ..Job::default() });
    Ok(json!({ "ok": true, "run": run, "command": CHECK }))
}

/// Called by the runner when a run ends: for the export's check, copy it to the destination (and zip it), or say why
/// not. The build output stays in the panel; the export in %TEMP% stays until the next export.
pub fn finished(run: u64, exit: Option<i32>, stopped: bool) {
    let Some(job) = JOB.lock().unwrap().as_mut().filter(|j| j.run == run && j.state == "checking").map(|j| {
        j.state = "copying".into();
        j.clone()
    }) else { return };
    let result = if stopped {
        Err("The check was stopped, so nothing was copied.".to_string())
    } else if exit != Some(0) {
        Err(format!("The export did not build and run (exit code {}): the output in the Checks panel says why. Nothing was copied.",
                    exit.map_or("none".into(), |c| c.to_string())))
    } else {
        deliver(&job)
    };
    let mut slot = JOB.lock().unwrap();
    let Some(j) = slot.as_mut().filter(|j| j.run == run) else { return };
    match result {
        Ok((folder, zip)) => {
            j.state = "done".into();
            j.folder = Some(folder);
            j.zip_file = zip;
            let _ = std::fs::remove_dir_all(&j.staging); // the app's own copy: the learner's is in the destination now
        }
        Err(e) => {
            j.state = "failed".into();
            j.error = Some(e);
        }
    }
}

/// Copies the checked export (without its build/ and install/) to the destination, under a name not taken yet, and
/// zips that copy if asked (Windows' own tar.exe, or CMake's zip on Linux, where the check has just used CMake; both
/// started without a shell: the paths are arguments).
fn deliver(job: &Job) -> Result<(PathBuf, Option<PathBuf>), String> {
    let mut name = job.name.clone();
    for i in 2.. {
        if !job.dest.join(&name).exists() && !job.dest.join(format!("{name}.zip")).exists() {
            break;
        }
        name = format!("{}-{i}", job.name);
    }
    let to = job.dest.join(&name);
    let from = job.staging.join(&job.name);
    copy_tree(&from, &to, &["build", "install"]).map_err(|e| format!("Could not copy the export to {}: {e}", to.display()))?;
    if !job.zip {
        return Ok((to, None));
    }
    let zip = job.dest.join(format!("{name}.zip"));
    #[cfg(windows)]
    let mut cmd = std::process::Command::new(runner::system32("tar.exe"));
    #[cfg(windows)]
    cmd.arg("-a").arg("-c").arg("-f").arg(&zip).arg("-C").arg(&job.dest).arg(&name);
    #[cfg(unix)]
    let mut cmd = std::process::Command::new("cmake");
    #[cfg(unix)]
    cmd.args(["-E", "tar", "cf"]).arg(&zip).args(["--format=zip", "--"]).arg(&name).current_dir(&job.dest);
    let ok = runner::quiet(&mut cmd).status().is_ok_and(|s| s.success());
    if !ok {
        return Err(format!("The export is in {}, but the zip could not be made.", to.display()));
    }
    Ok((to, Some(zip)))
}

/// A plain copy of the app's own export folder (it holds no links: the app wrote it), leaving out the top-level `skip`.
fn copy_tree(from: &Path, to: &Path, skip: &[&str]) -> std::io::Result<()> {
    std::fs::create_dir_all(to)?;
    for e in std::fs::read_dir(from)? {
        let e = e?;
        let t = e.file_type()?;
        let n = e.file_name();
        if t.is_symlink() || skip.iter().any(|s| n.eq_ignore_ascii_case(s)) {
            continue;
        }
        if t.is_dir() {
            copy_tree(&e.path(), &to.join(&n), &[])?;
        } else {
            std::fs::copy(e.path(), to.join(&n))?;
        }
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    fn put(root: &Path, files: &[(&str, &str)]) {
        for (p, t) in files {
            std::fs::create_dir_all(root.join(p).parent().unwrap()).unwrap();
            std::fs::write(root.join(p), t).unwrap();
        }
    }

    #[test]
    fn the_gate_names_what_is_missing() {
        let tmp = std::env::temp_dir().join(format!("frg-hub-export-gate-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&tmp);
        let (c, p) = (tmp.join("course"), tmp.join("progress"));
        put(&c, &[("frg/tests/Test01Handle.cpp", "a"), ("frg/tests/Test01More.cpp", "b"), ("frg/tests/Test88Gpu.cpp", "c"),
                  ("frg/tests/Test104X.cpp", "d"), ("frg/tests/TestMain.cpp", "m"), ("frg/tests/Test12Old.cpp", "e")]);
        assert_eq!(engine_lessons(&c), [1, 12, 88, 104]);
        let h12 = crate::api::checks_hash(&c, "engine", 12, "");
        put(&p, &[
            ("results/engine-01.json", r#"{"status":"pass"}"#),
            ("results/engine-12.json", &format!(r#"{{"status":"pass","checks":"{h12}"}}"#)),
            ("results/engine-88.json", r#"{"status":"fail"}"#),
        ]);
        let (m, s) = gate(&c, &p);
        assert_eq!((m.as_slice(), s.as_slice()), (&[88, 104][..], &[][..]));
        assert_eq!(gate_text(&m, &s), "Lessons 88, 104 not passed yet");
        // a lesson whose tests changed since it passed is not counted as passed
        put(&p, &[("results/engine-01.json", r#"{"status":"pass","checks":"0000000000000000"}"#)]);
        put(&p, &[("results/engine-88.json", r#"{"status":"pass"}"#), ("results/engine-104.json", r#"{"status":"pass"}"#)]);
        let (m, s) = gate(&c, &p);
        assert_eq!((m.as_slice(), s.as_slice()), (&[][..], &[1][..]));
        assert_eq!(gate_text(&m, &s), "Lesson 01: the tests changed since they passed, so run them again");
        put(&p, &[("results/engine-01.json", r#"{"status":"pass"}"#)]);
        assert_eq!(gate(&c, &p), (vec![], vec![]));
        let many: Vec<u32> = (1..=20).collect();
        assert!(gate_text(&many, &[]).ends_with("12 and 8 more not passed yet"));
        let _ = std::fs::remove_dir_all(&tmp); // the test's own scratch folder
    }

    /// The export holds what the brief lists, and nothing from outside the course, even through a junction.
    #[test]
    fn the_export_holds_the_library_and_the_apps_and_nothing_from_outside() {
        let tmp = std::env::temp_dir().join(format!("frg-hub-export-write-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&tmp);
        let (c, out, outside) = (tmp.join("course"), tmp.join("out"), tmp.join("outside"));
        put(&c, &[
            ("frg/include/Core/Log.hpp", "h"), ("frg/src/Core/Log.cpp", "s"), ("frg/src/README.md", "r"), ("frg/cmake/FrgApp.cmake", "f"),
            ("frg/third_party/glm/glm.hpp", "g"), ("frg/third_party/stb_image.h", "i"), ("frg/third_party/doctest.h", "t"),
            ("shadertool/third_party/glfw/CMakeLists.txt", "w"), ("frg/CMakeLists.txt", "l"), ("frg/export/CMakeLists.txt", "x"),
            ("frg/export/build.bat", "b"), ("frg/export/build.sh", "b"), ("frg/export/README.md", "m"), ("frg/export/LICENSE", "c"), ("frg/export/app/CMakeLists.txt", "a"),
            ("frg/tests/Test01.cpp", "T"), ("Apps/56a/Source/main.cpp", "A"), ("Projects/Mine/Source/main.cpp", "P"),
            ("Projects/Mine/NOTES.md", "N"), ("lessons/01.html", "L"), ("progress/results/engine-01.json", "R"),
        ]);
        put(&outside, &[("secret.txt", "S")]);
        let jn = c.join("frg").join("src").join("jn");
        assert!(runner::link_folder(&jn, &outside));
        write(&c, &out, &[(c.join("Apps/56a/Source"), "lesson-56a".into()), (c.join("Projects/Mine/Source"), "Mine".into())]).unwrap();
        let mut got: Vec<String> = Vec::new();
        let mut stack = vec![out.clone()];
        while let Some(d) = stack.pop() {
            for e in std::fs::read_dir(&d).unwrap().flatten() {
                if e.file_type().unwrap().is_dir() { stack.push(e.path()) } else {
                    got.push(e.path().strip_prefix(&out).unwrap().to_string_lossy().replace('\\', "/"));
                }
            }
        }
        got.sort();
        assert_eq!(got, [
            "CMakeLists.txt", "LICENSE", "README.md", "apps/Mine/CMakeLists.txt", "apps/Mine/Source/main.cpp",
            "apps/lesson-56a/CMakeLists.txt", "apps/lesson-56a/Source/main.cpp", "build.bat", "build.sh", "frg/CMakeLists.txt",
            "frg/cmake/FrgApp.cmake", "frg/include/Core/Log.hpp", "frg/src/Core/Log.cpp", "third_party/glfw/CMakeLists.txt",
            "third_party/glm/glm.hpp", "third_party/stb_image.h",
        ]);
        let _ = std::fs::remove_dir(&jn); // the junction only, not what it points to
        let _ = std::fs::remove_dir_all(&tmp); // the test's own scratch folder
    }

    #[test]
    fn the_copy_to_the_destination_leaves_out_the_build_and_takes_a_free_name() {
        let tmp = std::env::temp_dir().join(format!("frg-hub-export-deliver-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&tmp);
        let (staging, dest) = (tmp.join("staging"), tmp.join("my exports (1)"));
        put(&staging, &[("FRG-export-2026-12-19/README.md", "r"), ("FRG-export-2026-12-19/build/x.obj", "o"),
                        ("FRG-export-2026-12-19/install/lib/frg_impl.lib", "l"), ("FRG-export-2026-12-19/apps/A/Source/main.cpp", "m")]);
        put(&dest, &[("FRG-export-2026-12-19/mine.txt", "the learner's")]);
        let job = Job { staging: staging.clone(), name: "FRG-export-2026-12-19".into(), dest: dest.clone(), zip: true, ..Job::default() };
        let (folder, zip) = deliver(&job).unwrap();
        assert_eq!(folder, dest.join("FRG-export-2026-12-19-2"));
        assert!(folder.join("apps/A/Source/main.cpp").is_file() && folder.join("README.md").is_file());
        assert!(!folder.join("build").exists() && !folder.join("install").exists());
        assert_eq!(std::fs::read_to_string(dest.join("FRG-export-2026-12-19/mine.txt")).unwrap(), "the learner's");
        assert!(zip.unwrap().metadata().unwrap().len() > 0);
        let _ = std::fs::remove_dir_all(&tmp); // the test's own scratch folder
    }
}
