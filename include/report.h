/*
 * report.h
 * Print records, tables and reports on the screen.
 */
#ifndef REPORT_H
#define REPORT_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Text for a component type, for example "RESISTOR" ("UNKNOWN" if out of range). */
const char *componentTypeText(ComponentType type);

/* Plain message for a status code, for example "Component not found." */
const char *statusCodeMessage(StatusCode code);

/* Print "Error: <message>" for a status code. */
void printErrorMessage(StatusCode code);

/* Print one record as a block of lines (the search result). */
void printComponent(const Component *c);

/* Print every record as a table. */
void printInventoryTable(const Inventory *inv);

/* Print only the LOW and OUT records, with a count (FR-13). */
void printLowStockReport(const Inventory *inv);

/* Print the kit check result: one row per kit item, the verdict and the
 * cost of the missing parts (FR-10, FR-11). */
void printKitReport(const KitLine *lines, int count, double totalCost, int canBuild);

#ifdef __cplusplus
}
#endif

#endif /* REPORT_H */
