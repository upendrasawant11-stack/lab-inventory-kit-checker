/*
 * component.c
 * Add, find, search, update, delete and sort component records.
 */
#include <ctype.h>
#include <string.h>

#include "component.h"
#include "validation.h"

/* Function type used by the sorting code to compare two records. */
typedef int (*CompareFunc)(const Component *a, const Component *b);

/* ---------- Helper functions (only used inside this file) ---------- */

/* Return 1 if two strings are equal when letter case is ignored. */
static int equalsIgnoreCase(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0')
    {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
        {
            return 0;
        }
        a++;
        b++;
    }
    return (*a == '\0' && *b == '\0') ? 1 : 0;
}

/* Return 1 if text contains keyword when letter case is ignored. */
static int containsIgnoreCase(const char *text, const char *keyword)
{
    size_t textLen = strlen(text);
    size_t keyLen  = strlen(keyword);
    size_t start;
    size_t k;

    if (keyLen > textLen)
    {
        return 0;
    }

    for (start = 0; start + keyLen <= textLen; start++)
    {
        for (k = 0; k < keyLen; k++)
        {
            if (tolower((unsigned char)text[start + k]) !=
                tolower((unsigned char)keyword[k]))
            {
                break;
            }
        }
        if (k == keyLen)
        {
            return 1;
        }
    }
    return 0;
}

/* Return 1 if every field of the record is valid. The text fields must also
 * end with a null character inside their arrays, or strlen could run past them. */
static int isValidComponent(const Component *c)
{
    if (memchr(c->id, '\0', ID_LEN) == NULL ||
        memchr(c->name, '\0', NAME_LEN) == NULL)
    {
        return 0;
    }

    return isValidId(c->id) &&
           isValidName(c->name) &&
           isValidType((int)c->type) &&
           isValidQuantity(c->quantity) &&
           isValidQuantity(c->minStock) &&
           isValidPrice(c->unitPrice);
}

static int compareQuantity(const Component *a, const Component *b)
{
    return (a->quantity > b->quantity) - (a->quantity < b->quantity);
}

static int comparePrice(const Component *a, const Component *b)
{
    return (a->unitPrice > b->unitPrice) - (a->unitPrice < b->unitPrice);
}

/* Insertion sort. It keeps records with equal keys in their original order. */
static StatusCode sortInventory(Inventory *inv, CompareFunc compare, int ascending)
{
    int       i;
    int       j;
    int       order;
    int       mustShift;
    Component key;

    if (inv == NULL || compare == NULL)
    {
        return ERR_NULL;
    }

    for (i = 1; i < inv->count; i++)
    {
        key = inv->items[i];
        j = i - 1;

        while (j >= 0)
        {
            order = compare(&inv->items[j], &key);
            mustShift = ascending ? (order > 0) : (order < 0);
            if (!mustShift)
            {
                break;
            }
            inv->items[j + 1] = inv->items[j];
            j--;
        }
        inv->items[j + 1] = key;
    }
    return SUCCESS;
}

/* ---------- Public functions ---------- */

StatusCode initInventory(Inventory *inv)
{
    if (inv == NULL)
    {
        return ERR_NULL;
    }
    memset(inv, 0, sizeof(*inv));
    return SUCCESS;
}

StatusCode addComponent(Inventory *inv, const Component *c)
{
    if (inv == NULL || c == NULL)
    {
        return ERR_NULL;
    }
    if (!isValidComponent(c))
    {
        return ERR_INVALID;
    }
    if (findIndexById(inv, c->id) >= 0)
    {
        return ERR_DUPLICATE;
    }
    if (inv->count >= MAX_COMPONENTS)
    {
        return ERR_FULL;
    }

    inv->items[inv->count] = *c;
    inv->count++;
    return SUCCESS;
}

int findIndexById(const Inventory *inv, const char *id)
{
    int i;

    if (inv == NULL || id == NULL)
    {
        return -1;
    }

    for (i = 0; i < inv->count; i++)
    {
        if (equalsIgnoreCase(inv->items[i].id, id))
        {
            return i;
        }
    }
    return -1;
}

StatusCode searchByName(const Inventory *inv, const char *keyword,
                        int *matches, int *matchCount)
{
    int i;

    if (inv == NULL || keyword == NULL || matches == NULL || matchCount == NULL)
    {
        return ERR_NULL;
    }

    *matchCount = 0;

    /* A keyword follows the same rules as a name: not blank, not too long. */
    if (!isValidName(keyword))
    {
        return ERR_INVALID;
    }

    for (i = 0; i < inv->count; i++)
    {
        if (containsIgnoreCase(inv->items[i].name, keyword))
        {
            matches[*matchCount] = i;
            (*matchCount)++;
        }
    }

    return (*matchCount > 0) ? SUCCESS : ERR_NOT_FOUND;
}

StatusCode updateQuantity(Inventory *inv, const char *id, int newQty)
{
    int index;

    if (inv == NULL || id == NULL)
    {
        return ERR_NULL;
    }
    if (!isValidQuantity(newQty))
    {
        return ERR_INVALID;
    }

    index = findIndexById(inv, id);
    if (index < 0)
    {
        return ERR_NOT_FOUND;
    }

    inv->items[index].quantity = newQty;
    return SUCCESS;
}

StatusCode updatePrice(Inventory *inv, const char *id, double newPrice)
{
    int index;

    if (inv == NULL || id == NULL)
    {
        return ERR_NULL;
    }
    if (!isValidPrice(newPrice))
    {
        return ERR_INVALID;
    }

    index = findIndexById(inv, id);
    if (index < 0)
    {
        return ERR_NOT_FOUND;
    }

    inv->items[index].unitPrice = newPrice;
    return SUCCESS;
}

StatusCode deleteComponent(Inventory *inv, const char *id)
{
    int index;
    int i;

    if (inv == NULL || id == NULL)
    {
        return ERR_NULL;
    }

    index = findIndexById(inv, id);
    if (index < 0)
    {
        return ERR_NOT_FOUND;
    }

    /* Move every record after the deleted one up by one place. */
    for (i = index; i < inv->count - 1; i++)
    {
        inv->items[i] = inv->items[i + 1];
    }
    inv->count--;
    return SUCCESS;
}

StatusCode sortByQuantity(Inventory *inv, int ascending)
{
    return sortInventory(inv, compareQuantity, ascending);
}

StatusCode sortByPrice(Inventory *inv, int ascending)
{
    return sortInventory(inv, comparePrice, ascending);
}
