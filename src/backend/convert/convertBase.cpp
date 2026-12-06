// src/backend/convert/convertBase.cpp

#include "convertBase.hpp"
#include <cstdint>

namespace wisp::convert {

namespace {

const char *baseLabel(int base) {
    switch (base) {
        case 2: return "bin";
        case 8: return "oct";
        case 10: return "dec";
        default: return "hex";
    }
}

const char *basePrefix(int base) {
    switch (base) {
        case 2: return "0b";
        case 8: return "0o";
        case 16: return "0x";
        default: return "";
    }
}

// Digits only, underscores allowed as separators. False on bad digits or
// overflow past 64 bits.
bool parseDigits(const std::string &text, int base, uint64_t &out) {
    uint64_t v = 0;
    bool any = false;

    for (char c : text) {
        if (c == '_') continue;

        int d;
        if (c >= '0' && c <= '9') {
            d = c - '0';
        } else if (c >= 'a' && c <= 'f') {
            d = c - 'a' + 10;
        } else {
            return false;
        }

        if (d >= base) return false;
        if (v > (UINT64_MAX - static_cast<uint64_t>(d)) / static_cast<uint64_t>(base)) return false;

        v = (v * static_cast<uint64_t>(base)) + static_cast<uint64_t>(d);
        any = true;
    }

    if (!any) return false;
    out = v;
    return true;
}

std::string digitsOf(uint64_t v, int base) {
    if (v == 0) return "0";
    std::string s;
    while (v > 0) {
        s.insert(s.begin(), "0123456789abcdef"[v % static_cast<uint64_t>(base)]);
        v /= static_cast<uint64_t>(base);
    }
    return s;
}

// "11111111" -> "1111 1111"
std::string groupNibbles(const std::string &bits) {
    std::string out;
    const size_t n = bits.size();
    for (size_t i = 0; i < n; i++) {
        if (i > 0 && (n - i) % 4 == 0) out += ' ';
        out += bits[i];
    }
    return out;
}

Row makeRow(uint64_t v, int base) {
    const std::string digits = digitsOf(v, base);
    const std::string prefix = basePrefix(base);
    const std::string shown = (base == 2) ? groupNibbles(digits) : digits;
    return Row{baseLabel(base), prefix + shown, prefix + digits};
}

} // namespace

int baseFromName(const std::string &name) {
    if (name == "bin" || name == "binary") return 2;
    if (name == "oct" || name == "octal") return 8;
    if (name == "dec" || name == "decimal") return 10;
    if (name == "hex" || name == "hexadecimal") return 16;
    return 0;
}

int baseFromPrefix(const std::string &token) {
    if (token.size() <= 2 || token[0] != '0') return 0;
    switch (token[1]) {
        case 'x': return 16;
        case 'b': return 2;
        case 'o': return 8;
        default: return 0;
    }
}

namespace {

struct Plan {
    int from = 0;
    int to = 0; // 0 means "list the other bases"
    uint64_t value = 0;
    std::string echo;
};

bool parseUnits(const std::vector<std::string> &units, std::vector<int> &bases) {
    if (units.size() > 2) return false;
    for (const std::string &u : units) {
        const int b = baseFromName(u);
        if (b == 0) return false;
        bases.push_back(b);
    }
    return true;
}

// "ff hex bin": explicit source and target. Only strip a prefix that agrees
// with the source.
bool planExplicit(const std::string &token, int prefixBase, const std::vector<int> &bases, Plan &plan) {
    plan.from = bases[0];
    plan.to = bases[1];
    const std::string digits = (prefixBase == plan.from) ? token.substr(2) : token;
    if (!parseDigits(digits, plan.from, plan.value)) return false;
    plan.echo = token + " " + baseLabel(plan.from);
    return true;
}

// "0xff" or "0xff bin": the prefix names the source.
bool planPrefixed(const std::string &token, int prefixBase, const std::vector<int> &bases, Plan &plan) {
    plan.from = prefixBase;
    plan.to = bases.empty() ? 0 : bases[0];
    plan.echo = token;
    return parseDigits(token.substr(2), plan.from, plan.value);
}

// "255 hex" or "ff hex": try decimal first, else read in the named base.
bool planBare(const std::string &token, int base, Plan &plan) {
    if (parseDigits(token, 10, plan.value)) {
        plan.from = 10;
        plan.to = base;
        plan.echo = token + " dec";
        return true;
    }
    if (parseDigits(token, base, plan.value)) {
        plan.from = base;
        plan.echo = token + " " + baseLabel(base);
        return true;
    }
    return false;
}

bool makePlan(const std::string &token, const std::vector<int> &bases, Plan &plan) {
    const int prefixBase = baseFromPrefix(token);
    if (bases.size() == 2) return planExplicit(token, prefixBase, bases, plan);
    if (prefixBase != 0) return planPrefixed(token, prefixBase, bases, plan);
    if (bases.size() == 1) return planBare(token, bases[0], plan);
    return false;
}

std::vector<Row> makeRows(const Plan &plan) {
    std::vector<Row> rows;
    if (plan.to != 0) {
        rows.push_back(makeRow(plan.value, plan.to));
        return rows;
    }
    for (int b : {2, 8, 10, 16}) {
        if (b != plan.from) rows.push_back(makeRow(plan.value, b));
    }
    return rows;
}

} // namespace

bool runBase(const std::string &token, const std::vector<std::string> &units, Result &out) {
    std::vector<int> bases;
    if (!parseUnits(units, bases)) return false;

    Plan plan;
    if (!makePlan(token, bases, plan)) return false;

    out.ok = true;
    out.input = plan.echo;
    out.rows = makeRows(plan);
    return true;
}

} // namespace wisp::convert
