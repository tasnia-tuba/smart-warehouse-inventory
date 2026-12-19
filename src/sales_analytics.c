#include "sales_analytics.h"

#include <stdio.h>
#include <string.h>
#include <math.h>

static int valid_period(Date start, Date end)
{
    return date_is_valid(start) && date_is_valid(end) &&
           date_compare(start, end) <= 0;
}

static int valid_product_id(const char *id)
{
    return id != NULL && id[0] != '\0' &&
           strlen(id) < ID_LENGTH &&
           strchr(id, '|') == NULL &&
           strchr(id, '\n') == NULL &&
           strchr(id, '\r') == NULL;
}

int sales_load(SalesLog *sales, const ProductCatalog *products,
               const char *filename)
{
    FILE *file;
    char line[128];

    if (sales == NULL || products == NULL || filename == NULL) return 0;
    sales->count = 0;
    file = fopen(filename, "r");
    if (file == NULL) return 1; /* First run: no sales yet. */

    while (fgets(line, sizeof line, file) != NULL) {
        SaleRecord record;
        char date_text[16], extra;
        size_t length = strlen(line);
        int fields;

        /* Remove the line ending before checking for unexpected extra data. */
        while (length > 0 &&
               (line[length - 1] == '\\n' || line[length - 1] == '\\r')) {
            line[--length] = '\\0';
        }

        fields = sscanf(line, "%19[^|]|%d|%15[^|]|%c",
                        record.product_id, &record.quantity,
                        date_text, &extra);
        if (fields == 3 && record.quantity > 0 &&
            valid_product_id(record.product_id) &&
            find_product_by_id(products, record.product_id) != NULL &&
            date_parse(date_text, &record.sale_date) &&
            sales->count < MAX_SALES) {
            sales->items[sales->count++] = record;
        }
    }
    fclose(file);
    return 1;
}

int sales_save(const SalesLog *sales, const char *filename)
{
    FILE *file;
    size_t i;
    if (sales == NULL || filename == NULL) return 0;
    file = fopen(filename, "w");
    if (file == NULL) return 0;

    for (i = 0; i < sales->count; ++i) {
        char date_text[16];
        date_format(sales->items[i].sale_date, date_text, sizeof date_text);
        if (fprintf(file, "%s|%d|%s\n", sales->items[i].product_id,
                    sales->items[i].quantity, date_text) < 0) {
            fclose(file);
            return 0;
        }
    }
    return fclose(file) == 0;
}

int sales_record(SalesLog *sales, Inventory *inventory,
                 const ProductCatalog *products, const char *product_id,
                 int quantity, Date sale_date)
{
    SaleRecord record;
    const Product *product;

    if (sales == NULL || inventory == NULL || products == NULL ||
        !valid_product_id(product_id) || quantity <= 0 ||
        !date_is_valid(sale_date) || sales->count >= MAX_SALES)
        return 0;

    product = find_product_by_id(products, product_id);
    if (product == NULL ||
        inventory_sellable_quantity(inventory, product_id, sale_date) < quantity)
        return 0;

    /* Stock-out uses Member 2's FEFO algorithm. Log only a successful sale. */
    if (!inventory_stock_out(inventory, products, product_id, quantity, sale_date))
        return 0;

    (void)strcpy(record.product_id, product_id);
    record.quantity = quantity;
    record.sale_date = sale_date;
    sales->items[sales->count++] = record;
    return 1;
}

int sales_quantity_for_product(const SalesLog *sales, const char *product_id,
                               Date start, Date end)
{
    size_t i;
    long total = 0;
    if (sales == NULL || !valid_product_id(product_id) ||
        !valid_period(start, end)) return 0;

    for (i = 0; i < sales->count; ++i) {
        const SaleRecord *r = &sales->items[i];
        if (strcmp(r->product_id, product_id) == 0 &&
            date_compare(r->sale_date, start) >= 0 &&
            date_compare(r->sale_date, end) <= 0) {
            total += r->quantity;
            if (total > 2147483647L) return 2147483647;
        }
    }
    return (int)total;
}

double sales_average_daily(const SalesLog *sales, const char *product_id,
                           Date start, Date end)
{
    int days, quantity;
    if (!valid_period(start, end)) return 0.0;
    days = date_days_until(start, end) + 1;
    quantity = sales_quantity_for_product(sales, product_id, start, end);
    return days > 0 ? (double)quantity / (double)days : 0.0;
}

