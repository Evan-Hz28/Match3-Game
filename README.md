# Match3Demo

Match3Demo 是一个基于 Cocos2d-x 和 C++ 的三消玩法 Demo。项目目标是实现一个可运行的面试展示工程，重点体现三消核心规则、数据与表现分离、输入控制、场景编排和 Cocos 客户端工程组织。

## 功能概览

- 基础三消棋盘和随机元素生成
- 相邻元素拖拽交换
- 无效交换回退
- 横向、纵向匹配检测
- 消除、掉落、顶部补充和连锁消除
- 火箭、矩形炸弹、十字炸弹等特殊道具
- 火箭 + 十字炸弹组合效果
- 行李箱障碍物收集目标
- 顶部目标计数和通关表现

## 项目结构

```text
Match3Demo/
  Classes/          C++ 业务代码
    Core/           三消规则、棋盘数据、匹配、掉落、目标、道具逻辑
    Controller/     输入识别和拖拽交换请求
    Scene/          GameScene 场景装配和流程协调
    View/           棋盘、格子、目标栏和特效表现
  Resources/        运行时资源
  RawAssets/        原始美术资源
  docs/             设计说明、开发计划、验收标准和演示资料
  cocos2d/          Cocos2d-x 引擎源码
  proj.win32/       Windows 平台入口
  proj.android/     Android 平台工程
  proj.ios_mac/     iOS/macOS 平台工程
  proj.linux/       Linux 平台入口
  CMakeLists.txt    跨平台 CMake 构建配置
```

更详细的目录说明见 `PROJECT_STRUCTURE.md`。

## 环境要求

推荐优先使用 Windows 环境构建运行。

- CMake 3.6 或更高版本
- Visual Studio 2019/2022，安装 C++ 桌面开发组件
- Git
- Cocos2d-x 工程依赖完整可用

如果仓库中缺少 `cocos2d/external/`，需要按 Cocos2d-x 的依赖方式补齐该目录，否则引擎可能无法完整编译。

## Windows 编译运行

在项目根目录执行：

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32
cmake --build build --config Debug
```

构建完成后，运行生成的 `Match3Demo.exe`。常见位置类似：

```text
build/bin/Match3Demo/Debug/Match3Demo.exe
```

如果使用 Visual Studio，也可以打开 CMake 生成的解决方案或直接用 VS 的 CMake 项目能力打开根目录。

## Android / iOS / macOS / Linux

项目保留了 Cocos2d-x 默认的多平台工程目录：

- Android：`proj.android/`
- iOS/macOS：`proj.ios_mac/`
- Linux：`proj.linux/`

这些平台需要对应 SDK、NDK、Xcode 或 Linux 编译环境。当前 Demo 主要以 Windows 桌面运行作为验证入口。

## 文档

`docs/` 下包含设计和验收资料：

- `开发计划书.md`
- `Core层设计说明.md`
- `Controller层设计说明.md`
- `Scene层设计说明.md`
- `View层设计说明.md`
- `验收标准.md`
- `demoVideo.mp4`

## 版本控制说明

本地构建产物、IDE 缓存、日志、打包产物等已通过 `.gitignore` 排除。提交代码前建议检查：

```bash
git status
```

不要提交 `build/`、`.codex/`、`.agents/` 等本地生成目录。

