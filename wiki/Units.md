# Units: physical units of keywords and columns

FITS records the physical unit of an image in the keyword `BUNIT` and that of a table column in `TUNITn`, as text in the syntax of the FITS standard. When a program combines quantities, for instance by dividing a flux in electrons per second by a quantum efficiency in electrons per photon, the unit of the result should be derived rather than typed by hand. The class `DSL::unit`, declared in `DSTfits/FITSunit.h`, parses such units and does their algebra.

---

## 1. What the class does

A `unit` holds a set of terms, each made of a symbol and an integer exponent. Multiplying two units adds the exponents of their common symbols, dividing subtracts them, and a term whose exponent reaches zero is removed, so that cancellations happen without any special treatment: the unit `erg/ph.e-/s.ph/e-`, obtained by concatenating unit strings, reduces to `erg/s`.

**The class does unit bookkeeping, not unit conversion.** Prefixes carry no arithmetic, so that `km` and `m` are two unrelated symbols, and `unit("km") == unit("m")` is false. The only number a unit may contain is the scale factor 10 with an exponent, such as `10**-16`, which multiplies as a number: `10**-16.erg` times `10**16` gives `erg`.

---

## 2. Syntax

A unit is a sequence of terms separated by `.`, `*` or blanks for a multiplication, and by `/` for a division. **A `/` applies to the term that follows it and to that term only**, a convention that the FITS standard leaves open: `erg/ph.e-/s` reads as $\mathrm{erg\cdot ph^{-1}\cdot e^{-}\cdot s^{-1}}$. A term is a symbol, optionally followed by an exponent written `**n` or `^n`, where `n` is an integer that may be signed. A symbol is a run of letters, optionally closed by a single `+` or `-`, so that `e-` and `e+` are read as symbols, or the scale factor `10`.

The parser reads the whole string and never skips what it cannot explain, so that a malformed unit is reported as an error rather than read as a plausible wrong unit. The constructor throws a `FITSexception` with the code `BAD_KEYCHAR` for a misplaced character and `BAD_C2I` for an exponent that cannot be read.

| Text | Read as |
|---|---|
| `erg/s`, `erg / s` | erg s⁻¹ |
| `erg.s`, `erg*s`, `erg s` | erg s |
| `ph**2`, `ph^2`, `ph.ph` | ph² |
| `m**-1`, `m^-1` | m⁻¹ |
| `10**-16 erg/s/cm**2/Angstrom` | 10⁻¹⁶ erg s⁻¹ cm⁻² Å⁻¹ |
| empty or blank | dimensionless |
| `erg2`, `erg**`, `erg/`, `/s`, `erg#s`, `2erg`, `1/s`, `erg/1000` | errors |

---

## 3. Operations

| Function | Result |
|---|---|
| `unit()`, `unit("")` | a dimensionless unit |
| `unit(text)` | the unit read from `text` |
| `a *= b`, `a * b` | the product |
| `a /= b`, `a / b` | the ratio |
| `a.pow(n)` | the unit raised to the integer power `n`; the scale factor is raised as well |
| `a == b`, `a != b` | equality of the terms, whatever their order in the text |
| `dimensionless()` | `true` when no term is left |
| `asString()` | the canonical text of the unit |
| `cbegin()`, `cend()`, `find(symbol)` | iteration over the terms, as pairs of symbol and exponent |

`asString()` writes the scale factor first, then the terms with a positive exponent and then, each behind a `/`, those with a negative exponent, each group ordered by symbol. The canonical form reads back to the same unit, and a dimensionless unit is written as an empty string.

```c++
#include <DSTfits/FITSunit.h>

using namespace DSL;

unit f("e-/s");                  // electrons per second
f /= unit("e-/ph");              // divide by the quantum efficiency
f *= unit("erg/ph");             // energy of a photon
f.asString();                    // "erg/s": ph and e- cancelled

const unit variance = f.pow(2);  // "erg**2/s**2", the unit of the variance

const unit s("10**-16 erg/s/cm**2");
s.pow(2).asString();             // "10**-32.erg**2/cm**4/s**2"
```

---

## 4. Units of images and columns

The unit of an image is read from, and written to, its header as text; the unit of a table column is returned by `FITSform::asUnit()` and changed with `FITSform::setUnit()` (see [FITStable](FITStable#2-column-types)). The program below converts a floating-point image from ADU to electrons per second and updates `BUNIT` accordingly; on an integer image, the factor itself would first be rounded to an integer (see [FITSimg](FITSimg#5-arithmetic)).

```c++
const double gain    = img->HDU().GetDoubleValueForKey("GAIN");       // e-/adu
const double exptime = img->HDU().GetDoubleValueForKey("EXPTIME");    // s

(*img) *= gain / exptime;

unit bunit(img->HDU().GetValueForKey("BUNIT"));                        // "adu"
bunit *= unit("e-/adu");
bunit /= unit("s");
img->HDU().ValueForKey("BUNIT", bunit.asString(), fChar);              // "e-/s"
```

A column computed with `computeColumn()` has no unit. The program below derives it from the units of the columns it was computed from.

```c++
const unit ratio = cat->getColumn("FLUX")->asUnit() / cat->getColumn("FLUX_ERR")->asUnit();
cat->computeColumn("SNR = FLUX / FLUX_ERR");
cat->getColumn("SNR")->setUnit(ratio.asString());                      // empty: the ratio is dimensionless
```

---

## 5. API reference

The complete documentation is on the [`DSL::unit` page of the API reference](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1unit.html).

---

*This page was written by AI (Claude Opus 5.5) from the code of DeepSkyFits.*

<!-- This page is generated from wiki/Units.md in the deepskyfits repository. Edit it there: changes made in the web interface are overwritten on the next push. -->
