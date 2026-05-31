#include "url_service.h"

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char BASE62_CHARS[] = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";

static unsigned long hashString(const char *str) {
    unsigned long hash = 5381;
    int ch;

    while ((ch = (unsigned char)*str++) != '\0') {
        hash = ((hash << 5) + hash) + (unsigned long)ch;
    }

    return hash % HASH_SIZE;
}

static void copyString(char *dest, size_t destSize, const char *src) {
    if (destSize == 0) {
        return;
    }
    strncpy(dest, src, destSize - 1);
    dest[destSize - 1] = '\0';
}

static int startsWith(const char *str, const char *prefix) {
    return strncmp(str, prefix, strlen(prefix)) == 0;
}

static int shortCodeCharValue(char ch) {
    const char *found = strchr(BASE62_CHARS, ch);
    if (found == NULL) {
        return -1;
    }
    return (int)(found - BASE62_CHARS);
}

static void idToBase62(unsigned long id, char *buffer, size_t bufferSize) {
    char temp[SHORT_CODE_LEN];
    size_t index = 0;
    size_t outIndex = 0;

    if (bufferSize == 0) {
        return;
    }

    if (id == 0) {
        copyString(buffer, bufferSize, "0");
        return;
    }

    while (id > 0 && index < sizeof(temp) - 1) {
        temp[index++] = BASE62_CHARS[id % 62];
        id /= 62;
    }

    while (index > 0 && outIndex + 1 < bufferSize) {
        buffer[outIndex++] = temp[--index];
    }
    buffer[outIndex] = '\0';
}

static void insertNode(UrlService *service, UrlNode *node) {
    unsigned long shortIndex = hashString(node->shortCode);
    unsigned long longIndex = hashString(node->longUrl);

    node->nextByShort = service->shortTable[shortIndex];
    service->shortTable[shortIndex] = node;

    node->nextByLong = service->longTable[longIndex];
    service->longTable[longIndex] = node;

    service->count++;
}

void serviceInit(UrlService *service) {
    int i;

    for (i = 0; i < HASH_SIZE; i++) {
        service->shortTable[i] = NULL;
        service->longTable[i] = NULL;
    }
    service->count = 0;
    service->nextId = 1;
}

void serviceFree(UrlService *service) {
    int i;

    for (i = 0; i < HASH_SIZE; i++) {
        UrlNode *current = service->shortTable[i];
        while (current != NULL) {
            UrlNode *next = current->nextByShort;
            free(current);
            current = next;
        }
        service->shortTable[i] = NULL;
        service->longTable[i] = NULL;
    }

    service->count = 0;
    service->nextId = 1;
}

int serviceValidateLongUrl(const char *longUrl, char *message, size_t messageSize) {
    size_t len;
    size_t i;

    if (longUrl == NULL || longUrl[0] == '\0') {
        snprintf(message, messageSize, "长 URL 不能为空。");
        return 0;
    }

    len = strlen(longUrl);
    if (len >= LONG_URL_LEN) {
        snprintf(message, messageSize, "长 URL 过长，最多允许 %d 个字符。", LONG_URL_LEN - 1);
        return 0;
    }

    for (i = 0; i < len; i++) {
        if (isspace((unsigned char)longUrl[i])) {
            snprintf(message, messageSize, "长 URL 不能包含空白字符。");
            return 0;
        }
    }

    if (!startsWith(longUrl, "http://") && !startsWith(longUrl, "https://")) {
        snprintf(message, messageSize, "长 URL 建议以 http:// 或 https:// 开头。");
        return 0;
    }

    snprintf(message, messageSize, "OK");
    return 1;
}

int serviceValidateShortCode(const char *shortCode, char *message, size_t messageSize) {
    size_t len;
    size_t i;

    if (shortCode == NULL || shortCode[0] == '\0') {
        snprintf(message, messageSize, "短码不能为空。");
        return 0;
    }

    len = strlen(shortCode);
    if (len >= SHORT_CODE_LEN) {
        snprintf(message, messageSize, "短码过长，最多允许 %d 个字符。", SHORT_CODE_LEN - 1);
        return 0;
    }

    for (i = 0; i < len; i++) {
        if (shortCodeCharValue(shortCode[i]) < 0) {
            snprintf(message, messageSize, "短码只能包含数字、大写字母和小写字母。");
            return 0;
        }
    }

    snprintf(message, messageSize, "OK");
    return 1;
}

UrlNode *serviceFindByShort(const UrlService *service, const char *shortCode) {
    unsigned long index = hashString(shortCode);
    UrlNode *current = service->shortTable[index];

    while (current != NULL) {
        if (strcmp(current->shortCode, shortCode) == 0) {
            return current;
        }
        current = current->nextByShort;
    }

    return NULL;
}

UrlNode *serviceFindByLong(const UrlService *service, const char *longUrl) {
    unsigned long index = hashString(longUrl);
    UrlNode *current = service->longTable[index];

    while (current != NULL) {
        if (strcmp(current->longUrl, longUrl) == 0) {
            return current;
        }
        current = current->nextByLong;
    }

    return NULL;
}

