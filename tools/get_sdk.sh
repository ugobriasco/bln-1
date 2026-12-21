#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Clone JieLi's AC79 SDK (the build reads three files from it) into DEST, retrying: gitee cuts off a clone now and
# then (curl 56, "early EOF"), and one cut used to fail the whole workflow.
#   tools/get_sdk.sh [DEST]      (default: ~/fw-AC79_AIoT_SDK)
DEST="${1:-$HOME/fw-AC79_AIoT_SDK}"
BRANCH=AC79NN_SDK_V1.2.1_2023-12-13
URL=https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git
n=1
while :; do
    rm -rf "$DEST"
    git -c http.postBuffer=524288000 -c http.lowSpeedLimit=1000 -c http.lowSpeedTime=60 \
        clone --depth 1 --branch "$BRANCH" "$URL" "$DEST" && exit 0
    [ "$n" -ge 5 ] && { echo "SDK clone failed $n times" >&2; exit 1; }
    echo "SDK clone failed (try $n), again in $((n * 15)) s" >&2
    sleep $((n * 15))
    n=$((n + 1))
done
