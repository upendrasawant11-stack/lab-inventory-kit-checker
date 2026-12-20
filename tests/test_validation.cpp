/*
 * test_validation.cpp
 * gTest unit tests for validation.c (design test IDs T-01 to T-08, plus parsing tests).
 */
#include <gtest/gtest.h>

extern "C" {
#include "validation.h"
}

/* ---------- isValidId ---------- */

TEST(IdValidation, AcceptsNormalId)                       /* T-01 */
{
    EXPECT_EQ(1, isValidId("R101"));
}

TEST(IdValidation, RejectsTooShortId)                     /* T-02 */
{
    EXPECT_EQ(0, isValidId("R1"));
}

TEST(IdValidation, RejectsNullId)                         /* T-03 */
{
    EXPECT_EQ(0, isValidId(NULL));
}

TEST(IdValidation, AcceptsLengthBoundaries)
{
    EXPECT_EQ(1, isValidId("ABC"));          /* shortest: 3 characters  */
    EXPECT_EQ(1, isValidId("ABCDEFGHIJ"));   /* longest: 10 characters  */
}

TEST(IdValidation, RejectsTooLongId)
{
    EXPECT_EQ(0, isValidId("ABCDEFGHIJK"));  /* 11 characters */
}

TEST(IdValidation, RejectsSpecialCharactersAndSpaces)
{
    EXPECT_EQ(0, isValidId("R-101"));
    EXPECT_EQ(0, isValidId("R 101"));
    EXPECT_EQ(0, isValidId(""));
}

/* ---------- isValidName ---------- */

TEST(NameValidation, AcceptsNormalName)
{
    EXPECT_EQ(1, isValidName("Resistor 10k"));
}

TEST(NameValidation, RejectsEmptyBlankAndNull)
{
    EXPECT_EQ(0, isValidName(""));
    EXPECT_EQ(0, isValidName("    "));
    EXPECT_EQ(0, isValidName(NULL));
}

TEST(NameValidation, RejectsTooLongName)
{
    /* 29 characters is the longest allowed, 30 is too long. */
    EXPECT_EQ(1, isValidName("12345678901234567890123456789"));
    EXPECT_EQ(0, isValidName("123456789012345678901234567890"));
}

TEST(NameValidation, RejectsPipeAndControlCharacters)
{
    EXPECT_EQ(0, isValidName("Cap|100uF"));
    EXPECT_EQ(0, isValidName("Cap\t100uF"));
    EXPECT_EQ(0, isValidName("Cap\n"));
}

/* ---------- isValidQuantity ---------- */

TEST(QuantityValidation, AcceptsZero)                     /* T-04 */
{
    EXPECT_EQ(1, isValidQuantity(0));
}

TEST(QuantityValidation, AcceptsMaximum)                  /* T-05 */
{
    EXPECT_EQ(1, isValidQuantity(10000));
}

TEST(QuantityValidation, RejectsOutOfRange)               /* T-06 */
{
    EXPECT_EQ(0, isValidQuantity(-1));
    EXPECT_EQ(0, isValidQuantity(10001));
}

/* ---------- isValidPrice ---------- */

TEST(PriceValidation, AcceptsMinimumPrice)                /* T-07 */
{
    EXPECT_EQ(1, isValidPrice(0.01));
}

TEST(PriceValidation, RejectsZeroAndNegative)             /* T-08 */
{
    EXPECT_EQ(0, isValidPrice(0.0));
    EXPECT_EQ(0, isValidPrice(-5.0));
}

TEST(PriceValidation, AcceptsAndRejectsMaximumBoundary)
{
    EXPECT_EQ(1, isValidPrice(100000.00));
    EXPECT_EQ(0, isValidPrice(100000.01));
}

/* ---------- isValidType ---------- */

TEST(TypeValidation, ChecksRange)
{
    EXPECT_EQ(1, isValidType(0));
    EXPECT_EQ(1, isValidType(TYPE_COUNT - 1));
    EXPECT_EQ(0, isValidType(-1));
    EXPECT_EQ(0, isValidType(TYPE_COUNT));
}

/* ---------- parseIntInRange ---------- */

TEST(ParseInt, AcceptsValidNumber)
{
    int value = -1;
    EXPECT_EQ(SUCCESS, parseIntInRange("42", 0, 100, &value));
    EXPECT_EQ(42, value);
}

TEST(ParseInt, AcceptsBoundaryValues)
{
    int value = -1;
    EXPECT_EQ(SUCCESS, parseIntInRange("0", 0, 8, &value));
    EXPECT_EQ(0, value);
    EXPECT_EQ(SUCCESS, parseIntInRange("8", 0, 8, &value));
    EXPECT_EQ(8, value);
}

TEST(ParseInt, RejectsOutOfRange)
{
    int value = -1;
    EXPECT_EQ(ERR_INVALID, parseIntInRange("9", 0, 8, &value));
    EXPECT_EQ(ERR_INVALID, parseIntInRange("-1", 0, 8, &value));
    EXPECT_EQ(-1, value);                      /* output must stay unchanged */
}

TEST(ParseInt, RejectsLettersDecimalsAndEmpty)
{
    int value = -1;
    EXPECT_EQ(ERR_INVALID, parseIntInRange("abc", 0, 100, &value));
    EXPECT_EQ(ERR_INVALID, parseIntInRange("2.5", 0, 100, &value));
    EXPECT_EQ(ERR_INVALID, parseIntInRange("12abc", 0, 100, &value));
    EXPECT_EQ(ERR_INVALID, parseIntInRange("", 0, 100, &value));
    EXPECT_EQ(ERR_INVALID, parseIntInRange("99999999999999999999", 0, 100, &value));
}

TEST(ParseInt, RejectsNullArguments)
{
    int value = 0;
    EXPECT_EQ(ERR_NULL, parseIntInRange(NULL, 0, 100, &value));
    EXPECT_EQ(ERR_NULL, parseIntInRange("5", 0, 100, NULL));
}

/* ---------- parseDoubleInRange ---------- */

TEST(ParseDouble, AcceptsValidNumber)
{
    double value = 0.0;
    EXPECT_EQ(SUCCESS, parseDoubleInRange("1.50", 0.01, 100.0, &value));
    EXPECT_DOUBLE_EQ(1.5, value);
}

TEST(ParseDouble, RejectsBadText)
{
    double value = 0.0;
    EXPECT_EQ(ERR_INVALID, parseDoubleInRange("abc", 0.01, 100.0, &value));
    EXPECT_EQ(ERR_INVALID, parseDoubleInRange("1.5x", 0.01, 100.0, &value));
    EXPECT_EQ(ERR_INVALID, parseDoubleInRange("", 0.01, 100.0, &value));
}

TEST(ParseDouble, RejectsOutOfRangeAndNanInf)
{
    double value = 0.0;
    EXPECT_EQ(ERR_INVALID, parseDoubleInRange("0", 0.01, 100.0, &value));
    EXPECT_EQ(ERR_INVALID, parseDoubleInRange("100.01", 0.01, 100.0, &value));
    EXPECT_EQ(ERR_INVALID, parseDoubleInRange("nan", 0.01, 100.0, &value));
    EXPECT_EQ(ERR_INVALID, parseDoubleInRange("inf", 0.01, 100.0, &value));
}

TEST(ParseDouble, RejectsNullArguments)
{
    double value = 0.0;
    EXPECT_EQ(ERR_NULL, parseDoubleInRange(NULL, 0.01, 100.0, &value));
    EXPECT_EQ(ERR_NULL, parseDoubleInRange("1.0", 0.01, 100.0, NULL));
}
