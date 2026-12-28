#include "campaign.hpp"
#include <algorithm>
#include <cmath>
using namespace std;
// Calendar noise is independent of the combat stream and rendering frequency.
static unsigned mix7(unsigned x) {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    return x ^ (x >> 16);
}
Climate Campaign::climate(const World& w, int i) const {
    const auto& p = w.lands.at(i);
    static constexpr int seasonal[] = {-7, -4, 2, 9, 16, 21, 25, 23, 16, 9, 3, -4};
    unsigned zone =
        mix7(key + unsigned(w.elapsed / 7) * 137u + unsigned(p.x / 280 + p.y / 210 * 7) * 373u);
    int t = seasonal[w.month - 1] + (p.y - 370) / 56 +
            (p.terrain == "Горы"    ? -8
             : p.terrain == "Степь" ? 3
                                    : 0) +
            int(zone % 9) - 4;
    int rain = (zone / 19) % 100, ice = clamp(28 - t * 6 + (p.terrain == "Горы" ? 12 : 0), 0, 100);
    int id = t <= 1                 ? (rain < 32   ? 3
                                       : rain < 68 ? 2
                                                   : 0)
             : t >= 27 && rain > 30 ? 4
             : rain < 33            ? 1
                                    : 0;
    static const string skies[] = {"Ясно", "Дождь", "Снег", "Метель", "Зной"};
    int wind = int((zone >> 14) % 18) + 3 + (id == 3 ? 35 : 0) + (p.y < 150 ? 5 : 0);
    bool storm = id == 1 && rain < 11 && t > 7;
    bool mist = id == 0 && t < 18 && t > 0 && wind < 11 && rain < 68;
    if (storm)
        wind += 29;
    return {t, ice, id, storm ? "Гроза" : mist ? "Туман" : skies[id], wind, storm, mist};
}
void Campaign::growLine() {
    while (line.people.size() < court.size()) {
        int i = line.people.size(), p = court[i].parent;
        Soul n;
        if (p >= 0)
            n.parent2 = court[p].spouse;
        n.regard = 45 + mix7(key + i) % 29;
        line.people.push_back(n);
    }
    kinGrow();
}
void Campaign::initLine(World& w) {
    growLine();
    line.opening = w.states[player].gold;
    line.nextPlague = w.elapsed + 100 + key % 80;
    for (int a = 0; a < 6; a++) {
        line.throne[a] = a * 6;
        for (auto& p : w.lands)
            if (p.owner == a && p.id != w.states[a].capital) {
                line.people[a * 6 + 4].land = p.id;
                break;
            }
    }
    refresh(w);
}
int Campaign::age(const World& w, int i) const {
    return ((living(i) ? w.elapsed : line.people.at(i).died) - court.at(i).born) / 365;
}
int Campaign::baron(int id) const {
    for (int i = 0; i < int(line.people.size()); ++i)
        if (line.people[i].land == id && living(i))
            return i;
    return -1;
}
void Campaign::refresh(World& w) {
    for (int i = 0; i < int(line.people.size()); i++) {
        auto& s = line.people[i];
        if (s.land && w.lands[s.land - 1].owner != court[i].realm)
            s.land = 0;
    }
    for (int i = 0; i < 60; i++) {
        auto& p = w.lands[i];
        auto& d = line.place[i];
        auto sky = climate(w, i);
        int pct = sky.kind == 3 ? 82 : sky.kind == 4 ? 90 : sky.snow > 70 ? 93 : 100;
        if (d.illness >= 0)
            pct = pct * (100 - diseases[d.illness].penalty) / 100;
        if (d.lockdown > w.elapsed)
            pct = pct * 70 / 100;
        int n = baron(i + 1);
        if (n >= 0)
            pct = pct * (line.people[n].regard < 30 ? 55 : 85) / 100;
        p.yieldPct = (civic[i].revolt || bloodline.wars[p.owner].land == p.id)
                         ? 0
                         : pct * (200 - civic[i].crime) / 200;
    }
}
int Campaign::next(int a) const {
    int h = line.throne[a], pick = -1, best = -1;
    if (living(line.choices[a]) && line.choices[a] != h)
        return line.choices[a];
    for (int i = 0; i < int(court.size()); i++)
        if (i != h && living(i) && court[i].realm == a) {
            auto& n = court[i];
            int rank = (n.parent == h || line.people[i].parent2 == h) ? 4
                       : n.house == court[h].house                    ? 3
                       : n.spouse == h                                ? 1
                                                                      : 2;
            int law=council.realm[a].laws[9];
            int score = rank * 1000000 - n.born;
            if(law==0)score=2000000-n.born;
            if(law==1)score=rank*250000+line.people[i].regard*12000-n.born;
            if(law==3)score=rank*150000+line.people[i].regard*18000;
            if(law>=4)score=(n.job>=0?200000:0)+line.people[i].regard*18000+(law==4?rank*150000:0)-n.born;
            if (score > best) {
                best = score;
                pick = i;
            }
        }
    return pick;
}
void Campaign::remember(int i, int delta, string what) {
    auto& s = line.people.at(i);
    s.regard = clamp(s.regard + delta, 0, 100);
    s.memory = what;
}
int Campaign::office(int k) const {
    for (int i = 0; i < int(line.people.size()); i++)
        if (living(i) && line.people[i].office == k)
            return i;
    return -1;
}
int Campaign::overhead() const {
    int n = 0;
    for (int k = 0; k < 5; k++)
        if (office(k) >= 0)
            n += 8;
    return n;
}
int Campaign::revenue(const World& w, int i) const {
    auto& t = towns[i];
    auto& p = w.lands[i];
    int a = p.owner;
    int skill = a == player ? leaders[hero].skills[2] : 10;
    int result =
        (2 + t.level[0] + 2 * t.level[1] + 3 * t.level[2] + min(5, t.stock[2] / 8)) * skill / 10;
    if (t.ruin || !t.stock[0])
        result /= 2;
    if (a == player && stress >= 70)
        result /= 2;
    if (a == player) {
        if (hero == 1)
            result += 3;
        if (office(1) >= 0)
            result += 2;
    }
    if (civic[i].revolt || bloodline.wars[p.owner].land == p.id ||
        line.place[i].lockdown > w.elapsed)
        return 0;
    if (line.place[i].illness >= 0)
        result /= 2;
    return result * (200 - civic[i].crime) / 200;
}
int Campaign::income(const World& w) const {
    int sum = council.realm[player].net + church.synods[player].balance + w.forecast(player) - wagesFor(player) - overhead() -
              burden(w, player);
    for (int i = 0; i < 60; i++)
        if (w.lands[i].owner == player)
            sum += revenue(w, i) + inspectWard(w, i).profit;
    return sum;
}
void Campaign::account(World& w) {
    auto& gold = w.states[player].gold;
    line.expenses = int(min(gold, (long long)overhead()));
    gold -= line.expenses;
    line.history.push_back(gold - line.opening);
    if (line.history.size() > 12)
        line.history.erase(line.history.begin());
    line.opening = gold;
    line.lastLoss = line.casualties;
    line.casualties = 0;
}
bool Campaign::appointRole(World& w, int i, int k) {
    if (!living(i) || court[i].realm != player || i == line.throne[player] || age(w, i) < 18 ||
        k < 0 || k >= 5)
        return false;
    auto& person = line.people[i];
    if (person.office == k) {
        person.office = -1;
        remember(i, -14, "Отставка");
        return true;
    }
    int old = office(k);
    if (old >= 0) {
        remember(old, -20, "Лишение должности");
        line.people[old].office = -1;
    }
    if (person.office < 0)
        remember(i, 10, "Место в королевском совете");
    person.office = k;
    return true;
}
bool Campaign::grant(World& w, int i, int id) {
    if (!living(i) || i == line.throne[player] || court[i].realm != player || age(w, i) < 18 ||
        id < 1 || id > 60 || w.lands[id - 1].owner != player || w.states[player].capital == id)
        return false;
    int old = baron(id);
    if (old == i) {
        line.people[i].land = 0;
        remember(i, -42, "Отнятый лен");
    } else {
        if (old >= 0 || line.people[i].land)
            return false;
        line.people[i].land = id;
        remember(i, 23, "Пожалование земли");
    }
    refresh(w);
    return true;
}
bool Campaign::nominate(World& w, int i) {
    if (!living(i) || court[i].realm != player || i == line.throne[player] || next(player) == i)
        return false;
    int old = next(player);
    if (old >= 0)
        remember(old, -35, "Обход в очереди на трон");
    if (old >= 0) {
        auto& rival = bloodline.people[old];
        rival.claim = min(100, rival.claim + 50);
        bond(old, i, -48);
    }
    record(w, player, blood::Pact, i, "Назначен преемник — " + court[i].name + ".", old);
    line.choices[player] = i;
    remember(i, 20, "Обещана корона");
    note(w, "Наследник • " + court[i].name);
    return true;
}
void Campaign::enthrone(World& w, int a, int i) {
    line.throne[a] = i;
    line.reign[a]++;
    line.choices[a] = -1;
    auto& n = court[i];
    auto& s = line.people[i];
    s.office = -1;
    s.land = 0;
    if (steward == i)
        steward = -1;
    auto& l = leaders[ruler(a)];
    l.name = n.name;
    l.age = age(w, i);
    l.title = n.sex ? "Правительница" : "Правитель";
    l.trait = s.regard < 40 ? "Злопамятность" : s.regard > 70 ? "Великодушие" : "Осмотрительность";
    for (int k = 0; k < 5; k++)
        l.skills[k] = clamp(l.skills[k] / 2 + int(mix7(key + i * 127 + k) % 10) +
                                (n.job == k && !n.due ? 3 : 0),
                            1, 20);
    auto& profile = bloodline.people[i];
    profile.claim = 0;
    if (profile.school >= 0 && !profile.graduation)
        l.skills[profile.school] = min(20, l.skills[profile.school] + 3);
    l.trait = natures[profile.nature];
    record(w, a, blood::Crown, i, court[i].name + " принимает корону.");
    if (a == player) {
        int inheritance = road.bag;
        road = {};
        road.bag = inheritance;
        stress = profile.strain;
        line.threat = 0;
        line.conspirator = -1;
        line.herald = "Новый правитель — " + n.name;
        line.alarm = 1;
    }
    note(w, w.states[a].name + " • на престоле " + n.name);
}
void Campaign::demise(World& w, int i, string reason) {
    if (!living(i))
        return;
    auto& n = court[i];
    int a = n.realm;
    auto& s = line.people[i];
    s.died = w.elapsed;
    bloodline.people[i].health = 0;
    record(w, a, blood::Funeral, i, "Прощание. " + n.name + " • " + reason + ".", n.spouse);
    if (n.spouse >= 0 && living(n.spouse)) {
        auto& survivor = bloodline.people[n.spouse];
        int grief = affection(i, n.spouse) >= 55 ? 24 : 9;
        survivor.strain = min(100, survivor.strain + grief);
        if (n.spouse == line.throne[player])
            stress = min(100, stress + grief);
    }
    s.cause = reason;
    s.office = -1;
    s.land = 0;
    n.birth = n.due = 0;
    if (steward == i)
        steward = -1;
    if (n.spouse >= 0 && living(n.spouse)) {
        court[n.spouse].birth = 0;
        court[n.spouse].spouse = -1;
    }
    n.spouse = -1;
    string farewell = n.name + " • " + reason;
    note(w, "Смерть • " + farewell);
    if (i != line.throne[a])
        return;
    int heir = next(a);
    if (heir < 0) {
        court.push_back({"Эрин", a, n.house, w.elapsed - 22 * 365, 1});
        growLine();
        heir = int(court.size()) - 1;
        note(w, "Призвана боковая ветвь дома");
    }
    enthrone(w, a, heir);
    for (int j = 0; j < int(court.size()); j++)
        if (j != heir && court[j].realm == a && living(j) && age(w, j) >= 18 &&
            bloodline.people[j].claim >= 45 && line.people[j].regard < 50) {
            challenge(w, a, j);
            break;
        }
    if (a == player)
        line.herald = farewell + "   /   На троне — " + court[heir].name;
}
int Campaign::plotChance() const {
    return clamp(33 + leaders[hero].skills[3] * 2 + (office(3) >= 0 ? 20 : 0), 10, 94);
}
bool Campaign::scheme(World& w, int i, int k) {
    if (!living(i) || i == line.throne[player] || age(w, i) < 18 || k < 0 || k > 3 ||
        !w.states[court[i].realm].capital)
        return false;
    auto& gold = w.states[player].gold;
    int a = court[i].realm;
    if (k == 0) {
        if (gold < 50 || line.people[i].regard >= 100)
            return false;
        gold -= 50;
        remember(i, 22, "Получен дар");
        if (a != player)
            link(player, a).opinion = min(100, link(player, a).opinion + 7);
    } else if (k == 3) {
        if (gold < 75 || line.conspirator != i || line.threat <= 0)
            return false;
        gold -= 75;
        line.threat = 0;
        line.conspirator = -1;
        remember(i, 30, "Помилование после расследования");
    } else {
        if (line.target >= 0 || line.nextPlot > w.elapsed || gold < (k == 1 ? 50 : 150))
            return false;
        gold -= k == 1 ? 50 : 150;
        line.target = i;
        line.plot = k;
        line.due = w.elapsed + 60;
    }
    if (k == 1 || k == 2) {
        record(w, player, blood::Secrets, line.throne[player],
               "Начата тайная операция. Цель — " + court[i].name + ".", i);
        if (bloodline.people[line.throne[player]].nature == 0)
            stress = min(100, stress + 10);
    }
    return true;
}
bool Campaign::contain(World& w, int i) {
    if (i < 0 || i >= 60 || w.lands[i].owner != player || line.place[i].illness < 0 ||
        line.place[i].lockdown > w.elapsed || w.states[player].gold < 30)
        return false;
    line.place[i].lockdown = line.place[i].until;
    w.states[player].gold -= 30;
    refresh(w);
    return true;
}
bool Campaign::cure(World& w) {
    if (w.states[player].gold < 80 || line.medicine > w.elapsed)
        return false;
    w.states[player].gold -= 80;
    line.medicine = w.elapsed + 90;
    return true;
}
bool Campaign::outbreak(World& w, int i, int k) {
    if (i < 0 || i >= 60 || k < 0 || k >= int(diseases.size()))
        return false;
    auto& d = line.place[i];
    if (d.illness >= 0 || d.immune > w.elapsed)
        return false;
    d.illness = k;
    d.until = w.elapsed + diseases[k].days;
    d.toll = 0;
    note(w, w.lands[i].name + " • " + diseases[k].name);
    if (w.lands[i].owner == player && !line.alarm) {
        line.alarm = 2;
        line.herald = w.lands[i].name + "   /   " + diseases[k].name;
    }
    return true;
}
void Campaign::seasons(World& w) {
    int day = w.elapsed;
    auto roll = [&](int i, int salt) {
        return int(mix7(key + unsigned(day) * 17239u + i * 271u + salt * 191u) % 100);
    };
    if (day >= line.nextPlague) {
        int i = mix7(key + day) % 60;
        if (day < 300)
            i = w.states[player].capital - 1;
        int k = roll(2, 7);
        outbreak(w, i, k < 48 ? 0 : k < 82 ? 1 : 2);
        line.nextPlague = day + 220 + mix7(day + key + 77) % 340;
    }
    if (line.target >= 0 && day >= line.due) {
        int i = line.target, a = court[i].realm;
        line.target = -1;
        line.nextPlot = day + 90;
        bool ok = roll(i, 21) < plotChance() - (a != player && bloodline.spy[a] > day ? 20 : 0);
        if (!living(i) || i == line.throne[player])
            note(w, "Интрига потеряла смысл");
        else if (ok && line.plot == 2)
            demise(w, i, "Заговор при дворе");
        else if (ok) {
            int value = int(min(130LL, a == player ? 130LL : w.states[a].gold));
            if (a != player)
                w.states[a].gold -= value;
            w.states[player].gold += value;
            remember(i, -40, "Шантаж");
            bond(i, line.throne[player], -55);
            record(w, player, blood::Secrets, i,
                   court[i].name + " платит за молчание " + to_string(value) + " зол.");
        } else {
            remember(i, -50, "Разоблачённая интрига");
            stress = min(100, stress + 18);
            bond(i, line.throne[player], -60);
            record(w, player, blood::Secrets, i,
                   court[i].name + " раскрывает заговор. Стресс +18.");
            if (a != player) {
                auto& r = link(player, a);
                r.pact = 0;
                r.opinion = max(-100, r.opinion - 55);
            }
        }
    }
    if (day % 365 == 0) {
        // Invite unmarried adults when a dynasty runs out of eligible spouses.
        for (int a = 0; a < 6; a++)
            if (w.states[a].capital) {
                int adults = 0;
                for (int j = 0; j < int(court.size()); j++)
                    if (court[j].realm == a && living(j) && age(w, j) >= 18 && age(w, j) < 46 &&
                        court[j].spouse < 0)
                        adults++;
                if (adults < 2 && day % 1825 == 0) {
                    for (int k : {0, 1}) {
                        const char* names[] = {"Орвен", "Лиара", "Лорен", "Мира",
                                               "Рэн",   "Тесса", "Ирвин", "Дара"};
                        court.push_back({names[2 * (roll(a + k, 67) % 4) + k], a, 2 * a + k,
                                         day - (19 + roll(a + k, 92) % 9) * 365, k});
                    }
                    growLine();
                }
            }
        // Let other courts arrange marriages within their two houses.
        for (int a = 0; a < 6; a++)
            if (a != player && w.states[a].capital) {
                for (int i = 0; i < int(court.size()); i++)
                    if (living(i) && court[i].realm == a && court[i].spouse < 0 &&
                        age(w, i) >= 18 && age(w, i) < 46) {
                        for (int j = i + 1; j < int(court.size()); j++)
                            if (living(j) && court[j].realm == a &&
                                court[j].house != court[i].house && court[j].sex != court[i].sex &&
                                court[j].spouse < 0 && age(w, j) >= 18 && age(w, j) < 46 &&
                                court[i].parent != j && court[j].parent != i &&
                                line.people[i].parent2 != j && line.people[j].parent2 != i) {
                                if (related(i, j))
                                    continue;
                                court[i].spouse = j;
                                wedding(w, i, j);
                                court[j].spouse = i;
                                court[i].birth = day + 280;
                                break;
                            }
                    }
            }
    }
    if (day % 30 == 0) {
        int worst = -1;
        for (int i = 0; i < int(court.size()); i++)
            if (living(i) && court[i].realm == player && i != line.throne[player] &&
                age(w, i) >= 18) {
                auto& s = line.people[i];
                if (s.land) {
                    auto& p = w.lands[s.land - 1];
                    p.loyalty = clamp(p.loyalty + (s.regard >= 65 ? 3 : -2), 0, 100);
                }
                if (s.regard < 35 && (worst < 0 || s.regard < line.people[worst].regard))
                    worst = i;
            }
        if (worst < 0 || bloodline.wars[player].rival >= 0) {
            line.threat = 0;
            line.conspirator = -1;
        } else {
            if (worst != line.conspirator) {
                line.conspirator = worst;
                line.threat = 0;
                note(w, "Угроза короне • " + court[worst].name);
                if (!line.alarm) {
                    line.alarm = 3;
                    line.herald = "Во главе заговора — " + court[worst].name;
                }
            }
            line.threat += 15 - (bloodline.spy[player] > day ? 9 : 0) +
                           (line.people[worst].land ? 10 : 0) - (office(3) >= 0 ? 9 : 0);
            if (line.threat >= 100) {
                line.threat = 0;
                line.conspirator = -1;
                if (line.people[worst].land)
                    challenge(w, player, worst);
                else if (roll(worst, 8) < (office(3) >= 0 ? 20 : 55))
                    demise(w, line.throne[player], "Дворцовый переворот");
                else {
                    note(w, "Заговор сорван • " + court[worst].name);
                    line.people[worst].land = 0;
                }
                remember(worst, 40, "Исход заговора");
            }
        }
    }
    // Resolve each outbreak in weekly pulses, keyed to its own start date.
    for (int i = 0; i < 60; i++) {
        auto& d = line.place[i];
        if (d.illness < 0)
            continue;
        auto& p = w.lands[i];
        int a = p.owner;
        auto& ill = diseases[d.illness];
        if (day >= d.until) {
            d.illness = -1;
            d.immune = day + 240;
            d.lockdown = 0;
            note(w, p.name + " • мор отступил, потери " + to_string(d.toll));
            continue;
        }
        if ((d.until - day) % 7 != 0 || d.until - day == ill.days)
            continue;
        bool sealed = d.lockdown > day,
             care = a == player && (line.medicine > day || office(4) >= 0);
        int loss =
            min(max(0, p.pop - 500), p.pop * ill.loss / 1000 / (sealed ? 2 : 1) / (care ? 2 : 1));
        if (hasClinic(i))
            loss /= 2;
        d.toll += loss;
        p.pop -= loss;
        if (a == player)
            line.casualties += loss;
        if (!sealed && roll(i, 1) < ill.spread) {
            int start = roll(i, 9) % 60;
            for (int j = 0; j < 60; j++) {
                int b = (start + j) % 60;
                if (near[i + 1][b + 1] && outbreak(w, b, d.illness))
                    break;
            }
        }
        if (w.states[a].capital == p.id)
            for (int j = 0; j < int(court.size()); j++) {
                auto& s = line.people[j];
                if (court[j].realm != a || !living(j) || s.illness >= 0 || s.immune > day)
                    continue;
                if (roll(j, 4) < (sealed ? 4 : 14)) {
                    s.illness = d.illness;
                    s.recovery = day + 21;
                    note(w, court[j].name + " • " + ill.name);
                    if (j == line.throne[player] && line.alarm != 1) {
                        line.alarm = 2;
                        line.herald = court[j].name + " • " + ill.name;
                    }
                }
            }
    }
    for (int j = 0; j < int(court.size()); j++)
        if (living(j)) {
            auto& s = line.people[j];
            int a = court[j].realm;
            if (s.illness >= 0 && day >= s.recovery) {
                auto& ill = diseases[s.illness];
                int fatal = ill.fatal + max(0, 55 - bloodline.people[j].health) / 2 +
                            (age(w, j) > 60 ? 16 : 0);
                if (a == player) {
                    if (office(4) >= 0)
                        fatal /= 2;
                    if (line.medicine > day)
                        fatal /= 3;
                }
                s.illness = -1;
                s.immune = day + 365;
                if (roll(j, 5) < fatal) {
                    demise(w, j, ill.name);
                    continue;
                }
                note(w, court[j].name + " • выздоровление");
            }
            if (day % 365 == 0 && age(w, j) >= 58 && roll(j, 6) < (age(w, j) - 56) * 2)
                demise(w, j, "Старость");
        }
    refresh(w);
}
