// SPDX-License-Identifier: GPL-3.0-or-later
// ale-address: check hand-typed 3G addresses and write the flat table. Reads stdin only.
#include "address.h"

#include <charconv>
#include <cstdio>
#include <iostream>
#include <sstream>

namespace {

// Digits only: no sign, no trailing characters, no overflow.
bool parse_int(const std::string& s, int& value) {
    if (s.empty() || s[0] < '0' || s[0] > '9') return false;
    const auto result = std::from_chars(s.data(), s.data() + s.size(), value);
    return result.ec == std::errc() && result.ptr == s.data() + s.size();
}

// Reads the entries and the line each is on. False if any line is malformed.
bool read_entries(std::istream& in, std::vector<address::Entry>& entries, std::vector<int>& lines) {
    bool ok = true;
    std::string line;
    for (int n = 1; std::getline(in, line); ++n) {
        std::istringstream fields(line.substr(0, line.find('#')));
        std::string name, kind, member, group, extra;
        if (!(fields >> name)) continue;
        address::Entry e{name, address::Kind::mil141b, {0, 0}};
        std::string why;
        if (!(fields >> kind >> member >> group) || (fields >> extra))
            why = "expected NAME 141b|4538 MEMBER GROUP";
        else if (kind != "141b" && kind != "4538")
            why = "kind must be 141b or 4538";
        else if (!parse_int(member, e.address.member))
            why = "member is not a number";
        else if (!parse_int(group, e.address.group))
            why = "group is not a number";
        if (!why.empty()) {
            std::cerr << "line " << n << ": error: " << why << '\n';
            ok = false;
            continue;
        }
        if (kind == "4538") e.kind = address::Kind::stanag4538;
        entries.push_back(e);
        lines.push_back(n);
    }
    // std::cin reads through C stdio: a read error looks like the end of the input to the
    // stream, and only stdin records it.
    if (in.bad() || std::ferror(stdin)) {
        std::cerr << "error: cannot read the input\n";
        ok = false;
    }
    return ok;
}

// Writes the findings to stderr. False if any is an error.
bool report(const std::vector<address::Finding>& findings, const std::vector<int>& lines) {
    bool ok = true;
    for (const auto& f : findings) {
        if (f.entry != address::kNoEntry) std::cerr << "line " << lines[f.entry] << ": ";
        std::cerr << (f.error ? "error: " : "warning: ") << f.message;
        if (f.other != address::kNoEntry) std::cerr << " (see line " << lines[f.other] << ")";
        std::cerr << '\n';
        if (f.error) ok = false;
    }
    return ok;
}

}  // namespace

int main(int argc, char** argv) {
    const std::vector<std::string> args(argv + (argc > 0), argv + argc);
    const bool checking = args.size() == 1 && args[0] == "check";
    const bool tabling = args.size() == 3 && args[0] == "table" && args[1] == "--self";
    if (!checking && !tabling) {
        std::cerr << "usage: ale-address check < entries\n"
                     "       ale-address table --self NAME < entries\n";
        return 2;
    }

    std::vector<address::Entry> entries;
    std::vector<int> lines;
    const bool read = read_entries(std::cin, entries, lines);
    if (checking) {
        const bool clean = report(address::check(entries), lines);
        return read && clean ? 0 : 1;
    }
    // A malformed line may hold an entry, so no table is built from the rest.
    if (!read) {
        report(address::check(entries), lines);
        return 1;
    }
    const address::Table table = address::flat_table(entries, args[2]);
    if (!report(table.findings, lines)) return 1;
    if (!(std::cout << table.json << std::flush)) {
        std::cerr << "error: cannot write the table\n";
        return 1;
    }
    return 0;
}
