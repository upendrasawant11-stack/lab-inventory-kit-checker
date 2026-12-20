/*
 * file_handler.h
 * Save and load the inventory file and the kit list file.
 *
 * File format: one record per line, fields separated by '|'.
 * Blank lines and lines starting with '#' are ignored.
 *   inventory: id|name|type|quantity|minStock|unitPrice
 *   kit list : componentId|requiredQty
 */
#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Write all records to path (FR-12). Replaces the old file.
 * Returns SUCCESS, ERR_NULL or ERR_FILE. */
StatusCode saveInventory(const Inventory *inv, const char *path);

/* Read records from path into inv. The inventory is emptied first (FR-12).
 * Every line is validated. A bad line (wrong number of fields, bad value,
 * duplicate ID, or too long) is skipped and counted.
 * *skipped may be NULL. Otherwise it receives the number of skipped lines.
 * Returns SUCCESS (all lines fine), ERR_FORMAT (some lines were skipped, the
 * good ones are still loaded), ERR_FILE (file missing or unreadable) or ERR_NULL. */
StatusCode loadInventory(Inventory *inv, const char *path, int *skipped);

/* Read a kit list from path into kit. Same rules and return codes as
 * loadInventory. Lines beyond MAX_KIT_ITEMS are skipped. */
StatusCode loadKit(Kit *kit, const char *path, int *skipped);

#ifdef __cplusplus
}
#endif

#endif /* FILE_HANDLER_H */
