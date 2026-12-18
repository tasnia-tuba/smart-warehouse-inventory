#include "inventory.h"

#include <stdio.h>
#include <string.h>

static int safe_text(const char *s, size_t capacity)
{
    size_t i;
    if (s == NULL || s[0] == '\0' || strlen(s) >= capacity) return 0;
    for (i = 0; s[i] != '\0'; ++i)
        if (s[i] == '|' || s[i] == '\n' || s[i] == '\r') return 0;
    return 1;
}

static int batch_id_exists(const Inventory *inventory, const char *batch_id)
{
    size_t i;
    for (i = 0; i < inventory->count; ++i)
        if (strcmp(inventory->batches[i].batch_id, batch_id) == 0) return 1;
    return 0;
}

static int valid_batch(const InventoryBatch *b, const ProductCatalog *products)
{
    return b != NULL && products != NULL &&
           safe_text(b->batch_id, BATCH_ID_LENGTH) &&
           safe_text(b->product_id, ID_LENGTH) &&
           find_product_by_id(products, b->product_id) != NULL &&
           b->quantity >= 0 && date_is_valid(b->received_date) &&
           date_is_valid(b->expiry_date) &&
           date_compare(b->expiry_date, b->received_date) >= 0;
}

int inventory_load(Inventory *inventory, const char *filename,
                   const ProductCatalog *products)
{
    FILE *file;
    char line[256];
    if (inventory == NULL || filename == NULL || products == NULL) return 0;
    inventory->count = 0;
    file = fopen(filename, "r");
    if (file == NULL) return 1;
    while (fgets(line, sizeof line, file) != NULL) {
        InventoryBatch b;
        char received[16], expiry[16], extra;
        size_t length = strlen(line);
        int fields;
        while (length > 0 && (line[length - 1] == '\\n' ||
               line[length - 1] == '\\r')) line[--length] = '\\0';
        fields = sscanf(line, "%23[^|]|%19[^|]|%d|%15[^|]|%15[^|]|%c",
                        b.batch_id, b.product_id, &b.quantity,
                        received, expiry, &extra);
        if (fields == 5 && date_parse(received, &b.received_date) &&
            date_parse(expiry, &b.expiry_date) && valid_batch(&b, products) &&
            inventory->count < MAX_BATCHES &&
            !batch_id_exists(inventory, b.batch_id))
            inventory->batches[inventory->count++] = b;
    }
    fclose(file);
    return 1;
}

int inventory_save(const Inventory *inventory, const char *filename)
{
    FILE *file;
    size_t i;
    if (inventory == NULL || filename == NULL) return 0;
    file = fopen(filename, "w");
    if (file == NULL) return 0;
    for (i = 0; i < inventory->count; ++i) {
        const InventoryBatch *b = &inventory->batches[i];
        char received[16], expiry[16];
        date_format(b->received_date, received, sizeof received);
        date_format(b->expiry_date, expiry, sizeof expiry);
        if (fprintf(file, "%s|%s|%d|%s|%s\n", b->batch_id,
                    b->product_id, b->quantity, received, expiry) < 0) {
            fclose(file);
            return 0;
        }
    }
    return fclose(file) == 0;
}

int inventory_log_transaction(const char *filename, const char *type,
                              const char *product_id, const char *batch_id,
                              int quantity, Date transaction_date)
{
    FILE *file;
    char date[16];
    if (filename == NULL || !safe_text(type, 16) ||
        !safe_text(product_id, ID_LENGTH) ||
        !safe_text(batch_id, BATCH_ID_LENGTH) ||
        quantity <= 0 || !date_is_valid(transaction_date)) return 0;
    file = fopen(filename, "a");
    if (file == NULL) return 0;
    date_format(transaction_date, date, sizeof date);
    if (fprintf(file, "%s|%s|%s|%d|%s\n", type, product_id,
                batch_id, quantity, date) < 0) {
        fclose(file);
        return 0;
    }
    return fclose(file) == 0;
}

int inventory_total_quantity(const Inventory *inventory, const char *product_id)
{
    size_t i;
    int total = 0;
    if (inventory == NULL || product_id == NULL) return 0;
    for (i = 0; i < inventory->count; ++i) {
        const InventoryBatch *b = &inventory->batches[i];
        if (strcmp(b->product_id, product_id) == 0) {
            if (b->quantity > 2147483647 - total) return 2147483647;
            total += b->quantity;
        }
    }
    return total;
}

int inventory_sellable_quantity(const Inventory *inventory, const char *product_id,
                                Date today)
{
    size_t i;
    int total = 0;
    if (inventory == NULL || product_id == NULL || !date_is_valid(today)) return 0;
    for (i = 0; i < inventory->count; ++i) {
        const InventoryBatch *b = &inventory->batches[i];
        if (strcmp(b->product_id, product_id) == 0 &&
            b->quantity > 0 && date_compare(b->expiry_date, today) >= 0) {
            if (b->quantity > 2147483647 - total) return 2147483647;
            total += b->quantity;
        }
    }
    return total;
}

