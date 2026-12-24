// The setup page's data: the last CheckSetup output (saved when a setup run ends), read into one row per tool, with the
// fix from docs/WINDOWS-SETUP.md, or on Linux the install command CheckSetup.sh prints. Kept beside the settings file, not in the course: it is about this machine.

use std::path::PathBuf;
use std::sync::LazyLock;
use std::time::{SystemTime, UNIX_EPOCH};

use serde_json::{json, Value};

pub fn now() -> u64 {
    SystemTime::now().duration_since(UNIX_EPOCH).map(|d| d.as_secs()).unwrap_or(0)
}

/// When this app started: a check from before it may be out of date (a new install is seen only after a restart).
pub static STARTED: LazyLock<u64> = LazyLock::new(now);

fn file() -> Option<PathBuf> {
    crate::settings::beside("setup.json")
}

/// Keeps a finished setup run's output, with the time it ended.
pub fn save(out: &[u8]) -> Result<(), String> {
    let f = file().ok_or(crate::settings::NO_CONFIG_DIR)?;
    crate::settings::write_json(&f, json!({ "time": now(), "output": String::from_utf8_lossy(out) }).to_string().as_bytes())
}

const VS_FIX: &str = "Install \"Build Tools for Visual Studio\" from visualstudio.microsoft.com/downloads (under Tools for Visual Studio) and tick \"Desktop development with C++\".";
const WORKLOAD_FIX: &str = "Open \"Visual Studio Installer\" from the Start menu, press Modify, tick \"Desktop development with C++\", then press Modify again.";
const CMAKE_FIX: &str = "Install CMake from cmake.org/download (the Windows x64 installer) and tick \"Add CMake to the system PATH\".";
const SDK_FIX: &str = "Install the Vulkan SDK from vulkan.lunarg.com/sdk/home#windows. Its installer sets VULKAN_SDK and adds its tools to PATH.";
const CODE_FIX_LINUX: &str = "Install VS Code, so that the code command is on PATH and the Open buttons work.";
const CODE_FIX: &str = "Install VS Code and keep \"Add to PATH\" ticked, so the Open buttons work.";

fn row(tool: &str, state: &str, found: &str, fix: &str, optional: bool) -> Value {
    json!({ "tool": tool, "state": state, "found": found, "fix": if state == "ok" { "" } else { fix }, "optional": optional })
}

/// CheckSetup's output as rows {tool, state: ok | missing | unknown, found, fix, optional}. A line the script did
/// not print (a stopped or changed script) gives "unknown", never "ok".
pub fn rows(out: &str, code_found: bool) -> Vec<Value> {
    if cfg!(windows) { rows_windows(out, code_found) } else { rows_linux(out, code_found) }
}

fn rows_linux(out: &str, code_found: bool) -> Vec<Value> {
    let lines: Vec<&str> = out.lines().map(str::trim).collect();
    let after = |s: &str| lines.iter().find_map(|l| l.strip_prefix(s)).map(str::trim);
    // The script prints one install command for everything that is missing.
    let command = lines.iter().position(|l| *l == "What is missing comes with:")
        .and_then(|i| lines[i + 1..].iter().find(|l| !l.is_empty())).copied().unwrap_or("See docs/LINUX-SETUP.md.");
    // "<name>  yes | found ..." is there, "<name>  NO | NOT FOUND ..." is not, no such line: not checked
    let state = |name: &str| match after(name) {
        Some(v) if v.starts_with("yes") || v.starts_with("found") => "ok",
        Some(v) if v.starts_with("NO") => "missing",
        _ => "unknown",
    };
    let one = |tool: &str, state: &str, yes: &str, no: &str| {
        row(tool, state, match state { "ok" => yes, "missing" => no, _ => "Not checked" }, command, false)
    };
    let compiler = match (after("Result: ready to build with"), after("Result: no compiler available yet")) {
        (Some(_), _) => one("C++ compiler", "ok", after("compiler:").unwrap_or("Found"), ""),
        (_, Some(_)) => one("C++ compiler", "missing", "", "No compiler was found, or it is older than GCC 13"),
        _ => one("C++ compiler", "unknown", "", ""),
    };
    let parts = [("vulkan.h", "the headers"), ("shaderc", "shaderc"), ("validation layer", "the validation layer")];
    let missing: Vec<&str> = parts.iter().filter(|(n, _)| state(n) == "missing").map(|(_, words)| *words).collect();
    let vulkan = if !missing.is_empty() { "missing" } else if parts.iter().all(|(n, _)| state(n) == "ok") { "ok" } else { "unknown" };
    vec![
        compiler,
        one("CMake", state("cmake"), "cmake is on PATH", "cmake is not on PATH"),
        one("Vulkan", vulkan, "The headers, shaderc and the validation layer", &format!("Not found: {}", missing.join(", "))),
        one("glslangValidator", state("glslangValidator"), "On PATH", "Not on PATH"),
        if code_found { row("VS Code", "ok", "The code command is found", CODE_FIX_LINUX, true) }
        else { row("VS Code", "missing", "The code command is not found", CODE_FIX_LINUX, true) },
    ]
}

