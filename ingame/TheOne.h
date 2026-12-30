#pragma once
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <memory>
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
inline bool open=false,usingPad=false;
inline int consoleKey=0,reloadKey=0;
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
    if(k==VK_CONTROL)return "Ctrl";if(k==VK_MENU)return "Alt";if(k==VK_SHIFT)return "Shift";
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
#include "Edit.h"
inline bool active(){std::lock_guard<std::recursive_mutex> l(gate);return open;}
inline std::string current(const Action& row,const Plugin* p){
    if(p && !row.chord.empty()){
        std::string result;
        for(int k:row.chord){if(!result.empty())result+="+";result+=p->poll(k)?label(p->poll(k)):"-";}
        return result;
    }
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
    consoleKey=console;reloadKey=reload;
    if(open||hit(VK_F7)||hit(VK_GAMEPAD_DPAD_UP))
        for(int k=VK_BACK;k<255;k++)if(hit(k))usingPad=pad(k);
    if((now[VK_CONTROL] && hit(VK_F7)) || (now[VK_GAMEPAD_VIEW] && hit(VK_GAMEPAD_DPAD_UP))){
        open=!open;stage=0;notice.clear();last=now;
        if(open){
            try{scan();}catch(const std::exception&){pages.clear();notice="No se pudo leer el catalogo";}
            selected=0;rule=0;
        }
        return;
    }
    if(!open){last=now;return;}
    if(hit(VK_ESCAPE) || ((stage==0||stage==4||stage==5||stage==6) && hit(VK_GAMEPAD_B))){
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
        if(n){
            auto& row=page.rows[rule];
            if(configInput(row,now,last,console,reload)){last=now;return;}
            if(!stage && row.src && (hit(VK_F3)||hit(VK_GAMEPAD_X)||
                ((hit(VK_RETURN)||hit(VK_GAMEPAD_A))&&(!plugin||!supported(row.key)||row.key==console||row.key==reload||(row.gamepad&&page.padOff))))){
                if(plugin && row.key && (plugin->physical[row.key]||plugin->logical[row.key]))notice="Restaura primero la regla activa";
                else {stage=row.options.empty()?3:5;option=0;proposed=stage==5?row.options[0]:"";capture.clear();notice.clear();}
                last=now;return;
            }
        }
        if(!plugin){stage=0;last=now;return;}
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
        if(stage==6 && n){
            auto& keys=page.rows[rule].chord;
            int countKeys=static_cast<int>(keys.size());
            if(!countKeys){stage=0;last=now;return;}
            option=(option+countKeys+(hit(VK_RIGHT)||hit(VK_GAMEPAD_DPAD_RIGHT))-(hit(VK_LEFT)||hit(VK_GAMEPAD_DPAD_LEFT)))%countKeys;
            original=keys[option];
            notice.clear();
            if(hit(VK_RETURN)||hit(VK_GAMEPAD_A)){
                if(supported(original)&&original!=console&&original!=reload){stage=2;notice.clear();}
                else notice="Control reservado. Elige otra parte";
            }else if(hit(VK_DELETE)||hit(VK_GAMEPAD_Y)){if(p.physical[original])save(original,0);stage=0;}
        }else if(stage){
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
                else if(!row.chord.empty()){option=0;stage=6;notice="Elige la parte de la combinacion";}
                else if(!supported(k)||k==console||k==reload)notice="Solo lectura: sin tecla simple disponible";
                else if(p.logical[k])notice="Control desplazado por otra regla";
                else{original=k;stage=2;notice.clear();}
            }else if((hit(VK_DELETE)||hit(VK_GAMEPAD_Y)) && k && p.physical[k])save(k,0);
        }
    }
    last=now;
}
inline std::string actionName(const Action& r){
    static const std::map<std::string,std::string> names={
        {"open",u8"Abrir men\u00fa"},{"Abrir menu",u8"Abrir men\u00fa"},{"up","Arriba"},{"down","Abajo"},
        {"left","Izquierda"},{"right","Derecha"},{"select","Seleccionar"},{"back","Volver"},
        {"favourite","Favorito"},{"hotkey","Atajo"}
    };
    bool alt=ends(r.title,"2");
    auto i=names.find(alt?r.title.substr(0,r.title.size()-1):r.title);
    return i==names.end()?r.title:i->second+(alt?" (alternativo)":"");
}
inline void draw(){
    std::lock_guard<std::recursive_mutex> l(gate);
    if(!open)return;
    constexpr unsigned gold=0xffcf80ff,white=0xfaf9f6ff,muted=0xc4c7ceff,ink=0x14141aff;
    auto line=[](std::string t,float x,float y,float size,unsigned c,int align=0,int font=3){
        drawTextFont(t.c_str(),x,y,size,c,align,font);
    };
    drawRect(.05f,.075f,.57f,.109f,0x101018ef);
    drawRect(.05f,.181f,.57f,.003f,gold);
    for(int i=0;i<32;++i){
        float a=i*.19634954f,b=a+.19634954f;
        drawLine(.09f+.021f*cosf(a),.13f+.015f*sinf(a)-.011f*cosf(a),
                 .09f+.021f*cosf(b),.13f+.015f*sinf(b)-.011f*cosf(b),i<16?.006f:.003f,i<16?gold:0xbd843bff);
    }
    line("THE ONE",.128f,.087f,.049f,white,0,2);
    line("One to rule them all.",.129f,.143f,.019f,gold);
    line("CONTROLES DE MODS",.6f,.112f,.025f,white,2,2);
    drawRect(.05f,.19f,.57f,.541f,0x0c0d13e6);
    drawRect(.05f,.737f,.57f,.143f,0x0c0d13f2);
    if(pages.empty()){
        line(notice.empty()?"Sin mods detectados":notice,.07f,.215f,.025f,white);
        line(usingPad?"B    Cerrar":"Esc    Cerrar",.07f,.78f,.022f,white);return;
    }
    auto& page=pages[selected];
    auto it=plugins.find(page.owner);
    auto p=it==plugins.end()?nullptr:&it->second;
    line(clip(page.name,26),.069f,.2f,.034f,white,0,2);
    line(std::string(p?"ACTIVO":"DETECTADO")+"     "+std::to_string(selected+1)+" / "+std::to_string(pages.size()),.6f,.21f,.02f,p?0x92e3c4ff:muted,2);
    drawRect(.05f,.25f,.57f,.043f,0xffffff15);
    line(u8"ACCI\u00d3N",.07f,.258f,.019f,muted);
    line("DISPOSITIVO",.355f,.258f,.019f,muted);
    line("CONTROL ACTUAL",.6f,.258f,.019f,muted,2);
    int n=static_cast<int>(page.rows.size()),start=std::max(0,std::min(rule-3,n-8));
    if(!n)line("No se han identificado controles para este mod.",.07f,.324f,.022f,white);
    for(int i=start;i<std::min(n,start+8);i++){
        auto& r=page.rows[i];float y=.295f+(i-start)*.048f;
        bool active=i==rule;
        if(active){
            drawRect(.05f,y,.57f,.047f,white);
            drawRect(.05f,y,.005f,.047f,gold);
        }else if(i%2)drawRect(.05f,y,.57f,.047f,0xffffff09);
        line(clip(actionName(r),28),.07f,y+.009f,.022f,active?ink:white);
        line(r.gamepad?"Mando":"Teclado",.355f,y+.01f,.02f,active?ink:muted);
        line(clip(current(r,p),16),.6f,y+.009f,.022f,active?ink:white,2);
    }
    if(n>8)drawRect(.623f,.295f+.384f*start/n,.0025f,.384f*8/n,white);
    auto r=n?&page.rows[rule]:nullptr;
    bool fileEdit=r&&r->src;
    bool live=p&&r&&(!r->chord.empty()||(supported(r->key)&&r->key!=consoleKey&&r->key!=reloadKey))&&!(page.padOff&&r->gamepad);
    if(r){
        line((r->origin=="Config"?std::string(u8"Configuraci\u00f3n"):r->origin)+(page.padOff&&r->gamepad?"   /   Mando desactivado":""),.07f,.69f,.02f,muted);
        line(std::to_string(rule+1)+" / "+std::to_string(n),.6f,.69f,.02f,white,2);
    }
    std::string help=notice;
    if(stage==1)help="Pulsa el control original que quieres sustituir.";
    else if(stage==2&&help.empty())help=pad(original)?u8"Pulsa el nuevo bot\u00f3n del mando.":"Pulsa la nueva tecla.";
    else if(stage==3)help=r&&r->gamepad?u8"Pulsa y suelta los botones del mando.":u8"Pulsa y suelta la tecla o combinaci\u00f3n.";
    else if(stage==4)help="Guardar "+clip(proposed,24)+" en el archivo. Puede requerir reinicio.";
    else if(stage==5)help="Elige un valor     <   "+clip(proposed,28)+"   >";
    else if(stage==6&&r&&!r->chord.empty())help="Elige el control que quieres cambiar     <   "+label(r->chord[option])+"   >";
    else if(help.empty())help=live?"Cambiar afecta a todas las acciones del mod que usan este control.":fileEdit?"Edita el archivo del mod. Puede requerir reinicio.":"Solo lectura";
    line(clip(help,72),.07f,.75f,.021f,gold);
    float x=.064f;
    auto hint=[&](const char* key,const char* action,float span){
        drawRect(x,.798f,.034f,.044f,white);
        line(key,x+.017f,.807f,.020f,ink,1,key[0]<0?0:2);
        line(action,x+.039f,.807f,.020f,white);
        x+=span;
    };
    if(!stage){
        hint(u8"\u2191 \u2193","Mod",.071f);
        hint(u8"\u2190 \u2192",u8"Acci\u00f3n",.085f);
        if(live||fileEdit)hint(usingPad?"A":"Enter",live?"Cambiar":"Editar",.098f);
        if(fileEdit&&live)hint(usingPad?"X":"F3","Archivo",.093f);
        if(p&&r&&r->key&&p->physical[r->key])hint(usingPad?"Y":"Supr","Restaurar",.107f);
        else if(p&&!usingPad)hint("F2","Manual",.097f);
    }else if(stage>=4){
        if(stage>=5)hint(u8"\u2190 \u2192","Elegir",.11f);
        hint(usingPad?"A":"Enter",stage==4?"Guardar":stage==6?"Cambiar":"Confirmar",.13f);
        if(stage==6)hint(usingPad?"Y":"Supr","Restaurar",.13f);
    }
    if(usingPad&&stage>0&&stage<4)line(u8"View + \u2191    Cerrar",x,.807f,.020f,white);
    else hint(usingPad?"B":"Esc",stage?"Cancelar":"Cerrar",0);
}
}
