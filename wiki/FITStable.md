# FITStable: binary and ASCII tables

A table HDU stores rows of named, typed columns, such as a source catalogue or a list of exposures. DeepSkyFits reads a whole table into memory, lets a program read, modify, add, sort and select its rows, and writes it back to a file. The classes are declared in `DSTfits/FITStable.h`. This page describes how a table is read, built and written; the selection of rows by the values of their columns, and the operations on the selected rows, are described on the [Table selection](Table-selection) page.

---

## 1. Three classes

A table is represented by three classes. `DSL::FITSform` describes one column, with the information that FITS stores in the header (name, type, unit, repeat count, string width, `TSCAL`/`TZERO`, position) and an opaque buffer for the values. `DSL::FITScolumn<T>` derives from it and holds the values as a `std::vector<T>`, where `T` is the C++ type of one cell. `DSL::FITStable` holds the header of the table, as a `FITShdu`, and the list of its columns, and provides the functions that act on whole rows: reading, writing, iteration, sorting and selection.

| Class | Holds | Typical use |
|---|---|---|
| `FITStable` | header, list of columns, table type (binary or ASCII) | read or write a table, iterate over rows, select rows |
| `FITSform` | description of one column, opaque buffer | find the name, type, unit or size of a column at run time |
| `FITScolumn<T>` | `std::vector<T>` of the cells | create a column, fill it with values, insert it into a table |

The columns of a table are owned by it: `getColumn()` returns a reference to the `std::unique_ptr<FITSform>` held by the table, and `InsertColumn()` stores a copy of the column it receives. Copying a `FITStable` copies its header and every column.

---

## 2. Column types

The type of a column is given by two quantities: its CFITSIO data type, named in the enumeration `DSL::dtype`, and the C++ type `T` of one cell. When a table is read, the data type is the *equivalent* type that CFITSIO derives from `TFORMn` and `TZEROn`, so that a `1I` column with `TZERO = 32768` is read as unsigned 16-bit integers. A column whose repeat count is 1 holds one value per row; a column whose repeat count is larger holds a `std::vector` of values per row. The table lists the correspondence.

| `TFORM` letter | `dtype` | Scalar cell `T` | Vector cell `T` (repeat > 1) |
|---|---|---|---|
| `L` | `tlogical` | `bool` | `FITSform::boolVector` |
| `X` | `tbit` | `bool` | `FITSform::boolVector` |
| `B` | `tbyte` | `uint8_t` | `FITSform::uint8Vector` |
| `B` with `TZERO = −128` | `tsbyte` | `int8_t` | `FITSform::int8Vector` |
| `I` | `tshort` | `int16_t` | `FITSform::int16Vector` |
| `I` with `TZERO = 32768` | `tushort` | `uint16_t` | `FITSform::uint16Vector` |
| `J` | `tint`, `tlong` | `int32_t` | `FITSform::int32Vector` |
| `J` with `TZERO = 2³¹` | `tuint`, `tulong` | `uint32_t` | `FITSform::uint32Vector` |
| `K` | `tlonglong` | `int64_t` | `FITSform::int64Vector` |
| `K` with `TZERO = 2⁶³` | `tulonglong` | `uint64_t` | `FITSform::uint64Vector` |
| `E` | `tfloat` | `float` | `FITSform::floatVector` |
| `D` | `tdouble` | `double` | `FITSform::doubleVector` |
| `A` | `tstring` | `std::string` | `FITSform::stringVector` |
| `C` | `tcplx` | `FITSform::complex` | `FITSform::complexVector` |
| `M` | `tdbcplx` | `FITSform::dblcomplex` | `FITSform::dblcomplexVector` |

`FITSform::complex` and `FITSform::dblcomplex` are `std::pair<float, float>` and `std::pair<double, double>`, holding the real and the imaginary parts. A string column `rAw`, whose total width `r` is a multiple of the width `w` of one string, holds one `std::string` per row when `r = w`, and a `FITSform::stringVector` of `r/w` strings otherwise.

**Every typed access to a column uses exactly the type `T` of its cells.** Asking for `int64_t` values from a `J` column, or for `double` values from an `E` column, throws `std::bad_cast`: the values are never converted. A program that does not know the types in advance reads them from the column descriptor:

