/*
 * ui.c
 * Text menu and the screens for each menu choice.
 */
#include <stdio.h>
#include <string.h>

#include "ui.h"
#include "component.h"
#include "file_handler.h"
#include "kit_checker.h"
#include "report.h"
#include "stock_logic.h"
#include "validation.h"

#define DEFAULT_KIT_FILE "data/kit_list.txt"

/* Choices in the Sort screen. */
typedef enum
{
    SORT_QUANTITY_ASCENDING = 1,
    SORT_QUANTITY_DESCENDING,
    SORT_PRICE_ASCENDING,
    SORT_PRICE_DESCENDING
} SortChoice;

/* Choices in the Update screen. */
typedef enum
{
    UPDATE_QUANTITY = 1,
    UPDATE_PRICE
} UpdateChoice;

/* Answers to a yes/no question. */
#define ANSWER_NO   0
#define ANSWER_YES  1

/* A function that checks a piece of text (like isValidId). */
typedef int (*TextValidator)(const char *text);

/* ---------- Helper functions (only used inside this file) ---------- */

/*
 * Keep asking until the text passes isValid.
 * Returns SUCCESS, or ERR_FILE / ERR_NULL if no more input can be read.
 */
static StatusCode askValidText(const char *prompt, char *out, int size,
                               TextValidator isValid, const char *errorMessage)
{
    StatusCode status;

    for (;;)
    {
        status = readText(prompt, out, size);
        if (status == ERR_FILE || status == ERR_NULL)
        {
            return status;
        }
        if (status == SUCCESS && isValid(out))
        {
            return SUCCESS;
        }
        printf("%s\n", errorMessage);
    }
}

/* Print the list of component types with their numbers. */
static void printTypeChoices(void)
{
    int t;

    printf("Component types:\n");
    for (t = 0; t < TYPE_COUNT; t++)
    {
        printf("  %d = %s\n", t, componentTypeText((ComponentType)t));
    }
}

/* ---------- Public functions ---------- */

void printMenu(void)
{
    printf("\n===== KitCheck: Lab Inventory =====\n");
    printf("1. Add component\n");
    printf("2. Search component\n");
    printf("3. Update stock\n");
    printf("4. Delete component\n");
    printf("5. Sort components\n");
    printf("6. Check project kit\n");
    printf("7. Low-stock report\n");
    printf("8. Total inventory value\n");
    printf("0. Save and exit\n");
}

void uiAddComponent(Inventory *inv)
{
    Component  c;
    int        type = 0;
    StatusCode status;

    memset(&c, 0, sizeof(c));
    printf("\n--- Add Component ---\n");

    if (askValidText("Enter component ID (3-10 letters or digits): ",
                     c.id, ID_LEN, isValidId,
                     "ID must be 3 to 10 letters or digits.") != SUCCESS)
    {
        return;
    }

    /* Stop early if the ID is already used. */
    if (findIndexById(inv, c.id) >= 0)
    {
        printErrorMessage(ERR_DUPLICATE);
        return;
    }

    if (askValidText("Enter component name: ", c.name, NAME_LEN, isValidName,
                     "Name must be 1 to 29 characters and must not contain '|'.") != SUCCESS)
    {
        return;
    }

    printTypeChoices();
    if (readIntInRange("Enter type number: ", 0, TYPE_COUNT - 1, &type) != SUCCESS)
    {
        return;
    }
    c.type = (ComponentType)type;

    if (readIntInRange("Enter quantity: ", 0, MAX_QUANTITY, &c.quantity) != SUCCESS ||
        readIntInRange("Enter minimum stock level: ", 0, MAX_QUANTITY, &c.minStock) != SUCCESS ||
        readDoubleInRange("Enter unit price (Rs): ", MIN_PRICE, MAX_PRICE, &c.unitPrice) != SUCCESS)
    {
        return;
    }

    status = addComponent(inv, &c);
    if (status == SUCCESS)
    {
        printf("Component %s added successfully.\n", c.id);
    }
    else
    {
        printErrorMessage(status);
    }
}

void uiSearchComponent(const Inventory *inv)
{
    char       keyword[NAME_LEN];
    int        matches[MAX_COMPONENTS];
    int        matchCount = 0;
    int        index;
    int        i;
    StatusCode status;

    printf("\n--- Search Component ---\n");
    if (inv->count == 0)
    {
        printf("The inventory is empty.\n");
        return;
    }

    if (askValidText("Enter component name or ID: ", keyword, NAME_LEN, isValidName,
                     "Enter 1 to 29 characters.") != SUCCESS)
    {
        return;
    }

    /* An exact ID match is shown first. */
    index = findIndexById(inv, keyword);
    if (index >= 0)
    {
        printf("\n");
        printComponent(&inv->items[index]);
        return;
    }

    status = searchByName(inv, keyword, matches, &matchCount);
    if (status != SUCCESS)
    {
        printErrorMessage(status);
        return;
    }

    printf("\nFound %d match(es):\n", matchCount);
    for (i = 0; i < matchCount; i++)
    {
        printf("\n");
        printComponent(&inv->items[matches[i]]);
    }
}

