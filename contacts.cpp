#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct Contact {
    std::string name;
    std::string phone;
    std::string email;
};

const std::string FILE_NAME = "contacts.txt";

// Lines that could not be loaded. They are written back so no data is lost.
std::vector<std::string> badLines;

std::string trim(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

std::string toLower(std::string s) {
    for (char& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

std::string prompt(const std::string& text) {
    std::cout << text;
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cout << "\nInput closed. Goodbye!\n";
        std::exit(0);
    }
    return trim(line);
}

bool isValidPhone(const std::string& phone) {
    if (phone.size() != 10) return false;
    for (char ch : phone)
        if (!std::isdigit(static_cast<unsigned char>(ch))) return false;
    return true;
}

bool isSaved(const std::vector<Contact>& contacts, const std::string& phone) {
    for (const Contact& c : contacts)
        if (c.phone == phone) return true;
    return false;
}

// Email is optional, but if given it needs an @ and no commas.
bool isValidEmail(const std::string& email) {
    if (email.empty()) return true;
    return email.find('@') != std::string::npos && email.find(',') == std::string::npos;
}

void load(std::vector<Contact>& contacts) {
    std::ifstream file(FILE_NAME);
    std::string line;
    while (std::getline(file, line)) {
        if (trim(line).empty()) continue;

        std::istringstream in(line);
        Contact c;
        std::getline(in, c.name, ',');
        std::getline(in, c.phone, ',');
        std::getline(in, c.email);
        c.name = trim(c.name);
        c.phone = trim(c.phone);
        c.email = trim(c.email);

        bool twoCommas = std::count(line.begin(), line.end(), ',') == 2;
        if (twoCommas && !c.name.empty() && isValidPhone(c.phone) &&
            isValidEmail(c.email) && !isSaved(contacts, c.phone)) {
            contacts.push_back(c);
        } else {
            badLines.push_back(line);
        }
    }
    if (!badLines.empty())
        std::cout << "Warning: skipped " << badLines.size() << " invalid line(s) in the file.\n";
}

// Write to a temporary file first, then replace the old file.
void save(const std::vector<Contact>& contacts) {
    const std::string temp = FILE_NAME + ".tmp";
    std::ofstream file(temp);
    for (const Contact& c : contacts)
        file << c.name << ',' << c.phone << ',' << c.email << '\n';
    for (const std::string& line : badLines)
        file << line << '\n';
    file.close();

    if (!file) {
        std::cout << "Error: could not save contacts.\n";
        return;
    }
    std::remove(FILE_NAME.c_str());
    if (std::rename(temp.c_str(), FILE_NAME.c_str()) != 0)
        std::cout << "Error: could not save. Your data is in " << temp << '\n';
}

// Takes a copy, so sorting does not disturb the original list.
void showTable(std::vector<Contact> list) {
    if (list.empty()) {
        std::cout << "No contacts to show.\n";
        return;
    }
    std::sort(list.begin(), list.end(), [](const Contact& a, const Contact& b) {
        return toLower(a.name) < toLower(b.name);
    });

    size_t nameWidth = 4;
    for (const Contact& c : list) nameWidth = std::max(nameWidth, c.name.size());
    int w = static_cast<int>(nameWidth) + 2;

    std::cout << std::left << std::setw(w) << "Name" << std::setw(13) << "Phone" << "Email\n";
    std::cout << std::string(w + 13 + 24, '-') << '\n';
    for (const Contact& c : list)
        std::cout << std::setw(w) << c.name << std::setw(13) << c.phone << c.email << '\n';
    std::cout << list.size() << " contact(s)\n";
}

std::vector<Contact> findMatches(const std::vector<Contact>& contacts, const std::string& query) {
    std::vector<Contact> matches;
    std::string q = toLower(query);
    for (const Contact& c : contacts)
        if (toLower(c.name).find(q) != std::string::npos || c.phone.find(q) != std::string::npos)
            matches.push_back(c);
    return matches;
}

void addContact(std::vector<Contact>& contacts) {
    Contact c;
    c.name = prompt("Name: ");
    if (c.name.empty()) { std::cout << "Name cannot be empty.\n"; return; }
    if (c.name.find(',') != std::string::npos) { std::cout << "Name cannot contain commas.\n"; return; }

    c.phone = prompt("Phone (10 digits): ");
    if (!isValidPhone(c.phone)) { std::cout << "Phone must be exactly 10 digits.\n"; return; }
    if (isSaved(contacts, c.phone)) { std::cout << "That number is already saved.\n"; return; }

    c.email = prompt("Email (optional): ");
    if (!isValidEmail(c.email)) { std::cout << "Invalid email.\n"; return; }

    contacts.push_back(c);
    save(contacts);
    std::cout << "Contact added.\n";
}

void searchContacts(const std::vector<Contact>& contacts) {
    std::string query = prompt("Search name or phone: ");
    if (query.empty()) { std::cout << "Enter something to search for.\n"; return; }
    showTable(findMatches(contacts, query));
}

void deleteContact(std::vector<Contact>& contacts) {
    std::string query = prompt("Name or phone to delete: ");
    if (query.empty()) { std::cout << "Enter something to search for.\n"; return; }

    std::vector<Contact> matches = findMatches(contacts, query);
    if (matches.empty()) { std::cout << "No matching contact.\n"; return; }

    for (size_t i = 0; i < matches.size(); i++)
        std::cout << i + 1 << ". " << matches[i].name << " - " << matches[i].phone << '\n';

    std::string choice = prompt("Number to delete (Enter to cancel): ");
    size_t pick = 0;
    for (size_t i = 0; i < matches.size(); i++)
        if (choice == std::to_string(i + 1)) pick = i + 1;
    if (pick == 0) { std::cout << "Cancelled.\n"; return; }

    const Contact target = matches[pick - 1];
    std::string answer = prompt("Delete " + target.name + "? (y/n): ");
    if (answer != "y" && answer != "Y") { std::cout << "Cancelled.\n"; return; }

    // Phone numbers are unique, so this removes only the chosen contact.
    for (auto it = contacts.begin(); it != contacts.end(); ++it) {
        if (it->phone == target.phone) {
            contacts.erase(it);
            break;
        }
    }
    save(contacts);
    std::cout << "Contact deleted.\n";
}

int main() {
    std::vector<Contact> contacts;
    load(contacts);

    while (true) {
        std::cout << "\n1) Add  2) View all  3) Search  4) Delete  5) Exit\n";
        std::string choice = prompt("Choice: ");
        if (choice == "1") addContact(contacts);
        else if (choice == "2") showTable(contacts);
        else if (choice == "3") searchContacts(contacts);
        else if (choice == "4") deleteContact(contacts);
        else if (choice == "5") break;
        else std::cout << "Please choose 1 to 5.\n";
    }
    std::cout << "Goodbye!\n";
    return 0;
}
