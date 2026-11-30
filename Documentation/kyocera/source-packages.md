# 京瓷 GPL 源码：KC-01 与 miraie KYL23

两台机器各自的官方开源包，2026-11-30 从 gofile 分享下载（分享页 `gofile.io/d/jnkj0KEL`，四个文件均为用户上传的京瓷原始发布件，未做任何改动）。

## 一、四个包

| 文件 | 大小 | md5 |
|---|---|---|
| `kernel_KC-01_102.0.1e20.tar.gz` | 94,302,051 | `e49dbf8c0254dc6dc05effeabb52047a` |
| `kernel_miraie_KYL23_201.1.0a20.tar.gz` | 94,317,288 | `b4f0d4f7f43e0b2d9af55f5c6897862b` |
| `opensource_KC-01_102.0.1e20.tar.gz` | 320,178,348 | `4f227977fc63eafe9d3f413269995999` |
| `opensource_miraie_KYL23_201.1.0a20.tar.gz` | 322,286,628 | `6aa0796322c9a15147e4b724475d9176` |

SHA-256 见同目录 `SHA256SUMS`。四个包 `gzip -t` 全部通过，md5 与 gofile 页面给出的一致。

命名里的 `102.0.1e20` / `201.1.0a20` 是原厂固件版本号：KC-01 属 102.x 分支（Android 4.4.4，2015-08），KYL23 属 201.x 分支（2016-09）。

## 二、kernel 包

顶层只有 `kernel/` 一个目录，28,782 个条目，解开 444 MB / 27,217 个文件——和之前那份 `kyl23_kernel.tar.gz` 结构完全相同（tar 条目列表逐行一致，旧文件就是这个包的副本）。

内核基线：Linux 3.4.0，CAF `LNX.LA.3.5.1-06610-8x26.0`（msm8226），`HowToBuild` 是日文说明。

两版 `HowToBuild` 只差两行：KC-01 版首行带日期 `2014.12.18`；KYL23 版的 `make` 命令多一个 `BOARD_DELTAIMAGE_FILE_SYSTEM_TYPE=ext4`。分区参数、cmdline、`PRODUCT_BOOT_JARS` 顺序两版完全一致：

```
make -j8 BOARD_SECURITYIMAGE_FILE_SYSTEM_TYPE=ext4 \
  BOARD_KERNEL_CMDLINE=console=ttyHSL0,115200,n8 no_console_suspend=1 \
  androidboot.console=ttyHSL0 androidboot.hardware=qcom user_debug=31 msm_rtb.filter=0x37 \
  BOARD_BOOTIMAGE_PARTITION_SIZE=16777216 BOARD_RECOVERYIMAGE_PARTITION_SIZE=16777216 \
  BOARD_SYSTEMIMAGE_PARTITION_SIZE=1606418432 BOARD_USERDATAIMAGE_PARTITION_SIZE=13131317248 \
  BOARD_CACHEIMAGE_PARTITION_SIZE=398458880 BOARD_PERSISTIMAGE_PARTITION_SIZE=8388608 \
  BOARD_SECURITYIMAGE_PARTITION_SIZE=8388608 \
  PRODUCT_BOOT_JARS:=core:conscrypt:okhttp:core-junit:bouncycastle:ext:framework:framework2:android.policy:services:apache-xml:webviewchromium:qcmediaplayer:org.codeaurora.Performance
```

## 三、opensource 包

顶层 `opensource/`，103,173 个条目，内容是 **GPL 合规发布的那部分 Android 组件**，不是整棵 AOSP：

| 目录 | 内容 |
|---|---|
| `external/` | brctl、chromium、chromium_org、dnsmasq、dropbear、e2fsprogs、ebtables、ganymed-ssh2、gcc-demangle、hyphenation、iproute2、ipsec-tools、iptables、tagsoup、v8 |
| `vendor/kyocera/platform/sreadahead/` | 京瓷自己的超读补丁（`0001-superreadahead-patch.patch` + 源码 + 打包脚本），14 个文件 |

`HowToBuild` 的用法是「把这几个目录盖到 CAF 下来的 AOSP 环境上」。没解压，需要时：

```bash
tar xzf opensource_KC-01_102.0.1e20.tar.gz -C /some/where
```

## 四、两棵树到底差多少

