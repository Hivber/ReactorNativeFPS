#pragma once

#include "inventory_state.h"

enum class CraftRecipe : unsigned char {
    CookedMeat = 1,
    PurifiedWater = 2,
    AmmoBundle = 3
};

class CraftingState {
public:
    static bool canCraft(const InventoryState& inventory, int reserveAmmo, CraftRecipe recipe) {
        InventoryState projected = inventory;
        int projectedReserveAmmo = reserveAmmo;
        return apply(projected, projectedReserveAmmo, recipe);
    }

    static bool craft(InventoryState& inventory, int& reserveAmmo, CraftRecipe recipe) {
        InventoryState projected = inventory;
        int projectedReserveAmmo = reserveAmmo;
        if (!apply(projected, projectedReserveAmmo, recipe)) return false;
        inventory = projected;
        reserveAmmo = projectedReserveAmmo;
        return true;
    }

private:
    static bool apply(InventoryState& inventory, int& reserveAmmo, CraftRecipe recipe) {
        switch (recipe) {
            case CraftRecipe::CookedMeat:
                if (inventory.count(ItemId::Food) < 1 ||
                    inventory.count(ItemId::Wood) < 1 ||
                    !inventory.canAdd(ItemId::Food, 1)) return false;
                if (inventory.remove(ItemId::Food, 1) != 1 ||
                    inventory.remove(ItemId::Wood, 1) != 1) return false;
                return inventory.add(ItemId::Food, 2) == 2;
            case CraftRecipe::PurifiedWater:
                if (inventory.count(ItemId::Water) < 1 ||
                    inventory.count(ItemId::Wood) < 1 ||
                    !inventory.canAdd(ItemId::Water, 1)) return false;
                if (inventory.remove(ItemId::Water, 1) != 1 ||
                    inventory.remove(ItemId::Wood, 1) != 1) return false;
                return inventory.add(ItemId::Water, 2) == 2;
            case CraftRecipe::AmmoBundle:
                if (reserveAmmo >= 240 ||
                    inventory.count(ItemId::IronOre) < 2 ||
                    inventory.count(ItemId::Coal) < 1 ||
                    inventory.count(ItemId::Wood) < 1) return false;
                if (inventory.remove(ItemId::IronOre, 2) != 2 ||
                    inventory.remove(ItemId::Coal, 1) != 1 ||
                    inventory.remove(ItemId::Wood, 1) != 1) return false;
                reserveAmmo = std::min(240, reserveAmmo + 30);
                return true;
        }
        return false;
    }
};
