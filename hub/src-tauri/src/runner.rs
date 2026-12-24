// The runner: starts one course script at a time from a fixed table, and keeps its output for the panel to read.
// Nothing outside the table is ever started from a page: POST run gives a kind, an id, a mode and maybe a file, each
// checked here, and the command line is built from them. The scripts record their own results; the app never does.
// On Windows the scripts are the course's .bat files, started by cmd.exe; on Linux its .sh files, started by sh.

use std::io::Read;
#[cfg(unix)]
use std::os::unix::process::CommandExt;
#[cfg(windows)]
use std::os::windows::process::CommandExt;
use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};
use std::sync::atomic::{AtomicU64, Ordering};
use std::sync::Mutex;
use std::time::{Duration, SystemTime};

use crate::Workspace;

#[cfg(windows)]
const CREATE_NO_WINDOW: u32 = 0x0800_0000;
const MAX_OUTPUT: usize = 8 << 20; // shortcut: output past 8 MiB is dropped; raise it if a real run ever gets near
const CUT: &[u8] = b"\n... (the output is longer than 8 MB: the rest is not shown)\n";

/// The shader file extensions shadertool takes (frgcourse.cpp's CheckCmd list).
pub const SHADER_EXT: &[&str] = &["frag", "vert", "comp", "mesh", "task", "rgen", "rmiss", "rchit", "rahit", "rint", "rcall"];

/// A course script as this system runs it from the course folder: "frg/TestEngine" is frg\TestEngine.bat on Windows and
/// frg/TestEngine.sh on Linux; "RunApps" is RunApps.bat and ./RunApps.sh.
pub fn script(name: &str) -> String {
    if cfg!(windows) {
        name.replace('/', "\\") + ".bat"
    } else {
        format!("{}{name}.sh", if name.contains('/') { "" } else { "./" })
    }
}

/// `cmd` without the console window Windows would open for it, and with no input or output of the app's.
pub(crate) fn quiet(cmd: &mut Command) -> &mut Command {
    #[cfg(windows)]
    cmd.creation_flags(CREATE_NO_WINDOW);
    cmd.stdin(Stdio::null()).stdout(Stdio::null()).stderr(Stdio::null())
}

/// A lesson number: 1 to 3 digits, not 0. Leading zeros go (the scripts write the number again themselves).
pub fn lesson(id: &str) -> Result<u32, String> {
    let n = (1..=3).contains(&id.len()) && id.bytes().all(|c| c.is_ascii_digit());
    match id.parse::<u32>() {
        Ok(v) if n && v > 0 => Ok(v),
        _ => Err(format!("\"{id}\" is not a lesson number")),
    }
}

/// 1 to 3 digits, then one letter that `letters` allows (or none, when `optional`).
pub(crate) fn numbered(id: &str, letters: &str, optional: bool) -> bool {
    let digits = id.bytes().take_while(u8::is_ascii_digit).count();
    let rest = &id[digits..];
    (1..=3).contains(&digits)
        && match rest.len() {
            0 => optional,
            1 => letters.contains(rest),
            _ => false,
        }
}

/// The shader file for a shader check, as a path relative to the course folder: inside it, a shader extension, and
/// none of the characters cmd reads as its own ("&|<>^%! and the quote), no control character (a line feed cuts the
/// command line), and no \\server or other path that starts with \ or / (safe_rel refuses those).
pub fn shader_file(file: &str, course: &Path) -> Result<String, String> {
    let refused = || format!("\"{file}\" is not a shader file inside the course folder");
    // $ and ` mean something to sh inside "...", as % does to cmd.
    if file.contains(['"', '&', '|', '<', '>', '^', '%', '!']) || file.chars().any(char::is_control) || (cfg!(unix) && file.contains(['$', '`'])) {
        return Err(refused());
    }
    // An absolute path (the file picker's) is compared as a real path: --course in other letter case, or through a junction.
    let rel = if Path::new(file).is_absolute() {
        let inside = crate::open::resolve(course, file).map_err(|_| refused())?;
        inside.strip_prefix(course).map_err(|_| refused())?.to_string_lossy().into_owned()
    } else {
        file.to_owned()
    };
    let safe = crate::serve::safe_rel(&rel).filter(|p| p.file_name().is_some()).ok_or_else(refused)?;
    let ext = safe.extension().and_then(|e| e.to_str()).unwrap_or("");
    if !SHADER_EXT.contains(&ext) {
        return Err(refused());
    }
    Ok(safe.to_string_lossy().replace('\\', "/"))
}

