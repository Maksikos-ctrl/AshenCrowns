#pragma once
// Isolate the core profile from SDL's own backend (which can use Metal, D3D
// or a legacy GL context). The final surface is composited by SDL with the HUD.
struct OceanGL {
    using U = unsigned;
    using I = int;
    using F = float;
    SDL_Window *window = nullptr, *prevWindow = nullptr;
    SDL_GLContext ctx = nullptr, prev = nullptr;
    SDL_Texture* layer = nullptr;
    bool available = false, drawing = false;
    int material = 0;
    U reliefMap = 0;

    struct Vertex {
        F x, y, z, u, v, material;
        uint8_t r, g, b, pad;
    };
    static_assert(sizeof(Vertex) == 28);
    // Only poll completed timestamps. Never wait for profiling in the frame loop.
    U timers[4]{};
    bool pending[4]{};
    unsigned slot = 0;
    double gpuMs = -1;
    size_t uploadBytes = 0;
    vector<Vertex> faces;
    struct Instance {
        // Screen-aligned quads have integral coordinates. Preserve full depth.
        F z;
        int16_t x, y, w, h;
        uint8_t r, g, b, pad;
    };
    static_assert(sizeof(Instance) == 16);
    vector<Instance> sprites;
    vector<U> image;
    U vao[2]{}, buffer[2]{}, program{};
    I mode = -1;
    template <typename T> bool load(T& fn, const char* s) {
        fn = reinterpret_cast<T>(SDL_GL_GetProcAddress(s));
        return fn != nullptr;
    }
#define PROC(type, name, ...) type (*name)(__VA_ARGS__) = nullptr
    PROC(void, GenTextures, I, U*);
    PROC(void, BindTexture, U, U);
    PROC(void, TexImage2D, U, I, I, I, I, I, U, U, const void*);
    PROC(void, TexParameteri, U, U, I);
    PROC(U, CreateShader, U);
    PROC(void, ShaderSource, U, I, const char**, const I*);
    PROC(void, CompileShader, U);
    PROC(void, GetShaderiv, U, U, I*);
    PROC(void, GetShaderInfoLog, U, I, I*, char*);
    PROC(void, DeleteShader, U);
    PROC(U, CreateProgram);
    PROC(void, AttachShader, U, U);
    PROC(void, LinkProgram, U);
    PROC(void, GetProgramiv, U, U, I*);
    PROC(void, UseProgram, U);
    PROC(I, GetUniformLocation, U, const char*);
    PROC(void, Uniform1i, I, I);
    PROC(void, GenVertexArrays, I, U*);
    PROC(void, BindVertexArray, U);
    PROC(void, GenBuffers, I, U*);
    PROC(void, BindBuffer, U, U);
    PROC(void, BufferData, U, ptrdiff_t, const void*, U);
    PROC(void, VertexAttribPointer, U, I, U, unsigned char, I, const void*);
    PROC(void, EnableVertexAttribArray, U);
    PROC(void, VertexAttribDivisor, U, U);
    PROC(void, DrawArraysInstanced, U, I, I, I);
    PROC(void, DrawArrays, U, I, I);
    PROC(void, Viewport, I, I, I, I);
    PROC(void, Enable, U);
    PROC(void, Clear, U);
    PROC(void, GenQueries, I, U*);
    PROC(void, BeginQuery, U, U);
    PROC(void, EndQuery, U);
    PROC(void, GetQueryObjectuiv, U, U, U*);
    PROC(void, ClearColor, F, F, F, F);
    PROC(void, ReadPixels, I, I, I, I, U, U, void*);
    PROC(const unsigned char*, GetString, U);
#undef PROC
    void restore() {
        SDL_GL_MakeCurrent(prevWindow, prev);
    }
    void shutdown() {
        if (layer)
            SDL_DestroyTexture(layer);
        if (ctx)
            SDL_GL_DeleteContext(ctx);
        if (window)
            SDL_DestroyWindow(window);
        layer = nullptr;
        window = nullptr;
        ctx = nullptr;
        available = false;
    }
    bool init() {
        prevWindow = SDL_GL_GetCurrentWindow();
        prev = SDL_GL_GetCurrentContext();
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
#ifdef __APPLE__
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
        SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
        window = SDL_CreateWindow("AC Core", 0, 0, 960, 620, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
        if (window)
            ctx = SDL_GL_CreateContext(window);
        int depth = 0, alpha = 0;
        if (ctx) {
            SDL_GL_GetAttribute(SDL_GL_DEPTH_SIZE, &depth);
            SDL_GL_GetAttribute(SDL_GL_ALPHA_SIZE, &alpha);
        }
        bool ok = ctx && depth >= 16 && alpha >= 8 && setup();
        restore();
        SDL_GL_ResetAttributes();
        if (ok) {
            layer = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 960,
                                      620);
            ok = layer && SDL_SetTextureBlendMode(layer, SDL_BLENDMODE_NONE) == 0;
        }
        if (!ok) {
            cerr << "Core init: " << SDL_GetError() << endl;
            shutdown();
            return false;
        }
        image.resize(960 * 620);
        return available = true;
    }
    bool setup() {
        if (!load(GenTextures, "glGenTextures") || !load(BindTexture, "glBindTexture") ||
            !load(TexImage2D, "glTexImage2D") || !load(TexParameteri, "glTexParameteri"))
            return false;
        if (!load(CreateShader, "glCreateShader"))
            return false;
        if (!load(ShaderSource, "glShaderSource"))
            return false;
        if (!load(CompileShader, "glCompileShader"))
            return false;
        if (!load(GetShaderiv, "glGetShaderiv"))
            return false;
        if (!load(GetShaderInfoLog, "glGetShaderInfoLog"))
            return false;
        if (!load(DeleteShader, "glDeleteShader"))
            return false;
        if (!load(CreateProgram, "glCreateProgram"))
            return false;
        if (!load(AttachShader, "glAttachShader"))
            return false;
        if (!load(LinkProgram, "glLinkProgram"))
            return false;
        if (!load(GetProgramiv, "glGetProgramiv"))
            return false;
        if (!load(UseProgram, "glUseProgram"))
            return false;
        if (!load(GetUniformLocation, "glGetUniformLocation"))
            return false;
        if (!load(Uniform1i, "glUniform1i"))
            return false;
        if (!load(GenVertexArrays, "glGenVertexArrays"))
            return false;
        if (!load(BindVertexArray, "glBindVertexArray"))
            return false;
        if (!load(GenBuffers, "glGenBuffers"))
            return false;
        if (!load(BindBuffer, "glBindBuffer"))
            return false;
        if (!load(BufferData, "glBufferData"))
            return false;
        if (!load(VertexAttribPointer, "glVertexAttribPointer"))
            return false;
        if (!load(EnableVertexAttribArray, "glEnableVertexAttribArray"))
            return false;
        if (!load(VertexAttribDivisor, "glVertexAttribDivisor"))
            return false;
        if (!load(DrawArraysInstanced, "glDrawArraysInstanced"))
            return false;
        if (!load(DrawArrays, "glDrawArrays"))
            return false;
        if (!load(Viewport, "glViewport"))
            return false;
        if (!load(Enable, "glEnable"))
            return false;
        if (!load(Clear, "glClear"))
            return false;
        if (!load(ClearColor, "glClearColor"))
            return false;
        if (!load(ReadPixels, "glReadPixels"))
            return false;
        if (!load(GetString, "glGetString"))
            return false;
        cerr << "GL " << GetString(0x1f02) << " / " << GetString(0x1f01) << endl;
        const char* vs = R"GL(#version 330 core
 layout(location=0) in vec3 position;
 layout(location=1) in vec3 pigment;
 layout(location=2) in vec2 extent;
 uniform int instanced;
 layout(location=3) in vec3 surface;
 layout(location=4) in float depth;
 out vec3 shade;out vec3 uvq;flat out int mat;
 const vec2 quad[4]=vec2[](vec2(0,0),vec2(1,0),vec2(0,1),vec2(1,1));
 void main(){
 vec2 p=position.xy;
 if(instanced==1)p+=quad[gl_VertexID]*extent;
 float d=instanced==1?depth:position.z;
 gl_Position=vec4(p/vec2(480,310)-1.,1.-2.*d/(1.+d),1.);
 shade=pigment;uvq=vec3(surface.xy,position.z);mat=int(surface.z);
 })GL";
        const char* fs = R"GL(#version 330 core
 in vec3 shade;in vec3 uvq;flat in int mat;out vec4 colour;
 uniform sampler2D relief;
 // Microfacet response for rough dielectrics on the masonry, wood and roof tiles.
 float response(vec2 uv,float roughness){
 vec3 n=normalize(texture(relief,uv).rgb*2.-1.);
 vec3 l=normalize(vec3(-.4,.55,.89)),v=vec3(0.,0.,1.),h=normalize(l+v);
 float nl=max(.001,dot(n,l)), nv=max(.001,n.z),nh=max(.001,dot(n,h));
 float a2=pow(roughness,4.);
 float f=.04+.96*pow(1.-h.z,5.);
 float k=(roughness+1.)*(roughness+1.)*.125;
 float D=a2/(3.141593*pow(nh*nh*(a2-1.)+1.,2.));
 float G=nl*nv/((nl*(1.-k)+k)*(nv*(1.-k)+k));
 return .53+.55*nl*(1.-f)+min(.28,D*G*f/(4.*nv));
 }
 void main(){
 vec2 p=gl_FragCoord.xy;
 float grain=fract(52.982*fract(dot(p,vec2(.06711,.005837))));
 float factor=.977+.046*grain;
 if(mat!=0){
 vec2 uv=uvq.xy/max(uvq.z,.000001);
 vec2 grid=uv*(mat==1?vec2(2.4,4.7):vec2(4.,8.));
 grid.x+=mod(floor(grid.y),2.)*.5;
 vec2 p=fract(grid);
 float mortar=smoothstep(.02,.104,min(p.x,p.y));
 float tile=fract(sin(dot(floor(grid),vec2(43.1,14.7)))*2158.);
 float texel=mat==3?.92+.09*sin(uv.x*62.+sin(uv.y*8.)):.75+.19*mortar+.12*tile;
 float fade=smoothstep(.22,1.,length(fwidth(grid)));
 if(fade<1.) factor*=mix(texel*response(uv,mat==2?.39+tile*.14:.72),1.,fade);
 if(mat==2)factor+=.045*(1.-fade)*mortar;
 }
 colour=vec4(shade*factor,1);
 })GL";
        program = CreateProgram();
        for (auto src : {vs, fs}) {
            U sh = CreateShader(src == vs ? 0x8b31 : 0x8b30);
            ShaderSource(sh, 1, &src, nullptr);
            CompileShader(sh);
            int success = 0;
            GetShaderiv(sh, 0x8b81, &success);
            if (!success) {
                char msg[1024]{};
                GetShaderInfoLog(sh, 1024, nullptr, msg);
                cerr << msg << endl;
                return false;
            }
            AttachShader(program, sh);
            DeleteShader(sh);
        }
        LinkProgram(program);
        int ok = 0;
        GetProgramiv(program, 0x8b82, &ok);
        if (!ok)
            return false;
        UseProgram(program);
        // Tileable relief baked once per context, sampled in tangent space.
        std::array<unsigned char, 128 * 128 * 3> tile{};
        for (int y = 0; y < 128; y++)
            for (int x = 0; x < 128; x++) {
                double u = x * .0490873852, v = y * .0490873852;
                double a = .25 * cos(8 * u + .64 * sin(12 * v)) + .12 * sin(31 * u + 3 * v);
                double b = .25 * cos(16 * v) + .14 * sin(23 * v - 7 * u);
                int i = 3 * (y * 128 + x);
                tile[i] = 128 + 126 * a;
                tile[i + 1] = 128 + 126 * b;
                tile[i + 2] = 128 + 126 * sqrt(1 - a * a - b * b);
            }
        GenTextures(1, &reliefMap);
        BindTexture(0x0DE1, reliefMap);
        TexImage2D(0x0DE1, 0, 0x8051, 128, 128, 0, 0x1907, 0x1401, tile.data());
        TexParameteri(0x0DE1, 0x2801, 0x2601);
        TexParameteri(0x0DE1, 0x2800, 0x2601);
        Uniform1i(GetUniformLocation(program, "relief"), 0);
        mode = GetUniformLocation(program, "instanced");
        GenVertexArrays(2, vao);
        GenBuffers(2, buffer);
        for (int j : {0, 1}) {
            BindVertexArray(vao[j]);
            BindBuffer(0x8892, buffer[j]);
            if (!j) {
                EnableVertexAttribArray(3);
                VertexAttribPointer(3, 3, 0x1406, 0, sizeof(Vertex),
                                    reinterpret_cast<const void*>(offsetof(Vertex, u)));
            }
            auto attr = [&](int k, int n, U type, bool norm, size_t start) {
                EnableVertexAttribArray(k);
                VertexAttribPointer(k, n, type, norm, j ? sizeof(Instance) : sizeof(Vertex),
                                    reinterpret_cast<const void*>(start));
                VertexAttribDivisor(k, j);
            };
            if (!j) {
                attr(0, 3, 0x1406, false, 0);
                attr(1, 3, 0x1401, true, offsetof(Vertex, r));
            } else {
                attr(0, 2, 0x1402, false, offsetof(Instance, x));
                attr(1, 3, 0x1401, true, offsetof(Instance, r));
                attr(2, 2, 0x1402, false, offsetof(Instance, w));
                attr(4, 1, 0x1406, false, offsetof(Instance, z));
            }
        }
        if (load(GenQueries, "glGenQueries") && load(BeginQuery, "glBeginQuery") &&
            load(EndQuery, "glEndQuery") && load(GetQueryObjectuiv, "glGetQueryObjectuiv"))
            GenQueries(4, timers);
        sprites.reserve(40000);
        faces.reserve(140000);
        Enable(0xb71);
        Viewport(0, 0, 960, 620);
        ClearColor(0, 0, 0, 0);
        return true;
    }
    bool start(SDL_Renderer* renderer, U sky) {
        if (!available || SDL_RenderFlush(renderer))
            return false;
        prevWindow = SDL_GL_GetCurrentWindow();
        prev = SDL_GL_GetCurrentContext();
        if (SDL_GL_MakeCurrent(window, ctx))
            return false;
        ClearColor(F((sky >> 16) & 255) / 255, F((sky >> 8) & 255) / 255, F(sky & 255) / 255, 1);
        Clear(0x4100);
        faces.clear();
        sprites.clear();
        return drawing = true;
    }
    template <class Point> void submit(Point a, Point b, Point c, U rgb) {
        for (auto& p : {a, b, c})
            faces.push_back({F(p.x), F(p.y), F(p.z), F(p.u), F(p.v), float(material),
                             uint8_t(rgb >> 16), uint8_t(rgb >> 8), uint8_t(rgb), 0});
    }
    void stamp(F x, F y, F z, F w, F h, U rgb) {
        if (x >= 960 || y >= 620 || x + w <= 0 || y + h <= 0)
            return;
        sprites.push_back({z, int16_t(x), int16_t(y), int16_t(w), int16_t(h), uint8_t(rgb >> 16),
                           uint8_t(rgb >> 8), uint8_t(rgb), 0});
    }
    void finish(float* depthOut = nullptr, U* colourOut = nullptr) {
        uploadBytes = faces.size() * sizeof(Vertex) + sprites.size() * sizeof(Instance);
        auto k = slot++ % 4;
        gpuMs = -1;
        if (pending[k]) {
            U ready = 0, ns = 0;
            GetQueryObjectuiv(timers[k], 0x8867, &ready);
            if (ready) {
                GetQueryObjectuiv(timers[k], 0x8866, &ns);
                gpuMs = ns * 1.e-6;
                pending[k] = false;
            }
        }
        bool measure = timers[k] && !pending[k];
        if (measure)
            BeginQuery(0x88bf, timers[k]);
        BindVertexArray(vao[0]);
        BindBuffer(0x8892, buffer[0]);
        Uniform1i(mode, 0);
        BufferData(0x8892, faces.size() * sizeof(Vertex), faces.data(), 0x88e0);
        DrawArrays(4, 0, faces.size());
        if (!sprites.empty()) {
            BindVertexArray(vao[1]);
            BindBuffer(0x8892, buffer[1]);
            Uniform1i(mode, 1);
            BufferData(0x8892, sprites.size() * sizeof(Instance), sprites.data(), 0x88e0);
            DrawArraysInstanced(5, 0, 4, sprites.size());
        }
        if (measure) {
            EndQuery(0x88bf);
            pending[k] = true;
        }
        if (depthOut && colourOut) {
            ReadPixels(0, 0, 960, 620, 0x1902, 0x1406, depthOut);
            ReadPixels(0, 0, 960, 620, 0x80e1, 0x1401, colourOut);
            restore();
            drawing = false;
            for (int i = 0; i < 960 * 620; i++)
                depthOut[i] = 1.f / std::max(.0001f, depthOut[i]) - 1.f;
            return;
        }
        ReadPixels(0, 0, 960, 620, 0x80e1, 0x1401, image.data());
        restore();
        SDL_UpdateTexture(layer, nullptr, image.data(), 960 * 4);
        SDL_RenderCopy(r, layer, nullptr, nullptr);
        drawing = false;
    }
};
inline OceanGL oceanGL;
