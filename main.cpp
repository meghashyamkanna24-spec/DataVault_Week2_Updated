#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using Record = std::map<std::string, std::string>;
using Table = std::vector<Record>;

struct Command {
    enum class Type { Insert, SelectAll, SelectWhere, UpdateWhere, DeleteWhere, Help, Quit, Invalid };
    Type type = Type::Invalid;
    Record fields;
    std::string whereField;
    std::string whereValue;
    std::string setField;
    std::string setValue;
    std::string error;
};

std::string upper(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return value;
}

std::vector<std::string> split(const std::string& line) {
    std::istringstream stream(line);
    std::vector<std::string> tokens;
    std::string token;
    while (stream >> token) tokens.push_back(token);
    return tokens;
}

bool parsePair(const std::string& token, std::string& key, std::string& value) {
    const auto pos = token.find('=');
    if (pos == std::string::npos || pos == 0 || pos == token.size() - 1) return false;
    key = token.substr(0, pos);
    value = token.substr(pos + 1);
    return key.find(';') == std::string::npos && value.find(';') == std::string::npos;
}

Command parseCommand(const std::vector<std::string>& t) {
    Command c;
    if (t.empty()) return c;
    const std::string op = upper(t[0]);
    if (op == "HELP" && t.size() == 1) { c.type = Command::Type::Help; return c; }
    if (op == "QUIT" && t.size() == 1) { c.type = Command::Type::Quit; return c; }
    if (op == "INSERT") {
        if (t.size() < 2) { c.error = "Usage: INSERT key=value [key=value ...]"; return c; }
        for (std::size_t i = 1; i < t.size(); ++i) {
            std::string k, v;
            if (!parsePair(t[i], k, v)) { c.error = "Invalid field '" + t[i] + "'. Use key=value (without semicolons)."; return c; }
            c.fields[k] = v;
        }
        c.type = Command::Type::Insert; return c;
    }
    if (op == "SELECT") {
        if (t.size() == 2 && upper(t[1]) == "ALL") { c.type = Command::Type::SelectAll; return c; }
        if (t.size() == 3 && upper(t[1]) == "WHERE" && parsePair(t[2], c.whereField, c.whereValue)) { c.type = Command::Type::SelectWhere; return c; }
        c.error = "Usage: SELECT ALL | SELECT WHERE field=value"; return c;
    }
    if (op == "DELETE") {
        if (t.size() == 3 && upper(t[1]) == "WHERE" && parsePair(t[2], c.whereField, c.whereValue)) { c.type = Command::Type::DeleteWhere; return c; }
        c.error = "Usage: DELETE WHERE field=value"; return c;
    }
    if (op == "UPDATE") {
        if (t.size() == 6 && upper(t[1]) == "WHERE" && upper(t[3]) == "SET" &&
            parsePair(t[2], c.whereField, c.whereValue) && parsePair(t[4], c.setField, c.setValue)) {
            c.error = "Unexpected extra argument after SET field=value"; return c;
        }
        if (t.size() == 5 && upper(t[1]) == "WHERE" && upper(t[3]) == "SET" &&
            parsePair(t[2], c.whereField, c.whereValue) && parsePair(t[4], c.setField, c.setValue)) {
            c.type = Command::Type::UpdateWhere; return c;
        }
        c.error = "Usage: UPDATE WHERE field=value SET field2=value2"; return c;
    }
    c.error = "Unknown command or invalid syntax. Type HELP for commands.";
    return c;
}

void showHelp() {
    std::cout << "\nCommands:\n"
              << "  INSERT key=value [key=value ...]\n"
              << "  SELECT ALL\n"
              << "  SELECT WHERE field=value\n"
              << "  UPDATE WHERE field=value SET field2=value2\n"
              << "  DELETE WHERE field=value\n"
              << "  HELP\n  QUIT\n\n"
              << "Example: UPDATE WHERE name=Asha SET age=22\n";
}

