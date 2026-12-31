using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Windows.Forms;
class Tests {
    static void Check(bool ok){if(!ok)throw new Exception("Test failed");}
    [STAThread] static int Main(string[] args){
        if(args.Length==1){
            using(var app=new TheOne(Path.GetFullPath(args[0]))){
                foreach(var group in app.Controls.OfType<ListView>().Single().Items.Cast<ListViewItem>().GroupBy(i=>i.Text))
                    Console.WriteLine(group.Key+" "+group.Count());
            }
            return 0;
        }
        string dir=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,Guid.NewGuid().ToString());
        string nested=Path.Combine(dir,"plugins","UnseenMod");
        Directory.CreateDirectory(nested);
        try{
            string[] samples={"\uFEFF[Keys]\r\nAction = F4 ; menú\n","toggle_key=F4\n","[keyboard]\nJump = \"F4\" # test","{\"controls\":{\"keyboard\":[\"F4\"],\"gamepad\":{\"Jump\":\"LB+A\"}},\"x\":true,\"y\":-0.1,\"z\":null}"};
            string[] ext={"ini","cfg","toml","json"};
            for(int i=0;i<4;i++){
                string file=Path.Combine(nested,"config."+ext[i]);
                File.WriteAllBytes(file,Encoding.UTF8.GetBytes(samples[i]));
                var rows=Binding.Read(file,false);
                Check(rows.Count==(i==3?2:1));
                var entry=rows.First();
                Check(entry.Value=="F4" && !entry.Pad);
                if(i==3)Check(rows.Last().Pad);
                string bak=entry.Save("F8");
                Check(File.ReadAllBytes(bak).SequenceEqual(Encoding.UTF8.GetBytes(samples[i])));
                Check(File.ReadAllBytes(file).SequenceEqual(Encoding.UTF8.GetBytes(samples[i].Replace("F4","F8"))));
                bool rejected=false;
                try{entry.Save("F9");}catch(Exception e){rejected=e.Message.StartsWith("Archivo");}
                Check(rejected);
            }
            string unknown=Path.Combine(nested,"unknown.json");
            File.WriteAllText(unknown,"{\"custom\":45,\"api_key\":\"hidden\"}");
            Check(Binding.Read(unknown,false).Count==0);
            var custom=Binding.Read(unknown,true).Single();
            custom.Save("46");Check(File.ReadAllText(unknown)=="{\"custom\":46,\"api_key\":\"hidden\"}");
            File.WriteAllText(unknown,"{\"hotkey\":\"F1\",}");
            try{Binding.Read(unknown,false);return 1;}catch(InvalidDataException){}
            using(var app=new TheOne(dir)){
                var list=app.Controls.OfType<ListView>().Single();
                var labels=new[]{"Acción","Action","Действие","操作","Ação","Action","Aktion","Azione","操作","동작","Akcja","Eylem"};
                for(int i=0;i<labels.Length;i++){
                    app.SetLanguage(i);
                    Check(list.Items.Count==5 && list.Columns[1].Text==labels[i]);
                    Check(app.T("F4")=="F4");
                }
            }
            Console.WriteLine("OK: recursive UI scan, 4 formats, manual mode, backups, stale files, malformed JSON");return 0;
        }catch(Exception e){Console.Error.WriteLine(e);return 1;}
        finally{Directory.Delete(dir,true);}
    }
}
