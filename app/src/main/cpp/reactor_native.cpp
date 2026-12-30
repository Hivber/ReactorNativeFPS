#include <jni.h>
#include <android/bitmap.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstddef>
#include <climits>
#include <atomic>
#include <mutex>
#include <cstring>
#include <cstdint>
#include <utility>
#include <chrono>
#include <unordered_map>
#include <unordered_set>
#include "glb_models.h"
#include "landscape.h"
#include "animal_navigation.h"
#include "physics_world.h"
#include "building_system.h"
#include "cheat_console.h"
#include "inventory_items.h"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,"ReactorFPS",__VA_ARGS__)
static GLuint skyProgram=0;static GLint skyPitchLoc=-1,skyYawLoc=-1,skyAspectLoc=-1,skyFovLoc=-1,skyHdriLoc=-1,skyUseHdriLoc=-1;
static const char* SKY_VS=R"(#version 300 es
precision highp float;
out vec2 vUV;
void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);vUV=p;gl_Position=vec4(p*2.0-1.0,1.0,1.0);})";
static const char* SKY_FS=R"(#version 300 es
precision highp float;
in vec2 vUV;
uniform float uPitch;
uniform float uYaw;
uniform float uAspect;
uniform float uFov;
uniform sampler2D uHdri;
uniform int uUseHdri;
out vec4 fragColor;

float hash3(vec3 p){
    p=fract(p*0.1031);
    p+=dot(p,p.yxz+33.33);
    return fract((p.x+p.y)*p.z);
}
float noise3(vec3 p){
    vec3 i=floor(p),f=fract(p);
    f=f*f*(3.0-2.0*f);
    float n000=hash3(i+vec3(0,0,0));
    float n100=hash3(i+vec3(1,0,0));
    float n010=hash3(i+vec3(0,1,0));
    float n110=hash3(i+vec3(1,1,0));
    float n001=hash3(i+vec3(0,0,1));
    float n101=hash3(i+vec3(1,0,1));
    float n011=hash3(i+vec3(0,1,1));
    float n111=hash3(i+vec3(1,1,1));
    return mix(mix(mix(n000,n100,f.x),mix(n010,n110,f.x),f.y),
               mix(mix(n001,n101,f.x),mix(n011,n111,f.x),f.y),f.z);
}
float cloudFbm(vec3 p){
    float value=0.0,amp=0.5;
    for(int i=0;i<4;i++){
        value+=noise3(p)*amp;
        p=p*2.02+vec3(17.1,9.2,13.7);
        amp*=0.5;
    }
    return value/0.9375;
}
void main(){
    vec2 q=vUV*2.0-1.0;
    float fov=tan(uFov*0.5);
    vec3 cameraRay=normalize(vec3(q.x*uAspect*fov,q.y*fov,-1.0));

    // Build the same camera basis used by look(): sky directions remain world-anchored.
    float cp=cos(uPitch),sp=sin(uPitch),cy=cos(uYaw),sy=sin(uYaw);
    vec3 right=vec3(cy,0.0,-sy);
    vec3 up=vec3(sy*sp,cp,cy*sp);
    vec3 forward=vec3(-sy*cp,sp,-cy*cp);
    vec3 rd=normalize(right*cameraRay.x+up*cameraRay.y-forward*cameraRay.z);

    vec3 sky;
    if(uUseHdri==1){
        vec2 hdriUV=vec2(atan(rd.z,rd.x)*0.15915494+0.5,asin(clamp(rd.y,-1.0,1.0))*0.31830989+0.5);
        sky=texture(uHdri,hdriUV).rgb;
    }else{
        float h=clamp(rd.y*0.5+0.5,0.0,1.0);vec3 horizon=vec3(0.70,0.79,0.84),zenith=vec3(0.105,0.255,0.39);
        sky=mix(horizon,zenith,pow(h,0.78));
        vec3 cloudCoord=rd*vec3(5.2,3.15,5.2)+vec3(13.0,7.0,19.0);
        float broad=cloudFbm(cloudCoord),detail=cloudFbm(cloudCoord*1.85+vec3(4.1,11.3,2.7));
        float cloudDensity=smoothstep(0.505,0.69,broad*0.78+detail*0.22),cloudBand=smoothstep(-0.04,0.28,rd.y)*(1.0-smoothstep(0.88,0.99,rd.y));
        sky=mix(sky,vec3(0.91,0.94,0.95)*(0.90+0.10*clamp(rd.y,0.0,1.0)),cloudDensity*cloudBand*0.72);
        vec3 sunDir=normalize(vec3(-0.38,0.58,-0.72));float sun=max(dot(rd,sunDir),0.0);
        sky+=vec3(1.0,0.79,0.56)*pow(sun,420.0)*2.0+vec3(1.0,0.70,0.48)*pow(sun,20.0)*0.16;
    }
    sky=clamp((sky*(2.51*sky+0.03))/(sky*(2.43*sky+0.59)+0.14),0.0,1.0);
    sky=pow(max(sky,vec3(0.0)),vec3(1.0/2.2));
        fragColor=vec4(sky,1.0);
})";
static void createSkybox();
static void drawSkybox();
struct M4{float v[16];}; struct V3{float x,y,z;};
static M4 ident(){M4 m{};m.v[0]=m.v[5]=m.v[10]=m.v[15]=1;return m;}
static M4 mul(M4 a,M4 b){M4 r{};for(int c=0;c<4;c++)for(int y=0;y<4;y++)for(int k=0;k<4;k++)r.v[c*4+y]+=a.v[k*4+y]*b.v[c*4+k];return r;}
static M4 trans(float x,float y,float z){M4 m=ident();m.v[12]=x;m.v[13]=y;m.v[14]=z;return m;}
static M4 scale(float x,float y,float z){M4 m=ident();m.v[0]=x;m.v[5]=y;m.v[10]=z;return m;}
static M4 rotX(float a){M4 m=ident();float s=sinf(a),c=cosf(a);m.v[5]=c;m.v[6]=s;m.v[9]=-s;m.v[10]=c;return m;}
static M4 rotY(float a){M4 m=ident();float s=sinf(a),c=cosf(a);m.v[0]=c;m.v[2]=-s;m.v[8]=s;m.v[10]=c;return m;}
static M4 rotZ(float a){M4 m=ident();float s=sinf(a),c=cosf(a);m.v[0]=c;m.v[1]=s;m.v[4]=-s;m.v[5]=c;return m;}
static M4 trs(float x,float y,float z,float rx,float ry,float rz,float sx,float sy,float sz){return mul(trans(x,y,z),mul(rotY(ry),mul(rotZ(rz),mul(rotX(rx),scale(sx,sy,sz)))));}
static M4 perspective(float f,float a,float n,float z){M4 m{};float q=1/tanf(f*.5f);m.v[0]=q/a;m.v[5]=q;m.v[10]=(z+n)/(n-z);m.v[11]=-1;m.v[14]=2*z*n/(n-z);return m;}
static V3 norm(V3 a){float l=sqrtf(a.x*a.x+a.y*a.y+a.z*a.z);return {a.x/l,a.y/l,a.z/l};}
static V3 sub(V3 a,V3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static M4 look(V3 e,V3 c,V3 up){V3 f=norm(sub(c,e)),s=norm(cross(f,up)),u=cross(s,f);M4 m=ident();m.v[0]=s.x;m.v[1]=u.x;m.v[2]=-f.x;m.v[4]=s.y;m.v[5]=u.y;m.v[6]=-f.y;m.v[8]=s.z;m.v[9]=u.z;m.v[10]=-f.z;m.v[12]=-(s.x*e.x+s.y*e.y+s.z*e.z);m.v[13]=-(u.x*e.x+u.y*e.y+u.z*e.z);m.v[14]=f.x*e.x+f.y*e.y+f.z*e.z;return m;}
static float px=0,pz=13,yaw=0,pitch=0,aspect=1;
// Keep the camera just short of the singular straight-up/down orientation.
static constexpr float kCameraPitchLimit=1.55334306f; // 89 degrees
static bool thirdPersonView=false;static int shotFlashTicks=0;static int ammo=30,reserveAmmo=120,kills=0;static std::atomic<int> hudAmmo{30},hudReserve{120},hudKills{0},hudHealth{100},hudReloadTicks{0},hudHunger{100},hudThirst{100},hudFood{0},hudWater{0};static int playerHealth=100,enemyAttackCooldown=0,healthRegenDelay=0,healthRegenTick=0;
static std::atomic<int> cheatFlags{0};
static constexpr int CHEAT_FREE_BUILD=1,CHEAT_GOD_MODE=2,CHEAT_FREEZE_SURVIVAL=4,CHEAT_INFINITE_AMMO=8;
static constexpr int CHEAT_NO_RECOIL=16,CHEAT_NO_SPREAD=32,CHEAT_DAMAGE_BOOST=64,CHEAT_RAPID_FIRE=128,CHEAT_SPEED_BOOST=256,CHEAT_HIGH_JUMP=512,CHEAT_ROCKET_AMMO=1024;static float playerDeathElapsed=-1.0f;static std::atomic<bool> pendingRespawn{false};static int playerHunger=100,playerThirst=100,foodSupplies=0,waterSupplies=0,hungerDrainTicks=0,thirstDrainTicks=0,survivalDamageTicks=0;
static int inventoryStone=0,inventoryIronOre=0,inventoryCoal=0,inventoryWood=0;
static std::atomic<int> hudStone{0},hudIronOre{0},hudCoal{0},hudWood{0},hudSelectedTool{0};

struct InventoryStack{int item=0;int quantity=0;};
struct InventoryLootEntry{int item=0;int amount=0;};
static constexpr int INVENTORY_SLOT_COUNT=24;

static InventoryStack inventorySlots[INVENTORY_SLOT_COUNT]{};
static std::atomic<int> hudInventorySlots[INVENTORY_SLOT_COUNT*2]{};
static std::mutex inventoryCommandMutex;
struct InventoryCommand{int from;int to;int amount;};
static std::vector<InventoryCommand> inventoryMoveCommands;
static bool nativeStateInitialized=false;
static int inventoryCount(int item){
 int total=0;for(const auto& slot:inventorySlots)if(slot.item==item)total+=slot.quantity;return total;
}
static int inventoryInsert(int item,int amount){
 if(!isValidInventoryItem(item)||amount<=0)return 0;
 const int stackLimit=inventoryStackLimit(item);
 int remaining=amount;
 for(auto& slot:inventorySlots){
  if(slot.item==item&&slot.quantity<stackLimit){
   const int moved=std::min(remaining,stackLimit-slot.quantity);
   slot.quantity+=moved;remaining-=moved;
   if(remaining==0)break;
  }
 }
 for(auto& slot:inventorySlots){
  if(remaining==0)break;
  if(slot.quantity==0){
   const int moved=std::min(remaining,stackLimit);
   slot.item=item;slot.quantity=moved;remaining-=moved;
  }
 }
 return amount-remaining;
}
static int inventoryExtract(int item,int amount){
 if(!isValidInventoryItem(item)||amount<=0)return 0;
 int remaining=amount;
 for(auto& slot:inventorySlots){if(slot.item!=item||slot.quantity<=0)continue;int moved=std::min(remaining,slot.quantity);slot.quantity-=moved;remaining-=moved;if(slot.quantity==0)slot.item=0;if(remaining==0)break;}
 return amount-remaining;
}
static bool inventoryCanInsert(int item,int amount){
 if(!isValidInventoryItem(item)||amount<=0)return false;
 int capacity=0,limit=inventoryStackLimit(item);
 for(const auto& slot:inventorySlots){
  if(slot.item==item)capacity+=std::max(0,limit-slot.quantity);
  else if(slot.item==0)capacity+=limit;
  if(capacity>=amount)return true;
 }
 return false;
}
struct CraftRecipe { int inputA,inputACount,inputB,inputBCount,inputC,inputCCount,output,outputCount; };
static constexpr CraftRecipe kCraftRecipes[] = {
 {ITEM_CLOTH,3,ITEM_ROPE,1,0,0,ITEM_BANDAGE,2},
 {ITEM_CLOTH,4,ITEM_SCRAP_METAL,2,ITEM_MECHANICAL_PARTS,1,ITEM_MEDKIT,1},
 {ITEM_CLOTH,2,0,0,0,0,ITEM_ROPE,1}
};
static void syncInventoryCounters();
static bool craftInventoryRecipe(int recipeId){
 if(recipeId<1||recipeId>static_cast<int>(sizeof(kCraftRecipes)/sizeof(kCraftRecipes[0])))return false;
 const CraftRecipe& r=kCraftRecipes[recipeId-1];
 if(inventoryCount(r.inputA)<r.inputACount||
    (r.inputB>0&&inventoryCount(r.inputB)<r.inputBCount)||
    (r.inputC>0&&inventoryCount(r.inputC)<r.inputCCount)||
    !inventoryCanInsert(r.output,r.outputCount))return false;
 if(inventoryExtract(r.inputA,r.inputACount)!=r.inputACount)return false;
 if(r.inputB>0&&inventoryExtract(r.inputB,r.inputBCount)!=r.inputBCount){inventoryInsert(r.inputA,r.inputACount);return false;}
 if(r.inputC>0&&inventoryExtract(r.inputC,r.inputCCount)!=r.inputCCount){
  if(r.inputB>0)inventoryInsert(r.inputB,r.inputBCount);
  inventoryInsert(r.inputA,r.inputACount);return false;
 }
 if(inventoryInsert(r.output,r.outputCount)!=r.outputCount){
  if(r.inputC>0)inventoryInsert(r.inputC,r.inputCCount);
  if(r.inputB>0)inventoryInsert(r.inputB,r.inputBCount);
  inventoryInsert(r.inputA,r.inputACount);return false;
 }
 syncInventoryCounters();return true;
}
static void syncInventoryCounters(){
 inventoryStone=inventoryCount(ITEM_STONE);inventoryIronOre=inventoryCount(ITEM_IRON_ORE);
 inventoryCoal=inventoryCount(ITEM_COAL);inventoryWood=inventoryCount(ITEM_WOOD);
 foodSupplies=inventoryCount(ITEM_FOOD);waterSupplies=inventoryCount(ITEM_WATER);
 hudStone.store(inventoryStone,std::memory_order_relaxed);hudIronOre.store(inventoryIronOre,std::memory_order_relaxed);
 hudCoal.store(inventoryCoal,std::memory_order_relaxed);hudWood.store(inventoryWood,std::memory_order_relaxed);
 hudFood.store(foodSupplies,std::memory_order_relaxed);hudWater.store(waterSupplies,std::memory_order_relaxed);
 for(int i=0;i<INVENTORY_SLOT_COUNT;i++){hudInventorySlots[i*2].store(inventorySlots[i].item,std::memory_order_relaxed);hudInventorySlots[i*2+1].store(inventorySlots[i].quantity,std::memory_order_relaxed);}
}
static int addInventoryItem(int item,int amount){int added=inventoryInsert(item,amount);if(added>0)syncInventoryCounters();return added;}
static bool inventoryCanInsertBatch(const InventoryLootEntry* entries,int count){
 if(count<0||count>16||(count>0&&!entries))return false;
 InventoryStack preview[INVENTORY_SLOT_COUNT];
 for(int i=0;i<INVENTORY_SLOT_COUNT;i++)preview[i]=inventorySlots[i];
 for(int entry=0;entry<count;entry++){
  const int item=entries[entry].item,amount=entries[entry].amount;
  if(!isValidInventoryItem(item)||amount<=0)return false;
  const int limit=inventoryStackLimit(item);int remaining=amount;
  for(auto& slot:preview){
   if(slot.item!=item||slot.quantity>=limit)continue;
   const int moved=std::min(remaining,limit-slot.quantity);
   slot.quantity+=moved;remaining-=moved;if(remaining==0)break;
  }
  for(auto& slot:preview){
   if(remaining==0)break;
   if(slot.quantity!=0)continue;
   const int moved=std::min(remaining,limit);
   slot.item=item;slot.quantity=moved;remaining-=moved;
  }
  if(remaining>0)return false;
 }
 return true;
}
static bool inventoryInsertBatch(const InventoryLootEntry* entries,int count){
 if(!inventoryCanInsertBatch(entries,count))return false;
 for(int i=0;i<count;i++){
  if(inventoryInsert(entries[i].item,entries[i].amount)!=entries[i].amount){
   LOGI("ERROR inventory batch transaction diverged after successful capacity preflight");
   return false;
  }
 }
 if(count>0)syncInventoryCounters();
 return true;
}
static int removeInventoryItem(int item,int amount){int removed=inventoryExtract(item,amount);if(removed>0)syncInventoryCounters();return removed;}
static bool moveInventorySlots(int from,int to,int amount=-1){
 if(from<0||from>=INVENTORY_SLOT_COUNT||to<0||to>=INVENTORY_SLOT_COUNT||from==to)return false;
 auto& source=inventorySlots[from];auto& target=inventorySlots[to];
 if(source.item==0||source.quantity<=0)return false;
 if(amount>0){if(target.item!=0&&target.item!=source.item)return false;int moved=std::min(std::min(amount,source.quantity),target.item==0?inventoryStackLimit(source.item):inventoryStackLimit(source.item)-target.quantity);if(moved<=0)return false;if(target.item==0)target.item=source.item;target.quantity+=moved;source.quantity-=moved;if(source.quantity==0)source.item=0;}
 else if(target.item==0){target=source;source=InventoryStack{};}
 else if(target.item==source.item&&target.quantity<inventoryStackLimit(source.item)){int moved=std::min(source.quantity,inventoryStackLimit(source.item)-target.quantity);target.quantity+=moved;source.quantity-=moved;if(source.quantity==0)source.item=0;}
 else std::swap(source,target);
 syncInventoryCounters();return true;
}
static int selectedTool=0;static bool moving=false,lookActive=false,fireHeld=false,hudFireHeld=false,aimHeld=false,crouched=false;static float joyX=0,joyY=0,lastX=0,lastY=0;static int cooldown=0;static std::atomic<int> shotEvents{0},reloadEvents{0};
static std::atomic<int> pendingConsumableUses[21]{};
static std::atomic<int> stoneImpactEvents{0},woodImpactEvents{0},buildingImpactEvents{0},lastBuildingImpactTier{2};static bool firearmSelected=false;static std::atomic<int> pendingFoodUses{0},pendingWaterUses{0},pendingAmmoCrafts{0};
static std::atomic<int> pendingRecipeCrafts[4]{};static float jumpOffset=0,jumpVelocity=0,recoilKick=0,weaponKick=0,animClock=0;static std::atomic<bool> jumpRequested{false};static int reloadTicks=0;static int weaponSwitchCooldownTicks=0;static int toolSwingTicks=0,toolSwingCooldownTicks=0;static std::atomic<int> toolSwingEvents{0};
static float simulationAccumulator=0.f;
static std::mutex weaponTransformMutex;
static M4 publishedWeaponTransform=ident();
static M4 currentWeaponTransform();
// Camera-only feedback: never feeds back into player physics or jump parameters.
static float cameraFovCurrent=1.18f,cameraImpactOffset=0.0f;
static bool cameraWasGrounded=true;
// Keep movement FOV feedback, but do not add a walking camera-bob offset.
static float cameraVerticalFeedback(){return cameraImpactOffset;}
static void updateCameraFeedback(bool grounded){
 const float dt=1.0f/60.0f;
 const float targetFov=(aimHeld&&!thirdPersonView)?0.78f:(moving?1.22f:1.18f);
 const float fovBlend=1.0f-expf(-8.0f*dt);
 cameraFovCurrent+=(targetFov-cameraFovCurrent)*fovBlend;
 if(!cameraWasGrounded&&grounded)cameraImpactOffset=-0.028f;
 cameraImpactOffset*=expf(-13.0f*dt);
 cameraWasGrounded=grounded;
}
static float fallbackVelocityX=0.0f,fallbackVelocityZ=0.0f;
static std::chrono::steady_clock::time_point lastFrameTimestamp{};
struct TouchState{bool active=false;int mode=0;float originX=0,originY=0,lastX=0,lastY=0;};static TouchState touches[32];
static void clearTouches(){for(auto &t:touches)t=TouchState{};moving=lookActive=false;fireHeld=hudFireHeld;aimHeld=false;joyX=joyY=0;}
static void updateTouch(int id,int action,float x,float y,int w,int h){
 if(id<0||id>=32)return;float nx=x/(float)std::max(1,w),ny=y/(float)std::max(1,h);TouchState &t=touches[id];
 if(action==0){t=TouchState{};t.active=true;t.originX=t.lastX=x;t.originY=t.lastY=y;if(nx<.38f&&ny>.48f){t.mode=1;t.originX=w*.16f;t.originY=h*.77f;moving=true;joyX=std::max(-1.f,std::min(1.f,(x-t.originX)/std::max(1.f,w*.13f)));joyY=std::max(-1.f,std::min(1.f,(t.originY-y)/std::max(1.f,h*.22f)));}else{t.mode=2;lookActive=true;}}
 else if(action==1&&t.active){if(t.mode==1){joyX=std::max(-1.f,std::min(1.f,(x-t.originX)/std::max(1.f,w*.13f)));joyY=std::max(-1.f,std::min(1.f,(t.originY-y)/std::max(1.f,h*.22f)));}else if(t.mode==2){float dx=x-t.lastX,dy=y-t.lastY;yaw-=dx*.006f;pitch=std::max(-kCameraPitchLimit,std::min(kCameraPitchLimit,pitch-dy*.005f));}t.lastX=x;t.lastY=y;}
 else if(action==2){t=TouchState{};moving=lookActive=false;fireHeld=hudFireHeld;joyX=joyY=0;for(const auto &p:touches)if(p.active){if(p.mode==1)moving=true;if(p.mode==2)lookActive=true;if(p.mode==3)fireHeld=true;}for(const auto &p:touches)if(p.active&&p.mode==1){joyX=std::max(-1.f,std::min(1.f,(p.lastX-p.originX)/std::max(1.f,w*.13f)));joyY=std::max(-1.f,std::min(1.f,(p.originY-p.lastY)/std::max(1.f,h*.22f)));break;}}
}
static void tryInteractTarget();
static void tryHarvestTarget();
static void addWorldImpactMark(V3 position,V3 normal,float spin);
static void spawnAnimals(uint64_t seed);
static void updateAnimals();
static void updateCheatDrops();
static void updateRocketProjectiles();
static void drawAnimals(M4 vp,V3 eye);
static bool findTargetDrop(size_t& best,float& bestDistance);
static void beginToolSwing(){
 if(firearmSelected||toolSwingTicks>0||toolSwingCooldownTicks>0)return;
 toolSwingTicks=24;
 toolSwingCooldownTicks=42;
 toolSwingEvents.fetch_add(1,std::memory_order_relaxed);
}
static void switchEquipment(int tool){
 if(tool<0||tool>2||weaponSwitchCooldownTicks>0||tool==selectedTool)return;
 if(reloadTicks>0){reloadTicks=0;hudReloadTicks.store(0,std::memory_order_relaxed);}
 weaponSwitchCooldownTicks=12;
 fireHeld=false;hudFireHeld=false;toolSwingTicks=0;
 selectedTool=tool;firearmSelected=(tool==2);hudSelectedTool.store(selectedTool,std::memory_order_relaxed);
}
static void hudControl(int control,bool down){
 switch(control){
 case 1:
  if(down){
   if(firearmSelected){hudFireHeld=true;fireHeld=true;for(const auto &p:touches)if(p.active&&p.mode==3)fireHeld=true;}
   else{hudFireHeld=false;fireHeld=false;beginToolSwing();}
  }else{hudFireHeld=false;fireHeld=false;for(const auto &p:touches)if(p.active&&p.mode==3&&firearmSelected)fireHeld=true;}
  break;
 case 2: aimHeld=down;break;
 case 3: if(down)jumpRequested.store(true,std::memory_order_relaxed);break;
 case 4: if(down)crouched=!crouched;break;
 case 5: if(down&&firearmSelected&&ammo<30&&reserveAmmo>0&&reloadTicks==0){reloadTicks=72;reloadEvents.fetch_add(1);hudReloadTicks.store(reloadTicks);}break;
 case 50: if(down)switchEquipment(2);break;
 case 51: if(down)switchEquipment(0);break;
 case 52: if(down)switchEquipment(1);break;
 case 7: if(down)thirdPersonView=!thirdPersonView;break;
 case 8: if(down)tryInteractTarget();break;
 case 9: if(down&&removeInventoryItem(ITEM_FOOD,1)>0){playerHunger=std::min(100,playerHunger+35);hudHunger.store(playerHunger);healthRegenDelay=0;}break;
 case 10: if(down&&removeInventoryItem(ITEM_WATER,1)>0){playerThirst=std::min(100,playerThirst+40);hudThirst.store(playerThirst);}break;
 default:break;
 }
}

static GLuint sh(GLenum t,const char*s){GLuint x=glCreateShader(t);glShaderSource(x,1,&s,nullptr);glCompileShader(x);GLint ok=0;glGetShaderiv(x,GL_COMPILE_STATUS,&ok);if(!ok){char b[1024];glGetShaderInfoLog(x,1024,nullptr,b);LOGI("shader %s",b);}return x;}
static void createSkybox(){GLuint vs=sh(GL_VERTEX_SHADER,SKY_VS),fs=sh(GL_FRAGMENT_SHADER,SKY_FS);skyProgram=glCreateProgram();glAttachShader(skyProgram,vs);glAttachShader(skyProgram,fs);glLinkProgram(skyProgram);glDeleteShader(vs);glDeleteShader(fs);GLint ok=0;glGetProgramiv(skyProgram,GL_LINK_STATUS,&ok);if(!ok){char log[1024];glGetProgramInfoLog(skyProgram,sizeof(log),nullptr,log);LOGI("skybox link: %s",log);glDeleteProgram(skyProgram);skyProgram=0;return;}skyPitchLoc=glGetUniformLocation(skyProgram,"uPitch");skyYawLoc=glGetUniformLocation(skyProgram,"uYaw");skyAspectLoc=glGetUniformLocation(skyProgram,"uAspect");skyFovLoc=glGetUniformLocation(skyProgram,"uFov");skyHdriLoc=glGetUniformLocation(skyProgram,"uHdri");skyUseHdriLoc=glGetUniformLocation(skyProgram,"uUseHdri");}
static void drawSkybox(){if(!skyProgram)return;glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glUseProgram(skyProgram);glUniform1f(skyPitchLoc,std::min(kCameraPitchLimit,std::max(-kCameraPitchLimit,pitch+recoilKick)));glUniform1f(skyYawLoc,yaw);glUniform1f(skyAspectLoc,aspect);glUniform1f(skyFovLoc,cameraFovCurrent);GLuint hdri=landscapeSkyTexture();glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_2D,hdri);glUniform1i(skyHdriLoc,5);glUniform1i(skyUseHdriLoc,hdri?1:0);glDrawArrays(GL_TRIANGLES,0,3);glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);}

