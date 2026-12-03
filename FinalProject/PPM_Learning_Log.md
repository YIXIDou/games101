# GAMES101 FinalProject · PPM 学习与问答记录

本文记录本次 FinalProject 学习过程中的问题、解答、公式推导和实现讨论，随本对话持续更新。

## 项目背景

- 选题：渲染方向的渐进式光子映射（Progressive Photon Mapping，PPM）。
- 代码基础：用户已将 Assignment7 的代码迁移至 [finalproject_code/](finalproject_code/)。
- 当前协作方式：由用户提出具体问题，围绕问题解释原理、推导公式或分析现有代码；需要实现或修改代码时，再按用户提出的范围推进。
- 创建日期：2026-11-24。

## 相关资料

以下路径均相对于本文所在目录。

| 资料 | 用途 |
| --- | --- |
| [progressive_photon_mapping.pdf](progressive_photon_mapping.pdf) | PPM 原论文 |
| [PPM论文导读.pdf](PPM论文导读.pdf) | 论文阅读辅助资料 |
| [Final_Project.pdf](Final_Project.pdf) | 课程项目说明 |
| [PPM_Project_Plan.md](PPM_Project_Plan.md) | 已有的分阶段实施方案 |
| [PPM_Implementation_Notes.md](PPM_Implementation_Notes.md) | 已有的实现笔记 |

本文侧重记录实际问答和理解过程；实施方案与实现笔记中的内容在讨论到时再引用、核对和补充。

## 记录约定

- 每个问题独立编号，记录讨论日期，并保留问题的原意。
- 先写核心结论，再按需要补充直观解释、公式推导和代码对应关系。
- 引用论文时注明章节、公式或 PDF 页码；涉及代码时注明文件和相关函数。
- 区分论文结论、解释性示例、实现建议和实际验证结果。尚未核对或验证的内容明确标记。
- 后续讨论修正已有结论时，同步修订对应条目，并简记修正原因。
- 仅记录实际发生的讨论和实验，不将计划写成已完成的成果。

## 问答索引

