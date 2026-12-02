// stockroom CLI
//
//   stockroom                       interactive menu
//   stockroom add Green apples 20   add stock (names can have spaces)
//   stockroom take Apples 5         remove stock, e.g. after a sale
//   stockroom set Apples 12         set the count after a stock check
//   stockroom reorder Apples 10     warn when Apples drop to 10 or fewer
//   stockroom remove Apples         delete the item
//   stockroom list | low | find app | export
//
// Data lives in inventory.csv in the current folder, or the file given with
// --file PATH or the STOCKROOM_FILE environment variable.

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "inventory.hpp"

using stockroom::Inventory;
using stockroom::InventoryError;
using stockroom::Item;

namespace {

const char* kUsage =
    "usage: stockroom [--file PATH] [command]\n"
    "\n"
    "commands:\n"
    "  add NAME QTY        add stock (creates the item if needed)\n"
    "  take NAME QTY       remove stock\n"
    "  set NAME QTY        set the quantity after a count\n"
    "  reorder NAME LEVEL  warn when stock drops to LEVEL or below (0 turns it off)\n"
    "  remove NAME         delete an item\n"
    "  list                show everything\n"
    "  low                 show items that need reordering\n"
    "  find TEXT           search by name\n"
    "  export              print the inventory as CSV\n"
    "\n"
    "With no command, an interactive menu opens.\n";

std::int64_t parseQty(const std::string& s) {
    std::size_t used = 0;
    long long v = 0;
    try {
        v = std::stoll(s, &used);
    } catch (const std::exception&) {
        used = 0;
    }
    if (used == 0 || used != s.size()) throw InventoryError("\"" + s + "\" is not a whole number");
    return v;
}

std::string plural(std::int64_t n, const std::string& word) {
    return std::to_string(n) + " " + word + (n == 1 ? "" : "s");
}

void printTable(const std::vector<Item>& items, std::ostream& out) {
    if (items.empty()) {
        out << "  (nothing here)\n";
        return;
    }
    std::size_t w = 4;
    for (const auto& it : items) w = std::max(w, it.name.size());
    out << "  " << std::left << std::setw(static_cast<int>(w)) << "Item" << "  " << std::right << std::setw(8)
        << "Qty" << "  " << std::setw(8) << "Reorder" << "\n";
    out << "  " << std::string(w + 20, '-') << "\n";
    for (const auto& it : items) {
        out << "  " << std::left << std::setw(static_cast<int>(w)) << it.name << "  " << std::right << std::setw(8)
            << it.quantity << "  " << std::setw(8) << (it.reorderAt ? std::to_string(it.reorderAt) : "-");
        if (it.reorderAt && it.quantity <= it.reorderAt) out << "  LOW";
        out << "\n";
    }
}

void printLowWarning(const Inventory& inv, const std::string& name, std::ostream& out) {
    auto it = inv.find(name);
    if (it && it->reorderAt && it->quantity <= it->reorderAt) {
        out << "Warning: " << it->name << " is low (" << it->quantity << " left, reorder at " << it->reorderAt << ").\n";
    }
}

// Splits "Green apples 20" into name "Green apples" and 20.
std::pair<std::string, std::int64_t> nameAndNumber(const std::vector<std::string>& args, const std::string& cmd) {
    if (args.size() < 2) throw InventoryError("usage: stockroom " + cmd + " NAME QTY");
    std::string name;
    for (std::size_t i = 0; i + 1 < args.size(); ++i) name += (i ? " " : "") + args[i];
    return {name, parseQty(args.back())};
}

std::string joined(const std::vector<std::string>& args) {
    std::string s;
    for (std::size_t i = 0; i < args.size(); ++i) s += (i ? " " : "") + args[i];
    return s;
}

// Runs one command. Returns true if the inventory changed.
bool run(Inventory& inv, const std::string& cmd, const std::vector<std::string>& args, std::ostream& out) {
    if (cmd == "add") {
        auto [name, qty] = nameAndNumber(args, cmd);
        auto now = inv.add(name, qty);
        out << "Added " << qty << " " << inv.find(name)->name << ". In stock: " << now << ".\n";
        return true;
    }
    if (cmd == "take") {
        auto [name, qty] = nameAndNumber(args, cmd);
        auto now = inv.take(name, qty);
        out << "Took " << qty << " " << inv.find(name)->name << ". In stock: " << now << ".\n";
        printLowWarning(inv, name, out);
        return true;
    }
    if (cmd == "set") {
        auto [name, qty] = nameAndNumber(args, cmd);
        inv.set(name, qty);
        out << inv.find(name)->name << " set to " << qty << ".\n";
        printLowWarning(inv, name, out);
        return true;
    }
    if (cmd == "reorder") {
        auto [name, level] = nameAndNumber(args, cmd);
        inv.setReorderLevel(name, level);
        if (level) out << "Will warn when " << inv.find(name)->name << " drops to " << level << " or fewer.\n";
        else out << "Reorder warning for " << inv.find(name)->name << " turned off.\n";
        printLowWarning(inv, name, out);
        return true;
    }
    if (cmd == "remove") {
        if (args.empty()) throw InventoryError("usage: stockroom remove NAME");
        std::string name = inv.find(joined(args)) ? inv.find(joined(args))->name : joined(args);
        inv.erase(name);
        out << "Removed " << name << ".\n";
        return true;
    }
    if (cmd == "list") {
        printTable(inv.items(), out);
        out << "  " << plural(static_cast<std::int64_t>(inv.items().size()), "item") << ", "
            << plural(inv.totalUnits(), "unit") << " in total\n";
        return false;
    }
    if (cmd == "low") {
        auto low = inv.lowStock();
        if (low.empty()) out << "Nothing needs reordering.\n";
        else printTable(low, out);
        return false;
    }
    if (cmd == "find") {
        if (args.empty()) throw InventoryError("usage: stockroom find TEXT");
        printTable(inv.search(joined(args)), out);
        return false;
    }
    if (cmd == "export") {
        out << inv.toCsv();
        return false;
    }
    throw InventoryError("unknown command \"" + cmd + "\" (try: stockroom help)");
}

std::string prompt(const std::string& label) {
    std::cout << label << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) throw std::ios_base::failure("eof");
    return stockroom::normalise(line);
}

