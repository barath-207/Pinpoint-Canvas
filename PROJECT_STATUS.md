# Project status

Current milestone: **preview / beta candidate**. GitHub Actions has successfully built an earlier AppImage revision. The latest source changes are being rebuilt and must pass before a release is published.

## Implemented

- Native C++20 / Qt 6 desktop shell with a dark split-workspace UI.
- PDF reader on the left and a separate cream infinite-style canvas on the right.
- Local PDF loading and direct HTTP(S) PDF URL downloading.
- Common `#page=N&zoom=percent,left,top` fragment parsing and best-effort page/position navigation.
- Single-instance IPC for incoming URL arguments.
- Mouse pen, eraser, colour, stroke width, undo, pan and zoom.
- Original stroke samples are preserved when saving/restoring curved strokes.
- Per-PDF workspace persistence, reading-page restoration and autosave on page changes/close.
- Atomic workspace/cache writes and collision-safe URL cache names.
- Icon-only toolbar and keyboard shortcuts.
- CMake, Linux CI and AppImage workflows.

## Not yet implemented or verified

- Pixel-perfect reproduction of the reference screenshot.
- Exact browser-identical deep-link coordinate mapping across PDF viewers, page rotations and crop boxes.
- XP-Pen pressure/tilt, tablet eraser and tablet-button support.
- PDF thumbnails, text search, bookmarks, text selection and rich PDF annotations.
- Canvas export/printing or embedding annotations into the source PDF.
- Safe browser fallback for ordinary non-PDF links when registered as an HTTP/HTTPS handler.
- Reliable interception of links in PDF readers that open links internally instead of using the desktop URL handler.
- Full Fedora KDE runtime testing, especially with the user's XP-Pen tablet.

## Release policy

Do not label this a stable 1.0 release until the latest CI and AppImage workflows pass and the user has tested the ICAI sample deep link and pen input on Fedora KDE. Preview releases should be marked as pre-releases and list these limitations clearly.
