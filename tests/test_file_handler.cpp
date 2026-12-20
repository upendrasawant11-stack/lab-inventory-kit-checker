/*
 * test_file_handler.cpp
 * gTest unit tests for file_handler.c.
 * Every test uses a temporary file that is removed afterwards.
 */
#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

extern "C" {
#include "component.h"
#include "file_handler.h"
}

class FileHandlerTest : public ::testing::Test
{
protected:
    std::vector<std::string> tempFiles;

    /* Create a temporary file that holds the given text. Returns its path. */
    std::string makeTempFile(const char *content)
    {
        char path[] = "kitcheck_test_XXXXXX";
        int  fd     = mkstemp(path);
        EXPECT_NE(-1, fd);

        FILE *fp = fdopen(fd, "w");
        EXPECT_NE(nullptr, fp);
        if (fp != nullptr)
        {
            std::fputs(content, fp);
            std::fclose(fp);
        }
        tempFiles.push_back(path);
        return std::string(path);
    }

    void TearDown() override
    {
        for (const std::string &p : tempFiles)
        {
            std::remove(p.c_str());
        }
    }
};

static Component makePart(const char *id, const char *name, ComponentType type,
                          int quantity, int minStock, double price)
{
    Component c;
    std::memset(&c, 0, sizeof(c));
    std::snprintf(c.id, sizeof(c.id), "%s", id);
    std::snprintf(c.name, sizeof(c.name), "%s", name);
    c.type      = type;
    c.quantity  = quantity;
    c.minStock  = minStock;
    c.unitPrice = price;
    return c;
}

/* ---------- saveInventory and loadInventory ---------- */

TEST_F(FileHandlerTest, SavedInventoryLoadsBackTheSame)
{
    Inventory original;
    ASSERT_EQ(SUCCESS, initInventory(&original));
    Component a = makePart("R101", "Resistor 10k", TYPE_RESISTOR, 8, 20, 1.50);
    Component b = makePart("C201", "Capacitor 100uF", TYPE_CAPACITOR, 40, 10, 3.00);
    ASSERT_EQ(SUCCESS, addComponent(&original, &a));
    ASSERT_EQ(SUCCESS, addComponent(&original, &b));

    std::string path = makeTempFile("");
    ASSERT_EQ(SUCCESS, saveInventory(&original, path.c_str()));

    Inventory loaded;
    int skipped = -1;
    EXPECT_EQ(SUCCESS, loadInventory(&loaded, path.c_str(), &skipped));
    EXPECT_EQ(0, skipped);
    ASSERT_EQ(2, loaded.count);
    EXPECT_STREQ("R101", loaded.items[0].id);
    EXPECT_STREQ("Resistor 10k", loaded.items[0].name);
    EXPECT_EQ(TYPE_RESISTOR, loaded.items[0].type);
    EXPECT_EQ(8, loaded.items[0].quantity);
    EXPECT_EQ(20, loaded.items[0].minStock);
    EXPECT_DOUBLE_EQ(1.50, loaded.items[0].unitPrice);
    EXPECT_STREQ("C201", loaded.items[1].id);
    EXPECT_EQ(TYPE_CAPACITOR, loaded.items[1].type);
}

TEST_F(FileHandlerTest, SavingEmptyInventoryGivesFileThatLoadsEmpty)
{
    Inventory empty;
    ASSERT_EQ(SUCCESS, initInventory(&empty));

    std::string path = makeTempFile("");
    ASSERT_EQ(SUCCESS, saveInventory(&empty, path.c_str()));

    Inventory loaded;
    EXPECT_EQ(SUCCESS, loadInventory(&loaded, path.c_str(), NULL));
    EXPECT_EQ(0, loaded.count);
}

TEST_F(FileHandlerTest, LoadMissingFileReturnsFileError)
{
    Inventory inv;
    int skipped = -1;
    EXPECT_EQ(ERR_FILE, loadInventory(&inv, "kitcheck_no_such_file.txt", &skipped));
    EXPECT_EQ(0, inv.count);
    EXPECT_EQ(0, skipped);
}

