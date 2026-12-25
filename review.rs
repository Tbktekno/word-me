// Local dictionaries use Hunspell's stable C interface.
use std::{
    collections::HashSet,
    ffi::{c_char, c_void, CString},
    path::Path,
};
extern "C" {
    fn Hunspell_create(aff: *const c_char, dic: *const c_char) -> *mut c_void;
    fn Hunspell_destroy(handle: *mut c_void);
    fn Hunspell_spell(handle: *mut c_void, word: *const c_char) -> i32;
}
pub fn dictionaries() -> Vec<String> {
    let mut result = Vec::new();
    if let Ok(files) = std::fs::read_dir("/usr/share/hunspell") {
        for entry in files.flatten() {
            let file = entry.path();
            if file.extension().is_some_and(|e| e == "dic") && file.with_extension("aff").exists() {
                if let Some(name) = file.file_stem().and_then(|s| s.to_str()) {
                    result.push(name.to_owned());
                }
            }
        }
    }
    result.sort_by_key(|n| (!n.starts_with("id"), n.clone()));
    result
}
pub fn check(language: &str, text: &str) -> Option<Vec<String>> {
    if !dictionaries().contains(&language.to_owned()) {
        return None;
    }
    let base = Path::new("/usr/share/hunspell").join(language);
    let name = |ext: &str| CString::new(base.with_extension(ext).to_str().unwrap()).unwrap();
    let handle = unsafe { Hunspell_create(name("aff").as_ptr(), name("dic").as_ptr()) };
    if handle.is_null() {
        return None;
    }
    let mut seen = HashSet::new();
    let mut unknown = Vec::new();
    for word in text.split(|c: char| !c.is_alphabetic()) {
        if word.len() < 2 || word.len() > 128 || !seen.insert(word) {
            continue;
        }
        let s = CString::new(word).unwrap();
        if unsafe { Hunspell_spell(handle, s.as_ptr()) } == 0 {
            unknown.push(word.to_owned());
        }
    }
    unsafe { Hunspell_destroy(handle) }
    Some(unknown)
}

fn escape(s: &str) -> String {
    s.replace('&', "&amp;")
        .replace('<', "&lt;")
        .replace('>', "&gt;")
}
// Compare paragraphs with a bounded longest common subsequence table.
pub fn compare(a: &str, b: &str) -> String {
    let a: Vec<_> = a.lines().collect();
    let b: Vec<_> = b.lines().collect();
    let (n, m) = (a.len(), b.len());
    if n.saturating_mul(m) > 4_000_000 || n + m > 30000 {
        return "Dokumen terlalu panjang untuk dibandingkan.".into();
    }
    let mut lengths = vec![vec![0u32; m + 1]; n + 1];
    for i in (0..n).rev() {
        for j in (0..m).rev() {
            lengths[i][j] = if a[i] == b[j] {
                1 + lengths[i + 1][j + 1]
            } else {
                lengths[i + 1][j].max(lengths[i][j + 1])
            }
        }
    }
    let (mut i, mut j) = (0, 0);
    let mut out = String::new();
    while i < n || j < m {
        if i < n && j < m && a[i] == b[j] {
            out += &format!("<p>{}</p>", escape(a[i]));
            i += 1;
            j += 1;
        } else if i < n && (j == m || lengths[i + 1][j] >= lengths[i][j + 1]) {
            out += &format!("<p style='color:#ad2232'><s>− {}</s></p>", escape(a[i]));
            i += 1;
        } else {
            out += &format!("<p style='color:#14693e'><u>+ {}</u></p>", escape(b[j]));
            j += 1;
        }
    }
    out
}
#[test]
fn compare_paragraphs() {
    let s = compare("awal\nlama\nakhir", "awal\n<baru>\nakhir");
    assert!(
        s.contains("− lama") && s.contains("+ &lt;baru&gt;") && s.matches("akhir").count() == 1
    );
}
#[test]
fn spell() {
    if dictionaries().iter().any(|s| s == "en_US") {
        assert_eq!(
            check("en_US", "document zzzqxyz zzzqxyz").unwrap(),
            vec!["zzzqxyz"]
        );
    }
}
