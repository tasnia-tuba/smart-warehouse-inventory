# Smart Warehouse and Inventory Optimization System

A menu-driven C console application for managing warehouse products, inventory batches, expiry monitoring, sales records, and restocking recommendations.

## Project structure

- `src/product_manager.h` — shared product structures and function declarations (Member 1).
- `src/product_manager.c` — product registration, validation, update, deletion, search, sorting, and persistence (Member 1).
- `src/member1_demo.c` — standalone menu to test Member 1's module.
- `tests/member1_tests.c` — automated tests for Member 1's product-management functions.
- `src/date.h`, `src/date.c` — validated calendar-date utilities used by inventory batches (Member 2).
- `src/inventory.h`, `src/inventory.c` — batch stock, FEFO allocation, expiry alerts, stock validation, and persistence (Member 2).
- `src/member2_demo.c` — standalone menu to test Member 2's module.

## Member responsibilities

- **Member 1:** Product registration, categorization, updating/deletion, and product search.
- **Member 2:** Inventory transactions, batch/expiry management, FEFO stock allocation, expiry alerts, and stock validation.
- **Member 3:** Sales analytics, restocking recommendations, and reports.

## Compile and run Member 1's module

Requires GCC or another C11-compatible compiler.

```bash
gcc -std=c11 -Wall -Wextra -pedantic src/product_manager.c src/member1_demo.c -o member1_demo
./member1_demo
```

Windows PowerShell:

```powershell
gcc -std=c11 -Wall -Wextra -pedantic src/product_manager.c src/member1_demo.c -o member1_demo.exe
.\\member1_demo.exe
```

The program creates `products.txt` in the current working directory and loads it when restarted. Records use a pipe-separated format. Product IDs are unique; required text fields and numeric values are validated.

### Run Member 1's automated tests

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -pedantic-errors src/product_manager.c tests/member1_tests.c -o member1_tests
./member1_tests
gcc -std=c11 -Wall -Wextra -Wpedantic -pedantic-errors src/product_manager.c src/member1_demo.c -o member1_demo
MEMBER1_DEMO_BIN="$PWD/member1_demo" bash tests/test_member1_demo.sh
```

The unit tests cover empty-file loading, registration, duplicate-ID rejection, invalid-price rejection, ID lookup, update validation, alphabetical sorting, file persistence, and deletion. The interactive test also checks search by ID, name, and category, then restarts the program to verify that the saved product is still available. GitHub Actions runs both test sets automatically when relevant files change.

## Compile and run Member 2's module

Compile from the repository root with GCC and a C11-compatible compiler:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -pedantic-errors src/date.c src/inventory.c src/product_manager.c src/member2_demo.c -o member2_demo
./member2_demo
```

Windows PowerShell:

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -pedantic-errors src/date.c src/inventory.c src/product_manager.c src/member2_demo.c -o member2_demo.exe
.\\member2_demo.exe
```

Run Member 1's product setup first to create `products.txt`. Member 2 reads that file and stores batches separately in `inventory_batches.txt`; transaction events are appended to `inventory_transactions.txt`. Dates use `DD-MM-YYYY`. A batch is sellable through its expiry date (inclusive); expired stock is excluded from stock-out and can be disposed using the expiry-disposal menu. FEFO sorts eligible batches by expiry date, then receipt date.

## Integration notes

Members 2 and 3 should include `src/product_manager.h` and use the shared `Product` and `ProductCatalog` definitions. Inventory quantities and batch dates belong in Member 2's module; sales transactions belong in Member 3's module. This product module owns product master data only.

Each student should commit their own genuine implementation and test evidence from their own GitHub account. Do not make artificial commits to simulate contributions.

## Integrated live demonstration (current modules)

The integrated menu in `src/main.c` connects the existing product and inventory modules. It currently demonstrates product registration/listing, stock-in, FEFO stock-out, batch viewing, stock summary, low-stock and expiry alerts, product sorting, and file persistence.

Compile from the repository root:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -pedantic-errors src/date.c src/inventory.c src/product_manager.c src/main.c -o warehouse_demo
./warehouse_demo
```

Windows PowerShell:

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -pedantic-errors src/date.c src/inventory.c src/product_manager.c src/main.c -o warehouse_demo.exe
.\\warehouse_demo.exe
```

**Integration status:** The integrated menu currently includes Member 1 and Member 2 functionality. Member 3's sales logging, analytics, restocking recommendation, and reporting functions have not yet been integrated. The complete project should not be described as finished until Member 3's module is added and the complete application is tested.
