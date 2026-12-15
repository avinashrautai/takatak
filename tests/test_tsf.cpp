#include "common.hpp"
#include <textstor.h>
#include <olectl.h>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cwchar>
#include <iostream>
#include <string>

// A small in-memory application text store. The context, ranges, compositions
// and edit sessions are the real Windows TSF implementations, not mocks.
using namespace taktak::win;
namespace {
int checks=0;
void check(bool ok,const char* message){
    ++checks;if(!ok){std::cerr<<"FAIL: "<<message<<" (check "<<checks<<")\n";std::exit(1);}
}
void good(HRESULT hr,const char* message){
    if(FAILED(hr))std::cerr<<"HRESULT 0x"<<std::hex<<static_cast<unsigned long>(hr)<<std::dec<<'\n';
    check(SUCCEEDED(hr),message);
}
class Store final:public ITextStoreACP {
    ULONG refs_=1;
    ComPtr<ITextStoreACPSink> sink_;
    DWORD lock_=0,pending_=0;
    LONG start_=0,end_=0;
    bool read_only_=false;
    std::wstring text_;
    HWND window_=nullptr;
    bool valid(LONG a,LONG b)const{return a>=0&&a<=b&&static_cast<size_t>(b)<=text_.size();}
public:
    explicit Store(HWND window):window_(window){}
    const std::wstring& text()const{return text_;}
    void caret(LONG at){
        check(valid(at,at),"host caret in document");start_=end_=at;
        if(sink_)good(sink_->OnSelectionChange(),"notify host caret change");
    }
    void replace(LONG a,LONG b,const std::wstring& value){
        check(valid(a,b),"host edit in document");
        text_.replace(static_cast<size_t>(a),static_cast<size_t>(b-a),value);
        start_=end_=a+static_cast<LONG>(value.size());
        TS_TEXTCHANGE change{a,b,end_};
        if(sink_){good(sink_->OnTextChange(0,&change),"notify host text change");good(sink_->OnSelectionChange(),"notify host edit caret");}
    }
    void readonly(bool value){read_only_=value;if(sink_)good(sink_->OnStatusChange(TS_SD_READONLY),"notify readonly status");}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out)override{
        if(!out)return E_POINTER;*out=nullptr;
        if(id==IID_IUnknown||id==IID_ITextStoreACP){*out=static_cast<ITextStoreACP*>(this);AddRef();return S_OK;}return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef()override{return ++refs_;}
    ULONG STDMETHODCALLTYPE Release()override{auto n=--refs_;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE AdviseSink(REFIID id,IUnknown* object,DWORD)override{
        if(id!=IID_ITextStoreACPSink)return E_INVALIDARG;
        if(sink_&&!same(sink_.Get(),object))return CONNECT_E_ADVISELIMIT;
        return object->QueryInterface(IID_PPV_ARGS(sink_.ReleaseAndGetAddressOf()));
    }
    HRESULT STDMETHODCALLTYPE UnadviseSink(IUnknown* object)override{
        if(!same(sink_.Get(),object))return CONNECT_E_NOCONNECTION;sink_.Reset();return S_OK;
    }
    HRESULT STDMETHODCALLTYPE RequestLock(DWORD flags,HRESULT* result)override{
        if(!result)return E_POINTER;if(!sink_)return E_UNEXPECTED;
        if(lock_){if(flags&TS_LF_SYNC)*result=TS_E_SYNCHRONOUS;else{pending_=flags;*result=TS_S_ASYNC;}return S_OK;}
        lock_=flags;*result=sink_->OnLockGranted(flags);lock_=0;
        while(pending_){auto next=pending_;pending_=0;lock_=next;sink_->OnLockGranted(next);lock_=0;}return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetStatus(TS_STATUS* status)override{
        if(!status)return E_POINTER;status->dwDynamicFlags=read_only_?TS_SD_READONLY:0;status->dwStaticFlags=TS_SS_NOHIDDENTEXT;return S_OK;
    }
    HRESULT STDMETHODCALLTYPE QueryInsert(LONG a,LONG b,ULONG,LONG* first,LONG* last)override{
        if(!first||!last)return E_POINTER;if(!valid(a,b))return TS_E_INVALIDPOS;*first=a;*last=b;return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetSelection(ULONG index,ULONG count,TS_SELECTION_ACP* selection,ULONG* fetched)override{
        if(!selection||!fetched)return E_POINTER;*fetched=0;if(!lock_)return TS_E_NOLOCK;
        if(index!=0&&index!=TS_DEFAULT_SELECTION)return E_INVALIDARG;
        if(count){selection[0]={start_,end_,{TS_AE_END,FALSE}};*fetched=1;}return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetSelection(ULONG count,const TS_SELECTION_ACP* selection)override{
        if((lock_&TS_LF_READWRITE)!=TS_LF_READWRITE)return TS_E_NOLOCK;
        if(count!=1||!selection)return E_INVALIDARG;if(!valid(selection->acpStart,selection->acpEnd))return TS_E_INVALIDPOS;
        start_=selection->acpStart;end_=selection->acpEnd;return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetText(LONG a,LONG b,WCHAR* buffer,ULONG capacity,ULONG* copied,
                                     TS_RUNINFO* runs,ULONG run_capacity,ULONG* run_count,LONG* next)override{
        if(!copied||!run_count||!next)return E_POINTER;*copied=*run_count=0;if(!lock_)return TS_E_NOLOCK;
        if(b==-1)b=static_cast<LONG>(text_.size());if(!valid(a,b))return TS_E_INVALIDPOS;
        ULONG size=static_cast<ULONG>(b-a);if(capacity)size=std::min(size,capacity);
        if(capacity){if(!buffer)return E_POINTER;std::copy_n(text_.data()+a,size,buffer);*copied=size;}
        if(run_capacity&&size){if(!runs)return E_POINTER;runs[0]={size,TS_RT_PLAIN};*run_count=1;}
        *next=a+static_cast<LONG>(size);return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetText(DWORD,LONG a,LONG b,const WCHAR* value,ULONG count,TS_TEXTCHANGE* change)override{
        if((lock_&TS_LF_READWRITE)!=TS_LF_READWRITE)return TS_E_NOLOCK;if(read_only_)return TS_E_READONLY;
        if(!change||(!value&&count))return E_POINTER;if(!valid(a,b))return TS_E_INVALIDPOS;
        text_.replace(static_cast<size_t>(a),static_cast<size_t>(b-a),value?value:L"",count);
        *change={a,b,a+static_cast<LONG>(count)};start_=end_=change->acpNewEnd;return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetFormattedText(LONG,LONG,IDataObject**)override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE GetEmbedded(LONG,REFGUID,REFIID,IUnknown**)override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE QueryInsertEmbedded(const GUID*,const FORMATETC*,BOOL* insertable)override{
        if(!insertable)return E_POINTER;*insertable=FALSE;return S_OK;
    }
    HRESULT STDMETHODCALLTYPE InsertEmbedded(DWORD,LONG,LONG,IDataObject*,TS_TEXTCHANGE*)override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE InsertTextAtSelection(DWORD flags,const WCHAR* value,ULONG count,LONG* first,LONG* last,TS_TEXTCHANGE* change)override{
        if(!lock_)return TS_E_NOLOCK;
        if(flags&TS_IAS_QUERYONLY){if(first)*first=start_;if(last)*last=end_;return S_OK;}
        const auto a=start_,b=end_;auto hr=SetText(0,a,b,value,count,change);
        if(SUCCEEDED(hr)){if(first)*first=a;if(last)*last=a+static_cast<LONG>(count);}return hr;
    }
    HRESULT STDMETHODCALLTYPE InsertEmbeddedAtSelection(DWORD,IDataObject*,LONG*,LONG*,TS_TEXTCHANGE*)override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE RequestSupportedAttrs(DWORD,ULONG,const TS_ATTRID*)override{return S_OK;}
    HRESULT STDMETHODCALLTYPE RequestAttrsAtPosition(LONG,ULONG,const TS_ATTRID*,DWORD)override{return S_OK;}
    HRESULT STDMETHODCALLTYPE RequestAttrsTransitioningAtPosition(LONG,ULONG,const TS_ATTRID*,DWORD)override{return S_OK;}
    HRESULT STDMETHODCALLTYPE FindNextAttrTransition(LONG,LONG halt,ULONG,const TS_ATTRID*,DWORD,LONG* next,BOOL* found,LONG* offset)override{
        if(!next||!found||!offset)return E_POINTER;*next=halt;*found=FALSE;*offset=0;return S_OK;
    }
    HRESULT STDMETHODCALLTYPE RetrieveRequestedAttrs(ULONG,TS_ATTRVAL*,ULONG* fetched)override{
        if(!fetched)return E_POINTER;*fetched=0;return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetEndACP(LONG* end)override{if(!end)return E_POINTER;if(!lock_)return TS_E_NOLOCK;*end=static_cast<LONG>(text_.size());return S_OK;}
    HRESULT STDMETHODCALLTYPE GetActiveView(TsViewCookie* view)override{if(!view)return E_POINTER;*view=1;return S_OK;}
    HRESULT STDMETHODCALLTYPE GetACPFromPoint(TsViewCookie,const POINT*,DWORD,LONG*)override{return TS_E_NOLAYOUT;}
    HRESULT STDMETHODCALLTYPE GetTextExt(TsViewCookie,LONG,LONG,RECT* rect,BOOL* clipped)override{
        if(!rect||!clipped)return E_POINTER;*rect={0,0,100,20};*clipped=FALSE;return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetScreenExt(TsViewCookie,RECT* rect)override{if(!rect)return E_POINTER;*rect={0,0,100,20};return S_OK;}
    HRESULT STDMETHODCALLTYPE GetWnd(TsViewCookie,HWND* window)override{if(!window)return E_POINTER;*window=window_;return S_OK;}
};
void pump(){MSG message{};while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)){TranslateMessage(&message);DispatchMessageW(&message);}}
class Harness {
    std::array<BYTE,256> original_{};
    TfClientId client_=TF_CLIENTID_NULL;
    ComPtr<ITfThreadMgr> thread_;
    ComPtr<ITfDocumentMgr> document_;
    ComPtr<ITfContext> context_;
    ComPtr<ITfInputProcessorProfiles> profiles_;
    ComPtr<ITfInputProcessorProfileMgr> profile_manager_;
    LANGID previous_language_=0;
    ComPtr<ITfKeystrokeMgr> keys_;
    HWND window_=nullptr;
public:
    ComPtr<Store> store;
    bool diagnostic_local_profile=false;
    Harness(){
        check(GetKeyboardState(original_.data())!=0,"save keyboard state");
        std::array<BYTE,256> empty{};check(SetKeyboardState(empty.data())!=0,"clear thread keyboard state");
        good(CoCreateInstance(CLSID_TF_InputProcessorProfiles,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(profiles_.GetAddressOf())),"create profile manager");
        good(profiles_->GetCurrentLanguage(&previous_language_),"remember input language");
        good(profiles_.As(&profile_manager_),"get modern profile manager");
        good(CoCreateInstance(CLSID_TF_ThreadMgr,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(thread_.GetAddressOf())),"create real TSF thread manager");
        good(thread_->Activate(&client_),"activate TSF thread");
        WNDCLASSW cls{};cls.hInstance=GetModuleHandleW(nullptr);cls.lpfnWndProc=DefWindowProcW;cls.lpszClassName=L"MarathiIMEIntegrationHost";
        check(RegisterClassW(&cls)!=0,"register test host window");
        window_=CreateWindowExW(0,cls.lpszClassName,L"Marathi IME integration test",WS_OVERLAPPEDWINDOW|WS_VISIBLE,40,40,500,220,nullptr,nullptr,cls.hInstance,nullptr);
        check(window_!=nullptr,"create real test host window");
        good(thread_->CreateDocumentMgr(document_.GetAddressOf()),"create real TSF document");
        store.Attach(new Store(window_));TfEditCookie cookie=0;
        good(document_->CreateContext(client_,0,store.Get(),context_.GetAddressOf(),&cookie),"create real TSF context");
        good(document_->Push(context_.Get()),"push TSF context");good(thread_->SetFocus(document_.Get()),"focus TSF document");
        ComPtr<ITfDocumentMgr> previous;
        good(thread_->AssociateFocus(window_,document_.Get(),previous.GetAddressOf()),"associate host window and TSF document");
        SetForegroundWindow(window_);SetFocus(window_);pump();
        good(profiles_->ChangeCurrentLanguage(kLanguage),"select Marathi input language");
        HRESULT activation=profile_manager_->ActivateProfile(TF_PROFILETYPE_INPUTPROCESSOR,kLanguage,kClsid,kProfile,nullptr,TF_IPPMF_FORPROCESS|TF_IPPMF_ENABLEPROFILE);
        if(FAILED(activation)){
            diagnostic_local_profile=true;
            std::cerr<<"Installed activation failed; probing process-local registration without accepting it as an installation pass.\n";
            ComPtr<ITfTextInputProcessorEx> probe;
            good(CoCreateInstance(kClsid,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(probe.GetAddressOf())),"load installed native COM server for local probe");
            wchar_t path[32768]{};DWORD size=GetModuleFileNameW(GetModuleHandleW(L"TaktakTIP.dll"),path,32768);
            good(profile_manager_->RegisterProfile(kClsid,kLanguage,kProfile,kName,static_cast<ULONG>(wcslen(kName)),path,size,0,nullptr,0,TRUE,TF_RP_LOCALPROCESS),"diagnostic local-process profile registration");
            activation=profile_manager_->ActivateProfile(TF_PROFILETYPE_INPUTPROCESSOR,kLanguage,kClsid,kProfile,nullptr,TF_IPPMF_FORPROCESS|TF_IPPMF_ENABLEPROFILE);
        }
        good(activation,"activate native TIP through Windows");
        good(thread_.As(&keys_),"get real TSF keystroke manager");
        good(thread_->SetFocus(document_.Get()),"restore document focus after language change");
        TF_INPUTPROCESSORPROFILE active{};bool selected=false;HRESULT active_hr=E_FAIL;
        for(int attempt=0;attempt<250;++attempt){
            pump();active_hr=profile_manager_->GetActiveProfile(GUID_TFCAT_TIP_KEYBOARD,&active);
            if(SUCCEEDED(active_hr)&&active.clsid==kClsid&&active.guidProfile==kProfile){selected=true;break;}
            MsgWaitForMultipleObjectsEx(0,nullptr,20,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        }
        good(active_hr,"query active native profile");
        check(selected,"Windows selected our native service");
    }
    ~Harness(){
        ComPtr<ITfDocumentMgr> previous;thread_->AssociateFocus(window_,nullptr,previous.GetAddressOf());
        thread_->SetFocus(nullptr);document_->Pop(TF_POPF_ALL);context_.Reset();document_.Reset();store.Reset();
        profile_manager_->DeactivateProfile(TF_PROFILETYPE_INPUTPROCESSOR,kLanguage,kClsid,kProfile,nullptr,TF_IPPMF_FORPROCESS);
        profiles_->ChangeCurrentLanguage(previous_language_);keys_.Reset();
        thread_->Deactivate();thread_.Reset();DestroyWindow(window_);pump();SetKeyboardState(original_.data());
    }
    bool key(unsigned vk,bool shift=false,bool ctrl=false,bool caps=false){
        std::array<BYTE,256> state{};state[VK_SHIFT]=shift?0x80:0;state[VK_CONTROL]=ctrl?0x80:0;state[VK_CAPITAL]=caps?1:0;
        check(SetKeyboardState(state.data())!=0,"set thread key modifiers");
        BOOL tested=FALSE,eaten=FALSE;good(keys_->TestKeyDown(vk,0,&tested),"test native key");
        if(tested)good(keys_->KeyDown(vk,0,&eaten),"native key edit session");
        BOOL up=FALSE;good(keys_->TestKeyUp(vk,0,&up),"test native key release");if(up)good(keys_->KeyUp(vk,0,&up),"native key release");pump();return eaten!=FALSE;
    }
    void type(const std::string& input){for(char c:input){
        if(c==' '){check(!key(VK_SPACE),"space delegated to host");auto end=static_cast<LONG>(store->text().size());store->replace(end,end,L" ");continue;}
        bool shift=c>='A'&&c<='Z';unsigned vk=shift?c:static_cast<unsigned char>(c>='a'&&c<='z'?c-'a'+'A':c);
        if(c==';')vk=VK_OEM_1;
        const bool eaten=key(vk,shift);
        if(!eaten){
            CLSID foreground{};const HRESULT foreground_hr=keys_->GetForeground(&foreground);wchar_t id[40]{};StringFromGUID2(foreground,id,40);
            TF_STATUS status{};context_->GetStatus(&status);ComPtr<ITfThreadMgrEx> extended;DWORD flags=0;
            if(SUCCEEDED(thread_.As(&extended)))extended->GetActiveFlags(&flags);
            std::wcerr<<L"Key not dispatched: foreground="<<id<<L" hr=0x"<<std::hex<<static_cast<unsigned long>(foreground_hr)
                      <<L" thread flags="<<flags<<L" context dynamic="<<status.dwDynamicFlags<<std::dec<<L'\n';
        }
        check(eaten,"printable key consumed by TIP");
    }}
    void expect(const wchar_t* value,const char* name){check(store->text()==value,name);}
    void clear(){key(VK_SPACE);store->replace(0,static_cast<LONG>(store->text().size()),L"");pump();}
};
}
int wmain(){
    good(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED),"initialize COM");
    bool local_probe=false;
    {
        Harness h;
        h.type("ejkBh 1234");h.expect(L"मराठी १२३४","native Marathi typing and numerals");
        h.clear();h.type("fdZ");h.expect(L"र्कि","native reph and prefix i");
        check(h.key(VK_BACK),"composition backspace consumed");h.expect(L"कि","native backspace restores previous composition");
        check(h.key(VK_ESCAPE),"composition Escape consumed");h.expect(L"","native Escape cancels only preedit");
        h.type("d");h.store->caret(0);pump();h.type("e");h.expect(L"मक","caret move never rewrites old text");
        h.clear();h.type("d");check(!h.key('C',false,true),"Ctrl shortcut delegated");h.expect(L"क","shortcut commits existing preedit");
        check(!h.key(VK_BACK),"committed backspace delegated");
        check(h.key('A',false,false,true),"Caps English input consumed");h.expect(L"कA","Caps English inserted without transliteration");
        h.clear();h.store->readonly(true);check(!h.key('D'),"readonly key delegated");h.expect(L"","readonly document unchanged");h.store->readonly(false);
        h.type("fDr");h.expect(L"क्ति","real TSF conjunct replacement");
        h.clear();for(int i=0;i<100;++i)h.type("de");check(h.store->text().size()==200,"rapid native composition retains every syllable");
        local_probe=h.diagnostic_local_profile;
    }
    CoUninitialize();std::cout<<checks<<" real Windows TSF document checks passed\n";
    if(local_probe){std::cerr<<"Installation gate remains failed: document checks required a process-local profile.\n";return 3;}return 0;
}
