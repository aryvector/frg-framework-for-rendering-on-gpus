// The frg:// protocol handler: every request of the window comes here (pages load as http://frg.localhost/...).
// Routes, in this order: the course's /api/, the hub's /hub/api/, the hub's own files /hub/<file>, / and /resume,
// then a file from the course folder. A port of frgcourse.cpp's Handle(), with the same rules.

use std::path::{Path, PathBuf};

use crate::{api, Hub, ORIGIN};

pub struct Resp {
    pub status: u16,
    pub content_type: String,
    pub body: Vec<u8>,
    pub location: Option<String>,
    pub csp: Option<&'static str>,
}

impl Resp {
    pub fn new(status: u16, content_type: &str, body: impl Into<Vec<u8>>) -> Resp {
        Resp { status, content_type: content_type.into(), body: body.into(), location: None, csp: None }
    }
    pub fn text(status: u16, body: &str) -> Resp {
        Resp::new(status, "text/plain", body)
    }
    pub fn json(status: u16, v: serde_json::Value) -> Resp {
        Resp::new(status, "application/json", v.to_string())
    }
    fn redirect(to: &str) -> Resp {
        Resp { location: Some(to.into()), ..Resp::text(302, "") }
    }
}

/// %XX decoded to bytes, as frgcourse.cpp's UrlDecode ('+' stays '+').
pub fn url_decode(s: &str) -> String {
    let b = s.as_bytes();
    let mut o = Vec::with_capacity(b.len());
    let mut i = 0;
    while i < b.len() {
        if b[i] == b'%' && i + 2 < b.len() && b[i + 1].is_ascii_hexdigit() && b[i + 2].is_ascii_hexdigit() {
            o.push(u8::from_str_radix(&s[i + 1..i + 3], 16).unwrap_or(b'?'));
            i += 3;
        } else {
            o.push(b[i]);
            i += 1;
        }
    }
    String::from_utf8_lossy(&o).into_owned()
}

/// A request path made safe to join to a folder, or None. Refuses "..", absolute paths, drive letters (any ':'),
/// a leading '/' or '\' (a path like //server/share or \Windows) and NUL. frgcourse.cpp's guard lets "//Windows/x"
/// through on Windows (a root directory without a drive is not "absolute"): this one does not. A name that ends in '.'
/// or a space is refused too: Windows drops those, so "a.html." would be another name for a.html.
pub fn safe_rel(rel: &str) -> Option<PathBuf> {
    if rel.starts_with(['/', '\\']) || rel.contains([':', '\0']) {
        return None;
    }
    let mut out = PathBuf::new();
    for seg in rel.split(['/', '\\']) {
        match seg {
            "" | "." => continue,
            ".." => return None,
            s if s.ends_with(['.', ' ']) => return None,
            s => out.push(s),
        }
    }
    Some(out)
}

/// frgcourse.cpp's MIME table, and woff2 (the course's and the hub's fonts): every answer says nosniff, so a font
/// needs its own type. Also the text files the lessons link to (below).
fn mime(p: &Path) -> &'static str {
    match p.extension().and_then(|e| e.to_str()).unwrap_or("") {
        "html" => "text/html; charset=utf-8",
        "js" => "text/javascript; charset=utf-8",
        "css" => "text/css; charset=utf-8",
        "json" => "application/json; charset=utf-8",
        "svg" => "image/svg+xml",
        "png" => "image/png",
        "jpg" => "image/jpeg",
        "woff2" => "font/woff2",
        "md" | "txt" | "spec" => "text/plain; charset=utf-8",
        // the text files the lesson pages link to (run outputs, scripts, sources): shown in the frame, not saved to
        // Downloads as WebView2 does with octet-stream; nosniff keeps them plain text
        "out" | "sh" | "py" | "cpp" | "c" | "comp" | "log" => "text/plain; charset=utf-8",
        _ => "application/octet-stream",
    }
}

/// Every page the app serves (course pages included) may fetch and send forms to this app only: a script in a page
/// cannot send what it reads to another site. Inline scripts, fonts and pictures are not limited.
const PAGE_CSP: &str = "connect-src 'self'; form-action 'self'";
/// The shell: also, its frame shows the app's own pages only.
const SHELL_CSP: &str = "frame-src 'self'; connect-src 'self'; form-action 'self'";

