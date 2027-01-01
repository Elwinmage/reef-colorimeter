"""
Small two-layer router for the board of generate_pcb.py (no external program).

A* on a grid of 0.25 mm, 8 directions, vias; the connections that cannot pass
rip the tracks in their way, which are routed again at a growing cost. The
ground net is left to the copper areas of both layers. The result is meant to
be checked by the design rules of KiCad, which generate_pcb.py does.
"""
import heapq
import math

import numpy as np
import pcbnew

G = 0.25                    # grid, mm
VIA_D, VIA_H = 0.8, 0.4
S2 = math.sqrt(2)
DIRS = [(1, 0, 1), (0, 1, 1), (-1, 0, 1), (0, -1, 1), (1, 1, S2), (1, -1, S2), (-1, 1, S2), (-1, -1, S2)]


def mm(v):
    return v / 1e6


def layers(pad):
    """Copper layers of a pad: both for a through-hole one."""
    if pad.GetAttribute() == pcbnew.PAD_ATTRIB_SMD:
        return (1,) if pad.IsOnLayer(pcbnew.B_Cu) else (0,)
    return (0, 1)


class Router:
    def __init__(self, board, box, width, clearance, keepouts=(), skip=("GND",), edge=0.5):
        self.board, self.width, self.clr = board, width, clearance
        self.x0, self.y0, self.x1, self.y1 = box
        self.nx, self.ny = int(round((self.x1 - self.x0) / G)) + 1, int(round((self.y1 - self.y0) / G)) + 1
        self.X = self.x0 + G * np.arange(self.nx)[:, None]
        self.Y = self.y0 + G * np.arange(self.ny)[None, :]
        self.edge = edge
        self.keepouts = keepouts            # (layer, x0, y0, x1, y1) no track there
        self.pads = []                      # (net, cx, cy, hx, hy, pad)
        for fp in board.GetFootprints():
            for p in fp.Pads():
                bb = p.GetBoundingBox()
                c, h = bb.GetCenter(), (mm(bb.GetWidth()) / 2, mm(bb.GetHeight()) / 2)
                self.pads.append((p.GetNetname(), mm(c.x), mm(c.y), h[0], h[1], p))
        self.pads.sort(key=lambda p: p[1:3])  # same board, same tracks, at every run
        self.tracks = {}                    # connection id -> (net, [(layer, x0, y0, x1, y1)], [(x, y)])
        self.hist = np.zeros((2, self.nx, self.ny))
        self.skip = skip

    def w(self, net):
        return self.width(net)

    def rect_dist(self, cx, cy, hx, hy):
        dx = np.maximum(np.abs(self.X - cx) - hx, 0)
        dy = np.maximum(np.abs(self.Y - cy) - hy, 0)
        return np.hypot(dx, dy)

    def window(self, x0, y0, x1, y1, r):
        i0 = max(0, int((min(x0, x1) - r - self.x0) / G) - 1)
        i1 = min(self.nx, int((max(x0, x1) + r - self.x0) / G) + 3)
        j0 = max(0, int((min(y0, y1) - r - self.y0) / G) - 1)
        j1 = min(self.ny, int((max(y0, y1) + r - self.y0) / G) + 3)
        return i0, i1, j0, j1

    def stamp(self, arr, x0, y0, x1, y1, r, value=True):
        """Marks the cells closer than r to the segment."""
        i0, i1, j0, j1 = self.window(x0, y0, x1, y1, r)
        X, Y = self.X[i0:i1], self.Y[:, j0:j1]
        dx, dy = x1 - x0, y1 - y0
        L = dx * dx + dy * dy
        t = np.clip(((X - x0) * dx + (Y - y0) * dy) / L, 0, 1) if L else 0
        d = np.hypot(X - x0 - t * dx, Y - y0 - t * dy)
        arr[i0:i1, j0:j1][d < r - 1e-6] = value

    def static(self, net):
        """Cells closed by the pads of the other nets, the holes, the edge: for tracks, for vias."""
        hw = self.w(net) / 2
        out = np.zeros((2, self.nx, self.ny), bool)
        via = np.zeros((self.nx, self.ny), bool)
        for grow, arrs in ((hw, [out[0], out[1]]), (VIA_D / 2, [via])):
            for a in arrs:
                m = self.edge + grow
                a |= (self.X < self.x0 + m) | (self.X > self.x1 - m) | (self.Y < self.y0 + m) | (self.Y > self.y1 - m)
        for pn, cx, cy, hx, hy, p in self.pads:
            d = self.rect_dist(cx, cy, hx, hy)
            hole = p.GetAttribute() == pcbnew.PAD_ATTRIB_NPTH
            c = 0.35 if hole else max(self.clr(net), self.clr(pn))
            if pn != net or hole or not pn:
                for l in layers(p):
                    out[l] |= d < hw + c
                via |= d < VIA_D / 2 + c
            else:
                via |= d < 0.5              # no via in a pad of its own net: the pad joins both layers
        for layer, x0, y0, x1, y1 in self.keepouts:
            out[layer] |= self.rect_dist((x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2) < hw + 0.2
            via |= self.rect_dist((x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2) < VIA_D / 2 + 0.2
        return out, via

    def others(self, net):
        """Cells taken by the tracks of the other nets: for tracks, for vias."""
        hw = self.w(net) / 2
        soft = np.zeros((2, self.nx, self.ny), bool)
        vsoft = np.zeros((self.nx, self.ny), bool)
        for n, segs, vias in self.tracks.values():
            if n == net:
                for x, y in vias:
                    self.stamp(vsoft, x, y, x, y, VIA_D + 0.25)
                continue
            c = max(self.clr(net), self.clr(n))
            for l, x0, y0, x1, y1 in segs:
                self.stamp(soft[l], x0, y0, x1, y1, self.w(n) / 2 + c + hw)
                self.stamp(vsoft, x0, y0, x1, y1, self.w(n) / 2 + c + VIA_D / 2)
            for x, y in vias:
                for l in (0, 1):
                    self.stamp(soft[l], x, y, x, y, VIA_D / 2 + c + hw)
                self.stamp(vsoft, x, y, x, y, VIA_D + max(c, 0.3))
        return soft, vsoft

    def cell(self, x, y):
        return int(round((x - self.x0) / G)), int(round((y - self.y0) / G))

    def search(self, net, a, b, penalty):
        """Path between two pads (a, b: indexes in self.pads), or None."""
        hard, hvia = self.static(net)
        soft, vsoft = self.others(net)
        pa, pb = self.pads[a], self.pads[b]
        s, e = self.cell(pa[1], pa[2]), self.cell(pb[1], pb[2])
        for c, q in ((s, pa), (e, pb)):
            for l in layers(q[5]):
                hard[l, c[0], c[1]] = False
        goal = layers(pb[5])
        cost = 1 + self.hist + soft * penalty
        # the bottom layer is a little dearer one way, the top the other way: fewer crossings
        start = [(0, 0.0, l, s[0], s[1]) for l in layers(pa[5])]
        best = {(l, s[0], s[1]): 0.0 for l in layers(pa[5])}
        prev = {}
        heap = list(start)
        cl = [cost[0].tolist(), cost[1].tolist()]
        hl = [hard[0].tolist(), hard[1].tolist()]
        hv, vs = hvia.tolist(), vsoft.tolist()
        ex, ey = e
        via_cost = 12

        def h(x, y):
            dx, dy = abs(x - ex), abs(y - ey)
            return max(dx, dy) + (S2 - 1) * min(dx, dy)
        while heap:
            f, g, l, x, y = heapq.heappop(heap)
            if g > best.get((l, x, y), 1e18):
                continue
            if x == ex and y == ey and l in goal:
                path = [(l, x, y)]
                while path[-1] in prev:
                    path.append(prev[path[-1]])
                return path[::-1]
            HL, CL = hl[l], cl[l]
            for k, (dx, dy, d) in enumerate(DIRS):
                i, j = x + dx, y + dy
                if i < 0 or j < 0 or i >= self.nx or j >= self.ny or HL[i][j]:
                    continue
                bias = 1.15 if (dy and not dx and l == 0) or (dx and not dy and l == 1) else 1.0
                ng = g + d * CL[i][j] * bias
                if ng < best.get((l, i, j), 1e18) - 1e-9:
                    best[(l, i, j)] = ng
                    prev[(l, i, j)] = (l, x, y)
                    heapq.heappush(heap, (ng + h(i, j), ng, l, i, j))
            m = 1 - l
            if not hv[x][y] and not hl[m][x][y]:
                ng = g + via_cost + (penalty * 4 if vs[x][y] else 0)
                if ng < best.get((m, x, y), 1e18) - 1e-9:
                    best[(m, x, y)] = ng
                    prev[(m, x, y)] = (l, x, y)
                    heapq.heappush(heap, (ng + h(x, y), ng, m, x, y))
        return None

    def to_tracks(self, path, a, b):
        pts = [(l, self.x0 + G * x, self.y0 + G * y) for l, x, y in path]
        segs, vias = [], []
        i = 0
        while i < len(pts) - 1:
            l, x, y = pts[i]
            if pts[i + 1][0] != l:
                vias.append((x, y))
                i += 1
                continue
            dx, dy = pts[i + 1][1] - x, pts[i + 1][2] - y
            j = i + 1
            while j + 1 < len(pts) and pts[j + 1][0] == l and abs(pts[j + 1][1] - pts[j][1] - dx) < 1e-6 \
                    and abs(pts[j + 1][2] - pts[j][2] - dy) < 1e-6:
                j += 1
            segs.append((l, x, y, pts[j][1], pts[j][2]))
            i = j
        for k, end in ((a, pts[0]), (b, pts[-1])):      # from the grid to the centre of the pad
            p = self.pads[k]
            if math.hypot(p[1] - end[1], p[2] - end[2]) > 1e-3:
                segs.append((end[0], p[1], p[2], end[1], end[2]))
        return segs, vias

    def clashes(self, net, segs, vias):
        """Connections of other nets closer than the clearance to these tracks."""
        bad = []
        mine = [(l, s, self.w(net)) for l, *s in segs] + [(l, [x, y, x, y], VIA_D) for x, y in vias for l in (0, 1)]
        for cid, (n, osegs, ovias) in self.tracks.items():
            if n == net:
                continue
            c = max(self.clr(net), self.clr(n))
            his = [(l, s, self.w(n)) for l, *s in osegs] + [(l, [x, y, x, y], VIA_D) for x, y in ovias for l in (0, 1)]
            if any(l == m and seg_dist(s, t) < (w + v) / 2 + c - 1e-3 for l, s, w in mine for m, t, v in his):
                bad.append(cid)
        return bad

    def connections(self):
        """Spanning tree of the pads of every net: [(net, pad, pad, length)]."""
        nets = {}
        for k, p in enumerate(self.pads):
            if p[0] and p[0] not in self.skip:
                nets.setdefault(p[0], []).append(k)
        out = []
        for net, ks in nets.items():
            done, left = {ks[0]}, set(ks[1:])
            while left:
                d, i, j = min((math.hypot(self.pads[i][1] - self.pads[j][1], self.pads[i][2] - self.pads[j][2]), i, j)
                              for i in sorted(done) for j in sorted(left))
                out.append((net, i, j, d))
                done.add(j)
                left.discard(j)
        return out

    def run(self, max_steps=900):
        con = self.connections()
        queue = sorted(range(len(con)), key=lambda c: con[c][3])
        penalty, steps = 6.0, 0
        while queue and steps < max_steps:
            steps += 1
            c = queue.pop(0)
            net, a, b, _ = con[c]
            path = self.search(net, a, b, penalty)
            if path is None:
                raise SystemExit("no way for %s (%s - %s)" % (net, self.pads[a][5].GetParent().GetReference(),
                                                              self.pads[b][5].GetParent().GetReference()))
            segs, vias = self.to_tracks(path, a, b)
            for o in self.clashes(net, segs, vias):
                for l, x0, y0, x1, y1 in self.tracks[o][1]:
                    self.stamp_add(l, x0, y0, x1, y1)
                del self.tracks[o]
                queue.append(o)
            self.tracks[c] = (net, segs, vias)
            penalty *= 1.01
        print("routed %d connections in %d steps, %d left, %d vias" %
              (len(self.tracks), steps, len(queue), sum(len(t[2]) for t in self.tracks.values())))
        return not queue

    def stamp_add(self, l, x0, y0, x1, y1):
        m = np.zeros((self.nx, self.ny), bool)
        self.stamp(m, x0, y0, x1, y1, 0.6)
        self.hist[l][m] += 0.5

    def write(self):
        V = lambda x, y: pcbnew.VECTOR2I(pcbnew.FromMM(x), pcbnew.FromMM(y))
        nets = self.board.GetNetsByName()
        for net, segs, vias in self.tracks.values():
            for l, x0, y0, x1, y1 in segs:
                t = pcbnew.PCB_TRACK(self.board)
                t.SetStart(V(x0, y0))
                t.SetEnd(V(x1, y1))
                t.SetWidth(pcbnew.FromMM(self.w(net)))
                t.SetLayer(pcbnew.B_Cu if l else pcbnew.F_Cu)
                t.SetNet(nets[net])
                self.board.Add(t)
            for x, y in vias:
                self.add_via(x, y, nets[net])

    def add_via(self, x, y, net):
        v = pcbnew.PCB_VIA(self.board)
        v.SetPosition(pcbnew.VECTOR2I(pcbnew.FromMM(x), pcbnew.FromMM(y)))
        v.SetWidth(pcbnew.FromMM(VIA_D))
        v.SetDrill(pcbnew.FromMM(VIA_H))
        v.SetNet(net)
        self.board.Add(v)

    def stitch(self, net="GND", step=9.0):
        """Ground vias between the two copper areas, where there is room."""
        hard, hvia = self.static(net)
        soft, vsoft = self.others(net)
        free = ~(hvia | vsoft)
        n, k = 0, int(step / G)
        nets = self.board.GetNetsByName()
        for i in range(k // 2, self.nx, k):
            for j in range(k // 2, self.ny, k):
                near = [(abs(u) + abs(v), i + u, j + v) for u in range(-8, 9, 2) for v in range(-8, 9, 2)
                        if 0 <= i + u < self.nx and 0 <= j + v < self.ny and free[i + u, j + v]]
                if near:
                    _, u, v = min(near)
                    self.add_via(self.x0 + G * u, self.y0 + G * v, nets[net])
                    n += 1
        return n


def seg_dist(a, b):
    def pt(px, py, s):
        dx, dy = s[2] - s[0], s[3] - s[1]
        L = dx * dx + dy * dy
        t = max(0, min(1, ((px - s[0]) * dx + (py - s[1]) * dy) / L)) if L else 0
        return math.hypot(px - s[0] - t * dx, py - s[1] - t * dy)

    def side(p, q, r):
        return (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])
    a0, a1, b0, b1 = a[:2], a[2:], b[:2], b[2:]
    if side(a0, a1, b0) * side(a0, a1, b1) < 0 and side(b0, b1, a0) * side(b0, b1, a1) < 0:
        return 0.0
    return min(pt(*a0, b), pt(*a1, b), pt(*b0, a), pt(*b1, a))
