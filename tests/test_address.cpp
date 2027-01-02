// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/address.h"

#include <iostream>
#include <set>

using namespace address;

static int failures = 0;

#define EXPECT(condition)                                                        \
    do {                                                                         \
        if (!(condition)) {                                                      \
            std::cerr << __FILE__ << ':' << __LINE__ << ": " #condition "\n";    \
            ++failures;                                                          \
        }                                                                        \
    } while (0)

static const Kind B = Kind::mil141b;
static const Kind N = Kind::stanag4538;

static int errors(const std::vector<Finding>& findings) {
    int n = 0;
    for (const auto& f : findings) n += f.error;
    return n;
}

static int warnings(const std::vector<Finding>& findings) {
    return static_cast<int>(findings.size()) - errors(findings);
}

static void known_answers() {
    EXPECT(number(B, {3, 7}) == 103);
    EXPECT(number(N, {3, 7}) == 55);
    EXPECT(number(B, {59, 0}) == 1888);
    EXPECT(text(N, {3, 7}) == "4538 3/7");
    const auto forms = on_air({3, 7});
    EXPECT(forms && (*forms)[0].member == 3 && (*forms)[0].group == 14);
    EXPECT(forms && (*forms)[1].member == 3 && (*forms)[1].group == 15);
}

static void limits() {
    EXPECT(number(B, {0, 0}) == 0);
    EXPECT(number(B, {63, 31}) == 2047);
    EXPECT(number(N, {63, 15}) == 1023);
    EXPECT(!number(B, {-1, 0}) && !number(B, {64, 0}));
    EXPECT(!number(B, {0, -1}) && !number(B, {0, 32}));
    EXPECT(!number(N, {0, 16}));
    EXPECT(!from_number(B, -1) && !from_number(B, 2048));
    EXPECT(!from_number(N, -1) && !from_number(N, 1024));
    EXPECT(!on_air({0, 16}) && !on_air({64, 0}));
}

static void round_trip() {
    for (const Kind kind : {B, N}) {
        int expected = 0;
        for (int member = 0; member < kMembers; ++member)
            for (int group = 0; group < groups(kind); ++group, ++expected) {
                const auto n = number(kind, {member, group});
                EXPECT(n == expected);
                const auto back = from_number(kind, expected);
                EXPECT(back && back->member == member && back->group == group);
            }
    }
    // The on-air forms of all 4538 addresses cover the 141B space once each.
    std::set<int> seen;
    for (int n = 0; n < 1024; ++n)
        for (const Address& a : *on_air(*from_number(N, n))) seen.insert(*number(B, a));
    EXPECT(seen.size() == 2048);
}

static void refusals() {
    for (const Kind kind : {B, N}) {
        const int top = groups(kind) - 1;
        EXPECT(refusal(kind, {0, 0}).empty());
        EXPECT(refusal(kind, {58, top}).empty());
        EXPECT(refusal(kind, {59, 0}) == "member 59 is kept for services");
        for (int member = 60; member < 64; ++member)
            EXPECT(refusal(kind, {member, 0}) ==
                   "members 60..63 are for stations calling into a network and are never assigned");
        EXPECT(refusal(kind, {64, 0}) == "member is outside 0..63");
        EXPECT(refusal(kind, {-1, 0}) == "member is outside 0..63");
        EXPECT(refusal(kind, {0, top + 1}) == "group is outside 0.." + std::to_string(top));
        const auto f = check({{"ALFA1", kind, {59, 0}}, {"BRAVO2", kind, {60, 0}}});
        EXPECT(errors(f) == 2 && f.size() == 2);
    }
}

static void same_address_two_names() {
    for (const Kind kind : {B, N}) {
        const auto f = check({{"ALFA1", kind, {3, 7}}, {"BRAVO2", kind, {3, 7}}});
        EXPECT(errors(f) == 1 && f.size() == 1);
        EXPECT(f.size() == 1 && f[0].entry == 1 && f[0].other == 0);
    }
    // The same line twice is one assignment.
    EXPECT(check({{"ALFA1", B, {3, 7}}, {"ALFA1", B, {3, 7}}}).empty());
}

