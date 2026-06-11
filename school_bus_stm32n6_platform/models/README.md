# AI 模型与权重

版本库不提交来源不明或未确认许可的二进制权重。

推荐从 ST 官方项目开始：

- `STM32N6-GettingStarted-ObjectDetection`：包含 STM32N6570-DK 摄像头、NPU、部署和示例模型。
- `stm32ai-modelzoo` / `stm32ai-modelzoo-services`：用于选择、训练、量化、评估和部署模型。

建议第一阶段先使用官方示例模型验证完整链路，再训练只包含 `person` 类的量化目标检测模型。
部署产物放入 `models/generated/`，该目录默认不提交 Git。

接入约定：

1. ST 后处理输出转换为 `ai_detection_t[]`。
2. `person_class_id` 必须以实际模型标签文件为准，不能假设始终为 0。
3. 置信度、最小框面积和 AI 超时阈值必须通过实车/台架数据标定。
4. AI 结果只能作为安全状态机输入，不能直接驱动蜂鸣器或车辆执行器。
