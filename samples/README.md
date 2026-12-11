# 数据样本

| 文件 | 来源 |
|---|---|
| [bench-simulated.jsonl](bench-simulated.jsonl) · [bench-simulated.csv](bench-simulated.csv) | 主机测试夹具生成的三条记录，涵盖外设缺席、预热及有效气体读数。中间省略了采样，序号有跳跃。 |
| [usb-bench-1.0.1.csv](usb-bench-1.0.1.csv) | 1.0.1 实板 USB 流，保留 30 条连续记录，序号 265–294。公开副本的设备名为 BENCH-01，主机接收时间列留空。 |
| [nand-bench-measured.jsonl](nand-bench-measured.jsonl) | 同次开机的 59 条板载记录，序号从 0 到 290，每五个样本一条。与实时 CSV 重叠的六条记录可按序号逐字段比对。 |

实板测试条件为 USB 供电、数字传感器缺席、粉尘和泵关闭。原始 JSON 中的 `null` 表示缺测。用 `seq` 对齐记录，用 `uptime_ms` 计算同次开机的采样间隔。

从仓库根目录运行以下命令，可将机内文件转成 CSV。将输出路径指定为一个新文件名。

```bash
python3 tools/export_csv.py --input samples/nand-bench-measured.jsonl \
    --out bench-download.csv --device BENCH-01 --position bench
```
