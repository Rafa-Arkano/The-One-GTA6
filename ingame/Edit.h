// File edits preserve all unrelated bytes, refuse stale data and save the old file beside it.
inline std::string commit(Action& a,const std::string& value){
    if(!a.src || value.empty() || value.size()>100 || value.find_first_of("\r\n\"'\\;#")!=value.npos)return "Valor no admitido";
    auto& src=*a.src;
    if(a.pos>src.bytes.size() || a.len>src.bytes.size()-a.pos)return "Posicion no valida";
    const auto& path=src.path;
    if(GetFileAttributesW(path.c_str())&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_READONLY))return "Archivo protegido";
    auto matches=[&](){
        std::error_code ec;
        if(std::filesystem::file_size(path,ec)!=src.bytes.size()||ec)return false;
        std::ifstream in(path,std::ios::binary);
        return in&&std::string(std::istreambuf_iterator<char>(in),{})==src.bytes;
    };
    if(!matches())return "Archivo modificado. Vuelve a abrir el menu";
    std::string next=src.bytes;
    std::string replacement=value;
    if(!a.insertName.empty())replacement=a.insertName+"="+value+(src.bytes.find("\r\n")==src.bytes.npos?"\n":"\r\n");
    next.replace(a.pos,a.len,replacement);
    if(next==src.bytes)return "Sin cambios";
    static unsigned serial=0;
    std::wstring prefix=path.wstring()+L".TheOne-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L"-"+std::to_wstring(++serial);
    auto tmp=prefix+L".tmp",backup=prefix+L".bak";
    if(GetFileAttributesW(backup.c_str())!=INVALID_FILE_ATTRIBUTES)return "Ya existe esa copia";
    HANDLE f=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return "No se puede crear el temporal";
    DWORD bytes=0;
    bool ok=WriteFile(f,next.data(),static_cast<DWORD>(next.size()),&bytes,nullptr) && bytes==next.size() && FlushFileBuffers(f);
    CloseHandle(f);
    if(!ok||!matches()||!ReplaceFileW(path.c_str(),tmp.c_str(),backup.c_str(),0,nullptr,nullptr)){
        DeleteFileW(tmp.c_str());return "Error de guardado. Revisa archivo y copia";
    }
    for(auto& page:pages)for(auto& r:page.rows){
        if(r.src==a.src && &r!=&a && (r.pos>a.pos||(!a.len && r.pos==a.pos)))r.pos=r.pos-a.len+replacement.size();
        if(&r==&a && (a.title=="Activar mando"||a.title=="gamepadEnabled"))page.padOff=value=="0"||value=="false";
    }
    if(!a.insertName.empty()){a.pos+=a.insertName.size()+1;a.insertName.clear();a.origin="Config";}
    src.bytes=std::move(next);a.len=value.size();a.value=value;
    a.key=decode(value,a.gamepad);
    if(a.numeric&&value.size()<=3&&value.find_first_not_of("0123456789")==value.npos){int k=atoi(value.c_str());a.key=k<255?k:0;}
    splitChord(a);
    return "Guardado con copia. Puede requerir reinicio";
}
inline bool modifier(int key){return key==VK_CONTROL||key==VK_SHIFT||key==VK_MENU;}
inline std::string symbol(int k,const Action& row){
    if(row.numeric)return pad(k)?"":std::to_string(k);
    auto stem=lower(row.src->path.stem().u8string());
    if(pad(k)){
        bool ker=stem=="settings"&&lower(row.src->path.parent_path().filename().u8string())=="kerosene";
        for(auto b:buttons)if(b.vk==k){
            std::string name=b.label;
            if(name.substr(0,6)=="D-pad ")return (ker?"":"Dpad")+name.substr(6);
            if(name=="View"&&!ker)return "Back";
            if(name=="Menu"&&!ker)return "Start";
            if(ker&&(name=="L3"||name=="R3"))return name.substr(0,1)+"S";
            return name.substr(0,name.find(" /"));
        }
        return "";
    }
    if(k==VK_CONTROL)return "Ctrl";
    if(k==VK_MENU)return "Alt";
    if(k==VK_SHIFT)return "Shift";
    if(k==VK_RETURN && stem=="vicemenu")return "RETURN";
    if(k==VK_BACK && stem=="vicemenu")return "BACK";
    if(k>=VK_NUMPAD0&&k<=VK_NUMPAD9)return "Numpad"+std::to_string(k-VK_NUMPAD0);
    if(k==VK_LBUTTON)return stem=="bindings"?"Mouse1":"LMB";
    if(k==VK_RBUTTON)return stem=="bindings"?"Mouse2":"RMB";
    if(k==VK_MBUTTON)return stem=="bindings"?"Mouse3":"MMB";
    if(k==VK_XBUTTON1)return "Mouse4";
    if(k==VK_XBUTTON2)return "Mouse5";
    if(k==VK_PRIOR)return "PageUp";
    if(k==VK_NEXT)return "PageDown";
    if(k==VK_END)return "End";
    if(k==VK_HOME)return "Home";
    if(k==VK_DELETE)return "Delete";
    if(k==VK_CAPITAL)return "CapsLock";
    if(k==VK_ADD)return "NumpadAdd";
    if(k==VK_SUBTRACT)return "NumpadSub";
    if(k==VK_DIVIDE)return "NumpadDiv";
    if(k==VK_MULTIPLY)return "NumpadMul";
    std::string value=label(k);
    if(value.substr(0,3)=="VK "){
        if(stem=="ostimgta"){char hex[10];sprintf_s(hex,"0x%02X",k);return hex;}
        return "";
    }
    return value;
}
inline std::vector<int> capture;
inline std::string proposed;
inline int option=0;
inline bool configInput(Action& row,const Keys& now,const Keys& last,int console,int reload){
    if(!row.src)return false;
    auto hit=[&](int k){return now[k]&&!last[k];};
    if(stage==5 && !row.options.empty()){
        int count=static_cast<int>(row.options.size());
        option=(option+count+(hit(VK_RIGHT)||hit(VK_GAMEPAD_DPAD_RIGHT))-(hit(VK_LEFT)||hit(VK_GAMEPAD_DPAD_LEFT)))%count;
        proposed=row.options[option];
        if(hit(VK_RETURN)||hit(VK_GAMEPAD_A))stage=4;
        return true;
    }
    if(stage==4){
        if(hit(VK_RETURN)||hit(VK_GAMEPAD_A)){
            try{notice=commit(row,proposed);}catch(const std::exception&){notice="Error de archivo";}
            stage=0;
        }
        return true;
    }
    if(stage!=3)return false;
    for(int k=1;k<255;k++){
        if(!hit(k)||pad(k)!=row.gamepad||k==console||k==reload||k==VK_ESCAPE||
           (k>=VK_LSHIFT&&k<=VK_RMENU)||k==VK_LWIN||k==VK_RWIN)continue;
        if(std::find(capture.begin(),capture.end(),k)!=capture.end())continue;
        if(capture.size()>=(row.gamepad?2u:4u) || (row.numeric&&!capture.empty()) ||
           (!row.gamepad&&!modifier(k)&&std::any_of(capture.begin(),capture.end(),[](int key){return !modifier(key);}))){
            notice="Combinacion no valida";stage=0;return true;
        }
        if(symbol(k,row).empty()){notice="Formato no compatible";stage=0;return true;}
        capture.push_back(k);
    }
    if(capture.empty()||std::any_of(capture.begin(),capture.end(),[&](int k){return now[k]!=0;}))return true;
    if(row.gamepad)std::stable_partition(capture.begin(),capture.end(),[](int k){return k==VK_GAMEPAD_LEFT_SHOULDER||k==VK_GAMEPAD_RIGHT_SHOULDER||k==VK_GAMEPAD_LEFT_TRIGGER||k==VK_GAMEPAD_RIGHT_TRIGGER;});
    else std::stable_partition(capture.begin(),capture.end(),modifier);
    proposed.clear();
    for(int key:capture){if(!proposed.empty())proposed+="+";proposed+=symbol(key,row);}
    if(row.origin=="Lua" && capture.size()>1){stage=0;notice="El atajo Lua requiere una tecla";return true;}
    stage=4;return true;
}
