# Security Policy

## Reporting a Vulnerability

Please report security issues privately by emailing **security@freesbee.dev** instead of opening a public issue.

Include a brief description of the problem, steps to reproduce it (or a minimal sample file), and the version of `freesbee-preview` you tested.

## Security Model

`freesbee-preview` opens untrusted image and PDF files from local storage and applies strict defensive boundaries:

- **Read-only operation:** `freesbee-preview` never modifies, overwrites, or deletes opened files on disk, and writes no temporary files when rendering images or PDF pages.
- **Local regular-file checks:** Only local regular files are opened (directories, FIFOs, device nodes, and remote URI schemes such as `http://`, `https://`, `ftp://`, `smb://`, or remote-host `file://` URLs dropped onto the window are rejected).
- **Decompression bomb & resource limits:**
  - Image files are capped at `128 MiB` on disk, decoding enforces `QImageReader::setAllocationLimit(256)` (`256 MiB` decoded pixel ceiling), and oversized images are scaled down during decode (`maxDimension = 8192`).
  - PDF files are capped at `512 MiB` on disk, page renders are clamped to `4096 × 4096` pixels and `400 DPI`, sidebar thumbnails are capped at `500` pages, and text search is bounded to `2,000` pages / `500` matches.
- **No PDF scripting or active content:** PDFs are rendered purely to static bitmaps via `poppler-qt6` (or `Qt6::Pdf`). JavaScript, launch actions, and external form submissions are never executed.
- **Untrusted metadata & filenames:** File names, paths, and PDF title/author metadata are sanitized (control characters and Unicode bidirectional overrides stripped) and rendered exclusively with `Text.PlainText` in QML to prevent markup injection.
- **Bounded directory scanning:** Sibling image discovery in the opened folder is capped at `2,000` entries and only inspects regular readable files whose format is supported by the active Qt image plugins.
- **External links & network isolation:** `freesbee-preview` never opens network sockets. External URL opening (the GitHub button in About) is restricted to valid `https://` URLs with a non-empty host, no embedded credentials, and no control characters.
