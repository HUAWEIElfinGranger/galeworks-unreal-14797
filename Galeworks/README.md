# 风井之城　GALEWORKS

**困难生存建造　·　Unreal 5.9 原生开发题　·　1.0.0**

![第四天，把西侧第三台风机接入电网。右上方金色格子预告本晚充能](Evidence/Play/Vale_16.png)

云海之上只有五天。第二天的阵风会切断北线。现在用一份木材加固它，还是冒险把木材留给另一台风机？每放一条线，先看右侧今晚能存多少水、粮和电。第五晚要让居民活着乘升空艇离开。

| 用途 | 文件 | 如何使用 |
|---|---|---|
| 给开发者出题 | [Brief.md](Brief.md)、[Origin.md](Origin.md)、Starter | 单独分发这三项。练习场已有场景、采集和铺线。题面列出 G1 至 G9 合同 |
| 游玩成品 | Reference | 从可编辑 C++ 工程构建，进入五日生存局 |
| 组织 Agent 试玩或验收答卷 | [Examiner.md](Examiner.md)、Checks | 按行操作，查看百分制评分和错误定位方法。可只测试交回答卷 |
| 查阅开发依据 | [Iteration.md](Iteration.md)、Evidence | AI 辅助开发和改动、规则正反例、实机截图及状态值 |
| 核对权利及版本 | [Origin.md](Origin.md)、SHA256SUMS.txt | 核对来源许可与包内逐文件摘要 |

## 启动

使用 Windows x64、可运行 D3D12 的显卡、Unreal Engine 5.9.0 构建 61469031、Visual Studio 2026 的 C++ 游戏开发组件、MSVC x64 14.50.35737、Windows SDK 10.0.26100.0。校验脚本使用 Python 3.12.14 标准库，无第三方 Python 包。实测 GPU 为 RTX 3090。建议为双工程预留 10 GB 以上，另为系统缓存和着色器留空间。

完整解压到可写的全英文短路径。在 x64 Native Tools Command Prompt for VS 中进入本说明所在目录。先执行第一行并输入安装根目录，目录下应有 Engine，输入时不加引号。校验通过后再逐行执行，看到 Succeeded 才启动。第一次初始化着色器可能需等待。

~~~bat
set /p "UE59=Unreal 5.9 root: "
python -I -B -u -X utf8 Checks\Integrity.py
call Reference\Build.cmd
call Reference\Play.cmd
~~~

进入窗口后用英文输入法，逐键轻按。Enter 开局，W、1、W、2。第一步选中北侧 C2，接着铺铜线，移动到 C1，建一台风机。右栏应显示当天风力 2、在线风机 1、产电 2。继续按 A、A、E 采木。若需对照后续步骤，可按 H 看指南，再按 H 返回。Esc 退出。

~~~bat
call Starter\Build.cmd
call Starter\Play.cmd
~~~

练习场用相同开局，C2 铺线成功，C1 建造风机尚不可用。两工程各自从 UE 自带的 /Engine/Maps/Entry 启动，GaleMode.cpp 负责控制器，GaleView.cpp 负责即时绘图。均为英文游戏界面和中文题面，采用视觉反馈，无音轨。游戏以安装版引擎的游戏模式运行，包内不附独立发行程序、引擎文件和开发工具。

## 操作速记

- WASD 选择地块，E 采集，1 铜线、2 风机、3 凝水塔、4 农场、5 升空艇。数字用主键盘。建筑不能拆除。只有中枢与完好线路能传电。
- F 用一木加固或抢修。M 用两粮治伤。Q 切换供电次序。Space 等待一次工作。每五次成功工作自动入夜，存活后按 Enter 继续。R 回标题，结局按 Enter 可从第一天再试。
- 青色圆点是当前联通状态，建筑旁有叉表示线路已断。右栏计算今晚被阵风打击后的供电。青色充能已入库，金色格子是预测新增量。两者可能因将要发生的断线而不同。

## 复验顺序

关闭游戏后执行。一次只跑一个 UE 进程。每条命令成功时退出码为 0。

~~~bat
call Checks\Test.cmd
python -I -B -u -X utf8 Checks\Matrix.py
python -I -B -u -X utf8 Checks\Mutate.py
python -I -B -u -X utf8 Checks\Ridge.py --kit --local-cache
python -I -B -u -X utf8 Checks\Ridge.py --local-cache
python -I -B -u -X utf8 Checks\Ridge.py --tall --local-cache
~~~

判定顺序为 TRIAL PASS 53、MATRIX PASS 256、NEGATIVE PASS 13、KIT PASS 10、两次 VALE PASS 37。规则测试在 Checks/Local 构建本机程序。回放以 UE 离屏游戏模式运行，还需要正常图形设备。--local-cache 使用题包局部着色器缓存，--cache 可另给可写目录。多显卡可追加 --adapter 0 选择 UE 枚举的首个设备。引擎常规缓存正常时可去掉 --local-cache。若手动游戏遇到着色器缓存问题，可用下列启动方式。

~~~bat
if not exist Checks\Local\Shaders mkdir Checks\Local\Shaders
call Reference\Play.cmd "-DDC=(EnginePak=InstalledEnginePak,Local)" "-LocalDataCachePath=%CD%\Checks\Local\Shaders" -noshaderworker
~~~

每次回放在运行的工程 Saved 目录更新 ValeCheck.log 与 Vale_序号.png。要保留多次证据，请在下轮前另存副本。Evidence 目录的原始记录不被覆盖。完整性清单覆盖所有原始文件，清单自身及本机构建生成物除外。请勿将编译器缓存或带本机路径的原始日志对外分发。
