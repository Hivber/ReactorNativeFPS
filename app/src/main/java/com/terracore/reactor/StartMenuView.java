package com.terracore.reactor;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.graphics.drawable.Drawable;
import android.view.MotionEvent;
import android.view.View;

/** Lobby surface hosted by MainActivity; it never owns an Android Activity or renderer. */
final class StartMenuView extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private Drawable primaryButtonSkin;
        private Drawable secondaryButtonSkin;
        private int pressedButton = 0;
        private final Runnable onStartGame;
        private int page = 0; // 0 login, 1 home, 2 settings
        private long startedAt = System.currentTimeMillis();

        StartMenuView(Context context, Runnable onStartGame) { super(context); this.onStartGame = onStartGame; setLayerType(View.LAYER_TYPE_SOFTWARE, null); }

        private void text(Canvas c, String s, float x, float y, float size, int color, boolean bold) {
            p.setShader(null);
            GameUiTheme.condensedText(c, p, s, x, y, size, color, bold, Paint.Align.LEFT);
        }

        private void line(Canvas c, float x1, float y1, float x2, float y2, int color, float width) {
            p.setShader(null); p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(width);
            p.setColor(color); c.drawLine(x1, y1, x2, y2, p); p.setStyle(Paint.Style.FILL);
        }

        private void panel(Canvas c, float l, float t, float r, float b, int fill, int stroke) {
            p.setShader(null);
            GameUiTheme.rect(c, p, l, t, r, b, fill, false, 1f);
            GameUiTheme.rect(c, p, l, t, r, b, stroke, true, 1.3f);
        }

        private void button(Canvas c, String label, float l, float t, float r, float b,
                             boolean primary, int buttonId) {
            Drawable skin;
            if (primary) {
                if (primaryButtonSkin == null) primaryButtonSkin =
                        getResources().getDrawable(R.drawable.lobby_button_primary);
                skin = primaryButtonSkin;
            } else {
                if (secondaryButtonSkin == null) secondaryButtonSkin =
                        getResources().getDrawable(R.drawable.lobby_button_secondary);
                skin = secondaryButtonSkin;
            }
            boolean pressed = pressedButton == buttonId;
            skin.setState(pressed
                    ? new int[]{android.R.attr.state_enabled, android.R.attr.state_pressed}
                    : new int[]{android.R.attr.state_enabled});
            skin.setBounds(Math.round(l), Math.round(t), Math.round(r), Math.round(b));
            skin.draw(c);
            GameUiTheme.text(c, p, label, (l + r) * .5f,
                    (t + b) * .5f + getHeight() * .007f,
                    getHeight() * .021f,
                    primary ? GameUiTheme.ACCENT_TEXT : GameUiTheme.TEXT_PRIMARY,
                    true, Paint.Align.CENTER);
        }

        private void background(Canvas c, float w, float h) {
            p.setShader(new LinearGradient(0, 0, w, h,
                    new int[]{0xff29352c, 0xff65715a, 0xff29352c},
                    null, Shader.TileMode.CLAMP));
            c.drawRect(0, 0, w, h, p);
            p.setShader(null);

            // Original natural landscape: layered mountain ridges, treeline and river valley.
            Path farRidge = new Path();
            farRidge.moveTo(0, h * .60f);
            farRidge.lineTo(w * .13f, h * .36f);
            farRidge.lineTo(w * .25f, h * .50f);
            farRidge.lineTo(w * .43f, h * .29f);
            farRidge.lineTo(w * .58f, h * .49f);
            farRidge.lineTo(w * .76f, h * .33f);
            farRidge.lineTo(w, h * .54f);
            farRidge.lineTo(w, h);
            farRidge.lineTo(0, h);
            farRidge.close();
            p.setColor(0xff465744);
            c.drawPath(farRidge, p);

            Path nearRidge = new Path();
            nearRidge.moveTo(0, h * .68f);
            nearRidge.lineTo(w * .16f, h * .53f);
            nearRidge.lineTo(w * .31f, h * .64f);
            nearRidge.lineTo(w * .49f, h * .47f);
            nearRidge.lineTo(w * .67f, h * .64f);
            nearRidge.lineTo(w * .84f, h * .49f);
            nearRidge.lineTo(w, h * .65f);
            nearRidge.lineTo(w, h);
            nearRidge.lineTo(0, h);
            nearRidge.close();
            p.setColor(0xff344536);
            c.drawPath(nearRidge, p);

            p.setColor(0xff26352a);
            c.drawRect(0, h * .70f, w, h, p);
            for (int i = 0; i < 18; i++) {
                float tx = w * (0.025f + i * 0.056f);
                float base = h * (0.73f + (i % 3) * 0.018f);
                float crown = h * (0.075f + (i % 4) * 0.012f);
                p.setColor((i % 2 == 0) ? 0xff1e2c22 : 0xff29392a);
                p.setStyle(Paint.Style.FILL);
                p.setStrokeWidth(1f);
                p.setShader(null);
                c.drawRect(tx - w * .006f, base - crown * .35f, tx + w * .006f, base, p);
                Path tree = new Path();
                tree.moveTo(tx, base - crown);
                tree.lineTo(tx - w * .018f, base - crown * .22f);
                tree.lineTo(tx + w * .018f, base - crown * .22f);
                tree.close();
                c.drawPath(tree, p);
            }
            Path river = new Path();
            river.moveTo(w * .52f, h);
            river.lineTo(w * .57f, h * .82f);
            river.lineTo(w * .54f, h * .73f);
            river.lineTo(w * .62f, h * .65f);
            river.lineTo(w * .65f, h * .68f);
            river.lineTo(w * .59f, h * .82f);
            river.lineTo(w * .61f, h);
            river.close();
            p.setColor(0x886fa9ad);
            c.drawPath(river, p);
            p.setShader(new LinearGradient(0, h * .50f, 0, h * .86f,
                    0x00d4a46b, 0x443d2d1d, Shader.TileMode.CLAMP));
            c.drawRect(0, h * .48f, w, h * .88f, p);
            p.setShader(null);
            line(c, 0, h * .91f, w, h * .91f, 0x667d8169, 1.2f);
            p.setShader(new LinearGradient(0, 0, w * .42f, 0,
                    0xe91a1c15, 0x001a1c15, Shader.TileMode.CLAMP));
            c.drawRect(0, 0, w * .46f, h, p);
            p.setShader(null);
        }

        @Override protected void onDraw(Canvas c) {
            super.onDraw(c);
            float w=getWidth(), h=getHeight(), unit=Math.min(w/16f,h/9f);
            background(c,w,h);
            // top identity strip
            text(c,"REACTOR",w*.055f,h*.105f,unit*.62f,GameUiTheme.TEXT_PRIMARY,true);
            text(c,"OPEN WORLD  /  SURVIVAL",w*.057f,h*.145f,unit*.16f,GameUiTheme.TEXT_SECONDARY,false);
            line(c,w*.055f,h*.18f,w*.34f,h*.18f,GameUiTheme.ACCENT,2f);
            text(c,"荒野探索  ·  采集建造  ·  生存",w*.055f,h*.84f,unit*.20f,GameUiTheme.TEXT_SECONDARY,false);
            text(c,"单人模式   /   本地档案",w*.055f,h*.885f,unit*.15f,GameUiTheme.TEXT_MUTED,false);
            if(page==0) drawLogin(c,w,h,unit);
            else if(page==1) drawHome(c,w,h,unit);
            else drawSettings(c,w,h,unit);
        }

        private void drawLogin(Canvas c,float w,float h,float u) {
            float l=w*.58f, r=w*.91f;
            text(c,"EXPLORE THE",l,h*.31f,u*.24f,GameUiTheme.TEXT_SECONDARY,true);
            text(c,"WILD FRONTIER",l,h*.40f,u*.62f,GameUiTheme.TEXT_PRIMARY,true);
            text(c,"探索自然世界，收集资源并建立自己的家园。",l,h*.47f,u*.19f,GameUiTheme.TEXT_SECONDARY,false);
            panel(c,l,h*.55f,r,h*.78f,0xb9171511,GameUiTheme.BORDER);
            text(c,"玩家档案",l+u*.22f,h*.61f,u*.20f,GameUiTheme.ACCENT_TEXT,true);
            text(c,"本地访客档案 · 无需联网",l+u*.22f,h*.67f,u*.16f,GameUiTheme.TEXT_SECONDARY,false);
            button(c,"进入主界面",l+u*.20f,h*.71f,r-u*.20f,h*.77f,true,1);
            text(c,"在线账号登录将在服务器认证接入后开放",l,h*.84f,u*.12f,GameUiTheme.TEXT_MUTED,false);
            text(c,"版本  /  DEVELOPMENT BUILD",w*.82f,h*.95f,u*.12f,GameUiTheme.TEXT_MUTED,false);
        }

        private void drawHome(Canvas c,float w,float h,float u) {
            float l=w*.58f, r=w*.91f;
            text(c,"开放世界",l,h*.31f,u*.66f,GameUiTheme.TEXT_PRIMARY,true);
            text(c,"探索 · 采集 · 建造 · 生存",l,h*.37f,u*.22f,GameUiTheme.ACCENT_TEXT,true);
            text(c,"收集自然资源，制作工具，探索广阔天地",l,h*.43f,u*.17f,GameUiTheme.TEXT_SECONDARY,false);
            button(c,"开始游戏",l,h*.51f,r,h*.60f,true,2);
            button(c,"玩家档案",l,h*.63f,r,h*.70f,false,3);
            button(c,"系统设置",l,h*.73f,r,h*.80f,false,4);
            text(c,"本地单人  /  在线联机功能后续开放",l,h*.88f,u*.14f,GameUiTheme.TEXT_MUTED,false);
        }

        private void drawSettings(Canvas c,float w,float h,float u) {
            float l=w*.58f, r=w*.91f;
            text(c,"系统设置",l,h*.32f,u*.55f,GameUiTheme.TEXT_PRIMARY,true);
            text(c,"显示与输入设置将在游戏内设置页统一管理。",l,h*.42f,u*.17f,GameUiTheme.TEXT_SECONDARY,false);
            text(c,"当前启动页：横屏沉浸模式",l,h*.50f,u*.16f,GameUiTheme.ACCENT_TEXT,false);
            button(c,"返回主界面",l,h*.64f,r,h*.73f,true,5);
        }

        private int hitButton(float x, float y) {
            float w=getWidth(), h=getHeight();
            if (page==0) return x>w*.56f && y>h*.68f && y<h*.82f ? 1 : 0;
            if (page==1) {
                if(x>w*.56f && y>h*.49f && y<h*.62f) return 2;
                if(x>w*.56f && y>h*.62f && y<h*.72f) return 3;
                if(x>w*.56f && y>h*.72f && y<h*.83f) return 4;
            } else if(page==2 && x>w*.56f && y>h*.60f && y<h*.76f) return 5;
            return 0;
        }

        @Override public boolean onTouchEvent(MotionEvent e) {
            float x=e.getX(), y=e.getY();
            if(e.getAction()==MotionEvent.ACTION_DOWN) {
                pressedButton=hitButton(x,y); invalidate(); return true;
            }
            if(e.getAction()==MotionEvent.ACTION_MOVE) {
                int next=hitButton(x,y);
                if(next!=pressedButton){pressedButton=next;invalidate();}
                return true;
            }
            if(e.getAction()==MotionEvent.ACTION_CANCEL) {
                pressedButton=0; invalidate(); return true;
            }
            if(e.getAction()!=MotionEvent.ACTION_UP) return true;
            int clicked=pressedButton==hitButton(x,y)?pressedButton:0;
            pressedButton=0;
            if(page==0) {
                if(clicked==1) page=1;
            } else if(page==1) {
                if(clicked==2) { invalidate(); onStartGame.run(); return true; }
                if(clicked==3) page=0;
                else if(clicked==4) page=2;
            } else if(page==2 && clicked==5) page=1;
            invalidate(); return true;
        }
    }
