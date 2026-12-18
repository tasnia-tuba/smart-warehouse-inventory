#include "product_manager.h"

#include <stdio.h>
#include <string.h>
#include <math.h>

static int valid_text(const char *value, size_t capacity)
{
    size_t i;
    if (value == NULL || value[0] == '\0' || strlen(value) >= capacity)
        return 0;
    for (i = 0; value[i] != '\0'; ++i) {
        if (value[i] == '|' || value[i] == '\n' || value[i] == '\r')
            return 0;
    }
    return 1;
}

static int valid_product(const Product *p)
{
    return p != NULL &&
           valid_text(p->id, ID_LENGTH) &&
           valid_text(p->name, NAME_LENGTH) &&
           valid_text(p->category, CATEGORY_LENGTH) &&
           valid_text(p->supplier, SUPPLIER_LENGTH) &&
           isfinite(p->unit_price) && p->unit_price >= 0.0 &&
           p->reorder_level >= 0;
}

int load_products(ProductCatalog *catalog, const char *filename)
{
    FILE *file;
    char line[512];

    if (catalog == NULL || filename == NULL)
        return 0;

    catalog->count = 0;
    file = fopen(filename, "r");
    if (file == NULL)
        return 1; /* A missing file means a new, empty catalog. */

    while (fgets(line, sizeof line, file) != NULL) {
        Product p;
        int fields = sscanf(line, "%19[^|]|%59[^|]|%39[^|]|%lf|%59[^|]|%d",
                            p.id, p.name, p.category, &p.unit_price,
                            p.supplier, &p.reorder_level);
        if (fields == 6 && valid_product(&p) &&
            catalog->count < MAX_PRODUCTS &&
            find_product_by_id(catalog, p.id) == NULL) {
            catalog->items[catalog->count++] = p;
        }
    }

    fclose(file);
    return 1;
}

int save_products(const ProductCatalog *catalog, const char *filename)
{
    FILE *file;
    size_t i;

    if (catalog == NULL || filename == NULL)
        return 0;

    file = fopen(filename, "w");
    if (file == NULL)
        return 0;

    for (i = 0; i < catalog->count; ++i) {
        const Product *p = &catalog->items[i];
        if (fprintf(file, "%s|%s|%s|%.2f|%s|%d\n",
                    p->id, p->name, p->category, p->unit_price,
                    p->supplier, p->reorder_level) < 0) {
            fclose(file);
            return 0;
        }
    }

    return fclose(file) == 0;
}

const Product *find_product_by_id(const ProductCatalog *catalog,
                                  const char *id)
{
    size_t i;
    if (catalog == NULL || id == NULL)
        return NULL;

    for (i = 0; i < catalog->count; ++i) {
        if (strcmp(catalog->items[i].id, id) == 0)
            return &catalog->items[i];
    }
    return NULL;
}

int add_product(ProductCatalog *catalog, const Product *product)
{
    if (catalog == NULL || !valid_product(product) ||
        catalog->count >= MAX_PRODUCTS ||
        find_product_by_id(catalog, product->id) != NULL)
        return 0;

    catalog->items[catalog->count++] = *product;
    return 1;
}

int update_product(ProductCatalog *catalog, const char *id,
                   const Product *replacement)
{
    size_t i;
    if (catalog == NULL || id == NULL || !valid_product(replacement) ||
        strcmp(id, replacement->id) != 0)
        return 0;

    for (i = 0; i < catalog->count; ++i) {
        if (strcmp(catalog->items[i].id, id) == 0) {
            catalog->items[i] = *replacement;
            return 1;
        }
    }
    return 0;
}

int delete_product(ProductCatalog *catalog, const char *id)
{
    size_t i;
    if (catalog == NULL || id == NULL)
        return 0;

    for (i = 0; i < catalog->count; ++i) {
        if (strcmp(catalog->items[i].id, id) == 0) {
            size_t remaining = catalog->count - i - 1;
            if (remaining > 0) {
                memmove(&catalog->items[i], &catalog->items[i + 1],
                        remaining * sizeof catalog->items[0]);
            }
            --catalog->count;
            return 1;
        }
    }
    return 0;
}

void list_products(const ProductCatalog *catalog)
{
    size_t i;
    if (catalog == NULL || catalog->count == 0) {
        puts("No products registered.");
        return;
    }

    puts("\nID | Name | Category | Unit price | Supplier | Reorder level");
    puts("----------------------------------------------------------------");
    for (i = 0; i < catalog->count; ++i) {
        const Product *p = &catalog->items[i];
        printf("%s | %s | %s | %.2f | %s | %d\n",
               p->id, p->name, p->category, p->unit_price,
               p->supplier, p->reorder_level);
    }
}

void sort_products_by_name(ProductCatalog *catalog)
{
    size_t i;
    if (catalog == NULL)
        return;

    /* Insertion sort: suitable for the small product catalog in this lab. */
    for (i = 1; i < catalog->count; ++i) {
        Product key = catalog->items[i];
        size_t j = i;
        while (j > 0 &&
               strcmp(catalog->items[j - 1].name, key.name) > 0) {
            catalog->items[j] = catalog->items[j - 1];
            --j;
        }
        catalog->items[j] = key;
    }
}
