# AssaultCubeH

AssaultCube 1.3 的 HarmonyOS 2in1 移植版（非官方社区作品）。

![AssaultCubeH 应用图标](store/icon/assaultcubeh_icon_216.png)

## 功能

- 完整 AssaultCube 1.3 玩法：多人联机、单人机器人模式（团队死斗、手枪狂潮等）、地图编辑、录像回放
- 原版地图、武器与音效资源（`acdata.zip` 取自上游 AssaultCube 1.3，未修改）
- 简体中文（默认）/ 繁体中文 / 俄语 / 英语界面，含主菜单「许可证」与「关于」页面
- HarmonyOS 2in1 全屏键鼠操作

| 多人游戏 | 单人模式 | 经典对战 |
| --- | --- | --- |
| ![多人游戏](store/promo/pc_01_multiplayer.png) | ![单人模式](store/promo/pc_02_singleplayer.png) | ![经典对战](store/promo/pc_03_battle.png) |

## 环境

- DevEco Studio（HarmonyOS SDK API 26.0 及以上）
- 设备类型：仅 2in1（电脑）
- 签名：工程配置了 `installerMode: true`（仅本地安装，不发布应用市场）

## 构建

1. 签名配置：复制 `build-profile.sample.json5` 为 `build-profile.json5`，按本机证书修改 `signingConfigs[0].material`（`certpath`、`profile`、`storeFile`、`keyAlias`、`storePassword`、`keyPassword`）。`build-profile.json5`、`local.properties`、`*.p12`/`*.p7b`/`*.cer`/`*.key` 等均已列入 `.gitignore`，不要提交。
2. 使用 DevEco Studio 打开工程并构建，或执行：

   ```sh
   hvigorw assembleHap --mode module -p product=default -p module=entry@default -p buildMode=release
   ```

   产物为 `entry/build/default/outputs/default/entry-default-signed.hap`。

3. 安装到设备：

   ```sh
   hdc install entry/build/default/outputs/default/entry-default-signed.hap
   ```

## 目录

- `AppScope/` — 应用级配置与分层图标
- `entry/` — HarmonyOS 应用模块
  - `entry/src/main/ets/` — ArkTS 入口：解压 `acdata.zip` 到应用沙箱并加载本地库
  - `entry/src/main/cpp/ohos/` — 移植层：OpenGL 1.x → OpenGL ES 3.0 兼容层、OpenAL 子集软件混音器、TrueType 字形光栅器、stb_vorbis 封装等
  - `entry/src/main/cpp/third_party/` — SDL3（OpenHarmony 分支）与 stb 头文件
  - `entry/src/main/resources/rawfile/acdata.zip` — 上游 AssaultCube 1.3 运行时数据包（未修改）
- `AC-master/` — 上游 AssaultCube 1.3 源码（含本移植版的平台适配修改）
- `tools/promo/` — 宣传图生成脚本与素材
- `store/` — 应用图标与宣传图
- `build-profile.sample.json5` — 签名配置样例
- `LICENSE` — 许可说明与上游 AssaultCube 许可条款离线副本
- `THIRD_PARTY_NOTICES.md` — 第三方组件与资源声明

## 开源许可

AssaultCubeH 是 AssaultCube 的非官方社区移植版，与 Rabid Viper Productions 及 AssaultCube 团队无隶属关系，也未获其认可或授权。

- AssaultCube 是 FREEWARE（免费软件），不得用于任何商业用途。上游完整许可条款见 [LICENSE](LICENSE)（<https://assault.cubers.net/docs/license.html> 的离线副本）。
- AssaultCube 源代码主要基于 Cube 引擎，按类 zlib 的开源许可证发布，全文见 `AC-master/source/README_CUBEENGINE.txt`。
- `acdata.zip` 为上游 AssaultCube 1.3 数据包，未作修改；包内资源版权归各自作者所有。其中 `packages/audio/weapon/ric1.ogg`、`ric2.ogg`、`ric3.ogg` 来自 OpenArena，按 GNU GPL v2 授权（见 `acdata.zip` 内 `docs/package_copyrights.txt`）；对应素材/源码可向 OpenArena 项目获取，或通过本项目仓库 <https://github.com/IChuJianI/AssaultCubeH/issues> 联系，本项目自分发之日起三年内提供。
- 第三方组件与完整声明见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。

| 项目 | 用途 | 许可证 | 地址 |
| --- | --- | --- | --- |
| AssaultCubeH | 本项目（HarmonyOS 移植层） | 遵守上游 AssaultCube 非商业条款 | <https://github.com/IChuJianI/AssaultCubeH> |
| AssaultCube | 上游游戏与运行时数据 | 整包 FREEWARE 非商业；源码类 zlib（Cube 引擎许可） | <https://assault.cubers.net> · <https://github.com/assaultcube/AC> |
| SDL3 | 窗口、输入、音频平台层 | zlib | <https://www.libsdl.org> |
| ENet | 联机网络库 | MIT | <http://enet.bespin.org> |
| stb_image / stb_vorbis | 图像解码 / Ogg Vorbis 解码 | 公有领域或 MIT | <https://github.com/nothings/stb> |
| zlib | 压缩库（系统 libz） | zlib | <https://zlib.net> |
| OpenArena | `ric*.ogg` 武器音效来源 | GPL-2.0 | <http://openarena.ws> |

## 作者

李晨 · [GitHub @IChuJianI](https://github.com/IChuJianI)