fn rows_windows(out: &str, code_found: bool) -> Vec<Value> {
    let lines: Vec<&str> = out.lines().map(str::trim).collect();
    let has = |s: &str| lines.iter().any(|l| l.contains(s));
    let after = |s: &str| lines.iter().position(|l| *l == s).and_then(|i| lines.get(i + 1)).copied().unwrap_or("");
    let tool_on_path = |name: &str| {
        lines.iter().find_map(|l| {
            let mut w = l.split_whitespace();
            (w.next() == Some(name)).then(|| w.next() == Some("yes"))
        })
    };

    let compiler = if has("Visual Studio: not found") {
        row("C++ compiler", "missing", "Visual Studio is not installed", VS_FIX, false)
    } else if has("NOT INSTALLED.") {
        row("C++ compiler", "missing", "Visual Studio is installed without its C++ tools", WORKLOAD_FIX, false)
    } else if has("Result: ready to build with") {
        let vs = after("Visual Studio installations:");
        let found = if vs.is_empty() { "cl found".to_owned() } else { format!("{vs}, cl found") };
        row("C++ compiler", "ok", &found, VS_FIX, false)
    } else if has("Result: no compiler available yet") {
        row("C++ compiler", "missing", "No compiler was found", VS_FIX, false)
    } else {
        row("C++ compiler", "unknown", "Not checked", VS_FIX, false)
    };

    let on_path = |name: &str, tool: &str, yes: &str, no: &str, fix: &str| match tool_on_path(name) {
        Some(true) => row(tool, "ok", yes, fix, false),
        Some(false) => row(tool, "missing", no, fix, false),
        None => row(tool, "unknown", "Not checked", fix, false),
    };
    let cmake = on_path("cmake", "CMake", "cmake is on PATH", "cmake is not on PATH", CMAKE_FIX);
    let glslang = on_path("glslangValidator", "glslangValidator", "On PATH, from the Vulkan SDK", "Not on PATH", SDK_FIX);

    let sdk_line = lines.iter().find_map(|l| l.strip_prefix("VULKAN_SDK = ")).unwrap_or("");
    let sdk = if has("VULKAN_SDK: not set") {
        row("Vulkan SDK", "missing", "VULKAN_SDK is not set", SDK_FIX, false)
    } else if has("vulkan.h  NOT FOUND") {
        row("Vulkan SDK", "missing", &format!("{sdk_line}: vulkan.h is not under Include\\vulkan"), SDK_FIX, false)
    } else if has("vulkan.h  found") {
        row("Vulkan SDK", "ok", sdk_line, SDK_FIX, false)
    } else {
        row("Vulkan SDK", "unknown", "Not checked", SDK_FIX, false)
    };

    let code = if code_found {
        row("VS Code", "ok", "The code command is found", CODE_FIX, true)
    } else {
        row("VS Code", "missing", "The code command is not found", CODE_FIX, true)
    };
    vec![compiler, cmake, sdk, glslang, code]
}

/// GET /hub/api/setup: {checked: unix seconds | null, current: checked since this app started, missing: required
/// tools not found, rows}. With no check yet, every CheckSetup row is "unknown".
pub fn get(code_found: bool) -> Value {
    let saved: Value = file().and_then(|f| std::fs::read(f).ok()).and_then(|b| serde_json::from_slice(&b).ok()).unwrap_or_default();
    let time = saved.get("time").and_then(Value::as_u64);
    let rows = rows(saved.get("output").and_then(Value::as_str).unwrap_or(""), code_found);
    let missing = rows.iter().filter(|r| r["state"] == "missing" && r["optional"] == false).count();
    json!({ "checked": time, "current": time.is_some_and(|t| t >= *STARTED), "missing": missing, "rows": rows })
}

