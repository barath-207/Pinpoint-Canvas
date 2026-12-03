# Pinpoint Canvas

A native C++20 / Qt 6 PDF reader with an infinite handwritten calculation canvas, designed for Fedora KDE and other Linux desktops.

> **Development status: early MVP scaffold.** The initial implementation provides the two-panel UI, local/remote PDF opening, a dotted infinite canvas, basic pen/eraser/undo, stroke persistence primitives, URL fragment parsing, single-instance URL handoff, and GitHub Actions CI/AppImage release workflows. It is not yet a feature-complete or verified 1:1 replica.

## Stack
- C++20
- Qt 6 Widgets, Qt PDF, Qt Network
- CMake
- QPdfView / QPdfDocument for PDF rendering
- QGraphicsView for the infinite canvas

## Fedora build
```bash
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel qt6-qtpdf-devel
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/pinpoint-canvas
```

## Open a linked PDF
```bash
./build/pinpoint-canvas 'https://resource.cdn.icai.org/89270bos-aps3012-int-p1.pdf#page=2&zoom=100,0,385'
```

The parser preserves `#page`, `zoom`, and coordinate fragments. Browser-coordinate parity must be validated against the PDF viewer used to create the link.

## External links
The desktop entry advertises HTTP/HTTPS scheme handling. Selecting Pinpoint Canvas as the system HTTP/HTTPS handler routes external links to the app, but also routes ordinary websites. Do not enable this until a safe browser fallback is configured. Some PDF readers handle links internally and bypass the desktop URL handler.

## Current limitations
- No verified XP-Pen pressure support yet.
- No page thumbnail strip or advanced PDF search/annotation tools yet.
- Named destinations and exact browser-coordinate parity are not fully verified.
- The non-PDF browser fallback is not implemented.
- AppImage workflow must pass GitHub Actions before publishing a stable release.

See `PROJECT_STATUS.md` for the implementation checklist. Push a `v*` tag to trigger the AppImage release workflow after CI passes.

## License
MIT.