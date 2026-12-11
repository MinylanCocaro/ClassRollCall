<p align="center">
  <img alt="Platform" src="https://img.shields.io/badge/platform-Windows%207%2B-0078D4.svg">
  <img alt="Language" src="https://img.shields.io/badge/C%2B%2B-11-00599C.svg">
  <img alt="GUI" src="https://img.shields.io/badge/GUI-Win32%20GDI-4B5563.svg">
  <a href="LICENSE"><img alt="License: GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-blue.svg"></a>
  <a href="https://github.com/MinylanCocaro/ClassRollCall/actions/workflows/build.yml"><img alt="Build" src="https://github.com/MinylanCocaro/ClassRollCall/actions/workflows/build.yml/badge.svg"></a>
</p>

<h1 align="center">全班点名程序（动画版）</h1>

<p align="center">
  一个单文件、零依赖的 Windows 随机点名小工具：按空格开始滚动，再按空格定格，带斜切色块、回弹缩放、故障风与抖动动画。
</p>

> 版本 **1.0.0**。源码为单个 `main.cpp`，只用 Win32 + GDI，不需要任何第三方库。

> 本仓库只提供源代码，不附带编译好的 exe；按下面“构建”一节自行编译即可。

## 功能

- 空格键或点击按钮开始/停止点名，ESC 退出；
- 滚动时每 50ms 随机切换名字，停止后播放 1.8 秒结算动画：
  - 黄/白斜切色块扫过；
  - 名字放大 2.5 倍后回弹到原尺寸；
  - 定格抖动与随机的故障风偏移、色块；
- 双缓冲绘制，滚动和动画都不闪烁；
- 无边框窗口，按住任意空白处即可拖动；
- 名单写在源码里，改 `nameList` 即可，不用重新学配置。

## 使用

| 操作 | 说明 |
| --- | --- |
| 空格 / 点击“开始点名” | 开始滚动 |
| 空格 / 点击“停止点名” | 定格并播放结算动画 |
| 拖动窗口空白处 | 移动窗口 |
| ESC / 点击右上角 X | 退出 |

## 修改名单

打开 [src/main.cpp](src/main.cpp)，找到：

```cpp
std::vector<std::string> nameList = {
    "张三", "李四", "王五", "赵六", "孙七", "周八", "吴九", "郑十",
    "徐一", "钱二", "孙三", "李四1", "周五", "吴六", "郑七", "王八"
};
```

把里面的名字换成自己的即可，注意用英文双引号包裹、用逗号分隔。名字数量不固定，多一个少一个都能正常运行。

## 构建

源码是 UTF-8，而程序调用的是 Win32 ANSI 接口，所以编译时必须把字符串字面量按 GBK 输出，否则界面上的中文会变成乱码。下面每种方式都已经把这个参数配好。

### 方式一：Visual Studio 2019 / 2022（推荐）

**一、安装环境**