TEST_F(FileHandlerTest, SaveToImpossiblePathReturnsFileError)
{
    Inventory inv;
    ASSERT_EQ(SUCCESS, initInventory(&inv));
    EXPECT_EQ(ERR_FILE, saveInventory(&inv, "kitcheck_no_such_folder/inventory.txt"));
}

TEST_F(FileHandlerTest, NullArgumentsAreRejected)
{
    Inventory inv;
    ASSERT_EQ(SUCCESS, initInventory(&inv));

    EXPECT_EQ(ERR_NULL, saveInventory(NULL, "x.txt"));
    EXPECT_EQ(ERR_NULL, saveInventory(&inv, NULL));
    EXPECT_EQ(ERR_NULL, loadInventory(NULL, "x.txt", NULL));
    EXPECT_EQ(ERR_NULL, loadInventory(&inv, NULL, NULL));
}

TEST_F(FileHandlerTest, CommentsAndBlankLinesAreIgnored)
{
    std::string path = makeTempFile(
        "# id|name|type|quantity|minStock|unitPrice\n"
        "\n"
        "   \n"
        "# a comment in the middle\n"
        "R101|Resistor 10k|0|8|20|1.50\n");

    Inventory inv;
    int skipped = -1;
    EXPECT_EQ(SUCCESS, loadInventory(&inv, path.c_str(), &skipped));
    EXPECT_EQ(0, skipped);
    EXPECT_EQ(1, inv.count);
}

TEST_F(FileHandlerTest, BadLinesAreSkippedAndGoodLinesAreKept)
{
    std::string path = makeTempFile(
        "R101|Resistor 10k|0|8|20|1.50\n"      /* good                      */
        "R102|Resistor 220|0|8|20\n"           /* too few fields            */
        "R103|Resistor 1k|0|8|20|1.50|extra\n" /* too many fields           */
        "R104|Resistor 2k|9|8|20|1.50\n"       /* type out of range         */
        "R105|Resistor 3k|0|-4|20|1.50\n"      /* negative quantity         */
        "R106|Resistor 4k|0|8|20|abc\n"        /* price is not a number     */
        "R1|Short id|0|8|20|1.50\n"            /* ID too short              */
        "C201|Capacitor 100uF|1|40|10|3.00\n"); /* good                     */

    Inventory inv;
    int skipped = -1;
    EXPECT_EQ(ERR_FORMAT, loadInventory(&inv, path.c_str(), &skipped));
    EXPECT_EQ(6, skipped);
    ASSERT_EQ(2, inv.count);
    EXPECT_STREQ("R101", inv.items[0].id);
    EXPECT_STREQ("C201", inv.items[1].id);
}

TEST_F(FileHandlerTest, DuplicateIdLineIsSkipped)
{
    std::string path = makeTempFile(
        "R101|Resistor 10k|0|8|20|1.50\n"
        "r101|Same id again|0|5|10|2.00\n");

    Inventory inv;
    int skipped = -1;
    EXPECT_EQ(ERR_FORMAT, loadInventory(&inv, path.c_str(), &skipped));
    EXPECT_EQ(1, skipped);
    EXPECT_EQ(1, inv.count);
    EXPECT_STREQ("Resistor 10k", inv.items[0].name);
}

TEST_F(FileHandlerTest, WindowsLineEndingsAreHandled)
{
    std::string path = makeTempFile(
        "R101|Resistor 10k|0|8|20|1.50\r\n"
        "C201|Capacitor 100uF|1|40|10|3.00\r\n");

    Inventory inv;
    EXPECT_EQ(SUCCESS, loadInventory(&inv, path.c_str(), NULL));
    ASSERT_EQ(2, inv.count);
    EXPECT_DOUBLE_EQ(3.00, inv.items[1].unitPrice);
}

