#include "storage.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_BUFFER_LEN 1400

static void removeLineBreak(char *str) {
    str[strcspn(str, "\r\n")] = '\0';
}

static int parseAccessCount(const char *text, int *value) {
    char *end;
    long parsed;

    errno = 0;
    parsed = strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' || parsed < 0 || parsed > 2147483647L) {
        return 0;
    }

    *value = (int)parsed;
    return 1;
}

int storageLoad(UrlService *service, const char *fileName) {
    FILE *fp;
    char line[LINE_BUFFER_LEN];
    int loaded = 0;
    int lineNumber = 0;

    fp = fopen(fileName, "r");
    if (fp == NULL) {
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        char *shortCode;
        char *accessText;
        char *longUrl;
        int accessCount;

        lineNumber++;
        removeLineBreak(line);

        if (line[0] == '\0') {
            continue;
        }

        shortCode = strtok(line, "|");
        accessText = strtok(NULL, "|");
        longUrl = strtok(NULL, "");

        if (shortCode == NULL || accessText == NULL || longUrl == NULL) {
            printf("第 %d 行数据格式错误，已跳过。\n", lineNumber);
            continue;
        }

        if (!parseAccessCount(accessText, &accessCount)) {
            printf("第 %d 行访问次数格式错误，已跳过。\n", lineNumber);
            continue;
        }

        if (!serviceInsertLoaded(service, shortCode, longUrl, accessCount)) {
            printf("第 %d 行数据无效或重复，已跳过。\n", lineNumber);
            continue;
        }

        loaded++;
    }

    if (ferror(fp)) {
        fclose(fp);
        return -1;
    }

    fclose(fp);
    return loaded;
}

int storageSave(const UrlService *service, const char *fileName) {
    FILE *fp;
    int i;

    fp = fopen(fileName, "w");
    if (fp == NULL) {
        return -1;
    }

    for (i = 0; i < HASH_SIZE; i++) {
        UrlNode *current = service->shortTable[i];
        while (current != NULL) {
            if (fprintf(fp, "%s|%d|%s\n", current->shortCode, current->accessCount, current->longUrl) < 0) {
                fclose(fp);
                return -1;
            }
            current = current->nextByShort;
        }
    }

    if (fclose(fp) != 0) {
        return -1;
    }

    return 0;
}
