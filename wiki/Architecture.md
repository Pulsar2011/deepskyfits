# Architecture of DeepSkyFits

This page explains how DeepSkyFits is organised, which conventions all its classes share. Its API reference is available at [API reference](API-reference) page.

---

## 1. What the library is

DeepSkyFits is a C++ library that reads, writes and processes FITS files. It is a wrapper of CFITSIO, which performs every read and write on the files, and on WCSLIB, which interprets the world coordinate systems (WCS) written in the headers. SuperNOVAS provides the celestial coordinate transformations of the `SkyCoordinates` classes, and Minuit2 provides the minimisers used by the statistics helpers. These libraries are built together with DeepSkyFits (see the [home page](home)), so that a program only links `libDSTfits` and includes the headers of `DSTfits/`.

Every class lives in the namespace `DSL` (*DeepSkyLibrary*), except the version information, which lives in `DSF`. A program usually includes a single header, `DSTfits/FITSmanager.h`, which itself includes the header, image, table, WCS, unit and statistics classes.

```c++
#include <DSTfits/FITSmanager.h>

using namespace DSL;
```

---

## 2. The classes and their roles

| Class | Header | Role |
|---|---|---|
| `FITSmanager` | `FITSmanager.h` | Opens or creates a file, moves between its HDUs, provides access to headers, images and tables. Allows to writes new or updated HDUs block to a fits file. See [FITSmanager](FITSmanager). |
| `FITShdu`, `FITSkeyword` | `FITShdu.h` | The header of one HDU, held as a dictionary of typed keywords. See [FITShdu](FITShdu). |
| `FITScube`, `FITSimg<T>` | `FITSimg.h` | An N-dimensional image held in memory with its header, its pixel mask and its WCS, with arithmetic, statistics and extraction. See [FITSimg](FITSimg). |
| `FITStable`, `FITSform`, `FITScolumn<T>` | `FITStable.h` | An ASCII or binary table held in memory as a list of typed columns. See [FITStable](FITStable). |
| `RowSet`, `RowSetBuilder<T>`, `ColumnView<T>`, `ColumnHandle` | `FITStable.h` | Row selections and typed column views, used to filter and modify tables. See [Selecting and filtering rows](Table-selection). |
| `FITSwcs` | `FITSwcs.h` | The world coordinate systems of an image header, wrapping WCSLIB. See [FITSwcs](FITSwcs). |
| `SkyCoordinates` and its subclasses | `FITSwcs.h` | Positions on the sky in the equatorial, galactic and ecliptic systems. See [SkyCoordinates](SkyCoordinates). |
| `unit` | `FITSunit.h` | A physical unit written in the FITS syntax, with its algebra. See [Units](Units). |
| `stat::Percentil` | `FITSstatistic.h` | The percentiles of a sample, expressed as a Minuit2 function. See [Utilities](Utilities). |
| `FITSexception`, `WCSexception`, `FITSwarning` | `FITSexception.h` | Errors and warnings. See [Utilities](Utilities). |
| `parseDouble()`, `formatReal()`, `ClassicLocaleScope` | `FITSnumeric.h` | Reading and writing numbers independently of the locale. See [Utilities](Utilities). |
| `FitsArray<T>`, `CFITSIOGuard`, type enumerations | `FITSdata.h` | The type-erased pixel storage, the global CFITSIO lock and the type codes. See [Utilities](Utilities). |
| `DSF::gGIT` | `DSF_version.h` | The version of the library, taken from its git tag. See [Utilities](Utilities). |

The figure below shows how the main objects are obtained from one another. `FITSmanager` is the entry point: every header, image and table it returns is an independent object held in memory.

```mermaid
%%{init: {"flowchart": {"defaultRenderer": "elk"}}}%%
graph TB
    F["FITS file"]
    M["FITSmanager"]
    H["FITShdu"]
    C["FITScube FITSimg#lt;T#gt;"]
    T["FITStable"]
    W["FITSwcs"]
    K["FITScolumn ..."]

    %% Level 1 -> 2
    F -->|CFITSIO| M

    M ~~~ C ~~~ W
    F ~~~ M ~~~ H
    M ~~~ T ~~~ K

    %% Write-back to disk
    C -.->|"Write, AppendImage"| F
    T -.->|"write, InsertTable, UpdateTable"| F

    %% Level 2 -> 3
    M -->|"GetHeader..."| H

    %% Level 3 -> 4 (the header is shared by the data containers)

    M -->|"GetImage..."| C
    M -->|"GetTable..."| T

    subgraph image ["FITS image and data cube"]
        direction TB
        C --> W
    end
    C -->|"FITScube::hdu()"| H

    subgraph tbl ["FITS table"]
        direction TB
        T --> K
    end
    T -->|"FITStable::hdu()"| H

    %% Level 5 -> 6
    H <-.->|"from/to header"| W
```
---

