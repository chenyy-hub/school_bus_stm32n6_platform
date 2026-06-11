#!/usr/bin/env python3
"""Train a single-class YOLO person detector and copy best.pt to outputs/."""

from __future__ import annotations

import argparse
import json
import shutil
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parent
DEFAULT_DATA = ROOT / "person_dataset.yaml"
DEFAULT_PROJECT = ROOT / "runs"
DEFAULT_OUTPUT = ROOT / "outputs" / "person_detector_best.pt"


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Train a YOLO model that detects people and counts detections."
    )
    parser.add_argument("--data", type=Path, default=DEFAULT_DATA, help="Dataset YAML path")
    parser.add_argument(
        "--model",
        default="yolo11n.pt",
        help="Initial YOLO .pt model, for example yolo11n.pt or yolo11s.pt",
    )
    parser.add_argument("--epochs", type=int, default=100)
    parser.add_argument("--imgsz", type=int, default=640)
    parser.add_argument("--batch", type=int, default=16)
    parser.add_argument(
        "--device",
        default="auto",
        help="auto, cpu, mps, or CUDA device such as 0",
    )
    parser.add_argument("--workers", type=int, default=4)
    parser.add_argument("--patience", type=int, default=30)
    parser.add_argument("--project", type=Path, default=DEFAULT_PROJECT)
    parser.add_argument("--name", default="person_detector")
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument("--cache", action="store_true", help="Cache images during training")
    parser.add_argument(
        "--resume",
        action="store_true",
        help="Resume the latest interrupted run associated with the model",
    )
    return parser.parse_args()


def require_dependencies():
    try:
        import torch
        import yaml
        from ultralytics import YOLO
    except ImportError as exc:
        raise SystemExit(
            "Missing training dependencies.\n"
            "Create a virtual environment and install:\n"
            "  python3 -m venv .venv\n"
            "  source .venv/bin/activate\n"
            "  python -m pip install -r ai_training/requirements.txt"
        ) from exc
    return torch, yaml, YOLO


def resolve_device(requested: str, torch) -> str:
    if requested != "auto":
        return requested
    if torch.cuda.is_available():
        return "0"
    if getattr(torch.backends, "mps", None) and torch.backends.mps.is_available():
        return "mps"
    return "cpu"


def validate_dataset(data_yaml: Path, yaml) -> dict:
    data_yaml = data_yaml.resolve()
    if not data_yaml.is_file():
        raise SystemExit(f"Dataset YAML not found: {data_yaml}")

    config = yaml.safe_load(data_yaml.read_text(encoding="utf-8"))
    names = config.get("names")
    valid_names = names == ["person"] or names == {0: "person"}
    if not valid_names:
        raise SystemExit(
            "This training script expects exactly one class:\n"
            "names:\n"
            "  0: person"
        )

    dataset_root = Path(config.get("path", "."))
    if not dataset_root.is_absolute():
        dataset_root = (data_yaml.parent / dataset_root).resolve()

    missing = []
    for split in ("train", "val"):
        split_path = dataset_root / config[split]
        if not split_path.exists():
            missing.append(str(split_path))
    if missing:
        raise SystemExit(
            "Dataset folders are missing:\n  " + "\n  ".join(missing) +
            "\nSee ai_training/README.md for the required directory layout."
        )
    return config


def main() -> int:
    args = parse_args()
    torch, yaml, YOLO = require_dependencies()
    validate_dataset(args.data, yaml)
    device = resolve_device(args.device, torch)

    args.project.mkdir(parents=True, exist_ok=True)
    args.output.parent.mkdir(parents=True, exist_ok=True)

    print(f"Training model: {args.model}")
    print(f"Dataset: {args.data.resolve()}")
    print(f"Device: {device}")

    model = YOLO(args.model)
    train_result = model.train(
        data=str(args.data.resolve()),
        epochs=args.epochs,
        imgsz=args.imgsz,
        batch=args.batch,
        device=device,
        workers=args.workers,
        patience=args.patience,
        project=str(args.project.resolve()),
        name=args.name,
        single_cls=True,
        pretrained=True,
        cache=args.cache,
        plots=True,
        resume=args.resume,
    )

    save_dir = Path(train_result.save_dir)
    best_pt = save_dir / "weights" / "best.pt"
    if not best_pt.is_file():
        raise SystemExit(f"Training finished, but best.pt was not found: {best_pt}")

    shutil.copy2(best_pt, args.output)

    # Validate the selected best checkpoint rather than the last training epoch.
    best_model = YOLO(str(args.output))
    metrics = best_model.val(data=str(args.data.resolve()), device=device)
    summary = {
        "model": str(args.output.resolve()),
        "training_run": str(save_dir.resolve()),
        "device": device,
        "epochs_requested": args.epochs,
        "image_size": args.imgsz,
        "map50": float(metrics.box.map50),
        "map50_95": float(metrics.box.map),
    }
    summary_path = args.output.with_suffix(".json")
    summary_path.write_text(json.dumps(summary, indent=2), encoding="utf-8")

    print("\nTraining complete")
    print(f"Best weights: {args.output.resolve()}")
    print(f"Metrics summary: {summary_path.resolve()}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