void uiUpdateStock(Inventory *inv)
{
    char       id[ID_LEN];
    int        index;
    int        choice = 0;
    int        newQty = 0;
    double     newPrice = 0.0;
    StatusCode status;

    printf("\n--- Update Stock ---\n");
    if (askValidText("Enter component ID: ", id, ID_LEN, isValidId,
                     "ID must be 3 to 10 letters or digits.") != SUCCESS)
    {
        return;
    }

    index = findIndexById(inv, id);
    if (index < 0)
    {
        printErrorMessage(ERR_NOT_FOUND);
        return;
    }

    printComponent(&inv->items[index]);
    printf("\n1. Change quantity\n2. Change price\n");
    if (readIntInRange("Enter choice: ", UPDATE_QUANTITY, UPDATE_PRICE, &choice) != SUCCESS)
    {
        return;
    }

    if (choice == UPDATE_QUANTITY)
    {
        if (readIntInRange("Enter new quantity: ", 0, MAX_QUANTITY, &newQty) != SUCCESS)
        {
            return;
        }
        status = updateQuantity(inv, id, newQty);
    }
    else
    {
        if (readDoubleInRange("Enter new unit price (Rs): ", MIN_PRICE, MAX_PRICE,
                              &newPrice) != SUCCESS)
        {
            return;
        }
        status = updatePrice(inv, id, newPrice);
    }

    if (status == SUCCESS)
    {
        printf("\nUpdated successfully.\n");
        printComponent(&inv->items[index]);
    }
    else
    {
        printErrorMessage(status);
    }
}

void uiDeleteComponent(Inventory *inv)
{
    char       id[ID_LEN];
    int        index;
    int        confirm = 0;
    StatusCode status;

    printf("\n--- Delete Component ---\n");
    if (askValidText("Enter component ID: ", id, ID_LEN, isValidId,
                     "ID must be 3 to 10 letters or digits.") != SUCCESS)
    {
        return;
    }

    index = findIndexById(inv, id);
    if (index < 0)
    {
        printErrorMessage(ERR_NOT_FOUND);
        return;
    }

    printComponent(&inv->items[index]);
    if (readIntInRange("Delete this component? (1 = yes, 0 = no): ", ANSWER_NO, ANSWER_YES,
                       &confirm) != SUCCESS)
    {
        return;
    }
    if (confirm == ANSWER_NO)
    {
        printf("Delete cancelled.\n");
        return;
    }

    status = deleteComponent(inv, id);
    if (status == SUCCESS)
    {
        printf("Component deleted.\n");
    }
    else
    {
        printErrorMessage(status);
    }
}

void uiSortComponents(Inventory *inv)
{
    int choice = 0;

    printf("\n--- Sort Components ---\n");
    if (inv->count == 0)
    {
        printf("The inventory is empty.\n");
        return;
    }

    printf("1. Quantity, low to high\n");
    printf("2. Quantity, high to low\n");
    printf("3. Price, low to high\n");
    printf("4. Price, high to low\n");
    if (readIntInRange("Enter choice: ", SORT_QUANTITY_ASCENDING, SORT_PRICE_DESCENDING,
                       &choice) != SUCCESS)
    {
        return;
    }

    switch (choice)
    {
        case SORT_QUANTITY_ASCENDING:  sortByQuantity(inv, SORT_ASCENDING);  break;
        case SORT_QUANTITY_DESCENDING: sortByQuantity(inv, SORT_DESCENDING); break;
        case SORT_PRICE_ASCENDING:     sortByPrice(inv, SORT_ASCENDING);     break;
        default:                       sortByPrice(inv, SORT_DESCENDING);    break;
    }

    printf("\n");
    printInventoryTable(inv);
}

void uiCheckKit(const Inventory *inv)
{
    char       path[INPUT_BUFFER_LEN];
    Kit        kit;
    KitLine    lines[MAX_KIT_ITEMS];
    int        lineCount = 0;
    double     totalCost = 0.0;
    int        canBuild  = 0;
    int        skipped   = 0;
    StatusCode status;

    printf("\n--- Check Project Kit ---\n");
    status = readText("Enter kit file name (press Enter for " DEFAULT_KIT_FILE "): ",
                      path, INPUT_BUFFER_LEN);
    if (status == ERR_FILE || status == ERR_NULL)
    {
        return;
    }
    if (status == ERR_INVALID)
    {
        printf("The file name is too long.\n");
        return;
    }
    if (path[0] == '\0')
    {
        snprintf(path, sizeof(path), "%s", DEFAULT_KIT_FILE);
    }

    status = loadKit(&kit, path, &skipped);
    if (status == ERR_FILE)
    {
        printErrorMessage(ERR_FILE);
        return;
    }
    if (status == ERR_FORMAT)
    {
        printf("Warning: %d invalid line(s) in the kit file were skipped.\n", skipped);
    }

    status = checkKit(inv, &kit, lines, &lineCount, &totalCost, &canBuild);
    if (status == ERR_INVALID)
    {
        printf("The kit file has no valid items.\n");
        return;
    }
    if (status != SUCCESS)
    {
        printErrorMessage(status);
        return;
    }

    printf("\n");
    printKitReport(lines, lineCount, totalCost, canBuild);
}

void uiLowStockReport(const Inventory *inv)
{
    printf("\n");
    printLowStockReport(inv);
}

void uiTotalValue(const Inventory *inv)
{
    printf("\n--- Total Inventory Value ---\n");
    printf("Components in inventory: %d\n", inv->count);
    printf("Total value            : Rs %.2f\n", totalInventoryValue(inv));
}
