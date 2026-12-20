/*
 * common.h
 * Shared constants, enumerations and structures for KitCheck.
 */
#ifndef COMMON_H
#define COMMON_H

/* ---------- Constants ---------- */
#define MAX_COMPONENTS    100       /* maximum records in the inventory      */
#define MAX_KIT_ITEMS     30        /* maximum lines in one kit list         */
#define ID_LEN            11        /* ID buffer size (10 characters + null) */
#define NAME_LEN          30        /* name buffer size (29 chars + null)    */
#define MIN_ID_CHARS      3         /* shortest allowed component ID         */
#define MAX_QUANTITY      10000     /* highest allowed quantity              */
#define MIN_PRICE         0.01      /* lowest allowed unit price             */
#define MAX_PRICE         100000.00 /* highest allowed unit price            */
#define INPUT_BUFFER_LEN  100       /* size of the line-input buffer         */
#define INVENTORY_FILE    "data/components.txt"

/* ---------- Enumerations ---------- */

/* Category of an electronic component. TYPE_COUNT is the number of types. */
typedef enum
{
    TYPE_RESISTOR = 0,
    TYPE_CAPACITOR,
    TYPE_IC,
    TYPE_SENSOR,
    TYPE_MODULE,
    TYPE_OTHER,
    TYPE_COUNT
} ComponentType;

/* Result of the stock decision for one component. */
typedef enum
{
    STOCK_OK = 0,
    STOCK_LOW,
    STOCK_OUT
} StockStatus;

/* Result of every operation that can fail. */
typedef enum
{
    SUCCESS = 0,
    ERR_NULL,        /* a NULL pointer was passed               */
    ERR_INVALID,     /* input failed validation                 */
    ERR_DUPLICATE,   /* component ID already exists             */
    ERR_NOT_FOUND,   /* component ID or name not found          */
    ERR_FULL,        /* inventory has no free space             */
    ERR_FILE,        /* file or input stream cannot be used     */
    ERR_FORMAT       /* a line in a data file is badly formatted */
} StatusCode;

/* ---------- Structures ---------- */

/* One electronic component in the inventory. */
typedef struct
{
    char          id[ID_LEN];
    char          name[NAME_LEN];
    ComponentType type;
    int           quantity;
    int           minStock;
    double        unitPrice;
} Component;

/* One line of a project's parts list. componentId refers to Component.id. */
typedef struct
{
    char componentId[ID_LEN];
    int  requiredQty;
} KitItem;

/* One line of the kit check result. */
typedef struct
{
    char   componentId[ID_LEN];
    char   name[NAME_LEN];
    int    required;
    int    available;
    int    shortage;
    double lineCost;
    int    found;      /* 1 if the ID exists in the inventory, else 0 */
} KitLine;

/* The whole inventory. */
typedef struct
{
    Component items[MAX_COMPONENTS];
    int       count;
} Inventory;

/* One project kit list. */
typedef struct
{
    KitItem items[MAX_KIT_ITEMS];
    int     count;
} Kit;

#endif /* COMMON_H */
