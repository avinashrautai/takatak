#include "engine.hpp"
#include "m17n_compat_cases.hpp"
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
    for (const auto& item : kM17nCases) expect(item.first,item.second);
    for (const auto& item : std::array<std::pair<std::string_view,std::u32string_view>,36>{{
        {"d",U"क"},{"[k",U"ख"},{"x",U"ग"},{"?k",U"घ"},{"}",U"ङ"},
        {"p",U"च"},{"N",U"छ"},{"t",U"ज"},{">",U"झ"},{"|",U"ध्य"},
        {"V",U"ट"},{"B",U"ठ"},{"M",U"ड"},{"<",U"ढ"},{".k",U"ण"},
        {"r",U"त"},{"Fk",U"थ"},{"n",U"द"},{"/k",U"ध"},{"u",U"न"},
        {"i",U"प"},{"Q",U"फ"},{"c",U"ब"},{"Hk",U"भ"},{"e",U"म"},
        {";",U"य"},{"j",U"र"},{"y",U"ल"},{"o",U"व"},{"'k",U"श"},
        {"\"k",U"ष"},{"l",U"स"},{"g",U"ह"},{"G",U"ळ"},{":k",U"ऱ"},{":",U"ऱ्"}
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
        {"J",U"श्र"},{"=",U"त्र"},{"n~o",U"द्व"},{"n~;",U"द्य"},{"jw",U"रू"},{":;",U"ऱ्य"},
        {"fLFk",U"स्थि"},{"f'p",U"श्चि"},{"d+~",U"क़्"},{"D;",U"क्य"},{"fD;",U"क्यि"},
        {"fJ",U"श्रि"}
    }}) expect(item.first,item.second);
    // Reported Marathi typing and regression cases.
    expect("v|k;",U"अध्याय");
    expect("|k",U"ध्या");
    expect(">k",U"झा");
    expect(">kZ",U"र्झ");
    expect(">kkZ",U"र्झा");
    expect(">kS",U"झै");
    expect(">kkS",U"झौ");
    expect(">kks",U"झो");
    expect(">ksZ",U"र्झे");
    expect(">khZ",U"र्झी");
    expect(">kh",U"झी");
    expect(">kSZ",U"र्झै");
    expect(">kksZ",U"र्झो");
    expect(">kkSZ",U"र्झौ");
    expect("=ks",U"त्रे");
    expect("=kks",U"त्रो");
    expect("=kkS",U"त्रौ");
    expect("=kk",U"त्रा");
    expect("f>k",U"झि");
    expect("f>kZ",U"र्झि");
    expect("f=k",U"त्रि");
    expect("/kkh",U"धी");
    expect("mq",U"ऊ"); // m17n typewriter long independent U
    expect("jkmqr",U"राऊत");
    expect(",s",U"ऐ"); // m17n independent AI alias
    expect("jkmr",U"राउत");
    expect("jkmwr",U"राऊत");
    expect("jq",U"रु");
    expect("jw",U"रू");
    expect("yM~Mw",U"लड्डू");
    expect("Dq",U"कु");
    expect("Fq",U"थु");
    expect("Dw",U"कू");
    expect("Ds",U"के");
    expect("D~",U"क्");
    expect("D~r",U"क्त");
    expect("}+",U"ञ");
    expect("D}+",U"क्ञ");
    expect("ejkBh",U"मराठी");
    expect("ueLrs",U"नमस्ते");
    expect("ejkBh !@#$%^&*()",U"मराठी !@#₹:'-*()");
    expect("1234567890",U"१२३४५६७८९०");
    check(convert("1234567890",Digits::Western)==U"1234567890","western digits");
    check(convert("Abc!@#$%^&*()",Digits::Marathi,Mode::English)==U"Abc!@#$%^&*()","English symbols passthrough");
    expect("d-]\\ A",U"क.,? ।");
    expect("{kk",U"क्षा");
    expect("dZ dZ",U"र्क र्क");
    expect("lw;Z",U"सूर्य");
    expect("dk;kZy;",U"कार्यालय");
    expect("fon~;kFkhZ",U"विद्यार्थी");
    expect("VdkVd",U"टकाटक");
    expect("ok:;kpk",U"वाऱ्याचा");
    expect("vkWDVkscj",U"ऑक्टोबर");
    expect("laLd`r",U"संस्कृत");
    expect("Kkus'oj",U"ज्ञानेश्वर");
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

