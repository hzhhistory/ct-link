# CT-Link 移植与集成指南

这份文档只回答一个问题：**把 CT-Link 移植到你的项目里，应该怎么做**。  
内容按“可执行步骤”组织，适合嵌入式、Linux 应用、网关程序接入。

---

## 1. 先判断你要移植哪一层

CT-Link 有两层：

- 协议层（必须）：`con_pack/*`
  - 负责打包、解包、CRC、心跳
- 消息层（可选）：`CT_Message/*` + `one-message/*`
  - 负责进程内 topic 发布/订阅封装

如果你只想“收发协议帧”，只移植 `con_pack` 即可。  
如果你还想用本地消息总线，再加 `CT_Message + one-message`。

---

## 2. 最小移植清单

### 2.1 只移植协议层（推荐起步）

至少拷贝：

- `con_pack/ctl_proto.h`
- `con_pack/ctl_packet.h`
- `con_pack/ctl_packet.c`
- `con_pack/ctl_parser.h`
- `con_pack/ctl_parser.c`
- `con_pack/ctl_lock.h`
- `con_pack/ctl_lock.c`

### 2.2 需要本地话题时再加

额外拷贝：

- `CT_Message/ctl_msg.h`
- `CT_Message/ctl_msg_types.h`
- `CT_Message/ctl_msg.c`
- `one-message/src/*`
- `om_config.h`

---

## 示例入口

如果你想直接跑串口/网口收发示例，请查看：

- `example/README.md`

其中包含：

- `example_serial` 串口收发示例用法
- `example_udp` 网口 UDP 收发示例用法
- 双端联调步骤与常见问题排查

---

## 3. 平台适配点（移植关键）

## 3.1 通信驱动你自己实现

CT-Link 不绑定 UDP/串口驱动。你只要提供“收发字节流”的函数：

- 发送：把完整帧写到链路（UART/TCP/UDP/CAN）
- 接收：把链路收到的数据喂给解包函数

## 3.2 锁机制（多线程可选）

多线程或多路输入时，建议注册锁：

```c
static void my_lock(void *ctx)   { /* mutex lock */ }
static void my_unlock(void *ctx) { /* mutex unlock */ }

CT_UNPACK_PORT_T port = {
    .lock_ctx = &my_mutex,
    .lock = my_lock,
    .unlock = my_unlock
};
ct_unpack_port_set(&port);
```

单线程可不设置。

## 3.3 `one-message` 依赖说明（仅消息层）

`one-message` 默认配置常见于 Linux/RTOS 环境。  
若在 Windows MSVC 直接构建，可能遇到 `pthread.h` 缺失，需要：

- 换 Linux/WSL 构建，或
- 给 `one-message` 补齐线程抽象/兼容层

---

## 4. CMake 集成方式

## 4.1 作为子目录（推荐）

在你的工程 `CMakeLists.txt`：

```cmake
add_subdirectory(path/to/ct-link/con_pack)
target_link_libraries(your_app PRIVATE con_pack)
```

如需消息层：

```cmake
add_subdirectory(path/to/ct-link/CT_Message)
add_subdirectory(path/to/ct-link/one-message/src om.out)
target_link_libraries(your_app PRIVATE con_pack ct_message OneMessage)
```

## 4.2 线程安全解包开关

```cmake
-DCTL_ENABLE_THREADSAFE_UNPACK=ON
```

- `ON`：心跳处理走线程安全解包
- `OFF`：走旧解包函数（仅单路场景建议）

---

## 5. 移植步骤（按顺序）

## Step 1：先跑通打包

```c
pack_head head = {.CMD = CMDLF, .send = 0x02, .recever = 0x01};
uint8_t payload[] = {0x10, 0x20};
uint8_t frame[64];
uint16_t n = packet_data(frame, sizeof(frame), &head, payload, sizeof(payload));
```

检查点：

- `n == 11 + sizeof(payload)`
- `frame[0] == 0xAF`

## Step 2：再跑通解包

```c
CT_UNPACK_CTX_T ctx;
ct_unpack_ctx_init(&ctx);

uint8_t out[64];
pack_head out_head = {0};
uint16_t out_len = Unpack_data_threadsafe(&ctx, out, sizeof(out), frame, n, &out_head);
```

检查点：

- `out_len == sizeof(payload)`
- `out_head.CMD/send/recever` 与发送一致

## Step 3：接入真实链路

发送路径：

1. 业务数据 -> `packet_data`
2. 把 `frame[0..n-1]` 发到驱动

接收路径：

