// Your own projects: course/Projects/<name>/ holds Source/ (main.cpp, the app's .hpp/.cpp, shaders), project.json
// (name, created, status, the to-do list) and NOTES.md. Made from a template or from one of your app lessons' apps, built
// and run by RunProject (the runner's "project" row). Every route here takes a name only after valid_name, and
// copies only files whose real path is inside the course folder.

use std::path::{Path, PathBuf};

use serde_json::{json, Value};

use crate::api::{write_beside_then_rename, WRITE};

/// The templates in course/tools/project-templates/<key>/Source, with what the page calls them.
pub const TEMPLATES: &[(&str, &str)] = &[("window", "Empty window app"), ("picture", "Offscreen picture app")];
pub const STATUSES: &[&str] = &["idea", "building", "done"];
const MAX_TODOS: usize = 200;
const MAX_TODO_TEXT: usize = 300;
const MAX_NOTES: usize = 1 << 20;

/// A project's name: a letter, then letters, digits, '_' and '-', 40 at most, and not a name Windows keeps for a device
/// (CON, NUL, COM1, ...). It goes into a folder name and onto cmd's command line, so nothing else may pass.
pub fn valid_name(n: &str) -> bool {
    let ok = (1..=40).contains(&n.len())
        && n.as_bytes()[0].is_ascii_alphabetic()
        && n.bytes().all(|c| c.is_ascii_alphanumeric() || c == b'_' || c == b'-');
    let up = n.to_ascii_uppercase();
    let device = matches!(up.as_str(), "CON" | "PRN" | "AUX" | "NUL")
        || ((up.starts_with("COM") || up.starts_with("LPT")) && up.len() == 4 && up.as_bytes()[3].is_ascii_digit());
    ok && !device
}

pub fn folder(course: &Path) -> PathBuf {
    course.join("Projects")
}

/// Copies the folder `from` (inside the course) into `to`: files and folders only, never a link or junction, and only
/// files whose real path is inside the course folder. Returns how many files it copied.
pub fn copy_inside(course: &Path, from: &Path, to: &Path) -> Result<usize, String> {
    let root = course.canonicalize().map_err(|_| "The course folder is not found.".to_string())?;
    let mut n = 0;
    copy_dir(&root, from, to, &mut n)?;
    Ok(n)
}

fn copy_dir(root: &Path, from: &Path, to: &Path, n: &mut usize) -> Result<(), String> {
    std::fs::create_dir_all(to).map_err(|e| format!("could not make {}: {e}", to.display()))?;
    let rd = std::fs::read_dir(from).map_err(|e| format!("could not read {}: {e}", from.display()))?;
    for e in rd.flatten() {
        let Ok(t) = e.file_type() else { continue };
        if t.is_symlink() {
            continue; // a link or a junction (both are, to Rust on Windows): it may lead out of the course
        }
        let (src, dst) = (e.path(), to.join(e.file_name()));
        if !src.canonicalize().is_ok_and(|r| r.starts_with(root)) {
            continue;
        }
        if t.is_dir() {
            copy_dir(root, &src, &dst, n)?;
        } else if t.is_file() {
            std::fs::copy(&src, &dst).map_err(|e| format!("could not copy {}: {e}", src.display()))?;
            *n += 1;
        }
    }
    Ok(())
}

/// The files of a folder, as paths relative to the course with '/', sorted; folders first-level only (Source/Shaders/x).
fn files_under(course: &Path, dir: &Path) -> Vec<String> {
    let mut out = Vec::new();
    let mut stack = vec![dir.to_path_buf()];
    while let Some(d) = stack.pop() {
        for e in std::fs::read_dir(&d).into_iter().flatten().flatten() {
            let Ok(t) = e.file_type() else { continue };
            if t.is_dir() && !t.is_symlink() {
                stack.push(e.path());
            } else if t.is_file() {
                if let Ok(rel) = e.path().strip_prefix(course) {
                    out.push(rel.to_string_lossy().replace('\\', "/"));
                }
            }
        }
    }
    out.sort();
    out
}

fn has_cpp(dir: &Path) -> bool {
    std::fs::read_dir(dir).into_iter().flatten().flatten().any(|e| e.path().extension().is_some_and(|x| x == "cpp"))
}