struct WorldProp{uint32_t id;int modelIndex;float x,z,yaw,scale;bool opened=false;int harvestHits=0;int harvestHitsRequired=0;uint32_t colliderHandle=0;};
struct PropModelInfo{const char* name;float targetHeight,centerX,centerZ,minY,baseScale,radiusXZ,halfX,halfZ;bool ready;float halfY=0.f,boundsCenterX=0.f,boundsCenterY=0.f,boundsCenterZ=0.f;float baseCenterX=0.f,baseCenterZ=0.f;bool baseCenterReady=false;bool hasImportedGeometry=false;};
static constexpr float TREE_TRUNK_COLLIDER_RADIUS=0.36f;
static constexpr float TREE_GROUND_SINK=0.12f;
static constexpr float TREE_COLLIDER_HEIGHT_RATIO=0.72f;
static constexpr int PROP_MODEL_COUNT=22;
static PropModelInfo propModelInfo[PROP_MODEL_COUNT]={
 {"barrel",1.25f,0,0,0,1,0,0,0,false},
 {"ammo_box",.62f,0,0,0,1,0,0,0,false},
 {"treasure_chest",.82f,0,0,0,1,0,0,0,false},
 {"stone",1.25f,0,0,0,1,0,0,0,false},
 {"iron_ore",1.35f,0,0,0,1,0,0,0,false},
 {"coal_burlap",1.00f,0,0,0,1,0,0,0,false},
 {"wooden_box",.82f,0,0,0,1,0,0,0,false},
 {"wooden_storage_box",.72f,0,0,0,1,0,0,0,false},
 {"bonfire",.58f,0,0,0,1,0,0,0,false},
 {"cliff_shrub",3.075f,0,0,0,1,0,0,0,false},
 {"dry_grass",.462f,0,0,0,1,0,0,0,false},
 {"reserved_legacy_11",0.0f,0,0,0,1,0,0,0,false},
 {"reserved_legacy_12",0.0f,0,0,0,1,0,0,0,false},
 {"sakura_tree",32.0f,0,0,0,1,0,0,0,false},
 {"removed_monument_building",5.6f,0,0,0,1,0,0,0,false},
 {"box",.55f,0,0,0,1,0,0,0,false},
 {"bazooka_rocket_launcher_low_poly",.22f,0,0,0,1,0,0,0,false},
 {"cc0_free_low_poly_military_crate",.78f,0,0,0,1,0,0,0,false},
 {"openable_crate__loot_box___chest",.92f,0,0,0,1,0,0,0,false},
 {"quiver_tree",2.5f,0,0,0,1,0,0,0,false},
 {"coconut_palm",6.0f,0,0,0,1,0,0,0,false},
 {"peach_tree",4.0f,0,0,0,1,0,0,0,false},
};
static inline bool isTreeModelIndex(int modelIndex){return modelIndex==13||modelIndex==19||modelIndex==20||modelIndex==21;}
static std::vector<WorldProp> worldProps;
struct BuiltPiece {
 uint32_t id=0; int type=0; int materialTier=2; float x=0.f,z=0.f,yaw=0.f,baseY=0.f; float health=500.f,maxHealth=500.f; uint32_t collider=0; uint32_t networkId=0;
 uint32_t socketOccupants[4]{}; // +Z, +X, -Z, -X; occupant piece IDs, zero means free
};
static std::vector<BuiltPiece> builtPieces;
// Revisioned 3 m spatial hash. Its cached vector indices are valid only until
// the next add/remove/restore mutation; all callers hold buildingMutex.
static constexpr float kBuildingSpatialCellSize=3.0f;
static std::uint64_t buildingSpatialRevision=1,buildingSpatialIndexedRevision=0;
static std::unordered_map<std::uint64_t,std::vector<std::size_t>> buildingSpatialCells;
static std::uint64_t buildingSpatialCellKey(int x,int z){
 return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x))<<32)|static_cast<std::uint32_t>(z);
}
static void invalidateBuildingSpatialIndex(){
 ++buildingSpatialRevision;
 if(buildingSpatialRevision==0){buildingSpatialRevision=1;buildingSpatialIndexedRevision=0;}
}
static void ensureBuildingSpatialIndex(){
 if(buildingSpatialIndexedRevision==buildingSpatialRevision)return;
 buildingSpatialCells.clear();buildingSpatialCells.reserve(builtPieces.size()*2+1);
 for(std::size_t i=0;i<builtPieces.size();++i){
  const auto&p=builtPieces[i];if(!std::isfinite(p.x)||!std::isfinite(p.z))continue;
  const int cx=static_cast<int>(std::floor(p.x/kBuildingSpatialCellSize));
  const int cz=static_cast<int>(std::floor(p.z/kBuildingSpatialCellSize));
  buildingSpatialCells[buildingSpatialCellKey(cx,cz)].push_back(i);
 }
 buildingSpatialIndexedRevision=buildingSpatialRevision;
}
static void queryBuildingSpatialRange(float minX,float maxX,float minZ,float maxZ,std::vector<std::size_t>& out){
 out.clear();if(!std::isfinite(minX)||!std::isfinite(maxX)||!std::isfinite(minZ)||!std::isfinite(maxZ))return;
 if(minX>maxX)std::swap(minX,maxX);if(minZ>maxZ)std::swap(minZ,maxZ);
 ensureBuildingSpatialIndex();
 const int x0=static_cast<int>(std::floor(minX/kBuildingSpatialCellSize)),x1=static_cast<int>(std::floor(maxX/kBuildingSpatialCellSize));
 const int z0=static_cast<int>(std::floor(minZ/kBuildingSpatialCellSize)),z1=static_cast<int>(std::floor(maxZ/kBuildingSpatialCellSize));
 // Each piece is stored in exactly one center cell, and every cell is
 // visited once, so no O(total-buildings) deduplication buffer is needed.
 for(int z=z0;z<=z1;++z)for(int x=x0;x<=x1;++x){
  const auto it=buildingSpatialCells.find(buildingSpatialCellKey(x,z));
  if(it!=buildingSpatialCells.end())out.insert(out.end(),it->second.begin(),it->second.end());
 }
}
static void queryBuildingRayCandidates(const V3& origin,const V3& direction,float maxDistance,std::vector<std::size_t>& out){
 if(!std::isfinite(maxDistance)||maxDistance<=0.0f){out.clear();return;}
 constexpr float kBuildingBroadPhasePadding=2.25f;
 const float endX=origin.x+direction.x*maxDistance;
 const float endZ=origin.z+direction.z*maxDistance;
 queryBuildingSpatialRange(std::min(origin.x,endX)-kBuildingBroadPhasePadding,
                           std::max(origin.x,endX)+kBuildingBroadPhasePadding,
                           std::min(origin.z,endZ)-kBuildingBroadPhasePadding,
                           std::max(origin.z,endZ)+kBuildingBroadPhasePadding,out);
}
static bool rebuildBuildingSocketOccupancy(std::vector<BuiltPiece>& pieces){
 using namespace reactor::building;
 std::vector<NetworkPiece> nodes;nodes.reserve(pieces.size());
 for(const auto&p:pieces)nodes.push_back({p.id,p.type==0?PieceType::Foundation:PieceType::Wall,{p.x,p.z,p.yaw},p.baseY});
 std::vector<FoundationSocketState> states;
 if(!rebuildFoundationSocketStates(nodes.data(),nodes.size(),&states))return false;
 for(std::size_t i=0;i<pieces.size();++i){
  for(int edge=0;edge<4;++edge)pieces[i].socketOccupants[edge]=pieces[i].type==0?states[i].occupantIds[edge]:0;
 }
 return true;
}
static bool rebuildLiveBuildingSocketOccupancy(){return rebuildBuildingSocketOccupancy(builtPieces);}
static void rebuildBuildingNetworkIds(){
 using namespace reactor::building;
 std::vector<NetworkPiece> nodes;nodes.reserve(builtPieces.size());
 for(const auto&p:builtPieces)nodes.push_back({p.id,p.type==0?PieceType::Foundation:PieceType::Wall,{p.x,p.z,p.yaw},p.baseY});
 const auto ids=buildNetworkComponentIds(nodes.data(),nodes.size());
 for(std::size_t i=0;i<builtPieces.size()&&i<ids.size();++i)builtPieces[i].networkId=ids[i];
}
static void pushCombatEvent(int kind,int damage,float x,float y,float z,int itemId=0);
static void pruneUnsupportedWalls();
static std::mutex buildingMutex;
static bool raycastBuiltPiece(const BuiltPiece& p,const V3& o,const V3& d,float maxD,float* distance,V3* point){
 if(!distance||!point||maxD<=0.f)return false;const float c=cosf(p.yaw),sn=sinf(p.yaw),dx=o.x-p.x,dz=o.z-p.z;
 const float ro[3]={dx*c+dz*sn,o.y,-dx*sn+dz*c},rd[3]={d.x*c+d.z*sn,d.y,-d.x*sn+d.z*c};
 const float hy=p.type==0?.25f:1.5f,hz=p.type==0?1.5f:.15f,mn[3]={-1.5f,p.baseY,-hz},mx[3]={1.5f,p.baseY+2.f*hy,hz};
 float lo=0.f,hi=maxD;for(int a=0;a<3;a++){if(fabsf(rd[a])<1e-7f){if(ro[a]<mn[a]||ro[a]>mx[a])return false;continue;}float x=(mn[a]-ro[a])/rd[a],y=(mx[a]-ro[a])/rd[a];if(x>y)std::swap(x,y);lo=std::max(lo,x);hi=std::min(hi,y);if(lo>hi)return false;}
 float t=lo>.02f?lo:hi;if(t<=.02f||t>maxD)return false;*distance=t;*point={o.x+d.x*t,o.y+d.y*t,o.z+d.z*t};return true;
}
enum BuildingAttackType : int { BUILDING_ATTACK_PICKAXE=0, BUILDING_ATTACK_HATCHET=1, BUILDING_ATTACK_PISTOL=2, BUILDING_ATTACK_ROCKET=3 };
struct BuildingMaterialProfile {
 float maxHealth;
 float pickaxeDamage;
 float hatchetDamage;
 float pistolDamage;
 float rocketDamage;
};
// One exterior damage profile is used for every hit point and orientation.
// No front/back, inner/outer, soft-side, or hard-side calculation is performed.
static constexpr BuildingMaterialProfile kBuildingMaterialProfiles[] = {
 {10.f,25.f,18.f,1.0f,18.f},       // Twig
 {250.f,5.f,3.f,0.50f,180.f},       // Wood
 {500.f,0.50f,0.25f,0.07f,95.f},    // Stone: weak tools and pistol rounds have little effect
 {1000.f,0.8f,0.4f,0.036f,70.f},    // Iron / sheet metal
 {2000.f,0.35f,0.18f,0.016f,48.f}, // Steel / armored
 {3000.f,0.15f,0.08f,0.008f,35.f}  // Titanium
};
static float buildingDamageFor(const BuiltPiece& piece,BuildingAttackType attack){
 if(piece.materialTier<0||piece.materialTier>=static_cast<int>(sizeof(kBuildingMaterialProfiles)/sizeof(kBuildingMaterialProfiles[0])))return 0.f;
 const auto& profile=kBuildingMaterialProfiles[piece.materialTier];
 switch(attack){
  case BUILDING_ATTACK_PICKAXE:return profile.pickaxeDamage;
  case BUILDING_ATTACK_HATCHET:return profile.hatchetDamage;
  case BUILDING_ATTACK_PISTOL:return profile.pistolDamage;
  case BUILDING_ATTACK_ROCKET:return profile.rocketDamage;
  default:return 0.f;
 }
}
static bool tryDamageBuiltPieceAlongRay(const V3& origin,const V3& dir,float maxD,BuildingAttackType attack,float damageMultiplier=1.0f){
 if(maxD<=0.f)return false;
 std::lock_guard<std::mutex> buildingLock(buildingMutex);
 static thread_local std::vector<std::size_t> candidates;
 queryBuildingRayCandidates(origin,dir,maxD,candidates);
 size_t best=builtPieces.size();float bestD=maxD;V3 hit{};
 for(const std::size_t i:candidates){if(i>=builtPieces.size())continue;float d=0;V3 p{};if(raycastBuiltPiece(builtPieces[i],origin,dir,bestD,&d,&p)){best=i;bestD=d;hit=p;}}
 if(best>=builtPieces.size())return false;
 BuiltPiece& piece=builtPieces[best];const float damage=buildingDamageFor(piece,attack)*std::max(1.0f,std::min(20.0f,damageMultiplier));if(damage<=0.f)return false;
 const float applied=std::min(piece.health,damage);piece.health=std::max(0.f,piece.health-applied);
 pushCombatEvent(piece.health<=0.f?1:0,std::max(1,(int)ceilf(applied)),hit.x,hit.y,hit.z);
 buildingImpactEvents.fetch_add(1,std::memory_order_relaxed);lastBuildingImpactTier.store(piece.materialTier,std::memory_order_relaxed);
 addWorldImpactMark(hit,{-dir.x,-dir.y,-dir.z},std::fmod((float)(piece.id*13u+static_cast<uint32_t>(piece.health*10.f))*2.3999632f,6.2831853f));
 if(piece.health<=0.f){if(piece.collider)physicsWorldRemoveBuilding(piece.collider);builtPieces.erase(builtPieces.begin()+static_cast<std::ptrdiff_t>(best));pruneUnsupportedWalls();invalidateBuildingSpatialIndex();rebuildLiveBuildingSocketOccupancy();rebuildBuildingNetworkIds();}
 return true;
}
static bool tryDamageBuiltPiece(float maxD,BuildingAttackType attack,float damageMultiplier=1.0f){
 const float rp=std::min(kCameraPitchLimit,std::max(-kCameraPitchLimit,pitch+recoilKick));
 V3 origin{px,landscapeHeight(px,pz)+(crouched?1.12f:1.65f)+jumpOffset,pz};
 V3 dir=norm({-sinf(yaw)*cosf(rp),sinf(rp),-cosf(yaw)*cosf(rp)});
 if(thirdPersonView){V3 cam{origin.x-dir.x*3.6f,origin.y+1.05f,origin.z-dir.z*3.6f};V3 target{origin.x+dir.x*2.2f,origin.y+dir.y*1.45f,origin.z+dir.z*2.2f};dir=norm(sub(target,cam));origin=cam;}
 return tryDamageBuiltPieceAlongRay(origin,dir,maxD,attack,damageMultiplier);
}

static uint32_t nextBuiltPieceId=1;
static float buildingYawOffset=0.0f;
// Capture the player's facing once when a build-piece preview is selected.
// Camera/player turning must not continuously rotate the ghost; only the rotate button changes the offset.
static float buildingPreviewBaseYaw=0.0f;
static int buildingPreviewType=-1;

