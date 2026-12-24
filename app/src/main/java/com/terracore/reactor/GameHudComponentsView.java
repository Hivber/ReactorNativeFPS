package com.terracore.reactor;

import android.content.Context;
import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;
import android.view.Gravity;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.TextView;

import com.terracore.reactor.ui.ReactorUiKit;

import java.util.Locale;

/**
 * Passive native component layer for the gameplay HUD.
 * It intentionally does not consume touch events: HudView remains the single
 * multi-touch input router, preserving simultaneous movement/aim/fire behavior.
 */
final class GameHudComponentsView extends FrameLayout {
    private final TextView status, compass, build, management, perspective;
    private final TextView foundation, wall, rotate, place, cancel;
    private final TextView leftFire, fire, aim, jump, crouch, prone, reload, inventory;
    private final TextView[] weaponSlots = new TextView[3];
    private final TextView weaponName, ammo, interaction, pickup, deathTitle, deathSubtitle;
    private final View deathShade, joystick, joystickKnob;
    private final ProgressBar healthBar, hungerBar, thirstBar, durability;
    private final TextView durabilityText;
    private final View targetPanel;

    GameHudComponentsView(Context context) {
        super(context);
        setClickable(false);
        setFocusable(false);
        setClipChildren(false);
        setClipToPadding(false);

        status = addLabel("生命 100%\n饥饿 100%\n口渴 100%", .035f,.035f,.245f,.205f,0x80202a30,13,true);
        healthBar = addBar(0xff80cba0);
        hungerBar = addBar(0xffd9b36a);
        thirstBar = addBar(0xff78bed3);
        compass = addLabel("N     NE     E     SE     S     SW     W     NW",.32f,.018f,.68f,.09f,0x6610181b,13,true);
        build = addLabel("建造",.405f,.095f,.535f,.165f,0xb9222c2c,13,true);
        management = addLabel("单机管理",.555f,.095f,.695f,.165f,0xb9222c2c,13,true);
        perspective = addLabel("第一人称",.815f,.075f,.985f,.165f,0xb9222c2c,13,true);
        foundation = addLabel("石地基",.35f,.185f,.47f,.255f,0xb9222c2c,12,true);
        wall = addLabel("石墙",.48f,.185f,.60f,.255f,0xb9222c2c,12,true);
        rotate = addLabel("旋转",.61f,.185f,.72f,.255f,0xb9222c2c,12,true);
        place = addLabel("确认放置",.405f,.265f,.50f,.325f,0xb9775930,11,true);
        cancel = addLabel("取消选择",.505f,.265f,.60f,.325f,0xb9222c2c,11,true);

        joystick = addShape(.093f,.668f,.207f,.872f,0x63202b33,true);
        joystickKnob = addShape(.126f,.728f,.174f,.812f,0x805b747d,true);
        leftFire = addLabel("开火",.062f,.519f,.108f,.601f,0x80202a31,13,true);
        fire = addLabel("开火",.862f,.632f,.938f,.768f,0x9b202a31,15,true);
        aim = addLabel("瞄准",.751f,.638f,.809f,.742f,0x80202a31,12,true);
        jump = addLabel("跳跃",.881f,.804f,.939f,.906f,0x80202a31,11,true);
        crouch = addLabel("蹲下",.781f,.849f,.839f,.951f,0x80202a31,11,true);
        prone = addLabel("卧倒",.671f,.849f,.729f,.951f,0x80202a31,11,true);
        reload = addLabel("换弹",.474f,.724f,.566f,.816f,0x80202a31,11,true);
        inventory = addLabel("背包",.272f,.043f,.308f,.107f,0x80202a31,11,true);

        for (int i=0;i<3;i++) {
            float left=.355f+i*.10f;
            weaponSlots[i]=addLabel(i==0?"AK-47":i==1?"石镐":"石斧",
                    left,.875f,left+.09f,.985f,0x70202a30,12,true);
        }
        addLabel("＋",.485f,.47f,.515f,.53f,0x0010181b,22,true);\n        weaponName=addLabel("自动步枪",.65f,.825f,.79f,.875f,0x0010181b,12,true);
        ammo=addLabel("30 / 90",.38f,.825f,.48f,.875f,0x0010181b,12,true);

        interaction=addLabel("打开",.555f,.52f,.68f,.59f,0x99535b60,12,true);
        pickup=addLabel("",.40f,.79f,.60f,.845f,0x99202a30,12,true);
        targetPanel=addShape(.44f,.555f,.56f,.575f,0x99070b0d,false);
        durability=addBar(0xffd6ad62);
        durabilityText=addLabel("",.40f,.52f,.60f,.555f,0x0010181b,10,true);

        deathShade=addShape(0f,0f,1f,1f,0xb9000000,false);
        deathTitle=addLabel("你已死亡",.20f,.38f,.80f,.54f,0xe20d1416,26,true);
        deathSubtitle=addLabel("生命值已归零，本次生存结束",.20f,.50f,.80f,.62f,0x0010181b,14,false);
        setVisibility(VISIBLE);
        setInitialVisibility();
    }

