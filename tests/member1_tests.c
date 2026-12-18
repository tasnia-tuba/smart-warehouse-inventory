#include "product_manager.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Product make_product(const char *id, const char *name,
                            const char *category, double price,
                            const char *supplier, int reorder_level)
{
    Product p = {0};
    snprintf(p.id, sizeof p.id, "%s", id);
    snprintf(p.name, sizeof p.name, "%s", name);
    snprintf(p.category, sizeof p.category, "%s", category);
    p.unit_price = price;
    snprintf(p.supplier, sizeof p.supplier, "%s", supplier);
    p.reorder_level = reorder_level;
    return p;
}

int main(void)
{
    const char *test_file = "member1_test_products.tmp";
    ProductCatalog catalog = {0};
    ProductCatalog loaded = {0};
    Product rice = make_product("P101", "Rice", "Grocery", 75.0,
                                "Local Supplier", 10);
    Product tea = make_product("P102", "Tea", "Beverage", 120.0,
                               "Tea Supplier", 5);
    Product replacement = make_product("P101", "Brown Rice", "Grocery",
                                        82.5, "Local Supplier", 12);
    Product invalid = make_product("P103", "Oil", "Grocery", -1.0,
                                   "Oil Supplier", 4);

    remove(test_file);

    /* A missing data file should load as an empty catalog. */
    assert(load_products(&catalog, test_file) == 1);
    assert(catalog.count == 0);

    /* Registration and duplicate-ID validation. */
    assert(add_product(&catalog, &rice) == 1);
    assert(add_product(&catalog, &tea) == 1);
    assert(add_product(&catalog, &rice) == 0);
    assert(add_product(&catalog, &invalid) == 0);
    assert(catalog.count == 2);

    /* Searching by product ID. */
    assert(find_product_by_id(&catalog, "P101") != NULL);
    assert(find_product_by_id(&catalog, "P999") == NULL);

    /* Update must preserve the product ID. */
    assert(update_product(&catalog, "P101", &replacement) == 1);
    assert(strcmp(find_product_by_id(&catalog, "P101")->name,
                  "Brown Rice") == 0);
    assert(update_product(&catalog, "P101", &tea) == 0);

    /* Insertion sort should arrange names alphabetically. */
    sort_products_by_name(&catalog);
    assert(strcmp(catalog.items[0].name, "Brown Rice") == 0);
    assert(strcmp(catalog.items[1].name, "Tea") == 0);

    /* File persistence: save, reload, and compare records. */
    assert(save_products(&catalog, test_file) == 1);
    assert(load_products(&loaded, test_file) == 1);
    assert(loaded.count == 2);
    assert(strcmp(find_product_by_id(&loaded, "P101")->name,
                  "Brown Rice") == 0);
    assert(find_product_by_id(&loaded, "P102") != NULL);

    /* Deletion and not-found handling. */
    assert(delete_product(&loaded, "P102") == 1);
    assert(delete_product(&loaded, "P102") == 0);
    assert(loaded.count == 1);
    assert(find_product_by_id(&loaded, "P102") == NULL);

    remove(test_file);
    puts("Member 1 tests passed.");
    return 0;
}
