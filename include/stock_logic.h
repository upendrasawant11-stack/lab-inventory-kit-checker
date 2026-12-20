/*
 * stock_logic.h
 * Stock status decision and inventory value calculations.
 */
#ifndef STOCK_LOGIC_H
#define STOCK_LOGIC_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Decide the stock status of one component (FR-07).
 *   quantity is 0                  -> STOCK_OUT
 *   quantity is 1 up to minStock   -> STOCK_LOW
 *   quantity is above minStock     -> STOCK_OK
 * A NULL pointer is treated as no stock and returns STOCK_OUT. */
StockStatus getStockStatus(const Component *c);

/* Total value of the inventory: the sum of quantity * unitPrice (FR-09).
 * Returns 0.0 for a NULL or empty inventory. */
double totalInventoryValue(const Inventory *inv);

/* Number of components that are LOW or OUT (FR-13).
 * Returns 0 for a NULL or empty inventory. */
int countLowStock(const Inventory *inv);

/* Text for display: "OK", "LOW" or "OUT" ("UNKNOWN" for any other value). */
const char *stockStatusText(StockStatus status);

#ifdef __cplusplus
}
#endif

#endif /* STOCK_LOGIC_H */
