# Changelog

This file lists every change to DeepSkyFits (library `DSTfits`) since v1.2.1, newest first. Versions are listed from the latest down, and so are the commits within each version. Merge commits are left out. Each entry gives the commit's short hash and date. Changes that break compatibility with earlier versions are marked **breaking**.

Full diff since the last release: https://gitlab.in2p3.fr/deepskyproject/deepskyfits/-/compare/v1.2.1...v1.5.2

## [v1.5.2]: 2026-12-12

- `4088c8d` 2026-12-12: FITSimg scalar operators are compiled once per storage type (merge request !27).
  - The loops of `operator+=`, `-=`, `*=` and `/=` with a scalar operand moved out of `FITSimg.h` into per-type kernels (`ScalarAdd`, `ScalarSub`, `ScalarMul`, `ScalarDiv`). These are defined in `FITSimg.cxx` and emitted by the explicit `FITSimg<T>` instantiations. The header operators now only convert the operand and call the kernel.
  - `FITScube::ForEachChunk` is no longer a template. It takes a function pointer (`ChunkFunction`) and a context, and is compiled once in `FITSimg.cxx` instead of in every translation unit that includes `FITSimg.h`.
  - New `time-trace` CMake preset and `DST_TIME_TRACE` option, which profile with Clang how long `FITSimg.cxx`, `FITSmanager.cxx` and `gTest_FitsImage.cxx` take to compile (`-ftime-trace`, `-ftime-report`, `-fproc-stat-report`). They also time the links of `DSTfits` and `gTest_FitsImage`. The output goes to `build-time-trace/`.
- `1004671` 2026-12-11: CI: the build job is configured with `-O0` and without link-time optimisation, and builds with 2 parallel jobs, so that the CI worker completes the build.
- `2337605` 2026-12-11: CI: the build runs with `--verbose` on a single job.
- `a9189c5` 2026-12-09: Fixed a misleading-indentation warning in `FITScolumn<uint16Vector>::write` (`FITStable.cxx`). Behaviour is unchanged.
- `797e081` 2026-12-09: Fixed a misleading-indentation warning in `FITScolumn<int8Vector>::write` (`FITStable.cxx`). Behaviour is unchanged.
- `e861f5d` 2026-12-09: CI: build parallelism reduced to 4.
- `0f8b168` 2026-12-03: CI: build parallelism raised to 16.
- `3738b22` 2026-12-03: CI: the script timeout is now 4 h, build parallelism is 8, and build artefacts are kept for 8 h.
- `5e8d2fa` 2026-12-02: Image arithmetic is now faster, multi-threaded and well defined.
  - `+=`, `-=`, `*=` and `/=` of `FITSimg<T>`, whether the operand is a scalar, a `std::valarray` or an image, now run as branchless loops that the compiler vectorises.
  - Above a pixel count, these loops are split over `hardware_concurrency()` threads:
    - `ScalarParallelThreshold()` applies to scalar operands (default 2^23 pixels, about 2900×2900).
    - `ArrayParallelThreshold()` applies to array and image operands (default 2^20 pixels, about 1024×1024).
    - Both can be changed for the whole process with `SetScalarParallelThreshold()` and `SetArrayParallelThreshold()`. A value of 0 forces the threaded path, `SIZE_MAX` disables it.
  - A floating-point operand applied to an integer image is rounded to nearest, with halves rounded away from zero (`-2.7` → `-3`, `2.5` → `3`). Before, `x + 0.5` was truncated, which gave the wrong result for negative values, and array operands were simply truncated. **breaking**: integer images get different values.
  - Integer arithmetic wraps modulo 2^N, without undefined behaviour (`uint8` 250 + 10 = 4). This covers cases that used to be undefined, such as `uint16 × uint16` overflowing `int`, or `INT_MIN / -1`.
  - Division by zero:
    - Dividing by a scalar that becomes 0 once converted to the storage type (for example 0.4 on an integer image) now throws, as dividing by 0 already did.
    - Dividing by an array or an image masks the pixels whose divisor becomes 0 and leaves them unchanged. Before, an array divisor of 0 gave Inf/NaN on real images and crashed on integer images. **breaking**: the mask is updated.
  - The image-operand operators combine the two masks and compute the result in a single pass, without copying the other image's mask.
  - The error messages of `operator+=` and `operator-=` used to say `operator/=`.
  - New tests: 6 in `gTest_FitsImage` (`FITSimgOperators`), plus a disabled benchmark for tuning the thresholds.

