#ifndef URL_SERVICE_H
#define URL_SERVICE_H

#include <stddef.h>

#define HASH_SIZE 1009
#define SHORT_CODE_LEN 16
#define LONG_URL_LEN 1024
#define SHORT_URL_PREFIX "http://short/"

typedef struct UrlNode {
    char shortCode[SHORT_CODE_LEN];
    char longUrl[LONG_URL_LEN];
    int accessCount;
    struct UrlNode *nextByShort;
    struct UrlNode *nextByLong;
} UrlNode;

typedef struct {
    UrlNode *shortTable[HASH_SIZE];
    UrlNode *longTable[HASH_SIZE];
    int count;
    unsigned long nextId;
} UrlService;

typedef struct {
    int totalCount;
    int usedShortBuckets;
    int usedLongBuckets;
    int shortCollisions;
    int longCollisions;
    int maxShortChain;
    int maxLongChain;
    long totalAccessCount;
} UrlStats;

void serviceInit(UrlService *service);
void serviceFree(UrlService *service);

int serviceValidateLongUrl(const char *longUrl, char *message, size_t messageSize);
int serviceValidateShortCode(const char *shortCode, char *message, size_t messageSize);

UrlNode *serviceFindByShort(const UrlService *service, const char *shortCode);
UrlNode *serviceFindByLong(const UrlService *service, const char *longUrl);

UrlNode *serviceCreateShortUrl(UrlService *service, const char *longUrl, int *alreadyExists);
int serviceInsertLoaded(UrlService *service, const char *shortCode, const char *longUrl, int accessCount);
int serviceDeleteByShort(UrlService *service, const char *shortCode);

void serviceRecordAccess(UrlNode *node);
void serviceGetStats(const UrlService *service, UrlStats *stats);

void serviceGenerateShortUrl(const char *shortCode, char *buffer, size_t bufferSize);
unsigned long serviceBase62ToId(const char *shortCode, int *ok);

#endif
