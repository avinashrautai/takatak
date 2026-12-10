#include "common.hpp"
#include <cwchar>
namespace {
using namespace taktak::win;
constexpr int native_id=101,western_id=102,enable_id=103,close_id=104;
HWND native_radio=nullptr,western_radio=nullptr;
void status(HWND hwnd,const wchar_t* text,UINT type=MB_ICONINFORMATION){MessageBoxW(hwnd,text,L"Taktak - Settings",MB_OK|type);}
void font(HWND control){SendMessageW(control,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);}
HWND child(HWND parent,const wchar_t* type,const wchar_t* text,DWORD style,int x,int y,int w,int h,int id=0){
    auto handle=CreateWindowExW(0,type,text,WS_CHILD|WS_VISIBLE|style,x,y,w,h,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);if(handle)font(handle);return handle;
}
DWORD current_digits(){DWORD d=0,n=sizeof(d);RegGetValueW(HKEY_CURRENT_USER,kSettings,L"WesternDigits",RRF_RT_REG_DWORD,nullptr,&d,&n);return d==1?1:0;}
void save(HWND hwnd,DWORD d){HKEY key=nullptr;LONG rc=RegCreateKeyExW(HKEY_CURRENT_USER,kSettings,0,nullptr,0,KEY_SET_VALUE,nullptr,&key,nullptr);
    if(rc==ERROR_SUCCESS){rc=RegSetValueExW(key,L"WesternDigits",0,REG_DWORD,reinterpret_cast<const BYTE*>(&d),sizeof(d));RegCloseKey(key);}
    if(rc!=ERROR_SUCCESS){status(hwnd,L"Could not save the numeral preference.",MB_ICONERROR);CheckRadioButton(hwnd,native_id,western_id,current_digits()?western_id:native_id);return;}
    status(hwnd,L"Saved. Switch to another keyboard and back to Taktak in the target app to reload the setting.");}
void enable(HWND hwnd){ComPtr<ITfInputProcessorProfiles> profiles;HRESULT hr=CoCreateInstance(CLSID_TF_InputProcessorProfiles,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(profiles.GetAddressOf()));
    if(SUCCEEDED(hr))hr=profiles->EnableLanguageProfile(kClsid,kLanguage,kProfile,TRUE);
    if(SUCCEEDED(hr))status(hwnd,L"Profile enabled for this user. Add Marathi (India) in Windows Language settings if needed, then use Win + Space.");
    else{wchar_t msg[200]{};swprintf_s(msg,200,L"Could not enable Taktak (HRESULT 0x%08lX). Check that both DLLs were installed and registered.",static_cast<unsigned long>(hr));status(hwnd,msg,MB_ICONERROR);}}
LRESULT CALLBACK proc(HWND hwnd,UINT message,WPARAM w,LPARAM l){switch(message){
case WM_CREATE:
    child(hwnd,L"STATIC",L"Taktak / \u091F\u0915\u093E\u091F\u0915  -  Development 0.2",0,18,17,440,25);
    child(hwnd,L"STATIC",L"Numerals",0,18,58,150,20);
    native_radio=child(hwnd,L"BUTTON",L"Marathi (\u0967\u0968\u0969\u096A\u096B) - default",BS_AUTORADIOBUTTON|WS_GROUP|WS_TABSTOP,18,84,400,26,native_id);
    western_radio=child(hwnd,L"BUTTON",L"Western (12345)",BS_AUTORADIOBUTTON|WS_TABSTOP,18,114,400,26,western_id);
    CheckRadioButton(hwnd,native_id,western_id,current_digits()?western_id:native_id);
    child(hwnd,L"STATIC",L"Caps Lock ON: English/symbols (standard Caps behavior).\r\nCaps Lock OFF: Marathi. Win + Space: switch keyboard.",0,18,155,440,50);
    child(hwnd,L"BUTTON",L"Enable Marathi profile for me",BS_PUSHBUTTON|WS_TABSTOP,18,218,235,32,enable_id);
    child(hwnd,L"BUTTON",L"Close",BS_PUSHBUTTON|WS_TABSTOP,355,218,90,32,close_id);
    return 0;
case WM_COMMAND:if(HIWORD(w)==BN_CLICKED){switch(LOWORD(w)){case native_id:save(hwnd,0);return 0;case western_id:save(hwnd,1);return 0;case enable_id:enable(hwnd);return 0;case close_id:DestroyWindow(hwnd);return 0;}}break;
case WM_DESTROY:PostQuitMessage(0);return 0;default:break;}
return DefWindowProcW(hwnd,message,w,l);}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int show){HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);if(FAILED(hr))return 1;
    WNDCLASSW cls{};cls.hInstance=instance;cls.lpfnWndProc=proc;cls.lpszClassName=L"TaktakSettingsWindow";cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);cls.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);if(!RegisterClassW(&cls)){CoUninitialize();return 1;}
    HWND hwnd=CreateWindowExW(0,cls.lpszClassName,L"Taktak - Settings",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,490,315,nullptr,nullptr,instance,nullptr);
    if(!hwnd){CoUninitialize();return 1;}ShowWindow(hwnd,show);MSG msg{};BOOL rc=0;while((rc=GetMessageW(&msg,nullptr,0,0))>0){if(!IsDialogMessageW(hwnd,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}
    CoUninitialize();return rc<0?1:static_cast<int>(msg.wParam);}
