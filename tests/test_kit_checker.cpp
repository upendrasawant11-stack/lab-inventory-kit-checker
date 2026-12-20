/*
 * test_kit_checker.cpp
 * gTest unit tests for kit_checker.c (design test IDs T-18 to T-21, plus more).
 */
#include <gtest/gtest.h>
#include <cstdio>
#include <cstring>

extern "C" {
#include "component.h"
#include "kit_checker.h"
}

/* Test fixture: an inventory with three parts and an empty kit. */
class KitCheckerTest : public ::testing::Test
{
protected:
    Inventory inv;
    Kit       kit;
    KitLine   lines[MAX_KIT_ITEMS];
    int       lineCount;
    double    totalCost;
    int       canBuild;

    void SetUp() override
    {
        ASSERT_EQ(SUCCESS, initInventory(&inv));
        std::memset(&kit, 0, sizeof(kit));
        std::memset(lines, 0, sizeof(lines));
        lineCount = -1;
        totalCost = -1.0;
        canBuild  = -1;

        addPart("R101", "Resistor 10k", 8, 1.50);
        addPart("C201", "Capacitor 100uF", 40, 3.00);
        addPart("M501", "Arduino Uno", 0, 550.00);
    }

    void addPart(const char *id, const char *name, int quantity, double price)
    {
        Component c;
        std::memset(&c, 0, sizeof(c));
        std::snprintf(c.id, sizeof(c.id), "%s", id);
        std::snprintf(c.name, sizeof(c.name), "%s", name);
        c.type      = TYPE_OTHER;
        c.quantity  = quantity;
        c.minStock  = 2;
        c.unitPrice = price;
        ASSERT_EQ(SUCCESS, addComponent(&inv, &c));
    }

    void addKitLine(const char *id, int requiredQty)
    {
        KitItem *item = &kit.items[kit.count];
        std::snprintf(item->componentId, sizeof(item->componentId), "%s", id);
        item->requiredQty = requiredQty;
        kit.count++;
    }

    StatusCode run()
    {
        return checkKit(&inv, &kit, lines, &lineCount, &totalCost, &canBuild);
    }
};

TEST_F(KitCheckerTest, EnoughStockMeansKitCanBeBuilt)             /* T-18 */
{
    addKitLine("R101", 5);
    addKitLine("C201", 10);

    EXPECT_EQ(SUCCESS, run());
    EXPECT_EQ(2, lineCount);
    EXPECT_EQ(1, canBuild);
    EXPECT_DOUBLE_EQ(0.0, totalCost);
    EXPECT_EQ(0, lines[0].shortage);
    EXPECT_EQ(0, lines[1].shortage);
}

TEST_F(KitCheckerTest, ShortageGivesCostOfMissingParts)           /* T-19 */
{
    addKitLine("R101", 10);                      /* have 8, need 10 -> short 2 */

    EXPECT_EQ(SUCCESS, run());
    EXPECT_EQ(0, canBuild);
    EXPECT_EQ(10, lines[0].required);
    EXPECT_EQ(8, lines[0].available);
    EXPECT_EQ(2, lines[0].shortage);
    EXPECT_DOUBLE_EQ(3.00, lines[0].lineCost);   /* 2 x 1.50 */
    EXPECT_DOUBLE_EQ(3.00, totalCost);
}

TEST_F(KitCheckerTest, UnknownIdIsMarkedNotFound)                 /* T-20 */
{
    addKitLine("ZZZ999", 3);

    EXPECT_EQ(SUCCESS, run());
    EXPECT_EQ(0, lines[0].found);
    EXPECT_STREQ("NOT IN INVENTORY", lines[0].name);
    EXPECT_EQ(3, lines[0].shortage);
    EXPECT_DOUBLE_EQ(0.0, lines[0].lineCost);
    EXPECT_EQ(0, canBuild);
}

