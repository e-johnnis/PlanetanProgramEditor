#include<ppe.hpp>
#include<cstdio>
#include<cstdlib>

#ifndef RESOURCE_DIR
#define RESOURCE_DIR "/usr/share"
#endif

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

    int parseDateTime(const char* str, double* dateTime) {
        int yr = 0, mon = 0, day = 0, hr = 0, min = 0, sec = 0, tzh = 0, tzm = 0;
        char tzs = '+';
        if(std::sscanf(
            str, "%d-%d-%d %d:%d:%d%*[ ]%c%2d%2d",
            &yr, &mon, &day, &hr, &min, &sec, &tzs, &tzh, &tzm
        ) < 9) return 0;
        if(mon < 3) { yr--; mon += 12; }
        double mjd = (long)(365.25 * yr) + yr/400 - yr/100 + (int)(30.59 * (mon - 2)) + day - 678912 + (hr + (min + sec / 60.0) / 60.0) / 24.0;
        *dateTime = mjd - TIME_EPOCH + ((tzs == '-') ? -1 : 1) * (tzh + tzm / 60) / 24.0;
        return 1;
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