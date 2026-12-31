// Read-only PE32+ hints. Never load a plugin or change its code.
// shortcut: only literal VKs immediately before a supported x64 import call.
// Dynamic keys are handled separately by the runtime query log.
inline void fixedKeys(Page& out,std::ifstream& in,size_t size){
    if(size<sizeof(IMAGE_DOS_HEADER))return;
    std::vector<unsigned char> data(size);
    in.clear();in.seekg(0);
    if(!in.read(reinterpret_cast<char*>(data.data()),size))return;
    auto read=[&](size_t at,auto& dst){
        if(at>size||sizeof(dst)>size-at)return false;
        memcpy(&dst,data.data()+at,sizeof(dst));return true;
    };
    IMAGE_DOS_HEADER dos;IMAGE_NT_HEADERS64 nt;
    if(!read(0,dos)||dos.e_magic!=IMAGE_DOS_SIGNATURE||dos.e_lfanew<64||
       !read(dos.e_lfanew,nt)||nt.Signature!=IMAGE_NT_SIGNATURE||
       nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64||nt.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC||
       nt.FileHeader.SizeOfOptionalHeader!=sizeof(IMAGE_OPTIONAL_HEADER64)||
       nt.OptionalHeader.NumberOfRvaAndSizes<=IMAGE_DIRECTORY_ENTRY_IMPORT||nt.FileHeader.NumberOfSections>96)return;
    std::vector<IMAGE_SECTION_HEADER> sections(nt.FileHeader.NumberOfSections);
    size_t total=0;
    for(size_t i=0;i<sections.size();++i){
        auto& s=sections[i];
        if(!read(dos.e_lfanew+sizeof(nt)+i*sizeof(s),s)||s.PointerToRawData>size||
           s.SizeOfRawData>size-s.PointerToRawData||(total+=s.SizeOfRawData)>size)return;
    }
    auto offset=[&](uint64_t rva,size_t length){
        for(auto& s:sections)if(rva>=s.VirtualAddress&&length<=s.SizeOfRawData&&
           rva-s.VirtualAddress<=s.SizeOfRawData-length)return size_t(s.PointerToRawData+rva-s.VirtualAddress);
        return size;
    };
    auto name=[&](uint64_t rva){
        size_t pos=offset(rva,1);
        for(size_t i=pos;i<std::min(pos+80,size);++i)
            if(!data[i])return lower(std::string(reinterpret_cast<const char*>(data.data()+pos),i-pos));
        return std::string();
    };
    auto imports=nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    std::vector<uint64_t> slots;
    int remaining=8192;
    for(size_t i=0;i<std::min<size_t>(imports.Size/sizeof(IMAGE_IMPORT_DESCRIPTOR),256);i++){
        IMAGE_IMPORT_DESCRIPTOR d;
        if(!read(offset(imports.VirtualAddress+i*sizeof(d),sizeof(d)),d)||!d.Name)break;
        auto lib=name(d.Name);
        if((lib!="user32.dll"&&lib!="vicehook.dll")||!d.FirstThunk)continue;
        auto names=d.OriginalFirstThunk?d.OriginalFirstThunk:d.FirstThunk;
        for(size_t j=0;remaining>0;--remaining,j+=8){
            uint64_t n;
            if(!read(offset(names+j,8),n)||!n)break;
            if(n>0xffffffff)continue;
            auto fn=name(n+2);
            if((lib=="user32.dll"&&fn=="getasynckeystate")||(lib=="vicehook.dll"&&fn=="keyisdown"))
                slots.push_back(d.FirstThunk+j);
        }
    }
    if(slots.empty()||slots.size()>32)return;
    Keys found{};int count=0;
    for(auto& s:sections){
        if(!(s.Characteristics&IMAGE_SCN_MEM_EXECUTE))continue;
        const auto* code=data.data()+s.PointerToRawData;
        for(size_t i=0;i+11<=s.SizeOfRawData;++i){
            if(code[i]!=0xb9||code[i+2]||code[i+3]||code[i+4]||code[i+5]!=0xff||code[i+6]!=0x15)continue;
            int k=code[i+1];int32_t displacement;
            memcpy(&displacement,code+i+7,4);
            auto dest=int64_t(s.VirtualAddress)+int64_t(i)+11+displacement;
            if(!supported(k)||pad(k)||found[k]||std::find(slots.begin(),slots.end(),uint64_t(dest))==slots.end())continue;
            found[k]=1;
            if(++count>48)return;
        }
    }
    for(int k=1;k<255;k++)if(found[k])add(out,{"Consulta sin nombre",label(k),"VK DLL/ASI",k,false});
}
