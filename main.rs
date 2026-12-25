use std::{
    ffi::{c_char, CStr, CString},
    fs,
    io::{self, Write},
    path::Path,
    process::{Command, Stdio},
};
type S = *const c_char;
extern "C" {
    fn run(path: S) -> i32;
    fn button(label: S, key: S, id: i32);
    fn ui(id: i32, value: S) -> S;
}
fn call(id: i32, s: &str) -> String {
    let v = CString::new(s.replace('\0', "")).unwrap();
    unsafe {
        CStr::from_ptr(ui(id, v.as_ptr()))
            .to_string_lossy()
            .into_owned()
    }
}
fn act(id: i32) -> String {
    call(id, "")
}
fn convert(from: &str, to: &str, data: &[u8]) -> io::Result<Vec<u8>> {
    let mut child = Command::new("pandoc")
        .args(["-f", from, "-t", to, "-o", "-"])
        .stdin(Stdio::piped())
        .stdout(Stdio::piped())
        .stderr(Stdio::piped())
        .spawn()?;
    let mut pipe = child.stdin.take().unwrap();
    let bytes = data.to_vec();
    let writer = std::thread::spawn(move || pipe.write_all(&bytes));
    let result = child.wait_with_output()?;
    if !result.status.success() {
        return Err(io::Error::other(
            String::from_utf8_lossy(&result.stderr).into_owned(),
        ));
    }
    writer
        .join()
        .map_err(|_| io::Error::other("Konversi gagal"))??;
    Ok(result.stdout)
}
fn ext(p: &str) -> String {
    Path::new(p)
        .extension()
        .unwrap_or_default()
        .to_string_lossy()
        .to_lowercase()
}
fn open(p: &str) -> io::Result<()> {
    let data = fs::read(p)?;
    let kind = ext(p);
    let raw = match kind.as_str() {
        "docx" => convert("docx", "html", &data)?,
        "txt" | "html" | "htm" => data,
        _ => return Err(io::Error::other("Pilih DOCX, HTML atau TXT")),
    };
    let s = std::str::from_utf8(&raw).map_err(io::Error::other)?;
    call(
        if kind == "txt" { 104 } else { 103 },
        if kind == "docx" { s.trim_end() } else { s },
    );
    call(
        105,
        if kind == "html" || kind == "htm" {
            p
        } else {
            ""
        },
    );
    Ok(())
}
fn save(as_new: bool) -> io::Result<bool> {
    let mut p = act(100);
    if p.is_empty() || as_new {
        p = act(102)
    }
    if p.is_empty() {
        return Ok(false);
    }
    let kind = ext(&p);
    let bytes = match kind.as_str() {
        "html" | "htm" => act(106).into_bytes(),
        "txt" => act(107).into_bytes(),
        "docx" => convert("html", "docx", semantic(&act(106)).as_bytes())?,
        _ => return Err(io::Error::other("Gunakan ekstensi .html, .txt atau .docx")),
    };
    let path = Path::new(&p);
    let tmp = path.with_file_name(format!(".lembar-{}.tmp", std::process::id()));
    let mut file = fs::File::create_new(&tmp)?;
    if let Err(e) = file
        .write_all(&bytes)
        .and_then(|_| file.sync_all())
        .and_then(|_| fs::rename(&tmp, path))
    {
        let _ = fs::remove_file(tmp);
        return Err(e);
    }
    if kind == "html" || kind == "htm" {
        call(105, &p);
    } else {
        call(
            110,
            "Salinan diekspor. Simpan HTML untuk mempertahankan format.",
        );
    }
    Ok(true)
}
fn dispatch(id: i32) -> io::Result<bool> {
    if matches!(id, 0 | 1 | 99) {
        match act(108).as_str() {
            "cancel" => return Ok(false),
            "save" => {
                if !save(false)? || act(111) == "dirty" {
                    return Ok(false);
                }
            }
            _ => {}
        }
    }
    match id {
        0 => {
            act(104);
            act(105);
        }
        1 => {
            let p = act(101);
            if !p.is_empty() {
                open(&p)?
            }
        }
        2 | 3 => return save(id == 3),
        99 => {}
        98 => {
            let s = act(107);
            call(
                109,
                &format!(
                    "{} kata     •     {} karakter",
                    s.split_whitespace().count(),
                    s.chars().count()
                ),
            );
        }
        _ => {
            act(id);
        }
    }
    Ok(true)
}
#[no_mangle]
pub extern "C" fn action(id: i32) -> bool {
    match dispatch(id) {
        Ok(v) => v,
        Err(e) => {
            call(112, &e.to_string());
            false
        }
    }
}
#[no_mangle]
pub extern "C" fn setup(path: S) {
    for (i, (label, key)) in [
        ("Baru", "Ctrl+N"),
        ("Buka", "Ctrl+O"),
        ("Simpan", "Ctrl+S"),
        ("Simpan sebagai…", "Ctrl+Shift+S"),
        ("Cetak / PDF", "Ctrl+P"),
        ("Urungkan", "Ctrl+Z"),
        ("Ulangi", "Ctrl+Y"),
        ("Cari", "Ctrl+F"),
        ("B", "Ctrl+B"),
        ("I", "Ctrl+I"),
        ("U", "Ctrl+U"),
        ("Warna", ""),
        ("Kiri", "Ctrl+L"),
        ("Tengah", "Ctrl+E"),
        ("Kanan", "Ctrl+R"),
        ("Rata", "Ctrl+J"),
        ("• Daftar", ""),
        ("1. Daftar", ""),
        ("Tabel", ""),
        ("−", "Ctrl+-"),
        ("+", "Ctrl++"),
    ]
    .iter()
    .enumerate()
    {
        unsafe {
            button(
                CString::new(*label).unwrap().as_ptr(),
                CString::new(*key).unwrap().as_ptr(),
                i as i32,
            )
        }
    }
    act(105);
    action(98);
    let p = unsafe { CStr::from_ptr(path) }.to_string_lossy();
    if !p.is_empty() {
        if let Err(e) = open(&p) {
            call(112, &e.to_string());
        }
    }
}
fn main() {
    let p = CString::new(std::env::args().nth(1).unwrap_or_default()).unwrap();
    std::process::exit(unsafe { run(p.as_ptr()) })
}

// QTextEdit emits flat spans for character runs. Pandoc expects semantic tags.
fn semantic(html: &str) -> String {
    let mut parts = html.split("<span ");
    let mut result = parts.next().unwrap_or_default().to_owned();
    for part in parts {
        if let Some((style, body)) = part.split_once('>') {
            if let Some((content, tail)) = body.split_once("</span>") {
                let mut run = content.to_owned();
                for (css, tag) in [
                    ("font-weight:600", "strong"),
                    ("font-weight:700", "strong"),
                    ("font-style:italic", "em"),
                    ("text-decoration: underline", "u"),
                ] {
                    if style.contains(css) {
                        run = format!("<{tag}>{run}</{tag}>");
                    }
                }
                result.push_str(&run);
                result.push_str(tail);
                continue;
            }
        }
        result.push_str("<span ");
        result.push_str(part);
    }
    result
}
#[test]
fn roundtrip() {
    let s =
        semantic(r#"<p><span style=" font-weight:600; font-style:italic;">Halo dunia</span></p>"#);
    let doc = convert("html", "docx", s.as_bytes()).unwrap();
    let html = String::from_utf8(convert("docx", "html", &doc).unwrap()).unwrap();
    assert!(html.contains("<strong>") && html.contains("<em>") && html.contains("Halo dunia"));
}
