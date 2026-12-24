package com.terracore.reactor;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.os.Bundle;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.widget.FrameLayout;

/**
 * ReactorNativeFPS lobby shell.
 *
 * The layout follows familiar mobile battle-royale lobby conventions while
 * keeping all artwork, labels and interaction original to ReactorNativeFPS.
 * The background is intentionally lightweight 2D artwork; it is not presented
 * as a live Filament scene.
 */
public final class StartMenuActivity extends Activity {
    private LobbySurface surface;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().setStatusBarColor(Color.BLACK);
        getWindow().setNavigationBarColor(Color.BLACK);
        getWindow().getDecorView().setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_LAYOUT_STABLE |
            View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        surface = new LobbySurface();
        setContentView(surface);
    }

    private void enterGame() {
        startActivity(new Intent(this, MainActivity.class));
        finish();
    }

    private final class LobbySurface extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final int ink = 0xff101719;
        private final int panel = 0xd91a2425;
        private final int panelAlt = 0xe6263030;
        private final int text = 0xffedf0e8;
        private final int muted = 0xffaab5ad;
        private final int gold = 0xffe6b65f;
        private boolean settingsOpen = false;

        LobbySurface() {
            super(StartMenuActivity.this);
            setLayerType(View.LAYER_TYPE_HARDWARE, null);
            setFocusable(true);
        }

        private void fill(Canvas c, float l, float t, float r, float b, int color) {
            p.setShader(null); p.setStyle(Paint.Style.FILL); p.setColor(color);
            c.drawRect(l, t, r, b, p);
        }

        private void stroke(Canvas c, float l, float t, float r, float b, int color, float width) {
            p.setShader(null); p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(width);
            p.setColor(color); c.drawRect(l, t, r, b, p); p.setStyle(Paint.Style.FILL);
        }

        private void label(Canvas c, String value, float x, float y, float size,
                           int color, boolean bold) {
            p.setShader(null); p.setStyle(Paint.Style.FILL); p.setColor(color);
            p.setTypeface(Typeface.create("sans-serif-condensed",
                bold ? Typeface.BOLD : Typeface.NORMAL));
            p.setTextSize(size); p.setTextAlign(Paint.Align.LEFT);
            c.drawText(value, x, y, p);
        }

        private void centered(Canvas c, String value, float x, float y, float size,
                              int color, boolean bold) {
            p.setShader(null); p.setStyle(Paint.Style.FILL); p.setColor(color);
            p.setTypeface(Typeface.create("sans-serif-condensed",
                bold ? Typeface.BOLD : Typeface.NORMAL));
            p.setTextSize(size); p.setTextAlign(Paint.Align.CENTER);
            c.drawText(value, x, y, p);
            p.setTextAlign(Paint.Align.LEFT);
        }

        private void button(Canvas c, String value, float l, float t, float r, float b,
                            boolean primary, float unit) {
            fill(c, l, t, r, b, primary ? 0xffd6a34f : 0xe5222c2c);
            stroke(c, l, t, r, b, primary ? 0xffffd88d : 0xff65736b, unit * .012f);
            centered(c, value, (l+r)*.5f, (t+b)*.5f + unit*.065f,
                unit*.22f, primary ? 0xff17201d : text, true);
        }

        private void backdrop(Canvas c, float w, float h) {
            p.setShader(new LinearGradient(0, 0, 0, h,
                new int[]{0xff263d42,0xff52645b,0xff26362f,0xff101a19},
                new float[]{0f,.43f,.72f,1f}, Shader.TileMode.CLAMP));
            c.drawRect(0,0,w,h,p); p.setShader(null);

            // Distant mountain silhouettes.
            Path ridge = new Path();
            ridge.moveTo(0,h*.59f); ridge.lineTo(w*.12f,h*.37f);
            ridge.lineTo(w*.22f,h*.48f); ridge.lineTo(w*.39f,h*.29f);
            ridge.lineTo(w*.53f,h*.49f); ridge.lineTo(w*.69f,h*.34f);
            ridge.lineTo(w*.82f,h*.47f); ridge.lineTo(w,h*.31f);
            ridge.lineTo(w,h); ridge.lineTo(0,h); ridge.close();
            fill(c,0,h*.3f,w,h,0x00000000);
            p.setColor(0xff354a43); c.drawPath(ridge,p);

            // Forest line and low-contrast camp structures.
            p.setColor(0xff1b302b);
            for(int i=0;i<22;i++) {
                float x=w*(i/22f), base=h*(.70f+(i%3)*.018f);
                float tw=w*.018f, th=h*(.10f+(i%4)*.025f);
                Path tree=new Path(); tree.moveTo(x,base-th);
                tree.lineTo(x-tw,base); tree.lineTo(x+tw,base); tree.close();
                c.drawPath(tree,p);
            }
            fill(c,w*.48f,h*.61f,w*.66f,h*.78f,0xff24332e);
            fill(c,w*.50f,h*.55f,w*.64f,h*.62f,0xff35443b);
            Path roof=new Path(); roof.moveTo(w*.47f,h*.56f);
            roof.lineTo(w*.57f,h*.48f); roof.lineTo(w*.67f,h*.56f); roof.close();
            p.setColor(0xff1a2926); c.drawPath(roof,p);
            fill(c,w*.565f,h*.65f,w*.59f,h*.78f,0xff111a18);

            // Ground haze and edge vignette.
            p.setShader(new LinearGradient(0,h*.55f,0,h,
                0x003d5146,0xc90b1211,Shader.TileMode.CLAMP));
            c.drawRect(0,h*.55f,w,h,p); p.setShader(null);
            p.setShader(new LinearGradient(0,0,w*.30f,0,0xd90b1214,0x000b1214,
                Shader.TileMode.CLAMP));
            c.drawRect(0,0,w*.32f,h,p); p.setShader(null);
            p.setShader(new LinearGradient(w,0,w*.72f,0,0xd90b1214,0x000b1214,
                Shader.TileMode.CLAMP));
            c.drawRect(w*.68f,0,w,h,p); p.setShader(null);
        }

        private void topBar(Canvas c,float w,float h,float u) {
            fill(c,0,0,w,h*.145f,0xd90c1416);
            fill(c,w*.025f,h*.035f,w*.027f,h*.115f,gold);
            label(c,"REACTOR",w*.045f,h*.082f,u*.36f,text,true);
            label(c,"NATIVE SURVIVAL",w*.047f,h*.119f,u*.105f,muted,false);

            float x=w*.69f;
            fill(c,x,h*.035f,w*.84f,h*.115f,0xa51a2525);
            stroke(c,x,h*.035f,w*.84f,h*.115f,0x886f7c72,1f);
            label(c,"LOCAL PROFILE",x+u*.12f,h*.071f,u*.115f,text,true);
            label(c,"OFFLINE  /  GUEST",x+u*.12f,h*.105f,u*.085f,muted,false);
            fill(c,w*.855f,h*.035f,w*.975f,h*.115f,0xa51a2525);
            stroke(c,w*.855f,h*.035f,w*.975f,h*.115f,0x886f7c72,1f);
            centered(c,"SETTINGS",w*.915f,h*.084f,u*.12f,text,true);
        }

        private void navigation(Canvas c,float w,float h,float u) {
            String[] items={"大厅","角色","仓库","制作","设置"};
            float top=h*.235f, left=w*.025f, right=w*.175f, row=h*.092f;
            for(int i=0;i<items.length;i++) {
                float y=top+i*row;
                boolean selected=(i==0&&!settingsOpen)||(i==4&&settingsOpen);
                fill(c,left,y,right,y+row*.78f,selected?0xe0b7833f:0xb9162222);
                if(selected) fill(c,left,y,left+u*.035f,y+row*.78f,0xffffd27b);
                stroke(c,left,y,right,y+row*.78f,0x665f7067,1f);
                label(c,items[i],left+u*.16f,y+row*.49f,u*.19f,
                    selected?0xff17201c:text,true);
            }
        }

        private void lobby(Canvas c,float w,float h,float u) {
            // Right-side account and environment information.
            float l=w*.735f, r=w*.975f;
            fill(c,l,h*.20f,r,h*.49f,panel);
            stroke(c,l,h*.20f,r,h*.49f,0x776e7b70,1f);
            label(c,"生存区域",l+u*.16f,h*.255f,u*.20f,gold,true);
            label(c,"森林边境",l+u*.16f,h*.315f,u*.30f,text,true);
            label(c,"开放世界  /  本地单人",l+u*.16f,h*.365f,u*.13f,muted,false);
            fill(c,l+u*.16f,h*.405f,r-u*.16f,h*.408f,0x886b796f);
            label(c,"探索 · 采集 · 建造 · 生存",l+u*.16f,h*.455f,u*.13f,text,false);

            // Bottom mode strip and primary action.
            fill(c,w*.205f,h*.80f,w*.975f,h*.965f,0xe10d1718);
            stroke(c,w*.205f,h*.80f,w*.975f,h*.965f,0x886f7b70,1f);
            label(c,"游戏模式",w*.235f,h*.855f,u*.15f,muted,true);
            fill(c,w*.235f,h*.875f,w*.465f,h*.945f,0xff293735);
            stroke(c,w*.235f,h*.875f,w*.465f,h*.945f,gold,1.2f);
            label(c,"单人世界",w*.255f,h*.918f,u*.20f,text,true);
            label(c,"本地存档",w*.255f,h*.941f,u*.10f,muted,false);
            button(c,"开始游戏",w*.73f,h*.865f,w*.95f,h*.95f,true,u);
            label(c,"版本 / DEVELOPMENT BUILD",w*.025f,h*.965f,u*.085f,0xff89968f,false);
        }

        private void settings(Canvas c,float w,float h,float u) {
            float l=w*.23f,r=w*.93f;
            fill(c,l,h*.20f,r,h*.83f,0xe10e1819);
            stroke(c,l,h*.20f,r,h*.83f,0xff69766d,1f);
            label(c,"系统设置",l+u*.22f,h*.285f,u*.34f,text,true);
            label(c,"启动器设置入口已建立；完整图形、音频和灵敏度选项需连接现有设置模块。",l+u*.22f,h*.38f,u*.15f,muted,false);
            button(c,"返回大厅",l+u*.22f,h*.68f,l+u*1.65f,h*.77f,true,u);
        }

        @Override protected void onDraw(Canvas c) {
            super.onDraw(c);
            float w=getWidth(),h=getHeight(),u=Math.min(w/16f,h/9f);
            backdrop(c,w,h);
            topBar(c,w,h,u);
            navigation(c,w,h,u);
            if(settingsOpen) settings(c,w,h,u); else lobby(c,w,h,u);
        }

        @Override public boolean onTouchEvent(MotionEvent e) {
            if(e.getAction()!=MotionEvent.ACTION_UP) return true;
            float x=e.getX(),y=e.getY(),w=getWidth(),h=getHeight();
            if(settingsOpen) {
                settingsOpen=false;
            } else if(y<h*.15f && x>w*.85f) {
                settingsOpen=true;
            } else if(x<w*.19f && y>h*.235f && y<h*.235f+h*.092f*5f) {
                int item=(int)((y-h*.235f)/(h*.092f));
                if(item==4) settingsOpen=true;
            } else if(x>w*.70f && y>h*.85f) {
                enterGame();
                return true;
            }
            invalidate();
            return true;
        }
    }
}
