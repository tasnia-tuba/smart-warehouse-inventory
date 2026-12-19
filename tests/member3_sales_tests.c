#include "sales_analytics.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    ProductCatalog products = {0};
    Inventory inventory = {0};
    SalesLog sales = {0}, loaded = {0};
    Product coffee = {"P100", "Coffee", "Beverage", 250.0, "Supplier A", 5};
    Product tea = {"P200", "Tea", "Beverage", 180.0, "Supplier B", 3};
    Date received = {1,1,2026}, expiry = {31,12,2027};
    Date start = {1,1,2026}, end = {10,1,2026}, sale_day = {5,1,2026};
    Date invalid = {31,2,2026};

    remove("sales_test_log.tmp");
    remove("sales_test_report.tmp");
    assert(add_product(&products, &coffee));
    assert(add_product(&products, &tea));
    assert(inventory_stock_in(&inventory, &products, "B001", "P100", 40, received, expiry));
    assert(inventory_stock_in(&inventory, &products, "B002", "P200", 20, received, expiry));
    assert(sales_record(&sales, &inventory, &products, "P100", 10, sale_day));
    assert(inventory_sellable_quantity(&inventory, "P100", sale_day) == 30);
    assert(sales_quantity_for_product(&sales, "P100", start, end) == 10);
    assert(sales_average_daily(&sales, "P100", start, end) == 1.0);
    assert(sales_restock_quantity(&sales, &inventory, &products, "P100", start, end, 10, 5) == 0);
    assert(sales_restock_quantity(&sales, &inventory, &products, "P100", start, end, 50, 5) == 25);
    assert(!sales_record(&sales, &inventory, &products, "P100", 0, sale_day));
    assert(!sales_record(&sales, &inventory, &products, "UNKNOWN", 1, sale_day));
    assert(!sales_record(&sales, &inventory, &products, "P100", 100, sale_day));
    assert(!sales_record(&sales, &inventory, &products, "P100", 1, invalid));
    assert(sales.count == 1);
    assert(inventory_sellable_quantity(&inventory, "P100", sale_day) == 30);
    assert(sales_save(&sales, "sales_test_log.tmp"));
    assert(sales_load(&loaded, &products, "sales_test_log.tmp"));
    assert(loaded.count == 1 && loaded.items[0].quantity == 10);
    assert(date_compare(loaded.items[0].sale_date, sale_day) == 0);
    assert(sales_write_report(&sales, &inventory, &products, start, end, "sales_test_report.tmp"));
    {
        FILE *f = fopen("sales_test_report.tmp", "r");
        char data[4096]; size_t n;
        assert(f != NULL);
        n = fread(data, 1, sizeof data - 1, f); data[n] = '\0'; fclose(f);
        assert(strstr(data, "STOCK VALUATION") != NULL);
        assert(strstr(data, "CATEGORY SUMMARY") != NULL);
        assert(strstr(data, "TOP-SELLING PRODUCTS") != NULL);
        assert(strstr(data, "SALES BY PERIOD") != NULL);
    }
    remove("sales_test_log.tmp"); remove("sales_test_report.tmp");
    puts("Member 3 sales analytics tests passed.");
    return 0;
}
