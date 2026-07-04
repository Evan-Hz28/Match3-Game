# Match3Demo 项目目录说明

本文档用于快速理解 `Match3Demo` 根目录下各个重点目录和文件的职责。它按当前磁盘上的实际目录编写，适合作为进入项目时的导航文档。

## 总体结构

```text
Match3Demo/
  Classes/          C++ 游戏代码主目录
  Resources/        运行时资源目录
  RawAssets/        原始美术资源目录
  docs/             项目设计、计划、验收和演示资料
  cocos2d/          Cocos2d-x 引擎源码和依赖
  proj.win32/       Windows 平台入口和工程资源
  proj.android/     Android 平台工程
  proj.ios_mac/     iOS/macOS 平台工程
  proj.linux/       Linux 平台入口
  build/            本地构建输出目录
  CMakeLists.txt    跨平台构建配置
  .cocos-project.json Cocos 项目元信息
```

## Classes

`Classes/` 是当前项目最重要的业务代码目录，放置 C++ 源码和头文件。

当前结构：

```text
Classes/
  AppDelegate.h/.cpp
  HelloWorldScene.h/.cpp
  Core/
  Controller/
```

### AppDelegate

`AppDelegate` 是 Cocos 应用生命周期入口，负责初始化 Director、窗口、资源搜索路径，并启动第一个 Scene。

它不是具体玩法代码，而是整个应用启动时最先被调用的一层。

### HelloWorldScene

`HelloWorldScene` 是 Cocos 默认模板自带的示例 Scene。当前项目后续如果接入真正的三消主场景，可以逐步替换它，或者新增 `GameScene` 后让 `AppDelegate` 启动新的 Scene。

### Classes/Core

`Core/` 是已经实现的玩法核心层，负责三消规则和棋盘数据。

它应该只处理纯逻辑，不依赖 Cocos 的显示、输入、动画系统。典型职责包括：

- 棋盘数据结构
- 格子、颜色、特殊块、目标等基础类型
- 初始化棋盘
- 查找匹配
- 交换判定
- 消除、掉落、连锁解析
- 生成 `GameEvent`，供上层播放动画或刷新显示

Core 层是项目中最适合做单元测试的一层。

### Classes/Controller

`Controller/` 是输入控制层，目前包含：

```text
Controller/
  BoardHitTester.h
  InputController.h
  InputController.cpp
```

它负责把玩家的触摸、鼠标点击、拖拽转换为棋盘坐标上的交换请求。

Controller 不应该直接修改棋盘，也不应该调用匹配、消除、掉落逻辑。它通过回调把 `from -> to` 的交换请求交给 Scene，由 Scene 再调用 Core。

当前设计里，`InputController` 依赖 `BoardHitTester` 接口获取点击命中的格子。未来 `BoardView` 应该实现这个接口。

## Resources

`Resources/` 是运行时资源目录，会被 Cocos 打包或复制到可执行程序可访问的位置。

当前结构：

```text
Resources/
  fonts/
  res/
  textures/
  CloseNormal.png
  CloseSelected.png
  HelloWorld.png
```

重点说明：

- `fonts/`：字体资源。
- `res/`：Cocos 模板或项目通用资源。
- `textures/`：当前三消项目相关的图集资源，包含 `.plist` 和 `.png`。
- `CloseNormal.png`、`CloseSelected.png`、`HelloWorld.png`：Cocos 默认模板资源，主要服务默认 `HelloWorldScene`。

运行时需要加载的图片、字体、图集、音效等资源，应放在 `Resources/` 或其子目录下。

## RawAssets

`RawAssets/` 是原始素材目录，目前包含：

```text
RawAssets/
  candy_tps/
  common_tps/
```

这类目录通常存放 TexturePacker、PSD 导出源、未压缩素材、临时美术文件或图集生成前的源文件。

它和 `Resources/` 的区别是：

- `RawAssets/` 偏源素材和制作过程。
- `Resources/` 偏游戏运行时真正加载的资源。

如果素材经过打包、压缩、裁剪或生成 `.plist + .png` 图集，最终运行版本一般放入 `Resources/textures/`。

## docs

`docs/` 是项目说明和设计文档目录，目前包含开发计划、验收标准、分层设计说明和演示视频。

当前重点文档包括：

