#include "product_manager.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int read_line(const char *prompt, char *buffer, size_t size)
{
    size_t length;
    printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin) == NULL)
        return 0;
    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n')
        buffer[length - 1] = '\0';
    else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }
    return buffer[0] != '\0';
}

static int read_double_value(const char *prompt, double *value)
{
    char input[80], *end;
    if (!read_line(prompt, input, sizeof input))
        return 0;
    *value = strtod(input, &end);
    return end != input && *end == '\0' && isfinite(*value) && *value >= 0.0;
}

static int read_int_value(const char *prompt, int *value)
{
    char input[80], *end;
    long parsed;
    if (!read_line(prompt, input, sizeof input))
        return 0;
    parsed = strtol(input, &end, 10);
    if (end == input || *end != '\0' || parsed < 0 || parsed > 100000000)
        return 0;
    *value = (int)parsed;
    return 1;
}

static int read_product(Product *p)
{
    return read_line("Product ID: ", p->id, sizeof p->id) &&
           read_line("Product name: ", p->name, sizeof p->name) &&
           read_line("Category: ", p->category, sizeof p->category) &&
           read_double_value("Unit price: ", &p->unit_price) &&
           read_line("Supplier: ", p->supplier, sizeof p->supplier) &&
           read_int_value("Reorder level: ", &p->reorder_level);
}

static void search_products(const ProductCatalog *catalog)
{
    char term[NAME_LENGTH];
    size_t i;
    int found = 0;

    if (!read_line("Enter ID, name, or category to search: ",
                   term, sizeof term)) {
        puts("Search text cannot be empty.");
        return;
    }

    for (i = 0; i < catalog->count; ++i) {
        const Product *p = &catalog->items[i];
        if (strstr(p->id, term) != NULL ||
            strstr(p->name, term) != NULL ||
            strstr(p->category, term) != NULL) {
            printf("%s | %s | %s | %.2f | %s | reorder at %d\n",
                   p->id, p->name, p->category, p->unit_price,
                   p->supplier, p->reorder_level);
            found = 1;
        }
    }
    if (!found)
        puts("No matching product found.");
}

int main(void)
{
    ProductCatalog catalog = {0};
    int choice;

    if (!load_products(&catalog, DATA_FILE)) {
        puts("Could not load product data.");
        return 1;
    }

    for (;;) {
        puts("\n=== MEMBER 1: PRODUCT MANAGEMENT ===");
        puts("1. Register product");
        puts("2. Update product");
        puts("3. Delete product");
        puts("4. Search by ID/name/category");
        puts("5. List all products");
        puts("6. Sort products by name");
        puts("0. Save and exit");

        if (!read_int_value("Choose an option: ", &choice)) {
            puts("Invalid menu choice.");
            continue;
        }

        if (choice == 0) {
            if (save_products(&catalog, DATA_FILE))
                puts("Product data saved. Goodbye.");
            else
                puts("Error: product data could not be saved.");
            break;
        } else if (choice == 1) {
            Product p;
            if (!read_product(&p)) {
                puts("Invalid input. Check required fields and numeric values.");
            } else if (add_product(&catalog, &p)) {
                puts("Product registered successfully.");
                if (!save_products(&catalog, DATA_FILE))
                    puts("Warning: could not save the file.");
            } else {
                puts("Registration failed: duplicate ID, invalid data, or catalog full.");
            }
        } else if (choice == 2) {
            char id[ID_LENGTH];
            Product p;
            if (!read_line("Enter ID of product to update: ", id, sizeof id)) {
                puts("Invalid ID.");
            } else if (find_product_by_id(&catalog, id) == NULL) {
                puts("Product not found.");
            } else {
                puts("Enter the replacement product details (keep the same ID).");
                if (!read_product(&p) || strcmp(id, p.id) != 0) {
                    puts("Invalid data or ID mismatch; no changes made.");
                } else if (update_product(&catalog, id, &p)) {
                    puts("Product updated.");
                    if (!save_products(&catalog, DATA_FILE))
                        puts("Warning: could not save the file.");
                }
            }
        } else if (choice == 3) {
            char id[ID_LENGTH];
            if (!read_line("Enter product ID to delete: ", id, sizeof id)) {
                puts("Invalid ID.");
            } else if (delete_product(&catalog, id)) {
                puts("Product deleted.");
                if (!save_products(&catalog, DATA_FILE))
                    puts("Warning: could not save the file.");
            } else {
                puts("Product not found.");
            }
        } else if (choice == 4) {
            search_products(&catalog);
        } else if (choice == 5) {
            list_products(&catalog);
        } else if (choice == 6) {
            sort_products_by_name(&catalog);
            puts("Products sorted by name.");
            list_products(&catalog);
        } else {
            puts("Unknown option. Try again.");
        }
    }

    return 0;
}