/// The one command line for a run, from the fixed table, or why it is refused. cwd is the course folder.
pub fn command_line(kind: &str, id: &str, mode: &str, file: Option<&str>, course: &Path) -> Result<String, String> {
    let bad_mode = || Err(format!("\"{mode}\" is not a way to run {kind}"));
    let none = |what: &str| if what.is_empty() { Ok(()) } else { Err(format!("{kind} takes no \"{what}\"")) };
    if kind != "shader" && file.is_some() {
        return Err(format!("{kind} takes no file"));
    }
    match kind {
        "engine" => {
            let n = lesson(id)?;
            let word = match mode {
                "" | "upto" => " upto",
                "one" => "",
                "verbose" => " verbose",
                "sanitize" => " sanitize",
                _ => return bad_mode(),
            };
            Ok(format!("{} {n}{word}", script("frg/TestEngine")))
        }
        "engine-all" => none(id).and(none(mode)).map(|_| script("frg/TestEngine")),
        "app" => {
            if !numbered(id, "ab", true) {
                return Err(format!("\"{id}\" is not an app, such as 56a"));
            }
            match mode {
                "" => Ok(format!("{} {id}", script("RunApps"))),
                "window" => Ok(format!("{} {id} window", script("RunApps"))),
                _ => bad_mode(),
            }
        }
        "fixit" => {
            if !numbered(id, "abcdefghijklmnopqrstuvwxyz", false) {
                return Err(format!("\"{id}\" is not a fixit, such as 11a"));
            }
            none(mode).map(|_| format!("{} {id}", script("FixIt")))
        }
        "judge" => {
            let n = lesson(id)?;
            none(mode).map(|_| format!("{} {n}", script("JudgeTests")))
        }
        "shader" => {
            let n = lesson(id)?;
            none(mode)?;
            let f = shader_file(file.unwrap_or("yours.frag"), course)?;
            Ok(format!("{} --file \"{f}\" --check shader-specs/lesson{n:02}.spec --verbose", script("shadertool")))
        }
        // a project of yours, by its name (projects::valid_name: letters, digits, _ and - only, so cmd reads it as it is)
        "project" => {
            if !crate::projects::valid_name(id) {
                return Err(format!("\"{id}\" is not a project name"));
            }
            match mode {
                "" => Ok(format!("{} {id}", script("RunProject"))),
                "window" => Ok(format!("{} {id} window", script("RunProject"))),
                _ => bad_mode(),
            }
        }
        "setup" => none(id).and(none(mode)).map(|_| script("frg/CheckSetup")),
        "gpu" => none(id).and(none(mode)).map(|_| script("shadertool") + " --info"),
        "review" => none(id).and(none(mode)).map(|_| script("frg/Review")),
        "clean" => {
            none(id)?;
            match mode {
                "" => Ok(script("clean")),
                "dry" => Ok(script("clean") + " --dry-run"),
                _ => bad_mode(),
            }
        }
        _ => Err(format!("\"{kind}\" is not a kind of check")),
    }
}

/// The picture a run of this kind makes, if any (call it with a command line that was accepted):
/// shader `.frg_check.png` in the course folder; app `Apps/NNx/Output/RunApps/capture.png`; fixit
/// `fixit/NNx-*/build/picture.png` (a shader fixit's). The scripts write the number with two digits at least.
pub fn picture_source(kind: &str, id: &str, course: &Path) -> Option<PathBuf> {
    let split = |id: &str| {
        let d = id.bytes().take_while(u8::is_ascii_digit).count();
        Some(format!("{:02}{}", id[..d].parse::<u32>().ok()?, &id[d..]))
    };
    match kind {
        "shader" => Some(course.join(".frg_check.png")),
        "project" => Some(course.join("Projects").join(id).join("Output/RunProject/capture.png")),
        // shortcut: both apps of a lesson in one run (an id without a letter) show no picture; the panel always names one
        "app" if id.ends_with(['a', 'b']) => Some(course.join("Apps").join(split(id)?).join("Output/RunApps/capture.png")),
        "fixit" => {
            let prefix = format!("{}-", split(id)?);
            let dir = std::fs::read_dir(course.join("fixit")).ok()?.flatten()
                .find(|e| e.file_name().to_string_lossy().starts_with(&prefix))?;
            Some(dir.path().join("build").join("picture.png"))
        }
        _ => None,
    }
}

