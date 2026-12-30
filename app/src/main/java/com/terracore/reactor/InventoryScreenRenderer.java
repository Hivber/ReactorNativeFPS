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

    void draw(Canvas c,float w,float h,int health,int stone,int iron,int coal,int wood,int mag,int reserve,int hunger,int thirst,int food,int water,int[] inventorySlotData,int selectedInventorySlot,boolean inventoryDragging,int inventoryDragSource,int inventoryDragTarget,float inventoryPointerX,float inventoryPointerY,ItemGlyphDrawer glyphDrawer,Runnable requestNextFrame){
        viewHeight=h;
         void draw(Canvas c,float w,float h,int health,int stone,int iron,int coal,int wood,int mag,int reserve,int hunger,int thirst,int food,int water,int[] inventorySlotData,int selectedInventorySlot,boolean inventoryDragging,int inventoryDragSource,int inventoryDragTarget,float inventoryPointerX,float inventoryPointerY,ItemGlyphDrawer glyphDrawer,Runnable requestNextFrame){
           p.setStyle(Paint.Style.FILL);p.setShader(null);p.setColor(0x68030a0d);c.drawRect(0,0,w,h,p);
           float l=w*.035f,t=h*.045f,r=w*.965f,b=h*.955f,rad=h*.018f;
           inventoryBox(c,l,t,r,b,rad,0x8f1a2020,false);inventoryBox(c,l,t,r,b,rad,0x99a8b6ad,true);
           inventoryText(c,"物资与装备",l+w*.022f,t+h*.052f,h*.034f,0xffedf2ed,true,Paint.Align.LEFT);
           inventoryText(c,"生存装备  /  背包",l+w*.022f,t+h*.082f,h*.018f,0xff9eaea5,false,Paint.Align.LEFT);
           float closeL=r-w*.095f,closeT=t+h*.018f,closeR=r-w*.018f,closeB=t+h*.078f;
           inventoryBox(c,closeL,closeT,closeR,closeB,h*.012f,0x553b4945,false);
           inventoryText(c,"关闭  ×",(closeL+closeR)*.5f,closeT+h*.041f,h*.021f,0xffe4eae5,true,Paint.Align.CENTER);
           float ropeL=r-w*.645f,ropeR=r-w*.552f;
           inventoryBox(c,ropeL,closeT,ropeR,closeB,h*.012f,0x66516b5c,false);
           inventoryBox(c,ropeL,closeT,ropeR,closeB,h*.012f,0xff8ca996,true);
           inventoryText(c,"制作绳索",(ropeL+ropeR)*.5f,closeT+h*.041f,h*.018f,0xffe4eee6,true,Paint.Align.CENTER);
           float bandageL=r-w*.535f,bandageR=r-w*.442f;
           inventoryBox(c,bandageL,closeT,bandageR,closeB,h*.012f,0x66516b5c,false);
           inventoryBox(c,bandageL,closeT,bandageR,closeB,h*.012f,0xff8ca996,true);
           inventoryText(c,"制作绷带",(bandageL+bandageR)*.5f,closeT+h*.041f,h*.018f,0xffe4eee6,true,Paint.Align.CENTER);
           float medkitL=r-w*.425f,medkitR=r-w*.332f;
           inventoryBox(c,medkitL,closeT,medkitR,closeB,h*.012f,0x66516b5c,false);
           inventoryBox(c,medkitL,closeT,medkitR,closeB,h*.012f,0xff8ca996,true);
           inventoryText(c,"制作急救包",(medkitL+medkitR)*.5f,closeT+h*.041f,h*.017f,0xffe4eee6,true,Paint.Align.CENTER);
           float craftL=r-w*.205f,craftR=r-w*.112f;
           inventoryBox(c,craftL,closeT,craftR,closeB,h*.012f,0x66516b5c,false);
           inventoryBox(c,craftL,closeT,craftR,closeB,h*.012f,0xff8ca996,true);
           inventoryText(c,"制作弹药",(craftL+craftR)*.5f,closeT+h*.041f,h*.019f,0xffe4eee6,true,Paint.Align.CENTER);
           float splitL=r-w*.315f,splitR=r-w*.222f;
           inventoryBox(c,splitL,closeT,splitR,closeB,h*.012f,0x66516b5c,false);
           inventoryBox(c,splitL,closeT,splitR,closeB,h*.012f,0xff8ca996,true);
           inventoryText(c,"拆分堆叠",(splitL+splitR)*.5f,closeT+h*.041f,h*.019f,0xffe4eee6,true,Paint.Align.CENTER);
           p.setColor(0x557d9187);p.setStrokeWidth(1.4f);c.drawLine(l+w*.018f,t+h*.105f,r-w*.018f,t+h*.105f,p);
           float bodyTop=t+h*.125f,bodyBottom=b-h*.145f;
           float charL=l+w*.018f,charR=l+w*.405f,invL=l+w*.425f,invR=r-w*.018f;
           inventoryBox(c,charL,bodyTop,charR,bodyBottom,h*.012f,0x33394340,false);
           inventoryText(c,"装备",charL+w*.014f,bodyTop+h*.042f,h*.024f,0xffe1e9e3,true,Paint.Align.LEFT);
           inventoryText(c,"空槽位可用于后续装备",charL+w*.014f,bodyTop+h*.069f,h*.016f,0xffaebbb3,false,Paint.Align.LEFT);
           String[] gear={"头部","胸部","腿部","石镐","石斧","背包"};
           for(int i=0;i<gear.length;i++){
            int col=i%2,row=i/2;
            float gx=charL+w*(.014f+col*.188f),gy=bodyTop+h*(.18f+row*.14f);
            float gw=w*.176f,gh=h*.095f;
            inventoryBox(c,gx,gy,gx+gw,gy+gh,h*.009f,0x443f4944,false);
            inventoryBox(c,gx,gy,gx+gw,gy+gh,h*.009f,0x667f9187,true);
            inventoryText(c,gear[i],gx+gw*.5f,gy+gh*.60f,h*.018f,0xffd4ddd7,false,Paint.Align.CENTER);
           }
           int safeHealth=Math.max(0,Math.min(100,health));
           inventoryText(c,"生命状态",charL+w*.014f,bodyBottom-h*.072f,h*.017f,0xff9eaea5,false,Paint.Align.LEFT);
           inventoryText(c,"饥饿 "+hunger+"%   口渴 "+thirst+"%",charL+w*.014f,bodyBottom-h*.095f,h*.017f,0xffd7e2da,false,Paint.Align.LEFT);
           inventoryBox(c,charL+w*.014f,bodyBottom-h*.056f,charR-w*.014f,bodyBottom-h*.040f,h*.006f,0xff34443e,false);
           float healthWidth=(charR-charL-w*.028f)*(safeHealth/100f);
           if(healthWidth>0)inventoryBox(c,charL+w*.014f,bodyBottom-h*.056f,charL+w*.014f+healthWidth,bodyBottom-h*.040f,h*.006f,0xff79b98d,false);
           inventoryText(c,safeHealth+"%",charR-w*.014f,bodyBottom-h*.064f,h*.017f,0xffd7e2da,true,Paint.Align.RIGHT);
           p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(Math.max(2f,w*.0017f));p.setColor(0x997ea98b);
           c.drawLine(charL+w*.392f,bodyTop+h*.02f,charL+w*.392f,bodyBottom-h*.02f,p);p.setStyle(Paint.Style.FILL);
           inventoryBox(c,invL,bodyTop,invR,bodyBottom,h*.012f,0x55303c39,false);
           inventoryText(c,"背包物品",invL+w*.014f,bodyTop+h*.042f,h*.024f,0xffe1e9e3,true,Paint.Align.LEFT);
           inventoryText(c,"弹匣 "+mag+"  /  备用 "+reserve,invR-w*.014f,bodyTop+h*.040f,h*.016f,0xff91a39a,false,Paint.Align.RIGHT);
           float gridL=invL+w*.014f,gridR=invR-w*.014f,gridTop=bodyTop+h*.075f;
           float gap=w*.006f,cellW=(gridR-gridL-gap*5)/6f,cellH=(bodyBottom-gridTop-h*.018f-gap*3)/4f;
           for(int i=0;i<24;i++){
            int row=i/6,col=i%6;float x=gridL+col*(cellW+gap),y=gridTop+row*(cellH+gap);
            boolean selected=i==selectedInventorySlot;
            boolean dragTarget=inventoryDragging&&i==inventoryDragTarget&&i!=inventoryDragSource;
            int fill=dragTarget?0x995b8067:(selected?0x99536c60:0x443f4944);
            int outline=dragTarget?0xfff0f4ef:(selected?0xffb4d0b9:0x667d8b82);
            inventoryBox(c,x,y,x+cellW,y+cellH,h*.008f,fill,false);
            inventoryBox(c,x,y,x+cellW,y+cellH,h*.008f,outline,true);
            int item=inventorySlotData[i*2],count=inventorySlotData[i*2+1];
            if(item>0&&count>0&&!(inventoryDragging&&i==inventoryDragSource)){
             String itemName=InventoryItemCatalog.name(item);
             glyphDrawer.draw(c,x+cellW*.5f,y+cellH*.43f,Math.min(cellW,cellH)*.48f,item);
             inventoryText(c,itemName,x+cellW*.5f,y+cellH*.79f,h*.0155f,0xffd5dfd8,false,Paint.Align.CENTER);
             inventoryText(c,String.valueOf(count),x+cellW*.91f,y+cellH*.94f,h*.016f,0xfff0d49b,true,Paint.Align.RIGHT);
            }
           }
           float qy=b-h*.125f,qx=charL;
           inventoryText(c,"快捷栏",qx,qy-h*.018f,h*.018f,0xffc9d8cd,true,Paint.Align.LEFT);
           float qw=w*.047f,qgap=w*.009f,qh=h*.075f;
           for(int i=0;i<6;i++){
            float x=qx+i*(qw+qgap);
            inventoryBox(c,x,qy,x+qw,qy+qh,h*.009f,0x443b4640,false);
            inventoryBox(c,x,qy,x+qw,qy+qh,h*.009f,0x66849388,true);
            inventoryText(c,String.valueOf(i+1),x+qw*.5f,qy+qh*.76f,h*.018f,0xffdce6df,true,Paint.Align.CENTER);
           }
           if(inventoryDragging&&inventoryDragSource>=0){
            int dragItem=inventorySlotData[inventoryDragSource*2],dragCount=inventorySlotData[inventoryDragSource*2+1];
            if(dragItem>0&&dragCount>0){
             float half=Math.min(cellW,cellH)*.48f;
             inventoryBox(c,inventoryPointerX-half,inventoryPointerY-half,inventoryPointerX+half,inventoryPointerY+half,h*.006f,0xdd17221d,false);
             inventoryBox(c,inventoryPointerX-half,inventoryPointerY-half,inventoryPointerX+half,inventoryPointerY+half,h*.006f,0xfff0f4ef,true);
             glyphDrawer.draw(c,inventoryPointerX,inventoryPointerY,Math.min(cellW,cellH)*.48f,dragItem);
             inventoryText(c,String.valueOf(dragCount),inventoryPointerX+half*.82f,inventoryPointerY+half*.9f,h*.016f,0xfff0d49b,true,Paint.Align.RIGHT);
             requestNextFrame.run();
            }
           }
           int selectedItem=selectedInventorySlot>=0?inventorySlotData[selectedInventorySlot*2]:0;
           int selectedCount=selectedInventorySlot>=0?inventorySlotData[selectedInventorySlot*2+1]:0;
           String selectedName=InventoryItemCatalog.name(selectedItem);
           inventoryText(c,selectedInventorySlot>=0?selectedName+"  ×"+selectedCount:"按住物品并拖动至目标格，可移动、合并或交换",invL,b-h*.055f,h*.018f,0xffb7c5bc,false,Paint.Align.LEFT);
          }
        
    }

    private void inventoryBox(Canvas c,float l,float t,float r,float b,float radius,int color,boolean stroke){
        GameUiTheme.rect(c,p,l,t,r,b,color,stroke,stroke?Math.max(1.2f,viewHeight*.0018f):1f);
    }

    private void inventoryText(Canvas c,String value,float x,float y,float size,int color,boolean bold,Paint.Align align){
        GameUiTheme.text(c,p,value,x,y,size,color,bold,align);
    }
}
