#include "Performance.h"
#include "BST.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>

using std::cout;
using std::string;

std::vector<PerfResult> runBenchmark()
{
    std::vector<PerfResult> results;
    int sizes[] = {100, 500, 1000};

    // Temporary BST used only for benchmarking
    BST testTree;

    // Generate 26 unique mappings (A-Z -> ! onwards)
    for (int i = 0; i < 26; i++)
    {
        testTree.insert(char('A' + i), char('!' + i));
    }

    for (int size : sizes)
    {
        string message;

        for (int i = 0; i < size; i++)
        {
            message += char('A' + (i % 26));
        }

        double totalMean = 0;

        for (int trial = 0; trial < 3; trial++)
        {
            auto start = std::chrono::high_resolution_clock::now();

            size_t totalOutputSize = 0;

            for (int repeat = 0; repeat < 1000; repeat++)
            {
                string result;

                for (char ch : message)
                {
                    char encoded;

                    if (testTree.search(ch, encoded))
                    {
                        result += encoded;
                    }
                }

                totalOutputSize += result.size();
            }

            auto end = std::chrono::high_resolution_clock::now();

            auto duration =
                std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);

            // Mean time for one encoding operation (microseconds)
            totalMean += duration.count() / 1000.0 / 1000.0;

            // Keep the result observable so the loop is not optimised away
            if (totalOutputSize == 0)
            {
                cout << "";
            }
        }

        PerfResult row;
        row.size   = size;
        row.meanUs = totalMean / 3.0;
        results.push_back(row);
    }

    return results;
}

void performanceAnalysis()
{
    cout << "\n========== PERFORMANCE ANALYSIS ==========\n";

    cout << "\nOperation: Message Encoding\n";
    cout << "Trials per size: 3\n";
    cout << "Repetitions per trial: 1000\n\n";

    cout << std::left
         << std::setw(15) << "Input Size"
         << std::setw(20) << "Mean Time (us)"
         << std::endl;

    cout << "-----------------------------------\n";

    std::vector<PerfResult> results = runBenchmark();

    for (size_t i = 0; i < results.size(); i++)
    {
        cout << std::left
             << std::setw(15) << results[i].size
             << std::fixed << std::setprecision(3)
             << results[i].meanUs << " us\n";
    }

    cout << "\nPerformance analysis completed.\n";
}
