// SPDX-License-Identifier: MIT
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
static HANDLE file;
static WCHAR path[MAX_PATH];
static char buf[512];
static void note(const char *s) {
 DWORD written;
 WriteFile(file,s,lstrlenA(s),&written,NULL);
 WriteFile(file,"\r\n",2,&written,NULL);
 FlushFileBuffers(file);
}
static void fail(const char *s,HRESULT hr){
 wsprintfA(buf,"%s 0x%08X",s,(unsigned)hr);
 note(buf);MessageBoxA(NULL,buf,"AetherVK 0.4",MB_ICONERROR);ExitProcess(1);
}
#define DO(label,expr) do{note(label); HRESULT r=(expr);if(FAILED(r))fail(label,r);}while(0)
void entry(void){
 DWORD len=GetModuleFileNameW(NULL,path,MAX_PATH);
 if(!len||len>=MAX_PATH)ExitProcess(2);
 while(len && path[len-1]!=L'\\')len--;
 if(len>MAX_PATH-25)ExitProcess(2);
 lstrcpyW(path+len,L"AetherVK-result.txt");
 file=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ,NULL,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 if(file==INVALID_HANDLE_VALUE){MessageBoxA(NULL,"Extract to a writable folder first.","AetherVK",0);ExitProcess(2);}
 SetFilePointer(file,0,NULL,FILE_END);
 note("--- AetherVK 0.4 / D3D11 x64 ---");
 HMODULE d=LoadLibraryW(L"d3d11.dll");
 if(!d)fail("Load d3d11",HRESULT_FROM_WIN32(GetLastError()));
 __typeof__(&D3D11CreateDeviceAndSwapChain) make=(void*)GetProcAddress(d,"D3D11CreateDeviceAndSwapChain");
 if(!make)fail("D3D11 export",E_NOINTERFACE);
 note("Create window");
 HWND w=CreateWindowExW(0,L"STATIC",L"AetherVK",WS_VISIBLE|WS_OVERLAPPEDWINDOW,40,40,680,410,NULL,NULL,GetModuleHandleW(NULL),NULL);
 if(!w)fail("Window",HRESULT_FROM_WIN32(GetLastError()));
 static DXGI_SWAP_CHAIN_DESC sc;
 sc.BufferDesc.Width=640;sc.BufferDesc.Height=360;sc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
 sc.SampleDesc.Count=1;sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sc.BufferCount=2;sc.OutputWindow=w;sc.Windowed=TRUE;
 IDXGISwapChain *swap; ID3D11Device *dev;ID3D11DeviceContext *ctx; D3D_FEATURE_LEVEL fl;
 DO("Create device + swapchain",make(NULL,D3D_DRIVER_TYPE_HARDWARE,NULL,0,NULL,0,D3D11_SDK_VERSION,&sc,&swap,&dev,&fl,&ctx));
 wsprintfA(buf,"Feature level 0x%X",fl);note(buf);
 IDXGIDevice *dx; IDXGIAdapter *ad;
 if(SUCCEEDED(ID3D11Device_QueryInterface(dev,&IID_IDXGIDevice,(void**)&dx))){
   if(SUCCEEDED(IDXGIDevice_GetAdapter(dx,&ad))){
      DXGI_ADAPTER_DESC desc;
      if(SUCCEEDED(IDXGIAdapter_GetDesc(ad,&desc))){
        if(WideCharToMultiByte(CP_UTF8,0,desc.Description,-1,buf,sizeof buf,NULL,NULL))note(buf);
        wsprintfA(buf,"Vendor %04X device %04X",desc.VendorId,desc.DeviceId);note(buf);
      }
      IDXGIAdapter_Release(ad);
   }
   IDXGIDevice_Release(dx);
 }
 ID3D11Texture2D *back;ID3D11RenderTargetView *view;
 DO("GetBuffer",IDXGISwapChain_GetBuffer(swap,0,&IID_ID3D11Texture2D,(void**)&back));
 DO("CreateRenderTargetView",ID3D11Device_CreateRenderTargetView(dev,(ID3D11Resource*)back,NULL,&view));
 note("Present begin");
 for(int i=0;i<120;i++){
    MSG m;while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
    if(!IsWindow(w)){note("Closed");ExitProcess(3);}
    float t=(i<60?i:120-i)/60.f;
    float col[]={.08f+.5f*t,.8f-.65f*t,.76f,1.f};
    ID3D11DeviceContext_ClearRenderTargetView(ctx,view,col);
    HRESULT hr=IDXGISwapChain_Present(swap,0,0);
    if(hr!=S_OK)fail("Present status",hr);
    if(i==0||i==59)note(i?"60 frames":"First frame");
    Sleep(25);
 }
 note("PASS 120 Present calls");CloseHandle(file);
 ID3D11RenderTargetView_Release(view);ID3D11Texture2D_Release(back);IDXGISwapChain_Release(swap);
 ID3D11DeviceContext_Release(ctx);ID3D11Device_Release(dev);DestroyWindow(w);
 MessageBoxA(NULL,"120 Present calls succeeded. Check AetherVK-result.txt","AetherVK",MB_OK);ExitProcess(0);
}
