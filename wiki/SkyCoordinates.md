# SkyCoordinates: positions on the sky

Where a WCS maps the pixels of an image onto the sky, a catalogue gives the positions of the objects themselves, often in another system, another frame or at another date than the image. DeepSkyFits provides a small hierarchy of classes for these positions, declared in `DSTfits/FITSwcs.h`: the abstract base `DSL::SkyCoordinates` and the three concrete classes `EquatorialCoordinates`, `GalacticCoordinates` and `EclipticCoordinates`. Every constant, rotation matrix and propagation is delegated to the SuperNOVAS library, so that none of them is reimplemented in DeepSkyFits. The README of the project gives a first tour of these classes; this page describes them in more detail and shows how they are used together with images.

---

## 1. System, frame and epoch

A position on the sky is described by three independent quantities, and each class keeps them apart, so that a change of one of them never changes the others silently.

| Quantity | What it fixes | Changed by | What changes |
|---|---|---|---|
| System, `CoordSystem` | the pole and the origin from which the two angles are measured: equatorial, galactic or ecliptic | `toEquatorial()`, `toGalactic()`, `toEcliptic()` | the numbers only: the direction is the same |
| Frame, `CoordFrame` | the orientation of the axes: `FK4`, `FK5`, `ICRS` or `HIPPARCOS` | the two-argument conversions, `toFK4()`, `toFK5()`, `toICRS()` | the axes rotate under the star |
| Epoch, `getEpoch()` | the date at which the position is valid, as a Julian date on the TT scale | `atEpoch()`, `atCurrentEpoch()` | the star moves along its own motion |

Angles are in degrees throughout, proper motions in mas/yr, parallaxes in mas, radial velocities in km/s and epochs in Julian days (TT). The only exception is the static function `EquatorialCoordinates::convertFrame()`, which takes the right ascension in hours, following the convention of SuperNOVAS catalogues. `CoordFrame` and `CoordSystem` are available at namespace scope as `DSL::CoordFrame` and `DSL::CoordSystem`, and `DSL::SkyCoord` is a short name for `SkyCoordinates`.

---

## 2. The classes and their constructors

`SkyCoordinates` stores the two angles, the proper motion, the parallax, the radial velocity, the epoch, the system and the frame; it cannot be instantiated. `EquatorialCoordinates` holds a right ascension and a declination and is the pivot of the hierarchy: every frame change and every propagation in time is done in equatorial coordinates, and the other two classes go through it. It is also the only class that carries a proper motion. `GalacticCoordinates` holds a galactic longitude and latitude, on the IAU definition (north galactic pole at RA 192.85948°, Dec +27.12825°, J2000), and `EclipticCoordinates` an ecliptic longitude and latitude.

| Constructor | Position |
|---|---|
| `EquatorialCoordinates(ra, dec)` | fixed direction in the ICRS, at J2000.0 |
| `EquatorialCoordinates(ra, dec, frame)` | fixed direction in `frame`, at the standard epoch of that frame |
| `EquatorialCoordinates(ra, dec, pmRA, pmDEC)` | moving source in the ICRS, at J2000.0 |
| `EquatorialCoordinates(ra, dec, pmRA, pmDEC, frame)` | moving source in `frame`, at its standard epoch |
| `EquatorialCoordinates(ra, dec, pmRA, pmDEC, parallax, rv, frame, epoch)` | complete catalogue entry; `frame` is the ICRS and `epoch` the standard epoch of the frame by default |
| `GalacticCoordinates(glon, glat)` | galactic direction, on the axes of the ICRS |
| `EclipticCoordinates(elon, elat)` | ecliptic direction, on the axes of the ICRS |

The proper motion in right ascension, `pmRA`, includes the factor $\cos\delta$, as in modern catalogues. The standard epochs of the frames are B1950.0 for FK4, J1991.25 for HIPPARCOS and J2000.0 for FK5 and the ICRS. The values are read with `getRA()`, `getDEC()`, `getPMRA()` and `getPMDEC()`, `getGLON()` and `getGLAT()`, or `getELON()` and `getELAT()`, the longitudes being returned between 0° and 360°; `getParallax()`, `getRadialVelocity()` and `getEpoch()` are common to all classes, and `dump(stream)` prints the content of an object.