目录里那份 `KC01-vs-KYL23.diff` 是 `diff -ru` 的完整输出（1,776 行，63 KB）。统计结果：

**27,188 个文件逐字节相同，29 个文件有差异，共 1,027 行改动，没有一个文件只存在于一侧。**

| 文件 | Δ行 | 差异性质 |
|---|---|---|
| `staging/android/kcjlog.c` | 516 | KC-01 **没有**这个驱动（整文件只剩版权头），KYL23 新加的京瓷日志 |
| `sensors/sfh7776.c` | 139 | 夏普光感/距离，两台硬件参数不同 |
| `staging/android/logger.c` | 61 | KYL23 的 logger 多了 last-logcat 支持 |
| `fs/pipe.c` | 55 | 上游同版本微调 |
| `mach-msm/bms-batterydata-oem.c`、`-nouim.c` | 54 + 54 | **电池曲线不同**（27 行数据全换） |
| `mmc/card/block.c` | 20 | 写保护相关 |
| `camera_v2/sensor/cci/msm_cci.c` | 18 | 相机 CCI 时序 |
| `touchscreen/atmel_mxt_kc.c` | 9 | **触摸 IC 配置表不同**：T46 一项、T56 整段曲线（阈值 0x46 vs 0x3F） |
| `dts/msm8226-720p-mtp.dtsi` | 8 | 侧键不同：KYL23 `send_key`（KEY_SEND 0xE7），KC-01 `camera_key`（KEY_CAMERA 0xd4） |
| `usb/gadget/f_kc_serial.c` | 3 | 串口 gadget 名：`au KYL23` vs `KC-01` |
| `configs/msm8226_defconfig` | 3 | KYL23 开 `CONFIG_DEBUG_LAST_LOGCAT=y`，KC-01 关 |
| 其余 18 个文件 | 1–8 | 多数只是删掉一行 `(C) 2015 KYOCERA Corporation` 版权，少数是 GPIO/OTG/kgsl 的小改 |

结论：两台是**同一块板的两代固件**，差异集中在按键映射、触摸 IC 曲线、光感、电池曲线、磁力计配置和日志驱动上——不是「只差一个字符串」。

## 五、和其它目录的关系

| 路径 | 是什么 |
|---|---|
| `../kernel/` | KYL23 树，**编译用的那棵**，已按 `kernel-overlay/` + `kernel-patches/` 改过（含 insmod 钩子清除） |
| `../kernel-kc01/` | KC-01 官方树，**原样未改**，可直接 `make` |
| `../kyl23_kernel.tar.gz` | 与 `kernel_miraie_KYL23_*.tar.gz` 同一 inode 的硬链接，保留旧名给历史脚本用 |
| `../kernel-stock-kyl23.zImage` | 原厂 KYL23 内核，5,808,608 B，`40aada00…` |
| `../kernel-stock-kc01.zImage` | 原厂 KC-01 内核，5,808,976 B，`497fe333…`（从 `stock/boot.img` 的 page 1 起截 `kernel_size` 字节） |

两份原厂内核解压后只差 512 字节，但源码差 1,027 行——差值大头是注释和**等长替换**（触摸配置数组、电池曲线都是同长度数值替换），所以二进制体积几乎不变。

## 六、用 KC-01 树编内核

```bash
cd /workspace/source/kernel-kc01
make ARCH=arm CROSS_COMPILE=arm-linux-gnueabi- msm8226_defconfig
make ARCH=arm CROSS_COMPILE=arm-linux-gnueabi- -j$(nproc) zImage
make ARCH=arm CROSS_COMPILE=arm-linux-gnueabi- msm8926-720p-mtp.dtb
```

板级设备树是 `arch/arm/boot/dts/msm8926-720p-mtp.dts`（两棵树同名同结构，差异只在 `msm8226-720p-mtp.dtsi` 的侧键那一段），和仓库里 `prebuilt/dtb/msm8926-mtp.dtb` 同源。

注意：这棵树**没有**打 gcc13 兼容补丁和 insmod 钩子清除（见 `kc01_work/kernel-patches/`），直接用现代 gcc 编译大概率报错；要出可用镜像，还是走 `kc01_work` 里那套流程，或者把 `kernel/` 上的补丁重新应用到这棵树。
