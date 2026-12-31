#include <algorithm>
#include "mesh.hpp"
#include <json.hpp>
#include <bit>
#include <cmath>
#include <sstream>
#include <filesystem>
#include <fstream>
#include <cstring>
using namespace std;
namespace relic {
using J = nlohmann::json;
static void check(bool valid) {
    if (!valid)
        throw runtime_error("Некорректная геометрия");
}
static uint32_t rgb(double r, double g, double b) {
    auto component = [](double n) {
        check(isfinite(n));
        return unsigned(255 * clamp(n, 0., 1.));
    };
    return component(r) << 16 | component(g) << 8 | component(b);
}
Mesh::Mesh(const string& path) {
    filesystem::path root = filesystem::path(path).parent_path();
    auto local = [&](string file) {
        check(file.size() && file.size() < 180 && file.find_first_of("/\\:") == string::npos &&
              file.find("..") == string::npos);
        return (root / file).string();
    };
    ifstream input(path);
    check(input.good());
    if (path.ends_with(".obj")) {
        vector<Vertex> positions, uv;
        string line, word;
        map<string, unsigned> pigments;
        unsigned material = 0xffffff;
        while (getline(input, line)) {
            istringstream row(line);
            if (!(row >> word))
                continue;
            Vertex v;
            if (word == "v") {
                check(bool(row >> v.x >> v.y >> v.z));
                positions.push_back(v);
            }
            if (word == "vt") {
                check(bool(row >> v.u >> v.v));
                uv.push_back(v);
            }
            if (word == "mtllib") {
                string f, name;
                row >> f;
                ifstream m(local(f));
                check(m.good());
                while (getline(m, line)) {
                    istringstream values(line);
                    string k;
                    values >> k;
                    if (k == "newmtl")
                        values >> name;
                    if (k == "Kd") {
                        double r, g, b;
                        check(bool(values >> r >> g >> b));
                        pigments[name] = rgb(r, g, b);
                    }
                    if (k == "map_Kd") {
                        values >> f;
                        texture = local(f);
                    }
                }
            }
            if (word == "usemtl") {
                row >> word;
                material = pigments.at(word);
            }
            if (word == "f") {
                vector<Vertex> face;
                while (row >> word) {
                    if (word[0] == '#')
                        break;
                    istringstream tok(word);
                    string id;
                    getline(tok, id, '/');
                    int j = stoi(id);
                    v = positions.at(j < 0 ? int(positions.size()) + j : j - 1);
                    if (getline(tok, id, '/') && !id.empty()) {
                        int t = stoi(id);
                        auto& raw = uv.at(t < 0 ? int(uv.size()) + t : t - 1);
                        v.u = raw.u;
                        v.v = 1 - raw.v;
                    }
                    face.push_back(v);
                }
                check(face.size() >= 3);
                for (size_t j = 2; j < face.size(); j++)
                    faces.push_back({face[0], face[j - 1], face[j], material});
            }
        }
    } else {
        check(path.ends_with(".gltf") && endian::native == endian::little);
        auto data = J::parse(input);
        check(data.at("asset").at("version") == "2.0" && data.at("buffers").size() == 1);
        auto& buff = data.at("buffers").at(0);
        ifstream file(local(buff.at("uri")), ios::binary);
        auto size = buff.at("byteLength").get<size_t>();
        check(size > 0 && size <= 16000000);
        vector<unsigned char> bytes(size);
        check(bool(file.read((char*)bytes.data(), size)));
        auto read = [&](int accessor, int n, int component, int width) {
            auto& a = data.at("accessors").at(accessor);
            auto& view = data.at("bufferViews").at(a.at("bufferView").get<size_t>());
            int type = a.at("componentType");
            int len = type == 5121 ? 1 : type == 5123 ? 2 : 4;
            check(!a.contains("sparse") && view.at("buffer") == 0 && a.at("count") > n);
            check(width == 1
                      ? ((type == 5121 || type == 5123 || type == 5125) && a.at("type") == "SCALAR")
                      : type == 5126 && a.at("type") == (width == 2 ? "VEC2" : "VEC3"));
            int stride = view.value("byteStride", len * width);
            check(stride >= width * len && stride <= 252);
            long long offset = a.value("byteOffset", 0) + 1LL * n * stride + component * len;
            check(offset >= 0 && offset + len <= view.at("byteLength").get<int>());
            offset += view.value("byteOffset", 0);
            check(offset >= 0 && size_t(offset + len) <= bytes.size());
            uint32_t bits = 0;
            memcpy(&bits, bytes.data() + offset, len);
            return type == 5126 ? double(bit_cast<float>(bits)) : double(bits);
        };
        for (auto& obj : data.at("meshes"))
            for (auto& part : obj.at("primitives")) {
                check(part.value("mode", 4) == 4);
                unsigned material = 0xffffff;
                if (part.contains("material")) {
                    auto& pbr = data.at("materials")
                                    .at(part["material"].get<size_t>())
                                    .at("pbrMetallicRoughness");
                    if (pbr.contains("baseColorFactor")) {
                        auto& f = pbr.at("baseColorFactor");
                        material = rgb(f.at(0), f.at(1), f.at(2));
                    }
                    if (pbr.contains("baseColorTexture")) {
                        int t = pbr.at("baseColorTexture").at("index");
                        int img = data.at("textures").at(t).at("source");
                        texture = local(data.at("images").at(img).at("uri"));
                    }
                }
                int position = part.at("attributes").at("POSITION"),
                    uv = part.at("attributes").value("TEXCOORD_0", -1),
                    index = part.value("indices", -1);
                int n = data.at("accessors").at(index < 0 ? position : index).at("count");
                check(n > 0 && n <= 150000 && n % 3 == 0);
                auto point = [&](int i) {
                    double k = index < 0 ? double(i) : read(index, i, 0, 1);
                    check(k < 1000000);
                    int j = int(k);
                    Vertex v{read(position, j, 0, 3), read(position, j, 1, 3),
                             read(position, j, 2, 3)};
                    if (uv >= 0) {
                        v.u = read(uv, j, 0, 2);
                        v.v = read(uv, j, 1, 2);
                    }
                    return v;
                };
                for (int i = 0; i < n; i += 3)
                    faces.push_back({point(i), point(i + 1), point(i + 2), material});
            }
    }
    check(!faces.empty() && faces.size() <= 50000);
    for (auto& t : faces)
        for (auto v : {t.a, t.b, t.c})
            for (double val : {v.x, v.y, v.z, v.u, v.v})
                check(abs(val) < 1000);
}
} // namespace relic

