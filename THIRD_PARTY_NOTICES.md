# 第三方软件与资源声明

AssaultCubeH 是 AssaultCube 的非官方 HarmonyOS（2in1）社区移植版，作者李晨，项目地址 <https://github.com/IChuJianI/AssaultCubeH>。本文件补充说明仓库与安装包（HAP）中使用的上游代码、第三方组件与游戏资源的版权及许可信息。应用内主菜单「许可证」与「关于」页面展示同样的要点。

## 上游项目 AssaultCube

- 名称：AssaultCube 1.3
- 作者：Rabid Viper Productions
- 官网：<https://assault.cubers.net>
- 源代码：<https://github.com/assaultcube/AC>（本仓库 `AC-master/` 为其代码，含本移植版的平台适配修改）
- 许可证：AssaultCube 是 FREEWARE（免费软件）。源代码主要基于 Cube 引擎，按类 zlib 的开源许可证发布，全文见 `AC-master/source/README_CUBEENGINE.txt` 与 `AC-master/source/README.txt`；完整许可证文本见 <https://assault.cubers.net/docs/license.html>。
- 主要条款：按“原样”提供、不附带任何明示或暗示的担保；不得用于任何商业用途；不得歪曲来源；不得为获取不公平优势而修改。
- 说明：本移植版与 Rabid Viper Productions 及 AssaultCube 团队无隶属关系，也未获其认可或授权；移植层原创代码与对上游源码的本地修改由李晨编写，并以上游要求的“修改版本”形式标注。

## 随应用分发的游戏数据（`entry/src/main/resources/rawfile/acdata.zip`）

`acdata.zip` 为上游 AssaultCube 1.3 运行时数据包，本仓库未作改动。包内地图、纹理、模型、音效与配乐版权归各自作者所有，具体许可见包内 `docs/package_copyrights.txt`、各目录 `license.txt` 及 `config/menus_licenses.cfg`（含 Creative Commons BY-NC-ND 3.0、BY-NC-SA 3.0、Public Domain、AssaultCube Package License 与自定义许可）。

其中 `packages/audio/weapon/ric1.ogg`、`ric2.ogg`、`ric3.ogg` 三个武器音效来自 OpenArena，按 GNU General Public License v2 授权（见 `docs/package_copyrights.txt`，许可证全文 <http://www.gnu.org/licenses/gpl-2.0.txt>）。对应源码/素材获取方式：OpenArena 为开源项目，本应用仅原样分发上游 AssaultCube 数据包中的上述三个音效文件；如需获取对应源码或素材，可通过项目地址 <https://github.com/IChuJianI/AssaultCubeH/issues> 联系，本项目自分发之日起三年内提供。

## 第三方软件组件

| 组件 | 位置 | 许可证 | 版权 / 作者 |
| --- | --- | --- | --- |
| SDL3（OpenHarmony 分支） | `entry/src/main/cpp/third_party/SDL` | zlib，全文见 `third_party/SDL/LICENSE.txt` | Copyright (C) 1997-2026 Sam Lantinga |
| ENet | `AC-master/source/enet` | MIT，全文见 `AC-master/source/enet/LICENSE` | Copyright (c) 2002-2012 Lee Salzman |
| stb_image v2.30 | `entry/src/main/cpp/third_party/stb/stb_image.h` | 公有领域或 MIT（二选一），全文见头文件末尾 | Sean Barrett |
| stb_vorbis v1.22 | `entry/src/main/cpp/third_party/stb/stb_vorbis.h` | 公有领域或 MIT（二选一），全文见头文件末尾 | Sean Barrett |
| zlib | 链接系统 `libz`（`AC-master/source/include/zlib.h`） | zlib | Copyright (C) 1995-2017 Jean-loup Gailly and Mark Adler |

移植层（`entry/src/main/cpp/ohos/`：`gl1.cpp` OpenGL 1.x 转 OpenGL ES 3.0 兼容层、`al_emu.cpp` OpenAL 子集软件混音器、`ac_ttf.cpp` TrueType 字形光栅器、`vorbis_shim.cpp`、`ac_surface.cpp`、`ac_sdl_compat.cpp`、`ac_crash.cpp`、`ohos_main.cpp`，以及 `entry/src/main/ets/` 下的 ArkTS 代码）为本项目原创，不包含 GL4ES、SDL2、SDL_image、OpenAL-Soft 或 libvorbis 代码。

## 系统组件与字体

- 图形与系统库：OpenGL ES 3.0 / EGL、HiLog、Node-API 由 HarmonyOS 系统提供，未打包进本仓库。
- 字体：游戏内文字直接读取系统字体 `/system/fonts/HarmonyOS_Sans_SC.ttf`、`HarmonyOS_Sans.ttf`、`HarmonyOS_Sans_TC.ttf` 进行光栅化，应用未内置或分发任何字体文件。

## 完整文本位置

- Cube 引擎许可（类 zlib）：`AC-master/source/README_CUBEENGINE.txt`
- AssaultCube 源代码与许可说明：`AC-master/source/README.txt`
- AssaultCube 完整许可证：`LICENSE`（离线副本）与 <https://assault.cubers.net/docs/license.html>
- SDL3 许可：`entry/src/main/cpp/third_party/SDL/LICENSE.txt`
- ENet 许可：`AC-master/source/enet/LICENSE`
- stb 许可：`entry/src/main/cpp/third_party/stb/stb_image.h`、`stb_vorbis.h` 末尾
- 游戏资源与 OpenArena 音效声明：`acdata.zip` 内 `docs/package_copyrights.txt` 及各目录 `license.txt`
