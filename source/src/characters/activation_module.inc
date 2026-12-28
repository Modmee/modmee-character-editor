// Slot-side queries. The caller holds the same script gate as step. No registration,
// request or transfer here. An owned partial batch stays parked for explicit recheck.
namespace slot_build {
namespace ac=modmee::activation;
ac::Seal seal;
bool init(const std::filesystem::path& plugins,int n){
    seal={};
    if(n<0||n>=8)return false;
    const auto dir=ac::folder(plugins,n);
    if(!ac::tagged(dir))return true; // older local imports and unmodified legacy slots
    seal=ac::Seal::verify(plugins,ac::read(plugins,n,true),true);
    return seal.ticket.valid();
}
bool current(){
    return !seal.ticket.valid()||seal.unchanged(ai::mage::path32.parent_path().parent_path());
}
int inspect(uint64_t magic,uint32_t kit,const char* id){
    namespace mg=ai::mage;
    namespace stream=photo::stream10;
    if(magic!=0x4d4d434800320001ULL||!id||!g_log||mg::index32>=8||kit!=mg::current11().kit)return ac::Changed;
    if(!seal.ticket.valid())return *id?ac::Changed:ac::Legacy;
    if(seal.ticket.index!=int(mg::index32)||seal.ticket.id!=id||!current())return ac::Changed;
    if(mg::shared||photo::trial.phase==photo::held||(!photo::delivered&&(photo::approved||photo::started)))return ac::Busy;
    if(photo::delivered&&(!photo::noEntity(photo::trial.life.h)||photo::trial.life.birth.live(photo::trial.actor)||
       !photo::cameraGone()||!photo::at::drained()))return ac::Busy;
    if(!mg::receipt.pending){
        if(mg::selected||!ai::g_items.empty()||photo::waitingAssets||photo::reuse||photo::delivered)return ac::Changed;
        return ac::Cold; // only a fresh trial can register this batch
    }
    if(mg::receipt.kit!=kit||mg::selected!=&mg::current11()||!mg::check32())return ac::Changed;
    if(!photo::waitingAssets&&!photo::reuse&&!photo::delivered)return ac::Busy;
    if(photo::waitingAssets==bool(stream::isolated))return ac::Changed;
    const int count=stream::sample(false);
    if(!stream::submitted)return photo::waitingAssets&&count==0?ac::Bound:ac::Changed;
    if(count<0||count>3)return ac::Changed;
    if(count<3)return photo::waitingAssets?count:int(ac::Changed);
    return stream::prepared12()?ac::Resident:ac::Changed;
}
}
extern "C" __declspec(dllexport) int modmee_character_studio_v1(uint64_t magic,uint32_t kit,const char* id){
    try{return slot_build::inspect(magic,kit,id);}
    catch(...){return modmee::activation::Changed;}
}
