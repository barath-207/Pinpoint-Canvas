# Project status

## Migration milestone: Tauri 2 + PDF.js

The application shell is migrating from the earlier Qt 6 experiment to Tauri 2 with a TypeScript/Vite frontend and PDF.js renderer.

### Migration scope
- Home/library screen on launch with recent PDFs.
- Local PDFs via native file picker.
- Online PDF URLs downloaded through Rust to the application cache (CORS-independent).
- PDF page rendering, thumbnails, page navigation, zoom and text search.
- Per-document page/zoom restoration.
- Apple-inspired dark chrome and warm paper canvas.
- Per-document handwritten annotation persistence.
- GitHub Actions Linux packages: AppImage, DEB and RPM.

### Validation required
- GitHub Actions build and package generation.
- Runtime PDF rendering against the ICAI sample URL.
- Fedora KDE smoke test.
- XP-Pen tablet input and pressure behaviour.
- AppImage runtime dependencies and native file picker.
