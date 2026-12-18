// SPDX-License-Identifier: MIT
package org.aethervk.probe;
import android.app.Activity;
import android.content.*;
import android.os.*;
import android.view.*;
import android.widget.*;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;

public class Main extends Activity {
 static {System.loadLibrary("probe");}
 private static native String runTest(boolean custom);
 private final int mint=0xff75f2cc, muted=0xffa6b6c9;
 LinearLayout list;
 TextView[] results=new TextView[2];
 Button[] tests=new Button[2];
 String device;
 SharedPreferences prefs;
 static volatile boolean busy;
 int dp(int x){return Math.round(x*getResources().getDisplayMetrics().density);}
 TextView line(String s,int size,int color,boolean bold){
   TextView v=new TextView(this); v.setText(s); v.setTextSize(size);v.setTextColor(color);
   if(bold)v.setTypeface(Typeface.DEFAULT_BOLD);
   v.setPadding(0,dp(8),0,dp(8));list.addView(v);return v;
 }
 Button button(String text,int bg){
   Button b=new Button(this);b.setText(text);b.setAllCaps(false);b.setTextSize(16);
   b.setTextColor(0xff09131c);GradientDrawable d=new GradientDrawable();
   d.setColor(bg); d.setCornerRadius(dp(14)); b.setBackground(d);
   LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,dp(52));p.topMargin=dp(16);list.addView(b,p);return b;
 }
 protected void onCreate(Bundle state){
   super.onCreate(state);
   prefs=getSharedPreferences("bench",0);
   ScrollView sc=new ScrollView(this);sc.setBackgroundColor(0xff0c141f);
   sc.setOnApplyWindowInsetsListener((v,w)->{android.graphics.Insets i=w.getInsets(WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout());v.setPadding(i.left,i.top,i.right,i.bottom);return w;});
   list=new LinearLayout(this);list.setOrientation(LinearLayout.VERTICAL);
   list.setPadding(dp(22),dp(18),dp(22),dp(28));sc.addView(list);setContentView(sc);
   device=Build.MODEL+"  /  "+Build.SOC_MODEL+"  /  Android "+Build.VERSION.RELEASE;
   line("AETHER   /   VULKAN TEST     0.1",13,mint,true);
   line("Проверка GPU",30,0xffffffff,true);
   line(device,14,muted,false);
   line("Запусти оба теста по очереди. PASS означает, что результат совпал с расчётом на CPU. Чем меньше медиана в мс, тем быстрее выполнена задача.",15,0xffdae4f0,false);
   for(int n=0;n<2;n++){
     final int id=n;
     tests[n]=button(n==0?"1    Штатный Vulkan":"2    AetherVK 0.1",n==0?0xffd4e1f3:mint);
     tests[n].setOnClickListener(v->start(id));
     results[n]=line("",14,0xffdae4f0,false);
     results[n].setTextIsSelectable(true);
   }
   button("Скопировать отчёт",0xffb4c8ea).setOnClickListener(v->{
      String report="AetherVK 0.1   "+device+"\nStock\n"+results[0].getText()+"\nAetherVK\n"+results[1].getText();
      getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("AetherVK",report));
      Toast.makeText(this,"Отчёт скопирован",Toast.LENGTH_SHORT).show();
   });
   line("Тест вычислений без вывода графики. Время включает отправку команд и ожидание GPU. Системный драйвер остаётся без изменений.",13,muted,false);
 }
 protected void onResume(){super.onResume();refresh();}
 void refresh(){
   for(int n=0;n<2;n++){
     tests[n].setEnabled(!busy);tests[n].setAlpha(busy?0.5f:1f);
     String text=prefs.getString("r"+n,"Тест ещё не запускался");
     results[n].setText(text.equals("RUN")?(busy?"Идут вычисления…":"Предыдущий тест прервался"):text);
   }
 }
 void start(int id){
   if(busy)return;
   busy=true;prefs.edit().putString("r"+id,"RUN").commit();refresh();
   new Thread(()->{
     String text;
     try{text=runTest(id==1);}catch(Throwable t){text=t.toString();}
     prefs.edit().putString("r"+id,text).commit();busy=false;
     runOnUiThread(()->{if(!isDestroyed())refresh();});
   }).start();
 }
}
