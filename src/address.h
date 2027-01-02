// SPDX-License-Identifier: GPL-3.0-or-later
// 3G ALE addresses: MIL-STD-188-141B Notice 1, Appendix C, C.4.5 to C.4.5.6.
#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace address {

enum class Kind { mil141b, stanag4538 };

struct Address {
    int member;
    int group;
};

constexpr int kMembers = 64;
constexpr int kServiceMember = 59;  // kept for services; 60 to 63 are for net entry

constexpr int groups(Kind kind) { return kind == Kind::mil141b ? 32 : 16; }

// member * groups(kind) + group. Empty outside the address space.
std::optional<int> number(Kind kind, Address a);
std::optional<Address> from_number(Kind kind, int number);

// Why no station may hold this address; empty if one may.
std::string refusal(Kind kind, Address a);

// The two 141B addresses that a 4538 address is on the air, XN 0 then XN 1. C.4.5.6 gives this
// for a 10-bit NATO ARCS address; that a 4538 address is one is an inference, not confirmed.
std::optional<std::array<Address, 2>> on_air(Address a4538);

// "141B 3/7" or "4538 3/7".
std::string text(Kind kind, Address a);

struct Entry {
    std::string name;
    Kind kind;
    Address address;
};

constexpr std::size_t kNoEntry = static_cast<std::size_t>(-1);

// `entry` is the entry the finding is about and `other` the earlier entry it collides with.
// Either is kNoEntry when there is none.
struct Finding {
    bool error;  // false: warning
    std::size_t entry;
    std::size_t other;
    std::string message;
};

std::vector<Finding> check(const std::vector<Entry>& entries);

// 1 to 15 characters from A-Z and 0-9.
bool valid_name(const std::string& name);

struct Table {
    std::vector<Finding> findings;
    std::string json;  // empty if any finding is an error
};

// The flat {"NAME": number} table of the 141B entries, for the station `self`.
Table flat_table(const std::vector<Entry>& entries, const std::string& self);

}  // namespace address
