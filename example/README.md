# Example Usage

本目录包含两个独立示例：

- `serial_transport_example.c`：串口收发示例（`example_serial`）
- `udp_transport_example.c`：网口 UDP 收发示例（`example_udp`）

> 说明：示例程序在 `UNIX` 平台构建（Linux/WSL/嵌入式 Linux）。

---

## 1. 编译

在项目根目录执行：

```bash
cmake -S . -B build
cmake --build build -j
```

生成示例可执行文件：

- `build/example/example_serial`
- `build/example/example_udp`

---

## 2. UDP 联调

## 2.1 启动接收端

```bash
./build/example/example_udp rx 9000
```

## 2.2 启动发送端

```bash
./build/example/example_udp tx 127.0.0.1 9000
```

发送端会周期发送 CT-Link 帧，接收端会打印解析后的 `CMD/send/recever/payload_len`。

---

## 3. 串口联调

假设你有两端串口互连（例如 `/dev/ttyS1` <-> 另一端设备），波特率 `115200`。

## 3.1 一端启动接收

```bash
./build/example/example_serial rx /dev/ttyS1 115200
```

## 3.2 另一端启动发送

```bash
./build/example/example_serial tx /dev/ttyS1 115200
```

发送端会周期发送带序号 payload，接收端按帧读取并调用 `Unpack_data_threadsafe` 解析。

---

## 4. 参数说明

## `example_udp`

- 发送：`example_udp tx <dst_ip> <dst_port>`
- 接收：`example_udp rx <listen_port>`

## `example_serial`

- 发送：`example_serial tx <serial_dev> <baud>`
- 接收：`example_serial rx <serial_dev> <baud>`

支持波特率：`9600/19200/38400/57600/115200`。

---

## 5. 常见问题

## Q1：UDP 接收端没有输出

- 检查接收端端口和发送端目标端口是否一致
- 检查目标 IP 是否可达
- 本机联调请先用 `127.0.0.1`

## Q2：串口打开失败

- 检查设备路径是否正确（如 `/dev/ttyS1`、`/dev/ttyUSB0`）
- 检查权限（必要时 `sudo` 或加入串口用户组）

## Q3：收到 `invalid frame`

- 检查两端是否使用相同协议版本和数据格式
- 检查串口连线、电平、波特率配置是否一致

---

## 6. 关联接口

示例使用的核心接口：

- `packet_data()`
- `Unpack_data_threadsafe()`
- `ct_unpack_ctx_init()/ct_unpack_ctx_reset()`

