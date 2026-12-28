// SPDX-License-Identifier: GPL-3.0-or-later
// All filesystem checks, pixel work and draft publication stay in the hidden job.
void vf_revision(const Args& a,const fs::path& plugins,const Job& job) {
    int sex=piece::integer(a.get("--sex"),1,2);
    auto id=a.get("--id");
    require(lib::valid_id(id)&&plugins.is_absolute(),"Check the active garment.");
    auto dir=lib::lead_dir(plugins,sex)/id;
    wardrobe_export::folders(dir);
    auto e=wardrobe_export::saved(dir);
    require(e.sex==sex&&e.plan_sha256==a.get("--plan")&&e.fit_sha256==a.get("--fit"),"Garment changed. Reopen the saved piece.");
    const auto d=design::parse(e,a.get("--fields"));
    const auto& rack=design::racks[d.rack];
    auto root=design::drafts(plugins,e);
    auto ns=d.ns(e);
    job.step(30,"Checking kit and shop fields");
    const auto json=wardrobe_export::draft({"--entry",u8(dir),"--out",u8(root/ns),"--item",d.key(),
        "--layer",rack.layer,"--author","Private studio","--finish","Style "+std::to_string(d.item),
        "--supplier",rack.supplier,"--rack",rack.rack,"--anchor",rack.anchor,"--template",design::racks[d.base].anchor,
        "--price",std::to_string(d.price),"--appearance",d.picture?"picture":"plain"},true);
    const auto rev=a.get("--revision");
    require(lib::valid_id(rev),"Invalid draft revision.");
    const auto saved=root/rev;
    if(a.cmd=="draft"){
        job.step(90,"Saving a new private draft");
        design::fresh(saved);
        design::fresh(saved/ns);
        write_text_atomic(saved/ns/"wardrobe.json",json);
        write_text_atomic(saved/"fields.txt",d.text());
        say("OK","draft");
        return;
    }
    wardrobe_export::folders(saved/ns);
    require(read_text(saved/"fields.txt",256)==d.text()&&read_text(saved/ns/"wardrobe.json",65536)==json,
        "Draft changed. Save a new draft before applying.");
    const auto vf=plugins/"ViceFramework",packs=vf/"packs";
    wardrobe_export::folders(packs);
    for(auto f:{plugins/"ViceFramework.asi",vf/"disable-wardrobe.txt"}){
        require(fs::is_regular_file(f)&&!is_link(f),"Needs the VF VISE adapter in Modmee wardrobe mode.");
    }
    auto dest=packs/ns;
    require(fs::symlink_status(dest).type()==fs::file_type::not_found,"Pack already exists. Keep its purchase ID. Use a new item.");
    const auto stage=root/("pending-"+lib::stamp());
    design::fresh(stage);
    write_text_atomic(stage/"wardrobe.json",json);
    job.step(98,"Staging for next start");
    job.check();
    fs::rename(stage,dest);
    say("OK","staged");
}

tools::Found studio_tools(const fs::path& plugins,bool edited) {
    auto python=tool_path("MODMEE_MODEL_PYTHON");
    auto pack=tool_path("MODMEE_CHARACTER_PACK");
    auto local=plugins/"modmee_core"/"characters";
    std::error_code ec;
    if(!is_link(plugins)&&!is_link(plugins/"modmee_core")&&!is_link(local)){
        auto bundled=local/"tools"/"characters"/"pack.py";
        if((edited||pack.empty())&&fs::is_regular_file(bundled,ec)&&!is_link(local/"tools")&&!is_link(bundled.parent_path()))pack=bundled;
        if(python.empty()&&fs::is_regular_file(local/"python"/"python.exe",ec)&&!is_link(local/"python")&&!is_link(local/"python"/"python.exe"))python=local/"python"/"python.exe";
    }
    auto f=tools::find(plugins,python,pack,tool_path("MODMEE_FR1_RIG"));
    if(edited&&f.wrong.empty()){
        if(!pack_takes(f.pack,"--studio-recipe"))f.wrong="Edited slots need matching optional character tools. Check MODMEE_CHARACTER_PACK.";
        else if(!fs::is_regular_file(f.pack.parent_path().parent_path().parent_path()/"character.bin",ec)&&
                !fs::is_regular_file(plugins/"modmee_core"/"character.bin",ec))f.wrong="Missing character.bin. Unpack the complete optional character tools.";
        else if(!tools::six_files(f.rig))f.wrong="Six decoded FR1 files needed. Check Game files and MODMEE_FR1_RIG.";
    }
    return f;
}