/// project.json, or a stand-in for a project folder without one (made by hand).
fn read_state(dir: &Path, name: &str) -> Value {
    let v: Value = std::fs::read(dir.join("project.json")).ok().and_then(|b| serde_json::from_slice(&b).ok()).unwrap_or(Value::Null);
    let status = v.get("status").and_then(Value::as_str).filter(|s| STATUSES.contains(s)).unwrap_or("idea");
    let todos: Vec<Value> = v.get("todos").and_then(Value::as_array).cloned().unwrap_or_default().into_iter()
        .filter_map(|t| Some(json!({ "text": t.get("text")?.as_str()?, "done": t.get("done").and_then(Value::as_bool).unwrap_or(false) })))
        .collect();
    json!({ "name": name, "created": v.get("created").and_then(Value::as_str).unwrap_or(""), "status": status, "todos": todos })
}

/// GET projects: every project, sorted by name, with its status and how many to-dos are open; and the app lessons' apps
/// that a project can start from (an app with a .cpp in Source/), each with whether it passed.
pub fn list(course: &Path, progress: &Path) -> Value {
    let mut names: Vec<String> = std::fs::read_dir(folder(course)).into_iter().flatten().flatten()
        .filter(|e| e.file_type().is_ok_and(|t| t.is_dir() && !t.is_symlink()))
        .map(|e| e.file_name().to_string_lossy().into_owned())
        .filter(|n| valid_name(n))
        .collect();
    names.sort_by_key(|n| n.to_ascii_lowercase());
    let projects: Vec<Value> = names.iter().map(|n| {
        let s = read_state(&folder(course).join(n), n);
        let open = s["todos"].as_array().map_or(0, |t| t.iter().filter(|x| x["done"] != true).count());
        json!({ "name": n, "status": s["status"], "created": s["created"], "open": open, "todos": s["todos"].as_array().map_or(0, Vec::len) })
    }).collect();
    let mut apps: Vec<String> = std::fs::read_dir(course.join("Apps")).into_iter().flatten().flatten()
        .map(|e| e.file_name().to_string_lossy().into_owned())
        .filter(|id| crate::runner::numbered(id, "ab", false) && has_cpp(&course.join("Apps").join(id).join("Source")))
        .collect();
    apps.sort_by_key(|id| (id.trim_end_matches(['a', 'b']).parse::<u32>().unwrap_or(0), id.clone()));
    let apps: Vec<Value> = apps.into_iter().map(|id| json!({ "id": id, "passed": app_passed(progress, &id) })).collect();
    json!({ "projects": projects, "apps": apps, "templates": TEMPLATES.iter().map(|(k, l)| json!({ "key": k, "label": l })).collect::<Vec<_>>() })
}

/// Whether the app's latest recorded run passed (progress/results/app-NNx.json).
pub fn app_passed(progress: &Path, id: &str) -> bool {
    std::fs::read(progress.join("results").join(format!("app-{id}.json"))).ok()
        .and_then(|b| serde_json::from_slice::<Value>(&b).ok())
        .is_some_and(|v| v["status"] == "pass")
}

/// GET projects/<name>: its state, its notes and its files (for Open in VS Code).
pub fn get(course: &Path, name: &str) -> Result<Value, (u16, String)> {
    let dir = existing(course, name)?;
    let mut s = read_state(&dir, name);
    s["notes"] = json!(String::from_utf8_lossy(&std::fs::read(dir.join("NOTES.md")).unwrap_or_default()));
    s["files"] = json!(files_under(course, &dir.join("Source")));
    s["folder"] = json!(format!("Projects/{name}"));
    let main = dir.join("Source").join("main.cpp");
    s["main"] = if main.is_file() { json!(format!("Projects/{name}/Source/main.cpp")) } else { Value::Null };
    Ok(s)
}

/// The folder of an existing project, or why not.
fn existing(course: &Path, name: &str) -> Result<PathBuf, (u16, String)> {
    if !valid_name(name) {
        return Err((400, format!("\"{name}\" is not a project name.")));
    }
    let dir = folder(course).join(name);
    if !dir.is_dir() || std::fs::symlink_metadata(&dir).is_ok_and(|m| m.file_type().is_symlink()) {
        return Err((404, format!("There is no project {name}.")));
    }
    Ok(dir)
}

