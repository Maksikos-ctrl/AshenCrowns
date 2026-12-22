#include "campaign.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace std;
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            cerr << "Line " << __LINE__ << ": " << #x << endl;                                     \
            return 1;                                                                              \
        }                                                                                          \
    } while (false)
static void run(World& w, Campaign& g, int days) {
    for (int i = 0; i < days; i++) {
        g.day(w);
        if (g.event >= 0 && !g.choose(w, 1))
            g.choose(w, 0);
    }
}
int main(int argc, char** argv) {
    using namespace blood;
    World w(847), z(1);
    Campaign g(847), c;
    g.start(w, 0);
    auto& b = g.bloodline;
    CHECK(b.book.size() == 6 && b.people.size() == 36 && b.people[0].face != b.people[1].face);
    CHECK(g.related(2, 3) && g.related(1, 2) && !g.related(4, 11));
    CHECK(g.marry(w, 4, 11) && b.book.back().kind == Wedding && g.affection(4, 11) == 65);
    CHECK(g.meet(w, 5, 0) && !g.meet(w, 5, 1));
    run(w, g, 45);
    CHECK(g.meet(w, 5, 0) && g.affection(0, 5) >= 40);
    CHECK(g.educate(w, 0, 2, 2) && !g.educate(w, 0, 2, 3) && !g.educate(w, 0, 5, 4));
    run(w, g, 179);
    CHECK(b.people[2].graduation == w.elapsed + 1);
    run(w, g, 1);
    CHECK(!b.people[2].graduation && b.people[2].school == 2);
    CHECK(b.people[8].school >= 0);
    run(w, g, 56);
    int baby = -1;
    for (int i = 36; i < int(g.court.size()); i++)
        if (g.court[i].parent == 4)
            baby = i;
    CHECK(baby >= 36 && g.line.people[baby].parent2 == 11);
    CHECK((b.people[baby].face & 15) == (b.people[4].face & 15));
    CHECK((b.people[baby].face & 240) == (b.people[11].face & 240));
    int grief = b.people[11].strain;
    g.demise(w, 4, "Болезнь");
    CHECK(!g.living(4) && b.book.back().kind == Funeral && b.people[11].strain > grief);
    g.demise(w, 0, "Старость");
    CHECK(g.line.throne[0] == 2 && b.book.back().kind == Crown && b.book.back().sovereign == 2);
    World f(45);
    Campaign x(45);
    x.start(f, 0);
    CHECK(x.meet(f, 4, 1) && x.affection(4, 0) <= -40);
    CHECK(x.spy(f, 0) && !x.spy(f, 0) && x.bloodline.people[4].claim == 8);
    x.line.people[5].regard = 15;
    x.bloodline.people[4].claim = 100;
    x.line.people[4].regard = 8;
    run(f, x, 30);
    auto& war = x.bloodline.wars[0];
    CHECK(war.rival == 4 && war.land > 0 && x.revenue(f, war.land - 1) == 0);
    CHECK(x.bloodline.book.size() >= 2);
    bool defect = false;
    for (auto& e : x.bloodline.book)
        defect |= e.kind == Secrets && e.who == 5 && e.other == 4;
    CHECK(defect);
    CHECK(x.respond(f, 0, 2) && !x.respond(f, 0, 1));
    ViewState v;
    saveGame("dynastic-test.json", f, x, v);
    loadGame("dynastic-test.json", z, c, v);
    filesystem::remove("dynastic-test.json");
    CHECK(c.bloodline.wars[0].policy == 2 && c.bloodline.book.size() == x.bloodline.book.size());
    CHECK(c.respond(z, 0, 3) && c.line.throne[0] == 4 && c.bloodline.wars[0].rival == -1);
    int troops = x.troops[0];
    for (int j = 0; j < 6 && war.rival >= 0; j++) {
        if (j)
            x.respond(f, 0, 1);
        run(f, x, 14);
    }
    CHECK(war.rival == -1 && x.line.throne[0] == 0 && x.troops[0] < troops);
    CHECK(argc == 2);
    string path = "migration-test.json";
    CHECK(!filesystem::exists(path) && !filesystem::exists(path + ".v10"));
    filesystem::copy_file(argv[1], path);
    loadGame(path, z, c, v);
    CHECK(c.b.land == 9 && c.clash.siege && c.bloodline.people.size() == c.court.size() &&
          c.bloodline.book.size() == 6);
    saveGame(path, z, c, v);
    auto read = [](string file) {
        ifstream f(file, ios::binary);
        return string(istreambuf_iterator<char>(f), {});
    };
    CHECK(read(argv[1]) == read(path + ".v10"));
    loadGame(path, w, g, v);
    g.resolve(w);
    c.resolve(z);
    CHECK(g.b.land == 0 && w.elapsed == z.elapsed && g.troops[0] == c.troops[0] &&
          g.troops[1] == c.troops[1]);
    filesystem::remove(path);
    filesystem::remove(path + ".v10");
    cout << "Blood & Legacy OK. Migrated and resolved v1.1 siege.\n";
}
