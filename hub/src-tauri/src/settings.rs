// The app's one settings file, holding the course folder: %APPDATA%\org.frg.hub\settings.json on Windows,
// $XDG_CONFIG_HOME/org.frg.hub/settings.json (~/.config without that variable) on Linux.

use std::path::{Path, PathBuf};

use serde::{Deserialize, Serialize};

#[derive(Serialize, Deserialize, Default, Debug)]
pub struct Settings {
    pub course: Option<PathBuf>,
}

/// FRG_HUB_SETTINGS, in a debug build only: the tests' own settings file. A release build ignores it.
pub fn test_file() -> Option<PathBuf> {
    std::env::var_os("FRG_HUB_SETTINGS").filter(|f| cfg!(debug_assertions) && !f.is_empty()).map(PathBuf::from)
}

/// The settings file. In a debug build FRG_HUB_SETTINGS names another file (tests use it, so they never touch the real
/// one); a release build ignores it.
pub fn file() -> Option<PathBuf> {
    test_file().or_else(|| config_dir().map(|c| c.join("org.frg.hub").join("settings.json")))
}

pub const NO_CONFIG_DIR: &str = if cfg!(windows) { "there is no APPDATA folder" } else { "HOME is not set" };

/// The user's folder for programs' settings.
fn config_dir() -> Option<PathBuf> {
    let var = |n: &str| std::env::var_os(n).filter(|v| !v.is_empty()).map(PathBuf::from);
    if cfg!(windows) {
        return var("APPDATA");
    }
    var("XDG_CONFIG_HOME").filter(|p| p.is_absolute()).or_else(|| var("HOME").map(|h| h.join(".config")))
}

/// A path that starts with \ or /: \\server\share, //server, \\?\UNC\..., \??\UNC\..., \\.\device, or \folder with no
/// drive. Refused before any file system call: for some of these Windows contacts another computer, and sends it the
/// user's Windows login (NTLM). A real course or file path starts with a drive letter, or is relative. On Linux every
/// absolute path starts with /, and a path to a network share is a folder like any other.
pub fn network_or_device(p: &str) -> bool {
    p.starts_with('\\') || (cfg!(windows) && p.starts_with('/'))
}

/// A course folder holds START-HERE.html (the marker Progress.hpp's CourseRoot looks for).
pub fn is_course(p: &Path) -> bool {
    !network_or_device(&p.to_string_lossy()) && p.join("START-HERE.html").is_file()
}

/// The saved settings, or none when the file is missing or cannot be read.
pub fn load() -> Settings {
    file()
        .and_then(|f| std::fs::read(f).ok())
        .and_then(|b| serde_json::from_slice(&b).ok())
        .unwrap_or_default()
}

/// Writes one of the app's own JSON files (beside, then renamed). A file already there that is not JSON (damaged) is
/// first moved aside to <name>.bad-<unix time>, never deleted: what it held can still be found.
pub fn write_json(f: &Path, text: &[u8]) -> Result<(), String> {
    let (Some(dir), Some(name)) = (f.parent(), f.file_name().and_then(|n| n.to_str())) else { return Err("bad settings path".into()) };
    if let Ok(old) = std::fs::read(f) {
        if serde_json::from_slice::<serde_json::Value>(&old).is_err() {
            let bad = dir.join(format!("{name}.bad-{}", crate::setup::now()));
            crate::api::rename_retrying(f, &bad).map_err(|e| format!("could not move the damaged {} aside: {e}", f.display()))?;
        }
    }
    crate::api::write_beside_then_rename(dir, name, text).map_err(|e| format!("could not write {}: {e}", f.display()))
}

pub fn save(s: &Settings) -> Result<(), String> {
    let f = file().ok_or(NO_CONFIG_DIR)?;
    write_json(&f, &serde_json::to_vec_pretty(s).map_err(|e| e.to_string())?)
}

/// Another file of the app in the settings file's folder (the last setup check, the shader file chosen per lesson).
pub fn beside(name: &str) -> Option<PathBuf> {
    Some(file()?.parent()?.join(name))
}

/// The shader file chosen per lesson, {"02": "shaders/x.frag"}. Written when it is chosen, so a crash keeps it.
pub fn shader_files() -> serde_json::Map<String, serde_json::Value> {
    beside("shader-files.json")
        .and_then(|f| std::fs::read(f).ok())
        .and_then(|b| serde_json::from_slice(&b).ok())
        .unwrap_or_default()
}

/// `lesson`: a checked lesson number; `file`: a path checked by runner::shader_file.
pub fn remember_shader(lesson: u32, file: &str) -> Result<(), String> {
    let f = beside("shader-files.json").ok_or(NO_CONFIG_DIR)?;
    let mut all = shader_files();
    all.insert(format!("{lesson:02}"), file.into());
    write_json(&f, &serde_json::to_vec_pretty(&all).map_err(|e| e.to_string())?)
}

/// A folder to suggest on the first launch: one holding START-HERE.html (or a course/ folder that does) at or above
/// the app's own folder.
pub fn suggest() -> Option<PathBuf> {
    let exe = std::env::current_exe().ok()?;
    for dir in exe.ancestors().skip(1) {
        for c in [dir.to_path_buf(), dir.join("course")] {
            if is_course(&c) {
                return Some(c);
            }
        }
    }
    None
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_network_or_device_path_is_refused_before_any_file_call() {
        for bad in [
            "\\\\192.0.2.1\\share", "//192.0.2.1/share", "\\\\?\\UNC\\192.0.2.1\\s", "\\\\?\\C:\\x", "\\\\.\\C:\\x",
            "\\??\\UNC\\192.0.2.1\\s", "\\/192.0.2.1/s", "/\\192.0.2.1\\s", "\\Windows",
        ] {
            if cfg!(unix) && bad.starts_with('/') {
                continue; // an absolute path like any other
            }
            assert!(network_or_device(bad), "{bad:?}");
            let t = std::time::Instant::now();
            assert!(!is_course(Path::new(bad)), "{bad:?}");
            assert!(t.elapsed().as_millis() < 500, "{bad:?} took {:?}: the network was tried", t.elapsed());
        }
        for good in ["C:\\course", "C:/course", "lessons/01.html", "frg\\tests\\x.cpp"] {
            assert!(!network_or_device(good), "{good:?}");
        }
    }

    #[test]
    fn a_damaged_file_is_moved_aside_then_replaced() {
        let tmp = std::env::temp_dir().join(format!("frg-hub-settings-test-{}", std::process::id()));
        std::fs::create_dir_all(&tmp).unwrap();
        let f = tmp.join("shader-files.json");
        std::fs::write(&f, "{\"02\": \"mine.fr").unwrap(); // cut short: not JSON
        write_json(&f, b"{\"03\":\"x.frag\"}").unwrap();
        assert_eq!(std::fs::read_to_string(&f).unwrap(), "{\"03\":\"x.frag\"}");
        let bad: Vec<_> = std::fs::read_dir(&tmp).unwrap().flatten().filter(|e| e.file_name().to_string_lossy().starts_with("shader-files.json.bad-")).collect();
        assert_eq!(bad.len(), 1);
        assert_eq!(std::fs::read_to_string(bad[0].path()).unwrap(), "{\"02\": \"mine.fr");
        // a good file is simply replaced, nothing moved aside
        write_json(&f, b"{\"04\":\"y.frag\"}").unwrap();
        assert_eq!(std::fs::read_dir(&tmp).unwrap().count(), 2);
        let _ = std::fs::remove_dir_all(&tmp); // the test's own scratch folder
    }
}
