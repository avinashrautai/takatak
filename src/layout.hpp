#pragma once
#include <string_view>
#include <array>
#include <cstddef>
// SPDX-License-Identifier: LGPL-2.1-or-later
// Traditional layout data adapted from mr-krutidev.mim, m17n-db REL-1-8-13.
// Upstream notice: Copyright (c) 2006-2007 Red Hat, Inc. All Rights Reserved.
// Marathi input method author: Aniruddha Purushottamrao Mohod.
// Modified layout data; see docs/THIRD-PARTY.md and LGPL-2.1.txt.
namespace taktak::layout {
struct Entry { char key; std::u32string_view value; };
// Functional layout reference: traditional Remington/Godrej (see docs).
// Rules and implementation are original; not a port of m17n source code.
constexpr Entry consonants[] = {
    {'Q',U"फ"},{'E',U"म्"},{'e',U"म"},{'R',U"त्"},{'r',U"त"},
    {'T',U"ज्"},{'t',U"ज"},{'Y',U"ल्"},{'y',U"ल"},{'U',U"न्"},{'u',U"न"},
    {'I',U"प्"},{'i',U"प"},{'O',U"व्"},{'o',U"व"},{'P',U"च्"},{'p',U"च"},
    {'{',U"क्ष्"},{'[',U"ख्"},{'}',U"द्व"},
    {'D',U"क्"},{'d',U"क"},{'F',U"थ्"},{'G',U"ळ"},{'g',U"ह"},
    {'H',U"भ्"},{'J',U"श्र"},{'j',U"र"},{'K',U"ज्ञ"},{'L',U"स्"},{'l',U"स"},
    {':',U"रू"},{';',U"य"},{'"',U"ष्"},{'\'',U"श्"},
    {'X',U"ग्"},{'x',U"ग"},{'C',U"ब्"},{'c',U"ब"},
    {'V',U"ट"},{'B',U"ठ"},{'N',U"छ"},{'n',U"द"},{'M',U"ड"},
    {'<',U"ढ"},{'>',U"झ"},{'.',U"ण्"},{'?',U"घ्"},{'/',U"ध्"},{'=',U"त्र"}
};
constexpr Entry independent[] = {{'v',U"अ"},{'b',U"इ"},{'m',U"उ"},{',',U"ए"},{'_',U"ऋ"}};
constexpr Entry dependent[] = {{'k',U"ा"},{'h',U"ी"},{'q',U"ु"},{'w',U"ू"},{'`',U"ृ"},{'s',U"े"},{'S',U"ै"},{'W',U"ॅ"}};
constexpr Entry punctuation[] = {{'!',U"!"},{'@',U"@"},{'#',U"#"},{'$',U"₹"},{'%',U":"},{'^',U"'"},{'&',U"-"},{'*',U"*"},{'(',U"("},{')',U")"},{'-',U"."},{']',U","},{'\\',U"?"},{'A',U"।"},{'|',U"|"}};
template <std::size_t N> constexpr auto indexed(const Entry (&entries)[N]) {
    std::array<std::u32string_view,128> table{};
    for (const auto& entry : entries) table[static_cast<unsigned char>(entry.key)] = entry.value;
    return table;
}
inline std::u32string_view lookup(const std::array<std::u32string_view,128>& table, char key) noexcept {
    const auto index = static_cast<unsigned char>(key);
    return index < table.size() ? table[index] : std::u32string_view{};
}
}
