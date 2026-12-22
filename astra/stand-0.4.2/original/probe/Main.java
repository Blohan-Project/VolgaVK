// SPDX-License-Identifier: MIT
package org.aethervk.probe;

import android.app.Activity;
import android.content.*;
import android.app.ActivityManager;
import android.app.ApplicationExitInfo;
import java.io.*;
import java.nio.charset.StandardCharsets;
import android.os.*;
import android.view.*;
import android.widget.*;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import java.nio.ByteBuffer;
import java.util.Locale;
import java.util.concurrent.atomic.AtomicBoolean;

public class Main extends Activity {
 static { System.loadLibrary("probe"); }
 private static native void initTrace(String path);
 private static native String runPresent(Surface surface,int mode,int serial,boolean offscreen);
 private static native void presentGeneration(int serial);
 private static native String runTest(int mode,boolean graphics,byte[] rgba);
 static final String[] names={"Штатный Vulkan","AetherVK · Контроль","AetherVK · Balanced","AetherVK · Fast"};
 static final int mint=0xff70f3d0, muted=0xffa1b4cc, ink=0xff091422, white=0xffeef5ff;
 static final AtomicBoolean active=new AtomicBoolean();
 static volatile boolean stop;
 static final byte[][] frames=new byte[4][];
 TextView status,summary;
 TextView[] result=new TextView[4];
 ImageView[] image=new ImageView[4];
 Button start,copy;
 CheckBox reverse;
 LinearLayout page;
 SharedPreferences prefs;
 String device;
 PowerManager power;
 SurfaceView wsiView;
 TextView wsiStatus;
 Button wsiStock,wsiCustom,wsiOff,wsiStop;
 boolean offscreen;
 int generation=0,wsiMode=-1,wsiRetries=0;
 boolean wsiWanted=false,wsiRunning=false;
 File traceFile;
 final Handler ui=new Handler(Looper.getMainLooper());
 static final String RELEASE="0.4.2";

