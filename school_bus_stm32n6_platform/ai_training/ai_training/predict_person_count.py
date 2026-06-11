#!/usr/bin/env python3
"""Run a trained YOLO person model and print the detected person count."""

from __future__ import annotations

import argparse
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parent
DEFAULT_MODEL = ROOT / "outputs" / "person_detector_best.pt"


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Detect and count people using a YOLO .pt model")
    parser.add_argument("--model", type=Path, default=DEFAULT_MODEL)
    parser.add_argument(
        "--source",
        required=True,
        help="Image/video path, folder, URL, or camera index such as 0",
    )
    parser.add_argument("--confidence", type=float, default=0.40)
    parser.add_argument("--imgsz", type=int, default=640)
    parser.add_argument("--device", default="auto")
    parser.add_argument("--show", action="store_true", help="Open a live result window")
    parser.add_argument("--save", action="store_true", help="Save annotated results")
    return parser.parse_args()


def require_dependencies():
    try:
        import torch
        from ultralytics import YOLO
    except ImportError as exc:
        raise SystemExit(
            "Missing dependencies. Install ai_training/requirements.txt first."
        ) from exc
    return torch, YOLO


def resolve_device(requested: str, torch) -> str:
    if requested != "auto":
        return requested
    if torch.cuda.is_available():
        return "0"
    if getattr(torch.backends, "mps", None) and torch.backends.mps.is_available():
        return "mps"
    return "cpu"


def normalize_source(source: str):
    return int(source) if source.isdigit() else source


def main() -> int:
    args = parse_args()
    torch, YOLO = require_dependencies()
    if not args.model.is_file():
        raise SystemExit(f"Model not found: {args.model}")

    model = YOLO(str(args.model))
    results = model.predict(
        source=normalize_source(args.source),
        conf=args.confidence,
        imgsz=args.imgsz,
        device=resolve_device(args.device, torch),
        show=args.show,
        save=args.save,
        stream=True,
        verbose=False,
    )

    for frame_index, result in enumerate(results):
        person_count = len(result.boxes)
        max_confidence = (
            float(result.boxes.conf.max().item()) if person_count > 0 else 0.0
        )
        print(
            f"frame={frame_index} person={person_count > 0} "
            f"count={person_count} confidence={max_confidence * 100.0:.1f}%"
        )
    return 0


if __name__ == "__main__":
    sys.exit(main())
