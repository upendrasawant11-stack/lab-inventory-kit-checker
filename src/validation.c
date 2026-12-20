/*
 * validation.c
 * Input checks and safe input reading for KitCheck.
 */
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "validation.h"

/* ---------- Value checks ---------- */

int isValidId(const char *id)
{
    size_t length;
    size_t i;

    if (id == NULL)
    {
        return 0;
    }

    length = strlen(id);
    if (length < (size_t)MIN_ID_CHARS || length >= (size_t)ID_LEN)
    {
        return 0;
    }

    /* Only letters and digits are allowed. */
    for (i = 0; i < length; i++)
    {
        if (!isalnum((unsigned char)id[i]))
        {
            return 0;
        }
    }
    return 1;
}

int isValidName(const char *name)
{
    size_t length;
    size_t i;

    if (name == NULL)
    {
        return 0;
    }

    length = strlen(name);
    if (length == 0 || length >= (size_t)NAME_LEN)
    {
        return 0;
    }

    /* '|' separates the fields in the data file and control characters
     * (such as tab) would damage it, so neither is allowed in a name. */
    for (i = 0; i < length; i++)
    {
        if (name[i] == '|' || iscntrl((unsigned char)name[i]))
        {
            return 0;
        }
    }

    /* A name made only of spaces is not allowed. */
    for (i = 0; i < length; i++)
    {
        if (!isspace((unsigned char)name[i]))
        {
            return 1;
        }
    }
    return 0;
}

int isValidQuantity(int quantity)
{
    return (quantity >= 0 && quantity <= MAX_QUANTITY) ? 1 : 0;
}

int isValidPrice(double price)
{
    /* A NaN price fails both comparisons, so it is rejected too. */
    return (price >= MIN_PRICE && price <= MAX_PRICE) ? 1 : 0;
}

int isValidType(int type)
{
    return (type >= 0 && type < TYPE_COUNT) ? 1 : 0;
}

/* ---------- Text parsing ---------- */

StatusCode parseIntInRange(const char *text, int min, int max, int *out)
{
    char *end = NULL;
    long  value;

    if (text == NULL || out == NULL)
    {
        return ERR_NULL;
    }

    errno = 0;
    value = strtol(text, &end, 10);

    /* No digits found, or the number was too large for a long. */
    if (end == text || errno == ERANGE)
    {
        return ERR_INVALID;
    }

    /* Allow trailing spaces only. Anything else (like ".5" or "abc") is invalid. */
    while (isspace((unsigned char)*end))
    {
        end++;
    }
    if (*end != '\0')
    {
        return ERR_INVALID;
    }

    if (value < min || value > max)
    {
        return ERR_INVALID;
    }

    *out = (int)value;
    return SUCCESS;
}

StatusCode parseDoubleInRange(const char *text, double min, double max, double *out)
{
    char  *end = NULL;
    double value;

    if (text == NULL || out == NULL)
    {
        return ERR_NULL;
    }

    errno = 0;
    value = strtod(text, &end);

    if (end == text || errno == ERANGE)
    {
        return ERR_INVALID;
    }

    while (isspace((unsigned char)*end))
    {
        end++;
    }
    if (*end != '\0')
    {
        return ERR_INVALID;
    }

    /* Reject "nan" and "inf", which strtod accepts. */
    if (!isfinite(value) || value < min || value > max)
    {
        return ERR_INVALID;
    }

    *out = value;
    return SUCCESS;
}

/* ---------- Keyboard input ---------- */

/*
 * Read one line from the keyboard into buffer and remove the newline.
 * Returns SUCCESS, ERR_INVALID (line was too long, extra part is discarded)
 * or ERR_FILE (no more input).
 */
static StatusCode readLine(char *buffer, int size)
{
    size_t length;
    int    ch;

    if (fgets(buffer, size, stdin) == NULL)
    {
        return ERR_FILE;
    }

    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n')
    {
        buffer[length - 1] = '\0';
        return SUCCESS;
    }

    /* Last line of input without a newline at the end is fine. */
    if (feof(stdin))
    {
        return SUCCESS;
    }

    /* The line was longer than the buffer: throw away the rest of it. */
    while ((ch = getchar()) != '\n' && ch != EOF)
    {
        /* discard */
    }
    return ERR_INVALID;
}

StatusCode readText(const char *prompt, char *out, int size)
{
    if (out == NULL)
    {
        return ERR_NULL;
    }
    if (size < 2)
    {
        return ERR_INVALID;
    }

    if (prompt != NULL)
    {
        printf("%s", prompt);
        fflush(stdout);
    }
    return readLine(out, size);
}

StatusCode readIntInRange(const char *prompt, int min, int max, int *out)
{
    char       buffer[INPUT_BUFFER_LEN];
    StatusCode status;

    if (out == NULL)
    {
        return ERR_NULL;
    }
    if (min > max)
    {
        return ERR_INVALID;
    }

    for (;;)
    {
        status = readText(prompt, buffer, INPUT_BUFFER_LEN);
        if (status == ERR_FILE || status == ERR_NULL)
        {
            return status;   /* input ended: stop asking */
        }

        if (status == SUCCESS)
        {
            status = parseIntInRange(buffer, min, max, out);
            if (status == SUCCESS)
            {
                return SUCCESS;
            }
        }
        printf("Invalid input. Enter a whole number from %d to %d.\n", min, max);
    }
}

StatusCode readDoubleInRange(const char *prompt, double min, double max, double *out)
{
    char       buffer[INPUT_BUFFER_LEN];
    StatusCode status;

    if (out == NULL)
    {
        return ERR_NULL;
    }
    if (min > max)
    {
        return ERR_INVALID;
    }

    for (;;)
    {
        status = readText(prompt, buffer, INPUT_BUFFER_LEN);
        if (status == ERR_FILE || status == ERR_NULL)
        {
            return status;
        }

        if (status == SUCCESS)
        {
            status = parseDoubleInRange(buffer, min, max, out);
            if (status == SUCCESS)
            {
                return SUCCESS;
            }
        }
        printf("Invalid input. Enter a number from %.2f to %.2f.\n", min, max);
    }
}
