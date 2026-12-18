#include "inventory.h"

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

static int read_date(const char *prompt, Date *date)
{
    char input[32];
    return read_line(prompt, input, sizeof input) && date_parse(input, date);
}

static int persist(Inventory *inventory)
{
    if (!inventory_save(inventory, INVENTORY_FILE)) {
        puts("ERROR: inventory file could not be saved.");
        return 0;
    }
    return 1;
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
        puts("Stock-in rejected: check product, unique batch ID, dates and quantity.");
        return;
    }
    if (persist(inventory)) {
        if (!inventory_log_transaction(TRANSACTION_FILE, "STOCK_IN", product,
                                       batch, quantity, received))
            puts("WARNING: transaction log could not be written.");
        else puts("Stock-in saved successfully.");
    }
}

static void stock_out(Inventory *inventory, const ProductCatalog *products)
{
    char product[ID_LENGTH];
    int quantity;
    Date today = date_today();
    if (!read_line("Product ID: ", product, sizeof product) ||
        !read_int("Quantity to issue/sell: ", &quantity) || quantity <= 0) {
        puts("Invalid input. No stock was deducted.");
        return;
    }
    if (!inventory_stock_out(inventory, products, product, quantity, today)) {
        printf("Stock-out rejected. Available non-expired stock: %d units.\n",
               inventory_sellable_quantity(inventory, product, today));
        return;
    }
    if (persist(inventory)) {
        if (!inventory_log_transaction(TRANSACTION_FILE, "STOCK_OUT", product,
                                       "FEFO", quantity, today))
            puts("WARNING: transaction log could not be written.");
        else puts("Stock-out completed using FEFO (earliest expiry first).");
    }
}

int main(void)
{
    ProductCatalog products = {0};
    Inventory inventory = {0};
    int choice;
    if (!load_products(&products, DATA_FILE)) {
        puts("Could not load products. Run Member 1's product setup first.");
        return 1;
    }
    if (!inventory_load(&inventory, INVENTORY_FILE, &products)) {
        puts("Could not load inventory batches.");
        return 1;
    }
    for (;;) {
        puts("\n=== MEMBER 2: INVENTORY MANAGEMENT ===");
        puts("1. Receive stock (new batch)");
        puts("2. Issue/sell stock (FEFO)");
        puts("3. View batches");
        puts("4. View product stock summary");
        puts("5. Expiry / near-expiry alerts");
        puts("6. Dispose expired stock");
        puts("0. Save and exit");
        if (!read_int("Choose an option: ", &choice)) {
            puts("Invalid menu choice.");
            continue;
        }
        if (choice == 0) {
            (void)persist(&inventory);
            puts("Goodbye.");
            break;
        } else if (choice == 1) stock_in(&inventory, &products);
        else if (choice == 2) stock_out(&inventory, &products);
        else if (choice == 3) inventory_list_batches(&inventory, &products);
        else if (choice == 4) {
            char id[ID_LENGTH];
            if (read_line("Product ID: ", id, sizeof id) &&
                find_product_by_id(&products, id) != NULL)
                printf("Total: %d | Sellable (not expired): %d units\n",
                       inventory_total_quantity(&inventory, id),
                       inventory_sellable_quantity(&inventory, id, date_today()));
            else puts("Invalid or unknown product ID.");
        } else if (choice == 5)
            inventory_show_alerts(&inventory, &products, date_today());
        else if (choice == 6) {
            int disposed = inventory_dispose_expired(&inventory, date_today());
            if (disposed >= 0 && persist(&inventory))
                printf("Disposed %d expired unit(s).\n", disposed);
        } else puts("Unknown option.");
    }
    return 0;
}
