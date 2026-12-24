#pragma once
// SDL owns the context and the menu. Use its desktop compatibility context
// for land and sea geometry. No GL import library is needed by the SDL fallback.
struct OceanGL {
    bool drawing = false, available = false;
    using One = void (*)(unsigned);
    using Nothing = void (*)();
    One enable{}, disable{}, begin{}, mode{}, clear{}, push{}, depthFunc{};
    Nothing end{}, pop{}, pushMatrix{}, popMatrix{}, identity{};
    void (*colour)(unsigned char, unsigned char, unsigned char){};
    void (*vertex)(float, float, float){};
    void (*get)(unsigned, int*){};
    template <class Fn> bool resolve(Fn& fn, const char* name) {
        fn = reinterpret_cast<Fn>(SDL_GL_GetProcAddress(name));
        return fn != nullptr;
    }
    bool init() {
        if (!SDL_GL_GetCurrentContext())
            return false;
        bool ok = resolve(enable, "glEnable") && resolve(disable, "glDisable") &&
                  resolve(begin, "glBegin") && resolve(mode, "glMatrixMode") &&
                  resolve(clear, "glClear") && resolve(push, "glPushAttrib") &&
                  resolve(depthFunc, "glDepthFunc") && resolve(end, "glEnd") &&
                  resolve(pop, "glPopAttrib") && resolve(pushMatrix, "glPushMatrix") &&
                  resolve(popMatrix, "glPopMatrix") && resolve(identity, "glLoadIdentity") &&
                  resolve(colour, "glColor3ub") && resolve(vertex, "glVertex3f") &&
                  resolve(get, "glGetIntegerv");
        if (!ok)
            return false;
        int bits = 0;
        get(0x0d56, &bits);
        return available = bits >= 16;
    }
    bool start(SDL_Renderer* renderer) {
        if (!available || SDL_RenderFlush(renderer) != 0)
            return false;
        push(0x000fffff);
        mode(0x1701);
        pushMatrix();
        identity();
        mode(0x1700);
        pushMatrix();
        identity();
        disable(0xde1);
        disable(0xbe2);
        disable(0xb44);
        enable(0xb71);
        depthFunc(0x0201);
        clear(0x100);
        begin(4);
        return drawing = true;
    }
    template <class Point> void submit(Point a, Point b, Point c, unsigned rgb) {
        colour(rgb >> 16, rgb >> 8, rgb);
        for (auto p : {a, b, c})
            vertex(float(p.x / 480. - 1), float(1 - p.y / 310.), float(1 - p.z * 1.5));
    }
    void finish() {
        end();
        popMatrix();
        mode(0x1701);
        popMatrix();
        mode(0x1700);
        pop();
        drawing = false;
    }
};
inline OceanGL oceanGL;
