#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <stdexcept>
#include <vector>
#include "QuickSort.cpp"

struct IntLess
{
    bool operator()(const int& a, const int& b) const
    {
        return a < b;
    }
};

using Clock = std::chrono::steady_clock;


void fill_reverse(
    std::vector<int>& data,
    std::size_t n,
    std::size_t repetitions)
{
    for (std::size_t r = 0; r < repetitions; ++r)
    {
        int* current = data.data() + r * n;

        for (std::size_t i = 0; i < n; ++i)
        {
            current[i] = static_cast<int>(n - i);
        }
    }
}


template<typename Sorter>
double measure_batch_us(
    std::size_t n,
    std::size_t repetitions,
    Sorter& sorter)
{
    std::vector<int> data(n * repetitions);

    fill_reverse(data, n, repetitions);

    const auto start = Clock::now();

    for (std::size_t r = 0; r < repetitions; ++r)
    {
        int* first = data.data() + r * n;
        int* last = first + n;

        sorter(first, last);
    }

    const auto finish = Clock::now();

    for (std::size_t r = 0; r < repetitions; ++r)
    {
        const int* first = data.data() + r * n;
        const int* last = first + n;

        if (!std::is_sorted(first, last))
        {
            throw std::runtime_error(
                "Sorting algorithm produced an incorrect result!");
        }
    }

    return std::chrono::duration<double, std::micro>(
        finish - start).count();
}


template<typename Sorter>
std::size_t choose_repetitions(
    std::size_t n,
    Sorter& sorter)
{
    constexpr double TargetTimeUs = 3000.0;
    constexpr std::size_t MaxRepetitions = 200000;

    std::size_t repetitions = 8;

    for (int attempt = 0; attempt < 12; ++attempt)
    {
        const double elapsed = measure_batch_us(
            n, repetitions, sorter);

        if (elapsed >= TargetTimeUs ||
            repetitions >= MaxRepetitions)
        {
            return repetitions;
        }

        double multiplier = 10.0;

        if (elapsed > 0.0)
        {
            multiplier = TargetTimeUs / elapsed;
        }

        if (multiplier < 2.0)
        {
            multiplier = 2.0;
        }

        if (multiplier > 10.0)
        {
            multiplier = 10.0;
        }

        const std::size_t factor =
            static_cast<std::size_t>(std::ceil(multiplier));

        if (repetitions > MaxRepetitions / factor)
        {
            repetitions = MaxRepetitions;
        }
        else
        {
            repetitions *= factor;
        }
    }

    return repetitions;
}


int main()
{
    std::ofstream quickFile("quicksort.tsv");
    std::ofstream insertionFile("insertion_sort.tsv");

    if (!quickFile.is_open() || !insertionFile.is_open())
    {
        std::cerr << "Cannot create output files!" << std::endl;
        return 1;
    }

    quickFile.imbue(std::locale("ru_RU.UTF-8"));
    insertionFile.imbue(std::locale("ru_RU.UTF-8"));

    quickFile
        << "N\tAverage_time_us\tRepetitions_per_sample\n";

    insertionFile
        << "N\tAverage_time_us\tRepetitions_per_sample\n";

    auto quickSorter = [](int* first, int* last)
        {
            IntLess comp;
            quicksort(first, last, comp);
        };

    auto insertionSorter = [](int* first, int* last)
        {
            IntLess comp;
            insertion_sort(first, last, comp);
        };


    constexpr std::size_t MinSize = 2;
    constexpr std::size_t MaxSize = 1024;
    constexpr int Samples = 9;
    constexpr std::size_t WarmupRepetitions = 4;

    std::cout << "Experiment started..." << std::endl;

    for (std::size_t n = MinSize; n <= MaxSize; ++n)
    {
        std::cout << "Array size: " << n << std::endl;

        // прогрев
        (void)measure_batch_us(
            n, WarmupRepetitions, quickSorter);

        (void)measure_batch_us(
            n, WarmupRepetitions, insertionSorter);

        // подбор числа повторений
        const std::size_t quickRepetitions =
            choose_repetitions(n, quickSorter);

        const std::size_t insertionRepetitions =
            choose_repetitions(n, insertionSorter);

        //основные измерения
        double quickSum = 0.0;
        double insertionSum = 0.0;

        for (int sample = 0; sample < Samples; ++sample)
        {
            double quickTime;
            double insertionTime;

            if (sample % 2 == 0)
            {
                // QuickSort.
                quickTime = measure_batch_us(
                    n, quickRepetitions, quickSorter)
                    / quickRepetitions;

                insertionTime = measure_batch_us(
                    n, insertionRepetitions, insertionSorter)
                    / insertionRepetitions;
            }
            else
            {
                // insertion sort.
                insertionTime = measure_batch_us(
                    n, insertionRepetitions, insertionSorter)
                    / insertionRepetitions;

                quickTime = measure_batch_us(
                    n, quickRepetitions, quickSorter)
                    / quickRepetitions;
            }

            quickSum += quickTime;
            insertionSum += insertionTime;
        }

        // среднее время
        const double quickAverage = quickSum / Samples;
        const double insertionAverage = insertionSum / Samples;

        quickFile
            << n << '\t'
            << std::fixed << std::setprecision(6)
            << quickAverage << '\t'
            << quickRepetitions << '\n';

        insertionFile
            << n << '\t'
            << std::fixed << std::setprecision(6)
            << insertionAverage << '\t'
            << insertionRepetitions << '\n';
    }

    quickFile.close();
    insertionFile.close();

    std::cout << "\nExperiment completed!" << std::endl;
    std::cout << "Created quicksort.tsv" << std::endl;
    std::cout << "Created insertion_sort.tsv" << std::endl;

    return 0;
}