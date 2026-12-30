package com.terracore.reactor;

import android.graphics.Canvas;
import android.graphics.Paint;

/** Rendering-only inventory surface. Input and native inventory commands remain owned by HudView. */
final class InventoryScreenRenderer {
    interface ItemGlyphDrawer {
        void draw(Canvas canvas, float cx, float cy, float size, int itemId);
    }

    private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
    private float viewHeight;

    void draw(Canvas c,float w,float h,int health,int stone,int iron,int coal,int wood,int mag,int reserve,int hunger,int thirst,int food,int water,int[] inventorySlotData,int selectedInventorySlot,boolean inventoryDragging,int inventoryDragSource,int inventoryDragTarget,float inventoryPointerX,float inventoryPointerY,ItemGlyphDrawer glyphDrawer,Runnable requestNextFrame) {
        viewHeight = h;

   inventoryRenderer.draw(c,w,h,health,stone,iron,coal,wood,mag,reserve,hunger,thirst,food,water,
    inventorySlotData,selectedInventorySlot,inventoryDragging,inventoryDragSource,inventoryDragTarget,
    inventoryPointerX,inventoryPointerY,this::drawItemGlyph,this::postInvalidateOnAnimation);
    }

    private void inventoryBox(Canvas c,float l,float t,float r,float b,float radius,int color,boolean stroke) {
        GameUiTheme.rect(c,p,l,t,r,b,color,stroke,stroke?Math.max(1.2f,viewHeight*.0018f):1f);
    }

    private void inventoryText(Canvas c,String value,float x,float y,float size,int color,boolean bold,Paint.Align align) {
        GameUiTheme.text(c,p,value,x,y,size,color,bold,align);
    }
}
