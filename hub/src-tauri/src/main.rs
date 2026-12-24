// FRG Hub: one window that shows the course pages and talks to them through the frg:// protocol (no network port).
#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

mod api;
mod export;
mod lesson;
mod open;
mod projects;
mod runner;
#[cfg(debug_assertions)]
mod selftest;
mod serve;
mod settings;
mod setup;

use std::path::PathBuf;
use std::sync::{Arc, Mutex};

use tauri::webview::NewWindowResponse;
use tauri::{Manager, WebviewUrl, WebviewWindowBuilder};

/// Where the learner's files are. This struct is the only place that knows it: profiles, later, change it and
/// nothing else.
#[derive(Clone, Debug)]
pub struct Workspace {
    pub course_root: PathBuf,
    pub progress_dir: PathBuf,
}

impl Workspace {
    /// The progress folder follows Progress.hpp: FRG_PROGRESS_DIR if set, else <course>/progress.
    pub fn new(course_root: PathBuf) -> Workspace {
        let progress_dir = match std::env::var_os("FRG_PROGRESS_DIR") {
            Some(d) if !d.is_empty() => PathBuf::from(d),
            _ => course_root.join("progress"),
        };
        Workspace { course_root, progress_dir }
    }
    pub fn notes_dir(&self) -> PathBuf {
        self.course_root.join("NOTEBOOK").join("annotations")
    }
}

/// What every request handler shares.
pub struct Hub {
    pub workspace: Mutex<Option<Workspace>>,
    /// Started with --course: that folder is used and nothing is saved.
    pub from_command_line: bool,
    /// The hub's own pages (hub/ui) on disk: debug builds only (serve.rs, hub_file).
    pub ui_dir: PathBuf,
}

/// The address the web view gives this app's pages: WebView2 shows a custom scheme as http://<scheme>.localhost, WebKitGTK
/// as <scheme>://localhost.
pub const ORIGIN: &str = if cfg!(windows) { "http://frg.localhost" } else { "frg://localhost" };

/// hub/ui on disk, read by a debug build (UI work needs no rebuild). A release build serves the copy built into the
/// program (tauri.conf.json's frontendDist) and reads no folder.
fn ui_dir() -> PathBuf {
    if cfg!(debug_assertions) {
        PathBuf::from(concat!(env!("CARGO_MANIFEST_DIR"), "/../ui"))
    } else {
        PathBuf::new()
    }
}

/// The window shows the app's own address only (ORIGIN, no port): a link to another site never loads
/// inside it.
fn app_address(url: &tauri::Url) -> bool {
    let (scheme, host) = ORIGIN.split_once("://").unwrap_or_default();
    (url.scheme() == scheme && url.host_str() == Some(host) && url.port().is_none()) || url.as_str() == "about:blank"
}

fn arg_after(args: &[String], name: &str) -> Option<String> {
    args.iter().position(|a| a == name).and_then(|i| args.get(i + 1).cloned())
}

/// The course folder given with --course, checked, as an absolute path.
fn course_from_args(args: &[String]) -> Result<Option<PathBuf>, String> {
    let Some(c) = arg_after(args, "--course") else { return Ok(None) };
    let p = std::path::absolute(&c).map_err(|e| format!("{c}: {e}"))?;
    if !settings::is_course(&p) {
        return Err(format!("{}: there is no START-HERE.html in this folder", p.display()));
    }
    Ok(Some(p))
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    let _ = *setup::STARTED; // the start time, read now: a setup check from before it may be out of date
    #[cfg(debug_assertions)]
    if args.iter().any(|a| a == "--selftest") {
        std::process::exit(selftest::run(arg_after(&args, "--selftest")));
    }
    let course = match course_from_args(&args) {
        Ok(c) => c,
        Err(e) => {
            eprintln!("  {e}");
            std::process::exit(2);
        }
    };
    #[cfg(debug_assertions)]
    if args.iter().any(|a| a == "--api") {
        std::process::exit(api_cli(&args, course));
    }

    let from_command_line = course.is_some();
    let course = course.or_else(|| settings::load().course.filter(|c| settings::is_course(c)));
    if let Some(c) = &course {
        open::make_copies(c);
    }
    let start = if course.is_some() { "/hub/shell.html" } else { "/hub/welcome.html" };
    let hub = Arc::new(Hub {
        workspace: Mutex::new(course.map(Workspace::new)),
        from_command_line,
        ui_dir: ui_dir(),
    });

    let handler_hub = hub.clone();
    let mut builder = tauri::Builder::default();
    // One FRG Hub at a time (two would run checks in the same build folders): a second start shows the first window
    // and ends. Not for the tests' own app (FRG_HUB_SETTINGS, debug build), which may run while yours is open.
    if settings::test_file().is_none() {
        builder = builder.plugin(tauri_plugin_single_instance::init(|app, _, _| {
            if let Some(w) = app.get_webview_window("main") {
                let _ = w.unminimize();
                let _ = w.set_focus();
            }
        }));
    }
    let app = builder
        .plugin(tauri_plugin_dialog::init())
        .register_asynchronous_uri_scheme_protocol("frg", move |ctx, request, responder| {
            let hub = handler_hub.clone();
            let app = ctx.app_handle().clone();
            // File reads and the folder dialog block: never on the window's thread.
            std::thread::spawn(move || responder.respond(serve::respond(&hub, Some(&app), request)));
        })
        .setup(move |app| {
            let url: tauri::Url = format!("{ORIGIN}{start}").parse()?;
            WebviewWindowBuilder::new(app, "main", WebviewUrl::External(url))
                .title("FRG Hub")
                .inner_size(1280.0, 820.0)
                .min_inner_size(900.0, 600.0)
                .on_navigation(app_address)
                // A page's window.open opens nothing: links to other sites go through the shell's click handler.
                .on_new_window(|_, _| NewWindowResponse::Deny)
                .build()?;
            Ok(())
        })
        .build(tauri::generate_context!())
        .expect("FRG Hub could not start");
    app.run(|_, e| {
        if let tauri::RunEvent::Exit = e {
            let _ = runner::stop(); // a check still running ends with the app (its whole process tree)
        }
    });
}

