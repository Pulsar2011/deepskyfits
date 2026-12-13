# FITSimg: images and data cubes

An image HDU holds an N-dimensional array of pixels, from a 1-D spectrum to a 2-D image or a 3-D cube of exposures. DeepSkyFits holds such an array in memory, together with its header, a mask of invalid pixels and its world coordinate systems, in two classes declared in `DSTfits/FITSimg.h`: the abstract base `DSL::FITScube` and its typed implementation `DSL::FITSimg<T>`. This page describes how an image is read, created, processed and written.

---

## 1. Two classes: FITScube and FITSimg

`FITScube` defines everything that does not depend on the type of the pixels: the geometry of the array, the header, the mask, the WCS, the statistics, the extraction of sub-images, and arithmetic operators accepting an operand of every numeric type. `FITSimg<T>` stores the pixels in a `std::valarray<T>` and implements these functions for the type `T`. `FITSmanager` returns every image as a `std::shared_ptr<FITScube>`, so that a program can process images without knowing their type, and casts the pointer to `FITSimg<T>` when it needs the typed array.

The type `T` is the C++ type that holds the values of the image exactly. When an image is read, it is chosen from the equivalent `BITPIX` that CFITSIO derives from `BITPIX` and `BZERO`; when an image is created, `T` determines the `BITPIX` and `BZERO` that will be written. The table lists the eleven supported types, the function of `FITScube` that creates an image of each type through a `FITScube*`, and the keywords they correspond to.

| `T` | `BITPIX` | Equivalent `BITPIX` | `BZERO` | Factory function |
|---|---|---|---|---|
| `uint8_t` | 8 | 8 | 0 | `UByteFITSimg()` |
| `int8_t` | 8 | 10 | −128 | `ByteFITSimg()` |
| `int16_t` | 16 | 16 | 0 | `ShortFITSimg()` |
| `uint16_t` | 16 | 20 | 32768 | `UShortFITSimg()` |
| `int32_t` | 32 | 32 | 0 | `IntFITSimg()`, `LongFITSimg()` |
| `uint32_t` | 32 | 40 | 2147483648 | `UIntFITSimg()`, `ULongFITSimg()` |
| `int64_t` | 64 | 64 | 0 | `LongLongFITSimg()` |
| `uint64_t` | 64 | 80 | 2⁶³ | |
| `float` | −32 | −32 | 0 | `FloatFITSimg()` |
| `double` | −64 | −64 | 0 | `DoubleFITSimg()` |

On macOS, where `size_t` and `uint64_t` are distinct types, `FITSimg<size_t>` exists as well and is written as `uint64_t`.

---

## 2. Geometry and pixel addressing

`GetDimension()` returns the number of axes and `Size(i)` the length of axis `i`, counted from 1 as `NAXISi`; `Size(0)` and `Nelements()` return the total number of pixels. The pixels are stored in the FITS order, the first axis varying fastest, so that the pixel at $(x, y, z)$ of an $N_1 \times N_2 \times N_3$ cube has the linear index

$$k = x + N_1\,(y + N_2\,z).$$

Every pixel coordinate is 0-based. `PixelIndex({x, y, z})` converts coordinates to the linear index, and `PixelCoordinates(k)` converts back. `PixelIndex()` also accepts floating-point coordinates, which it rounds to the nearest pixel centre, and returns `Nelements()` for a pixel outside the array, which a program tests before using the index.

```c++
const size_t nx = img->Size(1);
const size_t ny = img->Size(2);
const size_t k  = img->PixelIndex({120, 45});            // = 120 + nx*45
const std::vector<size_t> xy = img->PixelCoordinates(k); // {120, 45}
if(img->PixelIndex({nx, 0}) == img->Nelements())
    std::cout << "pixel (nx, 0) is outside the image" << std::endl;
```

`GetBitPerPixel()` and `GetEqBitPerPixel()` return `BITPIX` and the equivalent `BITPIX`, `GetName()` the extension name (`EXTNAME`), `GetUnit()` the unit of the pixel values read from `BUNIT` (see [Units](Units)), and `HDU()` the header as a `FITShdu` that the program can read and modify (see [FITShdu](FITShdu)).

---

## 3. Reading an image

