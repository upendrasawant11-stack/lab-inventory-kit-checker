# KitCheck: Smart Electronics Lab Inventory and Kit Availability System

A console program written in C that helps an electronics lab keep track of its components and check whether a project can be built from the parts in stock.

## Student information

| Item | Details |
|---|---|
| Student name | Upendra Sawant|
| Roll number | 18 |
| Division  | 1 |
|Exam seat no.| S2612126|
|Guided by | Prof. Vaishali Gongane |
| GitHub repository | https://github.com/upendrasawant11-stack/lab-inventory-kit-checker |

## Engineering domain

Laboratory management and inventory management (electronics laboratory).

## Problem statement

Electronics labs keep many small parts such as resistors, capacitors, ICs and sensors. Stock is often tracked on paper or in scattered files, which causes wrong counts, duplicate purchases and missing parts. Shortages are found only when a student needs the part, and nobody can quickly tell whether a project can be built from the current stock.

## Proposed solution

KitCheck stores the component records, validates every entry, shows the stock status of each part (OK, LOW or OUT), and compares a project's parts list (a "kit") with the stock. For a kit it shows which parts are short and the cost of buying the missing parts.

## Features

- Add, search, update, delete and sort component records.
- Validation of every input, with clear messages and no crashes.
- Stock status for each component: OK, LOW or OUT.
- Low-stock report and total inventory value.
- **Project kit check:** shortages and the cost of the missing parts.
- Data is saved to a text file at exit and loaded at the next start.

## Functional requirements summary

| ID | Requirement |
|---|---|
| FR-01 | Add a new component record. |
| FR-02 | Validate the ID, name, type, quantity, minimum stock and price. |
| FR-03 | Reject a duplicate component ID. |
| FR-04 | Search for a component by ID or by name. |
| FR-05 | Update the quantity or price of a component. |
| FR-06 | Delete a component record. |
| FR-07 | Determine the stock status (OK, LOW or OUT). |
| FR-08 | Sort components by quantity or price. |
| FR-09 | Calculate the total inventory value. |
| FR-10 | Check a project kit against stock and list the shortages. |
| FR-11 | Calculate the cost of the missing components. |
| FR-12 | Save records to a file and load them at start. |
| FR-13 | Generate a low-stock report. |

The full proposal is in `docs/project_proposal.md`.

## Software architecture

![Architecture diagram](docs/architecture.png)

The software has an interface layer (`main.c`, `ui.c`), application modules (`component.c`, `stock_logic.c`, `kit_checker.c`, `report.c`), a validation module, in-memory data structures and a file-storage module. Details are in `docs/detailed_design.md`.

## Module descriptions

| Module | Files | Job |
|---|---|---|
| Main | `src/main.c` | Loads data, runs the menu loop, saves data. |
| UI | `src/ui.c`, `include/ui.h` | The screen for each menu choice (asks for input, shows results). |
| Component | `src/component.c`, `include/component.h` | Add, find, search, update, delete and sort records. |
| Validation | `src/validation.c`, `include/validation.h` | Value checks, text-to-number parsing and safe keyboard input. |
| Stock logic | `src/stock_logic.c`, `include/stock_logic.h` | Stock status, total value and low-stock count. |
| Kit checker | `src/kit_checker.c`, `include/kit_checker.h` | Compares a kit list with stock and calculates the shortage cost. |
| File handler | `src/file_handler.c`, `include/file_handler.h` | Saves and loads the inventory and kit files. |
| Report | `src/report.c`, `include/report.h` | Prints records, tables and reports. |
| Common | `include/common.h` | Shared constants, enumerations and structures. |

## Folder structure

```
lab-inventory-kit-checker/
├── src/        C source files
├── include/    header files
├── tests/      Google Test unit tests
├── data/       sample data files
├── docs/       project proposal, detailed design, architecture diagram,
│               reflection and demo script
├── Makefile
├── README.md
├── LICENSE
└── .gitignore
```

## C concepts used

| Concept | Where and why |
|---|---|
| Functions | Every task is a small function with one job, so it can be tested alone. |
| Structures | `Component`, `KitItem`, `KitLine`, `Inventory` and `Kit` group related data. |
| Enumerations | `ComponentType`, `StockStatus`, `StatusCode` and `MenuChoice` give names to values. |
| Arrays | Fixed-size arrays store the records and kit items. |
| Strings | IDs and names are character arrays, checked and copied safely. |
| Pointers | Records are passed to functions by pointer. Results are returned through output parameters. A function pointer lets one sort routine work for quantity and price. |
| Constants | Named constants replace unexplained numbers (limits, sizes, file names). |
| File handling | `fopen`, `fgets`, `fprintf` and `fclose`, with every call checked. |
| Status codes | Every operation that can fail returns a `StatusCode`. |

## Coding standards followed

- Meaningful names. Functions describe an action (`addComponent`, `findIndexById`). Constants use uppercase.
- Four-space indentation, no tabs in the C code (the Makefile needs tabs), and one statement per line.
- Header guards in every header, and `extern "C"` so the C++ tests can use them.
- No global variables, no unsafe input functions (`fgets` is used), and no machine-specific absolute paths.
- Pointer arguments are checked, and return values are checked by the callers.
- Comments explain purpose, parameters, return values and non-obvious logic.
- The code compiles with `-Wall -Wextra -Wpedantic` and no warnings.

## Prerequisites

- `gcc`, `g++` and `make`
- Google Test

On Ubuntu or WSL:

```
sudo apt update
sudo apt install build-essential libgtest-dev git
```

## Build instructions

