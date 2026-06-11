# STM32N6 校车乘员安全智能终端

面向 `STM32N6570-DK + 扩展载板 + Linux SocketCAN 上位机` 的校车乘员遗留检测终端。

安全决策、传感器处理和通信协议与 STM32 HAL 解耦，可以在主机上执行回归测试。板级实现通过
`board_port` 接入 CubeMX 工程；Linux 端通过 SocketCAN 接收状态帧并提供监控页面。

## 目录

```text
firmware/       FreeRTOS 任务、运行时接口和 STM32N6570-DK BSP
include/        平台无关接口、器件接口、AI 接口和业务数据结构
src/            可在主机测试的核心实现
models/         AI 模型来源、转换和部署说明
linux_monitor/  Linux SocketCAN 网页监控程序
tests/          主机单元测试
vendor/         外部驱动集成约定
```

## STM32N6570-DK 接入

1. 先运行 ST 官方 `STM32N6-GettingStarted-ObjectDetection`，确认摄像头、NPU 和外部 Flash。
2. 用 STM32CubeMX 建立 STM32N6570-DK FreeRTOS 工程，配置接线表中的外设。
3. 将 `src/`、`include/` 和 `firmware/freertos/` 加入 Cube 工程。
4. 在 `firmware/bsp/board_port_stm32n6570_dk.c` 中绑定 HAL 句柄和设备驱动。
5. 接入模型后执行故障注入：摄像头断开、AI 超时、CAN 断开和传感器失效。
