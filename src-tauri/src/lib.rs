use sha2::{Digest, Sha256};
use std::{fs, io::Write};
use tauri::Manager;

#[tauri::command]
async fn cache_remote_pdf(app: tauri::AppHandle, url: String) -> Result<String, String> {
    let parsed = reqwest::Url::parse(&url).map_err(|e| format!("Invalid URL: {e}"))?;
    if !matches!(parsed.scheme(), "http" | "https") { return Err("Only HTTP and HTTPS PDF links are supported.".into()); }
    let response = reqwest::Client::new().get(parsed.clone()).header(reqwest::header::USER_AGENT, "PinpointCanvas/0.2").send().await.map_err(|e| format!("Could not download PDF: {e}"))?.error_for_status().map_err(|e| format!("PDF server returned an error: {e}"))?;
    let content_type = response.headers().get(reqwest::header::CONTENT_TYPE).and_then(|v| v.to_str().ok()).unwrap_or("").to_string();
    let bytes = response.bytes().await.map_err(|e| format!("Download failed: {e}"))?;
    if bytes.len() < 5 || !bytes.starts_with(b"%PDF-") { return Err(format!("The URL did not return a valid PDF (content type: {}).", content_type)); }
    if bytes.len() > 300 * 1024 * 1024 { return Err("PDF exceeds the 300 MB safety limit.".into()); }
    let mut hasher = Sha256::new(); hasher.update(url.as_bytes()); let key = hex::encode(hasher.finalize());
    let dir = app.path().app_cache_dir().map_err(|e| e.to_string())?.join("pdfs");
    fs::create_dir_all(&dir).map_err(|e| e.to_string())?;
    let path = dir.join(format!("{key}.pdf"));
    let mut file = fs::File::create(&path).map_err(|e| e.to_string())?; file.write_all(&bytes).map_err(|e| e.to_string())?;
    Ok(path.to_string_lossy().to_string())
}

pub fn run() {
    tauri::Builder::default().plugin(tauri_plugin_dialog::init()).plugin(tauri_plugin_fs::init()).invoke_handler(tauri::generate_handler![cache_remote_pdf]).run(tauri::generate_context!()).expect("error while running Pinpoint Canvas");
}
