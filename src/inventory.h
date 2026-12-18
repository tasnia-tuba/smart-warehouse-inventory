#ifndef INVENTORY_H
#define INVENTORY_H

#include <stddef.h>
#include "date.h"
#include "product_manager.h"

#define MAX_BATCHES 1000
#define BATCH_ID_LENGTH 24
#define INVENTORY_FILE "inventory_batches.txt"
#define TRANSACTION_FILE "inventory_transactions.txt"
#define NEAR_EXPIRY_DAYS 30

typedef struct {
    char batch_id[BATCH_ID_LENGTH];
    char product_id[ID_LENGTH];
    int quantity;
    Date received_date;
    Date expiry_date;
} InventoryBatch;

typedef struct {
    InventoryBatch batches[MAX_BATCHES];
    size_t count;
} Inventory;

/* Persistence: batch data is separate from Member 1's product master file. */
int inventory_load(Inventory *inventory, const char *filename,
                   const ProductCatalog *products);
int inventory_save(const Inventory *inventory, const char *filename);
int inventory_log_transaction(const char *filename, const char *type,
                              const char *product_id, const char *batch_id,
                              int quantity, Date transaction_date);

/* Stock operations. A successful stock-out consumes earliest-expiring batches. */
int inventory_stock_in(Inventory *inventory, const ProductCatalog *products,
                       const char *batch_id, const char *product_id,
                       int quantity, Date received, Date expiry);
int inventory_stock_out(Inventory *inventory, const ProductCatalog *products,
                        const char *product_id, int quantity, Date today);

int inventory_total_quantity(const Inventory *inventory, const char *product_id);
int inventory_sellable_quantity(const Inventory *inventory, const char *product_id,
                                Date today);
void inventory_list_batches(const Inventory *inventory,
                            const ProductCatalog *products);
void inventory_show_alerts(const Inventory *inventory,
                           const ProductCatalog *products, Date today);
int inventory_dispose_expired(Inventory *inventory, Date today);

#endif