---

## 3. Converting between systems

A conversion does not return a new object: it fills an object given by pointer, which may be of any of the three classes. The form with one argument keeps the frame of the source, and the form with two arguments also rotates the result into the given frame.

```c++
#include <DSTfits/FITSwcs.h>

using namespace DSL;

const EquatorialCoordinates m31(10.68470, 41.26875);   // ICRS, J2000.0

GalacticCoordinates gal;
m31.toGalactic(&gal);                                    // l = 121.174 deg, b = -21.573 deg

EclipticCoordinates ecl;
m31.toEcliptic(&ecl);                                    // ecliptic coordinates on the ICRS axes
m31.toEcliptic(&ecl, CoordFrame::FK4);                   // ... and on the FK4 axes of B1950.0
```

The parallax, the radial velocity and the epoch are carried through every conversion, since they belong to the star rather than to the axes. **The proper motion is set to zero in a galactic or ecliptic result**, because it would have to be projected onto the new axes, which the classes do not do; a program that needs the proper motion keeps the position in equatorial coordinates.

The ecliptic conversions use the obliquity of J2000.0 on both sides of a frame change, so that such a change is a rotation about the ecliptic pole, which moves the longitude by the general precession and leaves the latitude almost unchanged, and is exactly invertible. It is not the mean obliquity of the target epoch.

---

## 4. Changing frame

`toICRS()`, `toFK5()` and `toFK4()` rotate an equatorial position into another frame, and are equivalent to `toEquatorial(&output, frame)`. The proper motion, the parallax and the radial velocity are rotated with the position. Two cases deserve attention. HIPPARCOS and the ICRS have the same axes, so that the conversion between them changes nothing: what distinguishes them is their epoch, which only `atEpoch()` changes. FK4, on the contrary, is defined at B1950.0, and a conversion into or out of it moves the star over the fifty years between B1950.0 and J2000.0 as well as rotating it, so that the epoch of the result differs from that of the source; `getEpoch()` gives it.

```c++
EquatorialCoordinates fk4;
m31.toFK4(&fk4);                                         // identical to m31.toEquatorial(&fk4, CoordFrame::FK4)
```

A program that holds plain numbers rather than objects uses the static function `convertFrame()`. **Its right ascensions are in hours**, its declinations in degrees, and a second form also converts the parallax and the radial velocity.

```c++
double raOut = 0.0, decOut = 0.0, pmRaOut = 0.0, pmDecOut = 0.0;
EquatorialCoordinates::convertFrame(4.0, 20.0, 30.0, -10.0,          // RA [h], Dec [deg], pmRA, pmDec [mas/yr]
                                    CoordFrame::FK4, CoordFrame::FK5,
                                    raOut, decOut, pmRaOut, pmDecOut);
```

---

## 5. Moving a star in time

`atEpoch(epoch, &output)` moves an equatorial position along its own space motion, from `getEpoch()` to `epoch`, without rotating the axes. The epoch is given as a Julian date, as a string such as `"J2026.7"`, `"B1950.0"` or `"HIP"`, or as a frame whose standard epoch is wanted; `atCurrentEpoch(&output)` moves the star to the present instant. When the parallax and the radial velocity are known, the propagation follows the true space motion of the star and includes the perspective acceleration of nearby stars; with a parallax of 0, it is purely angular, which is the correct treatment for a distant source.

```c++
// Barnard's Star, as published by Hipparcos at epoch J1991.25
const EquatorialCoordinates barnard(269.45207, 4.66829,    // [deg] RA, Dec
                                    -798.58, 10328.12,     // [mas/yr] pmRA, pmDec
                                    547.45, -110.51,       // [mas] parallax, [km/s] radial velocity
                                    CoordFrame::HIPPARCOS);

EquatorialCoordinates at2000;
barnard.atEpoch("J2000.0", &at2000);

EquatorialCoordinates now;
barnard.atCurrentEpoch(&now);
std::cout << barnard.angularSeparation(now) * 3600.0 << " arcsec travelled since J1991.25" << std::endl;
```

