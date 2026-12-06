#define APP_USES_COMMAND_KEYWORDS
#include "app_common.h"
#include "app_platform_i2c.h"
#include "rtc_mcp7940n.h"

static const char* weekdays[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };

static unsigned char leap(unsigned int year) { return (unsigned char)((year & 3U) == 0); }

static unsigned char days_in_month(unsigned int year, unsigned char month) {
    static const unsigned char days[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    return (unsigned char)(month == 2 && leap(year) ? 29 : days[month - 1]);
}

static unsigned char parse_number(const char** text, unsigned int* value,
                                  unsigned char min, unsigned char max) {
    unsigned char digits = 0;
    unsigned int result = 0;
    while (**text >= '0' && **text <= '9' && digits < max) {
        /* Five decimal digits can overflow the target's 16-bit unsigned int. */
        if (result > 6553U || (result == 6553U && **text > '5')) return 0;
        result = (unsigned int)(result * 10 + (unsigned int)(**text - '0'));
        (*text)++;
        digits++;
    }
    if (digits < min || (**text >= '0' && **text <= '9')) return 0;
    *value = result;
    return 1;
}

static unsigned char parse_date(const char* text, unsigned int* year,
                                unsigned char* month, unsigned char* day) {
    unsigned int m, d, y;
    unsigned char year_digits;
    char separator;
    const char* year_start;
    if (!parse_number(&text, &m, 1, 2)) return 0;
    separator = *text++;
    if (separator != '-' && separator != '/') return 0;
    if (!parse_number(&text, &d, 1, 2) || *text++ != separator) return 0;
    year_start = text;
    if (!parse_number(&text, &y, 2, 4) || *text != '\0') return 0;
    year_digits = (unsigned char)(text - year_start);
    if (year_digits == 2) y += 2000;
    else if (year_digits != 4) return 0;
    if (y < 2000 || y > 2099 || m < 1 || m > 12 || d < 1 ||
        d > days_in_month(y, (unsigned char)m)) return 0;
    *year = y; *month = (unsigned char)m; *day = (unsigned char)d;
    return 1;
}

static unsigned char parse_time(const char* text, unsigned char* hour,
                                unsigned char* minute, unsigned char* second) {
    unsigned int h, m, s = 0;
    if (!parse_number(&text, &h, 1, 2) || *text++ != ':' ||
        !parse_number(&text, &m, 1, 2)) return 0;
    if (*text == ':') {
        text++;
        if (!parse_number(&text, &s, 1, 2)) return 0;
    }
    if (*text != '\0' || h > 23 || m > 59 || s > 59) return 0;
    *hour = (unsigned char)h; *minute = (unsigned char)m; *second = (unsigned char)s;
    return 1;
}

static void print_two(unsigned char value) {
    app_putc((char)('0' + value / 10));
    app_putc((char)('0' + value % 10));
}

static void print_date(const rtc_datetime_t* value) {
    app_puts(weekdays[value->weekday - 1]); app_putc(' ');
    print_two(value->month); app_putc('-'); print_two(value->day); app_putc('-');
    app_put_dec16(value->year);
}

static void print_time(const rtc_datetime_t* value) {
    print_two(value->hour); app_putc(':'); print_two(value->minute); app_putc(':');
    print_two(value->second);
}

static void print_error(rtc_status_t status) {
    if (status == RTC_ERR_NOT_FOUND) app_puts("DATE: RTC not found\n");
    else if (status == RTC_ERR_IO) app_puts("DATE: I2C bus error\n");
    else if (status == RTC_ERR_NOT_SET) app_puts("DATE: RTC is not set\n");
    else if (status == RTC_ERR_OSCILLATOR) app_puts("DATE: oscillator not running\n");
    else app_puts("DATE: invalid RTC date/time\n");
}

static unsigned char is_help(const char* arg) {
    return (unsigned char)(app_strcmp(arg, "-h") == 0 ||
                           app_strcmp(arg, "--help") == 0 ||
                           app_strcmp(arg, "/?") == 0);
}

static void usage(void) {
    app_puts("Usage: date [/t|mm-dd-[yy]yy]\n");
    app_puts("       date /time [hh:mm[:ss]]\n");
    app_puts("       date /sqw [1|4096|8192|32768|off]\n");
    app_puts("       date /status\n");
}

static rtc_status_t set_date(i2c_bus_t* bus, const char* text) {
    unsigned int year;
    unsigned char month, day;
    if (!parse_date(text, &year, &month, &day)) return RTC_ERR_INVALID;
    return rtc_mcp7940n_set_date(bus, year, month, day);
}

static rtc_status_t set_time(i2c_bus_t* bus, const char* text) {
    unsigned char hour, minute, second;
    if (!parse_time(text, &hour, &minute, &second)) return RTC_ERR_INVALID;
    return rtc_mcp7940n_set_time(bus, hour, minute, second);
}

static unsigned char parse_sqw(const char* text, unsigned int* frequency) {
    const char* cursor = text;
    if (app_strcmp(text, "off") == 0) { *frequency = 0; return 1; }
    if (!parse_number(&cursor, frequency, 1, 5) || *cursor != '\0') return 0;
    return (unsigned char)(*frequency == 1 || *frequency == 4096 ||
                           *frequency == 8192 || *frequency == 32768U);
}

static void print_flag(const char* name, unsigned char set) {
    app_puts(name); app_putc('='); app_putc(set ? '1' : '0');
}

void transient_main(void) {
    char buffer[APP_INPUT_BUFFER];
    char* argv[APP_MAX_ARGS];
    int argc = app_get_args(buffer, argv, APP_MAX_ARGS);
    i2c_bus_t bus;
    rtc_datetime_t current;
    rtc_status_t status;

    if (argc == 2 && is_help(argv[1])) { usage(); app_exit_success(); return; }
    if (argc > 3 || (argc == 3 && app_strcmp(argv[1], "/sqw") != 0 &&
                                      app_strcmp(argv[1], "/time") != 0)) {
        usage(); app_exit(1); return;
    }
    app_platform_i2c_init(&bus);
    status = rtc_mcp7940n_probe(&bus);
    if (status != RTC_OK) { print_error(status); app_exit(1); return; }

    if (argc >= 2 && app_strcmp(argv[1], "/sqw") == 0) {
        unsigned int frequency = 32768U;
        if (argc == 3 && !parse_sqw(argv[2], &frequency)) { usage(); app_exit(1); return; }
        status = rtc_mcp7940n_set_square_wave(&bus, frequency);
        if (status != RTC_OK) { print_error(status); app_exit(1); return; }
        if (frequency == 0) app_puts("MFP square wave off\n");
        else { app_puts("MFP square wave "); app_put_dec16(frequency); app_puts(" Hz\n"); }
        app_exit_success(); return;
    }

    if (argc == 2 && app_strcmp(argv[1], "/status") == 0) {
        rtc_mcp7940n_status_t raw;
        status = rtc_mcp7940n_read_status(&bus, &raw);
        if (status != RTC_OK) { print_error(status); app_exit(1); return; }
        app_puts("RTCSEC $"); app_put_hex8(raw.seconds); app_putc(' ');
        print_flag("ST", (unsigned char)((raw.seconds & 0x80) != 0)); app_putc('\n');
        app_puts("RTCWKDAY $"); app_put_hex8(raw.weekday); app_putc(' ');
        print_flag("OSCRUN", (unsigned char)((raw.weekday & 0x20) != 0)); app_putc(' ');
        print_flag("PWRFAIL", (unsigned char)((raw.weekday & 0x10) != 0)); app_putc(' ');
        print_flag("VBATEN", (unsigned char)((raw.weekday & 0x08) != 0)); app_putc('\n');
        app_puts("CONTROL $"); app_put_hex8(raw.control); app_putc(' ');
        print_flag("SQWEN", (unsigned char)((raw.control & 0x40) != 0));
        app_puts(" SQWFS="); app_putc((char)('0' + (raw.control & 3))); app_putc('\n');
        app_exit_success(); return;
    }

    if (argc >= 2 && app_strcmp(argv[1], "/time") == 0) {
        if (argc == 3) {
            status = set_time(&bus, argv[2]);
            if (status != RTC_OK) {
                if (status == RTC_ERR_INVALID) app_puts("Invalid time\n"); else print_error(status);
                app_exit(1); return;
            }
            app_exit_success(); return;
        }
        status = rtc_mcp7940n_read(&bus, &current);
        if (status != RTC_OK) { print_error(status); app_exit(1); return; }
        app_puts("Current time is "); print_time(&current); app_putc('\n');
        while (1) {
            app_puts("Enter new time (hh:mm[:ss]): ");
            app_getline(buffer, APP_INPUT_BUFFER);
            if (buffer[0] == '\0') { app_exit_success(); return; }
            status = set_time(&bus, buffer);
            if (status == RTC_OK) { app_exit_success(); return; }
            if (status != RTC_ERR_INVALID) { print_error(status); app_exit(1); return; }
            app_puts("Invalid time\n");
        }
    }

    if (argc == 2 && app_strcmp(argv[1], "/t") != 0) {
        status = set_date(&bus, argv[1]);
        if (status != RTC_OK) {
            if (status == RTC_ERR_INVALID) app_puts("Invalid date\n"); else print_error(status);
            app_exit(1); return;
        }
        app_exit_success(); return;
    }

    status = rtc_mcp7940n_read(&bus, &current);
    if (status == RTC_OK) {
        if (argc == 1) {
            app_puts("Current date is "); print_date(&current); app_putc('\n');
            app_puts("Current time is "); print_time(&current);
        } else {
            print_date(&current); app_putc(' '); print_time(&current);
        }
        app_putc('\n');
    } else if (argc == 2) {
        print_error(status); app_exit(1); return;
    } else if (status == RTC_ERR_NOT_SET || status == RTC_ERR_INVALID) {
        app_puts("Current date is not set\n");
    } else {
        print_error(status); app_exit(1); return;
    }
    if (argc == 2) { app_exit_success(); return; }

    while (1) {
        app_puts("Enter new date (mm-dd-yyyy): ");
        app_getline(buffer, APP_INPUT_BUFFER);
        if (buffer[0] == '\0') { app_exit_success(); return; }
        status = set_date(&bus, buffer);
        if (status == RTC_OK) { app_exit_success(); return; }
        if (status != RTC_ERR_INVALID) { print_error(status); app_exit(1); return; }
        app_puts("Invalid date\n");
    }
}
