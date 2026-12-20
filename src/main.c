/*
 * main.c
 * KitCheck: Smart Electronics Lab Inventory and Kit Availability System.
 * Only controls the flow: load data, show the menu, call the right screen, save data.
 */
#include <stdio.h>

#include "common.h"
#include "component.h"
#include "file_handler.h"
#include "report.h"
#include "ui.h"
#include "validation.h"

int main(void)
{
    Inventory  inventory;
    int        choice  = -1;
    int        skipped = 0;
    StatusCode status;

    initInventory(&inventory);

    /* Load the saved inventory. A missing file just means a fresh start. */
    status = loadInventory(&inventory, INVENTORY_FILE, &skipped);
    if (status == ERR_FILE)
    {
        printf("No saved inventory found. Starting with an empty inventory.\n");
    }
    else if (status == ERR_FORMAT)
    {
        printf("Loaded %d component(s). Warning: %d invalid line(s) in %s were skipped.\n",
               inventory.count, skipped, INVENTORY_FILE);
    }
    else
    {
        printf("Loaded %d component(s) from %s.\n", inventory.count, INVENTORY_FILE);
    }

    /* Main menu loop. It also stops if the input ends (for example Ctrl+D). */
    do
    {
        printMenu();
        if (readIntInRange("Enter choice: ", MENU_EXIT, MENU_LAST, &choice) != SUCCESS)
        {
            choice = MENU_EXIT;
        }

        switch (choice)
        {
            case MENU_ADD: uiAddComponent(&inventory);     break;
            case MENU_SEARCH: uiSearchComponent(&inventory);  break;
            case MENU_UPDATE: uiUpdateStock(&inventory);      break;
            case MENU_DELETE: uiDeleteComponent(&inventory);  break;
            case MENU_SORT: uiSortComponents(&inventory);   break;
            case MENU_CHECK_KIT: uiCheckKit(&inventory);         break;
            case MENU_LOW_STOCK: uiLowStockReport(&inventory);   break;
            case MENU_TOTAL_VALUE: uiTotalValue(&inventory);       break;
            default:                                break;
        }
    } while (choice != MENU_EXIT);

    /* Save everything before leaving. */
    status = saveInventory(&inventory, INVENTORY_FILE);
    if (status != SUCCESS)
    {
        printErrorMessage(status);
        printf("Your changes could not be saved.\n");
        return 1;
    }

    printf("Inventory saved to %s. Goodbye!\n", INVENTORY_FILE);
    return 0;
}
