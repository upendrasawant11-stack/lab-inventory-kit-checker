# Detailed Design

**Project:** Smart Electronics Lab Inventory and Kit Availability System (KitCheck)
**Student:** Upendra

This document describes the final design of the project. It follows the structure of the proposal and was updated after implementation so that it matches the code. The changes made during implementation are listed in section 11.

## 1. Software Architecture

![Architecture diagram](architecture.png)

The software is organised in layers. Each layer has one job and only calls the layers below it.

| Layer | Module(s) | Job |
|---|---|---|
| User interface | `main.c`, `ui.c` | Show the menu, read the user's choice, collect input, show results. |
| Application logic | `component.c`, `stock_logic.c`, `kit_checker.c` | Record handling, stock decisions, kit availability and cost. |
| Validation | `validation.c` | Check every value and read keyboard input safely. |
| Data management | `Inventory` and `Kit` structures (in `common.h`) | Hold the records in memory (static arrays). |
| File storage | `file_handler.c` | Save and load the two text files. |
| Report generation | `report.c` | Print records, tables and reports. |

Design rules:

- `main.c` only starts the program, loads data, runs the menu loop, calls other modules and saves data.
- Every function that can fail returns a `StatusCode`, and the caller checks it.
- No global variables. Data is passed to functions through pointers.
- Static arrays are used (no dynamic memory), so there are no memory leaks and no allocation failures to handle.

## 2. Module Design

| Module | Source | Header | Purpose | Depends on | Data used | Status codes returned |
|---|---|---|---|---|---|---|
| Main | `src/main.c` | none | Entry point and high-level flow | `component`, `file_handler`, `report`, `ui`, `validation` | `Inventory` | none (returns 0 or 1 to the system) |
| UI | `src/ui.c` | `include/ui.h` | Menu and the screen for each menu choice | `component`, `file_handler`, `kit_checker`, `report`, `stock_logic`, `validation` | `Inventory`, `Kit`, `KitLine` | none (shows messages) |
| Component | `src/component.c` | `include/component.h` | Add, find, search, update, delete, sort records | `validation` | `Inventory`, `Component` | `SUCCESS`, `ERR_NULL`, `ERR_INVALID`, `ERR_DUPLICATE`, `ERR_NOT_FOUND`, `ERR_FULL` |
| Validation | `src/validation.c` | `include/validation.h` | Value checks, text-to-number parsing, safe keyboard input | none | constants from `common.h` | `SUCCESS`, `ERR_NULL`, `ERR_INVALID`, `ERR_FILE` |
| Stock logic | `src/stock_logic.c` | `include/stock_logic.h` | Stock status, total value, low-stock count | none | `Inventory`, `Component` | none (returns values) |
| Kit checker | `src/kit_checker.c` | `include/kit_checker.h` | Compare a kit list with stock, find shortages and cost | `component` | `Inventory`, `Kit`, `KitLine` | `SUCCESS`, `ERR_NULL`, `ERR_INVALID` |
| File handler | `src/file_handler.c` | `include/file_handler.h` | Save and load inventory and kit files | `component`, `validation` | `Inventory`, `Kit` | `SUCCESS`, `ERR_NULL`, `ERR_FILE`, `ERR_FORMAT` |
| Report | `src/report.c` | `include/report.h` | Print records, tables and reports | `stock_logic` | `Inventory`, `Component`, `KitLine` | none (returns text) |

`include/common.h` holds the shared constants, enumerations and structures.

## 3. Data Design

### 3.1 Constants (`common.h`)

| Constant | Value | Meaning |
|---|---|---|
| `MAX_COMPONENTS` | 100 | Maximum records in the inventory |
| `MAX_KIT_ITEMS` | 30 | Maximum lines in one kit list |
| `ID_LEN` | 11 | ID buffer size (10 characters and the end marker) |
| `NAME_LEN` | 30 | Name buffer size (29 characters and the end marker) |
| `MIN_ID_CHARS` | 3 | Shortest allowed component ID |
| `MAX_QUANTITY` | 10000 | Highest allowed quantity |
| `MIN_PRICE` | 0.01 | Lowest allowed unit price |
| `MAX_PRICE` | 100000.00 | Highest allowed unit price |
| `INPUT_BUFFER_LEN` | 100 | Size of the keyboard input buffer |
| `INVENTORY_FILE` | `"data/components.txt"` | Default inventory file (a relative path) |

