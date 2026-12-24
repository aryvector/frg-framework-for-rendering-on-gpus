// frg-hub --selftest <course>: the route functions against a fixture, no window. Prints PASS or FAIL per case.
// Writes go to a new folder in the temporary folder (its own progress/ and NOTEBOOK/); the course folder given is only read.

use std::path::{Path, PathBuf};
use std::sync::Mutex;
use std::time::Duration;

use crate::{runner, serve, Hub, Workspace};

/// A command that runs for 30 seconds in a program of its own, and the process ids of that program (tasklist, pgrep).
const LONG: &str = if cfg!(windows) { "ping -n 30 127.0.0.1 >nul" } else { "sleep 30.2 & wait" };
fn long_pids() -> Vec<u32> {
    let out = if cfg!(windows) {
        std::process::Command::new("tasklist").args(["/FI", "IMAGENAME eq PING.EXE", "/FO", "CSV", "/NH"]).output()
    } else {
        std::process::Command::new("pgrep").args(["-xf", "sleep 30.2"]).output()
    };
    let text = out.map(|o| String::from_utf8_lossy(&o.stdout).into_owned()).unwrap_or_default();
    text.lines().filter_map(|l| if cfg!(windows) { l.split("\",\"").nth(1)? } else { l }.parse().ok()).collect()
}

struct T {
    pass: u32,
    fail: u32,
}

impl T {
    fn check(&mut self, name: &str, ok: bool, detail: impl FnOnce() -> String) {
        if ok {
            self.pass += 1;
            println!("  PASS  {name}");
        } else {
            self.fail += 1;
            println!("  FAIL  {name}: {}", detail());
        }
    }
}

fn put(p: &Path, text: &str) {
    std::fs::create_dir_all(p.parent().unwrap()).unwrap();
    std::fs::write(p, text).unwrap();
}

fn hub_for(course: Option<PathBuf>, progress: Option<PathBuf>) -> Hub {
    let ws = course.map(|c| match progress {
        Some(p) => Workspace { course_root: c, progress_dir: p },
        None => Workspace::new(c),
    });
    Hub { workspace: Mutex::new(ws), from_command_line: true, ui_dir: crate::ui_dir() }
}

