#include "product_manager.h"
#include "inventory.h"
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
    long parsed;
    if (!read_line(prompt, input, sizeof input)) return 0;
    parsed = strtol(input, &end, 10);
    if (end == input || *end != '\0' || parsed < 0 || parsed > 100000000)
        return 0;
    *value = (int)parsed;
    return 1;
}

static int read_price(const char *prompt, double *value)
{
    char input[80], *end;
    if (!read_line(prompt, input, sizeof input)) return 0;
    *value = strtod(input, &end);
    return end != input && *end == '\0' && *value >= 0.0;
}

static int read_date(const char *prompt, Date *date)
{
    char input[32];
    if (!read_line(prompt, input, sizeof input)) return 0;
    if (!date_parse(input, date)) {
        puts("Invalid date. Use a real date in DD-MM-YYYY format.");
        return 0;
    }
    return 1;
}

static void register_product(ProductCatalog *products)
{
    Product p;
    memset(&p, 0, sizeof p);
    if (!read_line("Product ID: ", p.id, sizeof p.id) ||
        !read_line("Product name: ", p.name, sizeof p.name) ||
        !read_line("Category: ", p.category, sizeof p.category) ||
        !read_price("Unit price: ", &p.unit_price) ||
        !read_line("Supplier: ", p.supplier, sizeof p.supplier) ||
        !read_int("Reorder level: ", &p.reorder_level)) {
        puts("Invalid input. Product was not registered.");
        return;
    }
    if (!add_product(products, &p)) {
        puts("Registration rejected: duplicate ID, invalid data, or catalog full.");
        return;
    }
    if (save_products(products, DATA_FILE))
        puts("Product registered and saved.");
    else
        puts("Product added in memory, but saving failed.");
}

static void stock_in(Inventory *inventory, const ProductCatalog *products)
{
    char batch[BATCH_ID_LENGTH], product[ID_LENGTH];
    int quantity;
    Date received, expiry;
    if (!read_line("New batch ID: ", batch, sizeof batch) ||
        !read_line("Existing product ID: ", product, sizeof product) ||
        !read_int("Quantity received: ", &quantity) || quantity <= 0 ||
        !read_date("Received date (DD-MM-YYYY): ", &received) ||
        !read_date("Expiry date (DD-MM-YYYY): ", &expiry)) {
        puts("Invalid input. No stock was added.");
        return;
    }
    if (!inventory_stock_in(inventory, products, batch, product,
                            quantity, received, expiry)) {
        puts("Stock-in rejected. Check product ID, unique batch ID, dates and quantity.");
        return;
    }
    if (inventory_save(inventory, INVENTORY_FILE)) {
        if (inventory_log_transaction(TRANSACTION_FILE, "STOCK_IN",
                                      product, batch, quantity, received))
            puts("Stock-in saved successfully.");
        else
            puts("Stock saved, but transaction log could not be written.");
    } else {
        puts("Stock was added in memory, but saving failed.");
    }
}

static void stock_out(Inventory *inventory, const ProductCatalog *products)
{
    char product[ID_LENGTH];
    int quantity;
    Date today = date_today();
    if (!read_line("Product ID: ", product, sizeof product) ||
        !read_int("Quantity to issue: ", &quantity) || quantity <= 0) {
        puts("Invalid input. No stock was deducted.");
        return;
    }
    if (!inventory_stock_out(inventory, products, product, quantity, today)) {
        printf("Stock-out rejected. Available non-expired stock: %d units.\n",
               inventory_sellable_quantity(inventory, product, today));
        return;
    }
    if (inventory_save(inventory, INVENTORY_FILE)) {
        if (inventory_log_transaction(TRANSACTION_FILE, "STOCK_OUT",
                                      product, "FEFO", quantity, today))
            puts("Stock-out completed using FEFO (earliest expiry first).");
        else
            puts("Stock deducted, but transaction log could not be written.");
    } else {
        puts("Stock deducted in memory, but saving failed.");
    }
}


