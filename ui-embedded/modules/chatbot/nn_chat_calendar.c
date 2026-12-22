/* Adapted from this project's T4 firmware components/lunar (9650eb6).
 * Keep the conversion private to avoid duplicate firmware symbols. */
#include "nn_chatbot.h"

#include <math.h>
#include <stddef.h>

/* Vietnamese month rules: Ho Ngoc Duc, https://www.xemamlich.uhm.vn/calrules_en.html
 * New moon and apparent solar longitude: Jean Meeus, Astronomical Algorithms,
 * 2nd ed., chapters 49 and 25. Delta T: https://eclipse.gsfc.nasa.gov/SEcat5/deltatpoly.html
 */
enum {
    FIRST_GREGORIAN_YEAR = 2006,
    LAST_GREGORIAN_YEAR = 2049,
    MONTHS_PER_YEAR = 12,
    WINTER_SOLSTICE_MONTH = 11,
    WINTER_SOLSTICE_SECTOR = 9,
    DEGREES_PER_SECTOR = 30,
    DEGREES_PER_CIRCLE = 360,
    VIETNAM_UTC_OFFSET_HOURS = 7,
    HOURS_PER_DAY = 24,
    SECONDS_PER_DAY = 86400,
};

static const double DEG_TO_RAD = 0.017453292519943295;
static const double J2000 = 2451545.0;
static const double DAYS_PER_JULIAN_CENTURY = 36525.0;
static const double NEW_MOON_EPOCH = 2451550.09766;
static const double SYNODIC_MONTH_DAYS = 29.530588861;
static const double LUNATIONS_PER_CENTURY = 1236.85;
static const double JD_TO_DAY_NUMBER = 0.5;
static const double VIETNAM_OFFSET_DAYS = (double)VIETNAM_UTC_OFFSET_HOURS / HOURS_PER_DAY;

static double sin_degrees(double angle)
{
    return sin(angle * DEG_TO_RAD);
}

static int days_in_month(int year, int month)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap_year = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    return days[month - 1] + (month == 2 && leap_year);
}

/* Gregorian calendar to integral Julian day number (Meeus, chapter 7). */
static int julian_day_number(int year, int month, int day)
{
    const int january_or_february = (14 - month) / MONTHS_PER_YEAR;
    const int adjusted_year = year + 4800 - january_or_february;
    const int adjusted_month = month + MONTHS_PER_YEAR * january_or_february - 3;
    return day + (153 * adjusted_month + 2) / 5 + 365 * adjusted_year + adjusted_year / 4
           - adjusted_year / 100 + adjusted_year / 400 - 32045;
}

