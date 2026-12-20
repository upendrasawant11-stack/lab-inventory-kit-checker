/*
 * kit_checker.h
 * Check a project's parts list (kit) against the current stock.
 */
#ifndef KIT_CHECKER_H
#define KIT_CHECKER_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Compare every line of the kit with the inventory (FR-10, FR-11).
 *
 * lines must have room for MAX_KIT_ITEMS entries. For each kit item it gets
 * one result line with the required quantity, the quantity in stock, the
 * shortage and the cost of buying the shortage.
 *
 * A kit item whose ID is not in the inventory gets found = 0 and the name
 * "NOT IN INVENTORY". Its whole quantity counts as a shortage, but it has no
 * price, so its cost is not added to *totalCost.
 *
 * On SUCCESS:
 *   *lineCount = number of result lines (same as kit->count)
 *   *totalCost = cost to buy all missing parts that have a known price
 *   *canBuild  = 1 only if every item is found and has no shortage, else 0
 *
 * Returns SUCCESS, ERR_NULL (any NULL argument) or ERR_INVALID (empty kit,
 * more than MAX_KIT_ITEMS items, or a bad ID or required quantity).
 * On an error the output values are left unchanged. */
StatusCode checkKit(const Inventory *inv, const Kit *kit, KitLine *lines,
                    int *lineCount, double *totalCost, int *canBuild);

#ifdef __cplusplus
}
#endif

#endif /* KIT_CHECKER_H */