static void one_name_two_addresses() {
    for (const Kind kind : {B, N}) {
        const auto f = check({{"ALFA1", kind, {3, 7}}, {"ALFA1", kind, {4, 7}}});
        EXPECT(errors(f) == 1 && f.size() == 1);
        // A refused entry is reported once and is not compared with later ones.
        const auto g = check({{"ALFA1", kind, {59, 0}}, {"ALFA1", kind, {3, 7}}});
        EXPECT(g.size() == 1 && g[0].entry == 0 && g[0].other == kNoEntry);
    }
    EXPECT(check({{"ALFA1", B, {3, 7}}, {"ALFA1", N, {4, 7}}}).empty());
}

static void clash_on_the_air() {
    for (const int group : {14, 15}) {
        const Entry nato{"ALFA1", N, {3, 7}};
        const Entry mil{"BRAVO2", B, {3, group}};
        const std::string tail =
            group == 14 ? " are the same on the air inside one network, which C.4.5.4 does not allow"
                        : " are the same on the air only in calls between networks";
        const std::string n = "4538 3/7 of ALFA1", b = "141B 3/" + std::to_string(group) + " of BRAVO2";
        for (const auto& f : {check({nato, mil}), check({mil, nato})})
            EXPECT(warnings(f) == 1 && errors(f) == 0);
        const auto later_mil = check({nato, mil}), later_nato = check({mil, nato});
        EXPECT(later_mil.size() == 1 && later_mil[0].message == b + " and " + n + tail);
        EXPECT(later_nato.size() == 1 && later_nato[0].message == n + " and " + b + tail);
        EXPECT(check({nato, {"ALFA1", B, {3, group}}}).empty());
    }
    EXPECT(check({{"ALFA1", N, {3, 7}}, {"BRAVO2", B, {3, 13}}}).empty());
    EXPECT(check({{"ALFA1", N, {3, 7}}, {"BRAVO2", B, {3, 16}}}).empty());
    EXPECT(check({{"ALFA1", N, {3, 7}}, {"BRAVO2", B, {4, 14}}}).empty());
    EXPECT(check({{"ALFA1", N, {3, 7}}, {"BRAVO2", B, {3, 7}}}).empty());
}

static void tables() {
    const auto good = flat_table({{"BRAVO2", B, {58, 31}},
                                  {"ALFA1", B, {3, 7}},
                                  {"ALFA1", N, {3, 7}},
                                  {"CHARLIE3", N, {5, 0}}},
                                 "ALFA1");
    EXPECT(good.json == "{\"ALFA1\": 103, \"BRAVO2\": 1887}\n");
    EXPECT(good.findings.empty());

    const auto warned = flat_table({{"ALFA1", B, {3, 14}}, {"BRAVO2", N, {3, 7}}}, "ALFA1");
    EXPECT(warned.json == "{\"ALFA1\": 110}\n" && warnings(warned.findings) == 1);

    const std::vector<std::vector<Entry>> bad = {
        {},
        {{"BRAVO2", B, {3, 7}}},                              // station missing
        {{"ALFA1", N, {3, 7}}},                               // station only in 4538
        {{"ALFA1", B, {3, 7}}, {"BRAVO2", B, {3, 7}}},        // number twice
        {{"ALFA1", B, {3, 7}}, {"ALFA1", B, {3, 8}}},         // name twice
        {{"ALFA1", B, {59, 0}}},                              // member kept
        {{"ALFA1", B, {64, 0}}},                              // out of range
        {{"ALFA1", B, {3, 7}}, {"bravo2", B, {3, 8}}},        // lower case
        {{"ALFA1", B, {3, 7}}, {"BRAVO-2", B, {3, 8}}},       // other character
        {{"ALFA1", B, {3, 7}}, {"ABCDEFGHIJKLMNOP", B, {3, 8}}},  // 16 characters
        {{"ALFA1", B, {3, 7}}, {"BRAVO2", N, {60, 0}}},       // bad 4538 entry
    };
    for (const auto& entries : bad) {
        const auto t = flat_table(entries, "ALFA1");
        EXPECT(t.json.empty() && errors(t.findings) > 0);
    }
    EXPECT(valid_name("A") && valid_name("ABCDEFGHIJKLMNO"));
    EXPECT(!valid_name("") && !valid_name("ABCDEFGHIJKLMNOP"));
}

int main() {
    known_answers();
    limits();
    round_trip();
    refusals();
    same_address_two_names();
    one_name_two_addresses();
    clash_on_the_air();
    tables();
    if (failures) std::cerr << failures << " failure(s)\n";
    return failures ? 1 : 0;
}
