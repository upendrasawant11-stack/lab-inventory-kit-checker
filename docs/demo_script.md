# Demonstration Script

Run these steps in order. Each step lists what to do and what to say.

## 1. The engineering problem

Say: Electronics labs track components on paper or in scattered files. Shortages are found late, and nobody can tell quickly if a project can be built. KitCheck stores the stock and checks a project's parts list against it.

## 2. Functional requirements and architecture

Open `docs/project_proposal.md` (FR-01 to FR-13) and `docs/architecture.png`. Explain the layers: interface (`main.c`, `ui.c`), application modules, validation, in-memory data, file storage, reports.

## 3. Repository structure

```
ls
ls src include tests data docs
```

Point out: source in `src/`, headers in `include/`, tests in `tests/`, sample data in `data/`, documents in `docs/`.

## 4. Build

```
make clean
make all
```

Show that there are no warnings, and mention the flags `-Wall -Wextra -Wpedantic`.

## 5. Run and important features

```
make run
```

| Menu choice | What to show |
|---|---|
| 8 | Total value of the sample stock |
| 2 | Search `resist` (finds two parts, case ignored), then search `R101` (by ID) |
| 3 | Change the quantity of `R101` to 30 and show the new status |
| 5 | Sort by price, high to low |
| 7 | Low-stock report |
| 6 | Press Enter to use `data/kit_list.txt`: shows shortages and the cost. Then run it again with `data/kit_ready.txt`: the kit can be built |
| 0 | Save and exit. Run again to show the data was loaded back |

Explain the kit check: for each kit line, shortage = required - available (never below 0), cost = shortage x unit price, and the kit can be built only if no line has a shortage.

## 6. Invalid-input handling

In the program, try: menu choice `abc` and `9`, Add component with ID `R1`, a duplicate ID `r102`, quantity `-5` and `2.5`, price `0`. Delete a component that does not exist. Press Ctrl+D to show the program saves and exits.

## 7. Unit tests

```
make test
```

Show `[  PASSED  ] 117 tests.` Open one test file and point out a positive, a negative and a boundary test (for example `isValidQuantity` with 0, 10000 and 10001).

## 8. Makefile targets

Show `make all`, `make run`, `make test` and `make clean`. Mention that a changed header rebuilds only the files that use it.

## 9. Commit history

```
git log --oneline
```

Point out the commit messages (one per module).

## 10. GitHub repository

Open https://github.com/upendrasawant11-stack/lab-inventory-kit-checker. Show the files, the README with sample output, and that no `build/` folder or executable is committed.

## Questions to be ready for

- Why does `main.c` have no application logic? (The guideline asks for high-level control only. Logic is in modules so it can be tested.)
- Why does each function return a `StatusCode`? (Consistent error handling, and easy negative tests.)
- Why are IDs case-insensitive, and why is `|` not allowed in names? (Avoid duplicate-looking IDs, and `|` separates fields in the data file.)
- What happens if a kit part is not in the inventory? (It is a full shortage with no price, and the report says so.)
- How does the sort keep equal values in order? (Insertion sort, which is stable.)
- Show how you would add a new component type. (Add it to `ComponentType` and `TYPE_NAMES`.)
