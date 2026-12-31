#include "FixedKeys.h"
// Read printable prompts as hints only. Never load a plugin or treat text as code.
inline void prompt(Page& out,std::string s){
    if(s.size()<5 || s.size()>180 || out.rows.size()>=96)return;
    if(s.find_first_of("%{}\\<>")!=s.npos || s.find("://")!=s.npos)return;
    auto l=lower(s);
    std::string input,title;
    bool controller=false;bool explicitKey=false;
    if(l.rfind("hold ",0)==0){s="Press "+s.substr(5);l=lower(s);}
    if(l.rfind("press ",0)==0 || l.rfind("pulsa ",0)==0){
        explicitKey=true;auto sep=l.find(" to ",6);size_t skip=4;
        if(sep==l.npos){sep=l.find(" para ",6);skip=6;}
        if(sep==l.npos || sep>26)return;
        input=trim(s.substr(6,sep-6));title=trim(s.substr(sep+skip));
    }else if(s.front()=='['){
        auto end=s.find(']');
        if(end==s.npos || end>22)return;
        if(end+1>=s.size() || s[end+1]!=' ')return;explicitKey=true;input=s.substr(1,end-1);title=trim(s.substr(end+1));
    }else{
        auto sep=s.find(": ");
        size_t gap=2;
        if(sep==s.npos){sep=s.find(" - ");gap=3;}
        if(sep==s.npos || sep>42)return;
        input=trim(s.substr(0,sep));title=trim(s.substr(sep+gap));
        if(!decode(input,false) && !decode(input,true))std::swap(input,title);
        if(input.size()<2 || title.empty() || title.find_first_of("[]+/")!=title.npos || title.front()<'A' || title.front()>'Z')return;
        if(!((input[0]=='F'&&input[1]>='0'&&input[1]<='9')||input=="Enter"||input=="Space"||input=="Tab"||input=="Backspace"))return;
    }
    if(input.size()>2 && input.front()=='[' && input.back()==']')input=input.substr(1,input.size()-2);
    if(explicitKey && input.size()==1 && (input[0]<'A'||input[0]>'Z'))return;
    if(title.size()<3||title.size()>64||title.find_first_of("=|@;")!=title.npos)return;
    if(lower(input).rfind("controller ",0)==0){controller=true;input.erase(0,11);}
    if(lower(input).rfind("pad ",0)==0){controller=true;input.erase(0,4);}
    if(lower(input).rfind("gamepad ",0)==0){controller=true;input.erase(0,8);}
    if(!controller && input.size()>1 && !decode(input,false) && decode(input,true))controller=true;
    if(explicitKey&&input.find('+')!=input.npos){
        Action hint{title,input,"Indicio DLL/ASI",0,controller};
        if(input.back()=='+')return;
        if(!controller){
            auto first=trim(input.substr(0,input.find('+')));
            if(!decode(first,false)&&decode(first,true))hint.gamepad=true;
        }
        if(!splitChord(hint)||hint.chord.size()>4)return;
        add(out,hint);return;
    }
    int k=decode(input,controller);
    if(!k || (input.size()==1 && !controller && (input=="A"||input=="B"||input=="X"||input=="Y")))return;
    if(title.back()=='.')title.pop_back();
    if(auto period=title.find(". ");period!=title.npos)title.resize(period);
    add(out,{title,input,"Indicio DLL/ASI",k,controller});
}
inline void embeddedField(Page& p,const std::string& field){
    if(field.size()<5 || field.size()>60 || field.back()!='=')return;
    std::string key=field.substr(0,field.size()-1),lc=lower(key);
    if(key.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789")!=key.npos)return;
    bool padField=lc.rfind("gamepadbind",0)==0||lc=="gamepadmenuchord"||lc=="gamepadendscenebind"||ends(lc,"_pad");
    if(!padField && !ends(lc,"_key") && lc.rfind("hotkey",0)!=0)return;
    add(p,{key,"No declarado","Campo DLL/ASI",0,padField});
}
inline void binaryHints(Page& p,const std::filesystem::path& path){
    namespace fs=std::filesystem;
    struct Cached {fs::file_time_type stamp;uintmax_t size=0;Page found;};
    static std::map<fs::path,Cached> cache;
    std::error_code ec;
    auto size=fs::file_size(path,ec);
    if(ec||size<64||size>64*1024*1024)return;
    auto stamp=fs::last_write_time(path,ec);if(ec)return;
    auto& entry=cache[path];
    if(entry.size!=size || entry.stamp!=stamp){
        std::ifstream in(path,std::ios::binary);
        if(!in || in.get()!='M' || in.get()!='Z')return;
        entry={stamp,size,{}};
        std::array<char,16384> buf{};
        std::string run,wide,odd;char previous=0;
        auto consume=[&](std::string& str,int c){
            if(c>=32&&c<=126){if(str.size()<=180)str.push_back(static_cast<char>(c));}
            else{
                if(str.size()>=5 && str.size()<=180 && (str[0]=='[' || str.find(": ")!=str.npos || str[0]=='P'||str[0]=='p'||str[0]=='H'||str[0]=='h'||str.find(" - ")!=str.npos))prompt(entry.found,str);
                if(c==0 && str.size()>=5 && str.back()=='=')embeddedField(entry.found,str);
                str.clear();
            }
        };
        while(in && entry.found.rows.size()<96){
            in.read(buf.data(),buf.size());
            const int n=static_cast<int>(in.gcount());
            for(int i=0;i<n;++i){
                consume(run,buf[i]);
                consume(i%2?wide:odd,buf[i]==0?previous:0);previous=buf[i];
            }
        }
        consume(run,0);consume(wide,0);consume(odd,0);
        fixedKeys(entry.found,in,static_cast<size_t>(size));
    }
    for(auto& hint:entry.found.rows){
        if(!hint.key&&hint.chord.empty()){
            bool exists=false;
            for(auto& row:p.rows)if(row.src && row.src->bytes.find(hint.title+"=")!=std::string::npos){exists=true;break;}
            if(!exists)add(p,hint);
            continue;
        }
        if(std::none_of(p.rows.begin(),p.rows.end(),[&](const Action& row){
            return row.gamepad==hint.gamepad && ((hint.origin!="VK DLL/ASI"&&lower(row.title)==lower(hint.title))||(hint.key&&row.key==hint.key)||(!hint.chord.empty()&&hint.chord==row.chord));
        }))add(p,hint);
    }
}