UrlNode *serviceCreateShortUrl(UrlService *service, const char *longUrl, int *alreadyExists) {
    UrlNode *existing;
    UrlNode *node;
    char shortCode[SHORT_CODE_LEN];

    if (alreadyExists != NULL) {
        *alreadyExists = 0;
    }

    existing = serviceFindByLong(service, longUrl);
    if (existing != NULL) {
        if (alreadyExists != NULL) {
            *alreadyExists = 1;
        }
        return existing;
    }

    do {
        idToBase62(service->nextId, shortCode, sizeof(shortCode));
        service->nextId++;
    } while (serviceFindByShort(service, shortCode) != NULL && service->nextId != 0);

    if (service->nextId == 0) {
        return NULL;
    }

    node = (UrlNode *)malloc(sizeof(UrlNode));
    if (node == NULL) {
        return NULL;
    }

    copyString(node->shortCode, sizeof(node->shortCode), shortCode);
    copyString(node->longUrl, sizeof(node->longUrl), longUrl);
    node->accessCount = 0;
    node->nextByShort = NULL;
    node->nextByLong = NULL;

    insertNode(service, node);
    return node;
}

int serviceInsertLoaded(UrlService *service, const char *shortCode, const char *longUrl, int accessCount) {
    UrlNode *node;
    unsigned long id;
    int ok;
    char message[128];

    if (!serviceValidateShortCode(shortCode, message, sizeof(message))) {
        return 0;
    }
    if (!serviceValidateLongUrl(longUrl, message, sizeof(message))) {
        return 0;
    }
    if (serviceFindByShort(service, shortCode) != NULL) {
        return 0;
    }
    if (serviceFindByLong(service, longUrl) != NULL) {
        return 0;
    }

    node = (UrlNode *)malloc(sizeof(UrlNode));
    if (node == NULL) {
        return 0;
    }

    copyString(node->shortCode, sizeof(node->shortCode), shortCode);
    copyString(node->longUrl, sizeof(node->longUrl), longUrl);
    node->accessCount = accessCount < 0 ? 0 : accessCount;
    node->nextByShort = NULL;
    node->nextByLong = NULL;

    insertNode(service, node);

    id = serviceBase62ToId(shortCode, &ok);
    if (ok && id >= service->nextId && id < ULONG_MAX) {
        service->nextId = id + 1;
    }

    return 1;
}

int serviceDeleteByShort(UrlService *service, const char *shortCode) {
    unsigned long shortIndex = hashString(shortCode);
    UrlNode *current = service->shortTable[shortIndex];
    UrlNode *previous = NULL;
    UrlNode *target = NULL;
    unsigned long longIndex;
    UrlNode *longCurrent;
    UrlNode *longPrevious;

    while (current != NULL) {
        if (strcmp(current->shortCode, shortCode) == 0) {
            target = current;
            if (previous == NULL) {
                service->shortTable[shortIndex] = current->nextByShort;
            } else {
                previous->nextByShort = current->nextByShort;
            }
            break;
        }
        previous = current;
        current = current->nextByShort;
    }

    if (target == NULL) {
        return 0;
    }

    longIndex = hashString(target->longUrl);
    longCurrent = service->longTable[longIndex];
    longPrevious = NULL;

    while (longCurrent != NULL) {
        if (longCurrent == target) {
            if (longPrevious == NULL) {
                service->longTable[longIndex] = longCurrent->nextByLong;
            } else {
                longPrevious->nextByLong = longCurrent->nextByLong;
            }
            break;
        }
        longPrevious = longCurrent;
        longCurrent = longCurrent->nextByLong;
    }

    free(target);
    service->count--;
    return 1;
}

void serviceRecordAccess(UrlNode *node) {
    if (node != NULL && node->accessCount < INT_MAX) {
        node->accessCount++;
    }
}

void serviceGetStats(const UrlService *service, UrlStats *stats) {
    int i;

    memset(stats, 0, sizeof(*stats));
    stats->totalCount = service->count;

    for (i = 0; i < HASH_SIZE; i++) {
        UrlNode *current = service->shortTable[i];
        int len = 0;

        while (current != NULL) {
            len++;
            stats->totalAccessCount += current->accessCount;
            current = current->nextByShort;
        }

        if (len > 0) {
            stats->usedShortBuckets++;
            if (len > 1) {
                stats->shortCollisions += len - 1;
            }
            if (len > stats->maxShortChain) {
                stats->maxShortChain = len;
            }
        }
    }

    for (i = 0; i < HASH_SIZE; i++) {
        UrlNode *current = service->longTable[i];
        int len = 0;

        while (current != NULL) {
            len++;
            current = current->nextByLong;
        }

        if (len > 0) {
            stats->usedLongBuckets++;
            if (len > 1) {
                stats->longCollisions += len - 1;
            }
            if (len > stats->maxLongChain) {
                stats->maxLongChain = len;
            }
        }
    }
}

void serviceGenerateShortUrl(const char *shortCode, char *buffer, size_t bufferSize) {
    snprintf(buffer, bufferSize, "%s%s", SHORT_URL_PREFIX, shortCode);
}

unsigned long serviceBase62ToId(const char *shortCode, int *ok) {
    unsigned long value = 0;
    size_t i;

    if (ok != NULL) {
        *ok = 0;
    }

    if (shortCode == NULL || shortCode[0] == '\0') {
        return 0;
    }

    for (i = 0; shortCode[i] != '\0'; i++) {
        int digit = shortCodeCharValue(shortCode[i]);
        if (digit < 0) {
            return 0;
        }
        if (value > (ULONG_MAX - (unsigned long)digit) / 62) {
            return 0;
        }
        value = value * 62 + (unsigned long)digit;
    }

    if (ok != NULL) {
        *ok = 1;
    }
    return value;
}
