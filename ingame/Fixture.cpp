#include <windows.h>
static int edges=0;
extern "C" __declspec(dllexport) int fixtureKey(int vk,int down){
    if(vk==VK_F4)edges+=down?1:10;
    return edges;
}
extern "C" __declspec(dllexport) const char* fixtureHelp(){return "Press F4 to open inventory";}
extern "C" __declspec(dllexport) const wchar_t* fixtureWide(){return L"[Pad RB] Cycle camera";}
#pragma comment(lib,"user32.lib")
extern "C" __declspec(dllexport) SHORT fixturePoll(){return GetAsyncKeyState(VK_F10);}