## [v1.5.1]: 2026-11-27

- `840dd98` 2026-11-27: New `FITStable::fromCSV()`, and the CSV header is now one line.
  - `FITStable::fromCSV(std::istream&, char delimiter = ',')` builds a table from CSV in the layout `toCSV()` writes:
    - The first line holds the column names, each followed by ` [unit]` when the column has one.
    - Quoted fields follow the CSV rules (`""` is a quote inside a field).
    - Vector fields are written `{a;b;...}`.
    - An empty field or vector element is NULL.
    - Blank lines and lines starting with `#` are skipped.
  - Columns whose values are all numbers become double columns (`TFORM D`, NULL is NaN). All other columns become string columns. A vector column is as wide as its longest vector. The table stays in memory until `write()` is called.
  - `toCSV()` now writes its header as a single line, `name [unit]`, instead of a line of names followed by a line of units. **breaking**: scripts that read the old two-line header must be updated.
  - New tests in `gTest_tableHandling`, including the `toCSV()`/`fromCSV()` round trip.
- `4b2b6e1` 2026-11-23: The README now shows the DeepSkyFits logo.
- `104dbc3` 2026-11-21: `install` adds an unversioned `libwcs.a` symlink to `libwcs-8.5.a`, as WCSLIB's own `make install` does. Projects that look for `libwcs.a` (`find_library(NAMES wcs)`) now find the WCSLIB that DSTfits was built with rather than another version. The symlink is relative, so it survives moving the install tree.
- `3fd71ba` 2026-11-12: `WCSexception::what()` no longer crashes when it is given a CFITSIO status code (`BAD_OPTION`, `BAD_DIMEN`, ...). It used to look that code up in the WCSLIB message table; it now falls back to the `FITSexception` message. 2 new tests in `gTest_exception`.
- `d319e76` 2026-11-12: Build system refactoring.
  - CMake ≥ 3.24 is required (SuperNOVAS needs it). **breaking**
  - In-source builds are refused. **breaking**: you must build out of source. `cmake -P cmake/CleanInSourceBuild.cmake` removes what an earlier in-source build left in the sources.
  - New `CMakePresets.json` with three presets, for configure, build and test:
    - `default`: Release, in `build/`
    - `debug`: in `build-debug/`
    - `asan`: Debug + AddressSanitizer, in `build-asan/`
  - New options: `WITH_ASAN` and `BUILD_TESTS`. `WITH_DEBUG` is deprecated and now means Debug + AddressSanitizer. Setting `WCSLIB_TARBALL` to a local `wcslib-8.5.tar.bz2` builds without downloading it.
  - Build products moved: the library is in `build/lib`, the test executables in `build/bin`, and CFITSIO and WCSLIB in `build/external`. Link-time optimisation now applies to Release builds only.
  - Install now covers the DSTfits, CFITSIO, WCSLIB, Minuit2 and SuperNOVAS headers and libraries.
  - New virtual methods `FITScube::HasWorldCoordinates()`, `WorldAxisNames()` and `WorldAxisUnits()`. By default they read the FITS WCS (`CTYPEi`, `CUNITi`). An image with another kind of WCS, such as an ASDF image with a GWCS, can override them.
  - Tests run from the build directory and write their files to `build/testdata`. The per-platform output paths in the tests are removed.
  - CI now uses `buildpack-deps:trixie` (Debian 13) with clang and the same presets as workstations, and each job installs only the packages it needs.
  - The README build and test instructions are updated.
