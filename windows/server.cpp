#include "common.hpp"
#include <new>
namespace taktak::win {
HMODULE module=nullptr;
std::atomic<long> objects{0};
namespace {
class Factory final:public IClassFactory {
    ModuleRef module_;
    std::atomic<ULONG> refs_{1};
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** p) override {
        if(!p)return E_POINTER;*p=nullptr;
        if(id==IID_IUnknown||id==IID_IClassFactory){*p=static_cast<IClassFactory*>(this);AddRef();return S_OK;}
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override{return ++refs_;}
    ULONG STDMETHODCALLTYPE Release() override{auto n=--refs_;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* outer,REFIID id,void** p) override {
        if(!p)return E_POINTER;*p=nullptr;if(outer)return CLASS_E_NOAGGREGATION;return create_service(id,p);
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL lock) override {if(lock)hold_module();else release_module();return S_OK;}
};
}
}
using namespace taktak::win;
extern "C" BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)module=h;
    return TRUE;
}
extern "C" HRESULT WINAPI DllGetClassObject(REFCLSID cls,REFIID id,void** p) {
    if(!p)return E_POINTER;*p=nullptr;
    if(cls!=kClsid)return CLASS_E_CLASSNOTAVAILABLE;
    auto f=new(std::nothrow) Factory;if(!f)return E_OUTOFMEMORY;
    HRESULT hr=f->QueryInterface(id,p);f->Release();return hr;
}
extern "C" HRESULT WINAPI DllCanUnloadNow(){return objects.load()==0?S_OK:S_FALSE;}
extern "C" HRESULT WINAPI DllRegisterServer(){return register_service();}
extern "C" HRESULT WINAPI DllUnregisterServer(){return unregister_service();}
