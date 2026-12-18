#ifndef PRODUCT_MANAGER_H
#define PRODUCT_MANAGER_H

#include <stddef.h>

#define MAX_PRODUCTS 200
#define ID_LENGTH 20
#define NAME_LENGTH 60
#define CATEGORY_LENGTH 40
#define SUPPLIER_LENGTH 60
#define DATA_FILE "products.txt"

typedef struct {
    char id[ID_LENGTH];
    char name[NAME_LENGTH];
    char category[CATEGORY_LENGTH];
    double unit_price;
    char supplier[SUPPLIER_LENGTH];
    int reorder_level;
} Product;

typedef struct {
    Product items[MAX_PRODUCTS];
    size_t count;
} ProductCatalog;

/* Load/save the product master-data file. */
int load_products(ProductCatalog *catalog, const char *filename);
int save_products(const ProductCatalog *catalog, const char *filename);

/* Product master-data operations. */
int add_product(ProductCatalog *catalog, const Product *product);
int update_product(ProductCatalog *catalog, const char *id,
                   const Product *replacement);
int delete_product(ProductCatalog *catalog, const char *id);
const Product *find_product_by_id(const ProductCatalog *catalog,
                                  const char *id);
void list_products(const ProductCatalog *catalog);
void sort_products_by_name(ProductCatalog *catalog);

#endif