/// A file under root, never outside it; a folder gives its index.html.
fn static_file(root: &Path, rel: &str) -> Resp {
    let Some(rel) = safe_rel(rel) else { return Resp::text(404, "not found") };
    let mut file = root.join(rel);
    if file.is_dir() {
        file.push("index.html");
    }
    // Compared as real paths, after links: a junction or link inside the folder must not lead out of it.
    let inside = |f: &PathBuf| f.is_file() && root.canonicalize().is_ok_and(|r| f.starts_with(r));
    let Some(real) = file.canonicalize().ok().filter(inside) else { return Resp::text(404, "not found") };
    // Over 64 MiB: refused before reading (no page links such a file; cut, it would be served damaged).
    if std::fs::metadata(&real).map_or(true, |m| m.len() > 64 << 20) {
        return Resp::text(413, "this file is larger than 64 MB, so FRG Hub does not show it");
    }
    let mut r = Resp::new(200, mime(&real), std::fs::read(&real).unwrap_or_default());
    if r.content_type.starts_with("text/html") {
        r.csp = Some(PAGE_CSP);
    }
    r
}

/// The hub's own files: from hub/ui on disk in a debug build; in a release build, from the copy built into the program
/// (tauri.conf.json's frontendDist), so the installed app needs no folder of pages.
fn hub_file(hub: &Hub, app: Option<&tauri::AppHandle>, rel: &str) -> Resp {
    if cfg!(debug_assertions) {
        return static_file(&hub.ui_dir, rel);
    }
    // A name without an extension is refused: Tauri's lookup would also try "<name>.html" and "<name>/index.html".
    let Some((app, p)) = app.zip(safe_rel(rel)).filter(|(_, p)| p.extension().is_some()) else {
        return Resp::text(404, "not found");
    };
    let Some(asset) = app.asset_resolver().get(p.to_string_lossy().replace('\\', "/")) else {
        return Resp::text(404, "not found");
    };
    let mut r = Resp::new(200, mime(&p), asset.bytes);
    if r.content_type.starts_with("text/html") {
        r.csp = Some(PAGE_CSP);
    }
    r
}

/// Requests that write, and every API request, must come from the app's own pages: Origin is this app's, or none.
fn from_app(origin: Option<&str>) -> bool {
    origin.is_none_or(|o| o == ORIGIN)
}

/// One request: method, path as sent (still %-encoded, query allowed), Origin header, body.
pub fn handle(hub: &Hub, app: Option<&tauri::AppHandle>, method: &str, target: &str, origin: Option<&str>, body: &[u8]) -> Resp {
    let (raw, query) = target.split_once('?').unwrap_or((target, ""));
    let path = url_decode(raw);
    let post = method == "POST";
    if (post || path.starts_with("/api/") || path.starts_with("/hub/api/")) && !from_app(origin) {
        return Resp::text(400, "not from the course's own pages");
    }
    if let Some(rest) = path.strip_prefix("/hub/api/") {
        return api::hub_api(hub, app, method, rest, query, body);
    }
    if let Some(rel) = path.strip_prefix("/hub/") {
        let mut r = hub_file(hub, app, rel);
        if rel == "shell.html" && r.status == 200 {
            r.csp = Some(SHELL_CSP);
        }
        return r;
    }
    if path == "/" || path == "/resume" {
        return Resp::redirect("/hub/shell.html");
    }
    // Until a course folder is set, only /hub/ answers.
    let Some(ws) = hub.workspace.lock().unwrap().clone() else { return Resp::text(404, "no course folder is set") };

    if path == "/api/progress" {
        return Resp::new(200, "application/json; charset=utf-8", api::progress_json(&ws.progress_dir, &ws.course_root));
    }
    if post {
        if let Some(key) = path.strip_prefix("/api/mark/") {
            return api::mark(&ws.progress_dir, key, body);
        }
        if path == "/api/session" {
            return api::session(&ws.progress_dir, body);
        }
        if let Some(key) = path.strip_prefix("/api/notes/") {
            return api::save_notes(&ws.notes_dir(), key, body);
        }
    }
    if method == "GET" && path == "/api/notes" {
        return Resp::new(200, "application/json; charset=utf-8", api::notes_json(&ws.notes_dir()));
    }
    static_file(&ws.course_root, &path[1.min(path.len())..])
}

