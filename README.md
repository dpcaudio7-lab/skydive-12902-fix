# Skydive -12902 修复（AMD 显卡 / 黑苹果）

Skydive 报 -12902，是因为它要的“低延迟编码”AMD 显卡在 macOS 上不支持。这个小工具让它改用普通硬件编码，就能连上。只改内存，不动 Skydive 和系统的文件。

**[下载工具包](../../releases/latest)**（在 Assets 里选 `skydive-12902-fix.zip`，不要用绿色的 Code 按钮下载）

> **English:** On Intel Macs and Hackintoshes with only an AMD GPU, OpenAI Skydive fails with `-12902` because AMD's macOS driver has no low-latency encoder. This tool makes running Skydive processes ignore that request, so they get the normal hardware encoder. It changes memory only. It needs SIP's Debugging Restrictions off (`csr-active-config` bit `0x4`), which lowers system security. Tested on one machine: macOS 26.7.5 (25G450), RX 6600 XT. Based on [VCNEncodeFix](https://github.com/DrogaBox/ryzenstatus-utils) by DrogaBox (MIT).

## 适合谁

- Intel 处理器，只有 AMD 显卡，没有核显
- 系统是 macOS 26.7.5 (25G450)
- Skydive 打不开或一直连不上，日志里有 -12902

工具里也有 26.7.3 和 26.7.4 的数据，但没有实测过。其他版本它会自动拒绝，不做任何修改。

实测成功的配置：

| 项目 | 配置 |
| --- | --- |
| 系统 | macOS 26.7.5 (25G450) |
| 显卡 | RX 6600 XT |
| 处理器 | i9-9980XE，无核显 |
| 机型 (SMBIOS) | MacPro7,1 |
| Skydive | 26.1217.1002610 |

## 代价

**必须关掉 SIP 的“调试限制”，系统防护会降低。** 关掉以后，拿到你开机密码授权的程序，可以读取和修改其他正在运行的程序，包括系统程序。来路不明的软件不要给它输密码。

这不是 OpenAI 官方的办法，出了问题要自己承担。不急着用的话，等官方更新更省心。

## 动手之前

**先备份 EFI，再往下做。** 改错 EFI 可能开不了机。

- 挂载 EFI 分区，把整个 `EFI` 文件夹复制到别的地方
- 准备一个能启动的 U 盘，里面放同一份 EFI
- 保存手上的工作，后面要重启一次

挂载 EFI 可以用 Hackintool，也可以用终端。先看编号，再把 `disk1s1` 换成你自己的：

```
diskutil list | grep EFI
sudo diskutil mount disk1s1
```

`config.plist` 里有你的序列号，不要把 EFI 直接发给别人。

## 第一步：检查

1. 解压工具包，双击“1 检查”。第一次会先编译，如果提示缺少命令行工具，按提示装好再双击一次。
2. 如果被系统拦住，点“完成”，再到“系统设置 → 隐私与安全性”里点“仍要打开”。
3. 看结果：

| 显示的内容 | 怎么办 |
| --- | --- |
| 可以用 | 跳到第三步 |
| 位置都核对上了，但系统保护开着 | 做第二步 |
| 这个系统版本对不上 | 停下，这个版本用不了 |

这一步只看不改，也不用密码。

## 第二步：关闭 SIP 的调试限制

1. 用 OpenCore 配置工具打开 EFI 里的 `config.plist`。
2. 找到 `NVRAM → Add → 7C436110-AB2A-4BBB-A880-FE41995C9F82 → csr-active-config`。
3. 只改第一个字节，在原来的基础上加 4（十六进制）。常见的值：

   | 原来 | 改成 |
   | --- | --- |
   | `00000000` | `04000000` |
   | `03080000` | `07080000` |
   | `67080000`、`FF0F0000`、`6F020000` | 已经包含，不用改 |

4. 确认同一个编号的 `NVRAM → Delete` 列表里也有 `csr-active-config`。没有就加上，否则新值可能不生效。
5. 保存，重启。
6. 再双击“1 检查”，应该看到 `Debugging Restrictions: disabled` 和“可以用”。

不要运行 `csrutil disable`，没必要把 SIP 整个关掉。

## 第三步：开启修复

1. 双击“2 开启修复”，输入开机密码。输入时屏幕上不显示字，是正常的。
2. 窗口开着别关，然后打开 Skydive。
3. 窗口里出现下面这样的一行，就是改好了：

   ```
   pid 1852 (skydive, Skydive): llrc client: patched
   ```

4. 让 Skydive 做件简单的事试试，比如“打开计算器”。提示连接失败就点一次 Retry。

以后每次用 Skydive，只要重复第三步。

## 还原和更新

- **临时还原：** 退出 Skydive，关掉窗口。
- **彻底还原：** 把 `csr-active-config` 改回原来的值，重启，再删掉工具文件夹。
- **macOS 更新后：** 先双击“1 检查”。显示对不上，就要等工具适配新版本。
- **Skydive 更新后：** 一般不影响，重新打开就行。
- **官方修好后：** 按“彻底还原”做一遍，把调试限制开回来。

## 常见问题

**改了 EFI，检查还是说系统保护开着**

先确认已经重启过。重启过还不行，检查 `Delete` 列表里有没有 `csr-active-config`，以及改的是不是开机用的那份 EFI。

**已经显示 patched，还是连不上**

-12902 不是唯一的原因。再检查账号套餐、地区、网络，以及屏幕录制和辅助功能权限。

**苹果原装的 Intel Mac 能用吗**

原装 Mac Pro 也有人报同样的错误，原理上可以，但没有实测。原装机没有 OpenCore，SIP 要在恢复模式里设置。

**其他 AMD 显卡能用吗**

工具不改显卡驱动，原理上可以，目前只在 RX 6600 XT 上试过。

**能不能直接替换 Skydive 里的文件**

不建议。签名会失效，权限可能要重新授权，更新后也会被覆盖。

## 来源和许可

核心办法来自 DrogaBox 的 [VCNEncodeFix](https://github.com/DrogaBox/ryzenstatus-utils/blob/gpu-encode-1.5.0/GPU/encode/README.md)，MIT 许可，见 [LICENSE](LICENSE)。这里只取了处理 -12902 的那一项，加上了 macOS 26.7.5 和 Skydive 的支持。

与 OpenAI、苹果、AMD 无关。按原样提供，不保证适合你的机器。

更多人的反馈在 [openai/codex#68518](https://github.com/openai/codex/issues/68518)。