int inventory_stock_in(Inventory *inventory, const ProductCatalog *products,
                       const char *batch_id, const char *product_id,
                       int quantity, Date received, Date expiry)
{
    InventoryBatch b;
    if (inventory == NULL || products == NULL ||
        inventory->count >= MAX_BATCHES || quantity <= 0 ||
        !safe_text(batch_id, BATCH_ID_LENGTH) ||
        !safe_text(product_id, ID_LENGTH) ||
        find_product_by_id(products, product_id) == NULL ||
        batch_id_exists(inventory, batch_id) ||
        !date_is_valid(received) || !date_is_valid(expiry) ||
        date_compare(expiry, received) < 0) return 0;
    (void)strcpy(b.batch_id, batch_id);
    (void)strcpy(b.product_id, product_id);
    b.quantity = quantity;
    b.received_date = received;
    b.expiry_date = expiry;
    inventory->batches[inventory->count++] = b;
    return 1;
}

int inventory_stock_out(Inventory *inventory, const ProductCatalog *products,
                        const char *product_id, int quantity, Date today)
{
    size_t i, j;
    int remaining = quantity;
    if (inventory == NULL || products == NULL || product_id == NULL ||
        find_product_by_id(products, product_id) == NULL ||
        quantity <= 0 || !date_is_valid(today) ||
        inventory_sellable_quantity(inventory, product_id, today) < quantity)
        return 0;

    /* Pre-validation above makes this operation atomic with respect to stock. */
    while (remaining > 0) {
        size_t selected = inventory->count;
        for (i = 0; i < inventory->count; ++i) {
            const InventoryBatch *candidate = &inventory->batches[i];
            if (strcmp(candidate->product_id, product_id) != 0 ||
                candidate->quantity <= 0 ||
                date_compare(candidate->expiry_date, today) < 0) continue;
            if (selected == inventory->count ||
                date_compare(candidate->expiry_date,
                    inventory->batches[selected].expiry_date) < 0 ||
                (date_compare(candidate->expiry_date,
                    inventory->batches[selected].expiry_date) == 0 &&
                 date_compare(candidate->received_date,
                    inventory->batches[selected].received_date) < 0))
                selected = i;
        }
        if (selected == inventory->count) return 0; /* Defensive invariant. */
        {
            int used = inventory->batches[selected].quantity < remaining ?
                       inventory->batches[selected].quantity : remaining;
            inventory->batches[selected].quantity -= used;
            remaining -= used;
        }
    }

    /* Remove empty batches to keep the file compact. */
    for (i = 0; i < inventory->count; ) {
        if (inventory->batches[i].quantity == 0) {
            for (j = i + 1; j < inventory->count; ++j)
                inventory->batches[j - 1] = inventory->batches[j];
            --inventory->count;
        } else ++i;
    }
    return 1;
}

void inventory_list_batches(const Inventory *inventory,
                            const ProductCatalog *products)
{
    size_t i;
    if (inventory == NULL || inventory->count == 0) {
        puts("No inventory batches recorded.");
        return;
    }
    puts("\nBatch ID | Product | Product name | Qty | Received | Expiry");
    puts("----------------------------------------------------------------");
    for (i = 0; i < inventory->count; ++i) {
        const InventoryBatch *b = &inventory->batches[i];
        const Product *p = find_product_by_id(products, b->product_id);
        char received[16], expiry[16];
        date_format(b->received_date, received, sizeof received);
        date_format(b->expiry_date, expiry, sizeof expiry);
        printf("%s | %s | %s | %d | %s | %s\n", b->batch_id,
               b->product_id, p != NULL ? p->name : "UNKNOWN",
               b->quantity, received, expiry);
    }
}

void inventory_show_alerts(const Inventory *inventory,
                           const ProductCatalog *products, Date today)
{
    size_t i;
    int alerts = 0;
    if (inventory == NULL || !date_is_valid(today)) return;
    puts("\n=== EXPIRY ALERTS ===");
    for (i = 0; i < inventory->count; ++i) {
        const InventoryBatch *b = &inventory->batches[i];
        int days;
        const Product *p;
        if (b->quantity <= 0) continue;
        days = date_days_until(today, b->expiry_date);
        p = find_product_by_id(products, b->product_id);
        if (days < 0) {
            printf("EXPIRED: %s (%s), %d units, expiry was %d day(s) ago.\n",
                   b->batch_id, p ? p->name : b->product_id,
                   b->quantity, -days);
            ++alerts;
        } else if (days <= NEAR_EXPIRY_DAYS) {
            printf("NEAR EXPIRY: %s (%s), %d units, expires in %d day(s).\n",
                   b->batch_id, p ? p->name : b->product_id,
                   b->quantity, days);
            ++alerts;
        }
    }
    if (!alerts) puts("No expired or near-expiry stock.");
}

int inventory_dispose_expired(Inventory *inventory, Date today)
{
    size_t i, j;
    int disposed = 0;
    if (inventory == NULL || !date_is_valid(today)) return -1;
    for (i = 0; i < inventory->count; ) {
        InventoryBatch *b = &inventory->batches[i];
        if (b->quantity > 0 && date_compare(b->expiry_date, today) < 0) {
            if (b->quantity > 2147483647 - disposed) disposed = 2147483647;
            else disposed += b->quantity;
            for (j = i + 1; j < inventory->count; ++j)
                inventory->batches[j - 1] = inventory->batches[j];
            --inventory->count;
        } else ++i;
    }
    return disposed;
}
