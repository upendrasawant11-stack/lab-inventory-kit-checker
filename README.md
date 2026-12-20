# KitCheck: Smart Electronics Lab Inventory and Kit Availability System

A console program written in C that helps an electronics lab keep track of its components and check whether a project can be built from the parts in stock.

| Item | Details |
|---|---|
| Student | Upendra Sawant |
| Exam seat no. | S2612126 |
| Branch | SY Btech Entc |
| Guided by | Prof. Vaishali Gongane |

## Problem

Small electronics labs often track resistors, capacitors, ICs and sensors on paper or in scattered files. Shortages are found only when a student needs the part. KitCheck stores the stock, warns about low stock, and compares a project's parts list with the stock to show what is missing and what it costs to buy.

## Features

- Add, search, update, delete and sort component records.
- Input validation on every value, with clear error messages.
- Stock status for each component: OK, LOW or OUT.
- Low-stock report and total inventory value.
- **Project kit check:** load a parts list, see which parts are short, and get the cost of the missing parts.
- Data is saved to a text file when the program exits and loaded again at the next start.

## Requirements

- `gcc` and `make`
- Google Test (only for running the tests)

On Ubuntu or WSL:

```
sudo apt update
sudo apt install build-essential libgtest-dev
```

## Build, run and test

Run these from the main project folder (where the `Makefile` is).

| Command | What it does |
|---|---|
| `make all` | Builds the program. The code compiles with `-Wall -Wextra -Wpedantic` and no warnings. |
| `make run` | Builds and runs the program. |
| `make test` | Builds and runs all unit tests. |
| `make clean` | Removes the build files. |

## Using the program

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

Example of a kit check (menu choice 6, using the sample files in `data/`):

```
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

A second sample kit, `data/kit_ready.txt`, can be built with the sample stock.

## Data files

Both files are plain text. Fields are separated by `|`. Blank lines and lines that start with `#` are ignored. Invalid lines are skipped and counted.

`data/components.txt`

```
# id|name|type|quantity|minStock|unitPrice
R101|Resistor 10k|0|8|20|1.50
```

Type numbers: 0 RESISTOR, 1 CAPACITOR, 2 IC, 3 SENSOR, 4 MODULE, 5 OTHER.

`data/kit_list.txt`

```
# componentId|requiredQty
R101|10
```

## Input rules

| Input | Rule |
|---|---|
| Component ID | 3 to 10 letters or digits. Letter case is ignored, so `R101` and `r101` are the same ID. |
| Name | 1 to 29 characters, not blank, no `|` and no control characters. |
| Quantity and minimum stock | Whole number from 0 to 10000. |
| Unit price | From 0.01 to 100000.00. |
| Kit quantity | Whole number from 1 to 10000. |

## Project structure

```
src/        C source files
include/    header files
tests/      Google Test unit tests
data/       sample data files
docs/       proposal and detailed design
Makefile
```

| Module | Job |
|---|---|
| `main.c` | Loads data, runs the menu loop, saves data. |
| `ui.c` | The screen for each menu choice (asks for input, shows results). |
| `component.c` | Add, find, search, update, delete and sort records. |
| `validation.c` | Value checks, text-to-number parsing and safe keyboard input. |
| `stock_logic.c` | Stock status, total value and low-stock count. |
| `kit_checker.c` | Compares a kit list with stock and calculates the shortage cost. |
| `file_handler.c` | Saves and loads the inventory and kit files. |
| `report.c` | Prints records, tables and reports. |

## Design notes

These points refine the detailed design in `docs/detailed_design.md`:

- A `ui` module holds the menu screens, so `main.c` only controls the flow.
- `parseIntInRange` and `parseDoubleInRange` were added to `validation.c` so number parsing can be unit tested without a keyboard.
- `initInventory` was added to `component.c`.
- `loadInventory` and `loadKit` return `ERR_FORMAT` when some lines were skipped (the good lines are still loaded) and report the number of skipped lines.
- Parts in a kit that are not in the inventory are treated as fully missing. They have no known price, so they are not included in the cost, and the report says so.

## Testing

The unit tests cover every module except `main.c` and the keyboard screens in `ui.c`, which were tested by running the program with typed input. The tests include positive, negative and boundary cases, and file tests that use temporary files.

## Limitations

- The inventory holds up to 100 components, and a kit list up to 30 items.
- Console only, no graphical interface and no multi-user access.
- Prices are stored with two decimal places.
- Names cannot contain the `|` character.