TEST_F(KitCheckerTest, NullArgumentsAreRejected)                  /* T-21 */
{
    addKitLine("R101", 1);

    EXPECT_EQ(ERR_NULL, checkKit(NULL, &kit, lines, &lineCount, &totalCost, &canBuild));
    EXPECT_EQ(ERR_NULL, checkKit(&inv, NULL, lines, &lineCount, &totalCost, &canBuild));
    EXPECT_EQ(ERR_NULL, checkKit(&inv, &kit, NULL, &lineCount, &totalCost, &canBuild));
    EXPECT_EQ(ERR_NULL, checkKit(&inv, &kit, lines, NULL, &totalCost, &canBuild));
    EXPECT_EQ(ERR_NULL, checkKit(&inv, &kit, lines, &lineCount, NULL, &canBuild));
    EXPECT_EQ(ERR_NULL, checkKit(&inv, &kit, lines, &lineCount, &totalCost, NULL));
}

TEST_F(KitCheckerTest, ExactStockIsEnough)
{
    addKitLine("C201", 40);                      /* have exactly 40 */

    EXPECT_EQ(SUCCESS, run());
    EXPECT_EQ(1, canBuild);
    EXPECT_EQ(0, lines[0].shortage);
}

TEST_F(KitCheckerTest, OneMoreThanStockIsShortByOne)
{
    addKitLine("C201", 41);

    EXPECT_EQ(SUCCESS, run());
    EXPECT_EQ(0, canBuild);
    EXPECT_EQ(1, lines[0].shortage);
    EXPECT_DOUBLE_EQ(3.00, totalCost);
}

TEST_F(KitCheckerTest, OutOfStockPartIsFullShortage)
{
    addKitLine("M501", 1);                       /* have 0 */

    EXPECT_EQ(SUCCESS, run());
    EXPECT_EQ(0, canBuild);
    EXPECT_EQ(1, lines[0].shortage);
    EXPECT_DOUBLE_EQ(550.00, totalCost);
}

TEST_F(KitCheckerTest, MixedKitAddsOnlyPricedShortages)
{
    addKitLine("R101", 10);                      /* short 2  -> 3.00      */
    addKitLine("M501", 2);                       /* short 2  -> 1100.00   */
    addKitLine("ZZZ999", 1);                     /* unknown  -> no price  */
    addKitLine("C201", 5);                       /* fine                  */

    EXPECT_EQ(SUCCESS, run());
    EXPECT_EQ(4, lineCount);
    EXPECT_EQ(0, canBuild);
    EXPECT_DOUBLE_EQ(1103.00, totalCost);
    EXPECT_EQ(1, lines[3].found);
    EXPECT_STREQ("Capacitor 100uF", lines[3].name);
}

TEST_F(KitCheckerTest, IdMatchIgnoresLetterCase)
{
    addKitLine("r101", 5);

    EXPECT_EQ(SUCCESS, run());
    EXPECT_EQ(1, lines[0].found);
    EXPECT_EQ(1, canBuild);
}

TEST_F(KitCheckerTest, EmptyKitIsInvalid)
{
    EXPECT_EQ(ERR_INVALID, run());
}

TEST_F(KitCheckerTest, TooManyItemsIsInvalid)
{
    kit.count = MAX_KIT_ITEMS + 1;
    EXPECT_EQ(ERR_INVALID, run());
}

TEST_F(KitCheckerTest, BadRequiredQuantityIsInvalidAndOutputsStayUnchanged)
{
    addKitLine("R101", 5);
    addKitLine("C201", 0);                       /* quantity must be at least 1 */

    EXPECT_EQ(ERR_INVALID, run());
    EXPECT_EQ(-1, lineCount);
    EXPECT_DOUBLE_EQ(-1.0, totalCost);
    EXPECT_EQ(-1, canBuild);
}

TEST_F(KitCheckerTest, EmptyInventoryMakesEveryItemNotFound)
{
    Inventory empty;
    ASSERT_EQ(SUCCESS, initInventory(&empty));
    addKitLine("R101", 1);

    EXPECT_EQ(SUCCESS, checkKit(&empty, &kit, lines, &lineCount, &totalCost, &canBuild));
    EXPECT_EQ(0, lines[0].found);
    EXPECT_EQ(0, canBuild);
}
