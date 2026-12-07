// GET /hub/api/lesson/<NN>: what a lesson can run and which files are its own, read from the course folder.
//   engine   frg/tests/TestNN*.cpp; the headers whose "Design discussion" names lessons/NN; frg/src/<Module>/<X>.cpp
//            beside such a header, when it exists
//   apps     Apps/NNa and Apps/NNb: README.md and the files in Source/
//   shader   shader-specs/lessonNN.spec (the spec the Check shader run uses)
//   testing  testing/NN-*/MyTests.cpp
// Paths are relative to the course folder, with '/'. Fixits are not here: the page's own markup names them.

use std::path::Path;

use serde_json::{json, Value};

/// The number written at the start of s ("11-memory" gives 11), or None.
fn leading_number(s: &str) -> Option<u32> {
    let d: String = s.chars().take_while(char::is_ascii_digit).collect();
    d.parse().ok()
}

/// The names in a folder, sorted (nothing if it cannot be read).
fn names(dir: &Path) -> Vec<String> {
    let mut v: Vec<String> = std::fs::read_dir(dir)
        .map(|rd| rd.flatten().map(|e| e.file_name().to_string_lossy().into_owned()).collect())
        .unwrap_or_default();
    v.sort();
    v
}

/// The lesson a header belongs to: the first "lessons/NN" after "Design discussion" in its first 8 KB (frgcourse.cpp's
/// LessonOfHeader, also when the words and the address are on two lines, as UniqueHandle.hpp has them).
fn lesson_of_header(p: &Path) -> Option<u32> {
    let b = std::fs::read(p).ok()?;
    let t = String::from_utf8_lossy(&b[..b.len().min(8192)]).into_owned();
    let at = t.find("Design discussion")?;
    let rest = &t[at..];
    leading_number(&rest[rest.find("lessons/")? + 8..])
}

/// Two digits at least, as the course names its folders: 7 -> "07", 102 -> "102".
pub fn padded(n: u32) -> String {
    format!("{n:02}")
}

pub fn info(course: &Path, n: u32) -> Value {
    let nn = padded(n);
    let mut engine: Vec<String> = Vec::new();
    for f in names(&course.join("frg/tests")) {
        if f.ends_with(".cpp") && f.strip_prefix("Test").and_then(leading_number) == Some(n) {
            engine.push(format!("frg/tests/{f}"));
        }
    }
    let include = course.join("frg/include");
    for module in names(&include) {
        for h in names(&include.join(&module)) {
            if !h.ends_with(".hpp") || lesson_of_header(&include.join(&module).join(&h)) != Some(n) {
                continue;
            }
            engine.push(format!("frg/include/{module}/{h}"));
            let cpp = format!("{}.cpp", &h[..h.len() - 4]);
            if course.join("frg/src").join(&module).join(&cpp).is_file() {
                engine.push(format!("frg/src/{module}/{cpp}"));
            }
        }
    }
    let apps: Vec<Value> = ["a", "b"]
        .iter()
        .map(|l| format!("{nn}{l}"))
        .filter(|id| course.join("Apps").join(id).is_dir())
        .map(|id| {
            let mut files = Vec::new();
            if course.join("Apps").join(&id).join("README.md").is_file() {
                files.push(format!("Apps/{id}/README.md"));
            }
            let src = course.join("Apps").join(&id).join("Source");
            files.extend(names(&src).into_iter().filter(|f| src.join(f).is_file()).map(|f| format!("Apps/{id}/Source/{f}")));
            json!({ "id": id, "files": files })
        })
        .collect();
    let spec = format!("shader-specs/lesson{nn}.spec");
    let testing = names(&course.join("testing"))
        .into_iter()
        .find(|d| d.strip_prefix(&nn).is_some_and(|r| r.starts_with('-')) && course.join("testing").join(d).is_dir())
        .map(|d| json!({ "folder": format!("testing/{d}"), "files": [format!("testing/{d}/MyTests.cpp")] }));
    json!({
        "lesson": n,
        "engine": if engine.is_empty() { Value::Null } else { json!({ "files": engine }) },
        "apps": apps,
        "shader": if course.join(&spec).is_file() { json!({ "spec": spec }) } else { Value::Null },
        "testing": testing,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_lesson_finds_its_own_files_and_not_lesson_110s() {
        let tmp = std::env::temp_dir().join(format!("frg-hub-lesson-test-{}", std::process::id()));
        let c = tmp.join("course");
        let put = |p: &str, t: &str| {
            let f = c.join(p);
            std::fs::create_dir_all(f.parent().unwrap()).unwrap();
            std::fs::write(f, t).unwrap();
        };
        put("frg/tests/Test11Allocator.cpp", "");
        put("frg/tests/Test110CommandTally.cpp", "");
        put("frg/tests/Test11Spirv.hpp", "");
        put("frg/include/GpuMemory/MemoryAllocator.hpp", "/** @details Design discussion: lessons/11-memory-allocator.html */");
        put("frg/include/Profiling/CommandTally.hpp", "/** Design discussion: lessons/110-x.html */");
        put("frg/include/Core/UniqueHandle.hpp", " * Design discussion and the reasoning:\n *   lessons/01-unique-handle.html");
        put("frg/src/GpuMemory/MemoryAllocator.cpp", "");
        put("Apps/56a/README.md", "");
        put("Apps/56a/Source/main.cpp", "");
        put("Apps/56b/README.md", "");
        put("shader-specs/lesson02.spec", "");
        put("testing/52-ask/MyTests.cpp", "");
        put("testing/152-other/MyTests.cpp", "");

        let v = info(&c, 11);
        assert_eq!(v["engine"]["files"], json!(["frg/tests/Test11Allocator.cpp", "frg/include/GpuMemory/MemoryAllocator.hpp", "frg/src/GpuMemory/MemoryAllocator.cpp"]));
        assert_eq!(v["apps"], json!([]));
        assert!(v["shader"].is_null() && v["testing"].is_null());
        assert_eq!(info(&c, 1)["engine"]["files"], json!(["frg/include/Core/UniqueHandle.hpp"]));
        assert_eq!(info(&c, 56)["apps"], json!([{ "id": "56a", "files": ["Apps/56a/README.md", "Apps/56a/Source/main.cpp"] }, { "id": "56b", "files": ["Apps/56b/README.md"] }]));
        assert_eq!(info(&c, 2)["shader"]["spec"], "shader-specs/lesson02.spec");
        assert_eq!(info(&c, 52)["testing"]["files"], json!(["testing/52-ask/MyTests.cpp"]));
        assert!(info(&c, 5)["engine"].is_null());
        let _ = std::fs::remove_dir_all(&tmp); // the test's own scratch folder
    }
}
