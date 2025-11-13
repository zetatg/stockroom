#include <iostream>
#include <string>
#include <map>
using namespace std;

// Global inventory (item name → quantity)
map<string, int> inventory;

// Function to add a new item or increase its quantity
void addItem(const string& itemName, int quantity) {
    if (inventory.find(itemName) != inventory.end()) {
        inventory[itemName] += quantity;
        cout << "Updated " << itemName << ": now " << inventory[itemName] << endl;
    } else {
        inventory[itemName] = quantity;
        cout << "Added " << quantity << " " << itemName << "(s) to inventory." << endl;
    }
}

// Function to update the quantity of an existing item
void updateItem(const string& itemName, int quantity) {
    if (inventory.find(itemName) != inventory.end()) {
        inventory[itemName] = quantity;
        cout << "Updated " << itemName << ": set quantity to " << quantity << endl;
    } else {
        cout << "Item '" << itemName << "' not found in inventory. Use addItem() first." << endl;
    }
}

// Function to display all items and their quantities
void displayInventory() {
    if (inventory.empty()) {
        cout << "Inventory is empty." << endl;
    } else {
        cout << "\n📦 Current Inventory:\n";
        for (const auto& item : inventory) {
            cout << "- " << item.first << ": " << item.second << endl;
        }
        cout << endl;
    }
}

int main() {
    int choice;
    string itemName;
    int quantity;

    cout << "=== Inventory Management System ===" << endl;

    while (true) {
        cout << "\nChoose an option:\n";
        cout << "1. Add item\n";
        cout << "2. Update item quantity\n";
        cout << "3. Display inventory\n";
        cout << "4. Exit\n";
        cout << "Enter choice (1-4): ";
        cin >> choice;

        // Clear input buffer (for safety with getline)
        cin.ignore();

        switch (choice) {
            case 1:
                cout << "Enter item name: ";
                getline(cin, itemName);
                cout << "Enter quantity: ";
                cin >> quantity;
                addItem(itemName, quantity);
                break;
            case 2:
                cout << "Enter item name: ";
                getline(cin, itemName);
                cout << "Enter new quantity: ";
                cin >> quantity;
                updateItem(itemName, quantity);
                break;
            case 3:
                displayInventory();
                break;
            case 4:
                cout << "Exiting system. Goodbye!" << endl;
                return 0;
            default:
                cout << "Invalid choice. Try again." << endl;
        }
        cin.ignore(); // Clear leftover newline
    }
}
