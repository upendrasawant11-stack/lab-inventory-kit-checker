# Project Proposal

## 1. Project Title

**Smart Electronics Lab Inventory and Kit Availability System (KitCheck)**

## 2. Student Information

| Item | Details |
|---|---|
| Student name | Upendra Sawant   |
| Exam seat  no. | S2612126 |
| Division / Batch | Div 1  |
| Guided by | Prof. vaishali gongane |
| Project title | Smart Electronics  Lab Inventory and Kit Availability System |
| GitHub repository | https://github.com/upendrasawant11-stack/lab-inventory-kit-checker |

## 3. Engineering Scenario

- **Domain:** Laboratory management and inventory management.
- **Real-world situation:** An electronics lab keeps many small parts such as resistors, capacitors, ICs, sensors and microcontroller boards. Students borrow these parts for experiments and projects.
- **Where the problem occurs:** In college electronics labs and student project work.
- **Who faces the problem:** Lab assistants who maintain stock, and students who plan projects.
- **Why software is useful:**
  - Stock is usually tracked on paper or in scattered files.
  - Shortages are found only when a student needs the part.
  - A program can store records, warn about low stock and check a project's parts list in seconds.

## 4. Problem Statement

- **Existing problem:**
  - Manual tracking causes wrong counts, duplicate purchases and missing parts.
  - Nobody can quickly tell if a project can be built from the current stock.
- **Limitations of the current approach:**
  - No automatic low-stock warning.
  - No validation, so wrong or duplicate entries are common.
  - Total stock value and shortage cost must be calculated by hand.
- **Information to be managed:**
  - Component ID, name, type, quantity, minimum stock level and unit price.
  - Project kit lists (component ID and required quantity).
- **Expected result:** A reliable program that keeps accurate stock records, shows stock status and tells whether a project kit can be built, with the cost of any missing parts.

## 5. Proposed Solution

- A modular C console application with a text menu.
- **Major operations:**
  - Add, search, update and delete component records.
  - Validate all inputs.
  - Decide stock status (OK, LOW, OUT) from quantity and minimum stock.
  - Sort components by quantity or price.
  - Calculate total inventory value.
  - **Kit check:** compare a project's parts list with stock and list the shortages.
  - Calculate the cost of buying the missing parts.
  - Save and load data using text files.
- **Help to the user:** Faster stock checking, early shortage warnings and better purchase planning.
- **Outputs and reports:**
  - Component search result.
  - Low-stock report.
  - Kit availability report with shortages and purchase cost.
  - Total inventory value.

## 6. Target Users

| User | How they use the system |
|---|---|
| Lab assistant | Adds new stock, updates quantities, deletes old records and reviews the low-stock report. |
| Student | Searches for a component and checks whether a project kit can be built from current stock. |

## 7. Project Scope

### In scope

- Add, view, search, update and delete component records.
- Input validation and duplicate-ID checking.
- Stock status (OK, LOW, OUT).
- Sorting by quantity or price.
- Total inventory value calculation.
- Project kit check with shortage list and purchase cost.
- Low-stock report.
- Saving and loading records from text files.

### Out of scope

- Graphical user interface.
- Database or network access.
- Multi-user login.
- Barcode scanning.
- Online purchase of parts.

## 8. Functional Requirements

- **FR-01:** The system shall add a new component record.
- **FR-02:** The system shall validate the component ID, name, type, quantity, minimum stock and price.
- **FR-03:** The system shall reject a component with a duplicate ID.
- **FR-04:** The system shall search for a component by ID or by name.
- **FR-05:** The system shall update the quantity or price of an existing component.
- **FR-06:** The system shall delete a component record.
- **FR-07:** The system shall determine the stock status (OK, LOW or OUT) of each component.
- **FR-08:** The system shall sort components by quantity or by price.
- **FR-09:** The system shall calculate the total value of the inventory.
- **FR-10:** The system shall check a project kit list against current stock and list the shortages.
- **FR-11:** The system shall calculate the total cost of the missing components.
- **FR-12:** The system shall save records to a file and load them when the program starts.
- **FR-13:** The system shall generate a low-stock report.

## 9. Non-Functional Requirements

