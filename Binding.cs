using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Collections.Generic;
using System.Text.RegularExpressions;

class Binding {
    public string FileName, Mod, Action, Value;
    public bool Pad;
    int start;
    string source,format;
    static readonly UTF8Encoding Utf8=new UTF8Encoding(false,true);
    static bool Is(string text,string pattern){return Regex.IsMatch(text,pattern,RegexOptions.IgnoreCase|RegexOptions.CultureInvariant);}
    static Binding Candidate(string path,string source,string section,string key,string value,int offset,string format,bool manual){
        string file=Path.GetFileNameWithoutExtension(path);
        string name=Is(file,@"^(settings|config|keys|controls|bindings|keybinds|hotkeys)$")?Path.GetFileName(Path.GetDirectoryName(path)):file;
        string action=section.Length==0?key:section+" / "+key;
        if(Is(action,@"password|secret|token|apikey|api_key|privatekey|license|credential|authkey") || value.Length>100) return null;
        bool pad=Is(action,@"gamepad|controller|joystick|(^|[ ./_-])pad([ ./_-]|$)|button|xinput") && !Is(action,"mouse");
        bool known=Is(file,"^intimacy-keys$") && !Is(key,"^(preset|controller_swap_modifiers)$");
        if(Is(file,"^bindings$") && File.Exists(Path.Combine(Path.GetDirectoryName(path),"vodka.exe"))){
            name="VODKA";
            known=Is(key,@"^(Headlights|QuickThrow|SwitchShoulder|Dive|VehicleAim|Horn|Handbrake|AircraftYawLeft|AircraftYawRight|AircraftPitchForward|AircraftPitchBack|AircraftGear|Focus|RightStickMouse|Move(Up|Down|Left|Right)|Sprint|[RL][TBS]|[ABXY]|Menu|View|(Dpad|Look)(Up|Down|Left|Right))$");
            if(!manual && !known) return null;
        }
        if(Is(file,"^intimacy-keys$")) name="VISF";
        if(!manual && !known){
            if(Is(file,"^intimacy-keys$") || (name=="Kerosene" && file=="settings" && !Is(key,@"_(key|pad)$")))return null;
            if(Is(action,@"enabled|sensitivity|deadzone|invert|delay|timeout|window|pad_input|swap_modifiers|showkeyhints|preset|speedfactor")) return null;
            if(!pad && !Is(section,@"(^|[ ./_-])(keys?|keyboard|keybinds?|hotkeys?|bindings?|controls|shortcuts|mouse)([ ./_-]|$)") &&
               !Is(key,@"hotkey|keybind|keyboard|shortcut|^key|key\d*$|^bind|_bind$") &&
               !Is(file,@"(^|[-_.])(bindings|keys|keybinds|hotkeys|controls)$")) return null;
        }
        return new Binding{FileName=path,Mod=name,Action=action,Value=value,Pad=pad,source=source,start=offset,format=format};
    }
    public static List<Binding> Read(string path,bool manual){
        if((File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0 || new FileInfo(path).Length>2097152) throw new InvalidDataException("Archivo omitido por tamaño o enlace.");
        string source=Utf8.GetString(File.ReadAllBytes(path));
        if(source.Contains('\0'))throw new InvalidDataException("Se necesita UTF-8.");
        var result=new List<Binding>();
        if(Is(path,@"\.json$")){
            if(!manual && !Is(path,@"(keys|bindings|controls)\.json$") && !Is(source,@"key|button|pad|controller|joystick|bind|shortcut|xinput|controls|mouse"))return result;
            var reader=new Json{path=path,source=source,manual=manual,rows=result};
            reader.Parse("","",0);
            if(reader.Next()!="")throw new InvalidDataException();
            return result;
        }
        string section="";
        bool toml=Is(path,@"\.toml$");
        if(toml && (source.Contains("\"\"\"") || source.Contains(new string((char)39,3)))) throw new InvalidDataException("TOML multilínea.");
        foreach(Match line in Regex.Matches(source,@"(?m)^[^\r\n]+")){
            string s=line.Value.TrimStart('\uFEFF',' ','\t');
            if(s.StartsWith("[") && s.Contains("]")){section=s.Split(']')[0].TrimStart('[');continue;}
            Match m=Regex.Match(s,@"^([\w. -]+?)\s*=\s*(.+)$");
            if(!m.Success)continue;
            string val=Regex.Split(m.Groups[2].Value,@"\s+[;#]")[0].TrimEnd();
            int pos=line.Index+line.Length-s.Length+m.Groups[2].Index;
            string fmt="plain";
            if(val.Length>=2 && (val[0]=='"' || val[0]==39) && val.Last()==val[0]){
                fmt=val[0].ToString();val=val.Substring(1,val.Length-2);pos++;
                if(val.Contains(fmt)||val.Contains("\\"))continue;
            }else if(toml){
                if(!Is(val,@"^(0|[1-9]\d*)$"))continue;
                fmt="int";
            }else if(Is(val,@"^(true|false)$") || val.StartsWith("[") || val.StartsWith("{") || val.Contains("\""))continue;
            var row=Candidate(path,source,section,m.Groups[1].Value,val,pos,fmt,manual);
            if(row!=null)result.Add(row);
        }
        return result;
    }
    // Keep token offsets so editing one scalar never reformats its neighbours.
    class Json {
        public string source,path;
        public List<Binding> rows;
        public bool manual;
        int pos;
        static readonly Regex Token=new Regex("\\G(?:\"(?:[^\"\\\\\\x00-\\x1f]|\\\\(?:[\"\\\\/bfnrt]|u[0-9a-fA-F]{4}))*\"|-?(?:0|[1-9][0-9]*)(?:\\.[0-9]+)?(?:[eE][+-]?[0-9]+)?|true|false|null|[][{},:])");
        public string Next(){
            if(pos==0 && source.StartsWith("\uFEFF",StringComparison.Ordinal))pos++;
            while(pos<source.Length && char.IsWhiteSpace(source[pos]))pos++;
            if(pos==source.Length)return "";
            Match m=Token.Match(source,pos);
            if(!m.Success)throw new InvalidDataException();
            pos+=m.Length;return m.Value;
        }
        public void Parse(string section,string key,int depth){
            if(depth>48)throw new InvalidDataException();
            string t=Next();
            if(t=="{" || t=="["){
                string end=t=="{"?"}":"]";
                int index=0,save=pos;
                if(Next()==end)return;
                pos=save;
                string prefix=section.Length==0?key:section+" / "+key;
                while(true){
                    string child;
                    if(t=="{"){
                        string label=Next();
                        if(!label.StartsWith("\"") || Next()!=":")throw new InvalidDataException();
                        child=label.Trim('"');
                    }else child="["+(index++)+"]";
                    Parse(prefix,child,depth+1);
                    string sep=Next();
                    if(sep==end)return;
                    if(sep!=",")throw new InvalidDataException();
                }
            }else if(t.StartsWith("\"") || Is(t,@"^[0-9]+$")){
                bool quoted=t[0]=='"';
                if(key=="" || t.Contains("\\"))return;
                var row=Candidate(path,source,section,key,t.Trim('"'),pos-t.Length+(quoted?1:0),quoted?"\"":"int",manual);
                if(row!=null)rows.Add(row);
            }else if(!Is(t,@"^(true|false|null|-?\d.*)$"))throw new InvalidDataException();
        }
    }
    public string Save(string value){
        if(value.Length==0 || value.Length>100 || value.Any(char.IsControl) || Is(value,@"\s[;#]") ||
           (format=="int" && !Is(value,@"^(0|[1-9][0-9]{0,8})$")) ||
           (format.Length==1 && (value.Contains(format)||value.Contains("\\")))) throw new Exception("Conserva el formato de la asignación original.");
        if(Mod=="VISF" && Pad && !Is(value,"^None$") && (value.Split('+').Length>2 || value.Split('+').Any(v=>!Is(v,@"^(A|B|X|Y|LB|RB|LT|RT|L3|R3|Dpad(Up|Down|Left|Right)|Start|Back|L1|R1|L2|R2|Cross|Circle|Square|Triangle)$"))))throw new Exception("Usa un botón, dos unidos por + o None.");
        string backup=FileName+"."+DateTime.UtcNow.ToString("yyyyMMdd-HHmmss-fffffff")+".bak";
        string tmp=backup+".tmp";
        using(var stream=new FileStream(tmp,FileMode.CreateNew,FileAccess.Write))
        using(var writer=new StreamWriter(stream,Utf8)) writer.Write(source.Remove(start,Value.Length).Insert(start,value));
        try{
            if((File.GetAttributes(FileName)&FileAttributes.ReparsePoint)!=0 || Utf8.GetString(File.ReadAllBytes(FileName))!=source)throw new Exception("Archivo modificado. Actualiza la lista.");
            File.Replace(tmp,FileName,backup);
        }finally{if(File.Exists(tmp))File.Delete(tmp);}
        return backup;
    }
}

