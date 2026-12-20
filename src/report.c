/*
 * report.c
 * Print records, tables and reports on the screen.
 */
#include <stdio.h>

#include "report.h"
#include "stock_logic.h"

#define KIT_STATUS_LEN 40   /* size of the status text of one kit row */

/* Names of the component types, in the same order as the ComponentType enum. */
static const char *const TYPE_NAMES[TYPE_COUNT] =
{
    "RESISTOR",
    "CAPACITOR",
    "IC",
    "SENSOR",
    "MODULE",
    "OTHER"
};

/* Print the header line of a component table. */
static void printTableHeader(void)
{
    printf("%-10s %-29s %-10s %5s %5s %10s  %s\n",
           "ID", "Name", "Type", "Qty", "Min", "Price (Rs)", "Status");
    printf("---------------------------------------------------------"
           "--------------------------\n");
}

/* Print one component as a table row. */
static void printTableRow(const Component *c)
{
    printf("%-10s %-29s %-10s %5d %5d %10.2f  %s\n",
           c->id, c->name, componentTypeText(c->type),
           c->quantity, c->minStock, c->unitPrice,
           stockStatusText(getStockStatus(c)));
}

const char *componentTypeText(ComponentType type)
{
    if ((int)type < 0 || (int)type >= TYPE_COUNT)
    {
        return "UNKNOWN";
    }
    return TYPE_NAMES[type];
}

const char *statusCodeMessage(StatusCode code)
{
    switch (code)
    {
        case SUCCESS:       return "Done.";
        case ERR_NULL:      return "Internal error: missing data.";
        case ERR_INVALID:   return "Invalid input.";
        case ERR_DUPLICATE: return "A component with this ID already exists.";
        case ERR_NOT_FOUND: return "Component not found.";
        case ERR_FULL:      return "Inventory is full.";
        case ERR_FILE:      return "Could not open or use the file.";
        case ERR_FORMAT:    return "Some lines in the file were invalid and were skipped.";
        default:            return "Unknown error.";
    }
}

void printErrorMessage(StatusCode code)
{
    printf("Error: %s\n", statusCodeMessage(code));
}

void printComponent(const Component *c)
{
    if (c == NULL)
    {
        return;
    }

    printf("--- Component Details ---\n");
    printf("ID       : %s\n", c->id);
    printf("Name     : %s\n", c->name);
    printf("Type     : %s\n", componentTypeText(c->type));
    printf("Quantity : %d\n", c->quantity);
    printf("Min Stock: %d\n", c->minStock);
    printf("Price    : Rs %.2f\n", c->unitPrice);
    printf("Status   : %s\n", stockStatusText(getStockStatus(c)));
}

void printInventoryTable(const Inventory *inv)
{
    int i;

    if (inv == NULL || inv->count == 0)
    {
        printf("No components in the inventory.\n");
        return;
    }

    printTableHeader();
    for (i = 0; i < inv->count; i++)
    {
        printTableRow(&inv->items[i]);
    }
    printf("Total records: %d\n", inv->count);
}

void printLowStockReport(const Inventory *inv)
{
    int i;
    int lowCount;

    printf("--- Low-Stock Report ---\n");

    if (inv == NULL || inv->count == 0)
    {
        printf("No components in the inventory.\n");
        return;
    }

    lowCount = countLowStock(inv);
    if (lowCount == 0)
    {
        printf("All components are sufficiently stocked.\n");
        return;
    }

    printTableHeader();
    for (i = 0; i < inv->count; i++)
    {
        if (getStockStatus(&inv->items[i]) != STOCK_OK)
        {
            printTableRow(&inv->items[i]);
        }
    }
    printf("%d component(s) need restocking.\n", lowCount);
}

void printKitReport(const KitLine *lines, int count, double totalCost, int canBuild)
{
    int  i;
    int  anyNotFound = 0;
    char status[KIT_STATUS_LEN];

    if (lines == NULL || count <= 0)
    {
        printf("No kit items to show.\n");
        return;
    }

    printf("--- Project Kit Check ---\n");
    printf("%-10s %-29s %5s %5s  %s\n", "ID", "Component", "Need", "Have", "Status");
    printf("-------------------------------------------------------------------\n");

    for (i = 0; i < count; i++)
    {
        if (!lines[i].found)
        {
            snprintf(status, sizeof(status), "NOT IN INVENTORY");
            anyNotFound = 1;
        }
        else if (lines[i].shortage > 0)
        {
            snprintf(status, sizeof(status), "SHORT by %d", lines[i].shortage);
        }
        else
        {
            snprintf(status, sizeof(status), "OK");
        }

        printf("%-10s %-29s %5d %5d  %s\n",
               lines[i].componentId, lines[i].name,
               lines[i].required, lines[i].available, status);
    }

    printf("\n");
    if (canBuild)
    {
        printf("Kit can be built with the current stock.\n");
    }
    else
    {
        printf("Kit cannot be built with the current stock.\n");
    }
    printf("Cost to buy missing parts: Rs %.2f\n", totalCost);

    if (anyNotFound)
    {
        printf("Note: parts that are not in the inventory have no price, "
               "so they are not in this cost.\n");
    }
}
