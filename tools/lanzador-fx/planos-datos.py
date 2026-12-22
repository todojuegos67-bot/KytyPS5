#!/usr/bin/env python3
# (lanzador-fx4) Makes src/port/ds-fog-fx-planos-datos.inc from fondo-launcher.jpg: the two figures as planes in depth, so the
# fog and the dust pass in front of and behind them. Hand-drawn outlines, refined with GrabCut and a guided filter (soft
# edges). Two grey PNG at half the picture's size: the knight (1) and the giant with its sword and shield (2).
#   python3 planos-datos.py <fondo-launcher.jpg> <out.inc> [preview.png]
import sys, io
import numpy as np, cv2
from PIL import Image

KNIGHT = [(415,303),(430,310),(438,325),(438,343),(455,352),(463,370),(464,388),(456,400),(455,420),(465,440),(480,470),(487,490),(495,515),(500,522),(505,512),(513,510),(513,520),(520,535),(530,542),(600,592),(700,665),(763,718),(755,716),(700,680),(600,608),(530,555),(505,545),(500,560),(494,562),(495,545),(480,535),(465,525),(455,520),(455,530),(465,545),(475,560),(480,575),(490,590),(490,610),(478,630),(470,645),(470,665),(475,685),(495,700),(515,710),(520,725),(480,728),(440,725),(400,725),(395,715),(398,690),(400,670),(412,650),(410,620),(415,595),(408,580),(400,585),(395,600),(370,615),(360,625),(350,600),(335,640),(320,670),(305,660),(295,665),(280,650),(250,670),(230,665),(210,685),(160,690),(140,680),(145,655),(160,640),(105,615),(110,600),(135,570),(110,575),(110,560),(70,570),(95,550),(80,520),(75,512),(110,515),(150,500),(200,472),(225,462),(250,425),(285,380),(298,362),(305,375),(335,358),(355,350),(365,335),(395,333),(393,322),(400,308)]
GIANT = [(403,137),(450,155),(500,180),(560,215),(592,228),(640,258),(700,295),(745,318),(750,335),(765,330),(800,308),(830,302),(817,285),(818,235),(838,218),(845,212),(860,208),(866,200),(880,198),(870,180),(865,175),(873,150),(880,143),(865,100),(868,98),(885,140),(900,143),(915,155),(925,160),(920,185),(930,185),(935,175),(945,190),(960,195),(975,187),(990,200),(1008,205),(1018,210),(1020,190),(1012,160),(987,140),(1003,125),(1018,118),(1012,90),(990,75),(978,18),(985,16),(1000,28),(1050,35),(1065,30),(1095,35),(1130,60),(1150,90),(1167,130),(1155,190),(1162,240),(1185,290),(1190,340),(1205,410),(1250,455),(1270,495),(1290,550),(1310,590),(1333,648),(1250,628),(1190,615),(1110,612),(1065,610),(1072,628),(1080,650),(1085,680),(1090,705),(975,705),(975,680),(985,655),(980,620),(985,600),(975,565),(960,545),(950,520),(945,500),(938,465),(945,445),(935,430),(915,425),(880,430),(865,440),(850,470),(835,500),(848,510),(848,540),(845,570),(838,600),(845,625),(855,645),(860,660),(855,690),(720,690),(722,665),(745,640),(750,610),(762,595),(758,560),(752,540),(755,520),(747,500),(745,480),(755,462),(765,455),(768,437),(785,415),(800,390),(808,380),(795,370),(775,372),(760,375),(745,365),(740,350),(725,350),(712,340),(700,325),(690,318),(640,285),(590,255),(570,245),(555,238),(500,200),(450,170)]
GIANT_HOLES = [[(975,272),(990,285),(1003,305),(1012,325),(1015,340),(1002,343),(1015,365),(1022,385),(1010,385),(998,350),(985,330),(970,310),(958,295)], [(790,348),(828,338),(822,352),(808,372),(788,360)]]
# (thin parts GrabCut must keep: polylines, width)
KEEP = {1: [([(515,532),(610,600),(700,671),(757,714)], 5)], 2: [([(415,142),(500,190),(600,241),(700,304),(780,355)], 5), ([(867,104),(881,146)], 3)]}

SURE = {1: [(520,537),(530,545),(600,594),(700,667),(756,713),(700,677),(600,606),(530,553),(512,543)], 2: [(948,470),(1000,590),(988,592),(960,540),(949,505)]}

def fill(shape, poly):
    m = np.zeros(shape, np.uint8)
    cv2.fillPoly(m, [np.array(poly, np.int32)], 255)
    return m

def guided(I, p, r, eps):
    b = lambda a: cv2.boxFilter(a, -1, (2 * r + 1, 2 * r + 1))
    mI, mp = b(I), b(p)
    a = (b(I * p) - mI * mp) / (b(I * I) - mI * mI + eps)
    return b(a) * I + b(mp - a * mI)