#[cfg(test)]
mod tests {
    use super::*;

    const READY: &str = "\r\nFRG setup check\r\n===============\r\n\r\nVisual Studio installations:\r\nVisual Studio Build Tools 2026\r\n\
C:\\Program Files (x86)\\Microsoft Visual Studio\\18\\BuildTools\r\n\r\nC++ compiler tools (the \"Desktop development with C++\" workload):\r\n\
C:\\Program Files (x86)\\Microsoft Visual Studio\\18\\BuildTools\r\n  installed.\r\n\r\nOther tools on PATH:\r\n  cmake             yes \r\n\
  glslangValidator  yes \r\n\r\nVULKAN_SDK = C:\\VulkanSDK\\1.4.357.0\r\n  vulkan.h  found\r\n\r\nNow trying to locate a compiler:\r\n\
  compiler: C:\\x\\cl.exe\r\n\r\nResult: ready to build with cl\r\n";

    const BARE: &str = "FRG setup check\r\nVisual Studio: not found (vswhere.exe is absent)\r\n\r\nOther tools on PATH:\r\n\
  cmake             NO  (needed for shadertool only)\r\n  glslangValidator  NO  (Vulkan SDK, shadertool only)\r\n\r\n\
VULKAN_SDK: not set in this shell.\r\n  If you have just installed the SDK, open a NEW terminal.\r\nResult: no compiler available yet\r\n";

    fn states(r: &[Value]) -> Vec<&str> {
        r.iter().map(|x| x["state"].as_str().unwrap()).collect()
    }

    #[test]
    fn a_ready_machine_is_all_ok() {
        let r = rows_windows(READY, true);
        assert_eq!(states(&r), ["ok"; 5]);
        assert_eq!(r[0]["found"], "Visual Studio Build Tools 2026, cl found");
        assert_eq!(r[2]["found"], "C:\\VulkanSDK\\1.4.357.0");
        assert!(r.iter().all(|x| x["fix"] == ""));
    }

    #[test]
    fn a_bare_machine_is_missing_each_tool_with_its_fix() {
        let r = rows_windows(BARE, false);
        assert_eq!(states(&r), ["missing"; 5]);
        assert_eq!(r[0]["fix"], VS_FIX);
        assert_eq!(r[2]["found"], "VULKAN_SDK is not set");
        assert_eq!(r[4]["optional"], true);
    }

    #[test]
    fn the_workload_and_the_header_are_told_apart() {
        let r = rows_windows(&READY.replace("  installed.", "  NOT INSTALLED.").replace("vulkan.h  found", "vulkan.h  NOT FOUND under Include\\vulkan\\"), true);
        assert_eq!(r[0]["fix"], WORKLOAD_FIX);
        assert_eq!(r[2]["state"], "missing");
    }

    #[test]
    fn nothing_printed_is_unknown_not_ok() {
        assert_eq!(states(&rows("", true)), ["unknown", "unknown", "unknown", "unknown", "ok"]);
        assert_eq!(states(&rows_windows("FRG setup check\r\n===\r\nVisual Studio installations:\r\n", true))[..4], ["unknown"; 4]);
    }

    const LINUX: &str = "FRG setup check\n\nOther tools on PATH:\n  cmake             yes\n  glslangValidator  yes\n\nVulkan: from the system's packages\n\
  vulkan.h  found\n  shaderc   found\n  validation layer  found\n\nNow trying to locate a compiler:\n  compiler: /usr/bin/g++\n\nResult: ready to build with g++\n";

    #[test]
    fn linux_rows_carry_the_install_command() {
        let r = rows_linux(LINUX, true);
        assert_eq!(states(&r), ["ok"; 5]);
        assert_eq!(r[0]["found"], "/usr/bin/g++");
        let bare = "  cmake             NO  (x)\n  glslangValidator  yes\n  vulkan.h  found\n  shaderc   NOT FOUND (y)\n  validation layer  NOT FOUND\n\
What is missing comes with:\n\n    sudo pacman -S --needed cmake\n\nResult: no compiler available yet\n";
        let r = rows_linux(bare, false);
        assert_eq!(states(&r), ["missing", "missing", "missing", "ok", "missing"]);
        assert_eq!(r[1]["fix"], "sudo pacman -S --needed cmake");
        assert_eq!(r[2]["found"], "Not found: shaderc, the validation layer");
        assert_eq!(states(&rows_linux("", true))[..4], ["unknown"; 4]);
    }
}