// A wall is attached to one of the four perimeter sockets of a foundation.
// Side order is +Z, +X, -Z, -X in foundation-local space.
struct BuildingWallSocket { float x=0.0f,z=0.0f,yaw=0.0f,distance=0.0f; int side=-1; };
static bool resolveWallSocket(const BuiltPiece& foundation,float targetX,float targetZ,
                              float rotationOffset,BuildingWallSocket* out){
 if(!out||foundation.type!=0)return false;
 const int quarterTurns=static_cast<int>(lroundf(rotationOffset/1.5707963267948966f));
 reactor::building::WallSocket socket{};
 if(!reactor::building::resolveWallSocket({foundation.x,foundation.z,foundation.yaw},
      targetX,targetZ,quarterTurns,&socket,2.45f))return false;
 out->x=socket.x;out->z=socket.z;out->yaw=socket.yawRadians;
 out->distance=socket.distance;out->side=static_cast<int>(socket.edge);
 return true;
}
// The wall's front normal faces the builder, independently of camera yaw.
static float wallYawFacingPlayer(const BuildingWallSocket& socket){
 return reactor::building::wallYawFacingBuilder(socket.yaw,socket.x,socket.z,px,pz);
}
static bool wallSupportedByFoundation(const BuiltPiece& wall,const BuiltPiece& foundation){
 return reactor::building::wallSupportedByFoundation(
     {wall.x,wall.z,wall.yaw},wall.baseY,
     {foundation.x,foundation.z,foundation.yaw},foundation.baseY);
}
static void pruneUnsupportedWalls(){
 // Removing a support invalidates every wall tier that depended on it.
 // Iterate to a fixed point so a multi-storey stack collapses from top to bottom.
 bool removed=true;
 while(removed){
  removed=false;
  for(std::size_t i=0;i<builtPieces.size();++i){
   const BuiltPiece& wall=builtPieces[i];if(wall.type!=1)continue;
   bool supported=false;
   for(const auto& base:builtPieces){
    if(base.type==0&&wallSupportedByFoundation(wall,base)){supported=true;break;}
   }
   if(!supported)for(const auto& lower:builtPieces){
    if(lower.type==1&&lower.id!=wall.id
       &&reactor::building::wallSupportedByWall({wall.x,wall.z,wall.yaw},wall.baseY,
          {lower.x,lower.z,lower.yaw},lower.baseY)){supported=true;break;}
   }
   if(!supported){
    if(wall.collider)physicsWorldRemoveBuilding(wall.collider);
    builtPieces.erase(builtPieces.begin()+static_cast<std::ptrdiff_t>(i));
    removed=true;break;
   }
  }
 }
}
// A wall on one foundation may terminate exactly at a corner of a
// neighboring, edge-connected foundation. The small box overlap at that
// shared corner is a legal joint, not a placement obstruction.
static bool wallMeetsFoundationCorner(const BuiltPiece& wall,const BuiltPiece& foundation){
 if(wall.type!=1||foundation.type!=0)return false;
 const float wc=std::cos(wall.yaw),ws=std::sin(wall.yaw);
 const float fc=std::cos(foundation.yaw),fs=std::sin(foundation.yaw);
 for(int end=-1;end<=1;end+=2){
  const float ex=wall.x+static_cast<float>(end)*1.5f*wc;
  const float ez=wall.z+static_cast<float>(end)*1.5f*ws;
  const float dx=ex-foundation.x,dz=ez-foundation.z;
  const float lx=dx*fc+dz*fs,lz=-dx*fs+dz*fc;
  if(std::fabs(std::fabs(lx)-1.5f)<=0.08f&&std::fabs(std::fabs(lz)-1.5f)<=0.08f)return true;
 }
 return false;
}
static bool buildingHeightQuery(float x,float z,float* out){
 if(!out||!std::isfinite(x)||!std::isfinite(z))return false;
 *out=landscapeHeight(x,z);return std::isfinite(*out);
}
static void buildingAimRay(V3* origin,V3* direction){
 if(!origin||!direction)return;const float rp=std::min(kCameraPitchLimit,std::max(-kCameraPitchLimit,pitch+recoilKick));
 V3 playerEye{px,landscapeHeight(px,pz)+(crouched?1.12f:1.65f)+jumpOffset+cameraVerticalFeedback(),pz};
 V3 dir{-sinf(yaw)*cosf(rp),sinf(rp),-cosf(yaw)*cosf(rp)};*origin=playerEye;*direction=dir;
 if(thirdPersonView){*origin={playerEye.x-dir.x*3.6f,playerEye.y+1.05f,playerEye.z-dir.z*3.6f};V3 target{playerEye.x+dir.x*2.2f,playerEye.y+dir.y*1.45f,playerEye.z+dir.z*2.2f};*direction=norm(sub(target,*origin));}
}
static bool raycastBuildingTerrain(const V3& o,const V3& d,float maxD,V3* hit){
 if(!hit||!std::isfinite(maxD)||maxD<=0)return false;
 auto gap=[&](float t,float* v){float y=0;if(!buildingHeightQuery(o.x+d.x*t,o.z+d.z*t,&y))return false;*v=o.y+d.y*t-y;return std::isfinite(*v);};
 float prev=0;if(!gap(0,&prev)||prev<=0)return false;float prevT=0;
 for(float t=.2f;t<=maxD+.0001f;t+=.2f){float curT=std::min(t,maxD),cur=0;if(!gap(curT,&cur))return false;
  if(cur<=0){float lo=prevT,hi=curT;for(int i=0;i<10;i++){float mid=(lo+hi)*.5f,g=0;if(!gap(mid,&g))return false;if(g>0)lo=mid;else hi=mid;}float hitT=(lo+hi)*.5f;hit->x=o.x+d.x*hitT;hit->z=o.z+d.z*hitT;hit->y=landscapeHeight(hit->x,hit->z);return true;}
  prev=cur;prevT=curT;if(curT>=maxD)break;
 }return false;
}
static bool resolveBuildingGroundTarget(const V3& origin,const V3& direction,float maxDistance,V3* hit){
 if(!hit||!std::isfinite(maxDistance)||maxDistance<=0.0f)return false;
 if(raycastBuildingTerrain(origin,direction,maxDistance,hit))return true;
 // Level/upward aim rays cannot intersect terrain; project to measured ground.
 float dx=direction.x,dz=direction.z;
 float horizontal=std::sqrt(dx*dx+dz*dz);
 if(!std::isfinite(horizontal)||horizontal<0.05f){
  dx=-sinf(yaw);dz=-cosf(yaw);horizontal=std::sqrt(dx*dx+dz*dz);
 }
 if(!std::isfinite(horizontal)||horizontal<1.0e-4f)return false;
 const float distance=std::min(4.0f,maxDistance);
 hit->x=origin.x+(dx/horizontal)*distance;
 hit->z=origin.z+(dz/horizontal)*distance;
 if(!buildingHeightQuery(hit->x,hit->z,&hit->y))return false;
 return std::isfinite(hit->x)&&std::isfinite(hit->y)&&std::isfinite(hit->z);
}
static bool raycastFoundation(const BuiltPiece& f,const V3& o,const V3& d,float maxD,V3* hit,float* distance){
 if(!hit||!distance||f.type!=0)return false;
 return reactor::building::rayIntersectFoundation({f.x,f.z,f.yaw},f.baseY,o.x,o.y,o.z,d.x,d.y,d.z,maxD,&hit->x,&hit->y,&hit->z,distance);
}
struct BuildingPlacementCandidate {
 bool valid=false; int reason=0; reactor::building::Transform transform{}; float baseY=0.0f; uint32_t supportId=0;
};
static BuildingPlacementCandidate calculateBuildingPlacement(int type){
 using namespace reactor::building;
 BuildingPlacementCandidate candidate{};
 const float fallbackDistance=4.0f;
 V3 origin{},direction{};buildingAimRay(&origin,&direction);
 static thread_local std::vector<std::size_t> nearbyPieces;
 nearbyPieces.clear();nearbyPieces.reserve(128);
 const float endX=origin.x+direction.x*8.0f,endZ=origin.z+direction.z*8.0f;
 queryBuildingSpatialRange(std::min(origin.x,endX)-4.5f,std::max(origin.x,endX)+4.5f,
                           std::min(origin.z,endZ)-4.5f,std::max(origin.z,endZ)+4.5f,nearbyPieces);
 V3 fallback{};
 if(!resolveBuildingGroundTarget(origin,direction,8.0f,&fallback)){
  fallback.x=origin.x-sinf(yaw)*fallbackDistance;
  fallback.z=origin.z-cosf(yaw)*fallbackDistance;
  fallback.y=landscapeHeight(fallback.x,fallback.z);
 }
 candidate.transform={fallback.x,fallback.z,buildingPreviewBaseYaw+buildingYawOffset};
 candidate.baseY=fallback.y;
 if(type<0||type>1){candidate.reason=8;return candidate;}
 if(playerHealth<=0||!physicsWorldReady()){candidate.reason=7;return candidate;}
 if(type==0){
  const BuiltPiece* support=nullptr;float nearest=8.0f;V3 supportHit{};
  for(const std::size_t pieceIndex:nearbyPieces){
   const auto& piece=builtPieces[pieceIndex];
   if(piece.type!=0)continue;
   V3 point{};float distance=0.0f;
   if(raycastFoundation(piece,origin,direction,8.0f,&point,&distance)&&distance<nearest){
    support=&piece;nearest=distance;supportHit=point;
   }
  }
  if(support){
   FoundationSocket socket{};
   // Select the socket from the actual reticle impact point. The camera
   // direction itself points toward the foundation center from every side,
   // so it cannot reliably distinguish the four perimeter sockets.
   float socketTargetX=supportHit.x,socketTargetZ=supportHit.z;
   const float c=std::cos(support->yaw),s=std::sin(support->yaw);
   const float hitDx=supportHit.x-support->x,hitDz=supportHit.z-support->z;
   const float localHitX=hitDx*c+hitDz*s,localHitZ=-hitDx*s+hitDz*c;
   // Aiming near the foundation center is common in the mobile camera view.
   // In that case choose the nearest edge from the builder's position, rather
   // than rejecting the preview or pinning expansion to a single edge.
   if(std::fabs(localHitX)<0.65f&&std::fabs(localHitZ)<0.65f){
    socketTargetX=origin.x;socketTargetZ=origin.z;
   }
   const int quarterTurns=static_cast<int>(lroundf(buildingYawOffset/1.5707963267948966f));
   bool socketResolved=resolveFoundationSocket({support->x,support->z,support->yaw},
       socketTargetX,socketTargetZ,quarterTurns,&socket);
   // Never redirect an occupied socket to a different edge automatically.
   if(socketResolved&&support->socketOccupants[static_cast<int>(socket.edge)]!=0)
    socketResolved=false;
   if(!socketResolved)candidate.reason=9;
   else{
    const Transform snapped{socket.x,socket.z,socket.yawRadians};
    const TerrainResult terrain=validateTerrain(PieceType::Foundation,snapped,support->baseY,buildingHeightQuery);
    if(terrain.code!=PlacementCode::Valid)candidate.reason=2;
    else{
     candidate.transform=snapped;
     candidate.baseY=support->baseY;
     candidate.supportId=support->id;
    }
   }
  }else{
   V3 hit{};
   if(!resolveBuildingGroundTarget(origin,direction,8.0f,&hit))candidate.reason=1;
   else{
    // Ground aiming near an existing foundation should snap to its nearest
    // edge socket; direct ray intersection with the old foundation is not required.
    const int quarterTurns=static_cast<int>(lroundf(buildingYawOffset/1.5707963267948966f));
    const BuiltPiece* snapSupport=nullptr;
    FoundationSocket snapSocket{};
    // Allow practical mobile-camera aiming tolerance around a foundation.
    // The selected socket is still checked against occupancy and collisions.
    float snapDistance=1.80f;
    for(const std::size_t pieceIndex:nearbyPieces){
     const auto& piece=builtPieces[pieceIndex];
     if(piece.type!=0)continue;
     FoundationSocket socket{};
     if(!resolveFoundationSocket({piece.x,piece.z,piece.yaw},hit.x,hit.z,quarterTurns,&socket))continue;
     if(piece.socketOccupants[static_cast<int>(socket.edge)]!=0)continue;
     const float dx=hit.x-socket.x,dz=hit.z-socket.z;
     const float distance=std::sqrt(dx*dx+dz*dz);
     if(distance<snapDistance){snapDistance=distance;snapSupport=&piece;snapSocket=socket;}
    }
    if(snapSupport){
     const Transform snapped{snapSocket.x,snapSocket.z,snapSocket.yawRadians};
     const TerrainResult terrain=validateTerrain(PieceType::Foundation,snapped,snapSupport->baseY,buildingHeightQuery);
     if(terrain.code==PlacementCode::Valid){
      candidate.transform=snapped;
      candidate.baseY=snapSupport->baseY;
      candidate.supportId=snapSupport->id;
     }else{
      candidate.transform={hit.x,hit.z,buildingPreviewBaseYaw+buildingYawOffset};
      const TerrainResult ground=validateTerrain(PieceType::Foundation,candidate.transform,hit.y,buildingHeightQuery);
      if(ground.code!=PlacementCode::Valid)candidate.reason=2;
      else candidate.baseY=ground.maxHeight;
     }
    }else{
     candidate.transform={hit.x,hit.z,buildingPreviewBaseYaw+buildingYawOffset};
     const TerrainResult terrain=validateTerrain(PieceType::Foundation,candidate.transform,hit.y,buildingHeightQuery);
     if(terrain.code!=PlacementCode::Valid)candidate.reason=2;
     else candidate.baseY=terrain.maxHeight;
    }
   }
  }
 }else{
  const BuiltPiece* support=nullptr;V3 hit{};float nearest=8.0f;
  for(const std::size_t pieceIndex:nearbyPieces){
   const auto& piece=builtPieces[pieceIndex];
   V3 point{};float distance=0.0f;bool hitSupport=false;
   if(piece.type==0)hitSupport=raycastFoundation(piece,origin,direction,8.0f,&point,&distance);
   else if(raycastBuiltPiece(piece,origin,direction,8.0f,&distance,&point)
           &&point.y>=piece.baseY+2.55f)hitSupport=true;
   if(hitSupport&&distance<nearest){support=&piece;hit=point;nearest=distance;}
  }
  if(!support){
   V3 groundHit{};
   if(resolveBuildingGroundTarget(origin,direction,8.0f,&groundHit)){
    candidate.transform={groundHit.x,groundHit.z,buildingPreviewBaseYaw+buildingYawOffset};
    candidate.baseY=groundHit.y;
   }
   candidate.reason=4;
  }else if(support->type==1){
   // A wall can be stacked on the upper edge of an existing wall segment.
   // The top-band ray test above prevents side hits from silently snapping upward.
   BuildingWallSocket stackedEdge{support->x,support->z,support->yaw,0.0f,-1};
   candidate.transform={support->x,support->z,wallYawFacingPlayer(stackedEdge)};
   candidate.baseY=support->baseY+3.0f;
   candidate.supportId=support->id;
  }else{
   BuildingWallSocket socket{};
   const float biasedX=hit.x-direction.x*0.05f;
   const float biasedZ=hit.z-direction.z*0.05f;
   if(!resolveWallSocket(*support,biasedX,biasedZ,buildingYawOffset,&socket)){
     candidate.transform={support->x,support->z,support->yaw+buildingYawOffset};
     candidate.baseY=support->baseY+0.5f;
     candidate.reason=5;
    }else if(support->socketOccupants[socket.side]!=0){
     candidate.transform={socket.x,socket.z,wallYawFacingPlayer(socket)};
     candidate.baseY=support->baseY+0.5f;
     candidate.supportId=support->id;
     candidate.reason=9;
    }else{
     candidate.transform={socket.x,socket.z,wallYawFacingPlayer(socket)};
     candidate.baseY=support->baseY+0.5f;
     candidate.supportId=support->id;
     for(const std::size_t oldIndex:nearbyPieces){
      const auto& old=builtPieces[oldIndex];
      if(old.type!=1||old.id==candidate.supportId||!wallSupportedByFoundation(old,*support))continue;
      const float dx=old.x-candidate.transform.x,dz=old.z-candidate.transform.z;
      if(dx*dx+dz*dz<0.04f&&std::fabs(std::remainder(old.yaw-candidate.transform.yawRadians,1.57079632679f))<0.08f){
       candidate.reason=9;break;
      }
     }
   }
  }
 }
 if((cheatFlags.load(std::memory_order_relaxed)&CHEAT_FREE_BUILD)!=0&&(candidate.reason==1||candidate.reason==2||candidate.reason==4)){
  candidate.reason=0;
  candidate.baseY=landscapeHeight(candidate.transform.x,candidate.transform.z);
 }
 if((cheatFlags.load(std::memory_order_relaxed)&CHEAT_FREE_BUILD)!=0&&candidate.reason==0){
  for(const auto& old:builtPieces){const float dx=old.x-candidate.transform.x,dz=old.z-candidate.transform.z;if(old.type==type&&dx*dx+dz*dz<0.04f&&std::fabs(old.baseY-candidate.baseY)<0.10f&&std::fabs(std::remainder(old.yaw-candidate.transform.yawRadians,1.57079632679f))<0.08f){candidate.reason=6;break;}}
 }
 if(candidate.reason==0&&(cheatFlags.load(std::memory_order_relaxed)&CHEAT_FREE_BUILD)==0){
  const PieceType typeEnum=type==0?PieceType::Foundation:PieceType::Wall;
  const Footprint footprint=makeFootprint(typeEnum,candidate.transform);
  if(!footprintInsideWorld(footprint))candidate.reason=3;
  else{
   const BuiltPiece* candidateSupportFoundation=nullptr;
   if(type==1)for(const std::size_t baseIndex:nearbyPieces){
    const auto& base=builtPieces[baseIndex];
    if(base.id==candidate.supportId&&base.type==0){candidateSupportFoundation=&base;break;}
   }
   for(const std::size_t oldIndex:nearbyPieces){
    const auto& old=builtPieces[oldIndex];
    if(old.id==candidate.supportId)continue;
    if(type==1&&old.type==0){
     if(wallSupportedByFoundation(candidate.transform,candidate.baseY,{old.x,old.z,old.yaw},old.baseY))continue;
     BuiltPiece candidateWall{};candidateWall.type=1;candidateWall.x=candidate.transform.x;
     candidateWall.z=candidate.transform.z;candidateWall.yaw=candidate.transform.yawRadians;
     if(candidateSupportFoundation&&foundationsConnected(
        {candidateSupportFoundation->x,candidateSupportFoundation->z,candidateSupportFoundation->yaw},candidateSupportFoundation->baseY,
        {old.x,old.z,old.yaw},old.baseY)&&wallMeetsFoundationCorner(candidateWall,old))continue;
    }
    if(type==1&&old.type==1&&wallSegmentsConnectedAtSameLevel(candidate.transform,candidate.baseY,{old.x,old.z,old.yaw},old.baseY))continue;
    if(type==0&&old.type==0&&foundationsConnected(candidate.transform,candidate.baseY,{old.x,old.z,old.yaw},old.baseY))continue;
    if(type==1&&old.type==1&&candidateSupportFoundation){
     const BuiltPiece* oldSupportFoundation=nullptr;
     for(const std::size_t baseIndex:nearbyPieces){
      const auto& base=builtPieces[baseIndex];
      if(base.type==0&&wallSupportedByFoundation(old,base)){oldSupportFoundation=&base;break;}
     }
     if(oldSupportFoundation&&foundationsConnected(
        {candidateSupportFoundation->x,candidateSupportFoundation->z,candidateSupportFoundation->yaw},candidateSupportFoundation->baseY,
        {oldSupportFoundation->x,oldSupportFoundation->z,oldSupportFoundation->yaw},oldSupportFoundation->baseY)
        &&wallSegmentsShareEndpoint(candidate.transform,{old.x,old.z,old.yaw}))continue;
    }
    const PieceType oldType=old.type==0?PieceType::Foundation:PieceType::Wall;
    if(piecesOverlap3D(typeEnum,candidate.transform,candidate.baseY,oldType,{old.x,old.z,old.yaw},old.baseY,0.015f)){
     candidate.reason=6;break;
    }
   }
  }
 }
 candidate.valid=candidate.reason==0;
 return candidate;
}
struct AnimalEntity{uint32_t id=0;int species=0;float x=0.f,z=0.f,homeX=0.f,homeZ=0.f,yaw=0.f,health=50.f,maxHealth=50.f;int state=0,attackCooldown=0;bool provoked=false;float wanderPhase=0.f,wanderTargetX=0.f,wanderTargetZ=0.f;int wanderPauseTicks=0;bool hasWanderTarget=false;float animationSpeed=1.0f;};
struct AnimalDrop{uint32_t id=0;float x=0.f,z=0.f;int amount=1;};
struct CheatDrop{uint32_t id=0;int model=0;float x=0.f,z=0.f,yaw=0.f,scale=1.f,verticalOffset=1.8f,verticalVelocity=1.6f;bool bounced=false;};
struct RocketProjectile{uint32_t id=0;V3 position{},velocity{};float age=0.f;};
struct RocketExplosion{V3 position{};float age=0.f;};
static std::vector<RocketProjectile> rocketProjectiles;
static std::vector<RocketExplosion> rocketExplosions;
static uint32_t nextRocketProjectileId=1;
static std::vector<CheatDrop> cheatDrops;
struct PendingCheatDrop{uint32_t id=0;int model=0;};
static std::vector<PendingCheatDrop> pendingCheatSpawns;
static std::mutex cheatDropsMutex;
static uint32_t nextCheatDropId=1;
static uint32_t nextAnimalId=1,nextAnimalDropId=1;
struct CombatEvent{int kind=0,damage=0,itemId=0,inventoryTotal=0;float x=0.f,y=0.f,z=0.f;};
static std::vector<AnimalEntity> animals;
static std::vector<AnimalDrop> animalDrops;
static std::mutex combatEventsMutex;
static std::vector<CombatEvent> combatEvents;
static void pushCombatEvent(int kind,int damage,float x,float y,float z,int itemId){
 std::lock_guard<std::mutex> lock(combatEventsMutex);
 if(combatEvents.size()>=24)combatEvents.erase(combatEvents.begin());
 combatEvents.push_back({kind,damage,itemId,kind==3&&itemId>0?inventoryCount(itemId):0,x,y,z});
}
static uint32_t nextWorldPropId=1;
static std::atomic<int> pickupEventCount{0};
static void rebuildJoltWorld();
static uint64_t activeWorldSeed=0;
static uint64_t persistentWorldSeed=0;
static bool nativeWorldInitialized=false;
static float propRandom01(uint64_t& state);
static bool isHarvestableModel(int model){return model==3||model==4||model==5||(isTreeModelIndex(model));}
static bool isContainerModel(int model){return model==1||model==2||model==6||model==7||model==17||model==18;}
static bool isInteractableModel(int model){return model==15||isContainerModel(model)||isHarvestableModel(model);}
static int resourceRandom(int minimum,int maximum){if(maximum<=minimum)return minimum;return minimum+static_cast<int>(propRandom01(activeWorldSeed)*(maximum-minimum+1));}
static bool spawnWorldInventoryDrop(int item,int amount,float x,float z){
 if(!isValidInventoryItem(item)||amount<=0||worldProps.size()>=50000||
    !std::isfinite(x)||!std::isfinite(z)||std::fabs(x)>96.f||std::fabs(z)>96.f)return false;
 WorldProp dropped{};dropped.id=nextWorldPropId++;if(dropped.id==0)dropped.id=nextWorldPropId++;
 dropped.modelIndex=15;dropped.x=x;dropped.z=z;dropped.yaw=0.f;dropped.scale=.78f;
 dropped.harvestHits=item;dropped.harvestHitsRequired=amount;
 worldProps.push_back(dropped);
 LOGI("resource overflow spawned as world pickup: id=%u item=%d amount=%d",dropped.id,item,amount);
 return true;
}
static bool findTargetProp(size_t& best,float& bestDistance){
 best=worldProps.size();bestDistance=5.5f;
 const float renderPitch=std::min(kCameraPitchLimit,std::max(-kCameraPitchLimit,pitch+recoilKick));
 V3 playerEye{px,landscapeHeight(px,pz)+(crouched?1.12f:1.65f)+jumpOffset,pz};
 V3 rayOrigin=playerEye;
 V3 rayDir{-sinf(yaw)*cosf(renderPitch),sinf(renderPitch),-cosf(yaw)*cosf(renderPitch)};
 if(thirdPersonView){
  rayOrigin={playerEye.x-rayDir.x*3.6f,playerEye.y+1.05f,playerEye.z-rayDir.z*3.6f};
  V3 target{playerEye.x+rayDir.x*2.2f,playerEye.y+rayDir.y*1.45f,playerEye.z+rayDir.z*2.2f};
  rayDir=norm(sub(target,rayOrigin));
 }
 for(size_t i=0;i<worldProps.size();++i){
  const WorldProp& prop=worldProps[i];const int model=prop.modelIndex;
  if(!isInteractableModel(model)||prop.opened)continue;
  const PropModelInfo& info=propModelInfo[model];if(!info.ready)continue;
  const float scaleValue=info.baseScale*prop.scale;
  const float c=cosf(prop.yaw),s=sinf(prop.yaw);
  const float tx=prop.x-scaleValue*(c*info.centerX+s*info.centerZ);
  const float ty=landscapeHeight(prop.x,prop.z)-scaleValue*info.minY;
  const float tz=prop.z-scaleValue*(-s*info.centerX+c*info.centerZ);
  const float ox=(c*(rayOrigin.x-tx)-s*(rayOrigin.z-tz))/scaleValue;
  const float oy=(rayOrigin.y-ty)/scaleValue;
  const float oz=(s*(rayOrigin.x-tx)+c*(rayOrigin.z-tz))/scaleValue;
  const float dx=(c*rayDir.x-s*rayDir.z)/scaleValue;
  const float dy=rayDir.y/scaleValue;
  const float dz=(s*rayDir.x+c*rayDir.z)/scaleValue;
  float mins[3]={info.boundsCenterX-info.halfX,info.boundsCenterY-info.halfY,info.boundsCenterZ-info.halfZ};
  float maxs[3]={info.boundsCenterX+info.halfX,info.boundsCenterY+info.halfY,info.boundsCenterZ+info.halfZ};
  if(isTreeModelIndex(model)&&info.baseCenterReady){
   const float localRadius=(TREE_TRUNK_COLLIDER_RADIUS*1.25f)/scaleValue;
   mins[0]=info.baseCenterX-localRadius;maxs[0]=info.baseCenterX+localRadius;
   mins[2]=info.baseCenterZ-localRadius;maxs[2]=info.baseCenterZ+localRadius;
   mins[1]=info.minY;maxs[1]=info.minY+(info.halfY*2.0f*0.72f);
  }
  const float origins[3]={ox,oy,oz},dirs[3]={dx,dy,dz};
  float nearT=0.f,farT=bestDistance;bool hit=true;
  for(int axis=0;axis<3;axis++){
   if(std::fabs(dirs[axis])<1.0e-7f){if(origins[axis]<mins[axis]||origins[axis]>maxs[axis]){hit=false;break;}continue;}
   float t1=(mins[axis]-origins[axis])/dirs[axis],t2=(maxs[axis]-origins[axis])/dirs[axis];
   if(t1>t2)std::swap(t1,t2);nearT=std::max(nearT,t1);farT=std::min(farT,t2);
   if(nearT>farT){hit=false;break;}
  }
  if(hit&&nearT>=0.f&&nearT<bestDistance){best=i;bestDistance=nearT;}
 }
 return best<worldProps.size();
}
static void tryHarvestTarget(){
 size_t best;float hitDistance;if(!findTargetProp(best,hitDistance))return;
 WorldProp& prop=worldProps[best];if(prop.opened||!isHarvestableModel(prop.modelIndex))return;
 const int model=prop.modelIndex;
 const bool requiresAxe=isTreeModelIndex(model);
 if((requiresAxe&&selectedTool!=1)||(!requiresAxe&&selectedTool!=0)){
  LOGI("harvest rejected: wrong stone tool selected model=%d selectedTool=%d",model,selectedTool);
  return;
 }
 const int item=model==3?ITEM_STONE:(model==4?ITEM_IRON_ORE:(model==5?ITEM_COAL:ITEM_WOOD));
 const float harvestX=prop.x,harvestZ=prop.z;
 const int requestedAmount=resourceRandom(1,2);
 const int amount=addInventoryItem(item,requestedAmount);
 if(amount<=0){LOGI("harvest rejected: inventory full model=%d",model);return;}
 const int baseRemainder=requestedAmount-amount;
 ++prop.harvestHits;
 // Persistent world-space strike scar on the resource's player-facing surface.
 float markNX=px-prop.x,markNZ=pz-prop.z;float markLength=sqrtf(markNX*markNX+markNZ*markNZ);
 if(markLength<1.0e-4f){markNX=1.0f;markNZ=0.0f;}else{markNX/=markLength;markNZ/=markLength;}
 const auto& markInfo=propModelInfo[model];
 const float markRadius=std::max(0.08f,markInfo.radiusXZ*markInfo.baseScale*prop.scale*0.82f);
 const bool treeTarget=isTreeModelIndex(model);
 addWorldImpactMark({prop.x+markNX*markRadius,landscapeHeight(prop.x,prop.z)+(treeTarget?markInfo.targetHeight*0.55f:markInfo.targetHeight*0.48f),prop.z+markNZ*markRadius},{markNX,treeTarget?0.0f:0.25f,markNZ},std::fmod((float)(prop.id*17u+prop.harvestHits)*2.3999632f,6.2831853f));
 if(treeTarget)woodImpactEvents.fetch_add(1,std::memory_order_relaxed);else stoneImpactEvents.fetch_add(1,std::memory_order_relaxed);
 const int hits=prop.harvestHits,required=prop.harvestHitsRequired;
 const bool depleted=hits>=required;
 int bonus=0,bonusRemainder=0;
 if(depleted){
  const int requestedBonus=resourceRandom(3,6);
  bonus=addInventoryItem(item,requestedBonus);
  bonusRemainder=requestedBonus-bonus;
  const uint32_t removedId=prop.id;
  LOGI("resource node depleted: id=%u model=%d hits=%d bonus=%d bonusRemainder=%d",removedId,model,hits,bonus,bonusRemainder);
  bool colliderRemovalFailed=false;
  if(prop.colliderHandle!=0){
   colliderRemovalFailed=!physicsWorldRemoveManagedStatic(prop.colliderHandle);
   if(colliderRemovalFailed)
    LOGI("WARNING failed to remove depleted resource collider: id=%u handle=%u",removedId,prop.colliderHandle);
   prop.colliderHandle=0;
  }
  worldProps.erase(worldProps.begin()+static_cast<std::ptrdiff_t>(best));
  // Preserve collision correctness if a stale handle is ever detected. This is
  // a recovery-only full rebuild; the normal harvest path removes one body.
  if(colliderRemovalFailed)rebuildJoltWorld();
 }
 // Create overflow pickups only after the resource reference has been erased
 // (when depleted), because appending to worldProps may reallocate its storage.
 if(baseRemainder>0&&!spawnWorldInventoryDrop(item,baseRemainder,harvestX+markNX*.90f,harvestZ+markNZ*.90f))
  LOGI("ERROR failed to preserve base harvest overflow: item=%d amount=%d",item,baseRemainder);
 if(bonusRemainder>0&&!spawnWorldInventoryDrop(item,bonusRemainder,harvestX+markNX*1.45f,harvestZ+markNZ*1.45f))
  LOGI("ERROR failed to preserve depletion bonus overflow: item=%d amount=%d",item,bonusRemainder);
 if(depleted){
  // Ordinary tool strikes provide only impact/audio/node feedback. Emit an
  // item-acquired notice once the resource node is fully depleted.
  pushCombatEvent(3,amount+bonus,harvestX,landscapeHeight(harvestX,harvestZ)+.25f,harvestZ,item);
  pickupEventCount.fetch_add(1,std::memory_order_relaxed);
 }
 LOGI("resource harvest: model=%d hit=%d/%d requested=%d accepted=%d baseDrop=%d bonus=%d bonusDrop=%d distance=%.2f",
      model,hits,required,requestedAmount,amount,baseRemainder,bonus,bonusRemainder,hitDistance);
}
static bool findTargetDrop(size_t& best,float& bestDistance){
 best=animalDrops.size();bestDistance=5.5f;
 const float rp=std::min(kCameraPitchLimit,std::max(-kCameraPitchLimit,pitch+recoilKick));
 V3 eye{px,landscapeHeight(px,pz)+(crouched?1.12f:1.65f)+jumpOffset,pz};
 V3 origin=eye,dir{-sinf(yaw)*cosf(rp),sinf(rp),-cosf(yaw)*cosf(rp)};
 if(thirdPersonView){origin={eye.x-dir.x*3.6f,eye.y+1.05f,eye.z-dir.z*3.6f};V3 target{eye.x+dir.x*2.2f,eye.y+dir.y*1.45f,eye.z+dir.z*2.2f};dir=norm(sub(target,origin));}
 for(size_t i=0;i<animalDrops.size();++i){
  const auto& drop=animalDrops[i];V3 center{drop.x,landscapeHeight(drop.x,drop.z)+.28f,drop.z};
  V3 oc=sub(origin,center);float b=oc.x*dir.x+oc.y*dir.y+oc.z*dir.z;
  float c=oc.x*oc.x+oc.y*oc.y+oc.z*oc.z-.48f*.48f,disc=b*b-c;
  if(disc<0.f)continue;float t=-b-sqrtf(disc);if(t<0.02f)t=-b+sqrtf(disc);
  if(t>0.02f&&t<bestDistance){best=i;bestDistance=t;}
 }
 return best<animalDrops.size();
}
static void updateCheatDrops(){std::lock_guard<std::mutex> lock(cheatDropsMutex);for(const auto& pending:pendingCheatSpawns){CheatDrop d{};d.id=pending.id;d.model=pending.model;d.x=px-sinf(yaw)*2.0f;d.z=pz-cosf(yaw)*2.0f;d.yaw=yaw;d.verticalOffset=1.8f;d.verticalVelocity=1.6f;cheatDrops.push_back(d);}pendingCheatSpawns.clear();const float dt=1.0f/60.0f;for(auto& d:cheatDrops){if(d.verticalOffset<=0.0f&&d.verticalVelocity==0.0f)continue;d.verticalVelocity-=9.81f*dt;d.verticalOffset+=d.verticalVelocity*dt;if(d.verticalOffset<=0.0f){d.verticalOffset=0.0f;if(!d.bounced&&d.verticalVelocity<-.8f){d.verticalVelocity=-d.verticalVelocity*.22f;d.bounced=true;}else d.verticalVelocity=0.0f;}}}
static bool findTargetCheatDrop(size_t& best,float& bestDistance){best=cheatDrops.size();bestDistance=5.5f;const float rp=std::min(kCameraPitchLimit,std::max(-kCameraPitchLimit,pitch+recoilKick));V3 eye{px,landscapeHeight(px,pz)+(crouched?1.12f:1.65f)+jumpOffset,pz};V3 origin=eye,dir{-sinf(yaw)*cosf(rp),sinf(rp),-cosf(yaw)*cosf(rp)};if(thirdPersonView){origin={eye.x-dir.x*3.6f,eye.y+1.05f,eye.z-dir.z*3.6f};V3 target{eye.x+dir.x*2.2f,eye.y+dir.y*1.45f,eye.z+dir.z*2.2f};dir=norm(sub(target,origin));}for(size_t i=0;i<cheatDrops.size();++i){const auto& d=cheatDrops[i];V3 center{d.x,landscapeHeight(d.x,d.z)+d.verticalOffset+.24f,d.z};V3 oc=sub(origin,center);float b=oc.x*dir.x+oc.y*dir.y+oc.z*dir.z;float c=oc.x*oc.x+oc.y*oc.y+oc.z*oc.z-.58f*.58f,disc=b*b-c;if(disc<0.f)continue;float t=-b-sqrtf(disc);if(t<.02f)t=-b+sqrtf(disc);if(t>.02f&&t<bestDistance){best=i;bestDistance=t;}}return best<cheatDrops.size();}
static void tryInteractTarget(){
 size_t modelDropIndex;float modelDropDistance;CheatDrop modelDrop{};bool hasModelDrop=false;{std::lock_guard<std::mutex> lock(cheatDropsMutex);if(findTargetCheatDrop(modelDropIndex,modelDropDistance)){modelDrop=cheatDrops[modelDropIndex];cheatDrops.erase(cheatDrops.begin()+static_cast<std::ptrdiff_t>(modelDropIndex));hasModelDrop=true;}}if(hasModelDrop){if(addInventoryItem(ITEM_MODEL_BASE+modelDrop.model,1)>0){pushCombatEvent(3,1,modelDrop.x,landscapeHeight(modelDrop.x,modelDrop.z)+modelDrop.verticalOffset+.2f,modelDrop.z,ITEM_MODEL_BASE+modelDrop.model);pickupEventCount.fetch_add(1,std::memory_order_relaxed);LOGI("cheat model pickup model=%d id=%u",modelDrop.model,modelDrop.id);}else{std::lock_guard<std::mutex> lock(cheatDropsMutex);cheatDrops.push_back(modelDrop);}return;}
 size_t dropIndex;float dropDistance;
 if(findTargetDrop(dropIndex,dropDistance)){
  AnimalDrop& drop=animalDrops[dropIndex];
  const uint32_t dropId=drop.id;const float dropX=drop.x,dropZ=drop.z;
  const int accepted=addInventoryItem(ITEM_FOOD,drop.amount);
  if(accepted<=0){LOGI("animal meat pickup rejected: inventory full id=%u",dropId);return;}
  drop.amount-=accepted;const int remaining=drop.amount;
  if(remaining==0)animalDrops.erase(animalDrops.begin()+static_cast<std::ptrdiff_t>(dropIndex));
  pushCombatEvent(3,accepted,dropX,landscapeHeight(dropX,dropZ)+.3f,dropZ,ITEM_FOOD);
  pickupEventCount.fetch_add(1,std::memory_order_relaxed);
  LOGI("animal meat pickup confirmed: accepted=%d remaining=%d distance=%.2f food=%d",accepted,remaining,dropDistance,foodSupplies);
  return;
 }
 size_t best;float hitDistance;if(!findTargetProp(best,hitDistance))return;
 WorldProp& prop=worldProps[best];
 if(prop.modelIndex==15){
  const int item=prop.harvestHits,amount=prop.harvestHitsRequired;
  if(!isValidInventoryItem(item)||amount<=0||amount>inventoryStackLimit(item)){
   LOGI("world item pickup rejected: invalid stack id=%u item=%d amount=%d",prop.id,item,amount);return;
  }
  const int accepted=addInventoryItem(item,amount);
  if(accepted<=0){LOGI("world item pickup rejected: inventory full id=%u item=%d amount=%d",prop.id,item,amount);return;}
  const uint32_t pickedId=prop.id;
  const float pickedX=prop.x,pickedZ=prop.z;
  const int remaining=amount-accepted;
  if(remaining==0)worldProps.erase(worldProps.begin()+static_cast<std::ptrdiff_t>(best));
  else prop.harvestHitsRequired=remaining;
  pushCombatEvent(3,accepted,pickedX,landscapeHeight(pickedX,pickedZ)+.2f,pickedZ,item);
  pickupEventCount.fetch_add(1,std::memory_order_relaxed);
  LOGI("world inventory item pickup confirmed: id=%u item=%d accepted=%d remaining=%d distance=%.2f",pickedId,item,accepted,remaining,hitDistance);
  return;
 }
 if(prop.opened||!isContainerModel(prop.modelIndex))return;
 InventoryLootEntry loot[8]{};int lootCount=0;int ammoReward=0;
 const auto queueLoot=[&](int item,int amount){if(amount>0&&lootCount<8)loot[lootCount++]={item,amount};};
 switch(prop.modelIndex){
  case 1: ammoReward=30;break;
  case 2:
   queueLoot(ITEM_IRON_ORE,2);queueLoot(ITEM_COAL,2);queueLoot(ITEM_CANNED_FOOD,1);
   queueLoot(ITEM_WATER,1);queueLoot(ITEM_BANDAGE,1);queueLoot(ITEM_SCRAP_METAL,2);break;
  case 6: queueLoot(ITEM_STONE,2);queueLoot(ITEM_WOOD,2);break;
  case 7:
   queueLoot(ITEM_IRON_ORE,2);queueLoot(ITEM_COAL,1);queueLoot(ITEM_DRIED_MEAT,2);
   queueLoot(ITEM_WATER,2);queueLoot(ITEM_CLOTH,2);queueLoot(ITEM_ROPE,1);queueLoot(ITEM_GEAR,1);break;
  case 17:
   ammoReward=30;queueLoot(ITEM_IRON_ORE,1);queueLoot(ITEM_MECHANICAL_PARTS,1);break;
  case 18:
   ammoReward=15;queueLoot(ITEM_IRON_ORE,2);queueLoot(ITEM_BREAD,1);queueLoot(ITEM_MEDKIT,1);
   queueLoot(ITEM_PLASTIC_CAN,1);queueLoot(ITEM_GLASS_SHARDS,2);break;
  default:return;
 }
 // Preflight the entire inventory loot batch before mutating anything. A full
 // backpack leaves the container closed and preserves every item for a retry.
 if(lootCount>0&&!inventoryInsertBatch(loot,lootCount)){
  LOGI("container remains closed: insufficient inventory capacity model=%d",prop.modelIndex);return;
 }
 const int ammoAccepted=std::min(ammoReward,std::max(0,240-reserveAmmo));
 int acceptedLoot=ammoAccepted;
 for(int i=0;i<lootCount;i++)acceptedLoot+=loot[i].amount;
 if(acceptedLoot<=0){LOGI("container remains closed: no unclaimed loot model=%d",prop.modelIndex);return;}
 if(ammoAccepted>0){reserveAmmo+=ammoAccepted;hudReserve.store(reserveAmmo,std::memory_order_relaxed);}
 prop.opened=true;
 pickupEventCount.fetch_add(1,std::memory_order_relaxed);
 LOGI("container interaction complete: model=%d granted=%d distance=%.2f",prop.modelIndex,acceptedLoot,hitDistance);
}
static uint64_t nextPropRandom(uint64_t& state){if(state==0)state=0x9e3779b97f4a7c15ULL;state^=state>>12;state^=state<<25;state^=state>>27;return state*2685821657736338717ULL;}
static float propRandom01(uint64_t& state){return (float)((nextPropRandom(state)>>40)&0xffffffu)/16777216.0f;}
static float propRange(uint64_t& state,float lo,float hi){return lo+(hi-lo)*propRandom01(state);}
static void setGameplayFallbackPropModelInfo(PropModelInfo& info){
 const int modelIndex=static_cast<int>(&info-propModelInfo);
 if(modelIndex<0||modelIndex>=PROP_MODEL_COUNT||std::strcmp(info.name,"removed_monument_building")==0){info.ready=false;return;}
 const bool tree=isTreeModelIndex(modelIndex);
 const float height=std::max(0.20f,info.targetHeight);
 float halfX=0.35f,halfZ=0.35f;
 if(std::strcmp(info.name,"barrel")==0){halfX=.38f;halfZ=.38f;}
 else if(std::strcmp(info.name,"ammo_box")==0){halfX=.34f;halfZ=.26f;}
 else if(std::strcmp(info.name,"treasure_chest")==0){halfX=.55f;halfZ=.42f;}
 else if(std::strcmp(info.name,"stone")==0||std::strcmp(info.name,"iron_ore")==0){halfX=.62f;halfZ=.55f;}
 else if(std::strcmp(info.name,"coal_burlap")==0){halfX=.46f;halfZ=.40f;}
 else if(std::strcmp(info.name,"wooden_box")==0){halfX=.48f;halfZ=.48f;}
 else if(std::strcmp(info.name,"wooden_storage_box")==0){halfX=.62f;halfZ=.48f;}
 else if(std::strcmp(info.name,"bonfire")==0){halfX=.78f;halfZ=.78f;}
 else if(std::strcmp(info.name,"cliff_shrub")==0){halfX=1.45f;halfZ=1.25f;}
 else if(std::strcmp(info.name,"dry_grass")==0){halfX=.70f;halfZ=.70f;}
 else if(std::strcmp(info.name,"box")==0){halfX=.28f;halfZ=.28f;}
 else if(std::strcmp(info.name,"bazooka_rocket_launcher_low_poly")==0){halfX=.16f;halfZ=.48f;}
 else if(std::strcmp(info.name,"cc0_free_low_poly_military_crate")==0){halfX=.55f;halfZ=.42f;}
 else if(std::strcmp(info.name,"openable_crate__loot_box___chest")==0){halfX=.60f;halfZ=.48f;}
 else if(tree){halfX=2.0f;halfZ=2.0f;}
 info.centerX=0.f;info.centerZ=0.f;info.minY=0.f;info.baseScale=1.f;
 info.halfX=halfX;info.halfY=height*.5f;info.halfZ=halfZ;
 info.boundsCenterX=0.f;info.boundsCenterY=info.halfY;info.boundsCenterZ=0.f;
 info.radiusXZ=tree?TREE_TRUNK_COLLIDER_RADIUS:sqrtf(halfX*halfX+halfZ*halfZ);
 info.baseCenterX=0.f;info.baseCenterZ=0.f;info.baseCenterReady=tree;
 info.hasImportedGeometry=false;info.ready=true;
}
static void preparePropModels(){
 for(auto& info:propModelInfo){
  if(std::strcmp(info.name,"removed_monument_building")==0)continue; // Legacy slot retained only for save compatibility.
  if(info.hasImportedGeometry)continue; // Only a real imported scan may bypass gameplay fallback initialization.
  GLBColliderBox boxes[64];
  const int count=glbGetModelColliderBoxes(info.name,boxes,64);
  if(count<=0){setGameplayFallbackPropModelInfo(info);LOGI("world prop gameplay fallback ready (no imported geometry): %s",info.name);continue;}
  float minX=1e30f,maxX=-1e30f,minY=1e30f,maxY=-1e30f,minZ=1e30f,maxZ=-1e30f;
  for(int i=0;i<std::min(count,64);i++){
   minX=std::min(minX,boxes[i].minX);maxX=std::max(maxX,boxes[i].maxX);
   minY=std::min(minY,boxes[i].minY);maxY=std::max(maxY,boxes[i].maxY);
   minZ=std::min(minZ,boxes[i].minZ);maxZ=std::max(maxZ,boxes[i].maxZ);
  }
  const float height=maxY-minY;
  if(!(height>.001f)||!std::isfinite(height)){setGameplayFallbackPropModelInfo(info);LOGI("WARNING invalid imported bounds; gameplay fallback selected: %s",info.name);continue;}
  info.centerX=(minX+maxX)*.5f;info.centerZ=(minZ+maxZ)*.5f;info.minY=minY;
  const bool tree=strcmp(info.name,"sakura_tree")==0||strcmp(info.name,"quiver_tree")==0||strcmp(info.name,"coconut_palm")==0||strcmp(info.name,"peach_tree")==0;
  float groundX=info.centerX,groundY=info.minY,groundZ=info.centerZ;
  const bool hasGroundAnchor=glbGetModelGroundAnchor(info.name,&groundX,&groundY,&groundZ);
  if(tree&&!hasGroundAnchor){setGameplayFallbackPropModelInfo(info);LOGI("WARNING imported tree has no ground anchor; gameplay fallback selected: %s",info.name);continue;}
  if(tree&&hasGroundAnchor){info.centerX=groundX;info.minY=groundY;info.centerZ=groundZ;}
  info.baseScale=info.targetHeight/height;
  info.halfX=(maxX-minX)*.5f;info.halfY=(maxY-minY)*.5f;info.halfZ=(maxZ-minZ)*.5f;
  info.boundsCenterX=(minX+maxX)*.5f;info.boundsCenterY=(minY+maxY)*.5f;info.boundsCenterZ=(minZ+maxZ)*.5f;
  info.radiusXZ=sqrtf(info.halfX*info.halfX+info.halfZ*info.halfZ);
  if(tree){info.baseCenterX=groundX;info.baseCenterZ=groundZ;info.baseCenterReady=true;}
  info.hasImportedGeometry=true;info.ready=true;
  LOGI("world prop imported geometry ready: %s height=%.3f scale=%.4f",info.name,height,info.baseScale);
 }
}
// Tree placement is anchored only to the authored terrain mesh. Static buildings and
// storage structures are explicit exclusion volumes; their tops are never valid ground.
static bool isTerrainOnlyTreePlacement(float x,float z){
 if(x < -99.0f || x > 99.0f || z < -99.0f || z > 99.0f)return false;
 const float h=landscapeHeight(x,z);
 if(!std::isfinite(h))return false;
 const float d=0.8f;
 const float h0=landscapeHeight(x-d,z),h1=landscapeHeight(x+d,z);
 const float h2=landscapeHeight(x,z-d),h3=landscapeHeight(x,z+d);
 if(!std::isfinite(h0)||!std::isfinite(h1)||!std::isfinite(h2)||!std::isfinite(h3))return false;
 // Reject abrupt terrain transitions that would leave the trunk visibly buried or floating.
 if(std::max(std::max(h0,h1),std::max(h2,h3))-std::min(std::min(h0,h1),std::min(h2,h3))>1.65f)return false;
 for(const auto& old:worldProps){
  const float dx=x-old.x,dz=z-old.z,dist2=dx*dx+dz*dz;
  if((old.modelIndex==6||old.modelIndex==7) && dist2<4.8f*4.8f)return false; // storage/supply structures
 }
 return true;
}
static void addPropRegion(uint64_t& rng,int modelIndex,int amount,float minX,float maxX,float minZ,float maxZ){
 if(modelIndex<0||modelIndex>=PROP_MODEL_COUNT||!propModelInfo[modelIndex].ready)return;
 const bool tree=isTreeModelIndex(modelIndex);
 for(int item=0;item<amount;item++){
  bool placed=false;
  for(int attempt=0;attempt<100&&!placed;attempt++){
   float x=propRange(rng,minX,maxX),z=propRange(rng,minZ,maxZ);
   float sx=x,sz=z-13.f;if(sx*sx+sz*sz<14.f*14.f)continue;
   if(tree&&!isTerrainOnlyTreePlacement(x,z))continue;
   bool clear=true;for(const auto& old:worldProps){float dx=x-old.x,dz=z-old.z;if(dx*dx+dz*dz<4.0f*4.0f){clear=false;break;}}
   if(!clear)continue;
   WorldProp prop{nextWorldPropId++,modelIndex,x,z,propRange(rng,0.f,6.2831853f),propRange(rng,.92f,1.08f)};
   if(isHarvestableModel(modelIndex))prop.harvestHitsRequired=(isTreeModelIndex(modelIndex))?resourceRandom(5,7):resourceRandom(4,6);
   worldProps.push_back(prop);placed=true;
  }
 }
}
static void generateWorldProps(uint64_t seed){
 worldProps.clear();nextWorldPropId=1;preparePropModels();uint64_t rng=seed?seed:0x4d595df4d0f33173ULL;
 // Existing industrial service and supply areas.
 addPropRegion(rng,0,8,-34.f,34.f,-45.f,-18.f);
 addPropRegion(rng,1,4,-35.f,-20.f,20.f,48.f);
 addPropRegion(rng,1,4,20.f,35.f,20.f,48.f);
 addPropRegion(rng,2,1,-26.f,-20.f,30.f,40.f);
 addPropRegion(rng,2,1,20.f,26.f,30.f,40.f);
 // User-supplied static resource and storage assets.
 addPropRegion(rng,3,10,-42.f,-20.f,-42.f,-12.f);
 addPropRegion(rng,4,8,20.f,42.f,-42.f,-12.f);
 addPropRegion(rng,5,4,-36.f,-20.f,-48.f,-25.f);
 addPropRegion(rng,6,5,-35.f,-20.f,20.f,48.f);
 addPropRegion(rng,7,4,20.f,35.f,20.f,48.f);
 addPropRegion(rng,8,2,-12.f,12.f,36.f,52.f);
 // Natural authored vegetation assets; no procedural meshes or foliage geometry.
 addPropRegion(rng,9,8,-44.f,-36.f,-10.f,45.f);
 addPropRegion(rng,9,8,36.f,44.f,-10.f,45.f);
 addPropRegion(rng,10,10,-42.f,42.f,-45.f,48.f);
 // Fixed monument/building placements are disabled; natural resources and player-built structures remain.
 // Two authored salvage sites provide distinct loot destinations away from the spawn clearing.
 addPropRegion(rng,0,2,-86.f,-70.f,10.f,35.f);
 addPropRegion(rng,1,1,-86.f,-70.f,10.f,35.f);
 addPropRegion(rng,17,1,-86.f,-70.f,10.f,35.f);
 addPropRegion(rng,18,1,-86.f,-70.f,10.f,35.f);
 addPropRegion(rng,6,2,-86.f,-70.f,10.f,35.f);
 addPropRegion(rng,0,2,70.f,86.f,-35.f,-10.f);
 addPropRegion(rng,1,1,70.f,86.f,-35.f,-10.f);
 addPropRegion(rng,17,1,70.f,86.f,-35.f,-10.f);
 addPropRegion(rng,7,2,70.f,86.f,-35.f,-10.f);
 // Only the retained tree species are allowed in world generation.
 // Sakura keeps its legacy model index 13 so saved world prop IDs remain stable.
 addPropRegion(rng,13,6,-30.f,30.f,-54.f,-42.f);
 // Peach is enabled only after its GLB asset is supplied and registered.
 addPropRegion(rng,19,7,-96.f,-84.f,-48.f,48.f);
 addPropRegion(rng,20,5,84.f,96.f,-48.f,48.f);
 if(propModelInfo[21].hasImportedGeometry)addPropRegion(rng,21,6,-58.f,58.f,-90.f,-64.f);
 // Resource outcrops are distributed in separate peripheral clusters rather than around spawn.
 addPropRegion(rng,3,5,-88.f,-66.f,42.f,72.f);
 addPropRegion(rng,3,5,66.f,88.f,-78.f,-48.f);
 addPropRegion(rng,4,5,65.f,88.f,-72.f,-46.f);
 addPropRegion(rng,5,2,-85.f,-68.f,45.f,70.f);
 // Additional authored shrubs and ground cover soften the edges of the forest and settlements.
 addPropRegion(rng,9,6,-92.f,-82.f,-65.f,65.f);
 addPropRegion(rng,9,6,82.f,92.f,-65.f,65.f);
 addPropRegion(rng,10,8,-80.f,80.f,-92.f,-78.f);
 addPropRegion(rng,10,8,-80.f,80.f,78.f,92.f);
 // Newly approved authored supply assets. Weapons are currently world-display props;
 // pickup/equipment behavior is intentionally not implied by their visual presence.
 addPropRegion(rng,16,1,-18.f,18.f,48.f,58.f);
 addPropRegion(rng,17,5,-42.f,-20.f,-45.f,-20.f);
 addPropRegion(rng,18,2,20.f,42.f,-42.f,-22.f);

 int harvestableCount=0,containerCount=0,logicalReadyCount=0,importedGeometryCount=0;
 for(const auto& prop:worldProps){
  if(prop.modelIndex>=0&&prop.modelIndex<PROP_MODEL_COUNT&&propModelInfo[prop.modelIndex].ready)++logicalReadyCount;
  if(prop.modelIndex>=0&&prop.modelIndex<PROP_MODEL_COUNT&&propModelInfo[prop.modelIndex].hasImportedGeometry)++importedGeometryCount;
  if(isHarvestableModel(prop.modelIndex))++harvestableCount;
  if(isContainerModel(prop.modelIndex))++containerCount;
 }
 LOGI("world gameplay entities: seed=%llu total=%zu ready=%d harvestable=%d containers=%d importedGeometry=%d",
      static_cast<unsigned long long>(seed),worldProps.size(),logicalReadyCount,harvestableCount,containerCount,importedGeometryCount);
 if(logicalReadyCount!=static_cast<int>(worldProps.size())||harvestableCount==0||containerCount==0)
  LOGI("ERROR world gameplay entity validation failed: logical metadata incomplete or resource/container population missing");
}
static void drawWorldProps(M4 vp,V3 eye){
 const float viewPos[3]={eye.x,eye.y,eye.z};
 for(const auto& prop:worldProps){
  const auto& info=propModelInfo[prop.modelIndex];if(!info.ready||!info.hasImportedGeometry)continue;
  float dx=prop.x-eye.x,dz=prop.z-eye.z;
  constexpr float maxDistance=100.0f;
  if(dx*dx+dz*dz>maxDistance*maxDistance)continue;
  float s=info.baseScale*prop.scale;
  M4 local=trans(-info.centerX,-info.minY,-info.centerZ);
  // Sample the terrain directly under the model's scanned center. Sink tree
  // roots slightly into the ground to avoid visible floating from coarse bounds.
  const bool tree=isTreeModelIndex(prop.modelIndex);
  const float groundY=landscapeHeight(prop.x,prop.z)-(tree?TREE_GROUND_SINK:0.0f);
  M4 world=mul(trans(prop.x,groundY,prop.z),mul(rotY(prop.yaw),mul(scale(s,s,s),local)));
  glbDrawModel(info.name,vp.v,world.v,viewPos,0.f,-1,true);
 }
}


