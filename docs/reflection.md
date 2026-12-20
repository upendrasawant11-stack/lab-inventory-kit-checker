# Reflection

**Project:** Smart Electronics Lab Inventory and Kit Availability System (KitCheck)
**Student:** Upendra

## What worked well

- **Design before code.** Writing the proposal and the detailed design first meant every function already had a purpose, inputs, outputs and error codes before I wrote it.
- **Small modules with their own tests.** Each module (validation, component, stock logic, kit checker, file handler, report) was built and tested before the next one. This made problems easy to find.
- **Status codes.** Returning a `StatusCode` from every function that can fail made error handling consistent, and made negative tests simple to write.
- **Separating number parsing from keyboard input.** Because `parseIntInRange` does not read the keyboard, it can be unit tested with many bad inputs.
- **Makefile and Git.** `make all`, `make test` and `make run` gave a quick check after every change. One commit per module gave a clear history.

## Challenges and how they were resolved

| Challenge | How it was resolved |
|---|---|
| Setting up a Linux build environment on Windows (WSL, Ubuntu first start, user password) | Followed the setup step by step, and reset the password from the root account when the first attempt did not match. |
| `git add` failed because the repository had been created in my home folder instead of the project folder | Checked the folder with `pwd` and `git status`, removed the wrong `.git`, and ran `git init` inside the project folder. |
| GitHub does not accept the account password for `git push` | Created a personal access token and kept it private. |
| Some design details changed during coding (a `ui` module, number-parsing functions, a skipped-lines count when loading) | Recorded every change in section 11 of `docs/detailed_design.md` so the design matches the code. |
| A name containing `\|` would damage the data file | Rejected `\|` and control characters in `isValidName` and added tests for it. |

## What I learned

- How to split a program into modules with clear responsibilities and header files.
- Why every input must be validated, and how to handle invalid input without crashing.
- How boundary tests (for example quantity 0, 10000 and 10001) find mistakes that normal tests miss.
- How to use status codes, file handling with every call checked, a Makefile with test and clean targets, and Git with clear commit messages.

## Future improvements

- Use dynamic memory so the inventory size is not fixed.
- Create a purchase-order file for the missing parts.
- Add supplier details and automatic reorder levels.
- Add a graphical or web interface.

## Acknowledgement

An AI assistant (Claude by Anthropic) was used during this project to help plan the design, write and test code, and prepare documents. I reviewed the work and I am able to explain, modify and test every part of it.