    private void setInitialVisibility() {
        foundation.setVisibility(GONE); wall.setVisibility(GONE); rotate.setVisibility(GONE);
        place.setVisibility(GONE); cancel.setVisibility(GONE);
        interaction.setVisibility(GONE); targetPanel.setVisibility(GONE);
        durability.setVisibility(GONE); durabilityText.setVisibility(GONE);
        pickup.setVisibility(GONE); deathShade.setVisibility(GONE);
        deathTitle.setVisibility(GONE); deathSubtitle.setVisibility(GONE);
    }

    private GradientDrawable background(int color, boolean oval) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(color);
        d.setShape(oval ? GradientDrawable.OVAL : GradientDrawable.RECTANGLE);
        d.setCornerRadius(0f);
        if (!oval && (color >>> 24) != 0) d.setStroke(ReactorUiKit.dp(getContext(),1),0x668f9da3);
        return d;
    }

    private TextView addLabel(String text,float l,float t,float r,float b,int color,
                              float size,boolean bold) {
        TextView view=ReactorUiKit.label(getContext(),text,size,Color.WHITE,bold);
        view.setGravity(Gravity.CENTER);
        view.setBackground(background(color,false));
        view.setClickable(false);view.setFocusable(false);
        addView(view);
        position(view,l,t,r,b);
        return view;
    }

    private View addShape(float l,float t,float r,float b,int color,boolean oval) {
        View view=new View(getContext());
        view.setBackground(background(color,oval));
        view.setClickable(false);view.setFocusable(false);
        addView(view);position(view,l,t,r,b);return view;
    }

    private ProgressBar addBar(int tint) {
        ProgressBar bar=new ProgressBar(getContext(),null,android.R.attr.progressBarStyleHorizontal);
        bar.setMax(100);bar.setProgress(100);
        bar.setProgressTintList(android.content.res.ColorStateList.valueOf(tint));
        bar.setProgressBackgroundTintList(android.content.res.ColorStateList.valueOf(0x663c484e));
        bar.setClickable(false);bar.setFocusable(false);
        addView(bar);return bar;
    }

    private void position(View view,float l,float t,float r,float b) {
        FrameLayout.LayoutParams lp=new FrameLayout.LayoutParams(1,1);
        view.setLayoutParams(lp);
        view.setTag(new float[]{l,t,r,b});
    }

    @Override protected void onSizeChanged(int w,int h,int oldw,int oldh) {
        super.onSizeChanged(w,h,oldw,oldh);
        for(int i=0;i<getChildCount();i++){
            View child=getChildAt(i);Object tag=child.getTag();
            if(!(tag instanceof float[]))continue;
            float[] p=(float[])tag;
            FrameLayout.LayoutParams lp=(FrameLayout.LayoutParams)child.getLayoutParams();
            lp.width=Math.max(1,Math.round(w*(p[2]-p[0])));
            lp.height=Math.max(1,Math.round(h*(p[3]-p[1])));
            lp.leftMargin=Math.round(w*p[0]);lp.topMargin=Math.round(h*p[1]);
            child.setLayoutParams(lp);
        }
        // Fine health bars sit within the left survival plate.
        positionBar(healthBar,.085f,.078f,.225f,.086f);
        positionBar(hungerBar,.085f,.133f,.225f,.141f);
        positionBar(thirstBar,.085f,.188f,.225f,.196f);
        positionBar(durability,.445f,.565f,.555f,.575f);
    }

    private void positionBar(View view,float l,float t,float r,float b) {
        FrameLayout.LayoutParams lp=(FrameLayout.LayoutParams)view.getLayoutParams();
        lp.width=Math.max(1,Math.round(getWidth()*(r-l)));
        lp.height=Math.max(2,Math.round(getHeight()*(b-t)));
        lp.leftMargin=Math.round(getWidth()*l);lp.topMargin=Math.round(getHeight()*t);
        view.setLayoutParams(lp);
    }

    void update(int[] stats,float heading,boolean building,boolean managementOpen,
                boolean thirdPerson,boolean dead,boolean target,boolean container,
                int targetModel,float targetHealth,float targetMax,String pickupText,
                boolean reloading,int selectedTool,float stickX,float stickY,boolean stickActive) {
        if(stats==null||stats.length<14)return;
        int health=clamp(stats[3]),hunger=clamp(stats[8]),thirst=clamp(stats[9]);
        status.setText("生命  "+health+"%\n饥饿  "+hunger+"%\n口渴  "+thirst+"%");
        healthBar.setProgress(health);hungerBar.setProgress(hunger);thirstBar.setProgress(thirst);
        compass.setText(String.format(Locale.US,"◀   %03.0f°   ▶",heading));
        build.setText(building?"退出建造":"建造");
        management.setText(managementOpen?"关闭管理":"单机管理");
        perspective.setText(thirdPerson?"第三人称":"第一人称");
        foundation.setVisibility(building?VISIBLE:GONE);
        wall.setVisibility(building?VISIBLE:GONE);
        rotate.setVisibility(building?VISIBLE:GONE);
        place.setVisibility(building?VISIBLE:GONE);
        cancel.setVisibility(building?VISIBLE:GONE);
        for(int i=0;i<3;i++){
            boolean selected=selectedTool==(i==0?2:i==1?0:1);
            weaponSlots[i].setBackground(background(selected?0x9b75552b:0x70202a30,false));
        }
        ammo.setText(stats[0]+" / "+stats[1]+(reloading?"  换弹中":""));
        weaponName.setText(selectedTool==2?"自动步枪":selectedTool==1?"石斧":"石镐");
        boolean showTarget=target&&!dead&&(targetModel==21||targetModel==22);
        durabilityText.setVisibility(showTarget?VISIBLE:GONE);
        durability.setVisibility(showTarget?VISIBLE:GONE);
        if(showTarget){
            durabilityText.setText(String.format(Locale.US,"耐久 %.0f / %.0f",targetHealth,targetMax));
            durability.setProgress(targetMax>0?clamp(Math.round(targetHealth*100f/targetMax)):0);
        }
        float sx=stickActive?stickX/Math.max(1f,getWidth()):.15f;
        float sy=stickActive?stickY/Math.max(1f,getHeight()):.77f;
        placeNow(joystickKnob,sx-.045f,sy-.045f,sx+.045f,sy+.045f);
        interaction.setVisibility(container&&!dead?VISIBLE:GONE);
        interaction.setText(targetModel==20?"拾取":"打开");
        pickup.setText(pickupText==null?"":pickupText);
        pickup.setVisibility(pickupText==null||pickupText.isEmpty()?GONE:VISIBLE);
        deathShade.setVisibility(dead?VISIBLE:GONE);
        deathTitle.setVisibility(dead?VISIBLE:GONE);
        deathSubtitle.setVisibility(dead?VISIBLE:GONE);
    }

    private void placeNow(View view,float l,float t,float r,float b){
        FrameLayout.LayoutParams lp=(FrameLayout.LayoutParams)view.getLayoutParams();
        lp.width=Math.max(1,Math.round(getWidth()*(r-l)));lp.height=Math.max(1,Math.round(getHeight()*(b-t)));
        lp.leftMargin=Math.round(getWidth()*l);lp.topMargin=Math.round(getHeight()*t);view.setLayoutParams(lp);
    }

    private int clamp(int v){return Math.max(0,Math.min(100,v));}
}
