#ifndef DATE_H
#define DATE_H

#include <stddef.h>

typedef struct {
    int day;
    int month;
    int year;
} Date;

int date_is_valid(Date date);
int date_compare(Date a, Date b);
int date_parse(const char *text, Date *date);
void date_format(Date date, char *buffer, size_t size);
Date date_today(void);
int date_days_until(Date from, Date to);

#endif
