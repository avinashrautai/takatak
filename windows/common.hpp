#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <msctf.h>
#include <wrl/client.h>
#include <atomic>

namespace taktak::win {
using Microsoft::WRL::ComPtr;
inline constexpr GUID kClsid={0x8a7d47a5,0xe313,0x45d4,{0xa3,0xc8,0x6f,0x1a,0x59,0xb6,0xc7,0x20}};
inline constexpr GUID kProfile={0xc934de9c,0x42e4,0x4489,{0xb9,0x21,0x23,0x1d,0x58,0x7b,0xae,0x0f}};
inline constexpr LANGID kLanguage=0x044e;
inline constexpr wchar_t kName[]=L"Taktak - Marathi Typewriter";
inline constexpr wchar_t kSettings[]=L"Software\\Taktak\\IME";
extern HMODULE module;
extern std::atomic<long> objects;
inline void hold_module() noexcept { ++objects; }
inline void release_module() noexcept { --objects; }
class ModuleRef {
public:
    ModuleRef() noexcept { hold_module(); }
    ~ModuleRef(){ release_module(); }
    ModuleRef(const ModuleRef&)=delete;
    ModuleRef& operator=(const ModuleRef&)=delete;
};
inline bool same(IUnknown* a,IUnknown* b) noexcept {
    if(!a||!b) return a==b;
    if(a==b) return true;
    ComPtr<IUnknown> x,y;
    return SUCCEEDED(a->QueryInterface(IID_PPV_ARGS(x.GetAddressOf()))) &&
           SUCCEEDED(b->QueryInterface(IID_PPV_ARGS(y.GetAddressOf()))) && x.Get()==y.Get();
}
HRESULT create_service(REFIID,void**) noexcept;
HRESULT register_service() noexcept;
HRESULT unregister_service() noexcept;
}
