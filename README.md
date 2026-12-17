# board_detect

光武粗跟 / 精跟板端固件（HiSilicon Hi3559AV100）。

## 目录

- `src/laser_detect_board`：粗跟探测板
- `src/laser_track_board`：精跟跟踪板
- `src/netMsgAgent`：消息透传代理
- `src/common`：公共库（海思 sample、网络、日志等）
- `third_party`：交叉编译依赖库

## 构建

需海思 `aarch64-himix100-linux` 工具链，在对应板目录用 CMake 交叉编译。
