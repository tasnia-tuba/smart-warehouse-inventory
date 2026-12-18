#include "date.h"

#include <stdio.h>
#include <time.h>

static int leap_year(int year)
{
    return year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
}

static int days_in_month(int month, int year)
{
    static const int days[] = {0, 31, 28, 31, 30, 31, 30,
                               31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12)
        return 0;
    if (month == 2 && leap_year(year))
        return 29;
    return days[month];
}

int date_is_valid(Date date)
{
    return date.year >= 1900 && date.year <= 9999 &&
           date.month >= 1 && date.month <= 12 && date.day >= 1 &&
           date.day <= days_in_month(date.month, date.year);
}

int date_compare(Date a, Date b)
{
    if (a.year != b.year) return a.year < b.year ? -1 : 1;
    if (a.month != b.month) return a.month < b.month ? -1 : 1;
    if (a.day != b.day) return a.day < b.day ? -1 : 1;
    return 0;
}

int date_parse(const char *text, Date *date)
{
    int day, month, year;
    char extra;
    if (text == NULL || date == NULL ||
        sscanf(text, "%d-%d-%d%c", &day, &month, &year, &extra) != 3)
        return 0;
    date->day = day;
    date->month = month;
    date->year = year;
    return date_is_valid(*date);
}

void date_format(Date date, char *buffer, size_t size)
{
    if (buffer == NULL || size == 0) return;
    (void)snprintf(buffer, size, "%02d-%02d-%04d",
                   date.day, date.month, date.year);
}

Date date_today(void)
{
    Date result = {1, 1, 1970};
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    if (local != NULL) {
        result.day = local->tm_mday;
        result.month = local->tm_mon + 1;
        result.year = local->tm_year + 1900;
    }
    return result;
}

static long days_before_year(int year)
{
    long y = year - 1;
    return 365L * y + y / 4 - y / 100 + y / 400;
}

static long ordinal(Date date)
{
    int month;
    long result = days_before_year(date.year) + date.day;
    for (month = 1; month < date.month; ++month)
        result += days_in_month(month, date.year);
    return result;
}

int date_days_until(Date from, Date to)
{
    if (!date_is_valid(from) || !date_is_valid(to)) return 0;
    return (int)(ordinal(to) - ordinal(from));
}
