/*
 * validation.h
 * Input checks and safe input reading for KitCheck.
 */
#ifndef VALIDATION_H
#define VALIDATION_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---------- Value checks: return 1 if valid, 0 if invalid ---------- */
int isValidId(const char *id);
int isValidName(const char *name);
int isValidQuantity(int quantity);
int isValidPrice(double price);
int isValidType(int type);

/* ---------- Text parsing (no keyboard needed, so easy to test) ---------- */

/* Convert text to a whole number within [min, max].
 * Returns SUCCESS, ERR_NULL (NULL argument) or ERR_INVALID (bad text or out of range). */
StatusCode parseIntInRange(const char *text, int min, int max, int *out);

/* Convert text to a decimal number within [min, max]. Same return codes as above. */
StatusCode parseDoubleInRange(const char *text, double min, double max, double *out);

/* ---------- Keyboard input ---------- */

/* Show prompt and read one line into out (newline removed).
 * Returns SUCCESS, ERR_NULL, ERR_INVALID (line too long) or ERR_FILE (input ended). */
StatusCode readText(const char *prompt, char *out, int size);

/* Keep asking until the user enters a whole number in [min, max].
 * Returns SUCCESS, ERR_NULL, ERR_INVALID (min > max) or ERR_FILE (input ended). */
StatusCode readIntInRange(const char *prompt, int min, int max, int *out);

/* Same as readIntInRange, for decimal numbers. */
StatusCode readDoubleInRange(const char *prompt, double min, double max, double *out);

#ifdef __cplusplus
}
#endif

#endif /* VALIDATION_H */
