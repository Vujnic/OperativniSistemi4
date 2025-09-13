#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct scanned_file {
    char file_name[256];
    time_t mod_time;
} scanned_file;

#define MAX_SCANNED_FILES 1024

scanned_file scanned_files[MAX_SCANNED_FILES];
int scanned_files_count = 0;
pthread_mutex_t scanned_files_mutex = PTHREAD_MUTEX_INITIALIZER;

void *scanner_work(void *args) {
    char *dir_name = (char *)args;
    DIR *dir;
    struct dirent *entry;
    struct stat file_stat;
    char file_path[1024];

    while (1) {
        if ((dir = opendir(dir_name)) == NULL) {
            printf("Greska pri otvaranju direktroijuma - %s\n", dir_name);
            return NULL;
        }

        while ((entry = readdir(dir)) != NULL) {
            if (entry->d_type != DT_REG) {
                continue;
            }

            snprintf(file_path, sizeof(file_path), "%s/%s", dir_name, entry->d_name);

            if (stat(file_path, &file_stat) == -1) {
                printf("Greska pri statovanju fajla\n");
                continue;
            }

            pthread_mutex_lock(&scanned_files_mutex);
            int found = 0;
            for (int i = 0; i < scanned_files_count; i++) {
                if (strcmp(scanned_files[i].file_name, file_path) == 0) {
                    found = 1;
                    if (scanned_files[i].mod_time != file_stat.st_mtime) {
                        scanned_files[i].mod_time = file_stat.st_mtime;
                        printf("Fajl je modifikovan: %s\n", file_path);
                    }
                    break;
                }
            }

            if (!found && scanned_files_count < MAX_SCANNED_FILES) {
                strcpy(scanned_files[scanned_files_count].file_name, file_path);
                scanned_files[scanned_files_count].mod_time = file_stat.st_mtime;
                scanned_files_count++;
                printf("Novi fajl je dodat: %s\n", file_path);
            }
            pthread_mutex_unlock(&scanned_files_mutex);
        }
        closedir(dir);
        sleep(5);
    }

    return NULL;
}

int main() {
    pthread_t scanner_threads[10];
    int scanner_thread_count = 0;
    char dir_name[256];

    while (1) {
        printf("Unesi direktorijum za skeniranje (unsei 'stop' za izlaz): ");
        fgets(dir_name, sizeof(dir_name), stdin);
        dir_name[strcspn(dir_name, "\n")] = '\0';

        if (strcmp(dir_name, "stop") == 0) {
            break;
        }

        pthread_create(&scanner_threads[scanner_thread_count++], NULL, scanner_work, (void *)strdup(dir_name));
    }

    for (int i = 0; i < scanner_thread_count; i++) {
        pthread_cancel(scanner_threads[i]);
        pthread_join(scanner_threads[i], NULL);
    }

    return 0;
}

