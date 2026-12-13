# FITShdu: headers and keywords

The header of an HDU is a list of 80-character cards, each holding a keyword, a value and a comment. DeepSkyFits represents one card by a `DSL::FITSkeyword` and a whole header by a `DSL::FITShdu`, which is a dictionary of keywords. Both are declared in `DSTfits/FITShdu.h`. Every image (`FITScube::HDU()`) and every table (`FITStable::HDU()`) carries its header as a `FITShdu`, and `FITSmanager` returns the header of any HDU in the same form.

---

## 1. FITShdu: a dictionary of keywords

A `FITShdu` holds a `FITSDictionary`, which is a `std::map<std::string, FITSkeyword>` from the keyword name to its value, comment and type. Because the dictionary is a map, each keyword appears once and the keywords are kept in alphabetical order, not in the order of the file. The `COMMENT` cards of a header are joined into a single `COMMENT` entry, and the same holds for `HISTORY`.

A header is obtained from a file, through `FITSmanager::GetHeaderAtIndex()` or `GetHeader()`, from an image or a table that is already in memory, or built from scratch:

```c++
FITSmanager fm("image.fits");
std::shared_ptr<FITShdu> primary = fm.GetPrimaryHeader();   // a copy, held in memory

FITShdu empty;                                               // no keyword
FITShdu parsed(headerText);                                  // from a header string of 80-character cards
```

### 1.1 Reading keywords

`Exists(key)` tells whether the header holds a keyword. `GetValueForKey(key)` returns its value as text, and a second form also returns its type. The typed getters convert the value to a C++ type: `GetBoolValueForKey()`, `GetInt8ValueForKey()` to `GetInt64ValueForKey()`, `GetUInt8ValueForKey()` to `GetUInt64ValueForKey()`, `GetFloatValueForKey()` and `GetDoubleValueForKey()`. **Asking for a keyword that the header does not hold throws a `FITSexception`**, and so does asking for a number from a keyword whose value is text, so that a program tests `Exists()` first when a keyword is optional. A hexadecimal value such as `0x1F` is stored as text, since FITS has no hexadecimal numbers, but the numeric getters read it.

```c++
const double exptime = primary->Exists("EXPTIME") ? primary->GetDoubleValueForKey("EXPTIME") : 0.0;
const std::string object = primary->Exists("OBJECT") ? primary->GetValueForKey("OBJECT") : std::string();
const uint64_t nx = primary->GetUInt64ValueForKey("NAXIS1");
```

`begin()` and `end()` iterate over the whole dictionary, and `GetEntry(key)` returns the iterator of one keyword. `Dump(stream)` prints the header and `asString()` returns it as a string of 80-character cards. `GetDimension()` returns the product of the `NAXISn` values, that is the number of pixels of an image or of bytes of a table.

```c++
for(FITSDictionary::const_iterator it = primary->begin(); it != primary->end(); ++it)
    std::cout << it->first << " = " << it->second.value() << " / " << it->second.comment() << std::endl;
```

### 1.2 Setting keywords

`ValueForKey()` creates a keyword or changes the value of an existing one. Its overloads take the value as any arithmetic type, with or without a comment, and choose the keyword type from the C++ type of the value. A form taking the value as text and an explicit `key_type` covers every other case. When an existing keyword receives a value of another type, its type changes to the new one; the comment of an existing keyword is kept.

```c++
FITShdu& h = img->HDU();
h.ValueForKey("EXPTIME", 30.0, "Exposure time [s]");                     // double
h.ValueForKey("NCOMBINE", static_cast<int32_t>(12), "Number of frames");   // 32-bit integer
h.ValueForKey("FLATCOR", true, "Flat-field corrected");                    // logical
h.ValueForKey("OBJECT", std::string("M31"), "Target name");                // text
h.ValueForKey("GAIN", "1.85", fFloat, "Gain [e-/ADU]");                    // text read as a float
```

**A text value must be passed as a `std::string`, not as a string literal.** No overload takes a `const char*`, and C++ converts a pointer to `bool` before it considers the conversion to `std::string`: `h.ValueForKey("OBJECT", "M31")` creates the logical keyword `OBJECT = T`.

