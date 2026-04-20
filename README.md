# ESP32-S3-EYE 电子手表项目

这是一个基于 ESP-IDF 的 ESP32-S3-EYE 电子手表项目，实现了表盘显示和流体模拟功能。

## 项目简介

这是一个基于 esp-bsp/examples/display 改造的 ESP32-S3-EYE 小项目。

当前项目实现了两种运行模式：
- **表盘模式**：显示时间与状态信息
- **流体模式**：根据板载 IMU 倾斜方向驱动液体粒子流动

项目目标是在尽量不破坏原有 BSP 结构的前提下，为 ESP32-S3-EYE 提供一个可直接编译、烧录、运行的表盘 + 流体演示。

## 当前功能

- 自定义表盘界面
- 两套表盘主题风格
- MENU 键切换 表盘模式 / 流体模式
- PLAY 键切换表盘风格
- PLAY 长按重置流体
- UP / DOWN 在流体模式下旋转重力方向
- 自动探测 IMU：QMA6100P / BMI270 / ICM42670
- 基于 LVGL Canvas 的轻量流体渲染
- 支持串口设置系统时间

## 硬件与环境

| 项目 | 说明 |
|------|------|
| 芯片 | ESP32-S3 |
| 开发板 | ESP32-S3-EYE |
| SDK | esp-idf v5.4 |
| 图形库 | LVGL |

## 目录结构

```
ESP32-S3-EYE-Watch/
├── biaopan_77eb1f0/          # 项目核心源码总目录
│   └── examples/
│       └── display/          # ESP-IDF 工程主体目录
│           ├── main/         # 核心业务代码目录
│           ├── sdkconfig/    # 编译配置目录
│           ├── videos/       # 资源/演示目录
│           ├── CMakeLists.txt
│           └── sdkconfig.defaults.esp32
├── README.md                 # 项目总说明文档
├── biaopan_77eb1f0.zip       # 项目完整源码压缩包
└── .gitignore                # Git 忽略配置文件
```

## 构建与烧录

在 `examples/display` 目录下执行：

```bash
# 1. 激活 ESP-IDF 环境
# Windows (Anaconda Prompt):
D:\install\ESP-IDF-5.4\frameworks\esp-idf-v5.4\export.bat

# 2. 进入项目目录
cd biaopan_77eb1f0/examples/display

# 3. 配置目标芯片
idf.py set-target esp32s3

# 4. 编译
idf.py -D SDKCONFIG_DEFAULTS=sdkconfig.bsp.esp32_s3_eye build

# 5. 烧录 (替换 COM3 为你的实际端口)
idf.py -p COM3 -b 115200 flash

# 6. 监视串口输出
idf.py -p COM3 monitor
```

## 设置时间

项目支持通过串口输入以下命令设置系统时间：

```
date MMDDHHMMYYYY
```

例如：
```
date 040217302026
```

表示设置为 2026-04-02 17:30。

## 按键说明

| 按键 | 功能 |
|------|------|
| MENU | 切换表盘模式 / 流体模式 |
| PLAY | 切换表盘主题 |
| PLAY (长按) | 重置流体粒子 |
| UP | 流体模式下重力旋转 +10° |
| DOWN | 流体模式下重力旋转 -10° |

## 主要文件

| 文件 | 说明 |
|------|------|
| `main/main.c` | 应用入口 |
| `main/watch_face.c` | 表盘、按键、IMU、流体逻辑 |
| `main/watch_face.h` | 表盘模块头文件 |
| `main/watch_zh_patch_font.c` | 中文字体补丁 |
| `sdkconfig` | 编译配置文件 |

## 流体实现说明

当前版本的流体模拟采用的是轻量粒子流体方案，不是严格的 FLIP 网格求解器。

实现思路：
1. 用一组二维粒子表示液体
2. 每帧根据 IMU 倾斜方向计算屏幕内重力向量
3. 对粒子施加重力、阻尼并更新位置
4. 对过近粒子做推开与简单碰撞修正
5. 对边界做反弹与速度衰减
6. 最后将粒子绘制到 LVGL Canvas 中

这样做的优点是：
- 结构简单
- 易于继续迭代
- 更适合 ESP32-S3-EYE 上实时运行

## 当前状态

当前仓库中的这个版本是一个稳定基线版本：
- ✅ 已可编译
- ✅ 已可烧录到 ESP32-S3-EYE
- ✅ 表盘与流体模式均可运行

## 版本控制

本项目使用 GitHub Flow 工作流进行版本管理。

### 分支说明

- `main` - 主分支，包含稳定版本
- `feature/*` - 功能开发分支
- `fix/*` - Bug 修复分支
- `docs/*` - 文档更新分支

## 许可证

本项目仅供学习使用。

## 烧录注意事项

### 常见问题与解决方案

| 问题 | 解决方案 |
|------|----------|
| 编译报错 "找不到 CMakeLists.txt" | 确认当前目录为 `biaopan_77eb1f0/examples/display/`，该目录下必须有 CMakeLists.txt |
| 烧录时提示 "No serial port found" | 1. 检查 USB 线是否连接正常<br>2. 确认端口号（Windows 设备管理器查看）<br>3. ESP32-S3-EYE 需要按住 BOOT 键再按 RESET 键进入下载模式 |
| 编译失败 "sdkconfig not found" | 运行 `idf.py set-target esp32s3` 重新配置目标芯片 |
| 串口监视器乱码 | 确认波特率设置为 115200 |
| IMU 无法识别 | 检查 I2C 连接，确认加速度计供电正常 |

### 首次烧录步骤

1. **连接开发板**：使用 USB-C 线连接 ESP32-S3-EYE 到电脑
2. **安装驱动**：确保 CP210x USB 转串口驱动已安装
3. **进入下载模式**：
   - 按住 BOOT 键不放
   - 按 RESET 键
   - 松开 BOOT 键
4. **执行烧录**：
   ```bash
   idf.py -p COM3 -b 115200 flash
   ```
5. **重启运行**：烧录完成后按 RESET 键重启设备

### 端口查找

- **Windows**: 设备管理器 → 端口 (COM 和 LPT) → 查看 "Silicon Labs CP210x USB to UART Bridge"
- **Mac/Linux**: 执行 `ls /dev/tty.*` 查找串口设备

## 故障排查

### 编译问题
```bash
# 清理编译缓存，重新编译
idf.py fullclean
idf.py -D SDKCONFIG_DEFAULTS=sdkconfig.bsp.esp32_s3_eye build
```

### 烧录问题
```bash
# 尝试降低波特率烧录
idf.py -p COM3 -b 9600 flash
```

### 运行问题
```bash
# 查看串口输出
idf.py -p COM3 monitor
# 按 Ctrl+] 退出监视器
```

## 开发工作流

本项目遵循 GitHub Flow 工作流：

1. **从 main 创建特性分支**
   ```bash
   git checkout main
   git pull origin main
   git checkout -b feature/your-feature-name
   ```

2. **开发并提交代码**
   ```bash
   git add <files>
   git commit -m "feat: 描述你的更改"
   git push origin feature/your-feature-name
   ```

3. **创建 Pull Request**
   - 在 GitHub 上比较分支并创建 PR
   - 填写清晰的 PR 描述
   - 等待代码审查

4. **合并并清理**
   - 审查通过后合并 PR
   - 删除已合并的特性分支
   - 同步本地 main 分支
