# Detailed Design

**Project:** Smart Electronics Lab Inventory and Kit Availability System (KitCheck)
**Student:** Upendra

## 1. Design Overview

- Language: C (C11), console application, text menu.
- Storage: static arrays (no dynamic memory), so there are no memory leaks.
- Persistence: two text files with `|` as the field separator.
- Every function that can fail returns a `StatusCode`. The caller always checks it.
- Rule for modules: `main.c` only controls the flow. All work is done in modules.

## 2. Folder Structure

```
lab-inventory-kit-checker/
├── src/        main.c, component.c, validation.c, stock_logic.c,
│               kit_checker.c, file_handler.c, report.c
├── include/    common.h, component.h, validation.h, stock_logic.h,
│               kit_checker.h, file_handler.h, report.h
├── tests/      test_validation.cpp, test_stock_logic.cpp,
│               test_kit_checker.cpp, test_component.cpp
├── data/       components.txt, kit_list.txt
├── docs/       project_proposal.md, detailed_design.md, architecture diagram
├── Makefile
├── README.md
└── .gitignore
```

## 3. Constants (`common.h`)

| Constant | Value | Meaning |
|---|---|---|
| `MAX_COMPONENTS` | 100 | Maximum records in inventory |
| `MAX_KIT_ITEMS` | 30 | Maximum lines in one kit list |
| `ID_LEN` | 11 | ID buffer size (10 characters + null) |
| `NAME_LEN` | 30 | Name buffer size (29 characters + null) |
| `MIN_ID_CHARS` | 3 | Minimum ID length |
| `MAX_QUANTITY` | 10000 | Highest allowed quantity |
| `MIN_PRICE` | 0.01 | Lowest allowed unit price |
| `MAX_PRICE` | 100000.00 | Highest allowed unit price |
| `INPUT_BUFFER_LEN` | 100 | Size of the line-input buffer |
| `INVENTORY_FILE` | `"data/components.txt"` | Default inventory file |

## 4. Data Dictionary

### 4.1 Enumerations

| Enum | Values | Purpose |
|---|---|---|
| `ComponentType` | `TYPE_RESISTOR`, `TYPE_CAPACITOR`, `TYPE_IC`, `TYPE_SENSOR`, `TYPE_MODULE`, `TYPE_OTHER`, `TYPE_COUNT` | Category of component |
| `StockStatus` | `STOCK_OK`, `STOCK_LOW`, `STOCK_OUT` | Result of the stock decision |
| `StatusCode` | `SUCCESS`, `ERR_NULL`, `ERR_INVALID`, `ERR_DUPLICATE`, `ERR_NOT_FOUND`, `ERR_FULL`, `ERR_FILE`, `ERR_FORMAT` | Result of every operation |

### 4.2 Structures

**`Component`**

| Field | Type | Rule |
|---|---|---|
| `id` | `char[ID_LEN]` | Unique, 3 to 10 letters or digits |
| `name` | `char[NAME_LEN]` | 1 to 29 characters, not blank |
| `type` | `ComponentType` | Must be less than `TYPE_COUNT` |
| `quantity` | `int` | 0 to `MAX_QUANTITY` |
| `minStock` | `int` | 0 to `MAX_QUANTITY` |
| `unitPrice` | `double` | `MIN_PRICE` to `MAX_PRICE` |