The value given with an explicit type must fit it entirely: `"1.5"` for an integer type, or `"70000"` for `fUShort`, throws a `FITSexception` and leaves the keyword unchanged. The structural keywords `BITPIX`, `NAXIS`, `NAXISn`, `PCOUNT` and `GCOUNT` always receive an integer type, even when they are given as text, because CFITSIO cannot read an extension whose structural keywords are quoted strings.

`DeleteKey(key)` removes a keyword. `Import(other, skip)` copies the keywords of another header into this one, except the structural and checksum keywords (`SIMPLE`, `XTENSION`, `EXTEND`, `EXTNAME`, `BITPIX`, `NAXIS*`, `PCOUNT`, `GCOUNT`, `BSCALE`, `BZERO`, `DATASUM`, `CHECKSUM`, `COMMENT`, `HISTORY`) and those listed in the set `skip`. A keyword that this header already holds keeps its value. `Import()` is the way to carry the astrometric and observational keywords of a raw image over to a processed product:

```c++
product.HDU().Import(raw->HDU(), {"DATE-OBS"});   // everything but DATE-OBS and the structural keywords
```

### 1.3 Writing a header

`Write(fptr)` writes every keyword to the current HDU of a CFITSIO handle, creating the keywords that do not exist and updating the others. It does not write `SIMPLE`, `XTENSION` and `EXTEND`, which CFITSIO writes when it creates an HDU. It writes `BSCALE` and `BZERO` only when they differ from 1 and 0, and then both of them. A program rarely calls `Write()` itself: `FITScube::Write()` and `FITSmanager::AppendImage()` call it before writing the pixels.

---

## 2. FITSkeyword: one keyword

A `FITSkeyword` holds the value of a keyword as text, its comment, and its type, a `key_type`. `value()`, `comment()` and `type()` return them, `setValue()` changes the value and `setType()` the type, both checking that the value fits the type. `asString()` returns the card as it is written in a header.

```c++
FITSkeyword gain("1.85", "Gain [e-/ADU]", fFloat);      // checked: throws if "1.85" is not a float
FITSkeyword name("NGC 891", "Target name", fChar);
gain.setValue("2.10");
std::cout << gain.asString() << std::endl;
```

The type of a keyword decides how it is written. The table below lists the types and the values they hold when written; the codes are those of CFITSIO.

| `key_type` | CFITSIO code | Values it holds |
|---|---|---|
| `fChar` | `TSTRING` | any text, written between quotes |
| `fBool` | `TLOGICAL` | 0 or 1 |
| `fByte` | `TBYTE` | 0 to 255 |
| `fShort`, `fUShort` | `TSHORT`, `TUSHORT` | 16-bit signed or unsigned integers |
| `fInt`, `fUInt` | `TINT`, `TUINT` | 32-bit signed or unsigned integers |
| `fLong`, `fULong` | `TLONG`, `TULONG` | 32-bit signed or unsigned integers |
| `fLongLong`, `fULongLong` | `TLONGLONG`, `TULONGLONG` | 64-bit signed or unsigned integers |
| `fFloat`, `fDouble` | `TFLOAT`, `TDOUBLE` | single or double precision real numbers |
| `fUndef` | | a keyword without value |

When a header is read from a file, each keyword receives the type its value suggests. A value that is not a number is text; an integer receives the smallest integer type that holds it; a number with a decimal point or an exponent is a real, `fFloat` or `fDouble` according to its magnitude. The structural keywords receive the integer types CFITSIO expects. A keyword read from a file is not checked against its type, because a file is never refused for the way it writes a value; `validate()` performs that check on request, and the writing functions perform it before writing.

---

## 3. API reference

The complete documentation of both classes is on the [`DSL::FITShdu`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1FITShdu.html) and [`DSL::FITSkeyword`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1FITSkeyword.html) pages of the API reference.

---

*This page was written by AI (Claude Opus 5.5) from the code of DeepSkyFits.*

<!-- This page is generated from wiki/FITShdu.md in the deepskyfits repository. Edit it there: changes made in the web interface are overwritten on the next push. -->
