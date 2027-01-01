/* gromfetch: a small system info tool, inspired by neofetch.
 * Builds on Linux (reads /proc, /etc/os-release, lspci), on macOS (sysctl
 * and IOKit) and on Windows (registry, Win32 and DXGI), with the same output
 * on all three. */

#define GROMFETCH_VERSION "1.2.1"

#if !defined(_WIN32) && !defined(__APPLE__) && !defined(_DEFAULT_SOURCE)
#  define _DEFAULT_SOURCE   /* popen and friends, even when built with a strict -std=c11 */
#endif

#ifdef _WIN32
#  ifndef _WIN32_WINNT
#    define _WIN32_WINNT 0x0A00
#  endif
#  define WIN32_LEAN_AND_MEAN
#  define COBJMACROS
#  include <windows.h>
#  include <dxgi.h>
#else
#  include <sys/utsname.h>
#  include <unistd.h>
#endif
#ifdef __APPLE__
#  include <sys/sysctl.h>
#  include <sys/time.h>
#  include <time.h>
#  include <CoreFoundation/CoreFoundation.h>
#  include <IOKit/IOKitLib.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

void print_separator() {
    printf("------------------------------------------------\n");
}

/* Trim leading/trailing whitespace (incl. the newline fgets keeps) in place. */
static char *trim(char *s) {
    char *end;
    while (isspace((unsigned char)*s)) s++;
    if (*s == '\0') return s;
    end = s + strlen(s) - 1;
    while (end > s && isspace((unsigned char)*end)) *end-- = '\0';
    return s;
}

static void print_uptime_seconds(long long total) {
    long long days = total / 86400;
    int hours = (int)((total % 86400) / 3600);
    int minutes = (int)((total % 3600) / 60);

    if (days > 0)
        printf("Uptime: %lld day%s %d hours %d minutes\n", days, days == 1 ? "" : "s", hours, minutes);
    else
        printf("Uptime: %d hours %d minutes\n", hours, minutes);
}

static void print_cores(int core_count, int thread_count) {
    if (core_count > 0)
        printf("Cores: %d (%d threads)\n", core_count, thread_count);
    else
        printf("Cores: %d threads\n", thread_count);
}

#ifdef _WIN32
/* ============================== Windows ============================== */

static int reg_string(const char *subkey, const char *value, char *out, DWORD size) {
    return RegGetValueA(HKEY_LOCAL_MACHINE, subkey, value, RRF_RT_REG_SZ, NULL, out, &size) == ERROR_SUCCESS;
}

static const char *arch_name(void) {
    SYSTEM_INFO si;
    GetNativeSystemInfo(&si);
    switch (si.wProcessorArchitecture) {
        case PROCESSOR_ARCHITECTURE_AMD64: return "x86_64";
        case PROCESSOR_ARCHITECTURE_ARM64: return "arm64";
        case PROCESSOR_ARCHITECTURE_INTEL: return "x86";
        default: return "unknown";
    }
}

void print_os_info() {
    const char *cv = "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";
    char product[256] = "Windows", display[64] = "";
    RTL_OSVERSIONINFOW ver;
    typedef LONG (WINAPI *RtlGetVersionFn)(PRTL_OSVERSIONINFOW);
    RtlGetVersionFn rtl_get_version;

    reg_string(cv, "ProductName", product, sizeof(product));
    reg_string(cv, "DisplayVersion", display, sizeof(display));

    /* GetVersionEx lies to programs without a manifest; ntdll's RtlGetVersion doesn't */
    memset(&ver, 0, sizeof(ver));
    ver.dwOSVersionInfoSize = sizeof(ver);
    rtl_get_version = (RtlGetVersionFn)(void (*)(void))GetProcAddress(GetModuleHandleA("ntdll.dll"), "RtlGetVersion");
    if (rtl_get_version) rtl_get_version(&ver);

    /* Windows 11 still reports "Windows 10" in ProductName; build 22000+ is Windows 11 */
    if (ver.dwBuildNumber >= 22000 && strncmp(product, "Windows 10", 10) == 0)
        product[9] = '1';

    if (display[0])
        printf("OS: %s %s %s\n", product, display, arch_name());
    else
        printf("OS: %s %s\n", product, arch_name());
    if (ver.dwMajorVersion)
        printf("Kernel: NT %lu.%lu.%lu\n", ver.dwMajorVersion, ver.dwMinorVersion, ver.dwBuildNumber);
}

