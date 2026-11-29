#include "rpc_clock.h"
#include <datetime/datetime.h>
#include <furi_hal_rtc.h>
extern bool h743_rtc_calendar_available(void);
extern bool h743_rtc_try_get_datetime(DateTime* dt);

bool h743_rpc_clock_read(PB_System_DateTime* result) {
    DateTime dt;
    if(!h743_rtc_try_get_datetime(&dt)) return false;
    *result=(PB_System_DateTime){dt.hour,dt.minute,dt.second,dt.day,dt.month,dt.year,dt.weekday};
    return true;
}

bool h743_rpc_clock_write(const PB_System_DateTime* value) {
    DateTime dt={value->hour,value->minute,value->second,value->day,value->month,value->year,value->weekday};
    if(!h743_rtc_calendar_available() || !datetime_validate_datetime(&dt) ||
       dt.day>datetime_get_days_per_month(datetime_is_leap_year(dt.year),dt.month)) return false;
    furi_hal_rtc_set_datetime(&dt);
    return true;
}