An image is read through `FITSmanager`, by HDU index or by extension name (see [FITSmanager](FITSmanager#4-reading-headers-images-and-tables)). The whole array is read into memory. CFITSIO applies `BSCALE` and `BZERO` while reading, so that the array holds the physical values. Undefined pixels, those equal to `BLANK` in an integer image and those that are NaN in a floating-point image, are masked.

```c++
FITSmanager fm("science.fits");
std::shared_ptr<FITScube> cube = fm.GetPrimary();
std::shared_ptr<FITScube> var  = fm.GetImage("VARIANCE");
```

### 3.1 Type-independent access

`FITScube` gives access to the pixels whatever their type. `at(k)` returns the value of pixel `k` as a `double`. The family `DoubleValueAtPixel()`, `FloatValueAtPixel()`, `Int32ValueAtPixel()`, `UInt16ValueAtPixel()` and so on converts the value to the type named in the function, from a linear index or from coordinates; these functions return the stored value whether the pixel is masked or not.

```c++
double sum = 0.0;
for(size_t k = 0; k < cube->Nelements(); ++k)
    if(!cube->Masked(k))
        sum += cube->at(k);

const int32_t centre = cube->Int32ValueAtPixel({cube->Size(1)/2, cube->Size(2)/2});
```

### 3.2 Typed access

A program that knows the type, or that tests it, casts the pointer to `FITSimg<T>`. `GetData<T>()` then returns a pointer to the `std::valarray<T>` of the pixels, on which every valarray operation applies; it returns `nullptr` when `T` is not the stored type. `raw_data<T>()` returns a pointer to the first pixel, and `raw_mask()` to the first element of the mask, for code that needs contiguous memory, such as a GPU upload. `operator[](k)` returns the value of pixel `k`, or 0 when the pixel is masked.

```c++
std::shared_ptr<FITSimg<uint16_t>> raw = std::dynamic_pointer_cast<FITSimg<uint16_t>>(cube);
if(raw)
{
    std::valarray<uint16_t>& pixels = *raw->GetData<uint16_t>();
    const uint16_t peak = pixels.max();
    std::cout << "BZERO of the file: " << raw->ReadBzero() << ", peak: " << peak << std::endl;
}
```

A program that must handle every type without writing eleven branches converts the image to the type it computes in, as described in [§9](#9-changing-the-pixel-type).

---

## 4. Creating and writing an image

### 4.1 Creating an image

`FITSimg<T>` has two constructors for a new image. The first takes the number of axes and the list of their lengths, the second a `std::vector` of the lengths. The pixels are set to zero, no pixel is masked, and the header receives `BITPIX`, `NAXIS`, `NAXISn` and the `BZERO` of the type. `SetPixelValue(value, index)` and `SetPixelValue(value, {x, y, ...})` set one pixel, converting the value to `T`; a floating-point value given to an integer image is rounded to the nearest integer, and a value outside the range of `T` throws a `FITSexception`.

```c++
FITSimg<float> img(2, {512, 256});                 // 512 x 256 pixels
for(size_t y = 0; y < img.Size(2); ++y)
    for(size_t x = 0; x < img.Size(1); ++x)
        img.SetPixelValue(std::hypot(x - 256.0, y - 128.0), {x, y});

FITSimg<uint16_t> cube(std::vector<size_t>{100, 100, 16});   // 16 planes of 100 x 100
```

The factory functions of the table of [§1](#1-two-classes-fitscube-and-fitsimg) create an image through a raw `FITScube*`, for code that chooses the type at run time; the caller owns the returned object.

```c++
std::unique_ptr<FITScube> made(FITScube::FloatFITSimg(2, {512, 256}));
```

Copying a `FITSimg<T>`, by its copy constructor or its assignment operator, copies the header, the pixels and the mask.

### 4.2 Writing an image

`Write(fileName, replace)` creates a new file whose primary HDU is the image: the header first, then the pixels. When `replace` is `true`, an existing file of the same name is overwritten; otherwise `Write()` throws if the file exists. To append the image to an existing file as an extension, a program calls `FITSmanager::AppendImage()`, after naming the image with `SetName()`:

```c++
img.HDU().ValueForKey("BUNIT", std::string("e-/s"), "Unit of the pixel values");
img.Write("map.fits", true);                       // new file, image in the primary HDU

FITSimg<float> err(2, {512, 256});
err.SetName("ERR");
FITSmanager fm("map.fits", false);
fm.AppendImage(err);                               // second HDU, EXTNAME = 'ERR'
```

`Write(fptr)` writes the header and the pixels to the current HDU of a CFITSIO handle, for a program that manages the file itself.

**The mask is not written.** `Write()` stores the pixel values as they are, including those of masked pixels. A program that needs to keep the mask writes it as an image of its own, for instance a `FITSimg<uint8_t>` filled from `GetMask()`, or, in a floating-point image, sets the masked pixels to NaN before writing, so that they are masked again when the file is read.

`Bscale()`, `Bzero()` and `Blank()` set the `BSCALE`, `BZERO` and `BLANK` values of the image, and `ReadBscale()`, `ReadBzero()` and `ReadBlank()` return them.

---

## 5. Arithmetic

The four compound operators `+=`, `-=`, `*=` and `/=` apply to the whole image, with three kinds of operand: a scalar, a `std::valarray` of the size of the image, or another image of the same size. The operand may be of any numeric type: it is converted to `T` element by element, a floating-point value given to an integer image being rounded to the nearest integer, halves away from zero. **Masked pixels are never modified.**

```c++
(*img) -= 100.0;              // subtract a bias level from every unmasked pixel
(*img) *= 1.85;               // convert ADU to electrons
(*img) /= exposureTime;       // electrons per second

std::valarray<float> gain(img->Nelements());
// ... fill one gain per pixel ...
(*img) *= gain;               // element by element

(*science) -= (*dark);        // image by image
(*science) /= (*flat);
```

The rules below make the arithmetic predictable whatever the type of the image.

- A scalar that does not fit `T`, such as `-1` for an unsigned image or NaN for an integer image, throws a `FITSexception` before any pixel changes.
- A division by a scalar that is zero once converted to `T` throws; for an integer image, `0.4` is converted to 0.
- A division by a valarray or an image masks the pixels where the divisor, converted to `T`, is zero, and leaves their value unchanged.
- An operation between two images merges their masks: a pixel masked in either image is masked in the result, and is not modified.
- Integer results wrap around modulo $2^N$, $N$ being the number of bits of `T`, as unsigned arithmetic does in C++; for instance, 250 + 10 gives 4 in a `uint8_t` image. The computation never relies on undefined behaviour, the overflow of signed integers and the division of the most negative integer by −1 included.
- A valarray or an image whose size differs from that of the image throws a `FITSexception`.

The operators work through `FITScube` as well, which is how a program combines images whose types it does not know: `(*cubeA) += (*cubeB)` dispatches on the actual type of `cubeB`.

### 5.1 Multi-threading

The operators split large images over all the cores of the machine. An image with a scalar operand is processed on several threads from `ScalarParallelThreshold()` pixels, by default $2^{23}$ (about 2900 × 2900 pixels), and an image with a valarray or image operand from `ArrayParallelThreshold()` pixels, by default $2^{20}$ (about 1024 × 1024 pixels). Below these thresholds the operator runs on the calling thread, because starting threads would cost more than the computation. `SetScalarParallelThreshold()` and `SetArrayParallelThreshold()` change the thresholds for the whole process; 0 forces the multi-threaded path and `SIZE_MAX` the single-threaded one.

---

## 6. The pixel mask

The mask is a `std::valarray<bool>` of the size of the image, called `pxMask`, in which `true` marks a pixel as invalid. It starts with the undefined pixels of the file (see [§3](#3-reading-an-image)), and grows with the divisions by zero and the operations with other masked images (see [§5](#5-arithmetic)). A program masks pixels itself with `MaskPixels()`, which accepts a list of linear indices or a whole `std::valarray<bool>`, or with `MaskPixel()` for one pixel given by its index or its coordinates. Masking never unmasks a pixel that is already masked; `UnmaskPixels()` and `UnmaskPixel()` do. `Masked(k)` and `Masked({x, y})` tell whether a pixel is masked, and `GetMask()` returns a copy of the whole mask.

The comparison operators between an image and a value, or between two images of the same type, return the `std::valarray<bool>` of the pixels that satisfy the comparison, `false` for the masked pixels. Combined with `MaskPixels()`, they mask pixels by threshold:

```c++
std::shared_ptr<FITSimg<uint16_t>> raw = std::dynamic_pointer_cast<FITSimg<uint16_t>>(fm.GetPrimary());
raw->MaskPixels((*raw) >= static_cast<uint16_t>(65535));       // saturated pixels
raw->MaskPixels((*raw) == static_cast<uint16_t>(0));           // dead pixels
raw->MaskPixels({0, 1, 2});                                    // three pixels given by index
raw->MaskPixel(std::vector<size_t>{100, 200});                 // one pixel given by its coordinates
std::cout << raw->GetMask()[raw->GetMask()].size() << " pixels masked" << std::endl;
```

The value compared must have the type `T` of the image, hence the `static_cast`.

---

## 7. Statistics

The statistical functions of `FITScube` compute a property of all the unmasked pixels of the image, as a `double`.

| Function | Quantity |
|---|---|
| `GetSum()`, `GetMean()` | Sum and arithmetic mean |
| `GetMedian()`, `Getpercentil(p)` | Median and percentile of rank $p \in [0, 1]$, by linear interpolation between sorted values |
| `Get5thpercentil()`, `Get25thpercentil()`, `Get75thpercentil()`, `Get95thpercentil()` | The usual percentiles |
| `GetMinimum()`, `GetMaximum()` | Extreme values |
| `GetVariance()`, `GetStdDev()` | Variance and standard deviation |
| `GetQuadraticMean()`, `GetRMS()`, `GetRMSE()` | Quadratic mean, root mean square and root mean square error |
| `GetSkewness()`, `GetKurtosis()` | Third and fourth standardised moments |

```c++
std::cout << "median " << img->GetMedian()
          << ", robust width " << (img->Get75thpercentil() - img->Get25thpercentil()) / 1.349
          << ", unmasked pixels " << img->GetMask()[!img->GetMask()].size() << std::endl;
```

---

## 8. Extraction and resampling

The functions below build an image from part of another, or change its size. Each one updates `NAXISn` and, when the image has a WCS, moves its reference pixel so that the world coordinates of the pixels stay the same. When the WCS cannot be updated, its keywords are removed and a warning is printed, because a wrong WCS is worse than none.

| Function | Result |
|---|---|
| `Window(xMin, yMin, xSize, ySize)` | A new image holding the window of the first two axes that starts at pixel $(x_{min}, y_{min})$; the other axes are kept whole. The window is clipped at the edges of the image. |
| `Resize(xMin, yMin, xSize, ySize)` | The same window, applied to the image itself. |
| `Layer(k)` | A new 2-D image holding plane `k`, counted from 0, of a 3-D cube. It throws for an image that is not 3-D. |
| `Rebin({b1, b2, ...}, doMean)` | A new image in which blocks of $b_1 \times b_2 \times \dots$ pixels are summed, or averaged when `doMean` is `true`. An axis whose factor is 0, absent, or does not divide its length is not rebinned. |
| `AddLayer(img)` | Appends a 2-D image, or the planes of a 3-D cube, as new planes of this image, which becomes 3-D if it was 2-D. Both images must have the same type and the same first two axes. |
| `Overlay(method, clip)` | A new 2-D image combining the planes of a 3-D cube pixel by pixel, by `mean`, `median`, `min`, `max` or `sum`. |

```c++
std::shared_ptr<FITScube> stamp  = img->Window(1000, 1500, 64, 64);    // 64 x 64 stamp
std::shared_ptr<FITScube> binned = img->Rebin({2, 2}, true);           // 2 x 2 average
std::shared_ptr<FITScube> plane  = cube->Layer(3);                      // fourth plane
```

`Overlay()` excludes the masked pixels of each plane from the combination. Its second argument `clip`, a pair $(k_{low}, k_{high})$, also excludes the pixels that lie more than $k_{low}$ standard deviations below or $k_{high}$ standard deviations above the mean of the whole cube; the default $(-1, -1)$ clips nothing. The result records the method in the keyword `OVERLAY`; it keeps only the structural keywords of the cube, so that the WCS and the other keywords have to be copied by the program, for instance with `FITShdu::Import()`.

`Rebin()` adds up every pixel of a block, masked or not, and the image it returns has no masked pixel. A program that rebins an image with masked pixels sets them to a neutral value first.

---

## 9. Changing the pixel type

`cast<U>()` returns a new image of type `U` holding the pixels of this one. A floating-point value converted to an integer type is rounded to the nearest integer, and a value outside the range of `U` is clipped to it; the clipped pixels, and the NaN values converted to an integer type, are masked in the result. The header is copied, except the keywords that depend on the type, which `U` sets. `cast<U>()` throws if the image is already of type `U`.

A program that computes in floating point whatever the type of its input converts every image once:

```c++
std::shared_ptr<FITSimg<float>> asFloat(const std::shared_ptr<FITScube>& cube)
{
    std::shared_ptr<FITSimg<float>> img = std::dynamic_pointer_cast<FITSimg<float>>(cube);
    if(img)
        return img;                                                  // already float
    return std::dynamic_pointer_cast<FITSimg<float>>(cube->cast<float>());
}
```

---

## 10. World coordinates

An image read from a file holds the world coordinate systems described in its header, as a `FITSwcs` (see [FITSwcs](FITSwcs)). `HasWorldCoordinates()` tells whether there is one, `getNumberOfWCS()` how many descriptions the header holds (the primary one and the alternates `A` to `Z`), and `WorldAxisNames()` and `WorldAxisUnits()` the `CTYPEi` and `CUNITi` of a description. `WorldCoordinates()` converts a pixel, given by its linear index, its integer coordinates or floating-point coordinates, to world coordinates; `WorldCoordinatesVector()` converts many pixels at once; `World2Pixel()` and `World2PixelVector()` convert back, and `World2PixelArray()` returns linear indices. The last argument of each function selects the description, 0 by default. **All pixel coordinates are 0-based**, as everywhere in `FITScube`; the conversion to the 1-based convention of WCSLIB is done inside.

```c++
const worldCoords radec = img->WorldCoordinates(std::vector<size_t>{1024, 1024});   // {RA, Dec} in degrees
const pixelCoords xy    = img->World2Pixel({83.8221, -5.3911});                     // back to pixels
```

An image without WCS returns the pixel coordinates themselves from `WorldCoordinates()`, so that display code works on any image. `World2Pixel()` throws for such an image.

---

## 11. Worked examples

### 11.1 Calibrating a science frame

The program below subtracts a master dark from a raw frame, divides it by a normalised master flat, masks the saturated pixels and writes the result as a floating-point image with the keywords of the raw frame.

```c++
#include <DSTfits/FITSmanager.h>
using namespace DSL;

std::shared_ptr<FITSimg<float>> asFloat(const std::shared_ptr<FITScube>& cube);   // see §9

int main()
{
    FITSmanager rawFile("raw.fits");
    FITSmanager darkFile("master_dark.fits");
    FITSmanager flatFile("master_flat.fits");

    const std::shared_ptr<FITScube> raw = rawFile.GetPrimary();
    std::shared_ptr<FITSimg<float>> science = asFloat(raw);
    std::shared_ptr<FITSimg<float>> dark    = asFloat(darkFile.GetPrimary());
    std::shared_ptr<FITSimg<float>> flat    = asFloat(flatFile.GetPrimary());

    // Saturated pixels, found on the raw values
    science->MaskPixels((*science) >= 65000.f);

    (*science) -= (*dark);                    // masks are merged
    (*flat)    /= flat->GetMedian();          // flat normalised to 1
    (*science) /= (*flat);                    // pixels where the flat is 0 are masked

    // Masked pixels become NaN, so that they are masked again when the file is read
    std::valarray<float>& pixels = *science->GetData<float>();
    pixels[science->GetMask()] = std::numeric_limits<float>::quiet_NaN();

    science->HDU().Import(raw->HDU());
    science->HDU().ValueForKey("CALIB", true, "Dark subtracted and flat fielded");
    science->Write("calibrated.fits", true);
    return 0;
}
```

### 11.2 Stacking exposures

The program below stacks ten exposures into a cube with `AddLayer()`, then combines them into a median image, excluding the pixels more than three standard deviations away from the mean.

```c++
std::shared_ptr<FITSimg<float>> stack = asFloat(FITSmanager("frame_01.fits").GetPrimary());

for(int i = 2; i <= 10; ++i)
{
    char name[32];
    std::snprintf(name, sizeof(name), "frame_%02d.fits", i);
    stack->AddLayer(*asFloat(FITSmanager(name).GetPrimary()));
}

const std::shared_ptr<FITScube> median = stack->Overlay(FITScube::overlay::median, {3., 3.});
median->HDU().Import(stack->HDU());           // WCS and observation keywords of the first frame
median->Write("stack_median.fits", true);
```

---

## 12. API reference

The complete documentation is on the [`DSL::FITScube`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1FITScube.html) and [`DSL::FITSimg`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1FITSimg.html) pages of the API reference. The type-erased storage, `FitsArrayBase` and `FitsArray<T>`, is described on the [Utilities](Utilities#5-data-types-and-storage) page.

---

*This page was written by AI (Claude Opus 5.5) from the code of DeepSkyFits.*

<!-- This page is generated from wiki/FITSimg.md in the deepskyfits repository. Edit it there: changes made in the web interface are overwritten on the next push. -->