TEST_F(FileHandlerTest, LastLineWithoutNewlineIsRead)
{
    std::string path = makeTempFile("R101|Resistor 10k|0|8|20|1.50");

    Inventory inv;
    EXPECT_EQ(SUCCESS, loadInventory(&inv, path.c_str(), NULL));
    EXPECT_EQ(1, inv.count);
}

TEST_F(FileHandlerTest, VeryLongLineIsSkippedWithoutBreakingNextLine)
{
    std::string longLine(600, 'x');
    std::string content = longLine + "\nR101|Resistor 10k|0|8|20|1.50\n";
    std::string path = makeTempFile(content.c_str());

    Inventory inv;
    int skipped = -1;
    EXPECT_EQ(ERR_FORMAT, loadInventory(&inv, path.c_str(), &skipped));
    EXPECT_EQ(1, skipped);
    EXPECT_EQ(1, inv.count);
}

TEST_F(FileHandlerTest, LoadingEmptiesTheInventoryFirst)
{
    Inventory inv;
    ASSERT_EQ(SUCCESS, initInventory(&inv));
    Component old = makePart("OLD1", "Old part", TYPE_OTHER, 1, 1, 1.00);
    ASSERT_EQ(SUCCESS, addComponent(&inv, &old));

    std::string path = makeTempFile("R101|Resistor 10k|0|8|20|1.50\n");
    EXPECT_EQ(SUCCESS, loadInventory(&inv, path.c_str(), NULL));
    EXPECT_EQ(1, inv.count);
    EXPECT_STREQ("R101", inv.items[0].id);
}

/* ---------- loadKit ---------- */

TEST_F(FileHandlerTest, LoadKitReadsItems)
{
    std::string path = makeTempFile(
        "# componentId|requiredQty\n"
        "R101|10\n"
        "C201|5\n");

    Kit kit;
    int skipped = -1;
    EXPECT_EQ(SUCCESS, loadKit(&kit, path.c_str(), &skipped));
    EXPECT_EQ(0, skipped);
    ASSERT_EQ(2, kit.count);
    EXPECT_STREQ("R101", kit.items[0].componentId);
    EXPECT_EQ(10, kit.items[0].requiredQty);
    EXPECT_EQ(5, kit.items[1].requiredQty);
}

TEST_F(FileHandlerTest, LoadKitSkipsBadLines)
{
    std::string path = makeTempFile(
        "R101|10\n"
        "C201|0\n"          /* quantity must be at least 1 */
        "C202\n"            /* missing quantity            */
        "C203|abc\n"        /* not a number                */
        "X|5\n"             /* ID too short                */
        "I301|2\n");

    Kit kit;
    int skipped = -1;
    EXPECT_EQ(ERR_FORMAT, loadKit(&kit, path.c_str(), &skipped));
    EXPECT_EQ(4, skipped);
    ASSERT_EQ(2, kit.count);
    EXPECT_STREQ("I301", kit.items[1].componentId);
}

TEST_F(FileHandlerTest, LoadKitSkipsItemsBeyondTheLimit)
{
    std::string content;
    for (int i = 0; i < MAX_KIT_ITEMS + 2; i++)
    {
        char line[40];
        std::snprintf(line, sizeof(line), "P%04d|1\n", i);
        content += line;
    }
    std::string path = makeTempFile(content.c_str());

    Kit kit;
    int skipped = -1;
    EXPECT_EQ(ERR_FORMAT, loadKit(&kit, path.c_str(), &skipped));
    EXPECT_EQ(MAX_KIT_ITEMS, kit.count);
    EXPECT_EQ(2, skipped);
}

TEST_F(FileHandlerTest, LoadKitMissingFileAndNulls)
{
    Kit kit;
    EXPECT_EQ(ERR_FILE, loadKit(&kit, "kitcheck_no_such_kit.txt", NULL));
    EXPECT_EQ(0, kit.count);
    EXPECT_EQ(ERR_NULL, loadKit(NULL, "x.txt", NULL));
    EXPECT_EQ(ERR_NULL, loadKit(&kit, NULL, NULL));
}
