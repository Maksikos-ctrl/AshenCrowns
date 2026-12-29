#include "campaign.hpp"
#include <iostream>
#include <filesystem>
#include <numeric>
#include <chrono>
#include <stdexcept>
using namespace std;
#define REQUIRE(x)                                                                                 \
    do {                                                                                           \
        if (!(x))                                                                                  \
            throw runtime_error("Nations check failed " + to_string(__LINE__));                    \
    } while (false)
int main(int argc, char** argv) {
    REQUIRE(argc == 2);
    World w(9);
    Campaign g(9);
    ViewState v;
    filesystem::copy_file(argv[1], "legacy21.json", filesystem::copy_options::overwrite_existing);
    filesystem::remove("legacy21.json.v21");
    loadGame("legacy21.json", w, g, v);
    REQUIRE(g.council.valid() && g.steel.merit == 143 && g.steel.selected[0] == 4 &&
            g.oathbook.chapter == 2 && g.trek.mounted && g.trek.affinity[33] == 14);
    REQUIRE(diet::code().size() == 60 && g.council.kin.size() == 27);
    auto& c = g.council;
    auto& r = c.realm[0];
    w.states[0].gold = 5000;
    for (int i = 0; i < 240; i++) {
        auto& d = c.district[i];
        REQUIRE(accumulate(d.people.begin(), d.people.end(), 0) == g.inhabitants(w, i));
    }
    REQUIRE(!g.introduce(w, 0, 2) && !g.introduce(w, 0, -1) && !g.introduce(w, 0, 68));
    r.trust.fill(95);
    REQUIRE(g.introduce(w, 0, 27) && !g.introduce(w, 0, 0) && g.lobby(w, 0));
    saveGame("legacy21.json", w, g, v);
    REQUIRE(filesystem::file_size("legacy21.json.v21") == filesystem::file_size(argv[1]));
    World other(6);
    Campaign h(6);
    loadGame("legacy21.json", other, h, v);
    for (int i = 0; i < 2; i++) {
        g.parliament(w);
        h.parliament(other);
    }
    REQUIRE(r.laws[4] == 3 && r.ayes >= 51 && r.ayes == h.council.realm[0].ayes && c.valid());
    for (int i = 0; i < 2; i++)
        g.parliament(w);
    r.trust.fill(0);
    REQUIRE(g.introduce(w, 0, 63));
    for (int i = 0; i < 4; i++)
        g.parliament(w);
    REQUIRE(r.result == -1 && r.form == 0 && r.ayes < 67);
    for (int j = 0; j < 7; j++) {
        c.months += 2;
        REQUIRE(g.audience(w, j, 0) && !g.audience(w, j, 1));
    }
    REQUIRE(c.visits == 7 && r.appeals == 1);
    for (int j = 0; j < 8; j++) {
        World local(44);
        Campaign m(44);
        m.start(local, j == 0 ? 2 : 0);
        auto& st = m.council.realm[m.player];
        st.trust.fill(96);
        st.population = 80000;
        REQUIRE(m.introduce(local, m.player, 60 + j));
        for (int step = 0; step < 4; step++)
            m.parliament(local);
        REQUIRE(st.form == j && st.result == 1 && m.council.valid());
    }
    for (int id = 0; id < 60; id++) {
        auto& l = diet::code()[id];
        for (auto& n : l.name)
            REQUIRE(!n.empty());
        r.cool = r.pending = 0;
        r.pending = -1;
        r.mandate = 99;
        r.laws[id / 6] = (id + 1) % 6;
        r.trust.fill(99);
        REQUIRE(g.introduce(w, 0, id));
        g.parliament(w);
        g.parliament(w);
        REQUIRE(r.laws[id / 6] == id % 6);
    }
    for (int kind = 1; kind <= 5; kind++) {
        World f(8);
        Campaign k(8);
        k.start(f, 0);
        auto& x = k.council.realm[0];
        auto& y = k.council.realm[1];
        x.treasury = 500;
        x.mandate = 95;
        x.levy = 1000;
        y.form = x.form;
        y.stability = 25;
        k.link(0, 1).opinion = 65;
        REQUIRE(k.negotiate(f, 0, 1, kind) && !k.negotiate(f, 0, 1, kind));
        if (kind >= 3)
            REQUIRE(y.patron == 0);
        if (kind == 5)
            REQUIRE(x.spouse == 1 && y.spouse == 0);
        k.council.months = k.council.pacts.front().end-1;
        k.parliament(f);
        REQUIRE(y.patron == -1 && y.spouse == -1 && k.council.valid());
    }
    g.atlas.coast[10].people = 500;
    g.atlas.coast[10].master = 0;
    REQUIRE(g.charterState(w, 130, 6, 2, "Dawn") && g.sovereign(w, 130) == 15 &&
            !g.charterState(w, 130, 2, 1, "B"));
    REQUIRE(c.valid());
    saveGame("charter.json", w, g, v);
    loadGame("charter.json", other, h, v);
    REQUIRE(h.council.flag == 6 && h.council.name == "Dawn" && h.sovereign(other, 130) == 15);
    for (int j = 0; j < 3; j++) {
        World f(88);
        Campaign k(88);
        k.start(f, 0);
        auto& z = k.council;
        auto& a = z.realm[0];
        a.pressure = 97;
        a.stability = 24;
        a.trust.fill(44);
        a.trust[0] = j == 2 ? 30 : 70;
        a.trust[3] = j == 1 ? 30 : 70;
        k.troops[1] = 1300;
        k.parliament(f);
        REQUIRE(z.leagues > 0 && a.against == 1);
        REQUIRE((j == 0 && z.revolutions == 1) || (j == 1 && z.coups == 1) ||
                (j == 2 && z.civil == 1 && k.bloodline.wars[0].rival >= 0));
    }
    c.realm[2].laws[1] = 7;
    REQUIRE(!c.valid());
    cout << "migration 21 -> 23, 240 districts, 8 constitutions, 60 laws, 7 audiences, 5 treaties, "
            "charter, coalition, revolution, coup, civil war OK"
         << endl;
}
