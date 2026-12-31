using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Drawing;
using System.Windows.Forms;
using System.Collections.Generic;
using System.Text.RegularExpressions;

class TheOne : Form {
    class Preferences : System.Configuration.ApplicationSettingsBase {
        [System.Configuration.UserScopedSetting, System.Configuration.DefaultSettingValue("")]
        public string Language {get{return (string)this["Language"];}set{this["Language"]=value;}}
    }
    readonly Preferences prefs=new Preferences();
    static readonly string[] codes={"es","en","ru","zh","pt","fr","de","it","ja","ko","pl","tr"};
    static readonly Dictionary<string,string[]> words=ReadLanguages();
    static Dictionary<string,string[]> ReadLanguages(){
        var result=new Dictionary<string,string[]>();
        using(var reader=new StreamReader(typeof(TheOne).Assembly.GetManifestResourceStream("Languages.inc"))){
            string line;
            while((line=reader.ReadLine())!=null){
                if(!line.Contains("|"))continue;
                var row=line.Split('|');
                if(row.Length!=codes.Length || row.Any(String.IsNullOrEmpty))throw new InvalidDataException(line);
                result.Add(row[0],row);
            }
        }
        return result;
    }
    int language;
    internal string T(string key){
        string[] row;
        return words.TryGetValue(key,out row)?row[language]:key;
    }
    internal void SetLanguage(int index){
        language=index;
        foreach(Control item in Controls)
            if(item.Tag is string)item.Text=T((string)item.Tag);
        foreach(ColumnHeader col in list.Columns)col.Text=T((string)col.Tag);
        int selected=device.SelectedIndex;
        device.Items.Clear();
        device.Items.AddRange(new[]{T("Todos los dispositivos"),T("Teclado y ratón"),T("Mando")});
        device.SelectedIndex=Math.Max(0,selected);
        Filter();
    }
    string root;
    List<Binding> all=new List<Binding>();
    ListView list=new ListView();
    TextBox search=new TextBox();
    ComboBox device=new ComboBox();
    Label status=new Label(), folder=new Label();
    Color gold=Color.FromArgb(244,199,111), panel=Color.FromArgb(36,36,39);
    Button ButtonAt(Control parent,string label,int x,int y,int width,EventHandler click) {
        Button b=new Button{Tag=label,Text=T(label),Left=x,Top=y,Width=width,Height=33,FlatStyle=FlatStyle.Flat,ForeColor=gold,BackColor=panel};
        b.FlatAppearance.BorderColor=Color.FromArgb(93,80,56);
        b.Click+=click; parent.Controls.Add(b); return b;
    }
    public TheOne(string path) {
        root=path; Text="The One  /  GTA VI  ·  Rafa-Arkano  ·  0.4.0"; Font=new Font("Segoe UI",10);
        BackColor=Color.FromArgb(20,20,22); ForeColor=Color.WhiteSmoke;
        ClientSize=new Size(850,600); MinimumSize=new Size(760,480); StartPosition=FormStartPosition.CenterScreen;
        Paint+=(o,e)=>{
            var g=e.Graphics; g.SmoothingMode=System.Drawing.Drawing2D.SmoothingMode.AntiAlias;
            g.TranslateTransform(52,42);g.RotateTransform(-22);
            using(var p=new Pen(Color.DarkGoldenrod,8)) g.DrawEllipse(p,-29,-10,58,26);
            using(var p=new Pen(gold,4)) g.DrawEllipse(p,-29,-15,58,26);
            using(var p=new Pen(Color.LemonChiffon,1)) g.DrawArc(p,-29,-16,58,26,185,120);
        };
        Controls.Add(new Label{Text="THE ONE",Font=new Font("Georgia",20),ForeColor=gold,AutoSize=true,Left=99,Top=10});
        Controls.Add(new Label{Text="One to rule them all.",Left=101,Top=46,AutoSize=true});
        folder.SetBounds(375,24,165,32);folder.AutoEllipsis=true;folder.TextAlign=ContentAlignment.MiddleRight;
        folder.Anchor=AnchorStyles.Top|AnchorStyles.Left|AnchorStyles.Right;
        ButtonAt(this,"Abrir archivo",550,24,135,delegate{
            using(var d=new OpenFileDialog{Filter=T("Configuraciones")+"|*.ini;*.cfg;*.toml;*.json",Title=T("Modo manual · Abre solo una configuración de confianza")})
                if(d.ShowDialog()==DialogResult.OK){root=d.FileName;device.SelectedIndex=0;search.Clear();Scan();}
        }).Anchor=AnchorStyles.Top|AnchorStyles.Right;        ButtonAt(this,"Elegir carpeta",695,24,135,delegate{
            using(var d=new FolderBrowserDialog{SelectedPath=Directory.Exists(root)?root:"",Description=T("Elige la carpeta del juego o de los mods. Se incluyen subcarpetas.")})
                if(d.ShowDialog()==DialogResult.OK){root=d.SelectedPath;device.SelectedIndex=0;search.Clear();Scan();}
        }).Anchor=AnchorStyles.Top|AnchorStyles.Right;
        Controls.Add(new Label{Tag="Buscar",Left=20,Top=91,AutoSize=true});
        search.SetBounds(104,88,341,30);search.BackColor=panel;search.ForeColor=ForeColor;
        search.Anchor=AnchorStyles.Top|AnchorStyles.Left|AnchorStyles.Right;
        device.SetBounds(463,87,220,32);device.DropDownStyle=ComboBoxStyle.DropDownList;
        device.Anchor=AnchorStyles.Top|AnchorStyles.Right;
        ButtonAt(this,"Actualizar",695,84,135,delegate{Scan();}).Anchor=AnchorStyles.Top|AnchorStyles.Right;
        list.SetBounds(20,135,810,398);list.View=View.Details;list.FullRowSelect=true;list.MultiSelect=false;list.HideSelection=false;
        list.BackColor=panel;list.ForeColor=ForeColor;list.BorderStyle=BorderStyle.None;
        list.Anchor=AnchorStyles.Top|AnchorStyles.Bottom|AnchorStyles.Left|AnchorStyles.Right;
        list.Columns.Add("Mod",160);list.Columns.Add("Acción",255);list.Columns.Add("Dispositivo",140);list.Columns.Add("Control",220);
        list.ItemActivate+=delegate{Edit();};
        status.SetBounds(20,545,635,46);status.Anchor=AnchorStyles.Left|AnchorStyles.Bottom|AnchorStyles.Right;
        ButtonAt(this,"Editar control",680,550,150,delegate{Edit();}).Anchor=AnchorStyles.Bottom|AnchorStyles.Right;
        Controls.AddRange(new Control[]{folder,search,device,list,status});
        foreach(ColumnHeader col in list.Columns)col.Tag=col.Text;
        var languages=new ComboBox{Left=235,Top=27,Width=135,DropDownStyle=ComboBoxStyle.DropDownList,AccessibleName="Language"};
        languages.Items.AddRange(words["Español"]);
        int start=Array.IndexOf(codes,prefs.Language);
        if(start<0)start=Array.IndexOf(codes,System.Globalization.CultureInfo.CurrentUICulture.TwoLetterISOLanguageName);
        languages.SelectedIndex=start<0?1:start;
        languages.SelectedIndexChanged+=delegate{
            SetLanguage(languages.SelectedIndex);
            prefs.Language=codes[language];
            try{prefs.Save();}catch(System.Configuration.ConfigurationErrorsException){status.Text=T("No se pudo guardar");}
        };
        Controls.Add(languages);SetLanguage(languages.SelectedIndex);
        search.TextChanged+=delegate{Filter();};device.SelectedIndexChanged+=delegate{Filter();};
        Scan();
    }
    int skipped;
    void ReadConfig(string file,bool manual){
        try {all.AddRange(Binding.Read(file,manual));}
        catch(Exception e) {
            if(!(e is IOException || e is UnauthorizedAccessException || e is DecoderFallbackException || e is InvalidDataException)) throw;
            skipped++;
        }
    }
    void Scan() {
        all.Clear();skipped=0;folder.Text=root;
        if(File.Exists(root)) ReadConfig(root,true);
        else if(Directory.Exists(root)){
            var dirs=new Queue<string>();dirs.Enqueue(root);
            while(dirs.Count>0){
                string dir=dirs.Dequeue();
                try {
                    if((File.GetAttributes(dir)&FileAttributes.ReparsePoint)!=0)continue;
                    foreach(string d in Directory.GetDirectories(dir))
                        if(!Regex.IsMatch(Path.GetFileName(d),@"^(\..*|cache|logs|backups?|node_modules|shadercache|paquetes|packages|locales?|themes|translations|languages|animations|packs|licenses|D3D12|shader-replace)$",RegexOptions.IgnoreCase))dirs.Enqueue(d);
                    foreach(string file in Directory.GetFiles(dir))
                        if(Regex.IsMatch(file,@"\.(ini|cfg|toml|json)$",RegexOptions.IgnoreCase) && !Regex.IsMatch(Path.GetFileName(file),@"^(manifest|pack|.*_dump|natives-\d+)\.json$",RegexOptions.IgnoreCase))ReadConfig(file,false);
                }catch(UnauthorizedAccessException){skipped++;}
                catch(IOException){skipped++;}
            }
        }
        Filter();
    }
    void Filter() {
        list.BeginUpdate();list.Items.Clear();
        foreach(var b in all.OrderBy(x=>x.Mod)) {
            if(device.SelectedIndex!=0 && device.SelectedIndex!=(b.Pad?2:1)) continue;
            if((b.Mod+" "+b.Action+" "+b.Value).IndexOf(search.Text.Trim(),StringComparison.OrdinalIgnoreCase)<0) continue;
            var row=new ListViewItem(new[]{b.Mod,b.Action,b.Pad?T("Mando"):T("Teclado y ratón"),b.Value}){Tag=b};
            if(b.Value.ToLower()=="none") row.ForeColor=Color.Silver;
            list.Items.Add(row);
        }
        list.EndUpdate();
        status.Text=list.Items.Count+" / "+all.Count+"   ·   "+T("Doble clic para editar")+(skipped>0?"   ·   "+T("Omitidos")+": "+skipped:"")+"\n"+T("Cierra el juego antes de guardar. Verifica cada campo con la guía del mod.");
        if(root=="") status.Text=T("Elige la carpeta del juego o abre un archivo para asignar controles manualmente.");
        else if(File.Exists(root)) status.Text=T("Modo manual · Comprueba el campo antes de editar. También aparecen ajustes ajenos a controles.")+(skipped>0?" "+T("Archivo no compatible."):"");
    }
    void Edit() {
        if(list.SelectedItems.Count==0){status.Text=T("Selecciona una acción de la lista.");return;}
        var b=(Binding)list.SelectedItems[0].Tag;
        using(var d=new Form{Text=b.Mod+"  /  "+b.Action,Font=Font,BackColor=BackColor,ForeColor=ForeColor,ClientSize=new Size(580,274),StartPosition=FormStartPosition.CenterParent,FormBorderStyle=FormBorderStyle.FixedDialog,MaximizeBox=false,MinimizeBox=false}) {
            d.Controls.Add(new Label{Text=b.FileName+"\n"+b.Action+"   ·   "+T("Actual")+": "+b.Value,Left=18,Top=14,Width=544,Height=62});
            var field=new ComboBox{Left=20,Top=82,Width=540,Text=b.Value};
            string options=b.Pad?(b.Mod=="Kerosene"?"X Y LB RB LS RS View Up Down Left Right RB+Left none":"A B X Y LB RB LT RT L3 R3 DpadUp DpadDown DpadLeft DpadRight Start Back LB+B None"):"F1 F2 F3 F4 F5 F6 F7 F8 F9 F10 F11 F12";
            field.Items.AddRange(options.Split(' '));d.Controls.Add(field);
            string hint=T("Escribe el valor en el formato del mod. Se creará una copia .bak junto al archivo.");
            if(b.Mod=="VISF") hint+=b.Pad?" "+T("Usa LB+B o None. Requiere soporte de mando en el mod."):" "+T("Ejemplos")+": Alt+E, Ctrl+G, None.";


            var info=new Label{Left=18,Top=122,Width=542,Height=98,ForeColor=gold};d.Controls.Add(info);
            EventHandler preview=delegate{
                var same=all.Where(x=>x!=b && x.Pad==b.Pad && string.Equals(x.Value,field.Text.Trim(),StringComparison.OrdinalIgnoreCase) && !Regex.IsMatch(x.Value,"^(none|auto)$",RegexOptions.IgnoreCase)).Select(x=>x.Mod+" / "+x.Action);
                info.Text=hint+(same.Any()?"\n"+T("Coincide con")+" "+string.Join(", ",same.Take(3)):"");
            };
            field.TextChanged+=preview;preview(null,null);
            d.CancelButton=ButtonAt(d,"Cancelar",290,225,120,delegate{d.Close();});
            d.AcceptButton=ButtonAt(d,"Guardar",420,225,140,delegate{
                try {
                    string value=field.Text.Trim();
                    if(value==b.Value){d.Close();return;}
                    if(System.Diagnostics.Process.GetProcesses().Any(p=>Regex.IsMatch(p.ProcessName,@"^(vodka|gta6|gtavi|larpcity)(-|$)",RegexOptions.IgnoreCase))) throw new Exception("Cierra el juego antes de guardar.");
                    string backup=b.Save(value);d.Close();Scan();status.Text=T("Guardado. Copia")+": "+backup;
                } catch(Exception ex){MessageBox.Show(T(ex.Message),T("No se pudo guardar"));}
            });
            d.ShowDialog(this);
        }
    }
    [STAThread] static void Main(string[] args) {
        Application.EnableVisualStyles();
        Application.Run(new TheOne(args.Length==0?"":Path.GetFullPath(args[0])));
    }
}
