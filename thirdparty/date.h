/*
------------------------------------------------------------------------------
This software is available under 2 licenses -- choose whichever you prefer.
------------------------------------------------------------------------------
ALTERNATIVE A - MIT License
Copyright (c) 2026 Delfi-CH
Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to do
so, subject to the following conditions:
The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
------------------------------------------------------------------------------
ALTERNATIVE B - Public Domain (www.unlicense.org)
This is free and unencumbered software released into the public domain.
Anyone is free to copy, modify, publish, use, compile, sell, or distribute this
software, either in source code form or as a compiled binary, for any purpose,
commercial or non-commercial, and by any means.
In jurisdictions that recognize copyright laws, the author or authors of this
software dedicate any and all copyright interest in the software to the public
domain. We make this dedication for the benefit of the public at large and to
the detriment of our heirs and successors. We intend this dedication to be an
overt act of relinquishment in perpetuity of all present and future rights to
this software under copyright law.
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
------------------------------------------------------------------------------
*/

#ifndef DATE_H_
#define DATE_H_

#define DH_MAX_STR_LEN 512

#include <stdint.h>
#include <stdbool.h>

typedef struct dh_date {
    uint8_t day;
    uint8_t month;
    int16_t year;
} DH_DATE;

typedef enum dh_months {
    JAN = 0,
    FEB,
    MAR,
    APR,
    MAY,
    JUN,
    JUL,
    AUG,
    SEP,
    OCT,
    NOV,
    DEC,
    DH_MONTH_SIZE
} DH_MONTHS;

typedef enum dh_format {
    DDMMYY = 0,
    YYMMDD,
    MMDDYY,
    YYDDMM,
    DH_FORMAT_SIZE
} DH_FORMAT;

/*
    Compare 2 Dates.
    Returns -1 if date1 > date2, 0 if date1 == date2, 1 if date1 < date2.
*/
int dh_datecmp(DH_DATE *date1, DH_DATE *date2);

/*
    Convert a string into a date.
    The string has to be formatted like
    DD<sep>MM<sep>YYYY
    MM<sep>DD<sep>YYYY
    YYYY<sep>MM<sep>DD
    YYYY<sep>DD<sep>MM
    depending on fmt.
    Does not work with years before christ (years less than 0).
*/
bool dh_strtodate(DH_DATE *date, const char *str, const char *sep, DH_FORMAT fmt);

/*
    Convert a date into a string.
    The string will be formatted like
    DD<sep>MM<sep>YYYY
    MM<sep>DD<sep>YYYY
    YYYY<sep>MM<sep>DD
    YYYY<sep>DD<sep>MM
    depending on fmt.
    Does not work with years before christ (years less than 0).
*/
bool dh_datetostr(char **str, DH_DATE *date, const char *sep, DH_FORMAT fmt);

/*
    Convert a date to a more human readable string.
*/
bool dh_datetoreadable(char **str, DH_DATE *date, bool full_names, DH_FORMAT fmt);

#endif // DATE_H_  

// Implementation

#ifdef DATE_IMPLEMENTATION

#include <time.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int dh_datecmp(DH_DATE *date1, DH_DATE *date2) {
    if (date1->year > date2->year) return -1; 
    if (date1->year < date2->year) return 1; 

    if (date1->year == date2->year) {
        if (date1->month > date2->month) return -1; 
        if (date1->month < date2->month) return 1; 
        
        if (date1->month == date2->month) {
            if (date1->day > date2->day) return -1; 
            if (date1->day < date2->day) return 1; 
            if (date1->day == date2->day) return 0; 
        } 
    } 

    return 0;
} 

bool dh_datetostr(char **str, DH_DATE *date, const char *sep, DH_FORMAT fmt) {
    if (date->year < 0) {
        return false;
    }
    switch (fmt)
    {
    case DDMMYY: {
        sprintf(*str, "%02d%s%02d%s%04d", date->day, sep, date->month, sep, date->year);
        break;
    }
    case MMDDYY: {
        sprintf(*str, "%02d%s%02d%s%04d", date->month, sep, date->day, sep, date->year);
        break;
    }
    case YYMMDD: {
        sprintf(*str, "%04d%s%02d%s%02d", date->year, sep, date->month, sep, date->day);
        break;
    }
    case YYDDMM: {
        sprintf(*str, "%04d%s%02d%s%02d", date->year, sep, date->day, sep, date->month);
        break;
    }
    default:
        return false;
    }
    return true;
}

