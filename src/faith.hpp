#pragma once
#include <array>
#include <string>
namespace faith {
struct Rite {
    std::string name, vow, festival, sanctuary;
    int site, month;
};
struct Study {
    std::string name, effect;
    int parent, price;
};
enum Action {
    Build,
    College,
    Outreach,
    Mission,
    Edict,
    Cleric,
    Reform,
    Heal,
    Journey,
    Feast,
    Treaty,
    Crusade,
    Research,
    Teach,
    Adopt
};
struct Parish {
    int rite = 0, culture = 0, level = 0, literacy = 0, division = 0, host = -1, unionProgress = 0,
        teaching = 0;
    bool university = false, integrate = false, convert = false;
};
struct Synod {
    int rite = 0, dogma = 0, bishop = 0, edict = 0, support = 65, devotion = 85, schisms = 0,
        pilgrim = -1, arrival = 0, rest = 0, festival = 0, council = 0, concord = 0, holy = -1,
        learned = 0, study = 0, points = 0, focus = 0, graduates = 0, balance = 0;
    bool knows(int id) const {
        return learned & (1 << id);
    }
};
struct Archive {
    std::array<Parish, 120> places{};
    std::array<Synod, 6> synods{};
    int changes = 0, unions = 0, splits = 0, reconciled = 0, pilgrimages = 0, festivals = 0,
        wars = 0;
};
} // namespace faith
