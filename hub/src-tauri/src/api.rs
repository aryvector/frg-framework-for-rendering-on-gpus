// The course's five /api/ routes, ported from frgcourse.cpp with the same rules, and the hub's own /hub/api/.
// The course's answers are files glued together, never parsed: one broken file stops only its own page.

use std::path::Path;
use std::sync::Mutex;

use serde_json::json;
use tauri_plugin_dialog::DialogExt;

use crate::serve::Resp;
use crate::{export, lesson, open, projects, runner, settings, setup, Hub, Workspace};

/// Manual ticks, session and notes writes, one at a time (frgcourse.cpp's g_write).
pub(crate) static WRITE: Mutex<()> = Mutex::new(());

const CUT: &[u8] = b"\n... (cut at 256 KB)"; // frgcourse's ReadFile adds these words, whatever the limit

/// A file's bytes, cut at limit (as Progress.hpp's ReadFile); nothing when it cannot be read.
pub fn read_file(p: &Path, limit: usize) -> Vec<u8> {
    let mut b = std::fs::read(p).unwrap_or_default();
    if b.len() > limit {
        b.truncate(limit);
        b.extend_from_slice(CUT);
    }
    b
}

/// Progress.hpp's JsonString, byte for byte.
pub fn json_string(s: &[u8]) -> Vec<u8> {
    let mut o = vec![b'"'];
    for &c in s {
        match c {
            b'"' => o.extend_from_slice(b"\\\""),
            b'\\' => o.extend_from_slice(b"\\\\"),
            b'\n' => o.extend_from_slice(b"\\n"),
            b'\r' => o.extend_from_slice(b"\\r"),
            b'\t' => o.extend_from_slice(b"\\t"),
            c if c < 0x20 => o.extend_from_slice(format!("\\u{c:04x}").as_bytes()),
            c => o.push(c),
        }
    }
    o.push(b'"');
    o
}

fn contains(h: &[u8], n: &[u8]) -> bool {
    h.windows(n.len()).any(|w| w == n)
}

fn trimmed(s: &[u8]) -> &[u8] {
    let ws = |c: &u8| b" \t\r\n".contains(c);
    let a = s.iter().position(|c| !ws(c)).unwrap_or(s.len());
    let b = s.iter().rposition(|c| !ws(c)).map_or(a, |b| b + 1);
    &s[a..b]
}

/// The .json files of a folder, in the order Windows lists them (the order frgcourse.cpp's directory_iterator sees).
fn json_files(dir: &Path) -> Vec<(std::path::PathBuf, String)> {
    let Ok(rd) = std::fs::read_dir(dir) else { return Vec::new() };
    rd.flatten()
        .map(|e| e.path())
        .filter(|p| p.extension().is_some_and(|x| x == "json"))
        .map(|p| {
            let stem = p.file_stem().map(|s| s.to_string_lossy().into_owned()).unwrap_or_default();
            (p, stem)
        })
        .collect()
}

/// The number a file name starts with after `prefix` (Progress.hpp's NumberAfter): "Test05Log.cpp", "Test" gives 5.
pub(crate) fn number_after(name: &str, prefix: &str) -> Option<u32> {
    let digits: String = name.strip_prefix(prefix)?.chars().take_while(char::is_ascii_digit).collect();
    if digits.is_empty() || digits.len() > 4 { None } else { digits.parse().ok() }
}

/// The files that hold a check's expectations, sorted by name (Progress.hpp's ChecksFiles: the same files).
fn checks_files(course: &Path, kind: &str, lesson: u32, app: &str) -> Vec<std::path::PathBuf> {
    let scan = |dir: std::path::PathBuf, prefix: &str, keep: &dyn Fn(&str) -> bool| -> Vec<std::path::PathBuf> {
        let Ok(rd) = std::fs::read_dir(&dir) else { return vec![] };
        rd.flatten()
            .filter(|e| e.file_type().is_ok_and(|t| t.is_file()))
            .map(|e| e.path())
            .filter(|p| {
                let n = p.file_name().map(|s| s.to_string_lossy().into_owned()).unwrap_or_default();
                number_after(&n, prefix) == Some(lesson) && keep(&n)
            })
            .collect()
    };
    let mut files = match kind {
        "engine" => scan(course.join("frg").join("tests"), "Test", &|n| n.ends_with(".cpp")),
        "shader" => scan(course.join("shader-specs"), "lesson", &|n| {
            let rest = n["lesson".len()..].trim_start_matches(|c: char| c.is_ascii_digit());
            n.ends_with(".spec") && (rest.starts_with('.') || rest.starts_with('-'))
        }),
        "app" => {
            let f = course.join("Apps").join(format!("{lesson:02}{app}")).join("expected.spec");
            if f.is_file() { vec![f] } else { vec![] }
        }
        _ => vec![],
    };
    files.sort_by_key(|p| p.file_name().map(|s| s.to_string_lossy().into_owned()));
    files
}

