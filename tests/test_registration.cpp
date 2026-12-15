#include "common.hpp"
#include <cwchar>
#include <iostream>
using namespace taktak::win;
int wmain(int argc,wchar_t** argv){
    if(argc!=2)return 2;
    const bool installed=wcscmp(argv[1],L"installed")==0;
    if(!installed&&wcscmp(argv[1],L"absent")!=0)return 2;
    HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);if(FAILED(hr))return 3;
    int result=0;
    {
        ComPtr<ITfThreadMgr> thread;TfClientId client=TF_CLIENTID_NULL;
        hr=CoCreateInstance(CLSID_TF_ThreadMgr,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(thread.GetAddressOf()));
        if(FAILED(hr)||FAILED(thread->Activate(&client))){CoUninitialize();return 8;}
        ComPtr<ITfInputProcessorProfileMgr> profiles;
        hr=CoCreateInstance(CLSID_TF_InputProcessorProfiles,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(profiles.GetAddressOf()));
        if(FAILED(hr))result=4;
        else{
            TF_INPUTPROCESSORPROFILE profile{};
            hr=profiles->GetProfile(TF_PROFILETYPE_INPUTPROCESSOR,kLanguage,kClsid,kProfile,nullptr,&profile);
            wchar_t clsid[40]{},guid[40]{};
            StringFromGUID2(profile.clsid,clsid,40);StringFromGUID2(profile.guidProfile,guid,40);
            std::wcout<<L"GetProfile HRESULT 0x"<<std::hex<<static_cast<unsigned long>(hr)
                      <<L" type="<<profile.dwProfileType<<L" lang="<<profile.langid
                      <<L" clsid="<<clsid<<L" profile="<<guid<<std::dec<<L'\n';
            if(FAILED(hr)){
                const HKL layout=GetKeyboardLayout(0);TF_INPUTPROCESSORPROFILE control{};
                const auto control_hr=profiles->GetProfile(TF_PROFILETYPE_KEYBOARDLAYOUT,static_cast<LANGID>(reinterpret_cast<ULONG_PTR>(layout)),CLSID_NULL,GUID_NULL,layout,&control);
                ComPtr<ITfInputProcessorProfiles> legacy;BSTR description=nullptr;
                HRESULT legacy_hr=profiles.As(&legacy);
                if(SUCCEEDED(legacy_hr))legacy_hr=legacy->GetLanguageProfileDescription(kClsid,kLanguage,kProfile,&description);
                std::wcout<<L"Control keyboard GetProfile HRESULT 0x"<<std::hex<<static_cast<unsigned long>(control_hr)
                          <<L"; legacy profile description HRESULT 0x"<<static_cast<unsigned long>(legacy_hr)<<std::dec<<L'\n';
                SysFreeString(description);
                ComPtr<ITfCategoryMgr> categories;ComPtr<IEnumGUID> items;
                HRESULT category_hr=CoCreateInstance(CLSID_TF_CategoryMgr,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(categories.GetAddressOf()));
                if(SUCCEEDED(category_hr))category_hr=categories->EnumCategoriesInItem(kClsid,items.GetAddressOf());
                bool keyboard=false;GUID category{};ULONG fetched=0;
                if(SUCCEEDED(category_hr))while(items->Next(1,&category,&fetched)==S_OK&&fetched)if(category==GUID_TFCAT_TIP_KEYBOARD)keyboard=true;
                std::wcout<<L"Keyboard category: "<<(keyboard?L"present":L"missing")<<L" HRESULT 0x"<<std::hex<<static_cast<unsigned long>(category_hr)<<std::dec<<L'\n';
                ComPtr<IEnumTfInputProcessorProfiles> modern_enum;
                const HRESULT enum_hr=profiles->EnumProfiles(kLanguage,modern_enum.GetAddressOf());
                std::wcout<<L"EnumProfiles HRESULT 0x"<<std::hex<<static_cast<unsigned long>(enum_hr)<<std::dec<<L'\n';
                TF_INPUTPROCESSORPROFILE item{};ULONG got=0;
                if(SUCCEEDED(enum_hr))while(modern_enum->Next(1,&item,&got)==S_OK&&got){
                    wchar_t id[40]{},kind[40]{};StringFromGUID2(item.clsid,id,40);StringFromGUID2(item.catid,kind,40);
                    std::wcout<<L"Modern profile type="<<item.dwProfileType<<L" clsid="<<id<<L" category="<<kind<<L'\n';
                }
                ComPtr<IEnumGUID> tip_categories;
                const HRESULT tip_hr=categories->EnumItemsInCategory(GUID_TFCAT_CATEGORY_OF_TIP,tip_categories.GetAddressOf());
                bool predefined_keyboard=false;
                if(SUCCEEDED(tip_hr))while(tip_categories->Next(1,&category,&got)==S_OK&&got)if(category==GUID_TFCAT_TIP_KEYBOARD)predefined_keyboard=true;
                std::wcout<<L"System keyboard category definition: "<<(predefined_keyboard?L"present":L"missing")<<L'\n';
                ComPtr<ITfTextInputProcessorEx> probe;
                HRESULT local_hr=CoCreateInstance(kClsid,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(probe.GetAddressOf()));
                wchar_t native_path[32768]{};
                if(SUCCEEDED(local_hr)){
                    const DWORD size=GetModuleFileNameW(GetModuleHandleW(L"TaktakTIP.dll"),native_path,32768);
                    local_hr=profiles->RegisterProfile(kClsid,kLanguage,kProfile,kName,static_cast<ULONG>(wcslen(kName)),native_path,size,0,nullptr,0,TRUE,TF_RP_LOCALPROCESS);
                    if(SUCCEEDED(local_hr))local_hr=profiles->GetProfile(TF_PROFILETYPE_INPUTPROCESSOR,kLanguage,kClsid,kProfile,nullptr,&item);
                }
                std::wcout<<L"Diagnostic local-process GetProfile HRESULT 0x"<<std::hex<<static_cast<unsigned long>(local_hr)<<std::dec<<L'\n';
            }
            if(installed){
                if(FAILED(hr)||profile.clsid!=kClsid||profile.guidProfile!=kProfile||profile.langid!=kLanguage)result=5;
            }else if(SUCCEEDED(hr))result=6;
        }
        ComPtr<ITfTextInputProcessorEx> service;
        hr=CoCreateInstance(kClsid,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(service.GetAddressOf()));
        if(installed?FAILED(hr):hr!=REGDB_E_CLASSNOTREG)result=7;
        service.Reset();thread->Deactivate();
    }
    CoUninitialize();
    if(result)std::cerr<<"Installed registration check failed: "<<result<<" HRESULT 0x"<<std::hex<<static_cast<unsigned long>(hr)<<'\n';
    else std::cout<<(installed?"Installed profile and COM activation verified":"Profile and COM registration removed")<<'\n';
    return result;
}
