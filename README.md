# qt-demo

Qt 5 + C++17 Widgets 演示工程：纯 `QPainter` 自绘的模拟时钟 + `QAbstractTableModel` / `QTableView` 任务队列，带一条可直接复用的 Windows CI 流水线。

## 技术点

| 能力 | 位置 |
|---|---|
| 纯 QPainter 自绘控件（渐变底盘、刻度、平滑秒针） | `clockwidget.cpp` |
| 自定义表格模型（`data` / `setData` / `beginInsertRows`） | `taskmodel.cpp` |
| 自定义 `QStyledItemDelegate` 画圆角进度条 | `mainwindow.cpp` |
| `QTimer` 驱动，增量 `dataChanged` 只重绘变化的格子 | `mainwindow.cpp` |
| QSS 深色主题、信号槽（含 lambda） | `mainwindow.cpp` |

## 本地构建

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j
./qtdemo
```

Windows 上把 `CMAKE_PREFIX_PATH` 指向 Qt 安装目录；如果 CMake 是 4.x 而用的是 Qt 5，加一个 `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`。

## Windows 免安装构建

推送到 `main` 自动触发 `.github/workflows/build-windows.yml`：

1. `windows-latest` + 自动探测最新 MSVC + Qt 5.15.2 `msvc2019_64`
2. CMake 配置与 Release 编译
3. `windeployqt` 收集全部运行时 DLL
4. **offscreen 启动自检**：进程必须存活 3 秒，证明依赖齐全
5. 打包上传 artifact，并作为 Release 附件发布

产物解压后双击 `qtdemo.exe` 即可运行，无需安装 Qt。

> 注：`windows-latest` 镜像已经是 Visual Studio 18 2026 与 CMake 4.5，所以流水线里不再写死旧的 `Visual Studio 17 2022` 生成器，改由 CMake 自动选择；PowerShell 会把 `-DX=3.5` 拆成两个参数，必须加引号。
