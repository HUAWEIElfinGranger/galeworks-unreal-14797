# 制作来源与许可范围

《风井之城》是为单题游戏开发评测设计的原创作品。制作方以自有 UE 项目支架、控制器和绘图基础为起点，使用 AI 辅助设计、编程、调试和执行试玩。

| 类别 | 来源与定位 |
|---|---|
| 题面及系统 | Brief.md 定义台地、五天天气、建设与计分。两个工程 Mesa.h、Grid.h 分开提供练习与完整规则 |
| 引擎接入 | 制作方自有项目构建设置、输入事件与回放方法，根据本题加入工作次数、风力、优先级、网络状态和地图观测。见各工程 Source、Config、Build.cmd、Play.cmd |
| 可视内容 | GaleView.cpp 在运行时用 C++ 生成悬空台地、山谷、飞鸟、飞艇、风叶、村舍、农田、水塔、树林、矿石和网格。无互联网图片、外购模型、音乐、字体包、品牌角色或素材库 |
| 验收与轨迹 | 制作方编写的 C++ 规则测试、Python 对照模型和输入序列。证据为 UE 游戏画面与筛选后的状态行，不分发机器原始日志。无真人测评或个人信息 |

正式交付后，就制作方有权许可的自制题目、代码、图形、测试、画面与参考成品，授权客户存储、复制、运行、提取，用于 AI 模型的训练、评测及开发，并允许改写、加工和制作衍生内容。包内无真实生产数据、有效凭证、私人身份资料、购买资产或另引入的开源源码库。

使用方自备合法安装的开发与运行组件。默认地图 /Engine/Maps/Entry、引擎字体及引擎模块由本机安装提供，不随题包分发。工具和引擎许可独立于自制内容授权。

- [Unreal Engine](https://www.unrealengine.com/) 和 [UE 使用许可](https://www.unrealengine.com/eula/unreal)
- [Visual Studio](https://visualstudio.microsoft.com/) 和 [Windows SDK](https://developer.microsoft.com/windows/downloads/windows-sdk/)
- [Python](https://www.python.org/) 及随附标准库
