#ifndef STORAGE_H
#define STORAGE_H

#include "url_service.h"

#define DATA_FILE "urls.db"

int storageLoad(UrlService *service, const char *fileName);
int storageSave(const UrlService *service, const char *fileName);

#endif
