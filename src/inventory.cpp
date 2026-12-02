#include "inventory.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <limits>
#include <sstream>

namespace stockroom {

namespace {

constexpr std::int64_t kMax = 1'000'000'000;  // sanity cap per item

void checkQuantity(std::int64_t q, bool allowZero) {
    if (q < 0 || (!allowZero && q == 0)) {
        throw InventoryError(allowZero ? "quantity can't be negative" : "quantity must be at least 1");
    }
    if (q > kMax) throw InventoryError("quantity is too large");
}

std::string checkedName(const std::string& raw) {
    std::string n = normalise(raw);
    if (n.empty()) throw InventoryError("item name can't be empty");
    if (n.size() > 60) throw InventoryError("item name is too long (60 characters max)");
    return n;
}

// Minimal CSV field handling: quote when needed, double inner quotes.
std::string csvField(const std::string& s) {
    if (s.find_first_of(",\"\n\r") == std::string::npos) return s;
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += '"';
        out += c;
    }
    return out + "\"";
}

std::vector<std::string> csvSplit(const std::string& line) {
    std::vector<std::string> fields;
    std::string cur;
    bool quoted = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (quoted) {
            if (c == '"' && i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; }
            else if (c == '"') quoted = false;
            else cur += c;
        } else if (c == '"') quoted = true;
        else if (c == ',') { fields.push_back(cur); cur.clear(); }
        else cur += c;
    }
    fields.push_back(cur);
    return fields;
}

std::int64_t parseCount(const std::string& s, int line) {
    try {
        std::size_t used = 0;
        long long v = std::stoll(s, &used);
        if (used != s.size() || v < 0) throw std::invalid_argument("bad");
        return v;
    } catch (const std::exception&) {
        throw InventoryError("line " + std::to_string(line) + ": \"" + s + "\" is not a valid quantity");
    }
}

}  // namespace

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

std::string normalise(const std::string& name) {
    std::string out;
    bool space = false;
    for (unsigned char c : name) {
        if (std::isspace(c)) { space = !out.empty(); continue; }
        if (space) { out += ' '; space = false; }
        out += static_cast<char>(c);
    }
    return out;
}

Item* Inventory::lookup(const std::string& name) {
    const std::string key = lower(normalise(name));
    for (auto& it : items_) if (lower(it.name) == key) return &it;
    return nullptr;
}

const Item* Inventory::lookup(const std::string& name) const {
    return const_cast<Inventory*>(this)->lookup(name);
}

Item& Inventory::require(const std::string& name) {
    Item* it = lookup(name);
    if (!it) throw InventoryError("no item called \"" + normalise(name) + "\"");
    return *it;
}

std::int64_t Inventory::add(const std::string& rawName, std::int64_t quantity) {
    checkQuantity(quantity, false);
    std::string name = checkedName(rawName);
    if (Item* it = lookup(name)) {
        if (it->quantity + quantity > kMax) throw InventoryError("quantity is too large");
        return it->quantity += quantity;
    }
    insert(name).quantity = quantity;
    return quantity;
}

Item& Inventory::insert(const std::string& name) {
    items_.push_back({name, 0, 0});
    std::sort(items_.begin(), items_.end(), [](const Item& a, const Item& b) { return lower(a.name) < lower(b.name); });
    return *lookup(name);
}

std::int64_t Inventory::take(const std::string& name, std::int64_t quantity) {
    checkQuantity(quantity, false);
    Item& it = require(name);
    if (quantity > it.quantity) {
        throw InventoryError("only " + std::to_string(it.quantity) + " " + it.name + " in stock");
    }
    return it.quantity -= quantity;
}

void Inventory::set(const std::string& name, std::int64_t quantity) {
    checkQuantity(quantity, true);
    require(name).quantity = quantity;
}

void Inventory::setReorderLevel(const std::string& name, std::int64_t level) {
    checkQuantity(level, true);
    require(name).reorderAt = level;
}

void Inventory::erase(const std::string& name) {
    Item& it = require(name);
    items_.erase(items_.begin() + (&it - items_.data()));
}

std::optional<Item> Inventory::find(const std::string& name) const {
    if (const Item* it = lookup(name)) return *it;
    return std::nullopt;
}

std::vector<Item> Inventory::search(const std::string& text) const {
    const std::string needle = lower(normalise(text));
    std::vector<Item> out;
    for (const auto& it : items_) if (lower(it.name).find(needle) != std::string::npos) out.push_back(it);
    return out;
}

std::vector<Item> Inventory::lowStock() const {
    std::vector<Item> out;
    for (const auto& it : items_) if (it.reorderAt > 0 && it.quantity <= it.reorderAt) out.push_back(it);
    return out;
}

std::int64_t Inventory::totalUnits() const {
    std::int64_t n = 0;
    for (const auto& it : items_) n += it.quantity;
    return n;
}

std::string Inventory::toCsv() const {
    std::ostringstream out;
    out << "name,quantity,reorder_at\n";
    for (const auto& it : items_) out << csvField(it.name) << ',' << it.quantity << ',' << it.reorderAt << '\n';
    return out.str();
}

Inventory Inventory::fromCsv(const std::string& text) {
    Inventory inv;
    std::istringstream in(text);
    std::string line;
    int n = 0;
    while (std::getline(in, line)) {
        ++n;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (normalise(line).empty()) continue;
        if (n == 1 && lower(line).rfind("name,", 0) == 0) continue;  // header
        auto f = csvSplit(line);
        if (f.size() < 2) throw InventoryError("line " + std::to_string(n) + ": expected name,quantity");
        std::int64_t qty = parseCount(normalise(f[1]), n);
        std::int64_t reorder = f.size() > 2 && !normalise(f[2]).empty() ? parseCount(normalise(f[2]), n) : 0;
        std::string name = checkedName(f[0]);
        if (inv.lookup(name)) throw InventoryError("line " + std::to_string(n) + ": \"" + name + "\" appears twice");
        checkQuantity(qty, true);
        checkQuantity(reorder, true);
        Item& it = inv.insert(name);
        it.quantity = qty;
        it.reorderAt = reorder;
    }
    return inv;
}

void Inventory::save(const std::string& path) const {
    // Write to a temp file first so a crash can't leave half a file behind.
    const std::string tmp = path + ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) throw InventoryError("can't write " + path);
        out << toCsv();
        if (!out.flush()) throw InventoryError("can't write " + path);
    }
    std::remove(path.c_str());
    if (std::rename(tmp.c_str(), path.c_str()) != 0) throw InventoryError("can't write " + path);
}

Inventory Inventory::load(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return Inventory{};
    std::ostringstream buf;
    buf << in.rdbuf();
    return fromCsv(buf.str());
}

}  // namespace stockroom
