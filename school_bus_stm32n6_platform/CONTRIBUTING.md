# 开发约定

提交前运行：

```bash
make test
make freertos-check
make board-check
make linux-check
```

代码改动应遵守以下约定：

- 业务模块不得直接包含 STM32 HAL 头文件。
- `SafetyTask` 是唯一安全状态决策者，`ActuatorTask` 是唯一执行器写入者。
- 新增 CAN 字段时同步修改 `docs/can_protocol.md`、Linux 解码器和测试。
- 新增传感器时定义超时、数据质量和断线行为。
- 板级代码未实现时返回失败，不使用固定正常值绕过检查。
- 第三方代码保留原始许可证，并记录来源和版本。