| Function of `FITSform` | Returns |
|---|---|
| `getName()`, `getUnit()` | `TTYPEn` and `TUNITn` |
| `asUnit()` | the unit as a [`DSL::unit`](Units) |
| `getType()` | the `dtype` of the column |
| `getNelem()` | the repeat count: 1 for a scalar column, the number of elements of the vectors otherwise |
| `getWidth()` | the width of one string, or the size in bytes of one element |
| `getScale()`, `getZero()` | `TSCALn` and `TZEROn` |
| `getPosition()` | the position of the column in the table, counted from 1 |
| `getTTYPE()` | the `TFORMn` code written for the column, such as `1J`, `20A` or `3E` |
| `payloadType()` | the `std::type_index` of `T` |

`FITStable::listColumns()` returns, for each column, a vector of three strings holding its name, its `TFORM` code and its unit. `tbl["NAME"].colType()` and `tbl["NAME"].colNelem()` return the type and the repeat count of a column by name.

---

## 3. Reading a table

A program usually obtains a table from a [`FITSmanager`](FITSmanager), with `GetTableAtIndex(i)` for HDU number `i` or `GetTable(name)` for the extension named `name`, both returning a `std::shared_ptr<FITStable>`. A program that already holds a CFITSIO handle constructs the table directly with `FITStable(fptr, i)` or `FITStable(fptr, name)`. In every case, all the columns and all the rows are read into memory, and the file is not accessed again by the table.

`nrows()` and `ncols()` return the numbers of rows and columns, `GetName()` the value of `EXTNAME` (or `"NO NAME"`), `getTableType()` `DSL::tbinary` or `DSL::tascii`, `HDU()` the header, and `Dump(std::cout)` prints a description of every column with the first values. When a table has no `EXTNAME`, the table records the number of its HDU in a keyword `HDUBLKNO` of its in-memory header, which `FITSmanager::UpdateTable()` uses to find the HDU again.

The program below opens a catalogue and lists its columns.

```c++
#include <DSTfits/FITSmanager.h>
#include <iostream>
#include <string>
#include <vector>

using namespace DSL;

int main()
{
    FITSmanager fm("catalogue.fits");
    const std::shared_ptr<FITStable> cat = fm.GetTable("SOURCES");

    std::cout << cat->GetName() << ": " << cat->nrows() << " rows, "
              << cat->ncols() << " columns" << std::endl;

    const FITStable::clist columns = cat->listColumns();
    for(const std::vector<std::string>& c : columns)
        std::cout << "  " << c[0] << "  TFORM=" << c[1] << "  unit=" << c[2] << std::endl;

    return 0;
}
```

---

## 4. Accessing columns and rows

### 4.1 Whole columns

`getColumn(name)` returns the descriptor of a column, and `values<T>()` the vector of its cells. `getColumn(i)` finds a column by its position, counted from 1 as in `TTYPEi`. Both throw `std::out_of_range` when the column does not exist.

```c++
const std::vector<double>&      ra   = cat->getColumn("RA")->values<double>();
const std::vector<double>&      dec  = cat->getColumn("DEC")->values<double>();
const std::vector<std::string>& name = cat->getColumn("NAME")->values<std::string>();

for(size_t i = 0; i < ra.size(); ++i)
    std::cout << name[i] << "  " << ra[i] << "  " << dec[i] << std::endl;
```

