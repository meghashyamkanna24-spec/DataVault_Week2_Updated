# DataVault – A Simple Database Engine

DataVault is a beginner-friendly command-line database project written in C++17. It stores records as key-value pairs and now supports conditional searching, updating, deleting, and saving data between program runs.

## Features

- `INSERT` adds a record with one or more key-value pairs.
- `SELECT ALL` displays every record.
- `SELECT WHERE` displays records matching a field and value.
- `UPDATE WHERE` changes a field in every matching record.
- `DELETE WHERE` removes every matching record.
- `HELP` displays command syntax.
- `QUIT` saves the table and exits.
- The table is automatically loaded from `datavault.db` when the program starts.

## Requirements and compilation

A C++17 compiler such as g++ is required.

```bash
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o datavault
```

Run on Linux/macOS:

```bash
./datavault
```

Run on Windows (MinGW):

```bash
datavault.exe
```

## Command syntax

| Command | Purpose | Example |
|---|---|---|
| `INSERT key=value ...` | Add a record | `INSERT name=Asha age=21` |
| `SELECT ALL` | Show all records | `SELECT ALL` |
| `SELECT WHERE field=value` | Show matching records | `SELECT WHERE age=21` |
| `UPDATE WHERE field=value SET field2=value2` | Update matching records | `UPDATE WHERE name=Asha SET age=22` |
| `DELETE WHERE field=value` | Delete matching records | `DELETE WHERE city=Guntur` |
| `HELP` | Show help | `HELP` |
| `QUIT` | Save and exit | `QUIT` |

Keys and values are single words without spaces. The `;` character is reserved as a separator in the save file and should not be used in keys or values. Field names and values are matched exactly (case-sensitive); command keywords are case-insensitive.

## Example session

```text
datavault> INSERT name=Asha age=21 city=Guntur
Record inserted successfully.

datavault> INSERT name=Rahul age=22 city=Vijayawada
Record inserted successfully.

datavault> SELECT WHERE age=21
+-----+--------+------+
| age | city   | name |
+-----+--------+------+
| 21  | Guntur | Asha |
+-----+--------+------+
1 record(s) found.

datavault> UPDATE WHERE name=Asha SET age=22
1 record(s) updated.

datavault> DELETE WHERE city=Vijayawada
1 record(s) deleted.

datavault> QUIT
Saved 1 record(s) to datavault.db.
Goodbye! DataVault closed.
```

## Save-file format

The program stores data in `datavault.db` in the same directory where it is run. Each line represents one record. Fields are separated by semicolons and each field uses `key=value` format.

Example:

```text
age=22;city=Guntur;name=Asha
```

The file is loaded automatically at startup and rewritten when `QUIT` is used (or when input ends). Do not edit the file with values containing semicolons.

## Project structure

```text
DataVault/
├── main.cpp
├── README.md
├── sample_commands.txt
└── .gitignore
```

## Concepts practiced

- `std::vector` to store records.
- `std::map<std::string, std::string>` to store each record's fields.
- A `Command` struct to separate command parsing from command execution.
- Loops to filter and update matching records.
- Building a new vector to delete matching records safely.
- `std::ifstream` and `std::ofstream` for loading and saving data.