- **NFR-01 Code readability:** Meaningful names, four-space indentation, consistent formatting and useful comments.
- **NFR-02 Modular design:** Each module has one clear responsibility. `main.c` only controls the high-level flow.
- **NFR-03 Input validation:** All user and file inputs are checked. Invalid input never crashes the program.
- **NFR-04 Error handling:** Consistent status codes are returned and checked. File operations are always checked.
- **NFR-05 Warning-free compilation:** The code compiles with `-Wall -Wextra -Wpedantic` and no warnings.
- **NFR-06 Automated unit testing:** At least 10 meaningful gTest cases for at least 3 functions, run with `make test`.
- **NFR-07 Build automation:** A Makefile supports `make all`, `make run`, `make test` and `make clean`.
- **NFR-08 Documentation:** README, proposal, detailed design and architecture diagram are provided.
- **NFR-09 Version control:** Git is used throughout, with many meaningful commits, and the project is published on GitHub.

## 10. Initial Modules

| Module | Files | Responsibility |
|---|---|---|
| Main | `main.c` | Starts the program, loads data, shows the menu, calls other modules, saves data and exits. |
| Component | `component.c`, `component.h` | Add, find, update, delete and sort component records. |
| Validation | `validation.c`, `validation.h` | Checks IDs, names, quantities, prices, menu choices and file data. |
| Stock logic | `stock_logic.c`, `stock_logic.h` | Stock status decision and total inventory value. |
| Kit checker | `kit_checker.c`, `kit_checker.h` | Compares a kit list with stock, finds shortages and calculates purchase cost. |
| File handler | `file_handler.c`, `file_handler.h` | Saves and loads the inventory file and the kit list file. |
| Report | `report.c`, `report.h` | Prints search results, low-stock report and kit availability report. |

## 11. Initial Architecture Diagram

```
                    +------------------+
                    |       User       |
                    | (Lab Assistant / |
                    |     Student)     |
                    +--------+---------+
                             |
                             v
                +---------------------------+
                |  Application Interface    |
                |  (Text menu in main.c)    |
                +-------------+-------------+
                              |
      +-----------+-----------+-----------+-----------+
      |           |           |           |           |
      v           v           v           v           v
+-----------+ +---------+ +-----------+ +---------+ +---------+
| Component | |Validation| |Stock Logic| |  Kit    | | Report  |
|  Module   | |  Module  | |  Module   | | Checker | | Module  |
+-----+-----+ +----------+ +-----+-----+ +----+----+ +----+----+
      |                          |            |           |
      +------------+-------------+------------+           |
                   |                                      |
                   v                                      v
          +------------------+                  +------------------+
          |  Data Processing |                  | Reports / Output |
          | (status, value,  |                  | (console display)|
          |  shortage, cost) |                  +------------------+
          +--------+---------+
                   |
                   v
          +------------------+
          |   File Handler   |
          +--------+---------+
                   |
                   v
          +------------------+
          |   File Storage   |
          | components.txt   |
          | kit_list.txt     |
          +------------------+
```

## 12. High-Level Workflow

1. The user starts the program.
2. The program loads saved components from `data/components.txt`. If the file is missing, it starts with an empty inventory.
3. The main menu is displayed.
4. The user enters a menu choice.
5. The choice is validated. An invalid choice shows an error and returns to the menu.
6. The matching module is called (add, search, update, delete, sort, kit check or report).
7. The module asks for any further input, which is validated.
8. The result or an error message is displayed.
9. Steps 3 to 8 repeat until the user selects exit.
10. On exit, the program saves all records to the file, cleans up and ends.

## 13. Planned C Concepts

| C concept | Why it is needed |
|---|---|
| Functions | Each task (add, search, validate, calculate) is a separate, testable function. |
| Structures | `Component` and `KitItem` group related data of one record. |
| Enumerations | `ComponentType`, `StockStatus` and `StatusCode` give meaningful names instead of numbers. |
| Arrays | Store the list of components and kit items. |
| Strings | Store names and IDs and handle text input safely. |
| Pointers | Pass records and arrays to functions without copying, and return results through output parameters. |
| Constants | Named values such as `MAX_COMPONENTS` and `MAX_NAME_LEN` replace unexplained numbers. |
| File handling | Save and load inventory and kit data using `fopen`, `fgets`, `fprintf` and `fclose`, with every call checked. |
| Error / status codes | `StatusCode` values report success or the exact error in a consistent way. |
| Header guards and `extern "C"` | Avoid duplicate includes and allow C headers to be used in C++ gTest files. |
