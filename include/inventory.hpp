#pragma once
// stockroom: a small inventory library. Names are matched case-insensitively
// ("apples" and "Apples" are the same item) but keep the spelling first used.

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace stockroom {

struct Item {
    std::string name;
    std::int64_t quantity = 0;
    std::int64_t reorderAt = 0;  // warn when quantity drops to this level or below (0 = never)
};

class InventoryError : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

class Inventory {
public:
    // Adds stock. Creates the item if it doesn't exist. Returns the new quantity.
    std::int64_t add(const std::string& name, std::int64_t quantity);
    // Removes stock (a sale, say). Refuses to go below zero. Returns the new quantity.
    std::int64_t take(const std::string& name, std::int64_t quantity);
    // Sets the quantity outright (after a stock count).
    void set(const std::string& name, std::int64_t quantity);
    void setReorderLevel(const std::string& name, std::int64_t level);
    // Deletes the item completely.
    void erase(const std::string& name);

    std::optional<Item> find(const std::string& name) const;
    std::vector<Item> search(const std::string& text) const;  // substring, case-insensitive
    std::vector<Item> lowStock() const;
    const std::vector<Item>& items() const { return items_; }  // sorted by name
    std::int64_t totalUnits() const;
    bool empty() const { return items_.empty(); }

    // CSV with a header row: name,quantity,reorder_at
    void save(const std::string& path) const;
    static Inventory load(const std::string& path);  // a missing file gives an empty inventory
    std::string toCsv() const;
    static Inventory fromCsv(const std::string& text);

private:
    std::vector<Item> items_;
    Item* lookup(const std::string& name);
    const Item* lookup(const std::string& name) const;
    Item& require(const std::string& name);
    Item& insert(const std::string& name);  // new item with 0 stock, keeps items_ sorted
};

std::string normalise(const std::string& name);  // trims and collapses inner whitespace
std::string lower(std::string s);

}  // namespace stockroom