/// A fingerprint of a check's expectations (Progress.hpp's ChecksHash, byte for byte): FNV-1a 64 over each file's
/// name, "\n", its bytes without '\r', "\n", as 16 hex digits; "" when there is no such file.
pub fn checks_hash(course: &Path, kind: &str, lesson: u32, app: &str) -> String {
    let files = checks_files(course, kind, lesson, app);
    if files.is_empty() {
        return String::new();
    }
    let mut h: u64 = 14695981039346656037;
    let mut mix = |c: u8| h = (h ^ u64::from(c)).wrapping_mul(1099511628211);
    for f in &files {
        f.file_name().unwrap_or_default().to_string_lossy().bytes().for_each(&mut mix);
        mix(b'\n');
        std::fs::read(f).unwrap_or_default().into_iter().filter(|&c| c != b'\r').for_each(&mut mix);
        mix(b'\n');
    }
    format!("{h:016x}")
}

/// A result file's stem as kind, lesson and app: "engine-05", "app-56a"; None for any other name.
fn result_key(stem: &str) -> Option<(&str, u32, &str)> {
    let (kind, rest) = stem.split_once('-')?;
    if !matches!(kind, "engine" | "shader" | "app") {
        return None;
    }
    let (num, app) = rest.split_at(rest.find(|c: char| !c.is_ascii_digit()).unwrap_or(rest.len()));
    if !(2..=3).contains(&num.len()) || !matches!(app, "" | "a" | "b") {
        return None;
    }
    Some((kind, num.parse().ok()?, app))
}

/// Every result file, the manual ticks, the session and each result's checksNow, as one JSON object (frgcourse.cpp's
/// ProgressJson): checksNow is the fingerprint of each result's checks as they are on disk now.
pub fn progress_json(dir: &Path, course: &Path) -> Vec<u8> {
    let gather = |sub: &str| {
        let mut o = b"{".to_vec();
        let mut first = true;
        for (p, stem) in json_files(&dir.join(sub)) {
            let body = read_file(&p, 256 * 1024);
            if body.is_empty() || !body.contains(&b'{') {
                continue;
            }
            if !first {
                o.push(b',');
            }
            o.extend(json_string(stem.as_bytes()));
            o.push(b':');
            o.extend(body);
            first = false;
        }
        o.push(b'}');
        o
    };
    let mut session = read_file(&dir.join("session.json"), 256 * 1024);
    if !session.contains(&b'{') {
        session = b"{}".to_vec();
    }
    let mut o = b"{\"results\":".to_vec();
    o.extend(gather("results"));
    o.extend_from_slice(b",\"manual\":");
    o.extend(gather("manual"));
    o.extend_from_slice(b",\"session\":");
    o.extend(session);
    o.extend_from_slice(b",\"checksNow\":{");
    let mut first = true;
    for (_, stem) in json_files(&dir.join("results")) {
        let Some((kind, lesson, app)) = result_key(&stem) else { continue };
        if !first {
            o.push(b',');
        }
        o.extend(json_string(stem.as_bytes()));
        o.push(b':');
        o.extend(json_string(checks_hash(course, kind, lesson, app).as_bytes()));
        first = false;
    }
    o.extend_from_slice(b"}}");
    o
}

/// A tick's key: letters, digits, '-' and '_', at most 40.
pub fn safe_key(k: &str) -> bool {
    !k.is_empty() && k.len() <= 40 && k.bytes().all(|c| c.is_ascii_alphanumeric() || c == b'-' || c == b'_')
}

