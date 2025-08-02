#include "systemhelper.h"
#include <QtGlobal>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

#ifdef Q_OS_LINUX
#include <sys/sysinfo.h>
#endif

#ifdef Q_OS_MAC
#include <mach/mach.h>
#endif

SystemHelper::SystemHelper() {

}

int64_t SystemHelper::getOperationMemorySize() {
#ifdef Q_OS_WIN
    MEMORYSTATUSEX memInfo;
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);
    return memInfo.ullTotalPhys;
#endif

#ifdef Q_OS_LINUX
    struct sysinfo memInfo;
    sysinfo(&memInfo);
    return static_cast<int64_t>(memInfo.totalram) * memInfo.mem_unit;
#endif

#ifdef Q_OS_MAC
    mach_msg_type_number_t count = HOST_BASIC_INFO_COUNT;
    host_basic_info_data_t info;
    if (host_info(mach_host_self(), HOST_BASIC_INFO, (host_info_t)&info, &count) == KERN_SUCCESS) {
        return static_cast<int64_t>(info.max_mem);
    }
#endif

    return 0; // В случае, если платформа не поддерживается
}