#[cfg(test)]
mod tests {
    /// http://frg.localhost counts as a local origin to Tauri: a Tauri command or a capability file would be open to every
    /// course page. New features are /hub/api/ routes (hub/README.md, "What it never does").
    #[test]
    fn no_page_can_call_the_rust_code_directly() {
        let root = std::path::Path::new(env!("CARGO_MANIFEST_DIR"));
        assert!(!root.join("capabilities").exists(), "a capabilities folder");
        let caps = std::fs::read_to_string(root.join("gen/schemas/capabilities.json")).unwrap_or_else(|_| "{}".into());
        assert_eq!(caps.trim(), "{}", "gen/schemas/capabilities.json");
        let (handler, command) = (["invoke", "_handler"].concat(), ["tauri::", "command"].concat());
        for f in std::fs::read_dir(root.join("src")).unwrap().flatten() {
            let t = std::fs::read_to_string(f.path()).unwrap_or_default();
            assert!(!t.contains(&handler) && !t.contains(&command), "{} adds a Tauri command", f.path().display());
        }
    }

    #[test]
    fn the_window_shows_the_app_address_only() {
        let ok = |u: &str| super::app_address(&u.parse().unwrap());
        assert!(ok(&format!("{}/hub/shell.html#/lessons/01.html", super::ORIGIN)));
        assert!(cfg!(unix) || ok("http://FRG.localhost:80/x"));
        assert!(ok("about:blank"));
        for bad in [
            "http://frg.localhost:9/x", "https://frg.localhost/x", "http://frg.localhost.evil.example/", "https://example.com/",
            "http://127.0.0.1:9/", "data:text/html,x", "javascript:1", "file:///C:/Windows/win.ini", if cfg!(windows) { "frg://localhost/x" } else { "http://frg.localhost/x" },
            "frg://localhost:9/x", "frg://localhost.evil.example/x",
        ] {
            assert!(!ok(bad), "{bad}");
        }
    }
}

/// For the comparison with frgcourse.exe (tests only, debug builds only): one request through the same route
/// functions, no window.
///   frg-hub --course <folder> --api <METHOD> <path> [--origin <origin>]   (the body is read from stdin for POST)
/// Prints {"status":..,"type":..,"location":..,"body":"<hex>"}.
#[cfg(debug_assertions)]
fn api_cli(args: &[String], course: Option<PathBuf>) -> i32 {
    use std::io::Read;
    let i = args.iter().position(|a| a == "--api").unwrap_or(0);
    let (Some(method), Some(path)) = (args.get(i + 1), args.get(i + 2)) else {
        eprintln!("  usage: frg-hub --course <folder> --api <METHOD> <path> [--origin <origin>]");
        return 2;
    };
    let mut body = Vec::new();
    if method == "POST" {
        let _ = std::io::stdin().read_to_end(&mut body);
    }
    let hub = Hub { workspace: Mutex::new(course.map(Workspace::new)), from_command_line: true, ui_dir: ui_dir() };
    let origin = arg_after(args, "--origin");
    let r = serve::handle(&hub, None, method, path, origin.as_deref(), &body);
    let hex: String = r.body.iter().map(|b| format!("{b:02x}")).collect();
    println!(
        "{}",
        serde_json::json!({ "status": r.status, "type": r.content_type, "location": r.location, "body": hex })
    );
    0
}