// --- the run ------------------------------------------------------------------------------------------------------

struct Run {
    id: u64,
    pid: u32,
    command: String,
    /// What the page asked for ({kind, id, mode}), so a reloaded window can show the run again.
    asked: serde_json::Value,
    out: Vec<u8>,
    exit: Option<i32>,
    done: bool,
    stopped: bool,
    /// Where the run's picture is written, and the picture itself, copied when the run ends if this run wrote it.
    picture_src: Option<PathBuf>,
    picture: Option<Vec<u8>>,
    started: SystemTime,
}

/// The latest run, running or finished. One at a time: the scripts share their build folders.
static RUN: Mutex<Option<Run>> = Mutex::new(None);
static NEXT_ID: AtomicU64 = AtomicU64::new(1);

pub const BUSY: &str = "A check is running. Wait for it to end, or press Stop.";

/// A program in Windows' System32 folder, by its full path (never one found in the course folder).
#[cfg(windows)]
pub(crate) fn system32(exe: &str) -> PathBuf {
    let root = std::env::var_os("SystemRoot").unwrap_or_else(|| "C:\\Windows".into());
    PathBuf::from(root).join("System32").join(exe)
}

fn with_run<T>(id: u64, f: impl FnOnce(&mut Run) -> T) -> Option<T> {
    RUN.lock().unwrap().as_mut().filter(|r| r.id == id).map(f)
}

/// The system's shell, given one command line: `cmd.exe /d /s /c "<command>"`, or `/bin/sh -c <command>` in a process
/// group of its own, which Stop ends whole.
fn shell(command: &str) -> Command {
    #[cfg(windows)]
    {
        let mut cmd = Command::new(system32("cmd.exe"));
        cmd.raw_arg(format!("/d /s /c \"{command}\"")).creation_flags(CREATE_NO_WINDOW);
        cmd
    }
    #[cfg(unix)]
    {
        let mut cmd = Command::new("/bin/sh");
        cmd.arg("-c").arg(command).process_group(0);
        cmd
    }
}

/// Starts the command in the course folder: no window, no input, output and errors in one stream.
/// Err(BUSY) while another run is going. `picture`: the file the run writes its picture to (picture_source).
pub fn start(ws: &Workspace, command: &str, asked: serde_json::Value, picture: Option<PathBuf>) -> Result<u64, String> {
    start_in(ws, &ws.course_root, command, asked, picture)
}

