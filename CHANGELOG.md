# Changelog

## Unreleased

- Build: built as C++20 (C++17 before), the standard Freesbee and its apps
  follow.

## 0.45.0

- New: first public release of Preview (`freesbee-preview`):
  - Unified image and PDF viewer built on `Freesbee.UI` with light and dark themes.
  - Image viewing for PNG, JPEG, WebP, GIF, BMP, TIFF, SVG, and PNM with EXIF orientation, zoom/fit, 90° rotation, sibling folder thumbnail strip, full screen, and document info dialog.
  - PDF viewing via `poppler-qt6` (with `Qt6::Pdf` fallback), including page thumbnails, zoom, rotation, and `Ctrl+F` text search with highlighted matches.
  - Drag-and-drop opening, native Freesbee `FileChooser`, offline `--demo` / `--demo-pdf` modes, Brazilian Portuguese (`pt_BR`) translation, and `F1` Help documentation in English and Portuguese.