int sales_restock_quantity(const SalesLog *sales, const Inventory *inventory,
                           const ProductCatalog *products, const char *product_id,
                           Date start, Date end, int lead_time_days,
                           int safety_stock)
{
    double average, recommended;
    int current_stock;
    if (sales == NULL || inventory == NULL || products == NULL ||
        find_product_by_id(products, product_id) == NULL ||
        !valid_period(start, end) || lead_time_days < 0 || safety_stock < 0)
        return -1;

    average = sales_average_daily(sales, product_id, start, end);
    current_stock = inventory_sellable_quantity(inventory, product_id, end);
    recommended = average * lead_time_days + safety_stock - current_stock;
    if (recommended <= 0.0) return 0;
    if (recommended >= 2147483647.0) return 2147483647;
    /* Round up: a fractional unit cannot be ordered. */
    return (int)ceil(recommended);
}

static void print_report(FILE *out, const SalesLog *sales,
                         const Inventory *inventory,
                         const ProductCatalog *products,
                         Date start, Date end)
{
    size_t i, j;
    double total_value = 0.0;
    int category_count = 0;
    ProductSales ranking[MAX_PRODUCTS];

    fprintf(out, "SMART WAREHOUSE - SALES AND INVENTORY REPORT\n");
    fprintf(out, "Period: ");
    {
        char a[16], b[16];
        date_format(start, a, sizeof a);
        date_format(end, b, sizeof b);
        fprintf(out, "%s to %s\n\n", a, b);
    }

    fprintf(out, "STOCK VALUATION\n");
    fprintf(out, "Product ID | Product | Units | Unit Price | Stock Value\n");
    for (i = 0; i < products->count; ++i) {
        const Product *p = &products->items[i];
        int units = inventory_total_quantity(inventory, p->id);
        double value = (double)units * p->unit_price;
        total_value += value;
        fprintf(out, "%s | %s | %d | %.2f | %.2f\n",
                p->id, p->name, units, p->unit_price, value);
    }
    fprintf(out, "Total stock value: %.2f\n\n", total_value);

    fprintf(out, "CATEGORY SUMMARY\n");
    for (i = 0; i < products->count; ++i) {
        int seen = 0, units = 0;
        double value = 0.0;
        for (j = 0; j < i; ++j)
            if (strcmp(products->items[j].category,
                       products->items[i].category) == 0) seen = 1;
        if (seen) continue;
        for (j = i; j < products->count; ++j) {
            if (strcmp(products->items[j].category,
                       products->items[i].category) == 0) {
                int q = inventory_total_quantity(inventory, products->items[j].id);
                units += q;
                value += (double)q * products->items[j].unit_price;
            }
        }
        fprintf(out, "%s | Units: %d | Value: %.2f\n",
                products->items[i].category, units, value);
        ++category_count;
    }
    if (!category_count) fprintf(out, "No product categories available.\n");

    for (i = 0; i < products->count; ++i) {
        ranking[i].quantity_sold =
            sales_quantity_for_product(sales, products->items[i].id, start, end);
        (void)strcpy(ranking[i].product_id, products->items[i].id);
    }
    /* Selection sort: highest quantity sold first. */
    for (i = 0; i < products->count; ++i) {
        size_t best = i;
        for (j = i + 1; j < products->count; ++j)
            if (ranking[j].quantity_sold > ranking[best].quantity_sold)
                best = j;
        if (best != i) {
            ProductSales temp = ranking[i];
            ranking[i] = ranking[best];
            ranking[best] = temp;
        }
    }

    fprintf(out, "\nTOP-SELLING PRODUCTS\n");
    for (i = 0; i < products->count && i < TOP_SELLER_COUNT; ++i) {
        const Product *p = find_product_by_id(products, ranking[i].product_id);
        if (p != NULL)
            fprintf(out, "%zu. %s (%s) - %d unit(s)\n",
                    i + 1, p->name, p->id, ranking[i].quantity_sold);
    }

    fprintf(out, "\nSALES BY PERIOD\n");
    fprintf(out, "Product ID | Product | Quantity Sold | Average per Day\n");
    for (i = 0; i < products->count; ++i) {
        const Product *p = &products->items[i];
        int quantity = sales_quantity_for_product(sales, p->id, start, end);
        fprintf(out, "%s | %s | %d | %.2f\n", p->id, p->name,
                quantity, sales_average_daily(sales, p->id, start, end));
    }
}

void sales_show_analytics(const SalesLog *sales, const Inventory *inventory,
                          const ProductCatalog *products, Date start, Date end)
{
    if (sales == NULL || inventory == NULL || products == NULL ||
        !valid_period(start, end)) {
        puts("Cannot display analytics: invalid data or date range.");
        return;
    }
    print_report(stdout, sales, inventory, products, start, end);
}

int sales_write_report(const SalesLog *sales, const Inventory *inventory,
                       const ProductCatalog *products, Date start, Date end,
                       const char *filename)
{
    FILE *file;
    if (sales == NULL || inventory == NULL || products == NULL ||
        filename == NULL || !valid_period(start, end)) return 0;
    file = fopen(filename, "w");
    if (file == NULL) return 0;
    print_report(file, sales, inventory, products, start, end);
    return fclose(file) == 0;
}
