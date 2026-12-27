# Preview

Fast, lightweight image and PDF viewer for the [Freesbee](https://github.com/freesbee-desktop/freesbee) desktop.

![Preview screenshot](docs/screenshots/preview.png)

## Features

- **Images:** opens PNG, JPEG, GIF, BMP, SVG (plus WebP/TIFF when `qt6-imageformats` is installed) with EXIF auto-orientation, smooth zoom (`Ctrl++`/`Ctrl+-`/`Ctrl+0`/Fit), 90° rotation, folder thumbnail strip, full screen (`F11`), and file metadata (`Ctrl+I`).
- **PDF documents:** renders crisp HiDPI pages with a page thumbnail sidebar, zoom, rotation, and full-document text search (`Ctrl+F`) with highlighted matches. Uses lightweight `poppler-qt6` on FreeBSD/Linux (with automatic fallback to `Qt6::Pdf` when available).
- **Drag and drop:** drop any supported local image or PDF onto the window, or open files directly from File Manager (`MimeType` registered in `freesbee-preview.desktop`).
- **Desktop integration:** built on `Freesbee.UI`, follows light and dark themes, ships with `pt_BR` translations, and opens integrated `F1` Help documentation.

## Building

### FreeBSD 15.1

```sh
pkg install cmake ninja git pkgconf qt6-base qt6-declarative qt6-tools poppler-qt6
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

To build against local checkouts of Freesbee and Mahina:

```sh
cmake -B build -G Ninja \
  -DFETCHCONTENT_SOURCE_DIR_FREESBEE=/path/to/freesbee \
  -DFETCHCONTENT_SOURCE_DIR_MAHINA=/path/to/mahina
cmake --build build
```

## Usage

```sh
./build/freesbee-preview photo.png         # Open an image (and browse sibling images)
./build/freesbee-preview handbook.pdf      # Open a PDF document
./build/freesbee-preview --demo            # Sample offline image gallery
./build/freesbee-preview --demo-pdf --dark # Sample offline PDF in dark mode
```

## Shortcuts

- `Ctrl+O` — Open image or PDF
- `Ctrl+I` — Document info
- `Ctrl++` / `Ctrl+-` / `Ctrl+0` / `Ctrl+9` — Zoom in / out / 100% / Fit
- `Ctrl+L` / `Ctrl+R` — Rotate left / right
- `Ctrl+F` — Find text in PDF
- `Ctrl+B` — Toggle thumbnail sidebar
- `Left` / `Right` — Previous / next image or page
- `F11` — Full screen
- `F1` — Open Help
- `Ctrl+Q` — Quit

## Security

> [!IMPORTANT]
> Please do not report security problems in public issues: email
> security@freesbee.dev instead. See [SECURITY.md](SECURITY.md).

## License

BSD-2-Clause. See [LICENSE](LICENSE).