- `f9c49de` 2026-11-05: Every source file header now states the PolyForm Noncommercial 1.0.0 licence. `LICENSE.md` names DeepSkyFits and points to the licence text bundled in `LICENSES/`.
- `c59949c` 2026-11-05: The library version now follows the git tag.
  - `libDSTfits` gets `VERSION` (from the tag) and `SOVERSION` (the major number). A clone without a reachable tag, such as a shallow CI clone, stays unversioned and prints a warning.
  - A CMake package is installed (`DSTfitsConfig.cmake` and `DSTfitsConfigVersion.cmake`, compatibility `AnyNewerVersion`), so dependent projects can call `find_package(DSTfits 1.5 REQUIRED)` and link `DSTfits::DSTfits`.
  - `install` removes the versioned `libDSTfits` files left by earlier installs.

## [v1.5.0]: 2026-11-04

- `f16fd7f` 2026-11-04: Rows can be filtered from a string, and numbers and keyword types are now strict.
  - `FITStable::where(expression)` returns the `RowSet` matching an expression such as `(OBJNAME=~WD* || SCSID>0) && RA >= 10.5`:
    - Operators: `==` (or `=`), `!=`, `<`, `<=`, `>`, `>=`.
    - `=~` and `!~` match shell-style wildcards on string columns.
    - `&&` binds tighter than `||`. Parentheses group conditions, and quotes keep a value in one piece.
    - The value must fit the column type exactly. Hexadecimal is accepted.
  - `FITStable::computeColumn("NAME = expression")` adds a column computed from the others, in memory only:
    - Operators: `+ - * / ^`. Functions: `sqrt exp log log10 sin cos tan asin acos atan abs pow`.
    - Vector columns are computed element by element.
    - Complex columns are accepted only through `real()`, `img()`/`imag()`, `abs()` and `arg()`.
    - The result is a double column, or a vector of doubles.
  - New header `FITSnumeric.h`:
    - `parseDouble()` and `parseFloat()`: locale-independent replacements for `std::stod` and `std::stof`.
    - `parseInteger<T>()` and `parseWholeReal<T>()`: reject anything left over after the number, and report overflow.
    - `integerBase()` and `isHexNumber()`.
    - `formatReal()` and `formatFixed()`: locale-independent number formatting.
    - `ClassicLocaleScope`: makes a stream write numbers with `.` while the object lives.
  - Every number read or written uses `.` as the decimal point, whatever the C locale. This covers keywords, `toCSV()` and `SkyCoordinates::dump()`. Before, an application that set a comma-decimal locale (QApplication does) read `"0.5"` as 0.
  - Keyword values must now match their type. **breaking**
    - The `FITSkeyword` constructors, `setValue()` and `setType()` throw `FITSexception` when the value does not fit the type, for example `1.5` or `12abc` in an integer keyword, or a value out of range.
    - Writing such a keyword to a file throws `FITSexception(BAD_KEYCHAR)` instead of truncating the value.
    - New `FITSkeyword::unchecked()`, for keywords read from a file, which are never refused, and `FITSkeyword::validate()`.
  - Integer getters on a real-valued keyword return its integer part (`"1.5E+3"` → 1500 instead of 1) and print a warning when a fractional part is lost. **breaking**
  - Hexadecimal keyword values (`0x10`, `0x1.8p1`) are kept as strings, but the numeric getters can read them.
  - Keywords of unsigned types (`fByte`, `fUShort`, `fUInt`, `fULong`, `fULongLong`) and logical keywords are written with the matching CFITSIO type.
  - A `BZERO` written as a whole real (`32768.`, `2.147483648E9`) is read as an exact unsigned integer.
  - `BITPIX` set through the string overloads of `ValueForKey` is a signed integer again, because it is negative for real images. This was a regression in v1.4.0.
  - New tests: `gTest_numeric` (59, including runs under a comma-decimal locale, using `gTest_locale.h`) and many more in `gTest_tableHandling` for `where` and `computeColumn`. The README has examples of both.
- `9176b52` 2026-11-04: `FITSmanager::UpdateTable()` prints its "table will be deleted and replaced" message only when the verbose level includes `VERBOSE_BASIC`.
- `ed3f303` 2026-10-16: `DSL::unit` accepts a scale factor written directly against the symbol it scales (`10**-16erg/s/cm**2`).

## [v1.4.1]: 2026-10-05

