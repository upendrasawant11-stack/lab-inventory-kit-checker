/*
 * kit_checker.c
 * Check a project's parts list (kit) against the current stock.
 */
#include <stdio.h>
#include <string.h>

#include "kit_checker.h"
#include "component.h"

#define NOT_IN_INVENTORY_TEXT "NOT IN INVENTORY"

/* Return 1 if one kit item is safe to use: its ID text ends with a null
 * character and the required quantity is in range. */
static int isUsableKitItem(const KitItem *item)
{
    if (memchr(item->componentId, '\0', ID_LEN) == NULL)
    {
        return 0;
    }
    return (item->requiredQty >= 1 && item->requiredQty <= MAX_QUANTITY) ? 1 : 0;
}

StatusCode checkKit(const Inventory *inv, const Kit *kit, KitLine *lines,
                    int *lineCount, double *totalCost, int *canBuild)
{
    int    i;
    int    index;
    int    buildable = 1;
    double cost      = 0.0;

    if (inv == NULL || kit == NULL || lines == NULL ||
        lineCount == NULL || totalCost == NULL || canBuild == NULL)
    {
        return ERR_NULL;
    }
    if (kit->count <= 0 || kit->count > MAX_KIT_ITEMS)
    {
        return ERR_INVALID;
    }

    /* Check every item first, so nothing is changed when the kit is bad. */
    for (i = 0; i < kit->count; i++)
    {
        if (!isUsableKitItem(&kit->items[i]))
        {
            return ERR_INVALID;
        }
    }

    for (i = 0; i < kit->count; i++)
    {
        const KitItem *item = &kit->items[i];
        KitLine       *line = &lines[i];

        memset(line, 0, sizeof(*line));
        snprintf(line->componentId, sizeof(line->componentId), "%s", item->componentId);
        line->required = item->requiredQty;

        index = findIndexById(inv, item->componentId);
        if (index < 0)
        {
            /* Not in the inventory: all of it is missing, but it has no price. */
            snprintf(line->name, sizeof(line->name), "%s", NOT_IN_INVENTORY_TEXT);
            line->found     = 0;
            line->available = 0;
            line->shortage  = item->requiredQty;
            line->lineCost  = 0.0;
            buildable       = 0;
        }
        else
        {
            const Component *c = &inv->items[index];

            snprintf(line->name, sizeof(line->name), "%s", c->name);
            line->found     = 1;
            line->available = c->quantity;
            line->shortage  = (line->required > line->available)
                                  ? (line->required - line->available)
                                  : 0;
            line->lineCost  = (double)line->shortage * c->unitPrice;

            if (line->shortage > 0)
            {
                buildable = 0;
            }
            cost += line->lineCost;
        }
    }

    *lineCount = kit->count;
    *totalCost = cost;
    *canBuild  = buildable;
    return SUCCESS;
}