void printRecords(const Table& records) {
    if (records.empty()) { std::cout << "No matching records found.\n"; return; }
    std::vector<std::string> columns;
    for (const auto& r : records) for (const auto& f : r)
        if (std::find(columns.begin(), columns.end(), f.first) == columns.end()) columns.push_back(f.first);
    std::sort(columns.begin(), columns.end());
    std::vector<std::size_t> widths(columns.size());
    for (std::size_t i = 0; i < columns.size(); ++i) widths[i] = columns[i].size();
    for (const auto& r : records) for (std::size_t i = 0; i < columns.size(); ++i) {
        auto it = r.find(columns[i]);
        if (it != r.end()) widths[i] = std::max(widths[i], it->second.size());
    }
    auto border = [&]() { std::cout << '+'; for (auto w : widths) std::cout << std::string(w + 2, '-') << '+'; std::cout << '\n'; };
    border(); std::cout << '|';
    for (std::size_t i = 0; i < columns.size(); ++i) std::cout << ' ' << std::left << std::setw(static_cast<int>(widths[i])) << columns[i] << " |";
    std::cout << '\n'; border();
    for (const auto& r : records) {
        std::cout << '|';
        for (std::size_t i = 0; i < columns.size(); ++i) {
            auto it = r.find(columns[i]); const std::string value = it == r.end() ? "" : it->second;
            std::cout << ' ' << std::left << std::setw(static_cast<int>(widths[i])) << value << " |";
        }
        std::cout << '\n';
    }
    border(); std::cout << records.size() << " record(s) found.\n";
}

bool matches(const Record& r, const std::string& field, const std::string& value) {
    auto it = r.find(field);
    return it != r.end() && it->second == value;
}

void saveTable(const Table& table, const std::string& path) {
    std::ofstream file(path);
    if (!file) { std::cout << "Warning: Could not save data to " << path << ".\n"; return; }
    for (const auto& record : table) {
        bool first = true;
        for (const auto& field : record) {
            if (!first) file << ';';
            file << field.first << '=' << field.second;
            first = false;
        }
        file << '\n';
    }
    std::cout << "Saved " << table.size() << " record(s) to " << path << ".\n";
}

void loadTable(Table& table, const std::string& path) {
    std::ifstream file(path);
    if (!file) { std::cout << "No save file found. Starting with an empty table.\n"; return; }
    std::string line;
    std::size_t loaded = 0;
    while (std::getline(file, line)) {
        Record record;
        std::stringstream row(line);
        std::string item;
        bool valid = true;
        while (std::getline(row, item, ';')) {
            std::string key, value;
            if (!parsePair(item, key, value)) { valid = false; break; }
            record[key] = value;
        }
        if (valid && !record.empty()) { table.push_back(record); ++loaded; }
    }
    std::cout << "Loaded " << loaded << " record(s) from " << path << ".\n";
}

int main() {
    const std::string savePath = "datavault.db";
    Table table;
    loadTable(table, savePath);
    std::cout << "====================================\n"
              << "       DataVault - Mini Database     \n"
              << "====================================\n"
              << "Type HELP to see available commands.\n";
    std::string line;
    while (true) {
        std::cout << "\ndatavault> ";
        if (!std::getline(std::cin, line)) { saveTable(table, savePath); break; }
        Command c = parseCommand(split(line));
        if (!c.error.empty()) { std::cout << "Error: " << c.error << '\n'; continue; }
        switch (c.type) {
            case Command::Type::Insert:
                table.push_back(c.fields); std::cout << "Record inserted successfully.\n"; break;
            case Command::Type::SelectAll:
                printRecords(table); break;
            case Command::Type::SelectWhere: {
                Table found;
                for (const auto& r : table) if (matches(r, c.whereField, c.whereValue)) found.push_back(r);
                printRecords(found); break;
            }
            case Command::Type::UpdateWhere: {
                std::size_t count = 0;
                for (auto& r : table) if (matches(r, c.whereField, c.whereValue)) { r[c.setField] = c.setValue; ++count; }
                std::cout << count << " record(s) updated.\n"; break;
            }
            case Command::Type::DeleteWhere: {
                const auto oldSize = table.size();
                Table kept;
                for (const auto& r : table) if (!matches(r, c.whereField, c.whereValue)) kept.push_back(r);
                table.swap(kept);
                std::cout << oldSize - table.size() << " record(s) deleted.\n"; break;
            }
            case Command::Type::Help: showHelp(); break;
            case Command::Type::Quit:
                saveTable(table, savePath); std::cout << "Goodbye! DataVault closed.\n"; return 0;
            case Command::Type::Invalid: break;
        }
    }
    return 0;
}