- `Core层设计说明.md`
- `Controller层设计说明.md`
- `View层设计说明.md`
- `Scene层设计说明.md`
- `开发计划书.md`
- `验收标准.md`
- `demoVideo.mp4`

开发新层之前，应优先阅读对应层的设计说明。比如实现 View 层前先看 `View层设计说明.md`，实现 Scene 层前先看 `Scene层设计说明.md`。

## cocos2d

`cocos2d/` 是 Cocos2d-x 引擎目录，包含引擎源码、平台适配、渲染、音频、第三方库和 CMake 脚本。

正常业务开发中，不建议修改这个目录。项目代码应放在 `Classes/`，资源放在 `Resources/`。

只有在引擎编译、平台适配、第三方库路径或底层渲染问题需要排查时，才需要深入查看 `cocos2d/`。

## 平台工程目录

这些目录负责不同平台的入口、工程配置和平台资源。

```text
proj.win32/
proj.android/
proj.ios_mac/
proj.linux/
```

### proj.win32

Windows 平台工程目录，当前包含：

```text
proj.win32/
  main.cpp
  main.h
  game.rc
  resource.h
  build-cfg.json
  res/
```

`main.cpp` 是 Windows 版本的程序入口，负责创建应用实例并进入 Cocos 主循环。`game.rc`、`resource.h`、`res/` 主要服务 Windows 可执行文件图标、资源和窗口配置。

### proj.android

Android 平台工程，包含 Gradle 配置、Android app 工程、JNI 入口等内容。

如果要打 Android 包，主要会进入这个目录处理 Gradle、Manifest、签名、ABI 和 Android 资源配置。

### proj.ios_mac

iOS 和 macOS 平台工程目录，分为：

```text
proj.ios_mac/
  ios/
  mac/
```

如果要在 Xcode 中构建 iOS 或 macOS 版本，会用到这里的入口文件、Info.plist、图标和平台配置。

### proj.linux

Linux 平台入口目录，目前主要包含 `main.cpp`。

## build

`build/` 是本地构建输出目录，通常由 CMake、Visual Studio 或其他构建工具生成。

这里不应该放手写源码。构建失败、重新生成工程、切换编译配置时，它可能被清理或重建。

## CMakeLists.txt

`CMakeLists.txt` 是项目的跨平台构建入口。

当前新增 C++ 文件时，需要确认它是否加入了：

- `GAME_SOURCE`
- `GAME_HEADER`

否则文件即使存在于磁盘，也可能不会参与编译。

例如新增 `Classes/View/BoardView.cpp` 后，应把它加入 `GAME_SOURCE`；新增 `Classes/View/BoardView.h` 后，应把它加入 `GAME_HEADER`。

## .cocos-project.json

`.cocos-project.json` 是 Cocos 项目元信息文件，记录项目类型等基础配置。

一般不需要频繁修改。

## .git

`.git/` 是 Git 版本控制数据目录。

不要手动编辑这个目录。日常版本管理应通过 `git status`、`git diff`、`git add`、`git commit` 等命令完成。

## .agents 和 .codex

`.agents/`、`.codex/` 是本地开发辅助工具产生的目录。

它们不是游戏运行所需的业务代码目录。当前项目中 `.codex/` 还可能包含编译验证产物、视频帧提取结果等临时文件。

## 推荐开发顺序

当前项目已经实现了 Core 和 Controller，后续建议按以下顺序继续：

1. 实现 `Classes/View/`
   - 让棋盘能显示。
   - 让 `BoardView` 实现 `BoardHitTester`。
   - 让 Controller 能通过 View 把屏幕坐标转成棋盘坐标。

2. 实现 `Classes/Scene/`
   - 创建 `GameScene`。
   - 持有并协调 `Match3Game`、`BoardView`、`InputController`。
   - 把玩家输入、Core 规则推进、View 刷新串成完整运行链路。

3. 替换默认 `HelloWorldScene`
   - 让 `AppDelegate` 启动真正的 `GameScene`。

## 分层依赖建议

推荐依赖方向：

```text
Scene -> Core
Scene -> View
Scene -> Controller
Controller -> BoardHitTester 接口
View -> Core 数据类型
```

避免依赖方向：

```text
Core -> View
Core -> Controller
Core -> Scene
Controller -> Match3Game
Controller -> Board
View -> InputController
```

这样可以保证规则、显示、输入、流程协调各自独立，后续调试和扩展会更清晰。