`SkyCoordinates::epochOf(frame)` and `SkyCoordinates::epochOf(text)` return the Julian date of a frame's standard epoch or of an epoch written as text, with `B` or `J` for Besselian or Julian years (without letter, years before 1984.0 are read as Besselian). `SkyCoordinates::currentEpoch()` returns the present instant.

A propagation to another epoch followed by the propagation back does not return exactly to the starting point when the radial velocity is not zero. The difference, of order $\mu\,\Delta t\,(v_r\,\Delta t/d)$, is about 0.4 mas for a star at 50 pc moving at 30 km/s over fifty years; it comes from the SuperNOVAS function `transform_cat()` and vanishes for a zero radial velocity.

---

## 6. Angular separation

`a.angularSeparation(b)` returns the great-circle angle between two positions, in degrees between 0 and 180. It uses the haversine formula below 90°, where it remains accurate for very small separations, and the law of cosines above. The two angles of each object are compared as stored: two positions in different systems, frames or epochs are converted to the same ones first, otherwise the result has no meaning.

---

## 7. Using sky coordinates with an image

An image gives the world coordinates of its pixels through its WCS (see [FITSimg](FITSimg#10-world-coordinates) and [FITSwcs](FITSwcs)), usually as an equatorial position in the ICRS. The classes of this page convert such a position into another system, or bring a catalogue position to the date and frame of the image before it is converted to a pixel.

The program below computes the galactic latitude of the centre of a 2048 × 2048 image, for instance to estimate the density of foreground stars.

```c++
const worldCoords centre = img->WorldCoordinates(pixelCoords{1023.5, 1023.5});   // 0-based centre of the image

const EquatorialCoordinates c(centre[0], centre[1]);
GalacticCoordinates g;
c.toGalactic(&g);
std::cout << "b = " << g.getGLAT() << " deg" << std::endl;
```

The second program finds the pixel at which a high proper-motion star appears on an image. The catalogue position is moved to the epoch of the observation, read from the keyword `MJD-OBS`, before being converted to pixel coordinates. `MJD-OBS` is usually given in UTC, whereas the epoch is on the TT scale; the difference of about one minute is negligible for a proper motion.

```c++
const double jdObs = img->HDU().GetDoubleValueForKey("MJD-OBS") + 2400000.5;   // MJD -> JD

EquatorialCoordinates atObs;
barnard.atEpoch(jdObs, &atObs);                          // HIPPARCOS axes = ICRS axes, at the date of the image

const pixelCoords xy = img->World2Pixel({atObs.getRA(), atObs.getDEC()});      // 0-based pixel coordinates
std::cout << "x = " << xy[0] << ", y = " << xy[1] << std::endl;
```

When the WCS of the image refers to another frame, such as FK5 (`RADESYS = 'FK5'`), the position is first rotated into that frame with `toFK5()`; the axes of FK5 and of the ICRS differ by a few tens of milliarcseconds.

---

## 8. Errors and pitfalls

Every conversion throws `std::invalid_argument` when the destination pointer is null, and the conversions that rotate into a frame, as well as `convertFrame()`, throw it when a frame is `UNDEFINED`. `atEpoch()` throws `std::invalid_argument` for an epoch string that SuperNOVAS does not recognise, and `std::runtime_error` if SuperNOVAS fails; `currentEpoch()` throws `std::runtime_error` if the system clock cannot be converted.

`CoordSystem::UNDEFINED` and `CoordSystem::EQUATORIAL` have the same value, 0, so that an object whose system was never set reads as equatorial; `UNDEFINED` is therefore a default rather than a detectable error.

---

## 9. API reference

The complete documentation is on the [`DSL::SkyCoordinates`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1SkyCoordinates.html), [`DSL::EquatorialCoordinates`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1EquatorialCoordinates.html), [`DSL::GalacticCoordinates`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1GalacticCoordinates.html) and [`DSL::EclipticCoordinates`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1EclipticCoordinates.html) pages of the API reference.

---

*This page was written by AI (Claude Opus 5.5) from the code of DeepSkyFits.*

<!-- This page is generated from wiki/SkyCoordinates.md in the deepskyfits repository. Edit it there: changes made in the web interface are overwritten on the next push. -->