/// A notes key, <folder>--<stem> such as lessons--57-hashing-a-sky: no '.', '/' or '\', so this check is all that
/// keeps a note's file inside NOTEBOOK/annotations/. Do not loosen it.
pub fn note_key(k: &str) -> bool {
    !k.is_empty() && k.len() <= 120 && k.bytes().all(|c| c.is_ascii_alphanumeric() || c == b'-' || c == b'_')
}

/// Every page's notes, { "<key>": "<the file's text>" }: each file a string, parsed by the page alone.
pub fn notes_json(dir: &Path) -> Vec<u8> {
    let _lock = WRITE.lock().unwrap(); // a file open for reading cannot be replaced on Windows: its save would fail
    let mut o = b"{".to_vec();
    let mut first = true;
    for (p, stem) in json_files(dir) {
        if !p.is_file() || !note_key(&stem) {
            continue;
        }
        if !first {
            o.push(b',');
        }
        o.extend(json_string(stem.as_bytes()));
        o.push(b':');
        o.extend(json_string(&read_file(&p, 8 << 20)));
        first = false;
    }
    o.push(b'}');
    o
}

/// fs::rename, tried again for up to 1 s (20 times, 50 ms apart, as the course's lessonkit does): a virus scanner or
/// the search indexer can hold the target open for a moment.
pub fn rename_retrying(from: &Path, to: &Path) -> std::io::Result<()> {
    let mut tries = 0;
    loop {
        match std::fs::rename(from, to) {
            Err(_) if tries < 20 => tries += 1,
            r => return r,
        }
        std::thread::sleep(std::time::Duration::from_millis(50));
    }
}

/// Written beside it as <name>.part, then moved over it: a failed write never leaves half a file.
pub fn write_beside_then_rename(dir: &Path, name: &str, bytes: &[u8]) -> std::io::Result<()> {
    std::fs::create_dir_all(dir)?;
    let part = dir.join(format!("{name}.part"));
    let r = std::fs::write(&part, bytes).and_then(|_| rename_retrying(&part, &dir.join(name)));
    if r.is_err() {
        let _ = std::fs::remove_file(&part);
    }
    r
}

const OK: &str = "{\"ok\":true}";
const LIMIT: usize = 4 << 20; // frgcourse.cpp reads at most 4 MiB of a body

/// POST /api/mark/<key>: a manual tick. A body with "done":false removes it.
pub fn mark(progress: &Path, key: &str, body: &[u8]) -> Resp {
    if !safe_key(key) || !body.contains(&b'{') || body.len() > LIMIT {
        return Resp::text(400, "bad key or body");
    }
    let _lock = WRITE.lock().unwrap();
    let dir = progress.join("manual");
    let name = format!("{key}.json");
    let ok = if contains(body, b"\"done\":false") {
        removed(&dir.join(&name))
    } else {
        write_beside_then_rename(&dir, &name, body).is_ok()
    };
    if !ok {
        return Resp::text(500, &format!("could not write progress/manual/{name}"));
    }
    Resp::new(200, "application/json", OK)
}

/// The file is gone: deleted now, or it was not there.
fn removed(f: &Path) -> bool {
    !matches!(std::fs::remove_file(f), Err(e) if e.kind() != std::io::ErrorKind::NotFound)
}

/// POST /api/session: where the learner is, at most 4096 bytes.
pub fn session(progress: &Path, body: &[u8]) -> Resp {
    if !body.contains(&b'{') || body.len() > 4096 {
        return Resp::text(400, "bad body");
    }
    let _lock = WRITE.lock().unwrap();
    if write_beside_then_rename(progress, "session.json", body).is_err() {
        return Resp::text(500, "could not write progress/session.json");
    }
    Resp::new(200, "application/json", OK)
}

/// POST /api/notes/<key>: one page's highlights and questions, the whole array every time. [] deletes the file.
pub fn save_notes(dir: &Path, key: &str, body: &[u8]) -> Resp {
    let notes = trimmed(body);
    if !note_key(key) || body.len() >= LIMIT || notes.len() < 2 || notes[0] != b'[' || notes[notes.len() - 1] != b']' {
        return Resp::text(400, "bad key or body");
    }
    let _lock = WRITE.lock().unwrap();
    let name = format!("{key}.json");
    let ok = if trimmed(&notes[1..notes.len() - 1]).is_empty() {
        removed(&dir.join(&name))
    } else {
        write_beside_then_rename(dir, &name, notes).is_ok()
    };
    if ok {
        Resp::new(200, "application/json", OK)
    } else {
        Resp::text(500, &format!("could not write NOTEBOOK/annotations/{name}"))
    }
}

