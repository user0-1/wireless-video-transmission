#!/usr/bin/env python3
"""校核无线图传工程基线中的结构尺寸、CRC、分片与码率。"""
from pathlib import Path
import math
import struct
import zlib

ROOT = Path(__file__).resolve().parents[1]
HEADER_FORMAT = "!IBBHHHHHIIIIQII"
RECORD_FORMAT = "<IHHIQII"
INDEX_FORMAT = "<IQIQ"

assert struct.calcsize(HEADER_FORMAT) == 48
assert struct.calcsize(RECORD_FORMAT) == 28
assert struct.calcsize(INDEX_FORMAT) == 24
assert zlib.crc32(b"123456789") == 0xCBF43926
assert 12 * 128 * 1024 == 1536 * 1024
assert 1400 + 48 + 8 + 20 == 1476

expected_rates = {20_000: 5.0736, 35_000: 8.8560, 50_000: 12.65664}
for frame_bytes, expected in expected_rates.items():
    fragments = math.ceil(frame_bytes / 1400)
    bitrate = (frame_bytes + fragments * 76) * 30 * 8 / 1_000_000
    assert math.isclose(bitrate, expected, rel_tol=0, abs_tol=1e-9)
    print(
        f"JPEG={frame_bytes // 1000} KB: {fragments} 片/帧, "
        f"{fragments * 30} 包/s, {bitrate:.5f} Mbps"
    )

required = [
    "方案文档/01_总体方案设计.md",
    "方案文档/02_摄像头端与地面站端详细设计.md",
    "方案文档/03_原型实施与测试计划.md",
    "方案文档/04_工程实现基线与验收追踪.md",
    "资料文档/01_图像编解码算法详解与推荐.md",
    "资料文档/02_摄像头与主控硬件选型.md",
    "资料文档/03_WiFi传输与码率估算.md",
]
for relative in required:
    path = ROOT / relative
    assert path.is_file(), f"缺少文档: {relative}"
    text = path.read_text(encoding="utf-8")
    assert "36 B 头" not in text and "固定 **36 字节**" not in text, relative

print("结构尺寸: 视频头 48 B，录像记录头 28 B，索引 24 B")
print("CRC 检查串: 0xCBF43926；帧池初值: 1.5 MiB；最大 IPv4 数据报: 1476 B")
print(f"文档与过期 36 B 头检查通过，共 {len(required)} 份 Markdown 文档")
