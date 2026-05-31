#include <stdio.h>

#include "storage.h"
#include "ui.h"
#include "url_service.h"

int main(void) {
    UrlService service;
    int loaded;

    serviceInit(&service);

    loaded = storageLoad(&service, DATA_FILE);
    if (loaded < 0) {
        printf("加载数据文件失败，系统将以空数据启动。\n");
    } else {
        printf("已加载 %d 条历史记录。\n", loaded);
    }

    uiRun(&service);

    if (storageSave(&service, DATA_FILE) == 0) {
        printf("数据已保存到 %s。\n", DATA_FILE);
    } else {
        printf("数据保存失败。\n");
    }

    serviceFree(&service);
    printf("系统已退出。\n");
    return 0;
}
