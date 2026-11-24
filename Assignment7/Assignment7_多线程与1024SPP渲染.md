# Assignment7：简单多线程与 1024 SPP 渲染

更新日期：2026-11-18。本次仅增加渲染并行调度、随机数管理及运行参数，
`Scene::castRay()`、材质、BVH 和采样公式保持原样。

## 结果

| 项目 | 本次实际值 |
| --- | --- |
| 场景 | 原 Cornell Box，原相机 |
| 分辨率 | 784×784 |
| SPP | 1024，共 629,407,744 次主光线采样 |
| 线程数 | 20 |
| CPU | Intel Core i5-14600K |
| 模式 | MSYS2 UCRT64 Release |
| 种子 | 10107，按像素行确定随机流 |
| 耗时 | **74.896 秒**，`steady_clock` 测量 Render，包含写图 |
| 输出检查 | 614,656/614,656 个像素为有限值 |

![1024 SPP 实际渲染结果](Assignment7_code/images/cornell_box_784x784_1024spp_20threads_20261118.png)

图片已实际查看：相比原有低 SPP 图，表面颗粒明显减少，墙面渐变和软阴影更平滑；
暗部仍可见少量采样噪声。PNG 是原始 PPM 的直接格式转换，没有去噪和后期修图。
原有 16/32 SPP 图片保留，新结果另存独立文件，没有覆盖它们。

## 怎么分线程

`Renderer.cpp` 使用 C++17 的 `std::thread`，不需要 OpenMP 或额外第三方并行库。

1. 建好场景和 BVH 后，创建工作线程。
2. 每个线程从原子计数器 `nextRow` 领取一个尚未渲染的行号。
3. 独立计算这一行各像素和 SPP，写入该行对应的 framebuffer 区域。
4. 完成行后领取下一行，直到全部完成。
5. 进度计数和终端输出加互斥锁，避免多线程交错输出。
6. 主线程 `join()` 所有工作线程，随后统一检查有限值并写图。

当前场景数据、网格、BVH、材质在这些调用中只读；每个像素只有一个线程写入。
线程创建/工作异常会让任务取消并在结束等待后报告错误，避免继续把失败结果作为成功图片。

## 为什么同时改了随机数生成器

原 `get_random_float()` 每次调用都创建 `random_device`、重新播种 `mt19937`，
路径追踪中调用极多，存在明显的额外开销。
现在生成器通过 `thread_local` 由每个线程单独持有并反复使用，没有多个线程争用一个引擎。
`get_random_float()` 仍生成 `[0,1)` 的均匀随机数，没有改变材质或光源采样的公式。

为便于比较，每一行根据总种子和行号重新设置随机种子；领取到同一行的线程无论是谁，
都使用相同随机流。因此同一程序、平台、分辨率、SPP 和种子下，线程调度不改变结果。
这不是跨编译器/硬件的逐位一致性承诺。

## 单线程与多线程对照

在相同的缓存随机数实现、Release、种子 10107 下，顺序执行：

| 分辨率 | SPP | 线程 | 耗时 |
| --- | --- | --- | --- |
| 256×256 | 64 | 1 | 5.889 秒 |
| 256×256 | 64 | 20 | 0.532 秒 |

两张 PPM 的 SHA-256 一致，即像素逐字节一致，耗时比约 **11.1 倍**。
这是短小场景的一次实测，会受调度、CPU 频率和系统负载影响，不是通用加速保证。

原 16 SPP 的 59 秒是你此前提供的历史记录，当时随机数实现不同。
因此不能用“旧耗时 ÷ 新耗时”把随机数优化与线程收益混成一个多线程加速数字。

## 如何复现

从 `Assignment7_code/` 的 PowerShell 执行：

```powershell
$env:PATH = 'C:/msys64/ucrt64/bin;' + $env:PATH
& 'C:/msys64/ucrt64/bin/cmake.exe' --preset ucrt-release
& 'C:/msys64/ucrt64/bin/cmake.exe' --build --preset ucrt-release
& 'C:/msys64/ucrt64/bin/ctest.exe' --preset ucrt-release

Push-Location ./build-ucrt-release
try {
    & ./RayTracing.exe --spp 1024 --threads 20 --seed 10107 --output ../images/cornell_box_1024spp_new.ppm
} finally {
    Pop-Location
}
```

输出路径请使用新文件名；程序允许覆盖指定输出文件。若机器逻辑处理器数量不同，
可用 `--threads 0` 自动选择，或使用较小的线程数降低系统负载。

小图验证与单线程对照示例（在构建目录中）：

```powershell
./RayTracing.exe --width 256 --height 256 --spp 64 --threads 1 --seed 10107 --output single.ppm
./RayTracing.exe --width 256 --height 256 --spp 64 --threads 20 --seed 10107 --output multi.ppm
Get-FileHash ./single.ppm, ./multi.ppm
```

默认运行仍为 784×784、128 SPP，线程数自动选择；`--help` 可查看所有参数。
SPP、线程数、分辨率、输出名和种子都无需通过修改源码设置。

## 验证与边界

- Debug 和 Release 干净配置、编译通过，CTest 各 2/2 通过。
- CTest 包含环境检查和 32×32、16 SPP 的 1/4 线程一致性测试。
- 额外完成 256×256、64 SPP 的 1/20 线程一致性检查。
- 零 SPP 被拒绝，完整 1024 SPP 渲染完成并查看结果。
- 未在课程 Ubuntu 虚拟机或线程竞态检测器下运行；测试不等于穷尽所有并发问题。
- 本次未改变几何、材质、曝光或像素中心采样，也未修复既有框架面积采样/PDF 边界。
  1024 SPP 可以降低噪声，不能修正估计器已有的偏差。
- 新 CTest 脚本已加入提交打包白名单，避免独立包缺少测试依赖。

原始日志位于 `Assignment7_code/build-ucrt-release/render-1024spp-20threads-20261118.log`；
结果参数、耗时和校验值已记录到 [images/results.json](Assignment7_code/images/results.json)。
