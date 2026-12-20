/*
 * file_handler.c
 * Save and load the inventory file and the kit list file.
 */
#include <stdio.h>
#include <string.h>

#include "file_handler.h"
#include "component.h"
#include "validation.h"

#define LINE_BUFFER_LEN   256   /* longest line we accept from a file    */
#define INVENTORY_FIELDS  6     /* id|name|type|quantity|minStock|price  */
#define KIT_FIELDS        2     /* componentId|requiredQty               */
#define FIELD_SEPARATOR   '|'

/* ---------- Helper functions (only used inside this file) ---------- */

/*
 * Read one line from the file and remove the line ending.
 * Returns  1  a line was read (it is in buffer),
 *          0  end of file,
 *         -1  the line was longer than the buffer (the rest is discarded).
 */
static int readFileLine(FILE *fp, char *buffer, int size)
{
    size_t length;
    int    ch;

    if (fgets(buffer, size, fp) == NULL)
    {
        return 0;
    }

    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n')
    {
        buffer[length - 1] = '\0';
        length--;
    }
    else if (!feof(fp))
    {
        /* No newline and not at the end of the file: the line is too long. */
        while ((ch = fgetc(fp)) != '\n' && ch != EOF)
        {
            /* discard */
        }
        return -1;
    }

    /* Files made on Windows end lines with "\r\n". Remove the '\r' too. */
    if (length > 0 && buffer[length - 1] == '\r')
    {
        buffer[length - 1] = '\0';
    }
    return 1;
}

/* Return 1 for a blank line or a comment line (starts with '#'). */
static int isBlankOrComment(const char *line)
{
    while (*line == ' ' || *line == '\t')
    {
        line++;
    }
    return (*line == '\0' || *line == '#') ? 1 : 0;
}

/*
 * Split line in place at every '|' and store the start of each field.
 * Returns the number of fields, or -1 if there are more than maxFields.
 */
static int splitFields(char *line, char *fields[], int maxFields)
{
    int   count = 0;
    char *p     = line;

    fields[count++] = p;
    while ((p = strchr(p, FIELD_SEPARATOR)) != NULL)
    {
        if (count >= maxFields)
        {
            return -1;
        }
        *p = '\0';
        p++;
        fields[count++] = p;
    }
    return count;
}

/* Turn one inventory line into a Component. Returns SUCCESS or ERR_FORMAT. */
static StatusCode parseComponentLine(char *line, Component *out)
{
    char *fields[INVENTORY_FIELDS];
    int   type = 0;

    if (splitFields(line, fields, INVENTORY_FIELDS) != INVENTORY_FIELDS)
    {
        return ERR_FORMAT;
    }
    if (!isValidId(fields[0]) || !isValidName(fields[1]))
    {
        return ERR_FORMAT;
    }

    memset(out, 0, sizeof(*out));
    snprintf(out->id, sizeof(out->id), "%s", fields[0]);
    snprintf(out->name, sizeof(out->name), "%s", fields[1]);

    if (parseIntInRange(fields[2], 0, TYPE_COUNT - 1, &type) != SUCCESS ||
        parseIntInRange(fields[3], 0, MAX_QUANTITY, &out->quantity) != SUCCESS ||
        parseIntInRange(fields[4], 0, MAX_QUANTITY, &out->minStock) != SUCCESS ||
        parseDoubleInRange(fields[5], MIN_PRICE, MAX_PRICE, &out->unitPrice) != SUCCESS)
    {
        return ERR_FORMAT;
    }

    out->type = (ComponentType)type;
    return SUCCESS;
}

/* Turn one kit line into a KitItem. Returns SUCCESS or ERR_FORMAT. */
static StatusCode parseKitLine(char *line, KitItem *out)
{
    char *fields[KIT_FIELDS];

    if (splitFields(line, fields, KIT_FIELDS) != KIT_FIELDS)
    {
        return ERR_FORMAT;
    }
    if (!isValidId(fields[0]))
    {
        return ERR_FORMAT;
    }
    if (parseIntInRange(fields[1], 1, MAX_QUANTITY, &out->requiredQty) != SUCCESS)
    {
        return ERR_FORMAT;
    }

    snprintf(out->componentId, sizeof(out->componentId), "%s", fields[0]);
    return SUCCESS;
}