static void update_product_flow(ProductCatalog *products)
{
    char id[ID_LENGTH];
    Product replacement;
    ProductCatalog backup = *products;
    const Product *existing;

    if (!read_line("Product ID to update: ", id, sizeof id)) {
        puts("Invalid product ID.");
        return;
    }
    existing = find_product_by_id(products, id);
    if (existing == NULL) {
        puts("Product not found.");
        return;
    }

    replacement = *existing;
    puts("Enter the replacement details (keep the same product ID).");
    if (!read_line("Product name: ", replacement.name, sizeof replacement.name) ||
        !read_line("Category: ", replacement.category, sizeof replacement.category) ||
        !read_price("Unit price: ", &replacement.unit_price) ||
        !read_line("Supplier: ", replacement.supplier, sizeof replacement.supplier) ||
        !read_int("Reorder level: ", &replacement.reorder_level)) {
        puts("Invalid input. Product was not updated.");
        return;
    }

    if (!update_product(products, id, &replacement)) {
        puts("Update rejected. Check the product fields.");
        return;
    }
    if (!save_products(products, DATA_FILE)) {
        *products = backup;
        puts("Saving failed. The previous product data was restored.");
        return;
    }
    puts("Product updated and saved.");
}

static int product_has_sales_history(const char *product_id)
{
    FILE *file = fopen(SALES_FILE, "r");
    char line[128];
    if (file == NULL) return 0;

    while (fgets(line, sizeof line, file) != NULL) {
        char recorded_id[ID_LENGTH];
        if (sscanf(line, "%19[^|]", recorded_id) == 1 &&
            strcmp(recorded_id, product_id) == 0) {
            fclose(file);
            return 1;
        }
    }
    fclose(file);
    return 0;
}

static void delete_product_flow(ProductCatalog *products,
                                const Inventory *inventory)
{
    char id[ID_LENGTH];
    size_t i;
    ProductCatalog backup = *products;

    if (!read_line("Product ID to delete: ", id, sizeof id)) {
        puts("Invalid product ID.");
        return;
    }
    if (find_product_by_id(products, id) == NULL) {
        puts("Product not found.");
        return;
    }

    /* Preserve valid references in inventory and the persistent sales log. */
    for (i = 0; i < inventory->count; ++i) {
        if (strcmp(inventory->batches[i].product_id, id) == 0) {
            puts("Deletion rejected: this product has inventory batch history.");
            puts("Inventory batches are retained to preserve the stock audit trail.");
            return;
        }
    }
    if (product_has_sales_history(id)) {
        puts("Deletion rejected: this product has sales history.");
        puts("Keep the product record so historical sales remain identifiable.");
        return;
    }

    if (!delete_product(products, id)) {
        puts("Product deletion failed.");
        return;
    }
    if (!save_products(products, DATA_FILE)) {
        *products = backup;
        puts("Saving failed. The previous product data was restored.");
        return;
    }
    puts("Product deleted and saved.");
}

static int contains_case_insensitive(const char *text, const char *query)
{
    size_t i, j;
    if (text == NULL || query == NULL || query[0] == '\0')
        return 0;

    for (i = 0; text[i] != '\0'; ++i) {
        for (j = 0; query[j] != '\0' && text[i + j] != '\0'; ++j) {
            char a = text[i + j];
            char b = query[j];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
            if (a != b) break;
        }
        if (query[j] == '\0') return 1;
    }
    return 0;
}

static void search_products_flow(const ProductCatalog *products)
{
    int mode;
    char query[NAME_LENGTH];
    size_t i;
    int found = 0;

    puts("\n=== PRODUCT SEARCH ===");
    puts("1. Search by ID");
    puts("2. Search by name (partial, case-insensitive)");
    puts("3. Filter by category (partial, case-insensitive)");
    if (!read_int("Search option: ", &mode) || mode < 1 || mode > 3) {
        puts("Invalid search option.");
        return;
    }
    if (!read_line("Search text: ", query, sizeof query)) {
        puts("Search text cannot be empty.");
        return;
    }

    if (mode == 1) {
        const Product *p = find_product_by_id(products, query);
        if (p != NULL) {
            puts("\nID | Name | Category | Unit price | Supplier | Reorder level");
            printf("%s | %s | %s | %.2f | %s | %d\n",
                   p->id, p->name, p->category, p->unit_price,
                   p->supplier, p->reorder_level);
        } else {
            puts("No product matched that ID.");
        }
        return;
    }

    puts("\nID | Name | Category | Unit price | Supplier | Reorder level");
    puts("----------------------------------------------------------------");
    for (i = 0; i < products->count; ++i) {
        const Product *p = &products->items[i];
        const char *field = mode == 2 ? p->name : p->category;
        if (contains_case_insensitive(field, query)) {
            printf("%s | %s | %s | %.2f | %s | %d\n",
                   p->id, p->name, p->category, p->unit_price,
                   p->supplier, p->reorder_level);
            found = 1;
        }
    }
    if (!found) puts("No products matched your search.");
}