/// start, in the folder `cwd`: the course folder, or the export's own folder for its check (export::CHECK).
pub fn start_in(ws: &Workspace, cwd: &Path, command: &str, asked: serde_json::Value, picture: Option<PathBuf>) -> Result<u64, String> {
    let mut slot = RUN.lock().unwrap();
    if slot.as_ref().is_some_and(|r| !r.done) {
        return Err(BUSY.into());
    }
    let (mut reader, writer) = std::io::pipe().map_err(|e| e.to_string())?;
    let mut cmd = shell(command);
    cmd.current_dir(cwd)
        .env("TERM_PROGRAM", "frg-hub") // CheckSetup.bat pauses at its end unless TERM_PROGRAM is set
        .env("FRG_PROGRESS_DIR", &ws.progress_dir)
        // The table's bare names (shadertool.bat, RunApps.bat, ...) are found in the course folder only if cmd looks in
        // its current folder: this variable, set in some shells, would stop it ("not recognized").
        .env_remove("NoDefaultCurrentDirectoryInExePath")
        .stdin(Stdio::null())
        .stdout(writer.try_clone().map_err(|e| e.to_string())?)
        .stderr(writer);
    let mut child = cmd.spawn().map_err(|e| format!("Could not start {command}: {e}"))?;
    drop(cmd); // our copies of the pipe's writing end: the reader then sees the end when the script's processes close theirs

    let id = NEXT_ID.fetch_add(1, Ordering::Relaxed);
    let is_export = asked["kind"] == "export";
    // A second early: a file system time can be a little behind the clock read here.
    let started = SystemTime::now() - Duration::from_secs(1);
    *slot = Some(Run {
        id, pid: child.id(), command: command.into(), asked, out: Vec::new(), exit: None, done: false, stopped: false,
        picture_src: picture, picture: None, started,
    });
    drop(slot);

    let (eof_tx, eof_rx) = std::sync::mpsc::channel::<()>();
    std::thread::spawn(move || {
        let mut buf = [0u8; 16 * 1024];
        while let Ok(n) = reader.read(&mut buf) {
            if n == 0 || with_run(id, |r| append(&mut r.out, &buf[..n])).is_none() {
                break;
            }
        }
        let _ = eof_tx.send(());
    });
    std::thread::spawn(move || {
        let code = child.wait().ok().and_then(|s| s.code());
        // A program the script left running (mspdbsrv.exe, which cl starts) can keep the pipe open: wait a little, not forever.
        let _ = eof_rx.recv_timeout(Duration::from_secs(2));
        with_run(id, |r| {
            // Copied now, so the next run cannot change what this one shows; an older picture is not this run's.
            let fresh = |p: &PathBuf| std::fs::metadata(p).and_then(|m| m.modified()).is_ok_and(|t| t >= r.started);
            r.picture = r.picture_src.as_ref().filter(|p| fresh(p)).and_then(|p| std::fs::read(p).ok());
            r.exit = code;
            r.done = true;
            if r.asked["kind"] == "setup" && !r.stopped {
                if let Err(e) = crate::setup::save(&r.out) {
                    eprintln!("  {e}"); // the setup page then still shows the check before this one
                }
            }
        });
        if is_export {
            let stopped = with_run(id, |r| r.stopped).unwrap_or(false);
            crate::export::finished(id, code, stopped); // copy to the destination, or say why not
        }
    });
    Ok(id)
}

fn append(out: &mut Vec<u8>, bytes: &[u8]) {
    if out.len() >= MAX_OUTPUT {
        return;
    }
    let room = MAX_OUTPUT - out.len();
    out.extend_from_slice(&bytes[..bytes.len().min(room)]);
    if out.len() >= MAX_OUTPUT {
        out.extend_from_slice(CUT);
    }
}

/// How many bytes of `b` end on a whole UTF-8 character: a character cut between two reads waits for the next one.
pub fn whole_chars(b: &[u8]) -> usize {
    for back in 1..=b.len().min(3) {
        let c = b[b.len() - back];
        if c & 0xC0 == 0x80 {
            continue; // a continuation byte: look further back for the first byte of the character
        }
        let need = match c {
            0xF0.. => 4,
            0xE0.. => 3,
            0xC0.. => 2,
            _ => 1,
        };
        return if need > back { b.len() - back } else { b.len() };
    }
    b.len()
}

/// GET runs/<id>?from=<n>: the output from byte n, decoded as UTF-8 (a bad byte becomes U+FFFD).
pub fn read(id: u64, from: usize) -> Option<serde_json::Value> {
    with_run(id, |r| {
        let rest = &r.out[from.min(r.out.len())..];
        let take = if r.done { rest.len() } else { whole_chars(rest) };
        serde_json::json!({
            "text": String::from_utf8_lossy(&rest[..take]),
            "next": from.min(r.out.len()) + take,
            "done": r.done,
            "exit": r.exit,
            "stopped": r.stopped,
            "picture": r.picture.is_some(),
        })
    })
}

/// GET picture/<id>: the PNG the run made, once it has ended. None: no such run; Some(None): it made no picture.
pub fn picture(id: u64) -> Option<Option<Vec<u8>>> {
    with_run(id, |r| r.picture.clone())
}

