# Pinpoint Canvas v0.1.0-beta.1

This is the first public preview of Pinpoint Canvas, a native Qt PDF reader with a separate infinite-style handwritten study workspace.

## Included

- Split PDF + canvas workspace
- Local PDF and direct PDF URL opening
- Common page/zoom URL fragment support
- Single-instance URL handoff
- Pen, eraser, colour, stroke sizes, undo, pan and zoom
- Per-PDF workspace save/restore
- Icon toolbar and dark/warm visual theme
- Fedora x86_64 AppImage

## Important preview limitations

- PDF fragment coordinate matching is best-effort, not guaranteed pixel-identical to Chromium/Brave.
- XP-Pen pressure/tilt and tablet eraser/button support are not yet verified.
- Drawings are stored in a separate workspace and are not embedded into the PDF.
- Global HTTP/HTTPS handler registration is not recommended until ordinary website links can be routed safely to the user's browser.
- Please test with copies of important study PDFs and keep backups of workspace data.

This is a pre-release for early Fedora KDE testing, not a stable 1.0 release.
