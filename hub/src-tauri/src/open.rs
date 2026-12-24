// POST /hub/api/open: a file of the course in VS Code, at a line. Only files inside the course folder open.

#[cfg(windows)]
use std::os::windows::process::CommandExt;
use std::path::{Path, PathBuf};
use std::process::Command;

use crate::runner::quiet;
#[cfg(windows)]
use crate::runner::system32;

pub const NO_CODE: &str = "VS Code's code command is not found. Install VS Code (it adds code to PATH), then close FRG Hub and start it again.";

/// Your copies of the fixits and of each testing lesson's MyTests.cpp, made from the course's originals/ as
/// OpenCourse makes them (tools/course/MyCopies.ps1 or .sh, all), so the files the pages name are there. In the background,
/// without a window; a course folder without the script is left alone.
pub fn make_copies(course: &Path) {
    let script = course.join("tools").join("course").join(MY_COPIES);
    if !script.is_file() {
        return;
    }
    #[cfg(windows)]
    let mut cmd = Command::new(system32("WindowsPowerShell\\v1.0\\powershell.exe"));
    #[cfg(windows)]
    cmd.args(["-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-File"]).arg(&script);
    #[cfg(unix)]
    let mut cmd = Command::new(&script);
    let _ = quiet(cmd.arg("all").current_dir(course)).spawn();
}

const MY_COPIES: &str = if cfg!(windows) { "MyCopies.ps1" } else { "MyCopies.sh" };

/// VS Code's `code` command (code.cmd on Windows), found on PATH; None if it is not installed.
pub fn code_command() -> Option<PathBuf> {
    let path = std::env::var_os("PATH")?;
    std::env::split_paths(&path)
        .flat_map(|d| if cfg!(windows) { vec![d.join("code.cmd"), d.join("code.exe")] } else { vec![d.join("code")] })
        .find(|f| f.is_file())
}

/// The file `path` names (absolute, or relative to the course folder) as a path inside the course folder, or why not.
/// It must exist: the check compares real paths, after links and "..", so nothing outside the folder gets through.
pub fn resolve(course: &Path, path: &str) -> Result<PathBuf, String> {
    let outside = || format!("{path} is not inside the course folder, so it does not open from FRG Hub.");
    if path.is_empty() || path.contains(['"', '%', '\0']) {
        return Err(outside()); // the path goes inside "..." on a cmd line
    }
    if crate::settings::network_or_device(path) {
        return Err(outside()); // before canonicalize: \\server\... would make Windows contact that server
    }
    let p = Path::new(path);
    let p = if p.is_absolute() { p.to_path_buf() } else { course.join(crate::serve::safe_rel(path).ok_or_else(outside)?) };
    let real = p.canonicalize().map_err(|_| format!("{path} is not found."))?;
    let root = course.canonicalize().map_err(|_| "The course folder is not found.".to_string())?;
    let rel = real.strip_prefix(&root).map_err(|_| outside())?;
    Ok(course.join(rel)) // without the \\?\ that canonicalize puts in front, which code does not read
}

