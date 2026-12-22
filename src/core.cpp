#include<ppe.hpp>
#include<cstdio>
#include<cstdlib>

namespace ppe {

    void getResourcePath(char* dir, const char* fileName) {
        #ifdef DEBUG
            std::sprintf(dir, "./resources/%s", fileName);
        #else
            std::sprintf(dir, "%s/%s", RESOURCE_DIR, fileName);
        #endif
    }

    const char* errorString(int err) {
        switch(err) {
            case SUCCESS:
                return "success";
            case ERROR_OPEN_FILE:
                return "failed to open file";
            case ERROR_INVALID_FORMAT:
                return "invalid format";
            case ERROR_UNKNOWN_EVENT:
                return "unknown event";
            case ERROR_INVALID_VALUE:
                return "invalid value";
            case ERROR_UNKNOWN_ENUM:
                return "unknown enum key";
        }
        return "unknown error";
    }

    int parseTime(const char* str, double* time) {
        int hour = 0, min = 0;
        double sec = 0;
        if(std::sscanf(str, "%d:%d:%lf", &hour, &min, &sec) < 3) return 0;
        else {
            *time = hour * 3600 + min * 60 + sec;
            return 1;
        }
    }

    int parseDateTime(const char* str, double* dateTime, float* timezone) {
        int yr = 0, mon = 0, day = 0, hr = 0, min = 0, sec = 0, tzh = 0, tzm = 0;
        char tzs = '+';
        if(std::sscanf(
            str, "%d-%d-%d %d:%d:%d%*[ ]%c%2d%2d",
            &yr, &mon, &day, &hr, &min, &sec, &tzs, &tzh, &tzm
        ) < 9) return 0;
        if(mon < 3) { yr--; mon += 12; }
        double mjd = (long)(365.25 * yr) + yr/400 - yr/100 + (int)(30.59 * (mon - 2)) + day - 678912 + (hr + (min + sec / 60.0) / 60.0) / 24.0;
        double tz = ((tzs == '-') ? -1 : 1) * (tzh + tzm / 60);
        *dateTime = mjd - TIME_EPOCH - tz / 24.0;
        if(timezone) *timezone = (float)tz;
        return 1;
    }

    void dateTimeToString(double dateTime, double timezone, char* str) {
        double mjd = dateTime + TIME_EPOCH;
        double dn;
        double dhr = 24.0 * std::modf(mjd, &dn) + timezone;
        while(dhr >= 24.0) {
            dn += 1.0;
            dhr -= 24.0;
        }
        while(dhr < 0.0) {
            dn -= 1.0;
            dhr += 24.0;
        }
        int n = (int)dn + 678881;
        int a = 4 * n + 3 + 4 * (int)((1 + (n + 1) * 4 / 146097.0) * 0.75);
        int b = (int)((a % 1461) * 0.25) * 5 + 2;
        int y = a / 1461;
        int m = b / 153 + 3;
        int d = (int)((b % 153) * 0.2) + 1;
        if(m > 12) {
            y++;
            m -= 12;
        }

        int hr = (int)dhr;
        double dmin = (dhr - hr) * 60.0;
        int min = (int)dmin;
        int sec = (int)((dmin - min) * 60.0);

        char ctz = timezone < 0 ? '-' : '+';
        double atz = std::abs(timezone);
        int mtz = ((int)(atz * 100) % 100) * 60 / 100;

        std::sprintf(
            str, "%04d-%02d-%02d %02d:%02d:%02d %c%02d%02d",
            y, m, d, hr, min, sec, ctz, (int)atz, mtz
        );
    }

    int parseChangeType(const char* str, int* changeType) {
        if(!std::strcmp(str, "linear")) *changeType = CHANGE_LINEAR;
        else if(!std::strcmp(str, "smoother")) *changeType = CHANGE_SMOOTHER;
        else if(!std::strcmp(str, "double")) *changeType = CHANGE_DOUBLE;
        else if(!std::strcmp(str, "quad")) *changeType = CHANGE_QUAD;
        else if(!std::strcmp(str, "oct")) *changeType = CHANGE_OCT;
        else return 0;
        return 1;
    }

    double getLevel(double x, int changeType) {
        if(x < 0) return 0;
        else if(x > 1) return 1;
        else switch(changeType) {
            case CHANGE_SMOOTHER: return 6.0 * std::pow(x, 5) - 15.0 * std::pow(x, 4) + 10.0 * std::pow(x, 3);
            case CHANGE_DOUBLE: return x*x;
            case CHANGE_QUAD: return std::pow(x, 4);
            case CHANGE_OCT: return std::pow(x, 8);
            default: return x;
        }
    }

}