- [Q001 · 代码中的光源类型：点光源与面光源](#q001--代码中的光源类型点光源与面光源)
- [Q002 · 光子发射采样函数的归属与接口设计](#q002--光子发射采样函数的归属与接口设计)
- [Q003 · 复用 sampleLight 与物体表面采样](#q003--复用-samplelight-与物体表面采样)
- [Q004 · 面光源发射方向、余弦半球公式与接口检查](#q004--面光源发射方向余弦半球公式与接口检查)
- [Q005 · 逐步理解余弦半球采样代码](#q005--逐步理解余弦半球采样代码)
- [Q006 · 光子初始发射权重的计算](#q006--光子初始发射权重的计算)
- [Q007 · samplePhoton 的空值与边界条件](#q007--samplephoton-的空值与边界条件)
- [Q008 · 分阶段边界检查的代码示例](#q008--分阶段边界检查的代码示例)
- [Q009 · 添加公共 finite3 函数](#q009--添加公共-finite3-函数)
- [Q010 · OBJ 模型的导入与手写方法](#q010--obj-模型的导入与手写方法)
- [Q011 · OBJ 能否只有一个三角面](#q011--obj-能否只有一个三角面)

## 问答正文

### Q001 · 代码中的光源类型：点光源与面光源

日期：2026-11-24。

**问题：** 代码中有过关于光源类型的说明吗？比如什么是点光源，什么是面光源？

**核心结论：** 工程里有 `Light` 和 `AreaLight` 类，但没有系统解释这些概念的教学注释。当前 `main.cpp` 创建的 Cornell Box 光源，是具有发光材质的矩形三角网格，属于面光源；实际渲染走的是发光物体采样流程，未使用这两个类来创建或采样场景光源。

#### 概念区别

| 对比项 | 点光源（Point Light） | 面光源（Area Light） |
| --- | --- | --- |
| 几何模型 | 所有光从一个理想的、无尺寸的位置发出 | 光从具有非零面积的表面各处发出 |
| 直观例子 | 将足够小、足够远的灯泡近似为一个发光点 | 发光灯板、柔光箱、当前场景的顶灯 |
| 对固定着色点计算直接光 | 光源位置确定，入射方向随之确定 | 灯面不同位置对应不同入射方向，需要对灯面贡献积分 |
| 阴影 | 理想点光源在不透明物体后通常形成硬阴影 | 遮挡物可能只挡住部分灯面，因而能形成半影和软阴影 |
| 发射光子时选起点 | 固定在光源位置 | 在发光表面采样位置 |

面光源的“面”指发光表面，不要求是平面。发光球面也可以构成面光源。面积很小或离得很远的面光源也可能产生看起来很硬的阴影，因此软硬程度还取决于灯、遮挡物和接收面的相对尺寸与位置。

#### 当前代码中的对应位置

1. `finalproject_code/Light.hpp` 的 `Light` 类（第 9–16 行）只有 `position` 和 `intensity`，数据形式类似点光源描述，但没有定义点光源的光照计算或光子发射规则，也没有单独的 `PointLight` 类。不能仅凭类名认定已实现点光源渲染。
2. `finalproject_code/AreaLight.hpp` 的 `AreaLight` 类（第 11–33 行）增加了法线、两个面内向量和 `SamplePoint()`，表达面上取样的意图。当前场景没有实例化它，`castRay()` 也没有调用其采样函数。
3. `finalproject_code/main.cpp` 第 34 行创建非零自发光材质，第 42 行将它赋给 `light.obj`，第 49 行将该网格加入场景。`DIFFUSE` 描述反射类型；是否发光由材质的 `m_emission` 决定，不由 `DIFFUSE` 这个名字决定。
4. `finalproject_code/models/cornellbox/light.obj` 包含四个顶点和两个三角形，构成位于 `y = 548.7` 的矩形。这是当前实际使用的发光表面。
5. `finalproject_code/Material.hpp` 的构造函数保存发光值，`hasEmission()` 检查其是否非零（实际使用 `EPSILON` 阈值）。`Triangle.hpp` 中网格的 `hasEmit()` 将该检查传给场景。
6. `finalproject_code/Scene.cpp` 的 `sampleLight()`（第 18–42 行）遍历 `objects`，筛选发光物体，按面积选择物体后调用 `Sample()`。`castRay()` 第 95–132 行使用采样点、灯面法线和面积 PDF 计算直接光，说明这里采用面光源的面积积分。

当前可概括为：

```text
非零 emission 的材质 + 矩形网格
    → 加入 scene.objects
    → sampleLight() 在发光表面采样
    → castRay() 计算该样本的直接光贡献
```

注意：`sampleLight()` 每次只选灯面上的一个点，是用随机样本估计整个灯面的积分，并不是把面光源改成了点光源。

#### 与后续 PPM 的联系

沿用当前顶灯时，光子遍历需要先在灯面采样发射位置，再采样发射方向。理想点光源则使用固定发射位置，只采样方向。点光源的发射方向可以是各向均匀的，也可以具有方向分布；“点”本身只限定空间尺寸。

点光源没有可直接使用的灯面面积和面积 PDF，因此当前 `sampleLight()` 的面光源流程不能原封不动地处理理想点光源。

**依据与验证范围：** 本条依据当前源码和 `light.obj` 的静态检查；未修改代码，未通过渲染实验验证阴影表现。本条未引用 PPM 论文公式。

### Q002 · 光子发射采样函数的归属与接口设计

日期：2026-11-24。

**问题：** 准备写光子采样函数，应放在 Scene 还是 PPM？点光源和面光源应使用不同名字、同名重载，还是在一个函数中判断类型？

**建议结论：** 当前项目采用 `Scene::samplePhoton()` 作为统一的发射采样入口，PPM 调用它后负责传播和渐进统计。首版只实现现有面光源；以后确实需要点光源时，再增加类型对应的内部采样函数。函数归属、对外接口和内部类型分派是三个不同问题，可以组合设计。

#### 职责划分

| 位置 | 建议职责 |
| --- | --- |
| Scene | 从场景中的发光体选择一个光源，并生成带正确采样权重的初始发射样本 |
| 光源自身或内部辅助函数 | 针对具体光源采样位置、方向和发射权重 |
| PPM | 决定每轮发射次数，追踪光子反弹，记录落点，聚集并更新半径、计数和通量 |

这里的“光子采样”指从光源生成初始射线。如果指表面反弹方向采样，其分布属于材质/BSDF，追踪循环由 PPM 组织；若指查找命中点附近的光子，则属于光子查询结构或聚集流程。

#### 对外接口示意

以下仅为设计示意，未写入工程源码：

```cpp
#include <optional>

struct PhotonEmission {
    Ray ray;
    Vector3f weight; // 已计入选灯概率及位置/方向采样概率的发射权重
};

// 声明于 Scene 类中；无可采样光源时返回 std::nullopt。
std::optional<PhotonEmission> samplePhoton() const;
```

`ray` 同时包含起点和发射方向。只返回位置不能表达一次完整发射，只有射线而没有权重也不足以正确估算能量。使用 `optional` 可避免为了填充输出参数而要求当前没有默认构造函数的 `Ray` 支持默认构造。

统一接口意味着 PPM 不需要关心样本来自点光源还是面光源。在固定发射预算内，应使用覆盖全部有效光源及其发射方向的采样分布。样本未命中场景仍是一次已发射路径；无光源则应显式返回失败，不能无限重试。

#### 三种组织方式如何选择

| 方式 | 判断 |
| --- | --- |
| `samplePointPhoton(...)` 与 `sampleAreaPhoton(...)` | 初期适合，职责和差异直观；可以作为统一入口内部调用的辅助函数 |
| `samplePhoton(const PointLight&)` 与 `samplePhoton(const AreaLight&)` | 对已知具体类型的参数可用；C++ 普通重载按静态类型选择，不会因为 `Light*` 实际指向某个派生类就自动调用派生类重载 |
| 统一入口内按显式类型分支 | 只有少量类型时可用，应判断 `enum class LightType` 等类型标记，不判断变量名，也不使用字符串猜测类型 |
| `Light` 定义虚函数，由各派生光源覆盖 | 适合以后统一光源体系，通过基类指针实现运行时分派；当前不是起步必需的改造 |

这几个方案并非完全互斥：统一入口可以在内部用枚举分派到不同名函数，也可以选择光源后调用虚函数。第一版只有面光源时无需加入没有实际用途的点光源分支。

现有面光源存放在 `Scene::objects` 中，由发光材质识别；`Scene::lights` 是另一套当前未用于场景发光网格的容器。首版应沿用实际发光网格，不能只遍历空的 `lights`。后续统一接口时，需要明确几何发光表面与光源描述的关联，避免把同一灯注册和统计两遍。当前 `Light` 基类并不等于已实现的 `PointLight` 类。

#### 面光源发射的步骤和权重

1. 选择发光物体，记离散选择概率为 `pSelect`。
2. 在该物体表面采样位置，取得发射法线、自发光值和条件面积密度 `pArea`。
3. 在法线朝向的半球内做余弦加权方向采样，记密度为 `pDir`，并把局部方向变换到世界空间。
4. 起点向发射侧偏移少量以减少自相交，构造射线并返回权重。

对于均匀漫发射、单面面积灯：

$$
w_{\mathrm{area}}=\frac{L_e\max(0,n\cdot\omega)}{p_{\mathrm{select}}p_Ap_\Omega}.
$$

若方向按余弦半球分布采样，则 `pDir = cos(theta) / pi`。只有一个面积为 A、表面发光值均匀的灯，且均匀面积采样时，权重简化为 `pi * A * Le`。

作为未来点光源扩展的对照，固定位置、各向同性的点光源可均匀采样球面，`pDir = 1 / (4*pi)`，权重为 `I / (pSelect * pDir)`，单灯时为 `4*pi*I`。其中 I 是辐射强度，Le 是面光源的辐亮度，两者不是可直接互换的物理量。点光源固定位置是离散/奇异位置采样，不能硬套面光源的面积 PDF。

本项目建议保留上述未除以光子数的发射权重，在最终估计时统一除以累计发射路径数；不要在两处重复归一化。

**复用现有函数的边界：** `Scene::sampleLight()` 只采样发光表面位置，还没有生成发射方向。当前它返回的是被选物体 `Sample()` 给出的条件面积密度；扩展为多灯发射时，必须再计入选灯概率，或明确改为返回已包含选灯概率的联合面积密度，不能漏乘或乘两次。首版单灯的选择概率为 1。

**依据与验证范围：** 依据当前 `PPM.hpp`、`PPM.cpp`、`Scene.hpp`、`Scene.cpp`、`Light.hpp`、`AreaLight.hpp`、`Ray.hpp` 及采样调用链的静态检查，给出针对本项目的设计建议。尚未实现、编译或验证该接口；公式是采样权重说明，本条未引用论文公式编号。

### Q003 · 复用 sampleLight 与物体表面采样

日期：2026-11-26。

**问题：** 原来的 `Scene::sampleLight()` 应如何复用？它是否直接使用 `Sphere::Sample()`，该采样能否复用于光子发射？

**核心结论：** 可以复用“选择发光物体并采样表面位置”这一层，但当前 Cornell Box 顶灯实际调用的是网格采样，不是球面采样。已有表面采样不包含光子的出射方向，还须补上方向采样和发射权重。

#### 实际调用链与虚函数

`Scene.cpp` 当前第 38 行为 `objects[k]->Sample(pos, pdf)`。`objects` 中保存 `Object*`，而 `Object.hpp` 第 26 行将 `Sample()` 声明为纯虚函数，因此实际调用由对象的运行时类型决定。这与 Q002 中普通函数重载按静态类型选择的情况不同。

当前 `main.cpp` 中光源是 `MeshTriangle light_`，调用链为：

```text
Scene::sampleLight()
  → MeshTriangle::Sample()          // Triangle.hpp，第 207 行
  → BVHAccel::Sample()              // 在网格中按三角形面积选取
  → Triangle::Sample()              // 在选定三角形内均匀采样位置
```

只有将具有发光材质的 `Sphere` 加入场景并选中它时，才会调用 `Sphere::Sample()`。发光球面属于面光源，不是理想点光源；其半径设为零也不能保留现有面积采样公式。

#### 推荐的复用边界

`Scene::samplePhoton()` 可以先调用 `sampleLight()`，取得：

- `pos.coords`：灯面上的发射位置；
- `pos.normal`：该位置的表面法线；
- `pos.emit`：发光值；
- `pdf`：当前实现给出的被选物体内部的条件面积密度。

然后以法线为轴采样朝外的余弦半球方向，构造略微偏离表面的射线，并按 Q002 的公式计算发射权重。无需在 PPM 中重新写一遍选灯或三角形取点逻辑。

```text
samplePhoton()
  ├─ sampleLight()：选择光源、取得表面位置及其属性
  ├─ 余弦半球采样：生成发射方向及方向 PDF
  └─ 计算权重、构造发射射线
```

`sampleLight()` 应继续承担位置采样，保留给当前路径追踪的直接光估计使用；不要在其中混入只有光子发射才需要的方向和光子状态。

沿用当前单灯时，选灯概率为 1。以后多灯时，位置的联合密度是 `pSelect * pArea`。如果调整 `sampleLight()` 为统一返回联合密度，要同步核对路径追踪的 `castRay()` 调用，避免两处对 PDF 含义的理解不同。无灯或总发光面积为零时，应显式返回失败；现有 `void` 接口没有完整表达这一点。

#### Sphere::Sample 的独立问题

本次静态检查发现 `Sphere.hpp` 第 96–101 行使用：

```cpp
theta = 2 * pi * U;
phi   = pi * V;
// 构造 (cos(phi), sin(phi)*cos(theta), sin(phi)*sin(theta))
pdf   = 1 / area;
```

其中 U、V 独立均匀分布于 [0,1)。均匀取极角 `phi` 不会产生均匀球面分布：球面面积元包含 `sin(phi)`，上述方法会使样本偏向两极，因此实际采样分布与所报告的 `1 / area` 不一致。若以后使用球形灯，需要先修正位置采样。

均匀球面位置采样可令：

$$
c=1-2U,\qquad s=\sqrt{\max(0,1-c^2)},\qquad\theta=2\pi V,
$$

$$
d=(c,s\cos\theta,s\sin\theta),\qquad x=\mathrm{center}+r d.
$$

这里 d 是球面的单位法线/径向方向，不是该球面点唯一的光子发射方向。对漫发射球形灯，仍需围绕 d 另采样一个向外的余弦半球方向。当前矩形网格灯不经过 `Sphere::Sample()`，不受该球面采样问题直接影响。

此外，当前 `Triangle::Sample()` 本身没有写入 `pos.emit`，网格包装层 `MeshTriangle::Sample()` 会补上。若以后直接将单个发光 `Triangle` 放进 `objects`，还需统一补齐发光值输出，不能仅凭通用接口假设所有字段都已填好。

**依据与验证范围：** 已静态核对 `Object.hpp`、`Scene.cpp`、`main.cpp`、`Triangle.hpp`、`BVH.cpp` 和 `Sphere.hpp`。球面分布结论依据球面面积元推导；本次仅更新学习文档，没有修改源代码或执行渲染实验。

### Q004 · 面光源发射方向、余弦半球公式与接口检查

日期：2026-11-26。

**问题：** 取得灯面上的位置后，下一步是否应确定光子发射方向？如何实现，公式是什么，当前接口是否缺少内容？

**核心结论：** 是。对于当前按单面漫发射建模的面积灯，推荐在采样位置的几何法线朝向的半球内，按余弦分布生成方向。方向是采样产生的，而不是直接令其等于法线。现有 `Intersection` 已携带所需的位置、法线和发光值；`PhotonEmission` 的射线和发射权重足以交给 PPM，但当前构造方式、采样失败处理及 PDF 约定还需完善。

#### 分布与公式

设单位法线为 n，朝外发射的单位方向为 omega，theta 是两者夹角。单面灯只向 `dot(n, omega) >= 0` 的半球发射。均匀漫发射灯的辐亮度 Le 不随发射方向变化，但微小面积对某方向的发射通量仍包含投影余弦：

$$
d\Phi=L_e\cos\theta\,dA\,d\omega.
$$

为匹配这个因子，选择相对于立体角的方向密度：

$$
p_\Omega(\omega)=\frac{\max(0,n\cdot\omega)}{\pi}.
$$

这是重要性采样的选择；均匀半球采样同样可以使用，只要按其实际密度 `1/(2*pi)` 计算权重。不能用一种分布生成方向、再用另一种分布的 PDF 补偿。

在局部坐标系中令法线为 +z。取独立随机数 `u1,u2`，均匀分布在 [0,1)：

$$
r=\sqrt{u_1},\quad \phi=2\pi u_2,\quad
\omega_\mathrm{local}=(r\cos\phi,r\sin\phi,\sqrt{1-u_1}).
$$

相应地 `cos(theta) = sqrt(1-u1)`。其来源可以理解为：先在单位圆盘上均匀采样 `(r*cos(phi), r*sin(phi))`，再抬升到单位上半球。也可用角度密度推导：立体角面积元是 `sin(theta) dtheta dphi`，所以 `p(theta)=2*cos(theta)*sin(theta)`，累积分布 `F(theta)=sin(theta)^2`，反演即得上述结果。角度参数的密度与相对于立体角的密度应区分。

建立与 n 垂直的单位切向量 t 和 b，并保证三者正交，则世界空间方向为：

$$
\omega=\omega_x t+\omega_y b+\omega_z n.
$$

不能直接将局部方向当成世界空间方向，否则所有灯都会朝世界 +z 发射。

参考：[PBRT 第四版，A.5.3 Cosine-Weighted Hemisphere Sampling](https://www.pbr-book.org/4ed/Sampling_Algorithms/Sampling_Multidimensional_Functions#Cosine-WeightedHemisphereSampling)。上述角度反演与发射权重的整理为本条推导。

#### 与工程类型相容的辅助函数示意

以下仅为讲解示例，未写入或编译工程；前置条件是输入法线非零且有限。可作为通用采样辅助函数，以便以后与 BSDF 采样共享，现阶段不必改动现有路径追踪材质。

```cpp
Vector3f sampleCosineHemisphere(const Vector3f& normal, float& pdfDir)
{
    const Vector3f n = normalize(normal);
    const float u1 = get_random_float();
    const float u2 = get_random_float();
    const float r = std::sqrt(u1);
    const float phi = 2.0f * M_PI * u2;

    const Vector3f local(r * std::cos(phi), r * std::sin(phi),
                         std::sqrt(std::max(0.0f, 1.0f - u1)));

    const Vector3f helper = std::fabs(n.x) > 0.9f
        ? Vector3f(0, 1, 0) : Vector3f(1, 0, 0);
    const Vector3f t = normalize(crossProduct(helper, n));
    const Vector3f b = crossProduct(n, t);

    const Vector3f direction = normalize(
        local.x * t + local.y * b + local.z * n);
    pdfDir = std::max(0.0f, dotProduct(n, direction)) / M_PI;
    return direction;
}
```

选择一个不接近平行于 n 的辅助轴，可避免叉积接近零。具体朝哪条切线作为 t 不影响此旋转对称分布。也可使用现有 `Material::toWorld()` 的正交基构造思路，但该函数当前是私有成员，不能直接从 Scene 调用。

#### 发射权重与方向 PDF 的关系

方向采样完成后：

$$
w=\frac{L_e\cos\theta}{p_\mathrm{select}p_Ap_\Omega}
=\frac{\pi L_e}{p_\mathrm{select}p_A}.
$$

当前单灯、均匀面积采样下 `pSelect=1`、`pArea=1/A`，因此 `w=pi*A*Le`。这个简化依赖本条采用的余弦方向分布；若改为均匀半球，权重会保留余弦。发射权重暂不除以光子数，最终密度估计统一归一化。

#### 当前接口的具体检查

| 当前位置 | 结论或建议 |
| --- | --- |
| `Scene.cpp` 中 `samplePhoton()` | 已调用 `sampleLight()`，但尚未实现方向和权重，且始终返回 `nullopt` |
| `float pdf;` | 建议先初始化为零，并检查有限且大于零；现有 `sampleLight()` 在无灯时不写入该变量 |
| `Intersection pos` | 网格表面采样已提供 coords、normal、emit；还需检查法线可归一化。该流程不保证填充 m、obj 或 happened，不能据此判断成功或调用 `pos.m->sample()` |
| `PhotonEmission` | ray 和 weight 已足够；若 weight 已含概率补偿，无需强制把面积 PDF 和方向 PDF 再返回给 PPM。调试时可临时记录它们 |
| `PhotonEmission();` | 当前只有声明，未发现定义。当前 `PhotonEmission photon_emission;` 会需要该构造函数；若简单补上空函数体，Ray 成员又无法默认构造 |
| 构造样本 | 可移除显式默认构造声明，让结构体作为聚合类型，用 `PhotonEmission{Ray(origin, direction), weight}` 直接初始化；或提供显式接收 Ray 和权重的构造函数 |
| `sampleLight()` | 为完整表示失败，后续可返回 bool；扩展到多灯时，还要返回或纳入选灯概率，并使所有调用者对 PDF 含义保持一致 |
| `Material::sample()/pdf()` | 当前是均匀半球采样及 `1/(2*pi)`，不是余弦半球；可以保留原有实现，新增独立发射方向辅助函数 |
| `get_random_float()` | 当前每次重新创建随机引擎；小规模理解公式时可先用，批量光子追踪前宜复用可设种子的引擎，便于性能和复现 |

射线起点建议使用 `pos.coords + epsilon * n`，其中 epsilon 按场景尺度设置；当前 Cornell Box 可先沿用已有局部偏移量的量级，不据此更改全局 EPSILON。法线需要指向希望发射的一侧。整个函数的流程应为：位置采样成功检查 → 法线归一化 → 方向采样 → 权重 → 构造并返回样本。

#### 可采用的自检

- 每个方向的长度约为 1，且 `dot(n, direction) >= 0`（允许浮点误差）。
- 对大量方向，`dot(n, direction)` 的平均值应接近 `2/3`；均匀半球的对应值为 `1/2`。
- 更换 n 后，分布应随灯面旋转；当前顶灯应向房间内部发射。
- 单个均匀灯的每次发射权重应接近 `pi*A*Le`。

**依据与验证范围：** 依据当前 Scene、Material、Intersection、Ray 和随机数接口的静态检查，并核对 PBRT 的余弦半球采样说明。本次仅更新学习文档，未修改源码，示例未编译，未执行统计或渲染测试。

### Q005 · 逐步理解余弦半球采样代码

日期：2026-11-26。

**问题：** 希望更详细地解释 Q004 中的采样代码，不理解它是如何实现的。

**先明确对象：** `sampleLight()` 已经确定真实灯面上的发射位置 `pos.coords`。本段采样只生成方向，不改变该位置。辅助圆盘和单位半球都处于方向空间：把方向的起点临时放在原点，向量端点放在单位球面上，就能用球面上的点表示单位方向。这个圆盘不是再次采样灯面的几何位置。

#### 第一步：先用容易处理的朝向

先假设法线是局部坐标系的 +z，即 `(0,0,1)`。目标是产生满足 `x*x+y*y+z*z=1` 且 `z>=0` 的方向，并使其遵循余弦分布。之后再将整个方向坐标系旋转到真实法线，而不是直接使用世界 +z。

`normalize(normal)` 保留输入法线朝向并将长度设为 1。这样才能把 `dot(n,direction)` 解释为夹角余弦。

#### 第二步：两个均匀随机数分别控制什么

```cpp
const float u1 = get_random_float();
const float u2 = get_random_float();
const float r = std::sqrt(u1);
const float phi = 2.0f * M_PI * u2;
```

`u2` 控制绕法线转到哪个方位：0、0.25、0.5、0.75 分别对应 0°、90°、180°、270°。`u1` 先用于圆盘半径，随后也决定方向偏离法线的程度；不能简单地将它理解为均匀的倾角。

#### 第三步：为什么半径需要开平方

单位圆盘的面积是 pi，半径不超过 r 的内部圆面积是 `pi*r*r`。若位置在圆盘上按面积均匀分布，则落在内部圆的概率应为面积比：

$$
P(R\le r)=\frac{\pi r^2}{\pi}=r^2.
$$

例如半径 0.5 的内圆只占总面积的 25%，所以只能分配 25% 的样本。令均匀随机数 `u1=r*r`，反解得到 `r=sqrt(u1)`。如果直接用 `r=u1`，会把 50% 的样本分配给只有 25% 面积的内圆，导致中心过密。

再用极坐标：

$$
x=r\cos\phi,\qquad y=r\sin\phi,
$$

就得到均匀落在单位圆盘里的二维点。

#### 第四步：为什么 z 是 sqrt(1-u1)

要把圆盘点抬升到单位球面，同时保留 x、y，必须满足：

$$
z=\sqrt{1-x^2-y^2}=\sqrt{1-r^2}=\sqrt{1-u_1}.
$$

取正根表示只取上半球。`std::max(0.0f, ...)` 是为避免舍入误差令开方输入略小于零。

- `u1` 接近 0：r 接近 0，z 接近 1，方向接近法线。
- `u1` 接近 1：r 接近 1，z 接近 0，方向接近沿灯面掠射。

到这里所得的三元组已经是局部单位方向，起点仍不是灯面位置，而是方向空间的原点。

#### 第五步：为什么得到余弦分布

球面小片向 xy 平面投影，其面积满足：

$$
dA_\mathrm{disk}=\cos\theta\,dA_\mathrm{sphere}.
$$

单位球的面积元等于立体角元 `dOmega`，圆盘均匀密度为 `1/pi`，因此：

$$
dP=\frac{dA_\mathrm{disk}}{\pi}
=\frac{\cos\theta}{\pi}d\Omega.
$$

所以最终方向相对于立体角的 PDF 为 `cos(theta)/pi`。球顶附近的球面片投影面积较大，分到的概率较高；地平线附近的同面积球面片投影被压缩，分到的概率较低。比较的是相同立体角/球面面积，不是只比较不同纬圈上的点数。

这与 Q004 的角度反演是同一个分布的两种解释。此处为圆盘投影的推导，参考方法见 Q004 所列 PBRT 链接。

#### 第六步：t、b、n 是一套朝向真实灯面的坐标轴

```cpp
const Vector3f helper = std::fabs(n.x) > 0.9f
    ? Vector3f(0, 1, 0) : Vector3f(1, 0, 0);
const Vector3f t = normalize(crossProduct(helper, n));
const Vector3f b = crossProduct(n, t);
```

叉积产生同时垂直于两个输入的向量。若 helper 与 n 平行，叉积为零，无法归一化；接近平行也会使计算不稳定。因此在 n 很靠近 x 轴时改用 y 轴作为辅助轴，否则使用 x 轴。阈值 0.9 是为避免接近平行的工程选择，不是余弦分布公式的一部分。

最终 t、b、n 是一组正交单位轴，分别担任局部 x、y、z 轴在世界空间中的朝向。它们无需写回灯面，也不改变场景几何。

```cpp
direction = normalize(local.x * t + local.y * b + local.z * n);
```

含义是沿 t 走 local.x、沿 b 走 local.y、沿 n 走 local.z。正交变换保持长度和夹角，所以变换后仍是同样的半球分布，只是朝向改变。最后再归一化主要用于消除浮点误差，数学上精确正交的情况下并不需要。

#### 一组贯穿计算的数值

固定 `u1=0.25`、`u2=0.125`：

$$
r=0.5,\quad\phi=\pi/4,\quad
\omega_\mathrm{local}\approx(0.353553,0.353553,0.866025).
$$

长度为 1，与局部法线夹角 30°。对于朝下的顶灯 `n=(0,-1,0)`，上述代码选择 helper=(1,0,0)，从而得到：

$$
t=(0,0,-1),\qquad b=(1,0,0).
$$

最终方向为：

$$
\omega=0.353553t+0.353553b+0.866025n
\approx(0.353553,-0.866025,-0.353553).
$$

其 y 分量为负，确实朝下发射；与朝下法线的夹角仍为 30°。代码最后计算 `pdfDir=dot(n,direction)/pi`，约为 0.275664，单位是每球面度。它是密度，不是“恰好采中这个方向的概率”，用于后续采样权重补偿。

#### 与实际射线的衔接

生成的 direction 只负责朝向。最后才将它放回真实发射位置，构造 `Ray(pos.coords + epsilon*n, direction)`。因此位置采样与方向采样在概念上独立，在发射权重中通过各自 PDF 相乘。

**验证范围：** 本次添加分步几何示意，并用 Node 对三个步骤的事件回调和生成坐标进行了离线检查，未发现非有限坐标；对 u1 的 10,000 个均匀中点做数值积分，平均余弦约为 0.666666727，与 2/3 相符。这是公式的数值检查，不是实际渲染器随机采样测试，也未做浏览器视觉验收。本次未修改工程源码。

### Q006 · 光子初始发射权重的计算

日期：2026-11-26。

**问题：** 生成发射位置和方向后，接下来光子的权重如何计算？

**核心结论：** 单面面积灯的初始发射权重为 `Le*cosTheta/(pSelect*pArea*pDir)`。当前仅有一盏灯，沿用均匀面积采样和余弦半球方向采样时，可简化为 `pos.emit * (pi / pdfArea)`，等于 `pi*A*Le`。按照本文前面的约定，初始权重不除以光子数，最终密度估计统一除以累计发射路径数。

#### 权重所代表的量

这里的光子是用于数值积分的路径样本，并非真实世界的单个量子光子。`weight` 是已经做采样概率补偿的 RGB 通量权重，会随后续反弹继续更新。此时还没有接收表面，不应乘接收表面的 BRDF，也不应乘灯材质的反射率 Kd。

对于一盏面积灯，其发射通量是：

$$
\Phi=\int_A\int_{\Omega^+}L_e(x,\omega)\cos\theta\,d\omega\,dA.
$$

多灯时对所有灯求和。采样一条路径分为：以离散概率 pSelect 选灯，在灯面按条件面积密度 pArea 选位置，再按条件方向密度 pDir 选方向。因此联合采样密度为三者之积：

$$
q=p_\mathrm{select}p_Ap_\Omega.
$$

蒙特卡洛样本应返回被积函数除以采样密度：

$$
w=\frac{L_e(x,\omega)\max(0,n\cdot\omega)}{p_\mathrm{select}p_Ap_\Omega}.
$$

概率补偿用于使采得少的区域仍能代表应有的贡献。各个样本权重的平均值估计总发射通量；不是把所有样本权重直接相加而不归一化。

参考：[PBRT 第三版 §16.2，SPPM 的光子发射初始化](https://www.pbr-book.org/3ed-2018/Light_Transport_III_Bidirectional_Methods/Stochastic_Progressive_Photon_Mapping)。其初始 beta 同样包含发射辐亮度、发射余弦和选灯/位置/方向 PDF；这里仅引用其通用发射权重，不将 SPPM 的相机采样流程当作本项目原版 PPM 的实现要求。

#### 对应当前变量

| 公式 | 当前变量或来源 |
| --- | --- |
| Le | `pos.emit`，线性 RGB 发光值 |
| n | `normalize(pos.normal)` |
| omega | 已采样的单位 `direction` |
| cosTheta | `max(0, dotProduct(n, direction))` |
| pSelect | 当前单灯为 1；多灯时由选择策略给出 |
| pArea | 当前 `sampleLight(pos,pdf)` 返回的 `pdf`，被选物体的条件面积密度 |
| pDir | `sampleCosineHemisphere()` 输出的 `pdfDir`，相对于立体角的密度 |

局部代码示意如下。前置条件为位置采样成功、法线和方向有效，且所用概率与实际采样一致；这不是完整替换函数：

```cpp
const Vector3f n = normalize(pos.normal);
const float cosTheta = std::max(0.0f, dotProduct(n, direction));
const float pSelect = 1.0f; // 仅适用于当前单灯

if (!(pdf > 0.0f) || !std::isfinite(pdf) ||
    !(pdfDir > 0.0f) || !std::isfinite(pdfDir)) {
    return std::nullopt;
}

Vector3f weight = pos.emit *
    (cosTheta / (pSelect * pdf * pdfDir));
```

无灯/面积密度失败的检查应在实际函数中放在方向采样前，避免把默认零法线送去归一化。后续还应按需要检查最终权重有限。不要为了避免除零任意把 PDF 改成一个下限，这会改变估计量。

#### 余弦采样为什么让权重与方向无关

上一问实现的分布为 `pDir=cosTheta/pi`，因此：

$$
w=\frac{L_e\cos\theta}{p_\mathrm{select}p_A(\cos\theta/\pi)}
=\frac{\pi L_e}{p_\mathrm{select}p_A}.
$$

对于恰好在半球边界上、零密度的方向，可使用该简化式理解连续极限，避免计算 0/0；通用实现也可以显式处理零 PDF。

当前单灯可以写为：

```cpp
Vector3f weight = pos.emit * (M_PI / pdf);
```

如果 pArea=1/A，则 `weight=pi*A*Le`。不必为得到 A 再手动读取网格面积，正确的位置 PDF 已经包含了这个信息。若有多灯，而 pdf 仍是条件面积密度，应写为 `pi*Le/(pSelect*pdf)`；若接口已改成联合面积密度，就不再乘一次 pSelect。

方向权重相同不意味着各方向的发射功率相同：余弦因子已经体现在方向被采到的频率中。向法线附近的相同立体角区域会发射更多样本。

#### 数值例子和归一化约定

假设单个均匀灯面积 A=2，发光值 Le=(10,8,6)，那么每次发射权重为 `(20*pi,16*pi,12*pi)`。不管这次方向的 cosTheta 是 1 还是 0.5，只要使用相应的余弦方向 PDF，结果相同。

若发射 N 条路径，约定使用上述未除以 N 的权重，在最终 PPM 密度估计 `tau/(pi*R^2*N_emitted)` 中归一化。N_emitted 是累计发射路径数，包含未命中场景的路径，不是落点数，也不是当前查询半径内的光子数。此时不要在 samplePhoton 中先除以每轮发射数。

发射阶段也不额外乘 `1/distance^2`：自由空间传播导致落点随距离分散，照度的几何衰减由路径分布和密度估计体现；这里尚未选择某个固定接收点。

#### 本次源码中与样本有效性有关的待完成项

- `sampleCosineHemisphere()` 的头文件声明是 Scene 的 const 成员，但 cpp 当前定义为自由函数。按现有声明，应定义为 `Vector3f Scene::sampleCosineHemisphere(...) const`。
- 该方向函数最后缺少 `return direction;`，否则调用者不能获得有效返回向量。
- `pos.coords + EPSILON * 5` 会通过 Vector3f 的标量构造函数给 x、y、z 同时加相同数值，不是沿法线偏移；应采用 `pos.coords + epsilon*n`，epsilon 依据场景尺度选择。
- `if (true)` 是当前永远返回 nullopt 的占位条件，完成后需改成真实失败条件。
- PhotonEmission 已改为显式接收 Ray 的构造函数，先前记录的默认构造问题已由当前修改解决，不再作为待修复项。

**依据与验证范围：** 已重新读取当前 Scene.cpp、Scene.hpp、Vector.hpp、BVH 采样与灯面模型，并核对 PBRT 发射权重公式。本次只更新学习文档，未修改源码、编译或执行光子追踪。上述待完成项来自静态检查。

### Q007 · samplePhoton 的空值与边界条件

日期：2026-11-26。

**问题：** 光子发射采样函数什么时候应返回空值，边界条件是什么？

**接口含义：** `std::nullopt` 表示此次调用没有提供一个可用于后续追踪的发射样本。应区分正常无贡献事件与输入/数值错误；后者需要诊断，不能无限返回空值掩盖错误。发射后的射线未命中场景，不属于发射采样失败。

#### 按计算阶段设置边界检查

| 阶段 | 要求 | 不满足时的处理 |
| --- | --- | --- |
| 可采样光源 | 至少有一个可用面积发光体，面积有限且大于零，总采样面积有限且大于零 | 没有可用光源时返回空值并让调用方停止/报告配置；无效几何应定位和修正 |
| 表面采样 | 明确成功；位置、法线、发光值都有限 | 返回空值并诊断损坏的采样输出 |
| 面积 PDF | 有限且大于零，与实际采样分布一致 | 返回空值；成功标记失败时不能继续做方向采样 |
| 法线 | 分量有限，长度有限且大于零 | 先返回空值，不能先归一化再检查 |
| 发射方向 | 分量有限、非零，生成后长度应约为 1 | 返回空值并定位方向采样问题 |
| 单面发射 | `dot(n,direction)>0` | 负值是采样或朝向问题；恰好零的切向样本在通用公式中会出现零方向密度，可返回空值作为零贡献事件 |
| 方向 PDF | 有限且大于零，与当前余弦采样一致 | 返回空值或对精确边界采用已推导的连续极限，不能直接除零 |
| 发射权重 | 所有 RGB 分量有限且非负 | NaN、无穷或负值属于不合法发光输入、溢出或计算问题，应返回失败并诊断 |
| 偏移后的起点 | 分量有限，偏移尺度有限且合理 | 无效时返回失败并诊断配置 |

这里的“有限”排除 NaN 和正负无穷。向量检查应逐分量判断，不能把只适用于标量的 `std::isfinite()` 直接用于当前 Vector3f 类型。

#### 为什么不能只在最后写一个 if

当前代码先执行 `sampleCosineHemisphere(pos.normal,pdfDir)`，之后才有占位的 `if(true)`。无灯时 `sampleLight()` 可能不写入 pos，默认法线是零；方向函数会归一化零向量，此时已产生无效计算。因此流程应为：

```text
确认有可采样面积光源
  → 表面采样
  → 检查位置、面积 PDF、法线、发光值
  → 法线归一化并采样方向
  → 检查方向、半球和方向 PDF
  → 计算权重及偏移起点
  → 检查最终数值并返回样本
```

不必对所有对象在每次发射时重新完整校验；可以在场景准备阶段建立经过校验的光源列表。当前课程项目先显式检查也可，关键是不能先调用无效几何的 Sample 再期待 optional 避免其内部除零或无效访问。

局部检查示意如下，仅为讲解，不是完整实现：

```cpp
auto finite3 = [](const Vector3f& v) {
    return std::isfinite(v.x) && std::isfinite(v.y)
        && std::isfinite(v.z);
};

// 紧跟在成功的表面采样之后，方向采样之前。
if (!(pdf > 0.0f) || !std::isfinite(pdf) ||
    !finite3(pos.coords) || !finite3(pos.normal) ||
    !finite3(pos.emit)) {
    return std::nullopt;
}

const float normalLength2 = dotProduct(pos.normal, pos.normal);
if (!(normalLength2 > 0.0f) || !std::isfinite(normalLength2)) {
    return std::nullopt;
}
```

上述局部检查还不包含光源面积的前置校验、负发光值检查及后续方向/权重检查，不能单独当作完整验证。

#### 当前 sampleLight 接口的限制

`sampleLight()` 返回 void，当前无灯时不会明确报告失败，也不保证写入全部输出。应在入口先重置输出，检查候选发光面积，在没有合法候选时停止。以后可将其改为返回 bool 或 optional，表达“位置采样是否成功”，并同步调整 castRay 的调用。

只把 samplePhoton 的 `pdf` 初始化为零，可以帮助识别没有被写入的输出，却不能防止 sampleLight 内部对零面积发光体调用 Sample 后先发生除零；面积有效性需要在进入该几何采样之前保证。

不要用 `pos.happened` 判断成功：当前 MeshTriangle 的 Sample 路径没有将它设为 true。`pos.m` 和 `pos.obj` 同样不保证填充，它们为空不能直接作为当前表面样本失败的判据。

#### 不应误判为无效的情况

- 有效光子发射后没有撞到任何物体：samplePhoton 应照常返回样本，由 PPM 在传播阶段结束该路径，仍计入累计发射路径数。
- 光子撞到黑色表面、俄罗斯轮盘赌终止或达到深度上限：属于后续路径终止，不是初始发射失败。
- 发射权重某个通道为零：红灯可以有绿色、蓝色分量为零，不能要求所有分量都严格大于零。
- 合法采样得到全黑发光值/零权重：可返回零权重样本让调用方跳过追踪，也可以约定为空值优化，但不能将它们筛掉后只按非零样本数归一化。纯零发光物体通常已被当前 hasEmit 排除；这一条也适用于未来空间变化发光纹理。
- PDF 很小但有限且大于零：不应直接设定 `pdf<1e-6` 为失败条件。小概率区域仍有贡献，且余弦采样中的余弦能在权重中抵消。
- 面积 PDF 大于 1：密度不是离散概率，面积小于 1 的灯可有 `1/A>1`；不能按“必须不超过 1”拒绝。

#### 空值与发射预算的约定

正常有效发射即使未命中也计入 N_emitted。若将某些合法但零贡献的抽样事件表示为空值，它仍占固定蒙特卡洛抽样预算；不能不断重采样，直到凑够 N 个有贡献样本，并仍用原 PDF 和 N 归一化。那样实际改成了条件采样。

无灯、非法几何、NaN 或实现缺陷与正常零贡献不同。应报告并修正/停止，不能单纯把它们都算成零贡献而宣称估计仍然正确。当前 optional 没有携带失败原因，调试时可用断言或诊断信息区分；未来有需要再扩展返回状态，无需立即增加复杂接口。

**当前代码状态与验证范围：** 静态复核显示 `if(true)` 仍使 samplePhoton 总是返回空值；方向辅助函数的成员定义与返回值问题也仍存在，尚不能通过追踪验证上述流程。本次只更新学习文档，未修改源码或运行构建/渲染测试。

### Q008 · 分阶段边界检查的代码示例

日期：2026-11-26。

**问题：** 希望给出检查条件如何编写的具体示例。

**范围：** 下面示例针对当前单个均匀网格面光源、均匀面积取点与余弦半球发射。保持 `sampleLight()` 现有 void 接口，不直接改写工程源码。多灯不是非法场景；本示例明确限制只支持一盏灯，避免沿用 `pi*Le/pdf` 而漏掉多灯的选择概率。零发光通道与全零权重允许通过。

```cpp
std::optional<PhotonEmission> Scene::samplePhoton() const
{
    const auto finite3 = [](const Vector3f& v) {
        return std::isfinite(v.x) && std::isfinite(v.y)
            && std::isfinite(v.z);
    };

    // 1. 在进入几何 Sample() 前检查发光体面积。
    int lightCount = 0;
    float totalArea = 0.0f;
    for (Object* object : objects) {
        if (object == nullptr) {
            return std::nullopt;
        }
        if (!object->hasEmit()) {
            continue;
        }
        const float area = object->getArea();
        if (!(area > 0.0f) || !std::isfinite(area)) {
            return std::nullopt;
        }
        totalArea += area;
        ++lightCount;
    }
    // 当前示例只支持单灯；多灯需补充选灯概率。
    if (lightCount != 1 || !std::isfinite(totalArea)) {
        return std::nullopt;
    }

    // 2. 检查表面采样输出，再做法线归一化。
    Intersection pos;
    float pdfArea = 0.0f;
    sampleLight(pos, pdfArea);
    if (!(pdfArea > 0.0f) || !std::isfinite(pdfArea) ||
        !finite3(pos.coords) || !finite3(pos.normal) ||
        !finite3(pos.emit) ||
        pos.emit.x < 0.0f || pos.emit.y < 0.0f || pos.emit.z < 0.0f) {
        return std::nullopt;
    }
    const float n2 = dotProduct(pos.normal, pos.normal);
    if (!(n2 > 0.0f) || !std::isfinite(n2)) {
        return std::nullopt;
    }
    const Vector3f n = normalize(pos.normal);

    // 3. 检查发射方向、半球和方向 PDF。
    float pdfDir = 0.0f;
    const Vector3f direction = sampleCosineHemisphere(n, pdfDir);
    if (!finite3(direction) ||
        !(pdfDir > 0.0f) || !std::isfinite(pdfDir)) {
        return std::nullopt;
    }
    const float d2 = dotProduct(direction, direction);
    if (!std::isfinite(d2) || std::fabs(d2 - 1.0f) > 1e-3f ||
        !(dotProduct(n, direction) > 0.0f)) {
        return std::nullopt;
    }

    // 4. 单灯 + 余弦方向采样的简化权重。
    const Vector3f weight = pos.emit * (M_PI / pdfArea);
    constexpr float rayOriginBias = 1e-4f; // 当前场景起始值
    const Vector3f origin = pos.coords + rayOriginBias * n;
    if (!finite3(weight) || !finite3(origin)) {
        return std::nullopt;
    }
    return PhotonEmission{Ray(origin, direction), weight};
}
```

#### 为什么按这个顺序检查

1. 光源检查先于 `Sample()`，避免零面积物体在内部计算 PDF 时先除零；总面积累加也不能溢出。
2. `finite3` 逐分量排除 NaN 和无穷。发光值允许零，但不允许负通道。
3. 法线平方长度有限且大于零后，才能归一化。
4. 当前方向采样器应返回单位向量，`1e-3` 是长度平方的误差容限，不是拒绝小 PDF 的阈值。它用来暴露采样器错误，不是故意截断合法方向分布。正确实现通常会远小于这个误差。
5. 半球检查只要求正面，不设置 `cosTheta<1e-6` 一类人为截断。
6. 权重已由非负发光值和正 PDF 构成，再检查其有限性，捕获除法或乘法溢出。
7. 起点沿法线偏移，不给 xyz 同时加相同标量；偏移量取当前 Cornell Box 的调试起始量级。

此处用 nullopt 统一展示失败分支，但调试时应诊断配置或实现错误。场景准备完成后，可缓存已校验的光源列表，避免每次发射都遍历所有物体。本示例也不修复 Sphere 的非均匀表面采样，使用范围仍是当前网格灯。

**接入前的配套要求：** 当前 cpp 中方向辅助函数已经补上 `return direction;`，但仍定义成自由函数，与头文件的 Scene const 成员不一致。需将定义改为 `Vector3f Scene::sampleCosineHemisphere(const Vector3f& normal, float& pdfDir) const`。本示例本身已替换掉 `if(true)` 占位分支。这里只给出示例，没有直接代用户修改源码。

**验证范围：** 已按当前 Scene、Object、Vector 和 PhotonEmission 的接口做静态核对，示例未编译，未进行实际光子发射测试。本次仅更新文档。

### Q009 · 添加公共 finite3 函数

日期：2026-11-26。

**请求：** 当前项目没有 finite3 函数，希望直接补上。

**已完成：** 在 `finalproject_code/Vector.hpp` 的 Vector3f 类定义后增加公共内联函数：

```cpp
inline bool finite3(const Vector3f &v) noexcept
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
```

包含 Vector.hpp 即可直接调用 `finite3(weight)`、`finite3(origin)` 等，无需在 Scene 中再写局部 lambda。头文件已有 cmath。inline 允许多个翻译单元包含此定义，noexcept 表达该检查不抛异常。

该函数只检查数值是否有限：任一通道为 NaN 或正负无穷时返回 false；零、负数以及有限的正数均返回 true。它不验证向量非零、长度为 1，也不验证颜色是否非负，这些条件仍需单独检查。

**验证：** 在源码目录中，用 UCRT64 Debug 预设配置全新的 `build-ucrt-finite3-check/`，配置成功，全部六个 C++ 源文件编译成功，包括调用 finite3 的 Scene.cpp。最终链接失败，原因是既有的 `PPM::~PPM()` 仅声明未定义，链接器在 main.cpp 中报告 undefined reference。因此本次不能报告完整构建或运行检查通过；未修改该无关的析构函数。新构建目录已确认被 gitignore 排除。

复现命令（需使用 UCRT64 工具环境，从 finalproject_code 目录执行）：

```powershell
cmake --preset ucrt-debug -B build-ucrt-finite3-check
cmake --build build-ucrt-finite3-check
```

本次工程源码只增加 finite3，另同步更新本文。

### Q010 · OBJ 模型的导入与手写方法

日期：2026-11-30。

**问题：** 项目中的 OBJ 文件如何导入？OBJ 文件应该怎样写？

**核心结论：** 当前工程用 `OBJ_Loader.hpp` 解析文本文件，由 `MeshTriangle` 将顶点位置转换为 Triangle，并建立网格 BVH。手写简单模型只需要顶点行 `v x y z` 和三角面行 `f i j k`。OBJ 负责几何；当前渲染材质来自 C++ 传入的 Material 指针。

#### 当前导入调用链

当前 main.cpp 中已有：

```cpp
MeshTriangle light_("../models/cornellbox/light.obj", light);
scene.Add(&light_);
scene.buildBVH();
```

1. `MeshTriangle` 构造函数位于 Triangle.hpp 第 95 行左右，创建 `objl::Loader` 并调用 `LoadFile(filename)`。
2. OBJ_Loader.hpp 的 LoadFile 检查小写 `.obj` 扩展名，打开文本，识别 v、vt、vn、f 等行，生成 LoadedMeshes、顶点和索引。
3. MeshTriangle 当前断言 LoadedMeshes.size()==1，并取第一个 mesh。
4. 包装层每次从 mesh.Vertices 读取三个位置，创建 Triangle；并未按 mesh.Indices 索引读取。
5. Triangle 用三点计算几何法线和面积；网格累计面积，构建网格内部 BVH。
6. scene.Add 保存对象指针，scene.buildBVH 建立场景物体的 BVH。读取模型文件本身不等于将它加入场景。

相对路径相对于程序的工作目录，而非源码文件所在目录。例如从 finalproject_code/build-ucrt 启动时，`../models/...` 指向 finalproject_code/models。直接从源码目录运行同一相对路径，会指向另一处目录。当前构造函数没有检查 LoadFile 返回值，因此路径错误可能在后续断言/访问 LoadedMeshes 时表现为错误。

#### 最小 OBJ：四个点拼两个三角形

下面内容是假设要保存为 models/custom/plane.obj 的示例，本次没有创建该模型文件：

```obj
# 100 x 100 plane, y = 0, normal = +Y
v 0 0 0
v 0 0 100
v 100 0 100
v 100 0 0

f 1 2 3
f 1 3 4
```

- `v` 是 vertex，后面三个数是 xyz 坐标。
- 顶点按 v 行顺序编号，正索引从 1 开始，不是 C++ 数组的 0。
- `f` 是 face，`f 1 2 3` 用第 1、2、3 个顶点构成一个三角形。
- 第二个三角形使用 1、3、4，与第一个三角形共用边 1–3。
- `#` 开头的整行是注释；不需要在文件头填写顶点总数和面总数。
- 先写顶点，再写引用它们的面。用空格分隔、小数点使用点号，并确保索引有效、三角形不共线。

使用当前已经创建的 white 材质时，添加代码示意为：

```cpp
MeshTriangle plane("../models/custom/plane.obj", white);
scene.Add(&plane);
// 所有物体添加完成后，再构建场景 BVH。
scene.buildBVH();
```

这里 white 必须已存在；plane 对象必须在后续使用 scene 期间保持存活，因为 scene.Add 保存的是对象指针。若给该几何传入非零自发光材质，它才成为发光表面；OBJ 文件名不决定是否发光。

#### 面的顺序决定正面

当前几何法线为：

$$
n=\operatorname{normalize}\big((v_2-v_1)\times(v_3-v_1)\big).
$$

示例的第一个三角形两边为 `(0,0,100)` 和 `(100,0,100)`，叉积指向 +Y。因此适合作为朝上的接收平面。要使同一矩形朝下，将每个三角形的后两个索引交换：

```obj
f 1 3 2
f 1 4 3
```

当前 Triangle 求交会剔除背面，面采样也使用该几何法线；朝向会影响可见性、受光及光子发射方向，不能只当作显示属性。当前 MeshTriangle 没有用 OBJ 中 vn 覆盖三角形几何法线，所以仅修改 vn 不会改变这里的方向。

#### 当前顶灯文件如何理解

models/cornellbox/light.obj 的四个顶点为：

```obj
v 343.0 548.7 227.0
v 343.0 548.7 332.0
v 213.0 548.7 332.0
v 213.0 548.7 227.0
f 1 2 3
f 1 3 4
```

四点的 y 都是 548.7，构成水平矩形；x 范围为 213–343，z 范围为 227–332，面积是 130*105=13650（场景坐标单位的平方）。当前顶点顺序使法线指向 -Y，也就是向房间内部发射。

移动此灯可给所有顶点加同一个偏移量，例如所有 x 坐标加 170，得到 x 范围 383–513 的第二块矩形。当前导入流程没有额外的位置/缩放变换，文件坐标直接用于场景。修改坐标要同时考虑房间边界、相机和其他几何。

本次读取的 light_2.obj 与 light.obj 包含相同顶点和面。main.cpp 的 --check-photons 分支将两者都加入场景，这会创建两块位置完全重合的几何，不能得到空间上分开的两盏灯。这里只指出静态结构，本次没有修改这两个模型或验证渲染表现。

#### 标准 OBJ 与当前工程支持范围的区别

| OBJ 元素 | 含义 | 当前工程情况 |
| --- | --- | --- |
| v | 顶点位置 | 使用 |
| f | 面的顶点索引 | 应逐面写成三角形 |
| vt | 纹理坐标 | 加载器能解析，但当前 MeshTriangle 没有传入这些数据 |
| vn | 顶点/角点法线 | 加载器能解析，但当前 Triangle 重新计算几何法线 |
| mtllib、usemtl | 外部 MTL 与材质选择 | 加载器有解析逻辑，渲染包装层仍使用构造时传入的 Material；材质切换还可能拆分 mesh |
| o、g | 对象/分组 | 可能生成多个 LoadedMeshes，与当前只取一个 mesh 的包装层不兼容 |

标准 OBJ 中可写 `f 1 2 3 4` 等多边形，也能写 `f 1/1/1 2/2/1 3/3/1` 以分别引用位置、纹理和法线。但当前包装层忽略了加载器生成的三角化索引，按三个连续顶点创建 Triangle。因此不能直接认为多边形会被正确转为三角形：四边形可能导致越界或错误几何，应明确拆成两个 f 三角面。导出模型时也应满足“单个加载网格、三角化面”的要求。

**依据与验证范围：** 依据当前 main.cpp、Triangle.hpp、OBJ_Loader.hpp 及实际 OBJ 文件进行静态核对。本次只更新学习文档，未创建/修改模型或源代码，未编译或运行新模型加载测试。

### Q011 · OBJ 能否只有一个三角面

日期：2026-11-30。

**问题：** OBJ 不能只写一个 f 来表示三角形吗？

**回答：** 可以只有一个 f 面，当前工程支持单个三角形网格。Q010 的两个 f 是为了拼成矩形，不是格式要求至少有两个面。

```obj
v 0 0 0
v 0 0 100
v 100 0 0
f 1 2 3
```

这三条 v 定义三个不共线的顶点，唯一的 f 引用它们形成一个三角形。若只需三角形光源，也可使用这个几何文件并传入发光材质。

需要区分：可以只有一个 f，但独立文件不能只有 `f 1 2 3` 这一行而没有对应的顶点定义；f 中的数字是索引，不是坐标。可以定义更多顶点而只写一个 f，未被该面引用的顶点不会因此自动形成其他面。

**静态依据：** 当前 OBJ_Loader.hpp 的 VertexTriangluation 对恰好三个面顶点直接生成索引 0、1、2；结束读取时会把该顶点/索引集合保存为一个 Mesh。再由 MeshTriangle 创建一个 Triangle。此处为源码核对，未创建模型或运行加载测试。

## 过程记录

### 2026-11-24 · 建立学习记录

- 用户确定 FinalProject 选题为 PPM，并说明已迁移 Assignment7 代码。
- 确认目录中已有原论文、导读、项目说明、实施方案与实现笔记。
- 建立本文件，后续随本对话记录具体问题及讨论结论。
- 本次仅创建文档，未修改代码，未运行构建或渲染实验。
