# GOALCRAPER

A modern, high-performance web scraper engineered in **C++23** specifically designed to catalog, track, and archive educational books from *NotesForProfessionals (Goalkicker)*.

The project bypasses heavy object-oriented abstractions, opting instead for compile-time string processing (`stx::ct`), zero-overhead RAII wrappers around the `cpr` and `libxml2` libraries, and modern **C++23 Ranges** pipelines.

## Key Features

* **Zero-Cost Abstractions:** Extensive use of `consteval` and compile-time string evaluation to eliminate runtime overhead.
* **Modern Pipelines:** Data transformation and node filtering powered entirely by C++23 Ranges.
* **Low-Level Speed, High-Level Safety:** The network (`cpr`) and HTML (`libxml2`) layers protected by modern C++ memory guards.

## Dependencies

Ensure you have a bleeding-edge compiler setup along with the required development libraries:

* **Build System:** `xmake` (>= 2.8.0)
* **Compilers:** `Clang` (>= 21.0) or `GCC` (>= 15.0)
* **Libraries:** `cpr`, `libxml2` (plus `lbyte.stx`, fetched automatically by xmake)

## Getting Started

### 1. Configure the Toolchain
It is highly recommended to explicitly state your toolchain to ensure Clang/GCC resolve modern C++23 modules and builtin headers correctly:

```sh
# For Clang (Recommended)
xmake f --toolchain=clang -c -y

# For GCC
xmake f --toolchain=gcc -c -y
```

### 2. Build and Run

```sh
xmake
xmake run
```

The catalog is parsed from the index page and the PDFs are saved under `pdfs/`.

## Notes

* **Module map:** `goal.net` (HTTP via `cpr`) → `goal.html` (HTML/XPath via `libxml2` + `stx::ct`) → `goal.scrape` (catalog extraction) → `main`.
* **Lifetimes:** `goal::html::node` objects are non-owning views into a `goal::html::document`; the document must outlive them.
* **Atomic downloads:** content is written to `<name>.part` and renamed into place only on success, so failed or interrupted downloads never leave partial PDFs.
* **Single-page catalog:** links are expected to follow goalkicker's relative `...Book/` pattern; anything else is skipped instead of mangled.