std::int64_t promptQty(const std::string& label) {
    for (;;) {
        std::string s = prompt(label);
        try {
            return parseQty(s);
        } catch (const InventoryError& e) {
            std::cout << "  " << e.what() << ", try again.\n";
        }
    }
}

void interactive(Inventory& inv, const std::string& file) {
    std::cout << "stockroom: " << file << " (" << plural(static_cast<std::int64_t>(inv.items().size()), "item") << ")\n";
    const char* menu =
        "\n  1  Add stock        5  Set reorder level\n"
        "  2  Take stock       6  Remove an item\n"
        "  3  Set quantity     7  Search\n"
        "  4  Show inventory   8  Show low stock\n"
        "  0  Quit\n";
    for (;;) {
        std::cout << menu;
        std::string choice;
        try {
            choice = prompt("> ");
        } catch (const std::ios_base::failure&) {
            std::cout << "\n";
            return;
        }
        if (choice == "0" || choice == "q" || choice == "quit") return;
        try {
            bool changed = false;
            if (choice == "1") changed = run(inv, "add", {prompt("Item name: "), std::to_string(promptQty("Quantity to add: "))}, std::cout);
            else if (choice == "2") changed = run(inv, "take", {prompt("Item name: "), std::to_string(promptQty("Quantity to take: "))}, std::cout);
            else if (choice == "3") changed = run(inv, "set", {prompt("Item name: "), std::to_string(promptQty("New quantity: "))}, std::cout);
            else if (choice == "4") run(inv, "list", {}, std::cout);
            else if (choice == "5") changed = run(inv, "reorder", {prompt("Item name: "), std::to_string(promptQty("Warn at or below: "))}, std::cout);
            else if (choice == "6") changed = run(inv, "remove", {prompt("Item name: ")}, std::cout);
            else if (choice == "7") run(inv, "find", {prompt("Search for: ")}, std::cout);
            else if (choice == "8") run(inv, "low", {}, std::cout);
            else std::cout << "Pick a number from the menu.\n";
            if (changed) inv.save(file);
        } catch (const InventoryError& e) {
            std::cout << "Error: " << e.what() << "\n";
        } catch (const std::ios_base::failure&) {
            std::cout << "\n";
            return;
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    const char* env = std::getenv("STOCKROOM_FILE");
    std::string file = env && *env ? env : "inventory.csv";
    if (args.size() >= 2 && (args[0] == "--file" || args[0] == "-f")) {
        file = args[1];
        args.erase(args.begin(), args.begin() + 2);
    }
    if (!args.empty() && (args[0] == "help" || args[0] == "--help" || args[0] == "-h")) {
        std::cout << kUsage;
        return 0;
    }
    try {
        Inventory inv = Inventory::load(file);
        if (args.empty()) {
            interactive(inv, file);
            return 0;
        }
        std::string cmd = args[0];
        args.erase(args.begin());
        if (run(inv, cmd, args, std::cout)) inv.save(file);
        return 0;
    } catch (const InventoryError& e) {
        std::cerr << "stockroom: " << e.what() << "\n";
        return 1;
    }
}