namespace relic {
Mantle::Mantle(){
    ifstream f("assets/models/mantle.gltf"),bin("assets/models/mantle.bin",ios::binary);
    auto doc=J::parse(f);
    check(doc.at("asset").at("version")=="2.0");
    auto read=[&](int a,float* dest,int n){
        auto& ac=doc.at("accessors").at(a);
        auto& view=doc.at("bufferViews").at(ac.at("bufferView").get<size_t>());
        check(ac.at("count")==9&&ac.at("componentType")==5126&&view.at("byteLength")==4*n);
        bin.seekg(view.at("byteOffset").get<unsigned>());
        check(bool(bin.read(reinterpret_cast<char*>(dest),4*n)));
        for(int k=0;k<n;k++)check(isfinite(dest[k]));
    };
    for(int i=0;i<2;++i){
        auto& c=clips[i];
        auto& anim=doc.at("animations").at(i);
        for(int j=0;j<3;++j){
            auto& channel=anim.at("channels").at(j);
            check(channel.at("target").at("node")==j&&channel.at("target").at("path")=="rotation");
            if(j)check(doc.at("nodes").at(j-1).at("children").at(0)==j);
            auto& s=anim.at("samplers").at(channel.at("sampler").get<size_t>());
            read(s.at("input"),c.times,9);
            float q[36];
            read(s.at("output"),q,36);
            for(int k=0;k<9;++k){
                check(k?c.times[k]>c.times[k-1]:c.times[0]==0);
                check(q[4*k+1]==0&&q[4*k+2]==0&&q[4*k+3]>.5);
                c.angle[j][k]=2*atan2(q[4*k],q[4*k+3]);
            }
        }
    }
}
array<double,3> Mantle::pose(double time,double speed)const{
    array<double,3> r{};
    speed=clamp(speed,0.,1.);
    for(int i=0;i<2;i++){
        auto& c=clips[i];
        double t=fmod(abs(time),c.times[8]);
        int k=1;
        while(k<8&&t>c.times[k])k++;
        double f=(t-c.times[k-1])/(c.times[k]-c.times[k-1]);
        for(int j=0;j<3;j++)
            r[j]+=(i?speed:1-speed)*lerp(c.angle[j][k-1],c.angle[j][k],f);
    }
    for(int j=1;j<3;j++)r[j]+=r[j-1];
    return r;
}
}
