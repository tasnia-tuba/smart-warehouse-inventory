#include "../src/inventory.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    ProductCatalog products = {0};
    Inventory inventory = {0}, loaded = {0};
    Product product = {"P-100", "Rice", "Food", 2.50, "Supplier A", 5};
    Date received = {1, 1, 2026};
    Date expiry_early = {31, 12, 2026};
    Date expiry_late = {31, 1, 2027};
    Date today = {1, 12, 2026};

    assert(date_is_valid((Date){29, 2, 2024}));
    assert(!date_is_valid((Date){29, 2, 2025}));
    assert(date_days_until((Date){28, 2, 2024}, (Date){1, 3, 2024}) == 2);
    assert(date_compare((Date){1, 1, 2027}, (Date){31, 12, 2026}) > 0);

    assert(add_product(&products, &product));
    assert(!add_product(&products, &product));
    assert(inventory_stock_in(&inventory, &products, "B-LATE", "P-100",
                              10, received, expiry_late));
    assert(inventory_stock_in(&inventory, &products, "B-EARLY", "P-100",
                              3, received, expiry_early));
    assert(!inventory_stock_in(&inventory, &products, "B-EARLY", "P-100",
                               1, received, expiry_late));
    assert(inventory_total_quantity(&inventory, "P-100") == 13);
    assert(inventory_sellable_quantity(&inventory, "P-100", today) == 13);

    /* FEFO consumes the early-expiry batch first, then the later batch. */
    assert(inventory_stock_out(&inventory, &products, "P-100", 5, today));
    assert(inventory.count == 1);
    assert(strcmp(inventory.batches[0].batch_id, "B-LATE") == 0);
    assert(inventory.batches[0].quantity == 8);
    assert(inventory_total_quantity(&inventory, "P-100") == 8);

    /* Insufficient stock is rejected without changing the balance. */
    assert(!inventory_stock_out(&inventory, &products, "P-100", 9, today));
    assert(inventory_total_quantity(&inventory, "P-100") == 8);

    /* Expired stock remains visible in total but cannot be issued. */
    assert(inventory_stock_in(&inventory, &products, "B-OLD", "P-100",
                              4, received, (Date){30, 11, 2026}));
    assert(inventory_total_quantity(&inventory, "P-100") == 12);
    assert(inventory_sellable_quantity(&inventory, "P-100", today) == 8);
    assert(!inventory_stock_out(&inventory, &products, "P-100", 9, today));
    assert(inventory_total_quantity(&inventory, "P-100") == 12);
    assert(inventory_dispose_expired(&inventory, today) == 4);
    assert(inventory_total_quantity(&inventory, "P-100") == 8);

    assert(inventory_save(&inventory, "member2_test_inventory.txt"));
    assert(inventory_load(&loaded, "member2_test_inventory.txt", &products));
    assert(loaded.count == 1);
    assert(inventory_total_quantity(&loaded, "P-100") == 8);

    (void)remove("member2_test_inventory.txt");
    puts("Member 2 tests passed.");
    return 0;
}
