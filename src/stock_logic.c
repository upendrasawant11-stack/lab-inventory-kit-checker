/*
 * stock_logic.c
 * Stock status decision and inventory value calculations.
 */
#include <stddef.h>

#include "stock_logic.h"

StockStatus getStockStatus(const Component *c)
{
    if (c == NULL)
    {
        return STOCK_OUT;
    }

    /* The OUT check comes first, so quantity 0 is OUT even when minStock is 0. */
    if (c->quantity <= 0)
    {
        return STOCK_OUT;
    }
    if (c->quantity <= c->minStock)
    {
        return STOCK_LOW;
    }
    return STOCK_OK;
}

double totalInventoryValue(const Inventory *inv)
{
    double total = 0.0;
    int    i;

    if (inv == NULL)
    {
        return 0.0;
    }

    for (i = 0; i < inv->count; i++)
    {
        total += (double)inv->items[i].quantity * inv->items[i].unitPrice;
    }
    return total;
}

int countLowStock(const Inventory *inv)
{
    int lowCount = 0;
    int i;

    if (inv == NULL)
    {
        return 0;
    }

    for (i = 0; i < inv->count; i++)
    {
        if (getStockStatus(&inv->items[i]) != STOCK_OK)
        {
            lowCount++;
        }
    }
    return lowCount;
}

const char *stockStatusText(StockStatus status)
{
    switch (status)
    {
        case STOCK_OK:  return "OK";
        case STOCK_LOW: return "LOW";
        case STOCK_OUT: return "OUT";
        default:        return "UNKNOWN";
    }
}
