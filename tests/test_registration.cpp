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
