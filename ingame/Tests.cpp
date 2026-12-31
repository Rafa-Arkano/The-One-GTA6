#include <windows.h>
#include <cassert>
#include <cstdio>
#include <string>
#include <filesystem>
struct VhPad {WORD buttons;BYTE leftTrigger,rightTrigger;SHORT x,y,z,w;};
std::wstring folder;
const std::wstring& vhDir(){return folder;}
int lines=0;
void drawLine(float,float,float,float,float,unsigned){}
std::string shown;
void drawTextFont(const char* t,float x,float y,float,unsigned,int,int){
    assert(x>=0 && x<=.62f && y>=0 && y<.88f);shown+=t;lines++;
}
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
            int writable=0,hints=0;
            for(auto& row:page.rows){
                if(row.src)writable++;
                if(row.origin=="Indicio DLL/ASI"){hints++;printf("  %s : %s\n",row.title.c_str(),row.value.c_str());}
            }
            printf("  file-backed %d; binary hints %d\n",writable,hints);
        }
        return 0;
    }
    assert(argc==4);
    one::language=0;
    assert(one::languageIndex(L"fr-CA")==5 && one::languageIndex(L"ar")==1 && one::languageIndex(L"zh-CN")==3);
    for(auto& row:one::translations())for(auto& cell:row.second)assert(!cell.empty());
    assert(one::actionName({"up2","","",0,false})=="Arriba (alternativo)");
    assert(one::actionName({"Custom2","","",0,false})=="Custom2");
    one::Page opaque;
    one::binaryHints(opaque,argv[2]);
    assert(std::any_of(opaque.rows.begin(),opaque.rows.end(),[](const auto& r){return r.key==VK_F4 && r.title=="open inventory";}));
    assert(std::any_of(opaque.rows.begin(),opaque.rows.end(),[](const auto& r){return r.key==VK_GAMEPAD_RIGHT_SHOULDER && r.title=="Cycle camera";}));
    one::Page unrelated;
    for(auto line:{"Camera Roll: 0","Press a key to edit","n: Text in a file","[a] invalid","[F1] %s"})one::prompt(unrelated,line);
    assert(unrelated.rows.empty());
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
    one::draw();assert(lines>=6 && shown.find("Enter")!=std::string::npos);
    int initial=one::language;
    for(int i=1;i<=6;++i){
        press(i==1?VK_GAMEPAD_MENU:VK_F6);
        one::loadLanguage();assert(one::language==(initial+i)%6);
        shown.clear();one::draw();assert(shown.find(one::tr("CONTROLES DE MODS"))!=std::string::npos);
        assert(testPage.rows[0].title=="Abrir mapa" && testPage.rows[0].key==VK_F4);
    }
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
    shown.clear();one::draw();assert(one::usingPad && shown.find("Enter")==std::string::npos);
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
    auto dir=std::filesystem::path(folder);
    std::ofstream(dir/"Unknown.ini",std::ios::binary)<<"\xEF\xBB\xBF[Keys]\r\nOpen = Auto ; note\r\n[Gamepad]\nJump=None\n";
    std::ofstream(dir/"Unknown.asi",std::ios::binary)<<"MZ"<<std::string(80,'\0')<<"Press F6 to open inventory"<<'\0'<<"[Pad RB] Jump"<<'\0';
    std::ofstream(dir/"Extra.lua",std::ios::binary)<<"  vh.hotkey(\"U\",jump)\n";
    auto selectPage=[](std::string name){
        for(int i=0;i<static_cast<int>(one::pages.size());i++)if(one::pages[i].name==name){one::selected=i;one::rule=0;return;}
        assert(false);
    };
    tick({VK_CONTROL,VK_F7});tick({});
    selectPage("Unknown.asi");
    auto& rows=one::pages[one::selected].rows;
    assert(rows.size()==3 && rows[2].key==VK_F6 && rows[2].origin=="Indicio DLL/ASI");
    press(VK_RETURN);tick({VK_CONTROL,'E'});tick({});assert(one::stage==4 && one::proposed=="Ctrl+E");press(VK_RETURN);
    assert(rows[0].value=="Ctrl+E");
    press(VK_RIGHT);press(VK_GAMEPAD_A);tick({VK_GAMEPAD_LEFT_SHOULDER,VK_GAMEPAD_B});tick({});press(VK_GAMEPAD_A);
    assert(rows[1].value=="LB+B");
    assert(rows[0].src->bytes=="\xEF\xBB\xBF[Keys]\r\nOpen = Ctrl+E ; note\r\n[Gamepad]\nJump=LB+B\n");
    std::ofstream(dir/"Unknown.ini")<<"changed\n";one::commit(rows[1],"RB");
    assert(rows[1].value=="LB+B");
    selectPage("Nested");press(VK_F3);press(VK_F10);press(VK_RETURN);
    assert(one::pages[one::selected].rows.front().src->bytes==R"({"controls":{"keyboard":{"Sprint":"F10"},"gamepad":{"Sprint":"LB"}}})");
    selectPage("Extra.lua");press(VK_RETURN);press('P');press(VK_ESCAPE);
    assert(one::pages[one::selected].rows.front().value=="U");
    press(VK_RETURN);press('P');press(VK_RETURN);assert(one::pages[one::selected].rows.front().src->bytes=="  vh.hotkey(\"P\",jump)\n");
    press(VK_ESCAPE);
    one::claim(7,a,"Demo","Tecla doble",{VK_CONTROL,VK_F8});
    tick({VK_CONTROL,VK_F7});tick({});
    selectPage(one::text(one::plugins[a].name));
    for(auto& row:one::pages[one::selected].rows){if(row.title=="Tecla doble")break;++one::rule;}
    assert(one::rule<one::pages[one::selected].rows.size());
    press(VK_RETURN);assert(one::stage==6);press(VK_RIGHT);press(VK_RETURN);press(VK_F12);press(VK_ESCAPE);
    assert(one::poll(a,VK_F8)==VK_F12 && one::poll(b,VK_F8)==VK_F8);
    std::ofstream(dir/"OStimGTA.asi",std::ios::binary)<<"MZ"<<std::string(80,'\0')<<"gamepadBindSpeed="<<'\0'<<"gamepadMenuChord="<<'\0';
    std::ofstream(dir/"OStimGTA.ini",std::ios::binary)<<"[Keys]\nkeyOpen=F1\n[Gamepad]\ngamepadEnabled=false\n";
    tick({VK_CONTROL,VK_F7});tick({});selectPage("OStimGTA.asi");
    auto& os=one::pages[one::selected];
    assert(os.rows.size()==4 && os.padOff);
    for(int k:{2,3,1}){
        one::rule=k;press(VK_RETURN);assert(one::stage==5);press(VK_RETURN);press(VK_RETURN);
    }
    assert(os.rows[0].src->bytes=="[Keys]\nkeyOpen=F1\n[Gamepad]\ngamepadBindSpeed=DPAD+TRIGGERS\ngamepadMenuChord=LB+RB\ngamepadEnabled=true\n");
    assert(!os.padOff);
    printf("OK: %ls and %ls, F4/F9 isolation, pad RB/B, menu, conflicts, persistence and delete\n",one::plugins[a].name.c_str(),one::plugins[b].name.c_str());
    FreeLibrary(x);FreeLibrary(y);
}