Constants local to one file: `LINE_BUFFER_LEN`, `INVENTORY_FIELDS`, `KIT_FIELDS` (`file_handler.c`), `DEFAULT_KIT_FILE`, `ANSWER_YES`, `ANSWER_NO` (`ui.c`), `SORT_ASCENDING`, `SORT_DESCENDING` (`component.h`), `KIT_STATUS_LEN` (`report.c`).

### 3.2 Enumerations

| Enum | Values | Purpose |
|---|---|---|
| `ComponentType` | `TYPE_RESISTOR` (0), `TYPE_CAPACITOR`, `TYPE_IC`, `TYPE_SENSOR`, `TYPE_MODULE`, `TYPE_OTHER`, `TYPE_COUNT` | Category of a component. `TYPE_COUNT` is the number of types. |
| `StockStatus` | `STOCK_OK`, `STOCK_LOW`, `STOCK_OUT` | Result of the stock decision |
| `StatusCode` | `SUCCESS`, `ERR_NULL`, `ERR_INVALID`, `ERR_DUPLICATE`, `ERR_NOT_FOUND`, `ERR_FULL`, `ERR_FILE`, `ERR_FORMAT` | Result of every operation that can fail |
| `MenuChoice` (`ui.h`) | `MENU_EXIT` (0), `MENU_ADD`, `MENU_SEARCH`, `MENU_UPDATE`, `MENU_DELETE`, `MENU_SORT`, `MENU_CHECK_KIT`, `MENU_LOW_STOCK`, `MENU_TOTAL_VALUE` | Main menu choices |
| `SortChoice`, `UpdateChoice` (`ui.c`) | sort and update screen choices | Named menu options |

### 3.3 Data dictionary

**`Component`** (one record in the inventory)

| Data item | C type | Valid range or size | Description | Validation rule |
|---|---|---|---|---|
| `id` | `char[ID_LEN]` | 3 to 10 characters | Unique identifier, for example `R101` | `isValidId`: letters and digits only. Unique, ignoring letter case. |
| `name` | `char[NAME_LEN]` | 1 to 29 characters | Component name, for example `Resistor 10k` | `isValidName`: not blank, no `\|`, no control characters |
| `type` | `ComponentType` | 0 to `TYPE_COUNT - 1` | Category | `isValidType` |
| `quantity` | `int` | 0 to 10000 | Units in stock | `isValidQuantity` |
| `minStock` | `int` | 0 to 10000 | Level at or below which stock is LOW | `isValidQuantity` |
| `unitPrice` | `double` | 0.01 to 100000.00 | Price of one unit in rupees | `isValidPrice` |