static int new_moon_day(int lunation)
{
    const double k = lunation;
    const double t = k / LUNATIONS_PER_CENTURY;
    const double t2 = t * t;
    const double t3 = t2 * t;
    const double t4 = t2 * t2;
    const double mean = NEW_MOON_EPOCH + SYNODIC_MONTH_DAYS * k
                        + 0.00015437 * t2 - 0.000000150 * t3 + 0.00000000073 * t4;
    const double e = 1.0 - 0.002516 * t - 0.0000074 * t2;
    const double solar = 2.5534 + 29.10535670 * k - 0.0000014 * t2 - 0.00000011 * t3;
    const double lunar = 201.5643 + 385.81693528 * k + 0.0107582 * t2
                         + 0.00001238 * t3 - 0.000000058 * t4;
    const double latitude = 160.7108 + 390.67050284 * k - 0.0016118 * t2
                            - 0.00000227 * t3 + 0.000000011 * t4;
    const double node = 124.7746 - 1.56375588 * k + 0.0020672 * t2 + 0.00000215 * t3;

    const double correction = -0.40720 * sin_degrees(lunar)
        + 0.17241 * e * sin_degrees(solar) + 0.01608 * sin_degrees(2 * lunar)
        + 0.01039 * sin_degrees(2 * latitude) + 0.00739 * e * sin_degrees(lunar - solar)
        - 0.00514 * e * sin_degrees(lunar + solar) + 0.00208 * e * e * sin_degrees(2 * solar)
        - 0.00111 * sin_degrees(lunar - 2 * latitude) - 0.00057 * sin_degrees(lunar + 2 * latitude)
        + 0.00056 * e * sin_degrees(2 * lunar + solar) - 0.00042 * sin_degrees(3 * lunar)
        + 0.00042 * e * sin_degrees(solar + 2 * latitude) + 0.00038 * e * sin_degrees(solar - 2 * latitude)
        - 0.00024 * e * sin_degrees(2 * lunar - solar) - 0.00017 * sin_degrees(node)
        - 0.00007 * sin_degrees(lunar + 2 * solar) + 0.00004 * sin_degrees(2 * lunar - 2 * latitude)
        + 0.00004 * sin_degrees(3 * solar) + 0.00003 * sin_degrees(lunar + solar - 2 * latitude)
        + 0.00003 * sin_degrees(2 * lunar + 2 * latitude) - 0.00003 * sin_degrees(lunar + solar + 2 * latitude)
        + 0.00003 * sin_degrees(lunar - solar + 2 * latitude) - 0.00002 * sin_degrees(lunar - solar - 2 * latitude)
        - 0.00002 * sin_degrees(3 * lunar + solar) + 0.00002 * sin_degrees(4 * lunar);

    /* Chapter 49 planetary arguments, in degrees, with amplitudes in days. */
    static const struct {
        double angle;
        double rate;
        double amplitude;
    } planetary_terms[] = {
        {299.77,  0.107408, 0.000325}, {251.88,  0.016321, 0.000165},
        {251.83, 26.651886, 0.000164}, {349.42, 36.412478, 0.000126},
        { 84.66, 18.206239, 0.000110}, {141.74, 53.303771, 0.000062},
        {207.14,  2.453732, 0.000060}, {154.84,  7.306860, 0.000056},
        { 34.52, 27.261239, 0.000047}, {207.19,  0.121824, 0.000042},
        {291.34,  1.844379, 0.000040}, {161.72, 24.198154, 0.000037},
        {239.56, 25.513099, 0.000035}, {331.55,  3.592518, 0.000023},
    };
    double planetary = 0.0;
    for (size_t i = 0; i < sizeof(planetary_terms) / sizeof(planetary_terms[0]); ++i) {
        double angle = planetary_terms[i].angle + planetary_terms[i].rate * k;
        if (i == 0) {
            angle -= 0.009173 * t2;
        }
        planetary += planetary_terms[i].amplitude * sin_degrees(angle);
    }

    /* Convert terrestrial time to UTC with the 2005–2050 Delta T model. */
    const double years_since_j2000 = 100.0 * t;
    const double delta_t = 62.92 + years_since_j2000 * (0.32217 + 0.005589 * years_since_j2000);
    return (int)floor(mean + correction + planetary - delta_t / SECONDS_PER_DAY
                      + VIETNAM_OFFSET_DAYS + JD_TO_DAY_NUMBER);
}

static int lunation_for_day(int day)
{
    int k = (int)floor((day - JD_TO_DAY_NUMBER - VIETNAM_OFFSET_DAYS - NEW_MOON_EPOCH)
                       / SYNODIC_MONTH_DAYS);
    if (new_moon_day(k + 1) <= day) {
        ++k;
    } else if (new_moon_day(k) > day) {
        --k;
    }
    return k;
}

/* Apparent solar longitude sector at the start of a civil day in Vietnam. */
static int solar_sector(int day)
{
    const double utc_jd = day - JD_TO_DAY_NUMBER - VIETNAM_OFFSET_DAYS;
    const double t = (utc_jd - J2000) / DAYS_PER_JULIAN_CENTURY;
    const double mean = 280.46646 + (36000.76983 + 0.0003032 * t) * t;
    const double anomaly = 357.52911 + (35999.05029 - 0.0001537 * t) * t;
    const double center = (1.914602 - (0.004817 + 0.000014 * t) * t) * sin_degrees(anomaly)
                          + (0.019993 - 0.000101 * t) * sin_degrees(2 * anomaly)
                          + 0.000289 * sin_degrees(3 * anomaly);
    const double apparent = mean + center - 0.00569 - 0.00478 * sin_degrees(125.04 - 1934.136 * t);
    return (int)(fmod(apparent, DEGREES_PER_CIRCLE) / DEGREES_PER_SECTOR);
}

