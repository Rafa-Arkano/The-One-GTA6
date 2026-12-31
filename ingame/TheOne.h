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
// Called under gate. Profile A keeps the original RC2 sections.
inline int profile=-1;
inline void loadProfile(){
    int n=GetPrivateProfileIntW(L"TheOne",L"Profile",0,file().c_str());
    profile=n>=0&&n<3?n:0;
}
inline std::wstring sectionName(const Plugin& p){
    return profile<=0?p.name:std::to_wstring(profile+1)+L":"+p.name;
}
inline void readRules(Plugin& p){
    if(profile<0)loadProfile();
    p.logical={};p.physical={};
    wchar_t section[4096]={};
    DWORD len=GetPrivateProfileSectionW(sectionName(p).c_str(),section,4096,file().c_str());
    if(len<4094)for(wchar_t* row=section;*row;row+=wcslen(row)+1){
        int a=0,b=0;wchar_t extra;
        if(swscanf_s(row,L"VK%d=%d%c",&a,&b,&extra,1u)==2 && supported(a) && supported(b) && pad(a)==pad(b))p.set(a,b);
    }
}
inline bool savePreference(const wchar_t* name,const wchar_t* value){
    auto path=file();
    auto attr=GetFileAttributesW(path.c_str());
    return (attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_REPARSE_POINT))&&
        WritePrivateProfileStringW(L"TheOne",name,value,path.c_str());
}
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
    readRules(p);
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
    if(k==VK_LBUTTON)return "LMB";if(k==VK_RBUTTON)return "RMB";if(k==VK_MBUTTON)return "MMB";
    if(k==VK_RMENU)return "RAlt";if(k==VK_LMENU)return "LAlt";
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
inline int language=1;
inline constexpr const wchar_t* codes[]={L"es",L"en",L"ru",L"zh",L"pt",L"fr",L"de",L"it",L"ja",L"ko",L"pl",L"tr"};
inline int languageIndex(const wchar_t* code){
    for(int i=0;i<int(std::size(codes));++i)if(!_wcsnicmp(code,codes[i],2)&&(code[2]==0||code[2]==L'-'))return i;
    return 1;
}
inline void loadLanguage(){
    wchar_t system[LOCALE_NAME_MAX_LENGTH]={},saved[LOCALE_NAME_MAX_LENGTH]={};
    LCIDToLocaleName(MAKELCID(GetUserDefaultUILanguage(),SORT_DEFAULT),system,LOCALE_NAME_MAX_LENGTH,0);
    GetPrivateProfileStringW(L"TheOne",L"Language",system,saved,LOCALE_NAME_MAX_LENGTH,file().c_str());
    language=languageIndex(saved);
}
inline const auto& translations(){
    static const auto rows=[](){
        std::map<std::string,std::array<std::string,std::size(codes)>> table;
        const char* chunks[]={
#include "Languages.inc"
        };
        for(auto chunk:chunks){
        std::istringstream input(chunk);
        std::string row;
        while(std::getline(input,row)){
            if(row.empty())continue;
            std::istringstream fields(row);
            std::array<std::string,std::size(codes)> values;
            for(auto& v:values)std::getline(fields,v,'|');
            table.emplace(values[0],values);
        }
        }
        return table;
    }();
    return rows;
}
inline std::string tr(const std::string& key){
    auto it=translations().find(key);
    return it==translations().end()?key:it->second[language];
}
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
inline Plugin* mapping(Page& page){
    auto it=plugins.find(page.owner);
    if(it!=plugins.end())return &it->second;
    return !page.owner&&!page.pending.name.empty()?&page.pending:nullptr;
}
inline std::string actionName(const Action& r);
inline std::string conflict;
inline bool refreshConflict=true;
inline std::vector<int> effective(const Action& r,const Plugin* p){
    std::vector<int> keys=r.chord;
    if(r.key)keys={r.key};
    if(p)for(int& k:keys)if(!(k=p->poll(k)))return {};
    std::sort(keys.begin(),keys.end());
    return keys;
}
inline std::string overlap(Page& page,const Action& row){
    if(page.padOff&&row.gamepad)return {};
    auto keys=effective(row,mapping(page));
    if(keys.empty())return {};
    for(auto& other:pages){
        if(&other==&page||(row.gamepad&&other.padOff))continue;
        auto p=mapping(other);
        for(auto& a:other.rows)if(a.gamepad==row.gamepad&&effective(a,p)==keys)
            return clip(other.name,22)+" / "+clip(actionName(a),24);
    }
    return {};
}
inline std::wstring query;
inline constexpr wchar_t alphabet[]=L"abcdefghijklmnopqrstuvwxyz0123456789 ";
inline int letter=0;
inline std::vector<std::pair<int,int>> hits;
inline int cursor=0;
inline std::wstring fold(const std::string& str){
    std::wstring out(str.size(),0);
    int n=MultiByteToWideChar(CP_UTF8,0,str.data(),int(str.size()),out.data(),int(out.size()));
    out.resize(n);if(n)CharLowerBuffW(out.data(),n);
    return out;
}
inline void search(){
    hits.clear();cursor=0;
    if(query.empty())return;
    auto needle=query;CharLowerBuffW(needle.data(),DWORD(needle.size()));
    for(int i=0;i<int(pages.size());i++){
        auto& page=pages[i];auto p=mapping(page);
        for(int j=0;j<int(page.rows.size());j++){
            auto& r=page.rows[j];
            if(fold(page.name+" "+r.title+" "+actionName(r)+" "+current(r,p)).find(needle)!=std::wstring::npos)
                hits.emplace_back(i,j);
        }
    }
}
inline void searchInput(const Keys& now,const Keys& last){
    auto hit=[&](int k){return now[k]&&!last[k];};
    if(hit(VK_GAMEPAD_DPAD_LEFT)||hit(VK_GAMEPAD_DPAD_RIGHT)){
        int n=int(std::size(alphabet))-1;
        letter=(letter+n+(hit(VK_GAMEPAD_DPAD_LEFT)?-1:1))%n;
    }else if(hit(VK_GAMEPAD_X)&&query.size()<36){query+=alphabet[letter];search();}
    else if((hit(VK_BACK)||hit(VK_GAMEPAD_Y))&&!query.empty()){
        query.pop_back();search();
    }else if(!hits.empty()&&(hit(VK_RETURN)||hit(VK_GAMEPAD_A))){
        selected=hits[cursor].first;rule=hits[cursor].second;stage=0;refreshConflict=true;return;
    }else if(!hits.empty()&&(hit(VK_DOWN)||hit(VK_UP)||hit(VK_GAMEPAD_DPAD_DOWN)||hit(VK_GAMEPAD_DPAD_UP))){
        int n=int(hits.size());
        cursor=(cursor+n+((hit(VK_DOWN)||hit(VK_GAMEPAD_DPAD_DOWN))?1:-1))%n;
    }else if(query.size()<36 && !now[VK_CONTROL]&&!now[VK_MENU]){
        BYTE state[256]={};state[VK_SHIFT]=now[VK_SHIFT]?128:0;
        for(int k=VK_SPACE;k<255;k++){
            if(!hit(k)||pad(k)||k==VK_DELETE)continue;
            wchar_t chars[4]={};
            int n=ToUnicode(k,MapVirtualKeyW(k,MAPVK_VK_TO_VSC),state,chars,4,4);
            if(n==1&&chars[0]>=32&&chars[0]!=127){query+=chars[0];search();break;}
        }
    }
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
            loadLanguage();if(profile<0)loadProfile();refreshConflict=true;
            try{scan();}catch(const std::exception&){pages.clear();notice="No se pudo leer el catalogo";}
            selected=0;rule=0;
        }
        return;
    }
    if(!open){last=now;return;}
    if(hit(VK_ESCAPE) || ((stage==0||stage==4||stage==5||stage==6||stage==7) && hit(VK_GAMEPAD_B))){
        if(stage)stage=0;else open=false;
        notice.clear();last=now;return;
    }
    if(stage==7){searchInput(now,last);last=now;return;}
    if(!stage && (hit(VK_F5)||hit(VK_GAMEPAD_LEFT_SHOULDER)||(now[VK_CONTROL]&&hit('F')))){
        query.clear();hits.clear();letter=0;stage=7;notice.clear();last=now;return;
    }
    if(!stage && (hit(VK_F6)||hit(VK_GAMEPAD_MENU))){
        language=(language+1)%std::size(codes);notice.clear();refreshConflict=true;
        if(!savePreference(L"Language",codes[language]))notice="No se pudo guardar TheOne.ini";
        last=now;return;
    }
    if(!stage && (hit(VK_F8)||hit(VK_GAMEPAD_RIGHT_SHOULDER)||(now[VK_CONTROL]&&hit('P')))){
        int next=(profile+1)%3;
        if(savePreference(L"Profile",std::to_wstring(next).c_str())){
            profile=next;
            for(auto& entry:plugins)readRules(entry.second);
            for(auto& page:pages)if(!page.pending.name.empty())readRules(page.pending);
            notice="Perfil activo";refreshConflict=true;
        }else notice="No se pudo guardar TheOne.ini";
        last=now;return;
    }
    if(!pages.empty()){
        int count=static_cast<int>(pages.size());
        if(!stage){
            int move=(hit(VK_DOWN)||hit(VK_GAMEPAD_DPAD_DOWN))-(hit(VK_UP)||hit(VK_GAMEPAD_DPAD_UP));
            if(move){refreshConflict=true;selected=(selected+count+move)%count;rule=0;notice.clear();}
        }
        auto& page=pages[selected];
        Plugin* plugin=mapping(page);
        int n=static_cast<int>(page.rows.size());
        if(n && !stage){
            int move=(hit(VK_RIGHT)||hit(VK_GAMEPAD_DPAD_RIGHT))-(hit(VK_LEFT)||hit(VK_GAMEPAD_DPAD_LEFT));
            if(move){refreshConflict=true;rule=(rule+n+move)%n;notice.clear();}
        }
        if(n){
            auto& row=page.rows[rule];
            if(configInput(row,now,last,console,reload)){refreshConflict=true;last=now;return;}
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
            if(!WritePrivateProfileStringW(sectionName(p).c_str(),setting(oldKey).c_str(),newKey?std::to_wstring(newKey).c_str():nullptr,path.c_str())){
                notice="No se pudo guardar TheOne.ini";return;
            }
            p=next;refreshConflict=true;notice=newKey?tr("Guardado")+": "+label(newKey):"Control restaurado";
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
    return i==names.end()?tr(r.title):tr(i->second)+(alt?" "+tr("(alternativo)"):"");
}
inline void draw(){
    std::lock_guard<std::recursive_mutex> l(gate);
    if(!open)return;
    constexpr unsigned gold=0xffcf80ff,white=0xfaf9f6ff,muted=0xc4c7ceff,ink=0x14141aff;
    auto line=[](std::string t,float x,float y,float size,unsigned c,int align=0,int font=3){
        if(language==3||language==8||language==9)font=0;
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
    line(tr("CONTROLES DE MODS"),.6f,.09f,.024f,white,2,2);
    line(std::string(usingPad?"Menu":"F6")+"   "+tr("Idioma")+"   /   "+tr(u8"Español"),.6f,.137f,.019f,gold,2);
    drawRect(.05f,.19f,.57f,.541f,0x0c0d13e6);
    drawRect(.05f,.737f,.57f,.165f,0x0c0d13f2);
    if(stage==7){
        line(tr("Buscar")+"   /   "+text(query)+"_",.069f,.204f,.023f,gold);
        line(std::to_string(hits.empty()?0:cursor+1)+" / "+std::to_string(hits.size()),.6f,.207f,.019f,white,2);
        int start=std::max(0,std::min(cursor-4,int(hits.size())-9));
        for(int i=start;i<std::min(int(hits.size()),start+9);++i){
            auto& page=pages[hits[i].first];auto& row=page.rows[hits[i].second];
            float y=.265f+(i-start)*.049f;
            if(i==cursor)drawRect(.05f,y-.007f,.57f,.045f,white);
            auto color=i==cursor?ink:white;
            line(clip(page.name,19),.067f,y,.019f,color);
            line(clip(actionName(row),32),.253f,y,.021f,color);
            auto value=current(row,mapping(page));
            if(value=="Sin asignar"||value=="No declarado"||value=="Desplazado")value=tr(value);
            line(clip(value,language==2?30:20),.60f,y,.02f,color,2);
        }
        if(hits.empty())line(tr(query.empty()?"Buscar por nombre o tecla":"Sin resultados"),.07f,.31f,.021f,muted);
        line(usingPad?u8"◀ "+text(std::wstring(1,alphabet[letter]))+u8" ▶     X +    Y −    ↑ ↓    A "+tr("Elegir")+"    B "+tr("Cancelar"):
            u8"↑ ↓    Enter "+tr("Elegir")+"    Esc "+tr("Cancelar"),.07f,.78f,.022f,white);
        return;
    }
    if(pages.empty()){
        line(tr(notice.empty()?"Sin mods detectados":notice),.07f,.215f,.025f,white);
        line((usingPad?"B    ":"Esc    ")+tr("Cerrar"),.07f,.78f,.022f,white);return;
    }
    auto& page=pages[selected];
    auto p=mapping(page);
    line(clip(page.name,26),.069f,.2f,.034f,white,0,2);
    line(tr(page.owner&&p?"ACTIVO":"DETECTADO")+"     "+std::to_string(selected+1)+" / "+std::to_string(pages.size()),.6f,.21f,.02f,p?0x92e3c4ff:muted,2);
    drawRect(.05f,.25f,.57f,.043f,0xffffff15);
    line(tr(u8"ACCI\u00d3N"),.07f,.258f,.019f,muted);
    line(tr("DISPOSITIVO"),.355f,.258f,.019f,muted);
    line(tr("CONTROL ACTUAL"),.6f,.258f,.019f,muted,2);
    int n=static_cast<int>(page.rows.size()),start=std::max(0,std::min(rule-3,n-8));
    if(!n)line(tr("No se han identificado controles para este mod."),.07f,.324f,.022f,white);
    for(int i=start;i<std::min(n,start+8);i++){
        auto& r=page.rows[i];float y=.295f+(i-start)*.048f;
        bool active=i==rule;
        if(active){
            drawRect(.05f,y,.57f,.047f,white);
            drawRect(.05f,y,.005f,.047f,gold);
        }else if(i%2)drawRect(.05f,y,.57f,.047f,0xffffff09);
        line(clip(actionName(r),language==2?50:(language==3||language==8||language==9)?54:28),.07f,y+.009f,.022f,active?ink:white);
        line(tr(r.gamepad?"Mando":"Teclado"),.355f,y+.01f,.02f,active?ink:muted);
        auto value=current(r,p);
        if(value.rfind("Combinacion #",0)==0)value=tr("Combinacion")+value.substr(11);
        else if(value=="Sin asignar"||value=="No declarado"||value=="Desplazado")value=tr(value);
        line(clip(value,language==2?32:(language==3||language==8||language==9)?30:20),.6f,y+.009f,.022f,active?ink:white,2);
    }
    if(n>8)drawRect(.623f,.295f+.384f*start/n,.0025f,.384f*8/n,white);
    auto r=n?&page.rows[rule]:nullptr;
    bool fileEdit=r&&r->src;
    bool live=p&&r&&(!r->chord.empty()||(supported(r->key)&&r->key!=consoleKey&&r->key!=reloadKey))&&!(page.padOff&&r->gamepad);
    if(r){
        line(tr(r->origin=="Config"?u8"Configuraci\u00f3n":r->origin)+(page.padOff&&r->gamepad?"   /   "+tr("Mando desactivado"):""),.07f,.69f,.02f,muted);
        line(std::to_string(rule+1)+" / "+std::to_string(n),.6f,.69f,.02f,white,2);
    }
    std::string help=notice;
    if(stage==1)help="Pulsa el control original que quieres sustituir.";
    else if(stage==2&&help.empty())help=pad(original)?u8"Pulsa el nuevo bot\u00f3n del mando.":"Pulsa la nueva tecla.";
    else if(stage==3)help=r&&r->gamepad?u8"Pulsa y suelta los botones del mando.":u8"Pulsa y suelta la tecla o combinaci\u00f3n.";
    else if(stage==4)help=tr("Guardar para todos los perfiles")+"   "+clip(proposed,24);
    else if(stage==5)help=tr("Elige un valor")+"     <   "+clip(proposed,28)+"   >";
    else if(stage==6&&r&&!r->chord.empty())help=tr("Elige el control que quieres cambiar")+"     <   "+label(r->chord[option])+"   >";
    else if(help.empty())help=live?"Cambiar afecta a todas las acciones del mod que usan este control.":fileEdit?"Edita el archivo del mod. Puede requerir reinicio.":"Solo lectura";
    if(!stage&&r&&refreshConflict){conflict=overlap(page,*r);refreshConflict=false;}
    bool warn=!stage&&r&&!conflict.empty();
    if(warn&&notice.empty())help=tr("Coincide con")+"   "+conflict;
    else if(warn)line("! "+clip(conflict,32),.59f,.864f,.017f,0xffaa83ff,2);
    else if(!stage&&live&&!page.owner&&notice.empty())help="Requiere entrada compatible";
    line(tr(help),.07f,.75f,.020f,warn?0xffaa83ff:gold);
    if(!stage)line(std::string(usingPad?"LB":"F5")+"  "+tr("Buscar")+"       "+(usingPad?"RB":"F8")+"  "+tr("Perfil")+"  "+char('A'+std::max(0,profile)),.07f,.864f,.018f,muted);
    float x=.064f;
    auto hint=[&](const char* key,const char* action,float span){
        drawRect(x,.798f,.034f,.044f,white);
        line(tr(key),x+.017f,.807f,.020f,ink,1,key[0]<0?0:2);
        line(tr(action),x+.039f,.807f,language>=6||language==2?.016f:.019f,white);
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
    if(usingPad&&stage>0&&stage<4)line(u8"View + \u2191    "+tr("Cerrar"),x,.807f,.020f,white);
    else hint(usingPad?"B":"Esc",stage?"Cancelar":"Cerrar",0);
}
}
