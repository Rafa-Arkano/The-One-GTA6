#pragma once
#include <array>
#include <filesystem>
#include <fstream>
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
    Keys physical{},logical{},queries{}; int queryCount=0;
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
    auto p=find(mod);
    if(p && supported(k) && !p->queries[k]){p->queries[k]=1;++p->queryCount;}
    return open?0:p?p->poll(k):k;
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
    if(k==VK_RETURN)return "Enter";
    if(k==VK_BACK)return "Backspace";
    if(k==VK_TAB)return "Tab";
    if(k==VK_SPACE)return "Space";
    if(k==VK_UP)return "Up";
    if(k==VK_DOWN)return "Down";
    if(k==VK_LEFT)return "Left";
    if(k==VK_RIGHT)return "Right";
    if(k>=VK_NUMPAD0&&k<=VK_NUMPAD9)return "Num "+std::to_string(k-VK_NUMPAD0);
    return "VK "+std::to_string(k);
}
inline std::string text(const std::wstring& name){
    char buf[1024]={};WideCharToMultiByte(CP_UTF8,0,name.c_str(),-1,buf,sizeof(buf),nullptr,nullptr);return buf;
}
#include "Catalog.h"
inline int selected=0,rule=0,original=0,stage=0;
inline std::string notice;
inline bool active(){std::lock_guard<std::recursive_mutex> l(gate);return open;}
inline std::string current(const Action& row,const Plugin* p){
    if(!p||!row.key)return row.value;
    int k=p->poll(row.key);
    if(!k)return "Desplazado";
    return k==row.key?row.value:label(k);
}
inline void frame(const Keys& now,bool focus,int console,int reload){
    static Keys last{};
    auto hit=[&](int k){return now[k] && !last[k];};
    std::lock_guard<std::recursive_mutex> l(gate);
    if(!focus){open=false;stage=0;last=now;return;}
    if((now[VK_CONTROL] && hit(VK_F7)) || (now[VK_GAMEPAD_VIEW] && hit(VK_GAMEPAD_DPAD_UP))){
        open=!open;stage=0;notice.clear();last=now;
        if(open){
            try{scan();}catch(const std::exception&){pages.clear();notice="No se pudo leer el catalogo";}
            selected=0;rule=0;
        }
        return;
    }
    if(!open){last=now;return;}
    if(hit(VK_ESCAPE) || (!stage && hit(VK_GAMEPAD_B))){
        if(stage)stage=0;else open=false;
        notice.clear();last=now;return;
    }
    if(!pages.empty()){
        int count=static_cast<int>(pages.size());
        if(!stage){
            int move=(hit(VK_DOWN)||hit(VK_GAMEPAD_DPAD_DOWN))-(hit(VK_UP)||hit(VK_GAMEPAD_DPAD_UP));
            if(move){selected=(selected+count+move)%count;rule=0;notice.clear();}
        }
        auto& page=pages[selected];
        auto found=plugins.find(page.owner);
        Plugin* plugin=found==plugins.end()?nullptr:&found->second;
        int n=static_cast<int>(page.rows.size());
        if(n && !stage){
            int move=(hit(VK_RIGHT)||hit(VK_GAMEPAD_DPAD_RIGHT))-(hit(VK_LEFT)||hit(VK_GAMEPAD_DPAD_LEFT));
            if(move){rule=(rule+n+move)%n;notice.clear();}
        }
        if(!plugin){notice="Sin enlace de entrada activo";stage=0;last=now;return;}
        auto& p=*plugin;
        auto save=[&](int oldKey,int newKey){
            Plugin next=p;
            if(!next.set(oldKey,newKey)){notice="Conflicto: elimina antes la otra regla";return;}
            auto path=file();
            auto attr=GetFileAttributesW(path.c_str());
            if(attr!=INVALID_FILE_ATTRIBUTES && (attr&FILE_ATTRIBUTE_REPARSE_POINT)){notice="Archivo enlazado";return;}
            if(!WritePrivateProfileStringW(p.name.c_str(),setting(oldKey).c_str(),newKey?std::to_wstring(newKey).c_str():nullptr,path.c_str())){
                notice="No se pudo guardar TheOne.ini";return;
            }
            p=next;notice=newKey?"Guardado: "+label(newKey):"Control restaurado";
        };
        if(stage){
            for(int k=1;k<255;k++)if(hit(k) && supported(k) && k!=console && k!=reload){
                if(stage==1){original=k;stage=2;notice.clear();}
                else if(pad(k)!=pad(original))notice="Usa el mismo dispositivo";
                else if(k==original){if(p.physical[k])save(k,0);else notice="Sin cambios";stage=0;}
                else if(std::any_of(page.rows.begin(),page.rows.end(),[&](const Action& a){return a.key && a.key!=original && p.poll(a.key)==k && a.origin!="Consulta";})){
                    notice="Conflicto: ese control ya se usa";stage=0;
                }else{save(original,k);stage=0;}
                break;
            }
        }else if(hit(VK_F2)){stage=1;notice.clear();}
        else if(n){
            auto& row=page.rows[rule];
            int k=row.key;
            if(hit(VK_RETURN)||hit(VK_GAMEPAD_A)){
                if(row.gamepad && page.padOff)notice="Mando desactivado en la configuracion";
                else if(!supported(k)||k==console||k==reload)notice="Solo lectura: sin tecla simple disponible";
                else if(p.logical[k])notice="Control desplazado por otra regla";
                else{original=k;stage=2;notice.clear();}
            }else if((hit(VK_DELETE)||hit(VK_GAMEPAD_Y)) && k && p.physical[k])save(k,0);
        }
    }
    last=now;
}
inline void draw(){
    std::lock_guard<std::recursive_mutex> l(gate);
    if(!open)return;
    constexpr unsigned gold=0xf5c777ff,white=0xf7f6f2ff,muted=0xbcbccaff;
    drawRect(.045f,.09f,.64f,.77f,0x101117f5);
    drawRect(.045f,.09f,.64f,.004f,gold);
    auto line=[](std::string t,float y,float size,unsigned c,float x=.067f){drawText(t.c_str(),x,y,size,c,0);};
    line("THE ONE    /    Rafa-Arkano",.115f,.028f,gold);
    line("One to rule them all.",.122f,.017f,muted,.445f);
    if(pages.empty()){line(notice.empty()?"Sin mods detectados":notice,.23f,.021f,white);line("Esc / B   Cerrar",.78f,.018f,muted);return;}
    auto& page=pages[selected];
    auto it=plugins.find(page.owner);
    auto p=it==plugins.end()?nullptr:&it->second;
    line(std::to_string(selected+1)+" / "+std::to_string(pages.size())+"    "+clip(page.name,36),.174f,.024f,white);
    line(p?"Activo":"Detectado",.178f,.017f,muted,.555f);
    line("ACCION",.24f,.016f,muted);line("ENTRADA",.24f,.016f,muted,.354f);line("CONTROL ACTUAL",.24f,.016f,muted,.46f);
    int n=static_cast<int>(page.rows.size()),start=std::max(0,std::min(rule-3,n-8));
    if(!n)line("El mod no ha comunicado sus acciones.",.32f,.021f,white);
    for(int i=start;i<std::min(n,start+8);i++){
        auto& r=page.rows[i];float y=.278f+(i-start)*.045f;
        unsigned c=i==rule?gold:white;
        if(i==rule)drawRect(.055f,y-.005f,.615f,.039f,0x443626ff);
        line(clip(r.title,29),y,.018f,c);
        line(r.gamepad?"Mando":"Teclado",y,.017f,c,.354f);
        line(clip(current(r,p),22),y,.018f,c,.46f);
    }
    if(n){
        auto& r=page.rows[rule];
        line(std::to_string(rule+1)+"/"+std::to_string(n)+"   "+r.origin+(page.padOff&&r.gamepad?"   Mando desactivado":"")+"    "+clip(r.title,42),.654f,.016f,muted);
    }
    line(stage==1?"Modo manual: pulsa el original":stage==2?"Pulsa el nuevo control   /   Esc para cancelar":clip(notice,60),.695f,.019f,gold);
    line("Arriba / abajo   Mod      Izq. / der.   Accion      Enter / A   Cambiar",.76f,.017f,white);
    line("Supr / Y   Restaurar      F2   Manual      Esc / B   Cerrar",.802f,.017f,muted);
}
}
