#include "physical_keys.hpp"
#include "engine.hpp"
#include <iostream>
#include <cstdlib>
using namespace taktak::keys;
int n=0;
void check(bool ok,const char* message){++n;if(!ok){std::cerr<<message<<" (#"<<n<<")\n";std::exit(1);}}
int main(){
    struct Row {unsigned start;const char* lo;const char* hi;};
    const Row rows[]={{2,"1234567890-=","!@#$%^&*()_+"},{0x10,"qwertyuiop[]","QWERTYUIOP{}"},{0x1e,"asdfghjkl;'","ASDFGHJKL:\""}, {0x2c,"zxcvbnm,./","ZXCVBNM<>?"},{0x29,"`","~"},{0x2b,"\\","|"}};
    for(auto row:rows)for(unsigned i=0;row.lo[i];++i){check(from_scan(row.start+i,false)==row.lo[i],"normal scan");check(from_scan(row.start+i,true)==row.hi[i],"shift scan");}
    for(unsigned vk=0x41;vk<=0x5a;++vk){
        check(classify(vk,0,false,false,false).value==static_cast<char>(vk+32),"VK letter fallback");
        check(classify(vk,0,true,false,false).value==static_cast<char>(vk),"VK shifted fallback");
        check(classify(vk,0,false,true,true).kind==Kind::Pass,"shortcut with Caps Lock passes");
        for(bool shift:{false,true}){
            const auto key=classify(vk,0,shift,false,true);
            check(key.kind==Kind::Text&&key.value==static_cast<char>(vk),"Caps Lock selects shifted text");
        }
    }
    for(unsigned vk=0x30;vk<=0x39;++vk){check(from_vk(vk,false)==static_cast<char>(vk),"VK digit");check(from_vk(vk,true)==")!@#$%^&*("[vk-0x30],"VK shifted digit");}
    for(unsigned vk=0x60;vk<=0x69;++vk){auto k=classify(vk,0,false,false,false);check(k.kind==Kind::Numpad&&k.value==static_cast<char>('0'+vk-0x60),"numpad");}
    for(auto vk:{0x10,0x11,0x12,0x14,0x5b,0x5c,0xa0,0xa1,0xa2,0xa3,0xa4,0xa5})check(classify(vk,0,false,false,false).kind==Kind::Modifier,"modifier");
    for(auto vk:{0x09,0x0d,0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x2d,0x2e,0x70,0xe7})check(classify(vk,0,false,false,false).kind==Kind::Pass,"boundary/navigation");
    auto caps_symbol=classify(0x34,0x00050000,false,false,true);
    check(caps_symbol.kind==Kind::Text&&caps_symbol.value=='$',"Caps Lock shifts physical number row");
    auto caps_numpad=classify(0x65,0,false,false,true);
    check(caps_numpad.kind==Kind::Numpad&&caps_numpad.value=='5',"Caps Lock preserves numpad");
    for(bool caps:{false,true}){
        check(classify(0x08,0,false,false,caps).kind==Kind::Backspace,"Backspace");
        check(classify(0x1b,0,false,false,caps).kind==Kind::Escape,"Escape");
    }
    check(classify(0x51,0x001e0000,false,false,false).value=='a',"physical position not VK letter");
    check(classify(0x41,0x011e0000,false,false,false).kind==Kind::Pass,"extended scan pass");
    check(classify(0x41,0x007f0000,false,false,false).kind==Kind::Pass,"unknown scan pass");
    for(auto vk:{0x6a,0x6b,0x6d,0x6e,0x6f})check(classify(vk,0,false,false,false).kind==Kind::Numpad,"numpad operator");
    taktak::Engine engine;std::u32string committed,preedit;
    for(char k:std::string("fdZ lw;Z ejkBh 1234")){
        auto u=engine.feed(k);committed+=u.committed;preedit=u.preedit;
        check(preedit==engine.preedit(),"engine preedit contract");
    }
    check(committed+preedit==U"र्कि सूर्य मराठी १२३४","composition result");
    auto u=engine.commit();committed+=u.committed;preedit=u.preedit;
    check(committed==U"र्कि सूर्य मराठी १२३४"&&preedit.empty(),"commit once");
    engine.feed('f');engine.feed('D');engine.feed('r');auto b=engine.backspace();check(b.preedit==U"क्ि","backspace preedit");
    check(engine.cancel().preedit.empty()&&engine.preedit().empty(),"cancel");
    std::cout<<n<<" physical-key and composition contract checks passed\n";
}
