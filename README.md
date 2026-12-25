# sm_hsm

轻量、可移植的 UML 风格层级状态机（HSM）基础设施，C89 兼容，面向嵌入式 MCU（含 8051/C51）与宿主侧验证。拓扑设计受 [kiishor/UML-State-Machine-in-C](https://github.com/kiishor/UML-State-Machine-in-C) 启发，语义遵循 UML 状态图。

- 只有 2 个结构体（`SM_Hsm`、`SM_HsmState`）和 3 个公开函数（`SM_Hsm_init_`、`SM_Hsm_dispatch_`、`SM_Hsm_childState_`）。
- 无动态内存；状态描述符是静态只读表，可放入 ROM。
- 平台适配集中在 `sm_port.h`：契约宏、`container_of`、存储与调用限定符均由端口提供。

仓库核心文件：

1. `include/sm_hsm.h`：API 与结构体声明
2. `src/sm_hsm.c`：HSM 引擎实现

## 状态

每个状态由 `SM_HsmState` 描述，节点之间只有一条 `super` 上行链：

```c
struct SM_HsmState {
    struct SM_HsmState SM_HSM_ROM * super;
    struct SM_HsmState SM_HSM_ROM * (*init_)(void * const me) SM_HSM_RETT;
    SM_ActionHandler entry_;
    SM_ActionHandler exit_;
    SM_StateHandler handler_;
};
```

- `super`：父状态指针；顶层状态的 `super` 是 `SM_HSM_TOP`（即 `NULL` 虚根）
- `init_`：组合状态的默认子状态选择函数；叶子状态为 `NULL`
- `entry_` / `exit_`：进入/退出动作，可为空
- `handler_`：事件处理函数，返回 `SM_RetState`

状态描述符在编译期静态定义，可用 `SM_HSM_ROM` 放入只读存储；层级深度受 `SM_MAX_NEST_DEPTH_` 限制。

`entry_` 按祖先→后代执行，`exit_` 按后代→祖先执行；`init_` 用于自动进入默认子状态，初始化和每次转换后都会补全默认子状态。

## 状态机

状态机运行时由 `SM_Hsm` 表示：

```c
typedef struct SM_Hsm {
    SM_StatePtr curr; //!< 当前状态
    SM_StatePtr next; //!< 转换目标
#if SM_HSM_TRACE_ENABLE
    unsigned char SM_SEMTRACE_FILTER_FIELD;
#endif
} SM_Hsm;
```

## 状态机拓扑

拓扑是一棵单继承状态树：每个状态只有一个 `super` 父状态，组合状态通过 `init_` 指向默认子状态。

`_SM_TRAN(target)` 与 `_SM_HIST(target)` 设置 `me->next` 并返回对应结果，`SM_Hsm_dispatch_` 捕获后执行统一的转换流程（以下 A–H 都是它的不同拓扑情形）：

- 从 `curr` 沿 `super` 向上退出到触发转换的 source 状态（分别处理自转换、父子、兄弟等情形）
- 在 source 与 target 的 `super` 链上寻找共同祖先（LCA）；找不到具体祖先时以虚根 `SM_HSM_TOP` 为共同祖先
- 按后代→祖先执行 `exit_`，按祖先→后代执行 `entry_`
- 将 `curr` 设为目标后，沿 `init_` 递归补全默认子状态

浅/深 history 不是独立的拓扑类型，而是复用同一转换路径的 `_SM_HIST` 目标：

- 浅历史：在组合状态 `exit_` 中用 `SM_Hsm_childState_(hsm, &composite)` 记录直接子状态
- 深历史：在嵌套组合状态 `exit_` 中保存 `hsm->curr`，恢复时返回 `_SM_HIST(saved)`

以下按 8 类拓扑模式（A–H）说明其行为与 `exit_` / `entry_` / `init_` 副作用。`source` 为返回转换请求的状态，`target` 为 `_SM_TRAN` / `_SM_HIST` 指定的目标。

**A 自转换**（`source == target`）

```mermaid
flowchart LR
    a1["S"] --> a1
```

- `exit_`：退出 `curr` 到 `source` 之间的后代状态，再调用 `source.exit_`
- `entry_`：进入 `target` 并调用 `target.entry_`
- `init_`：`target` 为组合状态时沿 `target.init_` 逐级进入默认子状态并调用各 `entry_`

**B 进入直接子状态**（父 → 子，下降 1 层）

```mermaid
flowchart TB
    subgraph C ["C"]
        direction TB
        bTop[" "]
        b1["S"]
    end
    bTop --> b1
    classDef hidden fill:none,stroke:none,color:transparent
    class bTop hidden
```

- `exit_`：不退出 `source` 父状态 `C`；若 `curr` 是其后代，先退出 `curr` 到 `C` 之间的后代状态
- `entry_`：进入直接子状态 `S` 并调用 `S.entry_`
- `init_`：`target` 为组合状态时沿 `target.init_` 逐级进入默认子状态并调用各 `entry_`

**C 兄弟转换**（同父）

```mermaid
flowchart LR
    c1["S"] --> c2["T"]
```

- `exit_`：退出 `curr` 到 `source` 之间的后代状态并退出 `source`；共同父状态不退出
- `entry_`：进入 `target` 并调用 `target.entry_`
- `init_`：`target` 为组合状态时沿 `target.init_` 逐级进入默认子状态；共同父状态保持激活，不重入

**D 返回父组合状态**（子 → 父，上升 1 层）

```mermaid
flowchart BT
    subgraph C ["C"]
        direction BT
        dTop[" "]
        d1["S"]
    end
    d1 --> dTop
    classDef hidden fill:none,stroke:none,color:transparent
    class dTop hidden
```

- `exit_`：退出 `curr` 到 `source` 之间的后代状态并退出 `source`；目标父状态 `C` 不调用 `exit_`
- `entry_`：`C` 本身不调用 `entry_`
- `init_`：`C` 为组合状态，进入目标后沿 `C.init_` 进入默认子状态并逐级调用 `entry_`

**E 进入嵌套后代**（祖先 → 深层后代，下降 ≥2 层）

```mermaid
%%{init: {"flowchart": {"curve": "stepBefore"}}}%%
flowchart TB
    subgraph C ["C"]
        direction TB
        eTop[" "]
        eSide["............"]
        subgraph C1 ["C1"]
            direction LR
            ePad["............"]
            e1["..."]
        end
    end
    eTop ~~~ eSide
    eTop --> e1
    classDef hidden fill:none,stroke:none,color:transparent
    class eTop,eSide,ePad hidden
```

- `exit_`：不退出 `source` 祖先 `C`；若 `curr` 是其后代，先退出 `curr` 到 `C` 之间的后代状态
- `entry_`：沿目标路径向下依次进入中间组合状态 `C1` 与最终目标（图中 `...`），并对各状态调用 `entry_`
- `init_`：中间组合状态 `C1` 不自动执行 `init_`；仅最终 `target` 为组合状态时调用其 `init_` 沿默认链进入，直到叶子；深度受 `SM_MAX_NEST_DEPTH_` 限制

与 B 的区别：B 的 `target` 是 `source` 的直接子状态（下降 1 层）；E 的 `target` 是跨过中间组合状态 `C1` 的深层后代，`C1` 只执行 `entry_`、不执行 `init_`。

**F 外部进入嵌套目标**

```mermaid
flowchart LR
    f1["S"]
    subgraph C ["C"]
        direction TB
        f2["..."]
    end
    f1 --> f2
```

- `exit_`：退出 `curr` 到 `source` 之间的后代状态并退出 `source`，直到 source 分支与目标分支的 LCA（不含 LCA）
- `entry_`：从 LCA 子状态沿目标路径下行，依次进入组合祖先 `C` 与嵌套目标（图中 `...`）并调用各 `entry_`
- `init_`：仅最终 `target` 为组合状态时调用其 `init_` 沿默认链进入；路径上的中间组合状态（如 `C`）不自动执行 `init_`

**G 跨组合深层转换**

```mermaid
flowchart LR
    subgraph A ["A"]
        direction TB
        g1["..."]
    end
    subgraph B ["B"]
        direction TB
        g2["..."]
    end
    g1 --> g2
```

- `exit_`：按 `source` / `target` 的 `super` 链求 LCA（无具体共同祖先时以虚根 `SM_HSM_TOP` 为 LCA）；退出 `curr` 到 `source` 的后代后，从 `source` 向上退出到 LCA 子状态（不含 LCA），含中间组合祖先
- `entry_`：从 LCA 子状态沿 target 分支下行，依次进入中间组合祖先（如 `B`）与目标并调用各 `entry_`
- `init_`：仅最终 `target` 为组合状态时调用其 `init_` 沿默认链进入；路径上的中间组合祖先不自动执行 `init_`

**H 返回祖先组合状态**（深层后代 → 祖先，上升 ≥2 层；`...` 表示中间层级）

```mermaid
flowchart BT
    subgraph C ["C"]
        direction BT
        hTop[" "]
        h1["S"]
    end
    h1 -->|"..."| hTop
    classDef hidden fill:none,stroke:none,color:transparent
    class hTop hidden
```

- `exit_`：退出 `curr` 到 `source` 之间的后代状态，再从 `source` 向上逐级退出到祖先 `C` 的子状态（不含 `C`）；箭头上的 `...` 表示中间层级也一并退出
- `entry_`：祖先 `C` 本身不调用 `entry_`
- `init_`：进入目标 `C` 后沿 `C.init_` 重新进入默认子状态并逐级调用 `entry_`；`C` 以上的祖先不受影响

与 D 的区别：D 的 `source` 是目标父状态的直接子状态（上升 1 层）；H 的 `source` 与祖先 `C` 之间还有多个中间层级（`S` 到边界之间的 `...`），这些层级都要逐级 `exit_`，而 `C` 本身仍不 `exit_` / `entry_`，随后由 `C.init_` 进入默认子状态。

## 应用形态与事件派发

状态处理函数收到的是 `SM_Hsm *`（接口上类型擦除为 `void *`）。应用对象（AO）通过 `SM_Hsm_init_` / `SM_Hsm_dispatch_` 驱动状态机，并根据应用形态取回宿主对象，常见有两种风格。

### 单继承风格

单继承风格把 `SM_Hsm` 作为宿主结构体的第一个成员，并用虚函数成员 `init` / `dispatch` 统一对外接口。虚函数签名由 `sm_hsm.h` 定义为：

```c
typedef void (*VC_Handler)(void * const me, void const * const e) SM_HSM_RETT;
```

宿主结构体和实现：

```c
typedef struct MyAo {
    SM_Hsm sm_hsm_; //!< 必须是第一个成员
    VC_Handler init;     //!< 虚函数：初始化
    VC_Handler dispatch; //!< 虚函数：事件派发
    bool flag;
    SM_StatePtr hist;
} MyAo;

static void MyAo_init(void * const me, void const * const e) SM_HSM_RETT {
    MyAo * const ao = (MyAo *)me;
    (void)e;
    SM_Hsm_init_(&ao->sm_hsm_, (SM_InitHandler)MyAo_TOP_initial_);
}

static void MyAo_dispatch(void * const me, void const * const e) SM_HSM_RETT {
    MyAo * const ao = (MyAo *)me;
    SM_Hsm_dispatch_(&ao->sm_hsm_, e);
}

static void MyAo_composite_exit_(SM_Hsm * const hsm) SM_HSM_RETT {
    MyAo * const me = (MyAo *)hsm;
    me->hist = SM_Hsm_childState_(hsm, &MyAo_composite);
}
```

构造时绑定虚函数，调用方通过虚函数形式驱动：

```c
me->init = MyAo_init;
me->dispatch = MyAo_dispatch;

me->init(me, NULL);
me->dispatch(me, &e);
```

### 组合风格

组合风格中，AO 本身仍是一个单继承形态（基类放在结构体首成员），再把 `SM_Hsm` 作为普通成员组合进来；`SM_Hsm` 可位于任意位置，处理函数通过 `container_of` 从成员地址反推宿主地址：

```c
typedef struct MyAoBase {
    VC_Handler init;
    VC_Handler dispatch;
} MyAoBase;

typedef struct MyAo {
    MyAoBase super; //!< 单继承：AO 基类位于首成员
    bool flag;
    SM_Hsm sm_hsm_; //!< 组合：状态机作为普通成员，可位于任意位置
    SM_StatePtr hist;
} MyAo;

static void MyAo_composite_exit_(SM_Hsm * const hsm) SM_HSM_RETT {
    MyAo * const me = container_of(hsm, MyAo, sm_hsm_);
    me->hist = SM_Hsm_childState_(hsm, &MyAo_composite);
}
```

宿主同样通过 `&me->sm_hsm_` 调用 `SM_Hsm_init_` / `SM_Hsm_dispatch_`（一般放在基类虚函数的实现里），区别只在处理函数取回宿主的方式。

两种风格下 `SM_Hsm` 都不感知宿主类型，事件与生命周期由宿主驱动；端口层和 trace 层只操作 `SM_Hsm *`。只读状态表可被多个宿主实例共享，实例差异放在宿主数据里。

### 事件派发

事件格式由应用定义，库只把 `void const *` 指针传给状态处理函数，不解析其内容。示例中的事件是一个 `uint16_t` 信号：

```c
typedef struct {
    uint16_t sig;
} SmHsmTstEvt;
```

库不提供事件队列；事件排队、去抖与调用时机由宿主或 OS 决定。

```c
void SM_Hsm_init_(SM_Hsm * const me, SM_InitHandler initial_);
void SM_Hsm_dispatch_(SM_Hsm * const me, void const * const e);
```

`SM_Hsm_init_` 执行 `initial_` 得到顶层目标，沿 `super` 向上收集祖先，按祖先→后代调用 `entry_`，再沿 `init_` 递归进入默认子状态，最终 `curr` 指向默认叶状态。

`SM_Hsm_dispatch_` 从 `curr` 开始调用 `handler_`，按返回值决定后续动作：

| 返回 | 含义 | 拓扑动作 |
|---|---|---|
| `SM_RET_HANDLED` | 已处理 | 停止冒泡 |
| `SM_RET_SUPER` | 未处理，交给父状态 | 沿 `super` 上移 |
| `SM_RET_TRAN` | 请求转换 | 以 `next` 为目标执行转换 |
| `SM_RET_HIST` | 请求历史恢复 | 同转换（语义区分） |

状态处理函数用宏返回结果：

```c
return _SM_HANDLED();
return _SM_SUPER();
return _SM_TRAN(&target);
return _SM_HIST(saved);
```

若事件沿 `super` 链一直冒泡到 `SM_HSM_TOP` 仍未被处理，`SM_Hsm_dispatch_` 直接返回。

## 配置

可移植性通过 `sm_port.h` 和少量配置宏实现。端口应在包含 `sm_hsm.h` 之前定义这些宏；未定义时头文件提供默认值。

### 存储与调用约定

| 宏 | 默认 | 用途 |
|---|---|---|
| `SM_HSM_ROM` | `const` | 状态表存储限定符；8051/C51 可用 `const code` |
| `SM_HSM_RETT` | 空 | 调用/重入限定符；8051/C51 可用 `reentrant` |
| `SM_MAX_NEST_DEPTH_` | `5` | 最大状态嵌套深度（不含虚根 TOP） |

### 端口契约

`sm_port.h` 必须提供：

- `SM_REQUIRE` / `SM_ENSURE` / `SM_ASSERT` / `SM_ALLEGE` / `SM_ERROR` / `SM_DEFINE_MODULE`
- `container_of(ptr_, type_, member_)`
- `NULL` 与 `bool` / `true` / `false`（或包含 `<stddef.h>` / `<stdbool.h>`）

宿主示例的端口实现位于 `examples/ports/sm_port.h`。

### 追踪开关

`SM_HSM_TRACE_ENABLE` 默认 `0`。开启后 `SM_Hsm` 增加 trace 过滤字段，引擎在语义点调用 6 个可选 hook（未定义时为空宏）。

## 追踪

开启 `SM_HSM_TRACE_ENABLE` 后，引擎调用以下 hook：

| hook | 触发点 |
|---|---|
| `SM_HSM_TRACE_TOP_INIT(me_, target_)` | 顶层初始化 |
| `SM_HSM_TRACE_INIT(me_, source_, target_)` | 组合状态 `init_` 跳转 |
| `SM_HSM_TRACE_ENTRY(me_, state_)` | 进入状态 |
| `SM_HSM_TRACE_EXIT(me_, state_)` | 退出状态 |
| `SM_HSM_TRACE_TRAN(me_, source_, target_)` | 转换开始 |
| `SM_HSM_TRACE_EVT_PROCESS(me_, e_, state_, result_)` | 每次 handler 返回结果（含冒泡到 TOP 的未处理结果） |

应用可在端口层覆盖这些 hook 以实现自己的追踪后端；未覆盖时为空宏，不产生额外调用开销。

## 示例

`examples/` 是完整的宿主侧嵌套状态机示例：

- `examples/application/smhsmtst.c`：示例状态机（由 `examples/models/smhsmtst.qmodel` 生成）
- `examples/ports/`：`sm_port.h` 适配层与 trace 临界区实现
- `examples/bsp/`：BSP 与 UDP trace 发送
- `examples/run.sh`：构建、运行并解码 trace（依赖同级 [sm_semtrace](https://github.com/Mengrendufu/sm_semtrace) 仓库）

相关仓库：

- [sm_semtrace](https://github.com/Mengrendufu/sm_semtrace)：语义 trace 运行时

```bash
./examples/run.sh
```

## 许可

WTFPL v2，见 [LICENSE](./LICENSE)。