static void show_stock_summary(const Inventory *inventory,
                               const ProductCatalog *products)
{
    size_t i;
    Date today = date_today();
    puts("\n=== PRODUCT STOCK SUMMARY ===");
    for (i = 0; i < products->count; ++i) {
        const Product *p = &products->items[i];
        int total = inventory_total_quantity(inventory, p->id);
        int sellable = inventory_sellable_quantity(inventory, p->id, today);
        printf("%s | %s | Total: %d | Sellable: %d | Reorder level: %d",
               p->id, p->name, total, sellable, p->reorder_level);
        if (total <= p->reorder_level) printf(" | LOW STOCK ALERT");
        putchar('\n');
    }
    if (products->count == 0) puts("No products registered.");
}

static void show_all_alerts(const Inventory *inventory,
                            const ProductCatalog *products)
{
    size_t i;
    Date today = date_today();
    inventory_show_alerts(inventory, products, today);
    puts("\n=== LOW STOCK ALERTS ===");
    for (i = 0; i < products->count; ++i) {
        const Product *p = &products->items[i];
        int total = inventory_total_quantity(inventory, p->id);
        if (total <= p->reorder_level)
            printf("LOW STOCK: %s (%s) has %d unit(s); reorder level is %d.\n",
                   p->name, p->id, total, p->reorder_level);
    }
}

int main(void)
{
    ProductCatalog products = {0};
    Inventory inventory = {0};
    int choice;

    if (!load_products(&products, DATA_FILE)) {
        puts("Could not load product data.");
        return 1;
    }
    if (!inventory_load(&inventory, INVENTORY_FILE, &products)) {
        puts("Could not load inventory data.");
        return 1;
    }

    for (;;) {
        puts("\n===== SMART WAREHOUSE AND INVENTORY SYSTEM =====");
        puts("1. Register product");
        puts("2. List products");
        puts("3. Receive stock (stock-in)");
        puts("4. Issue stock (FEFO stock-out)");
        puts("5. View inventory batches");
        puts("6. View stock summary");
        puts("7. View expiry and low-stock alerts");
        puts("8. Sort products by name");
        puts("9. Update product");
        puts("10. Delete product");
        puts("11. Search products by ID, name or category");
        puts("12. Member 3: Sales analytics and reporting");
        puts("0. Save and exit");
        if (!read_int("Choose an option: ", &choice)) {
            puts("Invalid menu choice.");
            continue;
        }

        if (choice == 0) {
            int p_ok = save_products(&products, DATA_FILE);
            int i_ok = inventory_save(&inventory, INVENTORY_FILE);
            puts(p_ok && i_ok ? "All data saved. Goodbye."
                              : "Warning: one or more files could not be saved.");
            break;
        } else if (choice == 1) {
            register_product(&products);
        } else if (choice == 2) {
            list_products(&products);
        } else if (choice == 3) {
            stock_in(&inventory, &products);
        } else if (choice == 4) {
            stock_out(&inventory, &products);
        } else if (choice == 5) {
            inventory_list_batches(&inventory, &products);
        } else if (choice == 6) {
            show_stock_summary(&inventory, &products);
        } else if (choice == 7) {
            show_all_alerts(&inventory, &products);
        } else if (choice == 12) {
            if (!save_products(&products, DATA_FILE) ||
                !inventory_save(&inventory, INVENTORY_FILE)) {
                puts("Could not save current data. Member 3 menu was not opened.");
                continue;
            }
            member3_menu();
            if (!load_products(&products, DATA_FILE) ||
                !inventory_load(&inventory, INVENTORY_FILE, &products)) {
                puts("Could not reload data after Member 3 menu.");
                return 1;
            }
        } else if (choice == 9) {
            update_product_flow(&products);
        } else if (choice == 10) {
            delete_product_flow(&products, &inventory);
        } else if (choice == 11) {
            search_products_flow(&products);
        } else if (choice == 8) {
            sort_products_by_name(&products);
            if (save_products(&products, DATA_FILE))
                puts("Products sorted by name and saved.");
            else
                puts("Products sorted in memory, but saving failed.");
            list_products(&products);
        } else {
            puts("Unknown option. Try again.");
        }
    }
    return 0;
}
