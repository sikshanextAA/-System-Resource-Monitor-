#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <ctype.h>

// --- Data Structures to hold system info ---
typedef struct {
    long total_mem;
    long available_mem;
    long used_mem;
} MemoryInfo;

typedef struct {
    long long prev_idle;
    long long prev_total;
} CpuStats;

// --- Function Prototypes ---
void get_memory_info(MemoryInfo *mem);
float get_cpu_usage(CpuStats *stats);
void get_uptime(int *days, int *hours, int *mins, int *secs);
int get_process_count();
long parse_mem_line(char *line);

int main() {
    MemoryInfo mem;
    CpuStats cpu_stats = {0, 0}; // Initialize to zero

    while (1) {
        // Clear the screen
        system("clear");

        // Get and display data
        get_memory_info(&mem);
        float cpu_usage = get_cpu_usage(&cpu_stats);
        int days, hours, mins, secs;
        get_uptime(&days, &hours, &mins, &secs);
        int proc_count = get_process_count();

        printf("--- Linux System Resource Monitor ---\n\n");

        printf("CPU Usage : [%.2f%%]\n", cpu_usage);
        
        printf("Memory    : [%ld MB / %ld MB] Used\n", mem.used_mem / 1024, mem.total_mem / 1024);

        printf("Uptime    : [%d days, %02d:%02d:%02d]\n", days, hours, mins, secs);

        printf("Processes : [%d] running\n", proc_count);
        
        printf("\n-------------------------------------\n");
        printf("Press Ctrl+C to exit.\n");

        sleep(1); // Refresh every second
    }

    return 0;
}

// Parses a line from /proc/meminfo like "MemTotal: 12345 kB"
long parse_mem_line(char* line) {
    long value;
    char* token = strtok(line, ":");
    token = strtok(NULL, " ");
    if (token) {
        return atol(token);
    }
    return 0;
}

void get_memory_info(MemoryInfo *mem) {
    FILE* fp = fopen("/proc/meminfo", "r");
    if (!fp) return;

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "MemTotal:", 9) == 0) {
            mem->total_mem = parse_mem_line(line);
        } else if (strncmp(line, "MemAvailable:", 13) == 0) {
            mem->available_mem = parse_mem_line(line);
        }
    }
    mem->used_mem = mem->total_mem - mem->available_mem;
    fclose(fp);
}

float get_cpu_usage(CpuStats *stats) {
    FILE* fp = fopen("/proc/stat", "r");
    if (!fp) return 0.0f;

    long long user, nice, system, idle, iowait, irq, softirq, steal;
    fscanf(fp, "cpu %lld %lld %lld %lld %lld %lld %lld %lld",
           &user, &nice, &system, &idle, &iowait, &irq, &softirq, &steal);
    fclose(fp);

    long long current_idle = idle + iowait;
    long long current_total = user + nice + system + idle + iowait + irq + softirq + steal;

    float usage = 0.0f;
    if (stats->prev_total > 0) { // Can only calculate on the second pass
        long long total_diff = current_total - stats->prev_total;
        long long idle_diff = current_idle - stats->prev_idle;
        if (total_diff > 0) { // Avoid division by zero
            usage = 100.0f * (1.0f - (float)idle_diff / (float)total_diff);
        }
    }

    stats->prev_idle = current_idle;
    stats->prev_total = current_total;

    return usage;
}

void get_uptime(int *days, int *hours, int *mins, int *secs) {
    FILE* fp = fopen("/proc/uptime", "r");
    if (!fp) return;

    double uptime_secs;
    fscanf(fp, "%lf", &uptime_secs);
    fclose(fp);
    
    long uptime_total = (long)uptime_secs;
    *days = uptime_total / 86400;
    uptime_total %= 86400;
    *hours = uptime_total / 3600;
    uptime_total %= 3600;
    *mins = uptime_total / 60;
    *secs = uptime_total % 60;
}

int get_process_count() {
    DIR *dir = opendir("/proc");
    if (!dir) return 0;

    struct dirent *entry;
    int count = 0;
    while ((entry = readdir(dir)) != NULL) {
        // Check if the directory name is a number
        char *p = entry->d_name;
        int is_numeric = 1;
        while (*p) {
            if (!isdigit(*p)) {
                is_numeric = 0;
                break;
            }
            p++;
        }
        if (is_numeric) {
            count++;
        }
    }
    closedir(dir);
    return count;
}