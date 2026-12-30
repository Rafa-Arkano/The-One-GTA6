#pragma once
#include <array>
#include <map>
#include <mutex>
#include <string>
#include <vector>
#include <algorithm>
#include <windows.h>
#include <xinput.h>

namespace one {
using Keys=std::array<unsigned char,256>;
struct Plugin {
    std::wstring name;
    Keys physical{},logical{};
    int event(int k) const {return logical[k]?logical[k]:physical[k]?0:k;}
    int poll(int k) const {return physical[k]?physical[k]:logical[k]?0:k;}
    bool set(int oldKey,int newKey){
        if(oldKey<1 || oldKey>254 || newKey<0 || newKey>254 || oldKey==newKey || logical[oldKey] ||
           (newKey && (physical[newKey] || (logical[newKey] && logical[newKey]!=oldKey))))return false;
        if(physical[oldKey])logical[physical[oldKey]]=0;
        physical[oldKey]=static_cast<unsigned char>(newKey);
        if(newKey)logical[newKey]=static_cast<unsigned char>(oldKey);
        return true;
    }
};
inline std::recursive_mutex gate;
inline std::map<HMODULE,Plugin> plugins;
inline bool open=false;
inline std::wstring file(){return vhDir()+L"\\TheOne.ini";}
inline bool pad(int k){return k>=VK_GAMEPAD_A && k<=VK_GAMEPAD_RIGHT_THUMBSTICK_LEFT;}
inline bool supported(int k){
    return k>0 && k<255 && k!=VK_ESCAPE && k!=VK_CONTROL && k!=VK_LCONTROL && k!=VK_RCONTROL &&
        k!=VK_F7 && (!pad(k) || k<=VK_GAMEPAD_RIGHT_THUMBSTICK_BUTTON);
}
inline std::wstring setting(int k){return L"VK"+std::to_wstring(k);}
inline Plugin* find(HMODULE mod){
    if(!mod)return nullptr;
    auto it=plugins.find(mod);
    if(it!=plugins.end())return &it->second;
    wchar_t path[MAX_PATH];
    DWORD n=GetModuleFileNameW(mod,path,MAX_PATH);
    if(!n || n>=MAX_PATH)return nullptr;
    const wchar_t* slash=wcsrchr(path,L'\\');
    std::wstring name=slash?slash+1:path;
    if(name.size()<5 || !_wcsicmp(name.c_str(),L"ViceHook.dll") || name.find_first_of(L"[]\r\n")!=std::wstring::npos)return nullptr;
    const wchar_t* ext=name.c_str()+name.size()-4;
    if(_wcsicmp(ext,L".dll") && _wcsicmp(ext,L".asi"))return nullptr;
    Plugin& p=plugins[mod];p.name=name;
    wchar_t section[4096]={};
    DWORD len=GetPrivateProfileSectionW(name.c_str(),section,4096,file().c_str());
    if(len<4094)for(wchar_t* row=section;*row;row+=wcslen(row)+1){
        int a=0,b=0;wchar_t extra;
        if(swscanf_s(row,L"VK%d=%d%c",&a,&b,&extra,1u)==2 && supported(a) && supported(b) && pad(a)==pad(b))p.set(a,b);
    }
    return &p;
}
// Direct polling is eligible only inside the mod directory, or for a registered plugin.
inline HMODULE directOwner(HMODULE mod){
    if(!mod || mod==GetModuleHandleW(nullptr))return nullptr;
    {
        std::lock_guard<std::recursive_mutex> l(gate);
        if(plugins.count(mod))return mod;
    }
    wchar_t path[MAX_PATH];
    DWORD n=GetModuleFileNameW(mod,path,MAX_PATH);
    const auto& base=vhDir();
    if(base.empty() || !n || n>=MAX_PATH || n<=base.size() || path[base.size()]!=L'\\' ||
       _wcsnicmp(path,base.c_str(),base.size())!=0)return nullptr;
    std::lock_guard<std::recursive_mutex> l(gate);
    return find(mod)?mod:nullptr;
}
inline void forget(HMODULE mod){std::lock_guard<std::recursive_mutex> l(gate);plugins.erase(mod);}
inline int event(HMODULE mod,int k){
    std::lock_guard<std::recursive_mutex> l(gate);
    auto p=find(mod);return p?p->event(k):k;
}
inline int poll(HMODULE mod,int k){
    std::lock_guard<std::recursive_mutex> l(gate);
    auto p=find(mod);return open?0:p?p->poll(k):k;
}
struct Button {int vk;WORD bit;const char* label;};
inline constexpr Button buttons[]={
    {VK_GAMEPAD_A,XINPUT_GAMEPAD_A,"A / Cross"},{VK_GAMEPAD_B,XINPUT_GAMEPAD_B,"B / Circle"},
    {VK_GAMEPAD_X,XINPUT_GAMEPAD_X,"X / Square"},{VK_GAMEPAD_Y,XINPUT_GAMEPAD_Y,"Y / Triangle"},
    {VK_GAMEPAD_LEFT_SHOULDER,XINPUT_GAMEPAD_LEFT_SHOULDER,"LB"},{VK_GAMEPAD_RIGHT_SHOULDER,XINPUT_GAMEPAD_RIGHT_SHOULDER,"RB"},
    {VK_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_UP,"D-pad Up"},{VK_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_DPAD_DOWN,"D-pad Down"},
    {VK_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_LEFT,"D-pad Left"},{VK_GAMEPAD_DPAD_RIGHT,XINPUT_GAMEPAD_DPAD_RIGHT,"D-pad Right"},
    {VK_GAMEPAD_MENU,XINPUT_GAMEPAD_START,"Menu"},{VK_GAMEPAD_VIEW,XINPUT_GAMEPAD_BACK,"View"},
    {VK_GAMEPAD_LEFT_THUMBSTICK_BUTTON,XINPUT_GAMEPAD_LEFT_THUMB,"L3"},{VK_GAMEPAD_RIGHT_THUMBSTICK_BUTTON,XINPUT_GAMEPAD_RIGHT_THUMB,"R3"},
    {VK_GAMEPAD_LEFT_TRIGGER,0,"LT"},{VK_GAMEPAD_RIGHT_TRIGGER,0,"RT"}
};
inline void controller(HMODULE mod,VhPad& state){
    std::lock_guard<std::recursive_mutex> l(gate);
    auto p=find(mod);
    if(open){state={};return;}
    if(!p)return;
    VhPad src=state;
    for(auto b:buttons){
        int from=p->poll(b.vk);
        if(from==b.vk)continue;
        int value=0;
        if(from==VK_GAMEPAD_LEFT_TRIGGER)value=src.leftTrigger;
        else if(from==VK_GAMEPAD_RIGHT_TRIGGER)value=src.rightTrigger;
        else for(auto f:buttons)if(f.vk==from && (src.buttons&f.bit))value=255;
        if(b.bit){state.buttons&=static_cast<WORD>(~b.bit);if(value>30)state.buttons|=b.bit;}
        else (b.vk==VK_GAMEPAD_LEFT_TRIGGER?state.leftTrigger:state.rightTrigger)=static_cast<BYTE>(value);
    }
}
inline void directPad(HMODULE mod,XINPUT_GAMEPAD& state){
    if(!mod)return;
    VhPad input{};
    static_assert(sizeof(input)==sizeof(state),"pad layout");
    memcpy(&input,&state,sizeof(input));
    controller(mod,input);
    memcpy(&state,&input,sizeof(input));
}
inline std::string label(int k){
    for(auto b:buttons)if(k==b.vk)return b.label;
    if(k>=VK_F1 && k<=VK_F24)return "F"+std::to_string(k-VK_F1+1);
    if((k>='0' && k<='9') || (k>='A' && k<='Z'))return std::string(1,static_cast<char>(k));
    return "VK "+std::to_string(k);
}
inline std::string text(const std::wstring& name){
    char buf[1024]={};WideCharToMultiByte(CP_UTF8,0,name.c_str(),-1,buf,sizeof(buf),nullptr,nullptr);return buf;
}
inline int selected=0,rule=0,original=0,stage=0;
inline std::string notice;
inline bool active(){std::lock_guard<std::recursive_mutex> l(gate);return open;}
inline void frame(const Keys& now,bool focus,int console,int reload){
    static Keys last{};
    auto hit=[&](int k){return now[k] && !last[k];};
    std::lock_guard<std::recursive_mutex> l(gate);
    if(!focus){open=false;stage=0;last=now;return;}
    if((now[VK_CONTROL] && hit(VK_F7)) || (now[VK_GAMEPAD_VIEW] && hit(VK_GAMEPAD_DPAD_UP))){
        open=!open;stage=0;notice.clear();last=now;return;
    }
    if(!open){last=now;return;}
    if(hit(VK_ESCAPE) || (!stage && hit(VK_GAMEPAD_B))){
        if(stage)stage=0;else open=false;
        notice.clear();last=now;return;
    }
    if(!plugins.empty()){
        int count=static_cast<int>(plugins.size());
        if(!stage){
            int move=(hit(VK_DOWN)||hit(VK_GAMEPAD_DPAD_DOWN))-(hit(VK_UP)||hit(VK_GAMEPAD_DPAD_UP));
            if(move){selected+=move;rule=0;notice.clear();}
        }
        selected=(selected+count)%count;
        auto it=plugins.begin();std::advance(it,selected);
        auto& p=it->second;
        std::vector<int> rules;
        for(int k=1;k<255;k++)if(p.physical[k])rules.push_back(k);
        auto save=[&](int oldKey,int newKey){
            Plugin next=p;
            if(!next.set(oldKey,newKey)){notice="Conflicto en este mod. Borra la regla anterior.";return;}
            auto path=file();
            if(GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES && (GetFileAttributesW(path.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)){
                notice="Archivo enlazado. No se ha guardado.";return;
            }
            if(!WritePrivateProfileStringW(p.name.c_str(),setting(oldKey).c_str(),newKey?std::to_wstring(newKey).c_str():nullptr,path.c_str())){
                notice="No se pudo guardar TheOne.ini";return;
            }
            p=next;notice=newKey?"Guardado: "+label(newKey)+"  >  "+label(oldKey):"Asignacion eliminada";rule=0;
        };
        if(stage){
            for(int k=1;k<255;k++)if(hit(k) && supported(k) && k!=console && k!=reload){
                if(stage==1){original=k;stage=2;notice.clear();}
                else if(pad(k)!=pad(original))notice="Usa el mismo dispositivo.";
                else{save(original,k);stage=0;}
                break;
            }
        }else if(hit(VK_RETURN)||hit(VK_GAMEPAD_A)){stage=1;notice.clear();}
        else if(!rules.empty()){
            int n=static_cast<int>(rules.size());
            rule=(rule+n+(hit(VK_RIGHT)||hit(VK_GAMEPAD_DPAD_RIGHT))-(hit(VK_LEFT)||hit(VK_GAMEPAD_DPAD_LEFT)))%n;
            if(hit(VK_DELETE)||hit(VK_GAMEPAD_Y))save(rules[rule],0);
        }
    }
    last=now;
}
inline void draw(){
    std::lock_guard<std::recursive_mutex> l(gate);
    if(!open)return;
    constexpr unsigned gold=0xf5c777ff,white=0xf7f6f2ff,muted=0xbcbccaff;
    drawRect(.05f,.12f,.46f,.49f,0x101117f5);
    drawRect(.05f,.12f,.46f,.004f,gold);
    auto line=[](std::string t,float y,float size,unsigned c){drawText(t.c_str(),.075f,y,size,c,0);};
    line("THE ONE    /    Rafa-Arkano",.15f,.031f,gold);
    line("One to rule them all.",.196f,.018f,muted);
    if(plugins.empty()){line("Aun no hay plugins de entrada compatibles.",.27f,.021f,white);line("Esc / B   Cerrar",.49f,.018f,muted);return;}
    selected%=static_cast<int>(plugins.size());
    auto it=plugins.begin();std::advance(it,selected);
    auto& p=it->second;
    line(std::to_string(selected+1)+" / "+std::to_string(plugins.size())+"    "+text(p.name.substr(0,30)),.25f,.024f,white);
    std::vector<int> rules;
    for(int k=1;k<255;k++)if(p.physical[k])rules.push_back(k);
    std::string current="Sin cambios";
    if(!rules.empty()){
        rule%=static_cast<int>(rules.size());
        int k=rules[rule];current=std::to_string(rule+1)+"/"+std::to_string(rules.size())+"     "+label(p.physical[k])+"  >  "+label(k);
    }
    line(stage==1?"Pulsa el control original del mod":stage==2?"Original: "+label(original)+"    /    Pulsa el nuevo":current,.313f,.023f,gold);
    line(notice,.369f,.017f,white);
    line("Arriba / abajo   Mod       Izq. / der.   Regla",.435f,.018f,muted);
    line("Enter / A   Asignar       Supr / Y   Eliminar",.48f,.018f,muted);
    line("Esc   Cancelar       Ctrl + F7   Cerrar",.525f,.018f,muted);
}
}
