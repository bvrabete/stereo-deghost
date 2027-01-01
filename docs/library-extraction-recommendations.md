# Extracting `libsgi` and `libdpx` from `3DProcess`

This document analyzes the existing SGI and DPX code in `3DProcess`, compares it against the open-source ecosystem, and outlines what is needed to extract two standalone, `libjpeg`-style open-source libraries: **`libsgi`** and **`libdpx`**.

---

## 1. Existing Open-Source Landscape

There are **no canonical, `libjpeg`-style system libraries** widely packaged in OS package managers under the names `libsgi` or `libdpx`, though existing open-source implementations exist:

| Format | Existing Lightweight / Standalone Options | Full-Suite Libraries |
| :--- | :--- | :--- |
| **SGI** (`.sgi`, `.rgb`, `.rgba`, `.bw`) | `stb_image.h` (read-only), Paul Bourke's `readrgb` (ANSI C) | OpenImageIO, FreeImage, DevIL, ImageMagick |
| **DPX** (SMPTE ST 268) | Patrick Palmer's `dpx` (BSD-3-Clause C++ library, used by OpenImageIO) | OpenImageIO, ImageMagick / GraphicsMagick, FFmpeg (`libavcodec`) |

There is room for clean, modern, lightweight standalone libraries—especially with a standard **C ABI** (`libjpeg` / `libpng` / `libtiff` style)—provided they offer complete format support and a clean API.

---

## 2. Current State of the Codebase

### What Already Exists

* **SGI header serialization (`Sgi.h`, `Sgi.cpp`):** Defines `SGI_HEADER` (512-byte IRIS header) with `operator<<` / `operator>>` and big-endian byte swapping.
* **DPX header serialization (`Dpx.h`, `Dpx.cpp`):** Defines the DPX V2.0 header structures (`DPX_FILE_HEADER`, `DPX_IMG_ELEMENT`, `DPX_IMG_INFO_HEADER`, `DPX_IMG_SRC_INFO_HEADER`, `DPX_FILM_INFO_HEADER`, `DPX_TV_INFO_HEADER`, `DPX_USER_DEF_HEADER`, `DPX_HEADER`) with `SDPX` / `XPDS` endianness detection and field-level byte swapping.
* **Endianness utility (`ByteEncoding.h`, `ByteEncoding.cpp`):** Provides `SystemByteEncoding` and `SwapBytes` templates/overloads.

### Gaps & Coupling to `main.cpp`

1. **Pixel I/O and bit packing live in `main.cpp`, not in the format classes:**
   * DPX 8/10/12/16-bit unpacking and 10/12-bit packing (`iePacking == 1`) are hardcoded in `main.cpp` (lines 904–1025 and 1213–1294).
   * SGI raw pixel reading and 16-bit byte swapping are in `main.cpp` (lines 1035–1072).
2. **Incomplete format coverage:**
   * **SGI:** Only uncompressed (`Storage == 0`) is supported; RLE compression (`Storage == 1`) is rejected in `Sgi.cpp` (lines 84–88). Additionally, SGI files store channels **planar** (one plane per channel), whereas `main.cpp` treats the buffer as interleaved (`bInterlaced = true`).
   * **DPX:** Only `iePacking == 1` for 10/12-bit and `ieImageElCount == 1` are handled. `iePacking == 0` (tightly packed) and `iePacking == 2`, RLE encoding (`ieEncoding == 1`), and multi-element DPX files are unsupported. Note also a bug in `main.cpp` (lines 676–677) where `ieDescriptor == 51 && ieDescriptor == 52` is always false and should be `||`.
3. **Hardcoded metadata and non-portable constructs:**
   * `Dpx.cpp` (lines 15–67) hardcodes `"Raw2DPX program"`, `"Palomar"`, `"(C) Blaxoft"`, a fixed `2002:12:06:08:00:12Z` timestamp, and MSVC-specific `sprintf_s`.
   * Library code writes directly to `std::cerr` and mutates `ios::failbit` instead of returning structured error codes.
   * `Sgi.h` (line 32) places `using namespace std;` in a public header.
   * `ByteEncoding.h` (lines 52–76) uses the `register` keyword (removed in C++17).
   * Both `Sgi` and `Dpx` depend on `SystemByteEncoding` (`ByteEncoding.cpp`); splitting them into two independent libraries requires removing this shared link-time symbol.

---

## 3. Recommendations for Creating `libsgi` and `libdpx`

### 1. Design a `libjpeg`-Style C99/C11 Public ABI

* Expose pure C headers (`sgi.h` and `dpx.h` with `extern "C"` guards) using opaque context structs, explicit error enums, and `FILE*` / memory-buffer / custom I/O callback functions.
* Avoid `std::iostream`, `std::cerr`, and exceptions across the library boundary.
* Optionally provide thin header-only C++ wrappers on top of the C ABI. This ensures compatibility with C, C++, Python (`ctypes`/`cffi`), Rust, and Go.

### 2. Move Pixel Encoding/Decoding into the Libraries

* **`libsgi`:**
  * Implement RLE (`Storage == 1`) decompression and compression.
  * Handle planar-to-interleaved (and interleaved-to-planar) channel conversion cleanly.
  * Support both 1-byte (`BPC == 1`) and 2-byte (`BPC == 2`) big-endian samples.
* **`libdpx`:**
  * Implement 8, 10, 12, and 16-bit packing and unpacking for `iePacking == 0`, `1`, and `2`.
  * Support multi-element DPX (`ihImageElCount` up to 8) and fix descriptor handling (`50` RGB, `51` RGBA, `52` ABGR, grayscale, etc.).
  * Remove hardcoded creator/project/copyright/date defaults from `InitHeader` and expose metadata setters instead.

### 3. Decouple On-Disk Layout from In-Memory Structs

* Avoid `#pragma pack(push, 1)` coupled with `reinterpret_cast<char*>(&first_member)` and `m_nDataSize` (as currently done in `Sgi.h` and `Dpx.h`).
* Serialize and deserialize header fields explicitly to/from fixed-size byte buffers (`uint8_t[512]` for SGI; fixed section buffers for DPX) so struct padding and compiler differences cannot cause subtle bugs.

### 4. Eliminate Shared `ByteEncoding` Dependency

* Replace `ByteEncoding.h` / `ByteEncoding.cpp` with small, `static inline` internal endianness helpers inside each library (or `std::endian` / compiler intrinsics if targeting C++20 internally) so `libsgi` and `libdpx` have zero symbol collisions when linked into the same binary.

### 5. Standardize Build, Packaging, Testing, and Licensing

* **Build system:** Use CMake to build both static and shared libraries, export CMake config targets, and generate `libsgi.pc` / `libdpx.pc` `pkg-config` files.
* **Testing:** Add unit and round-trip tests (read -> modify -> write -> read) using reference `.sgi` (uncompressed & RLE, 8/16-bit, 1/3/4 channels) and `.dpx` (BE/LE, 8/10/12/16-bit, packing modes) fixtures.
* **License:** Choose a permissive license standard for C media libraries (MIT, BSD-3-Clause, or Zlib) and add a `LICENSE` file to each repository.
