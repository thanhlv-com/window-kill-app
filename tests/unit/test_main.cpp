#include "test_runner.hpp"

#include <exception>
#include <iostream>

int main() {
    int passedCount = 0;
    int failedCount = 0;

    for (const auto& testCase : test::registry()) {
        try {
            testCase.run();
            std::cout << "[PASS] " << testCase.name << "\n";
            ++passedCount;
        } catch (const std::exception& exception) {
            std::cerr << "[FAIL] " << testCase.name << " - " << exception.what() << "\n";
            ++failedCount;
        } catch (...) {
            std::cerr << "[FAIL] " << testCase.name << " - unknown exception\n";
            ++failedCount;
        }
    }

    std::cout << "\nTotal: " << (passedCount + failedCount)
              << ", Passed: " << passedCount
              << ", Failed: " << failedCount << "\n";

    return failedCount == 0 ? 0 : 1;
}