std::string make_revision(const fs::path& jobdir,const fs::path& plugins,const Job& job,bool build,bool save){
    const auto p=parse_plan(read_text(jobdir/"model.txt",65536));
    const auto info=pipe::parse_inspect(read_text(jobdir/"inspect.txt",1<<20));
    uint64_t n=0;
    require(!p.credit.empty()&&p.source==from_u8(trim(read_text(jobdir/"source.txt",4096)))&&
        p.source_sha256==info.sha256&&pipe::file_sha256(p.source,n)==info.sha256&&n==p.source_size,
        "Model changed. Open the original again.");
    auto s=src::read(p.source,job);
    std::string resources;
    for(const auto& [key,value]:s.resources)resources+=key+" "+value+"\n";
    require(pipe::file_sha256(p.source,n)==info.sha256&&resources==read_text(jobdir/"resources.txt",65536)&&s.parts.size()==info.parts.size()&&
        size_t(p.parts.back())<s.parts.size(),"Model resources changed. Reopen the original.");
    std::string recipe;
    if(p.garment.active()){
        const auto& g=p.garment;
        require(p.source!=g.path&&!is_link(g.path),"Choose a different local file.");
        auto b=read_file(g.path,64u<<20,"extra layer");
        require(sha256_hex(b)==g.sha,"Extra layer changed. Choose it again.");
        models::checkContainer(b,false);
        if(build)write_file_atomic(jobdir/(g.sha+".glb"),b);
        recipe="layer "+(g.mode==0?std::string("fit"):g.mode==1?std::string("aligned"):std::string(piece::Layer::modes[g.mode]))+" "+g.sha+"\n";
    }
    std::vector<src::Part> shown;
    size_t bytes=0;
    for(size_t i=0;i<s.parts.size();++i){
        job.check();
        auto& part=s.parts[i];
        require(part.node_index>=0&&part.primitive_index>=0,"Use a GLB, glTF or VRM character.");
        std::string op=std::to_string(part.node_index)+" "+std::to_string(part.primitive_index);
        if(!std::binary_search(p.parts.begin(),p.parts.end(),int(i))){
            recipe+=op+" hide\n";continue;
        }
        auto it=p.edits.find(int(i));
        if(it!=p.edits.end()){
            const auto& e=it->second;
            piece::surface(s,part,e);
            auto center=box_of(part.pos.begin(),part.pos.end()).centre();
            for(auto& v:part.pos)piece::move(v,center,e,false);
            for(int x:{e.scale[0],e.scale[1],e.scale[2],e.mm[0],e.mm[1],e.mm[2]})op+=" "+std::to_string(x);
            if(!e.paint())op+=" keep";
            else if(part.picture<0)op+=" "+rgb_hex(uint32_t(part.colour[0])<<16|uint32_t(part.colour[1])<<8|part.colour[2]);
            else if(build){
                auto j=size_t(part.picture);
                auto& pic=s.large.at(j).px.empty()?s.pictures.at(j):s.large.at(j);
                auto png=image::png_write(pic.w,pic.h,pic.px[0].data());
                bytes+=png.size();
                require(bytes<=100u<<20,"Reduce the replacement textures.");
                auto digest=sha256_hex(png);
                write_file_atomic(jobdir/(digest+".png"),png);
                op+=" "+digest;
            }
            recipe+=op+"\n";
        }
        shown.push_back(std::move(part));
    }
    if(build){
        write_text_atomic(jobdir/"operations.txt",recipe);
        return sha256_hex(recipe);
    }
    s.parts=std::move(shown);
    models::Card card;
    card.photo=models::renderSource(s);
    models::Page page;
    page.cards.push_back(std::move(card));
    models::sendPage(page,[](const std::string& line){puts(line.c_str());});
    if(save){
        auto folder=design::folder(plugins,"models",p.sex)/lib::stamp();
        job.check();
        design::fresh(folder);
        write_text_atomic(folder/"resources.txt",resources);
        write_text_atomic(folder/"model.txt",p.text());
    }
    return {};
}