static bool collidesAt(float x,float z){
 // Keep hard world limits, but do not let an unstable prop narrow-phase lock the player.
 // Prop collision will be re-enabled only after its shape queries are validated on-device.
 const float playerRadius=.42f;
 return x < -100.f+playerRadius || x > 100.f-playerRadius ||
        z < -100.f+playerRadius || z > 100.f-playerRadius;
}
static void movePlayer(float dx,float dz){
 float nx=px+dx,nz=pz+dz;
 if(!collidesAt(nx,pz))px=nx;
 if(!collidesAt(px,nz))pz=nz;
}
struct BulletMark { V3 position; V3 normal; float spin; };
static std::vector<BulletMark> bulletMarks;
static std::atomic<int> bulletMarkRevision{0};
static std::mutex bulletMarksMutex;
static void addWorldImpactMark(V3 position,V3 normal,float spin){
 if(!std::isfinite(position.x)||!std::isfinite(position.y)||!std::isfinite(position.z)||
    !std::isfinite(normal.x)||!std::isfinite(normal.y)||!std::isfinite(normal.z))return;
 const float length=sqrtf(normal.x*normal.x+normal.y*normal.y+normal.z*normal.z);
 if(length<1.0e-5f)return;
 normal={normal.x/length,normal.y/length,normal.z/length};
 std::lock_guard<std::mutex> lock(bulletMarksMutex);
 if(bulletMarks.size()>=64)bulletMarks.erase(bulletMarks.begin());
 bulletMarks.push_back({position,normal,spin});
 bulletMarkRevision.fetch_add(1,std::memory_order_release);
}
static bool raycastBulletImpact(V3 origin,V3 direction,V3& hitPoint,V3& hitNormal){
 float bestDistance=100.0f;bool found=false;
 for(const auto& prop:worldProps){
  const PropModelInfo& info=propModelInfo[prop.modelIndex];if(!info.ready||!info.hasImportedGeometry||prop.modelIndex==9||prop.modelIndex==10||(isTreeModelIndex(prop.modelIndex)))continue;
  const float sc=info.baseScale*prop.scale,c=cosf(prop.yaw),s=sinf(prop.yaw);
  const float tx=prop.x-sc*(c*info.centerX+s*info.centerZ);
  const float ty=landscapeHeight(prop.x,prop.z)-sc*info.minY;
  const float tz=prop.z-sc*(-s*info.centerX+c*info.centerZ);
  const float ox=(c*(origin.x-tx)-s*(origin.z-tz))/sc;
  const float oy=(origin.y-ty)/sc;
  const float oz=(s*(origin.x-tx)+c*(origin.z-tz))/sc;
  const float dx=(c*direction.x-s*direction.z)/sc;
  const float dy=direction.y/sc;
  const float dz=(s*direction.x+c*direction.z)/sc;
  const float mins[3]={info.boundsCenterX-info.halfX,info.boundsCenterY-info.halfY,info.boundsCenterZ-info.halfZ};
  const float maxs[3]={info.boundsCenterX+info.halfX,info.boundsCenterY+info.halfY,info.boundsCenterZ+info.halfZ};
  const float origins[3]={ox,oy,oz},dirs[3]={dx,dy,dz};
  float nearT=0.0f,farT=bestDistance;V3 localNormal{0,0,0};bool hit=true;
  for(int axis=0;axis<3;axis++){
   if(std::fabs(dirs[axis])<1.0e-7f){if(origins[axis]<mins[axis]||origins[axis]>maxs[axis]){hit=false;break;}continue;}
   float t1=(mins[axis]-origins[axis])/dirs[axis],t2=(maxs[axis]-origins[axis])/dirs[axis];
   float sign=-1.0f;if(t1>t2){std::swap(t1,t2);sign=1.0f;}
   if(t1>nearT){nearT=t1;localNormal={0,0,0};if(axis==0)localNormal.x=sign;else if(axis==1)localNormal.y=sign;else localNormal.z=sign;}
   farT=std::min(farT,t2);if(nearT>farT){hit=false;break;}
  }
  if(hit&&nearT>0.02f&&nearT<bestDistance){
   bestDistance=nearT;hitPoint={origin.x+direction.x*nearT,origin.y+direction.y*nearT,origin.z+direction.z*nearT};
   hitNormal=norm({c*localNormal.x+s*localNormal.z,localNormal.y,-s*localNormal.x+c*localNormal.z});found=true;
  }
 }
 {
  std::lock_guard<std::mutex> buildingLock(buildingMutex);
  for(const auto& piece:builtPieces){float d=0.f;V3 p{};if(raycastBuiltPiece(piece,origin,direction,bestDistance,&d,&p)&&d<bestDistance){bestDistance=d;hitPoint=p;hitNormal=norm({-direction.x,0.25f,-direction.z});found=true;}}
 }
 // Height-field ray test: sample only when the shot is descending toward terrain.
 float previousT=0.05f;
 float previousGap=(origin.y+direction.y*previousT)-landscapeHeight(origin.x+direction.x*previousT,origin.z+direction.z*previousT);
 for(float t=0.30f;t<bestDistance;t+=0.30f){
  const float x=origin.x+direction.x*t,z=origin.z+direction.z*t,y=origin.y+direction.y*t;
  const float gap=y-landscapeHeight(x,z);
  if(previousGap>0.0f&&gap<=0.0f){
   float lo=previousT,hi=t;
   for(int i=0;i<10;i++){float mid=(lo+hi)*0.5f;float mx=origin.x+direction.x*mid,mz=origin.z+direction.z*mid,my=origin.y+direction.y*mid;if(my>landscapeHeight(mx,mz))lo=mid;else hi=mid;}
   const float ht=(lo+hi)*0.5f,hx=origin.x+direction.x*ht,hz=origin.z+direction.z*ht,e=0.12f;
   const float nx=-(landscapeHeight(hx+e,hz)-landscapeHeight(hx-e,hz))/(2.0f*e);
   const float nz=-(landscapeHeight(hx,hz+e)-landscapeHeight(hx,hz-e))/(2.0f*e);
   bestDistance=ht;hitPoint={hx,landscapeHeight(hx,hz)+0.006f,hz};hitNormal=norm({nx,1.0f,nz});found=true;break;
  }
  previousT=t;previousGap=gap;
 }
 return found;
}
static bool raycastAnimal(V3 origin,V3 direction,size_t& best,float& bestDistance,V3& hitPoint){
 best=animals.size();bestDistance=80.f;bool found=false;
 for(size_t i=0;i<animals.size();++i){
  const AnimalEntity& a=animals[i];V3 center{a.x,landscapeHeight(a.x,a.z)+(a.species==3?0.85f:(a.species==2?0.55f:0.32f)),a.z};
  const float radius=a.species==3?.82f:(a.species==2?.55f:(a.species==1?.28f:.38f));
  V3 oc=sub(origin,center);float b=oc.x*direction.x+oc.y*direction.y+oc.z*direction.z;
  float c=oc.x*oc.x+oc.y*oc.y+oc.z*oc.z-radius*radius,disc=b*b-c;
  if(disc<0.f)continue;float t=-b-sqrtf(disc);if(t<0.02f)t=-b+sqrtf(disc);
  if(t>0.02f&&t<bestDistance){best=i;bestDistance=t;hitPoint={origin.x+direction.x*t,origin.y+direction.y*t,origin.z+direction.z*t};found=true;}
 }
 return found;
}
static bool tryHitAnimal(){
 if(firearmSelected||playerHealth<=0)return false;
 const float rp=std::min(kCameraPitchLimit,std::max(-kCameraPitchLimit,pitch+recoilKick));
 V3 origin{px,landscapeHeight(px,pz)+(crouched?1.12f:1.65f)+jumpOffset,pz};
 V3 direction=norm({-sinf(yaw)*cosf(rp),sinf(rp),-cosf(yaw)*cosf(rp)});
 if(thirdPersonView){
  V3 cameraOrigin{origin.x-direction.x*3.6f,origin.y+1.05f,origin.z-direction.z*3.6f};
  V3 target{origin.x+direction.x*2.2f,origin.y+direction.y*1.45f,origin.z+direction.z*2.2f};
  direction=norm(sub(target,cameraOrigin));origin=cameraOrigin;
 }
 V3 hitPoint{};size_t index=animals.size();float distance=80.0f;
 const float damageMultiplier=(cheatFlags.load(std::memory_order_relaxed)&CHEAT_DAMAGE_BOOST)?5.0f:1.0f;
 if(tryDamageBuiltPiece(2.85f,selectedTool==1?BUILDING_ATTACK_HATCHET:BUILDING_ATTACK_PICKAXE,damageMultiplier))return true;
 if(!raycastAnimal(origin,direction,index,distance,hitPoint)||distance>2.85f)return false;
 V3 obstruction{},normal{};const bool blocked=raycastBulletImpact(origin,direction,obstruction,normal);
 if(blocked){
  const float obstructionDistance=sqrtf((obstruction.x-origin.x)*(obstruction.x-origin.x)+(obstruction.y-origin.y)*(obstruction.y-origin.y)+(obstruction.z-origin.z)*(obstruction.z-origin.z));
  if(obstructionDistance+0.06f<distance)return false;
 }
 AnimalEntity& animal=animals[index];animal.provoked=true;
 const float rawDamage=(selectedTool==1?36.0f:24.0f)*damageMultiplier;
 const int damage=std::max(1,static_cast<int>(ceilf(std::min(rawDamage,animal.health))));
 animal.health=std::max(0.0f,animal.health-rawDamage);
 pushCombatEvent(animal.health<=0.0f?1:0,damage,hitPoint.x,hitPoint.y,hitPoint.z);
 LOGI("animal melee hit: species=%d tool=%d damage=%d health=%.1f/%.1f distance=%.2f",animal.species,selectedTool,damage,animal.health,animal.maxHealth,distance);
 if(animal.health<=0.0f){
  const int meat=animal.species==3?3:(animal.species==2?2:1);
  animalDrops.push_back({nextAnimalDropId++,animal.x,animal.z,meat});
  ++kills;hudKills.store(kills,std::memory_order_relaxed);
  LOGI("animal killed by melee: species=%d meat_drop=%d",animal.species,meat);
  animals.erase(animals.begin()+static_cast<std::ptrdiff_t>(index));
 }
 return true;
}

