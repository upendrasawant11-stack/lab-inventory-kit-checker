/*
 * test_report.cpp
 * gTest unit tests for report.c.
 * The print functions are tested by capturing what they print.
 */
#include <gtest/gtest.h>
#include <cstdio>
#include <cstring>
#include <string>

extern "C" {
#include "component.h"
#include "report.h"
}

static Component makeItem(const char *id, const char *name, ComponentType type,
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

static bool contains(const std::string &text, const char *part)
{
    return text.find(part) != std::string::npos;
}

/* ---------- Text helpers ---------- */

TEST(ReportText, ComponentTypeNames)
{
    EXPECT_STREQ("RESISTOR", componentTypeText(TYPE_RESISTOR));
    EXPECT_STREQ("CAPACITOR", componentTypeText(TYPE_CAPACITOR));
    EXPECT_STREQ("IC", componentTypeText(TYPE_IC));
    EXPECT_STREQ("SENSOR", componentTypeText(TYPE_SENSOR));
    EXPECT_STREQ("MODULE", componentTypeText(TYPE_MODULE));
    EXPECT_STREQ("OTHER", componentTypeText(TYPE_OTHER));
}

TEST(ReportText, UnknownTypeGivesUnknown)
{
    EXPECT_STREQ("UNKNOWN", componentTypeText((ComponentType)99));
    EXPECT_STREQ("UNKNOWN", componentTypeText((ComponentType)-1));
}

TEST(ReportText, EveryStatusCodeHasItsOwnMessage)
{
    EXPECT_STREQ("Done.", statusCodeMessage(SUCCESS));
    EXPECT_STREQ("Component not found.", statusCodeMessage(ERR_NOT_FOUND));
    EXPECT_STREQ("A component with this ID already exists.",
                 statusCodeMessage(ERR_DUPLICATE));
    EXPECT_STREQ("Inventory is full.", statusCodeMessage(ERR_FULL));
    EXPECT_STREQ("Invalid input.", statusCodeMessage(ERR_INVALID));
    EXPECT_STREQ("Could not open or use the file.", statusCodeMessage(ERR_FILE));
    EXPECT_STRNE(statusCodeMessage(ERR_NULL), statusCodeMessage(ERR_FORMAT));
}

TEST(ReportText, UnknownStatusCodeGivesUnknownError)
{
    EXPECT_STREQ("Unknown error.", statusCodeMessage((StatusCode)99));
}

/* ---------- Printed output ---------- */

TEST(ReportOutput, ErrorMessageIsPrinted)
{
    testing::internal::CaptureStdout();
    printErrorMessage(ERR_NOT_FOUND);
    std::string out = testing::internal::GetCapturedStdout();

    EXPECT_EQ("Error: Component not found.\n", out);
}

TEST(ReportOutput, ComponentDetailsAreShown)
{
    Component c = makeItem("R101", "Resistor 10k", TYPE_RESISTOR, 8, 20, 1.50);

    testing::internal::CaptureStdout();
    printComponent(&c);
    std::string out = testing::internal::GetCapturedStdout();

    EXPECT_TRUE(contains(out, "R101"));
    EXPECT_TRUE(contains(out, "Resistor 10k"));
    EXPECT_TRUE(contains(out, "RESISTOR"));
    EXPECT_TRUE(contains(out, "Rs 1.50"));
    EXPECT_TRUE(contains(out, "LOW"));
}

TEST(ReportOutput, NullComponentPrintsNothing)
{
    testing::internal::CaptureStdout();
    printComponent(NULL);
    std::string out = testing::internal::GetCapturedStdout();

    EXPECT_EQ("", out);
}

TEST(ReportOutput, EmptyInventoryTableSaysSo)
{
    Inventory inv;
    ASSERT_EQ(SUCCESS, initInventory(&inv));

    testing::internal::CaptureStdout();
    printInventoryTable(&inv);
    std::string out = testing::internal::GetCapturedStdout();

    EXPECT_TRUE(contains(out, "No components"));
}

TEST(ReportOutput, InventoryTableListsEveryRecord)
{
    Inventory inv;
    ASSERT_EQ(SUCCESS, initInventory(&inv));
    Component a = makeItem("R101", "Resistor 10k", TYPE_RESISTOR, 50, 20, 1.50);
    Component b = makeItem("C201", "Capacitor 100uF", TYPE_CAPACITOR, 40, 10, 3.00);
    ASSERT_EQ(SUCCESS, addComponent(&inv, &a));
    ASSERT_EQ(SUCCESS, addComponent(&inv, &b));

    testing::internal::CaptureStdout();
    printInventoryTable(&inv);
    std::string out = testing::internal::GetCapturedStdout();

    EXPECT_TRUE(contains(out, "R101"));
    EXPECT_TRUE(contains(out, "C201"));
    EXPECT_TRUE(contains(out, "Total records: 2"));
}

TEST(ReportOutput, LowStockReportShowsOnlyLowAndOutItems)
{
    Inventory inv;
    ASSERT_EQ(SUCCESS, initInventory(&inv));
    Component ok  = makeItem("OKAY1", "Plenty", TYPE_OTHER, 100, 10, 1.00);
    Component low = makeItem("LOW01", "Running low", TYPE_OTHER, 5, 10, 1.00);
    Component out = makeItem("OUT01", "Finished", TYPE_OTHER, 0, 10, 1.00);
    ASSERT_EQ(SUCCESS, addComponent(&inv, &ok));
    ASSERT_EQ(SUCCESS, addComponent(&inv, &low));
    ASSERT_EQ(SUCCESS, addComponent(&inv, &out));

    testing::internal::CaptureStdout();
    printLowStockReport(&inv);
    std::string text = testing::internal::GetCapturedStdout();

    EXPECT_FALSE(contains(text, "OKAY1"));
    EXPECT_TRUE(contains(text, "LOW01"));
    EXPECT_TRUE(contains(text, "OUT01"));
    EXPECT_TRUE(contains(text, "2 component(s) need restocking."));
}

TEST(ReportOutput, LowStockReportWhenEverythingIsFine)
{
    Inventory inv;
    ASSERT_EQ(SUCCESS, initInventory(&inv));
    Component ok = makeItem("OKAY1", "Plenty", TYPE_OTHER, 100, 10, 1.00);
    ASSERT_EQ(SUCCESS, addComponent(&inv, &ok));

    testing::internal::CaptureStdout();
    printLowStockReport(&inv);
    std::string text = testing::internal::GetCapturedStdout();

    EXPECT_TRUE(contains(text, "sufficiently stocked"));
}

TEST(ReportOutput, KitReportShowsShortageAndCost)
{
    KitLine lines[2];
    std::memset(lines, 0, sizeof(lines));

    std::snprintf(lines[0].componentId, sizeof(lines[0].componentId), "R101");
    std::snprintf(lines[0].name, sizeof(lines[0].name), "Resistor 10k");
    lines[0].required = 10;
    lines[0].available = 8;
    lines[0].shortage = 2;
    lines[0].lineCost = 3.00;
    lines[0].found = 1;

    std::snprintf(lines[1].componentId, sizeof(lines[1].componentId), "C201");
    std::snprintf(lines[1].name, sizeof(lines[1].name), "Capacitor 100uF");
    lines[1].required = 5;
    lines[1].available = 40;
    lines[1].found = 1;

    testing::internal::CaptureStdout();
    printKitReport(lines, 2, 3.00, 0);
    std::string out = testing::internal::GetCapturedStdout();

    EXPECT_TRUE(contains(out, "SHORT by 2"));
    EXPECT_TRUE(contains(out, "OK"));
    EXPECT_TRUE(contains(out, "Kit cannot be built"));
    EXPECT_TRUE(contains(out, "Rs 3.00"));
    EXPECT_FALSE(contains(out, "Note:"));
}

TEST(ReportOutput, KitReportWhenKitCanBeBuilt)
{
    KitLine line;
    std::memset(&line, 0, sizeof(line));
    std::snprintf(line.componentId, sizeof(line.componentId), "C201");
    std::snprintf(line.name, sizeof(line.name), "Capacitor 100uF");
    line.required = 5;
    line.available = 40;
    line.found = 1;

    testing::internal::CaptureStdout();
    printKitReport(&line, 1, 0.0, 1);
    std::string out = testing::internal::GetCapturedStdout();

    EXPECT_TRUE(contains(out, "Kit can be built"));
    EXPECT_TRUE(contains(out, "Rs 0.00"));
}

TEST(ReportOutput, KitReportExplainsPartsMissingFromInventory)
{
    KitLine line;
    std::memset(&line, 0, sizeof(line));
    std::snprintf(line.componentId, sizeof(line.componentId), "ZZZ999");
    std::snprintf(line.name, sizeof(line.name), "NOT IN INVENTORY");
    line.required = 3;
    line.shortage = 3;
    line.found = 0;

    testing::internal::CaptureStdout();
    printKitReport(&line, 1, 0.0, 0);
    std::string out = testing::internal::GetCapturedStdout();

    EXPECT_TRUE(contains(out, "NOT IN INVENTORY"));
    EXPECT_TRUE(contains(out, "Note:"));
}

TEST(ReportOutput, KitReportWithNoLinesSaysSo)
{
    testing::internal::CaptureStdout();
    printKitReport(NULL, 0, 0.0, 0);
    std::string out = testing::internal::GetCapturedStdout();

    EXPECT_TRUE(contains(out, "No kit items"));
}
