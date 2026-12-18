#include "common.hpp"
#include "engine.hpp"
#include "physical_keys.hpp"
#include <inputscope.h>
#include <oleauto.h>
#include <array>
#include <functional>
#include <new>
#include <string>
#include <utility>

namespace taktak::win {
namespace {
// All document mutations run through TSF edit sessions. No hooks or logging.
class Session final : public ITfEditSession {
    ModuleRef module_;
    std::atomic<ULONG> refs_{1};
    std::function<HRESULT(TfEditCookie)> action_;
public:
    explicit Session(std::function<HRESULT(TfEditCookie)> action):action_(std::move(action)){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** p) override {
        if(!p)return E_POINTER; *p=nullptr;
        if(id==IID_IUnknown||id==IID_ITfEditSession){*p=static_cast<ITfEditSession*>(this);AddRef();return S_OK;}
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override{return ++refs_;}
    ULONG STDMETHODCALLTYPE Release() override{auto n=--refs_;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE DoEditSession(TfEditCookie ec) override {
        try{return action_(ec);}catch(const std::bad_alloc&){return E_OUTOFMEMORY;}catch(...){return E_FAIL;}
    }
};
template<typename F> HRESULT request(ITfContext* ctx,TfClientId client,DWORD flags,F&& f) noexcept {
    if(!ctx||client==TF_CLIENTID_NULL)return E_INVALIDARG;
    try{
        ComPtr<ITfEditSession> s; s.Attach(new Session(std::forward<F>(f)));
        HRESULT result=E_FAIL;
        HRESULT hr=ctx->RequestEditSession(client,s.Get(),flags,&result);
        return FAILED(hr)?hr:result;
    }catch(const std::bad_alloc&){return E_OUTOFMEMORY;}catch(...){return E_FAIL;}
}
std::wstring wide(const std::u32string& s){
    std::wstring out;out.reserve(s.size());
    for(auto c:s){if(c<=0xffff)out.push_back(static_cast<wchar_t>(c));
      else {c-=0x10000;out.push_back(static_cast<wchar_t>(0xd800+(c>>10)));out.push_back(static_cast<wchar_t>(0xdc00+(c&0x3ff)));}}
    return out;
}
bool pressed(int k) noexcept{return (GetKeyState(k)&0x8000)!=0;}
keys::Key decode(WPARAM w,LPARAM l) noexcept {
    bool shortcut=pressed(VK_CONTROL)||pressed(VK_MENU)||pressed(VK_LWIN)||pressed(VK_RWIN);
    return keys::classify(static_cast<unsigned>(w),static_cast<std::uint32_t>(l),pressed(VK_SHIFT),shortcut,(GetKeyState(VK_CAPITAL)&1)!=0);
}
Digits digits() noexcept {
    DWORD data=0,size=sizeof(data);
    if(RegGetValueW(HKEY_CURRENT_USER,kSettings,L"WesternDigits",RRF_RT_REG_DWORD,nullptr,&data,&size)==ERROR_SUCCESS&&data==1)return Digits::Western;
    return Digits::Marathi;
}
bool nonzero_compartment(ITfCompartmentMgr* mgr,REFGUID guid) noexcept {
    ComPtr<ITfCompartment> value;
    if(FAILED(mgr->GetCompartment(guid,value.GetAddressOf())))return false;
    VARIANT v;VariantInit(&v);bool blocked=SUCCEEDED(value->GetValue(&v))&&v.vt==VT_I4&&v.lVal!=0;VariantClear(&v);return blocked;
}
bool writable(ITfContext* ctx) noexcept {
    if(!ctx)return false;
    TF_STATUS status{};
    if(FAILED(ctx->GetStatus(&status))||(status.dwDynamicFlags&(TF_SD_READONLY|TF_SD_LOADING)))return false;
    ComPtr<ITfCompartmentMgr> mgr;
    if(FAILED(ctx->QueryInterface(IID_PPV_ARGS(mgr.GetAddressOf()))))return true;
    return !nonzero_compartment(mgr.Get(),GUID_COMPARTMENT_KEYBOARD_DISABLED)&&
           !nonzero_compartment(mgr.Get(),GUID_COMPARTMENT_EMPTYCONTEXT);
}
HRESULT selection(ITfContext* ctx,TfEditCookie ec,ComPtr<ITfRange>& range) noexcept {
    TF_SELECTION s{};ULONG n=0;HRESULT hr=ctx->GetSelection(ec,TF_DEFAULT_SELECTION,1,&s,&n);
    if(s.range)range.Attach(s.range);
    if(FAILED(hr))return hr;return n==1&&range?S_OK:E_FAIL;
}
// Windows SDK declares this input-scope property GUID but uuid.lib does not
// supply its definition on the CI toolchain. Use its stable ABI value locally.
constexpr GUID kInputScopeProperty={0x1713dd5a,0x68e7,0x4a5b,{0x9a,0xf6,0x59,0x2a,0x59,0x5c,0x77,0x8d}};
bool sensitive(ITfContext* ctx,TfEditCookie ec,ITfRange* sel) noexcept {
    ComPtr<ITfReadOnlyProperty> p;
    if(FAILED(ctx->GetAppProperty(kInputScopeProperty,p.GetAddressOf())))return false;
    VARIANT v;VariantInit(&v);bool blocked=false;
    if(SUCCEEDED(p->GetValue(ec,sel,&v))&&v.vt==VT_UNKNOWN&&v.punkVal){
        ComPtr<ITfInputScope> scope;
        if(SUCCEEDED(v.punkVal->QueryInterface(IID_PPV_ARGS(scope.GetAddressOf())))){
            InputScope* arr=nullptr;UINT n=0;
            if(SUCCEEDED(scope->GetInputScopes(&arr,&n))&&arr){
                for(UINT i=0;i<n;++i){
                    if(arr[i]==IS_PASSWORD||arr[i]==IS_NUMERIC_PIN||arr[i]==IS_ALPHANUMERIC_PIN||arr[i]==IS_NUMERIC_PASSWORD||arr[i]==IS_ALPHANUMERIC_PIN_SET||arr[i]==IS_PRIVATE){blocked=true;break;}
                }
            }
            CoTaskMemFree(arr);
        }
    }
    VariantClear(&v);return blocked;
}
class Service final:public ITfTextInputProcessorEx,public ITfKeyEventSink,
    public ITfThreadMgrEventSink,public ITfCompositionSink,public ITfTextEditSink {
    ModuleRef module_;
    std::atomic<ULONG> refs_{1};
    ComPtr<ITfThreadMgr> thread_;
    ComPtr<ITfKeystrokeMgr> keys_;
    ComPtr<ITfContext> context_;
    ComPtr<ITfComposition> composition_;
    TfClientId client_=TF_CLIENTID_NULL;
    DWORD threadCookie_=TF_INVALID_COOKIE, editCookie_=TF_INVALID_COOKIE;
    bool advised_=false, active_=false, changing_=false;
    std::array<bool,256> eaten_{};
    Engine engine_, staging_;
    std::wstring rendered_; // Last successfully applied preedit, not committed text.
    Digits digits_=Digits::Marathi;
    struct ChangeGuard {bool& flag;bool prev;explicit ChangeGuard(bool& f):flag(f),prev(f){flag=true;}~ChangeGuard(){flag=prev;}};
    void reset_engine() noexcept {engine_.cancel();staging_.cancel();rendered_.clear();engine_.set_digits(digits_);}
    void unadvise_edit() noexcept {
        DWORD cookie=std::exchange(editCookie_,TF_INVALID_COOKIE);
        if(context_&&cookie!=TF_INVALID_COOKIE){ComPtr<ITfSource> s;if(SUCCEEDED(context_.As(&s)))s->UnadviseSink(cookie);}
    }
    void detach() noexcept {
        unadvise_edit();composition_.Reset();context_.Reset();reset_engine();
    }
    void advise_edit() noexcept {
        ComPtr<ITfSource> s;
        if(context_&&editCookie_==TF_INVALID_COOKIE&&SUCCEEDED(context_.As(&s)))
            if(FAILED(s->AdviseSink(IID_ITfTextEditSink,static_cast<ITfTextEditSink*>(this),&editCookie_)))editCookie_=TF_INVALID_COOKIE;
    }
    HRESULT end_here(TfEditCookie ec) noexcept {
        auto old=composition_;if(!old){detach();return S_OK;}
        ChangeGuard guard(changing_);
        HRESULT hr=old->EndComposition(ec);
        if(SUCCEEDED(hr)&&same(old.Get(),composition_.Get()))detach();
        return hr;
    }
    void finish(bool asynchronous=false) noexcept {
        if(!composition_)return;
        auto ctx=context_;auto comp=composition_;auto id=client_;
        detach();
        auto end=[comp](TfEditCookie ec){return comp->EndComposition(ec);};
        if(!asynchronous&&SUCCEEDED(request(ctx.Get(),id,TF_ES_SYNC|TF_ES_READWRITE,end)))return;
        request(ctx.Get(),id,TF_ES_ASYNC|TF_ES_READWRITE,end);
    }
    bool matches(TfEditCookie ec,ITfRange* sel,ComPtr<ITfRange>& r) {
        if(FAILED(composition_->GetRange(r.GetAddressOf()))||!r)return false;
        LONG a=1,b=1;
        if(FAILED(sel->CompareStart(ec,r.Get(),TF_ANCHOR_END,&a))||a!=0||
           FAILED(sel->CompareEnd(ec,r.Get(),TF_ANCHOR_END,&b))||b!=0)return false;
        const auto& expected=rendered_;
        std::array<wchar_t, 32> local{};
        std::wstring overflow;
        const auto capacity=expected.size()+1;
        wchar_t* actual=local.data();
        if(capacity>local.size()){overflow.resize(capacity);actual=overflow.data();}
        ULONG n=0;
        if(FAILED(r->GetText(ec,0,actual,static_cast<ULONG>(capacity),&n)))return false;
        return n==expected.size()&&expected.compare(0,n,actual,n)==0;
    }
    HRESULT move_caret(ITfContext* ctx,TfEditCookie ec,ITfRange* r) noexcept {
        ComPtr<ITfRange> caret;HRESULT hr=r->Clone(caret.GetAddressOf());if(FAILED(hr))return hr;
        hr=caret->Collapse(ec,TF_ANCHOR_END);if(FAILED(hr))return hr;
        TF_SELECTION s{};s.range=caret.Get();s.style.ase=TF_AE_NONE;s.style.fInterimChar=FALSE;
        return ctx->SetSelection(ec,1,&s);
    }
    HRESULT apply(ITfContext* ctx,TfEditCookie ec,keys::Key key,bool& consumed){
        if(changing_)return S_FALSE; // Never reenter the shared staging transaction.
        ChangeGuard guard(changing_);
        if(!writable(ctx)){if(composition_)end_here(ec);return S_FALSE;}
        ComPtr<ITfRange> sel;HRESULT hr=selection(ctx,ec,sel);if(FAILED(hr))return hr;
        if(sensitive(ctx,ec,sel.Get())){if(composition_)end_here(ec);return S_FALSE;}
        ComPtr<ITfRange> r;
        if(composition_&&(!same(ctx,context_.Get())||!matches(ec,sel.Get(),r))){
            r.Reset();
            hr=end_here(ec);if(FAILED(hr))return hr;
            if(key.kind==keys::Kind::Backspace||key.kind==keys::Kind::Escape)return S_FALSE;
        }
        // Reuse the staging engine's vector capacity instead of allocating
        // and destroying an undo vector for each key. Keep the live state
        // untouched until the host document edit succeeds.
        struct ClearStaging { Engine& value; ~ClearStaging(){value.cancel();} } clear{staging_};
        auto& next=staging_;next=engine_;Update u;
        switch(key.kind){
          case keys::Kind::Text:u=next.feed(key.value);break;
          case keys::Kind::Numpad:u=next.feed_numpad(key.value);break;
          case keys::Kind::Backspace:if(!composition_)return S_FALSE;u=next.backspace();break;
          case keys::Kind::Escape:if(!composition_)return S_FALSE;u=next.cancel();break;
          default:return S_FALSE;
        }
        if(!u.handled)return S_FALSE;
        const auto prefix=wide(u.committed);
        auto pending=wide(u.preedit);
        // The document and caret have already been checked in this edit lock.
        // Some key sequences change only undo/engine state, not visible text.
        // Avoid rewriting the composition or moving its caret in that case.
        if(composition_&&prefix.empty()&&!pending.empty()&&pending==rendered_){
            std::swap(engine_,staging_);consumed=true;return S_OK;
        }
        // Avoid a third string allocation/copy for the common prefix-empty case.
        std::wstring joined;
        const std::wstring* all=&pending;
        if(!prefix.empty()){
            if(pending.empty())all=&prefix;
            else{joined=prefix+pending;all=&joined;}
        }
        const bool existing=static_cast<bool>(composition_);
        if(composition_){
            hr=r->SetText(ec,0,all->c_str(),static_cast<LONG>(all->size()));
            if(FAILED(hr))return hr;
            consumed=true;
        }else{
            r.Reset();
            ComPtr<ITfInsertAtSelection> insert;
            hr=ctx->QueryInterface(IID_PPV_ARGS(insert.GetAddressOf()));if(FAILED(hr))return hr;
            if(pending.empty()){
                if(all->empty())return S_FALSE;
                hr=insert->InsertTextAtSelection(ec,0,all->c_str(),static_cast<LONG>(all->size()),r.GetAddressOf());
                if(FAILED(hr))return hr;
                consumed=true;reset_engine();if(r)move_caret(ctx,ec,r.Get());return S_OK;
            }
            if(!prefix.empty())return E_UNEXPECTED;
            hr=insert->InsertTextAtSelection(ec,TF_IAS_QUERYONLY,nullptr,0,r.GetAddressOf());
            if(FAILED(hr)||!r)return FAILED(hr)?hr:E_FAIL;
            ComPtr<ITfContextComposition> c;hr=ctx->QueryInterface(IID_PPV_ARGS(c.GetAddressOf()));if(FAILED(hr))return hr;
            ComPtr<ITfComposition> started;
            hr=c->StartComposition(ec,r.Get(),static_cast<ITfCompositionSink*>(this),started.GetAddressOf());
            if(FAILED(hr)||!started)return FAILED(hr)?hr:E_FAIL;
            context_=ctx;composition_=started;advise_edit();
            hr=r->SetText(ec,0,all->c_str(),static_cast<LONG>(all->size()));
            if(FAILED(hr)){end_here(ec);return hr;}
            consumed=true;
        }
        if(!composition_){reset_engine();return S_OK;}
        // SetText tracks the anchors of the existing range. StartComposition,
        // however, may establish different anchors; retrieve its range once.
        if(!existing){
            r.Reset();hr=composition_->GetRange(r.GetAddressOf());
            if(FAILED(hr)||!r){end_here(ec);return S_OK;}
        }
        if(pending.empty()){
            move_caret(ctx,ec,r.Get());end_here(ec);return S_OK;
        }
        if(!prefix.empty()){
            LONG moved=0;hr=r->ShiftStart(ec,static_cast<LONG>(prefix.size()),&moved,nullptr);
            if(FAILED(hr)||moved!=static_cast<LONG>(prefix.size())||FAILED(composition_->ShiftStart(ec,r.Get()))){end_here(ec);return S_OK;}
        }
        if(FAILED(move_caret(ctx,ec,r.Get()))){end_here(ec);return S_OK;}
        std::swap(engine_,staging_);rendered_=std::move(pending);return S_OK;
    }
    bool handles_key(ITfContext* ctx,keys::Key key) noexcept {
        if(!ctx)return false;
        switch(key.kind){case keys::Kind::Text:case keys::Kind::Numpad:return true;
        case keys::Kind::Backspace:case keys::Kind::Escape:return composition_&&same(ctx,context_.Get());default:return false;}
    }
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** p) override {
        if(!p)return E_POINTER;*p=nullptr;
        if(id==IID_IUnknown||id==IID_ITfTextInputProcessor||id==IID_ITfTextInputProcessorEx)*p=static_cast<ITfTextInputProcessorEx*>(this);
        else if(id==IID_ITfKeyEventSink)*p=static_cast<ITfKeyEventSink*>(this);
        else if(id==IID_ITfThreadMgrEventSink)*p=static_cast<ITfThreadMgrEventSink*>(this);
        else if(id==IID_ITfCompositionSink)*p=static_cast<ITfCompositionSink*>(this);
        else if(id==IID_ITfTextEditSink)*p=static_cast<ITfTextEditSink*>(this);
        else return E_NOINTERFACE;
        AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override{return ++refs_;}
    ULONG STDMETHODCALLTYPE Release() override{auto n=--refs_;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE Activate(ITfThreadMgr* t,TfClientId id) override{return ActivateEx(t,id,0);}
    HRESULT STDMETHODCALLTYPE ActivateEx(ITfThreadMgr* t,TfClientId id,DWORD flags) override {
        if(!t||id==TF_CLIENTID_NULL)return E_INVALIDARG;
        if(thread_)return E_UNEXPECTED;
        if(flags&(TF_TMAE_SECUREMODE|TF_TMAE_COMLESS|TF_TMAE_CONSOLE))return S_OK;
        ComPtr<ITfThreadMgrEx> ex;DWORD actual=0;
        if(SUCCEEDED(t->QueryInterface(IID_PPV_ARGS(ex.GetAddressOf())))&&SUCCEEDED(ex->GetActiveFlags(&actual))&&
           (actual&(TF_TMF_SECUREMODE|TF_TMF_COMLESS|TF_TMF_CONSOLE)))return S_OK;
        thread_=t;client_=id;digits_=digits();reset_engine();
        HRESULT hr=thread_.As(&keys_);if(FAILED(hr)){Deactivate();return hr;}
        hr=keys_->AdviseKeyEventSink(client_,static_cast<ITfKeyEventSink*>(this),TRUE);
        if(FAILED(hr)){Deactivate();return hr;}advised_=true;
        ComPtr<ITfSource> source;hr=thread_.As(&source);
        if(SUCCEEDED(hr))hr=source->AdviseSink(IID_ITfThreadMgrEventSink,static_cast<ITfThreadMgrEventSink*>(this),&threadCookie_);
        if(FAILED(hr)){Deactivate();return hr;}active_=true;return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Deactivate() override {
        active_=false;finish();detach();
        if(thread_&&threadCookie_!=TF_INVALID_COOKIE){ComPtr<ITfSource> s;if(SUCCEEDED(thread_.As(&s)))s->UnadviseSink(threadCookie_);}
        threadCookie_=TF_INVALID_COOKIE;
        if(advised_&&keys_)keys_->UnadviseKeyEventSink(client_);
        advised_=false;keys_.Reset();thread_.Reset();client_=TF_CLIENTID_NULL;eaten_.fill(false);return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnSetFocus(BOOL foreground) override {if(!foreground){finish();eaten_.fill(false);}return S_OK;}
    HRESULT STDMETHODCALLTYPE OnTestKeyDown(ITfContext* ctx,WPARAM w,LPARAM l,BOOL* eat) override {
        if(!eat)return E_POINTER;*eat=FALSE;if(!active_)return S_OK;
        auto key=decode(w,l);if(handles_key(ctx,key)&&writable(ctx))*eat=TRUE;
        else if(key.kind!=keys::Kind::Modifier)finish();
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnKeyDown(ITfContext* ctx,WPARAM w,LPARAM l,BOOL* eat) override {
        if(!eat)return E_POINTER;*eat=FALSE;if(!active_)return S_OK;
        auto key=decode(w,l);
        if(w<eaten_.size())eaten_[w]=false;
        if(composition_&&!same(ctx,context_.Get()))finish();
        if(!handles_key(ctx,key)){if(key.kind!=keys::Kind::Modifier)finish();return S_OK;}
        // Check writability inside the edit session, where the document is locked.
        bool consumed=false;
        auto hr=request(ctx,client_,TF_ES_SYNC|TF_ES_READWRITE,[&](TfEditCookie ec){return apply(ctx,ec,key,consumed);});
        if(FAILED(hr)&&!consumed)finish();
        *eat=consumed?TRUE:FALSE;if(w<eaten_.size())eaten_[w]=consumed;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnTestKeyUp(ITfContext*,WPARAM w,LPARAM,BOOL* eat) override {
        if(!eat)return E_POINTER;*eat=w<eaten_.size()&&eaten_[w];return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnKeyUp(ITfContext*,WPARAM w,LPARAM,BOOL* eat) override {
        if(!eat)return E_POINTER;*eat=FALSE;if(w<eaten_.size())*eat=std::exchange(eaten_[w],false);return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnPreservedKey(ITfContext*,REFGUID,BOOL* eat) override {if(!eat)return E_POINTER;*eat=FALSE;return S_OK;}
    HRESULT STDMETHODCALLTYPE OnInitDocumentMgr(ITfDocumentMgr*) override{return S_OK;}
    HRESULT STDMETHODCALLTYPE OnUninitDocumentMgr(ITfDocumentMgr*) override{return S_OK;}
    HRESULT STDMETHODCALLTYPE OnSetFocus(ITfDocumentMgr* focus,ITfDocumentMgr*) override {
        if(composition_){ComPtr<ITfContext> top;if(!focus||FAILED(focus->GetTop(top.GetAddressOf()))||!same(context_.Get(),top.Get()))finish();}return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnPushContext(ITfContext* ctx) override {if(composition_&&!same(ctx,context_.Get()))finish();return S_OK;}
    HRESULT STDMETHODCALLTYPE OnPopContext(ITfContext* ctx) override {if(composition_&&same(ctx,context_.Get()))finish();return S_OK;}
    HRESULT STDMETHODCALLTYPE OnCompositionTerminated(TfEditCookie,ITfComposition* c) override {
        if(composition_&&same(c,composition_.Get()))detach();return S_OK;
    }
    HRESULT STDMETHODCALLTYPE OnEndEdit(ITfContext* ctx,TfEditCookie ec,ITfEditRecord*) override {
        if(changing_||!composition_||!same(ctx,context_.Get()))return S_OK;
        try{ComPtr<ITfRange> sel,range;if(FAILED(selection(ctx,ec,sel))||!matches(ec,sel.Get(),range))finish(true);}catch(...){finish(true);}
        return S_OK;
    }
};
}
HRESULT create_service(REFIID id,void** p) noexcept {
    if(!p)return E_POINTER;*p=nullptr;
    auto s=new(std::nothrow) Service;if(!s)return E_OUTOFMEMORY;
    HRESULT hr=s->QueryInterface(id,p);s->Release();return hr;
}
}
