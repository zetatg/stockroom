# stockroom

A small inventory manager for a shop's stock, written in C++17 with no dependencies.
Use it from an interactive menu or as one-line commands. Items are stored in a plain CSV
file that opens in Excel.

```
$ stockroom add Green apples 20
Added 20 Green apples. In stock: 20.
$ stockroom reorder green apples 10
Will warn when Green apples drops to 10 or fewer.
$ stockroom take green apples 15
Took 15 Green apples. In stock: 5.
Warning: Green apples is low (5 left, reorder at 10).
$ stockroom take bananas 50
stockroom: only 12 bananas in stock
$ stockroom list
  Item               Qty   Reorder
  --------------------------------
  bananas             12         -
  Green apples         5        10  LOW
  2 items, 17 units in total
```

## Features

- Add, take, set and remove stock; names can contain spaces.
- Names match case-insensitively, so `apples` and `Apples` are the same item, displayed with the spelling you used first.
- Reorder levels, with a warning when stock drops to or below them, and a `low` report.
- Search by part of a name.
- Input is checked: no negative stock, no empty names, no taking more than you have. Errors say what's wrong.
- Data is saved as CSV (`name,quantity,reorder_at`) after every change. Saves go through a temp file, so a crash can't leave a half-written file. Names containing commas or quotes are escaped properly.
- Running `stockroom` with no command opens a numbered menu.

## Build

Needs CMake and any C++17 compiler (GCC, Clang or MSVC).

```
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release        # run the tests
```

The program ends up in `build/` (on Windows, in `build\Release\stockroom.exe`).

## Usage

```
stockroom [--file PATH] [command]

  add NAME QTY        add stock (creates the item if needed)
  take NAME QTY       remove stock
  set NAME QTY        set the quantity after a count
  reorder NAME LEVEL  warn when stock drops to LEVEL or below (0 turns it off)
  remove NAME         delete an item
  list                show everything
  low                 show items that need reordering
  find TEXT           search by name
  export              print the inventory as CSV
```

Data is kept in `inventory.csv` in the current folder. Use `--file PATH` or the
`STOCKROOM_FILE` environment variable to use another file.

## Layout

```
include/inventory.hpp   the Inventory class (library, no I/O except save/load)
src/inventory.cpp
src/main.cpp            command line and menu
tests/                  unit tests (self-contained, no test framework needed)
```

CI builds and tests on Linux, Windows and macOS.

## History

The first version, a class exercise from November 2025 (one file with a global map), is kept in `original/`. It's untouched, for comparison with the rebuild.

## License

MIT