void print_uptime() {
    print_uptime_seconds((long long)(GetTickCount64() / 1000ULL));
}

void print_cpu_info() {
    char model[256] = "";
    DWORD len = 0;
    int cores = 0;
    int threads = (int)GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);

    reg_string("HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString", model, sizeof(model));

    /* one RelationProcessorCore record per physical core */
    GetLogicalProcessorInformationEx(RelationProcessorCore, NULL, &len);
    if (len > 0) {
        char *buf = (char *)malloc(len);
        if (buf && GetLogicalProcessorInformationEx(RelationProcessorCore,
                       (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)buf, &len)) {
            DWORD off = 0;
            while (off < len) {
                PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX info = (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)(buf + off);
                if (info->Relationship == RelationProcessorCore) cores++;
                off += info->Size;
            }
        }
        free(buf);
    }

    printf("CPU: %s\n", model[0] ? trim(model) : "Unknown");
    print_cores(cores, threads);
}

void print_memory_info() {
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms))
        printf("Memory: %llu MB\n", (unsigned long long)(ms.ullTotalPhys / (1024ULL * 1024ULL)));
    else
        printf("Memory: Unknown\n");
}

void print_gpu_info() {
    /* DXGI lists every adapter, including a laptop's NVIDIA card that has no screen attached */
    /* Windows' own software renderer ("Microsoft Basic Render Driver", vendor 0x1414) is only
       shown when there is no real GPU, e.g. in a VM */
    IDXGIFactory1 *factory = NULL;
    IDXGIAdapter1 *adapter = NULL;
    UINT i;
    int found = 0;
    char fallback[256] = "";

    if (SUCCEEDED(CreateDXGIFactory1(&IID_IDXGIFactory1, (void **)&factory))) {
        for (i = 0; IDXGIFactory1_EnumAdapters1(factory, i, &adapter) != DXGI_ERROR_NOT_FOUND; i++) {
            DXGI_ADAPTER_DESC1 desc;
            char name[256];
            if (SUCCEEDED(IDXGIAdapter1_GetDesc1(adapter, &desc))
                && WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, name, sizeof(name), NULL, NULL) > 0) {
                if ((desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) || desc.VendorId == 0x1414) {
                    if (!fallback[0]) snprintf(fallback, sizeof(fallback), "%s", trim(name));
                } else {
                    printf("GPU: %s\n", trim(name));
                    found++;
                }
            }
            IDXGIAdapter1_Release(adapter);
        }
        IDXGIFactory1_Release(factory);
    }
    if (!found) printf("GPU: %s\n", fallback[0] ? fallback : "Unknown");
}

#elif defined(__APPLE__)
/* =============================== macOS =============================== */

static int sysctl_string(const char *name, char *out, size_t size) {
    if (sysctlbyname(name, out, &size, NULL, 0) != 0) return 0;
    return out[0] != '\0';
}

static long long sysctl_number(const char *name) {
    /* some of these are 32-bit and some 64-bit, and the kernel says which */
    union { int i; long long l; } v;
    size_t size = sizeof(v);
    v.l = 0;
    if (sysctlbyname(name, &v, &size, NULL, 0) != 0) return 0;
    return size == sizeof(int) ? v.i : v.l;
}

void print_os_info() {
    char version[64] = "";
    struct utsname uname_data;
    int known = uname(&uname_data) != -1;
    const char *machine = known ? uname_data.machine : "";

    sysctl_string("kern.osproductversion", version, sizeof(version));
    /* an Intel build running under Rosetta is told "x86_64"; the Mac itself is arm64 */
    if (sysctl_number("sysctl.proc_translated") == 1) machine = "arm64";

    printf("OS: macOS%s%s %s\n", version[0] ? " " : "", version, machine);
    if (known) printf("Kernel: Darwin %s\n", uname_data.release);
}

void print_uptime() {
    struct timeval boot;
    size_t size = sizeof(boot);
    if (sysctlbyname("kern.boottime", &boot, &size, NULL, 0) == 0 && boot.tv_sec > 0)
        print_uptime_seconds((long long)(time(NULL) - boot.tv_sec));
    else
        printf("Uptime: Unknown\n");
}

