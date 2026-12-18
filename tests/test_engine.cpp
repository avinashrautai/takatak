#include "engine.hpp"
#include "m17n_cases.hpp"
#include <iostream>
#include <string>
#include <string_view>
#include <array>
using namespace taktak;
static int checks=0, failed=0;
void check(bool value, const std::string& name) {
    ++checks;
    if (!value) { ++failed; std::cerr << "FAIL: " << name << '\n'; }
}
std::u32string convert(std::string_view keys, Digits digits = Digits::Marathi, Mode mode = Mode::Marathi) {
    Engine engine; engine.set_digits(digits); engine.set_mode(mode);
    std::u32string output;
    for (char c: keys) { const auto u = engine.feed(c); output += u.committed; }
    output += engine.commit().committed;
    return output;
}
void expect(std::string_view keys, std::u32string_view expected) {
    auto actual=convert(keys);
    check(actual==expected,std::string(keys)+" expected "+utf8(std::u32string(expected))+" got "+utf8(actual));
}
int main() {
    for (const auto& item : std::array<std::pair<std::string_view,std::u32string_view>,36>{{
        {"d",U"क"},{"[k",U"ख"},{"x",U"ग"},{"?k",U"घ"},{"~}",U"ङ"},
        {"p",U"च"},{"N",U"छ"},{"t",U"ज"},{">",U"झ"},{"~|",U"ञ"},
        {"V",U"ट"},{"B",U"ठ"},{"M",U"ड"},{"<",U"ढ"},{".k",U"ण"},
        {"r",U"त"},{"Fk",U"थ"},{"n",U"द"},{"/k",U"ध"},{"u",U"न"},
        {"i",U"प"},{"Q",U"फ"},{"c",U"ब"},{"Hk",U"भ"},{"e",U"म"},
        {";",U"य"},{"j",U"र"},{"y",U"ल"},{"o",U"व"},{"'k",U"श"},
        {"\"k",U"ष"},{"l",U"स"},{"g",U"ह"},{"G",U"ळ"},{"~:k",U"ऱ"},{"~:",U"ऱ्"}
    }}) expect(item.first,item.second);
    for (const auto& item : std::array<std::pair<std::string_view,std::u32string_view>,14>{{
        {"v",U"अ"},{"vk",U"आ"},{"b",U"इ"},{"bZ",U"ई"},{"m",U"उ"},{"mw",U"ऊ"},{"_",U"ऋ"},
        {",",U"ए"},{",S",U"ऐ"},{"vks",U"ओ"},{"vkS",U"औ"},{"vW",U"ॲ"},{"vkW",U"ऑ"},{"A",U"।"}
    }}) expect(item.first,item.second);
    for (const auto& item : std::array<std::pair<std::string_view,std::u32string_view>,17>{{
        {"dk",U"का"},{"fd",U"कि"},{"dh",U"की"},{"dq",U"कु"},{"dw",U"कू"},{"d`",U"कृ"},
        {"ds",U"के"},{"dS",U"कै"},{"dks",U"को"},{"dkS",U"कौ"},{"dW",U"कॅ"},{"dkW",U"कॉ"},
        {"da",U"कं"},{"daa",U"कँ"},{"da~",U"कः"},{"d~",U"क्"},{"d+",U"क़"}
    }}) expect(item.first,item.second);
    for (const auto& item : std::array<std::pair<std::string_view,std::u32string_view>,26>{{
        {"L",U"स्"},{"Dr",U"क्त"},{"fDr",U"क्ति"},{"dZ",U"र्क"},{"dz",U"क्र"},{"fdZ",U"र्कि"},
        {"fdz",U"क्रि"},{"dkZ",U"र्का"},{"f[kZ",U"र्खि"},
        {"f[k",U"खि"},{"[kk",U"खा"},{"Hkks",U"भो"},{"{k",U"क्ष"},{"K",U"ज्ञ"},
        {"J",U"श्र"},{"=",U"त्र"},{"n~o",U"द्व"},{"n~;",U"द्य"},{"jw",U"रू"},{"~:;",U"ऱ्य"},
        {"fLFk",U"स्थि"},{"f'p",U"श्चि"},{"d+~",U"क़्"},{"D;",U"क्य"},{"fD;",U"क्यि"},
        {"fJ",U"श्रि"}
    }}) expect(item.first,item.second);
    expect("ejkBh",U"मराठी");
    expect("ueLrs",U"नमस्ते");
    expect("ejkBh !@#$%^&*()",U"मराठी !@#₹:'-*()");
    expect("1234567890",U"१२३४५६७८९०");
    check(convert("1234567890",Digits::Western)==U"1234567890","western digits");
    check(convert("Abc!@#$%^&*()",Digits::Marathi,Mode::English)==U"Abc!@#$%^&*()","English symbols passthrough");
    expect("d-]\\ A",U"क.,? ।");
    // Reported typing regressions: 2026-12-17.
    expect("MM",U"ड्ड");
    expect("yMMw",U"लड्डू");
    // Explicit ra+halant before ya/ha selects Marathi eyelash ra.
    expect("dSj~;k",U"कैऱ्या");
    expect("lkj~;k",U"साऱ्या");
    expect("nj~;k",U"दऱ्या");
    expect("rj~gk",U"तऱ्हा");
    expect("dk;Z",U"कार्य");
    expect("dS~:;k",U"कैऱ्या");
    expect("vkgsr",U"आहेत");
    expect("vkgksr",U"आहोत");
    Engine eyelash;
    eyelash.feed('j'); eyelash.feed('~');
    check(eyelash.feed(';').preedit==U"ऱ्य","eyelash ra before ya");
    check(eyelash.backspace().preedit==U"र्","undo eyelash ya restores ordinary half ra");
    check(eyelash.feed('g').preedit==U"ऱ्ह","eyelash ha after undo");

    expect("yM~Mw",U"लड्डू");
    expect("jkmwr",U"राऊत");
    expect("jkmr",U"राउत");
    expect("jw",U"रू");
    expect("mw",U"ऊ");
    expect("dd",U"कक");
    expect("nn",U"दद");
    expect("M M",U"ड ड");
    expect("MwM",U"डूड");
    expect("MZM",U"र्डड");
    expect("fMM",U"ड्डि");
    expect("|",U"|");
    expect("d|",U"क|");
    expect("D|",U"क्|");
    expect("~|",U"ञ");
    expect("d~|",U"क्ञ");
    expect("~|~t",U"ञ्ज");
    expect("f~|",U"ञि");
    expect("fd~|",U"क्ञि");
    expect("a~|",U"ः|");
    check(convert("MM\\|",Digits::Marathi,Mode::English)==U"MM\\|","English passthrough");
    Engine doubled;
    check(doubled.feed('M').preedit==U"ड","dda preedit");
    auto joining=doubled.feed('M');
    check(joining.committed.empty()&&joining.preedit==U"ड्ड","dda join without commit");
    check(doubled.feed('w').preedit==U"ड्डू","dda vowel");
    check(doubled.backspace().preedit==U"ड्ड","undo dda vowel");
    check(doubled.backspace().preedit==U"ड","undo second dda");
    check(doubled.feed('M').preedit==U"ड्ड","retype after undo");
    check(doubled.cancel().preedit.empty(),"cancel dda cluster");
    Engine nya;
    nya.feed('d'); nya.feed('~');
    check(nya.feed('|').preedit==U"क्ञ","nya after explicit halant");
    check(nya.backspace().preedit==U"क्","undo nya");
    check(nya.feed('|').preedit==U"क्ञ","retype nya after undo");
    Engine raut;
    raut.feed('m'); raut.feed('w');
    check(raut.backspace().preedit==U"उ","undo independent long vowel");
    check(raut.feed('w').preedit==U"ऊ","retype independent long vowel");
    expect("{kk",U"क्षा");
    expect("dZ dZ",U"र्क र्क");
    expect("lw;Z",U"सूर्य");
    expect("dk;kZy;",U"कार्यालय");
    expect("fon~;kFkhZ",U"विद्यार्थी");
    expect("VdkVd",U"टकाटक");
    expect("ok~:;kpk",U"वाऱ्याचा");
    expect("vkWDVkscj",U"ऑक्टोबर");
    expect("laLd`r",U"संस्कृत");
    expect("Kkus'oj",U"ज्ञानेश्वर");
    // Check every unique ASCII rule from the pinned source layout.
    for (const auto& item : m17n_cases) expect(item.keys,item.expected);
    expect("}",U"द्व");
    expect("f}",U"द्वि");
    expect("}k",U"द्वा");
    expect("}Z",U"र्द्व");
    expect(":",U"रू");
    expect("D:",U"क्रू");
    expect(":Z",U"र्रू");
    expect(":a",U"रूं");
    expect("~}",U"ङ");
    expect("f~}",U"ङि");
    expect("~}~x",U"ङ्ग");
    expect("~:",U"ऱ्");
    expect("~:k",U"ऱ");
    expect("~:;",U"ऱ्य");
    Engine moved_letter;
    moved_letter.feed('~');
    check(moved_letter.feed('}').preedit==U"ङ","nga alias");
    check(moved_letter.backspace().preedit==U"्","undo nga alias");
    check(moved_letter.feed(':').preedit==U"ऱ्","eyelash ra alias");
    check(moved_letter.backspace().preedit==U"्","undo eyelash ra alias");
    moved_letter.cancel();
    check(moved_letter.feed(':').preedit==U"रू","direct ruu");
    check(moved_letter.backspace().preedit.empty(),"undo direct ruu");
    expect("n~o",U"द्व");
    expect("n~;k",U"द्या");
    expect("fn~o",U"द्वि");
    expect("eza~",U"म्रः");
    expect("R;a~",U"त्यः");
    expect("fHk",U"भि");
    Engine legacy;
    legacy.feed('>');legacy.feed('k');
    check(legacy.feed('k').preedit==U"झा","redundant k");
    check(legacy.feed('s').preedit==U"झो","legacy jho");
    check(legacy.backspace().preedit==U"झा","undo legacy vowel");
    check(legacy.backspace().preedit==U"झा","undo redundant k");
    check(legacy.feed('Z').preedit==U"र्झ","legacy reph after one k");
    // All 15 upstream keypad entries; Western preference is independent.
    Engine upstream_pad;
    for(char digit='0';digit<='9';++digit)
        check(upstream_pad.feed_numpad(digit).committed==std::u32string(1,U'०'+digit-'0'),"m17n keypad digit");
    for(char op:std::string_view("./*+-"))
        check(upstream_pad.feed_numpad(op).committed==std::u32string(1,static_cast<char32_t>(op)),"m17n keypad operator");
    Engine pad;
    check(pad.feed_numpad('7').committed==U"७","keypad Marathi digit");
    pad.set_digits(Digits::Western);
    check(pad.feed_numpad('7').committed==U"7","keypad Western digit");
    check(pad.feed_numpad('+').committed==U"+","keypad add");
    check(pad.feed_numpad('/').committed==U"/","keypad divide");
    check(!pad.feed_numpad('q').handled,"keypad unrelated key");
    for (int c=32;c<=126;++c) check(!convert(std::string(1,static_cast<char>(c))).empty(),"printable key "+std::to_string(c));
    Engine e;
    check(e.feed('f').preedit==U"ि","prefix i preview");
    check(e.feed('D').preedit==U"क्ि","half cluster pending i");
    check(e.feed('r').preedit==U"क्ति","cluster composition");
    check(e.backspace().preedit==U"क्ि","undo final consonant");
    check(e.backspace().preedit==U"ि","undo half consonant");
    check(e.backspace().preedit.empty(),"undo prefix i");
    check(!e.backspace().handled,"delegate backspace to host");
    e.feed('d'); e.feed('Z');
    check(e.backspace().preedit==U"क","undo reph");
    auto s=e.set_mode(Mode::English);
    check(s.committed==U"क"&&s.preedit.empty(),"mode change commits preedit");
    check(e.feed('A').committed==U"A","English mode");
    e.set_mode(Mode::Marathi); e.feed('d');
    check(!e.feed('\x01').handled&&e.preedit()==U"क","unhandled control keeps preedit");
    check(e.cancel().preedit.empty()&&e.commit().committed.empty(),"cancel clears composition");
    check(e.feed('d').committed.empty(),"pending cluster not committed");
    auto next=e.feed('e');
    check(next.committed==U"क"&&next.preedit==U"म","next syllable commits previous");
    auto space=e.feed(' ');
    check(space.committed==U"म "&&space.preedit.empty(),"space commits");
    const auto long_text=convert(std::string(10000,'D'));
    check(long_text.size()==20000,"long input no truncation");
    check(utf8(U"₹😀")=="\xe2\x82\xb9\xf0\x9f\x98\x80","utf8 supplementary scalar");
    std::cout << checks << " checks, " << failed << " failures\n";
    return failed?1:0;
}

