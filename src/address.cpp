// SPDX-License-Identifier: GPL-3.0-or-later
#include "address.h"

#include <map>

namespace address {

std::optional<int> number(Kind kind, Address a) {
    if (a.member < 0 || a.member >= kMembers || a.group < 0 || a.group >= groups(kind))
        return std::nullopt;
    return a.member * groups(kind) + a.group;
}

std::optional<Address> from_number(Kind kind, int n) {
    if (n < 0 || n >= kMembers * groups(kind)) return std::nullopt;
    return Address{n / groups(kind), n % groups(kind)};
}

std::string refusal(Kind kind, Address a) {
    if (a.member < 0 || a.member >= kMembers) return "member is outside 0..63";
    if (a.group < 0 || a.group >= groups(kind))
        return "group is outside 0.." + std::to_string(groups(kind) - 1);
    if (a.member == kServiceMember) return "member 59 is kept for services";
    if (a.member > kServiceMember)
        return "members 60..63 are for stations calling into a network and are never assigned";
    return "";
}

std::optional<std::array<Address, 2>> on_air(Address a) {
    if (!number(Kind::stanag4538, a)) return std::nullopt;
    return std::array<Address, 2>{{{a.member, 2 * a.group}, {a.member, 2 * a.group + 1}}};
}

std::string text(Kind kind, Address a) {
    return std::string(kind == Kind::mil141b ? "141B " : "4538 ") + std::to_string(a.member) +
           "/" + std::to_string(a.group);
}

namespace {

bool same(Address a, Address b) { return a.member == b.member && a.group == b.group; }

// The XN bit under which the 4538 address is the 141B address on the air; empty if neither.
std::optional<int> cross_net(Address a4538, Address a141b) {
    const auto forms = on_air(a4538);
    if (!forms) return std::nullopt;
    for (int xn = 0; xn < 2; ++xn)
        if (same((*forms)[xn], a141b)) return xn;
    return std::nullopt;
}

}  // namespace

std::vector<Finding> check(const std::vector<Entry>& entries) {
    std::vector<Finding> findings;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const Entry& e = entries[i];
        const std::string where = text(e.kind, e.address);
        const std::string why = refusal(e.kind, e.address);
        if (!why.empty()) {
            findings.push_back({true, i, kNoEntry, where + ": " + why});
            continue;
        }
        for (std::size_t j = 0; j < i; ++j) {
            const Entry& o = entries[j];
            if (!refusal(o.kind, o.address).empty()) continue;
            if (o.kind == e.kind) {
                const bool one_name = o.name == e.name;
                const bool one_address = same(o.address, e.address);
                if (one_address && !one_name)
                    findings.push_back(
                        {true, i, j, where + " is given to both " + o.name + " and " + e.name});
                if (one_name && !one_address)
                    findings.push_back({true, i, j, e.name + " has both " +
                                                        text(o.kind, o.address) + " and " + where});
            } else if (o.name != e.name) {
                const auto xn = e.kind == Kind::stanag4538 ? cross_net(e.address, o.address)
                                                           : cross_net(o.address, e.address);
                // C.4.5.4 wants each address distinct in its network. A warning only: the input
                // does not say whether a network uses both forms on the air.
                if (xn)
                    findings.push_back(
                        {false, i, j,
                         where + " of " + e.name + " and " + text(o.kind, o.address) + " of " +
                             o.name + " are the same on the air" +
                             (*xn == 0 ? " inside one network, which C.4.5.4 does not allow"
                                       : " only in calls between networks")});
            }
        }
    }
    return findings;
}

bool valid_name(const std::string& name) {
    return !name.empty() && name.size() <= 15 &&
           name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") == std::string::npos;
}

Table flat_table(const std::vector<Entry>& entries, const std::string& self) {
    Table table{check(entries), ""};
    std::map<std::string, int> numbers;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const Entry& e = entries[i];
        if (e.kind != Kind::mil141b) continue;
        if (!valid_name(e.name))
            table.findings.push_back(
                {true, i, kNoEntry, "name " + e.name + " is not 1 to 15 of A-Z and 0-9"});
        // An address that check() refuses never reaches the output.
        if (const auto n = number(e.kind, e.address)) numbers[e.name] = *n;
    }
    if (numbers.count(self) == 0)
        table.findings.push_back(
            {true, kNoEntry, kNoEntry, "station " + self + " has no 141B entry"});
    for (const Finding& f : table.findings)
        if (f.error) return table;
    std::string separator = "{";
    for (const auto& [name, n] : numbers) {
        table.json += separator + "\"" + name + "\": " + std::to_string(n);
        separator = ", ";
    }
    table.json += "}\n";
    return table;
}

}  // namespace address
