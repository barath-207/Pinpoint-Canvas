# Project status

This is an early MVP source drop, not a verified production release.

## Implemented
- Native C++20 / Qt 6 desktop shell.
- PDF and infinite-canvas split workspace.
- Local PDF loading and remote PDF URL downloading.
- URL fragment parsing for page and zoom=percent,left,top.
- Single-instance IPC for incoming URL arguments.
- Mouse pen, eraser, colour, stroke width, undo, dotted canvas, pan and zoom.
- Per-PDF canvas stroke persistence and page/zoom restoration.
- CMake and Fedora build instructions.
- CI and AppImage release workflows.

## Not yet implemented or verified
- Pixel-perfect reproduction of the supplied screenshot.
- PDF thumbnails, text search, bookmarks and rich PDF annotations.
- XP-Pen pressure, tilt, eraser and tablet-button support.
- Browser-identical coordinate mapping across PDF viewers, rotations and crop boxes.
- Named destinations and complete PDF fragment specification.
- Safe fallback for ordinary web URLs when registered as the default HTTP/HTTPS handler.
- PDF reader internal external-link interception for apps that do not use the OS URL handler.
- Robust download caching, duplicate filename handling, offline source management and multi-question canvas regions.
- Successful Fedora compile/runtime test and GitHub Actions AppImage build.

Do not publish a stable release until CI passes and the sample ICAI deep-link is compared against Brave/Chrome on Fedora KDE.
