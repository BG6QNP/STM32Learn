#!/usr/bin/env bash
# 把 Windows 上的 ST-Link 挂载到 WSL2，供 PlatformIO / OpenOCD 下载使用。
# 用法：./tools/attach-stlink.sh
set -euo pipefail

USBIPD="/mnt/c/Program Files/usbipd-win/usbipd.exe"

# WSL 里已经能看到 ST-Link 就不用处理
if lsusb 2>/dev/null | grep -qiE '0483:[0-9a-f]{4}.*(ST-?LINK|STM32 STLink)'; then
    echo "ST-Link 已在 WSL 中:"
    lsusb | grep -iE '0483:[0-9a-f]{4}.*(ST-?LINK|STM32 STLink)'
    exit 0
fi

if [[ ! -x "$USBIPD" ]]; then
    echo "找不到 usbipd-win: $USBIPD" >&2
    echo "请先在 Windows 中安装: winget install usbipd" >&2
    exit 1
fi

# 找到 Windows 上 ST-Link 的 BUSID 和状态
line=$("$USBIPD" list 2>/dev/null | tr -d '\r' | grep -iE '0483:[0-9a-f]{4}.*(ST-?LINK|STM32 STLink)' | head -n1 || true)
if [[ -z "$line" ]]; then
    echo "Windows 上也没有发现 ST-Link，请检查 USB 线和接口。" >&2
    exit 1
fi

busid=$(awk '{print $1}' <<< "$line")
state=$(awk '{print $NF}' <<< "$line")

case "$state" in
    Shared)
        ;;
    Attached)
        echo "ST-Link 已处于 Attached 状态，但 WSL 中未识别；请拔插一次或重启 WSL。" >&2
        exit 1
        ;;
    *)
        echo "ST-Link 当前状态为 '$state'，先在 Windows 管理员终端执行一次：" >&2
        echo "  usbipd bind --busid $busid" >&2
        exit 1
        ;;
esac

echo "正在把 ST-Link ($busid) 挂载到 WSL ..."
"$USBIPD" attach --wsl --busid "$busid"

for _ in 1 2 3 4 5; do
    if lsusb 2>/dev/null | grep -qiE '0483:[0-9a-f]{4}.*(ST-?LINK|STM32 STLink)'; then
        echo "挂载成功:"
        lsusb | grep -iE '0483:[0-9a-f]{4}.*(ST-?LINK|STM32 STLink)'
        exit 0
    fi
    sleep 0.5
done

echo "attach 命令已执行，但 WSL 中仍看不到设备。" >&2
exit 1
