#include "campaign.hpp"
#include <algorithm>
using namespace std;
using namespace faith;

int Campaign::patron(const World& w, int i) const {
    if (i < 0 || i >= 120)
        return -1;
    return i < 60 ? w.lands[i].owner : ocean.islands[i - 60].owner;
}
void Campaign::initFaith(World& w) {
    church = {};
    const int home[] = {0, 1, 2, 2, 3, 4};
    for (int a = 0; a < 6; a++) {
        auto& c = church.synods[a];
        c.rite = home[a];
        c.dogma = a % 3;
        c.bishop = (a + 1) % 3;
        w.states[a].faith = creeds[c.rite].name;
    }
    for (int i = 0; i < 120; i++) {
        auto& p = church.places[i];
        p.host = patron(w, i);
        int native = i < 60 ? p.host : (i + 2) % 6;
        p.culture = i % 10 == 0 ? (native + 1) % 6 : native;
        p.rite = home[i % 10 == 1 ? (native + 2) % 6 : native];
        p.literacy = 10 + (key + i * 13) % 21;
        if (i < 60 && p.host >= 0 && w.states[p.host].capital == i + 1)
            p.level = 1;
        if (i < 60 && i % 10 == 8)
            p.level = 2;
        if (i == 44)
            p.level = 3;
    }
}
bool Campaign::validFaith() const {
    for (auto& p : church.places)
        if (p.rite < 0 || p.rite >= 5 || p.culture < 0 || p.culture >= 6 || p.host < -1 ||
            p.host > 8 || p.literacy < 0 || p.literacy > 100 || p.division < 0 ||
            p.division > 100 || p.teaching < 0 || p.teaching >= 100 || p.unionProgress < 0 ||
            p.unionProgress >= 100 || p.level < 0 || p.level > 3 || (p.university && !p.level))
            return false;
    for (auto& c : church.synods) {
        if (c.rite < 0 || c.rite >= 5 || c.dogma < 0 || c.dogma > 2 || c.edict < 0 || c.edict > 2 ||
            c.bishop < 0 || c.bishop > 2 || c.support < 0 || c.support > 100 || c.devotion < 0 ||
            c.devotion > 250 || c.pilgrim < -1 || c.pilgrim >= 5 || c.holy < -1 || c.holy >= 6 ||
            c.learned < 0 || c.learned > 511 || c.study < -1 || c.study > 8 || c.points < 0 ||
            c.points > 1000 || c.focus < 0 || c.focus > 2 || c.graduates < 0 ||
            c.graduates >= 100 || c.schisms < 0 || c.schisms > 120)
            return false;
        for (int j = 1; j < 9; j++)
            if ((c.knows(j) || c.study == j) && !c.knows(studies[j].parent))
                return false;
    }
    return true;
}
int Campaign::foundations(int a, int i) const {
    const auto& c = church.synods[a];
    const auto& p = church.places.at(i);
    return (p.level ? 2 * (c.rite == 2) + 2 * c.knows(3) - p.level : 0) +
           (p.university ? (c.knows(7) ? 2 : -3) : 0) - (p.division ? 4 : 0) -
           (p.integrate ? 2 : 0) - (p.convert ? 1 : 0);
}
void Campaign::bless(World& w, int a, int b) {
    auto& c = church.synods[a];
    if (c.rite == church.synods[b].rite || c.devotion < 55 || c.schisms || c.holy >= 0)
        return;
    if (a != player && c.edict != 2 && c.dogma != 2)
        return;
    if (a != player && (passage.holyUntil[a] > w.elapsed || w.states[a].gold < 75 ||
                        council.realm[a].stability < 40 || starved[a] > 1))
        return;
    passage.holyUntil[a] = w.elapsed + 365 * 6;
    c.devotion -= 55;
    c.holy = b;
    church.wars++;
    letter(w, a, b, "Собор благословил священный поход.");
}
void Campaign::holyPeace(World& w, int a, bool win) {
    auto& c = church.synods[a];
    if (c.holy < 0)
        return;
    c.support = clamp(c.support + (win ? 15 : -15), 0, 100);
    if (win)
        c.devotion = min(250, c.devotion + 35);
    record(w, a, blood::Pact, line.throne[a],
           win ? "Победа в священной войне" : "Поход окончен без приобретений");
    c.holy = -1;
}
bool Campaign::ritual(World& w, int a, Action action, int v) {
    if (a < 0 || a >= 6 || !w.states[a].capital || v < 0)
        return false;
    auto& c = church.synods[a];
    auto& gold = w.states[a].gold;
    auto& f = creeds[c.rite];
    int now = w.elapsed;
    auto news = [&](string lineText) {
        record(w, a, blood::Pact, line.throne[a], lineText);
        if (a == player)
            note(w, lineText);
    };
    if (action <= Mission || action == Heal) {
        if (v >= 120 || patron(w, v) != a)
            return false;
        auto& p = church.places[v];
        if (p.host != a) {
            p.host = a;
            p.integrate = p.convert = false;
            p.unionProgress = p.teaching = 0;
        }
        if (action == Outreach) {
            if (p.culture == a)
                return false;
            p.integrate = !p.integrate;
        } else if (action == Mission) {
            if (p.rite == c.rite || !p.level)
                return false;
            p.convert = !p.convert;
        } else if (action == Heal) {
            int cost = c.knows(5) ? 12 : 25;
            if (!p.division || c.devotion < cost || gold < 35)
                return false;
            c.devotion -= cost;
            gold -= 35;
            p.division = 0;
            c.schisms = max(0, c.schisms - 1);
            church.reconciled++;
            news("Местный клир вновь признал собор.");
        } else {
            int price = (action == College ? 180 : 75 + 60 * p.level) * (c.knows(8) ? 2 : 3) / 3;
            if (gold < price)
                return false;
            if (action == College) {
                if (!p.level || p.university)
                    return false;
                p.university = true;
                news("Открыт университет.");
            } else {
                if (p.level >= 3)
                    return false;
                p.level++;
            }
            gold -= price;
        }
        return true;
    }
    if (action == Edict || action == Teach || action == Cleric) {
        if (v > 2)
            return false;
        if (action == Teach)
            c.focus = v;
        if (action == Edict)
            c.edict = v;
        if (action == Cleric) {
            if (gold < 35 || c.bishop == v)
                return false;
            gold -= 35;
            c.bishop = v;
            c.support = min(100, c.support + 8);
        }
        return true;
    }
    if (action == Reform || action == Adopt) {
        bool change = action == Adopt;
        if (now < c.council || c.schisms || c.holy >= 0 || v >= (change ? 5 : 3) ||
            v == (change ? c.rite : c.dogma) || c.devotion < 45)
            return false;
        c.devotion -= 45;
        c.council = now + 365;
        bool split = change || c.support < 75;
        if (change) {
            c.rite = v;
            w.states[a].faith = creeds[v].name;
        } else
            c.dogma = v;
        c.support = max(0, c.support - (split ? 25 : 10));
        for (int i = 0; i < 120; i++)
            if (patron(w, i) == a) {
                auto& p = church.places[i];
                if (change) {
                    p.teaching = 0;
                    p.convert = false;
                }
                if (split && p.level && c.schisms < 3) {
                    p.division = 75;
                    c.schisms++;
                    church.splits++;
                }
            }
        news(string(change ? "Принята вера «" + creeds[v].name + "». " : "Догмат изменён. ") +
             (c.schisms ? "В землях раскол." : "Собор един."));
        return true;
    }
    if (action == Journey) {
        if (v >= 5 || c.pilgrim >= 0 || now < c.rest || gold < 45)
            return false;
        int b = patron(w, creeds[v].site - 1);
        if (a != b && (link(a, b).conflict ||
                       (war && ((a == player && enemy == b) || (b == player && enemy == a))) ||
                       (link(a, b).pact <= now && church.synods[b].rite != c.rite)))
            return false;
        gold -= 45;
        c.pilgrim = v;
        c.arrival = now + 36 + 6 * abs(a - b) - (c.rite == 1 ? 12 : 0);
        news("Путь к святыне • " + creeds[v].sanctuary);
        return true;
    }
    if (action == Feast) {
        if (now < c.festival || gold < 60)
            return false;
        gold -= 60;
        c.festival = now + 330;
        church.festivals++;
        int gift = w.month == f.month ? 2 : 1;
        c.support = min(100, c.support + 9 * gift);
        c.devotion = min(250, c.devotion + 12 * gift);
        if (a == player)
            stress = max(0, stress - 8 * gift - 8 * (c.rite == 0));
        for (auto& land : w.lands)
            if (land.owner == a)
                land.loyalty = min(100, land.loyalty + 4 * gift);
        news("Торжество • " + f.festival);
        return true;
    }
    if (action == Treaty || action == Crusade) {
        if (v >= 6 || v == a || !w.states[v].capital)
            return false;
        auto& r = link(a, v);
        if (action == Crusade) {
            if (a != player || c.holy >= 0 || c.schisms || c.devotion < 55 ||
                church.synods[v].rite == c.rite || !declare(w, v))
                return false;
            bless(w, a, v);
            return true;
        }
        if (now < c.concord || r.conflict || r.pact > now || r.opinion < -30 || c.devotion < 30 ||
            (war && ((a == player && v == enemy) || (v == player && a == enemy))))
            return false;
        c.devotion -= 30;
        c.concord = now + 360;
        r.pact = now + (c.knows(6) ? 730 : 365);
        r.opinion = min(100, r.opinion + 18);
        letter(w, a, v, "Подписан договор о мире и доступе паломников.");
        return true;
    }
    if (action == Research) {
        if (v >= 9 || c.knows(v) || (studies[v].parent >= 0 && !c.knows(studies[v].parent)))
            return false;
        c.study = v;
        return true;
    }
    return false;
}
void Campaign::faithMonth(World& w) {
    // One pass over all settlements. Overseas polities keep their native customs.
    int temples[6]{}, colleges[6]{}, science[6]{};
    for (auto& c : church.synods)
        c.balance = c.schisms = 0;
    for (int i = 0; i < 120; i++) {
        auto& p = church.places[i];
        int a = patron(w, i);
        if (p.host != a) {
            p.host = a;
            p.unionProgress = p.teaching = 0;
            p.integrate = p.convert = false;
        }
        if (a < 0 || a >= 6)
            continue;
        auto& c = church.synods[a];
        auto& gold = w.states[a].gold;
        bool funded = gold > 10;
        if (p.division) {
            p.division = max(0, p.division - 1 - (c.bishop == 0) - (c.edict == 1));
            if (!p.division)
                church.reconciled++;
            else
                c.schisms++;
        }
        temples[a] += p.level;
        colleges[a] += p.university;
        if (p.level >= 2 || p.university) {
            p.literacy = min(100, p.literacy + 1 + c.knows(0) + int(p.university));
            science[a] += 1 + (p.literacy >= 70) + 2 * p.university;
        }
        if (p.convert && funded && !p.division) {
            p.teaching += 1 + p.level + (c.bishop == 2) + (c.edict == 2) + 2 * c.knows(4);
            if (p.teaching >= 100) {
                p.teaching = 0;
                p.rite = c.rite;
                p.convert = false;
                church.changes++;
                if (a == player)
                    note(w, "Приход принял веру • " +
                                (i < 60 ? w.lands[i].name : islandNames[i - 60]));
            }
        }
        if (p.integrate && funded && !p.division) {
            p.unionProgress +=
                1 + (p.literacy >= 50) + (c.edict == 1) + (c.dogma == 0) + c.knows(2);
            if (p.unionProgress >= 100) {
                p.culture = a;
                p.integrate = false;
                p.unionProgress = 0;
                church.unions++;
                if (a == player)
                    note(w, "Интеграция завершена • " +
                                (i < 60 ? w.lands[i].name : islandNames[i - 60]));
            }
        }
        if (i < 60) {
            int& trust = w.lands[i].loyalty;
            int loss = (p.division ? 2 : 0) + (p.rite != c.rite && c.edict == 2) +
                       (p.culture != a && w.month % 3 == 0 && c.edict != 1);
            trust = clamp(trust - loss + (p.level >= 2 && w.month % 3 == 0 && !loss), 0, 100);
        } else if (p.division)
            ocean.islands[i - 60].population = max(0, ocean.islands[i - 60].population - 1);
        c.balance += foundations(a, i);
    }
    for (int a = 0; a < 6; a++) {
        auto& c = church.synods[a];
        auto& state = w.states[a];
        if (!state.capital)
            continue;
        state.gold = max(0LL, state.gold + c.balance);
        c.support =
            clamp(c.support + 1 + (c.bishop == 0) - (c.edict == 1 && w.month % 2 == 0) - c.schisms,
                  0, 100);
        c.devotion = clamp(c.devotion + 1 + temples[a] / 3 + 2 * (c.rite == 3) + 2 * c.knows(1) +
                               (c.dogma == 2) - c.schisms,
                           0, 250);
        if (c.pilgrim >= 0 && c.arrival <= w.elapsed) {
            c.devotion = min(250, c.devotion + (c.rite == c.pilgrim ? 40 : 25));
            c.support = min(100, c.support + 10);
            if (a == player) {
                stress = max(0, stress - 12);
                note(w, "Паломники вернулись • " + creeds[c.pilgrim].sanctuary);
            }
            c.pilgrim = -1;
            c.rest = w.elapsed + 270;
            church.pilgrimages++;
        }
        if (colleges[a]) {
            c.graduates += min(20, 3 + colleges[a]);
            if (c.graduates >= 100) {
                c.graduates -= 100;
                auto& skill = leaders[ruler(a)].skills[c.focus];
                if (skill < 20)
                    skill++;
                record(w, a, blood::Pact, line.throne[a],
                       "Выпускники университета поступили на службу.");
            }
        }
        if (c.study >= 0) {
            c.points += 1 + science[a] + (c.rite == 4) + (c.bishop == 1) + (c.dogma == 1);
            if (c.points >= studies[c.study].price) {
                if (a == player)
                    note(w, "Открытие • " + studies[c.study].name);
                c.learned |= 1 << c.study;
                c.study = -1;
                c.points = 0;
            }
        }
        if (a != player)
            faithAI(w, a);
    }
}
void Campaign::faithAI(World& w, int a) {
    auto& c = church.synods[a];
    auto& realm = w.states[a];
    if (!realm.capital)
        return;
    int seat = realm.capital - 1;
    if (c.study < 0)
        for (int j = 0; j < 9; j++)
            if (ritual(w, a, Research, (j + a) % 9))
                break;
    auto& skills = leaders[ruler(a)].skills;
    ritual(w, a, Teach, int(min_element(skills.begin(), skills.begin() + 3) - skills.begin()));
    int dissent = 0;
    for (int i = 0; i < 120; i++)
        if (patron(w, i) == a) {
            auto& p = church.places[i];
            dissent += p.culture != a || p.rite != c.rite;
            if (realm.gold < 250)
                continue;
            if (p.division)
                ritual(w, a, Heal, i);
            // Local charters protect literate communities, traditional seats and sacred sites.
            bool charter = p.literacy >= 28 || i % 10 == 0 ||
                           any_of(creeds.begin(), creeds.end(),
                                  [&](const auto& creed) { return i + 1 == creed.site; });
            if (p.culture != a && !p.integrate && !charter)
                ritual(w, a, Outreach, i);
            if (p.rite != c.rite && !p.convert && (!charter || a == 4)) {
                if (!p.level && realm.gold > 460)
                    ritual(w, a, Build, i);
                ritual(w, a, Mission, i);
            }
        }
    ritual(w, a, Edict, dissent >= 2 || c.schisms ? 1 : (a == 1 || a == 4 ? 2 : 0));
    if (realm.gold < 420 && !(a == 4 && w.month == 6 && realm.gold > 150))
        return;
    if (w.month == creeds[c.rite].month)
        ritual(w, a, Feast);
    if (w.month == 2 && (c.support < 85 || (w.year + a) % 6 == 0))
        ritual(w, a, Journey, c.rite);
    if ((w.month == 9 || (a == 4 && w.month == 6)) && c.dogma != (a + 1) % 3 && c.devotion > 80)
        ritual(w, a, Reform, (a + 1) % 3);
    if (w.month == 3 && c.devotion >= 100)
        for (int b = 0; b < 6; b++)
            if (b != a && c.rite == church.synods[b].rite && link(a, b).opinion >= 0 &&
                ritual(w, a, Treaty, b))
                break;
    auto& p = church.places[seat];
    if (realm.gold > 650) {
        if (!p.level || (p.university && p.level < 3))
            ritual(w, a, Build, seat);
        else if (!p.university)
            ritual(w, a, College, seat);
    }
}
