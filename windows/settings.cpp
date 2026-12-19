#include "common.hpp"
#include <cwchar>
#include <shellapi.h>
#include <string>
namespace {
using namespace taktak::win;
constexpr int native_id=101,western_id=102,enable_id=103,close_id=104,layout_id=105;
HWND native_radio=nullptr,western_radio=nullptr;
void status(HWND hwnd,const wchar_t* text,UINT type=MB_ICONINFORMATION){MessageBoxW(hwnd,text,L"Vishwa - Settings",MB_OK|type);}
void font(HWND control){SendMessageW(control,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);}
HWND child(HWND parent,const wchar_t* type,const wchar_t* text,DWORD style,int x,int y,int w,int h,int id=0){
    auto handle=CreateWindowExW(0,type,text,WS_CHILD|WS_VISIBLE|style,x,y,w,h,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);if(handle)font(handle);return handle;
}
DWORD current_digits(){DWORD d=0,n=sizeof(d);RegGetValueW(HKEY_CURRENT_USER,kSettings,L"WesternDigits",RRF_RT_REG_DWORD,nullptr,&d,&n);return d==1?1:0;}
void save(HWND hwnd,DWORD d){HKEY key=nullptr;LONG rc=RegCreateKeyExW(HKEY_CURRENT_USER,kSettings,0,nullptr,0,KEY_SET_VALUE,nullptr,&key,nullptr);
    if(rc==ERROR_SUCCESS){rc=RegSetValueExW(key,L"WesternDigits",0,REG_DWORD,reinterpret_cast<const BYTE*>(&d),sizeof(d));RegCloseKey(key);}
    if(rc!=ERROR_SUCCESS){status(hwnd,L"Could not save the numeral preference.",MB_ICONERROR);CheckRadioButton(hwnd,native_id,western_id,current_digits()?western_id:native_id);return;}
    status(hwnd,L"Saved. Switch to another keyboard and back to Vishwa in the target app to reload the setting.");}
HRESULT install_for_user(bool enable){
    // RegisterProfile is machine registration; InstallLayoutOrTip separately
    // adds the profile to this user's input list. Do not replace other inputs
    // or change the default keyboard.
    HMODULE input=LoadLibraryExW(L"input.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!input)return HRESULT_FROM_WIN32(GetLastError());
    using Install=BOOL(WINAPI*)(LPCWSTR,DWORD);
    auto install=reinterpret_cast<Install>(GetProcAddress(input,"InstallLayoutOrTip"));
    wchar_t clsid[40]{},profile[40]{},list[100]{};
    StringFromGUID2(kClsid,clsid,40);StringFromGUID2(kProfile,profile,40);
    swprintf_s(list,100,L"0x%04X:%s%s",static_cast<unsigned>(kLanguage),clsid,profile);
    const bool ok=install&&install(list,enable?0:0x00000001);
    FreeLibrary(input);return ok?S_OK:E_FAIL;
}
HRESULT enable_profile(){HRESULT hr=install_for_user(true);if(FAILED(hr))return hr;
    ComPtr<ITfInputProcessorProfiles> profiles;hr=CoCreateInstance(CLSID_TF_InputProcessorProfiles,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(profiles.GetAddressOf()));
    if(SUCCEEDED(hr))hr=profiles->EnableLanguageProfile(kClsid,kLanguage,kProfile,TRUE);
    return hr;
}
HRESULT check_profile(){ComPtr<ITfInputProcessorProfiles> profiles;HRESULT hr=CoCreateInstance(CLSID_TF_InputProcessorProfiles,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(profiles.GetAddressOf()));
    BOOL enabled=FALSE;if(SUCCEEDED(hr))hr=profiles->IsEnabledLanguageProfile(kClsid,kLanguage,kProfile,&enabled);
    return FAILED(hr)?hr:enabled?S_OK:E_FAIL;
}
void enable(HWND hwnd){HRESULT hr=enable_profile();
    if(SUCCEEDED(hr))status(hwnd,L"Profile enabled for this user. Add Marathi (India) in Windows Language settings if needed, then use Win + Space.");
    else{wchar_t msg[200]{};swprintf_s(msg,200,L"Could not enable Vishwa (HRESULT 0x%08lX). Check that both DLLs were installed and registered.",static_cast<unsigned long>(hr));status(hwnd,msg,MB_ICONERROR);}}
LRESULT CALLBACK proc(HWND hwnd,UINT message,WPARAM w,LPARAM l){switch(message){
case WM_CREATE:
    child(hwnd,L"STATIC",L"Vishwa Marathi Typing Tool - 1.0 RC",0,18,17,440,25);
    child(hwnd,L"STATIC",L"Numerals",0,18,58,150,20);
    native_radio=child(hwnd,L"BUTTON",L"Marathi (\u0967\u0968\u0969\u096A\u096B) - default",BS_AUTORADIOBUTTON|WS_GROUP|WS_TABSTOP,18,84,400,26,native_id);
    western_radio=child(hwnd,L"BUTTON",L"Western (12345)",BS_AUTORADIOBUTTON|WS_TABSTOP,18,114,400,26,western_id);
    CheckRadioButton(hwnd,native_id,western_id,current_digits()?western_id:native_id);
    child(hwnd,L"STATIC",L"In Marathi: Caps Lock ON uses the Shift layer.\r\nUse Win + Space to switch between Marathi and English.",0,18,155,440,50);
    child(hwnd,L"BUTTON",L"Enable Marathi profile for me",BS_PUSHBUTTON|WS_TABSTOP,18,218,235,32,enable_id);
    child(hwnd,L"BUTTON",L"Typing guide and fonts",BS_PUSHBUTTON|WS_TABSTOP,18,264,235,32,layout_id);
    child(hwnd,L"BUTTON",L"Close",BS_PUSHBUTTON|WS_TABSTOP,355,264,90,32,close_id);
    return 0;
case WM_COMMAND:if(HIWORD(w)==BN_CLICKED){switch(LOWORD(w)){case native_id:save(hwnd,0);return 0;case western_id:save(hwnd,1);return 0;case enable_id:enable(hwnd);return 0;
case layout_id:{wchar_t path[32768]{};DWORD n=GetModuleFileNameW(nullptr,path,32768);if(!n||n>=32768)return 0;
    std::wstring file(path,n);auto split=file.find_last_of(L"\\/");if(split==std::wstring::npos)return 0;file.resize(split+1);file+=L"docs\\Keyboard-Layout.html";
    if(reinterpret_cast<INT_PTR>(ShellExecuteW(hwnd,L"open",file.c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)status(hwnd,L"Could not open the typing guide. Find Keyboard-Layout.html in the installed docs folder.",MB_ICONERROR);return 0;}
case close_id:DestroyWindow(hwnd);return 0;}}break;
case WM_DESTROY:PostQuitMessage(0);return 0;default:break;}
return DefWindowProcW(hwnd,message,w,l);}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR command,int show){HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);if(FAILED(hr))return 1;
    if(command&&(_wcsicmp(command,L"/enable-profile")==0||_wcsicmp(command,L"/check-profile")==0||_wcsicmp(command,L"/disable-profile")==0)){
        hr=_wcsicmp(command,L"/enable-profile")==0?enable_profile():_wcsicmp(command,L"/disable-profile")==0?install_for_user(false):check_profile();CoUninitialize();return hr==S_OK?0:1;
    }
    WNDCLASSW cls{};cls.hInstance=instance;cls.lpfnWndProc=proc;cls.lpszClassName=L"TaktakSettingsWindow";cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);cls.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);if(!RegisterClassW(&cls)){CoUninitialize();return 1;}
    HWND hwnd=CreateWindowExW(0,cls.lpszClassName,L"Vishwa Marathi Typing Tool - Settings",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,490,365,nullptr,nullptr,instance,nullptr);
    if(!hwnd){CoUninitialize();return 1;}ShowWindow(hwnd,show);MSG msg{};BOOL rc=0;while((rc=GetMessageW(&msg,nullptr,0,0))>0){if(!IsDialogMessageW(hwnd,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}
    CoUninitialize();return rc<0?1:static_cast<int>(msg.wParam);}
