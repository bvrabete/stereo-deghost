# stereo-deghost

Stereoscopic (left/right) crosstalk compensation ("deghosting") tool for SGI (`.sgi`, `.rgb`, `.rgba`, `.bw`) and DPX (`.dpx`) image sequences, built in modern C++20 on top of [`libsgi`](../libsgi) and [`libdpx`](../libdpx).

## The Problem: Stereoscopic Crosstalk (Ghosting)

In stereoscopic 3D projection and display systems (polarized, active shutter, or anaglyph), imperfect optical or electronic separation between the left and right channels causes a fraction of one eye's image to leak into the other eye. This appears as faint double-edges or "ghosts" around high-contrast subjects, causing visual discomfort and degrading depth perception.

## The Solution: Gamma-Linearized Crosstalk Subtraction

Because light intensity adds linearly in the physical world (and in the eye/projector), crosstalk compensation must be performed in **linear light space** rather than gamma-encoded pixel space:

**1. Linearize:** Convert encoded left and right pixel values to linear light using the target display's gamma:

$$
L_{\mathrm{lin}} = L^{\gamma}, \quad R_{\mathrm{lin}} = R^{\gamma}
$$

**2. Compensate:** Subtract the weighted opposite-eye leakage per channel (clamped to zero):

$$
L'_{\mathrm{lin}} = \max(0, L_{\mathrm{lin}} - w \cdot R_{\mathrm{lin}}), \quad R'_{\mathrm{lin}} = \max(0, R_{\mathrm{lin}} - w \cdot L_{\mathrm{lin}})
$$

A single uniform weight $w$ or per-channel weights $(w_r, w_g, w_b)$ can be supplied to account for wavelength-dependent leakage in filters or polarizers.

**3. Re-encode:** Convert the compensated linear values back to gamma space:

$$
L' = (L'_{\mathrm{lin}})^{1/\gamma}, \quad R' = (R'_{\mathrm{lin}})^{1/\gamma}
$$

## Features

- **SGI support via `libsgi`:** 8-bit and 16-bit, uncompressed and RLE-compressed
- **DPX support via `libdpx`:** 8-bit, 10-bit, 12-bit, and 16-bit, big-endian (`SDPX`) and little-endian (`XPDS`), packing modes 0/1/2
- **Per-channel or uniform weighting:** Supports 1 global weight or 3 RGB weights
- **Cross-platform:** Uses C++20 `std::filesystem` for `_l`/`_r` file pairing on Linux, macOS, and Windows

## Build & Test

`CMakeLists.txt` locates `libsgi` and `libdpx` via `find_package`, falls back to sibling directories (`../libsgi` and `../libdpx`), or fetches tagged releases (`v1.1.0`) automatically via CMake `FetchContent`.

```bash
cmake -B build
cmake --build build
./build/test_stereo_deghost
```

## Usage

```bash
stereo-deghost -i <pattern_or_files> -g <gamma> -f <w_r [w_g w_b]> [options]
```

### Options

| Flag | Long Flag | Description |
| :--- | :--- | :--- |
| `-i` | `--input <pattern\|files...>` | Input file pattern (e.g. `./In/File_*.sgi`) or file list |
| `-g` | `--gamma <value>` | Gamma value (e.g. `2.3`; `1.0` = linear) |
| `-f` | `--weight <r [g b]>` | Crosstalk weight factor (1 value or 3 RGB values) |
| `-o` | `--out-dir <dir>` | Output directory for both left and right files |
| `-ol` | `--out-left <dir>` | Output directory for left files |
| `-or` | `--out-right <dir>` | Output directory for right files |
| | `--out-bits <8\|10\|12\|16>` | Override output bit depth (default: preserve input) |
| `-V` | `--version` | Show version information |
| `-h` | `--help` | Show help message |

### Examples

```bash
# Process SGI sequence in ./In with gamma 2.3 and uniform weight 0.03
stereo-deghost -i "./In/File_*.sgi" -g 2.3 -f 0.03 -o ./Out

# Process DPX sequence with per-channel weights and promote 10-bit to 12-bit output
stereo-deghost --input "./In/Shot_*.dpx" --gamma 2.2 --weight 0.03 0.04 0.02 --out-bits 12 --out-dir ./Out
```
