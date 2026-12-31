// Perspective software rasterizer. Depth stores reciprocal camera distance.
#pragma once
#include <cmath>
struct Field {
    static constexpr int width = 960, height = 620;
    struct V {
        double x, y, z, u = 0, v = 0;
    };
    vector<C> pixels = vector<C>(width * height);
    vector<float> depth = vector<float>(width * height);
    SDL_Texture* tex =
        SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
    double angle = .44, dist = 36, cs, sn, up, forward;
    ~Field() {
        for (auto& m : medals)
            SDL_DestroyTexture(m.image);
        if (tex)
            SDL_DestroyTexture(tex);
    }
    C tint(C c, double k) {
        auto f = [&](int n) { return min(255, int((n & 255) * k)); };
        return f(c >> 16) * 65536 + f(c >> 8) * 256 + f(c);
    }
    double focusHeight = 0;
    bool blueprint = false;
    double modelY = 0;
    V project(V a) {
        a.y += modelY;
        if (blueprint) {
            double x = a.x * cs - a.z * sn, z = a.x * sn + a.z * cs;
            return {(districtX + scale * x) * width / W,
                    (districtY - scale * (up * z + forward * a.y)) * height / H,
                    100. - forward * z + up * a.y};
        }
        a.y -= focusHeight;
        a.x -= focusX;
        a.z -= focusZ;
        double x = a.x * cs - a.z * sn, z = a.x * sn + a.z * cs;
        double d = dist + forward * z - up * a.y;
        if (d < .15)
            return {0, 0, -1};
        return {480 + 790 * x / d, 320 - 790 * (up * z + forward * a.y) / d, 1 / d,
                (a.x + a.z + focusX + focusZ) / d, (a.y + focusHeight) / d};
    }
    void triangle(V a, V b, V c, C color) {
        if (min({a.z, b.z, c.z}) <= 0)
            return;
        if (oceanGL.drawing) {
            if (max({a.x, b.x, c.x}) < 0 || min({a.x, b.x, c.x}) >= width ||
                max({a.y, b.y, c.y}) < 0 || min({a.y, b.y, c.y}) >= height)
                return;
            oceanGL.submit(a, b, c, color);
            return;
        }
        double bx = b.x - a.x, by = b.y - a.y, cx = c.x - a.x, cy = c.y - a.y,
               det = bx * cy - by * cx;
        if (abs(det) < .01)
            return;
        int l = max(0, int(min({a.x, b.x, c.x}))), h = min(width - 1, int(max({a.x, b.x, c.x})));
        int top = max(0, int(min({a.y, b.y, c.y}))),
            bottom = min(height - 1, int(max({a.y, b.y, c.y})));
        if (l > h || top > bottom)
            return;
        double dx = cy / det, dy = -by / det, zu=b.z-a.z,zv=c.z-a.z;
        // Bound each scanline by its edge intersections. Avoid almost-empty
        // bounding boxes when long roads cross the near plane at a diagonal.
        V low = a, mid = b, high = c;
        bool span = (h - l) > 22;
        if (span) {
            if (low.y > mid.y)
                swap(low, mid);
            if (mid.y > high.y)
                swap(mid, high);
            if (low.y > mid.y)
                swap(low, mid);
        }
        for (int y = top; y <= bottom; y++) {
            int left = l, right = h;
            if (span) {
                if (y < low.y || y > high.y)
                    continue;
                auto edge = [y](V p, V q) { return p.x + (q.x - p.x) * (y - p.y) / (q.y - p.y); };
                double x1 = edge(low, high),
                       x2 = (y < mid.y || high.y == mid.y) ? edge(low, mid) : edge(mid, high);
                left = max(l, int(min(x1, x2)) - 1);
                right = min(h, int(max(x1, x2)) + 1);
            }
            double u = ((left - a.x) * cy - (y - a.y) * cx) / det,
                   v = ((y - a.y) * bx - (left - a.x) * by) / det;
            for (int x = left; x <= right; x++, u += dx, v += dy)
                if (u >= 0 && v >= 0 && u + v <= 1) {
                    float z = a.z + u*zu + v*zv;
                    int idx = y * width + x;
                    if (depth[idx] < z) {
                        pixels[idx] = color;
                        depth[idx] = z;
                    }
                }
        }
    }
    void block(double x, double y, double z, double w, double h, double d, C col, double taper = 1,
               double lean = 0) {
        // Enclose a tapered or leaning block in a conservative camera-space bound.
        if(!blueprint){
            double ax=x-focusX,az=z-focusZ,ay=y+h*.5+modelY-focusHeight;
            double farZ=ax*sn+az*cs, along=dist+forward*farZ-up*ay;
            double rad=.5*(abs(w)+abs(d))*max(1.,abs(taper))+.5*abs(h)+abs(lean);
            if(along+rad<.15 || abs(ax*cs-az*sn)>.608*along+1.18*rad ||
                abs(up*farZ+forward*ay)>.406*along+1.09*rad) return;
        }
        V p[8];
        for (int i = 0; i < 8; i++) {
            double t = i >= 4 ? taper : 1;
            p[i] = project({x + (i & 1 ? 1 : -1) * w * t / 2 + (i >= 4 ? lean : 0),
                            y + (i >= 4 ? h : 0), z + (i & 2 ? 1 : -1) * d * t / 2});
        }
        auto face = [&](int a, int b, int c, int d, double k) {
            // The five convex faces have fixed winding in screen space.
            double area =
                (p[b].x - p[a].x) * (p[c].y - p[a].y) - (p[b].y - p[a].y) * (p[c].x - p[a].x);
            if (p[a].z > 0 && p[b].z > 0 && p[c].z > 0 && p[d].z > 0 &&
                ((a == 2 || b == 2) ? area <= 0 : area >= 0))
                return;
            C color = tint(col, k);
            triangle(p[a], p[b], p[c], color);
            triangle(p[c], p[d], p[a], color);
        };
        face(0, 1, 5, 4, .83);
        face(2, 3, 7, 6, .68);
        face(0, 2, 6, 4, .64);
        face(1, 3, 7, 5, .96);
        face(4, 5, 7, 6, 1.18);
    }
    // Oriented prism between two joints in a vertical plane.
    void bone(double x, double y, double z, double endX, double endY, double radius, C color) {
        double dx = endX - x, dy = endY - y, length = hypot(dx, dy);
        if (length < .00001)
            return;
        double a = -dy * radius / length, b = dx * radius / length;
        V q[8];
        for (int j = 0; j < 8; j++) {
            double side = (j & 1) ? 1 : -1;
            q[j] = project({(j < 4 ? x : endX) + side * a, (j < 4 ? y : endY) + side * b,
                            z + ((j & 2) ? radius : -radius)});
        }
        auto face = [&](int a, int b, int c, int d, double k) {
            C shade = tint(color, k);
            triangle(q[a], q[b], q[c], shade);
            triangle(q[a], q[c], q[d], shade);
        };
        face(0, 1, 5, 4, .86);
        face(2, 3, 7, 6, .68);
        face(0, 2, 6, 4, .76);
        face(1, 3, 7, 5, 1.14);
        face(4, 5, 7, 6, 1.);
        face(0, 1, 3, 2, .75);
    }
#include "lanterns.inc"
#include "quarter.inc"

#include "landmarks.inc"
#include "weather.inc"
#include "streets.inc"
#include "settlement.inc"
#include "effigy.inc"
#include "venues.inc"
#include "throne.inc"

#include "knight.inc"
#include "siege.inc"
#include "avatar.inc"
#include "monuments.inc"
#include "district.inc"
#include "valley.inc"
#include "walk.inc"
#include "battlefield.inc"
#include "waterfront.inc"
#include "sanctuary.inc"
#include "seascape.inc"
#include "bluewater.inc"
#include "cutscene.inc"
};
