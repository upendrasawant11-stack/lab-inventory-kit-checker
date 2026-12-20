/*
 * test_component.cpp
 * gTest unit tests for component.c (design test IDs T-14 to T-17, plus more).
 */
#include <gtest/gtest.h>
#include <cstdio>
#include <cstring>

extern "C" {
#include "component.h"
}

/* Build a valid test record. */
static Component makeComponent(const char *id, const char *name,
                               int quantity, double price)
{
    Component c;
    std::memset(&c, 0, sizeof(c));
    std::snprintf(c.id, sizeof(c.id), "%s", id);
    std::snprintf(c.name, sizeof(c.name), "%s", name);
    c.type      = TYPE_RESISTOR;
    c.quantity  = quantity;
    c.minStock  = 10;
    c.unitPrice = price;
    return c;
}

/* Test fixture: gives every test its own empty inventory. */
class ComponentTest : public ::testing::Test
{
protected:
    Inventory inv;

    void SetUp() override
    {
        ASSERT_EQ(SUCCESS, initInventory(&inv));
    }

    void addThree()
    {
        Component a = makeComponent("R101", "Resistor 10k", 30, 1.50);
        Component b = makeComponent("C201", "Capacitor 100uF", 10, 3.00);
        Component c = makeComponent("R102", "Resistor 220", 20, 0.50);
        ASSERT_EQ(SUCCESS, addComponent(&inv, &a));
        ASSERT_EQ(SUCCESS, addComponent(&inv, &b));
        ASSERT_EQ(SUCCESS, addComponent(&inv, &c));
    }
};

/* ---------- initInventory ---------- */

TEST_F(ComponentTest, InitMakesInventoryEmpty)
{
    EXPECT_EQ(0, inv.count);
}

TEST(ComponentNull, InitRejectsNull)
{
    EXPECT_EQ(ERR_NULL, initInventory(NULL));
}

/* ---------- addComponent ---------- */

TEST_F(ComponentTest, AddValidRecord)                         /* T-14 */
{
    Component c = makeComponent("R101", "Resistor 10k", 30, 1.50);
    EXPECT_EQ(SUCCESS, addComponent(&inv, &c));
    EXPECT_EQ(1, inv.count);
    EXPECT_STREQ("R101", inv.items[0].id);
}

TEST_F(ComponentTest, AddDuplicateIdIsRejected)               /* T-15 */
{
    Component c = makeComponent("R101", "Resistor 10k", 30, 1.50);
    ASSERT_EQ(SUCCESS, addComponent(&inv, &c));

    Component same = makeComponent("R101", "Another name", 5, 2.00);
    EXPECT_EQ(ERR_DUPLICATE, addComponent(&inv, &same));
    EXPECT_EQ(1, inv.count);
}

TEST_F(ComponentTest, DuplicateCheckIgnoresLetterCase)
{
    Component c = makeComponent("R101", "Resistor 10k", 30, 1.50);
    ASSERT_EQ(SUCCESS, addComponent(&inv, &c));

    Component lower = makeComponent("r101", "Resistor 10k", 30, 1.50);
    EXPECT_EQ(ERR_DUPLICATE, addComponent(&inv, &lower));
}

TEST_F(ComponentTest, AddToFullInventoryIsRejected)           /* T-16 */
{
    char id[ID_LEN];
    for (int i = 0; i < MAX_COMPONENTS; i++)
    {
        std::snprintf(id, sizeof(id), "P%04d", i);
        Component c = makeComponent(id, "Part", 5, 1.00);
        ASSERT_EQ(SUCCESS, addComponent(&inv, &c));
    }
    EXPECT_EQ(MAX_COMPONENTS, inv.count);

    Component extra = makeComponent("EXTRA1", "Extra part", 5, 1.00);
    EXPECT_EQ(ERR_FULL, addComponent(&inv, &extra));
    EXPECT_EQ(MAX_COMPONENTS, inv.count);
}

TEST_F(ComponentTest, AddRejectsInvalidFields)
{
    Component badId    = makeComponent("R1", "Resistor", 5, 1.00);
    Component badName  = makeComponent("R101", "   ", 5, 1.00);
    Component badQty   = makeComponent("R102", "Resistor", -1, 1.00);
    Component badPrice = makeComponent("R103", "Resistor", 5, 0.0);
    Component badType  = makeComponent("R104", "Resistor", 5, 1.00);
    badType.type = TYPE_COUNT;
    Component badMin   = makeComponent("R105", "Resistor", 5, 1.00);
    badMin.minStock = MAX_QUANTITY + 1;

    EXPECT_EQ(ERR_INVALID, addComponent(&inv, &badId));
    EXPECT_EQ(ERR_INVALID, addComponent(&inv, &badName));
    EXPECT_EQ(ERR_INVALID, addComponent(&inv, &badQty));
    EXPECT_EQ(ERR_INVALID, addComponent(&inv, &badPrice));
    EXPECT_EQ(ERR_INVALID, addComponent(&inv, &badType));
    EXPECT_EQ(ERR_INVALID, addComponent(&inv, &badMin));
    EXPECT_EQ(0, inv.count);
}

