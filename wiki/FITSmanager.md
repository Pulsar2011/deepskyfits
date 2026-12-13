# FITSmanager: files and HDUs

`DSL::FITSmanager` is the entry point of DeepSkyFits. It opens or creates a FITS file, moves between its header and data units (HDUs), returns their headers, images and tables as objects held in memory, and writes new or modified HDUs back to the file. It is declared in `DSTfits/FITSmanager.h`, the header that a program usually includes, since it includes the header, image and table classes as well.

---

## 1. What the class holds

A `FITSmanager` owns little more than a CFITSIO file handle, shared through a `std::shared_ptr<fitsfile>` whose deleter closes the file, and the number of HDUs the file holds. Everything it returns is a copy of an HDU in memory: changing a returned image or table does not change the file until the object is written back (see [Architecture](Architecture#3-load-work-in-memory-write-back)). Copying a `FITSmanager` copies the handle, not the file, so that the copies work on the same open file. The file is closed when the last manager that refers to it is destroyed, or when `Close()` is called.

---

## 2. Opening and creating files

A file is opened by giving its name to the constructor. The one-argument constructor opens it read-only; the two-argument constructor opens it for writing when its second argument, `readOnly`, is `false`. The name is handed unchanged to CFITSIO, so that its extended file-name syntax applies: a compressed file such as `image.fits.gz` is opened directly, in read-only mode.

```c++
FITSmanager input("observation.fits");                 // read-only
FITSmanager output("catalogue.fits", false);           // read-write

if(!input.isOpen())
    return 1;
std::cout << input.GetFileName() << " holds " << input.NumberOfHeader() << " HDUs" << std::endl;
```

The static function `Create()` creates a new file and returns a manager on it, open for writing. The file starts with an empty primary HDU, which holds no data, a comment naming the version of DeepSkyFits that created it, and the `DATE` keyword. When its second argument `replace` is `true`, an existing file of the same name is overwritten; otherwise `Create()` throws a `FITSexception` if the file exists. `Open()` and `OpenFile()` complete the set: `Open()` returns a new manager on another file, while `OpenFile()` makes the current manager point to another file.

```c++
FITSmanager out = FITSmanager::Create("products.fits", true);   // overwrite if it exists
```

`Close()` releases the handle of this manager, and `Status()` returns the last CFITSIO status code it recorded. Every failure to open, read or write throws a `FITSexception` (see [Utilities](Utilities#1-errors-and-warnings)), so that `Status()` is rarely needed.

---

## 3. Moving between HDUs

HDUs are numbered from 1, the primary HDU, as in CFITSIO. `NumberOfHeader()` returns their number, `MoveToHDU(i)` makes HDU `i` the current one and returns its type, and `MoveToPrimary()` returns to the primary HDU. The type is one of the CFITSIO codes, which DeepSkyFits names in the enumeration `DSL::ttype`: `timg` for an image, `tbinary` for a binary table and `tascii` for an ASCII table. `MoveToHDU()` throws if the index is outside `[1, NumberOfHeader()]`. `CurrentHDUindex()` returns the index of the current HDU, and `CurrentHDU()` the shared CFITSIO handle itself, for a program that needs to call CFITSIO directly.

The functions that read or write an HDU by index or by name move to it themselves, so that `MoveToHDU()` is only needed to find out the type of an HDU before reading it.

---

## 4. Reading headers, images and tables

Three families of functions return the content of an HDU. Each family has a function for the primary HDU (or the first one), a function taking an HDU index, and a function taking an extension name (the `EXTNAME` keyword).

| Content | Primary HDU | By index | By name | Returned type |
|---|---|---|---|---|
| Header | `GetPrimaryHeader()` | `GetHeaderAtIndex(i)` | `GetHeader(name)` | `std::shared_ptr<FITShdu>` |
| Image | `GetPrimary()` | `GetImageAtIndex(i)` | `GetImage(name)` | `std::shared_ptr<FITScube>` |
| Table | | `GetTableAtIndex(i)` | `GetTable(name)` | `std::shared_ptr<FITStable>` |

`GetHeader(name)` looks for an image extension of that name first, then for a binary table and then for an ASCII table. `GetImageAtIndex()` throws if the HDU is not an image or if it holds no data, as the primary HDU of a file that only holds tables. It reads the pixel array into a `FITSimg<T>` whose type `T` holds the values of the image exactly, chosen from its equivalent `BITPIX` (the [FITSimg](FITSimg#1-two-classes-fitscube-and-fitsimg) page gives the correspondence), and returns it through its base class `FITScube`. A program that needs the typed array casts the pointer:

```c++
std::shared_ptr<FITScube> cube = input.GetPrimary();
std::shared_ptr<FITSimg<float>> img = std::dynamic_pointer_cast<FITSimg<float>>(cube);
if(!img)
    std::cerr << "The primary image is not a float image (BITPIX = " << cube->GetBitPerPixel() << ")" << std::endl;
```

`GetTableAtIndex()` and `GetTable()` read every column of the table into memory. They throw if the HDU is not a table.

The following program lists the content of a file. It finds the type of each HDU with `MoveToHDU()`, and skips the HDUs whose `NAXIS` is 0, which hold no data.

```c++
#include <DSTfits/FITSmanager.h>
using namespace DSL;

int main(int argc, char** argv)
{
    FITSmanager fm(argv[1]);

    for(int i = 1; i <= fm.NumberOfHeader(); ++i)
    {
        const int type = fm.MoveToHDU(i);
        const std::shared_ptr<FITShdu> hdr = fm.GetHeaderAtIndex(i);
        const std::string name = hdr->Exists("EXTNAME") ? hdr->GetValueForKey("EXTNAME") : std::string("PRIMARY");

        std::cout << "HDU " << i << " (" << name << "): ";

        if(type == timg && hdr->GetUInt64ValueForKey("NAXIS") > 0)
        {
            const std::shared_ptr<FITScube> img = fm.GetImageAtIndex(i);
            std::cout << img->GetDimension() << "-D image of " << img->Nelements() << " pixels, BITPIX " << img->GetBitPerPixel();
        }
        else if(type == tbinary || type == tascii)
        {
            const std::shared_ptr<FITStable> tbl = fm.GetTableAtIndex(i);
            std::cout << "table of " << tbl->nrows() << " rows and " << tbl->ncols() << " columns";
        }
        else
            std::cout << "no data";

        std::cout << std::endl;
    }
    return 0;
}
```

---

## 5. Writing to a file

A manager writes to a file opened for writing, either with the two-argument constructor and `readOnly = false`, or with `Create()`. The functions below append HDUs or change keywords; they write through CFITSIO immediately, and `Write()` flushes the CFITSIO buffers to the disk.

#### Appending an image

`AppendImage(img)` appends an image extension at the end of the file, with the header and the pixels of `img`. The extension takes the name given to the image by `FITScube::SetName()`. To write an image as the primary HDU of a new file, a program calls `FITScube::Write(fileName, replace)` instead (see [FITSimg](FITSimg#4-creating-and-writing-an-image)).

#### Inserting and updating a table

`InsertTable(table)` appends a table at the end of the file. It throws if the file already holds a table with the same `EXTNAME`. `UpdateTable(table)` replaces a table already in the file: it finds the HDU by the `EXTNAME` of the table, or, for a table without name, by the HDU number recorded when it was read, deletes that HDU, and appends the new version at the end of the file. **The updated table therefore moves to the last position of the file**, and the HDUs that followed it move up by one. The [FITStable](FITStable#6-writing-a-table) page describes what is written for a table.

#### Adding or changing keywords

`AppendKeyToPrimary(key, keyword)` and `AppendKeyToHeader(hdu, key, keyword)` write a `FITSkeyword` (see [FITShdu](FITShdu#2-fitskeyword-one-keyword)) to the primary HDU or to HDU number `hdu`, creating the keyword or updating its value. A second form of `AppendKeyToHeader()` takes the CFITSIO type code, the value as text and an optional comment, and `AppendKey()` does the same on the current HDU. The value is read strictly as the requested type: `"1.5"` for an integer keyword, or `"300"` for a `TBYTE` keyword, throws a `FITSexception` and leaves the header unchanged.

```c++
FITSmanager fm("image.fits", false);
fm.AppendKeyToPrimary("OBSERVER", FITSkeyword("J. Doe", "Who acquired the data", fChar));
fm.AppendKeyToHeader(1, "EXPTIME", TDOUBLE, "30.0", "Exposure time [s]");
fm.Write();
```

`AppendKeyToHeader()` with a `FITSkeyword` throws when the value does not match its type, but it reports the other errors, such as a CFITSIO failure, on the standard error stream and returns without throwing.

#### A multi-extension file

The program below creates a file with an empty primary HDU, a science image, a variance image and a source table, and records the number of sources in the primary header.

```c++
FITSmanager out = FITSmanager::Create("products.fits", true);

FITSimg<float> science(2, {2048, 2048});
science.SetName("SCI");
FITSimg<float> variance(2, {2048, 2048});
variance.SetName("VAR");
// ... fill the images ...

out.AppendImage(science);                          // HDU 2
out.AppendImage(variance);                         // HDU 3

std::shared_ptr<FITStable> sources = std::make_shared<FITStable>("SOURCES");
// ... add columns (see the FITStable page) ...
out.InsertTable(sources);                          // HDU 4

out.AppendKeyToPrimary("NSOURCES", FITSkeyword(std::to_string(sources->nrows()), "Number of detected sources", fLong));
out.Write();
```

---

## 6. Threads

The file handle of a manager is protected by a `std::shared_mutex`: the functions that only read the handle take it in shared mode, and those that move to another HDU or write take it in exclusive mode. Moving to an HDU and acting on it are done under one lock, so that two threads using the same manager cannot interleave a move with the read or write of the other. `IsExclusivelyLocked()` and `CanAcquireSharedLock()` report the state of the lock without blocking, for diagnostics. CFITSIO itself is serialised by the global lock described on the [Architecture](Architecture#8-threads) page.

---

## 7. API reference

The complete list of member functions, with their Doxygen documentation, is on the [`DSL::FITSmanager` page of the API reference](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1FITSmanager.html).

---

*This page was written by AI (Claude Opus 5.5) from the code of DeepSkyFits.*

<!-- This page is generated from wiki/FITSmanager.md in the deepskyfits repository. Edit it there: changes made in the web interface are overwritten on the next push. -->
