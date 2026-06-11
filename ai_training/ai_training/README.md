# YOLO 人员检测与人数统计训练

这套脚本用于在电脑上训练一个单类别 `person` YOLO 检测模型，并输出：

```text
ai_training/outputs/person_detector_best.pt
```

模型通过检测框数量得到人数：

```text
person = count > 0
count = 检测框数量
confidence = 所有检测框中的最高置信度
```

## 1. 准备 Python 环境

建议不要使用 macOS 系统 Python，创建独立虚拟环境：

```bash
python3 -m venv .venv-yolo
source .venv-yolo/bin/activate
python -m pip install --upgrade pip
python -m pip install -r ai_training/requirements.txt
```

首次使用 `yolo11n.pt` 时，Ultralytics 会从网络下载预训练权重。

## 2. 准备并标注数据集

目录结构：

```text
ai_training/dataset/
├── images/
│   ├── train/
│   ├── val/
│   └── test/
└── labels/
    ├── train/
    ├── val/
    └── test/
```

每张图片需要对应同名 `.txt` 标签：

```text
images/train/bus_001.jpg
labels/train/bus_001.txt
```

YOLO 标签每行表示一个人：

```text
class_id center_x center_y width height
```

本项目只有 `person` 类，因此 `class_id` 必须为 `0`。坐标均为相对于图片宽高的
`0.0～1.0` 数值。例如：

```text
0 0.512 0.481 0.220 0.690
0 0.245 0.520 0.160 0.580
```

该图片中标注了两个人。没有人的图片也应该加入数据集，对应标签文件为空。

建议数据应覆盖真实校车环境：

- 白天、夜间、逆光和车内阴影；
- 成人、儿童、坐姿、躺姿、遮挡；
- 空车、玩偶、书包和座椅等负样本；
- 计划安装摄像头的真实视角。

## 3. 开始训练

在项目根目录运行：

```bash
source .venv-yolo/bin/activate
python ai_training/train_person_yolo.py \
  --data ai_training/person_dataset.yaml \
  --model yolo11n.pt \
  --epochs 100 \
  --imgsz 640 \
  --batch 16
```

脚本会自动选择：

- NVIDIA GPU：CUDA；
- Apple Silicon Mac：MPS；
- 其他环境：CPU。

训练结果：

```text
ai_training/runs/person_detector/weights/best.pt
ai_training/outputs/person_detector_best.pt
ai_training/outputs/person_detector_best.json
```

如果显存或内存不足，减小：

```bash
--batch 4 --imgsz 416
```

## 4. 测试图片、视频或摄像头

图片：

```bash
python ai_training/predict_person_count.py \
  --source path/to/test.jpg \
  --save
```

摄像头：

```bash
python ai_training/predict_person_count.py --source 0 --show
```

输出示例：

```text
frame=0 person=True count=2 confidence=91.4%
```

这三个结果可对应项目中的：

```c
data.person
data.count
data.confidence
```

## 5. `.pt` 与 STM32N6570-DK 的关系

`.pt` 是 PyTorch/Ultralytics 权重，适合先在电脑上训练和验证。STM32N6570-DK
不能直接运行该 `.pt` 文件。

上板流程大致为：

```text
训练得到 best.pt
-> 导出/转换为 ST 工具支持的模型格式
-> 使用代表性校准数据执行 INT8 量化
-> 检查 STM32N6 NPU 算子支持、Flash/PSRAM 占用和推理延迟
-> 集成到 ST 官方 STM32N6 Object Detection 示例
-> 在 board_ai_detect() 中输出 person/count/confidence
```

不要只比较训练集准确率。至少记录验证集 `mAP50`、`mAP50-95`，并单独测试漏检、
误检、遮挡、夜间环境和空车负样本。