/// The latest run, for a window that was reloaded while it ran.
pub fn latest() -> serde_json::Value {
    match RUN.lock().unwrap().as_ref() {
        Some(r) => serde_json::json!({ "run": r.id, "command": r.command, "asked": r.asked, "done": r.done }),
        None => serde_json::Value::Null,
    }
}

/// POST stop: ends the running script and every program it started (taskkill /T /F; on Linux, its process group). Err when
/// nothing runs.
pub fn stop() -> Result<(), String> {
    let pid = {
        let mut slot = RUN.lock().unwrap();
        let Some(r) = slot.as_mut().filter(|r| !r.done) else { return Err("No check is running.".into()) };
        r.stopped = true;
        r.pid
    };
    #[cfg(windows)]
    let mut kill = Command::new(system32("taskkill.exe"));
    #[cfg(windows)]
    kill.args(["/PID", &pid.to_string(), "/T", "/F"]);
    #[cfg(unix)]
    let mut kill = Command::new("kill");
    #[cfg(unix)]
    kill.args(["-KILL", "--", &format!("-{pid}")]);
    let out = quiet(&mut kill).status().map_err(|e| format!("Could not stop it: {e}"))?;
    if out.success() { Ok(()) } else { Err(format!("Could not stop it: {out}")) }
}

/// A folder link that leads somewhere else, for the tests: a junction on Windows, a symbolic link on Linux.
#[cfg(debug_assertions)]
pub fn link_folder(link: &Path, target: &Path) -> bool {
    #[cfg(windows)]
    return quiet(Command::new("cmd").args(["/d", "/c", "mklink", "/J"]).arg(link).arg(target)).status().is_ok_and(|s| s.success());
    #[cfg(unix)]
    return std::os::unix::fs::symlink(target, link).is_ok();
}

/// Waits until the run has ended (the self-test only).
#[cfg(debug_assertions)]
pub fn wait(id: u64, limit: Duration) -> bool {
    let end = std::time::Instant::now() + limit;
    while std::time::Instant::now() < end {
        if with_run(id, |r| r.done) != Some(false) {
            return true;
        }
        std::thread::sleep(Duration::from_millis(50));
    }
    false
}

#[cfg(test)]
mod tests {
    use super::*;

    fn cl(kind: &str, id: &str, mode: &str, file: Option<&str>) -> Result<String, String> {
        command_line(kind, id, mode, file, Path::new("C:\\course"))
    }

    /// A command line as written here, for Windows, in this system's form.
    fn native(windows: &str) -> String {
        if cfg!(windows) {
            return windows.into();
        }
        let (program, rest) = windows.split_once(".bat").unwrap();
        let program = if let Some(p) = program.strip_prefix("frg\\") { format!("frg/{p}") } else { format!("./{program}") };
        format!("{program}.sh{rest}")
    }

    #[test]
    fn every_kind_builds_its_exact_command_line() {
        let ok = |k, i, m, f, want: &str| assert_eq!(cl(k, i, m, f), Ok(native(want)), "{k} {i} {m} {f:?}");
        ok("engine", "11", "", None, "frg\\TestEngine.bat 11 upto");
        ok("engine", "11", "upto", None, "frg\\TestEngine.bat 11 upto");
        ok("engine", "01", "one", None, "frg\\TestEngine.bat 1");
        ok("engine", "7", "verbose", None, "frg\\TestEngine.bat 7 verbose");
        ok("engine", "100", "sanitize", None, "frg\\TestEngine.bat 100 sanitize");
        ok("engine-all", "", "", None, "frg\\TestEngine.bat");
        ok("app", "56a", "", None, "RunApps.bat 56a");
        ok("app", "56", "", None, "RunApps.bat 56");
        ok("app", "102b", "window", None, "RunApps.bat 102b window");
        ok("fixit", "09a", "", None, "FixIt.bat 09a");
        ok("judge", "52", "", None, "JudgeTests.bat 52");
        ok("shader", "2", "", None, "shadertool.bat --file \"yours.frag\" --check shader-specs/lesson02.spec --verbose");
        ok("shader", "09", "", Some("lessons\\09\\mine.frag"), "shadertool.bat --file \"lessons/09/mine.frag\" --check shader-specs/lesson09.spec --verbose");
        ok("setup", "", "", None, "frg\\CheckSetup.bat");
        ok("gpu", "", "", None, "shadertool.bat --info");
        ok("review", "", "", None, "frg\\Review.bat");
        ok("clean", "", "", None, "clean.bat");
        ok("clean", "", "dry", None, "clean.bat --dry-run");
        ok("project", "MyGame", "", None, "RunProject.bat MyGame");
        ok("project", "a-b_9", "window", None, "RunProject.bat a-b_9 window");
    }