- `7e6ad06` 2026-10-05: `FITScube` now uses the 0-based array convention for its WCS. `Rebin` keeps a correct WCS, and real keywords keep full precision.
  - `FITScube::WorldCoordinates*()` and `World2Pixel*()` take and return 0-based array coordinates (centre of the first pixel at 0.0) and convert to and from wcslib's 1-based FITS convention internally. Before, array indices were passed to wcslib unchanged, so one-way callers were off by one pixel. **breaking**: drop any manual ±1 correction. `FITSwcs` keeps the FITS convention.
  - `PixelIndex(std::vector<double>)` returns `Nelements()` for coordinates below −0.5 or NaN, instead of wrapping around in the `size_t` cast.
  - `AddLayer` writes `CRPIX3 = 1`, so `CRVAL3` is the value of the first layer. **breaking**
  - `Rebin` starts from the complete WCS (`FITSwcs::asFITShdu`). Before, `CTYPE` was lost, and every rebinned image fell back to a linear WCS, wrong by 1/cos(δ) in right ascension.
    - `CRPIXj` → `(CRPIXj − 0.5)/b_j + 0.5`, where `b_j` is the binning factor of axis j, and column j of `PC` or `CD` is scaled by `b_j`. `CDELT` is no longer scaled a second time.
    - SIP coefficients and `A_DMAX`/`B_DMAX` are rescaled. A warning is printed for `CPDIS`/`CQDIS` distortions, which are not rescaled.
  - `ValueForKey(key, double/float)` writes the shortest text that reads back exactly (15–17 or 6–9 significant digits). Before, `std::to_string` kept only 6 decimals and truncated `CD`, `PV`, `CRVAL` and similar values.
  - Tests: the new `WorldCoordinatesConvention` test, and `Test_RebinningWCS` is now checked to 1e-9 against the exact binned pixel centres.
- `289f1c6` 2026-09-25: The terms of a `DSL::unit` can be iterated with `find()`, `cbegin()` and `cend()`, using the new `const_iterator` and `unitTerm` types.

## [v1.4.0]: 2026-09-24

- `c2deb81` 2026-09-24: Physical units (branch `unitManager`).
  - New class `DSL::unit` (`FITSunit.h`) parses the FITS unit syntax (`.`, `*`, whitespace, `/`, `**n`, `^n`, `e-`, `e+`, scale factor `10**n`) and handles unit algebra:
    - Operators: `*=`, `/=`, `*`, `/`, `pow()`, `==`, `!=` and `dimensionless()`.
    - Terms whose exponents reach zero cancel.
    - `asString()` returns a canonical form.
    - Prefixes are not converted. A malformed unit throws.
  - `FITScube::GetUnit()` returns the image unit (from `BUNIT`), and `FITSform::asUnit()` returns a column unit.
  - New `FITShdu::Import(other, skip = {})` copies the keywords of another header. It skips the structural keywords and any keyword listed in `skip`.
  - Header card parsing:
    - A comment containing an apostrophe, or a `/` right after the closing quote, is no longer merged into the value.
    - Leading blanks inside a string value are kept.
    - A doubled `''` is read as one `'`.
  - `PCOUNT`, `GCOUNT` and `BZERO` read from a file are typed as unsigned 64-bit integers. `ValueForKey(key, size_t)` writes an unsigned keyword, so values such as the `BZERO = 2^63` of unsigned 64-bit images are accepted.
  - New tests: `gTest_unit`, plus additions to `gTest_hdu`.
- `f6c98f6` 2026-09-21: Saving a `FITStable` is now thread-safe. `FITSmanager::InsertTable()` and `UpdateTable()` hold one write lock from the HDU move to the end of the write (new private `MoveToHDU_unlocked()`) and refresh the HDU count afterwards. Before, the lock was released between the move and the write, so concurrent saves could interleave.
- `192fee1` 2026-09-18: `PCOUNT` and `GCOUNT` are always integers.
  - `PCOUNT`, `GCOUNT`, `BITPIX` and `NAXISn` set through the string overloads of `ValueForKey`, or copied with a header, are written as integers. A quoted value made the extension unreadable by CFITSIO.
  - A new keyword created with `ValueForKey(key, string, type, comment)` gets the requested type. Before, numeric keywords created this way were written as quoted strings.
  - New `SkyCoordinates::dump(std::ostream&, bool singleline = true)` writes a human-readable form of a position.

