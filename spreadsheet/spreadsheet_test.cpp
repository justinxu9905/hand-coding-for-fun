#include <cstdlib>
#include <iostream>
#include <string>

#include "spreadsheet.cpp"

namespace {

int failures = 0;

void expect_equal(const std::string& actual, const std::string& expected,
                  const char* description) {
    if (actual == expected) {
        std::cout << "[PASS] " << description << '\n';
        return;
    }

    std::cerr << "[FAIL] " << description << ": expected " << expected
              << ", got " << actual << '\n';
    ++failures;
}

void test_set_and_get_values() {
    Spreadsheet sheet;

    sheet.set("A1", "5");
    sheet.set("B2", "0");
    expect_equal(sheet.get("A1"), "5", "get returns the stored integer");
    expect_equal(sheet.get("B2"), "0", "get returns zero");

    sheet.set("A1", "12");
    expect_equal(sheet.get("A1"), "12", "set replaces an existing value");
    expect_equal(sheet.get("B2"), "0", "overwriting one cell leaves other cells intact");
}

void test_formula_with_numbers() {
    Spreadsheet sheet;

    sheet.set("C10", "= 2 + 3 + 10");
    expect_equal(sheet.get("C10"), "15", "get adds the numbers in a formula");
}

void test_formulas_with_cell_references() {
    Spreadsheet sheet;

    sheet.set("A1", "4");
    sheet.set("B2", "6");
    sheet.set("C10", "= A1 + B2 + 5");
    sheet.set("D1", "= C10 + A1");
    expect_equal(sheet.get("C10"), "15", "get adds cell values and numbers");
    expect_equal(sheet.get("D1"), "19", "get evaluates a referenced formula");

    sheet.set("A1", "8");
    expect_equal(sheet.get("C10"), "19", "formulas use the updated cell value");
    expect_equal(sheet.get("D1"), "27", "updates reach nested formulas");

    sheet.set("C10", "7");
    expect_equal(sheet.get("C10"), "7", "set replaces a formula with an integer");
    expect_equal(sheet.get("D1"), "15", "dependent formulas use the replacement value");
}

}  // namespace

int main() {
    test_set_and_get_values();
    test_formula_with_numbers();
    test_formulas_with_cell_references();

    if (failures != 0) {
        std::cerr << failures << " assertion(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "All spreadsheet tests passed.\n";
    return EXIT_SUCCESS;
}
