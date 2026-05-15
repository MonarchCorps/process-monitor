#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct
{
    int pid;
    long utime;
    long stime;
} ProcStat;

void read_process(int pid, double cpu);
void collect_pids(const char* path, int* pids, int* count);
long read_total_cpu(void);
long read_process_cpu(int pid);

int main(void)
{
    while (1)
    {
        printf("\033[2J\033[H"); // clear screen, cursor to top
        printf("\033[1;32m  xps — process monitor\033[0m\n");
        printf("─────────────────────────────────────────────────────\n");
        printf("%-8s %-20s %-8s %s\n", "PID", "NAME", "STATE", "MEM(KB)");
        printf("─────────────────────────────────────────────────────\n");
        fflush(stdout);

        int pids[1024];
        int count = 0;

        // collect all PIDs
        collect_pids("/proc", pids, &count);

        // snapshot 1
        long ticks1[1024];
        for (int i = 0; i < count; i++)
            ticks1[i] = read_process_cpu(pids[i]);
        long total1 = read_total_cpu();

        // sleep once
        sleep(1);

        // snapshot 2 + print
        const long total2 = read_total_cpu();
        for (int i = 0; i < count; i++)
        {
            const long ticks2 = read_process_cpu(pids[i]);
            const long delta = ticks2 - ticks1[i];
            const long total_delta = total2 - total1;
            const double cpu = (total_delta > 0) ? (delta * 100.0 / total_delta) : 0.0;
            read_process(pids[i], cpu); // pass cpu% in
        }

        sleep(2);
    }
}

void read_process(const int pid, double cpu)
{
    char path[256];
    snprintf(path, sizeof(path), "/proc/%d/status", pid);

    FILE* f = fopen(path, "r");
    if (f == NULL) return;

    char line[256];
    char name[64] = "";
    char state[16] = "";
    long vmrss = 0;

    while (fgets(line, sizeof(line), f))
    {
        if (strncmp(line, "Name:", 5) == 0)
        {
            sscanf(line, "Name:\t%s", name);
        }
        else if (strncmp(line, "State:", 6) == 0)
        {
            sscanf(line, "State:\t%s", state);
        }
        else if (strncmp(line, "VmRSS:", 6) == 0)
        {
            sscanf(line, "VmRSS:\t%ld", &vmrss);
        }
    }

    fclose(f);
    printf("%6d %-20s %s %ld KB  %.1f%%\n", pid, name, state, vmrss, cpu);
}

void collect_pids(const char* path, int* pids, int* count)
{
    DIR* dir = opendir(path);

    if (dir == NULL)
    {
        perror(path);
        return;
    }

    struct dirent* entry;
    char full_path[1024];

    while ((entry = readdir(dir)) != NULL)
    {
        if (strcmp(entry->d_name, "..") == 0 || strcmp(entry->d_name, ".") == 0)
            continue;

        snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);

        struct stat sb;
        stat(full_path, &sb);

        char* endptr;

        const long value = strtol(entry->d_name, &endptr, 10);

        if (endptr != entry->d_name && *endptr == '\0')
        {
            pids[(*count)++] = (int)value;
        }
    }
}

long read_total_cpu(void)
{
    FILE* f = fopen("/proc/stat", "r");
    if (f == NULL) return 0;

    long total = 0;
    long val;

    // skip the "cpu" word
    fscanf(f, "%*s");

    // read 10 numbers one at a time
    for (int i = 0; i < 10; i++)
    {
        fscanf(f, "%ld", &val);
        total += val;
    }

    fclose(f);
    return total;
}

long read_process_cpu(const int pid)
{
    char path[256];
    snprintf(path, sizeof(path), "/proc/%d/stat", pid);

    FILE* f = fopen(path, "r");
    if (f == NULL) return 0;

    char line[512];
    fgets(line, sizeof(line), f);

    unsigned long utime, stime;
    sscanf(line, "%*d %*s %*c %*d %*d %*d %*d %*d %*lu %*lu %*lu %*lu %lu %lu",
           &utime, &stime);

    fclose(f);
    return (long)(utime + stime);
}
