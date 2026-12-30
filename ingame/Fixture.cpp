#include <windows.h>
static int edges=0;
extern "C" __declspec(dllexport) int fixtureKey(int vk,int down){
    if(vk==VK_F4)edges+=down?1:10;
    return edges;
}