**`KitItem`** (one line of a project's parts list)

| Data item | C type | Valid range or size | Description | Validation rule |
|---|---|---|---|---|
| `componentId` | `char[ID_LEN]` | 3 to 10 characters | ID of a needed component (refers to `Component.id`) | `isValidId` |
| `requiredQty` | `int` | 1 to 10000 | Units needed by the project | Range check |

**`KitLine`** (one line of the kit check result)

| Data item | C type | Description |
|---|---|---|
| `componentId` | `char[ID_LEN]` | Component being checked |
| `name` | `char[NAME_LEN]` | Component name, or `NOT IN INVENTORY` |
| `required` | `int` | Units the project needs |
| `available` | `int` | Units in stock (0 if not found) |
| `shortage` | `int` | `required - available` if positive, else 0 |
| `lineCost` | `double` | `shortage * unitPrice` (0 if not found) |
| `found` | `int` | 1 if the ID exists in the inventory, else 0 |

**`Inventory`**: `Component items[MAX_COMPONENTS]` and `int count`.
**`Kit`**: `KitItem items[MAX_KIT_ITEMS]` and `int count`.

### 3.4 Relationships between records

- `KitItem.componentId` refers to `Component.id`. The match ignores letter case.
- A kit item whose ID is not in the inventory is marked `found = 0`. All of it counts as a shortage, but it has no price, so its cost is left out of the total and the report says so.

## 4. Function Design

Notation: **In** = input parameters, **Out** = output parameters, **Pre** = precondition, **Post** = postcondition.

### 4.1 `validation.c`

**`int isValidId(const char *id)`**
- Purpose: check a component ID (FR-02).
- In: `id` text. Out: none. Returns: 1 if valid, 0 if not.
- Pre: none (NULL is allowed). Post: no data is changed.
- Errors handled: NULL, wrong length, characters that are not letters or digits.

**`int isValidName(const char *name)`**
- Purpose: check a component name (FR-02).
- In: `name` text. Returns: 1 if valid, 0 if not.
- Pre: none. Post: no data is changed.
- Errors handled: NULL, empty, only spaces, more than 29 characters, `|`, control characters.

**`int isValidQuantity(int quantity)`**, **`int isValidPrice(double price)`**, **`int isValidType(int type)`**
- Purpose: range checks for quantity (0 to 10000), price (0.01 to 100000.00) and type (0 to `TYPE_COUNT - 1`).
- Returns: 1 if valid, 0 if not. A NaN price is rejected.
- Pre: none. Post: no data is changed.

**`StatusCode parseIntInRange(const char *text, int min, int max, int *out)`**
- Purpose: convert text to a whole number inside [min, max].
- In: `text`, `min`, `max`. Out: `out` receives the number only on success.
- Returns: `SUCCESS`, `ERR_NULL`, `ERR_INVALID`.
- Pre: `out` points to an int. Post: `*out` is unchanged unless `SUCCESS`.
- Errors handled: NULL, no digits, trailing characters (`2.5`, `12abc`), too large for a number, outside the range.

**`StatusCode parseDoubleInRange(const char *text, double min, double max, double *out)`**
- Purpose: convert text to a decimal number inside [min, max].
- Same parameters, returns and conditions as `parseIntInRange`. Also rejects `nan` and `inf`.

**`StatusCode readText(const char *prompt, char *out, int size)`**
- Purpose: show a prompt and read one line safely with `fgets`.
- In: `prompt` (may be NULL), `size`. Out: `out` receives the line without the newline.
- Returns: `SUCCESS`, `ERR_NULL`, `ERR_INVALID` (line too long, extra part is discarded or `size` below 2), `ERR_FILE` (input ended).
- Pre: `out` has room for `size` characters. Post: `out` holds a null-terminated string on `SUCCESS`.

**`StatusCode readIntInRange(const char *prompt, int min, int max, int *out)`** and **`readDoubleInRange(...)`**
- Purpose: keep asking until the user enters a valid number in [min, max].
- Returns: `SUCCESS`, `ERR_NULL`, `ERR_INVALID` (min greater than max), `ERR_FILE` (input ended, so the loop cannot run forever).
- Pre: `out` is not NULL. Post: `*out` holds a valid number on `SUCCESS`.

### 4.2 `component.c`

**`StatusCode initInventory(Inventory *inv)`**
- Purpose: make an empty inventory. Out: `inv` (count 0). Returns: `SUCCESS`, `ERR_NULL`.

**`StatusCode addComponent(Inventory *inv, const Component *c)`**
- Purpose: add a new record (FR-01, FR-02, FR-03).
- In: `c`. Out: `inv` gets one more record at the end.
- Returns: `SUCCESS`, `ERR_NULL`, `ERR_INVALID`, `ERR_DUPLICATE`, `ERR_FULL`.
- Pre: `inv` was initialised. Post: on `SUCCESS` the count is one higher and all IDs are still unique. On any error nothing is changed.
- Errors handled: NULL pointers, any invalid field, text without an end marker, duplicate ID (case ignored), inventory full.

**`int findIndexById(const Inventory *inv, const char *id)`**
- Purpose: find a record by ID (FR-04), ignoring letter case.
- Returns: the index (0 or more), or -1 if not found or an argument is NULL.
- Pre: none. Post: no data is changed.

**`StatusCode searchByName(const Inventory *inv, const char *keyword, int *matches, int *matchCount)`**
- Purpose: find all records whose name contains `keyword`, ignoring letter case (FR-04).
- Out: `matches` (indexes, room for `MAX_COMPONENTS`) and `*matchCount`.
- Returns: `SUCCESS`, `ERR_NULL`, `ERR_INVALID` (blank or too long keyword), `ERR_NOT_FOUND`.
- Pre: `matches` has room for `MAX_COMPONENTS` ints. Post: `*matchCount` is set (0 on any error after the NULL check).

**`StatusCode updateQuantity(Inventory *inv, const char *id, int newQty)`** and **`updatePrice(Inventory *inv, const char *id, double newPrice)`**
- Purpose: change the quantity or price of one record (FR-05).
- Returns: `SUCCESS`, `ERR_NULL`, `ERR_INVALID` (bad value), `ERR_NOT_FOUND`.
- Pre: none. Post: only the named record changes, and only on `SUCCESS`.

**`StatusCode deleteComponent(Inventory *inv, const char *id)`**
- Purpose: delete one record and move the later records up one place (FR-06).
- Returns: `SUCCESS`, `ERR_NULL`, `ERR_NOT_FOUND`.
- Post: on `SUCCESS` the count is one lower and the order of the other records is kept.

**`StatusCode sortByQuantity(Inventory *inv, int ascending)`** and **`sortByPrice(...)`**
- Purpose: sort the records (FR-08) with a stable insertion sort. `ascending` is `SORT_ASCENDING` or `SORT_DESCENDING`.
- Returns: `SUCCESS`, `ERR_NULL`.
- Post: records are ordered, records with equal keys keep their order, and an empty inventory is fine.

### 4.3 `stock_logic.c`

**`StockStatus getStockStatus(const Component *c)`**
- Purpose: decide the stock status (FR-07).
- Returns: `STOCK_OUT` if quantity is 0 (or `c` is NULL), `STOCK_LOW` if quantity is at most `minStock`, otherwise `STOCK_OK`.
- Pre: none. Post: no data is changed.

**`double totalInventoryValue(const Inventory *inv)`**
- Purpose: sum of `quantity * unitPrice` over all records (FR-09).
- Returns: the total, or 0.0 for a NULL or empty inventory.

**`int countLowStock(const Inventory *inv)`**
- Purpose: count records that are LOW or OUT (FR-13). Returns: the count, or 0 for NULL.

**`const char *stockStatusText(StockStatus status)`**
- Purpose: text for display. Returns: `"OK"`, `"LOW"`, `"OUT"` or `"UNKNOWN"`.

### 4.4 `kit_checker.c`

**`StatusCode checkKit(const Inventory *inv, const Kit *kit, KitLine *lines, int *lineCount, double *totalCost, int *canBuild)`**
- Purpose: compare every kit item with the stock, find shortages and their cost (FR-10, FR-11).
- In: `inv`, `kit`. Out: `lines` (room for `MAX_KIT_ITEMS`), `*lineCount`, `*totalCost`, `*canBuild`.
- Returns: `SUCCESS`, `ERR_NULL`, `ERR_INVALID`.
- Pre: `inv` and `kit` are initialised. Post: on `SUCCESS` there is one result line per kit item, `*canBuild` is 1 only if every item is found with no shortage, and `*totalCost` is the cost of the missing parts that have a price. On any error the outputs are unchanged.
- Errors handled: NULL arguments, empty kit, more than `MAX_KIT_ITEMS` items, bad ID text, quantity outside 1 to 10000, ID not in the inventory.

### 4.5 `file_handler.c`

**`StatusCode saveInventory(const Inventory *inv, const char *path)`**
- Purpose: write all records to a text file (FR-12).
- Returns: `SUCCESS`, `ERR_NULL`, `ERR_FILE`.
- Post: the file holds two comment lines and one line per record. Every `fopen`, `fprintf` and `fclose` result is checked.

**`StatusCode loadInventory(Inventory *inv, const char *path, int *skipped)`**
- Purpose: read records from a text file and validate every line (FR-12).
- Out: `inv` and `*skipped` (may be NULL).
- Returns: `SUCCESS`, `ERR_FORMAT` (some lines skipped, good lines are loaded), `ERR_FILE`, `ERR_NULL`.
- Pre: none. Post: the inventory was emptied first. It holds only valid, unique records.
- Errors handled: missing file, wrong number of fields, bad values, duplicate IDs, lines longer than the buffer, Windows line endings, last line without a newline, read errors.

**`StatusCode loadKit(Kit *kit, const char *path, int *skipped)`**
- Purpose: read a kit list. Same rules and return codes as `loadInventory`. Lines beyond `MAX_KIT_ITEMS` are skipped.

### 4.6 `report.c`

| Function | Purpose | Notes |
|---|---|---|
| `const char *componentTypeText(ComponentType type)` | Text for a type, such as `RESISTOR` | Returns `UNKNOWN` if out of range |
| `const char *statusCodeMessage(StatusCode code)` | Plain message for a status code | Returns `Unknown error.` for other values |
| `void printErrorMessage(StatusCode code)` | Print `Error: <message>` | |
| `void printComponent(const Component *c)` | Print one record as a block | Prints nothing for NULL |
| `void printInventoryTable(const Inventory *inv)` | Print all records as a table | Says so if empty |
| `void printLowStockReport(const Inventory *inv)` | Print LOW and OUT records and a count (FR-13) | |
| `void printKitReport(const KitLine *lines, int count, double totalCost, int canBuild)` | Print the kit check result | Adds a note if a part is not in the inventory |

### 4.7 `ui.c` and `main.c`

| Function | Purpose |
|---|---|
| `void printMenu(void)` | Show the main menu |
| `void uiAddComponent(Inventory *inv)` | Ask for the details and add a component. Asks again on invalid input. |
| `void uiSearchComponent(const Inventory *inv)` | Search by name or ID and show the matches |
| `void uiUpdateStock(Inventory *inv)` | Change the quantity or price of a component |
| `void uiDeleteComponent(Inventory *inv)` | Delete a component after confirmation |
| `void uiSortComponents(Inventory *inv)` | Sort and show the table |
| `void uiCheckKit(const Inventory *inv)` | Load a kit file, check it and show the report |
| `void uiLowStockReport(const Inventory *inv)` | Show the low-stock report |
| `void uiTotalValue(const Inventory *inv)` | Show the number of components and the total value |
| `int main(void)` | Initialise, load data, run the menu loop, save data, return 0 or 1 |

These functions are about input and output, so they were checked by running the program with typed input and are not the main focus of the unit tests.

## 5. Input-Validation Plan

| Input | Valid | Invalid examples | Message shown |
|---|---|---|---|
| Menu choice | 0 to 8 | `9`, `-1`, `abc`, empty | `Invalid input. Enter a whole number from 0 to 8.` |
| Component ID | 3 to 10 letters or digits | `R1`, `R-101`, blank, 11 characters | `ID must be 3 to 10 letters or digits.` |
| Duplicate ID | not already used (case ignored) | `r101` when `R101` exists | `Error: A component with this ID already exists.` |
| Name | 1 to 29 characters, not blank, no `\|` | empty, spaces only, 30 characters | `Name must be 1 to 29 characters and must not contain '\|'.` |
| Type | 0 to 5 | `6`, `-1`, `x` | `Invalid input. Enter a whole number from 0 to 5.` |
| Quantity, minimum stock | 0 to 10000 | `-5`, `10001`, `abc`, `2.5` | `Invalid input. Enter a whole number from 0 to 10000.` |
| Unit price | 0.01 to 100000.00 | `0`, `-1`, `abc`, `nan` | `Invalid input. Enter a number from 0.01 to 100000.00.` |
| Kit quantity | 1 to 10000 | `0`, `-2` | the line is skipped and counted |
| File line | all fields present and valid | missing field, extra field, bad number, duplicate ID, too long | the line is skipped and counted |
| End of input (Ctrl+D) | not a value | | the program saves and exits instead of looping |

Boundary values: quantity 0, 1, 10000, 10001. Price 0.00, 0.01, 100000.00, 100000.01. ID length 2, 3, 10, 11. Name length 29, 30.

## 6. File-Handling Plan

| File | Purpose | Format | Created | Read | Updated |
|---|---|---|---|---|---|
| `data/components.txt` | The inventory | Text, one record per line | At exit if missing | At start | At exit (menu choice 0) |
| `data/kit_list.txt` and other kit files | A project's parts list | Text, one item per line | By the user | When the user chooses Check project kit | Never by the program |

Formats (fields separated by `|`; blank lines and lines starting with `#` are ignored):

```
# id|name|type|quantity|minStock|unitPrice
R101|Resistor 10k|0|8|20|1.50

# componentId|requiredQty
R101|10
```

Rules:

- Every `fopen`, `fprintf` and `fclose` result is checked, and file reads use `fgets` with a fixed buffer.
- Every loaded value goes through the same validation functions as keyboard input.
- A missing inventory file at start is not an error: the program starts empty and creates the file at exit.
- A bad line never stops the loading. It is skipped and counted, and the user is told how many were skipped.
- File names are relative paths, so the program does not depend on one machine.

## 7. Error-Handling Strategy

| Status code | Meaning | Where it occurs | Message shown |
|---|---|---|---|
| `SUCCESS` | Operation worked | all | (a success note) |
| `ERR_NULL` | A NULL pointer was passed | all modules | `Internal error: missing data.` |
| `ERR_INVALID` | Input failed validation | `validation`, `component`, `kit_checker` | `Invalid input.` and the specific rule |
| `ERR_DUPLICATE` | ID already exists | `addComponent` | `A component with this ID already exists.` |
| `ERR_NOT_FOUND` | ID or name not found | `component` | `Component not found.` |
| `ERR_FULL` | Inventory is full | `addComponent` | `Inventory is full.` |
| `ERR_FILE` | File or input cannot be used | `file_handler`, `readText` | `Could not open or use the file.` |
| `ERR_FORMAT` | Bad lines in a file | `file_handler` | `Some lines in the file were invalid and were skipped.` |

Rules: invalid input never crashes the program, every returned status is checked by the caller, every error gives a clear message and returns to the menu, and a failed save at exit is reported.

## 8. Application Flow

### 8.1 Main program flow

```mermaid
flowchart TD
    A([Start]) --> B[Initialise empty inventory]
    B --> C[Load inventory file]
    C --> D{File loaded?}
    D -- Missing --> E[Start with empty inventory]
    D -- Some lines bad --> F[Show how many lines were skipped]
    D -- OK --> G[Show menu]
    E --> G
    F --> G
    G --> H[Read choice 0 to 8]
    H --> I{Valid number?}
    I -- No --> J[Show error, ask again] --> H
    I -- Yes --> K{Choice = 0?}
    K -- No --> L[Call the screen for the choice] --> G
    K -- Yes --> M[Save inventory file]
    M --> N{Saved?}
    N -- No --> O[Show error] --> P([End])
    N -- Yes --> Q[Show goodbye] --> P
```

### 8.2 Add component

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
    G -- Yes --> H[addComponent]
    H --> I{Status}
    I -- SUCCESS --> J[Show success] --> Z
    I -- Error --> K[Show error message] --> Z
```

### 8.3 Project kit check

```mermaid
flowchart TD
    A([Start]) --> B[Read kit file name, default data/kit_list.txt]
    B --> C[loadKit]
    C --> D{File opened?}
    D -- No --> E[Show file error] --> Z([Back to menu])
    D -- Yes --> F{Bad lines skipped?}
    F -- Yes --> G[Show warning with count] --> H
    F -- No --> H[checkKit]
    H --> I{Kit has valid items?}
    I -- No --> J[Show no valid items] --> Z
    I -- Yes --> K[For each item: compare required with available]
    K --> L{ID in inventory?}
    L -- No --> M[Mark NOT IN INVENTORY, full shortage, no price]
    L -- Yes --> N{Shortage?}
    N -- Yes --> O[Shortage = required - available, add cost]
    N -- No --> P[Mark OK]
    M --> Q[Print kit report with verdict and total cost]
    O --> Q
    P --> Q
    Q --> Z
```

## 9. Unit-Test Plan

Tests are written in C++ with Google Test. They include the C headers inside `extern "C"` and run with `make test`. Every test is independent: it builds its own data, and file tests use temporary files that are removed afterwards. There are 117 tests.

| Test file | Tests | Functions covered |
|---|---|---|
| `test_validation.cpp` | 26 | `isValidId`, `isValidName`, `isValidQuantity`, `isValidPrice`, `isValidType`, `parseIntInRange`, `parseDoubleInRange` |
| `test_component.cpp` | 29 | `initInventory`, `addComponent`, `findIndexById`, `searchByName`, `updateQuantity`, `updatePrice`, `deleteComponent`, `sortByQuantity`, `sortByPrice` |
| `test_stock_logic.cpp` | 18 | `getStockStatus`, `totalInventoryValue`, `countLowStock`, `stockStatusText` |
| `test_kit_checker.cpp` | 13 | `checkKit` |
| `test_file_handler.cpp` | 16 | `saveInventory`, `loadInventory`, `loadKit` |
| `test_report.cpp` | 15 | text helpers and the print functions (output is captured and checked) |

### Key test cases

| ID | Function | Input or condition | Type | Expected result |
|---|---|---|---|---|
| T-01 | `isValidId` | `"R101"` | Positive | 1 |
| T-02 | `isValidId` | `"R1"` (2 characters) | Boundary | 0 |
| T-03 | `isValidId` | `NULL` | Negative | 0 |
| T-04 | `isValidQuantity` | 0 | Boundary | 1 |
| T-05 | `isValidQuantity` | 10000 | Boundary | 1 |
| T-06 | `isValidQuantity` | -1 and 10001 | Negative | 0 |
| T-07 | `isValidPrice` | 0.01 | Boundary | 1 |
| T-08 | `isValidPrice` | 0.0 | Negative | 0 |
| T-09 | `getStockStatus` | quantity 50, minimum 10 | Positive | `STOCK_OK` |
| T-10 | `getStockStatus` | quantity equals minimum | Boundary | `STOCK_LOW` |
| T-11 | `getStockStatus` | quantity 0 | Boundary | `STOCK_OUT` |
| T-12 | `totalInventoryValue` | 30 x 1.50 and 10 x 3.00 | Positive | 75.00 |
| T-13 | `totalInventoryValue` | empty inventory | Boundary | 0.0 |
| T-14 | `addComponent` | valid new record | Positive | `SUCCESS`, count + 1 |
| T-15 | `addComponent` | duplicate ID (also `r101` vs `R101`) | Negative | `ERR_DUPLICATE` |
| T-16 | `addComponent` | inventory already holds 100 records | Boundary | `ERR_FULL` |
| T-17 | `deleteComponent` | ID not present | Negative | `ERR_NOT_FOUND` |
| T-18 | `checkKit` | stock is enough for every line | Positive | `canBuild = 1`, cost 0 |
| T-19 | `checkKit` | one line short by 2 at 1.50 each | Positive | `canBuild = 0`, cost 3.00 |
| T-20 | `checkKit` | kit ID not in inventory | Negative | `found = 0`, `canBuild = 0` |
| T-21 | `checkKit` | NULL inventory | Negative | `ERR_NULL` |

Other cases include: name of 29 and 30 characters, `|` and tab in a name, text such as `abc`, `2.5` and `12abc` for number parsing, partial and case-insensitive name search, deleting the middle and last record, stable sorting with equal values, exact stock (need equals have) and one more than stock in a kit, saving then loading back the same data, a missing file, bad lines, duplicate IDs in a file, Windows line endings, a very long line, and a kit with more than 30 items.

## 10. Build Plan (Makefile)

| Target | Action |
|---|---|
| `make all` | Compile each source file separately into `build/` with `-Wall -Wextra -Wpedantic -std=c11`, then link `kitcheck` |
| `make run` | Build and run the program |
| `make test` | Build the Google Test executable from the test files and all modules except `main.c`, then run it |
| `make clean` | Remove `build/` and the program |

Header dependencies are tracked (`-MMD -MP`), so a changed header rebuilds only the files that use it.

## 11. Changes Made During Implementation

| Change | Reason |
|---|---|
| Added the `ui` module | Keeps `main.c` limited to high-level flow. The menu screens are in `ui.c`. |
| Added `parseIntInRange` and `parseDoubleInRange` | Number parsing can be unit tested without a keyboard. |
| Added `initInventory` | One safe way to make an empty inventory. |
| `loadInventory` and `loadKit` take a `skipped` output and return `ERR_FORMAT` when lines were skipped | The caller can tell the user how many lines were skipped. |
| Component IDs ignore letter case | `R101` and `r101` would otherwise look like two parts. |
| Names cannot contain `\|` or control characters | They would damage the data file format. |
| `kit_checker` depends on `component` | It reuses `findIndexById` instead of repeating the search logic. |
| Added `SORT_ASCENDING`, `SORT_DESCENDING`, `MenuChoice` and similar named values | No unexplained numbers in the code. |
