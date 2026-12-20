#include "inventory_state.h"
#include "crafting_state.h"

#include <cassert>

int main() {
    InventoryState inventory;
    assert(inventory.count(ItemId::Stone) == 0);
    assert(inventory.occupiedSlots() == 0);
    assert(inventory.add(ItemId::None, 4) == 0);
    assert(inventory.add(ItemId::Stone, 100) == 100);
    assert(inventory.count(ItemId::Stone) == 100);
    assert(inventory.occupiedSlots() == 2);
    assert(inventory.slotAt(0).quantity == InventoryState::StackLimit);
    assert(inventory.slotAt(1).quantity == 1);
    assert(!inventory.move(0, 1));
    assert(inventory.slotAt(0).quantity == InventoryState::StackLimit);
    assert(inventory.slotAt(1).quantity == 1);

    assert(inventory.add(ItemId::Wood, 60) == 60);
    assert(inventory.split(2, 3, 25));
    assert(inventory.count(ItemId::Wood) == 60);
    assert(inventory.slotAt(2).quantity == 35);
    assert(inventory.slotAt(3).quantity == 25);
    assert(inventory.move(3, 2));
    assert(inventory.count(ItemId::Wood) == 60);
    assert(inventory.slotAt(3).id == ItemId::None);
    assert(inventory.slotAt(2).quantity == 60);

    assert(inventory.remove(ItemId::Stone, 99) == 99);
    assert(inventory.occupiedSlots() == 2);
    assert(inventory.remove(ItemId::Wood, 100) == 60);
    assert(inventory.count(ItemId::Wood) == 0);
    assert(inventory.occupiedSlots() == 1);

    inventory.clear();
    assert(inventory.add(ItemId::IronOre, InventoryState::SlotCapacity *
                                               InventoryState::StackLimit) ==
           InventoryState::SlotCapacity * InventoryState::StackLimit);
    assert(inventory.occupiedSlots() == InventoryState::SlotCapacity);
    assert(!inventory.canAdd(ItemId::Coal, 1));
    assert(inventory.add(ItemId::Coal, 1) == 0);
    assert(inventory.remove(ItemId::IronOre, InventoryState::StackLimit) ==
           InventoryState::StackLimit);
    assert(inventory.canAdd(ItemId::Coal, 1));
    assert(inventory.add(ItemId::Coal, 1) == 1);
    assert(inventory.count(ItemId::Coal) == 1);

    assert(inventory.move(-1, 0) == false);
    assert(inventory.split(0, 0, 1) == false);
    inventory.clear();
    assert(inventory.occupiedSlots() == 0);

    InventoryState restored;
    assert(restored.setSlot(7, ItemId::Water, 4));
    assert(restored.slotAt(7).id == ItemId::Water);
    assert(restored.slotAt(7).quantity == 4);
    assert(!restored.setSlot(-1, ItemId::Food, 1));
    assert(!restored.setSlot(8, ItemId::None, 1));
    assert(!restored.setSlot(8, ItemId::Food, 0));
    assert(!restored.setSlot(8, static_cast<ItemId>(255), 1));

    InventoryState cooking;
    assert(cooking.add(ItemId::Food, 1) == 1);
    assert(cooking.add(ItemId::Wood, 1) == 1);
    assert(CraftingState::canCraft(cooking, 120, CraftRecipe::CookedMeat));
    int reserveAmmo = 120;
    assert(CraftingState::craft(cooking, reserveAmmo, CraftRecipe::CookedMeat));
    assert(cooking.count(ItemId::Food) == 2);
    assert(cooking.count(ItemId::Wood) == 0);
    assert(!CraftingState::craft(cooking, reserveAmmo, CraftRecipe::CookedMeat));

    InventoryState water;
    assert(water.add(ItemId::Water, 1) == 1);
    assert(water.add(ItemId::Wood, 1) == 1);
    assert(CraftingState::craft(water, reserveAmmo, CraftRecipe::PurifiedWater));
    assert(water.count(ItemId::Water) == 2);
    assert(water.count(ItemId::Wood) == 0);

    InventoryState ammo;
    assert(ammo.add(ItemId::IronOre, 2) == 2);
    assert(ammo.add(ItemId::Coal, 1) == 1);
    assert(ammo.add(ItemId::Wood, 1) == 1);
    reserveAmmo = 120;
    assert(CraftingState::craft(ammo, reserveAmmo, CraftRecipe::AmmoBundle));
    assert(reserveAmmo == 150);
    assert(ammo.count(ItemId::IronOre) == 0);
    assert(ammo.count(ItemId::Coal) == 0);
    assert(ammo.count(ItemId::Wood) == 0);
    reserveAmmo = 240;
    assert(!CraftingState::craft(ammo, reserveAmmo, CraftRecipe::AmmoBundle));
}
