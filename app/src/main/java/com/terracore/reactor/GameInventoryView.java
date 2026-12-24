package com.terracore.reactor;

import android.content.Context;
import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.ViewConfiguration;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.GridLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;
import java.util.Arrays;

import com.terracore.reactor.ui.ReactorUiKit;

/** Native component-based inventory overlay backed by the existing simulation inventory API. */
final class GameInventoryView extends FrameLayout {
    private final Runnable onClose;
    private final int[] slots = new int[48];
    private final int[] renderedSlots = new int[48];
    private int renderedSelection = -2;
    private int renderedDragTarget = -2;
    private final TextView[] slotViews = new TextView[24];
    private int dragSource = -1;
    private int dragTarget = -1;
    private int dragPointerId = -1;
    private float dragDownX;
    private float dragDownY;
    private int dragSourceScreenX;
    private int dragSourceScreenY;
    private boolean dragging;
    private final int touchSlop;
    private final TextView selectedLabel;
    private final TextView statsLabel;
    private final TextView useSelectedButton;
    private final TextView dropZone;
    private int selectedSlot = -1;

    GameInventoryView(Context context, Runnable onClose) {
        super(context);
        this.onClose = onClose;
        touchSlop = ViewConfiguration.get(context).getScaledTouchSlop();
        setVisibility(GONE);
        setClickable(true);
        setBackgroundColor(0xb9000000);

        FrameLayout panel = ReactorUiKit.panel(context, 0xf00e1718,
                ReactorUiKit.COLOR_STROKE, 0, 1);
        FrameLayout.LayoutParams panelParams = new FrameLayout.LayoutParams(
                LayoutParams.MATCH_PARENT, LayoutParams.MATCH_PARENT, Gravity.CENTER);
        panelParams.setMargins(ReactorUiKit.dp(context, 18), ReactorUiKit.dp(context, 14),
                ReactorUiKit.dp(context, 18), ReactorUiKit.dp(context, 82));
        addView(panel, panelParams);

        dropZone = ReactorUiKit.button(context, "拖到此处丢弃物品", false);
        dropZone.setTextColor(0xffffb8ae);
        dropZone.setBackground(ReactorUiKit.panel(context, 0xee401d1b, 0xffff6658, 0, 2).getBackground());
        dropZone.setVisibility(GONE);
        dropZone.setAlpha(.82f);
        FrameLayout.LayoutParams dropParams = new FrameLayout.LayoutParams(-1,
                ReactorUiKit.dp(context, 54), Gravity.BOTTOM);
        dropParams.setMargins(ReactorUiKit.dp(context, 18), 0, ReactorUiKit.dp(context, 18),
                ReactorUiKit.dp(context, 14));
        addView(dropZone, dropParams);

        LinearLayout page = ReactorUiKit.column(context);
        page.setPadding(ReactorUiKit.dp(context, 16), ReactorUiKit.dp(context, 12),
                ReactorUiKit.dp(context, 16), ReactorUiKit.dp(context, 12));
        panel.addView(page, new FrameLayout.LayoutParams(-1, -1));

        LinearLayout header = ReactorUiKit.row(context, Gravity.CENTER_VERTICAL);
        page.addView(header, new LinearLayout.LayoutParams(-1,
                ReactorUiKit.dp(context, 42)));
        TextView title = ReactorUiKit.label(context, "物资与装备", 22,
                ReactorUiKit.COLOR_TEXT, true);
        header.addView(title, new LinearLayout.LayoutParams(0, -1, 1f));
        TextView close = ReactorUiKit.button(context, "关闭 ×", false);
        header.addView(close, new LinearLayout.LayoutParams(
                ReactorUiKit.dp(context, 92), -1));
        close.setOnClickListener(v -> close());

        LinearLayout actions = ReactorUiKit.row(context, Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams actionParams = new LinearLayout.LayoutParams(-1,
                ReactorUiKit.dp(context, 42));
        actionParams.topMargin = ReactorUiKit.dp(context, 6);
        page.addView(actions, actionParams);
        addAction(actions, "制作绳索", () -> craft(3, "2布料 → 1绳索"));
        addAction(actions, "制作绷带", () -> craft(1, "3布料 + 1绳索 → 2绷带"));
        addAction(actions, "制作急救包", () -> craft(2, "4布料 + 2废金属 + 1机械零件 → 1急救包"));
        addAction(actions, "制作弹药", () -> {
            boolean ok = MainActivity.filamentCraftAmmo();
            toast(ok ? "弹药制作请求已提交" : "材料不足或制作队列繁忙");
            refresh();
        });
        addAction(actions, "拆分堆叠", this::splitSelected);

        LinearLayout body = ReactorUiKit.row(context, Gravity.TOP);
        LinearLayout.LayoutParams bodyParams = new LinearLayout.LayoutParams(-1, 0, 1f);
        bodyParams.topMargin = ReactorUiKit.dp(context, 10);
        page.addView(body, bodyParams);

        LinearLayout equipment = ReactorUiKit.column(context);
        equipment.setBackgroundColor(0x44303c39);
        equipment.setPadding(ReactorUiKit.dp(context, 10), ReactorUiKit.dp(context, 8),
                ReactorUiKit.dp(context, 10), ReactorUiKit.dp(context, 8));
        body.addView(equipment, new LinearLayout.LayoutParams(0, -1, .30f));
        equipment.addView(ReactorUiKit.label(context, "装备", 16,
                ReactorUiKit.COLOR_TEXT, true));
        equipment.addView(ReactorUiKit.label(context,
                "头部装备\n身体装备\n腿部装备\n工具槽\n武器槽", 13,
                ReactorUiKit.COLOR_MUTED, false), new LinearLayout.LayoutParams(-1, 0, 1f));
        statsLabel = ReactorUiKit.label(context, "生命状态", 12,
                ReactorUiKit.COLOR_TEXT, false);
        equipment.addView(statsLabel);

        LinearLayout inventory = ReactorUiKit.column(context);
        LinearLayout.LayoutParams inventoryParams = new LinearLayout.LayoutParams(0, -1, .70f);
        inventoryParams.leftMargin = ReactorUiKit.dp(context, 12);
        body.addView(inventory, inventoryParams);
        LinearLayout inventoryHeader = ReactorUiKit.row(context, Gravity.CENTER_VERTICAL);
        inventory.addView(inventoryHeader, new LinearLayout.LayoutParams(-1,
                ReactorUiKit.dp(context, 30)));
        inventoryHeader.addView(ReactorUiKit.label(context, "背包物品", 16,
                ReactorUiKit.COLOR_TEXT, true), new LinearLayout.LayoutParams(0, -1, 1f));
        inventoryHeader.addView(ReactorUiKit.label(context, "24 格", 11,
                ReactorUiKit.COLOR_MUTED, false));

        GridLayout grid = new GridLayout(context);
        grid.setColumnCount(6);
        grid.setRowCount(4);
        inventory.addView(grid, new LinearLayout.LayoutParams(-1, 0, 1f));
        for (int i = 0; i < 24; i++) {
            final int slot = i;
            TextView cell = ReactorUiKit.button(context, "空", false);
            cell.setTextSize(11);
            cell.setGravity(Gravity.CENTER);
            GridLayout.LayoutParams cellParams = new GridLayout.LayoutParams();
            cellParams.width = 0;
            cellParams.height = 0;
            cellParams.columnSpec = GridLayout.spec(i % 6, 1f);
            cellParams.rowSpec = GridLayout.spec(i / 6, 1f);
            cellParams.setMargins(ReactorUiKit.dp(context, 3), ReactorUiKit.dp(context, 3),
                    ReactorUiKit.dp(context, 3), ReactorUiKit.dp(context, 3));
            grid.addView(cell, cellParams);
            slotViews[i] = cell;
            cell.setOnTouchListener((v, event) -> handleSlotTouch(slot, v, event));
        }
        LinearLayout selectionActions = ReactorUiKit.row(context, Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams selectionParams = new LinearLayout.LayoutParams(-1,
                ReactorUiKit.dp(context, 34));
        inventory.addView(selectionActions, selectionParams);
        selectedLabel = ReactorUiKit.label(context,
                "选择物品后点击目标格移动；可用物品可单独使用", 12,
                ReactorUiKit.COLOR_MUTED, false);
        selectionActions.addView(selectedLabel, new LinearLayout.LayoutParams(0, -1, 1f));
        useSelectedButton = ReactorUiKit.button(context, "使用", true);
        useSelectedButton.setVisibility(GONE);
        selectionActions.addView(useSelectedButton, new LinearLayout.LayoutParams(
                ReactorUiKit.dp(context, 92), -1));
        useSelectedButton.setOnClickListener(v -> useSelected());

        TextView footer = ReactorUiKit.label(context,
                "快捷栏与装备栏数据仍由游戏核心管理；装备槽目前为信息展示", 11,
                ReactorUiKit.COLOR_MUTED, false);
        page.addView(footer, new LinearLayout.LayoutParams(-1,
                ReactorUiKit.dp(context, 22)));
    }

    private void addAction(LinearLayout row, String title, Runnable action) {
        TextView button = ReactorUiKit.button(getContext(), title, false);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(0, -1, 1f);
        lp.rightMargin = ReactorUiKit.dp(getContext(), 5);
        row.addView(button, lp);
        button.setTextSize(11);
        button.setOnClickListener(v -> action.run());
    }

    private void close() {
        selectedSlot = -1;
        setVisibility(GONE);
        onClose.run();
    }

    void showInventory(boolean show) {
        setVisibility(show ? VISIBLE : GONE);
        if (show) refresh();
    }

    void refresh() {
        MainActivity.filamentInventorySlotsInto(slots);
        int[] stats = MainActivity.filamentHudStats();
        int health = stats != null && stats.length > 3 ? stats[3] : 0;
        int hunger = stats != null && stats.length > 8 ? stats[8] : 0;
        int thirst = stats != null && stats.length > 9 ? stats[9] : 0;
        statsLabel.setText("生命 " + health + "%\n饥饿 " + hunger + "%  口渴 " + thirst + "%");
        boolean slotsChanged=!Arrays.equals(slots,renderedSlots)||renderedSelection!=selectedSlot
                ||renderedDragTarget!=dragTarget;
        if(slotsChanged){
            for (int i = 0; i < slotViews.length; i++) {
                int item = slots[i * 2], count = slots[i * 2 + 1];
                String value = item > 0 && count > 0
                        ? InventoryItemCatalog.name(item) + "\n×" + count : "空";
                slotViews[i].setText(value);
                int iconId=item>0?getResources().getIdentifier(
                        InventoryItemCatalog.iconResourceName(item),"drawable",
                        getContext().getPackageName()):0;
                android.graphics.drawable.Drawable icon=iconId==0?null:
                        getResources().getDrawable(iconId,getContext().getTheme());
                slotViews[i].setCompoundDrawablesWithIntrinsicBounds(null,icon,null,null);
                slotViews[i].setCompoundDrawablePadding(ReactorUiKit.dp(getContext(),3));
                int fill = i == selectedSlot ? 0xff66502e : 0x443f4944;
                GradientDrawable cellBackground = new GradientDrawable();
                cellBackground.setColor(fill);
                cellBackground.setCornerRadius(0f);
                if (i == dragTarget && dragging) {
                    cellBackground.setStroke(ReactorUiKit.dp(getContext(), 2), Color.WHITE);
                } else if (i == selectedSlot) {
                    cellBackground.setStroke(ReactorUiKit.dp(getContext(), 1), 0xffffc45c);
                } else {
                    cellBackground.setStroke(ReactorUiKit.dp(getContext(), 1), 0x665f7069);
                }
                slotViews[i].setBackground(cellBackground);
            }
            System.arraycopy(slots,0,renderedSlots,0,slots.length);
            renderedSelection=selectedSlot;
            renderedDragTarget=dragTarget;
        }
        if (selectedSlot >= 0) {
            int item = slots[selectedSlot * 2], count = slots[selectedSlot * 2 + 1];
            selectedLabel.setText(item > 0 ? InventoryItemCatalog.name(item) + " ×" + count
                    : "当前格为空");
            useSelectedButton.setVisibility(
                    item > 0 && InventoryItemCatalog.isUsable(item) ? VISIBLE : GONE);
        } else {
            selectedLabel.setText("选择物品后点击目标格移动；可用物品可单独使用");
            useSelectedButton.setVisibility(GONE);
        }
    }


    private boolean handleSlotTouch(int slot, View sourceView, MotionEvent event) {
        int action = event.getActionMasked();
        if (action == MotionEvent.ACTION_DOWN) {
            MainActivity.filamentInventorySlotsInto(slots);
            dragSource = slot;
            dragTarget = -1;
            dragPointerId = event.getPointerId(0);
            dragDownX = event.getX(0);
            dragDownY = event.getY(0);
            int[] location = new int[2];
            sourceView.getLocationOnScreen(location);
            dragSourceScreenX = location[0];
            dragSourceScreenY = location[1];
            dragging = false;
            return true;
        }
        if (dragSource != slot || dragPointerId < 0) return true;

        int pointerIndex = event.findPointerIndex(dragPointerId);
        if (pointerIndex < 0) {
            clearDragState();
            refresh();
            return true;
        }

        if (action == MotionEvent.ACTION_MOVE) {
            float x = event.getX(pointerIndex);
            float y = event.getY(pointerIndex);
            if (!dragging) {
                float dx = x - dragDownX;
                float dy = y - dragDownY;
                if (dx * dx + dy * dy >= touchSlop * touchSlop
                        && slots[dragSource * 2] > 0) {
                    dragging = true;
                    selectedSlot = -1;
                }
            }
            if (dragging) {
                float screenX = dragSourceScreenX + x;
                float screenY = dragSourceScreenY + y;
                dragTarget = findSlotAt(screenX, screenY);
                dropZone.setVisibility(VISIBLE);
                boolean overDropZone = isOverDropZone(screenX, screenY);
                dropZone.setText(overDropZone ? "松开以丢弃物品" : "拖到此处丢弃物品");
                dropZone.setAlpha(overDropZone ? 1f : .72f);
                refresh();
            }
            return true;
        }

        if (action == MotionEvent.ACTION_UP) {
            if (dragging) {
                float screenX = dragSourceScreenX + event.getX(pointerIndex);
                float screenY = dragSourceScreenY + event.getY(pointerIndex);
                int target = findSlotAt(screenX, screenY);
                boolean drop = isOverDropZone(screenX, screenY);
                int source = dragSource;
                clearDragState();
                if (target >= 0 && target != source) {
                    boolean moved = MainActivity.filamentQueueInventoryMove(source, target);
                    toast(moved ? "物品已提交至目标格" : "无法移动：目标格或堆叠状态不允许");
                } else if (drop) {
                    boolean queued = MainActivity.filamentQueueInventoryDrop(source);
                    toast(queued ? "丢弃请求已提交" : "丢弃失败，物品保持原位");
                } else {
                    toast("未放入有效目标，物品保持原位");
                }
                dropZone.setVisibility(GONE);
                refresh();
            } else {
                int source = dragSource;
                clearDragState();
                selectSlot(source);
            }
            return true;
        }

        if (action == MotionEvent.ACTION_CANCEL) {
            clearDragState();
            refresh();
            return true;
        }
        if (action == MotionEvent.ACTION_POINTER_UP
                && event.getPointerId(event.getActionIndex()) == dragPointerId) {
            clearDragState();
            refresh();
            return true;
        }
        return true;
    }

    private boolean isOverDropZone(float screenX, float screenY) {
        if (dropZone.getVisibility() != VISIBLE) return false;
        int[] location = new int[2];
        dropZone.getLocationOnScreen(location);
        return screenX >= location[0] && screenX < location[0] + dropZone.getWidth()
                && screenY >= location[1] && screenY < location[1] + dropZone.getHeight();
    }

    private int findSlotAt(float screenX, float screenY) {
        int[] location = new int[2];
        for (int i = 0; i < slotViews.length; i++) {
            View cell = slotViews[i];
            cell.getLocationOnScreen(location);
            if (screenX >= location[0] && screenX < location[0] + cell.getWidth()
                    && screenY >= location[1] && screenY < location[1] + cell.getHeight()) {
                return i;
            }
        }
        return -1;
    }

    private void clearDragState() {
        dragSource = -1;
        dragTarget = -1;
        dragPointerId = -1;
        dragging = false;
        dropZone.setVisibility(GONE);
        dropZone.setAlpha(.82f);
    }

    private void selectSlot(int slot) {
        MainActivity.filamentInventorySlotsInto(slots);
        int item = slots[slot * 2];
        if (selectedSlot >= 0 && selectedSlot != slot) {
            boolean moved = MainActivity.filamentQueueInventoryMove(selectedSlot, slot);
            toast(moved ? "物品移动请求已提交" : "物品移动请求失败");
            selectedSlot = -1;
        } else if (selectedSlot == slot) {
            selectedSlot = -1;
        } else {
            selectedSlot = item > 0 ? slot : -1;
        }
        refresh();
    }

    private void useSelected() {
        if (selectedSlot < 0) return;
        MainActivity.filamentInventorySlotsInto(slots);
        int item = slots[selectedSlot * 2];
        if (item <= 0 || !InventoryItemCatalog.isUsable(item)) {
            toast("当前物品不能直接使用");
            selectedSlot = -1;
            refresh();
            return;
        }
        boolean used = MainActivity.filamentUseItem(item);
        toast(used ? "已使用物品" : "当前无法使用");
        if (used) selectedSlot = -1;
        refresh();
    }

    private void splitSelected() {
        if (selectedSlot < 0) {
            toast("请先选择物品堆叠");
            return;
        }
        MainActivity.filamentInventorySlotsInto(slots);
        int count = slots[selectedSlot * 2 + 1];
        int empty = -1;
        for (int i = 0; i < 24; i++) {
            if (slots[i * 2] == 0) { empty = i; break; }
        }
        boolean ok = count >= 2 && empty >= 0
                && MainActivity.filamentQueueInventorySplit(selectedSlot, empty, count / 2);
        toast(ok ? "已提交拆分一半堆叠" : "数量不足或背包已满");
        selectedSlot = -1;
        refresh();
    }

    private void craft(int recipe, String description) {
        boolean ok = MainActivity.filamentCraftRecipe(recipe);
        toast(ok ? "已提交制作：" + description : "材料不足或制作队列繁忙");
        refresh();
    }

    private void toast(String message) {
        Toast.makeText(getContext(), message, Toast.LENGTH_SHORT).show();
    }
}
