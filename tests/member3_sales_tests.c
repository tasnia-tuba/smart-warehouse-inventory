#include "sales_analytics.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    ProductCatalog products = {0};
    Inventory inventory = {0};
    SalesLog sales = {0};
    Product p = {"P100", "Coffee", "Beverage", 250.0, "Supplier A", 5};
    Date received = {1, 1, 2026}, expiry = {31, 12, 2027};
    Date first = {1, 1, 2026}, last = {10, 1, 2026};
    Date sale_day = {5, 1, 2026};

    remove("sales_test_products.tmp");
    remove("sales_test_inventory.tmp");
    remove("sales_test_log.tmp");
    assert(add_product(&products, &p));
    assert(inventory_stock_in(&inventory, &products, "B001", "P100",
                              40, received, expiry));
    assert(sales_record(&sales, &inventory, &products, "P100", 10, sale_day));
    assert(inventory_sellable_quantity(&inventory, "P100", sale_day) == 30);
    assert(sales_quantity_for_product(&sales, "P100", first, last) == 10);
    assert(sales_average_daily(&sales, "P100", first, last) == 1.0);
    assert(sales_restock_quantity(&sales, &inventory, &products, "P100",
                                  first, last, 10, 5) == 0);
    assert(!sales_record(&sales, &inventory, &products, "P100", 100, sale_day));
    assert(sales_save(&sales, "sales_test_log.tmp"));
    {
        SalesLog loaded = {0};
        assert(sales_load(&loaded, &products, "sales_test_log.tmp"));
        assert(loaded.count == 1);
        assert(loaded.items[0].quantity == 10);
    }
    assert(sales_write_report(&sales, &inventory, &products, first, last,
                              "sales_test_report.tmp"));
    remove("sales_test_log.tmp");
    remove("sales_test_report.tmp");
    puts("Member 3 sales tests passed.");
    return 0;
}
