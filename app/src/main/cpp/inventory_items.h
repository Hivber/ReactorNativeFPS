#pragma once
#include <cstdint>

// Stable inventory IDs. Never renumber existing entries: saves and gameplay code
// persist these integer values. IDs 100-108 remain reserved for model-spawn items.
enum InventoryItemId : int {
 ITEM_STONE=1, ITEM_IRON_ORE=2, ITEM_COAL=3, ITEM_FOOD=4, ITEM_WATER=5, ITEM_WOOD=6,
 ITEM_CANNED_FOOD=7, ITEM_BREAD=8, ITEM_DRIED_MEAT=9, ITEM_APPLE=10, ITEM_MUSHROOM=11,
 ITEM_BANDAGE=12, ITEM_MEDKIT=13, ITEM_CLOTH=14, ITEM_SCRAP_METAL=15,
 ITEM_PLASTIC_CAN=16, ITEM_GLASS_SHARDS=17, ITEM_ROPE=18, ITEM_GEAR=19,
 ITEM_MECHANICAL_PARTS=20, ITEM_MODEL_BASE=100
};
static constexpr int CHEAT_DROP_MODEL_COUNT=9;
struct InventoryItemDefinition {
 int id;
 const char* key;
 const char* displayName;
 const char* category;
 int stackLimit;
 const char* iconKey;
 const char* worldModelKey;
 bool usable;
};
static constexpr InventoryItemDefinition kInventoryItemDefinitions[] = {
 {1,"material.stone","石头","材料",99,"stone","generic.placeholder",false},
 {2,"material.iron_ore","铁矿","材料",99,"iron_ore","generic.placeholder",false},
 {3,"material.coal","煤炭","材料",99,"coal","generic.placeholder",false},
 {4,"food.ration","食物","食物",20,"food_ration","generic.placeholder",true},
 {5,"water.clean","饮水","饮品",10,"water","generic.placeholder",true},
 {6,"material.wood","木材","材料",99,"wood","generic.placeholder",false},
 {7,"food.canned_food","罐头","食物",20,"canned_food","generic.placeholder",true},
 {8,"food.bread","面包","食物",20,"bread","generic.placeholder",true},
 {9,"food.dried_meat","肉干","食物",20,"dried_meat","generic.placeholder",true},
 {10,"food.apple","苹果","食物",20,"apple","apple",true},
 {11,"food.mushroom","蘑菇","食物",20,"mushroom","generic.placeholder",false},
 {12,"medical.bandage","绷带","医疗",10,"bandage","generic.placeholder",true},
 {13,"medical.medkit","急救包","医疗",5,"medkit","generic.placeholder",true},
 {14,"material.cloth","布料","材料",99,"cloth","generic.placeholder",false},
 {15,"material.scrap_metal","废金属","材料",99,"scrap_metal","generic.placeholder",false},
 {16,"material.plastic_can","塑料桶","杂物",20,"plastic_can","generic.placeholder",false},
 {17,"material.glass_shards","玻璃碎片","材料",99,"glass_shards","generic.placeholder",false},
 {18,"material.rope","绳索","材料",50,"rope","generic.placeholder",false},
 {19,"component.gear","齿轮","零件",50,"gear","generic.placeholder",false},
 {20,"component.mechanical_parts","机械零件","零件",50,"mechanical_parts","generic.placeholder",false}
};
static inline const InventoryItemDefinition* findInventoryItemDefinition(int id) {
 for(const auto& item:kInventoryItemDefinitions)if(item.id==id)return &item;
 return nullptr;
}
static inline bool isValidInventoryItem(int id) {
 return findInventoryItemDefinition(id)!=nullptr||(id>=ITEM_MODEL_BASE&&id<ITEM_MODEL_BASE+CHEAT_DROP_MODEL_COUNT);
}
static inline int inventoryStackLimit(int id) {
 const auto* item=findInventoryItemDefinition(id);
 return item?item->stackLimit:99;
}