bool dh_strtodate(DH_DATE *date, const char *str, const char *sep, DH_FORMAT fmt) {
    if (date->year < 0) {
        return false;
    }

    char buf[DH_MAX_STR_LEN] = {0};

    uint8_t day, month = 0;
    int16_t year = 0;

    switch (fmt)
    {
    case DDMMYY: {
        char *pos = (char *) strstr(str, sep);
        if (pos == NULL) return false;
        day = (uint8_t) strtol(pos -2, &pos, 10);

        memcpy(buf, pos, strlen(pos) + 1);
        pos = strstr(buf, sep);
        if (pos == NULL) return false;
        month = (uint8_t) strtol(pos + 1, &pos + 3, 10);

        memcpy(buf, pos + 3, strlen(pos) + 1);
        pos = strstr(buf, sep);
        if (pos == NULL) return false;
        year = (int16_t) strtoul(pos + 1, &pos + 5, 10);
        break;
    }
    case MMDDYY: {
        char *pos = (char *) strstr(str, sep);
        if (pos == NULL) return false;
        month = (uint8_t) strtol(pos -2, &pos, 10);

        memcpy(buf, pos, strlen(pos) + 1);
        pos = strstr(buf, sep);
        if (pos == NULL) return false;
        day = (uint8_t) strtol(pos + 1, &pos + 3, 10);

        memcpy(buf, pos + 3, strlen(pos) + 1);
        pos = strstr(buf, sep);
        if (pos == NULL) return false;
        year = (int16_t) strtol(pos + 1, &pos + 5, 10);
        break;
    }
    case YYMMDD: {
        char *pos = (char *) strstr(str, sep);
        if (pos == NULL) return false;
        year = (int16_t) strtol(pos - 4, &pos, 10);

        memcpy(buf, pos, strlen(pos) + 1);
        pos = strstr(buf, sep);
        if (pos == NULL) return false;
        month = (uint8_t) strtol(pos + 1, &pos + 3, 10);

        memcpy(buf, pos + 3, strlen(pos) + 1);
        pos = strstr(buf, sep);
        if (pos == NULL) return false;
        day = (uint8_t) strtol(pos + 1, &pos + 3, 10);
        break;
    }
    case YYDDMM: {
        char *pos = (char *) strstr(str, sep);
        if (pos == NULL) return false;
        year = (int16_t) strtol(pos - 4, &pos, 10);

        memcpy(buf, pos, strlen(pos) + 1);
        pos = strstr(buf, sep);
        if (pos == NULL) return false;
        day = (uint8_t) strtol(pos + 1, &pos + 3, 10);

        memcpy(buf, pos + 3, strlen(pos) + 1);
        pos = strstr(buf, sep);
        if (pos == NULL) return false;
        month = (uint8_t) strtol(pos + 1, &pos + 3, 10);
        break;
    }
    default:
        return false;
    }

    date->day = day;
    date->month = month;
    date->year = year;
    return true;
}

char *dh_monthtosstr(DH_MONTHS mon) {
    switch (mon)
    {
    case JAN:
        return "Jan.";
    case FEB:
        return "Feb.";
    case MAR:
        return "Mar.";
    case APR:
        return "Apr.";
    case MAY:
        return "May.";
    case JUN:
        return "Jun.";
    case JUL:
        return "Jul.";
    case AUG:
        return "Aug.";
    case SEP:
        return "Sep.";
    case OCT:
        return "Oct.";
    case NOV:
        return "Nov.";
    case DEC:
        return "Dec.";
    default:
        return "";
    }
}

char *dh_monthtolstr(DH_MONTHS mon) {
    switch (mon)
    {
    case JAN:
        return "January";
    case FEB:
        return "February";
    case MAR:
        return "March";
    case APR:
        return "April";
    case MAY:
        return "May";
    case JUN:
        return "June";
    case JUL:
        return "July";
    case AUG:
        return "August";
    case SEP:
        return "September";
    case OCT:
        return "October";
    case NOV:
        return "November";
    case DEC:
        return "December";
    default:
        return "";
    }
}

bool dh_datetoreadable(char **str, DH_DATE *date, bool full_names, DH_FORMAT fmt) {
    switch (fmt)
    {
    case DDMMYY: {
        sprintf(*str, "%d. %s %d", date->day, full_names ? dh_monthtolstr(date->month -1) : dh_monthtosstr(date->month -1), date->year);
        break;
    }
    case MMDDYY: {
        sprintf(*str, "%s %d. %d", full_names ? dh_monthtolstr(date->month -1) : dh_monthtosstr(date->month -1), date->day, date->year);
        break;
    }
    case YYMMDD: {
        sprintf(*str, "%d %s %d.", date->year, full_names ? dh_monthtolstr(date->month -1) : dh_monthtosstr(date->month -1), date->day);
        break;
    }
    case YYDDMM: {
        sprintf(*str, "%d. %d %s", date->year, date->day, full_names ? dh_monthtolstr(date->month -1) : dh_monthtosstr(date->month -1));
        break;
    }
    default:
        return false;
    }
    return true;
}
#endif