// --- the hub's own API: /hub/api/<route> ----------------------------------------------------------------------------

fn field(body: &[u8], name: &str) -> Option<String> {
    let v: serde_json::Value = serde_json::from_slice(body).ok()?;
    v.get(name)?.as_str().map(str::to_owned)
}

fn fail(status: u16, error: &str) -> Resp {
    Resp::json(status, json!({ "ok": false, "error": error }))
}

/// A projects or export route's answer: its JSON, or { ok: false, error } with its status.
fn answer(r: Result<serde_json::Value, (u16, String)>) -> Resp {
    match r {
        Ok(v) => Resp::json(200, v),
        Err((status, e)) => fail(status, &e),
    }
}

/// The folder the folder picker (POST browse) last gave in this run: the only one a page may save as the course
/// folder once one is set, so a page's script alone cannot move the app to another folder (and run its scripts).
pub static BROWSED: Mutex<Option<std::path::PathBuf>> = Mutex::new(None);

/// The address to give the browser: an https address with a host and no user name or password, in the parser's own
/// form (quotes, spaces and control characters percent-encoded or removed), never the text as the page sent it.
pub fn browser_url(url: &str) -> Option<String> {
    let u = url.parse::<tauri::Url>().ok()?;
    (u.scheme() == "https" && u.host_str().is_some() && u.username().is_empty() && u.password().is_none()).then(|| u.as_str().to_owned())
}

/// The value of name=... in a query string such as from=120.
fn query_value<'a>(query: &'a str, name: &str) -> Option<&'a str> {
    query.split('&').find_map(|kv| kv.strip_prefix(name)?.strip_prefix('='))
}