void print_cpu_info() {
    char model[256] = "";
    sysctl_string("machdep.cpu.brand_string", model, sizeof(model));
    printf("CPU: %s\n", model[0] ? trim(model) : "Unknown");
    print_cores((int)sysctl_number("hw.physicalcpu"), (int)sysctl_number("hw.logicalcpu"));
}

void print_memory_info() {
    printf("Memory: %lld MB\n", sysctl_number("hw.memsize") / (1024 * 1024));
}

/* A property that's text, whether it's kept as a string or as plain bytes. */
static void registry_string(io_registry_entry_t at, CFStringRef key, char *out, size_t size) {
    CFTypeRef v = IORegistryEntryCreateCFProperty(at, key, kCFAllocatorDefault, 0);
    if (!v) return;
    if (CFGetTypeID(v) == CFStringGetTypeID()) {
        CFStringGetCString((CFStringRef)v, out, (CFIndex)size, kCFStringEncodingUTF8);
    } else if (CFGetTypeID(v) == CFDataGetTypeID()) {
        CFIndex n = CFDataGetLength((CFDataRef)v);
        if (n > (CFIndex)size - 1) n = (CFIndex)size - 1;
        CFDataGetBytes((CFDataRef)v, CFRangeMake(0, n), (UInt8 *)out);
        out[n] = '\0';
    }
    CFRelease(v);
}

void print_gpu_info() {
    /* Every GPU has an IOAccelerator. Apple's own carry their name there. A graphics card's is on the
       PCI device above it, so look that far up and no further: the next "model" is the whole Mac's. */
    io_iterator_t all = 0;
    io_service_t gpu;
    int found = 0;
    if (IOServiceGetMatchingServices(0, IOServiceMatching("IOAccelerator"), &all) == KERN_SUCCESS) {
        while ((gpu = IOIteratorNext(all))) {
            char name[256] = "";
            io_registry_entry_t at = gpu;
            registry_string(at, CFSTR("model"), name, sizeof(name));
            IOObjectRetain(at);
            while (name[0] == '\0' && !IOObjectConformsTo(at, "IOPCIDevice")) {
                io_registry_entry_t up = 0;
                kern_return_t ok = IORegistryEntryGetParentEntry(at, kIOServicePlane, &up);
                IOObjectRelease(at);
                at = up;
                if (ok != KERN_SUCCESS) { at = 0; break; }
            }
            if (at) {
                if (name[0] == '\0') registry_string(at, CFSTR("model"), name, sizeof(name));
                IOObjectRelease(at);
            }
            if (name[0]) {
                printf("GPU: %s\n", trim(name));
                found++;
            }
            IOObjectRelease(gpu);
        }
        IOObjectRelease(all);
    }
    if (!found) printf("GPU: Unknown\n");
}

#else
/* =============================== Linux =============================== */

#ifndef CPUINFO   /* the tests point this at a file of their own */
#  define CPUINFO "/proc/cpuinfo"
#endif

/* Value after the first ':' of a "key : value" line from /proc/cpuinfo. */
static char *after_colon(char *line) {
    char *colon = strchr(line, ':');
    return colon ? trim(colon + 1) : NULL;
}

void print_os_info() {
    char line[256];
    char pretty[256] = "";
    FILE *os = fopen("/etc/os-release", "r");
    if (os != NULL) {
        while (fgets(line, sizeof(line), os)) {
            if (strncmp(line, "PRETTY_NAME=", 12) == 0) {
                char *v = trim(line + 12);
                size_t n = strlen(v);
                if (n >= 2 && (v[0] == '"' || v[0] == '\'') && v[n - 1] == v[0]) {
                    v[n - 1] = '\0';
                    v++;
                }
                snprintf(pretty, sizeof(pretty), "%s", v);
                break;
            }
        }
        fclose(os);
    }

    struct utsname uname_data;
    if (uname(&uname_data) != -1) {
        printf("OS: %s %s\n", pretty[0] ? pretty : uname_data.sysname, uname_data.machine);
        printf("Kernel: %s\n", uname_data.release);
    } else {
        printf("OS: %s\n", pretty[0] ? pretty : "Unknown");
    }
}

void print_uptime() {
    double uptime_seconds = 0;
    FILE *uptime_file = fopen("/proc/uptime", "r");
    if (uptime_file != NULL && fscanf(uptime_file, "%lf", &uptime_seconds) == 1)
        print_uptime_seconds((long long)uptime_seconds);
    else
        printf("Uptime: Unknown\n");
    if (uptime_file != NULL) fclose(uptime_file);
}

