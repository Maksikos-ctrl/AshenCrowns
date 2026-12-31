#include "campaign.hpp"
#include <iostream>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <json.hpp>
using namespace std;
namespace fs = std::filesystem;
using J = nlohmann::json;
static int checks = 0;
#define test(a)                                                                                    \
    do {                                                                                           \
        if (!(a))                                                                                  \
            throw runtime_error(#a);                                                               \
        checks++;                                                                                  \
    } while (0)
template <class F> void rejects(F f) {
    try {
        f();
    } catch (const exception&) {
        checks++;
        return;
    }
    throw runtime_error("invalid input accepted");
}
string readFile(string name) {
    ifstream f(name, ios::binary);
    return string(istreambuf_iterator<char>(f), {});
}
int main(int argc, char** argv) {
    try {
        test(argc >= 2);
        string base = readFile("mods/valley.json"), patch = readFile("mods/fleet.json");
        auto start = chrono::steady_clock::now();
        auto pack = studio::compile({base, patch});
        test(pack.project->ships == 50);
        test(studio::compile({pack.source}).source == pack.source);
        rejects([&] { studio::compile({patch}); });
        rejects([&] { studio::compile({base, patch, patch}); });
        rejects([&] {
            studio::compile(
                {base, patch, R"({"schema":1,"id":"b","needs":["flotilla"],"patch":{"ships":2}})"});
        });
        for (string bad : {"{", "[]", R"({"schema":1,"schema":1})",
                           R"({"schema":1,"id":"c","needs":[],"patch":{"army":-1}})"})
            rejects([&] { studio::compile({base, bad}); });
        J raw = J::parse(base);
        auto bad = [&](auto change) {
            auto j = raw;
            change(j);
            rejects([&] { studio::compile({j.dump()}); });
        };
        bad([](J& j) { j["realms"][0]["capital"] = 59; });
        bad([](J& j) { j["nodes"][0]["next"] = 0; });
        bad([](J& j) { j["regions"][1] = 61; });
        bad([](J& j) { j["texture"] = "ffaaff"; });
        bad([](J& j) { j["music"] = "../x"; });
        bad([](J& j) { j["realms"][0]["laws"][0] = 20; });
        bad([](J& j) { j["nodes"][0]["script"] = "return os.time()"; });
        bad([](J& j) { j["places"][0]["lots"][60] = 4; });
        for (string code : {"while true do end", "return require('io')", "return io.open('a')",
                            "return os.time()", "return debug.traceback()", "return package.path",
                            "return load('return 0')()", "return dofile('a')", "return 301",
                            "return 1.1", "return 0/0", "return leak",
                            "local a='abc' for i=1,25 do a=a..a end return 1", "\x1bLua"})
            rejects([&] { studio::evaluate(code, 100, 1, 1); });
        test(studio::evaluate("leak=1 return gold+day-level", 120, 2, 6) == 124);
        rejects([&] { studio::evaluate("return leak", 1, 1, 1); });
        cout << "parser / lua OK " << checks << endl;
        World w(9);
        Campaign g(9);
        ViewState v;
        string slot = "creation-test.json";
        fs::copy_file(argv[1], slot, fs::copy_options::overwrite_existing);
        fs::remove(slot + ".v24");
        loadGame(slot, w, g, v);
        test(!g.workshop.project);
        saveGame(slot, w, g, v);
        test(readFile(slot + ".v24") == readFile(argv[1]));
        loadGame(slot, w, g, v);
        test(!g.workshop.project);
        cout << "migration OK" << endl;
        for (int k = 0; k < 4; k++) {
            studio::launch(g, w, pack);
            test(g.player == 0 && w.lands[0].name == pack.project->places[0].name);
            test(g.court.at(2).parent == 0 && g.court[2].name == pack.project->realms[0].child);
            test(g.court[0].name == pack.project->realms[0].ruler);
            test(g.workshop.alert);
            test(studio::choose(g, w, k / 2));
            test(w.states[0].gold == (k < 2 ? 850 : 940));
            saveGame(slot, w, g, v);
            loadGame(slot, w, g, v);
            test(g.workshop.source == pack.source);
            test(g.houses[0] == pack.project->realms[0].house);
            test(g.workshop.node == 1 + k / 2);
            test(studio::choose(g, w, k % 2));
            test(g.workshop.node == (k == 0 || k == 3 ? 3 : 4));
            test(studio::choose(g, w, 1) && g.workshop.node == -1);
            test(!studio::choose(g, w, 0));
        }
        cout << "4 story routes OK" << endl;
        auto tmp = raw;
        tmp["trigger"] = 2;
        tmp["nodes"][0]["quest"] = 1;
        tmp["nodes"][0]["amount"] = 1;
        tmp["nodes"][0]["need"] = 99;
        studio::launch(g, w, studio::compile({tmp.dump()}));
        test(!studio::choose(g, w, 1));
        g.day(w);
        g.day(w);
        test(g.workshop.alert);
        test(!studio::choose(g, w, 1));
        ++g.book.completed;
        test(!studio::choose(g, w, 0));
        test(studio::choose(g, w, 1));
        studio::launch(g, w, pack);
        test(studio::battle(g, w) && g.b.land);
        g.resolve(w);
        studio::launch(g, w, pack);
        g.passage.muster(pack.project->ships);
        test(g.passage.battle.size() == 50 && g.passage.valid());
        for (int i = 0; i < 6; i++) {
            auto j = raw;
            j["player"] = i;
            j["enemy"] = (i + 1) % 6;
            studio::launch(g, w, studio::compile({j.dump()}));
            test(g.player == i);
            saveGame(slot, w, g, v);
            loadGame(slot, w, g, v);
            test(g.player == i);
        }
        cout << "checks=" << checks
             << " seconds=" << chrono::duration<double>(chrono::steady_clock::now() - start).count()
             << endl;
        for (auto ext : {"", ".bak", ".v24"})
            fs::remove(slot + ext);
    } catch (const exception& e) {
        cerr << "failed after " << checks << " checks: " << e.what() << endl;
        return 1;
    }
}
