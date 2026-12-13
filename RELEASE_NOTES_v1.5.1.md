# DeepSkyFits v1.5.1

Released 2026-11-27. This note covers every change since the previous release, **v1.2.1** (`4bfb387b`, 2026-04-20): 45 commits, including the intermediate tags v1.3.0, v1.4.0, v1.4.1 and v1.5.0, which were not released separately.

Full diff: https://gitlab.in2p3.fr/deepskyproject/deepskyfits/-/compare/v1.2.1...v1.5.1

## Highlights

- Celestial coordinates: `SkyCoordinates` and its equatorial, galactic and ecliptic subclasses convert between systems and between the FK4, FK5, ICRS and HIPPARCOS frames, and propagate proper motion to any epoch. They use SuperNOVAS, now a submodule.
- Physical units: the new `DSL::unit` class parses FITS unit strings and handles unit algebra (`e-/s` × `erg/e-` gives `erg/s`).
- Tables: you can filter rows from a string (`where`), add a column computed from a formula (`computeColumn`), and build a table from a CSV file (`fromCSV`).
- WCS correctness: `FITScube` world/pixel conversions now use 0-based array coordinates consistently, and `Rebin` carries the full WCS.
- Strict, locale-independent numbers: keyword values must match their type, and numbers are read and written with `.` as the decimal point whatever the locale.
- Packaging: the library version comes from the git tag, `find_package(DSTfits)` works, builds must be out of source, and CMake presets are provided.
- The licence changed to PolyForm Noncommercial 1.0.0.

## Upgrading from v1.2.1

These changes can affect existing code or build scripts.

- **Licence.** DeepSkyFits moves from CC BY-NC 4.0 to the [PolyForm Noncommercial License 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0/). Noncommercial use stays free, and use by research, educational and public institutions is explicitly allowed. Commercial use needs a separate licence from the author. See `LICENSE.md`.
- **Build requirements.** CMake ≥ 3.24 is now required, because SuperNOVAS needs it. SuperNOVAS is a new submodule, so run `git submodule update --init` after pulling.
- **Out-of-source builds only.** Running `cmake .` in the source directory is now refused. If you built in source before, remove what that build left behind once with `cmake -P cmake/CleanInSourceBuild.cmake`, then run `cmake --preset default` (or `cmake -B build`). Build products have moved: the library is in `build/lib`, the test executables in `build/bin`, and the external libraries in `build/external`.
- **`WITH_DEBUG` is deprecated.** It now means Debug + AddressSanitizer. Use the `debug` or `asan` preset instead.
- **`FITScube` pixel convention.** `WorldCoordinates*()` and `World2Pixel*()` now take and return 0-based array coordinates: the centre of the first pixel is at 0.0. The conversion to wcslib's 1-based FITS convention happens inside. Before, array indices were passed to wcslib unchanged, so one-way conversions were off by one pixel; round trips cancelled the error. **Code that added or subtracted 1 to compensate must drop that correction.** `FITSwcs` is unchanged and stays in the FITS convention.
- **`AddLayer`** now writes `CRPIX3 = 1` instead of `0`, so `CRVAL3` is the value of the first layer.
- **Strict keyword types.**
  - The `FITSkeyword` constructors, `setValue()` and `setType()` now throw `FITSexception` when the value does not fit the type, for example `1.5` or `12abc` in an integer keyword, or a value out of range.
  - Writing such a keyword to a file throws `FITSexception(BAD_KEYCHAR)`; before, the value was silently truncated.
  - Keywords read from a file are still accepted as they are: a file is never refused, only a bad write is.
- **Integer getters on real-valued keywords** return the integer part of the value (`"1.5E+3"` → 1500), with a warning when a fractional part is lost. Before, the conversion stopped at the first character it could not read (`"1.5E+3"` → 1).
- **Locale independence.** Every number DeepSkyFits reads or writes uses `.` as the decimal point, whatever the C locale. Before, an application that set a comma-decimal locale (QApplication does, from the system settings) read `"0.5"` as 0.
- **`FITStable::toCSV()` header.** The header is now a single line, `name [unit]` (for example `RA [deg],DEC [deg],NAME`), instead of a line of names followed by a line of units. This is the layout `fromCSV()` reads back. Scripts that parse the old two-line header must be updated.
- **`FITShdu::ValueForKey(key, size_t)`** now writes an unsigned keyword, so values above `INT64_MAX`, such as the `BZERO = 2^63` of unsigned 64-bit images, are accepted.
- **`FITSmanager::UpdateTable()`** prints its "table will be deleted and replaced" message only when the verbose level includes `VERBOSE_BASIC`.

