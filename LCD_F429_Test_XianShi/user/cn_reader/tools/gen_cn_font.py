#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
cn_reader 数据生成器 (PC 端, 不加入 Keil 工程)

功能:
  1. 用 Windows 自带宋体渲染 24x24 点阵, 生成【全 GB2312】字库 (含符号区)
  2. 文中超出 GB2312 的字自动进扩展字表 (仍用同一套点阵渲染)
  3. 把《洛神赋》转成 uint16_t glyph 索引流 + 排版控制码

产物:
  ../font/cn_font_data.c
  ../text/article_luoshenfu.c

依赖: pip install Pillow zhconv
运行: python gen_cn_font.py
"""
import os
import sys

try:
    from PIL import Image, ImageDraw, ImageFont
    import zhconv
except ImportError as e:
    print("[ERR] need: python -m pip install Pillow zhconv ->", e)
    sys.exit(1)

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
FONT_DIR = os.path.join(ROOT, "font")
TEXT_DIR = os.path.join(ROOT, "text")

FONT_W, FONT_H = 24, 24
FONT_PX = 22                       # 用 22px 字渲染后居中放进 24x24 格
DOT_BYTES = (FONT_W // 8) * FONT_H  # 3 * 24 = 72

GB_HI_LO, GB_HI_HI = 0xA1, 0xF7   # GB2312 符号区 + 汉字区
GB_LO_LO, GB_LO_HI = 0xA1, 0xFE
GB_ROWS = GB_HI_HI - GB_HI_LO + 1
GB_COLS = GB_LO_HI - GB_LO_LO + 1
GB_TABLE_SIZE = GB_ROWS * GB_COLS  # 87 * 94 = 8178

IDX_EXTRA_BASE = 0x8000
TOK_PARA = 0xFFF1                  # 段落开始 (段首缩进两字)
TOK_BREAK = 0xFFF2                 # 段落结束 (强制换行)
TOK_END = 0xFFFF

# 禁止出现在行首的标点 (排版禁则)
NO_LINE_START = set("，。、；：？！）》」』”’〕〉】»%,.!?:;)]}")

# 繁简转换会产出个别「扩展 B 区」汉字(码点 > 0xFFFF), 宋体无字形且超出
# uint16 索引表表达能力, 统一回退到 BMP 内的本字/通行写法。
ALIAS = {
    "\U0002CD02": "騑",   # 𬴂 -> 騑 (揽騑辔以抗策)
}

FONT_CANDIDATES = [
    r"C:\Windows\Fonts\simsun.ttc",
    r"C:\Windows\Fonts\simhei.ttf",
    r"C:\Windows\Fonts\msyh.ttc",
]


def load_font():
    for p in FONT_CANDIDATES:
        if os.path.exists(p):
            return ImageFont.truetype(p, FONT_PX, index=0)
    raise RuntimeError("no CJK font found in C:\\Windows\\Fonts")


def render_glyph(font, ch):
    """阴码 + 逐行式 + 顺向(MSB first) + 高位在前, 每行 3 字节, 共 72 字节"""
    img = Image.new("L", (FONT_W, FONT_H), 0)
    d = ImageDraw.Draw(img)
    try:
        box = d.textbbox((0, 0), ch, font=font)
        w, h = box[2] - box[0], box[3] - box[1]
        x = (FONT_W - w) // 2 - box[0]
        y = (FONT_H - h) // 2 - box[1]
        d.text((x, y), ch, font=font, fill=255)
    except Exception:
        return bytes(DOT_BYTES)
    raw = img.tobytes()  # 576 bytes, row-major
    out = bytearray(DOT_BYTES)
    for row in range(FONT_H):
        base = row * FONT_W
        for col in range(FONT_W):
            if raw[base + col] >= 128:
                out[row * 3 + (col >> 3)] |= 0x80 >> (col & 7)
    return bytes(out)


def gb_index_of(ch):
    """返回 ch 在 GB2312 全表中的下标; 不在 GB2312 返回 -1"""
    try:
        b = ch.encode("gb2312")
    except UnicodeEncodeError:
        return -1
    if len(b) != 2:
        return -1
    hi, lo = b[0], b[1]
    if not (GB_HI_LO <= hi <= GB_HI_HI and GB_LO_LO <= lo <= GB_LO_HI):
        return -1
    return (hi - GB_HI_LO) * GB_COLS + (lo - GB_LO_LO)


def c_bytes_line(dot):
    return "{" + ",".join("0x%02X" % v for v in dot) + "}"


def build_font_table(font):
    print("[1/3] rendering full GB2312 table: %d glyphs ..." % GB_TABLE_SIZE)
    table = []
    blank = bytes(DOT_BYTES)
    for hi in range(GB_HI_LO, GB_HI_HI + 1):
        for lo in range(GB_LO_LO, GB_LO_HI + 1):
            try:
                ch = bytes([hi, lo]).decode("gb2312")
            except UnicodeDecodeError:
                table.append(blank)
                continue
            table.append(render_glyph(font, ch))
        if (hi - GB_HI_LO) % 20 == 0:
            print("    zone 0x%02X ..." % hi)
    return table


def build_article(font, font_table):
    print("[2/3] parsing article ...")
    src = os.path.join(HERE, "luoshenfu_src.txt")
    with open(src, "r", encoding="utf-8") as f:
        raw = f.read()
    text = zhconv.convert(raw, "zh-cn")   # 繁体底本 -> 简体

    extra_dots, extra_ucs2, extra_map = [], [], {}
    tokens, punct_idx = [], set()

    def glyph_index(ch):
        ch = ALIAS.get(ch, ch)
        i = gb_index_of(ch)
        if i >= 0:
            return i
        cp = ord(ch)
        if cp > 0xFFFF:
            raise RuntimeError("non-BMP char U+%04X %r needs an ALIAS entry" % (cp, ch))
        if cp not in extra_map:
            extra_map[cp] = IDX_EXTRA_BASE + len(extra_dots)
            extra_dots.append(render_glyph(font, ch))
            extra_ucs2.append(cp)
        return extra_map[cp]

    for line in text.splitlines():
        line = line.strip().replace("\u3000", "")
        if not line:
            continue
        tokens.append(TOK_PARA)
        for ch in line:
            if ch.isspace():
                continue
            idx = glyph_index(ch)
            tokens.append(idx)
            if ch in NO_LINE_START:
                punct_idx.add(idx)
        tokens.append(TOK_BREAK)
    tokens.append(TOK_END)

    # 标题: 洛神赋
    title = [glyph_index(c) for c in "洛神赋"] + [TOK_END]

    print("    chars=%d  gb2312=%d  extra=%d  uniq_punct=%d" %
          (len(tokens), len(font_table), len(extra_dots), len(punct_idx)))
    if extra_ucs2:
        print("    extra chars: " + "".join(chr(c) for c in extra_ucs2))
    return tokens, sorted(punct_idx), title, extra_dots, extra_ucs2


def write_outputs(table, tokens, punct, title, extra_dots, extra_ucs2):
    print("[3/3] writing C sources ...")
    p = os.path.join(FONT_DIR, "cn_font_data.c")
    with open(p, "w", encoding="ascii", newline="\n") as f:
        f.write("/* AUTO-GENERATED by tools/gen_cn_font.py -- DO NOT EDIT BY HAND */\n")
        f.write("/* Full GB2312 24x24 dot matrix: %d slots x %d bytes = %d bytes RO-data */\n"
                % (GB_TABLE_SIZE, DOT_BYTES, GB_TABLE_SIZE * DOT_BYTES))
        f.write('#include "cn_reader/font/cn_font.h"\n\n')
        f.write("const uint16_t g_cn_font_extra_count = %d;\n\n" % len(extra_dots))
        f.write("const uint8_t g_cn_font_gb2312[CN_GB2312_TABLE_SIZE][CN_FONT_DOT_BYTES] = {\n")
        f.write(",\n".join(c_bytes_line(d) for d in table))
        f.write("\n};\n\n")
        f.write("const uint8_t g_cn_font_extra[][CN_FONT_DOT_BYTES] = {\n")
        if extra_dots:
            f.write(",\n".join(c_bytes_line(d) for d in extra_dots))
        else:
            f.write("{" + ",".join(["0x00"] * DOT_BYTES) + "}")
        f.write("\n};\n\n")
        f.write("const uint16_t g_cn_font_extra_ucs2[] = {\n")
        f.write(",".join("0x%04X" % c for c in extra_ucs2) if extra_ucs2 else "0x0000")
        f.write("\n};\n")
    print("    %s  (%.1f KB)" % (p, os.path.getsize(p) / 1024.0))

    p = os.path.join(TEXT_DIR, "article_luoshenfu.c")
    with open(p, "w", encoding="ascii", newline="\n") as f:
        f.write("/* AUTO-GENERATED by tools/gen_cn_font.py -- DO NOT EDIT BY HAND */\n")
        f.write('#include "cn_reader/text/article_luoshenfu.h"\n\n')
        f.write("const uint16_t g_article_luoshenfu[] = {\n")
        for i in range(0, len(tokens), 16):
            f.write("    " + ",".join("0x%04X" % t for t in tokens[i:i + 16]) + ",\n")
        f.write("};\n")
        f.write("const uint16_t g_article_luoshenfu_len =\n"
                "    (uint16_t)(sizeof(g_article_luoshenfu) / sizeof(g_article_luoshenfu[0]));\n\n")
        f.write("const uint16_t g_article_luoshenfu_title[] = {\n    ")
        f.write(",".join("0x%04X" % t for t in title))
        f.write("\n};\n")
        f.write("const uint16_t g_article_luoshenfu_title_len =\n"
                "    (uint16_t)(sizeof(g_article_luoshenfu_title) / sizeof(g_article_luoshenfu_title[0]));\n\n")
        f.write("const uint16_t g_article_luoshenfu_punct[] = {\n    ")
        f.write(",".join("0x%04X" % t for t in punct) if punct else "0xFFFF")
        f.write("\n};\n")
        f.write("const uint16_t g_article_luoshenfu_punct_len =\n"
                "    (uint16_t)(sizeof(g_article_luoshenfu_punct) / sizeof(g_article_luoshenfu_punct[0]));\n")
    print("    %s  (%.1f KB)" % (p, os.path.getsize(p) / 1024.0))


def main():
    font = load_font()
    table = build_font_table(font)
    tokens, punct, title, extra_dots, extra_ucs2 = build_article(font, table)
    write_outputs(table, tokens, punct, title, extra_dots, extra_ucs2)
    total = GB_TABLE_SIZE * DOT_BYTES + len(extra_dots) * DOT_BYTES
    print("[OK] RO data = %.1f KB (F429 IROM = 1024 KB)" % (total / 1024.0))


if __name__ == "__main__":
    main()
