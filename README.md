# MultiShootGame
一款虚幻4制作的射击对战游戏

## 项目介绍
* 使用Adobe Mixamo人物和动画。
* 支持多种主武器和副武器切换，每个武器有相应的数值比如伤害、精准度、后坐力、射速等，副武器每把类型不同，有狙击枪、榴弹发射器、火箭筒、散弹枪，额外还有手枪、匕首和手榴弹可使用。
* 可更改游戏画质，沙漠小镇地图支持白天、黑夜和晴天、雨天切换。
* 默认第三人称，可切换到第一人称，未瞄准和已瞄准时第三人称分别有主武器和手枪的不同瞄准偏移效果。
* 在不同的情况下有画面抖动的效果，如站立、行走、跑步、下蹲、受到伤害、在手榴弹范围内等幅度不同。
* 脚步会跟随地面环境自动调整高度，跳跃时前面有障碍物会进行攀爬。
* 子弹打到不同的物体有不同的粒子效果，如金属、木材、石头和角色，特别是打到角色会溅血以外血液还会染红地面，并且子弹会留下弹孔，换弹时弹夹会掉落地面。
* 游戏提供了单人模式和多人模式，单人模式是和机器人进行对战，杀掉更多的机器人以获得高分，多人模式提供了专用服务器，可加入并游玩。
* 游戏有计分板，可显示分数，击杀数和死亡数，多人模式可显示其他玩家的计分信息。

## 项目视频
* (https://www.bilibili.com/video/BV1jF411K79N)
* (https://www.bilibili.com/video/BV1rP411A7Wt)
* (https://www.bilibili.com/video/BV1fP411R785)
* (https://www.bilibili.com/video/BV1qa4y1U769)

## 项目截图
<img src="https://github.com/664235822/MultiShootGame/blob/main/img/1.png">
<img src="https://github.com/664235822/MultiShootGame/blob/main/img/2.png">
<img src="https://github.com/664235822/MultiShootGame/blob/main/img/3.png">
<img src="https://github.com/664235822/MultiShootGame/blob/main/img/4.png">
<img src="https://github.com/664235822/MultiShootGame/blob/main/img/5.png">
<img src="https://github.com/664235822/MultiShootGame/blob/main/img/6.png">
<img src="https://github.com/664235822/MultiShootGame/blob/main/img/7.png">
<img src="https://github.com/664235822/MultiShootGame/blob/main/img/8.png">
<img src="https://github.com/664235822/MultiShootGame/blob/main/img/9.png">
<img src="https://github.com/664235822/MultiShootGame/blob/main/img/10.png">
<img src="https://github.com/664235822/MultiShootGame/blob/main/img/11.png">
<img src="https://github.com/664235822/MultiShootGame/blob/main/img/12.png">

## 引擎版本 
* 5.3.2。4.0 发布包里的 `MultiShootGame-Win64-Shipping.exe` 带有编译路径 `E:\UnrealEngine 5.3.2\Engine\Source`，工程应按这个源码版引擎打开。下面「使用方式」里关于 4.27、以及“不要使用虚幻 5”的文字是早期说明，和当前工程不一致。
* 地图和蓝图在 Git LFS 里。`git lfs pull` 若返回 “This repository exceeded its LFS budget”，需要仓库所有者提高 GitHub LFS 流量后才能拿到资源。

## 闯关学英语
主菜单右上角有「闯关学英语」面板，也可以按 `L` 展开或收起。选中已解锁的关卡后会进入沙漠地图，使用单人模式的玩家蓝图 `/Game/Character/Character/BP_Character` 和它的武器开火。`/Game/Character/PlayGame/BP_PlayGameCharacter` 只是主菜单里的预览模型，没有移动和武器，不会被拿来当玩家。

* 第1关：看中文，射击对应英文。
* 第2关：看英文，射击对应中文（靶子上是 A/B/C/D，中文显示在屏幕下方）。
* 第3关：根据中文射击拼写正确的单词。
* 第4关：例句填空。
* 第5关：限时综合，生命更少。

打对会加分并马上显示单词和中文；打错会扣一条生命，并标出正确答案。生命耗尽或时间结束会失败。过关后解锁下一关，最高分和累计正确数保存在本地存档 `EnglishLearnProgress`。按 `P` 或 `Esc` 暂停，结束画面可以再试一次、进入下一关或返回主菜单。

词库在 `Content/Data/EnglishVocabulary.json`，按里面的说明追加单词即可，不用改代码。控制台也可以输入 `EnglishLearn 1` 直接开始第 1 关。

## 这次代码优化
* 修正单人游戏模式把玩家状态类设成游戏状态类的问题，并补上波次查询的空指针保护。
* 机器人存活统计合并为一次遍历，血量组件缺失时不再崩溃。
* 开火、死亡、换弹、手雷和爆头补了空指针保护，武器射速为 0 时不再做除零。
* 瞄准移动时的镜头抖动改为间隔触发，避免每帧反复叠加。
* 关闭了没有逻辑的血量和命中特效组件 Tick。

## 使用方式
* 如果查看项目源代码，请下载源码版虚幻4.27发布版zip文件和并使用git和git-lfs克隆该项目源代码，对虚幻引擎进行编译，再通过代码编辑器打开游戏项目
* 注意，虽然可以使用Epic Games启动器下载的二进制版虚幻4.27打开项目，但该版本无法编译服务器端
* 注意，不能使用更高版本的虚幻版本，如虚幻5，更高的版本会有兼容性问题，如没有根骨骼绑定带来的人物行走漂移问题等
* 注意，不能直接下载项目源代码zip包，这样会缺乏git-lfs包含的项目二进制文件
* 项目游玩，单人模式可只下载客户端可执行程序
* 项目游玩，多人模式需要下载服务器端和客户端可执行程序，服务器端运行bat批处理文件，客户端在线游戏输入服务器ip地址，端口不用输入，默认为7777，再点击开始游戏

## 版权声明
* 作者 664235822 SmallPig1997
* 开源许可证 GPL-3.0 License
* 仅可用于学习交流，严禁用于商业用途