/// The protocol's answer to one WebView2 request.
pub fn respond(hub: &Hub, app: Option<&tauri::AppHandle>, req: tauri::http::Request<Vec<u8>>) -> tauri::http::Response<Vec<u8>> {
    let target = req.uri().path_and_query().map(|p| p.as_str()).unwrap_or("/");
    let origin = req.headers().get("origin").and_then(|v| v.to_str().ok());
    let r = handle(hub, app, req.method().as_str(), target, origin, req.body());
    let mut b = tauri::http::Response::builder()
        .status(r.status)
        .header("Content-Type", r.content_type)
        .header("X-Content-Type-Options", "nosniff")
        .header("Cache-Control", "no-store");
    if let Some(l) = r.location {
        b = b.header("Location", l);
    }
    if let Some(c) = r.csp {
        b = b.header("Content-Security-Policy", c);
    }
    b.body(r.body).unwrap_or_default()
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn path_guard_refuses_leaving_the_folder() {
        for bad in [
            "..", "../x", "a/../../x", "a/..", "a\\..\\x", "..\\x", "/x", "//server/share", "\\Windows\\win.ini",
            "\\\\server\\share", "C:/Windows/win.ini", "C:x", "c:\\x", "a/b:c", "a\0b",
        ] {
            assert!(safe_rel(bad).is_none(), "{bad:?} should be refused");
        }
    }

    #[test]
    fn path_guard_keeps_normal_paths() {
        assert_eq!(safe_rel("lessons/01-a.html"), Some(PathBuf::from("lessons").join("01-a.html")));
        assert_eq!(safe_rel("a/./b"), Some(PathBuf::from("a").join("b")));
        assert_eq!(safe_rel(""), Some(PathBuf::new()));
        assert_eq!(safe_rel("a..b/c"), Some(PathBuf::from("a..b").join("c")));
    }

    #[test]
    fn url_decode_is_frgcourse_rule() {
        assert_eq!(url_decode("/a%20b+c"), "/a b+c");
        assert_eq!(url_decode("/%5C..%5Cx"), "/\\..\\x");
        assert_eq!(url_decode("/bad%zz%4"), "/bad%zz%4");
    }

    #[test]
    fn encoded_traversal_is_refused() {
        let p = url_decode("/%2e%2e/x");
        assert!(safe_rel(&p[1..]).is_none());
    }

    #[test]
    fn a_name_ending_in_a_dot_or_a_space_is_refused() {
        for bad in ["START-HERE.html.", "START-HERE.html ", "a./b.html", "a /b.html", "...", "x/... /y"] {
            assert!(safe_rel(bad).is_none(), "{bad:?} should be refused");
        }
        assert!(safe_rel(".hidden/a.html").is_some());
    }

    /// A junction inside the folder that points outside it: nothing behind it is served.
    #[test]
    fn a_link_out_of_the_folder_is_not_followed() {
        let tmp = std::env::temp_dir().join(format!("frg-hub-link-test-{}", std::process::id()));
        let (root, outside) = (tmp.join("root"), tmp.join("outside"));
        std::fs::create_dir_all(root.join("in")).unwrap();
        std::fs::create_dir_all(&outside).unwrap();
        std::fs::write(root.join("in").join("a.html"), "inside").unwrap();
        std::fs::write(outside.join("o.html"), "outside").unwrap();
        let made = std::process::Command::new("cmd").args(["/d", "/c", "mklink", "/J"]).arg(root.join("jn")).arg(&outside)
            .stdout(std::process::Stdio::null()).status().unwrap();
        assert!(made.success() && root.join("jn").join("o.html").is_file(), "the junction was not made");
        assert_eq!(static_file(&root, "jn/o.html").status, 404);
        assert_eq!(static_file(&root, "jn/").status, 404);
        let r = static_file(&root, "in/a.html");
        assert_eq!((r.status, r.body.as_slice(), r.csp), (200, b"inside".as_slice(), Some(PAGE_CSP)));
        let _ = std::fs::remove_dir(root.join("jn")); // the junction only, not what it points to
        let _ = std::fs::remove_dir_all(&tmp); // the test's own scratch folder
    }

    /// The headers of real answers: nosniff on each, the page policy on HTML, the shell's own policy on the shell.
    #[test]
    fn every_answer_says_nosniff_and_html_gets_a_policy() {
        let hub = Hub { workspace: std::sync::Mutex::new(None), from_command_line: true, ui_dir: crate::ui_dir() };
        let get = |p: &str| respond(&hub, None, tauri::http::Request::builder().uri(format!("http://frg.localhost{p}")).body(Vec::new()).unwrap());
        for (p, csp) in [("/hub/shell.html", Some(SHELL_CSP)), ("/hub/home.html", Some(PAGE_CSP)), ("/hub/hub.js", None),
            ("/hub/fonts/jetbrains-mono-latin-400-normal.woff2", None), ("/hub/nope", None), ("/api/progress", None)] {
            let r = get(p);
            assert_eq!(r.headers().get("x-content-type-options").map(|v| v.to_str().unwrap()), Some("nosniff"), "{p}");
            assert_eq!(r.headers().get("content-security-policy").map(|v| v.to_str().unwrap()), csp, "{p}");
        }
        assert_eq!(get("/hub/fonts/jetbrains-mono-latin-400-normal.woff2").headers()["content-type"], "font/woff2");
    }

    #[test]
    fn origin_rule() {
        assert!(from_app(None));
        assert!(from_app(Some("http://frg.localhost")));
        assert!(!from_app(Some("http://frg.localhost.evil.example")));
        assert!(!from_app(Some("null")));
        assert!(!from_app(Some("https://example.com")));
    }
}
