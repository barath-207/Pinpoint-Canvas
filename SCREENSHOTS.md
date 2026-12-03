# Pinpoint PDF screenshots

The release workflow launches Pinpoint on an Ubuntu GitHub Actions runner under Xvfb, opens a generated sample PDF, captures the full desktop window, and uploads `pinpoint-desktop.png` as the `Pinpoint-PDF-Screenshots` workflow artifact. The AppImage and screenshot artifact are built in the same runner job.