## 3. Load, work in memory, write back

DeepSkyFits follows one pattern for every kind of HDU: **an HDU is read once into memory, processed there, and written back explicitly.** `FITSmanager::GetImageAtIndex()` reads the whole pixel array into a `FITSimg<T>`; `FITSmanager::GetTable()` reads every column of the table into `FITScolumn<T>` objects; `FITSmanager::GetHeaderAtIndex()` copies every keyword into a `FITShdu`. None of these objects keeps a link to the file, so changing them never changes the file. A modified image reaches a file only through `FITScube::Write()` or `FITSmanager::AppendImage()`, and a modified table only through `FITStable::write()`, `FITSmanager::InsertTable()` or `FITSmanager::UpdateTable()`.

This choice has two consequences. Processing is fast and simple, because it works on contiguous arrays (`std::valarray<T>` for the pixels, `std::vector<T>` for each column) rather than on file buffers. Memory must hold the HDUs a program works on, which is the usual situation for images and catalogues, but which a program reading very large tables row by row has to keep in mind.

The CFITSIO file handle itself is shared through a `std::shared_ptr<fitsfile>`. Copies of a `FITSmanager` share the same handle, and the file is closed when the last manager that refers to it is destroyed or when `Close()` is called.

---

## 4. Indices and coordinates

FITS, CFITSIO and C++ do not number things the same way. DeepSkyFits keeps the convention of the domain each number belongs to, and the table below lists them.

| Quantity | First value | Where it is used |
|---|---|---|
| HDU index | 1 (the primary HDU) | `FITSmanager::MoveToHDU()`, `GetHeaderAtIndex()`, `GetImageAtIndex()`, `GetTableAtIndex()`, `AppendKeyToHeader()` |
| Image axis number | 1 (`NAXIS1`) | `FITScube::Size(i)`; `Size(0)` is the total number of pixels |
| Pixel coordinate and linear pixel index | 0 | every pixel accessor of `FITScube` and `FITSimg<T>`, and its WCS functions |
| Pixel coordinate inside `FITSwcs` | 1 (FITS convention) | `FITSwcs::pixel2world()`, `FITSwcs::world2pixel()` |
| WCS axis inside `FITSwcs` | 1 | `FITSwcs::CRPIX(wcs, axis)`, `CRVAL(wcs, axis)`, `CDELT(wcs, axis)` |
| WCS index (primary or alternate description) | 0 | the `wcsIndex` argument of every WCS function |
| Table row in memory | 0 | `RowSet`, `ColumnView<T>`, `FITStable::updateAt()`, `RowIterator` |
| Table row in a file | 1 | the `start` argument of `FITStable::write()` |
| Column position | 1 (`TFIELDS` order) | `FITStable::getColumn(size_t)` |

The pixels of an image are stored in the FITS order, the first axis varying fastest. For a cube of size $N_1 \times N_2 \times N_3$, the pixel at $(x, y, z)$ has the linear index $k = x + N_1\,(y + N_2\,z)$; `FITScube::PixelIndex()` and `FITScube::PixelCoordinates()` convert between the two forms. A floating-point pixel coordinate refers to the centre of a pixel when it is an integer, so that pixel $x$ covers the interval $[x-0.5,\,x+0.5)$.

**The pixel coordinates of `FITScube` are 0-based, while those of WCSLIB are 1-based.** The conversion is done in one place, inside the WCS functions of `FITScube`, so that a program never adds or subtracts 1 itself. `FITScube::getWCS()` exposes the underlying `FITSwcs`, which stays in the FITS convention.

---

## 5. Pixel mask

Every image carries a mask of the same size as its pixel array, a `std::valarray<bool>` in which `true` marks a pixel as invalid. The pixels that CFITSIO reports as undefined when the image is read, either because they hold the `BLANK` value of an integer image or because they are NaN in a floating-point image, are masked from the start. A program masks further pixels with `MaskPixels()`, for instance from a threshold on the image itself.

