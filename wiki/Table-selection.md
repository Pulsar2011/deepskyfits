# Table selection: filtering rows by column values

A catalogue is rarely used whole: a program keeps the sources brighter than a limit, flags the rows of one detector, or computes a statistic on the stars of one class. `FITStable` provides four ways of selecting the rows of a table from the values of its columns, which all produce the same object, a `RowSet`, and two ways of acting on the selected rows, through a `ColumnView` or a `ColumnHandle`. This page describes them on a small table whose results can be checked by eye. The reading, building and writing of tables are described on the [FITStable](FITStable) page.

---

## 1. The sample table

Every example on this page starts from the table below, of twelve rows and three columns, built in memory as described on the [FITStable](FITStable#5-building-a-table-in-memory) page.

```c++
#include <DSTfits/FITStable.h>
#include <functional>
#include <iostream>

using namespace DSL;

FITStable tbl("SAMPLE");

const std::vector<int32_t>     ints    = {-5, -1, 0, 4, 9, 12, 3, 3, 28, -5, -20, 10};
const std::vector<double>      doubles = {-1.5, -0.25, 0.25, 0.75, 4.5, -2.3, 3.14, 2.71, 0.0, 1.1, -3.3, 42.0};
const std::vector<std::string> strings = {"alpha", "beta", "gamma", "delta", "epsilon", "zeta",
                                          "eta", "theta", "iota", "kappa", "lambda", "mu"};

std::shared_ptr<FITScolumn<int32_t>>     colInt    = std::make_shared<FITScolumn<int32_t>>("COL_INT", tint, "", 1);
std::shared_ptr<FITScolumn<double>>      colDouble = std::make_shared<FITScolumn<double>>("COL_DOUBLE", tdouble, "", 2);
std::shared_ptr<FITScolumn<std::string>> colStr    = std::make_shared<FITScolumn<std::string>>("COL_STR", tstring, "", 3);

for(size_t i = 0; i < ints.size(); ++i)
{
    colInt->push_back(ints[i]);
    colDouble->push_back(doubles[i]);
    colStr->push_back(strings[i]);
}

tbl.InsertColumn(colInt);
tbl.InsertColumn(colDouble);
tbl.InsertColumn(colStr);
```

| Row | `COL_INT` | `COL_DOUBLE` | `COL_STR` |
|---:|---:|---:|---|
| 0 | −5 | −1.5 | alpha |
| 1 | −1 | −0.25 | beta |
| 2 | 0 | 0.25 | gamma |
| 3 | 4 | 0.75 | delta |
| 4 | 9 | 4.5 | epsilon |
| 5 | 12 | −2.3 | zeta |
| 6 | 3 | 3.14 | eta |
| 7 | 3 | 2.71 | theta |
| 8 | 28 | 0.0 | iota |
| 9 | −5 | 1.1 | kappa |
| 10 | −20 | −3.3 | lambda |
| 11 | 10 | 42.0 | mu |

---

## 2. Row sets

A `RowSet` is the list of the selected rows, as indices counted from 0, sorted in increasing order and without duplicates. It holds no values and no reference to the table: it is a list of positions, which stays valid as long as the rows of the table are not reordered. `size()` and `empty()` return its size, `indices()` the `std::vector<size_t>` of the rows, and `forEach(fn)` calls `fn(row)` for each row in order.

Two row sets combine as sets: `a && b` is their intersection, `a || b` their union, and `a.subtracted(b)` the rows of `a` that are not in `b`; `intersected()` and `united()` are the named forms of the two operators. Since a row set is only a list of indices, two row sets built on different columns of the same table combine directly, which is how conditions on several columns are expressed.

```c++
const RowSet rows = tbl.where("COL_INT > 10");                               // {5, 8}

std::function<void(size_t)> printRow = [&tbl](size_t row)
{
    std::cout << row << "  " << tbl.getColumn("COL_STR")->values<std::string>()[row] << std::endl;
};
rows.forEach(printRow);                                                      // 5  zeta, then 8  iota
```

---

## 3. Selecting rows

### 3.1 With a builder: select

`select<T>(name)` starts a selection on the column `name`, whose cells are of type `T`, and returns a `RowSetBuilder<T>` holding every row. Each condition then removes the rows that do not satisfy it, so that conditions chained on one builder are combined with a logical *and*. The builder converts implicitly to a `RowSet`, and `build()` does the same explicitly.

| Condition | Keeps the rows where |
|---|---|
| `eq(v)`, `ne(v)` | the value equals, or differs from, `v` |
| `lt(v)`, `le(v)` | the value is less than, or at most, `v` |
| `gt(v)`, `ge(v)` | the value is greater than, or at least, `v` |
| `between(lo, hi)` | `lo ≤ value ≤ hi`, both limits included |
| `custom(pred)` | `pred(value)` or `pred(value, row)` returns `true` |

```c++
RowSet positive = tbl.select<int32_t>("COL_INT").gt(0);              // {3, 4, 5, 6, 7, 8, 11}
RowSet small    = tbl.select<int32_t>("COL_INT").gt(0).lt(10);       // {3, 4, 6, 7}
RowSet aboveLow = tbl.select<double>("COL_DOUBLE").ge(-0.5);         // {1, 2, 3, 4, 6, 7, 8, 9, 11}
RowSet belowOne = tbl.select<double>("COL_DOUBLE").le(1.0);          // {0, 1, 2, 3, 5, 8, 10}
RowSet window   = tbl.select<double>("COL_DOUBLE").between(-0.5, 1.0); // {1, 2, 3, 8}
RowSet greek    = tbl.select<std::string>("COL_STR").eq("eta");      // {6}
```

A condition that the comparisons cannot express is given as a function of the value, or of the value and the row number. The first predicate below keeps the multiples of 3, the second the positive values in the first half of the table.

```c++
std::function<bool(const int32_t&)> multipleOf3 = [](const int32_t& v) { return v % 3 == 0; };
RowSet thirds = tbl.select<int32_t>("COL_INT").custom(multipleOf3);   // {2, 4, 5, 6, 7}

std::function<bool(const int32_t&, size_t)> earlyPositive = [](const int32_t& v, size_t row) { return v > 0 && row < 6; };
RowSet early = tbl.select<int32_t>("COL_INT").custom(earlyPositive);  // {3, 4, 5}
```

### 3.2 With comparison operators: filter

`filter<T>(name)` returns a `ColumnFilterExpr<T>`, which turns a comparison into a row set with the usual operators `==`, `!=`, `<`, `<=`, `>` and `>=`, and provides `between(lo, hi)`. Each comparison produces a `RowSet`, so that the operators `&&` and `||` of row sets read as a logical expression.

```c++
RowSet inside = tbl.filter<double>("COL_DOUBLE") > 0.25 && tbl.filter<double>("COL_DOUBLE") < 3.14;  // {3, 7, 9}
RowSet closed = tbl.filter<double>("COL_DOUBLE").between(0.25, 3.14);                                 // {2, 3, 6, 7, 9}
```

The two limits are excluded in the first line and included in the second, which is why rows 2 (0.25) and 6 (3.14) appear only in `closed`.

### 3.3 Combining selections

Conditions on several columns are combined through their row sets. The first line keeps the rows where `COL_INT` is positive *and* `COL_DOUBLE` below 1; the second the rows where `COL_INT` is negative *or* `COL_DOUBLE` above 4; the third removes the rows where `COL_INT` equals 3 from the positive rows.

```c++
RowSet both   = tbl.select<int32_t>("COL_INT").gt(0) && tbl.select<double>("COL_DOUBLE").lt(1.0);     // {3, 5, 8}
RowSet either = tbl.filter<int32_t>("COL_INT") < 0   || tbl.filter<double>("COL_DOUBLE") > 4.0;       // {0, 1, 4, 9, 10, 11}
RowSet others = positive.subtracted(tbl.filter<int32_t>("COL_INT") == 3);                             // {3, 4, 5, 8, 11}
```

### 3.4 From a text expression: where

`where(expression)` selects rows from a condition written as text, which a program receives at run time, for instance from a command-line option or a configuration file. The column types are found in the table, so that the program does not need to know them.

A condition reads `COLUMN operator value`, with or without spaces around the operator. Conditions combine with `&&` and `||`, where `&&` binds tighter, and parentheses group them. A value is read as the type of its column and must fit it entirely: `1.5` compared with an integer column is an error, not 1. Hexadecimal values are accepted on every numeric column, such as `0xFF` or `-0x10`, and `0x1.8p1` on real columns. Quotes, `'` or `"`, keep a value containing spaces or operators in one piece and allow an empty value.

| Operator | Columns | Meaning |
|---|---|---|
| `==` or `=`, `!=` | all scalar columns | equality, inequality |
| `<`, `<=`, `>`, `>=` | numeric and string columns | order; strings in lexicographic order |
| `=~`, `!~` | string columns | match, or no match, of a shell-style pattern: `*` stands for any run of characters, `?` for exactly one |
| `==`, `!=` with `T`, `F`, `true`, `false`, `1`, `0` | logical columns | the only comparisons on logical columns |

```c++
RowSet r1 = tbl.where("COL_INT == 28 || COL_INT == 3 && COL_DOUBLE > 3");    // {6, 8}
RowSet r2 = tbl.where("(COL_INT == 28 || COL_INT == 3) && COL_DOUBLE > 3");  // {6}
RowSet r3 = tbl.where("COL_STR =~ *eta");                                    // {1, 5, 6, 7}: beta, zeta, eta, theta
RowSet r4 = tbl.where("COL_STR=~?eta");                                      // {1, 5}: beta, zeta
RowSet r5 = tbl.where("COL_STR !~ *a");                                      // {4, 11}: epsilon, mu
RowSet r6 = tbl.where("COL_INT==-5");                                        // {0, 9}
RowSet r7 = tbl.where("COL_DOUBLE >= 4.2e1");                                // {11}
```

The first two lines differ only by the parentheses. Without them, `&&` is evaluated first, and the expression reads "`COL_INT` equals 28, or (`COL_INT` equals 3 and `COL_DOUBLE` is above 3)", which keeps row 8 and row 6; with them, row 8 is removed by the condition on `COL_DOUBLE`. Without `=~` or `!~`, the characters `*` and `?` are compared literally.

An empty expression selects every row. `where()` throws `std::invalid_argument` on a syntax error, an expression made only of blanks, an unknown column, a value that does not fit its column, or a vector or complex column.

### 3.5 On a computed column: computeColumn

`computeColumn("NAME = expression")` adds to the table a column computed from the others, which can then be used in a selection. The expression uses the operators `+`, `-`, `*`, `/` and `^` (power, binding tightest and grouping to the right), parentheses, numbers written with a decimal point, and the functions `sqrt`, `exp`, `log`, `log10`, `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `abs` and `pow(x, y)`. Integer and real columns are read as `double`, and the result is a `double` column without unit, or a vector of `double` when the expression involves a vector column, computed element by element. A complex column is accepted inside `real()`, `img()` (or `imag()`), `abs()` and `arg()`.

```c++
tbl.computeColumn("SCORE = COL_INT * 2 + COL_DOUBLE");
RowSet high = tbl.where("SCORE > 20");                                       // {4, 5, 8, 11}
```

`SCORE` takes the values 22.5, 21.7, 56 and 62 in rows 4, 5, 8 and 11, and less than 10 elsewhere. The new column exists in memory only, but it is a column like the others: a later `write()` stores it in the file. `computeColumn()` throws `std::invalid_argument`, and leaves the table unchanged, on a syntax error, an unknown column or function, a string or logical column, vectors of different lengths, or a name that the table already has.

---

## 4. Acting on a column: ColumnView

`column<T>(name)` returns a `ColumnView<T>`, a typed view of one scalar column that modifies the values in place and computes statistics. `on(rows)` restricts the view to a row set, and `clearSelection()` extends it again to the whole column; every operation acts on the selected rows only, or on the whole column when no row set is given.

### 4.1 Arithmetic on selected rows

`add(v)`, `sub(v)`, `mul(v)`, `div(v)` and `set(v)` change the selected cells, and `apply(fn)` calls `fn(cell, row)` on each of them, with a reference to the cell. The functions return the view, so that they can be chained. Indexing a view with a row set gives a `ColumnSelection`, which provides the same operations and the operators `+=`, `-=`, `*=` and `/=`.

```c++
RowSet negative = tbl.filter<int32_t>("COL_INT") < 0;                        // {0, 1, 9, 10}
tbl.column<int32_t>("COL_INT").on(negative).mul(-1);                         // COL_INT becomes |COL_INT|

tbl.column<double>("COL_DOUBLE")[tbl.where("COL_STR =~ *eta")] *= 2.0;       // rows 1, 5, 6, 7 doubled

std::function<void(double&, size_t)> clip = [](double& v, size_t) { if(v > 10.0) v = 10.0; };
tbl.column<double>("COL_DOUBLE").apply(clip);                                // every value above 10 set to 10
```

The operations follow the arithmetic of `T`: `div()` on an integer column is an integer division.

### 4.2 Statistics

The statistical functions of a view are computed on the selected rows, or on the whole column.

| Function | Returns |
|---|---|
| `sum()`, `sumsquare()` | $\sum x_i$ and $\sum x_i^2$, in the type `T` |
| `mean()` | $\bar{x} = \frac{1}{n}\sum x_i$ |
| `min()`, `max()` | the smallest and the largest value |
| `variance()` | $\frac{1}{n}\sum x_i^2 - \bar{x}^2$, the variance of the population |
| `rmse()` | the square root of `variance()`, the standard deviation of the population |
| `rms()` | $\sqrt{\frac{1}{n}\sum x_i^2}$, the quadratic mean, not centred on $\bar{x}$ |
| `skewness()` | $\frac{1}{n}\sum (x_i-\bar{x})^3 / \sigma^3$ |

```c++
RowSet closed = tbl.filter<double>("COL_DOUBLE").between(0.25, 3.14);       // {2, 3, 6, 7, 9}
ColumnView<double> view = tbl.column<double>("COL_DOUBLE").on(closed);
std::cout << view.mean() << " " << view.min() << " " << view.max() << std::endl;   // 1.59 0.25 3.14
```

The sums are accumulated in the type `T` of the column, so that they overflow for narrow integer types: the sum of a `uint8_t` column wraps around at 256. A program that needs the statistics of such a column computes them on a `double` copy, or adds a computed column with `computeColumn()`. `mean()`, `variance()`, `rms()`, `rmse()` and `skewness()` throw `std::logic_error` on an empty selection, as does `skewness()` when the variance is zero; `min()` and `max()` must not be called on an empty selection.

`data()` returns the values: the vector of the column itself when no row set is given, and a copy of the selected values otherwise.

### 4.3 Sorting

`sortAscending()` and `sortDescending()` sort the whole table on the column of the view: every column is reordered, so that each row stays together, and rows with equal values keep their order. The selection of the view is cleared.

```c++
tbl.column<int32_t>("COL_INT").sortAscending();
// rows 0 to 11 now hold the original rows 10, 0, 9, 1, 2, 6, 7, 3, 4, 11, 5, 8:
// COL_INT = -20, -5, -5, -1, 0, 3, 3, 4, 9, 10, 12, 28; the original rows 0 and 9, both -5, keep their order
```

**A row set built before the sort refers to the old positions of the rows**, and selects other rows afterwards. A program builds its row sets again after a sort.

---

## 5. Conditions on one column, changes on another: ColumnHandle

`tbl["NAME"]` returns a `ColumnHandle` on the column `NAME`, which does not need its type at compile time. `colType()` and `colNelem()` return the type and the repeat count of the column, so that a generic function can dispatch on them, and `all<T>()` and `on<T>(rows)` return a `ColumnView<T>` on the whole column or on a row set.

`where<F>(other)` starts a selection on another column, of type `F`, with the conditions of a builder (`eq`, `ne`, `lt`, `le`, `gt`, `ge`, `between`, `custom`), and applies to the column of the handle the operations `add<T>`, `sub<T>`, `mul<T>`, `div<T>`, `set<T>` and `apply<T>`. The line below sets `COL_DOUBLE` to 99 in every row where `COL_INT` is at least 3.

```c++
tbl["COL_DOUBLE"].where<int32_t>("COL_INT").ge(3).set<double>(99.0);         // rows {3, 4, 5, 6, 7, 8, 11}
```

Conditions and operations can alternate, each operation acting on the rows selected by the conditions written before it. `toRowSet()` returns the rows selected so far. The chain returned by `where()` refers to the handle that created it: it is used within the statement that creates the handle, as above, or the handle is first stored in a `ColumnHandle` variable.

---

## 6. Rules common to all selections

The type given to `select<T>`, `filter<T>`, `column<T>` and the functions of a `ColumnHandle` must be exactly the type of the cells of the column, as listed on the [FITStable](FITStable#2-column-types) page: selecting a `J` column as `int64_t`, or an `E` column as `double`, throws `std::bad_cast`. A column that does not exist throws `std::out_of_range`.

Builders and views work on scalar columns only, those whose repeat count is 1: they throw `std::logic_error` on a vector column, and do not compile when `T` is a `std::vector`. `where()` refuses vector and complex columns as well, whereas `computeColumn()` accepts them.

A comparison with a NaN is false, so that a row holding NaN is never kept by `eq`, `lt`, `le`, `gt`, `ge` or `between`, and always by `ne`.

A `ColumnView` locks its column for each operation, in shared mode to read and in exclusive mode to modify. A `RowSetBuilder` reads the column without lock, so that a table is not modified by one thread while another selects its rows.

---

## 7. API reference

The selection classes are documented on the [`DSL::RowSet`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1RowSet.html), [`DSL::RowSetBuilder`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1RowSetBuilder.html), [`DSL::ColumnFilterExpr`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1ColumnFilterExpr.html), [`DSL::ColumnView`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1ColumnView.html), [`DSL::ColumnSelection`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1ColumnSelection.html), [`DSL::ColumnHandle`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1ColumnHandle.html) and [`DSL::ColumnHandle::WhereChain`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1ColumnHandle_1_1WhereChain.html) pages of the API reference, and `where()` and `computeColumn()` on the [`DSL::FITStable`](https://deepskyfits-4be303.pages.in2p3.fr/classDSL_1_1FITStable.html) page.

---

*This page was written by AI (Claude Opus 5.5) from the code of DeepSkyFits.*

<!-- This page is generated from wiki/Table-selection.md in the deepskyfits repository. Edit it there: changes made in the web interface are overwritten on the next push. -->
