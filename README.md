# Pinpoint Canvas

A native C++20 / Qt 6 PDF reader with an infinite handwritten calculation canvas, designed for Fedora KDE and other Linux desktops.

**Status: early MVP scaffold.** This is the first development source drop, not a feature-complete or verified production release.

## Current MVP
- Split PDF reader + cream dotted infinite canvas.
- Local PDF opening and remote PDF downloading from an incoming URL.
- Parses common `#page=N&zoom=percent,left,top` PDF fragments.
- Single-instance URL handoff.
- Mouse pen, eraser, colour, stroke widths, undo, panning and canvas zoom.
- Per-PDF stroke persistence and reading page/zoom restoration.
- CMake project, CI workflow and AppImage release workflow.

## Fedora build

```bash
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtpdf-devel
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/pinpoint-canvas
```

Package names may vary slightly by Fedora release. The application requires Qt 6 Widgets, Qt PDF and Qt PDF Widgets.

## Open a linked PDF directly

```bash
./build/pinpoint-canvas 'https://resource.cdn.icai.org/89270bos-aps3012-int-p1.pdf#page=2&zoom=100,0,385'
```

The URL fragment is parsed before downloading; fragments are not sent to the HTTP server. The page index is converted to Qt's zero-based page numbering. The current coordinate conversion is best-effort and has **not** yet been validated for browser-identical positioning across rotated pages, crop boxes, PDF producers or every viewer.

## External PDF-reader links on Linux

The desktop entry advertises HTTP/HTTPS scheme handling. Choosing Pinpoint Canvas as the system HTTP/HTTPS handler can route external links to it, but it also routes ordinary website links. **Do not set it as the system-wide default yet:** the non-PDF browser fallback is not implemented and could loop back into the application.

Some PDF readers handle links internally or apply their own link policy, bypassing the desktop URL handler. Those readers require a reader-specific "open with" action or integration.

## Not yet implemented / not yet verified

- Pixel-perfect reproduction of the supplied design reference.
- Page thumbnail strip, PDF text search, bookmarks and rich PDF annotations.
- XP-Pen pressure/tilt, tablet eraser and tablet-button support.
- Browser-identical deep-link coordinate parity and named destinations.
- Safe fallback to the user's previous browser for non-PDF HTTP/HTTPS links.
- Full PDF cache validation, duplicate filename handling and robust multi-question canvas regions.
- Successful build/runtime testing on Fedora KDE.
- Successful GitHub Actions CI and AppImage release.

See [PROJECT_STATUS.md](PROJECT_STATUS.md). Do not publish a stable release until CI passes and the sample ICAI deep link is compared against Brave/Chrome on Fedora KDE.

## AppImage release

After CI is green, create and push a version tag such as `v0.1.0`. The workflow in `.github/workflows/release.yml` builds an x86_64 AppImage and attaches it to a GitHub Release.

## License

MIT.