static int winter_lunation(int year)
{
    const int last_lunation = lunation_for_day(julian_day_number(year, MONTHS_PER_YEAR, 31));
    /* If the last moon starts after the solstice, month 11 starts one moon earlier. */
    return last_lunation - (solar_sector(new_moon_day(last_lunation)) >= WINTER_SOLSTICE_SECTOR);
}

static int convert(int year, int month, int day, nn_chat_lunar_t *out)
{
    if (out == NULL || year < FIRST_GREGORIAN_YEAR || year > LAST_GREGORIAN_YEAR
            || month < 1 || month > MONTHS_PER_YEAR || day < 1 || day > days_in_month(year, month)) {
        return false;
    }

    const int gregorian_day = julian_day_number(year, month, day);
    const int lunation = lunation_for_day(gregorian_day);
    const int current_winter = winter_lunation(year);
    const int winter_year = year - (lunation < current_winter);
    const int first = lunation < current_winter ? winter_lunation(winter_year) : current_winter;
    const int next = lunation < current_winter ? current_winter : winter_lunation(year + 1);
    int months_from_winter = lunation - first;
    bool leap = false;

    if (next - first > MONTHS_PER_YEAR) {
        /* A month with no principal term has the same sector at both boundaries. */
        for (int candidate = first + 1; candidate <= lunation; ++candidate) {
            if (solar_sector(new_moon_day(candidate)) == solar_sector(new_moon_day(candidate + 1))) {
                --months_from_winter;
                leap = candidate == lunation;
                break;
            }
        }
    }

    const int month_index = WINTER_SOLSTICE_MONTH - 1 + months_from_winter;
    *out = (nn_chat_lunar_t){
        .state = NN_CHAT_FRESH,
        .date = (uint32_t)(year * 10000 + month * 100 + day),
        .year = (unsigned)(winter_year + month_index / MONTHS_PER_YEAR),
        .month = (unsigned)(month_index % MONTHS_PER_YEAR + 1),
        .day = (unsigned)(gregorian_day - new_moon_day(lunation) + 1),
        .leap = leap,
    };
    return new_moon_day(lunation + 1) - gregorian_day;
}

bool nn_chat_lunar(uint32_t date, nn_chat_lunar_t *out)
{
    return convert((int)(date / 10000), (int)(date / 100 % 100), (int)(date % 100), out) > 0;
}

uint32_t nn_chat_next_day(uint32_t date)
{
    int year = (int)(date / 10000), month = (int)(date / 100 % 100), day = (int)(date % 100);
    if (year < 1 || year > 9999 || month < 1 || month > 12 || day < 1 || day > days_in_month(year, month)) return 0;
    if (day < days_in_month(year, month)) return date + 1;
    if (month < 12) return (date / 100 + 1) * 100 + 1;
    return year == 9999 ? 0 : (uint32_t)((year + 1) * 10000 + 101);
}

bool nn_chat_month(uint32_t ym, nn_chat_month_t *out)
{
    int year = (int)(ym / 100), month = (int)(ym % 100);
    if (!out || ym < NN_CHAT_FIRST_MONTH || ym > NN_CHAT_LAST_MONTH || month < 1 || month > 12) return false;
    out->first_weekday = (unsigned)(julian_day_number(year, month, 1) % 7);
    out->count = (unsigned)days_in_month(year, month);
    /* Recompute astronomical terms only at lunar boundaries, never on every frame. */
    int remaining = 0;
    for (unsigned i = 0; i < out->count; i++) {
        if (!remaining) remaining = convert(year, month, (int)i + 1, out->days + i);
        else {
            out->days[i] = out->days[i - 1];
            out->days[i].date++;
            out->days[i].day++;
        }
        remaining--;
    }
    return true;
}