 int dp(int x){return Math.round(x*getResources().getDisplayMetrics().density);}
 GradientDrawable fill(int color,int radius){
   GradientDrawable d=new GradientDrawable();d.setColor(color);d.setCornerRadius(dp(radius));return d;
 }
 LinearLayout.LayoutParams row(int h,int top){
   LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,h);lp.topMargin=dp(top);return lp;
 }
 TextView text(LinearLayout box,String s,int size,int color,boolean bold,int gap){
   TextView t=new TextView(this);t.setText(s);t.setTextSize(size);t.setTextColor(color);
   t.setLineSpacing(dp(2),1);if(bold)t.setTypeface(Typeface.DEFAULT_BOLD);
   box.addView(t,row(-2,gap));return t;
 }
 Button btn(LinearLayout parent,String title,int color){
   Button b=new Button(this);b.setText(title);b.setTextSize(15);b.setAllCaps(false);
   b.setBackground(fill(color,14));b.setTextColor(ink);parent.addView(b,row(dp(48),12));return b;
 }
 protected void onCreate(Bundle state){
   super.onCreate(state);
   prefs=getSharedPreferences("stand042",0);
   traceFile=new File(getFilesDir(),"vk-crash.txt");
   initTrace(traceFile.getAbsolutePath());

   power=getSystemService(PowerManager.class);
   device=Build.MODEL+"  /  "+Build.SOC_MODEL+"  /  Android "+Build.VERSION.RELEASE;
   ScrollView root=new ScrollView(this);root.setBackgroundColor(ink);
   root.setOnApplyWindowInsetsListener((v,w)->{
     Insets i=w.getInsets(WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout());
     v.setPadding(i.left,i.top,i.right,i.bottom);return w;
   });
   page=new LinearLayout(this);page.setOrientation(LinearLayout.VERTICAL);
   page.setPadding(dp(18),dp(16),dp(18),dp(32));root.addView(page);setContentView(root);
   text(page,"A E T H E R   /   V U L K A N     0.4.2",12,mint,true,6);
   text(page,"Сравнение GPU",29,white,true,8);
   text(page,device,13,muted,false,4);
   text(page,"Сравни время CPU, ожидание GPU и кадр. Новый Submit A/B даёт одинаковую работу одним и четырьмя вызовами.",15,white,false,15);
   addWsi(page);
   start=btn(page,"Запустить сравнение",mint);
   start.setOnClickListener(v->{if(active.get()){stop=true;refresh();}else launch(-1);});
   reverse=new CheckBox(this);reverse.setText("Обратный порядок для повтора");reverse.setTextColor(muted);
   page.addView(reverse,row(-2,5));
   status=text(page,"",14,mint,true,6);summary=text(page,"",14,white,false,5);
   copy=btn(page,"Скопировать отчёт",0xffc4daf8);
   copy.setOnClickListener(v->{
     StringBuilder r=new StringBuilder("AetherVK "+RELEASE+"  "+device+"\n"+prefs.getString("state","")+"\n");
     for(int n=0;n<4;n++)r.append("\n").append(names[n]).append("\n").append(saved(n)).append("\n");
     r.append(prefs.getString("diff","")).append("\n\nPresent штатный: ").append(prefs.getString("present-1","Нет данных"));
     r.append("\nPresent AetherVK: ").append(prefs.getString("present1","Нет данных"));
     r.append("\n3D AetherVK: ").append(prefs.getString("cube1","Нет данных"));
     r.append("\n").append(readTrace());

     getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("AetherVK",r.toString()));
     Toast.makeText(this,"Отчёт скопирован",Toast.LENGTH_SHORT).show();
   });
   btn(page,"Сохранить Android tombstone",0xffc4daf8).setOnClickListener(v->exportTombstone());
   text(page,"РЕЗУЛЬТАТЫ",12,muted,true,24);
   for(int i=0;i<4;i++){
     final int id=i;
     LinearLayout box=new LinearLayout(this);box.setOrientation(LinearLayout.VERTICAL);
     box.setBackground(fill(0xff142538,18));box.setPadding(dp(15),dp(15),dp(15),dp(15));
     page.addView(box,row(-2,12));text(box,names[i],18,i==0?white:mint,true,0);
     image[i]=new ImageView(this);image[i].setAdjustViewBounds(true);
     image[i].setContentDescription("Кадр Vulkan "+names[i]);box.addView(image[i],row(-2,10));
     result[i]=text(box,"",13,white,false,8);result[i].setTextIsSelectable(true);
     btn(box,"Проверить отдельно",0xffaac4de).setOnClickListener(v->{if(!active.get())launch(id);});
   }
   text(page,"x1 — отправка и ожидание одной задачи. Empty — пустая очередь. x4 — время на задачу в серии из четырёх. GPU — оценка по меткам Vulkan. Кадр включает копирование результата в память. Submit A/B: CPU и total — медиана/p90, wait — медиана. Это не FPS игры.",13,muted,false,18);
   text(page,"Для сравнения без влияния порядка дай телефону остыть и повтори тест в обратном порядке. При сбое отправь сохранённый отчёт.",13,muted,false,12);
   restore();
 }
 String saved(int id){return prefs.getString("r"+id,"Нет данных");}
 void restore(){
   for(int i=0;i<4;i++)show(i);refresh();
 }
 void show(int n){
   byte[] frame=frames[n];
   if(frame==null){image[n].setVisibility(View.GONE);return;}
   Bitmap b=Bitmap.createBitmap(512,288,Bitmap.Config.ARGB_8888);
   b.copyPixelsFromBuffer(ByteBuffer.wrap(frame));image[n].setImageBitmap(b);image[n].setVisibility(View.VISIBLE);
 }
 void refresh(){
   boolean busy=active.get();
   String s=prefs.getString("state","Готово к запуску");
   status.setText(busy && stop?"Остановка после текущего теста":(!busy && s.startsWith("▶")?"Прервано  "+s:s));
   summary.setText(prefs.getString("diff",""));reverse.setEnabled(!busy);
   start.setText(busy?"Остановить после теста":"Запустить сравнение");
   for(int i=0;i<4;i++){
     String r=saved(i);result[i].setText(r);
     result[i].setTextColor(r.contains("FAIL")||r.contains("VkResult")?0xffffa990:white);
   }
   wsiStock.setEnabled(!busy&&!wsiRunning);wsiCustom.setEnabled(!busy&&!wsiRunning);wsiOff.setEnabled(!busy&&!wsiRunning);wsiStop.setEnabled(wsiRunning||wsiWanted);
   start.setEnabled(!wsiRunning&&!wsiWanted);
   if(busy||wsiRunning)getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
   else getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
 }
 void syncUI(){runOnUiThread(()->{if(!isDestroyed())restore();});}
 void launch(int single){
   if(wsiRunning||wsiWanted||!active.compareAndSet(false,true))return;
   stop=false;
   boolean rev=reverse.isChecked();
   SharedPreferences.Editor e=prefs.edit().remove("diff").putString("state","▶ Старт");
   for(int n=0;n<4;n++)if(single<0||n==single){frames[n]=null;e.remove("r"+n);}
   e.commit();restore();
   new Thread(()->{
     String order=single>=0?names[single]:(rev?"3 → 2 → 1 → 0":"0 → 1 → 2 → 3");
     String end="Готово   "+order;
     try{
       for(int k=0;k<(single<0?4:1);k++){
         int n=single>=0?single:(rev?3-k:k);
         String head=java.text.DateFormat.getTimeInstance().format(new java.util.Date())+"  thermal "+power.getCurrentThermalStatus();
         for(int g=0;g<2;g++){
           if(stop||power.getCurrentThermalStatus()>=PowerManager.THERMAL_STATUS_SEVERE){
             end=stop?"Остановлено":"Остановлено из-за нагрева";return;
           }
           String step=names[n]+(g==0?"  /  вычисления":"  /  графика");
           prefs.edit().putString("state","▶ "+step).putString("r"+n,head+"\n▶ "+step).commit();syncUI();
           byte[] rgba=g==0?null:new byte[512*288*4];
           String r=runTest(n-1,g==1,rgba);
           head+="\n"+(g==0?"Compute\n":"Render\n")+r;
           if(!r.contains("PASS")){head+="\nFAIL";end="Есть ошибки   "+order;}
           else if(g==1)frames[n]=rgba;
           prefs.edit().putString("r"+n,head).commit();syncUI();
           if(!r.contains("PASS"))break;
         }
       }
       if(single<0 && frames[0]!=null){
         StringBuilder d=new StringBuilder();
         for(int n=1;n<4;n++)if(frames[n]!=null){
           int changed=0;
           for(int i=0;i<frames[0].length;i+=4)
             for(int c=0;c<3;c++)if(Math.abs((frames[0][i+c]&255)-(frames[n][i+c]&255))>8){changed++;break;}
           d.append(String.format(Locale.ROOT,"%s   Δ %.3f%%\n",names[n].split(" · ")[1],100.*changed/(512*288)));
         }
         if(d.length()>0)prefs.edit().putString("diff",d+"Доля пикселей, где хотя бы один канал RGB отличается от штатного более чем на 8 из 255.").commit();
       }
     }catch(Throwable t){end="Ошибка   "+t;}
     finally{prefs.edit().putString("state",end).commit();active.set(false);syncUI();}
   },"VulkanSuite").start();
 }
 void addWsi(LinearLayout box){
   text(box,"ВЫВОД НА ЭКРАН · FIFO",16,mint,true,18);
   text(box,"28 вращающихся кубов, индексный буфер и дескриптор. Сначала проверь штатный Vulkan, затем AetherVK. SKIP означает, что выбранный путь не предоставляет Vulkan Surface/Swapchain.",13,muted,false,6);
   wsiView=new SurfaceView(this);
   box.addView(wsiView,row(dp(218),9));
   wsiStatus=text(box,prefs.getString("presentLast","Выбери драйвер для Present"),13,white,false,10);
   wsiStatus.setTextIsSelectable(true);
   wsiStock=btn(box,"Present · штатный Vulkan",mint); wsiStock.setOnClickListener(v->requestWsi(-1,false));
   wsiCustom=btn(box,"Present · AetherVK Balanced",0xffc4daf8); wsiCustom.setOnClickListener(v->requestWsi(1,false));
   wsiOff=btn(box,"3D · AetherVK без экрана",0xffc4daf8); wsiOff.setOnClickListener(v->requestWsi(1,true));
   wsiStop=btn(box,"Остановить Present",0xffaac4de); wsiStop.setOnClickListener(v->stopWsi());
   wsiView.getHolder().addCallback(new SurfaceHolder.Callback(){
     public void surfaceCreated(SurfaceHolder h){maybeRunWsi();}
     public void surfaceChanged(SurfaceHolder h,int fmt,int w,int hgt){
       if(wsiRunning&&!offscreen){presentGeneration(++generation);}
       else maybeRunWsi();
     }
     public void surfaceDestroyed(SurfaceHolder h){if(!offscreen)presentGeneration(++generation);}
   });
 }
 void requestWsi(int mode,boolean off){
   if(active.get()||wsiRunning)return;
   if(power.getCurrentThermalStatus()>=PowerManager.THERMAL_STATUS_SEVERE){wsiStatus.setText("Слишком высокая температура");return;}
   wsiMode=mode;offscreen=off;wsiWanted=true;wsiRetries=0;maybeRunWsi();
 }
 void stopWsi(){wsiWanted=false;presentGeneration(++generation);refresh();}
 void maybeRunWsi(){
   if(!wsiWanted||wsiRunning||active.get()||isFinishing()||isDestroyed())return;
   Surface s=wsiView.getHolder().getSurface();if(!offscreen&&(s==null||!s.isValid()))return;
   final int mode=wsiMode, serial=++generation;final boolean off=offscreen;presentGeneration(serial);
   wsiRunning=true;String name=(mode<0?"Штатный Vulkan":"AetherVK Balanced");
   String pending=(off?"▶ 3D без экрана · ":"▶ Present · ")+name;
   final String reportKey=(off?"cube":"present")+mode;
   prefs.edit().putString("presentLast",pending).putString(reportKey,pending).commit();
   wsiStatus.setText(pending);refresh();
   new Thread(()->{
     String got;
     try{got=runPresent(s,mode,serial,off);}catch(Throwable t){got="FAIL "+t;}
     final String report=got;
     prefs.edit().putString(reportKey,report).putString("presentLast",report).commit();
     ui.post(()->{
       wsiRunning=false;if(isDestroyed())return;
       wsiStatus.setText(report);
       if(wsiWanted&&(serial!=generation||report.contains("\nRECREATE"))&&++wsiRetries<=3){
         ui.postDelayed(this::maybeRunWsi,120);
       }else wsiWanted=false;
       refresh();
     });
   },"AetherVkPresent").start();
 }
 String readTrace(){
   if(!traceFile.isFile()) return "Нативный журнал: не создан";
   try(RandomAccessFile f=new RandomAccessFile(traceFile,"r")){
     int len=(int)Math.min(65536L,f.length());
     if(len==0)return "Нативные падения не зафиксированы";
     byte[] b=new byte[len];f.seek(f.length()-len);f.readFully(b);
     return new String(b,StandardCharsets.UTF_8);
   }catch(Exception e){return "Не удалось прочитать нативный журнал: "+e.getClass().getSimpleName();}
 }
 void exportTombstone(){
   Intent i=new Intent(Intent.ACTION_CREATE_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE)
       .setType("application/octet-stream").putExtra(Intent.EXTRA_TITLE,"aethervk-tombstone.pb");
   startActivityForResult(i,419);
 }
 @Override protected void onActivityResult(int request,int code,Intent data){
   super.onActivityResult(request,code,data);
   if(request!=419||code!=RESULT_OK||data==null||data.getData()==null)return;
   android.net.Uri uri=data.getData();
   new Thread(()->{
     String message="Android не сохранил нативный tombstone";
     try{
       ActivityManager am=getSystemService(ActivityManager.class);
       for(ApplicationExitInfo exit:am.getHistoricalProcessExitReasons(getPackageName(),0,8)){
         if(exit.getReason()!=ApplicationExitInfo.REASON_CRASH_NATIVE)continue;
         try(InputStream in=exit.getTraceInputStream()){
           if(in==null)continue;
           try(OutputStream out=getContentResolver().openOutputStream(uri,"w")){
             if(out==null)throw new IOException("empty destination");
             byte[] buf=new byte[8192];for(int n;(n=in.read(buf))!=-1;)out.write(buf,0,n);
           }
           message="Android tombstone сохранён";break;
         }
       }
     }catch(Exception e){message="Не удалось сохранить tombstone";}
     final String m=message;ui.post(()->Toast.makeText(this,m,Toast.LENGTH_LONG).show());
   },"AetherVkTombstone").start();
 }
 @Override protected void onPause(){stopWsi();super.onPause();}
 protected void onResume(){super.onResume();restore();}

}
