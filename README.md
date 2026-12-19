# Smart Warehouse and Inventory Optimization System

A menu-driven C11 console application for managing products, inventory batches, expiry monitoring, sales records, sales analytics, and restocking recommendations.

## Member responsibilities

- **Member 1:** Product registration, categorization, updating/deletion, and product search.
- **Member 2:** Inventory transactions, batch/expiry management, FEFO stock allocation, expiry alerts, and stock validation.
- **Member 3:** Sales logging, sales analytics, restocking recommendations, and reporting.

All members use the shared structures in `src/product_manager.h`, `src/inventory.h`, and the validated date utilities in `src/date.h`. Keep each member's source module separate and integrate through declared function interfaces.

## Member 1: Product management

Compile and run from the repository root:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -pedantic-errors src/product_manager.c src/member1_demo.c -o member1_demo
./member1_demo
```

The module supports product registration, update/deletion, ID lookup, listing, sorting, validation and persistence in `products.txt`.

## Member 2: Inventory and expiry management

Compile and run:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -pedantic-errors src/date.c src/product_manager.c src/inventory.c src/member2_demo.c -o member2_demo
./member2_demo
```

Run Member 1's setup first to create products. Inventory batches are stored in `inventory_batches.txt`; stock transaction events are appended to `inventory_transactions.txt`. Dates use `DD-MM-YYYY`. Stock-out uses FEFO (first-expiry-first-out), excludes expired stock, and rejects quantities above available sellable stock.

## Member 3: Sales analytics and reporting

Member 3's implementation is in:

- `src/sales_analytics.h` — sales records, analytics and report interfaces.
- `src/sales_analytics.c` — validated sale recording, sales persistence, period totals, average daily sales, restocking calculations, and reports.
- `src/member3_menu.c` — Member 3 submenu used by the integrated application.
- `src/member3_demo.c` — standalone launcher for the same Member 3 menu.
- `tests/member3_sales_tests.c` — automated tests for sales, validation, persistence, restocking and report output.

Compile and run the Member 3 menu:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -pedantic-errors src/date.c src/product_manager.c src/inventory.c src/sales_analytics.c src/member3_menu.c src/member3_demo.c -lm -o member3_demo
./member3_demo
```

Windows PowerShell:

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -pedantic-errors src/date.c src/product_manager.c src/inventory.c src/sales_analytics.c src/member3_demo.c -lm -o member3_demo.exe
.\\member3_demo.exe
```

Create products and stock batches using the first two modules before recording sales. The Member 3 menu loads `products.txt`, `inventory_batches.txt`, and `sales_records.txt`. A sale is accepted only for a registered product, a positive quantity, a valid date, and sufficient non-expired stock. Successful sales consume stock through Member 2's FEFO function and are stored in the sales log.

The analytics report includes stock valuation, category totals, top-selling products, and sales by the selected inclusive date range. Reports can be saved to `sales_report.txt`.

### Restocking formula

`Recommended order = (Average daily sales × Supplier lead time in days) + Safety stock − Current sellable stock`

The program rounds a positive fractional recommendation up to the next whole unit. A result below zero is displayed as zero; invalid product/date/lead-time inputs are rejected.

### Member 3 automated tests

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -pedantic-errors src/date.c src/product_manager.c src/inventory.c src/sales_analytics.c tests/member3_sales_tests.c -lm -o member3_sales_tests
./member3_sales_tests
```

GitHub Actions runs the Member 3 tests and compiles the Member 3 demonstration when relevant files change.

## Integrated application status

`src/main.c` now includes option 9 for the Member 3 sales analytics submenu. The same submenu is also available as a separate demonstration through `src/member3_demo.c`. The integrated menu saves shared product and inventory data before opening the submenu and reloads inventory after it closes so sales deductions are reflected.

## Development and contribution

Use meaningful feature branches, commits and pull requests. Each student must understand and be able to explain their own implementation and the overall project. Do not create artificial commits or claim tests passed until they have actually run.
