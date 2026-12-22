#include "building_world.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace reactor::building_v2 {
namespace {
constexpr float kPi=3.14159265358979323846f;
constexpr float kTolerance=0.055f;
constexpr PieceDefinition kDefinitions[] = {
    {3.0f,3.0f,0.5f,12.0f,0}, {3.0f,3.0f,0.25f,12.0f,1},
    {3.0f,0.30f,3.0f,12.0f,2}, {3.0f,0.30f,3.0f,12.0f,2},
    {3.0f,0.30f,3.0f,12.0f,2}, {0.30f,0.30f,3.0f,12.0f,3},
    {3.0f,3.0f,1.5f,12.0f,2}, {3.0f,3.0f,0.25f,12.0f,2}
};
bool near(float a,float b,float e=kTolerance){return std::fabs(a-b)<=e;}
float normalizeAngle(float a){return std::remainder(a,2.0f*kPi);}
struct V2{float x,z;};
std::array<V2,2> axes(float yaw){return {{{std::cos(yaw),std::sin(yaw)},{-std::sin(yaw),std::cos(yaw)}}};}
bool overlapAxis(const Piece&a,const Piece&b,V2 axis){
    const auto& da=definition(a.kind);const auto& db=definition(b.kind);
    const auto aa=axes(a.transform.yaw),bb=axes(b.transform.yaw);
    const float ra=da.length*.5f*std::fabs(aa[0].x*axis.x+aa[0].z*axis.z)+da.width*.5f*std::fabs(aa[1].x*axis.x+aa[1].z*axis.z);
    const float rb=db.length*.5f*std::fabs(bb[0].x*axis.x+bb[0].z*axis.z)+db.width*.5f*std::fabs(bb[1].x*axis.x+bb[1].z*axis.z);
    const float d=(b.transform.x-a.transform.x)*axis.x+(b.transform.z-a.transform.z)*axis.z;
    return std::fabs(d)<ra+rb-0.015f;
}
bool footprintOverlap(const Piece&a,const Piece&b){
    const float ay0=a.transform.y,ay1=ay0+definition(a.kind).height;
    const float by0=b.transform.y,by1=by0+definition(b.kind).height;
    if(ay1<=by0+0.015f||by1<=ay0+0.015f)return false;
    const auto aa=axes(a.transform.yaw),bb=axes(b.transform.yaw);
    for(const auto v:aa)if(!overlapAxis(a,b,v))return false;
    for(const auto v:bb)if(!overlapAxis(a,b,v))return false;
    return true;
}
bool legalWallCornerJoint(const Piece&a,const Piece&b){
    if(a.kind!=PieceKind::Wall||b.kind!=PieceKind::Wall||
       !near(a.transform.y,b.transform.y,0.055f))return false;
    const float ac=std::cos(a.transform.yaw),as=std::sin(a.transform.yaw);
    const float bc=std::cos(b.transform.yaw),bs=std::sin(b.transform.yaw);
    for(int ea=-1;ea<=1;ea+=2)for(int eb=-1;eb<=1;eb+=2){
        const float ax=a.transform.x+ea*1.5f*ac,az=a.transform.z+ea*1.5f*as;
        const float bx=b.transform.x+eb*1.5f*bc,bz=b.transform.z+eb*1.5f*bs;
        if((ax-bx)*(ax-bx)+(az-bz)*(az-bz)<=0.055f*0.055f)return true;
    }
    return false;
}
bool piecesOverlap(const Piece&a,const Piece&b){
    return footprintOverlap(a,b)&&!legalWallCornerJoint(a,b);
}
bool edgeAdjacent(const Piece&a,const Piece&b){
    if(std::fabs(std::remainder(a.transform.yaw-b.transform.yaw,kPi*.5f))>kTolerance)return false;
    const float c=std::cos(a.transform.yaw),s=std::sin(a.transform.yaw);
    const float dx=b.transform.x-a.transform.x,dz=b.transform.z-a.transform.z;
    const float lx=dx*c+dz*s,lz=-dx*s+dz*c;
    return ((near(std::fabs(lx),3.0f)&&near(lz,0.0f))||(near(std::fabs(lz),3.0f)&&near(lx,0.0f)))&&near(a.transform.y,b.transform.y);
}
bool supports(const Piece&p,const Piece&s){
    if(p.id==s.id)return false;
    const float top=s.transform.y+definition(s.kind).height;
    if(!near(p.transform.y,top))return false;
    if(p.kind==PieceKind::Wall||p.kind==PieceKind::DoorFrame||p.kind==PieceKind::WindowFrame||p.kind==PieceKind::Pillar){
        const float dx=std::fabs(p.transform.x-s.transform.x),dz=std::fabs(p.transform.z-s.transform.z);
        return s.kind==PieceKind::Foundation?((near(dx,1.5f)&&near(dz,0))||(near(dz,1.5f)&&near(dx,0))):
            ((s.kind==PieceKind::Wall||s.kind==PieceKind::Pillar)&&near(dx,0)&&near(dz,0));
    }
    if(p.kind==PieceKind::Floor||p.kind==PieceKind::Stair||p.kind==PieceKind::Roof)
        return s.kind==PieceKind::Foundation||s.kind==PieceKind::Floor||s.kind==PieceKind::Wall||s.kind==PieceKind::Pillar
            ?((near(p.transform.x,s.transform.x)&&near(p.transform.z,s.transform.z))||edgeAdjacent(p,s)):false;
    return false;
}
void put16(std::vector<std::uint8_t>&o,std::uint16_t v){o.push_back(v&255);o.push_back((v>>8)&255);}
void put32(std::vector<std::uint8_t>&o,std::uint32_t v){for(int i=0;i<4;i++)o.push_back((v>>(i*8))&255);}
void putFloat(std::vector<std::uint8_t>&o,float f){std::uint32_t v;std::memcpy(&v,&f,4);put32(o,v);}
bool get16(const std::uint8_t*&p,const std::uint8_t*e,std::uint16_t&v){if(e-p<2)return false;v=std::uint16_t(p[0])|(std::uint16_t(p[1])<<8);p+=2;return true;}
bool get32(const std::uint8_t*&p,const std::uint8_t*e,std::uint32_t&v){if(e-p<4)return false;v=0;for(int i=0;i<4;i++)v|=std::uint32_t(p[i])<<(i*8);p+=4;return true;}
bool getFloat(const std::uint8_t*&p,const std::uint8_t*e,float&v){std::uint32_t n;if(!get32(p,e,n))return false;std::memcpy(&v,&n,4);return std::isfinite(v);}
}
const PieceDefinition& definition(PieceKind k){const auto i=static_cast<std::size_t>(k);return kDefinitions[i<8?i:0];}
bool validPieceKind(PieceKind k){return static_cast<std::uint8_t>(k)<=static_cast<std::uint8_t>(PieceKind::Roof);}
float maximumHealth(Material m){static constexpr float hp[]={10,250,500,1000,2000,3000};const auto i=static_cast<std::size_t>(m);return i<6?hp[i]:0;}
bool validMaterial(Material m){return static_cast<std::uint8_t>(m)<=static_cast<std::uint8_t>(Material::Titanium);}
bool validTransform(const Transform&t){return std::isfinite(t.x)&&std::isfinite(t.y)&&std::isfinite(t.z)&&std::isfinite(t.yaw)&&std::fabs(t.x)<100000&&std::fabs(t.y)<10000&&std::fabs(t.z)<100000;}
const Piece* BuildingWorld::find(std::uint32_t id)const{for(const auto&p:pieces_)if(p.id==id)return &p;return nullptr;}
bool BuildingWorld::hasSupport(const Piece&p)const{for(const auto&s:pieces_)if(supports(p,s))return true;return false;}
bool BuildingWorld::overlaps(const Piece&p)const{for(const auto&q:pieces_)if(piecesOverlap(p,q))return true;return false;}
void BuildingWorld::rebuildSupportLinks(){
    for(auto& p:pieces_){
        p.supports.fill(0);p.supportCount=0;
        if(p.kind==PieceKind::Foundation)continue;
        for(const auto& candidate:pieces_)if(supports(p,candidate)&&p.supportCount<p.supports.size())
            p.supports[p.supportCount++]=candidate.id;
    }
}
OperationResult BuildingWorld::place(const Piece&input){
    Piece p=input;
    if(!p.id||!validPieceKind(p.kind)||!validMaterial(p.material)||!validTransform(p.transform))return {RejectReason::InvalidInput,p.id};
    if(find(p.id))return {RejectReason::DuplicateId,p.id};
    p.transform.yaw=normalizeAngle(p.transform.yaw);p.maxHealth=maximumHealth(p.material);
    if(p.maxHealth<=0)return {RejectReason::InvalidMaterial,p.id};
    if(p.health<=0||p.health>p.maxHealth)p.health=p.maxHealth;
    p.supports.fill(0);p.supportCount=0;
    if(p.kind!=PieceKind::Foundation&&!hasSupport(p))return {RejectReason::MissingSupport,p.id};
    if(overlaps(p))return {RejectReason::Collision,p.id};
    if(p.kind!=PieceKind::Foundation){
        for(const auto&s:pieces_)if(supports(p,s)){
            if(p.supportCount>=p.supports.size())return {RejectReason::InvalidInput,p.id};
            p.supports[p.supportCount++]=s.id;
        }
    }
    pieces_.push_back(p);return {RejectReason::None,p.id};
}
std::vector<std::uint32_t> BuildingWorld::unsupportedAfterRemoving(std::uint32_t id)const{
    // Re-solve the support graph after the requested removal. A piece remains
    // stable while at least one geometrically valid support is itself stable.
    // Starting from foundations prevents unsupported cycles from keeping
    // themselves alive, and correctly preserves multi-supported pieces.
    std::vector<std::uint32_t> stable;
    stable.reserve(pieces_.size());
    for(const auto& p:pieces_) {
        if(p.id!=id && p.kind==PieceKind::Foundation) stable.push_back(p.id);
    }
    bool changed=true;
    while(changed) {
        changed=false;
        for(const auto& p:pieces_) {
            if(p.id==id || p.kind==PieceKind::Foundation ||
               std::find(stable.begin(),stable.end(),p.id)!=stable.end()) continue;
            for(const auto& support:pieces_) {
                if(support.id==id ||
                   std::find(stable.begin(),stable.end(),support.id)==stable.end()) continue;
                if(supports(p,support)) {
                    stable.push_back(p.id);
                    changed=true;
                    break;
                }
            }
        }
    }
    std::vector<std::uint32_t> removed;
    removed.reserve(pieces_.size()-stable.size()+1);
    for(const auto& p:pieces_) {
        if(p.id==id || std::find(stable.begin(),stable.end(),p.id)==stable.end())
            removed.push_back(p.id);
    }
    return removed;
}
OperationResult BuildingWorld::remove(std::uint32_t id,bool cascade){
    if(!find(id))return {RejectReason::MissingSupport,id};
    const auto removal=unsupportedAfterRemoving(id);
    if(removal.size()>1&&!cascade)return {RejectReason::Unsupported,id};
    pieces_.erase(std::remove_if(pieces_.begin(),pieces_.end(),[&](const Piece&p){return std::find(removal.begin(),removal.end(),p.id)!=removal.end();}),pieces_.end());
    rebuildSupportLinks();
    return {RejectReason::None,id};
}
OperationResult BuildingWorld::upgrade(std::uint32_t id,Material m,std::uint32_t actor){
    auto it=std::find_if(pieces_.begin(),pieces_.end(),[&](const Piece&p){return p.id==id;});
    if(it==pieces_.end())return {RejectReason::MissingSupport,id};
    if(!validMaterial(m))return {RejectReason::InvalidMaterial,id};
    if(it->ownerId&&it->ownerId!=actor)return {RejectReason::Unsupported,id};
    if(static_cast<unsigned>(m)<=static_cast<unsigned>(it->material))return {RejectReason::InvalidMaterial,id};
    it->material=m;it->maxHealth=maximumHealth(m);it->health=it->maxHealth;return {RejectReason::None,id};
}
OperationResult BuildingWorld::repair(std::uint32_t id,float amount,std::uint32_t actor){
    auto it=std::find_if(pieces_.begin(),pieces_.end(),[&](const Piece&p){return p.id==id;});
    if(it==pieces_.end())return {RejectReason::MissingSupport,id};
    if(!std::isfinite(amount)||amount<=0)return {RejectReason::InvalidInput,id};
    if(it->ownerId&&it->ownerId!=actor)return {RejectReason::Unsupported,id};
    if(it->health>=it->maxHealth)return {RejectReason::AtMaxHealth,id};
    it->health=std::min(it->maxHealth,it->health+amount);return {RejectReason::None,id};
}
DamageResult BuildingWorld::damage(std::uint32_t id,DamageKind kind,float amount){
    auto it=std::find_if(pieces_.begin(),pieces_.end(),[&](const Piece&p){return p.id==id;});
    if(it==pieces_.end()||!std::isfinite(amount)||amount<=0)return {{RejectReason::InvalidInput,id},0,false};
    if(kind==DamageKind::Firearm)amount*=it->material==Material::Thatch?1.0f:0.15f;
    if(kind==DamageKind::Explosive&&it->material==Material::Armored)amount*=0.35f;
    const float applied=std::min(it->health,amount);it->health-=applied;
    if(it->health<=0){
        const auto removal=unsupportedAfterRemoving(id);
        pieces_.erase(std::remove_if(pieces_.begin(),pieces_.end(),[&](const Piece&p){
            return std::find(removal.begin(),removal.end(),p.id)!=removal.end();
        }),pieces_.end());
        rebuildSupportLinks();
        return {{RejectReason::None,id},applied,true};
    }
    return {{RejectReason::None,id},applied,false};
}
void BuildingWorld::clear(){pieces_.clear();}
bool BuildingWorld::validate(std::string*error)const{
    auto fail=[&](const char*m){if(error)*error=m;return false;};
    for(std::size_t i=0;i<pieces_.size();i++){
        const auto&p=pieces_[i];
        if(!p.id||!validPieceKind(p.kind)||!validMaterial(p.material)||!validTransform(p.transform)||p.supportCount>8)return fail("invalid piece record");
        if(!std::isfinite(p.health)||!std::isfinite(p.maxHealth)||p.maxHealth!=maximumHealth(p.material)||p.health<0||p.health>p.maxHealth)return fail("invalid health");
        for(std::size_t j=i+1;j<pieces_.size();j++){
            if(p.id==pieces_[j].id)return fail("duplicate piece id");
            if(piecesOverlap(p,pieces_[j]))return fail("overlapping pieces");
        }
        if(p.kind!=PieceKind::Foundation&&!hasSupport(p))return fail("unsupported piece");
        std::array<std::uint32_t,8> expected{};std::uint8_t expectedCount=0;
        if(p.kind!=PieceKind::Foundation) {
            for(const auto& candidate:pieces_) if(supports(p,candidate)) {
                if(expectedCount>=expected.size())return fail("too many structural supports");
                expected[expectedCount++]=candidate.id;
            }
        }
        if(p.supportCount!=expectedCount)return fail("support count mismatch");
        for(std::uint8_t n=0;n<expectedCount;n++) {
            if(p.supports[n]!=expected[n])return fail("invalid support reference");
            for(std::uint8_t j=0;j<n;j++)if(p.supports[j]==p.supports[n])return fail("duplicate support reference");
        }
        for(std::size_t n=expectedCount;n<p.supports.size();n++)if(p.supports[n]!=0)return fail("nonzero unused support reference");
    }
    // A support chain is valid only if it ultimately reaches a foundation.
    // This rejects orphaned cycles even when each node has a local neighbour.
    std::vector<std::uint32_t> stable;
    stable.reserve(pieces_.size());
    for(const auto& p:pieces_)if(p.kind==PieceKind::Foundation)stable.push_back(p.id);
    bool changed=true;
    while(changed){
        changed=false;
        for(const auto& p:pieces_){
            if(p.kind==PieceKind::Foundation||std::find(stable.begin(),stable.end(),p.id)!=stable.end())continue;
            for(std::uint8_t n=0;n<p.supportCount;n++){
                if(std::find(stable.begin(),stable.end(),p.supports[n])!=stable.end()){
                    stable.push_back(p.id);changed=true;break;
                }
            }
        }
    }
    if(stable.size()!=pieces_.size())return fail("support graph does not reach a foundation");
    return true;
}
std::vector<std::uint8_t> BuildingWorld::serialize()const{
    std::vector<std::uint8_t> out;out.reserve(12+pieces_.size()*64);
    put32(out,kSaveMagic);put16(out,kSaveVersion);put16(out,0);put32(out,static_cast<std::uint32_t>(pieces_.size()));
    for(const auto&p:pieces_){
        put32(out,p.id);out.push_back(static_cast<std::uint8_t>(p.kind));out.push_back(static_cast<std::uint8_t>(p.material));
        out.push_back(p.supportCount);out.push_back(p.authorized?1:0);
        putFloat(out,p.transform.x);putFloat(out,p.transform.y);putFloat(out,p.transform.z);putFloat(out,p.transform.yaw);
        putFloat(out,p.health);putFloat(out,p.maxHealth);put32(out,p.ownerId);
        for(auto s:p.supports)put32(out,s);
    }return out;
}
bool BuildingWorld::deserialize(const std::uint8_t*data,std::size_t size,std::string*error){
    auto fail=[&](const char*m){if(error)*error=m;return false;};
    if(!data||size<12)return fail("truncated save header");
    const std::uint8_t*p=data,*end=data+size;std::uint32_t magic,count;std::uint16_t version,reserved;
    if(!get32(p,end,magic)||!get16(p,end,version)||!get16(p,end,reserved)||!get32(p,end,count))return fail("truncated save header");
    if(magic!=kSaveMagic||version!=kSaveVersion||reserved!=0||count>100000)return fail("unsupported save format");
    BuildingWorld candidate;
    for(std::uint32_t i=0;i<count;i++){
        Piece v; if(!get32(p,end,v.id)||end-p<4)return fail("truncated piece");
        const auto kind=*p++,material=*p++,supportsCount=*p++,auth=*p++;
        if(supportsCount>v.supports.size()||auth>1)return fail("invalid piece flags");
        v.kind=static_cast<PieceKind>(kind);v.material=static_cast<Material>(material);v.supportCount=supportsCount;v.authorized=auth!=0;
        if(!getFloat(p,end,v.transform.x)||!getFloat(p,end,v.transform.y)||!getFloat(p,end,v.transform.z)||!getFloat(p,end,v.transform.yaw)||
           !getFloat(p,end,v.health)||!getFloat(p,end,v.maxHealth)||!get32(p,end,v.ownerId))return fail("truncated piece data");
        for(auto&s:v.supports)if(!get32(p,end,s))return fail("truncated support list");
        if(!candidate.place(v))return fail("invalid piece in save");
        auto*stored=const_cast<Piece*>(candidate.find(v.id));
        stored->health=v.health;stored->maxHealth=v.maxHealth;stored->ownerId=v.ownerId;stored->authorized=v.authorized;
        stored->supportCount=v.supportCount;stored->supports=v.supports;
    }
    if(p!=end)return fail("trailing save bytes");
    if(!candidate.validate(error))return false;
    pieces_.swap(candidate.pieces_);return true;
}
} // namespace reactor::building_v2