The masked pixels are excluded from every statistic and are left unchanged by every arithmetic operator. An operation between two images merges their masks, and a division masks the pixels where the divisor is zero. The mask only lives in memory: `FITScube::Write()` writes the pixel values as they are, so a program that needs to keep a mask writes it as an image of its own. The [FITSimg](FITSimg#6-the-pixel-mask) page describes the mask in detail.

---

## 6. Types

A FITS image declares its type through `BITPIX`, possibly modified by `BZERO` for the unsigned and signed-byte types. DeepSkyFits reads each image into the C++ type that holds its values exactly, from `uint8_t` to `double`, and returns it through the abstract base `FITScube`. A program either stays with the `FITScube` interface, which works whatever the type, or casts the pointer to the concrete `FITSimg<T>` to reach the typed array. The correspondence between `BITPIX` and `T` is given on the [FITSimg](FITSimg#1-two-classes-fitscube-and-fitsimg) page.

A table column declares its type through `TFORMn`, possibly modified by `TZEROn`. DeepSkyFits stores each column as a `std::vector<T>` of the C++ type that holds it, or as a `std::vector<std::vector<T>>` when a cell holds several elements. The correspondence between the CFITSIO type codes and `T` is given on the [FITStable](FITStable#2-column-types) page. Typed access to a column requires the exact type `T`: asking for a `double` view of a `float` column throws `std::bad_cast`.

---

## 7. Errors

Errors reported by CFITSIO, and errors of structure such as an HDU that does not exist or an image of an unknown type, are thrown as `FITSexception`. Its `errorCode()` returns the CFITSIO status code, and its `what()` message names the class and the function that raised it, followed by the CFITSIO error stack. Errors of WCSLIB are thrown as `WCSexception`, which derives from `FITSexception`. Errors in the arguments given by a program are thrown as the standard exceptions: `std::invalid_argument` for a malformed expression or value, `std::out_of_range` for an unknown column or a pixel outside the image, `std::logic_error` for an inconsistent table operation, and `std::bad_cast` or `std::bad_any_cast` for a type that does not match the stored one.

```c++
try
{
    FITSmanager fm("missing.fits");
}
catch(const FITSexception& e)
{
    std::cerr << e.what() << " (CFITSIO status " << e.errorCode() << ")" << std::endl;
}
```

---

## 8. Threads

CFITSIO does not allow several threads to use one file handle at the same time. DeepSkyFits therefore serialises its calls to CFITSIO through a global recursive mutex, `DSL::g_cfitsio_mutex`, which the reading and writing functions of images and tables take through an RAII guard, `CFITSIOGuard`. The guard waits at most five seconds for the lock and throws `std::runtime_error` beyond that, so that a deadlock is reported rather than hanging the program. A program that calls CFITSIO directly while DeepSkyFits is used from other threads takes the same guard around its own calls.

`FITSmanager` additionally protects its file handle with a `std::shared_mutex`, and every column of a table protects its data with its own `std::shared_mutex`. Once an image is in memory, its arithmetic operators split large arrays over all the cores of the machine; the [FITSimg](FITSimg#5-arithmetic) page gives the thresholds.

---

## 9. Messages and locale

By default, the library prints only the warnings that point to a problem in a file, such as those of WCSLIB when it corrects a non-standard header, on the standard error stream. The global variable `DSL::verbose` selects further diagnostic messages, from `VERBOSE_NONE` to `VERBOSE_DEBUG`, and the levels combine with `|` (see [Utilities](Utilities#4-messages)):

```c++
DSL::verbose = DSL::verboseLevel::VERBOSE_IMG | DSL::verboseLevel::VERBOSE_TBL;
```

Numbers read from and written to headers, table expressions and CSV files always use `.` as the decimal point, whatever the locale of the process. This matters for applications, such as Qt applications, that install a locale with a decimal comma. The functions of `FITSnumeric.h`, described on the [Utilities](Utilities#2-locale-independent-numbers) page, implement this rule and are available to programs too.

---

*This page was written by AI (Claude Opus 5.5) from the code of DeepSkyFits.*

<!-- This page is generated from wiki/Architecture.md in the deepskyfits repository. Edit it there: changes made in the web interface are overwritten on the next push. -->
