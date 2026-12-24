package com.terracore.reactor;

import android.content.Context;
import android.view.Gravity;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.GridLayout;
import android.widget.LinearLayout;
import android.widget.TextView;

import com.terracore.reactor.ui.ReactorUiKit;

/** Native component-based single-player developer console. */
final class GameDebugConsoleView extends FrameLayout {
    interface Listener {
        boolean isEnabled(int control);
        void onAction(int control);
    }

    private static final int[] CHEATS={20,21,22,23,24,25,26,27,28,29,30};
    private static final String[] CHEAT_NAMES={
        "关闭建造限制","无敌模式","停止饥饿与口渴","无限弹药","无后坐力",
        "无散布","伤害倍率 ×5","快速射击","移动速度增强","跳跃高度增强","火箭弹模式"
    };
    private static final String[] SPAWN_NAMES={
        "油桶","弹药箱","宝箱","苹果","鸡","郊狼","鸽子","北极熊","AK-47"
    };
    private final Listener listener;
    private final LinearLayout panel;
    private final TextView title;
    private final LinearLayout content;
    private boolean spawnPage;

    GameDebugConsoleView(Context context,Listener listener) {
        super(context);
        this.listener=listener;
        setVisibility(GONE);
        setClickable(true);
        setBackgroundColor(0x99000000);

        panel=ReactorUiKit.column(context);
        panel.setBackground(ReactorUiKit.panel(context,0xf00e1718,
                ReactorUiKit.COLOR_STROKE,0,1).getBackground());
        panel.setPadding(ReactorUiKit.dp(context,16),ReactorUiKit.dp(context,12),
                ReactorUiKit.dp(context,16),ReactorUiKit.dp(context,12));
        FrameLayout.LayoutParams panelParams=new FrameLayout.LayoutParams(
                ReactorUiKit.dp(context,560),ReactorUiKit.dp(context,330),Gravity.CENTER);
        addView(panel,panelParams);

        LinearLayout header=ReactorUiKit.row(context,Gravity.CENTER_VERTICAL);
        panel.addView(header,new LinearLayout.LayoutParams(-1,
                ReactorUiKit.dp(context,38)));
        title=ReactorUiKit.label(context,"单机调试控制台",20,
                ReactorUiKit.COLOR_TEXT,true);
        header.addView(title,new LinearLayout.LayoutParams(0,-1,1f));
        TextView close=ReactorUiKit.button(context,"关闭 ×",false);
        header.addView(close,new LinearLayout.LayoutParams(
                ReactorUiKit.dp(context,88),-1));
        close.setOnClickListener(v->listener.onAction(-1));

        content=ReactorUiKit.column(context);
        panel.addView(content,new LinearLayout.LayoutParams(-1,0,1f));
    }

    void setDebugState(boolean visible,boolean spawn) {
        spawnPage=spawn;
        setVisibility(visible?VISIBLE:GONE);
        if(visible) rebuild();
    }

    private void rebuild() {
        content.removeAllViews();
        if(spawnPage) {
            title.setText("模型物品刷出");
            GridLayout grid=new GridLayout(getContext());
            grid.setColumnCount(3);
            content.addView(grid,new LinearLayout.LayoutParams(-1,0,1f));
            for(int i=0;i<SPAWN_NAMES.length;i++) {
                final int control=40+i;
                TextView item=ReactorUiKit.button(getContext(),SPAWN_NAMES[i],false);
                GridLayout.LayoutParams lp=new GridLayout.LayoutParams();
                lp.width=0;lp.height=0;
                lp.columnSpec=GridLayout.spec(i%3,1f);
                lp.rowSpec=GridLayout.spec(i/3,1f);
                lp.setMargins(ReactorUiKit.dp(getContext(),4),ReactorUiKit.dp(getContext(),4),
                        ReactorUiKit.dp(getContext(),4),ReactorUiKit.dp(getContext(),4));
                grid.addView(item,lp);
                item.setOnClickListener(v->listener.onAction(control));
            }
            TextView back=ReactorUiKit.button(getContext(),"返回调试控制台",true);
            content.addView(back,new LinearLayout.LayoutParams(-1,
                    ReactorUiKit.dp(getContext(),40)));
            back.setOnClickListener(v->listener.onAction(39));
        } else {
            title.setText("单机调试控制台");
            GridLayout grid=new GridLayout(getContext());
            grid.setColumnCount(2);
            content.addView(grid,new LinearLayout.LayoutParams(-1,0,1f));
            for(int i=0;i<CHEATS.length;i++) {
                final int control=CHEATS[i];
                TextView toggle=ReactorUiKit.button(getContext(),CHEAT_NAMES[i],false);
                GridLayout.LayoutParams lp=new GridLayout.LayoutParams();
                lp.width=0;lp.height=0;
                lp.columnSpec=GridLayout.spec(i%2,1f);
                lp.rowSpec=GridLayout.spec(i/2,1f);
                lp.setMargins(ReactorUiKit.dp(getContext(),4),ReactorUiKit.dp(getContext(),3),
                        ReactorUiKit.dp(getContext(),4),ReactorUiKit.dp(getContext(),3));
                grid.addView(toggle,lp);
                boolean enabled=listener.isEnabled(control);
                toggle.setText(CHEAT_NAMES[i]+(enabled?"  [开启]":"  [关闭]"));
                toggle.setBackground(ReactorUiKit.panel(getContext(),
                        enabled?0xff66502e:0xff202c2a,
                        enabled?0xffe2b66c:0xff64756d,0,1).getBackground());
                toggle.setOnClickListener(v->listener.onAction(control));
            }
            TextView spawn=ReactorUiKit.button(getContext(),"模型物品刷出",true);
            content.addView(spawn,new LinearLayout.LayoutParams(-1,
                    ReactorUiKit.dp(getContext(),40)));
            spawn.setOnClickListener(v->listener.onAction(31));
        }
    }
}
