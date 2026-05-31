# 短地址转换服务

这是一个使用纯 C 语言实现的命令行短地址转换服务，适合作为数据结构课程设计项目。

## 功能

- 长 URL 生成短码。
- 相同长 URL 返回已有短码，避免重复存储。
- 通过短码或短地址查询原始 URL。
- 删除短地址映射。
- 显示全部映射。
- 查看哈希表统计信息。
- 启动时从 `urls.db` 加载数据。
- 退出时自动保存数据到 `urls.db`。

## 数据结构

项目使用两个哈希表：

- `shortTable`：以短码为键，快速查询长 URL。
- `longTable`：以长 URL 为键，判断 URL 是否已经存在。

哈希冲突使用链地址法解决。两个哈希表共用同一个 `UrlNode` 节点，节点中分别维护 `nextByShort` 和 `nextByLong` 指针。

短码生成使用自增 ID + Base62 编码，字符集为：

```text
0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ
```

## 文件结构

```text
.
├── main.c
├── url_service.c
├── url_service.h
├── storage.c
├── storage.h
├── ui.c
├── ui.h
├── Makefile
├── README.md
└── 需求说明.md
```

## 编译

```sh
make
```

编译成功后会生成可执行文件：

```text
short_url
```

## 运行

```sh
./short_url
```

程序启动后会显示菜单：

```text
========= 短地址转换服务 =========
1. 生成短地址
2. 查询原始地址
3. 删除短地址
4. 显示所有映射
5. 保存数据
6. 查看统计信息
0. 退出系统
==================================
请选择操作：
```

## 数据文件

程序使用 `urls.db` 保存数据，每行一条记录：

```text
短码|访问次数|长URL
```

示例：

```text
1|3|https://example.com/course/data-structure
```

## 清理

```sh
make clean
```

该命令会删除编译生成的目标文件和可执行文件。
