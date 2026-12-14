<p align="center">
  <img src="DeepSkyFitsLogo.png" alt="DeepSkySys" width="300">
</p>

# DeepSkyFits

A C++ library for reading, writing, and manipulating FITS images and tables, built on CFITSIO and WCSLIB, with optional GTest-based tests and Doxygen documentation.

- Repo: https://gitlab.in2p3.fr/deepskyproject/deepskyfits.git
- Wiki: https://gitlab.in2p3.fr/deepskyproject/deepskyfits/-/wikis/home
- C++ Standard: prefers C++23/20, falls back to C++17 (as configured by CMake)
- Platforms: Linux and macOS

--------------------------------------------------------------------------------

## Get the project

Clone with submodules (cfitsio, Minuit2, SuperNOVAS, googletest, doxygen-awesome-css):

- Recommended:

  `git clone --recurse-submodules https://gitlab.in2p3.fr/deepskyproject/deepskyfits.git`
- If already cloned:

  `git submodule update --init --recursive`

--------------------------------------------------------------------------------

## Build and install

### Prerequisites:
- CMake ≥ 3.24 (required by SuperNOVAS)
- C and C++ compilers supporting C99 and C++23/20/17, respectively
- GNU make: the CFITSIO and WCSLIB builds use it even when CMake generates for Ninja
- zlib, bzip2, libcurl and GSL, with their development headers
- Internet access during the build, to download the WCSLIB tarball and, when the tests are built, the test data
- Optional: Doxygen and Graphviz, for the API documentation (target `doc`)

On Debian or Ubuntu:
```
sudo apt install build-essential cmake zlib1g-dev libbz2-dev libcurl4-openssl-dev libgsl-dev
```
On macOS, zlib, bzip2 and libcurl come with the Xcode Command Line Tools, and the rest with Homebrew:
```
brew install cmake gsl
```

### Notes about dependencies:
CFITSIO, WCSLIB and SuperNOVAS are built as static libraries and absorbed into the shared libDSTfits; Minuit2 is built as a shared library of its own. None of them has to be installed on the system beforehand, but each one has its own dependencies, which are listed below and are all covered by the prerequisites above.

- *CFITSIO* 4.6.3 comes from the `cfitsio` submodule and is built by its autotools `configure`, through ExternalProject_Add. It needs a C compiler, make and zlib. bzip2 support is enabled (`--with-bzip2`), and libcurl, found through `curl-config`, gives access to remote files over http, https and ftp; CFITSIO builds without that access when curl is missing.
- *WCSLIB* 8.5 is downloaded from the ATNF site, its SHA-256 checksum is verified, and it is built by its autotools `configure`, through ExternalProject_Add. Pass `-DWCSLIB_TARBALL=/path/wcslib-8.5.tar.bz2` to build offline. It needs an ANSI C compiler and GNU make, and it is configured against the CFITSIO built just before, which its `fitshdr` utility uses. flex is optional, since the tarball ships pre-generated sources, and PGPLOT is not used.
- *Minuit2* 6.24/00, in its standalone version, comes from the `Minuit2` submodule. It is installed as a shared library because the other DeepSky projects link it. It needs a C++11 compiler and CMake; its OpenMP and MPI options stay off.
- *SuperNOVAS* 1.7.2 is required: it performs the coordinate transformations of the `SkyCoordinates` classes. It comes from the `SuperNOVAS` submodule and is built with CMake, together with its C++ API `libsupernovas++`. It needs a C99 compiler, a C++17 compiler for the C++ API, CMake ≥ 3.24, the math library and libcurl, which it uses to fetch the Earth-orientation parameters from IERS. Its CALCEPH and CSPICE ephemeris plugins stay off.
- *GoogleTest* 1.16.0 comes from the `googletest` submodule and is built only when the tests are (`BUILD_TESTS=ON`, the default). It needs a C++14 compiler and CMake ≥ 3.16.
- *GSL* is taken from the system (`find_package(GSL REQUIRED)`) and is linked by libDSTfits itself.
- *Doxygen* is optional (target `doc`). The documentation draws its diagrams with Graphviz, takes its style from the `doxygen-awesome-css` submodule, and expects MathJax 2 in a `mathjax/` folder next to the HTML pages to render formulas (the CI installs it with npm).

### Basic build:
Everything is built out of source: configuring in the source directory (`cmake .`) is refused.
```
cmake --preset default        # Release, in build/      (or: cmake -B build)
cmake --build build -j
```
Other presets: `debug` (Debug, in `build-debug/`) and `asan` (Debug + AddressSanitizer, in `build-asan/`):
```
cmake --preset asan
cmake --build --preset asan -j
```
Options: `-DCMAKE_INSTALL_PREFIX=/desired/prefix` (default: `$DeepSkyROOT`, or the parent directory),
`-DWITH_ASAN=ON`, `-DBUILD_TESTS=OFF`. `-DWITH_DEBUG=ON` is deprecated: it means Debug + AddressSanitizer.

Former in-source builds left files in the sources (CMakeCache.txt, `include/cfitsio`, `lib/`, ...);
remove them once with `cmake -P cmake/CleanInSourceBuild.cmake`.

### Install (optional):
```
cmake --build build --target install
```

