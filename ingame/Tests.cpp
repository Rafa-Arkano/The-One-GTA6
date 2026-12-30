#include <windows.h>
#include <cassert>
#include <cstdio>
#include <string>
#include <filesystem>
struct VhPad {WORD buttons;BYTE leftTrigger,rightTrigger;SHORT x,y,z,w;};
std::wstring folder;
const std::wstring& vhDir(){return folder;}
int lines=0;
void drawText(const char*,float,float,float,unsigned,int){lines++;}
void drawRect(float,float,float,float,unsigned){}
#include "TheOne.h"
void tick(std::initializer_list<int> keys){
    one::Keys k{};for(int key:keys)k[key]=1;
    one::frame(k,true,VK_OEM_3,VK_INSERT);
}
void press(int key){tick({key});tick({});}
int wmain(int argc,wchar_t** argv){
    if(argc==2){
        folder=std::filesystem::absolute(argv[1]).wstring();
        one::scan();
        for(auto& page:one::pages){
            printf("%s %zu fields, %zu editable candidates\n",page.name.c_str(),page.rows.size(),std::count_if(page.rows.begin(),page.rows.end(),[](auto& r){return one::supported(r.key);}));
            if(page.name=="Kerosene.asi")assert(page.padOff);
        }
        return 0;
    }
    assert(argc==4);
    folder=std::filesystem::absolute(argv[1]).wstring();
    assert(CreateDirectoryW(folder.c_str(),nullptr));
    auto x=LoadLibraryW(argv[2]),y=LoadLibraryW(argv[3]);
    assert(x && y && x!=y);
    auto a=std::min(x,y),b=std::max(x,y);
    assert(!one::directOwner(GetModuleHandleW(nullptr)));
    assert(!one::directOwner(GetModuleHandleW(L"kernel32.dll")));
    assert(!one::directOwner(a));
    one::event(a,VK_F4);one::event(b,VK_F4);one::poll(b,VK_F11);
    assert(one::directOwner(a)==a);
    assert(one::plugins.size()==2);
    one::claim(1,a,"Demo","Abrir mapa",{VK_F4});
    one::claim(2,a,"Demo","Correr",{VK_GAMEPAD_B});
    one::claim(3,a,"Demo","Nueva accion",{VK_F2});
    one::claim(4,b,"Otro","Abrir mapa",{VK_F4});
    std::ofstream(std::filesystem::path(folder)/"Unknown.asi");
    std::ofstream(std::filesystem::path(folder)/"Unknown.ini")<<"[keys]\nOpen=F11\n[Gamepad]\nJump=RB\n";
    std::ofstream(std::filesystem::path(folder)/"Nested.json")<<R"({"controls":{"keyboard":{"Sprint":"F8"},"gamepad":{"Sprint":"LB"}}})";
    tick({VK_CONTROL,VK_F7});tick({});assert(one::active());
    assert(one::pages.size()==4);
    for(auto& page:one::pages)if(page.owner==b)assert(page.rows.size()==2 && page.rows[1].key==VK_F11);
    if(one::pages[one::selected].owner!=a)press(VK_DOWN);
    auto& testPage=one::pages[one::selected];
    assert(testPage.owner==a && testPage.rows[0].title=="Abrir mapa");
    for(auto& page:one::pages)if(!page.owner)assert(page.rows.size()==2 && page.rows[1].gamepad);
    one::draw();assert(lines>=6);
    press(VK_RETURN);assert(one::stage==2);press(VK_F9);assert(one::current(testPage.rows[0],&one::plugins[a])=="F9");
    assert(one::poll(a,VK_F4)==0);
    press(VK_ESCAPE);
    assert(one::event(a,VK_F9)==VK_F4 && one::event(a,VK_F4)==0);
    assert(one::poll(a,VK_F4)==VK_F9 && one::poll(a,VK_F9)==0);
    assert(one::event(b,VK_F4)==VK_F4 && one::poll(b,VK_F4)==VK_F4);
    using Handler=int(*)(int,int);
    auto first=reinterpret_cast<Handler>(GetProcAddress(a,"fixtureKey"));
    auto other=reinterpret_cast<Handler>(GetProcAddress(b,"fixtureKey"));
    assert(first && other);
    for(int down:{1,0}){
        first(one::event(a,VK_F4),down);
        other(one::event(b,VK_F4),down);
    }
    assert(first(0,0)==0 && other(0,0)==11);
    for(int down:{1,0}){
        first(one::event(a,VK_F9),down);
        other(one::event(b,VK_F9),down);
    }
    assert(first(0,0)==11 && other(0,0)==11);
    one::forget(a);assert(one::event(a,VK_F9)==VK_F4);
    tick({VK_GAMEPAD_VIEW,VK_GAMEPAD_DPAD_UP});tick({});
    if(one::pages[one::selected].owner!=a)press(VK_DOWN);press(VK_RIGHT);press(VK_GAMEPAD_A);assert(one::stage==2);press(VK_GAMEPAD_RIGHT_SHOULDER);
    press(VK_GAMEPAD_B);
    VhPad state={XINPUT_GAMEPAD_RIGHT_SHOULDER,0,0,100,0,0,0};
    one::controller(a,state);
    assert(state.buttons==XINPUT_GAMEPAD_B && state.x==100);
    XINPUT_GAMEPAD raw={XINPUT_GAMEPAD_RIGHT_SHOULDER};
    one::directPad(nullptr,raw);assert(raw.wButtons==XINPUT_GAMEPAD_RIGHT_SHOULDER);
    one::directPad(b,raw);assert(raw.wButtons==XINPUT_GAMEPAD_RIGHT_SHOULDER);
    one::directPad(a,raw);assert(raw.wButtons==XINPUT_GAMEPAD_B);
    state.buttons=XINPUT_GAMEPAD_B;one::controller(a,state);assert(!state.buttons);
    tick({VK_CONTROL,VK_F7});tick({});
    if(one::pages[one::selected].owner!=a)press(VK_DOWN);press(VK_RIGHT);press(VK_RIGHT);press(VK_RETURN);press(VK_F9);assert(one::notice.find("Conflicto")==0);
    press(VK_LEFT);press(VK_LEFT);press(VK_DELETE);press(VK_ESCAPE);assert(one::event(a,VK_F4)==VK_F4);
    one::forget(a);assert(one::event(a,VK_F4)==VK_F4);
    assert(one::event(a,VK_GAMEPAD_RIGHT_SHOULDER)==VK_GAMEPAD_B);
    assert(one::event(b,VK_GAMEPAD_RIGHT_SHOULDER)==VK_GAMEPAD_RIGHT_SHOULDER);
    one::release(1);one::scan();
    for(auto& page:one::pages)if(page.owner==a)for(auto& r:page.rows)assert(r.title!="Abrir mapa");
    printf("OK: %ls and %ls, F4/F9 isolation, pad RB/B, menu, conflicts, persistence and delete\n",one::plugins[a].name.c_str(),one::plugins[b].name.c_str());
    FreeLibrary(x);FreeLibrary(y);
}