Run all commands from the main project folder (where the `Makefile` is).

```
make all
```

This compiles each source file separately into `build/` and creates the program `kitcheck`. The build shows no warnings.

## Run instructions

```
make run
```

The program must be run from the project folder, because the data files are found by relative paths (`data/components.txt`). Choose `0` in the menu to save and exit.

## Test instructions

```
make test
```

This builds and runs all the Google Test tests. The last lines should be:

```
[  PASSED  ] 117 tests.
```

To remove all generated files, run `make clean`.

## Sample input and output

The menu:

```
===== KitCheck: Lab Inventory =====
1. Add component
2. Search component
3. Update stock
4. Delete component
5. Sort components
6. Check project kit
7. Low-stock report
8. Total inventory value
0. Save and exit
```

**Project kit check** (choice 6, using `data/kit_list.txt`, a temperature monitor project):

```
Enter choice: 6

--- Check Project Kit ---
Enter kit file name (press Enter for data/kit_list.txt):

--- Project Kit Check ---
ID         Component                      Need  Have  Status
-------------------------------------------------------------------
R101       Resistor 10k                     10     8  SHORT by 2
C201       Capacitor 100uF                   4    40  OK
S401       DHT11 Sensor                      2     3  OK
M501       Arduino Uno                       1     0  SHORT by 1
O601       Red LED 5mm                       5   200  OK

Kit cannot be built with the current stock.
Cost to buy missing parts: Rs 553.00
```

The second sample kit, `data/kit_ready.txt`, can be built with the sample stock.

**Adding a component with invalid input** (choice 1):

```
Enter choice: 1

--- Add Component ---
Enter component ID (3-10 letters or digits): R1
ID must be 3 to 10 letters or digits.
Enter component ID (3-10 letters or digits): T700
Enter component name: Test Part
Component types:
  0 = RESISTOR
  1 = CAPACITOR
  2 = IC
  3 = SENSOR
  4 = MODULE
  5 = OTHER
Enter type number: 1
Enter quantity: abc
Invalid input. Enter a whole number from 0 to 10000.
Enter quantity: 5
Enter minimum stock level: -3
Invalid input. Enter a whole number from 0 to 10000.
Enter minimum stock level: 10
Enter unit price (Rs): 0
Invalid input. Enter a number from 0.01 to 100000.00.
Enter unit price (Rs): 2.5
Component T700 added successfully.
```

**Low-stock report** (choice 7):

```
--- Low-Stock Report ---
ID         Name                          Type         Qty   Min Price (Rs)  Status
-----------------------------------------------------------------------------------
R101       Resistor 10k                  RESISTOR       8    20       1.50  LOW
S401       DHT11 Sensor                  SENSOR         3     5     120.00  LOW
M501       Arduino Uno                   MODULE         0     2     550.00  OUT
3 component(s) need restocking.
```

## Data files

Plain text, fields separated by `|`. Blank lines and lines starting with `#` are ignored.

`data/components.txt`: `id|name|type|quantity|minStock|unitPrice`

```
R101|Resistor 10k|0|8|20|1.50
```

Type numbers: 0 RESISTOR, 1 CAPACITOR, 2 IC, 3 SENSOR, 4 MODULE, 5 OTHER.

`data/kit_list.txt`: `componentId|requiredQty`

```
R101|10
```

## Unit-testing summary

Google Test is used. There are 117 tests with positive, negative and boundary cases. Each test builds its own data, and file tests use temporary files that are removed afterwards.

| Test file | Tests | Covers |
|---|---|---|
| `tests/test_validation.cpp` | 26 | value checks and number parsing |
| `tests/test_component.cpp` | 29 | add, find, search, update, delete, sort |
| `tests/test_stock_logic.cpp` | 18 | stock status, total value, low-stock count |
| `tests/test_kit_checker.cpp` | 13 | kit availability, shortages, cost |
| `tests/test_file_handler.cpp` | 16 | save, load, bad lines, missing files |
| `tests/test_report.cpp` | 15 | report text and printed output |

The menu screens in `ui.c` and `main.c` are about keyboard input and output, so they were checked by running the program with typed input.

## Error-handling summary

- Every function that can fail returns a `StatusCode` (`SUCCESS`, `ERR_NULL`, `ERR_INVALID`, `ERR_DUPLICATE`, `ERR_NOT_FOUND`, `ERR_FULL`, `ERR_FILE`, `ERR_FORMAT`), and the callers check it.
- Invalid keyboard input is rejected with a message and the user is asked again.
- Bad lines in a data file are skipped and counted, and the user is told how many.
- A missing inventory file is not an error: the program starts empty.
- If the input ends suddenly (Ctrl+D), the program saves and exits instead of looping.
- A failed save at exit is reported.

## Known limitations

- The inventory holds up to 100 components, and a kit list up to 30 items.
- Console only: no graphical interface, no network and no multiple users.
- Prices are stored with two decimal places.
- Names cannot contain the `|` character.
- A part in a kit that is not in the inventory has no price, so it is not included in the cost (the report says so).

## Future enhancements

- Store records in dynamic memory so the inventory size is not fixed.
- Add a purchase-order file for the missing parts.
- Add supplier details and automatic reorder levels.
- Add edit-in-place for the name and type of a component.
- Add a graphical or web interface.

## Documents

- `docs/project_proposal.md`: project proposal (Phase 1)
- `docs/detailed_design.md`: detailed software design (Phase 2)
- `docs/architecture.png`: architecture diagram
- `docs/reflection.md`: reflection
- `docs/demo_script.md`: demonstration steps

## License

MIT License. See the `LICENSE` file.
