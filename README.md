# GOALCRAPER

A modern, high-performance web scraper engineered in **C++23** specifically designed to catalog, track, and archive educational books from *NotesForProfessionals (Goalkicker)*.

The project bypasses heavy object-oriented abstractions, opting instead for compile-time string processing (`stx::ct`), zero-overhead RAII wrappers around low-level C libraries (`libcurl`, `libxml2`), and modern **C++23 Ranges** pipelines.

## Key Features

* **Zero-Cost Abstractions:** Extensive use of `consteval` and compile-time string evaluation to eliminate runtime overhead.
* **Modern Pipelines:** Data transformation and node filtering powered entirely by C++23 Ranges.
* **Low-Level Speed, High-Level Safety:** Direct bindings to `libcurl` and `libxml2` protected by modern C++ memory guards.

## Dependencies

Ensure you have a bleeding-edge compiler setup along with the required development libraries:

* **Build System:** `xmake` (>= 2.8.0)
* **Compilers:** `Clang` (>= 21.0) or `GCC` (>= 15.0)
* **Libraries:** `libcurl`, `libxml2`

## Getting Started

### 1. Configure the Toolchain
It is highly recommended to explicitly state your toolchain to ensure Clang/GCC resolve modern C++23 modules and builtin headers correctly:

```sh
# For Clang (Recommended)
xmake f --toolchain=clang -c -y

# For GCC
xmake f --toolchain=gcc -c -y

