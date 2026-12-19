#include "sales_analytics.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_line(const char *prompt, char *buffer, size_t size)
{
    size_t n;
    int ch;
    printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin) == NULL) return 0;
    n = strlen(buffer);
    if (n > 0 && buffer[n - 1] == '\n') buffer[n - 1] = '\0';
    else if (!feof(stdin)) while ((ch = getchar()) != '\n' && ch != EOF) { }
    return buffer[0] != '\0';
}

static int read_int(const char *prompt, int *value)
{
    char input[80], *end;
    long number;
    if (!read_line(prompt, input, sizeof input)) return 0;
    number = strtol(input, &end, 10);
    if (end == input || *end != '\0' || number < 0 || number > 2147483647L)
        return 0;
    *value = (int)number;
    return 1;
}

static int read_date(const char *prompt, Date *date)
{
    char input[32];
    if (!read_line(prompt, input, sizeof input)) return 0;
    if (!date_parse(input, date)) {
        puts("Invalid date. Use DD-MM-YYYY and enter a real calendar date.");
        return 0;
    }
    return 1;
}

static void record_sale(SalesLog *sales, Inventory *inventory,
                        const ProductCatalog *products)
{
    char id[ID_LENGTH];
    int quantity;
    Date date;
    if (!read_line("Product ID: ", id, sizeof id) ||
        !read_int("Quantity sold: ", &quantity) || quantity <= 0 ||
        !read_date("Sale date (DD-MM-YYYY): ", &date)) {
        puts("Invalid input. Sale was not recorded.");
        return;
    }
    if (!sales_record(sales, inventory, products, id, quantity, date)) {
        puts("Sale rejected. Check product ID, quantity, date and available non-expired stock.");
        return;
    }
    if (!inventory_save(inventory, INVENTORY_FILE) ||
        !sales_save(sales, SALES_FILE)) {
        puts("Warning: sale changed in memory, but one or more files could not be saved.");
        return;
    }
    puts("Sale recorded, FEFO stock deducted, and sales data saved.");
}

static int read_period(Date *start, Date *end)
{
    return read_date("Start date (DD-MM-YYYY): ", start) &&
           read_date("End date (DD-MM-YYYY): ", end) &&
           date_compare(*start, *end) <= 0;
}

static void show_restock(const SalesLog *sales, const Inventory *inventory,
                         const ProductCatalog *products)
{
    char id[ID_LENGTH];
    int lead, safety, recommendation;
    Date start, end;
    const Product *product;
    if (!read_line("Product ID: ", id, sizeof id) ||
        !read_period(&start, &end) ||
        !read_int("Supplier lead time in days: ", &lead) ||
        !read_int("Safety stock units: ", &safety)) {
        puts("Invalid input or date range.");
        return;
    }
    product = find_product_by_id(products, id);
    if (product == NULL) {
        puts("Product not found.");
        return;
    }
    recommendation = sales_restock_quantity(sales, inventory, products, id,
                                             start, end, lead, safety);
    if (recommendation < 0) {
        puts("Could not calculate a recommendation.");
        return;
    }
    printf("\nRestocking recommendation for %s (%s)\n", product->name, id);
    printf("Average daily sales: %.2f\n",
           sales_average_daily(sales, id, start, end));
    printf("Current sellable stock: %d\n",
           inventory_sellable_quantity(inventory, id, end));
    printf("Recommended order quantity: %d unit(s)\n", recommendation);
}

void member3_menu(void)
{
    ProductCatalog products = {0};
    Inventory inventory = {0};
    SalesLog sales = {0};
    int choice;

    if (!load_products(&products, DATA_FILE) ||
        !inventory_load(&inventory, INVENTORY_FILE, &products) ||
        !sales_load(&sales, &products, SALES_FILE)) {
        puts("Could not load one or more data files.");
        return 1;
    }

    for (;;) {
        puts("\n===== MEMBER 3: SALES ANALYTICS AND REPORTING =====");
        puts("1. List available products");
        puts("2. Record a sale");
        puts("3. View sales analytics");
        puts("4. Calculate restocking recommendation");
        puts("5. Save report to file");
        puts("0. Save and exit");
        if (!read_int("Choose an option: ", &choice)) {
            puts("Invalid menu choice.");
            continue;
        }
        if (choice == 0) {
            int ok = sales_save(&sales, SALES_FILE) &&
                     inventory_save(&inventory, INVENTORY_FILE);
            puts(ok ? "Sales and inventory saved. Goodbye."
                    : "Warning: data could not be saved completely.");
            break;
        } else if (choice == 1) {
            list_products(&products);
        } else if (choice == 2) {
            record_sale(&sales, &inventory, &products);
        } else if (choice == 3 || choice == 5) {
            Date start, end;
            if (!read_period(&start, &end)) {
                puts("Invalid date range.");
                continue;
            }
            if (choice == 3) {
                sales_show_analytics(&sales, &inventory, &products, start, end);
            } else if (sales_write_report(&sales, &inventory, &products,
                                          start, end, SALES_REPORT_FILE)) {
                printf("Report saved to %s\n", SALES_REPORT_FILE);
            } else {
                puts("Could not write the report file.");
            }
        } else if (choice == 4) {
            show_restock(&sales, &inventory, &products);
        } else {
            puts("Unknown option. Try again.");
        }
    }
    return 0;
}
