/*
 * ui.h
 * Text menu and the screens for each menu choice.
 * Each function asks the user for input, calls the other modules, and shows the result.
 */
#ifndef UI_H
#define UI_H

#include "common.h"

/* Choices in the main menu. MENU_LAST is the highest choice number. */
typedef enum
{
    MENU_EXIT = 0,
    MENU_ADD,
    MENU_SEARCH,
    MENU_UPDATE,
    MENU_DELETE,
    MENU_SORT,
    MENU_CHECK_KIT,
    MENU_LOW_STOCK,
    MENU_TOTAL_VALUE,
    MENU_LAST = MENU_TOTAL_VALUE
} MenuChoice;

/* Show the main menu. */
void printMenu(void);

/* Menu choice 1: ask for the details of a new component and add it. */
void uiAddComponent(Inventory *inv);

/* Menu choice 2: ask for a name or ID and show the matching components. */
void uiSearchComponent(const Inventory *inv);

/* Menu choice 3: change the quantity or price of a component. */
void uiUpdateStock(Inventory *inv);

/* Menu choice 4: delete a component after asking for confirmation. */
void uiDeleteComponent(Inventory *inv);

/* Menu choice 5: sort the components and show the table. */
void uiSortComponents(Inventory *inv);

/* Menu choice 6: load a project kit list, check it against stock and show the result. */
void uiCheckKit(const Inventory *inv);

/* Menu choice 7: show the low-stock report. */
void uiLowStockReport(const Inventory *inv);

/* Menu choice 8: show the number of components and the total inventory value. */
void uiTotalValue(const Inventory *inv);

#endif /* UI_H */