pub fn run(course: Option<String>) -> i32 {
    let Some(course) = course.map(PathBuf::from).filter(|c| crate::settings::is_course(c)) else {
        eprintln!("  usage: frg-hub --selftest <course folder>   (the folder that holds START-HERE.html)");
        return 2;
    };
    let tmp = std::env::temp_dir().join(format!("frg-hub-selftest-{}", std::process::id()));
    let fx = tmp.join("course");
    let prog = tmp.join("progress");
    put(&fx.join("START-HERE.html"), "<!DOCTYPE html><title>fixture</title>");
    put(&fx.join("frg/tests/Test01Handle.cpp"), "TEST_CASE(\"a\") {}\r\n");
    put(&prog.join("results/engine-01.json"), "{\"kind\":\"engine\",\"status\":\"pass\"}");
    put(&prog.join("results/broken.json"), "not json");
    put(&prog.join("results/notes.txt"), "{\"skipped\":true}");
    put(&prog.join("manual/L02.json"), "{\"done\":true}");
    put(&prog.join("session.json"), "{\"page\":\"lessons/01-a.html\"}");
    put(&fx.join("NOTEBOOK/annotations/lessons--01-a.json"), "[{\"q\":\"why \\\"this\\\"?\"}]\n");
    put(&fx.join("NOTEBOOK/annotations/bad.key.json"), "[]");

    let hub = hub_for(Some(fx.clone()), Some(prog.clone()));
    let get = |p: &str| serve::handle(&hub, None, "GET", p, None, b"");
    let post = |p: &str, b: &str| serve::handle(&hub, None, "POST", p, Some(crate::ORIGIN), b.as_bytes());
    let s = |b: &[u8]| String::from_utf8_lossy(b).into_owned();
    let mut t = T { pass: 0, fail: 0 };
    println!("  FRG Hub self-test (fixture in {})", tmp.display());

    // --- the course's /api/ ---
    let r = get("/api/progress");
    let want = "{\"results\":{\"engine-01\":{\"kind\":\"engine\",\"status\":\"pass\"}},\"manual\":{\"L02\":{\"done\":true}},\
                \"session\":{\"page\":\"lessons/01-a.html\"},\"checksNow\":{\"engine-01\":\"CHECKS01\"}}"
        .replace("CHECKS01", &crate::api::checks_hash(&fx, "engine", 1, ""));
    t.check("GET /api/progress gathers results, manual, session, checksNow", r.status == 200 && s(&r.body) == want, || s(&r.body));

    let r = get("/api/notes");
    let want = "{\"lessons--01-a\":\"[{\\\"q\\\":\\\"why \\\\\\\"this\\\\\\\"?\\\"}]\\n\"}";
    t.check("GET /api/notes: each file as a string, bad keys left out", s(&r.body) == want, || s(&r.body));

    let r = post("/api/mark/L03", "{\"done\":true,\"time\":\"x\"}");
    let f = prog.join("manual/L03.json");
    t.check("POST /api/mark writes the tick", r.status == 200 && std::fs::read_to_string(&f).ok().as_deref() == Some("{\"done\":true,\"time\":\"x\"}"), || format!("{} {}", r.status, s(&r.body)));
    let r = post("/api/mark/L03", "{\"done\":false}");
    t.check("POST /api/mark done:false removes it", r.status == 200 && !f.exists(), || format!("{}", r.status));
    t.check("POST /api/mark refuses a key with '.'", post("/api/mark/a.b", "{}").status == 400, String::new);
    t.check("POST /api/mark refuses ../", post("/api/mark/..%2Fx", "{}").status == 400, String::new);
    t.check("POST /api/mark refuses a body without '{'", post("/api/mark/L04", "true").status == 400, String::new);
    t.check("POST /api/mark refuses a 41-letter key", post(&format!("/api/mark/{}", "k".repeat(41)), "{}").status == 400, String::new);
    t.check("no .part file left in manual/", !prog.join("manual/L03.json.part").exists(), String::new);

    let big = format!("{{\"page\":\"{}\"}}", "x".repeat(4100));
    t.check("POST /api/session refuses more than 4096 bytes", post("/api/session", &big).status == 400, String::new);
    let r = post("/api/session", "{\"page\":\"lessons/02-b.html\"}");
    t.check("POST /api/session writes session.json", r.status == 200 && std::fs::read_to_string(prog.join("session.json")).unwrap_or_default() == "{\"page\":\"lessons/02-b.html\"}", || s(&r.body));

    let nf = fx.join("NOTEBOOK/annotations/lessons--02-b.json");
    let r = post("/api/notes/lessons--02-b", "  [{\"q\":1}]\r\n");
    t.check("POST /api/notes writes the trimmed array", r.status == 200 && std::fs::read_to_string(&nf).unwrap_or_default() == "[{\"q\":1}]", || s(&r.body));
    let r = post("/api/notes/lessons--02-b", " [ \n ] ");
    t.check("POST /api/notes [] deletes the file", r.status == 200 && !nf.exists(), || s(&r.body));
    t.check("POST /api/notes [] of a missing file is fine", post("/api/notes/lessons--99-z", "[]").status == 200, String::new);
    t.check("POST /api/notes refuses a key with '.'", post("/api/notes/a.b", "[1]").status == 400, String::new);
    t.check("POST /api/notes refuses a key with '\\'", post("/api/notes/a%5Cb", "[1]").status == 400, String::new);
    t.check("POST /api/notes refuses an object", post("/api/notes/k", "{}").status == 400, String::new);
    t.check("POST /api/notes refuses 4 MiB", post("/api/notes/k", &format!("[{}]", " ".repeat(4 << 20))).status == 400, String::new);

    let evil = |m: &str, p: &str| serve::handle(&hub, None, m, p, Some("https://example.com"), b"{}").status;
    t.check("POST from another origin is refused", evil("POST", "/api/session") == 400, String::new);
    t.check("GET /api/ from another origin is refused", evil("GET", "/api/progress") == 400, String::new);
    t.check("GET /hub/api/ from another origin is refused", evil("GET", "/hub/api/state") == 400, String::new);
    t.check("GET /api/progress with this app's origin answers", serve::handle(&hub, None, "GET", "/api/progress", Some(crate::ORIGIN), b"").status == 200, String::new);

    // --- static files, from the course given (read only) ---
    let real = hub_for(Some(course.clone()), Some(prog.clone()));
    let rg = |p: &str| serve::handle(&real, None, "GET", p, None, b"");
    let r = rg("/START-HERE.html");
    t.check("GET /START-HERE.html from the course", r.status == 200 && r.content_type.starts_with("text/html"), || format!("{}", r.status));
    let r = rg("/assets/course.js?v=1");
    t.check("GET with a query, .js type", r.status == 200 && r.content_type.starts_with("text/javascript"), || format!("{}", r.status));
    for bad in ["/../hub/src-tauri/Cargo.toml", "/%2e%2e/x", "//Windows/win.ini", "/%5CWindows%5Cwin.ini", "/C:/Windows/win.ini", "/C:Windows/win.ini", "/assets/..%5C..%5Cx"] {
        t.check(&format!("GET {bad} is refused"), rg(bad).status == 404, String::new);
    }
    t.check("GET a missing file is 404", rg("/no-such-file.html").status == 404, String::new);
    let r = rg("/");
    t.check("GET / goes to the shell", r.status == 302 && r.location.as_deref() == Some("/hub/shell.html"), String::new);
    t.check("GET /resume goes to the shell", rg("/resume").location.as_deref() == Some("/hub/shell.html"), String::new);
    let r = rg("/hub/shell.html");
    t.check("GET /hub/shell.html with frame-src 'self'", r.status == 200 && r.csp.is_some(), || format!("{}", r.status));
    t.check("GET /hub/../src-tauri/Cargo.toml is refused", rg("/hub/../src-tauri/Cargo.toml").status == 404, String::new);

    // --- the hub's API ---
    let hp = |p: &str, b: &str| serve::handle(&real, None, "POST", p, Some(crate::ORIGIN), b.as_bytes());
    t.check("open-url refuses http://", hp("/hub/api/open-url", "{\"url\":\"http://example.com\"}").status == 400, String::new);
    t.check("open-url refuses file://", hp("/hub/api/open-url", "{\"url\":\"file:///C:/Windows\"}").status == 400, String::new);
    for bad in ["C:\\Windows\\win.ini", "../x", "//server/share/x", "no-such-file.html"] {
        let r = hp("/hub/api/open", &serde_json::json!({ "path": bad, "line": 3 }).to_string());
        t.check(&format!("open refuses {bad} (400)"), r.status == 400, || format!("{} {}", r.status, s(&r.body)));
    }
    // Phase 5 fixes. A network path is refused at once (192.0.2.1 is a test address that never answers: a try would take ~20 s).
    for (route, body) in [
        ("open", r#"{"path":"\\\\192.0.2.1\\share\\x.cpp"}"#), ("open", r#"{"path":"\\\\?\\UNC\\192.0.2.1\\share\\x.cpp"}"#),
        ("course", r#"{"path":"\\\\192.0.2.1\\x","check":true}"#), ("course", r#"{"path":"//192.0.2.1/x","check":true}"#),
    ] {
        let t0 = std::time::Instant::now();
        let r = hp(&format!("/hub/api/{route}"), body);
        let ms = t0.elapsed().as_millis();
        t.check(&format!("{route} refuses {body} at once (400, no network)"), r.status == 400 && ms < 1000, || format!("{} in {ms} ms", r.status));
    }
    t.check("open-url refuses an address with a user name", hp("/hub/api/open-url", r#"{"url":"https://a@example.com/"}"#).status == 400, String::new);
    let r = hp("/hub/api/run", r#"{"kind":"shader","id":"2","file":"a\ninj.bat\n.frag"}"#);
    t.check("run refuses a shader file with a line feed (400)", r.status == 400, || s(&r.body));
    t.check("run refuses a shader file with '!' (400)", hp("/hub/api/run", r#"{"kind":"shader","id":"2","file":"a!PATH!.frag"}"#).status == 400, String::new);
    // a junction in the folder to a folder outside it: nothing behind it is served
    put(&tmp.join("outside/o.html"), "outside");
    let jn = runner::link_folder(&fx.join("jn"), &tmp.join("outside"));
    let r = get("/jn/o.html");
    t.check("GET through a junction that leads out of the folder is 404", jn && r.status == 404, || format!("junction made {jn}, {}", r.status));
    let _ = std::fs::remove_dir(fx.join("jn")); // the junction only
    for bad in ["/START-HERE.html.", "/START-HERE.html%20"] {
        t.check(&format!("GET {bad} is 404 (a name ending in '.' or space)"), get(bad).status == 404, String::new);
    }
    let r = get("/START-HERE.html");
    t.check("a course page gets connect-src 'self'; form-action 'self'", r.csp == Some("connect-src 'self'; form-action 'self'"), || format!("{:?}", r.csp));

    // --- the runner: the fixed table, one run at a time, Stop ends the whole tree ---
    for body in [r#"{"kind":"cmd","id":"1"}"#, r#"{"kind":"engine","id":"1&calc"}"#, r#"{"kind":"engine","id":"1","mode":"list"}"#] {
        let r = hp("/hub/api/run", body);
        t.check(&format!("run refuses {body} (400)"), r.status == 400, || format!("{} {}", r.status, s(&r.body)));
    }
    let ws = Workspace::new(course.clone());
    match runner::start(&ws, &(runner::script("frg/TestEngine") + " list"), serde_json::Value::Null, None) {
        Ok(id) => {
            let ended = runner::wait(id, Duration::from_secs(60));
            let v = runner::read(id, 0).unwrap_or_default();
            let text = v["text"].as_str().unwrap_or("");
            t.check("TestEngine list through the runner: exit 0", ended && v["exit"] == 0, || v.to_string());
            t.check("... output complete (both lines)", text.contains("Engine lessons:") && text.contains("Tests written so far:") && text.contains(" 01 "), || text.into());
            let from = runner::read(id, 5).unwrap_or_default();
            t.check("runs/<id>?from=5 gives the rest", from["text"].as_str() == text.get(5..), || from.to_string());
        }
        Err(e) => t.check("TestEngine list through the runner starts", false, || e),
    }
    match runner::start(&ws, LONG, serde_json::Value::Null, None) {
        Ok(id) => {
            std::thread::sleep(Duration::from_millis(800));
            let before = long_pids();
            let r = hp("/hub/api/run", r#"{"kind":"engine","id":"1"}"#);
            t.check("a second run while one runs: 409", r.status == 409, || format!("{} {}", r.status, s(&r.body)));
            let r = hp("/hub/api/stop", "{}");
            let ended = runner::wait(id, Duration::from_secs(10));
            let left: Vec<u32> = long_pids().into_iter().filter(|p| before.contains(p)).collect();
            t.check("Stop ends a long command and its child is gone", r.status == 200 && ended && !before.is_empty() && left.is_empty(),
                || format!("stop {} ended {ended} child before {before:?} left {left:?}", r.status));
            let v = runner::read(id, 0).unwrap_or_default();
            t.check("... the run says it was stopped", v["stopped"] == true && v["done"] == true, || v.to_string());
            t.check("Stop with nothing running: 409", hp("/hub/api/stop", "{}").status == 409, String::new);
        }
        Err(e) => t.check("a long command starts", false, || e),
    }
    t.check("runs/<unknown> is 404", rg("/hub/api/runs/999999?from=0").status == 404, String::new);

    // --- Phase 3: every kind's arguments, the run's picture, what a lesson can run ---
    for body in [
        r#"{"kind":"shader","id":"2","file":"..\\x.frag"}"#, r#"{"kind":"shader","id":"2","file":"a&calc.frag"}"#,
        r#"{"kind":"fixit","id":"09a|calc"}"#, r#"{"kind":"app","id":"56a","mode":"window & calc"}"#,
        r#"{"kind":"judge","id":"52 x"}"#, r#"{"kind":"clean","mode":"--dry-run"}"#, r#"{"kind":"review","id":"1"}"#,
    ] {
        let r = hp("/hub/api/run", body);
        t.check(&format!("run refuses {body} (400)"), r.status == 400, || format!("{} {}", r.status, s(&r.body)));
    }
    // the picture: copied when the run ends, only if this run wrote it (cwd here is the fixture, never the course)
    let fws = Workspace { course_root: fx.clone(), progress_dir: prog.clone() };
    let png = fx.join(".frg_check.png");
    let copy = if cfg!(windows) { "type START-HERE.html > .frg_check.png" } else { "cat START-HERE.html > .frg_check.png" };
    match runner::start(&fws, copy, serde_json::Value::Null, Some(png.clone())) {
        Ok(id) => {
            runner::wait(id, Duration::from_secs(20));
            let r = get(&format!("/hub/api/picture/{id}"));
            let want = std::fs::read(fx.join("START-HERE.html")).unwrap_or_default();
            t.check("picture/<run>: the file the run wrote, as image/png", r.status == 200 && r.content_type == "image/png" && r.body == want, || format!("{} {}", r.status, r.body.len()));
            let _ = std::fs::write(&png, b"changed after the run");
            t.check("... copied at the end: a later change does not show", get(&format!("/hub/api/picture/{id}")).body == want, String::new);
        }
        Err(e) => t.check("a picture run starts", false, || e),
    }
    // a bare script name (as shadertool.bat in the table) runs from the course folder even when the app was started
    // with NoDefaultCurrentDirectoryInExePath set
    let hello = fx.join(if cfg!(windows) { "hello.bat" } else { "hello.sh" });
    put(&hello, if cfg!(windows) { "@echo hello from the course folder\r\n" } else { "#!/bin/sh\necho hello from the course folder\n" });
    #[cfg(unix)]
    let _ = std::fs::set_permissions(&hello, std::os::unix::fs::PermissionsExt::from_mode(0o755));
    std::env::set_var("NoDefaultCurrentDirectoryInExePath", "1");
    match runner::start(&fws, &runner::script("hello"), serde_json::Value::Null, None) {
        Ok(id) => {
            runner::wait(id, Duration::from_secs(20));
            let v = runner::read(id, 0).unwrap_or_default();
            t.check("a bare script name runs from the course folder (NoDefaultCurrentDirectoryInExePath=1 set)", v["exit"] == 0 && v["text"].as_str().unwrap_or("").contains("hello from the course folder"), || v.to_string());
        }
        Err(e) => t.check("a bare script name starts", false, || e),
    }
    let old = std::time::SystemTime::now() - Duration::from_secs(3600);
    let _ = std::fs::File::options().write(true).open(&png).and_then(|f| f.set_modified(old));
    match runner::start(&fws, "echo nothing drawn", serde_json::Value::Null, Some(png.clone())) {
        Ok(id) => {
            runner::wait(id, Duration::from_secs(20));
            let r = get(&format!("/hub/api/picture/{id}"));
            t.check("an older picture is not this run's: 404 \"made no picture\"", r.status == 404 && s(&r.body).contains("made no picture"), || format!("{} {}", r.status, s(&r.body)));
        }
        Err(e) => t.check("a run without a picture starts", false, || e),
    }
    t.check("picture/<unknown> is 404", rg("/hub/api/picture/999999").status == 404, String::new);
    let lj = |n: &str| serde_json::from_slice::<serde_json::Value>(&rg(&format!("/hub/api/lesson/{n}")).body).unwrap_or_default();
    let l11 = lj("11");
    let files = l11["engine"]["files"].as_array().cloned().unwrap_or_default();
    t.check("lesson/11: its tests and header, not Lesson 110's", files.iter().any(|f| f == "frg/tests/Test11Allocator.cpp")
        && files.iter().any(|f| f == "frg/include/GpuMemory/MemoryAllocator.hpp") && !files.iter().any(|f| f.as_str().unwrap_or("").contains("Test110")), || l11.to_string());
    let l02 = lj("02");
    t.check("lesson/02: a shader lesson (shader-specs/lesson02.spec), no engine tests", l02["shader"]["spec"] == "shader-specs/lesson02.spec" && l02["engine"].is_null(), || l02.to_string());
    let l56 = lj("56");
    t.check("lesson/56: apps 56a and 56b", l56["apps"][0]["id"] == "56a" && l56["apps"][1]["id"] == "56b", || l56.to_string());
    let l52 = lj("52");
    t.check("lesson/52: a testing lesson (MyTests.cpp)", l52["testing"]["files"][0].as_str().is_some_and(|f| f.starts_with("testing/52-") && f.ends_with("/MyTests.cpp")), || l52.to_string());
    for bad in ["0", "x", "1234", "..%2F1", "1%26calc"] {
        t.check(&format!("lesson/{bad} is refused (400)"), rg(&format!("/hub/api/lesson/{bad}")).status == 400, String::new);
    }
    let r = hp("/hub/api/course", &serde_json::json!({ "path": tmp.join("progress"), "check": true }).to_string());
    t.check("a folder without START-HERE.html is refused", r.status == 400, || s(&r.body));
    let r = hp("/hub/api/course", &serde_json::json!({ "path": fx, "check": true }).to_string());
    t.check("a folder with START-HERE.html is accepted (check only)", r.status == 200, || s(&r.body));
    let r = hp("/hub/api/course", &serde_json::json!({ "path": fx }).to_string());
    t.check("--course: setting the folder saves nothing (409)", r.status == 409, || s(&r.body));

    // --- Phase 4: the GPU line of the table, the setup check and the shader choice, kept beside the settings file. Only in a
    // debug build: a release build ignores FRG_HUB_SETTINGS and would write into the real %APPDATA% folder.
    if cfg!(debug_assertions) {
        std::env::set_var("FRG_HUB_SETTINGS", tmp.join("settings.json"));
        for body in [r#"{"kind":"gpu","mode":"x"}"#, r#"{"kind":"gpu","id":"1"}"#, r#"{"kind":"gpu","file":"yours.frag"}"#] {
            let r = hp("/hub/api/run", body);
            t.check(&format!("run refuses {body} (400)"), r.status == 400, || format!("{} {}", r.status, s(&r.body)));
        }
        let sj = || serde_json::from_slice::<serde_json::Value>(&rg("/hub/api/setup").body).unwrap_or_default();
        let v = sj();
        t.check("setup before any check: checked null, 5 rows, the script's 4 unknown", v["checked"].is_null() && v["rows"].as_array().map(Vec::len) == Some(5)
            && (0..4).all(|i| v["rows"][i]["state"] == "unknown"), || v.to_string());
        match runner::start(&ws, &runner::script("frg/CheckSetup"), serde_json::json!({ "kind": "setup" }), None) {
            Ok(id) => {
                runner::wait(id, Duration::from_secs(120));
                let v = sj();
                t.check("a setup run is saved: checked now, current, every row read (none unknown)", v["checked"].is_u64() && v["current"] == true
                    && v["rows"].as_array().is_some_and(|r| r.iter().all(|x| x["state"] != "unknown")), || v.to_string());
                t.check("... setup.json is beside the settings file", tmp.join("setup.json").is_file(), String::new);
            }
            Err(e) => t.check("a setup run starts", false, || e),
        }
        let _ = crate::settings::remember_shader(2, "shaders/mine.frag");
        let st = serde_json::from_slice::<serde_json::Value>(&rg("/hub/api/state").body).unwrap_or_default();
        t.check("a chosen shader file is saved at once and GET state gives it back", st["shaders"]["02"] == "shaders/mine.frag", || st.to_string());
        t.check("browse-shader refuses a bad lesson (400) before any picker opens", hp("/hub/api/browse-shader", r#"{"lesson":"1&x"}"#).status == 400, String::new);
        // a damaged shader-files.json is moved aside, never lost
        let sf = tmp.join("shader-files.json");
        let _ = std::fs::write(&sf, "{\"02\": \"shaders/mi");
        let saved = crate::settings::remember_shader(3, "shaders/b.frag");
        let aside: Vec<PathBuf> = std::fs::read_dir(&tmp).map(|d| d.flatten().map(|e| e.path())
            .filter(|p| p.file_name().is_some_and(|n| n.to_string_lossy().starts_with("shader-files.json.bad-"))).collect()).unwrap_or_default();
        t.check("a damaged shader-files.json is moved to shader-files.json.bad-<time>, then written new", saved.is_ok() && aside.len() == 1
            && std::fs::read_to_string(&aside[0]).unwrap_or_default() == "{\"02\": \"shaders/mi"
            && crate::settings::shader_files().get("03").is_some_and(|v| v == "shaders/b.frag"), || format!("{saved:?} {aside:?}"));
        // the course folder: on the first launch any course folder; once one is set, only the one just chosen in the picker
        let other = tmp.join("other");
        put(&other.join("START-HERE.html"), "x");
        let first = Hub { workspace: Mutex::new(None), from_command_line: false, ui_dir: crate::ui_dir() };
        let set = Hub { workspace: Mutex::new(Some(Workspace::new(fx.clone()))), from_command_line: false, ui_dir: crate::ui_dir() };
        let save_course = |h: &Hub, p: &Path| serve::handle(h, None, "POST", "/hub/api/course", Some(crate::ORIGIN), serde_json::json!({ "path": p }).to_string().as_bytes()).status;
        *crate::api::BROWSED.lock().unwrap() = None;
        t.check("first launch: a page may save a course folder (200)", save_course(&first, &fx) == 200 && crate::settings::load().course.as_deref() == Some(fx.as_path()), String::new);
        t.check("a folder is set: a page alone cannot change it (403), nothing saved", save_course(&set, &other) == 403 && crate::settings::load().course.as_deref() == Some(fx.as_path()), String::new);
        *crate::api::BROWSED.lock().unwrap() = Some(other.clone());
        t.check("... the folder just chosen in the picker is saved (200)", save_course(&set, &other) == 200 && crate::settings::load().course.as_deref() == Some(other.as_path()), String::new);
        *crate::api::BROWSED.lock().unwrap() = None;
        std::env::remove_var("FRG_HUB_SETTINGS");
    }

    // --- before a course folder is set, only /hub/ answers ---
    let none = hub_for(None, None);
    t.check("no course: /api/progress is 404", serve::handle(&none, None, "GET", "/api/progress", None, b"").status == 404, String::new);
    t.check("no course: /hub/welcome.html answers", serve::handle(&none, None, "GET", "/hub/welcome.html", None, b"").status == 200, String::new);

    println!("\n  {} passed, {} failed", t.pass, t.fail);
    let _ = std::fs::remove_dir_all(&tmp); // the test's own scratch folder
    if t.fail == 0 { 0 } else { 1 }
}
