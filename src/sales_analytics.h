#ifndef SALES_ANALYTICS_H
#define SALES_ANALYTICS_H

#include <stddef.h>
#include "date.h"
#include "inventory.h"
#include "product_manager.h"

#define MAX_SALES 5000
#define TOP_SELLER_COUNT 5
#define SALES_FILE "sales_records.txt"
#define SALES_REPORT_FILE "sales_report.txt"

typedef struct {
    char product_id[ID_LENGTH];
    int quantity;
    Date sale_date;
} SaleRecord;

typedef struct {
    SaleRecord items[MAX_SALES];
    size_t count;
} SalesLog;

typedef struct {
    char product_id[ID_LENGTH];
    int quantity_sold;
} ProductSales;

/* Sales persistence and validated stock-backed sale recording. */
int sales_load(SalesLog *sales, const ProductCatalog *products,
               const char *filename);
int sales_save(const SalesLog *sales, const char *filename);
int sales_record(SalesLog *sales, Inventory *inventory,
                 const ProductCatalog *products, const char *product_id,
                 int quantity, Date sale_date);

/* Analytics use an inclusive start/end date range. */
int sales_quantity_for_product(const SalesLog *sales, const char *product_id,
                               Date start, Date end);
double sales_average_daily(const SalesLog *sales, const char *product_id,
                           Date start, Date end);
int sales_restock_quantity(const SalesLog *sales, const Inventory *inventory,
                           const ProductCatalog *products, const char *product_id,
                           Date start, Date end, int lead_time_days,
                           int safety_stock);

/* Display or save stock valuation, category, top-seller and period reports. */
void sales_show_analytics(const SalesLog *sales, const Inventory *inventory,
                          const ProductCatalog *products, Date start, Date end);
int sales_write_report(const SalesLog *sales, const Inventory *inventory,
                       const ProductCatalog *products, Date start, Date end,
                       const char *filename);

void member3_menu(void);

#endif