## New features

### Celestial coordinates (v1.3.0)

This is a hierarchy for the positions themselves, alongside the WCS wrapper, which handles the pixel-to-world mapping. SuperNOVAS supplies every constant and rotation matrix; DeepSkyFits reimplements none of them.

- `SkyCoordinates` (alias `SkyCoord`) is the abstract base. `EquatorialCoordinates`, `GalacticCoordinates` and `EclipticCoordinates` each fix one system and name its angles.
- `CoordSystem` sets the pole and origin the angles are measured from. `CoordFrame` sets the orientation of the axes: `FK4`, `FK5`, `ICRS` or `HIPPARCOS` (ICRS axes at epoch J1991.25). The epoch is the date a position is valid at. Each of the three is changed by a separate operation:
  - `toEquatorial()`, `toGalactic()` and `toEcliptic()` change the system. Each has a one-argument form, which keeps the frame, and a two-argument form, which also rotates into another frame.
  - `toICRS()`, `toFK5()` and `toFK4()` are shorthands for the frame rotations.
  - `atEpoch()` moves the star along its own space motion and accepts a Julian date, an epoch string (`"J2026.7"`) or a frame. `atCurrentEpoch()` moves it to the current date. Propagation uses SuperNOVAS `transform_cat()`, so parallax and radial velocity give nearby fast-moving stars their perspective acceleration.
- Parallax, radial velocity and epoch are carried through every system and frame conversion.
- Helper functions:
  - `angularSeparation()`: haversine formula below 90°, law of cosines above.
  - `epochOf()` and `currentEpoch()`: epoch lookups.
  - static `EquatorialCoordinates::convertFrame()`: converts loose numbers rather than objects. **Its right ascension is in hours.**
  - `dump()`: writes a human-readable form of the position.
- Units everywhere else: degrees, mas/yr, mas, km/s, and Julian dates on the TT scale.
- Known limitations:
  - Proper motion is not carried into or out of the galactic and ecliptic systems.
  - Converting into or out of FK4 also moves the epoch to or from B1950.0.
  - An epoch round trip with a non-zero radial velocity leaves a residual of about 0.4 mas (50 pc, 30 km/s, 50 years).
  - `CoordSystem::UNDEFINED` and `EQUATORIAL` share the value 0.

### Physical units (v1.4.0)

- `DSL::unit` (`FITSunit.h`) stores a unit as a map from symbol to exponent and parses the syntax of the FITS standard (`.`, `*`, whitespace, `/`, `**n`, `^n`, `e-`, `e+`).
  - Operators: `*=`, `/=`, `*`, `/`, `pow()`, `==`, `!=` and `dimensionless()`.
  - Terms whose exponents reach zero cancel automatically.
  - `asString()` returns a canonical form that parses back to the same unit.
- The decimal scale factor `10**n` multiplies like a number (`10**-16` × `10**16` cancels) and may be written directly against a symbol (`10**-16erg/s/cm**2`). Prefixes are not converted: `km` and `m` are unrelated symbols.
- A malformed unit throws; it is never partly parsed.
- Iterate over the terms with `find()`, `cbegin()` and `cend()`.
- `FITScube::GetUnit()` returns the image unit from `BUNIT`, and `FITSform::asUnit()` returns the unit of a table column.

### Tables (v1.5.0, v1.5.1)

- `FITStable::where(expression)` selects rows from a string, for example a command-line option:
  ```c++
  RowSet rows = tbl->where("(OBJNAME=~WD* || SCSID>0) && RA >= 10.5");
  ```
  - Operators: `==` (or `=`), `!=`, `<`, `<=`, `>`, `>=`.
  - On string columns, `=~` and `!~` do shell-style wildcard matching.
  - `&&` binds tighter than `||`; use parentheses to group and quotes to keep a value in one piece.
  - Values must fit the column type exactly (`1.5` on an integer column is an error); hexadecimal is accepted.
