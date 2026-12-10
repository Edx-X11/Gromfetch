#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/utsname.h>
#include <unistd.h>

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
    if (uptime_file != NULL && fscanf(uptime_file, "%lf", &uptime_seconds) == 1) {
        long total = (long)uptime_seconds;
        long days = total / 86400;
        int hours = (int)((total % 86400) / 3600);
        int minutes = (int)((total % 3600) / 60);

        if (days > 0)
            printf("Uptime: %ld day%s %d hours %d minutes\n", days, days == 1 ? "" : "s", hours, minutes);
        else
            printf("Uptime: %d hours %d minutes\n", hours, minutes);
    } else {
        printf("Uptime: Unknown\n");
    }
    if (uptime_file != NULL) fclose(uptime_file);
}

void print_cpu_info() {
    FILE *cpu_info = fopen("/proc/cpuinfo", "r");
    if (cpu_info == NULL) {
        printf("CPU: Unknown\n");
        return;
    }

    char line[256];
    char model[256] = "";
    int core_count = 0;
    int thread_count = 0;
    /* /proc/cpuinfo repeats every field once per logical CPU, so only the
       first "model name" / "cpu cores" is kept and threads are counted. */
    while (fgets(line, sizeof(line), cpu_info)) {
        char *value;
        if (strncmp(line, "processor", 9) == 0) {
            thread_count++;
        } else if (model[0] == '\0' && strncmp(line, "model name", 10) == 0 && (value = after_colon(line))) {
            snprintf(model, sizeof(model), "%s", value);
        } else if (core_count == 0 && strncmp(line, "cpu cores", 9) == 0 && (value = after_colon(line))) {
            core_count = atoi(value);
        }
    }
    fclose(cpu_info);

    if (thread_count == 0) thread_count = (int)sysconf(_SC_NPROCESSORS_ONLN);

    printf("CPU: %s\n", model[0] ? model : "Unknown");
    if (core_count > 0)
        printf("Cores: %d (%d threads)\n", core_count, thread_count);
    else
        printf("Cores: %d threads\n", thread_count);
}

void print_memory_info() {
    long pages = sysconf(_SC_PHYS_PAGES);
    long page_size = sysconf(_SC_PAGE_SIZE);
    long total_memory = pages * page_size;
    printf("Memory: %ld MB\n", total_memory / (1024 * 1024));
}

void print_gpu_info() {
    /* 2>/dev/null: no "sh: lspci: not found" noise when pciutils is missing */
    FILE *gpu_info = popen("lspci 2>/dev/null | grep -Ei 'vga|3d|2d|display'", "r");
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

int main(int argc, char *argv[]) {
    if (argc > 1 && strcmp(argv[1], "--shell") == 0) {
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
    }

    print_separator();
    print_os_info();
    print_uptime();
    print_cpu_info();
    print_memory_info();
    print_gpu_info();
    print_separator();

    return 0;
}