    #[test]
    fn bad_ids_are_refused() {
        for id in ["", "0", "000", "1234", "1a", "a1", "1 upto", "1&calc", "1\"", "-1", "+1", "١"] {
            assert!(cl("engine", id, "", None).is_err(), "engine {id:?}");
            assert!(cl("judge", id, "", None).is_err(), "judge {id:?}");
            assert!(cl("shader", id, "", None).is_err(), "shader {id:?}");
        }
        for id in ["", "a", "56c", "56ab", "1234a", "56a&x", "56A", "56 a"] {
            assert!(cl("app", id, "", None).is_err(), "app {id:?}");
        }
        for id in ["", "11", "11A", "1234a", "11ab", "11a b", "11a\"", "a"] {
            assert!(cl("fixit", id, "", None).is_err(), "fixit {id:?}");
        }
        for id in ["", "1a", "a b", "a&calc", "a\"", "a%PATH%", "a!x!", "a^b", "a|b", "a>b", "../a", "a.b", "CON", "nul", "COM1", "a\nb"] {
            assert!(cl("project", id, "", None).is_err(), "project {id:?}");
        }
        assert!(cl("project", "Mine", "verbose", None).is_err());
        assert!(cl("project", "Mine", "", Some("a.frag")).is_err());
        assert!(cl("export", "", "", None).is_err(), "the export's check is never a page's to start");
        for kind in ["engine-all", "setup", "gpu", "review", "clean"] {
            assert!(cl(kind, "1", "", None).is_err(), "{kind} with an id");
        }
        for m in ["x", "--info", "&calc"] {
            assert!(cl("gpu", "", m, None).is_err(), "gpu {m}");
        }
        assert!(cl("gpu", "", "", Some("yours.frag")).is_err(), "a file for the GPU run");
    }

    #[test]
    fn bad_modes_and_kinds_are_refused() {
        for (k, i, m) in [
            ("engine", "1", "bonus"), ("engine", "1", "list"), ("engine", "1", "upto & calc"), ("engine", "1", "UPTO"),
            ("app", "56a", "windows"), ("clean", "", "--dry-run"), ("clean", "", "all"), ("fixit", "11a", "verbose"),
            ("judge", "52", "x"), ("setup", "", "x"), ("review", "", "x"), ("engine-all", "", "upto"), ("shader", "2", "x"),
        ] {
            assert!(cl(k, i, m, None).is_err(), "{k} {i} {m}");
        }
        for k in ["", "cmd", "Engine", "list", "../x"] {
            assert!(cl(k, "1", "", None).is_err(), "kind {k:?}");
        }
        assert!(cl("engine", "1", "", Some("yours.frag")).is_err(), "a file for an engine run");
    }

    /// The file picker's absolute path: inside the course whatever the letter case of the course path given (--course
    /// typed by hand), refused outside it.
    #[test]
    fn a_picked_file_is_found_in_the_course_whatever_its_letter_case() {
        let tmp = std::env::temp_dir().join(format!("frg-hub-shader-case-test-{}", std::process::id()));
        let course = tmp.join("Course");
        std::fs::create_dir_all(course.join("work")).unwrap();
        std::fs::write(course.join("work").join("a.comp"), "x").unwrap();
        std::fs::write(tmp.join("out.frag"), "x").unwrap();
        let lower = PathBuf::from(course.to_string_lossy().to_lowercase());
        let want = native("shadertool.bat --file \"work/a.comp\" --check shader-specs/lesson09.spec --verbose");
        for c in if cfg!(windows) { vec![&course, &lower] } else { vec![&course] } {
            let picked = course.join("work").join("a.comp").to_string_lossy().into_owned();
            assert_eq!(command_line("shader", "09", "", Some(&picked), c), Ok(want.clone()), "{}", c.display());
            let outside = tmp.join("out.frag").to_string_lossy().into_owned();
            assert!(command_line("shader", "09", "", Some(&outside), c).is_err(), "{}", c.display());
        }
        let _ = std::fs::remove_dir_all(&tmp); // the test's own scratch folder
    }

