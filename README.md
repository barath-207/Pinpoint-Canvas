# Pinpoint Canvas

Pinpoint Canvas is a Tauri 2 + PDF.js study workspace for Linux. It opens to a library of recent PDFs, supports local files and online PDF URLs, and keeps a handwritten canvas beside the document.

## Architecture

- Desktop shell: Tauri 2 (Rust)
- Frontend: TypeScript + Vite
- PDF engine: Mozilla PDF.js (pdfjs-dist)
- Remote PDFs: downloaded by a native Rust command into the app cache, avoiding browser CORS restrictions
- Local PDFs: selected with the native file picker and read through the Tauri filesystem plugin
- Library and annotations: persisted in application WebView local storage
- Packages: AppImage, DEB and RPM built on GitHub Actions Ubuntu runners

## Development

Install Node.js 22, Rust stable, and Linux WebKitGTK development dependencies, then run:

    npm install
    npm run tauri dev

Build packages:

    npm run tauri build -- --bundles appimage,deb,rpm

## Opening documents

- Open PDF selects a local PDF.
- Open URL accepts a direct PDF URL.
- PDF fragments such as #page=40&zoom=100,0,341 are parsed before download and used as the initial reading destination.
- The Home library remembers recent documents and the last page and zoom for each.

## Notes

The study canvas supports pen, highlighter, marker, eraser, colour selection, undo and redo. Strokes are stored per document and restored when reopened. PDF files are never modified.

## Privacy

Local PDFs remain local. Online PDFs are downloaded to the application's cache for reliable PDF.js rendering. Documents are not uploaded to a Pinpoint Canvas server.

## Build status

Linux packages are produced by GitHub Actions. Releases remain preview builds until tested on Fedora KDE with local and ICAI-hosted PDFs and XP-Pen input.

## License

MIT.
