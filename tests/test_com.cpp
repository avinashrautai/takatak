#include "common.hpp"
#include <iostream>
using namespace taktak::win;
int wmain(int argc,wchar_t** argv){if(argc!=2)return 1;
    HMODULE dll=LoadLibraryW(argv[1]);if(!dll){std::cerr<<"LoadLibrary failed: "<<GetLastError()<<'\n';return 2;}
    using GetClass=HRESULT(WINAPI*)(REFCLSID,REFIID,void**);using CanUnload=HRESULT(WINAPI*)();
    auto get=reinterpret_cast<GetClass>(GetProcAddress(dll,"DllGetClassObject"));auto can=reinterpret_cast<CanUnload>(GetProcAddress(dll,"DllCanUnloadNow"));
    if(!get||!can||!GetProcAddress(dll,"DllRegisterServer")||!GetProcAddress(dll,"DllUnregisterServer")||can()!=S_OK)return 3;
    ComPtr<IClassFactory> factory;HRESULT hr=get(kClsid,IID_PPV_ARGS(factory.GetAddressOf()));if(FAILED(hr)||!factory||can()!=S_FALSE)return 4;
    ComPtr<ITfTextInputProcessorEx> tip;hr=factory->CreateInstance(nullptr,IID_PPV_ARGS(tip.GetAddressOf()));if(FAILED(hr)||!tip)return 5;
    ComPtr<ITfKeyEventSink> key;ComPtr<ITfCompositionSink> comp;ComPtr<ITfThreadMgrEventSink> thread;ComPtr<ITfTextEditSink> edit;
    if(FAILED(tip.As(&key))||FAILED(tip.As(&comp))||FAILED(tip.As(&thread))||FAILED(tip.As(&edit))||!same(tip.Get(),key.Get()))return 6;
    BOOL eaten=TRUE;if(FAILED(key->OnTestKeyDown(nullptr,'A',0,&eaten))||eaten)return 7;
    if(FAILED(tip->Deactivate()))return 8;
    key.Reset();comp.Reset();thread.Reset();edit.Reset();tip.Reset();factory.Reset();if(can()!=S_OK)return 9;
    FreeLibrary(dll);std::cout<<"COM export, factory, interface identity and unload smoke checks passed\n";return 0;
}