pub fn hub_api(hub: &Hub, app: Option<&tauri::AppHandle>, method: &str, route: &str, query: &str, body: &[u8]) -> Resp {
    let post = method == "POST";
    let ws = || hub.workspace.lock().unwrap().clone();
    match route {
        "state" => Resp::json(
            200,
            json!({
                "course": ws().map(|w| w.course_root),
                "fromCommandLine": hub.from_command_line,
                "suggest": settings::suggest(),
                "version": env!("CARGO_PKG_VERSION"),
                "os": if cfg!(windows) { "Windows" } else { "Linux" },
                "code": open::code_command().is_some(),
                "run": runner::latest(),
                "shaders": settings::shader_files(),
            }),
        ),
        "setup" => Resp::json(200, setup::get(open::code_command().is_some())),
        // {kind, id?, mode?, file?}: one command from the runner's fixed table.
        "run" if post => {
            let Some(ws) = ws() else { return fail(409, "No course folder is set.") };
            let v: serde_json::Value = serde_json::from_slice(body).unwrap_or_default();
            let s = |k: &str| v.get(k).and_then(|x| x.as_str()).unwrap_or("").to_owned();
            let (kind, id, mode) = (s("kind"), s("id"), s("mode"));
            let file = v.get("file").and_then(|x| x.as_str());
            let command = match runner::command_line(&kind, &id, &mode, file, &ws.course_root) {
                Ok(c) => c,
                Err(e) => return fail(400, &e),
            };
            let picture = runner::picture_source(&kind, &id, &ws.course_root);
            match runner::start(&ws, &command, json!({ "kind": kind, "id": id, "mode": mode, "file": file }), picture) {
                Ok(run) => Resp::json(200, json!({ "ok": true, "run": run, "command": command })),
                Err(e) if e == runner::BUSY => fail(409, &e),
                Err(e) => fail(500, &e),
            }
        }
        r if r.starts_with("runs/") => {
            let id = r[5..].parse::<u64>().ok();
            let from = query_value(query, "from").and_then(|f| f.parse::<usize>().ok()).unwrap_or(0);
            match id.and_then(|id| runner::read(id, from)) {
                Some(v) => Resp::json(200, v),
                None => fail(404, "That run is not known: only the latest run is kept."),
            }
        }
        r if r.starts_with("picture/") => match r[8..].parse::<u64>().ok().and_then(runner::picture) {
            Some(Some(png)) => Resp::new(200, "image/png", png),
            Some(None) => fail(404, "This run made no picture."),
            None => fail(404, "That run is not known: only the latest run is kept."),
        },
        r if r.starts_with("lesson/") => {
            let Some(ws) = ws() else { return fail(409, "No course folder is set.") };
            match runner::lesson(&r[7..]) {
                Ok(n) => Resp::json(200, lesson::info(&ws.course_root, n)),
                Err(e) => fail(400, &e),
            }
        }
        // {lesson}: the shader file picker, opened in the course folder; the file must be a shader file inside it. The
        // choice is saved for that lesson at once (GET state gives it back as "shaders").
        "browse-shader" if post => {
            let Some(ws) = ws() else { return fail(409, "No course folder is set.") };
            let n = match runner::lesson(&field(body, "lesson").unwrap_or_default()) {
                Ok(n) => n,
                Err(e) => return fail(400, &e),
            };
            let Some(app) = app else { return fail(503, "no window") };
            let picked = app.dialog().file().set_title("Choose your shader file").set_directory(&ws.course_root)
                .add_filter("Shader files", runner::SHADER_EXT).blocking_pick_file();
            let Some(path) = picked.and_then(|p| p.into_path().ok()) else { return Resp::json(200, json!({ "ok": true, "file": null })) };
            match runner::shader_file(&path.to_string_lossy(), &ws.course_root) {
                Ok(f) => match settings::remember_shader(n, &f) {
                    Ok(()) => Resp::json(200, json!({ "ok": true, "file": f })),
                    Err(e) => fail(500, &e),
                },
                Err(e) => fail(400, &e),
            }
        }
        "stop" if post => match runner::stop() {
            Ok(()) => Resp::json(200, json!({ "ok": true })),
            Err(e) => fail(409, &e),
        },
        // {path, line?}: a file inside the course folder, in VS Code.
        "open" if post => {
            let Some(ws) = ws() else { return fail(409, "No course folder is set.") };
            let v: serde_json::Value = serde_json::from_slice(body).unwrap_or_default();
            let path = v.get("path").and_then(|x| x.as_str()).unwrap_or("");
            let line = v.get("line").and_then(|x| x.as_u64());
            match open::open(&ws.course_root, path, line) {
                Ok(()) => Resp::json(200, json!({ "ok": true })),
                Err(e) if e == open::NO_CODE => fail(503, &e),
                Err(e) => fail(400, &e),
            }
        }
        // {path, check?}: check only, or set the course folder and save it.
        "course" if post => {
            let path = field(body, "path").unwrap_or_default();
            let path = std::path::PathBuf::from(path.trim());
            if path.as_os_str().is_empty() || !path.is_absolute() || !settings::is_course(&path) {
                return fail(400, "There is no START-HERE.html in this folder. Choose the folder that holds it.");
            }
            if serde_json::from_slice::<serde_json::Value>(body).ok().and_then(|v| v.get("check")?.as_bool()) == Some(true) {
                return Resp::json(200, json!({ "ok": true }));
            }
            if hub.from_command_line {
                return fail(409, "FRG Hub was started with --course, so nothing is saved. Start it without --course to change the folder.");
            }
            // Once a folder is set, only the one just chosen in the folder picker (first launch: any course folder).
            if ws().is_some() && BROWSED.lock().unwrap().as_ref() != Some(&path) {
                return fail(403, "Choose the new folder with Change in Settings.");
            }
            if let Err(e) = settings::save(&settings::Settings { course: Some(path.clone()) }) {
                return fail(500, &e);
            }
            open::make_copies(&path);
            *hub.workspace.lock().unwrap() = Some(Workspace::new(path));
            Resp::json(200, json!({ "ok": true }))
        }
        "browse" if post => {
            let Some(app) = app else { return fail(503, "no window") };
            let picked = app.dialog().file().set_title("Choose your course folder").blocking_pick_folder();
            let path = picked.and_then(|p| p.into_path().ok());
            BROWSED.lock().unwrap().clone_from(&path);
            Resp::json(200, json!({ "path": path }))
        }
        // --- your projects (projects.rs): Projects/<name>, a name only after projects::valid_name ---------------------
        "projects" => {
            let Some(ws) = ws() else { return fail(409, "No course folder is set.") };
            Resp::json(200, projects::list(&ws.course_root, &ws.progress_dir))
        }
        // {name, template, app?, date}: the date is the page's own, as a project's "created" (2026-12-19)
        "projects/new" if post => {
            let Some(ws) = ws() else { return fail(409, "No course folder is set.") };
            let date = field(body, "date").filter(|d| export::valid_date(d)).unwrap_or_default();
            answer(projects::create(&ws.course_root, body, &date))
        }
        r if r.starts_with("projects/") => {
            let Some(ws) = ws() else { return fail(409, "No course folder is set.") };
            let (name, what) = r[9..].split_once('/').unwrap_or((&r[9..], ""));
            match (what, post) {
                ("", false) => answer(projects::get(&ws.course_root, name)),
                ("state", true) => answer(projects::save_state(&ws.course_root, name, body)),
                ("notes", true) => answer(projects::save_notes(&ws.course_root, name, body)),
                _ => Resp::text(404, "not found"),
            }
        }
        // --- export (export.rs): open when every engine lesson passes; written only where the folder picker says ------
        "export" => {
            let Some(ws) = ws() else { return fail(409, "No course folder is set.") };
            if post { answer(export::start(&ws, body)) } else { Resp::json(200, export::state(&ws)) }
        }
        "export/browse" if post => {
            let Some(app) = app else { return fail(503, "no window") };
            let picked = app.dialog().file().set_title("Choose where the export goes").blocking_pick_folder();
            let path = picked.and_then(|p| p.into_path().ok());
            match path {
                Some(p) if settings::network_or_device(&p.to_string_lossy()) || !p.is_dir() => {
                    fail(400, if cfg!(windows) { "Choose a folder on a drive of this PC (a drive letter, not \\\\server)." } else { "Choose a folder." })
                }
                Some(p) => {
                    *export::DEST.lock().unwrap() = Some(p.clone());
                    Resp::json(200, json!({ "ok": true, "path": p }))
                }
                None => Resp::json(200, json!({ "ok": true, "path": export::DEST.lock().unwrap().clone() })),
            }
        }
        "open-url" if post => {
            let Some(url) = browser_url(&field(body, "url").unwrap_or_default()) else {
                return fail(400, "Only https:// addresses open in your browser.");
            };
            match tauri_plugin_opener::open_url(&url, None::<&str>) {
                Ok(()) => Resp::json(200, json!({ "ok": true })),
                Err(e) => fail(500, &format!("Could not open the browser: {e}")),
            }
        }
        _ => Resp::text(404, "not found"),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn safe_key_rule() {
        assert!(safe_key("L01"));
        assert!(safe_key("app-56a"));
        assert!(safe_key("a_b-C9"));
        assert!(safe_key(&"x".repeat(40)));
        for bad in ["", "../x", "a.b", "a/b", "a\\b", "a b", "é", "a%2e", "x:y"] {
            assert!(!safe_key(bad), "{bad:?}");
        }
        assert!(!safe_key(&"x".repeat(41)));
    }

    #[test]
    fn note_key_rule() {
        assert!(note_key("lessons--57-hashing-a-sky"));
        assert!(note_key("top--START-HERE"));
        assert!(note_key(&"n".repeat(120)));
        assert!(!note_key(&"n".repeat(121)));
        for bad in ["", "lessons/57", "..", "a.json", "a\\b", "a b", "a\0b"] {
            assert!(!note_key(bad), "{bad:?}");
        }
    }

    #[test]
    fn checks_hash_matches_progress_hpp() {
        // The values Progress.hpp's ChecksHash gives for the same files (run on 14 December 2026): the two must agree, or
        // every result the Hub shows would read "the course has changed the tests".
        let tmp = std::env::temp_dir().join(format!("frg-hub-checks-test-{}", std::process::id()));
        for (rel, body) in [
            ("frg/tests/Test05Log.cpp", &b"a\r\nb\n"[..]), ("frg/tests/Test05Instance.cpp", b"x"), ("frg/tests/Test50Other.cpp", b"no"),
            ("frg/tests/TestMain.cpp", b"no"), ("shader-specs/lesson05.spec", b"spec\r\n"), ("shader-specs/lesson05-fade.spec", b"fade"),
            ("shader-specs/lesson050.spec", b"no"), ("shader-specs/lesson05x.spec", b"no"), ("Apps/05a/expected.spec", b"app"),
        ] {
            std::fs::create_dir_all(tmp.join(rel).parent().unwrap()).unwrap();
            std::fs::write(tmp.join(rel), body).unwrap();
        }
        assert_eq!(checks_hash(&tmp, "engine", 5, ""), "66a7fe584d8f6d3b");
        assert_eq!(checks_hash(&tmp, "shader", 5, ""), "b883647ebbff2c4f");
        assert_eq!(checks_hash(&tmp, "app", 5, "a"), "8fa34f3ab210d89f");
        assert_eq!(checks_hash(&tmp, "app", 5, "b"), "");
        assert_eq!(result_key("engine-05"), Some(("engine", 5, "")));
        assert_eq!(result_key("app-113b"), Some(("app", 113, "b")));
        for bad in ["engine-5", "app-05c", "notes-05", "engine-1234", "engine-05.json"] {
            assert_eq!(result_key(bad), None, "{bad}");
        }
        let _ = std::fs::remove_dir_all(&tmp); // the test's own scratch folder
    }

    #[test]
    fn json_string_matches_progress_hpp() {
        assert_eq!(json_string(b"a\"b\\c\nd\re\tf\x01"), b"\"a\\\"b\\\\c\\nd\\re\\tf\\u0001\"".to_vec());
    }

    #[test]
    fn the_browser_gets_the_parsed_address_only() {
        assert_eq!(browser_url("https://example.com/a?b=1#c").as_deref(), Some("https://example.com/a?b=1#c"));
        let u = browser_url("https://example.com/\" --gpu-launcher=calc").unwrap();
        assert!(!u.contains(['"', ' ']), "{u}");
        let u = browser_url("  https://example.com/a\r\nb ").unwrap();
        assert!(!u.contains(['\r', '\n', ' ']), "{u}");
        for bad in [
            "http://example.com", "file:///C:/Windows/win.ini", "ms-msdt:/id PCWDiagnostic", "https://user@example.com/",
            "https://user:pw@example.com/", "https://:pw@example.com/", "javascript:alert(1)", "", "example.com",
        ] {
            assert!(browser_url(bad).is_none(), "{bad:?}");
        }
    }

    #[test]
    fn mark_says_when_a_tick_could_not_be_removed() {
        let tmp = std::env::temp_dir().join(format!("frg-hub-mark-test-{}", std::process::id()));
        std::fs::create_dir_all(tmp.join("manual").join("L09.json")).unwrap(); // a folder where the tick file would be
        assert_eq!(mark(&tmp, "L09", b"{\"done\":false}").status, 500);
        assert_eq!(mark(&tmp, "L10", b"{\"done\":false}").status, 200); // not there: nothing to remove
        let _ = std::fs::remove_dir_all(&tmp); // the test's own scratch folder
    }

    #[test]
    fn a_page_cannot_move_the_app_to_another_folder() {
        let tmp = std::env::temp_dir().join(format!("frg-hub-course-test-{}", std::process::id()));
        let (a, b) = (tmp.join("a"), tmp.join("b"));
        for d in [&a, &b] {
            std::fs::create_dir_all(d).unwrap();
            std::fs::write(d.join("START-HERE.html"), "x").unwrap();
        }
        // were the guard broken, the save would go here, never to the real settings file (no other test reads it)
        std::env::set_var("FRG_HUB_SETTINGS", tmp.join("settings.json"));
        let hub = Hub { workspace: Mutex::new(Some(Workspace::new(a.clone()))), from_command_line: false, ui_dir: tmp.clone() };
        let body = json!({ "path": b }).to_string();
        // nothing chosen in the picker, or another folder chosen: refused before anything is saved
        assert_eq!(hub_api(&hub, None, "POST", "course", "", body.as_bytes()).status, 403);
        *BROWSED.lock().unwrap() = Some(a.clone());
        assert_eq!(hub_api(&hub, None, "POST", "course", "", body.as_bytes()).status, 403);
        *BROWSED.lock().unwrap() = None;
        assert_eq!(hub.workspace.lock().unwrap().as_ref().map(|w| w.course_root.clone()), Some(a));
        // the check alone stays open (the first-launch page uses it)
        let check = json!({ "path": b, "check": true }).to_string();
        assert_eq!(hub_api(&hub, None, "POST", "course", "", check.as_bytes()).status, 200);
        assert!(!tmp.join("settings.json").exists());
        std::env::remove_var("FRG_HUB_SETTINGS");
        let _ = std::fs::remove_dir_all(&tmp); // the test's own scratch folder
    }

    /// The projects and export routes through the protocol handler: another site's page is refused before any route
    /// runs; names are checked in the path too; export stays shut until every engine lesson passes.
    #[test]
    fn the_projects_and_export_routes() {
        let tmp = std::env::temp_dir().join(format!("frg-hub-routes-test-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&tmp);
        let c = tmp.join("course");
        for (p, t) in [("START-HERE.html", ""), ("tools/project-templates/window/Source/main.cpp", "w"), ("frg/tests/Test01A.cpp", "t")] {
            std::fs::create_dir_all(c.join(p).parent().unwrap()).unwrap();
            std::fs::write(c.join(p), t).unwrap();
        }
        let ws = Workspace { course_root: c.clone(), progress_dir: tmp.join("progress") };
        let hub = Hub { workspace: Mutex::new(Some(ws)), from_command_line: true, ui_dir: tmp.clone() };
        let req = |m: &str, p: &str, origin: Option<&str>, body: serde_json::Value| {
            crate::serve::handle(&hub, None, m, p, origin, body.to_string().as_bytes())
        };
        let new = json!({ "name": "Mine", "template": "window", "date": "2026-12-19" });
        for o in ["https://example.com", "null", "http://frg.localhost.evil.example"] {
            assert_eq!(req("POST", "/hub/api/projects/new", Some(o), new.clone()).status, 400, "{o}");
            assert_eq!(req("POST", "/hub/api/export", Some(o), json!({})).status, 400, "{o}");
        }
        assert!(!c.join("Projects").exists(), "a refused request made something");
        assert_eq!(req("POST", "/hub/api/projects/new", Some(crate::ORIGIN), new.clone()).status, 200);
        assert_eq!(req("POST", "/hub/api/projects/new", None, new.clone()).status, 409);
        let got = req("GET", "/hub/api/projects/Mine", None, json!(null));
        assert_eq!(serde_json::from_slice::<serde_json::Value>(&got.body).unwrap()["created"], "2026-12-19");
        assert_eq!(req("POST", "/hub/api/projects/Mine/state", None, json!({ "status": "done" })).status, 200);
        for p in ["/hub/api/projects/..%2F..%2Fx/state", "/hub/api/projects/CON/notes", "/hub/api/projects/a%20b/state"] {
            assert!(matches!(req("POST", p, None, json!({ "text": "x" })).status, 400 | 404), "{p}");
        }
        assert_eq!(req("POST", "/hub/api/projects/Mine/other", None, json!({})).status, 404);
        // export: Lesson 01 has tests and no result, so it is shut, whatever the page sends
        let e = req("POST", "/hub/api/export", None, json!({ "apps": [], "projects": ["Mine"], "date": "2026-12-19" }));
        assert_eq!(e.status, 409);
        assert!(String::from_utf8_lossy(&e.body).contains("Lesson 01 not passed yet"), "{}", String::from_utf8_lossy(&e.body));
        let s: serde_json::Value = serde_json::from_slice(&req("GET", "/hub/api/export", None, json!(null)).body).unwrap();
        assert_eq!((s["ready"].as_bool(), s["missing"].clone()), (Some(false), json!([1])));
        let _ = std::fs::remove_dir_all(&tmp); // the test's own scratch folder
    }

    #[test]
    fn trimmed_rule() {
        assert_eq!(trimmed(b" \r\n[1]\t "), b"[1]");
        assert_eq!(trimmed(b"   "), b"");
    }
}