/// POST projects/new {name, template, app?}: the folder, from a template or from Apps/<app>/Source. Made beside as
/// <name>.part, then renamed, so a failed copy leaves no half project; a name already used is refused.
pub fn create(course: &Path, body: &[u8], created: &str) -> Result<Value, (u16, String)> {
    let v: Value = serde_json::from_slice(body).map_err(|_| (400, "bad body".to_string()))?;
    let s = |k: &str| v.get(k).and_then(Value::as_str).unwrap_or("").to_owned();
    let (name, template, app) = (s("name"), s("template"), s("app"));
    if !valid_name(&name) {
        return Err((400, "A name starts with a letter, then letters, digits, _ and -, 40 at most (and not CON, NUL, COM1 or the like).".into()));
    }
    let source = match template.as_str() {
        "app" => {
            if !crate::runner::numbered(&app, "ab", false) {
                return Err((400, format!("\"{app}\" is not an app, such as 56a.")));
            }
            let d = course.join("Apps").join(&app).join("Source");
            if !has_cpp(&d) {
                return Err((400, format!("Apps/{app}/Source has no .cpp yet: there is nothing to copy.")));
            }
            d
        }
        t if TEMPLATES.iter().any(|(k, _)| *k == t) => course.join("tools").join("project-templates").join(t).join("Source"),
        t => return Err((400, format!("\"{t}\" is not a template."))),
    };
    if !source.is_dir() {
        return Err((500, format!("{} is missing from the course folder.", source.display())));
    }
    let _lock = WRITE.lock().unwrap();
    let dir = folder(course).join(&name);
    // On Linux Mine and mine would be two folders, but not in a course folder that is later copied to Windows.
    let same = |e: std::fs::DirEntry| e.file_name().to_string_lossy().eq_ignore_ascii_case(&name);
    if dir.exists() || std::fs::read_dir(folder(course)).into_iter().flatten().flatten().any(same) {
        return Err((409, format!("There is already a project {name} (names are the same whatever the letter case).")));
    }
    let part = folder(course).join(format!("{name}.part"));
    let _ = std::fs::remove_dir_all(&part); // a .part is never a project: one left by a crash is the app's own
    let made = (|| {
        copy_inside(course, &source, &part.join("Source"))?;
        let state = json!({ "name": name, "created": created, "status": "idea", "todos": [] });
        write_beside_then_rename(&part, "project.json", &serde_json::to_vec_pretty(&state).unwrap_or_default()).map_err(|e| e.to_string())?;
        let from = if template == "app" { format!("App {app}") } else { format!("the template \"{template}\"") };
        let notes = format!("# {name}\n\nMade on {created} from {from}.\n");
        write_beside_then_rename(&part, "NOTES.md", notes.as_bytes()).map_err(|e| e.to_string())?;
        crate::api::rename_retrying(&part, &dir).map_err(|e| e.to_string())
    })();
    if let Err(e) = made {
        let _ = std::fs::remove_dir_all(&part);
        return Err((500, format!("Could not make the project: {e}")));
    }
    Ok(json!({ "ok": true, "name": name }))
}

/// POST projects/<name>/state {status?, todos?}: project.json, rewritten whole (name and created kept).
pub fn save_state(course: &Path, name: &str, body: &[u8]) -> Result<Value, (u16, String)> {
    let dir = existing(course, name)?;
    let v: Value = serde_json::from_slice(body).map_err(|_| (400, "bad body".to_string()))?;
    let _lock = WRITE.lock().unwrap();
    let mut s = read_state(&dir, name);
    if let Some(st) = v.get("status") {
        match st.as_str() {
            Some(x) if STATUSES.contains(&x) => s["status"] = json!(x),
            _ => return Err((400, "The status is one of idea, building or done.".into())),
        }
    }
    if let Some(t) = v.get("todos") {
        let items = t.as_array().ok_or((400, "todos is a list".to_string()))?;
        if items.len() > MAX_TODOS {
            return Err((400, format!("At most {MAX_TODOS} to-dos.")));
        }
        let mut todos = Vec::new();
        for i in items {
            let text = i.get("text").and_then(Value::as_str).map(str::trim).unwrap_or("");
            if text.is_empty() || text.chars().count() > MAX_TODO_TEXT || text.chars().any(char::is_control) {
                return Err((400, format!("A to-do is one line of 1 to {MAX_TODO_TEXT} characters.")));
            }
            todos.push(json!({ "text": text, "done": i.get("done").and_then(Value::as_bool).unwrap_or(false) }));
        }
        s["todos"] = json!(todos);
    }
    write_beside_then_rename(&dir, "project.json", &serde_json::to_vec_pretty(&s).unwrap_or_default())
        .map_err(|e| (500, format!("Could not write Projects/{name}/project.json: {e}")))?;
    Ok(json!({ "ok": true, "status": s["status"], "todos": s["todos"] }))
}

