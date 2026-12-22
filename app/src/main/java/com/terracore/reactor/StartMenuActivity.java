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
import android.widget.TextView;

/**
 * Lightweight native start flow. The renderer is deliberately not created until
 * the player chooses to enter the world.
 */
public final class StartMenuActivity extends Activity {
    private MenuSurface surface;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().setStatusBarColor(Color.BLACK);
        getWindow().setNavigationBarColor(Color.BLACK);
        getWindow().getDecorView().setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_LAYOUT_STABLE |
            View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        surface = new MenuSurface();
        setContentView(surface);
    }

    private void enterGame() {
        startActivity(new Intent(this, MainActivity.class));
        finish();
    }

    private final class MenuSurface extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final int amber = Color.rgb(218, 166, 91);
        private int page = 0; // 0 login, 1 home, 2 settings
        private long startedAt = System.currentTimeMillis();

        MenuSurface() { super(StartMenuActivity.this); setLayerType(View.LAYER_TYPE_SOFTWARE, null); }

        private void text(Canvas c, String s, float x, float y, float size, int color, boolean bold) {
            p.setShader(null); p.setStyle(Paint.Style.FILL); p.setColor(color);
            p.setTextSize(size); p.setTypeface(Typeface.create("sans-serif-condensed",
                bold ? Typeface.BOLD : Typeface.NORMAL)); p.setTextAlign(Paint.Align.LEFT);
            c.drawText(s, x, y, p);
        }

        private void line(Canvas c, float x1, float y1, float x2, float y2, int color, float width) {
            p.setShader(null); p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(width);
            p.setColor(color); c.drawLine(x1, y1, x2, y2, p); p.setStyle(Paint.Style.FILL);
        }

        private void panel(Canvas c, float l, float t, float r, float b, int fill, int stroke) {
            p.setShader(null); p.setStyle(Paint.Style.FILL); p.setColor(fill);
            c.drawRoundRect(l, t, r, b, 5, 5, p);
            p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(1.3f); p.setColor(stroke);
            c.drawRoundRect(l, t, r, b, 5, 5, p); p.setStyle(Paint.Style.FILL);
        }

        private void button(Canvas c, String label, float l, float t, float r, float b, boolean primary) {
            int fill = primary ? 0xffb98545 : 0xc51b292a;
            int edge = primary ? 0xffffd18a : 0xff64756e;
            panel(c, l, t, r, b, fill, edge);
            p.setShader(null); p.setColor(primary ? 0xff171d1b : 0xffe4e8df);
            p.setTextSize((b-t)*.36f); p.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
            p.setTextAlign(Paint.Align.CENTER);
            c.drawText(label, (l+r)*.5f, (t+b)*.5f+(b-t)*.12f, p);
        }

        private void background(Canvas c, float w, float h) {
            p.setShader(new LinearGradient(0, 0, w, h, new int[]{0xff111e20,0xff263b39,0xff111719},
                null, Shader.TileMode.CLAMP)); c.drawRect(0,0,w,h,p); p.setShader(null);
            // Distant ridgelines and an abandoned industrial skyline, drawn as UI backdrop art.
            Path ridge = new Path(); ridge.moveTo(0,h*.61f); ridge.lineTo(w*.12f,h*.43f);
            ridge.lineTo(w*.22f,h*.53f); ridge.lineTo(w*.36f,h*.35f); ridge.lineTo(w*.48f,h*.54f);
            ridge.lineTo(w*.66f,h*.39f); ridge.lineTo(w*.79f,h*.52f); ridge.lineTo(w,h*.37f);
            ridge.lineTo(w,h); ridge.lineTo(0,h); ridge.close();
            p.setColor(0xff1a2b2b); c.drawPath(ridge,p);
            p.setColor(0xff10191a); c.drawRect(0,h*.68f,w,h,p);
            // distant reactor stacks
            p.setColor(0xff263635);
            c.drawRect(w*.69f,h*.36f,w*.715f,h*.66f,p);
            c.drawRect(w*.75f,h*.43f,w*.775f,h*.66f,p);
            c.drawRect(w*.83f,h*.31f,w*.855f,h*.66f,p);
            c.drawRect(w*.675f,h*.35f,w*.73f,h*.38f,p);
            c.drawRect(w*.815f,h*.30f,w*.87f,h*.335f,p);
            // warm horizon glow
            p.setShader(new LinearGradient(0,h*.46f,0,h*.79f,0x00d99c56,0x443b251c,Shader.TileMode.CLAMP));
            c.drawRect(0,h*.42f,w,h*.82f,p); p.setShader(null);
            // subtle foreground silhouettes
            p.setColor(0xff0c1415);
            c.drawRect(w*.02f,h*.70f,w*.16f,h*.91f,p);
            c.drawRect(w*.12f,h*.76f,w*.24f,h*.94f,p);
            c.drawRect(w*.88f,h*.73f,w*.98f,h*.98f,p);
            line(c,0,h*.91f,w,h*.91f,0x665b7067,1.2f);
            // vignette-like side panels
            p.setShader(new LinearGradient(0,0,w*.42f,0,0xee0b1214,0x000b1214,Shader.TileMode.CLAMP));
            c.drawRect(0,0,w*.46f,h,p); p.setShader(null);
        }

        @Override protected void onDraw(Canvas c) {
            super.onDraw(c);
            float w=getWidth(), h=getHeight(), unit=Math.min(w/16f,h/9f);
            background(c,w,h);
            // top identity strip
            text(c,"REACTOR",w*.055f,h*.105f,unit*.62f,0xfff0eee4,true);
            text(c,"NATIVE SURVIVAL  /  ANDROID",w*.057f,h*.145f,unit*.16f,0xffa9b7ad,false);
            line(c,w*.055f,h*.18f,w*.34f,h*.18f,0xffa77d4d,2f);
            text(c,"隔离区外围  ·  生存行动",w*.055f,h*.84f,unit*.20f,0xffc2c9be,false);
            text(c,"单人模式   /   本地档案",w*.055f,h*.885f,unit*.15f,0xff81918a,false);
            if(page==0) drawLogin(c,w,h,unit);
            else if(page==1) drawHome(c,w,h,unit);
            else drawSettings(c,w,h,unit);
        }

        private void drawLogin(Canvas c,float w,float h,float u) {
            float l=w*.58f, r=w*.91f;
            text(c,"SURVIVE THE",l,h*.31f,u*.24f,0xffaebbb1,true);
            text(c,"WASTELAND",l,h*.40f,u*.62f,0xfff0eee4,true);
            text(c,"在失序世界中建立你的生存据点。",l,h*.47f,u*.19f,0xffb5c0b7,false);
            panel(c,l,h*.55f,r,h*.78f,0xb9101a1b,0xff53645d);
            text(c,"玩家档案",l+u*.22f,h*.61f,u*.20f,0xffd5b36b,true);
            text(c,"本地访客档案 · 无需联网",l+u*.22f,h*.67f,u*.16f,0xffc4cec4,false);
            button(c,"进入主界面",l+u*.20f,h*.71f,r-u*.20f,h*.77f,true);
            text(c,"在线账号登录将在服务器认证接入后开放",l,h*.84f,u*.12f,0xff89968f,false);
            text(c,"版本  /  DEVELOPMENT BUILD",w*.82f,h*.95f,u*.12f,0xff74827a,false);
        }

        private void drawHome(Canvas c,float w,float h,float u) {
            float l=w*.58f, r=w*.91f;
            text(c,"隔离区",l,h*.31f,u*.66f,0xfff0eee4,true);
            text(c,"开放世界生存行动",l,h*.37f,u*.22f,0xffd3ad70,true);
            text(c,"搜集物资 · 建造据点 · 探索未知区域",l,h*.43f,u*.17f,0xffb5c0b7,false);
            button(c,"开始游戏",l,h*.51f,r,h*.60f,true);
            button(c,"玩家档案",l,h*.63f,r,h*.70f,false);
            button(c,"系统设置",l,h*.73f,r,h*.80f,false);
            text(c,"本地单人  /  在线联机功能后续开放",l,h*.88f,u*.14f,0xff89968f,false);
        }

        private void drawSettings(Canvas c,float w,float h,float u) {
            float l=w*.58f, r=w*.91f;
            text(c,"系统设置",l,h*.32f,u*.55f,0xfff0eee4,true);
            text(c,"显示与输入设置将在游戏内设置页统一管理。",l,h*.42f,u*.17f,0xffb5c0b7,false);
            text(c,"当前启动页：横屏沉浸模式",l,h*.50f,u*.16f,0xffd3ad70,false);
            button(c,"返回主界面",l,h*.64f,r,h*.73f,true);
        }

        @Override public boolean onTouchEvent(MotionEvent e) {
            if(e.getAction()!=MotionEvent.ACTION_UP) return true;
            float x=e.getX(), y=e.getY(), w=getWidth(), h=getHeight();
            if(page==0) {
                if(x>w*.56f && y>h*.68f && y<h*.82f) page=1;
            } else if(page==1) {
                if(x>w*.56f && y>h*.49f && y<h*.62f) { enterGame(); return true; }
                if(x>w*.56f && y>h*.62f && y<h*.72f) page=0;
                else if(x>w*.56f && y>h*.72f && y<h*.83f) page=2;
            } else if(page==2) page=1;
            invalidate(); return true;
        }
    }
}
