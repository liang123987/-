#include "ui.h"

#include "storage.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUT_BUFFER_LEN 1200

static void removeLineBreak(char *str) {
    str[strcspn(str, "\r\n")] = '\0';
}

static int readLine(const char *prompt, char *buffer, size_t bufferSize) {
    size_t len;

    printf("%s", prompt);
    if (fgets(buffer, (int)bufferSize, stdin) == NULL) {
        return 0;
    }

    len = strlen(buffer);
    if (len > 0 && buffer[len - 1] != '\n') {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }

    removeLineBreak(buffer);
    return 1;
}

static int readMenuChoice(void) {
    char input[64];
    char *end;
    long value;

    if (!readLine("请选择操作：", input, sizeof(input))) {
        return -1;
    }

    errno = 0;
    value = strtol(input, &end, 10);
    if (errno != 0 || end == input || *end != '\0') {
        return -1;
    }

    if (value < 0 || value > 6) {
        return -1;
    }

    return (int)value;
}

static void printMenu(void) {
    printf("\n");
    printf("========= 短地址转换服务 =========\n");
    printf("1. 生成短地址\n");
    printf("2. 查询原始地址\n");
    printf("3. 删除短地址\n");
    printf("4. 显示所有映射\n");
    printf("5. 保存数据\n");
    printf("6. 查看统计信息\n");
    printf("0. 退出系统\n");
    printf("==================================\n");
}

static void normalizeShortCodeInput(char *input) {
    size_t prefixLen = strlen(SHORT_URL_PREFIX);

    if (strncmp(input, SHORT_URL_PREFIX, prefixLen) == 0) {
        memmove(input, input + prefixLen, strlen(input + prefixLen) + 1);
    }
}

static void handleCreate(UrlService *service) {
    char longUrl[INPUT_BUFFER_LEN];
    char message[128];
    char shortUrl[64];
    UrlNode *node;
    int alreadyExists = 0;

    if (!readLine("请输入长 URL：", longUrl, sizeof(longUrl))) {
        printf("读取输入失败。\n");
        return;
    }

    if (!serviceValidateLongUrl(longUrl, message, sizeof(message))) {
        printf("%s\n", message);
        return;
    }

    node = serviceCreateShortUrl(service, longUrl, &alreadyExists);
    if (node == NULL) {
        printf("生成失败，内存不足或短码空间已耗尽。\n");
        return;
    }

    serviceGenerateShortUrl(node->shortCode, shortUrl, sizeof(shortUrl));
    if (alreadyExists) {
        printf("该长 URL 已存在，返回已有短地址。\n");
    } else {
        printf("生成成功！\n");
    }
    printf("短码：%s\n", node->shortCode);
    printf("短地址：%s\n", shortUrl);
}

static void handleQuery(UrlService *service) {
    char shortCode[INPUT_BUFFER_LEN];
    char message[128];
    UrlNode *node;

    if (!readLine("请输入短码或短地址：", shortCode, sizeof(shortCode))) {
        printf("读取输入失败。\n");
        return;
    }

    normalizeShortCodeInput(shortCode);
    if (!serviceValidateShortCode(shortCode, message, sizeof(message))) {
        printf("%s\n", message);
        return;
    }

    node = serviceFindByShort(service, shortCode);
    if (node == NULL) {
        printf("短码不存在。\n");
        return;
    }

    serviceRecordAccess(node);
    printf("原始 URL：%s\n", node->longUrl);
    printf("访问次数：%d\n", node->accessCount);
}

static void handleDelete(UrlService *service) {
    char shortCode[INPUT_BUFFER_LEN];
    char message[128];

    if (!readLine("请输入要删除的短码或短地址：", shortCode, sizeof(shortCode))) {
        printf("读取输入失败。\n");
        return;
    }

    normalizeShortCodeInput(shortCode);
    if (!serviceValidateShortCode(shortCode, message, sizeof(message))) {
        printf("%s\n", message);
        return;
    }

    if (serviceDeleteByShort(service, shortCode)) {
        printf("删除成功。\n");
    } else {
        printf("短码不存在，删除失败。\n");
    }
}

static void handleList(const UrlService *service) {
    int i;
    int index = 1;

    if (service->count == 0) {
        printf("暂无短地址映射。\n");
        return;
    }

    printf("%-6s %-15s %-10s %-28s %s\n", "序号", "短码", "访问次数", "短地址", "长 URL");
    for (i = 0; i < HASH_SIZE; i++) {
        UrlNode *current = service->shortTable[i];
        while (current != NULL) {
            char shortUrl[64];
            serviceGenerateShortUrl(current->shortCode, shortUrl, sizeof(shortUrl));
            printf("%-6d %-15s %-10d %-28s %s\n",
                   index,
                   current->shortCode,
                   current->accessCount,
                   shortUrl,
                   current->longUrl);
            index++;
            current = current->nextByShort;
        }
    }
}

static void handleSave(const UrlService *service) {
    if (storageSave(service, DATA_FILE) == 0) {
        printf("保存成功：%s\n", DATA_FILE);
    } else {
        printf("保存失败。\n");
    }
}

static void handleStats(const UrlService *service) {
    UrlStats stats;

    serviceGetStats(service, &stats);
    printf("当前映射总数：%d\n", stats.totalCount);
    printf("哈希表大小：%d\n", HASH_SIZE);
    printf("短码表已使用桶：%d\n", stats.usedShortBuckets);
    printf("长 URL 表已使用桶：%d\n", stats.usedLongBuckets);
    printf("短码表冲突数量：%d\n", stats.shortCollisions);
    printf("长 URL 表冲突数量：%d\n", stats.longCollisions);
    printf("短码表最大链长：%d\n", stats.maxShortChain);
    printf("长 URL 表最大链长：%d\n", stats.maxLongChain);
    printf("总访问次数：%ld\n", stats.totalAccessCount);
}

void uiRun(UrlService *service) {
    int running = 1;

    while (running) {
        int choice;

        printMenu();
        choice = readMenuChoice();

        switch (choice) {
            case 1:
                handleCreate(service);
                break;
            case 2:
                handleQuery(service);
                break;
            case 3:
                handleDelete(service);
                break;
            case 4:
                handleList(service);
                break;
            case 5:
                handleSave(service);
                break;
            case 6:
                handleStats(service);
                break;
            case 0:
                running = 0;
                break;
            default:
                printf("输入无效，请输入 0 到 6 之间的数字。\n");
                break;
        }
    }
}
