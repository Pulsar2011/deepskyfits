# FITSwcs: world coordinate systems

The header of an image may describe how its pixels map onto physical coordinates: a position on the sky for a direct image, a wavelength along a spectrum, or both for a data cube. These descriptions follow the FITS World Coordinate System (WCS) standard, and DeepSkyFits reads and evaluates them with WCSLIB through the class `DSL::FITSwcs`, declared in `DSTfits/FITSwcs.h`. Most programs never use the class directly, since an image converts its pixels to world coordinates itself (see [FITSimg](FITSimg#10-world-coordinates)); this page describes the class for the programs that need more, such as a change of celestial system or the WCS of a sub-image.

---

## 1. What the class holds

A header can hold several descriptions of the same pixels: the primary one, whose keywords have no suffix (`CTYPE1`, `CRPIX1`, …), and up to 26 alternates whose keywords end with a letter from `A` to `Z` (`CTYPE1A`, …). `FITSwcs` holds all of them, as the array of `wcsprm` structures that WCSLIB builds from the header, and numbers them from 0 in the order of WCSLIB.

The class is constructed from a header, `FITSwcs(hdu)` with a `FITShdu` or a `std::shared_ptr<FITShdu>`, or from a CFITSIO handle positioned on an image HDU, `FITSwcs(fptr)`. Two optional arguments are passed to the WCSLIB parser `wcspih()`: `relax`, which is `WCSHDR_all` by default and accepts every non-standard keyword that WCSLIB knows, and `ctrl`, which is 0. After parsing, WCSLIB translates the non-standard conventions it recognises, such as a `CD` matrix with `CDELT`, dates written in old formats or units written in non-standard ways, and the warnings of this step are printed on the standard error stream.

An image read from a file builds its `FITSwcs` from its header; `FITScube::getWCS()` returns it, and `FITScube::reLoadWCS()` builds it again after the WCS keywords of the header have been changed. A header without any WCS gives an object for which `getNumberOfWCS()` returns 0, and whose other functions throw.

---

## 2. Conventions and accessors

**`FITSwcs` follows the FITS convention: pixel coordinates are 1-based, the centre of the first pixel being at 1.0 on every axis.** The functions of `FITScube` follow the array convention instead, with 0-based coordinates, and convert to and from the FITS convention internally. A program that mixes the two adds or subtracts 1 explicitly.

The accessors take the index of a description, from 0 to `getNumberOfWCS() − 1`, and, for the values of one axis, the index of the axis counted from 1 as in the keyword names. The forms with a single argument act on description 0.

| Function | Returns |
|---|---|
| `getNumberOfWCS()` | the number of descriptions in the header |
| `getNumberOfAxis(idx)` | the number of axes of description `idx` (`WCSAXES`) |
| `getSuffix(idx)` | the letter of description `idx`, or an empty string for the primary one |
| `CRPIX(idx, axis)` | the reference pixel on `axis`, 1-based |
| `CRVAL(idx, axis)` | the world coordinate of the reference pixel on `axis` |
| `CDELT(idx, axis)` | the increment on `axis`, as normalised by WCSLIB |
| `CTYPE(idx)`, `CUNIT(idx)` | the `CTYPEi` and `CUNITi` of every axis |
| `getStatus()` | the status of the last WCSLIB call, 0 on success |

```c++
#include <DSTfits/FITSmanager.h>
#include <iostream>

using namespace DSL;

FITSmanager fm("image.fits");
const std::shared_ptr<FITScube> img = fm.GetPrimary();
const FITSwcs& wcs = img->getWCS();

for(int k = 0; k < wcs.getNumberOfWCS(); ++k)
{
    const size_t idx = static_cast<size_t>(k);
    const std::vector<std::string> ctype = wcs.CTYPE(idx);
    std::cout << "WCS '" << wcs.getSuffix(idx) << "': " << wcs.getNumberOfAxis(idx) << " axes" << std::endl;
    for(size_t axis = 1; axis <= wcs.getNumberOfAxis(idx); ++axis)
        std::cout << "  " << ctype[axis - 1] << "  CRPIX=" << wcs.CRPIX(idx, axis)
                  << "  CRVAL=" << wcs.CRVAL(idx, axis) << std::endl;
}
```

---

## 3. Converting coordinates

`pixel2world(idx, pixels)` converts points from pixel to world coordinates with description `idx`, and `world2pixel(idx, world)` converts back. Both take and return a vector of points (`pixelVectors` or `worldVectors`), each point being a `std::vector<double>` with one value per axis, so that many points are converted in one call to WCSLIB. Each point of `pixel2world()` must have exactly as many values as the description has axes. A point that WCSLIB cannot convert, such as a pixel outside the projection, makes the whole call throw a `WCSexception`.

The program below prints the sky coordinates of the four corners of a 2048 × 2048 image. The corners are written in the FITS convention, from 1 to 2048.

```c++
const pixelVectors corners = {{1.0, 1.0}, {2048.0, 1.0}, {1.0, 2048.0}, {2048.0, 2048.0}};
const worldVectors radec   = img->getWCS().pixel2world(0, corners);

for(const worldCoords& c : radec)
    std::cout << "RA = " << c[0] << " deg, Dec = " << c[1] << " deg" << std::endl;
```

The same result is obtained from the image, in the 0-based convention, with `img->WorldCoordinatesVector(pixelVectors{{0.0, 0.0}, {2047.0, 0.0}, {0.0, 2047.0}, {2047.0, 2047.0}})`, which is the form most programs use.

---

## 4. Writing the WCS as keywords

`asString(idx)` returns the keywords of description `idx` as WCSLIB writes them, in a string of 80-character cards, and `asFITShdu(idx)` returns them as a `FITShdu`; with the default index −1, both return every description. The keywords are those of the normalised WCSLIB structure, so that they may differ in form from the original header while describing the same transformation, for instance a `CD` matrix written as `PCi_j` with `CDELTi`. `Dump(idx)` prints the full WCSLIB structure on the standard output, for diagnostics.

These functions copy a WCS from one image to another. `FITShdu::Import()` keeps the keywords that the target header already holds, so that the keywords are written one by one with `ValueForKey()`, which replaces them:

```c++
const FITShdu wcsKeys = reference->getWCS().asFITShdu(0);
for(FITSDictionary::const_iterator it = wcsKeys.begin(); it != wcsKeys.end(); ++it)
    target->HDU().ValueForKey(it->first, it->second.value(), it->second.type(), it->second.comment());
target->reLoadWCS();                                   // rebuild the FITSwcs of the target from its header
```

---

## 5. Changing the celestial system

`changeCelestialCorrds(idx, newPole, oldLon, newTypes, alt)` re-expresses the celestial axes of description `idx` in another spherical system, through the WCSLIB function `wcsccs()`. The new system is defined by two angles, as in WCSLIB: `newPole` holds the longitude and latitude, in the new system, of the north pole of the old system, and `oldLon` is the longitude, in the old system, of the north pole of the new system. `newTypes` gives the coordinate types of the new axes, such as `{"GLON", "GLAT"}`, `{"ELON", "ELAT"}` or `{"RA", "DEC"}`, and `alt` the letter of the description to change, empty for the primary one. A second form takes, between `newTypes` and `alt`, the `RADESYS` and the equinox of the new system, which are used when the new axes are equatorial.

The galactic system of the IAU places the north celestial pole at $(l, b) = (122.93192°, 27.12825°)$, and the north galactic pole at a right ascension of $192.85948°$ (J2000). The program below converts the WCS of an image from equatorial to galactic coordinates and computes the galactic coordinates of the central pixel.

```c++
FITSwcs galactic(img->getWCS(), 0);                  // independent copy of description 0
galactic.changeCelestialCorrds(0, {122.93192, 27.12825}, 192.85948, {"GLON", "GLAT"}, "");

const worldVectors lb = galactic.pixel2world(0, pixelVectors{{1024.5, 1024.5}});
std::cout << "l = " << lb[0][0] << " deg, b = " << lb[0][1] << " deg" << std::endl;
```

**A `FITSwcs` copied with the copy constructor shares the WCSLIB structure of the original**, so that a change of celestial system applied to such a copy also changes the original, and the coordinates returned by the image it came from. The constructor `FITSwcs(other, idx)` used above makes an independent copy of one description. The change acts on the structure in memory only; `asFITShdu()` gives the new keywords, which a program writes into a header as in section 4.

For the conversion of individual positions rather than of a whole WCS, between equatorial, galactic and ecliptic coordinates, or between the FK4, FK5 and ICRS frames, the [SkyCoordinates](SkyCoordinates) classes are simpler to use.

---

## 6. The WCS of a sub-image

`FITSwcs(other, idx, origin)` builds the WCS of a sub-image of an image whose WCS is `other`: `origin` holds, for each axis, the 0-based coordinate in the original image of the first pixel of the sub-image, and the reference pixel of each axis becomes `CRPIXi − origin[i]`, all other keywords being kept. `origin` must have one value per axis of the description. The constructor tries the WCSLIB parser with decreasing tolerance (`WCSHDR_all`, `WCSHDR_reject`, `WCSHDR_strict`, `WCSHDR_none`) and throws a `WCSexception` listing the errors if none succeeds. `FITScube::Window()` and `FITScube::Layer()` use it to give their result a WCS.

```c++
const size_t x0 = 512;
const size_t y0 = 768;
const FITSwcs cutout(img->getWCS(), 0, {x0, y0});    // WCS of the window starting at pixel (512, 768)
```

---

## 7. Errors

The functions of `FITSwcs` throw a `WCSexception`, derived from `FITSexception`, when a description index or an axis is out of range, when the object holds no WCS, or when a WCSLIB function fails; the message gives the WCSLIB error and `getStatus()` its code. The constructors from a CFITSIO handle throw a `FITSexception` when the current HDU is not an image.

---

## 8. API reference

The complete documentation is on the [`DSL::FITSwcs` page of the API reference](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1FITSwcs.html). The meaning of the WCS keywords and of the WCSLIB parameters is given in the [WCSLIB documentation](https://www.atnf.csiro.au/computing/software/wcs/).

---

*This page was written by AI (Claude Opus 5.5) from the code of DeepSkyFits.*

<!-- This page is generated from wiki/FITSwcs.md in the deepskyfits repository. Edit it there: changes made in the web interface are overwritten on the next push. -->