The reference returned by `values<T>()` is the storage of the table itself: a program that binds it to a non-const reference modifies the table. Rows are counted from 0 in memory. `column<T>(name)` returns a `ColumnView<T>`, which gives the same vector through `data()` together with arithmetic, statistics and sorting, and is described on the [Table selection](Table-selection#4-acting-on-a-column-columnview) page.

### 4.2 Row by row

`begin()` and `end()` return `RowIterator`s, which walk through the rows in order. `it.index()` is the row number, and `it.at<T>(name)` returns a reference to the cell of column `name` in that row, which a program reads or modifies. The iterator keeps a pointer into each column it has accessed, so that the access is faster than through `values<T>()[i]` in a loop that reads several columns.

```c++
for(RowIterator it = cat->begin(); it != cat->end(); ++it)
{
    const float flux  = it.at<float>("FLUX");
    const float error = it.at<float>("FLUX_ERR");
    if(error > 0.f)
        it.at<float>("SNR") = flux / error;
}
```

A range-based loop over the table gives the row numbers, `for(size_t row : *cat)`. `it.at<T>()` throws `std::bad_cast` if `T` is not the type of the cells, and `std::out_of_range` if the column is shorter than the table.

### 4.3 Sorting rows

`column<T>(name).sortAscending()` and `sortDescending()` sort the whole table on one scalar column: every column is reordered, so that each row stays together. The sort is stable, so that rows with equal values keep their order. `reorderRows(order)` applies any permutation, where `order[i]` is the index, before the reordering, of the row that goes to position `i`; it throws `std::logic_error` if `order` is not a permutation of the rows.

---

## 5. Building a table in memory

`FITStable()` creates an empty binary table without name, and `FITStable("NAME")` an empty binary table with `EXTNAME = NAME`; `setName()` changes the name later. ASCII tables can be read and modified, but a new table is always a binary table.

### 5.1 Column by column

A column is created as a `FITScolumn<T>`, with its name, its `dtype`, its unit and its position, filled with `push_back()`, and inserted into the table with `InsertColumn()`. The position given to the constructor is replaced by the next free position when the column is inserted. The table stores a copy of the column, so that changing the column afterwards does not change the table. If the table already has rows, the new column must have as many: `InsertColumn()` throws a `FITSexception` otherwise.

`FITScolumn<T>::push_back()` takes its argument as a `std::any`, which must hold exactly a `T`: `push_back(1)` on a `double` column, or `push_back("text")` on a string column, throws `std::bad_any_cast`. The literals are therefore written with their type, `1.0`, `1.0f`, `int16_t(1)` or `std::string("text")`.

The width of a string column grows to the longest string pushed into it, and the repeat count of a vector column to the longest vector, so that `TFORM` is always wide enough. A string column of fixed width is created with the constructor `FITScolumn<std::string>(name, tstring, 1, width, unit, position, true)`, whose width does not change.

```c++
#include <DSTfits/FITStable.h>

using namespace DSL;

FITStable sources("SOURCES");

const std::vector<int32_t>     ids   = {1, 2, 3};
const std::vector<double>      ras   = {150.1123, 150.1180, 150.1257};
const std::vector<double>      decs  = {2.2051, 2.2133, 2.1987};
const std::vector<float>       mags  = {18.42f, 19.07f, 17.88f};
const std::vector<std::string> names = {"S1", "S2", "S3"};

std::shared_ptr<FITScolumn<int32_t>>     id   = std::make_shared<FITScolumn<int32_t>>("ID", tint, "", 1);
std::shared_ptr<FITScolumn<double>>      ra   = std::make_shared<FITScolumn<double>>("RA", tdouble, "deg", 2);
std::shared_ptr<FITScolumn<double>>      dec  = std::make_shared<FITScolumn<double>>("DEC", tdouble, "deg", 3);
std::shared_ptr<FITScolumn<float>>       mag  = std::make_shared<FITScolumn<float>>("MAG", tfloat, "mag", 4);
std::shared_ptr<FITScolumn<std::string>> name = std::make_shared<FITScolumn<std::string>>("NAME", tstring, "", 5);

for(size_t i = 0; i < ids.size(); ++i)
{
    id->push_back(ids[i]);
    ra->push_back(ras[i]);
    dec->push_back(decs[i]);
    mag->push_back(mags[i]);
    name->push_back(names[i]);
}

sources.InsertColumn(id);
sources.InsertColumn(ra);
sources.InsertColumn(dec);
sources.InsertColumn(mag);
sources.InsertColumn(name);
```

A vector column is built in the same way, each cell being a vector. The column below holds the fluxes of each source in three bands and is written with `TFORM = 3E`.

```c++
std::shared_ptr<FITScolumn<FITSform::floatVector>> flux =
    std::make_shared<FITScolumn<FITSform::floatVector>>("FLUX", tfloat, "adu", 6);
flux->push_back(FITSform::floatVector{120.f, 245.f, 310.f});
flux->push_back(FITSform::floatVector{ 80.f, 102.f, 131.f});
flux->push_back(FITSform::floatVector{410.f, 655.f, 702.f});
sources.InsertColumn(flux);
```

`InsertColumn(name, dtype, unit)` adds a scalar column to a table that already has at least one column, with one cell per row set to zero, `false`, or the string `"NULL"`. A program then fills it with `updateAt()` or through a `ColumnView`.

### 5.2 Row by row

`push_back(name, value)` appends a row to the table: every column receives a default cell (zero, an empty string or an empty vector), the cell of column `name` is set to `value`, and the function returns the index of the new row. `updateAt(name, row, value)` then sets the other cells of the row. Both pass the value as a `std::any`, so that it must have exactly the type of the cells, as for `FITScolumn<T>::push_back()`; `updateAt()` throws a `FITSexception` if the row or the column does not exist.

```c++
const size_t row = sources.push_back("ID", int32_t(4));
sources.updateAt("RA",   row, 150.1302);
sources.updateAt("DEC",  row, 2.2210);
sources.updateAt("MAG",  row, 20.15f);
sources.updateAt("NAME", row, std::string("S4"));
sources.updateAt("FLUX", row, FITSform::floatVector{35.f, 41.f, 52.f});
```

---

## 6. Writing a table

A table is written in one of three ways.

`write(fileName, start, replace)` creates a new file holding an empty primary HDU followed by the table. The file must not exist, unless `replace` is `true`, in which case it is overwritten; the name is given without the CFITSIO `!` prefix, which the function adds itself when `replace` is `true`. `start` is the first row to write, counted from 1, and is 1 to write the whole table.

`FITSmanager::InsertTable(table)` appends the table to a file opened for writing, and `FITSmanager::UpdateTable(table)` replaces a table already in the file; the [FITSmanager](FITSmanager#inserting-and-updating-a-table) page describes them, in particular that an updated table moves to the end of the file.

`write(fptr, start)` writes to an open CFITSIO handle. If the file holds an HDU with the `EXTNAME` of the table, the rows from `start` to `nrows()` are written into it, which overwrites existing rows or appends new ones; otherwise a new table HDU is appended. `start` must lie between 1 and `nrows() + 1`, and a value of 0 or less is taken as 1.

What is written is the structure of the table and its values: `TTYPEn`, `TFORMn` and `TUNITn` for each column, `EXTNAME`, and the `TZEROn` that CFITSIO adds to store unsigned integers. **The other keywords of `HDU()` are not written.** A program that needs them adds them to the file after the table has been written, with `FITSmanager::AppendKeyToHeader()`. A column that holds no value cannot be written: `write()` throws a `FITSexception` when a column is empty, so that a table is written once it has at least one row.

```c++
sources.write("sources.fits", 1, true);              // primary HDU + SOURCES in HDU 2

FITSmanager fm("sources.fits", false);
fm.AppendKeyToHeader(2, "MAGZP", TDOUBLE, "25.31", "Photometric zero point");
fm.AppendKeyToHeader(2, "FILTER", TSTRING, "r", "Filter of the detection image");
fm.Write();
```

---

## 7. CSV files

`toCSV(out, delimiter)` writes the table as text, with a comma as the default delimiter. The first line holds the column names, each followed by its unit in brackets when it has one, and each following line holds one row. A vector cell is written `{a;b;c}`, a logical cell `T` or `F`, a complex cell `(re,im)`, and a real value with the six significant digits of a default stream, independently of the locale. A field containing the delimiter, a quote or a line break is quoted.

```
ID,RA [deg],DEC [deg],MAG [mag],NAME,FLUX [adu]
1,150.112,2.2051,18.42,S1,{120;245;310}
2,150.118,2.2133,19.07,S2,{80;102;131}
```

`FITStable::fromCSV(in, delimiter)` reads a table in the same layout. A column whose values are all numbers becomes a `double` column, and any other column a string column; a field `{...}` makes a vector column, as wide as its longest vector, and an empty field is NULL, read as NaN in a numeric column and as an empty string in a string column. Blank lines and lines starting with `#` are skipped. The types of the original table are therefore not preserved by a round trip through CSV: an integer column comes back as `double`, and a logical column as strings `"T"` and `"F"`. The table read is in memory only and is stored by `write()`.

```c++
#include <fstream>

std::ofstream csvOut("sources.csv");
sources.toCSV(csvOut);
csvOut.close();

std::ifstream csvIn("external_catalogue.csv");
FITStable external = FITStable::fromCSV(csvIn);
external.setName("EXTERNAL");
external.write("external_catalogue.fits", 1, true);
```

`fromCSV()` throws `std::invalid_argument` when the stream holds no line of names, when a row does not have as many fields as there are names, or when a field starting with `{` does not end with `}`.

---

## 8. API reference

The complete documentation is on the [`DSL::FITStable`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1FITStable.html), [`DSL::FITSform`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1FITSform.html), [`DSL::FITScolumn`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1FITScolumn.html) and [`DSL::RowIterator`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1RowIterator.html) pages of the API reference. The selection classes are listed on the [Table selection](Table-selection#7-api-reference) page.

---

*This page was written by AI (Claude Opus 5.5) from the code of DeepSkyFits.*

<!-- This page is generated from wiki/FITStable.md in the deepskyfits repository. Edit it there: changes made in the web interface are overwritten on the next push. -->