What CMake does:
- Picks the highest supported C++ standard (23→20→17)
- **Builds** internal static *CFITSIO* and *WCSLIB* (no system CFITSIO needed) in `build/external`
- Produces the shared library **libDSTfits** in `build/lib` and the test executables in `build/bin`
- Installs the DSTfits, CFITSIO, WCSLIB, Minuit2 and superNOVAS headers and libraries, and a CMake package (`find_package(DSTfits)`)

--------------------------------------------------------------------------------

## Test the installation

Tests are based on GoogleTest and come with automated test data download.

- Build tests (already done with the regular build)
- Run tests:
  - `ctest --preset default` (or `asan`, `debug`), or from the build dir: `ctest` / `ctest -V` for verbose
- Notes:
  - The tests run from the build directory; their data and output files are in `build/testdata`
  - A custom target testdata fetches sample FITS files; test executables depend on it
  - The wcslib *tofits* utility writes `testdata/DSS.fits` for the WCS tests

--------------------------------------------------------------------------------

## Documentation

The user documentation of DeepSkyFits is its [wiki](https://gitlab.in2p3.fr/deepskyproject/deepskyfits/-/wikis/home), whose home page is this README. Each group of classes has a page there that explains its concepts and gives worked examples; the sections below summarise these pages and link to them.

### Architecture
The library reads an HDU once into memory, processes it there and writes it back explicitly. The [Architecture](https://gitlab.in2p3.fr/deepskyproject/deepskyfits/-/wikis/Architecture) page describes this pattern, the roles of the classes, and the conventions they all share on pixel indices, the pixel mask, types, errors and threads.

### FITSmanager: files and HDUs
`FITSmanager` is the entry point of the library. It opens or creates a FITS file, moves between its HDUs, reads their headers, images and tables, and writes new or updated HDUs back to the file. See [FITSmanager](https://gitlab.in2p3.fr/deepskyproject/deepskyfits/-/wikis/FITSmanager).

### FITShdu: headers and keywords
`FITShdu` holds the header of one HDU as a dictionary of typed `FITSkeyword` objects, which are read, set and written through it. See [FITShdu](https://gitlab.in2p3.fr/deepskyproject/deepskyfits/-/wikis/FITShdu).

### FITSimg: images and data cubes
`FITScube` and its typed implementation `FITSimg<T>` hold an N-dimensional image in memory together with its header, its pixel mask and its WCS. They provide arithmetic, statistics, extraction of layers and windows, and rebinning, and every operation skips the masked pixels. See [FITSimg](https://gitlab.in2p3.fr/deepskyproject/deepskyfits/-/wikis/FITSimg).

### FITStable: binary and ASCII tables
`FITStable` holds an ASCII or binary table in memory as a list of typed columns, `FITScolumn<T>`, each described by a `FITSform`. Tables are read from a file, built column by column or row by row, sorted, and written to FITS or CSV files. See [FITStable](https://gitlab.in2p3.fr/deepskyproject/deepskyfits/-/wikis/FITStable).

### Table selection
A `RowSet` holds the rows of a table that satisfy conditions on column values, written with a builder (`select`), comparison operators (`filter`), a text expression (`where`) or a computed column (`computeColumn`). `ColumnView<T>` and `ColumnHandle` then read or modify a column on the selected rows only. See [Table selection](https://gitlab.in2p3.fr/deepskyproject/deepskyfits/-/wikis/Table-selection).

### FITSwcs: world coordinate systems
`FITSwcs` wraps WCSLIB. It converts pixel coordinates into world coordinates and back, writes the WCS as header keywords, changes the celestial system, and keeps the WCS of a sub-image consistent with its parent. See [FITSwcs](https://gitlab.in2p3.fr/deepskyproject/deepskyfits/-/wikis/FITSwcs).

### SkyCoordinates: positions on the sky
`EquatorialCoordinates`, `GalacticCoordinates` and `EclipticCoordinates` describe the position of an object with its proper motion, parallax, radial velocity and epoch. Through SuperNOVAS, they convert a position between systems and reference frames and move a star to another epoch. See [SkyCoordinates](https://gitlab.in2p3.fr/deepskyproject/deepskyfits/-/wikis/SkyCoordinates).

### Units and utilities
The class `unit` parses the physical units written in the FITS syntax and derives the unit of a combined quantity; see [Units](https://gitlab.in2p3.fr/deepskyproject/deepskyfits/-/wikis/Units). The [Utilities](https://gitlab.in2p3.fr/deepskyproject/deepskyfits/-/wikis/Utilities) page covers errors and warnings, locale-independent numbers, percentiles, messages, data types and storage, the CFITSIO lock, and the version of the library.

--------------------------------------------------------------------------------

# C++ API reference

The API reference generated by Doxygen is published at https://deepskyfits-4be303.pages.in2p3.fr/. The wiki page [API reference](https://gitlab.in2p3.fr/deepskyproject/deepskyfits/-/wikis/API-reference) lists its entry points and its classes by topic.

--------------------------------------------------------------------------------

# License
Licensed under the [PolyForm Noncommercial License 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0/): free for noncommercial use. Commercial use requires a separate licence from the author. See [LICENSE.md](LICENSE.md).