**`KitItem`** (one line of a project's parts list)

| Field | Type | Rule |
|---|---|---|
| `componentId` | `char[ID_LEN]` | Refers to `Component.id` |
| `requiredQty` | `int` | 1 to `MAX_QUANTITY` |

**`KitLine`** (one line of the kit check result)

| Field | Type | Meaning |
|---|---|---|
| `componentId` | `char[ID_LEN]` | Component being checked |
| `name` | `char[NAME_LEN]` | Name, or "NOT IN INVENTORY" if the ID is missing |
| `required` | `int` | Quantity the project needs |
| `available` | `int` | Quantity in stock |
| `shortage` | `int` | `required - available` if positive, else 0 |
| `lineCost` | `double` | `shortage * unitPrice` |
| `found` | `int` | 1 if the ID exists in inventory, else 0 |

**`Inventory`**: `Component items[MAX_COMPONENTS]` and `int count`.
**`Kit`**: `KitItem items[MAX_KIT_ITEMS]` and `int count`.

### 4.3 Relationship between records

- `KitItem.componentId` points to `Component.id`.
- A kit line whose ID is not in the inventory is marked `found = 0`. It is shown as "NOT IN INVENTORY", counted as a shortage of the full quantity, and its cost is left out of the total because the price is unknown.

## 5. Module Design

| Module | Responsibility | Depends on |
|---|---|---|
| `main.c` | Load data, show menu, read choice, call modules, save data, exit | All modules |
| `component.c` | Add, search, update, delete, sort records | `validation`, `common` |
| `validation.c` | Validate values and read validated input | `common` |
| `stock_logic.c` | Stock status, total value, low-stock count | `common` |
| `kit_checker.c` | Compare kit with stock, shortages, cost | `common` |
| `file_handler.c` | Save and load both data files | `validation`, `common` |
| `report.c` | Print tables and reports | `stock_logic`, `common` |

Each module has a header file with include guards and `extern "C"` for gTest.

## 6. Function Specifications

### 6.1 `validation.c`

| Function | Input | Output | Errors / Notes |
|---|---|---|---|
| `int isValidId(const char *id)` | ID string | 1 valid, 0 invalid | NULL returns 0. Length 3 to 10, letters and digits only |
| `int isValidName(const char *name)` | Name string | 1 or 0 | NULL, empty or blank returns 0. Max 29 characters |
| `int isValidQuantity(int q)` | Quantity | 1 or 0 | Valid range 0 to `MAX_QUANTITY` |
| `int isValidPrice(double p)` | Price | 1 or 0 | Valid range `MIN_PRICE` to `MAX_PRICE` |
| `int isValidType(int t)` | Type number | 1 or 0 | Valid range 0 to `TYPE_COUNT - 1` |
| `StatusCode readText(const char *prompt, char *out, int size)` | Prompt, buffer, size | `SUCCESS` or error | Uses `fgets`, removes the newline. `ERR_NULL`, `ERR_INVALID` |
| `StatusCode readIntInRange(const char *prompt, int min, int max, int *out)` | Prompt, limits | `SUCCESS` or error | Rejects letters and out-of-range values, asks again |
| `StatusCode readDoubleInRange(const char *prompt, double min, double max, double *out)` | Prompt, limits | `SUCCESS` or error | Same as above for decimals |

### 6.2 `component.c`

| Function | Purpose | Output / Errors |
|---|---|---|
| `StatusCode addComponent(Inventory *inv, const Component *c)` | Add a new record (FR-01, FR-03) | `ERR_NULL`, `ERR_INVALID`, `ERR_DUPLICATE`, `ERR_FULL` |
| `int findIndexById(const Inventory *inv, const char *id)` | Find a record by ID (FR-04) | Index, or -1 if not found |
| `StatusCode searchByName(const Inventory *inv, const char *keyword, int *matches, int *matchCount)` | Case-insensitive partial name search (FR-04) | Fills match indices. `ERR_NOT_FOUND` if none |
| `StatusCode updateQuantity(Inventory *inv, const char *id, int newQty)` | Change stock (FR-05) | `ERR_NOT_FOUND`, `ERR_INVALID` |
| `StatusCode updatePrice(Inventory *inv, const char *id, double newPrice)` | Change price (FR-05) | `ERR_NOT_FOUND`, `ERR_INVALID` |
| `StatusCode deleteComponent(Inventory *inv, const char *id)` | Delete a record and shift the rest up (FR-06) | `ERR_NOT_FOUND` |
| `StatusCode sortByQuantity(Inventory *inv, int ascending)` | Insertion sort by quantity (FR-08) | `ERR_NULL` |
| `StatusCode sortByPrice(Inventory *inv, int ascending)` | Insertion sort by price (FR-08) | `ERR_NULL` |

### 6.3 `stock_logic.c`

| Function | Purpose | Rule |
|---|---|---|
| `StockStatus getStockStatus(const Component *c)` | Decide stock status (FR-07) | `quantity == 0` gives `STOCK_OUT`. `quantity <= minStock` gives `STOCK_LOW`. Otherwise `STOCK_OK` |
| `double totalInventoryValue(const Inventory *inv)` | Sum of `quantity * unitPrice` (FR-09) | Returns 0.0 for NULL or empty inventory |
| `int countLowStock(const Inventory *inv)` | Number of LOW or OUT items (FR-13) | Returns 0 for NULL |
| `const char *stockStatusText(StockStatus s)` | Text for display | "OK", "LOW", "OUT" |

### 6.4 `kit_checker.c`

| Function | Purpose | Output / Errors |
|---|---|---|
| `StatusCode checkKit(const Inventory *inv, const Kit *kit, KitLine *lines, int *lineCount, double *totalCost, int *canBuild)` | Compare each kit line with stock, find shortages and cost (FR-10, FR-11) | `ERR_NULL`, `ERR_INVALID` for an empty kit. Sets `canBuild` to 1 only if every line has no shortage and is found |

### 6.5 `file_handler.c`

| Function | Purpose | Errors |
|---|---|---|
| `StatusCode saveInventory(const Inventory *inv, const char *path)` | Write all records (FR-12) | `ERR_NULL`, `ERR_FILE` |
| `StatusCode loadInventory(Inventory *inv, const char *path)` | Read records, validate each line (FR-12) | `ERR_FILE` if the file is missing, `ERR_FORMAT` for a bad line (that line is skipped and reported) |
| `StatusCode loadKit(Kit *kit, const char *path)` | Read a kit list | `ERR_FILE`, `ERR_FORMAT` |

### 6.6 `report.c`

| Function | Purpose |
|---|---|
| `void printComponent(const Component *c)` | Show one record (search result block) |
| `void printInventoryTable(const Inventory *inv)` | Show all records as a table |
| `void printLowStockReport(const Inventory *inv)` | Show LOW and OUT items (FR-13) |
| `void printKitReport(const KitLine *lines, int count, double totalCost, int canBuild)` | Show kit check result |
| `void printErrorMessage(StatusCode code)` | Show a clear message for each status code |

## 7. Validation Plan

| Input | Valid | Invalid examples | Message |
|---|---|---|---|
| Menu choice | 0 to 8 | `9`, `-1`, `abc`, empty | "Invalid choice. Enter a number from 0 to 8." |
| Component ID | 3 to 10 letters or digits | `R1`, `R-101`, blank, 11 characters | "ID must be 3 to 10 letters or digits." |
| Name | 1 to 29 characters, not blank | empty, spaces only, 30 characters | "Name must be 1 to 29 characters." |
| Type | 0 to 5 | `6`, `-1`, `x` | "Choose a valid type." |
| Quantity | 0 to 10000 | `-5`, `10001`, `abc`, `2.5` | "Quantity must be a whole number from 0 to 10000." |
| Minimum stock | 0 to 10000 | same as quantity | "Minimum stock must be from 0 to 10000." |
| Unit price | 0.01 to 100000.00 | `0`, `-1`, `abc` | "Price must be from 0.01 to 100000." |
| Required quantity (kit) | 1 to 10000 | `0`, `-2` | "Required quantity must be from 1 to 10000." |
| File line | 6 fields (inventory) or 2 fields (kit), all valid | missing field, bad number | "Skipped invalid line N in file." |

**Boundary values to test:** quantity 0, 1, 10000, 10001. Price 0.00, 0.01, 100000.00, 100000.01. ID length 2, 3, 10, 11.

## 8. File Handling Plan

### 8.1 File formats

`data/components.txt` (one record per line, fields separated by `|`):

```
# id|name|type|quantity|minStock|unitPrice
R101|Resistor 10k|0|8|20|1.50
C201|Capacitor 100uF|1|40|10|3.00
```

`data/kit_list.txt`:

```
# componentId|requiredQty
R101|10
C201|5
```

- Lines starting with `#` and blank lines are ignored.
- `|` is used because component names may contain spaces and commas.

### 8.2 File operation rules

| Step | Rule |
|---|---|
| Open | Check that `fopen` did not return NULL. Return `ERR_FILE` if it did |
| Read | Use `fgets` with a fixed buffer. Never use `gets` |
| Parse | Use `sscanf` or `strtok` and check the number of fields |
| Validate | Run every loaded value through the validation functions |
| Write | Check the result of `fprintf` |
| Close | Always `fclose` on every path, including error paths |
| Missing file at startup | Start with an empty inventory and tell the user |

## 9. Error Handling Plan

| Status code | Meaning | Where it occurs | Message shown |
|---|---|---|---|
| `SUCCESS` | Operation worked | All | (none or a success note) |
| `ERR_NULL` | A NULL pointer was passed | All modules | "Internal error: missing data." |
| `ERR_INVALID` | Input failed validation | `validation`, `component` | "Invalid input." (with the specific rule) |
| `ERR_DUPLICATE` | ID already exists | `addComponent` | "A component with this ID already exists." |
| `ERR_NOT_FOUND` | ID or name not found | `component` | "Component not found." |
| `ERR_FULL` | Inventory is full | `addComponent` | "Inventory is full (100 items)." |
| `ERR_FILE` | File cannot be opened, read or written | `file_handler` | "Could not open the file." |
| `ERR_FORMAT` | Bad line in a file | `file_handler` | "Skipped invalid line N." |

Rules: the program never crashes on bad input, every returned `StatusCode` is checked by the caller, and all errors give a clear message and return to the menu.

## 10. Menu Design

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
Enter choice:
```

## 11. Flowcharts

### 11.1 Main program flow

```mermaid
flowchart TD
    A([Start]) --> B[Load inventory file]
    B --> C{File loaded?}
    C -- No --> D[Start with empty inventory]
    C -- Yes --> E[Show menu]
    D --> E
    E --> F[Read choice]
    F --> G{Valid choice?}
    G -- No --> H[Show error] --> E
    G -- Yes --> I{Choice = 0?}
    I -- No --> J[Call module for the choice] --> E
    I -- Yes --> K[Save inventory file]
    K --> L([End])
```

### 11.2 Add component

```mermaid
flowchart TD
    A([Start]) --> B[Read ID]
    B --> C{ID valid?}
    C -- No --> B
    C -- Yes --> D{ID already exists?}
    D -- Yes --> E[Show duplicate error] --> Z([Back to menu])
    D -- No --> F[Read name, type, quantity, min stock, price]
    F --> G{All inputs valid?}
    G -- No --> F
    G -- Yes --> H{Inventory full?}
    H -- Yes --> I[Show full error] --> Z
    H -- No --> J[Add record]
    J --> K[Show success] --> Z
```

### 11.3 Project kit check

```mermaid
flowchart TD
    A([Start]) --> B[Read kit file name]
    B --> C[Load kit list]
    C --> D{Loaded and not empty?}
    D -- No --> E[Show error] --> Z([Back to menu])
    D -- Yes --> F[Take next kit line]
    F --> G{ID found in inventory?}
    G -- No --> H[Mark NOT IN INVENTORY, full shortage]
    G -- Yes --> I[Compare required with available]
    I --> J{Shortage?}
    J -- Yes --> K[Shortage = required - available; add cost]
    J -- No --> L[Mark OK]
    H --> M{More lines?}
    K --> M
    L --> M
    M -- Yes --> F
    M -- No --> N[Print kit report with total cost]
    N --> Z
```

## 12. Test Plan (gTest)

Tests are written in C++ files that include the C headers inside `extern "C"`. They run with `make test`.

| ID | Function tested | Test case | Type | Expected result |
|---|---|---|---|---|
| T-01 | `isValidId` | `"R101"` | Positive | 1 |
| T-02 | `isValidId` | `"R1"` (2 characters) | Boundary | 0 |
| T-03 | `isValidId` | `NULL` | Negative | 0 |
| T-04 | `isValidQuantity` | 0 | Boundary | 1 |
| T-05 | `isValidQuantity` | 10000 | Boundary | 1 |
| T-06 | `isValidQuantity` | -1 and 10001 | Negative | 0 |
| T-07 | `isValidPrice` | 0.01 | Boundary | 1 |
| T-08 | `isValidPrice` | 0.0 | Negative | 0 |
| T-09 | `getStockStatus` | quantity 50, min 10 | Positive | `STOCK_OK` |
| T-10 | `getStockStatus` | quantity equals min stock | Boundary | `STOCK_LOW` |
| T-11 | `getStockStatus` | quantity 0 | Boundary | `STOCK_OUT` |
| T-12 | `totalInventoryValue` | two known records | Positive | Exact expected sum |
| T-13 | `totalInventoryValue` | empty inventory | Boundary | 0.0 |
| T-14 | `addComponent` | valid new record | Positive | `SUCCESS`, count + 1 |
| T-15 | `addComponent` | duplicate ID | Negative | `ERR_DUPLICATE` |
| T-16 | `addComponent` | inventory already full | Boundary | `ERR_FULL` |
| T-17 | `deleteComponent` | ID not present | Negative | `ERR_NOT_FOUND` |
| T-18 | `checkKit` | stock is enough for all lines | Positive | `canBuild = 1`, cost 0 |
| T-19 | `checkKit` | one line short by 2 | Positive | `canBuild = 0`, cost = 2 x price |
| T-20 | `checkKit` | kit ID not in inventory | Negative | `found = 0`, `canBuild = 0` |
| T-21 | `checkKit` | `NULL` inventory | Negative | `ERR_NULL` |

This gives 21 tests across 8 functions, which is above the minimum of 10 tests across 3 functions.

## 13. Build Plan (Makefile)

| Target | Action |
|---|---|
| `make all` | Compile all sources with `-Wall -Wextra -Wpedantic -std=c11` into the program |
| `make run` | Build and run the program |
| `make test` | Build the gTest executable from the test files and run it |
| `make clean` | Remove object files and executables |

## 14. Git Commit Plan

1. Create initial project structure and `.gitignore`.
2. Add proposal and detailed design documents.
3. Add `common.h` with constants, enums and structs.
4. Add validation module with tests.
5. Add component module (add and find) with tests.
6. Add component update, delete and sort.
7. Add stock logic module with tests.
8. Add file handler module.
9. Add kit checker module with tests.
10. Add report module.
11. Add main menu and connect all modules.
12. Add Makefile targets and fix warnings.
13. Add README and sample data files.
14. Final testing and cleanup.
