#include "common.hpp"
#include <string>
#include <vector>
#include <cwchar>
namespace taktak::win {
namespace {
// This service has no candidate windows or custom UI and edits only through
// TSF. Advertise the corresponding modern-host capabilities, without secure
// mode, COM-less activation or a display-attribute provider.
constexpr GUID supported_categories[]={GUID_TFCAT_TIP_KEYBOARD,GUID_TFCAT_TIPCAP_UIELEMENTENABLED,GUID_TFCAT_TIPCAP_IMMERSIVESUPPORT};
class ComInit {
    HRESULT hr_=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
public:
    ~ComInit(){if(SUCCEEDED(hr_))CoUninitialize();}
    bool ok()const{return SUCCEEDED(hr_)||hr_==RPC_E_CHANGED_MODE;}
    HRESULT result()const{return hr_;}
};
class RegistryKey {
public:
    HKEY h=nullptr;
    ~RegistryKey(){if(h)RegCloseKey(h);}
};
std::wstring cls_path(){wchar_t id[40]{};if(!StringFromGUID2(kClsid,id,40))return {};return std::wstring(L"SOFTWARE\\Classes\\CLSID\\")+id;}
std::wstring module_path(){std::vector<wchar_t> buf(32768);DWORD n=GetModuleFileNameW(module,buf.data(),static_cast<DWORD>(buf.size()));if(n==0||n>=buf.size())return {};return {buf.data(),n};}
HRESULT reg_string(HKEY h,const wchar_t* name,const std::wstring& value){return HRESULT_FROM_WIN32(RegSetValueExW(h,name,0,REG_SZ,reinterpret_cast<const BYTE*>(value.c_str()),static_cast<DWORD>((value.size()+1)*sizeof(wchar_t))));}
HRESULT add_com(const std::wstring& file){
    RegistryKey root,inproc;DWORD disposition=0;const auto path=cls_path();if(path.empty())return E_FAIL;
    LONG rc=RegCreateKeyExW(HKEY_LOCAL_MACHINE,path.c_str(),0,nullptr,REG_OPTION_NON_VOLATILE,KEY_WRITE,nullptr,&root.h,&disposition);if(rc!=ERROR_SUCCESS)return HRESULT_FROM_WIN32(rc);
    HRESULT hr=reg_string(root.h,nullptr,kName);if(FAILED(hr))return hr;
    rc=RegCreateKeyExW(root.h,L"InprocServer32",0,nullptr,REG_OPTION_NON_VOLATILE,KEY_WRITE,nullptr,&inproc.h,&disposition);if(rc!=ERROR_SUCCESS)return HRESULT_FROM_WIN32(rc);
    hr=reg_string(inproc.h,nullptr,file);return FAILED(hr)?hr:reg_string(inproc.h,L"ThreadingModel",L"Apartment");
}
HRESULT remove_com(){const auto p=cls_path();if(p.empty())return E_FAIL;LONG rc=RegDeleteTreeW(HKEY_LOCAL_MACHINE,p.c_str());return rc==ERROR_FILE_NOT_FOUND||rc==ERROR_PATH_NOT_FOUND?S_OK:HRESULT_FROM_WIN32(rc);}
HRESULT profiles(ComPtr<ITfInputProcessorProfileMgr>& p){return CoCreateInstance(CLSID_TF_InputProcessorProfiles,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(p.GetAddressOf()));}
HRESULT categories(ComPtr<ITfCategoryMgr>& c){return CoCreateInstance(CLSID_TF_CategoryMgr,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(c.GetAddressOf()));}
HRESULT remove_tsf(){
    ComPtr<ITfCategoryMgr> c;HRESULT first=categories(c);
    if(SUCCEEDED(first))for(const auto& category:supported_categories){HRESULT hr=c->UnregisterCategory(kClsid,category,kClsid);if(FAILED(hr)&&SUCCEEDED(first))first=hr;}
    ComPtr<ITfInputProcessorProfileMgr> p;HRESULT hr=profiles(p);if(SUCCEEDED(hr))hr=p->UnregisterProfile(kClsid,kLanguage,kProfile,0);
    return FAILED(hr)?hr:first;
}
}
HRESULT register_service() noexcept {
    try{
        ComInit init;if(!init.ok())return init.result();const auto file=module_path();if(file.empty())return E_FAIL;
        HRESULT hr=add_com(file);if(FAILED(hr)){remove_com();return hr;}
        ComPtr<ITfInputProcessorProfileMgr> p;hr=profiles(p);
        if(SUCCEEDED(hr))hr=p->RegisterProfile(kClsid,kLanguage,kProfile,kName,static_cast<ULONG>(wcslen(kName)),file.c_str(),static_cast<ULONG>(file.size()),0,nullptr,0,TRUE,0);
        if(SUCCEEDED(hr)){ComPtr<ITfCategoryMgr> c;hr=categories(c);if(SUCCEEDED(hr))for(const auto& category:supported_categories){hr=c->RegisterCategory(kClsid,category,kClsid);if(FAILED(hr))break;}}
        if(FAILED(hr)){remove_tsf();remove_com();}return hr;
    }catch(...){return E_FAIL;}
}
HRESULT unregister_service() noexcept {
    try{
        ComInit init;HRESULT a=init.ok()?remove_tsf():init.result();
        HRESULT b=remove_com();return FAILED(b)?b:a;
    }catch(...){return E_FAIL;}
}
}
