#!/usr/bin/env sh
set -eu

DEST="${1:-vendor/stm32n6-object-detection}"
VERSION="${STM32N6_OD_VERSION:-v2.3.0}"

if [ -e "$DEST" ]; then
    echo "destination already exists: $DEST" >&2
    exit 1
fi

git clone --depth 1 --branch "$VERSION" \
    https://github.com/STMicroelectronics/STM32N6-GettingStarted-ObjectDetection.git \
    "$DEST"

cat <<EOF
Downloaded official ST reference to $DEST

Important files:
  $DEST/Binary/STM32N6570-DK/
  $DEST/Model/STM32N6570-DK/network_data.hex
  $DEST/Application/STM32N6570-DK/
  $DEST/FSBL/
EOF