/* ---------- Public functions ---------- */

StatusCode saveInventory(const Inventory *inv, const char *path)
{
    FILE *fp;
    int   i;

    if (inv == NULL || path == NULL)
    {
        return ERR_NULL;
    }

    fp = fopen(path, "w");
    if (fp == NULL)
    {
        return ERR_FILE;
    }

    if (fprintf(fp, "# id|name|type|quantity|minStock|unitPrice\n"
                    "# type: 0 RESISTOR, 1 CAPACITOR, 2 IC, 3 SENSOR, 4 MODULE, 5 OTHER\n") < 0)
    {
        fclose(fp);
        return ERR_FILE;
    }

    for (i = 0; i < inv->count; i++)
    {
        const Component *c = &inv->items[i];

        if (fprintf(fp, "%s|%s|%d|%d|%d|%.2f\n",
                    c->id, c->name, (int)c->type,
                    c->quantity, c->minStock, c->unitPrice) < 0)
        {
            fclose(fp);
            return ERR_FILE;
        }
    }

    /* fclose can fail too (for example, when the disk is full). */
    if (fclose(fp) != 0)
    {
        return ERR_FILE;
    }
    return SUCCESS;
}

StatusCode loadInventory(Inventory *inv, const char *path, int *skipped)
{
    FILE      *fp;
    char       line[LINE_BUFFER_LEN];
    Component  c;
    int        skipCount = 0;
    int        result;
    int        readFailed;

    if (inv == NULL || path == NULL)
    {
        return ERR_NULL;
    }

    initInventory(inv);
    if (skipped != NULL)
    {
        *skipped = 0;
    }

    fp = fopen(path, "r");
    if (fp == NULL)
    {
        return ERR_FILE;
    }

    while ((result = readFileLine(fp, line, LINE_BUFFER_LEN)) != 0)
    {
        if (result < 0)
        {
            skipCount++;                 /* line too long */
            continue;
        }
        if (isBlankOrComment(line))
        {
            continue;
        }
        if (parseComponentLine(line, &c) != SUCCESS ||
            addComponent(inv, &c) != SUCCESS)
        {
            skipCount++;                 /* bad value, duplicate ID or full */
        }
    }

    readFailed = ferror(fp);
    fclose(fp);

    if (skipped != NULL)
    {
        *skipped = skipCount;
    }
    if (readFailed)
    {
        return ERR_FILE;
    }
    return (skipCount > 0) ? ERR_FORMAT : SUCCESS;
}

StatusCode loadKit(Kit *kit, const char *path, int *skipped)
{
    FILE    *fp;
    char     line[LINE_BUFFER_LEN];
    KitItem  item;
    int      skipCount = 0;
    int      result;
    int      readFailed;

    if (kit == NULL || path == NULL)
    {
        return ERR_NULL;
    }

    memset(kit, 0, sizeof(*kit));
    if (skipped != NULL)
    {
        *skipped = 0;
    }

    fp = fopen(path, "r");
    if (fp == NULL)
    {
        return ERR_FILE;
    }

    while ((result = readFileLine(fp, line, LINE_BUFFER_LEN)) != 0)
    {
        if (result < 0)
        {
            skipCount++;
            continue;
        }
        if (isBlankOrComment(line))
        {
            continue;
        }
        if (parseKitLine(line, &item) != SUCCESS || kit->count >= MAX_KIT_ITEMS)
        {
            skipCount++;
            continue;
        }
        kit->items[kit->count] = item;
        kit->count++;
    }

    readFailed = ferror(fp);
    fclose(fp);

    if (skipped != NULL)
    {
        *skipped = skipCount;
    }
    if (readFailed)
    {
        return ERR_FILE;
    }
    return (skipCount > 0) ? ERR_FORMAT : SUCCESS;
}
