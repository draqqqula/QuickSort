#include "pch.h"

#include <algorithm>
#include <functional>
#include <iterator>
#include <string>
#include <utility>
#include <vector>
#include "../QuickSort/QuickSort.cpp"

namespace
{
    // Тип без копирующих операций. Позволяет проверить, что сортировка
    // действительно работает с перемещаемыми, но некопируемыми объектами.
    struct MoveOnlyValue
    {
        explicit MoveOnlyValue(int value) noexcept
            : value(value)
        {
        }

        MoveOnlyValue(const MoveOnlyValue&) = delete;
        MoveOnlyValue& operator=(const MoveOnlyValue&) = delete;

        MoveOnlyValue(MoveOnlyValue&& other) noexcept
            : value(other.value)
        {
            other.value = -1;
        }

        MoveOnlyValue& operator=(MoveOnlyValue&& other) noexcept
        {
            if (this != &other)
            {
                value = other.value;
                other.value = -1;
            }
            return *this;
        }

        int value;
    };
}

TEST(QuickSortTests, EmptyRangeDoesNotChangeMemory)
{
    int values[] = { 42 };

    ::sort(values, values, std::less<int>{});

    EXPECT_EQ(values[0], 42);
}

TEST(QuickSortTests, SingleElementRange)
{
    int values[] = { 7 };

    ::sort(values, values + 1, std::less<int>{});

    EXPECT_EQ(values[0], 7);
}

TEST(QuickSortTests, TwoElementsInReverseOrder)
{
    int values[] = { 2, 1 };

    ::sort(values, values + 2, std::less<int>{});

    EXPECT_EQ(values[0], 1);
    EXPECT_EQ(values[1], 2);
}

TEST(QuickSortTests, AlreadySortedArray)
{
    int values[] = { -5, -2, 0, 3, 8, 12 };

    ::sort(values, values + 6, std::less<int>{});

    EXPECT_TRUE(std::is_sorted(std::begin(values), std::end(values)));
    EXPECT_EQ(values[0], -5);
    EXPECT_EQ(values[5], 12);
}

TEST(QuickSortTests, ReverseSortedArray)
{
    int values[] = { 9, 8, 7, 6, 5, 4, 3, 2, 1, 0 };

    ::sort(values, values + 10, std::less<int>{});

    EXPECT_TRUE(std::is_sorted(std::begin(values), std::end(values)));
    EXPECT_EQ(values[0], 0);
    EXPECT_EQ(values[9], 9);
}

TEST(QuickSortTests, ArrayWithDuplicatesAndNegativeValues)
{
    int values[] = { 3, -1, 3, 0, -7, 3, -1, 10, 0, -7 };
    const std::vector<int> expected = {
        -7, -7, -1, -1, 0, 0, 3, 3, 3, 10
    };

    ::sort(values, values + 10, std::less<int>{});

    EXPECT_TRUE(std::equal(std::begin(values), std::end(values),
        expected.begin(), expected.end()));
}

TEST(QuickSortTests, AllElementsAreEqual)
{
    int values[] = { 5, 5, 5, 5, 5, 5, 5, 5 };

    ::sort(values, values + 8, std::less<int>{});

    EXPECT_TRUE(std::all_of(std::begin(values), std::end(values),
        [](int value) { return value == 5; }));
}

TEST(QuickSortTests, SortsInDescendingOrderWithCustomComparator)
{
    int values[] = { 1, 8, -3, 4, 8, 0, 12, -9 };

    ::sort(values, values + 8, std::greater<int>{});

    EXPECT_TRUE(std::is_sorted(std::begin(values), std::end(values),
        std::greater<int>{}));
    EXPECT_EQ(values[0], 12);
    EXPECT_EQ(values[7], -9);
}

TEST(QuickSortTests, SortsStrings)
{
    std::string values[] = {
        "pear", "apple", "orange", "banana", "grape", "apple"
    };
    const std::vector<std::string> expected = {
        "apple", "apple", "banana", "grape", "orange", "pear"
    };

    ::sort(values, values + 6, std::less<std::string>{});

    EXPECT_TRUE(std::equal(std::begin(values), std::end(values),
        expected.begin(), expected.end()));
}

TEST(QuickSortTests, SortsStringsWithCustomComparator)
{
    std::string values[] = { "pear", "fig", "banana", "kiwi", "plum" };

    // Сначала строки меньшей длины, при равной длине — лексикографически.
    const auto byLengthThenAlphabetically =
        [](const std::string& left, const std::string& right)
        {
            if (left.size() != right.size())
            {
                return left.size() < right.size();
            }
            return left < right;
        };

    ::sort(values, values + 5, byLengthThenAlphabetically);

    EXPECT_TRUE(std::is_sorted(std::begin(values), std::end(values),
        byLengthThenAlphabetically));
    EXPECT_EQ(values[0], "fig");
    EXPECT_EQ(values[1], "kiwi");
}

TEST(QuickSortTests, SupportsMoveOnlyElements)
{
    MoveOnlyValue values[] = {
        MoveOnlyValue{ 4 },
        MoveOnlyValue{ 1 },
        MoveOnlyValue{ 5 },
        MoveOnlyValue{ 2 },
        MoveOnlyValue{ 3 }
    };

    ::sort(values, values + 5,
        [](const MoveOnlyValue& left, const MoveOnlyValue& right)
        {
            return left.value < right.value;
        });

    for (int i = 0; i < 5; ++i)
    {
        EXPECT_EQ(values[i].value, i + 1);
    }
}

TEST(QuickSortTests, LargeArrayMatchesStandardLibraryResult)
{
    constexpr std::size_t Size = 50000;
    std::vector<int> values;
    values.reserve(Size);

    // Детерминированные данные с отрицательными числами и повторами.
    for (std::size_t i = 0; i < Size; ++i)
    {
        const int value = static_cast<int>((i * 7919) % 2003) - 1001;
        values.push_back(value);
    }

    std::vector<int> expected = values;
    std::sort(expected.begin(), expected.end());

    ::sort(values.data(), values.data() + values.size(), std::less<int>{});

    EXPECT_EQ(values, expected);
}

TEST(QuickSortTests, SortsOnlyTheSpecifiedSubrange)
{
    int values[] = { 100, 5, 4, 3, 2, 1, 200 };

    ::sort(values + 1, values + 6, std::less<int>{});

    EXPECT_EQ(values[0], 100);
    EXPECT_EQ(values[1], 1);
    EXPECT_EQ(values[2], 2);
    EXPECT_EQ(values[3], 3);
    EXPECT_EQ(values[4], 4);
    EXPECT_EQ(values[5], 5);
    EXPECT_EQ(values[6], 200);
}