/// Opens the file in VS Code (`code -g "<file>:<line>"`) and does not wait for it.
pub fn open(course: &Path, path: &str, line: Option<u64>) -> Result<(), String> {
    let file = resolve(course, path)?;
    if file.to_string_lossy().contains(['"', '%']) {
        return Err(format!("{} has a \" or % in its folder names, so it does not open from FRG Hub.", file.display()));
    }
    // shortcut: a PATH folder with " or % in its name counts as "not found"; nobody installs VS Code there
    let Some(code) = code_command().filter(|c| !c.to_string_lossy().contains(['"', '%'])) else { return Err(NO_CODE.into()) };
    let (goto, at) = match line {
        Some(l) if l > 0 => ("-g", format!("{}:{l}", file.display())),
        _ => ("", file.display().to_string()),
    };
    #[cfg(windows)]
    let mut cmd = Command::new(system32("cmd.exe"));
    // code is code.cmd: only cmd runs it. By its full path: a code.bat in the course folder (cmd's current folder) never runs.
    #[cfg(windows)]
    cmd.raw_arg(format!("/d /s /c \"\"{}\" {goto} \"{at}\"\"", code.display()));
    #[cfg(unix)]
    let mut cmd = Command::new(code);
    #[cfg(unix)]
    cmd.args([goto, &at].iter().filter(|a| !a.is_empty()));
    quiet(cmd.current_dir(course))
        .spawn()
        .map(drop)
        .map_err(|e| format!("Could not start VS Code: {e}"))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn make_copies_runs_the_course_script_with_all() {
        let course = std::env::temp_dir().join(format!("frg-hub-copies-test-{}", std::process::id()));
        std::fs::create_dir_all(course.join("tools").join("course")).unwrap();
        // A stand-in for MyCopies: it writes what it was given beside itself.
        let stand_in = course.join("tools/course").join(MY_COPIES);
        std::fs::write(&stand_in, if cfg!(windows) { "Set-Content -Path (Join-Path $PSScriptRoot 'ran.txt') -Value $args[0]" }
            else { "#!/bin/sh\necho \"$1\" > \"$(dirname \"$0\")/ran.txt\"\n" }).unwrap();
        #[cfg(unix)]
        std::fs::set_permissions(&stand_in, std::os::unix::fs::PermissionsExt::from_mode(0o755)).unwrap();
        make_copies(&course);
        let ran = course.join("tools/course/ran.txt");
        let t = std::time::Instant::now();
        while !ran.is_file() && t.elapsed().as_secs() < 30 {
            std::thread::sleep(std::time::Duration::from_millis(100));
        }
        assert_eq!(std::fs::read_to_string(&ran).unwrap_or_default().trim(), "all");
        make_copies(&course.join("no-such-course")); // no script: nothing happens, no panic
        let _ = std::fs::remove_dir_all(&course); // the test's own scratch folder
    }

    #[test]
    fn open_refuses_a_path_outside_the_course() {
        let tmp = std::env::temp_dir().join(format!("frg-hub-open-test-{}", std::process::id()));
        let course = tmp.join("course");
        std::fs::create_dir_all(course.join("frg").join("tests")).unwrap();
        std::fs::write(course.join("frg").join("tests").join("Test01.cpp"), "x").unwrap();
        std::fs::write(tmp.join("outside.txt"), "x").unwrap();

        let inside = course.join("frg").join("tests").join("Test01.cpp");
        assert_eq!(resolve(&course, "frg/tests/Test01.cpp").unwrap(), inside);
        assert_eq!(resolve(&course, "frg\\tests\\Test01.cpp").unwrap(), inside);
        assert_eq!(resolve(&course, &inside.to_string_lossy()).unwrap(), inside);
        assert_eq!(resolve(&course, &inside.to_string_lossy().replace('\\', "/")).unwrap(), inside);

        let outside = tmp.join("outside.txt");
        let via_dots = format!("{}\\..\\outside.txt", course.display());
        for bad in [
            outside.to_string_lossy().into_owned(), via_dots, "../outside.txt".into(), "frg/../../outside.txt".into(),
            "C:\\Windows\\win.ini".into(), "\\Windows\\win.ini".into(), "//server/share/x".into(), "a\"b".into(),
            "%TEMP%\\x".into(), "".into(), "frg/tests/missing.cpp".into(),
            // network and device paths: refused at once, before any file system call
            "\\\\192.0.2.1\\share\\x.cpp".into(), "//192.0.2.1/share/x.cpp".into(), "\\\\?\\UNC\\192.0.2.1\\s\\x.cpp".into(),
            format!("\\\\?\\{}", inside.display()), format!("\\\\.\\{}", inside.display()), "frg/tests/Test01.cpp.".into(),
        ] {
            let t = std::time::Instant::now();
            assert!(resolve(&course, &bad).is_err(), "{bad:?} should be refused");
            assert!(t.elapsed().as_millis() < 500, "{bad:?} took {:?}: the network was tried", t.elapsed());
        }
        let _ = std::fs::remove_dir_all(&tmp); // the test's own scratch folder
    }
}
