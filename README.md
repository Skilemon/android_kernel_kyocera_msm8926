# Kyocera KC-01 / miraie KYL23 — Linux 内核

京瓷 MSM8926 两机型的内核源码改动。**这里没有完整源码树**，只有我们改过的那部分，
完整树从京瓷的 GPL 发布包取得。

| | |
|---|---|
| SoC | Qualcomm MSM8926（msm8226 平台，四核 Krait，Adreno 305） |
| 机型 | KC-01（KYV36，固件 102.x）、miraie KYL23（固件 201.x） |
| 3.4 起点 | 京瓷发布的 3.4.0，CAF `LNX.LA.3.5.1-06610-8x26.0` |
| 4.19 起点 | `android-4.19-stable` + 从 6.16 回移的 msm8226 平台代码 |

## 分支

| 分支 | 内容 | 状态 |
|---|---|---|
| `kyocera-3.4` | Android 7.1 在用的 3.4.0，含 gcc 13 兼容与京瓷驱动 | 冻结，只修 bug |
| `kc01-4.19` | Android 10 的 4.19 主线 | 未开始（P1） |

## 为什么只有 40 个文件

京瓷的 3.4.0 树有 33,509 个文件、2.0 GB，其中 99.9% 是没动过的上游代码。把它整个
放进 git 有两个问题：clone 要拉 2 GB，而且树里有编译产物（`.o`、`.cmd`、`vmlinux`），
每次 `make` 都会产生噪声。

所以这里只放两样东西：

- **overlay** —— 直接覆盖到源码树上的文件（京瓷的触摸、传感器、串口 gadget 驱动）
- **patch** —— 对原树打的补丁（gcc 13 兼容、`finit_module`、ADSP 加载方式）

完整树按下面的步骤重建，校验值在 [`Documentation/kyocera/SHA256SUMS`](Documentation/kyocera/SHA256SUMS)。

## 编译 3.4

```bash
# 1. 拿京瓷原包（94 MB），核对 sha256
curl -LO <京瓷 GPL 发布页的 kernel_KC-01_102.0.1e20.tar.gz>
sha256sum -c Documentation/kyocera/SHA256SUMS --ignore-missing

# 2. 解开
mkdir kyl23-3.4 && tar xzf kernel_*.tar.gz -C kyl23-3.4 --strip-components=1

# 3. 打补丁（顺序不能换）
cd kyl23-3.4
for p in ../patches/0*.patch; do patch -p1 < "$p"; done

# 4. 覆盖 overlay（后覆盖，因为 overlay 里有 patch 动过的文件）
cp -r ../arch ../drivers ../include ../scripts . 2>/dev/null

# 5. 编译
export CROSS_COMPILE=arm-linux-gnueabi-
make ARCH=arm msm8926-kyocera_defconfig
make ARCH=arm CROSS_COMPILE=$CROSS_COMPILE \
     KCFLAGS="-fcommon -Wno-error -std=gnu89" -j$(nproc) zImage
```

`KCFLAGS` 那三个开关不是可选项：

- `-fcommon` —— gcc 10 起默认 `-fno-common`，`scripts/dtc` 的 `yylloc` 会重复定义
- `-Wno-error` —— 原树把警告当错误处理，gcc 13 下会因几百个无关警告中止
- `-std=gnu89` —— 这棵树用的是 gnu89 的隐式函数声明

产物 `arch/arm/boot/zImage`，约 5.7 MB。

顶层三个 `*.mk`（`AndroidKernel.mk`、`Android.mk`、`defconfig.mk`）是当年在 AOSP 树里
编内核用的集成文件。7.1 的构建走 `TARGET_PREBUILT_KERNEL`，不走它们；保留只是留档，
独立编译用不到。

## 两台设备的标定不一样

这是同一块板的两代固件，代码量只差 1,027 行，但差的地方都在硬件标定上：

| 项 | KC-01 (102.x) | KYL23 (201.x) |
|---|---|---|
| 侧键 | `camera_key` / `KEY_CAMERA` (0xd4) | `send_key` / `KEY_SEND` (0xe7) |
| 触摸 T56 曲线 | 阈值 `0x3F` | 阈值 `0x46` |
| 电池曲线 | KC-01 数据 | KYL23 数据（27 行全换） |
| 光感 sfh7776 | 参数不同 | 参数不同 |
| `CONFIG_DEBUG_LAST_LOGCAT` | 关 | 开 |
| `kcjlog.c` 驱动 | 不存在 | 存在 |

**所以不要拿 KYL23 的 dtb 刷 KC-01**：能开机，但侧键按下去对应的是拍照键，触摸阈值也偏。
`Documentation/kyocera/KC01-vs-KYL23.diff` 是完整的 1,776 行差异。

4.19 上会出两个 dtb（`msm8926-kc01.dtb`、`msm8926-kyl23.dtb`），打进同一个 QCDT，
aboot 按 board id 挑——这才是官方"通刷"的做法。

## 4.19 的规划

Android 10 的路线图在设备树仓库：`docs/plan/PLAN_B1_4.19.md`。摘要：

| 阶段 | 目标 |
|---|---|
| M0 | 串口 console 出来 |
| M1 | eMMC + 显示 + 触摸 |
| M2 | Android 10 起 zygote |
| M3 | WiFi + 音频 |
| M4 | 相机 + 通话 |

`kc01-4.19` 分支会在 M0 开始时建立。

## 许可

内核源码与我们的补丁为 **GPL-2.0**。京瓷发布的原始包保留其原有版权头。
`Documentation/` 下的说明文字为 CC BY-SA 4.0。
