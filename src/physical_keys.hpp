#pragma once
#include <cstdint>
#include <string_view>

namespace taktak::keys {
enum class Kind { Pass, Modifier, Text, Numpad, English, Backspace, Escape };
struct Key { Kind kind=Kind::Pass; char value=0; };
// Set-1 scan codes for US ANSI physical positions, independent of the host's
// keyboard character mapping. VK fallback is only for events without scan codes.
inline char from_scan(unsigned sc, bool shift) noexcept {
    struct Row { unsigned first; std::string_view lo, hi; };
    constexpr Row rows[] = {
      {0x02,"1234567890-=","!@#$%^&*()_+"},
      {0x10,"qwertyuiop[]","QWERTYUIOP{}"},
      {0x1e,"asdfghjkl;'","ASDFGHJKL:\""},
      {0x2c,"zxcvbnm,./","ZXCVBNM<>?"},
      {0x29,"`","~"},{0x2b,"\\","|"}
    };
    for (auto& row:rows) if(sc>=row.first && sc-row.first<row.lo.size())
        return (shift?row.hi:row.lo)[sc-row.first];
    return 0;
}
inline char from_vk(unsigned vk, bool shift) noexcept {
    if (vk>=0x41 && vk<=0x5a) return static_cast<char>(shift?vk:vk+32);
    if (vk>=0x30 && vk<=0x39) return shift?")!@#$%^&*("[vk-0x30]:static_cast<char>(vk);
    constexpr unsigned vks[]={0xba,0xbb,0xbc,0xbd,0xbe,0xbf,0xc0,0xdb,0xdc,0xdd,0xde};
    constexpr std::string_view lo=";=,-./`[\\]'", hi=":+<_>?~{|}\"";
    for(unsigned i=0;i<sizeof(vks)/sizeof(*vks);++i) if(vk==vks[i]) return (shift?hi:lo)[i];
    return 0;
}
inline Key classify(unsigned vk, std::uint32_t lparam, bool shift,
                    bool shortcut, bool caps) noexcept {
    if(vk==0x10||vk==0x11||vk==0x12||vk==0x5b||vk==0x5c||
       (vk>=0xa0 && vk<=0xa5)) return {Kind::Modifier,0};
    if(shortcut) return {};
    if(vk==0x08) return caps?Key{}:Key{Kind::Backspace,0};
    if(vk==0x1b) return caps?Key{}:Key{Kind::Escape,0};
    const Kind pad=caps?Kind::English:Kind::Numpad;
    if(vk>=0x60 && vk<=0x69) return {pad,static_cast<char>('0'+vk-0x60)};
    switch(vk){case 0x6a:return {pad,'*'};case 0x6b:return {pad,'+'};
    case 0x6d:return {pad,'-'};case 0x6e:return {pad,'.'};
    case 0x6f:return {pad,'/'};default:break;}
    // Only printable ASCII physical keys are intercepted. Space, Enter, Tab,
    // Delete, cursor/navigation, IME packets and touch input pass to the host.
    const char fallback=from_vk(vk,shift);
    if(!fallback || (lparam & 0x01000000u)) return {};
    const unsigned scan=(lparam>>16)&0xffu;
    char value=scan?from_scan(scan,shift):fallback;
    if(!value)return {};
    if(caps){
        // Standard Caps Lock letter behavior; shifted symbol row unchanged.
        if(value>='a'&&value<='z')value=static_cast<char>(value-'a'+'A');
        else if(value>='A'&&value<='Z')value=static_cast<char>(value-'A'+'a');
        return {Kind::English,value};
    }
    return {Kind::Text,value};
}
}
