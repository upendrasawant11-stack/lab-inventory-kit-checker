/*
 * component.h
 * Add, find, search, update, delete and sort component records.
 */
#ifndef COMPONENT_H
#define COMPONENT_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Sort directions for sortByQuantity and sortByPrice. */
#define SORT_ASCENDING   1
#define SORT_DESCENDING  0

/* Make an empty inventory (count = 0).
 * Returns SUCCESS or ERR_NULL. */
StatusCode initInventory(Inventory *inv);

/* Add a new record (FR-01, FR-02, FR-03). All fields are validated.
 * Returns SUCCESS, ERR_NULL, ERR_INVALID, ERR_DUPLICATE (ID already used,
 * letter case is ignored) or ERR_FULL. */
StatusCode addComponent(Inventory *inv, const Component *c);

/* Find a record by ID, ignoring letter case (FR-04).
 * Returns the index (0 or more), or -1 if not found or an argument is NULL. */
int findIndexById(const Inventory *inv, const char *id);

/* Find all records whose name contains keyword, ignoring letter case (FR-04).
 * matches must have room for MAX_COMPONENTS ints. It receives the indexes of
 * the matching records and *matchCount receives how many were found.
 * Returns SUCCESS, ERR_NULL, ERR_INVALID (blank or too long keyword)
 * or ERR_NOT_FOUND (no record matches, *matchCount is 0). */
StatusCode searchByName(const Inventory *inv, const char *keyword,
                        int *matches, int *matchCount);

/* Change the stock quantity of one record (FR-05).
 * Returns SUCCESS, ERR_NULL, ERR_INVALID or ERR_NOT_FOUND. */
StatusCode updateQuantity(Inventory *inv, const char *id, int newQty);

/* Change the unit price of one record (FR-05).
 * Returns SUCCESS, ERR_NULL, ERR_INVALID or ERR_NOT_FOUND. */
StatusCode updatePrice(Inventory *inv, const char *id, double newPrice);

/* Delete one record. The records after it move up one place (FR-06).
 * Returns SUCCESS, ERR_NULL or ERR_NOT_FOUND. */
StatusCode deleteComponent(Inventory *inv, const char *id);

/* Sort by quantity (FR-08). ascending = SORT_ASCENDING (low to high) or SORT_DESCENDING.
 * Records with equal quantity keep their order. Returns SUCCESS or ERR_NULL. */
StatusCode sortByQuantity(Inventory *inv, int ascending);

/* Sort by unit price (FR-08). Same rules as sortByQuantity. */
StatusCode sortByPrice(Inventory *inv, int ascending);

#ifdef __cplusplus
}
#endif

#endif /* COMPONENT_H */