void print_cpu_info() {
    FILE *cpu_info = fopen(CPUINFO, "r");
    if (cpu_info == NULL) {
        printf("CPU: Unknown\n");
        return;
    }

    char line[256];
    char model[256] = "";
    int core_count = 0;
    int thread_count = 0;
    int chips[64];
    int chip_count = 0;
    /* /proc/cpuinfo repeats every field once per logical CPU, so only the
       first "model name" / "cpu cores" is kept and threads are counted.
       "cpu cores" is for one chip, and a server can have several. */
    while (fgets(line, sizeof(line), cpu_info)) {
        char *value;
        if (strncmp(line, "processor", 9) == 0) {
            thread_count++;
        } else if (model[0] == '\0' && strncmp(line, "model name", 10) == 0 && (value = after_colon(line))) {
            snprintf(model, sizeof(model), "%s", value);
        } else if (core_count == 0 && strncmp(line, "cpu cores", 9) == 0 && (value = after_colon(line))) {
            core_count = atoi(value);
        } else if (strncmp(line, "physical id", 11) == 0 && (value = after_colon(line))) {
            int id = atoi(value), i = 0;
            while (i < chip_count && chips[i] != id) i++;
            if (i == chip_count && chip_count < 64) chips[chip_count++] = id;
        }
    }
    fclose(cpu_info);
    if (chip_count > 1) core_count *= chip_count;

    /* ARM boards don't give the processor a name there, but most say which board they are */
    if (model[0] == '\0') {
        FILE *board = fopen("/proc/device-tree/model", "r");
        if (board != NULL) {
            size_t n = fread(model, 1, sizeof(model) - 1, board);
            model[n] = '\0';
            fclose(board);
        }
    }

    if (thread_count == 0) thread_count = (int)sysconf(_SC_NPROCESSORS_ONLN);

    printf("CPU: %s\n", model[0] ? trim(model) : "Unknown");
    print_cores(core_count, thread_count);
}

void print_memory_info() {
    long pages = sysconf(_SC_PHYS_PAGES);
    long page_size = sysconf(_SC_PAGE_SIZE);
    /* long long: on a 32-bit system a long is too small for more than 2 GB */
    long long total_memory = (long long)pages * page_size;
    printf("Memory: %lld MB\n", total_memory / (1024 * 1024));
}

void print_gpu_info() {
    /* 2>/dev/null: no "sh: lspci: not found" noise when pciutils is missing */
    /* only the kind of device counts: "Non-VGA unclassified device" isn't one, nor is a name or number with 3d in it */
    FILE *gpu_info = popen("lspci 2>/dev/null | grep -Ei '^[^ ]+ (vga compatible|3d|2d|display) controller'", "r");
    int found = 0;
    if (gpu_info != NULL) {
        char line[512];
        while (fgets(line, sizeof(line), gpu_info)) {
            /* "01:00.0 VGA compatible controller: NVIDIA ..." -> "NVIDIA ..." */
            char *name = strstr(line, ": ");
            printf("GPU: %s\n", trim(name ? name + 2 : line));
            found++;
        }
        pclose(gpu_info);
    }
    if (!found) printf("GPU: Unknown\n");
}
#endif

int main(int argc, char *argv[]) {
    if (argc > 1 && strcmp(argv[1], "--version") == 0) {
        printf("gromfetch %s\n", GROMFETCH_VERSION);
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "--shell") == 0) {
#ifdef _WIN32
        printf("--shell prints a Linux/macOS build script and isn't available on Windows.\n");
        return 1;
#else
        printf("#!/usr/bin/env sh\n\n");
        printf("set -e\n\n");
        printf("mkdir -p build/\n");
        printf("cd build/\n\n");
        printf("if [ -z \"${CMAKE_BUILD_TYPE}\" ]; then\n");
        printf("    CMAKE_BUILD_TYPE=Release\n");
        printf("fi\n");
        printf("cmake \"-DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}\" ..\n");
        printf("cmake --build .\n\n");
        printf("./gromfetch \"$@\"\n");
        return 0;
#endif
    }

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    print_separator();
    print_os_info();
    print_uptime();
    print_cpu_info();
    print_memory_info();
    print_gpu_info();
    print_separator();

    return 0;
}
