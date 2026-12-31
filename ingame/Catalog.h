// Included inside namespace one. Only read data files; never load a discovered plugin.
struct Source {std::filesystem::path path;std::string bytes;};
struct Action {
    std::string title,value,origin;int key;bool gamepad;
    std::shared_ptr<Source> src;
    size_t pos=0,len=0;
    bool numeric=false;std::string insertName;std::vector<std::string> options;std::vector<int> chord;
};
struct Page {std::string name;HMODULE owner=nullptr;std::vector<Action> rows;bool padOff=false;Plugin pending;};
inline std::vector<Page> pages;
inline std::string lower(std::string s){
    for(char& c:s)if(c>='A'&&c<='Z')c+='a'-'A';
    return s;
}
inline std::string trim(std::string s){
    auto a=s.find_first_not_of(" \t\r\n");
    return a==s.npos?"":s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);
}
inline std::string clip(std::string s,size_t limit){
    for(char& c:s)if(static_cast<unsigned char>(c)<32)c=' ';
    if(s.size()<=limit)return s;
    while(limit && (s[limit]&0xc0)==0x80)--limit;
    return s.substr(0,limit)+"...";
}
inline bool ends(const std::string& s,const std::string& suffix){
    return s.size()>=suffix.size() && s.compare(s.size()-suffix.size(),suffix.size(),suffix)==0;
}
inline int decode(std::string s,bool controllerKey){
    s=lower(trim(s));
    if(s.substr(0,3)=="vk_")s.erase(0,3);
    if(controllerKey){
        static const std::map<std::string,int> names={
            {"a",VK_GAMEPAD_A},{"b",VK_GAMEPAD_B},{"x",VK_GAMEPAD_X},{"y",VK_GAMEPAD_Y},
            {"cross",VK_GAMEPAD_A},{"circle",VK_GAMEPAD_B},{"square",VK_GAMEPAD_X},{"triangle",VK_GAMEPAD_Y},
            {"lb",VK_GAMEPAD_LEFT_SHOULDER},{"rb",VK_GAMEPAD_RIGHT_SHOULDER},{"lt",VK_GAMEPAD_LEFT_TRIGGER},{"rt",VK_GAMEPAD_RIGHT_TRIGGER},
            {"l3",VK_GAMEPAD_LEFT_THUMBSTICK_BUTTON},{"r3",VK_GAMEPAD_RIGHT_THUMBSTICK_BUTTON},
            {"ls",VK_GAMEPAD_LEFT_THUMBSTICK_BUTTON},{"rs",VK_GAMEPAD_RIGHT_THUMBSTICK_BUTTON},
            {"menu",VK_GAMEPAD_MENU},{"start",VK_GAMEPAD_MENU},{"view",VK_GAMEPAD_VIEW},{"back",VK_GAMEPAD_VIEW},
            {"up",VK_GAMEPAD_DPAD_UP},{"down",VK_GAMEPAD_DPAD_DOWN},{"left",VK_GAMEPAD_DPAD_LEFT},{"right",VK_GAMEPAD_DPAD_RIGHT}};
        if(s.rfind("xinput_gamepad_",0)==0)s.erase(0,15);
        if(s.rfind("gamepad_",0)==0)s.erase(0,8);
        if(s=="left_shoulder")s="lb";if(s=="right_shoulder")s="rb";
        if(s=="left_thumb")s="l3";if(s=="right_thumb")s="r3";
        if(s.substr(0,4)=="dpad")s=trim(s.substr(4));
        if(!s.empty()&&(s.front()=='_'||s.front()=='-'))s.erase(0,1);
        if(s=="l1")return VK_GAMEPAD_LEFT_SHOULDER;if(s=="r1")return VK_GAMEPAD_RIGHT_SHOULDER;
        if(s=="l2")return VK_GAMEPAD_LEFT_TRIGGER;if(s=="r2")return VK_GAMEPAD_RIGHT_TRIGGER;
        auto it=names.find(s);return it==names.end()?0:it->second;
    }
    if(s=="control")return VK_CONTROL;
    if(s=="ctrl")return VK_CONTROL;if(s=="alt")return VK_MENU;if(s=="shift")return VK_SHIFT;
    if(s.size()==1 && (s[0]>='a'&&s[0]<='z'))return s[0]-'a'+'A';
    if(s.size()==1 && s[0]>='0'&&s[0]<='9')return s[0];
    if(s.size()==7 && s.substr(0,6)=="numpad" && s[6]>='0'&&s[6]<='9')return VK_NUMPAD0+s[6]-'0';
    if(s.size()>=2 && s.size()<=3 && s[0]=='f' && s.find_first_not_of("0123456789",1)==s.npos){
        int n=atoi(s.c_str()+1);if(n>=1&&n<=24)return VK_F1+n-1;
    }
    if(s.size()==4 && s.substr(0,2)=="0x" && s.find_first_not_of("0123456789abcdef",2)==s.npos)return static_cast<int>(strtol(s.c_str(),nullptr,16));
    static const std::map<std::string,int> names={
        {"up",VK_UP},{"down",VK_DOWN},{"left",VK_LEFT},{"right",VK_RIGHT},{"return",VK_RETURN},{"enter",VK_RETURN},
        {"back",VK_BACK},{"backspace",VK_BACK},{"home",VK_HOME},{"end",VK_END},{"tab",VK_TAB},{"space",VK_SPACE},
        {"ins",VK_INSERT},{"del",VK_DELETE},{"pgup",VK_PRIOR},{"pgdn",VK_NEXT},{"page up",VK_PRIOR},{"page down",VK_NEXT},
        {"numpadadd",VK_ADD},{"numpadsub",VK_SUBTRACT},{"add",VK_ADD},{"subtract",VK_SUBTRACT},
        {"insert",VK_INSERT},{"delete",VK_DELETE},{"pageup",VK_PRIOR},{"pagedown",VK_NEXT},{"capslock",VK_CAPITAL},
        {"multiply",VK_MULTIPLY},{"divide",VK_DIVIDE},{"numpadmul",VK_MULTIPLY},{"numpaddiv",VK_DIVIDE},
        {"oem_1",VK_OEM_1},{"oem_2",VK_OEM_2},{"oem_7",VK_OEM_7},{"oem_minus",VK_OEM_MINUS},
        {"oem_comma",VK_OEM_COMMA},{"oem_period",VK_OEM_PERIOD},{"lmb",VK_LBUTTON},{"rmb",VK_RBUTTON},{"mmb",VK_MBUTTON}};
    auto it=names.find(s);return it==names.end()?0:it->second;
}
inline bool splitChord(Action& row){
    row.chord.clear();
    if(row.key||row.value.empty()||row.value.back()=='+'||row.value.find('+')==row.value.npos)return false;
    std::istringstream parts(row.value);std::string part;
    while(std::getline(parts,part,'+')){
        int k=decode(part,row.gamepad);
        if(!k||pad(k)!=row.gamepad||std::find(row.chord.begin(),row.chord.end(),k)!=row.chord.end()){
            row.chord.clear();return false;
        }
        row.chord.push_back(k);
    }
    return row.chord.size()>1;
}
inline void add(Page& p,Action a){
    if(a.title.empty() || a.title.size()>180 || a.value.size()>100)return;
    for(auto& r:p.rows)if(r.gamepad==a.gamepad && lower(r.title)==lower(a.title) && r.value==a.value)return;
    if(p.rows.size()<1024)p.rows.push_back(a);
}
inline void config(Page& p,std::string section,std::string name,std::string val,bool visf,bool bindings){
    std::string k=lower(name),v=lower(val),s=lower(section);
    if(k=="pad_input" || k=="gamepadenabled"){
        if(v=="0"||v=="false")p.padOff=true;
        if((lower(p.name)=="kerosene.asi"&&k=="pad_input")||(lower(p.name)=="ostimgta.asi"&&k=="gamepadenabled")){
            Action toggle{"Activar mando",val,"Config",0,true};
            toggle.options=k=="pad_input"?std::vector<std::string>{"1","0"}:std::vector<std::string>{"true","false"};
            add(p,toggle);
        }
        return;
    }
    if(k=="gamepadinverty"||k=="gamepadsticksensitivity"||k=="gamepaddeadzone")return;
    if(k.find("max_hotkeys")!=k.npos||k.empty()||val.empty()||k=="preset"||k=="controller_swap_modifiers"||v=="true"||v=="false")return;
    for(auto word:{"secret","token","license","password","api_key","apikey","private","sensitivity","enabled","timeout","window","deadzone","delay","showkeyhints"})
        if((s+"/"+k).find(word)!=s.npos)return;
    bool gamepad=s=="gamepad"||s=="controller"||s=="pad"||k.substr(0,4)=="pad_"||ends(k,"_pad")||ends(k,"button")||k.substr(0,7)=="gamepad";
    bool group=s=="keys"||s=="hotkeys"||s=="keyboard"||s=="bindings"||s=="keybinds"||s=="controls"||s=="shortcuts";
    if(!gamepad && !group && !visf && !bindings && !ends(k,"key") && k.substr(0,3)!="key" && k.find("hotkey")==k.npos)return;
    if(bindings && !group && (v=="1"||v=="0"||v=="on"||v=="off"||v=="tap"||v=="auto"||v.find('.')!=v.npos))return;
    if(ends(k,"_key")||ends(k,"_pad"))name.resize(name.size()-4);
    if(k.substr(0,4)=="pad_")name.erase(0,4);
    if(k.substr(0,3)=="key"&&name.size()>3 && name[3]>='A' && name[3]<='Z')name.erase(0,3);
    std::replace(name.begin(),name.end(),'_',' ');
    if(name=="open"||name=="menu"||name=="MenuStart")name="Abrir menu";
    if(name=="up")name="Arriba";
    if(name=="down")name="Abajo";
    if(name=="select")name="Seleccionar";
    if(name=="back")name="Volver";
    if(v=="none")val="Sin asignar";
    if(v=="auto")val=(lower(p.name)=="kerosene.asi" && k=="menu_pad")?"RB + Left (Auto)":"Auto";
    add(p,{name,val,"Config",decode(val,gamepad),gamepad});
}
inline void readSettings(Page& p,const std::filesystem::path& path){
    std::ifstream fileIn(path,std::ios::binary);
    auto src=std::make_shared<Source>();src->path=path;
    src->bytes.assign(std::istreambuf_iterator<char>(fileIn),{});
    if(src->bytes.find('\0')!=std::string::npos)return;
    std::istringstream in(src->bytes);
    size_t cursor=0;
    std::string line,section;
    auto stem=lower(path.stem().u8string());
    bool lua=lower(path.extension().u8string())==".lua";
    while(std::getline(in,line)){
        size_t start=cursor;cursor+=line.size()+1;
        if(line.size()>4096)continue;
        if(line.substr(0,3)=="\xef\xbb\xbf")line.erase(0,3);
        line=trim(line);
        if(line.empty()||line[0]=='#'||line[0]==';')continue;
        if(lua){
            if(line.substr(0,10)!="vh.hotkey(")continue;
            auto a=line.find_first_of("\"'",10);if(a==line.npos)continue;
            auto b=line.find(line[a],a+1);if(b==line.npos)continue;
            auto comma=line.find(',',b);if(comma==line.npos)continue;
            auto name=trim(line.substr(comma+1));name=name.substr(0,name.find_first_of(" (,)"));
            if(name=="function")name=line.find("menu:open()")!=line.npos?"Abrir menu":"Atajo Lua";
            auto val=line.substr(a+1,b-a-1);
            const size_t leading=src->bytes.find(line,start);
            if(leading!=std::string::npos && val.find_first_of("\\\"'")==val.npos)
                add(p,{name,val,"Lua",decode(val,false),false,src,leading+a+1,val.size()});
            continue;
        }
        if(line[0]=='['){auto end=line.find(']');if(end!=line.npos)section=trim(line.substr(1,end-1));continue;}
        auto eq=line.find('=');if(eq==line.npos)continue;
        auto name=trim(line.substr(0,eq)),val=trim(line.substr(eq+1));
        val=trim(val.substr(0,std::min(val.find(" ;"),val.find(" #"))));
        if(val.size()>=2 && (val.front()=='"'||val.front()==39) && val.front()==val.back())val=val.substr(1,val.size()-2);
        auto before=p.rows.size();
        config(p,section,name,val,stem=="intimacy-keys",stem=="bindings"||stem=="hotkeys"||stem=="keybinds"||stem=="keys");
        if(p.rows.size()>before && !ends(stem,".theone") && val.find_first_of("{}[]\\\"'")==val.npos){
            size_t where=src->bytes.find('=',start);
            if(where==std::string::npos)continue;
            where=src->bytes.find(val,where+1);
            if(where==std::string::npos || where+val.size()>cursor)continue;
            auto& row=p.rows.back();
            row.src=src;row.pos=where;row.len=val.size();
            if(lower(p.name)=="ostimgta.asi" && lower(name).rfind("gamepad",0)==0)row.title=name;
            row.numeric=lower(path.extension().u8string())==".toml" && where>0 && src->bytes[where-1]!='"' && src->bytes[where-1]!=39;
        }
    }
}
struct ClaimRow {HMODULE module;Action action;};
inline std::map<int,ClaimRow> claims;
inline void claim(int id,HMODULE mod,const std::string& owner,const std::string& title,const std::vector<int>& keys){
    if(keys.empty()||!mod||std::any_of(keys.begin(),keys.end(),[](int k){return k<1||k>254;}))return;
    std::lock_guard<std::recursive_mutex> l(gate);
    if(!find(mod))return;
    std::string value;
    for(int k:keys){if(!value.empty())value+="+";value+=label(k);}
    Action row{title=="(no label)"?owner:title,value,"Declarado",keys.size()==1?keys.front():0,pad(keys.front())};
    if(keys.size()>1)row.chord=keys;
    claims[id]={mod,row};
}
inline void release(int id,HMODULE mod=nullptr){
    std::lock_guard<std::recursive_mutex> l(gate);
    if(!mod){claims.erase(id);return;}
    for(auto it=claims.begin();it!=claims.end();)if(it->second.module==mod)it=claims.erase(it);else ++it;
}
// Simple JSON scalars only. Never interpret script or config text as code.
struct Reader {
    const std::string& data;Page& page;std::shared_ptr<Source> src;size_t pos=0;
    char peek(){pos=data.find_first_not_of(" \t\r\n",pos);return pos==data.npos?0:data[pos];}
    bool quoted(std::string& token){
        if(peek()!='"')return false;
        size_t start=++pos;
        while(pos<data.size()){
            char c=data[pos++];
            if(c=='\\'){if(pos==data.size())return false;++pos;}
            else if(c=='"'){token=data.substr(start,pos-start-1);return true;}
        }
        return false;
    }
    bool parse(std::string section,std::string name,int depth){
        if(depth>32)return false;
        char c=peek();
        if(!c)return false;
        if(c=='{'||c=='['){
            ++pos;char end=c=='{'?'}':']';
            if(peek()==end){++pos;return true;}
            if(c=='{' && !name.empty())section=name;
            for(;;){
                std::string child=name;
                if(c=='{'){
                    if(!quoted(child)||peek()!=':')return false;
                    ++pos;
                }
                if(!parse(section,child,depth+1))return false;
                char next=peek();if(!next)return false;++pos;
                if(next==end)return true;
                if(next!=',')return false;
            }
        }
        size_t offset=pos;
        std::string value;
        if(c=='"'){if(!quoted(value))return false;}
        else{
            size_t start=pos;pos=data.find_first_of(",}] \t\r\n",pos);
            if(pos==data.npos)return false;
            value=data.substr(start,pos-start);
            if(value=="null"||value=="true"||value=="false")return true;
            if(value.empty()||value.find_first_not_of("0123456789+-.eE")!=value.npos)return false;
        }
        auto before=page.rows.size();
        if(value.find('\\')==value.npos)config(page,section,name,value,false,false);
        if(page.rows.size()>before){
            auto& row=page.rows.back();row.src=src;row.numeric=c!='"';
            row.pos=offset+(c=='"');row.len=value.size();
        }
        return true;
    }
};
inline void readJson(Page& p,const std::filesystem::path& path){
    std::ifstream in(path,std::ios::binary);
    std::string data((std::istreambuf_iterator<char>(in)),{});
    auto src=std::make_shared<Source>();src->path=path;src->bytes=std::move(data);
    Reader r{src->bytes,p,src};if(src->bytes.substr(0,3)=="\xef\xbb\xbf")r.pos=3;if(!r.parse("","",0)||r.peek())p.rows.clear();
}
#include "Hints.h"
inline void scan(){
    namespace fs=std::filesystem;
    pages.clear();
    std::map<std::string,Page> index;
    auto get=[&](std::string name)->Page&{
        auto& p=index[lower(name)];if(p.name.empty())p.name=name;return p;
    };
    for(auto& entry:plugins){
        auto name=text(entry.second.name);
        auto& p=get(name);p.owner=entry.first;
    }
    std::vector<fs::path> files,binaries;
    auto root=fs::path(vhDir());
    std::error_code ec;
    for(fs::recursive_directory_iterator it(root,fs::directory_options::skip_permission_denied,ec),end;it!=end&&!ec;it.increment(ec)){
        auto path=it->path();
        auto name=lower(path.filename().u8string());
        if(GetFileAttributesW(path.c_str())&FILE_ATTRIBUTE_REPARSE_POINT){it.disable_recursion_pending();continue;}
        if(it->is_directory(ec)){
            if(it.depth()>=8 || name=="locales"||name=="themes"||name=="packs"||name=="animations"||name=="backups"||name=="cache"||name==".git")it.disable_recursion_pending();
            continue;
        }
        if(name=="theone.ini"||name=="vicehook.dll"||name=="vicehook.ini")continue;
        auto ext=lower(path.extension().u8string());
        if(ext==".asi"||ext==".dll"){
            auto& page=get(path.filename().u8string());
            if(!page.owner && name.find_first_of("[]\r\n")==name.npos){
                page.pending.name=path.filename().wstring();readRules(page.pending);
            }
            binaries.push_back(path);continue;
        }
        if(ext==".js"||ext==".luau"){get(path.filename().u8string());continue;}
        if((ext==".ini"||ext==".toml"||ext==".cfg"||ext==".lua"||ext==".json") && it->file_size(ec)<=2097152)files.push_back(path);
    }
    if(lower(root.filename().u8string())=="mods"){
        for(auto name:{"intimacy-keys.ini","bindings.ini"}){
            auto path=root.parent_path()/name;
            if(fs::is_regular_file(path,ec) && !(GetFileAttributesW(path.c_str())&FILE_ATTRIBUTE_REPARSE_POINT) && fs::file_size(path,ec)<=2097152)files.push_back(path);
        }
    }
    std::sort(files.begin(),files.end());
    for(auto& path:files){
        auto ext=lower(path.extension().u8string()),stem=path.stem().u8string(),id=lower(stem);
        if(ext==".json" && (id=="manifest" || ends(id,"_dump") || id=="store" || id=="pack"))continue;
        if(id=="settings"||id=="config"||id=="keys"||id=="controls"||id=="keybinds"||id=="hotkeys"||id=="manifest"||ext==".lua")stem=path.parent_path().filename().u8string();
        if(ext==".lua" && (path.parent_path()==root||lower(path.parent_path().filename().u8string())=="scripts"))stem=path.filename().u8string();
        if(id=="intimacy-keys")stem="bbc_mods.dll";
        if(id=="bindings"&&path.parent_path()==root.parent_path())stem="VODKA";
        if(ends(lower(stem),".theone"))stem.resize(stem.size()-7);
        if(index.count(lower(stem)+".asi"))stem+=".asi";
        else if(index.count(lower(stem)+".dll"))stem+=".dll";
        Page temp;temp.name=stem;
        if(ext==".json")readJson(temp,path);else readSettings(temp,path);
        if(temp.rows.empty() && id!="manifest" && ext!=".lua")continue;
        auto& dest=get(stem);dest.padOff|=temp.padOff;
        for(auto& row:temp.rows)add(dest,row);
    }
    if(index.count("homestead.dll")){
        auto& home=index.at("homestead.dll");
        wchar_t env[1024]={};
        auto n=GetEnvironmentVariableW(L"LARP_DATA_DIR",env,1024);
        auto profile=(n && n<1024?fs::path(env):root.parent_path()/"perfil")/"homestead-settings.tsv";
        if(fs::is_regular_file(profile,ec) && !(GetFileAttributesW(profile.c_str())&FILE_ATTRIBUTE_REPARSE_POINT) && fs::file_size(profile,ec)<65536){
            std::ifstream in(profile);
            std::string header;
            unsigned a,b,c,mask,key;
            if(std::getline(in,header) && header=="# homestead settings 2" && (in>>a>>b>>c>>mask>>key)){
                if((key>='A'&&key<='Z')||(key>='0'&&key<='9'))add(home,{"Abrir menu",label(key),"Perfil",static_cast<int>(key),false});
                add(home,{"Abrir menu",mask?"Combinacion #"+std::to_string(mask):"Sin asignar","Perfil",0,true});
            }
        }
        if(fs::exists(root/"Homestead"/"MANIFEST.txt",ec)){std::ifstream version(root/"Homestead"/"MANIFEST.txt");std::string line;std::getline(version,line);if(line.substr(0,16)=="Homestead 0.5.2 ")
        for(auto pair:std::vector<std::pair<std::string,int>>{{"Seleccionar",VK_RETURN},{"Volver",VK_BACK},{"Siguiente icono",VK_TAB},{"Pestana anterior",'Q'},{"Pestana siguiente",'E'},{"Seleccionar",VK_GAMEPAD_A},{"Volver",VK_GAMEPAD_B},{"Pestana anterior",VK_GAMEPAD_LEFT_SHOULDER},{"Pestana siguiente",VK_GAMEPAD_RIGHT_SHOULDER}})
            add(home,{pair.first,label(pair.second),"Guia 0.5.2",pair.second,pad(pair.second)});
    }
    }
    for(auto& c:claims){
        auto& a=c.second;
        if(!plugins.count(a.module))continue;
        auto& dest=get(text(plugins.at(a.module).name));
        dest.rows.erase(std::remove_if(dest.rows.begin(),dest.rows.end(),[&](const Action& row){
            return row.origin=="Config" && row.gamepad==a.action.gamepad && lower(row.title)==lower(a.action.title);
        }),dest.rows.end());
        add(dest,a.action);
    }
    for(auto& path:binaries)binaryHints(get(path.filename().u8string()),path);
    for(auto& pair:index)for(auto& row:pair.second.rows){
        if(row.chord.empty())splitChord(row);
    }
    if(index.count("ostimgta.asi")){
        auto& os=index.at("ostimgta.asi");
        std::shared_ptr<Source> ini;
        for(auto& r:os.rows)if(r.src && lower(r.src->path.filename().u8string())=="ostimgta.ini")ini=r.src;
        if(ini){
            auto section=ini->bytes.find("[Gamepad]");
            auto start=section==std::string::npos?section:ini->bytes.find('\n',section);
            for(auto& r:os.rows){
                if(r.origin=="Campo DLL/ASI" && start!=std::string::npos && ini->bytes.find(r.title)==std::string::npos){
                    r.insertName=r.title;r.src=ini;r.pos=start+1;
                }
                if(r.title=="gamepadMenuChord")r.options={"LB+RB","LB+DPAD_DOWN","LB+BACK","L3+R3"};
                if(r.title=="gamepadEndSceneBind")r.options={"LB+B_OR_BACK","LB+B","RB+B","HOLD_BACK","L3+B","NONE"};
                if(r.title=="gamepadBindSpeed")r.options={"DPAD+TRIGGERS","TRIGGERS","DPAD","BUMPERS","NONE"};
                else if(r.title.rfind("gamepadBind",0)==0)r.options={"DPAD_UP","DPAD_DOWN","DPAD_LEFT","DPAD_RIGHT","A","B","X","Y","LB","RB","LT","RT","L3","R3","BACK","NONE"};
            }
        }
    }
    for(auto& pair:index){
        auto& page=pair.second;
        if(page.owner||!page.pending.name.empty()){
            auto& p=page.owner?plugins.at(page.owner):page.pending;
            for(int k=1;k<255;k++){
                if(!p.physical[k] && (!p.queries[k] || p.queryCount>48 || p.logical[k]))continue;
                if(std::none_of(page.rows.begin(),page.rows.end(),[&](const Action& row){return row.key==k;}))
                    add(page,{p.physical[k]?"Regla guardada":"Consulta sin nombre",label(k),p.physical[k]?"The One":"Consulta",k,pad(k)});
            }
        }
        pages.push_back(std::move(page));
    }
    std::stable_sort(pages.begin(),pages.end(),[](const Page& a,const Page& b){return (a.owner!=nullptr)>(b.owner!=nullptr);});
}