TEST_F(ComponentTest, AddRejectsTextWithoutEndMarker)
{
    Component c = makeComponent("R101", "Resistor", 5, 1.00);
    std::memset(c.id, 'A', sizeof(c.id));      /* no null character at the end */
    EXPECT_EQ(ERR_INVALID, addComponent(&inv, &c));
}

TEST_F(ComponentTest, AddRejectsNull)
{
    Component c = makeComponent("R101", "Resistor", 5, 1.00);
    EXPECT_EQ(ERR_NULL, addComponent(NULL, &c));
    EXPECT_EQ(ERR_NULL, addComponent(&inv, NULL));
}

/* ---------- findIndexById ---------- */

TEST_F(ComponentTest, FindReturnsIndexOfExistingId)
{
    addThree();
    EXPECT_EQ(0, findIndexById(&inv, "R101"));
    EXPECT_EQ(1, findIndexById(&inv, "C201"));
    EXPECT_EQ(2, findIndexById(&inv, "R102"));
}

TEST_F(ComponentTest, FindIgnoresLetterCase)
{
    addThree();
    EXPECT_EQ(1, findIndexById(&inv, "c201"));
}

TEST_F(ComponentTest, FindReturnsMinusOneWhenMissingOrNull)
{
    addThree();
    EXPECT_EQ(-1, findIndexById(&inv, "ZZZ999"));
    EXPECT_EQ(-1, findIndexById(&inv, NULL));
    EXPECT_EQ(-1, findIndexById(NULL, "R101"));
}

/* ---------- searchByName ---------- */

TEST_F(ComponentTest, SearchFindsPartialMatchIgnoringCase)
{
    addThree();
    int matches[MAX_COMPONENTS];
    int count = -1;

    EXPECT_EQ(SUCCESS, searchByName(&inv, "resist", matches, &count));
    ASSERT_EQ(2, count);
    EXPECT_EQ(0, matches[0]);
    EXPECT_EQ(2, matches[1]);
}

TEST_F(ComponentTest, SearchWithNoMatchReturnsNotFound)
{
    addThree();
    int matches[MAX_COMPONENTS];
    int count = -1;

    EXPECT_EQ(ERR_NOT_FOUND, searchByName(&inv, "Arduino", matches, &count));
    EXPECT_EQ(0, count);
}

TEST_F(ComponentTest, SearchRejectsBlankKeywordAndNulls)
{
    addThree();
    int matches[MAX_COMPONENTS];
    int count = -1;

    EXPECT_EQ(ERR_INVALID, searchByName(&inv, "  ", matches, &count));
    EXPECT_EQ(ERR_NULL, searchByName(&inv, NULL, matches, &count));
    EXPECT_EQ(ERR_NULL, searchByName(NULL, "R", matches, &count));
    EXPECT_EQ(ERR_NULL, searchByName(&inv, "R", NULL, &count));
    EXPECT_EQ(ERR_NULL, searchByName(&inv, "R", matches, NULL));
}

/* ---------- updateQuantity / updatePrice ---------- */

TEST_F(ComponentTest, UpdateQuantityChangesValue)
{
    addThree();
    EXPECT_EQ(SUCCESS, updateQuantity(&inv, "R101", 99));
    EXPECT_EQ(99, inv.items[0].quantity);
}

TEST_F(ComponentTest, UpdateQuantityRejectsBadValueAndMissingId)
{
    addThree();
    EXPECT_EQ(ERR_INVALID, updateQuantity(&inv, "R101", -5));
    EXPECT_EQ(ERR_INVALID, updateQuantity(&inv, "R101", MAX_QUANTITY + 1));
    EXPECT_EQ(30, inv.items[0].quantity);              /* unchanged */
    EXPECT_EQ(ERR_NOT_FOUND, updateQuantity(&inv, "ZZZ999", 5));
    EXPECT_EQ(ERR_NULL, updateQuantity(&inv, NULL, 5));
}

TEST_F(ComponentTest, UpdatePriceChangesValue)
{
    addThree();
    EXPECT_EQ(SUCCESS, updatePrice(&inv, "C201", 4.25));
    EXPECT_DOUBLE_EQ(4.25, inv.items[1].unitPrice);
}

