/*
 * test_stock_logic.cpp
 * gTest unit tests for stock_logic.c (design test IDs T-09 to T-13, plus more).
 */
#include <gtest/gtest.h>
#include <cstdio>
#include <cstring>

extern "C" {
#include "stock_logic.h"
}

/* Build a test record with the values that matter for stock logic. */
static Component makeStockItem(const char *id, int quantity, int minStock, double price)
{
    Component c;
    std::memset(&c, 0, sizeof(c));
    std::snprintf(c.id, sizeof(c.id), "%s", id);
    std::snprintf(c.name, sizeof(c.name), "%s", "Test part");
    c.type      = TYPE_RESISTOR;
    c.quantity  = quantity;
    c.minStock  = minStock;
    c.unitPrice = price;
    return c;
}

/* ---------- getStockStatus ---------- */

TEST(StockStatusTest, QuantityAboveMinimumIsOk)                 /* T-09 */
{
    Component c = makeStockItem("R101", 50, 10, 1.00);
    EXPECT_EQ(STOCK_OK, getStockStatus(&c));
}

TEST(StockStatusTest, QuantityEqualToMinimumIsLow)              /* T-10 */
{
    Component c = makeStockItem("R101", 10, 10, 1.00);
    EXPECT_EQ(STOCK_LOW, getStockStatus(&c));
}

TEST(StockStatusTest, QuantityZeroIsOut)                        /* T-11 */
{
    Component c = makeStockItem("R101", 0, 10, 1.00);
    EXPECT_EQ(STOCK_OUT, getStockStatus(&c));
}

TEST(StockStatusTest, OneAboveMinimumIsOk)
{
    Component c = makeStockItem("R101", 11, 10, 1.00);
    EXPECT_EQ(STOCK_OK, getStockStatus(&c));
}

TEST(StockStatusTest, QuantityBelowMinimumIsLow)
{
    Component c = makeStockItem("R101", 3, 10, 1.00);
    EXPECT_EQ(STOCK_LOW, getStockStatus(&c));
}

TEST(StockStatusTest, ZeroQuantityWithZeroMinimumIsStillOut)
{
    Component c = makeStockItem("R101", 0, 0, 1.00);
    EXPECT_EQ(STOCK_OUT, getStockStatus(&c));
}

TEST(StockStatusTest, ZeroMinimumWithStockIsOk)
{
    Component c = makeStockItem("R101", 1, 0, 1.00);
    EXPECT_EQ(STOCK_OK, getStockStatus(&c));
}

TEST(StockStatusTest, NullComponentIsOut)
{
    EXPECT_EQ(STOCK_OUT, getStockStatus(NULL));
}

/* ---------- totalInventoryValue ---------- */

TEST(InventoryValueTest, SumsQuantityTimesPrice)                /* T-12 */
{
    Inventory inv;
    std::memset(&inv, 0, sizeof(inv));
    inv.items[0] = makeStockItem("R101", 30, 10, 1.50);   /* 45.00 */
    inv.items[1] = makeStockItem("C201", 10, 5, 3.00);    /* 30.00 */
    inv.count = 2;

    EXPECT_DOUBLE_EQ(75.00, totalInventoryValue(&inv));
}

TEST(InventoryValueTest, EmptyInventoryIsZero)                  /* T-13 */
{
    Inventory inv;
    std::memset(&inv, 0, sizeof(inv));

    EXPECT_DOUBLE_EQ(0.0, totalInventoryValue(&inv));
}

TEST(InventoryValueTest, NullInventoryIsZero)
{
    EXPECT_DOUBLE_EQ(0.0, totalInventoryValue(NULL));
}

TEST(InventoryValueTest, OutOfStockItemAddsNothing)
{
    Inventory inv;
    std::memset(&inv, 0, sizeof(inv));
    inv.items[0] = makeStockItem("R101", 0, 10, 99.99);
    inv.items[1] = makeStockItem("C201", 4, 5, 2.50);     /* 10.00 */
    inv.count = 2;

    EXPECT_DOUBLE_EQ(10.00, totalInventoryValue(&inv));
}

TEST(InventoryValueTest, UsesRecordCountNotArraySize)
{
    Inventory inv;
    std::memset(&inv, 0, sizeof(inv));
    inv.items[0] = makeStockItem("R101", 2, 1, 5.00);     /* 10.00 */
    inv.items[1] = makeStockItem("C201", 2, 1, 5.00);     /* not counted */
    inv.count = 1;

    EXPECT_DOUBLE_EQ(10.00, totalInventoryValue(&inv));
}

/* ---------- countLowStock ---------- */

TEST(LowStockCountTest, CountsLowAndOutButNotOk)
{
    Inventory inv;
    std::memset(&inv, 0, sizeof(inv));
    inv.items[0] = makeStockItem("R101", 50, 10, 1.00);   /* OK  */
    inv.items[1] = makeStockItem("C201", 10, 10, 1.00);   /* LOW */
    inv.items[2] = makeStockItem("I301", 0, 5, 1.00);     /* OUT */
    inv.items[3] = makeStockItem("S401", 20, 10, 1.00);   /* OK  */
    inv.count = 4;

    EXPECT_EQ(2, countLowStock(&inv));
}

TEST(LowStockCountTest, AllOkGivesZero)
{
    Inventory inv;
    std::memset(&inv, 0, sizeof(inv));
    inv.items[0] = makeStockItem("R101", 50, 10, 1.00);
    inv.count = 1;

    EXPECT_EQ(0, countLowStock(&inv));
}

TEST(LowStockCountTest, EmptyAndNullGiveZero)
{
    Inventory inv;
    std::memset(&inv, 0, sizeof(inv));

    EXPECT_EQ(0, countLowStock(&inv));
    EXPECT_EQ(0, countLowStock(NULL));
}

/* ---------- stockStatusText ---------- */

TEST(StatusTextTest, GivesDisplayText)
{
    EXPECT_STREQ("OK", stockStatusText(STOCK_OK));
    EXPECT_STREQ("LOW", stockStatusText(STOCK_LOW));
    EXPECT_STREQ("OUT", stockStatusText(STOCK_OUT));
}

TEST(StatusTextTest, UnknownValueGivesUnknown)
{
    EXPECT_STREQ("UNKNOWN", stockStatusText((StockStatus)99));
}