1. 下载 [Visual Studio 2022 社区版](https://visualstudio.microsoft.com/zh-hans/downloads/)（2019 需 16.11 及以上）；
2. 在安装器里勾选工作负载 **“使用 C++ 的桌面开发”**，右侧保持默认勾选即可：
   - MSVC v143 C++ x64/x86 生成工具
   - Windows 10 或 Windows 11 SDK
   - C++ 核心桌面功能
3. 装完重启一次（让环境变量生效）。

**二、编译运行**

1. 双击 `ClassRollCall.sln`；
2. 顶部工具栏把配置切成 **Release**，平台切成 **x64**（要 32 位就选 x86）；
3. `Ctrl+Shift+B` 生成，或 `Ctrl+F5` 直接运行；
4. 产物在 `dist\x64\Release\ClassRollCall.exe`。

用 VS 2019 打开时若提示“重定解决方案目标”，点确定即可，工具集会从 v143 切成 v142，其余设置不用动。

**三、工程里已经配好的关键项**（自己新建工程时要照这个设）

| 设置 | 位置 | 值 | 为什么必须这样 |
| --- | --- | --- | --- |
| 字符集 | 项目属性 → 高级 → 字符集 | 使用多字节字符集 | 代码用 `char*` / `std::string`，设成 Unicode 会报“无法将 `const char*` 转换为 `LPCWSTR`” |
| 子系统 | 链接器 → 系统 → 子系统 | Windows (/SUBSYSTEM:WINDOWS) | 入口是 `WinMain`，用控制台子系统会报 LNK2019 找不到 `WinMain` |
| 源字符集 | C/C++ → 命令行 → 其他选项 | `/source-charset:utf-8` | 让编译器按 UTF-8 读源码，避免 C4819 警告和注释乱码 |
| 执行字符集 | 同上 | `/execution-charset:.936` | 把中文字面量转成 GBK，界面才不会显示方块或乱码 |

**四、命令行编译**

在开始菜单打开 **“x64 Native Tools Command Prompt for VS 2022”**，进入本目录：

```bat
msbuild ClassRollCall.sln /p:Configuration=Release /p:Platform=x64
```

或者直接运行 `build-vs.bat`（内部就是上面这条命令）。

### 方式二：Dev-C++ 5.11

1. `工具 → 编译器选项`；
2. `编译时加入以下命令` 填 `-std=c++11 -fexec-charset=GBK`；
3. `在连接器命令行加入以下命令` 填 `-pthread -static-libgcc -static-libstdc++ -luser32 -lgdi32 -mwindows`；
4. 新建 `main.cpp`，粘贴 [src/main.cpp](src/main.cpp) 的内容，F11 编译运行。

### 方式三：命令行（MinGW-w64）

```bat
build.bat
```

或手动：

```bat
g++ -std=c++11 -fexec-charset=GBK -O2 -pthread -static-libgcc -static-libstdc++ ^
    -mwindows src\main.cpp -o dist\ClassRollCall.exe -luser32 -lgdi32
```

产物在 `dist\ClassRollCall.exe`，可直接拷给别人运行，不需要额外 DLL。

> `-static-libgcc -static-libstdc++` 把 GCC 运行时打进 exe，避免对方缺 `libstdc++-6.dll`；
> `-mwindows` 去掉控制台黑窗。

### 方式四：Linux 交叉编译

```bash
make            # 需要 mingw-w64：apt install mingw-w64
```

## 常见问题

**Q：中文显示成方块或乱码？**
A：编码参数没配对。MinGW / Dev-C++ 需要 `-fexec-charset=GBK`；Visual Studio 需要 `/source-charset:utf-8 /execution-charset:.936`，并且字符集选“多字节”。另外确认 `main.cpp` 本身是 UTF-8，不要用记事本另存成 GBK。

**Q：VS 报 LNK2019：无法解析的外部符号 `WinMain`？**
A：链接器子系统不是 Windows。项目属性 → 链接器 → 系统 → 子系统，选 `Windows (/SUBSYSTEM:WINDOWS)`。

**Q：VS 报 C4819 或提示“该文件包含不能在当前代码页中表示的字符”？**
A：源字符集没设成 UTF-8。在 C/C++ → 命令行 → 其他选项里加 `/source-charset:utf-8`。

**Q：VS 报“无法将 `const char*` 转换为 `LPCWSTR`”？**
A：项目字符集被改成了 Unicode。改回“使用多字节字符集”即可，本项目是 ANSI 版程序。

**Q：双击没反应？**
A：程序是 GUI 子系统且无任务栏图标，会显示在屏幕中央；被其他窗口挡住时用 Alt+Tab 找不到，可直接再双击一次。

**Q：能改窗口大小和配色吗？**
A：可以，`DoPaint()` 顶部的 `ZZZ_*` 常量是配色，`WinMain()` 里的 `winW/winH` 是窗口尺寸；按钮位置 `btnRect`、`closeBtnRect` 按 1066×600 布局，改尺寸时需要一起调整。

## 目录结构

```
.
├─ src/main.cpp            # 全部源码
├─ ClassRollCall.sln       # Visual Studio 解决方案
├─ ClassRollCall.vcxproj   # VS 工程（多字节字符集 / Windows 子系统）
├─ build-vs.bat            # msbuild 命令行构建
├─ build.bat               # MinGW 命令行构建
├─ Makefile                # Linux 交叉编译
├─ dist/                   # 构建产物（已忽略）
└─ build/                  # VS 中间文件（已忽略）
```

## 许可证

[GPL-3.0](LICENSE)。

## 维护说明

本项目由个人在业余时间维护。如遇特殊情况，受开发者时间所限，后续可能无法继续更新，敬请谅解。
