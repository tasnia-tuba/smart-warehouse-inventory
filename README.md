# Smart Warehouse and Inventory Optimization System

A menu-driven C console application for managing warehouse products, inventory batches, expiry monitoring, sales records, and restocking recommendations.

## Project structure

- `src/product_manager.h` — shared product structures and function declarations (Member 1).
- `src/product_manager.c` — product registration, validation, update, deletion, search, sorting, and persistence (Member 1).
- `src/member1_demo.c` — standalone menu to test Member 1's module. The full application will be integrated after Members 2 and 3 complete their modules.

## Member responsibilities

- **Member 1:** Product registration, categorization, updating/deletion, and product search.
- **Member 2:** Inventory transactions, batch/expiry management, and stock validation.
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
.\member1_demo.exe
```

The program creates `products.txt` in the current working directory and loads it when restarted. Records use a pipe-separated format. Product IDs are unique; required text fields and numeric values are validated.

## Integration notes

Members 2 and 3 should include `src/product_manager.h` and use the shared `Product` and `ProductCatalog` definitions. Inventory quantities and batch dates belong in Member 2's module; sales transactions belong in Member 3's module. This product module owns product master data only.

Each student should commit their own genuine implementation and test evidence from their own GitHub account. Do not make artificial commits to simulate contributions.
