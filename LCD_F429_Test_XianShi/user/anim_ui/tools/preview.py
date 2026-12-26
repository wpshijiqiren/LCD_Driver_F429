#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
按 anim_ui.c 的同一套两档布局渲染 PC 预览, 不加入 Keil 工程.
默认主图 = 3.2 寸 ILI9341 竖屏 240x320 (与板上实际一致).
运行: python preview.py
产物: anim_preview.png / anim_preview.gif (小屏), anim_preview_large.png (大屏参考)
"""
import math
import os
from datetime import datetime

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
WAVE_PERCENT = 45


def rgb565(r, g, b):
    c = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
    return (((c >> 11) & 0x1F) * 255 // 31,
            ((c >> 5) & 0x3F) * 255 // 63,
            (c & 0x1F) * 255 // 31)


PAL_SRC = [
    (255, 70, 70), (255, 160, 32), (255, 232, 64), (160, 255, 80),
    (48, 240, 160), (48, 208, 255), (96, 128, 255), (192, 96, 255),
    (255, 96, 200), (255, 96, 128), (64, 255, 224), (200, 255, 64),
]
PAL = [rgb565(*c) for c in PAL_SRC]
BG = rgb565(10, 10, 22)
PANEL = rgb565(20, 20, 40)
GRID = rgb565(38, 38, 66)
DIM = rgb565(120, 128, 160)

_FONT_CACHE = {}


def font(px):
    px = max(8, int(px * 0.90))       # 逼近 C 里 size/2 的等宽字符宽度
    if px not in _FONT_CACHE:
        for p in (r"C:\Windows\Fonts\consola.ttf",
                  r"C:\Windows\Fonts\arial.ttf",
                  r"C:\Windows\Fonts\simhei.ttf"):
            if os.path.exists(p):
                _FONT_CACHE[px] = ImageFont.truetype(p, px)
                break
        else:
            _FONT_CACHE[px] = ImageFont.load_default()
    return _FONT_CACHE[px]


def rect(d, x, y, w, h, c):
    if w > 0 and h > 0:
        d.rectangle([x, y, x + w - 1, y + h - 1], fill=c)


def box(d, x, y, w, h, c):
    d.rectangle([x, y, x + w - 1, y + h - 1], outline=c)


def layout(w, h):
    """与 anim_ui.c / layout_calc() 完全一致"""
    compact = (w < 400) or (h < 400)
    if compact:
        L = dict(pad=6, bar_h=4, header_h=20, clock_h=56, foot_h=22,
                 label_size=12, time_size=24, date_size=16,
                 rp_w=60, rp_h=24, rp_r=6)
        L['rp_x'] = w - L['rp_w'] - L['pad']
        L['rp_y'] = L['header_h'] + 26
        L['rp_cx'] = L['rp_x'] + 10
        L['rp_cy'] = L['rp_y'] + 12
    else:
        L = dict(pad=12, bar_h=8, header_h=40, clock_h=108, foot_h=44,
                 label_size=16, time_size=32, date_size=24,
                 rp_w=116, rp_h=84, rp_r=14)
        L['rp_x'] = w - 128
        L['rp_y'] = L['header_h'] + 24
        L['rp_cx'] = w - 106
        L['rp_cy'] = L['header_h'] + 66
    if w < 200 or L['rp_x'] < L['pad']:
        L['rp_x'] = 0

    L['w'], L['h'], L['compact'] = w, h, compact
    L['clock_y'] = L['header_h']
    L['wave_y'] = L['header_h'] + L['clock_h']
    fixed = L['header_h'] + L['clock_h'] + L['foot_h']
    wave_h = h * WAVE_PERCENT // 100
    left = h - fixed - wave_h
    if left < 24:
        wave_h = h * 40 // 100
        left = h - fixed - wave_h
        if left < 8:
            left = 8
    L['wave_h'] = wave_h
    L['bars_h'] = left
    L['bars_y'] = L['wave_y'] + wave_h
    L['foot_y'] = L['bars_y'] + L['bars_h']
    L['wave_draw_h'] = wave_h - 6 if wave_h > 6 else 1
    L['bars_draw_h'] = L['bars_h'] - 6 if L['bars_h'] > 6 else 1
    return L


def render(w, h, phase_deg, shot_time):
    L = layout(w, h)
    im = Image.new("RGB", (w, h), BG)
    d = ImageDraw.Draw(im)
    ph = math.radians(phase_deg)
    P = L['pad']
    f_lab = font(L['label_size'])
    f_time = font(L['time_size'])
    f_date = font(L['date_size'])

    # 顶栏
    rect(d, 0, 0, w, L['header_h'], PANEL)
    seg = w // 16
    shift = int(phase_deg // 12) % len(PAL)
    for i in range(16):
        bw2 = seg if i < 15 else w - 15 * seg
        rect(d, i * seg, 0, bw2, L['bar_h'], PAL[(i + shift) % len(PAL)])
    title = "F429 COLOR DASH" if L['compact'] else "STM32F429  COLORFUL DASHBOARD"
    d.text((P, 6 if L['compact'] else 18), title, font=f_lab, fill=PAL[2])

    # 时钟
    y0 = L['clock_y']
    t = shot_time
    rect(d, 0, y0, w, L['clock_h'], BG)
    if not L['compact']:
        d.text((P, y0 + 8), "REAL-TIME CLOCK / SW RTC", font=f_lab, fill=PAL[3])
    cw = L['time_size'] // 2
    ty = y0 + (6 if L['compact'] else 30)
    px = P
    d.text((px, ty), "%02d" % t.hour, font=f_time, fill=PAL[0]); px += 2 * cw
    d.text((px, ty), ":", font=f_time, fill=PAL[2]);             px += cw
    d.text((px, ty), "%02d" % t.minute, font=f_time, fill=PAL[4]); px += 2 * cw
    d.text((px, ty), ":", font=f_time, fill=PAL[2]);             px += cw
    d.text((px, ty), "%02d" % t.second, font=f_time, fill=PAL[8])

    dw = L['date_size'] // 2
    dy = ty + L['time_size'] + (2 if L['compact'] else 8)
    px = P
    d.text((px, dy), "%04d" % t.year, font=f_date, fill=PAL[5]); px += 4 * dw
    d.text((px, dy), "-", font=f_date, fill=PAL[2]);             px += dw
    d.text((px, dy), "%02d" % t.month, font=f_date, fill=PAL[3]); px += 2 * dw
    d.text((px, dy), "-", font=f_date, fill=PAL[2]);             px += dw
    d.text((px, dy), "%02d" % t.day, font=f_date, fill=PAL[1]);  px += 3 * dw
    d.text((px, dy), t.strftime("%a").upper(), font=f_date, fill=PAL[9])

    # 呼吸灯面板
    if L['rp_x'] > 0:
        rect(d, L['rp_x'], L['rp_y'], L['rp_w'], L['rp_h'], PANEL)
        box(d, L['rp_x'], L['rp_y'], L['rp_w'], L['rp_h'], GRID)
        cx, cy, r_max = L['rp_cx'], L['rp_cy'], L['rp_r']
        step = 2 * r_max + 6
        for i in range(3):
            v = math.sin(ph + i * 85 * 2 * math.pi / 256)
            r = max(4, 4 + int((v + 1) / 2 * (r_max - 4)))
            c = PAL[(i * 3 + 1) % len(PAL)]
            d.ellipse([cx + i * step - r, cy - r, cx + i * step + r, cy + r], fill=c)

    # 波形区 (整块给曲线)
    wx, wy = P, L['wave_y'] + 3
    ww, wh = w - 2 * P, L['wave_draw_h']
    rect(d, wx, wy, ww, wh, PANEL)
    for i in range(1, 4):
        d.line([(wx, wy + wh * i // 4), (wx + ww, wy + wh * i // 4)], fill=GRID)
    for i in range(1, 8):
        gx = wx + ww * i // 8
        d.line([(gx, wy), (gx, wy + wh)], fill=GRID)
    amp = wh // 3
    for freq, a, color, p in [
        (1, amp, PAL[0], ph),
        (2, amp * 3 // 4, PAL[5], ph + math.pi),
        (3, amp // 2, PAL[8], -ph + 3 * math.pi / 2),
    ]:
        pts = []
        for px2 in range(0, ww, 3):
            yy = wy + wh // 2 - math.sin(2 * math.pi * freq * px2 / ww + p) * a
            pts.append((wx + px2, max(wy, min(wy + wh - 1, yy))))
        d.line(pts, fill=color, width=2)
    box(d, wx, wy, ww, wh, GRID)
    lab_w = "SINE 3CH" if L['compact'] else "SINE WAVE / 3CH"
    lw = 54 if L['compact'] else 126
    rect(d, wx + 2, wy + 2, lw, L['label_size'] + 4, PANEL)
    d.text((wx + 4, wy + 3), lab_w, font=f_lab, fill=PAL[2])

    # 频谱区
    bx, by = P, L['bars_y'] + 3
    bw, bh = ww, L['bars_draw_h']
    rect(d, bx, by, bw, bh, PANEL)
    gap, n = 3, 16
    barw = (bw - gap * (n + 1)) // n
    for i in range(n):
        v = math.sin(ph + i * 13 * 2 * math.pi / 256)
        hgt = max(3, int((v + 1) / 2 * (bh - 6)))
        xx = bx + gap + i * (barw + gap)
        rect(d, xx, by + bh - 2 - hgt, barw, hgt,
             PAL[(i + int(phase_deg // 16)) % len(PAL)])
    box(d, bx, by, bw, bh, GRID)
    lab_b = "SPEC 16B" if L['compact'] else "SPECTRUM / 16 BAND"
    lw2 = 54 if L['compact'] else 150
    rect(d, bx + 2, by + 2, lw2, L['label_size'] + 4, PANEL)
    d.text((bx + 4, by + 3), lab_b, font=f_lab, fill=PAL[5])

    # 底栏
    fy = L['foot_y']
    rect(d, 0, fy, w, L['foot_h'], PANEL)
    if L['compact']:
        d.text((P, fy + 5), "F429 180M  FRAME", font=font(12), fill=PAL[2])
        d.text((P + 102, fy + 5), "%05d" % (int(phase_deg // 3) % 100000),
               font=font(12), fill=PAL[5])
    else:
        d.text((P, fy + 8), "STM32F429  180MHz  LIVE", font=font(16), fill=PAL[2])
        d.text((P, fy + 28), "FRAME  %05d    UP  00:00:%02d" %
               (int(phase_deg // 3), t.second), font=font(16), fill=DIM)
    return im


def main():
    now = datetime.now()
    L = layout(240, 320)
    print("3.2寸 240x320: wave=%dpx draw=%dpx (%.1f%% of screen), bars=%dpx" %
          (L['wave_h'], L['wave_draw_h'],
           L['wave_draw_h'] * 100.0 / 320, L['bars_h']))

    render(240, 320, 48, now).save(os.path.join(HERE, "anim_preview.png"))
    frames = [render(240, 320, p, now) for p in range(0, 360, 30)]
    gif = os.path.join(HERE, "anim_preview.gif")
    frames[0].save(gif, save_all=True, append_images=frames[1:],
                   duration=90, loop=0, optimize=True)
    render(480, 800, 48, now).save(os.path.join(HERE, "anim_preview_large.png"))
    print("[OK] anim_preview.png / anim_preview.gif / anim_preview_large.png")


if __name__ == "__main__":
    main()
