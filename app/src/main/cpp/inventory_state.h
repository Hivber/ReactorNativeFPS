#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

enum class ItemId : unsigned char {
    None = 0,
    Stone = 1,
    IronOre = 2,
    Coal = 3,
    Wood = 4,
    Food = 5,
    Water = 6
};

struct ItemStack {
    ItemId id = ItemId::None;
    int quantity = 0;
};

class InventoryState {
public:
    static constexpr int SlotCapacity = 24;
    static constexpr int StackLimit = 99;

    int count(ItemId id) const {
        int total = 0;
        for (const ItemStack& stack : slots_) {
            if (stack.id == id) total += stack.quantity;
        }
        return total;
    }

    int occupiedSlots() const {
        int occupied = 0;
        for (const ItemStack& stack : slots_) {
            if (stack.id != ItemId::None && stack.quantity > 0) ++occupied;
        }
        return occupied;
    }

    const ItemStack& slotAt(int index) const {
        static const ItemStack empty{};
        if (index < 0 || index >= SlotCapacity) return empty;
        return slots_[static_cast<std::size_t>(index)];
    }

    bool setSlot(int index, ItemId id, int quantity) {
        if (!validSlot(index) || !validItem(id)) return false;
        if (id == ItemId::None) {
            if (quantity != 0) return false;
        } else if (quantity <= 0 || quantity > StackLimit) {
            return false;
        }
        slots_[static_cast<std::size_t>(index)] = ItemStack{id, quantity};
        return true;
    }

    bool canAdd(ItemId id, int quantity) const {
        if (id == ItemId::None || quantity <= 0) return quantity == 0;
        long long available = 0;
        int emptySlots = 0;
        for (const ItemStack& stack : slots_) {
            if (stack.id == id) available += StackLimit - stack.quantity;
            else if (stack.id == ItemId::None) ++emptySlots;
        }
        available += static_cast<long long>(emptySlots) * StackLimit;
        return available >= quantity;
    }

    int add(ItemId id, int quantity) {
        if (id == ItemId::None || quantity <= 0) return 0;
        int remaining = quantity;
        for (ItemStack& stack : slots_) {
            if (stack.id != id || stack.quantity >= StackLimit) continue;
            const int accepted = std::min(remaining, StackLimit - stack.quantity);
            stack.quantity += accepted;
            remaining -= accepted;
            if (remaining == 0) return quantity;
        }
        for (ItemStack& stack : slots_) {
            if (stack.id != ItemId::None) continue;
            const int accepted = std::min(remaining, StackLimit);
            stack.id = id;
            stack.quantity = accepted;
            remaining -= accepted;
            if (remaining == 0) break;
        }
        return quantity - remaining;
    }

    int remove(ItemId id, int quantity) {
        if (id == ItemId::None || quantity <= 0) return 0;
        int remaining = quantity;
        for (ItemStack& stack : slots_) {
            if (stack.id != id) continue;
            const int removed = std::min(remaining, stack.quantity);
            stack.quantity -= removed;
            remaining -= removed;
            if (stack.quantity == 0) stack = ItemStack{};
            if (remaining == 0) break;
        }
        return quantity - remaining;
    }

    bool move(int from, int to) {
        if (!validSlot(from) || !validSlot(to) || from == to) return false;
        ItemStack& source = slots_[static_cast<std::size_t>(from)];
        ItemStack& destination = slots_[static_cast<std::size_t>(to)];
        if (source.id == ItemId::None) return false;
        if (destination.id == ItemId::None) {
            std::swap(source, destination);
            return true;
        }
        if (source.id == destination.id) {
            if (source.quantity + destination.quantity > StackLimit) return false;
            destination.quantity += source.quantity;
            source = ItemStack{};
            return true;
        }
        std::swap(source, destination);
        return true;
    }

    bool split(int from, int to, int quantity) {
        if (!validSlot(from) || !validSlot(to) || from == to || quantity <= 0) return false;
        ItemStack& source = slots_[static_cast<std::size_t>(from)];
        ItemStack& destination = slots_[static_cast<std::size_t>(to)];
        if (source.id == ItemId::None || destination.id != ItemId::None ||
            quantity >= source.quantity || quantity > StackLimit) {
            return false;
        }
        destination = ItemStack{source.id, quantity};
        source.quantity -= quantity;
        return true;
    }

    void clear() {
        slots_.fill(ItemStack{});
    }

private:
    static bool validItem(ItemId id) {
        switch (id) {
            case ItemId::None:
            case ItemId::Stone:
            case ItemId::IronOre:
            case ItemId::Coal:
            case ItemId::Wood:
            case ItemId::Food:
            case ItemId::Water:
                return true;
        }
        return false;
    }

    static bool validSlot(int index) {
        return index >= 0 && index < SlotCapacity;
    }

    std::array<ItemStack, SlotCapacity> slots_{};
};
