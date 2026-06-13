# ARM-2D-PC 桌面仿真环境使用说明

本文档用于在 Windows PC 上部署 ARM-2D 桌面仿真环境，并通过 WSL2 + SDL2 编译、运行 ARM-2D 示例和 `gui` 工程。

请按文档顺序执行，不要跳过环境检查、离线包解压和 `make check`。

## 1. 使用前确认

### 1.1 系统要求

- 操作系统：Windows 10 2004 及以上版本，或 Windows 11。
- CPU 虚拟化：BIOS 已开启 Intel VT-x 或 AMD-V。
- Windows 功能：已启用“适用于 Linux 的 Windows 子系统”和“虚拟机平台”。
- 终端：CMD 或 Windows PowerShell。

### 1.2 项目目录

- 在 `ARM-2D-PC` 项目根目录执行所有命令。
- 项目可以放在任意磁盘路径，不需要固定到 D 盘。
- 不要手动修改或提交 `pc-env\runtime`，该目录由脚本自动生成。

## 2. 解压离线环境包

### 2.1 下载离线包

下载地址：[ARM-2D-PC GitHub 仓库](https://github.com/ZayVionx/ARM-2D-PC)

按顺序操作：

1. 打开下载地址。

   ![ARM-2D-PC 仓库页面](docs/images/offline-env-repo-page.png)

2. 滚动到页面底部，找到离线环境包。

   ![离线环境包位置](docs/images/offline-env-package-location.png)

3. 下载 `arm2d-pc-offline-env.zip`，放到 `ARM-2D-PC` 项目根目录。

### 2.2 解压离线包

在项目根目录打开 CMD 或 PowerShell，执行：

```bat
tar.exe -xf arm2d-pc-offline-env.zip -C .
```

### 2.3 检查解压结果

确认以下文件存在：

```text
pc-env\offline\wsl\wsl.2.7.8.0.x64.msi
pc-env\offline\wsl\arm2d-ubuntu-24.04.tar
```

## 3. 安装 WSL2 离线组件

### 3.1 进入离线组件目录

```bat
cd pc-env\offline\wsl
```

### 3.2 安装 WSL2

双击运行：

```text
wsl.2.7.8.0.x64.msi
```

安装过程保持默认选项。

### 3.3 重启电脑

MSI 安装完成后，重启 Windows。

## 4. 检查并导入 WSL 环境

### 4.1 回到项目根目录

重启后，在 `ARM-2D-PC` 项目根目录打开 CMD 或 PowerShell。

### 4.2 执行环境检查

```bat
make check
```

如果系统没有 `make` 命令，执行：

```bat
.\make.bat check
```

### 4.3 等待检查完成

首次执行会导入 WSL 发行版 `Arm2D-PC`，导入位置为：

```text
pc-env\runtime\wsl-distro
```

看到以下输出表示环境可用：

```text
WSL build environment OK.
```

如果脚本提示需要启用 Windows 功能或重启，按提示完成后重新执行 `make check`。

## 5. 编译并运行示例

### 5.1 清理旧产物

```bat
make clean
```

无 `make` 命令时执行：

```bat
.\make.bat clean
```

### 5.2 运行 ARM-2D 官方示例

```bat
make run 或者 make run example
```

无 `make` 命令时执行：

```bat
.\make.bat run 或者 .\make.bat run example
```

### 5.3 运行本项目 GUI 工程

```bat
make run gui
```

无 `make` 命令时执行：

```bat
.\make.bat run gui
```

## 6. 常用命令

| 操作 | 有 `make` 时 | 无 `make` 时 |
| --- | --- | --- |
| 检查环境 | `make check` | `.\make.bat check` |
| 编译官方示例 | `make build` | `.\make.bat build` |
| 运行官方示例 | `make run` | `.\make.bat run` |
| 编译 GUI 工程 | `make build gui` | `.\make.bat build gui` |
| 运行 GUI 工程 | `make run gui` | `.\make.bat run gui` |
| 清理编译产物 | `make clean` | `.\make.bat clean` |
| 清理后重新编译 | `make rebuild` | `.\make.bat rebuild` |
| 清理后重新编译 GUI 工程 | `make rebuild gui` | `.\make.bat rebuild gui` |

## 7. 运行结果

执行运行命令后：

- 终端输出编译日志和运行日志。
- SDL 窗口显示 ARM-2D 图形或 `gui` 工程界面。
- 关闭 SDL 窗口即可退出程序。

| 编译运行终端窗口 | ARM-2D 官方DEMO 仿真演示 |
| --- | --- |
| ![ARM-2D PC 示例窗口](docs/images/run-terminal.png) | ![ARM-2D UI 演示](docs/images/arm2d-sdl-demo.png) |

## 8. GUI 开发入口

### 8.1 编辑位置

本项目 GUI 代码位于：

```text
gui\gui_app
```

### 8.2 开发流程

1. 修改 `gui\gui_app` 下的界面、图层或动画代码。
2. 回到项目根目录。
3. 执行 `make run gui`。
4. 在 SDL 窗口检查界面效果。
5. 根据显示结果继续修改并重新运行。

### 8.3 移植边界

- `gui` 目录用于编写可复用的 ARM-2D UI 绘制逻辑。
- PC 仿真用于验证界面、图层和动画效果。
- 开发板显示驱动、输入设备和外设代码需要在目标硬件工程中单独适配。

## 9. 常见问题

### 9.1 MSI 安装失败或 WSL 无法启动

按顺序检查：

1. BIOS 是否已开启 CPU 虚拟化。
2. Windows 是否已启用“适用于 Linux 的 Windows 子系统”。
3. Windows 是否已启用“虚拟机平台”。
4. 是否已在安装 MSI 后重启电脑。
5. 是否已重新执行 `make check`。

### 9.2 提示 `make` 不是内部或外部命令

使用同名 `make.bat` 命令：

```bat
.\make.bat check
.\make.bat run
.\make.bat run gui
```

### 9.3 提示缺少 WSL 离线文件

重新执行离线包解压，并确认以下文件存在：

```text
pc-env\offline\wsl\wsl.2.7.8.0.x64.msi
pc-env\offline\wsl\arm2d-ubuntu-24.04.tar
```

### 9.4 SDL 窗口闪退或无画面

按顺序处理：

1. 关闭当前 SDL 窗口和终端。
2. 在项目根目录执行 `make clean`。
3. 重新执行 `make run` 或 `make run gui`。
4. 仍无画面时，更新显卡驱动后重试。

### 9.5 项目移动到其他磁盘后命令失败

按顺序处理：

1. 重新在项目根目录打开终端。
2. 使用本文档中的相对路径命令。
3. 重新执行 `make check`。
4. 再执行 `make run` 或 `make run gui`。
