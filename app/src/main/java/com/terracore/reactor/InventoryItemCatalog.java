package com.terracore.reactor;

/** Stable Java-side presentation metadata. Numeric IDs mirror inventory_items.h. */
final class InventoryItemCatalog {
 private InventoryItemCatalog() {}
 static String name(int id) {
  switch(id) {
   case 1:return "石头"; case 2:return "铁矿"; case 3:return "煤炭";
   case 4:return "食物"; case 5:return "饮水"; case 6:return "木材";
   case 7:return "罐头"; case 8:return "面包"; case 9:return "肉干";
   case 10:return "苹果"; case 11:return "蘑菇"; case 12:return "绷带";
   case 13:return "急救包"; case 14:return "布料"; case 15:return "废金属";
   case 16:return "塑料桶"; case 17:return "玻璃碎片"; case 18:return "绳索";
   case 19:return "齿轮"; case 20:return "机械零件";
   case 100:return "油桶"; case 101:return "弹药箱"; case 102:return "宝箱";
   case 103:return "苹果模型"; case 104:return "鸡"; case 105:return "郊狼";
   case 106:return "鸽子"; case 107:return "北极熊"; case 108:return "M1911";
   default:return id==0?"空槽位":"未知物品";
  }
 }
 static int iconIndex(int id) {
  if(id>=1&&id<=20)return id-1;
  return 20; // Existing model-drop entries share a neutral crate silhouette.
 }
 static String iconResourceName(int id) {
  switch(id) {
   case 1:return "ic_item_stone"; case 2:return "ic_item_iron_ore"; case 3:return "ic_item_coal";
   case 4:return "ic_item_ration"; case 5:return "ic_item_water"; case 6:return "ic_item_wood";
   case 7:return "ic_item_canned_food"; case 8:return "ic_item_bread"; case 9:return "ic_item_dried_meat";
   case 10:return "ic_item_apple"; case 11:return "ic_item_mushroom"; case 12:return "ic_item_bandage";
   case 13:return "ic_item_medkit"; case 14:return "ic_item_cloth"; case 15:return "ic_item_scrap_metal";
   case 16:return "ic_item_plastic_can"; case 17:return "ic_item_glass_shards"; case 18:return "ic_item_rope";
   case 19:return "ic_item_gear"; case 20:return "ic_item_mechanical_parts";
   default:return "ic_item_crate";
  }
 }
 static boolean isUsable(int id) {
  return id==4||id==5||id==7||id==8||id==9||id==10||id==12||id==13;
 }
}