    #[test]
    fn bad_shader_files_are_refused() {
        for f in [
            "../yours.frag", "a/../../x.frag", "C:\\other\\x.frag", "D:x.frag", "\\x.frag", "//server/x.frag",
            "yours.txt", "yours", "yours.frag.bat", "a\"b.frag", "a&b.frag", "a|b.frag", "a<b.frag", "a>b.frag",
            "a^b.frag", "%PATH%.frag", "", ".", "x/..",
            // control characters (a line feed cuts cmd's line) and '!'; network and device paths
            "a\ninj.bat\n.frag", "a\rb.frag", "a\tb.frag", "a\u{1a}b.frag", "a\u{85}b.frag", "a!PATH!.frag",
            "\\\\192.0.2.1\\share\\x.frag", "\\\\?\\UNC\\192.0.2.1\\s\\x.frag", "\\\\.\\C:\\x.frag", "x.frag.", "x.frag ",
        ] {
            assert!(cl("shader", "2", "", Some(f)).is_err(), "{f:?}");
        }
        for f in ["a$(x).frag", "a`x`.frag", "$HOME.frag", "/etc/x.frag"] {
            assert!(cfg!(windows) || cl("shader", "2", "", Some(f)).is_err(), "{f:?}");
        }
    }

    #[test]
    fn each_kind_knows_where_its_picture_is() {
        let tmp = std::env::temp_dir().join(format!("frg-hub-picture-test-{}", std::process::id()));
        std::fs::create_dir_all(tmp.join("fixit/09a-lit-from-the-wrong-side")).unwrap();
        std::fs::create_dir_all(tmp.join("fixit/109a-other")).unwrap();
        let p = |k, i| picture_source(k, i, &tmp);
        assert_eq!(p("shader", "2"), Some(tmp.join(".frg_check.png")));
        assert_eq!(p("app", "7a"), Some(tmp.join("Apps/07a/Output/RunApps/capture.png")));
        assert_eq!(p("app", "102b"), Some(tmp.join("Apps/102b/Output/RunApps/capture.png")));
        assert_eq!(p("app", "56"), None);
        assert_eq!(p("project", "Mine"), Some(tmp.join("Projects/Mine/Output/RunProject/capture.png")));
        let fx = Some(tmp.join("fixit/09a-lit-from-the-wrong-side/build/picture.png"));
        assert_eq!(p("fixit", "09a"), fx);
        assert_eq!(p("fixit", "9a"), fx);
        assert_eq!(p("fixit", "11a"), None);
        for k in ["engine", "judge", "review", "clean", "setup", "engine-all"] {
            assert_eq!(p(k, "9"), None, "{k}");
        }
        let _ = std::fs::remove_dir_all(&tmp); // the test's own scratch folder
    }

    #[test]
    fn whole_chars_waits_for_a_cut_character() {
        let dot = "·".as_bytes(); // C2 B7
        assert_eq!(whole_chars(b"abc"), 3);
        assert_eq!(whole_chars(&[b'a', dot[0]]), 1);
        assert_eq!(whole_chars(&[b'a', dot[0], dot[1]]), 3);
        let euro = "€".as_bytes(); // E2 82 AC
        assert_eq!(whole_chars(&euro[..2]), 0);
        assert_eq!(whole_chars(euro), 3);
        assert_eq!(whole_chars(&[0x80, 0x80, 0x80, 0x80]), 4); // not UTF-8 at all: passed on, shown as U+FFFD
        assert_eq!(whole_chars(b""), 0);
    }
}
