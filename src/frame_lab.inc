// Shared measurement harness. Use the same file against the 2.6 include tree.
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#endif
namespace lab {
static double wall() {
    return double(SDL_GetPerformanceCounter()) / SDL_GetPerformanceFrequency();
}
static double cpu() {
#ifdef _WIN32
    FILETIME a{}, b{}, k{}, u{};
    if (!GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u))
        return -1;
    auto sec = [](const FILETIME& f) {
        return (double(f.dwHighDateTime) * 4294967296. + f.dwLowDateTime) * 1.e-7;
    };
    return sec(k) + sec(u);
#else
    return double(std::clock()) / CLOCKS_PER_SEC;
#endif
}
static long peakKiB() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS m{};
    m.cb = sizeof m;
    return K32GetProcessMemoryInfo(GetCurrentProcess(), &m, sizeof m)
               ? long(m.PeakWorkingSetSize / 1024)
               : -1;
#else
    rusage data{};
    if (getrusage(RUSAGE_SELF, &data))
        return -1;
#ifdef __APPLE__
    return data.ru_maxrss / 1024;
#else
    return data.ru_maxrss;
#endif
#endif
}
static double pct(const vector<double>& times, double q) {
    return times.at(size_t(ceil(q * times.size())) - 1);
}
static void run(UI& u, const string& scene, int samples, const string& filename) {
    bool sea = scene.starts_with("sea"), land = scene.starts_with("land");
    int count = sea ? stoi(scene.substr(3)) : land ? stoi(scene.substr(4)) : 0;
    auto key = [&](int code) {
        SDL_Event e{};
        e.type = SDL_KEYDOWN;
        e.key.keysym.sym = code;
        u.event(e);
    };
    if (samples < 10 || samples > 5000)
        throw runtime_error("samples 10..5000");
    u.start(0);
    if (sea) {
        if (count < 2 || count > 100)
            throw runtime_error("sea size");
        u.voyage24();
        auto& p = u.game.passage;
        p.kind = 11;
        p.owned |= 1 << 11;
        p.hull = blue::fleet()[11].hp;
        p.muster(count);
    } else if (land) {
        if (count < 100 || count > 5000 || count % 2)
            throw runtime_error("land size");
        u.exercise(false, count / 2);
        u.field.cam.distance = 135;
    } else if (scene == "world") {
        u.frame();
        key(SDLK_F3);
        if (!u.travel || !u.travel->stream.settle())
            throw runtime_error("stream failed");
        key(SDLK_h);
    } else if (scene == "city")
        u.board19(false);
    else if (scene != "map")
        throw runtime_error("unknown scene");
    int width = 0, height = 0;
    SDL_GetRendererOutputSize(r, &width, &height);
    vector<double> frames, logic, draw, present, gl;
    frames.reserve(samples);
    logic.reserve(samples);
    draw.reserve(samples);
    present.reserve(samples);
    gl.reserve(samples);
    int peak = 0;
    double cpuStart = 0, begin = 0;
    unsigned long long payload = 0;
    for (int i = -8; i < samples; ++i) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev))
            if (ev.type == SDL_QUIT)
                throw runtime_error("window closed");
        if (i == 0) {
            cpuStart = cpu();
            begin = wall();
        }
        double start = wall();
        if (sea) {
            // Short, repeatable engagement. Re-seed before battle resolution.
            if (i > 0 && i % 120 == 0)
                u.game.passage.muster(count);
            u.orbit24 = .085 * sin(i * .04);
            if (i >= 0)
                u.tick24(1. / 30, 0, 0);
            if (u.panel != 33 || u.game.passage.scene != blue::Fight)
                throw runtime_error("battle ended");
        } else if (land) {
            u.field.cam.yaw = .20 * sin(i * .043);
            u.moment += .04;
        } else if (scene == "world") {
            if (u.game.trek.meeting)
                key(SDLK_2);
            quest::Input ride;
            ride.forward = 1;
            u.tick21(.05, ride);
            if (!u.travel)
                throw runtime_error("world stopped");
        } else if (scene == "city") {
            u.yaw19 = .46 + .28 * sin(.037 * i);
            u.update(1. / 30);
        } else {
            u.moment += .04;
            if (i % 10 == 0)
                u.dirty = true;
        }
        double a = wall();
        u.frame();
        double b = wall();
        SDL_RenderPresent(r);
        double end = wall();
        if (i < 0)
            continue;
        if (land && u.field.drawn.units != count)
            throw runtime_error("wrong field size");
        peak = max(peak, land ? int(u.field.drawn.visible) : sea ? u.field.drawn24 : 0);
        frames.push_back(1e3 * (end - start));
        logic.push_back(1e3 * (a - start));
        draw.push_back(1e3 * (b - a));
        present.push_back(1e3 * (end - b));
#ifdef REFORGED
        if (oceanGL.gpuMs > 0)
            gl.push_back(oceanGL.gpuMs);
        payload = max(payload, (unsigned long long)oceanGL.uploadBytes);
#endif
    }
    double elapsed = wall() - begin, work = cpu() - cpuStart;
    if (sea && peak != count)
        throw runtime_error("wrong naval visibility");
    auto sortFrames = [](auto& v) { sort(v.begin(), v.end()); };
    double sum = 0;
    for (double ms : frames)
        sum += ms;
    auto rss = peakKiB();
    if (!filename.empty()) {
        ofstream raw(utf8Path(filename + ".frames.csv"));
        raw.exceptions(ios::failbit | ios::badbit);
        raw << "frame,total_ms,update_ms,render_ms,present_ms\n";
        for (int i = 0; i < samples; i++)
            raw << i << "," << frames[i] << "," << logic[i] << "," << draw[i] << "," << present[i]
                << "\n";
    }
    sortFrames(frames);
    sortFrames(draw);
    sortFrames(logic);
    sortFrames(present);
    sortFrames(gl);
    ostringstream row;
    row << scene << "," << (oceanGL.available ? "gl" : "sdl") << "," << width << "," << height
        << "," << samples << "," << peak << "," << 1000. * samples / sum << "," << pct(frames, .50)
        << "," << pct(frames, .95) << "," << pct(frames, .99) << "," << frames.back() << "," << work
        << "," << 100 * work / elapsed << "," << rss << "," << pct(logic, .95) << ","
        << pct(draw, .95) << "," << pct(present, .95) << "," << (gl.empty() ? -1 : pct(gl, .5))
        << "," << payload;
    const char* header = "scene,backend,width,height,frames,peak_visible,fps,p50_ms,p95_ms,p99_ms,"
                         "max_ms,cpu_s,cpu_percent,peak_kib,update_p95_ms,render_p95_ms,present_"
                         "p95_ms,gl_draw_median_ms,upload_peak_bytes";
    cout << header << endl << row.str() << endl;
    if (!filename.empty()) {
        ofstream out(utf8Path(filename));
        out.exceptions(ios::failbit | ios::badbit);
        out << header << "\n" << row.str() << "\n";
    }
}
} // namespace lab