- `FITStable::computeColumn(definition)` adds a column computed from the others, in memory only:
  ```c++
  tbl->computeColumn("COLOR = MagG - MagPb");
  RowSet blue = tbl->where("COLOR < 1");
  ```
  - Operators: `+ - * / ^`. Functions: `sqrt exp log log10 sin cos tan asin acos atan abs pow`.
  - Vector columns are computed element by element.
  - Complex columns are accepted only through `real()`, `img()`/`imag()`, `abs()` and `arg()`.
  - The result is a double column, or a vector of doubles.
- `FITStable::fromCSV(std::istream&, char delimiter = ',')` builds a table from CSV in the layout `toCSV()` writes:
  - The header line holds the names, each with an optional ` [unit]`.
  - Quoting follows the usual CSV rules.
  - Vector fields are written `{a;b;...}`.
  - Empty fields are NULL.
  - Blank lines and lines starting with `#` are skipped.
  - Numeric columns become double columns (`TFORM D`, NULL is NaN); all others become string columns.
  - The table stays in memory until you call `write()`.

### Headers and file navigation

- `FITSmanager::GetHeader(const std::string& name)` finds an HDU by name, searching image HDUs, then binary tables, then ASCII tables. It throws `FITSexception` if no HDU has that name.
- `FITSmanager::CurrentHDUindex()` returns the index of the current HDU.
- `FITShdu::Import(const FITShdu& other, const std::set<std::string>& skip = {})` copies the keywords of another header. It always skips the structural keywords (`SIMPLE`, `XTENSION`, `EXTEND`, `EXTNAME`, `COMMENT`, `HISTORY`, `BSCALE`, `BZERO`, `PCOUNT`, `GCOUNT`, `BITPIX`, `NAXISn`, `DATASUM`, `CHECKSUM`) and any keyword listed in `skip`.
- `FITSkeyword::unchecked()` creates a keyword without checking its type (used when reading a file), and `FITSkeyword::validate()` checks a keyword's type.
- Hexadecimal keyword values (`0x10`, `0x1.8p1`) are kept as strings, because FITS has no hexadecimal type, but the numeric getters can still read them.

### Locale-independent number handling

The new header `FITSnumeric.h` provides:

- `parseDouble()` and `parseFloat()`, replacements for `std::stod` and `std::stof` that do not depend on the locale and are thread-safe.
- `parseInteger<T>()` and `parseWholeReal<T>()`, which reject anything left over (`"1.5"`, `"12abc"`) and report overflow, including a negative value in an unsigned type.
- `integerBase()` and `isHexNumber()`.
- `formatReal()` and `formatFixed()`, locale-independent equivalents of `%.*G` and `%.*f`.
- `ClassicLocaleScope`, which makes a stream write numbers with `.` for the lifetime of the object.

### World coordinates on images

- `FITScube::HasWorldCoordinates()`, `WorldAxisNames()` and `WorldAxisUnits()` are new virtual methods. By default they read the FITS WCS (`CTYPEi`, `CUNITi`). An image with another kind of WCS, such as an ASDF image with a GWCS, can override them together with the conversions. Display code should call these rather than `getWCS()`.

## Bug fixes

### WCS

- Fixed the one-pixel offset in `FITScube` one-way world/pixel conversions (see *Upgrading*).
- `Rebin` now starts from the complete WCS. Before, `CTYPE` was lost and every rebinned image fell back to a linear WCS, wrong by 1/cos(δ) in right ascension.
  - `CRPIXj` is now mapped to `(CRPIXj − 0.5)/b_j + 0.5`, where `b_j` is the binning factor of axis j, and column j of `PC` or `CD` is scaled by `b_j`.
  - `CDELT` is no longer scaled a second time for `PC` headers.
  - SIP coefficients and `A_DMAX`/`B_DMAX` are rescaled. A warning is printed for `CPDIS`/`CQDIS` distortions, which are not rescaled.
- `PixelIndex(std::vector<double>)` returns `Nelements()` for coordinates below −0.5 or NaN, instead of wrapping around in the `size_t` cast.

### Header keywords

- `ValueForKey(key, double/float)` writes the shortest text that reads back exactly (15–17 or 6–9 significant digits). Before, `std::to_string` kept only 6 decimals, which truncated `CD`, `PV`, `CRVAL` and similar values.
- `PCOUNT`, `GCOUNT`, `BITPIX` and `NAXISn` are always written as integers, including when a header is copied. A quoted value made the extension unreadable by CFITSIO.
- A new keyword created with `ValueForKey(key, string, type, comment)` now gets the requested type. Before, numeric keywords created this way were written as quoted strings.
- Header card parsing:
  - A comment containing an apostrophe, or a `/` written right after the closing quote, is no longer merged into the value.
  - Leading blanks inside a string value are kept.
  - A doubled `''` is now read as one `'`.
