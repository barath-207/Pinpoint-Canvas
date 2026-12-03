# Pinpoint Canvas

Pinpoint Canvas is a lightweight native C++20 / Qt 6 PDF workspace for studying: the PDF stays on the left and a separate, expansive handwritten workspace stays on the right.

> **Development status: preview / beta.** This build is suitable for testing the split-workspace workflow. It is not yet a fully verified replacement for a mature PDF annotator.

## What works in this build

- Side-by-side PDF reader and warm, distraction-free drawing canvas.
- Open local PDFs or pass a direct HTTP(S) PDF URL to the app.
- Parse common PDF fragments such as `#page=2&zoom=100,0,385` before downloading, then navigate to the requested page and best-effort position.
- Single-instance URL handoff, so a second launch sends the link to the existing window.
- Pen, eraser, colour picker, thin/thick strokes, undo, canvas pan and zoom.
- Automatic per-PDF workspace saving, plus save on close and restoration of the last reading page.
- Atomic workspace writes and URL-hash-based PDF cache filenames to avoid partial saves and same-name collisions.
- Keyboard shortcuts: Ctrl+O open, Ctrl+S save, Ctrl+Z undo.
- Dark navy application frame, icon-only toolbar and warm canvas.

## Known limitations

- Deep-link coordinates are best-effort. Exact pixel parity with Chromium/Brave has not been verified for every PDF crop box, rotation, zoom convention or PDF producer.
- This preview does not yet implement a thumbnail rail, PDF text search, bookmarks, text selection or rich PDF markup.
- XP-Pen pressure/tilt, tablet eraser and configurable tablet buttons have not been fully implemented or validated.
- Canvas drawings are stored separately from the PDF, not embedded into or exported as PDF annotations.
- The external URL handler is not safe to set as the global HTTP/HTTPS default until a non-PDF browser fallback is added. Some PDF readers also open links internally and may bypass desktop URL handlers.
- Fedora KDE runtime testing on multiple displays/tablet configurations is still required.

## Fedora KDE

The portable AppImage is the easiest route:

```bash
chmod +x Pinpoint-Canvas-x86_64.AppImage
./Pinpoint-Canvas-x86_64.AppImage
```

If the AppImage runtime asks for FUSE and it is not installed:

```bash
sudo dnf install fuse fuse-libs
```

You can also build from source:

```bash
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtpdf-devel
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
./build/pinpoint-canvas
```

Package names may vary slightly by Fedora release. The application requires Qt 6 Widgets, Network, PDF and PDF Widgets.

## Open a pinpointed PDF URL

```bash
./Pinpoint-Canvas-x86_64.AppImage 'https://resource.cdn.icai.org/89270bos-aps3012-int-p1.pdf#page=2&zoom=100,0,385'
```

The URL fragment is parsed locally and is not sent to the PDF server. Page numbering is converted to Qt's zero-based index. The coordinate conversion is best-effort, not guaranteed to match every browser PDF viewer exactly.

## Using links from another PDF reader

If your PDF reader offers **Open Link With…** or an external application action, select Pinpoint Canvas and pass the complete URL. For readers that delegate links to the desktop URL handler, you can test a per-user handler registration, but do not change your global HTTP/HTTPS default yet: ordinary websites are not routed to a configured fallback browser in this preview.

## Workspace storage

Workspace JSON files are saved under Qt's application-data directory in a `workspaces` folder. Each PDF gets its own workspace based on its local path. Downloaded PDFs are cached separately under Qt's cache directory.

## Build and release

GitHub Actions builds the Linux executable and x86_64 AppImage. Check the [Actions page](https://github.com/barath-207/Pinpoint-Canvas/actions) for the latest build. Releases are marked pre-release until the remaining limitations and Fedora hardware testing are complete.

## License

MIT.
