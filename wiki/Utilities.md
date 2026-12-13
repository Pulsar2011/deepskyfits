# Utilities: errors, numbers, statistics, types and version

Besides the classes that represent FITS objects, DeepSkyFits contains a few utilities that the library uses internally and that programs use as well: the exceptions, the functions that read and write numbers independently of the locale, a percentile function for the Minuit2 minimiser, the messages, the type codes and the type-erased pixel storage, the global CFITSIO lock and the version of the library. This page describes them.

---

## 1. Errors and warnings

DeepSkyFits reports errors with three exception classes, declared in `DSTfits/FITSexception.h`, together with the standard exceptions described on the [Architecture](Architecture#7-errors) page.

`FITSexception` is thrown for the errors reported by CFITSIO and for errors of structure, such as an HDU that does not exist. It derives from `std::exception`. `errorCode()` returns the status code, which is a CFITSIO code (`FILE_NOT_OPENED`, `BAD_ROW_NUM`, `COL_NOT_FOUND`, `NOT_TABLE`, …) that `fitsio.h` defines. `what()` returns a message naming the class and the function that threw, the explanation given by DeepSkyFits, and the messages that CFITSIO accumulated on its error stack.

`WCSexception` derives from `FITSexception` and is thrown by [FITSwcs](FITSwcs); its code is a WCSLIB status code, and its message gives the WCSLIB explanation of it. A `catch` of `FITSexception` therefore also catches the errors of WCSLIB.

`FITSwarning` reports a condition that a program may want to know about without it being an error of CFITSIO, such as a table HDU of an unexpected type. **It derives from `std::exception` but not from `FITSexception`**, so that a `catch` of `FITSexception` does not catch it.

```c++
try
{
    FITSmanager fm("catalogue.fits");
    const std::shared_ptr<FITStable> cat = fm.GetTable("SOURCES");
    // ...
}
catch(const FITSexception& e)                 // CFITSIO and WCSLIB errors
{
    const std::string message = e.what();     // copied at once, see below
    std::cerr << message << "status " << e.errorCode() << std::endl;
}
catch(const FITSwarning& w)
{
    std::cerr << w.what() << std::endl;
}
catch(const std::exception& e)                // invalid arguments, unknown columns, wrong types
{
    std::cerr << e.what() << std::endl;
}
```

The text returned by `what()` is held in a buffer shared by all the exceptions of a class, which the next call to `what()` overwrites, from any thread; a program copies it into a `std::string` before calling anything else. The CFITSIO messages are taken from the CFITSIO error stack, which is emptied by the first call. The text contains the ANSI escape sequences that colour it in a terminal, which a program removes before writing it to a log file if needed.

---

## 2. Locale-independent numbers

The functions of the C++ standard library that read and write numbers, `std::stod`, `std::to_string` or `printf`, follow the locale of the process. A program that installs a locale with a decimal comma, as a Qt application does from the system settings, would then read `"0.5"` as 0 and write `0,5` in a FITS header. DeepSkyFits always uses `.` as the decimal point, in headers, in table expressions and in CSV files, through the functions of `DSTfits/FITSnumeric.h`. They neither read nor change any locale setting, so that they are safe in any thread.

| Function | Reads or writes |
|---|---|
| `parseDouble(text, &consumed)`, `parseFloat(text, &consumed)` | the number at the start of `text`, as `std::stod` does: leading blanks and a sign are accepted, hexadecimal is read (`0x10` is 16, `0x1.8p1` is 3), `nan` and `inf` are numbers, and `consumed` receives the number of characters read |
| `parseWholeReal<T>(text)` | a `float` or a `double` that must make up the whole text: `"1.5abc"` is refused |
| `parseInteger<T>(text)` | an integer of type `T`, decimal or hexadecimal, that must make up the whole text: `"1.5"`, `"1.5E+3"` and `"12abc"` are refused, and a value that does not fit `T`, a negative value for an unsigned type included, throws `std::out_of_range` |
| `integerBase(text)` | 16 when `text` is written `0x…`, 10 otherwise, for the `base` argument of `std::stoi` and its family; unlike base 0, a leading zero is not read as octal |
| `isHexNumber(text)` | whether the whole text is one hexadecimal number, integer or real |
| `formatReal(value, digits)` | the text of `printf("%.*G")`, with `digits` significant digits |
| `formatFixed(value, decimals)` | the text of `printf("%.*f")`, with `decimals` digits after the point |
| `ClassicLocaleScope scope(stream)` | makes `stream` write numbers with `.` until `scope` is destroyed, then gives the stream its locale back |

The reading functions throw `std::invalid_argument` when the text is not a number and `std::out_of_range` when the value does not fit the type.

```c++
#include <DSTfits/FITSnumeric.h>

const double   gain  = DSL::parseWholeReal<double>("1.85");      // 1.85 in any locale
const uint16_t level = DSL::parseInteger<uint16_t>("0xFFFF");    // 65535
const std::string s  = DSL::formatReal(6.02214076e23, 9);        // "6.02214076E+23"

std::ofstream log("run.log");
{
    DSL::ClassicLocaleScope scope(log);
    log << 0.5 << std::endl;                                     // "0.5", even in a French locale
}
```

---

## 3. Percentiles: stat::Percentil

`DSL::stat::Percentil`, declared in `DSTfits/FITSstatistic.h`, computes a percentile of a sample by minimisation with Minuit2, for a sample held in a `std::vector` or a `std::valarray` of 16-, 32- or 64-bit integers, `float` or `double`. The percentiles of an image are computed directly, by sorting its unmasked pixels, with `GetMedian()` and `Getpercentil()` (see [FITSimg](FITSimg#7-statistics)); `Percentil` is meant for programs that need the percentile as a function to minimise, for instance inside a larger Minuit2 fit.

The constructor copies the sample as `double` values and sorts them. `Eval(x)` returns the position of `x` in the sorted sample, normalised to $[0, 1]$: for the sorted values $v_0 \le \dots \le v_{n-1}$, a value between $v_{j-1}$ and $v_j$ has the position $\left(j - 1 + \frac{x - v_{j-1}}{v_j - v_{j-1}}\right)/(n-1)$, a value equal to several $v_j$ the mean of their positions, and a value outside the sample 0 or 1. The class is a Minuit2 function, `ROOT::Minuit2::FCNBase`, of one parameter $x$, whose value is $(\mathrm{Eval}(x) - p)^2$: its minimum is reached at the percentile $p$, which is 0.5, the median, by default, and is changed with `SetPercentil(p)` or given to the constructor.

```c++
#include <DSTfits/FITSstatistic.h>
#include <Minuit2/VariableMetricMinimizer.h>

const std::vector<double> sample = {-2.0, -4.0, -1.0, -3.0};
DSL::stat::Percentil percentile(sample);                         // median by default

ROOT::Minuit2::VariableMetricMinimizer minimizer;
ROOT::Minuit2::FunctionMinimum median = minimizer.Minimize(percentile, {-2.5}, {1e-4}, 2);
const double m = median.UserState().Params()[0];                 // -2.5

percentile.SetPercentil(0.25);
ROOT::Minuit2::FunctionMinimum q1 = minimizer.Minimize(percentile, {-2.5}, {1e-4}, 2);
const double first = q1.UserState().Params()[0];                 // -3.25
```

The minimiser is started inside the range of the sample, for example at its mean: outside it, `Eval()` is constant and gives the minimiser no direction to follow.

---

## 4. Messages

The global variable `DSL::verbose`, declared in `DSTfits/FITSdata.h`, selects the diagnostic messages printed by the library. Its value is a combination, with the operators `|` and `&`, of the levels below; the default is `VERBOSE_NONE`. The warnings that point to a problem in a file, such as those of WCSLIB when it corrects a non-standard header, are printed on the standard error stream at every level.

| Level | Value | Messages |
|---|---|---|
| `VERBOSE_NONE` | `0x00` | none |
| `VERBOSE_BASIC` | `0x01` | general information |
| `VERBOSE_HDU` | `0x02` | headers |
| `VERBOSE_IMG` | `0x04` | images |
| `VERBOSE_TBL` | `0x08` | tables |
| `VERBOSE_WCS` | `0x0A` | world coordinate systems |
| `VERBOSE_ALL` | `0x0F` | all of the above |
| `VERBOSE_DETAIL` | `0xF0` | detailed output |
| `VERBOSE_DEBUG` | `0xFF` | everything |

`VERBOSE_WCS` is made of the bits of `VERBOSE_HDU` and `VERBOSE_TBL`, so that enabling both of these also enables the messages of the WCS.

```c++
DSL::verbose = DSL::verboseLevel::VERBOSE_IMG | DSL::verboseLevel::VERBOSE_TBL;
```

---

## 5. Data types and storage

### 5.1 Type codes

Three enumerations of `DSTfits/FITSdata.h` name the CFITSIO codes in the namespace `DSL`. `ttype` names the type of an HDU: `timg`, `tbinary`, `tascii`, and `tany` for any of them. `dtype` names the type of a table column, from `tsbyte` to `tdbcplx`; the [FITStable](FITStable#2-column-types) page gives the C++ type of each. `key_type` names the type of a keyword value, from `fChar` to `fDouble`; the [FITShdu](FITShdu#2-fitskeyword-one-keyword) page gives the range of each. The coordinate types `pixelCoords` and `worldCoords` are `std::vector<double>`, and `pixelVectors` and `worldVectors` vectors of them.

### 5.2 Type-erased pixel storage

An image of any type is held by `FITScube` through a pointer to `FitsArrayBase`, an abstract storage whose concrete class `FitsArray<T>` holds a `std::valarray<T>`. The base gives access to the values without knowing `T`: `size()` returns the number of elements, `get(i)` returns element `i` as a `double`, `set(i, v)` stores a `double` converted to `T`, and `type()` returns the `std::type_index` of `T`. `applyIfType<T>(fn)` calls `fn` with a reference to the `std::valarray<T>` when the storage holds `T`, and returns whether it did, which is how a function dispatches on the type of an image.

The trait `is_allowed_storage_type_v<U>` is true for the eleven pixel types of the [FITSimg](FITSimg#1-two-classes-fitscube-and-fitsimg) page. `safe_cast_check_scalar<S, T>(v)` tells whether the value `v` of type `S` can be converted to `T` without leaving its range: a NaN or an infinite value converted to an integer type, or a negative value to an unsigned type, gives `false`. The arithmetic operators of images use it to refuse a scalar that does not fit the type of the pixels.

---

## 6. The CFITSIO lock

CFITSIO does not allow several threads to use it at the same time, and DeepSkyFits serialises its calls through the global recursive mutex `DSL::g_cfitsio_mutex`, as explained on the [Architecture](Architecture#8-threads) page. A program that calls CFITSIO directly, on a handle obtained from `FITSmanager::CurrentHDU()`, while DeepSkyFits is used from other threads, takes the same lock with the RAII guard `CFITSIOGuard`. The guard waits five seconds by default, or the duration given to its constructor, and throws `std::runtime_error` if the lock cannot be taken in that time.

```c++
{
    DSL::CFITSIOGuard guard;                               // released at the end of the scope
    int status = 0;
    fits_write_comment(fm.CurrentHDU().get(), "Processed by my pipeline", &status);
}
```

---

## 7. Version of the library

The version of the library is taken from its git tag when it is configured with CMake, and is returned by the static functions of `DSF::gGIT`, declared in `DSTfits/DSF_version.h`. `version()` returns the output of `git describe`, such as `v1.5.1-3-gabc1234`; `version_short()` the tag, `v1.5.1`; and `sha1()` the part that `git describe` adds after the tag, the number of commits since the tag and the abbreviated hash of the commit.

`isEqual(v)`, `isNotEqual(v)`, `isOlderThan(v)` and `isNewerThan(v)` compare the major, minor and patch numbers of the library with those of the version `v`, written with or without its leading `v`; `isNewerThan(v)` is true for the version `v` itself as well. `checkVersion()`, `checkVersionShort()` and `checkSHA1()` compare the full strings exactly.

```c++
#include <DSTfits/DSF_version.h>

std::cout << "DeepSkyFits " << DSF::gGIT::version() << std::endl;
if(!DSF::gGIT::isNewerThan("v1.5.0"))
    throw std::runtime_error("DeepSkyFits 1.5.0 or later is required");
```

---

## 8. API reference

The complete documentation is on the [`DSL::FITSexception`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1FITSexception.html), [`DSL::WCSexception`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1WCSexception.html), [`DSL::FITSwarning`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1FITSwarning.html), [`DSL::stat::Percentil`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1stat_1_1Percentil.html), [`DSL::FitsArrayBase`](https://deepskyfits-4be303.pages.in2p3.fr/structDSL_1_1FitsArrayBase.html), [`DSL::FitsArray`](https://deepskyfits-4be303.pages.in2p3.fr/structDSL_1_1FitsArray.html), [`DSL::CFITSIOGuard`](https://deepskyfits-4be303.pages.in2p3.fr/structDSL_1_1CFITSIOGuard.html), [`DSL::ClassicLocaleScope`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1ClassicLocaleScope.html) and [`DSF::gGIT`](https://deepskyfits-4be303.pages.in2p3.fr/classDSF_1_1gGIT.html) pages of the API reference. The free functions of `FITSnumeric.h` are listed on the [`DSL` namespace page](https://deepskyfits-4be303.pages.in2p3.fr/namespaceDSL.html).

---

*This page was written by AI (Claude Opus 5.5) from the code of DeepSkyFits.*

<!-- This page is generated from wiki/Utilities.md in the deepskyfits repository. Edit it there: changes made in the web interface are overwritten on the next push. -->