def plane(im, poly, holes, keep, yes, band, it=6):
    m = fill(im.shape[:2], poly)
    for h in holes: m[fill(im.shape[:2], h) > 0] = 0
    k = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (2 * band + 1, 2 * band + 1))
    sure, maybe = cv2.erode(m, k), cv2.dilate(m, k)
    for h in holes: maybe[cv2.erode(fill(im.shape[:2], h), np.ones((5, 5))) > 0] = 0
    sure[fill(im.shape[:2], yes) > 0] = 255
    for pts, w in keep: cv2.polylines(sure, [np.array(pts, np.int32)], False, 255, w)
    gc = np.where(sure > 0, cv2.GC_FGD, np.where(maybe == 0, cv2.GC_BGD, np.where(m > 0, cv2.GC_PR_FGD, cv2.GC_PR_BGD))).astype(np.uint8)
    # (locally: tiles, each with its own colour models, so that dark cloth and dark wall are told apart where they meet)
    H, W = m.shape
    acc, wgt = np.zeros((H, W), np.float32), np.zeros((H, W), np.float32)
    lab = cv2.cvtColor(cv2.bilateralFilter(im, 5, 25, 3), cv2.COLOR_BGR2Lab)
    S, st = 260, 130
    for y in range(0, H, st):
        for x in range(0, W, st):
            g = gc[y:y + S, x:x + S].copy()
            if g.shape[0] < 40 or g.shape[1] < 40 or not ((g == 1).any() and (g == 0).any() and ((g == 2) | (g == 3)).any()): 
                acc[y:y + S, x:x + S] += (g & 1) * 1.0; wgt[y:y + S, x:x + S] += 1.0; continue
            try:
                g, _, _ = cv2.grabCut(lab[y:y + S, x:x + S].copy(), g, None, np.zeros((1, 65)), np.zeros((1, 65)), it, cv2.GC_INIT_WITH_MASK)
            except cv2.error: pass
            acc[y:y + S, x:x + S] += (g & 1) * 1.0; wgt[y:y + S, x:x + S] += 1.0
    r = (acc / np.maximum(wgt, 1) > 0.5).astype(np.uint8)
    n, l, s, _ = cv2.connectedComponentsWithStats(r)
    for i in range(1, n):
        if s[i, 4] < 60: r[l == i] = 0
    n, l, s, _ = cv2.connectedComponentsWithStats(1 - r)
    for i in range(1, n):
        if s[i, 4] < 60: r[l == i] = 1
    gray = cv2.cvtColor(im, cv2.COLOR_BGR2GRAY).astype(np.float32) / 255
    soft = np.clip((guided(gray, cv2.GaussianBlur(r.astype(np.float32), (0, 0), 0.7), 3, 0.0015) - 0.12) / 0.76, 0, 1)
    soft[cv2.dilate(r, np.ones((5, 5))) == 0] = 0
    soft[cv2.erode(r, np.ones((5, 5))) == 1] = 1
    return soft

if __name__ == "__main__":
    im = cv2.imread(sys.argv[1])
    H, W = im.shape[:2]
    a = plane(im, KNIGHT, [], KEEP[1], SURE[1], 9)
    b = plane(im, GIANT, GIANT_HOLES, KEEP[2], SURE[2], 6)
    if len(sys.argv) > 3:
        o = im.astype(np.float32) * 0.8 + 40
        o = o * (1 - 0.6 * a[..., None]) + np.array([40, 60, 255], np.float32) * 0.6 * a[..., None]
        o = o * (1 - 0.6 * b[..., None]) + np.array([60, 230, 60], np.float32) * 0.6 * b[..., None]
        cv2.imwrite(sys.argv[3], np.clip(o, 0, 255).astype(np.uint8))
    out = ["// (lanzador-fx4) Made by tools/lanzador-fx/planos-datos.py from fondo-launcher.jpg: do not edit. The planes in depth of the picture,",
           "// grey PNGs of half its size (255: it is there): kKnight, and kGiant (with its sword and its shield).",
           "namespace FogFxPlanesData {"]
    for name, m in (("Knight", a), ("Giant", b)):
        m = cv2.resize(m, ((W + 1) // 2, (H + 1) // 2), interpolation=cv2.INTER_AREA)
        g = np.clip(m * 15 + 0.5, 0, 15).astype(np.uint8) * 17 # (16 levels: a soft edge is 3 px wide)
        f = io.BytesIO(); Image.fromarray(g).quantize(16).convert("L").save(f, "PNG", optimize=True)
        d = f.getvalue()
        out.append("constexpr int k%sBytes = %d;" % (name, len(d)))
        # (as a string, the way of ds-fog-fx-cielo-datos.inc's: chunks, octal escapes, no trigraphs)
        out.append("const unsigned char k%s[] = {" % name)
        for i in range(0, len(d), 40): out.append(",".join(str(v) for v in d[i:i + 40]) + ",")
        out.append("};")
        print(name, g.shape, len(d), "bytes")
    out += ["constexpr int kW = %d, kH = %d;" % ((W + 1) // 2, (H + 1) // 2), "} // namespace FogFxPlanesData", ""]
    open(sys.argv[2], "w").write("\n".join(out))