static float rocketSplashFalloff(float distance,float radius){
 constexpr float kFullDamageRadius=1.0f;
 if(!std::isfinite(distance)||distance>=radius)return 0.0f;
 if(distance<=kFullDamageRadius)return 1.0f;
 return std::max(0.0f,std::min(1.0f,(radius-distance)/(radius-kFullDamageRadius)));
}
static void damageBuiltPiecesInRadius(V3 center,float radius){
 std::lock_guard<std::mutex> lock(buildingMutex);
 static thread_local std::vector<std::size_t> candidates;
 candidates.clear();
 queryBuildingSpatialRange(center.x-radius-1.6f,center.x+radius+1.6f,
                           center.z-radius-1.6f,center.z+radius+1.6f,candidates);
 if(candidates.empty())return;
 std::sort(candidates.begin(),candidates.end(),std::greater<std::size_t>());
 const float boost=(cheatFlags.load(std::memory_order_relaxed)&CHEAT_DAMAGE_BOOST)?5.0f:1.0f;
 bool topologyChanged=false;
 for(const std::size_t index:candidates){
  if(index>=builtPieces.size())continue;
  BuiltPiece& p=builtPieces[index];if(p.health<=0.0f)continue;
  const float c=cosf(p.yaw),sn=sinf(p.yaw),dx=center.x-p.x,dz=center.z-p.z;
  const float lx=dx*c+dz*sn,lz=-dx*sn+dz*c;
  const float hz=p.type==0?1.5f:.15f,hy=p.type==0?.25f:1.5f;
  const float nx=std::max(-1.5f,std::min(1.5f,lx));
  const float nz=std::max(-hz,std::min(hz,lz));
  const float ny=std::max(0.f,std::min(2.f*hy,center.y-p.baseY));
  const float wx=p.x+nx*c-nz*sn,wz=p.z+nx*sn+nz*c,wy=p.baseY+ny;
  const float ex=center.x-wx,ey=center.y-wy,ez=center.z-wz;
  const float distance=sqrtf(ex*ex+ey*ey+ez*ez);
  const float falloff=rocketSplashFalloff(distance,radius);
  if(falloff<=0.0f)continue;
  // Nearby building pieces can shield pieces behind them from splash damage.
  bool occluded=false;
  const float rayLength=std::max(0.0f,distance-0.06f);
  if(rayLength>0.02f){
   const V3 rayDir{(wx-center.x)/distance,(wy-center.y)/distance,(wz-center.z)/distance};
   for(const std::size_t blockerIndex:candidates){
    if(blockerIndex==index||blockerIndex>=builtPieces.size())continue;
    const BuiltPiece& blocker=builtPieces[blockerIndex];
    if(blocker.health<=0.0f)continue;
    float blockerDistance=0.0f;V3 blockerPoint{};
    if(raycastBuiltPiece(blocker,center,rayDir,rayLength,&blockerDistance,&blockerPoint)){
     occluded=true;break;
    }
   }
  }
  if(occluded)continue;
  const float damage=buildingDamageFor(p,BUILDING_ATTACK_ROCKET)*boost*falloff;
  if(damage<=0.0f)continue;
  const float applied=std::min(p.health,damage);
  p.health=std::max(0.0f,p.health-applied);
  pushCombatEvent(p.health<=0.0f?1:0,std::max(1,(int)ceilf(applied)),wx,wy,wz);
  buildingImpactEvents.fetch_add(1,std::memory_order_relaxed);
  lastBuildingImpactTier.store(p.materialTier,std::memory_order_relaxed);
  if(p.health<=0.0f){
   if(p.collider)physicsWorldRemoveBuilding(p.collider);
   topologyChanged=true;
  }
 }
 if(topologyChanged){
  builtPieces.erase(std::remove_if(builtPieces.begin(),builtPieces.end(),
      [](const BuiltPiece& piece){return piece.health<=0.0f;}),builtPieces.end());
  pruneUnsupportedWalls();invalidateBuildingSpatialIndex();
  rebuildLiveBuildingSocketOccupancy();rebuildBuildingNetworkIds();
 }
}
static void explodeRocket(V3 center){
 constexpr float radius=3.8f;
 const float boost=(cheatFlags.load(std::memory_order_relaxed)&CHEAT_DAMAGE_BOOST)?5.0f:1.0f;
 for(std::size_t i=0;i<animals.size();){
  AnimalEntity& a=animals[i];
  const float cy=landscapeHeight(a.x,a.z)+(a.species==3?.85f:(a.species==2?.55f:.32f));
  const float dx=a.x-center.x,dy=cy-center.y,dz=a.z-center.z;
  const float d=sqrtf(dx*dx+dy*dy+dz*dz);
  const float falloff=rocketSplashFalloff(d,radius);
  if(falloff<=0.0f){++i;continue;}
  const float damage=150.0f*boost*falloff;
  a.provoked=true;a.health=std::max(0.0f,a.health-damage);
  pushCombatEvent(a.health<=0.f?1:0,std::max(1,(int)ceilf(damage)),a.x,cy,a.z);
  if(a.health<=0.f){
   const int meat=a.species==3?3:(a.species==2?2:1);
   animalDrops.push_back({nextAnimalDropId++,a.x,a.z,meat});
   ++kills;hudKills.store(kills,std::memory_order_relaxed);
   animals.erase(animals.begin()+static_cast<std::ptrdiff_t>(i));
  }else ++i;
 }
 damageBuiltPiecesInRadius(center,radius);
 const float playerY=landscapeHeight(px,pz)+1.0f+jumpOffset;
 const float pdx=px-center.x,pdy=playerY-center.y,pdz=pz-center.z;
 const float playerDistance=sqrtf(pdx*pdx+pdy*pdy+pdz*pdz);
 const float playerFalloff=rocketSplashFalloff(playerDistance,radius);
 if(playerFalloff>0.0f&&(cheatFlags.load(std::memory_order_relaxed)&CHEAT_GOD_MODE)==0){
  const int damage=std::max(1,(int)ceilf(120.0f*playerFalloff));
  playerHealth=std::max(0,playerHealth-damage);
  hudHealth.store(playerHealth,std::memory_order_relaxed);
  pushCombatEvent(0,damage,px,playerY,pz);
 }
 addWorldImpactMark(center,{0.f,1.f,0.f},0.f);
 rocketExplosions.push_back({center,0.f});
}
static void updateRocketProjectiles(){constexpr float dt=1.0f/60.0f;for(auto& e:rocketExplosions)e.age+=dt;rocketExplosions.erase(std::remove_if(rocketExplosions.begin(),rocketExplosions.end(),[](const RocketExplosion& e){return e.age>=.55f;}),rocketExplosions.end());for(std::size_t i=0;i<rocketProjectiles.size();){RocketProjectile& r=rocketProjectiles[i];r.age+=dt;r.velocity.y-=1.8f*dt;const V3 next{r.position.x+r.velocity.x*dt,r.position.y+r.velocity.y*dt,r.position.z+r.velocity.z*dt};const V3 segment{next.x-r.position.x,next.y-r.position.y,next.z-r.position.z};const float length=sqrtf(segment.x*segment.x+segment.y*segment.y+segment.z*segment.z);const V3 direction=norm(segment);V3 worldPoint{},worldNormal{},animalPoint{};const bool worldHit=raycastBulletImpact(r.position,direction,worldPoint,worldNormal);const float worldDistance=worldHit?sqrtf((worldPoint.x-r.position.x)*(worldPoint.x-r.position.x)+(worldPoint.y-r.position.y)*(worldPoint.y-r.position.y)+(worldPoint.z-r.position.z)*(worldPoint.z-r.position.z)):100000.f;size_t animalIndex=animals.size();float animalDistance=100000.f;const bool animalHit=raycastAnimal(r.position,direction,animalIndex,animalDistance,animalPoint);bool impact=false;V3 impactPoint=next;if(animalHit&&animalDistance<=length&&animalDistance<worldDistance){impact=true;impactPoint=animalPoint;}else if(worldHit&&worldDistance<=length){impact=true;impactPoint=worldPoint;}else if(r.age>=7.0f){impact=true;impactPoint=next;}if(impact){explodeRocket(impactPoint);rocketProjectiles.erase(rocketProjectiles.begin()+static_cast<std::ptrdiff_t>(i));}else{r.position=next;++i;}}}
static void shoot(){
 if(!firearmSelected){if(cooldown>0)return;cooldown=18;tryInteractTarget();return;}
 const int activeCheats=cheatFlags.load(std::memory_order_relaxed);
 if((activeCheats&CHEAT_INFINITE_AMMO)==0&&ammo<=0)return;
 if((activeCheats&CHEAT_INFINITE_AMMO)==0){ammo--;hudAmmo.store(ammo);}else{ammo=30;hudAmmo.store(ammo);}
 // AK-47 full-auto cadence: 600 rounds/minute at the 60 Hz simulation step.
 cooldown=(activeCheats&CHEAT_RAPID_FIRE)?1:6;shotFlashTicks=4;
 const int event=shotEvents.fetch_add(1)+1;
 // The projectile leaves along the current sight line; this shot's recoil
 // is applied only after its trajectory has been sampled.
 const float shotPitch=pitch+recoilKick;
 const float stanceFactor=crouched?0.72f:1.0f;
 const float movementSpread=moving?0.0070f:0.0f;
 const float baseSpread=aimHeld?0.0035f:0.0100f;
 const float spread=(activeCheats&CHEAT_NO_SPREAD)?0.0f:(baseSpread+movementSpread)*stanceFactor;
 const float spreadYaw=sinf(static_cast<float>(event)*12.9898f)*spread;
 const float spreadPitch=cosf(static_cast<float>(event)*78.233f)*spread;
 const V3 direction=norm({-sinf(yaw+spreadYaw)*cosf(shotPitch+spreadPitch),sinf(shotPitch+spreadPitch),-cosf(yaw+spreadYaw)*cosf(shotPitch+spreadPitch)});
 if((activeCheats&CHEAT_NO_RECOIL)==0){
  const float cameraImpulse=aimHeld?0.012f:0.020f;
  recoilKick=std::min(0.24f,recoilKick+cameraImpulse);
  weaponKick=std::min(0.46f,weaponKick+0.075f);
 }else{recoilKick=0.0f;weaponKick=0.0f;}
 const V3 playerEye{px,landscapeHeight(px,pz)+(crouched?1.12f:1.65f)+jumpOffset,pz};
 V3 origin=playerEye;V3 shotDirection=direction;
 if(thirdPersonView){
  origin={playerEye.x-direction.x*3.6f,playerEye.y+1.05f,playerEye.z-direction.z*3.6f};
  const V3 target{playerEye.x+direction.x*2.2f,playerEye.y+direction.y*1.45f,playerEye.z+direction.z*2.2f};
  shotDirection=norm(sub(target,origin));
 }
 if((activeCheats&CHEAT_ROCKET_AMMO)!=0){if(rocketProjectiles.size()<24){RocketProjectile rocket{};rocket.id=nextRocketProjectileId++;rocket.position={origin.x+shotDirection.x*.42f,origin.y+shotDirection.y*.42f,origin.z+shotDirection.z*.42f};rocket.velocity={shotDirection.x*28.0f,shotDirection.y*28.0f,shotDirection.z*28.0f};rocketProjectiles.push_back(rocket);}cooldown=(activeCheats&CHEAT_RAPID_FIRE)?6:24;return;}
 V3 animalPoint{};size_t animalIndex;float animalDistance;
 const bool animalHit=raycastAnimal(origin,shotDirection,animalIndex,animalDistance,animalPoint);
 V3 point{},normal{};const bool worldHit=raycastBulletImpact(origin,shotDirection,point,normal);
 const float worldDistance=worldHit?sqrtf((point.x-origin.x)*(point.x-origin.x)+(point.y-origin.y)*(point.y-origin.y)+(point.z-origin.z)*(point.z-origin.z)):100000.f;
 // Check foundation and wall geometry along the exact projectile ray; the
 // generic world raycast does not consistently report foundation colliders.
 const float nearestBlocker=std::min(worldDistance,animalHit?animalDistance:100000.f);
 if(tryDamageBuiltPieceAlongRay(origin,shotDirection,std::min(80.0f,nearestBlocker+0.001f),BUILDING_ATTACK_PISTOL,(activeCheats&CHEAT_DAMAGE_BOOST)?5.0f:1.0f))return;
 if(animalHit&&animalDistance<worldDistance){
  AnimalEntity& animal=animals[animalIndex];animal.provoked=true;const float damage=std::min(34.f*((activeCheats&CHEAT_DAMAGE_BOOST)?5.0f:1.0f),animal.health);
   animal.health=std::max(0.f,animal.health-damage);
   const int damageDisplay=std::max(1,static_cast<int>(ceilf(damage)));
   pushCombatEvent(animal.health<=0.f?1:0,damageDisplay,animalPoint.x,animalPoint.y,animalPoint.z);
   LOGI("animal hit: species=%d damage=%d health=%.1f/%.1f",animal.species,damageDisplay,animal.health,animal.maxHealth);
  if(animal.health<=0.f){
   const int meat=animal.species==3?3:(animal.species==2?2:1);
   animalDrops.push_back({nextAnimalDropId++,animal.x,animal.z,meat});
   kills++;hudKills.store(kills,std::memory_order_relaxed);
   LOGI("animal killed: species=%d meat_drop=%d",animal.species,meat);
   animals.erase(animals.begin()+static_cast<std::ptrdiff_t>(animalIndex));
  }
 }else if(worldHit){
  std::lock_guard<std::mutex> lock(bulletMarksMutex);
  if(bulletMarks.size()>=5)bulletMarks.erase(bulletMarks.begin());
  bulletMarks.push_back({point,normal,std::fmod((float)event*2.3999632f,6.2831853f)});
  bulletMarkRevision.fetch_add(1,std::memory_order_release);
 }
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeLoadLandscapeTexture(JNIEnv* env,jclass,jstring name,jbyteArray data){if(!name||!data)return JNI_FALSE;const char* key=env->GetStringUTFChars(name,nullptr);jsize n=env->GetArrayLength(data);jbyte* bytes=env->GetByteArrayElements(data,nullptr);bool ok=landscapeLoadTexture(key,reinterpret_cast<const unsigned char*>(bytes),(size_t)n);env->ReleaseByteArrayElements(data,bytes,JNI_ABORT);env->ReleaseStringUTFChars(name,key);return ok?JNI_TRUE:JNI_FALSE;}
// Filament owns the active GL context. Do not run the retired GLES renderer's
// landscapeInit/createSkybox/glEnable path from the unified Filament renderer.
// nativePrepareFilament builds terrain and initializes Jolt immediately afterward.
static void initializeNativeGameStateForFilament(){
 nativeStateInitialized=false;nativeWorldInitialized=false;
 stoneImpactEvents.store(0);woodImpactEvents.store(0);buildingImpactEvents.store(0);lastBuildingImpactTier.store(2);
 playerDeathElapsed=-1.0f;pendingRespawn.store(false,std::memory_order_relaxed);cheatFlags.store(0,std::memory_order_relaxed);
 {std::lock_guard<std::mutex> lock(cheatDropsMutex);cheatDrops.clear();pendingCheatSpawns.clear();nextCheatDropId=1;}
 rocketProjectiles.clear();rocketExplosions.clear();nextRocketProjectileId=1;
 playerHealth=100;hudHealth.store(100);
 for(auto& slot:inventorySlots)slot=InventoryStack{};
 {std::lock_guard<std::mutex> lock(inventoryCommandMutex);inventoryMoveCommands.clear();}
 syncInventoryCounters();playerHunger=100;playerThirst=100;hudHunger.store(100);hudThirst.store(100);
 toolSwingTicks=0;toolSwingCooldownTicks=0;weaponSwitchCooldownTicks=0;toolSwingEvents.store(0,std::memory_order_relaxed);
 selectedTool=2;hudSelectedTool.store(2,std::memory_order_relaxed);firearmSelected=true;
 pendingFoodUses.store(0,std::memory_order_relaxed);pendingWaterUses.store(0,std::memory_order_relaxed);pendingAmmoCrafts.store(0,std::memory_order_relaxed);
 ammo=30;reserveAmmo=120;reloadTicks=0;worldProps.clear();
 {std::lock_guard<std::mutex> lock(buildingMutex);builtPieces.clear();invalidateBuildingSpatialIndex();nextBuiltPieceId=1;}
 simulationAccumulator=0.0f;lastFrameTimestamp=std::chrono::steady_clock::now();
 hudAmmo.store(ammo);hudReserve.store(reserveAmmo);hudKills.store(kills);hudHealth.store(playerHealth);
 {std::lock_guard<std::mutex> lock(weaponTransformMutex);publishedWeaponTransform=currentWeaponTransform();}
 nativeStateInitialized=true;
 LOGI("Filament simulation state initialized without legacy GLES renderer");
}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeInitializeFilamentState(JNIEnv*,jclass){initializeNativeGameStateForFilament();}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeInit(JNIEnv*,jclass){nativeStateInitialized=false;nativeWorldInitialized=false;stoneImpactEvents.store(0);woodImpactEvents.store(0);buildingImpactEvents.store(0);lastBuildingImpactTier.store(2);playerDeathElapsed=-1.0f;pendingRespawn.store(false,std::memory_order_relaxed);cheatFlags.store(0,std::memory_order_relaxed);{std::lock_guard<std::mutex> lock(cheatDropsMutex);cheatDrops.clear();pendingCheatSpawns.clear();nextCheatDropId=1;}rocketProjectiles.clear();rocketExplosions.clear();nextRocketProjectileId=1;playerHealth=100;hudHealth.store(100);for(auto& slot:inventorySlots)slot=InventoryStack{};{std::lock_guard<std::mutex> lock(inventoryCommandMutex);inventoryMoveCommands.clear();}syncInventoryCounters();playerHunger=100;playerThirst=100;hudHunger.store(100);hudThirst.store(100);toolSwingTicks=0;toolSwingCooldownTicks=0;weaponSwitchCooldownTicks=0;toolSwingEvents.store(0,std::memory_order_relaxed);selectedTool=2;hudSelectedTool.store(2,std::memory_order_relaxed);firearmSelected=true;pendingFoodUses.store(0,std::memory_order_relaxed);pendingWaterUses.store(0,std::memory_order_relaxed);pendingAmmoCrafts.store(0,std::memory_order_relaxed);ammo=30;reserveAmmo=120;reloadTicks=0;glbReleaseModels();worldProps.clear();{std::lock_guard<std::mutex> lock(buildingMutex);builtPieces.clear();invalidateBuildingSpatialIndex();nextBuiltPieceId=1;}physicsWorldShutdown();if(!physicsWorldInit())LOGI("Jolt physics initialization failed; using fallback movement");simulationAccumulator=0.0f;lastFrameTimestamp=std::chrono::steady_clock::now();hudAmmo.store(ammo);hudReserve.store(reserveAmmo);hudKills.store(kills);hudHealth.store(playerHealth);{std::lock_guard<std::mutex> lock(weaponTransformMutex);publishedWeaponTransform=currentWeaponTransform();}landscapeInit();createSkybox();glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glClearColor(.035f,.065f,.07f,1);nativeStateInitialized=true;}
extern "C" JNIEXPORT jintArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetPersistentState(JNIEnv* env,jclass){
 constexpr jint SAVE_MAGIC=0x52535431;
 if(!nativeStateInitialized)return nullptr;
 constexpr jsize SAVE_LENGTH=62;
 jint state[SAVE_LENGTH]{};
 state[0]=SAVE_MAGIC;state[1]=2;
 state[2]=playerHealth;state[3]=playerHunger;state[4]=playerThirst;
 state[5]=ammo;state[6]=reserveAmmo;state[7]=kills;state[8]=selectedTool;
 state[9]=hungerDrainTicks;state[10]=thirstDrainTicks;state[11]=survivalDamageTicks;
 state[12]=healthRegenDelay;state[13]=healthRegenTick;
 for(int i=0;i<INVENTORY_SLOT_COUNT;i++){state[14+i*2]=inventorySlots[i].item;state[15+i*2]=inventorySlots[i].quantity;}
 jintArray result=env->NewIntArray(SAVE_LENGTH);
 if(result)env->SetIntArrayRegion(result,0,SAVE_LENGTH,state);
 return result;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeRestorePersistentState(JNIEnv* env,jclass,jintArray input){
 preparePropModels(); // Restore logical entities even when imported GLB assets are disabled.
 constexpr jint SAVE_MAGIC=0x52535431;
 constexpr jsize SAVE_LENGTH=62;
 if(!input||env->GetArrayLength(input)!=SAVE_LENGTH)return JNI_FALSE;
 jint state[SAVE_LENGTH]{};
 env->GetIntArrayRegion(input,0,SAVE_LENGTH,state);
 if(env->ExceptionCheck()||state[0]!=SAVE_MAGIC||(state[1]!=1&&state[1]!=2))return JNI_FALSE;
 playerHealth=std::max(0,std::min(100,static_cast<int>(state[2])));
 playerHunger=std::max(0,std::min(100,static_cast<int>(state[3])));
 playerThirst=std::max(0,std::min(100,static_cast<int>(state[4])));
 ammo=std::max(0,std::min(30,static_cast<int>(state[5])));
 reserveAmmo=std::max(0,std::min(9999,static_cast<int>(state[6])));
 kills=std::max(0,static_cast<int>(state[7]));
 selectedTool=std::max(0,std::min(2,static_cast<int>(state[8])));
 // Save v1 used 45 s hunger / 30 s thirst / 5 s damage intervals.
 // Preserve elapsed progress proportionally when migrating to v2 pacing.
 const bool legacySave=state[1]==1;
 hungerDrainTicks=std::max(0,std::min(legacySave?2699:17999,static_cast<int>(state[9])));
 thirstDrainTicks=std::max(0,std::min(legacySave?1799:10799,static_cast<int>(state[10])));
 survivalDamageTicks=std::max(0,std::min(legacySave?299:1799,static_cast<int>(state[11])));
 if(legacySave){hungerDrainTicks=hungerDrainTicks*18000/2700;thirstDrainTicks=thirstDrainTicks*10800/1800;survivalDamageTicks=survivalDamageTicks*1800/300;}
 healthRegenDelay=std::max(0,std::min(18000,static_cast<int>(state[12])));
 healthRegenTick=std::max(0,std::min(29,static_cast<int>(state[13])));
 for(int i=0;i<INVENTORY_SLOT_COUNT;i++){
  const int item=state[14+i*2],quantity=state[15+i*2];
  if(isValidInventoryItem(item)&&quantity>0&&quantity<=inventoryStackLimit(item))inventorySlots[i]={item,quantity};
  else inventorySlots[i]=InventoryStack{};
 }
 syncInventoryCounters();
 hudHealth.store(playerHealth,std::memory_order_relaxed);
 hudHunger.store(playerHunger,std::memory_order_relaxed);
 hudThirst.store(playerThirst,std::memory_order_relaxed);
 hudAmmo.store(ammo,std::memory_order_relaxed);
 hudReserve.store(reserveAmmo,std::memory_order_relaxed);
 hudKills.store(kills,std::memory_order_relaxed);
 hudSelectedTool.store(selectedTool,std::memory_order_relaxed);
 firearmSelected=(selectedTool==2);
 pendingFoodUses.store(0,std::memory_order_relaxed);
 pendingWaterUses.store(0,std::memory_order_relaxed);
 pendingAmmoCrafts.store(0,std::memory_order_relaxed);
 reloadTicks=0;hudReloadTicks.store(0,std::memory_order_relaxed);
 playerDeathElapsed=-1.0f;pendingRespawn.store(false,std::memory_order_relaxed);
 LOGI("Persistent player state restored: health=%d hunger=%d thirst=%d inventory=%d/%d/%d/%d",playerHealth,playerHunger,playerThirst,inventoryStone,inventoryIronOre,inventoryCoal,inventoryWood);
 return JNI_TRUE;
}
static jint persistentFloatBits(float value){jint bits=0;static_assert(sizeof(bits)==sizeof(value),"float save encoding requires 32-bit float");std::memcpy(&bits,&value,sizeof(bits));return bits;}
static float persistentBitsFloat(jint bits){float value=0.f;std::memcpy(&value,&bits,sizeof(value));return value;}
extern "C" JNIEXPORT jintArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetPersistentWorldState(JNIEnv* env,jclass){
 if(!nativeWorldInitialized)return nullptr;
 constexpr jint WORLD_MAGIC=0x52535731;
 constexpr size_t HEADER=19,PROP_FIELDS=9,ANIMAL_FIELDS=18,DROP_FIELDS=4;
 if(worldProps.size()>50000||animals.size()>5000||animalDrops.size()>5000)return nullptr;
 std::vector<jint> state;state.reserve(HEADER+worldProps.size()*PROP_FIELDS+animals.size()*ANIMAL_FIELDS+animalDrops.size()*DROP_FIELDS);
 state.insert(state.end(),{WORLD_MAGIC,1,static_cast<jint>(worldProps.size()),static_cast<jint>(animals.size()),static_cast<jint>(animalDrops.size()),static_cast<jint>(nextWorldPropId),static_cast<jint>(nextAnimalId),static_cast<jint>(nextAnimalDropId),static_cast<jint>(static_cast<uint32_t>(persistentWorldSeed)),static_cast<jint>(static_cast<uint32_t>(persistentWorldSeed>>32)),static_cast<jint>(static_cast<uint32_t>(activeWorldSeed)),static_cast<jint>(static_cast<uint32_t>(activeWorldSeed>>32)),persistentFloatBits(px),persistentFloatBits(pz),persistentFloatBits(yaw),persistentFloatBits(pitch),persistentFloatBits(jumpOffset),crouched?1:0,thirdPersonView?1:0});
 for(const auto& p:worldProps){state.push_back(static_cast<jint>(p.id));state.push_back(p.modelIndex);state.push_back(persistentFloatBits(p.x));state.push_back(persistentFloatBits(p.z));state.push_back(persistentFloatBits(p.yaw));state.push_back(persistentFloatBits(p.scale));state.push_back(p.opened?1:0);state.push_back(p.harvestHits);state.push_back(p.harvestHitsRequired);}
 for(const auto& a:animals){state.push_back(static_cast<jint>(a.id));state.push_back(a.species);state.push_back(persistentFloatBits(a.x));state.push_back(persistentFloatBits(a.z));state.push_back(persistentFloatBits(a.homeX));state.push_back(persistentFloatBits(a.homeZ));state.push_back(persistentFloatBits(a.yaw));state.push_back(persistentFloatBits(a.health));state.push_back(persistentFloatBits(a.maxHealth));state.push_back(a.state);state.push_back(a.attackCooldown);state.push_back(a.provoked?1:0);state.push_back(persistentFloatBits(a.wanderPhase));state.push_back(persistentFloatBits(a.wanderTargetX));state.push_back(persistentFloatBits(a.wanderTargetZ));state.push_back(a.wanderPauseTicks);state.push_back(a.hasWanderTarget?1:0);state.push_back(persistentFloatBits(a.animationSpeed));}
 for(const auto& d:animalDrops){state.push_back(static_cast<jint>(d.id));state.push_back(persistentFloatBits(d.x));state.push_back(persistentFloatBits(d.z));state.push_back(d.amount);}
 if(state.size()>static_cast<size_t>(INT_MAX))return nullptr;
 jintArray result=env->NewIntArray(static_cast<jsize>(state.size()));
 if(result&&!state.empty())env->SetIntArrayRegion(result,0,static_cast<jsize>(state.size()),state.data());
 return result;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeRestorePersistentWorldState(JNIEnv* env,jclass,jintArray input){
 constexpr jint WORLD_MAGIC=0x52535731;
 constexpr size_t HEADER=19,PROP_FIELDS=9,ANIMAL_FIELDS=18,DROP_FIELDS=4;
 if(!nativeWorldInitialized||!input)return JNI_FALSE;
 const jsize length=env->GetArrayLength(input);if(length<static_cast<jsize>(HEADER))return JNI_FALSE;
 std::vector<jint> state(static_cast<size_t>(length));
 env->GetIntArrayRegion(input,0,length,state.data());
 if(env->ExceptionCheck()||state[0]!=WORLD_MAGIC||state[1]!=1)return JNI_FALSE;
 const int propCount=state[2],animalCount=state[3],dropCount=state[4];
 if(propCount<0||propCount>50000||animalCount<0||animalCount>5000||dropCount<0||dropCount>5000)return JNI_FALSE;
 const uint64_t savedSeed=static_cast<uint64_t>(static_cast<uint32_t>(state[8]))|(static_cast<uint64_t>(static_cast<uint32_t>(state[9]))<<32);
 if(savedSeed!=persistentWorldSeed)return JNI_FALSE;
 const float restoredPlayerX=persistentBitsFloat(state[12]),restoredPlayerZ=persistentBitsFloat(state[13]);
 const float restoredYaw=persistentBitsFloat(state[14]),restoredPitch=persistentBitsFloat(state[15]),restoredJumpOffset=persistentBitsFloat(state[16]);
 const int restoredCrouched=state[17],restoredThirdPerson=state[18];
 if(!std::isfinite(restoredPlayerX)||!std::isfinite(restoredPlayerZ)||!std::isfinite(restoredYaw)||!std::isfinite(restoredPitch)||!std::isfinite(restoredJumpOffset)||
    std::fabs(restoredPlayerX)>96.f||std::fabs(restoredPlayerZ)>96.f||std::fabs(restoredYaw)>100000.f||
    restoredPitch< -kCameraPitchLimit||restoredPitch>kCameraPitchLimit||restoredJumpOffset<0.f||restoredJumpOffset>5.f||
    restoredCrouched<0||restoredCrouched>1||restoredThirdPerson<0||restoredThirdPerson>1)return JNI_FALSE;
 const uint64_t expected=HEADER+static_cast<uint64_t>(propCount)*PROP_FIELDS+static_cast<uint64_t>(animalCount)*ANIMAL_FIELDS+static_cast<uint64_t>(dropCount)*DROP_FIELDS;
 if(expected!=static_cast<uint64_t>(length))return JNI_FALSE;
 size_t at=HEADER;
 std::vector<WorldProp> restoredProps;restoredProps.reserve(static_cast<size_t>(propCount));
 std::unordered_set<uint32_t> seenPropIds,seenAnimalIds,seenDropIds;
 seenPropIds.reserve(static_cast<size_t>(propCount));seenAnimalIds.reserve(static_cast<size_t>(animalCount));seenDropIds.reserve(static_cast<size_t>(dropCount));
 uint32_t maxPropId=0,maxAnimalId=0,maxDropId=0;
 for(int i=0;i<propCount;i++){
  WorldProp p{};p.id=static_cast<uint32_t>(state[at++]);p.modelIndex=state[at++];
  p.x=persistentBitsFloat(state[at++]);p.z=persistentBitsFloat(state[at++]);p.yaw=persistentBitsFloat(state[at++]);p.scale=persistentBitsFloat(state[at++]);
  const int opened=state[at++];p.harvestHits=state[at++];p.harvestHitsRequired=state[at++];
  if(p.id==0||!seenPropIds.insert(p.id).second)return JNI_FALSE;
  if(p.modelIndex==14){maxPropId=std::max(maxPropId,p.id);continue;} // Drop legacy monument buildings from existing world saves.
  if(p.modelIndex<0||p.modelIndex>=PROP_MODEL_COUNT||!propModelInfo[p.modelIndex].ready||
     !std::isfinite(p.x)||!std::isfinite(p.z)||!std::isfinite(p.yaw)||!std::isfinite(p.scale)||
     std::fabs(p.x)>100.f||std::fabs(p.z)>100.f||p.scale<=0.f||p.scale>10.f||opened<0||opened>1||
     p.harvestHits<0||p.harvestHits>1000||p.harvestHitsRequired<0||p.harvestHitsRequired>1000)return JNI_FALSE;
  if(p.modelIndex==15&&(!isValidInventoryItem(p.harvestHits)||p.harvestHitsRequired<=0||p.harvestHitsRequired>inventoryStackLimit(p.harvestHits)))return JNI_FALSE;
  if(isHarvestableModel(p.modelIndex)&&(p.harvestHitsRequired<=0||p.harvestHits>=p.harvestHitsRequired))return JNI_FALSE;
  p.opened=opened!=0;maxPropId=std::max(maxPropId,p.id);restoredProps.push_back(p);
 }
 std::vector<AnimalEntity> restoredAnimals;restoredAnimals.reserve(static_cast<size_t>(animalCount));
 for(int i=0;i<animalCount;i++){
  AnimalEntity a{};a.id=static_cast<uint32_t>(state[at++]);a.species=state[at++];
  a.x=persistentBitsFloat(state[at++]);a.z=persistentBitsFloat(state[at++]);a.homeX=persistentBitsFloat(state[at++]);a.homeZ=persistentBitsFloat(state[at++]);
  a.yaw=persistentBitsFloat(state[at++]);a.health=persistentBitsFloat(state[at++]);a.maxHealth=persistentBitsFloat(state[at++]);
  a.state=state[at++];a.attackCooldown=state[at++];const int provoked=state[at++];
  a.wanderPhase=persistentBitsFloat(state[at++]);a.wanderTargetX=persistentBitsFloat(state[at++]);a.wanderTargetZ=persistentBitsFloat(state[at++]);
  a.wanderPauseTicks=state[at++];const int hasTarget=state[at++];a.animationSpeed=persistentBitsFloat(state[at++]);
  if(a.id==0||!seenAnimalIds.insert(a.id).second||a.species<0||a.species>3||!std::isfinite(a.x)||!std::isfinite(a.z)||!std::isfinite(a.homeX)||!std::isfinite(a.homeZ)||
     !std::isfinite(a.yaw)||!std::isfinite(a.health)||!std::isfinite(a.maxHealth)||!std::isfinite(a.wanderPhase)||
     !std::isfinite(a.wanderTargetX)||!std::isfinite(a.wanderTargetZ)||!std::isfinite(a.animationSpeed)||
     std::fabs(a.x)>100.f||std::fabs(a.z)>100.f||std::fabs(a.homeX)>100.f||std::fabs(a.homeZ)>100.f||
     a.maxHealth<=0.f||a.maxHealth>1000.f||a.health<0.f||a.health>a.maxHealth||a.state<0||a.state>10||
     a.attackCooldown<0||a.attackCooldown>10000||provoked<0||provoked>1||a.wanderPauseTicks<0||a.wanderPauseTicks>10000||
     hasTarget<0||hasTarget>1||a.animationSpeed<=0.f||a.animationSpeed>10.f)return JNI_FALSE;
  a.provoked=provoked!=0;a.hasWanderTarget=hasTarget!=0;maxAnimalId=std::max(maxAnimalId,a.id);restoredAnimals.push_back(a);
 }
 std::vector<AnimalDrop> restoredDrops;restoredDrops.reserve(static_cast<size_t>(dropCount));
 for(int i=0;i<dropCount;i++){
  AnimalDrop d{};d.id=static_cast<uint32_t>(state[at++]);d.x=persistentBitsFloat(state[at++]);d.z=persistentBitsFloat(state[at++]);d.amount=state[at++];
  if(d.id==0||!seenDropIds.insert(d.id).second||!std::isfinite(d.x)||!std::isfinite(d.z)||std::fabs(d.x)>100.f||std::fabs(d.z)>100.f||d.amount<=0||d.amount>99)return JNI_FALSE;
  maxDropId=std::max(maxDropId,d.id);restoredDrops.push_back(d);
 }
 if(maxPropId>=UINT32_MAX-1u||maxAnimalId>=UINT32_MAX-1u||maxDropId>=UINT32_MAX-1u)return JNI_FALSE;
 const uint32_t savedNextPropId=static_cast<uint32_t>(state[5]);
 const uint32_t savedNextAnimalId=static_cast<uint32_t>(state[6]);
 const uint32_t savedNextDropId=static_cast<uint32_t>(state[7]);
 if(savedNextPropId==UINT32_MAX||savedNextAnimalId==UINT32_MAX||savedNextDropId==UINT32_MAX)return JNI_FALSE;
 worldProps.swap(restoredProps);animals.swap(restoredAnimals);animalDrops.swap(restoredDrops);
 px=restoredPlayerX;pz=restoredPlayerZ;yaw=std::remainder(restoredYaw,6.2831853f);pitch=restoredPitch;jumpOffset=restoredJumpOffset;
 crouched=restoredCrouched!=0;thirdPersonView=restoredThirdPerson!=0;jumpVelocity=0.f;fallbackVelocityX=0.f;fallbackVelocityZ=0.f;
 moving=false;lookActive=false;fireHeld=false;hudFireHeld=false;aimHeld=false;joyX=joyY=0.f;clearTouches();cameraFovCurrent=1.18f;recoilKick=0.f;weaponKick=0.f;
 activeWorldSeed=static_cast<uint64_t>(static_cast<uint32_t>(state[10]))|(static_cast<uint64_t>(static_cast<uint32_t>(state[11]))<<32);
 nextWorldPropId=std::max(savedNextPropId==0?1u:savedNextPropId,maxPropId+1u);
 nextAnimalId=std::max(savedNextAnimalId==0?1u:savedNextAnimalId,maxAnimalId+1u);
 nextAnimalDropId=std::max(savedNextDropId==0?1u:savedNextDropId,maxDropId+1u);
 animalNavigationReset();
 rebuildJoltWorld();
 LOGI("Persistent world restored: props=%zu animals=%zu meatDrops=%zu",worldProps.size(),animals.size(),animalDrops.size());
 return JNI_TRUE;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeLoadModel(JNIEnv* env,jclass,jstring jname,jbyteArray jdata){if(!jname||!jdata)return JNI_FALSE;const char* name=env->GetStringUTFChars(jname,nullptr);jsize len=env->GetArrayLength(jdata);std::vector<unsigned char> bytes((size_t)len);env->GetByteArrayRegion(jdata,0,len,reinterpret_cast<jbyte*>(bytes.data()));bool ok=glbLoadModel(name,bytes.data(),bytes.size());env->ReleaseStringUTFChars(jname,name);return ok?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeScanModelGeometry(JNIEnv* env,jclass,jstring jname,jbyteArray jdata){
 if(!jname||!jdata)return JNI_FALSE;
 const char* name=env->GetStringUTFChars(jname,nullptr);
 if(!name)return JNI_FALSE;
 const jsize length=env->GetArrayLength(jdata);
 if(length<=0){LOGI("ERROR empty GLB data for CPU scan: %s",name);env->ReleaseStringUTFChars(jname,name);return JNI_FALSE;}
 // Avoid a second full-size native copy of the Java asset byte array. JNI may
 // pin or make one VM-managed copy; the scanner consumes it read-only.
 jboolean isCopy=JNI_FALSE;
 jbyte* javaBytes=env->GetByteArrayElements(jdata,&isCopy);
 if(!javaBytes){LOGI("ERROR unable to access GLB bytes for CPU scan: %s (%d bytes)",name,(int)length);env->ReleaseStringUTFChars(jname,name);return JNI_FALSE;}
 char message[256]={0};
 LOGI("BEGIN CPU-only GLB geometry scan: %s (%d bytes, jniCopy=%s)",name,(int)length,isCopy==JNI_TRUE?"yes":"no");
 const bool ok=glbScanModelGeometry(name,reinterpret_cast<const unsigned char*>(javaBytes),
                                    static_cast<size_t>(length),message,sizeof(message));
 env->ReleaseByteArrayElements(jdata,javaBytes,JNI_ABORT);
 LOGI("%s CPU-only GLB geometry scan: %s: %s",ok?"PASS":"ERROR",name,message);
 env->ReleaseStringUTFChars(jname,name);
 return ok?JNI_TRUE:JNI_FALSE;
}



extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeSetModelBounds(JNIEnv* env,jclass,jstring jname,jfloat minX,jfloat minY,jfloat minZ,jfloat maxX,jfloat maxY,jfloat maxZ){
 if(!jname)return JNI_FALSE;
 const char* name=env->GetStringUTFChars(jname,nullptr);
 if(!name)return JNI_FALSE;
 bool registered=false;
 for(auto& info:propModelInfo){
  if(strcmp(info.name,name)!=0)continue;
  const float height=maxY-minY;
  if(!(height>.001f)||!std::isfinite(height)){
   info.ready=false;info.baseCenterReady=false;
   LOGI("ERROR Filament supplied invalid model bounds: %s",name);
   break;
  }
  const bool tree=strcmp(name,"sakura_tree")==0||strcmp(name,"quiver_tree")==0||strcmp(name,"coconut_palm")==0||strcmp(name,"peach_tree")==0;
  info.centerX=(minX+maxX)*.5f;info.centerZ=(minZ+maxZ)*.5f;info.minY=minY;
  if(tree){
   float groundX=0.f,groundY=0.f,groundZ=0.f;
   GLBColliderBox boxes[64];
   const int boxCount=glbGetModelColliderBoxes(name,boxes,64);
   if(boxCount<=0||!glbGetModelGroundAnchor(name,&groundX,&groundY,&groundZ)){
    info.ready=false;info.baseCenterReady=false;
    LOGI("ERROR tree geometry registration refused: scan boxes=%d and ground anchor must both be valid (%s)",boxCount,name);
    break;
   }
   info.centerX=groundX;info.minY=groundY;info.centerZ=groundZ;
   info.baseCenterX=groundX;info.baseCenterZ=groundZ;info.baseCenterReady=true;
   LOGI("Tree base support derived from GLB vertices: %s anchor=(%.5f,%.5f,%.5f) primitives=%d",
        name,groundX,groundY,groundZ,boxCount);
  }else{
   info.baseCenterReady=false;
  }
  info.baseScale=info.targetHeight/height;
  info.halfX=(maxX-minX)*.5f;info.halfY=height*.5f;info.halfZ=(maxZ-minZ)*.5f;
  info.boundsCenterX=(minX+maxX)*.5f;info.boundsCenterY=(minY+maxY)*.5f;info.boundsCenterZ=(minZ+maxZ)*.5f;
  info.radiusXZ=sqrtf(info.halfX*info.halfX+info.halfZ*info.halfZ);
  info.hasImportedGeometry=true;info.ready=true;
  registered=true;
  LOGI("Filament model bounds registered: %s height=%.3f scale=%.4f",name,height,info.baseScale);
  break;
 }
 if(!registered)LOGI("ERROR no native world-prop registration matched Filament model: %s",name);
 env->ReleaseStringUTFChars(jname,name);
 return registered?JNI_TRUE:JNI_FALSE;
}

static void rebuildJoltWorld(){
 if(!physicsWorldReady())return;
 for(auto& prop:worldProps)prop.colliderHandle=0;
 {std::lock_guard<std::mutex> lock(buildingMutex);for(auto& piece:builtPieces)piece.collider=0;}
 physicsWorldClearStatic();
 float terrainSamples[129*129];int sampleCount=0;float originX=0.0f,originZ=0.0f,spacing=0.0f;
 const bool terrainReady =
     landscapeCopyCollisionHeights(terrainSamples,129*129,&sampleCount,&originX,&originZ,&spacing) &&
     physicsWorldSetTerrain(terrainSamples,(unsigned int)sampleCount,originX,originZ,spacing);
 if(!terrainReady){
  LOGI("Jolt terrain unavailable; disabling incomplete physics world and using bounded fallback movement");
  physicsWorldShutdown();
  return;
 }
 int bodyCount=0;
 for(auto& prop:worldProps){
  const auto& info=propModelInfo[prop.modelIndex];
  if(!info.ready||!info.hasImportedGeometry||prop.modelIndex==9||prop.modelIndex==10)continue;
  const float s=info.baseScale*prop.scale;
  const bool tree=isTreeModelIndex(prop.modelIndex);
  if(tree){
   // Trees use one narrow, world-space cylinder at the scanned model center.
   // Its radius stays constant across tree variants and never follows the canopy AABB.
   const float treeHeight=std::max(0.5f,info.halfY*2.0f*s);
   const float colliderHeight=std::max(0.5f,treeHeight*TREE_COLLIDER_HEIGHT_RATIO);
   const float groundY=landscapeHeight(prop.x,prop.z);
   const float halfHeight=(colliderHeight+TREE_GROUND_SINK)*0.5f;
   const float centerY=groundY+(colliderHeight-TREE_GROUND_SINK)*0.5f;
   const float c=cosf(prop.yaw),sn=sinf(prop.yaw);
   if(!info.baseCenterReady){LOGI("ERROR tree collision has no scanned base support center: %s",info.name);physicsWorldShutdown();return;}
   const float localTrunkX=info.baseCenterX-info.centerX;
   const float localTrunkZ=info.baseCenterZ-info.centerZ;
   const float trunkWorldX=prop.x+s*(c*localTrunkX+sn*localTrunkZ);
   const float trunkWorldZ=prop.z+s*(-sn*localTrunkX+c*localTrunkZ);
   if(physicsWorldAddManagedStaticCylinder(trunkWorldX,centerY,trunkWorldZ,
       TREE_TRUNK_COLLIDER_RADIUS,halfHeight,0.82f,&prop.colliderHandle))++bodyCount;
   else LOGI("WARNING failed to create tree collider: id=%u model=%d",prop.id,prop.modelIndex);
   continue;
  }
  // Non-tree props retain their measured oriented box collision.
  const float c=cosf(prop.yaw),sn=sinf(prop.yaw);
  const float localCenterX=info.boundsCenterX-info.centerX;
  const float localCenterY=info.boundsCenterY-info.minY;
  const float localCenterZ=info.boundsCenterZ-info.centerZ;
  const float centerX=prop.x+s*(c*localCenterX+sn*localCenterZ);
  const float centerY=landscapeHeight(prop.x,prop.z)+s*localCenterY;
  const float centerZ=prop.z+s*(-sn*localCenterX+c*localCenterZ);
  const float halfX=info.halfX;
  const float halfY=info.halfY;
  const float halfZ=info.halfZ;
  if(physicsWorldAddManagedStaticBox(centerX,centerY,centerZ,halfX*s,halfY*s,halfZ*s,
      prop.yaw,0.82f,&prop.colliderHandle))++bodyCount;
  else LOGI("WARNING failed to create world-prop collider: id=%u model=%d",prop.id,prop.modelIndex);
 }
 if(!physicsWorldCreateCharacter(px,landscapeHeight(px,pz)+jumpOffset,pz)){
  LOGI("Jolt character creation failed; disabling incomplete physics world");
  physicsWorldShutdown();
  return;
 }
 {
  std::lock_guard<std::mutex> lock(buildingMutex);
  for(auto& piece:builtPieces){
   const float hy=piece.type==0?.25f:1.5f,hz=piece.type==0?1.5f:.15f;
   if(!physicsWorldAddBuildingBox(piece.x,piece.baseY+hy,piece.z,1.5f,hy,hz,piece.yaw,.92f,&piece.collider))
    LOGI("ERROR failed to recreate player building collider: id=%u",piece.id);
  }
 }
 LOGI("Jolt world ready: staticBodies=%d props=%zu",bodyCount,worldProps.size());
}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeSetWorldSeed(JNIEnv*,jclass,jlong seed){
 nativeWorldInitialized=false;
 activeWorldSeed=static_cast<uint64_t>(seed);if(activeWorldSeed==0)activeWorldSeed=0x4d595df4d0f33173ULL;persistentWorldSeed=activeWorldSeed;
 {std::lock_guard<std::mutex> lock(bulletMarksMutex);bulletMarks.clear();bulletMarkRevision.fetch_add(1,std::memory_order_release);}
 landscapeSetWorldSeed(activeWorldSeed);generateWorldProps(activeWorldSeed);const bool navigationReady=animalNavigationBuild();LOGI("Recast/Detour animal navigation: %s",navigationReady?"ready":"unavailable; using direct steering fallback");animalNavigationReset();nextAnimalId=1;nextAnimalDropId=1;
 spawnAnimals(activeWorldSeed);rebuildJoltWorld();nativeWorldInitialized=true;
}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeRebuildWorldPhysics(JNIEnv*,jclass){
 rebuildJoltWorld();
}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeResize(JNIEnv*,jclass,jint w,jint h){aspect=(float)w/(float)std::max(1,h);glViewport(0,0,w,h);}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeSetRenderSize(JNIEnv*,jclass,jint w,jint h){aspect=(float)w/(float)std::max(1,h);}
static void spawnAnimals(uint64_t seed){
 animals.clear();animalDrops.clear();{std::lock_guard<std::mutex> lock(combatEventsMutex);combatEvents.clear();}
 uint64_t state=seed^0x9e3779b97f4a7c15ULL;
 const int speciesList[]={0,0,1,1,2,2,3};
 for(int i=0;i<7;i++){
  AnimalEntity a;a.id=nextAnimalId++;a.species=speciesList[i];
  // Fixed, seed-derived habitat regions. Animal placement never references player px/pz.
  float minX=-20.f,maxX=20.f,minZ=-80.f,maxZ=-55.f;
  if(a.species==0){minX=-76.f;maxX=-46.f;minZ=-48.f;maxZ=42.f;}
  else if(a.species==2){minX=38.f;maxX=72.f;minZ=-48.f;maxZ=48.f;}
  else if(a.species==3){minX=-78.f;maxX=-52.f;minZ=58.f;maxZ=82.f;}
  a.x=minX+propRandom01(state)*(maxX-minX);
  a.z=minZ+propRandom01(state)*(maxZ-minZ);
  a.homeX=a.x;a.homeZ=a.z;a.yaw=propRandom01(state)*6.2831853f;
  a.maxHealth=a.species==3?170.f:(a.species==2?90.f:(a.species==0?42.f:26.f));a.health=a.maxHealth;
  a.wanderPhase=propRandom01(state)*6.2831853f;a.wanderTargetX=a.x;a.wanderTargetZ=a.z;a.wanderPauseTicks=30+static_cast<int>(propRandom01(state)*90.f);animals.push_back(a);
 }
 LOGI("animal population initialized: %zu entities in fixed seed-based habitat regions",animals.size());
}
static float animalAngleDelta(float target,float current){
  return atan2f(sinf(target-current),cosf(target-current));
}
static void turnAnimalToward(AnimalEntity& a,float targetYaw){
  const float delta=animalAngleDelta(targetYaw,a.yaw);
  const float maxTurn=0.12f;
  a.yaw+=std::max(-maxTurn,std::min(maxTurn,delta));
  if(std::fabs(delta)<0.012f)a.yaw=targetYaw;
  if(a.yaw>3.14159265f)a.yaw-=6.2831853f;
  else if(a.yaw< -3.14159265f)a.yaw+=6.2831853f;
}
static void updateAnimals(){
  constexpr float TAU=6.28318530718f;
  constexpr float PREDATOR_KEEP_DISTANCE=1.95f;
  for(size_t i=0;i<animals.size();++i){
   AnimalEntity& a=animals[i];if(a.attackCooldown>0)--a.attackCooldown;
   const float dx=px-a.x,dz=pz-a.z,dist=sqrtf(dx*dx+dz*dz);
   const float homeDx=a.homeX-a.x,homeDz=a.homeZ-a.z,homeDist=sqrtf(homeDx*homeDx+homeDz*homeDz);
   const bool passive=a.species<=1;
   const float territoryRadius=a.species==3?10.f:(a.species==2?14.f:12.f);
   const bool returning=homeDist>territoryRadius;
   // Hysteresis keeps an animal from rapidly switching between calm and alert
   // when the player stands exactly on a perception boundary.
   const bool wasFleeing=a.state==1;
   const bool wasChasing=a.state==2;
   const float fleeEnter=a.provoked?18.f:10.f;
   const float fleeExit=a.provoked?21.f:12.f;
   const bool flee=!returning&&passive&&(dist<(wasFleeing?fleeExit:fleeEnter));
   const float chaseEnter=a.species==2?8.f:6.f;
   const float chaseExit=chaseEnter+2.f;
   const bool predatorChase=!returning&&!passive&&(dist<(wasChasing?chaseExit:chaseEnter));
   float moveX=0.f,moveZ=0.f;
   float navigationTargetX=0.f,navigationTargetZ=0.f;bool hasNavigationTarget=false;
   if(returning){
    navigationTargetX=a.homeX;navigationTargetZ=a.homeZ;hasNavigationTarget=true;
    a.state=0;a.animationSpeed=1.0f;
    const float inv=1.f/std::max(.001f,homeDist);
    const float speed=homeDist>territoryRadius*1.8f?.085f:.045f;
    moveX=homeDx*inv*speed;moveZ=homeDz*inv*speed;
   }else if(flee){
    a.state=1;a.animationSpeed=2.15f;
    const float inv=1.f/std::max(.001f,dist);
    const float speed=a.species==1?.155f:.125f;
    moveX=-dx*inv*speed;moveZ=-dz*inv*speed;
    navigationTargetX=std::max(-94.f,std::min(94.f,a.x+(a.x-px)*12.f*inv));
    navigationTargetZ=std::max(-94.f,std::min(94.f,a.z+(a.z-pz)*12.f*inv));hasNavigationTarget=true;
   }else if(predatorChase){
    a.state=2;a.animationSpeed=1.55f;
    // Stop at a combat standoff distance instead of moving onto the player's origin.
    if(dist>PREDATOR_KEEP_DISTANCE){
     const float inv=1.f/std::max(.001f,dist);
     const float speed=std::min(a.species==3?.075f:.115f,dist-PREDATOR_KEEP_DISTANCE);
     moveX=dx*inv*speed;moveZ=dz*inv*speed;
     navigationTargetX=px-dx*inv*2.35f;navigationTargetZ=pz-dz*inv*2.35f;hasNavigationTarget=true;
    }
    if(dist<2.25f&&a.attackCooldown==0){
     const int damage=a.species==3?18:10;if((cheatFlags.load(std::memory_order_relaxed)&CHEAT_GOD_MODE)==0){playerHealth=std::max(0,playerHealth-damage);hudHealth.store(playerHealth,std::memory_order_relaxed);}
     healthRegenDelay=480;a.attackCooldown=a.species==3?105:75;
     pushCombatEvent(2,damage,px,landscapeHeight(px,pz)+1.1f,pz);
     LOGI("animal attack: species=%d player_damage=%d player_health=%d",a.species,damage,playerHealth);
    }
   }else{
    a.state=0;a.animationSpeed=1.0f;
    if(a.wanderPauseTicks>0){
     --a.wanderPauseTicks;
    }else{
     if(!a.hasWanderTarget){
      const float angle=propRandom01(activeWorldSeed)*TAU;
      const float radius=2.0f+propRandom01(activeWorldSeed)*5.0f;
      a.wanderTargetX=a.homeX+cosf(angle)*radius;
      a.wanderTargetZ=a.homeZ+sinf(angle)*radius;
      const float homeOffsetX=a.wanderTargetX-a.homeX,homeOffsetZ=a.wanderTargetZ-a.homeZ;
      const float homeOffset=sqrtf(homeOffsetX*homeOffsetX+homeOffsetZ*homeOffsetZ);
      if(homeOffset>8.0f){a.wanderTargetX=a.homeX+homeOffsetX*(8.0f/homeOffset);a.wanderTargetZ=a.homeZ+homeOffsetZ*(8.0f/homeOffset);}
      a.hasWanderTarget=true;
     }
     const float dxTarget=a.wanderTargetX-a.x,dzTarget=a.wanderTargetZ-a.z;
     const float targetLength=sqrtf(dxTarget*dxTarget+dzTarget*dzTarget);
     if(targetLength>0.70f){
      const float speed=a.species==1?.018f:(a.species==0?.014f:(a.species==2?.022f:.016f));
      moveX=dxTarget/targetLength*speed;moveZ=dzTarget/targetLength*speed;
      navigationTargetX=a.wanderTargetX;navigationTargetZ=a.wanderTargetZ;hasNavigationTarget=true;
     }else{
      a.hasWanderTarget=false;
      a.wanderPauseTicks=45+static_cast<int>(propRandom01(activeWorldSeed)*135.0f);
     }
    }
   }
   // Recast/Detour supplies global terrain-aware routing; existing local separation
   // remains responsible for nearby animal avoidance and preserves behavior tuning.
   const float intendedSpeed=sqrtf(moveX*moveX+moveZ*moveZ);
   if(hasNavigationTarget&&intendedSpeed>0.0005f){
    float routeX=0.f,routeZ=0.f;
    if(animalNavigationSteer(a.id,a.x,a.z,navigationTargetX,navigationTargetZ,&routeX,&routeZ)){
     moveX=routeX*intendedSpeed;moveZ=routeZ*intendedSpeed;
    }
   }
   // Local separation steering prevents animals from occupying the same space.
   // It is deliberately local (O(n^2) over the small, capped animal population).
   float separationX=0.f,separationZ=0.f;
   for(size_t j=0;j<animals.size();++j){
    if(i==j)continue;
    const AnimalEntity& other=animals[j];
    const float sx=a.x-other.x,sz=a.z-other.z;
    const float d2=sx*sx+sz*sz;
    constexpr float SEPARATION_RADIUS=1.65f;
    if(d2>0.0004f&&d2<SEPARATION_RADIUS*SEPARATION_RADIUS){
     const float d=sqrtf(d2);
     const float weight=(SEPARATION_RADIUS-d)/SEPARATION_RADIUS;
     separationX+=(sx/d)*weight;
     separationZ+=(sz/d)*weight;
    }
   }
   const float separationLength=sqrtf(separationX*separationX+separationZ*separationZ);
   if(separationLength>0.001f){
    const float separationStrength=separationLength;
    separationX/=separationLength;separationZ/=separationLength;
    const float intendedLength=sqrtf(moveX*moveX+moveZ*moveZ);
    if(intendedLength>0.0005f){
     // Blend avoidance with the current goal so animals still pursue/flee coherently.
     moveX=moveX*0.72f+separationX*intendedLength*0.28f;
     moveZ=moveZ*0.72f+separationZ*intendedLength*0.28f;
    }else if(separationStrength>0.35f){
     moveX=separationX*0.022f;moveZ=separationZ*0.022f;
    }
   }
   // Soft world-edge steering avoids repeatedly pressing against the map boundary.
   constexpr float WORLD_LIMIT=96.f,EDGE_STEER_START=5.f;
   if(a.x>WORLD_LIMIT-EDGE_STEER_START)moveX-=0.035f*((a.x-(WORLD_LIMIT-EDGE_STEER_START))/EDGE_STEER_START);
   else if(a.x< -WORLD_LIMIT+EDGE_STEER_START)moveX+=0.035f*(((-WORLD_LIMIT+EDGE_STEER_START)-a.x)/EDGE_STEER_START);
   if(a.z>WORLD_LIMIT-EDGE_STEER_START)moveZ-=0.035f*((a.z-(WORLD_LIMIT-EDGE_STEER_START))/EDGE_STEER_START);
   else if(a.z< -WORLD_LIMIT+EDGE_STEER_START)moveZ+=0.035f*(((-WORLD_LIMIT+EDGE_STEER_START)-a.z)/EDGE_STEER_START);
   // Rotate to the movement heading before translating. Animal models face local -Z:
   // rotY(yaw) therefore maps their forward axis to (-sin(yaw), -cos(yaw)).
   const float moveLength=sqrtf(moveX*moveX+moveZ*moveZ);
   const bool hasMoveIntent=moveLength>0.0005f;
   float desiredYaw=a.yaw;
   if(hasMoveIntent){
    desiredYaw=atan2f(-moveX,-moveZ);
   }else if(predatorChase&&dist>0.001f){
    // Keep a predator visually focused on the player even inside its attack standoff.
    desiredYaw=atan2f(-dx,-dz);
   }
   const float turnError=animalAngleDelta(desiredYaw,a.yaw);
   turnAnimalToward(a,desiredYaw);
   // Do not allow sideways skating while the body is still turning.
   // Once aligned, move along the model's actual forward axis, not the stale steering vector.
   constexpr float MOVE_ALIGNMENT_EPSILON=0.075f;
   if(hasMoveIntent&&std::fabs(turnError)<=MOVE_ALIGNMENT_EPSILON){
    const float speed=moveLength;
    a.x+=-sinf(a.yaw)*speed;
    a.z+=-cosf(a.yaw)*speed;
   }
   a.x=std::max(-96.f,std::min(96.f,a.x));a.z=std::max(-96.f,std::min(96.f,a.z));
  }
}
static void drawAnimals(M4 vp,V3 eye){
 const float viewPos[3]={eye.x,eye.y,eye.z};
 for(const auto& a:animals){
  const float dx=a.x-eye.x,dz=a.z-eye.z;if(dx*dx+dz*dz>90.f*90.f)continue;
  const char* model=a.species==0?"chicken":(a.species==1?"pigeon":(a.species==2?"coyote":"polarbear"));
  const float s=a.species==0?.72f:(a.species==1?.48f:(a.species==2?1.05f:1.38f));
  M4 world=mul(trans(a.x,landscapeHeight(a.x,a.z),a.z),mul(rotY(a.yaw),scale(s,s,s)));
  glbDrawModel(model,vp.v,world.v,viewPos,0.f,-1,true);
 }
 for(const auto& d:animalDrops){
  const float dx=d.x-eye.x,dz=d.z-eye.z;if(dx*dx+dz*dz>45.f*45.f)continue;
  M4 world=mul(trans(d.x,landscapeHeight(d.x,d.z)+.10f,d.z),scale(.22f,.22f,.22f));
  glbDrawModel("apple",vp.v,world.v,viewPos,0.f,-1,true);
 }
}
static void respawnPlayerOnSimulationThread(){
 // Return to the original world entry point. Keep inventory and current survival meters.
 px=0.0f;pz=13.0f;yaw=0.0f;pitch=0.0f;
 playerHealth=100;hudHealth.store(100,std::memory_order_relaxed);
 playerDeathElapsed=-1.0f;
 jumpOffset=0.0f;jumpVelocity=0.0f;jumpRequested.store(false,std::memory_order_relaxed);
 fallbackVelocityX=0.0f;fallbackVelocityZ=0.0f;
 moving=false;lookActive=false;fireHeld=false;hudFireHeld=false;aimHeld=false;crouched=false;
 joyX=0.0f;joyY=0.0f;clearTouches();
 cooldown=0;reloadTicks=0;hudReloadTicks.store(0,std::memory_order_relaxed);
 toolSwingTicks=0;toolSwingCooldownTicks=0;weaponSwitchCooldownTicks=0;
 recoilKick=0.0f;weaponKick=0.0f;cameraFovCurrent=1.18f;cameraImpactOffset=0.0f;
 healthRegenDelay=0;healthRegenTick=0;survivalDamageTicks=0;enemyAttackCooldown=0;
 rocketProjectiles.clear();rocketExplosions.clear();
 simulationAccumulator=0.0f;lastFrameTimestamp=std::chrono::steady_clock::now();
 {std::lock_guard<std::mutex> lock(weaponTransformMutex);publishedWeaponTransform=currentWeaponTransform();}
 LOGI("player respawned at world entry point; inventory and survival meters retained");
}
static void updateGameSimulation(){
 if(playerHealth<=0){
  if(pendingRespawn.exchange(false,std::memory_order_acq_rel)){
   respawnPlayerOnSimulationThread();
  }else{
   if(playerDeathElapsed<0.0f){playerDeathElapsed=0.0f;LOGI("player death camera animation started");}
   else playerDeathElapsed=std::min(2.5f,playerDeathElapsed+1.0f/60.0f);
   moving=false;fireHeld=false;hudFireHeld=false;aimHeld=false;joyX=0.0f;joyY=0.0f;
   for(auto& touch:touches)touch=TouchState{};
   return;
  }
 }
 std::vector<InventoryCommand> moveCommands;{std::lock_guard<std::mutex> lock(inventoryCommandMutex);moveCommands.swap(inventoryMoveCommands);}
 for(const auto& command:moveCommands){
  if(command.to!=-2){moveInventorySlots(command.from,command.to,command.amount);continue;}
  if(command.from<0||command.from>=INVENTORY_SLOT_COUNT||worldProps.size()>=50000)continue;
  InventoryStack& source=inventorySlots[command.from];
  if(!isValidInventoryItem(source.item)||source.item!=command.amount||source.quantity<=0||source.quantity>inventoryStackLimit(source.item))continue;
  const float dropX=px-sinf(yaw)*1.15f,dropZ=pz-cosf(yaw)*1.15f;
  if(!std::isfinite(dropX)||!std::isfinite(dropZ)||std::fabs(dropX)>96.f||std::fabs(dropZ)>96.f)continue;
  WorldProp dropped{};dropped.id=nextWorldPropId++;if(dropped.id==0)dropped.id=nextWorldPropId++;
  dropped.modelIndex=15;dropped.x=dropX;dropped.z=dropZ;dropped.yaw=yaw;dropped.scale=.78f;
  dropped.harvestHits=source.item;dropped.harvestHitsRequired=source.quantity;
  worldProps.push_back(dropped);
  const int droppedItem=source.item,droppedAmount=source.quantity;
  source=InventoryStack{};syncInventoryCounters();
  LOGI("world inventory item drop committed: id=%u item=%d amount=%d",dropped.id,droppedItem,droppedAmount);
 }
 const int foodRequests=std::max(0,pendingFoodUses.exchange(0,std::memory_order_acq_rel));
 const int waterRequests=std::max(0,pendingWaterUses.exchange(0,std::memory_order_acq_rel));
 const int foodUsed=removeInventoryItem(ITEM_FOOD,foodRequests);
 const int waterUsed=removeInventoryItem(ITEM_WATER,waterRequests);
 int bonusHunger=0;
 for(int item=ITEM_CANNED_FOOD;item<=ITEM_APPLE;item++){
  const int requests=std::max(0,pendingConsumableUses[item].exchange(0,std::memory_order_acq_rel));
  const int used=removeInventoryItem(item,requests);
  const int nutrition=item==ITEM_CANNED_FOOD?32:(item==ITEM_BREAD?24:(item==ITEM_DRIED_MEAT?30:18));
  bonusHunger+=nutrition*used;
 }
 if(bonusHunger>0){playerHunger=std::min(100,playerHunger+bonusHunger);hudHunger.store(playerHunger);healthRegenDelay=0;}
 const int bandageRequests=std::max(0,pendingConsumableUses[ITEM_BANDAGE].exchange(0,std::memory_order_acq_rel));
 const int medkitRequests=std::max(0,pendingConsumableUses[ITEM_MEDKIT].exchange(0,std::memory_order_acq_rel));
 const int bandagesUsed=removeInventoryItem(ITEM_BANDAGE,bandageRequests);
 const int medkitsUsed=removeInventoryItem(ITEM_MEDKIT,medkitRequests);
 if(bandagesUsed>0||medkitsUsed>0){playerHealth=std::min(100,playerHealth+bandagesUsed*18+medkitsUsed*55);hudHealth.store(playerHealth);}
 const int ammoCraftRequests=std::min(4,std::max(0,pendingAmmoCrafts.exchange(0,std::memory_order_acq_rel)));
 for(int craft=0;craft<ammoCraftRequests;craft++){if(reserveAmmo>230||inventoryCount(ITEM_IRON_ORE)<2||inventoryCount(ITEM_COAL)<1)break;if(removeInventoryItem(ITEM_IRON_ORE,2)!=2)break;if(removeInventoryItem(ITEM_COAL,1)!=1){addInventoryItem(ITEM_IRON_ORE,2);break;}reserveAmmo+=10;hudReserve.store(reserveAmmo,std::memory_order_relaxed);}
 for(int recipeId=1;recipeId<=3;recipeId++){
  const int requests=std::min(4,std::max(0,pendingRecipeCrafts[recipeId].exchange(0,std::memory_order_acq_rel)));
  for(int craft=0;craft<requests;craft++)if(!craftInventoryRecipe(recipeId))break;
 }
 if(foodUsed>0){playerHunger=std::min(100,playerHunger+35*foodUsed);hudHunger.store(playerHunger);healthRegenDelay=0;}
 if(waterUsed>0){playerThirst=std::min(100,playerThirst+40*waterUsed);hudThirst.store(playerThirst);}
 float moveVX=0.0f,moveVZ=0.0f;
 if(moving&&playerHealth>0){
  const int activeCheats=cheatFlags.load(std::memory_order_relaxed);
  const float speed=(crouched?3.3f:6.3f)*((activeCheats&CHEAT_SPEED_BOOST)?2.0f:1.0f);
  // Normalize the virtual stick so diagonal movement never exceeds straight-line speed.
  const float inputLength=std::sqrt(joyX*joyX+joyY*joyY);
  const float inputScale=inputLength>1.0f?1.0f/inputLength:1.0f;
  const float inputX=joyX*inputScale,inputY=joyY*inputScale;
  const float fx=-sinf(yaw),fz=-cosf(yaw),rx=cosf(yaw),rz=-sinf(yaw);
  moveVX=(inputY*fx+inputX*rx)*speed;
  moveVZ=(inputY*fz+inputX*rz)*speed;
 }
 const bool requestJump=jumpRequested.exchange(false,std::memory_order_relaxed);
 float physicsX=px,physicsFeetY=landscapeHeight(px,pz)+jumpOffset,physicsZ=pz;bool grounded=false,cameraGrounded=false;
 if(physicsWorldMoveCharacter(moveVX,moveVZ,requestJump,1.0f/60.0f,(cheatFlags.load(std::memory_order_relaxed)&CHEAT_HIGH_JUMP)?1.8f:1.0f,&physicsX,&physicsFeetY,&physicsZ,&grounded)){
  cameraGrounded=grounded;
  px=physicsX;pz=physicsZ;jumpOffset=std::max(0.0f,physicsFeetY-landscapeHeight(px,pz));if(grounded&&jumpOffset<0.02f)jumpOffset=0.0f;jumpVelocity=0.0f;
 }else{
  const float dx=moveVX-fallbackVelocityX,dz=moveVZ-fallbackVelocityZ;
  const float difference=std::sqrt(dx*dx+dz*dz);
  const bool hasInput=moveVX*moveVX+moveVZ*moveVZ>1.0e-4f;
  const float maxChange=(hasInput?34.0f:38.0f)/60.0f;
  if(difference>maxChange&&difference>1.0e-5f){
   const float scale=maxChange/difference;
   fallbackVelocityX+=dx*scale;fallbackVelocityZ+=dz*scale;
  }else{fallbackVelocityX=moveVX;fallbackVelocityZ=moveVZ;}
  movePlayer(fallbackVelocityX/60.0f,fallbackVelocityZ/60.0f);
  if(requestJump&&jumpOffset<=0.001f)jumpVelocity=.13f*((cheatFlags.load(std::memory_order_relaxed)&CHEAT_HIGH_JUMP)?1.8f:1.0f);
  if(jumpOffset>0.0f||jumpVelocity>0.0f){jumpOffset+=jumpVelocity;jumpVelocity-=.012f;if(jumpOffset<=0.0f){jumpOffset=0.0f;jumpVelocity=0.0f;}}
  cameraGrounded=jumpOffset<=0.001f&&jumpVelocity<=0.0f;
 }
 updateCameraFeedback(cameraGrounded);
 if(cooldown>0)cooldown--;
 if(weaponSwitchCooldownTicks>0)--weaponSwitchCooldownTicks;
 if(toolSwingCooldownTicks>0)--toolSwingCooldownTicks;
 if(toolSwingTicks>0){if(toolSwingTicks==12){if(!tryHitAnimal())tryHarvestTarget();}--toolSwingTicks;}
 if(reloadTicks>0){--reloadTicks;hudReloadTicks.store(reloadTicks);if(reloadTicks==0){int n=std::min(30-ammo,reserveAmmo);ammo+=n;reserveAmmo-=n;hudAmmo.store(ammo);hudReserve.store(reserveAmmo);}}if(enemyAttackCooldown>0)enemyAttackCooldown--;if(healthRegenDelay>0)healthRegenDelay--;
 if((cheatFlags.load(std::memory_order_relaxed)&CHEAT_FREEZE_SURVIVAL)==0){if(++hungerDrainTicks>=18000){hungerDrainTicks=0;playerHunger=std::max(0,playerHunger-1);hudHunger.store(playerHunger);}if(++thirstDrainTicks>=10800){thirstDrainTicks=0;playerThirst=std::max(0,playerThirst-1);hudThirst.store(playerThirst);}}
 if(playerHealth>0){if((cheatFlags.load(std::memory_order_relaxed)&CHEAT_GOD_MODE)!=0){playerHealth=100;hudHealth.store(100);playerDeathElapsed=-1.0f;}else if((cheatFlags.load(std::memory_order_relaxed)&CHEAT_FREEZE_SURVIVAL)==0&&(playerHunger==0||playerThirst==0)){if(++survivalDamageTicks>=1800){playerHealth=std::max(0,playerHealth-1);hudHealth.store(playerHealth);healthRegenDelay=1800;survivalDamageTicks=0;}}else if(playerHealth<100&&playerHunger>=60&&playerThirst>=60&&healthRegenDelay==0&&++healthRegenTick>=30){playerHealth++;hudHealth.store(playerHealth);healthRegenTick=0;}}
 updateAnimals();updateCheatDrops();updateRocketProjectiles();
 if(fireHeld&&firearmSelected&&cooldown==0&&reloadTicks==0)shoot();
 animClock+=1.0f/60.0f;
 // Smooth, frame-rate-independent recovery of camera and weapon recoil.
 weaponKick*=expf(-11.0f/60.0f);
 recoilKick*=expf(-7.5f/60.0f);
 {std::lock_guard<std::mutex> lock(weaponTransformMutex);publishedWeaponTransform=currentWeaponTransform();}
}

static M4 currentWeaponTransform(){
 float walkBob=moving?sinf(animClock*12.f)*.025f:sinf(animClock*1.8f)*.006f;
 float sway=moving?sinf(animClock*6.f)*.014f:sinf(animClock*1.4f)*.003f;
 float reloadPhase=reloadTicks>0?1.f-(float)reloadTicks/72.f:0.f;
 // Static AK GLB fallback: staged whole-weapon handling; no separate magazine/bolt nodes exist.
 float reloadDip=0.f,reloadRoll=0.f,reloadPull=0.f;
 if(reloadTicks>0){
  if(reloadPhase<.24f){float t=reloadPhase/.24f;reloadDip=t;reloadRoll=t*.22f;}
  else if(reloadPhase<.70f){reloadDip=1.f;reloadRoll=.22f;}
  else if(reloadPhase<.86f){float t=(reloadPhase-.70f)/.16f;reloadDip=1.f;reloadRoll=.22f*(1.f-t);reloadPull=sinf(t*3.1415926f);}
  else{float t=(reloadPhase-.86f)/.14f;reloadDip=1.f-t;}
 }
 const float gs=.62f;
 // Camera-space AK-47 pose: long axis aligned down the view, with full-weapon
 // recoil and a restrained movement sway. The authored GLB remains unmodified.
 M4 weaponPose=mul(rotZ(sway*1.8f+weaponKick*.10f+reloadRoll),rotX(-weaponKick*1.8f+reloadDip*.42f));
 M4 rifleBasis=ident();rifleBasis.v[0]=0.f;rifleBasis.v[1]=0.f;rifleBasis.v[2]=-gs;rifleBasis.v[4]=0.f;rifleBasis.v[5]=gs;rifleBasis.v[6]=0.f;rifleBasis.v[8]=gs;rifleBasis.v[9]=0.f;rifleBasis.v[10]=0.f;
 return mul(trans(.26f+sway,-.20f-walkBob-.085f*reloadDip+weaponKick*.055f,-.52f-weaponKick*.16f+.055f*reloadPull),mul(rifleBasis,weaponPose));
}
static void renderLegacyGameFrame(){M4 proj=perspective(cameraFovCurrent,aspect,.08f,700);V3 playerEye{px,landscapeHeight(px,pz)+(crouched?1.12f:1.65f),pz};playerEye.y+=jumpOffset;float renderPitch=std::min(kCameraPitchLimit,std::max(-kCameraPitchLimit,pitch+recoilKick));V3 dir{-sinf(yaw)*cosf(renderPitch),sinf(renderPitch),-cosf(yaw)*cosf(renderPitch)};V3 eye=playerEye;V3 cameraTarget{playerEye.x+dir.x,playerEye.y+dir.y,playerEye.z+dir.z};if(thirdPersonView){eye={playerEye.x-dir.x*3.6f,playerEye.y+1.05f,playerEye.z-dir.z*3.6f};cameraTarget={playerEye.x+dir.x*2.2f,playerEye.y+dir.y*1.45f,playerEye.z+dir.z*2.2f};}V3 legacyViewDir=norm(sub(cameraTarget,eye));V3 legacyRight{cosf(yaw),0.0f,-sinf(yaw)};V3 legacyUp=norm(cross(legacyRight,legacyViewDir));M4 vp=mul(proj,look(eye,cameraTarget,legacyUp));landscapeDraw(vp.v);drawWorldProps(vp,eye);drawAnimals(vp,eye);float viewPos[3]={eye.x,eye.y,eye.z};
M4 ak47Gun=currentWeaponTransform();if(!thirdPersonView){glClear(GL_DEPTH_BUFFER_BIT);const float cameraOrigin[3]={0.f,0.f,0.f};glbDrawModel("ak47",proj.v,ak47Gun.v,cameraOrigin,0.f,-1,true);}
}

static void advanceSimulation(float deltaSeconds){
 if(!std::isfinite(deltaSeconds))return;
 simulationAccumulator+=std::max(0.0f,std::min(deltaSeconds,0.10f));
 constexpr float fixedStep=1.0f/60.0f;
 int steps=0;
 // deltaSeconds is clamped to 100 ms above, so six fixed ticks are sufficient
 // to consume the entire accepted frame interval without silently slowing gameplay.
 constexpr int maxCatchUpSteps=6;
 while(simulationAccumulator>=fixedStep&&steps<maxCatchUpSteps){updateGameSimulation();simulationAccumulator-=fixedStep;++steps;}
 // Bound catch-up work after stalls longer than the accepted 100 ms frame interval.
 if(simulationAccumulator>=fixedStep)simulationAccumulator=0.0f;
}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetPhysicsTimingInto(JNIEnv* env,jclass,jlongArray out){
 if(!out||env->GetArrayLength(out)<5)return;uint64_t values[5]{};physicsWorldConsumeTimingStats(&values[0],&values[1],&values[2],&values[3],&values[4]);jlong result[5]={static_cast<jlong>(values[0]),static_cast<jlong>(values[1]),static_cast<jlong>(values[2]),static_cast<jlong>(values[3]),static_cast<jlong>(values[4])};env->SetLongArrayRegion(out,0,5,result);
}
extern "C" JNIEXPORT jlong JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeSimulationTick(JNIEnv*,jclass,jfloat deltaSeconds){
 advanceSimulation(deltaSeconds);
 const uint64_t shots=static_cast<uint32_t>(shotEvents.load(std::memory_order_relaxed));
 const uint64_t reloads=static_cast<uint32_t>(reloadEvents.load(std::memory_order_relaxed));
 return static_cast<jlong>((reloads<<32)|shots);
}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeFrame(JNIEnv*,jclass){
 const auto now=std::chrono::steady_clock::now();
 if(lastFrameTimestamp.time_since_epoch().count()==0)lastFrameTimestamp=now;
 const float deltaSeconds=std::chrono::duration<float>(now-lastFrameTimestamp).count();
 lastFrameTimestamp=now;
 advanceSimulation(deltaSeconds);
 glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);drawSkybox();renderLegacyGameFrame();
}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeTouch(JNIEnv*,jclass,jint id,jint action,jfloat x,jfloat y,jint w,jint h){if(playerHealth<=0)return;updateTouch(id,action,x,y,w,h);}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeReleaseTouches(JNIEnv*,jclass){clearTouches();}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeControl(JNIEnv*,jclass,jint control,jboolean down){if(playerHealth<=0)return;hudControl(control,down==JNI_TRUE);}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeRespawn(JNIEnv*,jclass){
 if(hudHealth.load(std::memory_order_acquire)>0)return JNI_FALSE;
 pendingRespawn.store(true,std::memory_order_release);
 return JNI_TRUE;
}

extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeAddBuildingCollider(
    JNIEnv*, jclass, jfloat x, jfloat y, jfloat z, jfloat halfX, jfloat halfY,
    jfloat halfZ, jfloat yawRadians) {
    std::uint32_t handle = 0;
    if (!physicsWorldAddBuildingBox(x, y, z, halfX, halfY, halfZ,
                                    yawRadians, 0.92f, &handle)) return 0;
    return static_cast<jint>(handle);
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeRemoveBuildingCollider(
    JNIEnv*, jclass, jint handle) {
    return handle > 0 && physicsWorldRemoveBuilding(static_cast<std::uint32_t>(handle))
        ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeSetCheatFlags(JNIEnv*,jclass,jint flags){cheatFlags.store(flags&2047,std::memory_order_relaxed);}
extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetCheatFlags(JNIEnv*,jclass){return cheatFlags.load(std::memory_order_relaxed);}
static std::vector<float> rocketScreenVisuals(int width,int height){std::vector<float> out;if(width<=0||height<=0)return out;V3 playerEye{px,landscapeHeight(px,pz)+(crouched?1.12f:1.65f)+jumpOffset,pz};const float rp=std::min(kCameraPitchLimit,std::max(-kCameraPitchLimit,pitch+recoilKick));V3 dir{-sinf(yaw)*cosf(rp),sinf(rp),-cosf(yaw)*cosf(rp)};V3 eye=playerEye,target{playerEye.x+dir.x,playerEye.y+dir.y,playerEye.z+dir.z};if(thirdPersonView){eye={playerEye.x-dir.x*3.6f,playerEye.y+1.05f,playerEye.z-dir.z*3.6f};target={playerEye.x+dir.x*2.2f,playerEye.y+dir.y*1.45f,playerEye.z+dir.z*2.2f};}const V3 forward=norm(sub(target,eye)),right=norm(cross(forward,{0.f,1.f,0.f})),up=norm(cross(right,forward));const float tanHalf=std::max(.05f,tanf(cameraFovCurrent*.5f)),screenAspect=(float)width/(float)height;auto project=[&](V3 p,float size,float alpha,float kind){V3 rel=sub(p,eye);const float depth=rel.x*forward.x+rel.y*forward.y+rel.z*forward.z;if(depth<=.15f)return;const float nx=(rel.x*right.x+rel.y*right.y+rel.z*right.z)/(depth*tanHalf*screenAspect),ny=(rel.x*up.x+rel.y*up.y+rel.z*up.z)/(depth*tanHalf);if(fabsf(nx)>1.2f||fabsf(ny)>1.2f)return;out.push_back((nx*.5f+.5f)*width);out.push_back((.5f-ny*.5f)*height);out.push_back(size>0.f?size:std::max(4.f,std::min(16.f,36.f/depth)));out.push_back(alpha);out.push_back(kind);};for(const auto& r:rocketProjectiles)project(r.position,0.f,1.f,0.f);for(const auto& e:rocketExplosions)project(e.position,std::max(8.f,std::min(90.f,18.f+e.age*145.f)),std::max(0.f,1.f-e.age/.55f),1.f);return out;}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeDrawCheatConsole(JNIEnv*,jclass,jint width,jint height,jboolean open,jboolean spawnPage){const auto visuals=rocketScreenVisuals(width,height);cheatConsoleDraw(width,height,open==JNI_TRUE,cheatFlags.load(std::memory_order_relaxed),spawnPage==JNI_TRUE,visuals.data(),static_cast<int>(visuals.size()/5));}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeDrawCheatConsoleOverlay(JNIEnv*,jclass,jint width,jint height,jboolean open,jboolean spawnPage){cheatConsoleDraw(width,height,open==JNI_TRUE,cheatFlags.load(std::memory_order_relaxed),spawnPage==JNI_TRUE,nullptr,0);}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeSetCheatConsoleFontAtlas(JNIEnv* env,jclass,jobject bitmap){return cheatConsoleSetFontAtlas(env,bitmap)?JNI_TRUE:JNI_FALSE;}
extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeHitCheatConsole(JNIEnv*,jclass,jfloat x,jfloat y,jint width,jint height,jboolean spawnPage){return cheatConsoleHit(x,y,width,height,spawnPage==JNI_TRUE);}
extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeSpawnCheatItem(JNIEnv*,jclass,jint model){if(model<0||model>=CHEAT_DROP_MODEL_COUNT||hudHealth.load(std::memory_order_relaxed)<=0)return 0;std::lock_guard<std::mutex> lock(cheatDropsMutex);if(cheatDrops.size()+pendingCheatSpawns.size()>=32)return 0;int modelCount=0;for(const auto& d:cheatDrops)if(d.model==model)++modelCount;for(const auto& d:pendingCheatSpawns)if(d.model==model)++modelCount;if(modelCount>=4)return 0;const uint32_t id=nextCheatDropId++;pendingCheatSpawns.push_back({id,model});LOGI("cheat model spawn queued model=%d id=%u",model,id);return static_cast<jint>(id);}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeRotateBuilding(JNIEnv*,jclass){
 std::lock_guard<std::mutex> lock(buildingMutex);
 buildingYawOffset=std::remainder(buildingYawOffset+1.57079632679f,6.28318530718f);
}
extern "C" JNIEXPORT jintArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetBuildingPreview(JNIEnv* env,jclass,jint type){
 if(type<0||type>1)return nullptr;
 std::lock_guard<std::mutex> lock(buildingMutex);
 if(buildingPreviewType!=type){
  buildingPreviewType=type;
  buildingPreviewBaseYaw=yaw;
  buildingYawOffset=0.0f;
 }
 const BuildingPlacementCandidate c=calculateBuildingPlacement(type);
 const jint values[]={0x52425031,c.valid?1:0,type,c.reason,
  persistentFloatBits(c.transform.x),persistentFloatBits(c.transform.z),
  persistentFloatBits(c.transform.yawRadians),persistentFloatBits(c.baseY),
  static_cast<jint>(c.supportId)};
 jintArray out=env->NewIntArray(9);
 if(out)env->SetIntArrayRegion(out,0,9,values);
 return out;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativePlaceBuilding(JNIEnv*,jclass,jint type){
 using PlacementClock=std::chrono::steady_clock;
 const auto requestStart=PlacementClock::now();
 auto elapsedMs=[](PlacementClock::time_point start)->double{
  return std::chrono::duration<double,std::milli>(PlacementClock::now()-start).count();
 };
 if(type<0||type>1)return JNI_FALSE;
 std::lock_guard<std::mutex> lock(buildingMutex);
 const auto candidateStart=PlacementClock::now();
 const BuildingPlacementCandidate candidate=calculateBuildingPlacement(type);
 const double candidateMs=elapsedMs(candidateStart);
 if(!candidate.valid){
  LOGI("Building placement rejected type=%d reason=%d candidate_ms=%.3f total_ms=%.3f",
       type,candidate.reason,candidateMs,elapsedMs(requestStart));
  return JNI_FALSE;
 }
 const float halfY=type==0?0.25f:1.5f,halfZ=type==0?1.5f:0.15f;
 std::uint32_t collider=0;
 const auto colliderStart=PlacementClock::now();
 if(!physicsWorldAddBuildingBox(candidate.transform.x,candidate.baseY+halfY,
     candidate.transform.z,1.5f,halfY,halfZ,candidate.transform.yawRadians,0.92f,&collider)){
  LOGI("Building placement collider creation failed type=%d candidate_ms=%.3f collider_ms=%.3f",
       type,candidateMs,elapsedMs(colliderStart));
  return JNI_FALSE;
 }
 const double colliderMs=elapsedMs(colliderStart);
 const auto stateStart=PlacementClock::now();
 BuiltPiece piece{};piece.id=nextBuiltPieceId++;if(piece.id==0)piece.id=nextBuiltPieceId++;
 piece.type=type;piece.materialTier=2;piece.maxHealth=kBuildingMaterialProfiles[piece.materialTier].maxHealth;piece.health=piece.maxHealth;piece.x=candidate.transform.x;piece.z=candidate.transform.z;
 piece.yaw=candidate.transform.yawRadians;piece.baseY=candidate.baseY;piece.collider=collider;
 builtPieces.push_back(piece);
 if(!rebuildLiveBuildingSocketOccupancy()){
  builtPieces.pop_back();physicsWorldRemoveBuilding(collider);invalidateBuildingSpatialIndex();
  LOGI("Building placement rejected: foundation socket already occupied");
  return JNI_FALSE;
 }
 invalidateBuildingSpatialIndex();
 const double stateMs=elapsedMs(stateStart);
 const auto networkStart=PlacementClock::now();
 rebuildBuildingNetworkIds();
 const double networkMs=elapsedMs(networkStart);
 LOGI("Building placement timing id=%u type=%d pieces=%zu candidate_ms=%.3f collider_ms=%.3f state_ms=%.3f network_ms=%.3f total_ms=%.3f",
      piece.id,piece.type,builtPieces.size(),candidateMs,colliderMs,stateMs,networkMs,elapsedMs(requestStart));
 LOGI("Building placement confirmed id=%u type=%d support=%u x=%.2f y=%.2f z=%.2f yaw=%.3f",
      piece.id,piece.type,candidate.supportId,piece.x,piece.baseY,piece.z,piece.yaw);
 return JNI_TRUE;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeCommitBuildingPlacement(JNIEnv*,jclass,jint type,jfloat x,jfloat z,jfloat yawRadians,jfloat baseY,jint supportId){
 if(type<0||type>1||!std::isfinite(x)||!std::isfinite(z)||!std::isfinite(yawRadians)||!std::isfinite(baseY)||!physicsWorldReady())return JNI_FALSE;
 // The placement transform is captured on the render thread from the visible preview.
 // Create the Jolt body before taking buildingMutex so frame-state polling never waits
 // behind physics broad-phase work.
 const float halfY=type==0?0.25f:1.5f,halfZ=type==0?1.5f:0.15f;
 std::uint32_t collider=0;
 if(!physicsWorldAddBuildingBox(x,baseY+halfY,z,1.5f,halfY,halfZ,yawRadians,0.92f,&collider))return JNI_FALSE;
 std::lock_guard<std::mutex> lock(buildingMutex);
 // Revalidate the submitted preview against the authoritative native placement
 // calculation. A stale or forged UI transform must never bypass terrain,
 // support, socket occupancy, protected-zone, or 3D overlap checks.
 const BuildingPlacementCandidate candidate=calculateBuildingPlacement(type);
 const float yawDelta=std::remainder(yawRadians-candidate.transform.yawRadians,6.28318530718f);
 const bool matchesPreview=candidate.valid
     &&candidate.supportId==static_cast<std::uint32_t>(std::max(0,supportId))
     &&std::fabs(candidate.transform.x-x)<=0.025f
     &&std::fabs(candidate.transform.z-z)<=0.025f
     &&std::fabs(candidate.baseY-baseY)<=0.035f
     &&std::fabs(yawDelta)<=0.015f;
 if(!matchesPreview){
  physicsWorldRemoveBuilding(collider);
  LOGI("Building placement commit rejected: preview became invalid or stale type=%d reason=%d support=%u",
       type,candidate.reason,candidate.supportId);
  return JNI_FALSE;
 }
 x=candidate.transform.x;z=candidate.transform.z;
 yawRadians=candidate.transform.yawRadians;baseY=candidate.baseY;
 if(supportId!=0){
  const auto support=std::find_if(builtPieces.begin(),builtPieces.end(),[&](const BuiltPiece& p){return p.id==static_cast<std::uint32_t>(supportId);});
  if(support==builtPieces.end()){
   physicsWorldRemoveBuilding(collider);
   return JNI_FALSE;
  }
 }
 BuiltPiece piece{};piece.id=nextBuiltPieceId++;if(piece.id==0)piece.id=nextBuiltPieceId++;
 piece.type=type;piece.materialTier=2;piece.maxHealth=kBuildingMaterialProfiles[piece.materialTier].maxHealth;piece.health=piece.maxHealth;
 piece.x=x;piece.z=z;piece.yaw=yawRadians;piece.baseY=baseY;piece.collider=collider;
 builtPieces.push_back(piece);
 if(!rebuildLiveBuildingSocketOccupancy()){
  builtPieces.pop_back();physicsWorldRemoveBuilding(collider);invalidateBuildingSpatialIndex();
  LOGI("Building placement commit rejected: occupied foundation socket");
  return JNI_FALSE;
 }
 invalidateBuildingSpatialIndex();
 rebuildBuildingNetworkIds();
 LOGI("Building placement committed asynchronously id=%u type=%d support=%d pieces=%zu",
      piece.id,piece.type,supportId,builtPieces.size());
 return JNI_TRUE;
}
extern "C" JNIEXPORT jintArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetBuildingState(JNIEnv* env,jclass){
 if(!nativeWorldInitialized)return nullptr;
 std::lock_guard<std::mutex> lock(buildingMutex);
 constexpr jint MAGIC=0x52425531;constexpr jint FIELDS=13;
 std::vector<jint> state;state.reserve(3+builtPieces.size()*FIELDS);state.push_back(MAGIC);state.push_back(4);state.push_back(static_cast<jint>(builtPieces.size()));
 for(const auto& p:builtPieces){
  state.push_back(static_cast<jint>(p.id));state.push_back(p.type);
  state.push_back(persistentFloatBits(p.x));state.push_back(persistentFloatBits(p.z));
  state.push_back(persistentFloatBits(p.yaw));state.push_back(persistentFloatBits(p.baseY));
  state.push_back(persistentFloatBits(p.health));state.push_back(persistentFloatBits(p.maxHealth));
  state.push_back(p.materialTier);
  for(int edge=0;edge<4;++edge)state.push_back(static_cast<jint>(p.socketOccupants[edge]));
 }
 jintArray out=env->NewIntArray(static_cast<jsize>(state.size()));if(out)env->SetIntArrayRegion(out,0,static_cast<jsize>(state.size()),state.data());return out;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeRestoreBuildingState(JNIEnv* env,jclass,jintArray input){
 if(!input||!physicsWorldReady())return JNI_FALSE;std::lock_guard<std::mutex> lock(buildingMutex);jsize n=env->GetArrayLength(input);if(n<3)return JNI_FALSE;
 std::vector<jint> state(static_cast<size_t>(n));env->GetIntArrayRegion(input,0,n,state.data());const jint version=state.size()>1?state[1]:0,fields=version==1?6:(version==2?8:(version==3?9:(version==4?13:0)));
 if(env->ExceptionCheck()||state[0]!=0x52425531||fields==0||state[2]<0||state[2]>10000||n!=3+state[2]*fields)return JNI_FALSE;
 std::vector<BuiltPiece> restored;restored.reserve(state[2]);std::unordered_set<uint32_t> seenBuildingIds;seenBuildingIds.reserve(static_cast<size_t>(state[2]));uint32_t maxId=0;size_t at=3;
  // Query only nearby 3 m spatial cells. Foundation/wall contacts and
  // footprint intersections are local, so restore validation must not compare
  // every piece with every previously restored piece.
  constexpr int kRestoreGridSide=128,kRestoreGridOffset=64,kRestoreNeighborRadius=3;
  static_assert(kRestoreGridSide>0,"valid restore grid");
  auto restoreCell=[](float x,float z)->int{
   const int cx=static_cast<int>(std::floor(x/3.0f))+kRestoreGridOffset;
   const int cz=static_cast<int>(std::floor(z/3.0f))+kRestoreGridOffset;
   if(cx<0||cz<0||cx>=kRestoreGridSide||cz>=kRestoreGridSide)return -1;
   return cx*kRestoreGridSide+cz;
  };
  std::vector<std::vector<std::size_t>> restoreCells(static_cast<std::size_t>(kRestoreGridSide*kRestoreGridSide));
 for(int i=0;i<state[2];++i){BuiltPiece p{};p.id=static_cast<uint32_t>(state[at++]);p.type=state[at++];p.x=persistentBitsFloat(state[at++]);p.z=persistentBitsFloat(state[at++]);p.yaw=persistentBitsFloat(state[at++]);p.baseY=persistentBitsFloat(state[at++]);if(version>=2){p.health=persistentBitsFloat(state[at++]);p.maxHealth=persistentBitsFloat(state[at++]);}else{p.health=p.maxHealth=500.f;}if(version>=3)p.materialTier=state[at++];else p.materialTier=2;
  if(version>=4)for(int edge=0;edge<4;++edge)p.socketOccupants[edge]=static_cast<uint32_t>(state[at++]);
  if(!p.id||!seenBuildingIds.insert(p.id).second||p.type<0||p.type>1||!std::isfinite(p.x)||!std::isfinite(p.z)||!std::isfinite(p.yaw)||!std::isfinite(p.baseY)||!std::isfinite(p.health)||!std::isfinite(p.maxHealth)||p.maxHealth<=0||p.health<0||p.health>p.maxHealth||p.materialTier<0||p.materialTier>=static_cast<int>(sizeof(kBuildingMaterialProfiles)/sizeof(kBuildingMaterialProfiles[0]))||fabsf(p.x)>98||fabsf(p.z)>98||fabsf(p.baseY)>100)return JNI_FALSE;
  std::vector<std::size_t> nearby;
  const int centerCell=restoreCell(p.x,p.z);
  if(centerCell>=0){
   const int cx=centerCell/kRestoreGridSide,cz=centerCell%kRestoreGridSide;
   for(int dz=-kRestoreNeighborRadius;dz<=kRestoreNeighborRadius;++dz)
    for(int dx=-kRestoreNeighborRadius;dx<=kRestoreNeighborRadius;++dx){
     const int nx=cx+dx,nz=cz+dz;
     if(nx<0||nz<0||nx>=kRestoreGridSide||nz>=kRestoreGridSide)continue;
     const auto& bucket=restoreCells[static_cast<std::size_t>(nx*kRestoreGridSide+nz)];
     nearby.insert(nearby.end(),bucket.begin(),bucket.end());
    }
  }
  for(const std::size_t oldIndex:nearby){
   const BuiltPiece& old=restored[oldIndex];
   using namespace reactor::building;
   bool validSupport=(p.type==1&&wallSupportedByFoundation(p,old))
       ||(old.type==1&&wallSupportedByFoundation(old,p))
       ||(p.type==1&&old.type==1&&wallSupportedByWall({p.x,p.z,p.yaw},p.baseY,{old.x,old.z,old.yaw},old.baseY))
       ||(p.type==1&&old.type==1&&wallSegmentsConnectedAtSameLevel({p.x,p.z,p.yaw},p.baseY,{old.x,old.z,old.yaw},old.baseY))
       ||(p.type==0&&old.type==0&&foundationsConnected({p.x,p.z,p.yaw},p.baseY,{old.x,old.z,old.yaw},old.baseY));
   if(!validSupport&&p.type==1&&old.type==0){
    for(const std::size_t supportIndex:nearby){
     const BuiltPiece& support=restored[supportIndex];
     if(support.type==0&&wallSupportedByFoundation(p,support)
        &&foundationsConnected({support.x,support.z,support.yaw},support.baseY,
                               {old.x,old.z,old.yaw},old.baseY)
        &&wallMeetsFoundationCorner(p,old)){validSupport=true;break;}
    }
   }
   if(!validSupport&&p.type==1&&old.type==1){
    for(const std::size_t pSupportIndex:nearby){
     const BuiltPiece& pSupport=restored[pSupportIndex];
     if(pSupport.type!=0||!wallSupportedByFoundation(p,pSupport))continue;
     for(const std::size_t oldSupportIndex:nearby){
      const BuiltPiece& oldSupport=restored[oldSupportIndex];
      if(oldSupport.type==0&&wallSupportedByFoundation(old,oldSupport)
         &&foundationsConnected({pSupport.x,pSupport.z,pSupport.yaw},pSupport.baseY,
                                {oldSupport.x,oldSupport.z,oldSupport.yaw},oldSupport.baseY)
         &&wallSegmentsShareEndpoint({p.x,p.z,p.yaw},{old.x,old.z,old.yaw})){
       validSupport=true;break;
      }
     }
     if(validSupport)break;
    }
   }
   if(validSupport)continue;
   if(piecesOverlap3D(p.type==0?PieceType::Foundation:PieceType::Wall,{p.x,p.z,p.yaw},p.baseY,
                       old.type==0?PieceType::Foundation:PieceType::Wall,{old.x,old.z,old.yaw},old.baseY,0.015f))return JNI_FALSE;
  }
  restored.push_back(p);
  const int insertedCell=restoreCell(p.x,p.z);
  if(insertedCell>=0)restoreCells[static_cast<std::size_t>(insertedCell)].push_back(restored.size()-1);
  maxId=std::max(maxId,p.id);
 }
 // A saved wall must have a real foundation edge or a lower wall tier.
 // Reuse the restore grid so validation remains local even for large bases.
 std::vector<std::size_t> supportCandidates;supportCandidates.reserve(64);
 for(const auto& wall:restored){
  if(wall.type!=1)continue;
  supportCandidates.clear();
  const int cell=restoreCell(wall.x,wall.z);
  if(cell>=0){
   const int cx=cell/kRestoreGridSide,cz=cell%kRestoreGridSide;
   for(int dz=-kRestoreNeighborRadius;dz<=kRestoreNeighborRadius;++dz)
    for(int dx=-kRestoreNeighborRadius;dx<=kRestoreNeighborRadius;++dx){
     const int nx=cx+dx,nz=cz+dz;
     if(nx<0||nz<0||nx>=kRestoreGridSide||nz>=kRestoreGridSide)continue;
     const auto& bucket=restoreCells[static_cast<std::size_t>(nx*kRestoreGridSide+nz)];
     supportCandidates.insert(supportCandidates.end(),bucket.begin(),bucket.end());
    }
  }
  bool supported=false;
  for(const std::size_t index:supportCandidates){
   const auto& support=restored[index];if(support.id==wall.id)continue;
   if((support.type==0&&wallSupportedByFoundation(wall,support))
      ||(support.type==1&&reactor::building::wallSupportedByWall({wall.x,wall.z,wall.yaw},wall.baseY,
          {support.x,support.z,support.yaw},support.baseY))){supported=true;break;}
  }
  if(!supported)return JNI_FALSE;
 }
 if(maxId>=UINT32_MAX-1u)return JNI_FALSE;
 // Rebuild the deterministic socket graph before collider replacement.
 // Version 4 saves occupant IDs explicitly; reject stale or conflicting records.
 const std::vector<BuiltPiece> savedSocketState=restored;
 if(!rebuildBuildingSocketOccupancy(restored))return JNI_FALSE;
 if(version>=4){
  for(std::size_t i=0;i<restored.size();++i)
   for(int edge=0;edge<4;++edge)
    if(savedSocketState[i].socketOccupants[edge]!=restored[i].socketOccupants[edge])return JNI_FALSE;
 }
 // Stage replacement colliders before touching the live building set. If
 // any allocation fails, discard only staged colliders and keep the current
 // world intact.
 std::vector<BuiltPiece> replacement;replacement.reserve(restored.size());
 for(auto& p:restored){
  const float hy=p.type==0?.25f:1.5f,hz=p.type==0?1.5f:.15f;uint32_t handle=0;
  if(!physicsWorldAddBuildingBox(p.x,p.baseY+hy,p.z,1.5f,hy,hz,p.yaw,.92f,&handle)){
   for(auto& made:replacement)if(made.collider)physicsWorldRemoveBuilding(made.collider);
   return JNI_FALSE;
  }
  p.collider=handle;replacement.push_back(p);
 }
 for(auto& old:builtPieces)if(old.collider)physicsWorldRemoveBuilding(old.collider);
 builtPieces.swap(replacement);
 invalidateBuildingSpatialIndex();
 nextBuiltPieceId=maxId+1u;rebuildBuildingNetworkIds();return JNI_TRUE;
}

extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetShotEventCount(JNIEnv*,jclass){return shotEvents.load();}
extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetReloadEventCount(JNIEnv*,jclass){return reloadEvents.load();}



extern "C" JNIEXPORT jfloatArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetWeaponTransform(JNIEnv* env,jclass){M4 m;{std::lock_guard<std::mutex> lock(weaponTransformMutex);m=publishedWeaponTransform;}jfloatArray out=env->NewFloatArray(16);if(out)env->SetFloatArrayRegion(out,0,16,m.v);return out;}

extern "C" JNIEXPORT jfloatArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetCameraState(JNIEnv* env,jclass){
 float deathT=playerDeathElapsed<0.0f?0.0f:std::min(1.0f,playerDeathElapsed/1.35f);float fall=deathT*deathT*(3.0f-2.0f*deathT);
 float renderPitch=playerDeathElapsed>=0.0f?pitch+(1.42f-pitch)*fall:std::min(kCameraPitchLimit,std::max(-kCameraPitchLimit,pitch+recoilKick));
 V3 playerEye{px,landscapeHeight(px,pz)+(crouched?1.12f:1.65f)+jumpOffset,pz};if(playerDeathElapsed>=0.0f)playerEye.y-=1.18f*fall;
 V3 dir{-sinf(yaw)*cosf(renderPitch),sinf(renderPitch),-cosf(yaw)*cosf(renderPitch)};V3 eye=playerEye;V3 target{playerEye.x+dir.x,playerEye.y+dir.y,playerEye.z+dir.z};
 if(thirdPersonView){eye={playerEye.x-dir.x*3.6f,playerEye.y+1.05f,playerEye.z-dir.z*3.6f};target={playerEye.x+dir.x*2.2f,playerEye.y+dir.y*1.45f,playerEye.z+dir.z*2.2f};}
 float cameraOffset=playerDeathElapsed>=0.0f?0.0f:cameraVerticalFeedback();eye.y+=cameraOffset;target.y+=cameraOffset;
 float roll=playerDeathElapsed>=0.0f?0.16f*fall:0.0f;V3 viewDir=norm(sub(target,eye));V3 right{cosf(yaw),0.0f,-sinf(yaw)};V3 baseUp=norm(cross(right,viewDir));V3 up{baseUp.x*cosf(roll)+right.x*sinf(roll),baseUp.y*cosf(roll)+right.y*sinf(roll),baseUp.z*cosf(roll)+right.z*sinf(roll)};
 const jfloat values[11]={eye.x,eye.y,eye.z,target.x,target.y,target.z,cameraFovCurrent,thirdPersonView?1.f:0.f,up.x,up.y,up.z};
 jfloatArray out=env->NewFloatArray(11);if(out)env->SetFloatArrayRegion(out,0,11,values);return out;
}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetWeaponTransformInto(JNIEnv* env,jclass,jfloatArray out){if(!out||env->GetArrayLength(out)<16)return;M4 m;{std::lock_guard<std::mutex> lock(weaponTransformMutex);m=publishedWeaponTransform;}env->SetFloatArrayRegion(out,0,16,m.v);}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetCameraStateInto(JNIEnv* env,jclass,jfloatArray out){
 if(!out||env->GetArrayLength(out)<11)return;
 float deathT=playerDeathElapsed<0.0f?0.0f:std::min(1.0f,playerDeathElapsed/1.35f);float fall=deathT*deathT*(3.0f-2.0f*deathT);
 float renderPitch=playerDeathElapsed>=0.0f?pitch+(1.42f-pitch)*fall:std::min(kCameraPitchLimit,std::max(-kCameraPitchLimit,pitch+recoilKick));
 V3 playerEye{px,landscapeHeight(px,pz)+(crouched?1.12f:1.65f)+jumpOffset,pz};if(playerDeathElapsed>=0.0f)playerEye.y-=1.18f*fall;
 V3 dir{-sinf(yaw)*cosf(renderPitch),sinf(renderPitch),-cosf(yaw)*cosf(renderPitch)};V3 eye=playerEye;V3 target{playerEye.x+dir.x,playerEye.y+dir.y,playerEye.z+dir.z};
 if(thirdPersonView){eye={playerEye.x-dir.x*3.6f,playerEye.y+1.05f,playerEye.z-dir.z*3.6f};target={playerEye.x+dir.x*2.2f,playerEye.y+dir.y*1.45f,playerEye.z+dir.z*2.2f};}
 float cameraOffset=playerDeathElapsed>=0.0f?0.0f:cameraVerticalFeedback();eye.y+=cameraOffset;target.y+=cameraOffset;
 float roll=playerDeathElapsed>=0.0f?0.16f*fall:0.0f;V3 viewDir=norm(sub(target,eye));V3 right{cosf(yaw),0.0f,-sinf(yaw)};V3 baseUp=norm(cross(right,viewDir));V3 up{baseUp.x*cosf(roll)+right.x*sinf(roll),baseUp.y*cosf(roll)+right.y*sinf(roll),baseUp.z*cosf(roll)+right.z*sinf(roll)};
 const jfloat values[11]={eye.x,eye.y,eye.z,target.x,target.y,target.z,cameraFovCurrent,thirdPersonView?1.f:0.f,up.x,up.y,up.z};env->SetFloatArrayRegion(out,0,11,values);
}
extern "C" JNIEXPORT jlong JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetAudioEventState(JNIEnv*,jclass){
 const uint64_t shots=static_cast<uint32_t>(shotEvents.load(std::memory_order_relaxed));
 const uint64_t reloads=static_cast<uint32_t>(reloadEvents.load(std::memory_order_relaxed));
 return static_cast<jlong>((reloads<<32)|shots);
}
extern "C" JNIEXPORT jlong JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetImpactAudioState(JNIEnv*,jclass){
 const uint64_t stone=static_cast<uint32_t>(stoneImpactEvents.load(std::memory_order_relaxed))&0xffffu;
 const uint64_t wood=static_cast<uint32_t>(woodImpactEvents.load(std::memory_order_relaxed))&0xffffu;
 const uint64_t building=static_cast<uint32_t>(buildingImpactEvents.load(std::memory_order_relaxed))&0xffffu;
 const uint64_t tier=static_cast<uint32_t>(lastBuildingImpactTier.load(std::memory_order_relaxed))&0xffu;
 return static_cast<jlong>(stone|(wood<<16)|(building<<32)|(tier<<48));
}
extern "C" JNIEXPORT jfloatArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetCheatDropStates(JNIEnv* env,jclass){std::lock_guard<std::mutex> lock(cheatDropsMutex);const jsize count=static_cast<jsize>(cheatDrops.size());jfloatArray out=env->NewFloatArray(count*7);if(!out||count<=0)return out;std::vector<jfloat> values(static_cast<size_t>(count)*7);for(jsize i=0;i<count;i++){const auto& d=cheatDrops[static_cast<size_t>(i)];size_t at=static_cast<size_t>(i)*7;values[at]=(jfloat)d.id;values[at+1]=(jfloat)d.model;values[at+2]=d.x;values[at+3]=landscapeHeight(d.x,d.z)+d.verticalOffset;values[at+4]=d.z;values[at+5]=d.yaw;values[at+6]=d.scale;}env->SetFloatArrayRegion(out,0,count*7,values.data());return out;}
extern "C" JNIEXPORT jfloatArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetWorldProps(JNIEnv* env,jclass){
 const jsize count=static_cast<jsize>(worldProps.size());
 jfloatArray out=env->NewFloatArray(count*10);if(!out||count<=0)return out;
 std::vector<jfloat> values(static_cast<size_t>(count)*10);
 for(jsize i=0;i<count;i++){const auto& prop=worldProps[static_cast<size_t>(i)];const auto& info=propModelInfo[prop.modelIndex];const bool tree=isTreeModelIndex(prop.modelIndex);size_t at=static_cast<size_t>(i)*10;values[at]=(jfloat)prop.id;values[at+1]=(jfloat)prop.modelIndex;values[at+2]=prop.x;values[at+3]=landscapeHeight(prop.x,prop.z)-(tree?TREE_GROUND_SINK:0.0f);values[at+4]=prop.z;values[at+5]=prop.yaw;values[at+6]=info.baseScale*prop.scale;values[at+7]=info.centerX;values[at+8]=info.minY;values[at+9]=info.centerZ;}
 env->SetFloatArrayRegion(out,0,count*10,values.data());return out;
}
extern "C" JNIEXPORT jfloatArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetTargetProp(JNIEnv* env,jclass){
 jfloat values[13]={-1.f,0,0,0,0,0,0,0,0,0,0,0,0};size_t best;float distance;
 size_t dropIndex;float dropDistance;
 size_t bi=0;bool hasBuilding=false;float bd=5.5f;V3 bp{};const float rp=std::min(kCameraPitchLimit,std::max(-kCameraPitchLimit,pitch+recoilKick));V3 eye{px,landscapeHeight(px,pz)+(crouched?1.12f:1.65f)+jumpOffset,pz};V3 ray{-sinf(yaw)*cosf(rp),sinf(rp),-cosf(yaw)*cosf(rp)};if(thirdPersonView){V3 cam{eye.x-ray.x*3.6f,eye.y+1.05f,eye.z-ray.z*3.6f};V3 tar{eye.x+ray.x*2.2f,eye.y+ray.y*1.45f,eye.z+ray.z*2.2f};ray=norm(sub(tar,cam));eye=cam;}
 BuiltPiece targetBuilding{};
 bool hasCandidateBuilding=false;
 {
  // Copy the candidate under buildingMutex, then release it before the
  // obstruction raycast. raycastBulletImpact() also locks buildingMutex.
  // Calling it while this scope owns the mutex deadlocks the render thread.
  std::lock_guard<std::mutex> buildingLock(buildingMutex);
  static thread_local std::vector<std::size_t> targetCandidates;
  queryBuildingRayCandidates(eye,ray,bd,targetCandidates);
  bi=builtPieces.size();
  for(const std::size_t k:targetCandidates){
   if(k>=builtPieces.size())continue;
   float d=0;V3 p{};
   if(raycastBuiltPiece(builtPieces[k],eye,ray,bd,&d,&p)){
    bi=k;bd=d;bp=p;
   }
  }
  if(bi<builtPieces.size()){
   targetBuilding=builtPieces[bi];
   hasCandidateBuilding=true;
  }
 }
 if(hasCandidateBuilding){
  V3 obstruction{},obstructionNormal{};
  if(raycastBulletImpact(eye,ray,obstruction,obstructionNormal)){
   const float ox=obstruction.x-eye.x,oy=obstruction.y-eye.y,oz=obstruction.z-eye.z;
   const float obstructionDistance=sqrtf(ox*ox+oy*oy+oz*oz);
   if(obstructionDistance+0.10f<bd)hasCandidateBuilding=false;
  }
 }
 if(hasCandidateBuilding){
  const BuiltPiece& p=targetBuilding;
  values[0]=22.f;values[1]=p.x;values[2]=p.baseY+(p.type==0?.25f:1.5f);
  values[3]=p.z;values[4]=1.5f;values[5]=p.type==0?.25f:1.5f;
  values[6]=p.type==0?1.5f:.15f;values[7]=p.yaw;
  values[9]=p.health;values[10]=p.maxHealth;hasBuilding=true;
 }
 if(hasBuilding){}
 else {size_t modelDropIndex;float modelDropDistance;CheatDrop modelDrop{};bool hasModelDrop=false;{std::lock_guard<std::mutex> lock(cheatDropsMutex);if(findTargetCheatDrop(modelDropIndex,modelDropDistance)){modelDrop=cheatDrops[modelDropIndex];hasModelDrop=true;}}if(hasModelDrop){const CheatDrop& d=modelDrop;values[0]=20.f;values[1]=d.x;values[2]=landscapeHeight(d.x,d.z)+d.verticalOffset+.24f;values[3]=d.z;values[4]=.58f;values[5]=.58f;values[6]=.58f;values[8]=0.f;}else if(findTargetDrop(dropIndex,dropDistance)){
  const AnimalDrop& drop=animalDrops[dropIndex];values[0]=20.f;values[1]=drop.x;values[2]=landscapeHeight(drop.x,drop.z)+.28f;values[3]=drop.z;
  values[4]=.48f;values[5]=.48f;values[6]=.48f;values[8]=0.f;
 }else if(findTargetProp(best,distance)){
  const WorldProp& prop=worldProps[best];const PropModelInfo& info=propModelInfo[prop.modelIndex];
  const float sc=info.baseScale*prop.scale,c=cosf(prop.yaw),s=sinf(prop.yaw);
  values[0]=(jfloat)prop.modelIndex;
  values[1]=prop.x+sc*(c*(info.boundsCenterX-info.centerX)+s*(info.boundsCenterZ-info.centerZ));
  values[2]=landscapeHeight(prop.x,prop.z)+sc*(info.boundsCenterY-info.minY);
  values[3]=prop.z+sc*(-s*(info.boundsCenterX-info.centerX)+c*(info.boundsCenterZ-info.centerZ));
  values[4]=info.halfX*sc;values[5]=info.halfY*sc;values[6]=info.halfZ*sc;values[7]=prop.yaw;values[8]=prop.opened?1.f:0.f;
  values[9]=static_cast<jfloat>(prop.harvestHits);values[10]=static_cast<jfloat>(prop.harvestHitsRequired);
  values[11]=static_cast<jfloat>(selectedTool);
  values[12]=static_cast<jfloat>((isTreeModelIndex(prop.modelIndex))?1:0);
 }else{
  const float rp=std::min(kCameraPitchLimit,std::max(-kCameraPitchLimit,pitch+recoilKick));
  V3 eye{px,landscapeHeight(px,pz)+(crouched?1.12f:1.65f)+jumpOffset,pz};
  V3 origin=eye,dir{-sinf(yaw)*cosf(rp),sinf(rp),-cosf(yaw)*cosf(rp)};
  if(thirdPersonView){origin={eye.x-dir.x*3.6f,eye.y+1.05f,eye.z-dir.z*3.6f};V3 target{eye.x+dir.x*2.2f,eye.y+dir.y*1.45f,eye.z+dir.z*2.2f};dir=norm(sub(target,origin));}
  size_t animalIndex;float animalDistance;V3 animalPoint{};
  if(raycastAnimal(origin,dir,animalIndex,animalDistance,animalPoint)){
   V3 worldPoint{},worldNormal{};const bool worldHit=raycastBulletImpact(origin,dir,worldPoint,worldNormal);
   const float worldDistance=worldHit?sqrtf((worldPoint.x-origin.x)*(worldPoint.x-origin.x)+(worldPoint.y-origin.y)*(worldPoint.y-origin.y)+(worldPoint.z-origin.z)*(worldPoint.z-origin.z)):100000.f;
   if(animalDistance<worldDistance){
    const AnimalEntity& animal=animals[animalIndex];values[0]=21.f;values[1]=animal.x;
    values[2]=landscapeHeight(animal.x,animal.z)+(animal.species==3?1.7f:(animal.species==2?1.1f:.65f));values[3]=animal.z;
    values[9]=animal.health;values[10]=animal.maxHealth;
   }
  }
 }
 }
 jfloatArray out=env->NewFloatArray(13);if(out)env->SetFloatArrayRegion(out,0,13,values);return out;
}
extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetBulletMarkRevision(JNIEnv*,jclass){
 return bulletMarkRevision.load(std::memory_order_acquire);
}
extern "C" JNIEXPORT jfloatArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetBulletMarks(JNIEnv* env,jclass){
 std::lock_guard<std::mutex> lock(bulletMarksMutex);
 const jsize count=(jsize)bulletMarks.size();jfloatArray out=env->NewFloatArray(count*7);if(!out||count<=0)return out;
 std::vector<jfloat> values((size_t)count*7);
 for(jsize i=0;i<count;i++){const auto& mark=bulletMarks[(size_t)i];size_t at=(size_t)i*7;values[at]=mark.position.x;values[at+1]=mark.position.y;values[at+2]=mark.position.z;values[at+3]=mark.normal.x;values[at+4]=mark.normal.y;values[at+5]=mark.normal.z;values[at+6]=mark.spin;}
 env->SetFloatArrayRegion(out,0,count*7,values.data());return out;
}
extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetPickupEventCount(JNIEnv*,jclass){return pickupEventCount.load(std::memory_order_relaxed);}
extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetSelectedTool(JNIEnv*,jclass){return hudSelectedTool.load(std::memory_order_relaxed);}
extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetToolSwingEventCount(JNIEnv*,jclass){return toolSwingEvents.load(std::memory_order_relaxed);}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeUseItem(JNIEnv*,jclass,jint item){
 if(hudHealth.load(std::memory_order_relaxed)<=0)return JNI_FALSE;
 if(item==ITEM_FOOD){pendingFoodUses.fetch_add(1,std::memory_order_release);return JNI_TRUE;}
 if(item==ITEM_WATER){pendingWaterUses.fetch_add(1,std::memory_order_release);return JNI_TRUE;}
 if(item==ITEM_CANNED_FOOD||item==ITEM_BREAD||item==ITEM_DRIED_MEAT||item==ITEM_APPLE){pendingConsumableUses[item].fetch_add(1,std::memory_order_release);return JNI_TRUE;}
 if((item==ITEM_BANDAGE||item==ITEM_MEDKIT)&&hudHealth.load(std::memory_order_relaxed)<100){pendingConsumableUses[item].fetch_add(1,std::memory_order_release);return JNI_TRUE;}
 return JNI_FALSE;
}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetInventorySlotsInto(JNIEnv* env,jclass,jintArray out){if(!out||env->GetArrayLength(out)<INVENTORY_SLOT_COUNT*2)return;jint values[INVENTORY_SLOT_COUNT*2]{};for(int i=0;i<INVENTORY_SLOT_COUNT*2;i++)values[i]=hudInventorySlots[i].load(std::memory_order_relaxed);env->SetIntArrayRegion(out,0,INVENTORY_SLOT_COUNT*2,values);}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeQueueInventoryMove(JNIEnv*,jclass,jint from,jint to){if(from<0||from>=INVENTORY_SLOT_COUNT||to<0||to>=INVENTORY_SLOT_COUNT||from==to||hudHealth.load(std::memory_order_relaxed)<=0)return JNI_FALSE;std::lock_guard<std::mutex> lock(inventoryCommandMutex);if(inventoryMoveCommands.size()>=32)return JNI_FALSE;inventoryMoveCommands.push_back({static_cast<int>(from),static_cast<int>(to),-1});return JNI_TRUE;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeQueueInventoryDrop(JNIEnv*,jclass,jint from){if(from<0||from>=INVENTORY_SLOT_COUNT||hudHealth.load(std::memory_order_relaxed)<=0||hudInventorySlots[from*2].load(std::memory_order_relaxed)<=0||hudInventorySlots[from*2+1].load(std::memory_order_relaxed)<=0)return JNI_FALSE;std::lock_guard<std::mutex> lock(inventoryCommandMutex);if(inventoryMoveCommands.size()>=32)return JNI_FALSE;inventoryMoveCommands.push_back({static_cast<int>(from),-2,hudInventorySlots[from*2].load(std::memory_order_relaxed)});return JNI_TRUE;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeQueueInventorySplit(JNIEnv*,jclass,jint from,jint to,jint amount){if(from<0||from>=INVENTORY_SLOT_COUNT||to<0||to>=INVENTORY_SLOT_COUNT||from==to||amount<=0||amount>inventoryStackLimit(hudInventorySlots[from*2].load(std::memory_order_relaxed))||hudHealth.load(std::memory_order_relaxed)<=0)return JNI_FALSE;std::lock_guard<std::mutex> lock(inventoryCommandMutex);if(inventoryMoveCommands.size()>=32)return JNI_FALSE;inventoryMoveCommands.push_back({static_cast<int>(from),static_cast<int>(to),static_cast<int>(amount)});return JNI_TRUE;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeCraftAmmo(JNIEnv*,jclass){if(hudHealth.load(std::memory_order_relaxed)<=0||hudIronOre.load(std::memory_order_relaxed)<2||hudCoal.load(std::memory_order_relaxed)<1||hudReserve.load(std::memory_order_relaxed)>230)return JNI_FALSE;int queued=pendingAmmoCrafts.load(std::memory_order_relaxed);while(queued<4){if(pendingAmmoCrafts.compare_exchange_weak(queued,queued+1,std::memory_order_release,std::memory_order_relaxed))return JNI_TRUE;}return JNI_FALSE;}
extern "C" JNIEXPORT jboolean JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeCraftRecipe(JNIEnv*,jclass,jint recipeId){
 if(hudHealth.load(std::memory_order_relaxed)<=0||recipeId<1||recipeId>3)return JNI_FALSE;
 int queued=pendingRecipeCrafts[recipeId].load(std::memory_order_relaxed);
 while(queued<4){if(pendingRecipeCrafts[recipeId].compare_exchange_weak(queued,queued+1,std::memory_order_release,std::memory_order_relaxed))return JNI_TRUE;}
 return JNI_FALSE;
}
extern "C" JNIEXPORT jfloatArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetAnimalStates(JNIEnv* env,jclass){
 const jsize count=static_cast<jsize>(animals.size());jfloatArray out=env->NewFloatArray(count*9);if(!out||count<=0)return out;
 std::vector<jfloat> values(static_cast<size_t>(count)*9);
 for(jsize i=0;i<count;i++){const auto& a=animals[static_cast<size_t>(i)];size_t at=static_cast<size_t>(i)*9;values[at]=(jfloat)a.id;values[at+1]=(jfloat)a.species;values[at+2]=a.x;values[at+3]=landscapeHeight(a.x,a.z);values[at+4]=a.z;values[at+5]=a.yaw;values[at+6]=a.health;values[at+7]=a.maxHealth;values[at+8]=a.animationSpeed;}
 env->SetFloatArrayRegion(out,0,count*9,values.data());return out;
}
extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetAnimalStatesInto(JNIEnv* env,jclass,jfloatArray out){
 const jsize count=static_cast<jsize>(animals.size());if(!out)return -count;
 if(env->GetArrayLength(out)<count*9)return -count;
 if(count<=0)return 0;jfloat* values=env->GetFloatArrayElements(out,nullptr);if(!values)return -count;
 for(jsize i=0;i<count;i++){const auto& a=animals[static_cast<size_t>(i)];const size_t at=static_cast<size_t>(i)*9;values[at]=static_cast<jfloat>(a.id);values[at+1]=static_cast<jfloat>(a.species);values[at+2]=a.x;values[at+3]=landscapeHeight(a.x,a.z);values[at+4]=a.z;values[at+5]=a.yaw;values[at+6]=a.health;values[at+7]=a.maxHealth;values[at+8]=a.animationSpeed;}
 env->ReleaseFloatArrayElements(out,values,0);return count;
}
extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetAnimalDropStatesInto(JNIEnv* env,jclass,jfloatArray out){
 const jsize count=static_cast<jsize>(animalDrops.size());if(!out)return -count;
 if(env->GetArrayLength(out)<count*5)return -count;
 if(count<=0)return 0;jfloat* values=env->GetFloatArrayElements(out,nullptr);if(!values)return -count;
 for(jsize i=0;i<count;i++){const auto& d=animalDrops[static_cast<size_t>(i)];const size_t at=static_cast<size_t>(i)*5;values[at]=static_cast<jfloat>(d.id);values[at+1]=d.x;values[at+2]=landscapeHeight(d.x,d.z);values[at+3]=d.z;values[at+4]=static_cast<jfloat>(d.amount);}
 env->ReleaseFloatArrayElements(out,values,0);return count;
}
extern "C" JNIEXPORT jint JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetCheatDropStatesInto(JNIEnv* env,jclass,jfloatArray out){
 if(!out)return 0;jfloat* values=env->GetFloatArrayElements(out,nullptr);if(!values)return 0;
 std::lock_guard<std::mutex> lock(cheatDropsMutex);const jsize count=static_cast<jsize>(cheatDrops.size());
 if(env->GetArrayLength(out)<count*7){env->ReleaseFloatArrayElements(out,values,JNI_ABORT);return -count;}
 for(jsize i=0;i<count;i++){const auto& d=cheatDrops[static_cast<size_t>(i)];const size_t at=static_cast<size_t>(i)*7;values[at]=static_cast<jfloat>(d.id);values[at+1]=static_cast<jfloat>(d.model);values[at+2]=d.x;values[at+3]=landscapeHeight(d.x,d.z)+d.verticalOffset;values[at+4]=d.z;values[at+5]=d.yaw;values[at+6]=d.scale;}
 env->ReleaseFloatArrayElements(out,values,0);return count;
}
extern "C" JNIEXPORT jfloatArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetAnimalDropStates(JNIEnv* env,jclass){
 const jsize count=static_cast<jsize>(animalDrops.size());jfloatArray out=env->NewFloatArray(count*5);if(!out||count<=0)return out;
 std::vector<jfloat> values(static_cast<size_t>(count)*5);
 for(jsize i=0;i<count;i++){const auto& d=animalDrops[static_cast<size_t>(i)];size_t at=static_cast<size_t>(i)*5;values[at]=(jfloat)d.id;values[at+1]=d.x;values[at+2]=landscapeHeight(d.x,d.z);values[at+3]=d.z;values[at+4]=(jfloat)d.amount;}
 env->SetFloatArrayRegion(out,0,count*5,values.data());return out;
}
extern "C" JNIEXPORT jfloatArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetCombatEvents(JNIEnv* env,jclass){
 std::lock_guard<std::mutex> lock(combatEventsMutex);const jsize count=static_cast<jsize>(combatEvents.size());
 jfloatArray out=env->NewFloatArray(count*7);if(!out||count<=0)return out;
 std::vector<jfloat> values(static_cast<size_t>(count)*7);
 for(jsize i=0;i<count;i++){const auto& e=combatEvents[static_cast<size_t>(i)];const size_t at=static_cast<size_t>(i)*7;values[at]=(jfloat)e.kind;values[at+1]=(jfloat)e.damage;values[at+2]=(jfloat)e.itemId;values[at+3]=e.x;values[at+4]=e.y;values[at+5]=e.z;values[at+6]=(jfloat)e.inventoryTotal;}
 env->SetFloatArrayRegion(out,0,count*7,values.data());combatEvents.clear();return out;
}
extern "C" JNIEXPORT jintArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetHudStats(JNIEnv* env,jclass){jint values[14]={hudAmmo.load(),hudReserve.load(),hudKills.load(),hudHealth.load(),hudReloadTicks.load(),hudStone.load(),hudIronOre.load(),hudCoal.load(),hudHunger.load(),hudThirst.load(),hudFood.load(),hudWater.load(),hudWood.load(),hudSelectedTool.load()};jintArray out=env->NewIntArray(14);if(out)env->SetIntArrayRegion(out,0,14,values);return out;}
extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetHudStatsInto(JNIEnv* env,jclass,jintArray out){if(!out||env->GetArrayLength(out)<14)return;jint values[14]={hudAmmo.load(),hudReserve.load(),hudKills.load(),hudHealth.load(),hudReloadTicks.load(),hudStone.load(),hudIronOre.load(),hudCoal.load(),hudHunger.load(),hudThirst.load(),hudFood.load(),hudWater.load(),hudWood.load(),hudSelectedTool.load()};env->SetIntArrayRegion(out,0,14,values);}

extern "C" JNIEXPORT jfloatArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetTerrainVertices(JNIEnv* env,jclass){size_t n=landscapeVertexFloatCount();jfloatArray out=env->NewFloatArray((jsize)n);if(out&&n) {std::vector<jfloat> data(n);landscapeCopyVertices(data.data(),n);env->SetFloatArrayRegion(out,0,(jsize)n,data.data());}return out;}

extern "C" JNIEXPORT jintArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetTerrainIndices(JNIEnv* env,jclass){size_t n=landscapeIndexCount();jintArray out=env->NewIntArray((jsize)n);if(out&&n){std::vector<jint> data(n);landscapeCopyIndices(reinterpret_cast<unsigned int*>(data.data()),n);env->SetIntArrayRegion(out,0,(jsize)n,data.data());}return out;}

extern "C" JNIEXPORT void JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativePrepareFilament(JNIEnv*,jclass){
 landscapeBuildMesh();landscapeBuildTextures();physicsWorldShutdown();
 if(!physicsWorldInit()){LOGI("Jolt physics initialization failed; using fallback movement");return;}
 std::lock_guard<std::mutex> lock(buildingMutex);
 for(auto& piece:builtPieces){
  const float hy=piece.type==0?.25f:1.5f,hz=piece.type==0?1.5f:.15f;piece.collider=0;
  if(!physicsWorldAddBuildingBox(piece.x,piece.baseY+hy,piece.z,1.5f,hy,hz,piece.yaw,.92f,&piece.collider))
   LOGI("ERROR failed to restore building collider after terrain physics rebuild: id=%u",piece.id);
 }
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_com_terracore_reactor_MainActivity_00024GameRenderer_nativeGetTerrainTexture(JNIEnv* env,jclass,jint index){size_t n=landscapeTextureByteCount(index);if(n==0)return nullptr;jbyteArray out=env->NewByteArray((jsize)n);if(out){std::vector<jbyte> data(n);landscapeCopyTexture(index,reinterpret_cast<unsigned char*>(data.data()),n);env->SetByteArrayRegion(out,0,(jsize)n,data.data());}return out;}