1. 驱动收到字节流
2. `Unpack_data_threadsafe` 解包
3. 有效帧后再进入业务处理

## Step 4（可选）：接入消息层

发布者：

```c
CT_PUB_HEAD_T h = {.topic_name = "topic_a", .topic_len = 128};
CT_MESSAGE_TYPE_T *pub = ct_message_init_ex(&h, CT_MESSAGE_ROLE_PUBLISH);
ct_message_pub(pub, data, len);
```

订阅者：

```c
CT_PUB_HEAD_T h = {.topic_name = "topic_a", .topic_len = 128};
CT_MESSAGE_TYPE_T *sub = ct_message_init_ex(&h, CT_MESSAGE_ROLE_SUBSCRIBE);
ct_getmessage(sub, buff);
```

---

## 6. 你必须遵守的使用规则

- 每条输入通道使用独立 `CT_UNPACK_CTX_T`
- 优先使用 `Unpack_data_threadsafe`
- `packet_data` 的输出缓冲必须 >= `11 + payload_len`
- 消息层推荐 `ct_message_init_ex`，旧 `ct_message_init` 仅兼容保留
- 发送和接收两端必须使用同一协议定义（帧头/CRC/命令字）

---

## 7. 验收清单（移植完成标准）

满足以下 6 项即可认为移植完成：

- 可以稳定打包并发送协议帧
- 接收端能正确通过头校验和 CRC 校验
- 连续 10k 帧无异常丢帧/错帧（按你项目标准调整）
- 多线程下无解包串扰（多上下文验证）
- 心跳 `CT_handle` 或 `CT_handle_param` 正常闭环
- 资源释放正确（对象 deinit 后无崩溃/泄漏）

---

## 8. 常见移植问题

### Q1：解包总返回 0

优先检查：

- 输入是否完整帧
- 帧头是否 `0xAF`
- 头校验是否是 `version + len + cmd`
- CRC 是否只覆盖 payload

### Q2：多路接收会互相干扰

原因通常是复用了同一个 `CT_UNPACK_CTX_T`。  
每一路都要独立上下文。

### Q3：`ct_getmessage` 报错

对象必须用 `CT_MESSAGE_ROLE_SUBSCRIBE` 初始化，发布者对象不能调用 `ct_getmessage`。

---

## 9. 附：协议字段速查

| 偏移 | 含义 |
|---|---|
| 0 | `SOF_head` (`0xAF`) |
| 1 | `SOF_Vers` |
| 2 | `payload_len` |
| 3 | `CMD` |
| 4 | 头校验 |
| 5 | `send` |
| 6 | `recever` |
| 7.. | payload |
| 末尾4字节 | CRC32(payload) |

---

## 10. License

MIT，见 `LICENSE`。

---

## 指令生成工具

你可以像 DroneCAN 那样通过文本清单自动生成协议头，避免手改 `ctl_proto.h`。

- 配置文件：`tools/ctl_commands.ctcmd`（轻量格式，避免与普通 txt 混用）
- 生成脚本：`tools/gen_ctl_commands.py`
- 默认生成目标：`tools/out/ctl_proto.h`（完整头文件，可直接复制替换）
- 可选生成目标：`con_pack/ctl_cmd_ids.inc`（枚举片段）

执行：

```bash
# 生成完整的 ctl_proto.h 文本（默认）
python tools/gen_ctl_commands.py

# 生成旧版枚举片段
python tools/gen_ctl_commands.py --format inc --output con_pack/ctl_cmd_ids.inc
```

脚本默认要求输入文件后缀为 `.ctcmd`。  
如果你确实要使用其他后缀，可加：

```bash
python tools/gen_ctl_commands.py --input your_file.txt --force-ext
```

新增指令流程：

1. 在 `tools/ctl_commands.ctcmd` 里增加一行（`<NAME> <VALUE> [DESCRIPTION...]`）
2. 运行生成脚本（默认会生成 `tools/out/ctl_proto.h`）
3. 复制生成结果覆盖 `con_pack/ctl_proto.h`（或直接改 output 到目标文件）
4. 重新编译工程

约束：

- `name` 必须以 `CMD` 开头
- `value` 必须在 `0..255`
- 名称和值都不允许重复

---

## API 兼容性说明

本版本中，心跳接口 `CT_handle` 的回调签名已升级为带长度参数：

- `SendMessage(const uint8_t *MessageData, uint16_t MessageLen)`
- `ReceMessage(uint8_t *GetMessage, uint16_t MaxLen)`

如果你从旧版本迁移，请同步更新适配层的发送/接收回调函数签名与实现。