/// POST projects/<name>/notes {text}: NOTES.md, the whole text every time.
pub fn save_notes(course: &Path, name: &str, body: &[u8]) -> Result<Value, (u16, String)> {
    let dir = existing(course, name)?;
    let v: Value = serde_json::from_slice(body).map_err(|_| (400, "bad body".to_string()))?;
    let text = v.get("text").and_then(Value::as_str).ok_or((400, "text is missing".to_string()))?;
    if text.len() > MAX_NOTES {
        return Err((400, "The notes are longer than 1 MB.".into()));
    }
    let _lock = WRITE.lock().unwrap();
    write_beside_then_rename(&dir, "NOTES.md", text.as_bytes()).map_err(|e| (500, format!("Could not write Projects/{name}/NOTES.md: {e}")))?;
    Ok(json!({ "ok": true }))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn course(tag: &str) -> PathBuf {
        let c = std::env::temp_dir().join(format!("frg-hub-projects-{tag}-{}", std::process::id())).join("course");
        let _ = std::fs::remove_dir_all(c.parent().unwrap());
        for (p, t) in [
            ("tools/project-templates/window/Source/main.cpp", "w"), ("tools/project-templates/picture/Source/main.cpp", "p"),
            ("tools/project-templates/picture/Source/Shaders/picture.comp", "c"), ("Apps/56a/Source/main.cpp", "a"),
            ("Apps/56a/Source/Shaders/x.comp", "s"), ("Apps/56b/README.md", "r"), ("START-HERE.html", ""),
        ] {
            std::fs::create_dir_all(c.join(p).parent().unwrap()).unwrap();
            std::fs::write(c.join(p), t).unwrap();
        }
        c
    }

    #[test]
    fn the_name_rule() {
        for good in ["a", "MyGame", "x_1-b", "Z9", &"n".repeat(40), "COM", "COM10", "LPT", "Console", "nul2"] {
            assert!(valid_name(good), "{good:?}");
        }
        for bad in [
            "", "1a", "_a", "-a", "a b", "a.b", "a/b", "a\\b", "..", "a:b", "é", "a&b", "a\"b", "a%b", "a!b", &"n".repeat(41),
            "CON", "con", "Nul", "PRN", "aux", "COM1", "com9", "LPT1", "lpt9", "a\nb",
        ] {
            assert!(!valid_name(bad), "{bad:?}");
        }
    }

    #[test]
    fn a_project_is_made_from_each_template_and_from_an_app() {
        let c = course("make");
        let mk = |b: Value| create(&c, b.to_string().as_bytes(), "2026-12-19");
        assert_eq!(mk(json!({ "name": "Win", "template": "window" })).unwrap()["ok"], true);
        assert_eq!(mk(json!({ "name": "Pic", "template": "picture" })).unwrap()["ok"], true);
        assert_eq!(mk(json!({ "name": "Post", "template": "app", "app": "56a" })).unwrap()["ok"], true);
        assert_eq!(std::fs::read_to_string(c.join("Projects/Win/Source/main.cpp")).unwrap(), "w");
        assert!(c.join("Projects/Pic/Source/Shaders/picture.comp").is_file());
        assert!(c.join("Projects/Post/Source/Shaders/x.comp").is_file());
        let p = get(&c, "Pic").unwrap();
        assert_eq!((p["status"].as_str(), p["created"].as_str()), (Some("idea"), Some("2026-12-19")));
        assert_eq!(p["files"], json!(["Projects/Pic/Source/Shaders/picture.comp", "Projects/Pic/Source/main.cpp"]));
        assert!(p["notes"].as_str().unwrap().starts_with("# Pic"));
        // an existing name, in any letter case, is refused and the project is left as it was
        assert_eq!(mk(json!({ "name": "Win", "template": "picture" })).unwrap_err().0, 409);
        assert_eq!(mk(json!({ "name": "wIN", "template": "picture" })).unwrap_err().0, 409);
        assert_eq!(std::fs::read_to_string(c.join("Projects/Win/Source/main.cpp")).unwrap(), "w");
        // bad names, templates and apps: refused, nothing made
        for b in [
            json!({ "name": "CON", "template": "window" }), json!({ "name": "../x", "template": "window" }),
            json!({ "name": "A", "template": "../../x" }), json!({ "name": "A", "template": "app", "app": "56b" }),
            json!({ "name": "A", "template": "app", "app": "../56a" }), json!({ "name": "A", "template": "app", "app": "56" }),
        ] {
            assert_eq!(mk(b.clone()).unwrap_err().0, 400, "{b}");
        }
        assert!(!c.join("Projects/A").exists() && !c.join("Projects/A.part").exists());
        let l = list(&c, &c.join("progress"));
        assert_eq!(l["projects"].as_array().unwrap().iter().map(|p| p["name"].as_str().unwrap()).collect::<Vec<_>>(), ["Pic", "Post", "Win"]);
        assert_eq!(l["apps"], json!([{ "id": "56a", "passed": false }]));
        let _ = std::fs::remove_dir_all(c.parent().unwrap()); // the test's own scratch folder
    }

    #[test]
    fn status_todos_and_notes_are_saved_and_checked() {
        let c = course("save");
        create(&c, json!({ "name": "P", "template": "window" }).to_string().as_bytes(), "2026-12-19").unwrap();
        let st = |b: Value| save_state(&c, "P", b.to_string().as_bytes());
        st(json!({ "status": "building", "todos": [{ "text": "a", "done": true }, { "text": " b ", "done": false }] })).unwrap();
        let p = get(&c, "P").unwrap();
        assert_eq!(p["status"], "building");
        assert_eq!(p["todos"], json!([{ "text": "a", "done": true }, { "text": "b", "done": false }]));
        assert_eq!(p["created"], "2026-12-19");
        for bad in [json!({ "status": "finished" }), json!({ "todos": [{ "text": "" }] }), json!({ "todos": [{ "text": "a\nb" }] }),
                    json!({ "todos": "x" }), json!({ "todos": [{ "text": "x".repeat(301) }] })] {
            assert_eq!(st(bad.clone()).unwrap_err().0, 400, "{bad}");
        }
        assert_eq!(get(&c, "P").unwrap()["status"], "building");
        save_notes(&c, "P", json!({ "text": "# P\n\nnotes" }).to_string().as_bytes()).unwrap();
        assert_eq!(std::fs::read_to_string(c.join("Projects/P/NOTES.md")).unwrap(), "# P\n\nnotes");
        assert_eq!(save_notes(&c, "Q", b"{\"text\":\"x\"}").unwrap_err().0, 404);
        assert_eq!(save_notes(&c, "..", b"{\"text\":\"x\"}").unwrap_err().0, 400);
        assert_eq!(get(&c, "NUL").unwrap_err().0, 400);
        let _ = std::fs::remove_dir_all(c.parent().unwrap()); // the test's own scratch folder
    }

    /// A junction inside the course that leads out of it: nothing behind it is copied.
    #[test]
    fn a_copy_never_follows_a_link_out_of_the_course() {
        let c = course("link");
        let outside = c.parent().unwrap().join("outside");
        std::fs::create_dir_all(&outside).unwrap();
        std::fs::write(outside.join("secret.txt"), "x").unwrap();
        let jn = c.join("Apps").join("56a").join("Source").join("jn");
        assert!(crate::runner::link_folder(&jn, &outside) && jn.join("secret.txt").is_file(), "the junction was not made");
        create(&c, json!({ "name": "J", "template": "app", "app": "56a" }).to_string().as_bytes(), "d").unwrap();
        assert!(c.join("Projects/J/Source/main.cpp").is_file());
        assert!(!c.join("Projects/J/Source/jn").exists());
        let _ = std::fs::remove_dir(&jn); // the junction only, not what it points to
        let _ = std::fs::remove_dir_all(c.parent().unwrap()); // the test's own scratch folder
    }
}