- Unsigned keyword types (`fByte`, `fUShort`, `fUInt`, `fULong`, `fULongLong`) and logical keywords (`T`/`F`) are written with the matching CFITSIO type.
- A `BZERO` written as a whole real number (`32768.`, `2.147483648E9`) is read as an exact unsigned integer.

### Robustness

- `FITSmanager::InsertTable()` and `UpdateTable()` now hold a single write lock across the HDU move and the write, and refresh the HDU count afterwards. Before, saving tables from several threads could interleave between the move and the write.
- `WCSexception::what()` no longer crashes when it is given a CFITSIO status code (such as `BAD_OPTION` or `BAD_DIMEN`).
- The mutable column iterator of `RowIterator` no longer returns a dangling reference.
- The version helper (`DSF::gGIT`) is now defined inside its namespace, and the version comparison test is fixed.
- Compiler warnings are removed (member initialisation order in `FITSform`).

## Build, packaging and CI

- CMake presets: `default` (Release, `build/`), `debug` (`build-debug/`) and `asan` (Debug + AddressSanitizer, `build-asan/`), for configure, build and test (`ctest --preset default`).
- New options: `WITH_ASAN`, `BUILD_TESTS` and `CI_CIWORKER`. `WCSLIB_TARBALL=/path/wcslib-8.5.tar.bz2` builds without downloading WCSLIB.
- SuperNOVAS is built as a static library inside `libDSTfits`, and its headers are installed in `include/supernovas`.
- Release builds use link-time optimisation. Debug builds turn it off so that LLDB on macOS can resolve debug information.
- The library version comes from the git tag: `libDSTfits` gets `VERSION` and `SOVERSION` (the major number). A clone without a reachable tag stays unversioned and prints a warning.
- A CMake package is installed, so dependent projects can write:
  ```cmake
  find_package(DSTfits 1.5 REQUIRED)
  target_link_libraries(myapp PRIVATE DSTfits::DSTfits)
  ```
- `install` removes versioned `libDSTfits` files left by previous installs. It installs the DSTfits, CFITSIO, WCSLIB, Minuit2 and SuperNOVAS headers and libraries, and adds an unversioned `libwcs.a` symlink for consumers that link with `-lwcs`.
- CI now runs on `buildpack-deps:trixie` (Debian 13) with clang, uses the same presets as workstations, and each job installs only the packages it needs.

## Tests

- New suites: `gTest_SkyCoo` (83 tests, with reference values from IAU/Hipparcos constants and Astropy, never from SuperNOVAS itself), `gTest_unit` (18) and `gTest_numeric` (59, including runs under a comma-decimal locale).
- `gTest_tableHandling` grows from 39 to 73 tests, covering `where`, `computeColumn`, `fromCSV` and the CSV round trip. There are new tests for HDU navigation, the WCS pixel convention, `Rebin` (checked to 1e-9 against the exact binned pixel centres) and `WCSexception`.
- Tests run from the build directory and write their files to `build/testdata`.

## Documentation

- The README has a new logo, updated build and install instructions, a *SkyCoordinates* guide with examples, examples of filtering and computed columns, and the new licence.
- The Doxygen documentation now covers the coordinate classes, `DSL::unit` and `FITSnumeric.h`.

## Tags included

| Tag | Date | Summary |
|---|---|---|
| v1.3.0 | 2026-09-08 | Celestial coordinates; HDU navigation by name and index; licence change; debugger-friendly builds |
| v1.4.0 | 2026-09-24 | `DSL::unit`; `FITShdu::Import`; `PCOUNT`/`GCOUNT` and header parsing fixes; thread-safe table saving |
| v1.4.1 | 2026-10-05 | 0-based `FITScube` WCS convention; `Rebin` WCS; exact real keywords |
| v1.5.0 | 2026-11-04 | `where`, `computeColumn`; strict, locale-independent numbers and keyword types |
| v1.5.1 | 2026-11-27 | `fromCSV` and one-line CSV header; CMake refactoring and packaging; `WCSexception` fix; `libwcs.a` symlink |
