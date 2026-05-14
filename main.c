#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

void read_process(int pid);
void list_processes(const char* path);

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
        list_processes("/proc");
        sleep(2);
    }
    return 0;
}

void read_process(const int pid)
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
    printf("%6d %-20s %s %ld KB\n", pid, name, state, vmrss);
}

void list_processes(const char* path)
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
            read_process((int)value);
        }
    }
}
