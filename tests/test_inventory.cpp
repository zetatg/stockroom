// Tiny self-contained test runner, so the project builds with nothing but a C++17 compiler.
#include <cstdio>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "inventory.hpp"

using namespace stockroom;

static int failures = 0;
static std::vector<std::pair<std::string, std::function<void()>>>& tests() {
    static std::vector<std::pair<std::string, std::function<void()>>> t;
    return t;
}
struct Reg { Reg(const char* n, std::function<void()> f) { tests().emplace_back(n, std::move(f)); } };
#define TEST(name) static void name(); static Reg reg_##name(#name, name); static void name()
#define CHECK(cond) do { if (!(cond)) { std::cerr << "  FAIL " << __LINE__ << ": " #cond "\n"; ++failures; } } while (0)
#define CHECK_THROWS(expr) do { bool t_ = false; try { expr; } catch (const InventoryError&) { t_ = true; } \
    if (!t_) { std::cerr << "  FAIL " << __LINE__ << ": expected error from " #expr "\n"; ++failures; } } while (0)

TEST(add_creates_and_merges) {
    Inventory inv;
    CHECK(inv.add("Apples", 20) == 20);
    CHECK(inv.add("  apples ", 5) == 25);  // same item, different case and spacing
    CHECK(inv.items().size() == 1);
    CHECK(inv.find("APPLES")->name == "Apples");  // first spelling wins
}

TEST(items_stay_sorted) {
    Inventory inv;
    inv.add("pears", 1);
    inv.add("Apples", 1);
    inv.add("bananas", 1);
    CHECK(inv.items()[0].name == "Apples");
    CHECK(inv.items()[2].name == "pears");
}

TEST(take_refuses_to_go_negative) {
    Inventory inv;
    inv.add("Milk", 3);
    CHECK(inv.take("milk", 2) == 1);
    CHECK_THROWS(inv.take("milk", 2));
    CHECK(inv.find("Milk")->quantity == 1);
    CHECK_THROWS(inv.take("Bread", 1));
}

TEST(bad_input_is_rejected) {
    Inventory inv;
    CHECK_THROWS(inv.add("", 5));
    CHECK_THROWS(inv.add("   ", 5));
    CHECK_THROWS(inv.add("Eggs", 0));
    CHECK_THROWS(inv.add("Eggs", -4));
    CHECK_THROWS(inv.add(std::string(61, 'x'), 1));
    CHECK_THROWS(inv.set("Ghost", 1));
    CHECK(inv.empty());
}

TEST(set_and_erase) {
    Inventory inv;
    inv.add("Rice", 10);
    inv.set("rice", 0);
    CHECK(inv.find("Rice")->quantity == 0);
    inv.erase("RICE");
    CHECK(!inv.find("Rice"));
    CHECK_THROWS(inv.erase("Rice"));
}

TEST(low_stock) {
    Inventory inv;
    inv.add("Tea", 4);
    inv.add("Coffee", 30);
    inv.setReorderLevel("tea", 5);
    inv.setReorderLevel("coffee", 5);
    auto low = inv.lowStock();
    CHECK(low.size() == 1 && low[0].name == "Tea");
    inv.add("Tea", 10);
    CHECK(inv.lowStock().empty());
}

TEST(search_is_case_insensitive_substring) {
    Inventory inv;
    inv.add("Green Apples", 1);
    inv.add("Red apples", 1);
    inv.add("Pears", 1);
    CHECK(inv.search("APPLE").size() == 2);
    CHECK(inv.search("zzz").empty());
}

TEST(csv_round_trip_with_awkward_names) {
    Inventory inv;
    inv.add("Nuts, salted", 7);
    inv.add("12\" pizza box", 40);
    inv.add("Soap", 1);
    inv.setReorderLevel("Soap", 3);
    inv.set("Soap", 0);
    Inventory back = Inventory::fromCsv(inv.toCsv());
    CHECK(back.items().size() == 3);
    CHECK(back.find("nuts, salted")->quantity == 7);
    CHECK(back.find("12\" pizza box")->quantity == 40);
    CHECK(back.find("soap")->quantity == 0);
    CHECK(back.find("soap")->reorderAt == 3);
}

TEST(csv_errors_name_the_line) {
    bool caught = false;
    try {
        Inventory::fromCsv("name,quantity\nApples,20\nPears,lots\n");
    } catch (const InventoryError& e) {
        caught = std::string(e.what()).find("line 3") != std::string::npos;
    }
    CHECK(caught);
    CHECK_THROWS(Inventory::fromCsv("Apples,1\napples,2\n"));  // duplicate
    CHECK(Inventory::fromCsv("Apples,1\r\n\r\nPears,2\r\n").items().size() == 2);  // Windows line endings
}

TEST(save_and_load_file) {
    const std::string path = "stockroom_test.csv";
    Inventory inv;
    inv.add("Flour", 12);
    inv.save(path);
    Inventory back = Inventory::load(path);
    CHECK(back.find("flour")->quantity == 12);
    std::remove(path.c_str());
    CHECK(Inventory::load(path).empty());  // missing file = empty inventory
}

int main() {
    for (auto& [name, fn] : tests()) {
        int before = failures;
        try {
            fn();
        } catch (const std::exception& e) {
            std::cerr << "  FAIL: unexpected exception: " << e.what() << "\n";
            ++failures;
        }
        std::cout << (failures == before ? "ok   " : "FAIL ") << name << "\n";
    }
    std::cout << tests().size() << " tests, " << failures << " failures\n";
    return failures ? 1 : 0;
}