## [v1.3.0]: 2026-09-08

- `e72bc01` 2026-09-08: Celestial coordinate classes with frame and epoch conversion.
  - `SkyCoordinates` (alias `SkyCoord`) and the subclasses `EquatorialCoordinates`, `GalacticCoordinates` and `EclipticCoordinates`.
  - `CoordSystem`, and `CoordFrame` with the values `FK4`, `FK5`, `ICRS` and `HIPPARCOS`. A position carries parallax, radial velocity and epoch.
  - Conversions and helpers:
    - `toEquatorial()`, `toGalactic()` and `toEcliptic()` change the system, keeping the frame or rotating into another one.
    - `toICRS()`, `toFK5()` and `toFK4()` rotate into a frame.
    - `atEpoch()` takes a Julian date, `"J2026.7"` or a frame. `atCurrentEpoch()` moves to the current date.
    - Also `angularSeparation()`, `epochOf()`, `currentEpoch()`, and the static `convertFrame()`, whose right ascension is in hours.
  - SuperNOVAS is added as a submodule and supplies every constant and rotation matrix. **breaking**: run `git submodule update --init`.
  - Known limitations:
    - Proper motion is not carried into or out of the galactic and ecliptic systems.
    - Converting into or out of FK4 also moves the epoch.
    - An epoch round trip with a non-zero radial velocity leaves a residual below 1 mas.
    - `CoordSystem::UNDEFINED` equals `EQUATORIAL`.
  - New `gTest_SkyCoo`: 82 tests, with reference values from IAU/Hipparcos constants and Astropy. The README has a *SkyCoordinates* section, and the classes have Doxygen documentation.
- `8648e8b` 2026-08-11: `gTest_tableHandling`: the tolerance of the float statistics checks goes from 1e-6 to 1e-5, and the random seed changes, to avoid false failures.
- `f54b4d4` 2026-07-09: New `FITSmanager::GetHeader(const std::string& name)` finds an HDU by name, searching image HDUs, then binary tables, then ASCII tables. It throws `FITSexception` if none matches.
- `8df1cf5` 2026-07-09: New `FITSmanager::CurrentHDUindex()` returns the index of the current HDU.
- `60f3c72` 2026-06-16: Debug builds turn off link-time optimisation, which kept LLDB from resolving debug information on macOS. `WITH_DEBUG` reuses CFITSIO and WCSLIB if they are already built, instead of rebuilding them. VS Code build tasks are updated.
- `e568486` 2026-06-15: The `DSF::gGIT` version helper is now defined inside `namespace DSF` instead of after `using namespace DSF`. The version comparison test is fixed.
- `435854d` 2026-06-15: VS Code debugger launch configurations.
- `12dbad7` 2026-06-15: The README licence section now names PolyForm Noncommercial.
- `509c1b4` 2026-06-15: The licence changes from CC BY-NC 4.0 to PolyForm Noncommercial 1.0.0, whose full text is added in `LICENSES/`. Commercial use needs a separate licence from the author. **breaking** (licence)
- `343e24d` 2026-06-15: `.gitignore` ignores `cmake_*`.
- `8ea8a3b` 2026-06-15: `LICENSE.md` rewritten as a multi-licence (CC BY-NC 4.0 by default, commercial licence on request). `509c1b4` replaced it the same day.
- `93ac159` 2026-06-12: Tests pick their output paths from `CI_CIWORKER` rather than `__APPLE__`, and the CI configures with `-DCI_CIWORKER=ON`.
- `9b2bcad` 2026-06-01: Removed compiler warnings (member initialisation order in `FITSform`, an unused variable in `FITSmanager`). The mutable column iterator of `RowIterator` no longer returns a dangling reference: `std::any_cast` was applied to a temporary.

## [v1.2.1]: 2026-04-20

Previous release (`4bfb387b`), the baseline for this file.