TEST_F(ComponentTest, UpdatePriceRejectsBadValueAndMissingId)
{
    addThree();
    EXPECT_EQ(ERR_INVALID, updatePrice(&inv, "C201", 0.0));
    EXPECT_DOUBLE_EQ(3.00, inv.items[1].unitPrice);    /* unchanged */
    EXPECT_EQ(ERR_NOT_FOUND, updatePrice(&inv, "ZZZ999", 2.0));
    EXPECT_EQ(ERR_NULL, updatePrice(NULL, "C201", 2.0));
}

/* ---------- deleteComponent ---------- */

TEST_F(ComponentTest, DeleteMiddleRecordMovesOthersUp)
{
    addThree();
    EXPECT_EQ(SUCCESS, deleteComponent(&inv, "C201"));
    EXPECT_EQ(2, inv.count);
    EXPECT_STREQ("R101", inv.items[0].id);
    EXPECT_STREQ("R102", inv.items[1].id);
    EXPECT_EQ(-1, findIndexById(&inv, "C201"));
}

TEST_F(ComponentTest, DeleteLastRecord)
{
    addThree();
    EXPECT_EQ(SUCCESS, deleteComponent(&inv, "R102"));
    EXPECT_EQ(2, inv.count);
}

TEST_F(ComponentTest, DeleteMissingIdReturnsNotFound)           /* T-17 */
{
    addThree();
    EXPECT_EQ(ERR_NOT_FOUND, deleteComponent(&inv, "ZZZ999"));
    EXPECT_EQ(3, inv.count);
}

TEST_F(ComponentTest, DeleteRejectsNull)
{
    EXPECT_EQ(ERR_NULL, deleteComponent(NULL, "R101"));
    EXPECT_EQ(ERR_NULL, deleteComponent(&inv, NULL));
}

/* ---------- sorting ---------- */

TEST_F(ComponentTest, SortByQuantityAscending)
{
    addThree();                                   /* quantities 30, 10, 20 */
    EXPECT_EQ(SUCCESS, sortByQuantity(&inv, 1));
    EXPECT_EQ(10, inv.items[0].quantity);
    EXPECT_EQ(20, inv.items[1].quantity);
    EXPECT_EQ(30, inv.items[2].quantity);
}

TEST_F(ComponentTest, SortByQuantityDescending)
{
    addThree();
    EXPECT_EQ(SUCCESS, sortByQuantity(&inv, 0));
    EXPECT_EQ(30, inv.items[0].quantity);
    EXPECT_EQ(20, inv.items[1].quantity);
    EXPECT_EQ(10, inv.items[2].quantity);
}

TEST_F(ComponentTest, SortByPriceAscendingAndDescending)
{
    addThree();                                   /* prices 1.50, 3.00, 0.50 */
    EXPECT_EQ(SUCCESS, sortByPrice(&inv, 1));
    EXPECT_DOUBLE_EQ(0.50, inv.items[0].unitPrice);
    EXPECT_DOUBLE_EQ(3.00, inv.items[2].unitPrice);

    EXPECT_EQ(SUCCESS, sortByPrice(&inv, 0));
    EXPECT_DOUBLE_EQ(3.00, inv.items[0].unitPrice);
    EXPECT_DOUBLE_EQ(0.50, inv.items[2].unitPrice);
}

TEST_F(ComponentTest, SortKeepsOrderOfEqualQuantities)
{
    Component a = makeComponent("AAA1", "First", 10, 1.00);
    Component b = makeComponent("BBB1", "Second", 10, 1.00);
    Component c = makeComponent("CCC1", "Third", 5, 1.00);
    ASSERT_EQ(SUCCESS, addComponent(&inv, &a));
    ASSERT_EQ(SUCCESS, addComponent(&inv, &b));
    ASSERT_EQ(SUCCESS, addComponent(&inv, &c));

    EXPECT_EQ(SUCCESS, sortByQuantity(&inv, 1));
    EXPECT_STREQ("CCC1", inv.items[0].id);
    EXPECT_STREQ("AAA1", inv.items[1].id);        /* equal quantities: A before B */
    EXPECT_STREQ("BBB1", inv.items[2].id);
}

TEST_F(ComponentTest, SortEmptyInventoryIsFine)
{
    EXPECT_EQ(SUCCESS, sortByQuantity(&inv, 1));
    EXPECT_EQ(SUCCESS, sortByPrice(&inv, 0));
    EXPECT_EQ(0, inv.count);
}

TEST(ComponentNull, SortRejectsNull)
{
    EXPECT_EQ(ERR_NULL, sortByQuantity(NULL, 1));
    EXPECT_EQ(ERR_NULL, sortByPrice(NULL, 1));
}
