# Smart Warehouse and Inventory Optimization System

## Overview

The Smart Warehouse and Inventory Optimization System is a menu-driven console application developed in C11. It provides a structured way to manage product records, warehouse stock, inventory batches, expiry dates, sales transactions, and inventory-related reports.

The application combines product management with batch-based inventory control. Stock issuance follows the First-Expiry-First-Out (FEFO) method so that eligible stock with the earliest expiry date is allocated first.

## Features

### Product management
- Register products with an ID, name, category, unit price, supplier, and reorder level.
- Update and delete product records, subject to validation and existing inventory or sales references.
- Search products by ID, name, or category.
- List and sort products by name.
- Store product records in a local data file.

### Inventory and batch management
- Receive stock into uniquely identified inventory batches.
- Record received and expiry dates.
- Issue stock using FEFO allocation.
- Exclude expired stock from sellable inventory.
- View inventory batches and stock summaries.
- Display expiry and low-stock alerts.
- Dispose of expired inventory.
- Record stock transaction events.

### Sales and analytics
- Record sales for registered products when sufficient non-expired stock is available.
- Persist sales records.
- Review sales totals over a selected date range and average daily sales.
- View stock valuation, category totals, and top-selling products.
- Calculate restocking recommendations using average daily sales, supplier lead time, safety stock, and current sellable stock.
- Save a sales report to a text file.

## Technologies

- **Programming language:** C (C11)
- **Compiler:** GCC
- **Build environment:** GCC-compatible terminal (Windows, Linux, or macOS)
- **Data storage:** Local text files

## Repository structure

```text
smart-warehouse-inventory/
├── src/
│   ├── main.c
│   ├── date.c
│   ├── date.h
│   ├── product_manager.c
│   ├── product_manager.h
│   ├── inventory.c
│   ├── inventory.h
│   ├── sales_analytics.c
│   ├── sales_analytics.h
│   ├── member1_demo.c
│   ├── member2_demo.c
│   ├── member3_menu.c
│   └── member3_demo.c
├── tests/
│   └── member3_sales_tests.c
├── products.txt
├── inventory_batches.txt
├── inventory_transactions.txt
└── sales_records.txt
```

## Build and run the integrated application

Ensure GCC is installed and available in your terminal. From the repository root, compile the source modules:

### Linux / macOS / Git Bash

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -pedantic-errors \
  src/date.c src/product_manager.c src/inventory.c \
  src/sales_analytics.c src/member3_menu.c src/main.c \
  -lm -o warehouse_demo
./warehouse_demo
```

### Windows PowerShell

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -pedantic-errors src/date.c src/product_manager.c src/inventory.c src/sales_analytics.c src/member3_menu.c src/main.c -lm -o warehouse_demo.exe
.\warehouse_demo.exe
```

The program displays a console menu. Select an operation by entering its menu number. Use the save-and-exit option to close the application.

## Data files

The application stores its records in local text files in the working directory:

| File | Purpose |
|---|---|
| `products.txt` | Product master records |
| `inventory_batches.txt` | Inventory batch quantities and dates |
| `inventory_transactions.txt` | Stock-in and stock-out transaction log |
| `sales_records.txt` | Recorded sales |
| `sales_report.txt` | Generated sales report, when saved |

Dates are entered in **DD-MM-YYYY** format. Keep the data files in the directory from which the program is run.

## Restocking calculation

The system uses the following calculation to estimate a restocking quantity:

```text
Recommended order =
(Average daily sales × Supplier lead time in days)
+ Safety stock
− Current sellable stock
```

A negative result is treated as zero, and a positive fractional recommendation is rounded up to a whole unit.

## Automated tests

The sales analytics test source is located at `tests/member3_sales_tests.c`. Compile and run it from the repository root:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -pedantic-errors \
  src/date.c src/product_manager.c src/inventory.c \
  src/sales_analytics.c tests/member3_sales_tests.c \
  -lm -o member3_sales_tests
./member3_sales_tests
```

## Team contributions

The project is divided into three implementation areas:

- **Member 1 — Product management:** product registration, categorization, editing, deletion, search, listing, and sorting.
- **Member 2 — Inventory management:** stock transactions, batch handling, FEFO allocation, expiry monitoring, and inventory validation.
- **Member 3 — Sales analytics:** sales recording, analytics, restocking recommendations, and reporting.

The modules share common product structures and date utilities and are integrated into the main application.

## Project objective

The objective is to demonstrate how core C programming concepts—including structures, functions, modular source files, input validation, file handling, and algorithmic stock allocation—can be applied to a warehouse inventory management problem.
