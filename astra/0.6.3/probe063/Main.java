// SPDX-License-Identifier: MIT
package org.aethervk.probe;

import android.app.Activity;
import android.content.*;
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
 private static native String runTest(int mode,int test,byte[] rgba);
 static final String[] names={"Штатный Vulkan","AetherVK · 0.6.2"};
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
   prefs=getSharedPreferences("suite063",0);
   power=getSystemService(PowerManager.class);
   device=Build.MODEL+"  /  "+Build.SOC_MODEL+"  /  Android "+Build.VERSION.RELEASE;
   ScrollView root=new ScrollView(this);root.setBackgroundColor(ink);
   root.setOnApplyWindowInsetsListener((v,w)->{
     Insets i=w.getInsets(WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout());
     v.setPadding(i.left,i.top,i.right,i.bottom);return w;
   });
   page=new LinearLayout(this);page.setOrientation(LinearLayout.VERTICAL);
   page.setPadding(dp(18),dp(16),dp(18),dp(32));root.addView(page);setContentView(root);
   text(page,"A E T H E R   /   V U L K A N     0.6.3",12,mint,true,6);
   text(page,"Сравнение GPU",29,white,true,8);
   text(page,device,13,muted,false,4);
   text(page,"Штатный Vulkan и встроенный AetherVK. Вычисления, рендер без вывода и рендер через Android Hardware Buffer.",15,white,false,15);
   start=btn(page,"Запустить сравнение",mint);
   start.setOnClickListener(v->{if(active.get()){stop=true;refresh();}else launch(-1);});
   reverse=new CheckBox(this);reverse.setText("Обратный порядок для повтора");reverse.setTextColor(muted);
   page.addView(reverse,row(-2,5));
   status=text(page,"",14,mint,true,6);summary=text(page,"",14,white,false,5);
   copy=btn(page,"Скопировать отчёт",0xffc4daf8);
   copy.setOnClickListener(v->{
     StringBuilder r=new StringBuilder("AetherVK Test 0.6.3 / driver 0.6.2  "+device+"\n"+prefs.getString("state","")+"\n");
     for(int n=0;n<2;n++)r.append("\n").append(names[n]).append("\n").append(saved(n)).append("\n");
     r.append(prefs.getString("diff","")).append("\n").append(winState()).append("\n").append(prefs.getString("zip",""));
     getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("AetherVK",r.toString()));
     Toast.makeText(this,"Отчёт скопирован",Toast.LENGTH_SHORT).show();
   });
   zipStatus=text(page,winState()+"\n"+prefs.getString("zip",""),13,muted,false,10);
   Button saveZip=btn(page,"Сохранить ZIP для Winlator",0xffaac4de);
   saveZip.setOnClickListener(v->exportDriver(saveZip));
   btn(page,"Проверить ZIP Winlator",0xffaac4de).setOnClickListener(v->pickDriver());
   text(page,"РЕЗУЛЬТАТЫ",12,muted,true,24);
   for(int i=0;i<2;i++){
     final int id=i;
     LinearLayout box=new LinearLayout(this);box.setOrientation(LinearLayout.VERTICAL);
     box.setBackground(fill(0xff142538,18));box.setPadding(dp(15),dp(15),dp(15),dp(15));
     page.addView(box,row(-2,12));text(box,names[i],18,i==0?white:mint,true,0);
     image[i]=new ImageView(this);image[i].setAdjustViewBounds(true);
     image[i].setContentDescription("Кадр Vulkan "+names[i]);box.addView(image[i],row(-2,10));
     result[i]=text(box,"",13,white,false,8);result[i].setTextIsSelectable(true);
     btn(box,"Проверить отдельно",0xffaac4de).setOnClickListener(v->{if(!active.get())launch(id);});
   }
   text(page,"x1 — отправка и ожидание одной задачи. Empty — пустая очередь. x4 — время на задачу в серии из четырёх. GPU — оценка по меткам Vulkan. Кадр включает копирование результата в память. Эти замеры не показывают FPS игры.",13,muted,false,18);
   text(page,"Для сравнения без влияния порядка дай телефону остыть и повтори тест в обратном порядке. При сбое отправь сохранённый отчёт.",13,muted,false,12);
   restore();
 }
 String saved(int id){return prefs.getString("r"+id,"Нет данных");}
 void restore(){
   for(int i=0;i<2;i++)show(i);refresh();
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
   for(int i=0;i<2;i++){
     String r=saved(i);result[i].setText(r);
     result[i].setTextColor(r.contains("FAIL")||r.contains("VkResult")?0xffffa990:white);
   }
   if(busy)getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
   else getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
 }
 void syncUI(){runOnUiThread(()->{if(!isDestroyed())restore();});}
 void launch(int single){
   if(!active.compareAndSet(false,true))return;
   stop=false;
   boolean rev=reverse.isChecked();
   SharedPreferences.Editor e=prefs.edit().remove("diff").putString("state","▶ Старт");
   for(int n=0;n<2;n++){frames[n]=null;e.remove("r"+n);}
   e.commit();restore();
   new Thread(()->{
     String order=single>=0?names[single]:(rev?"1 → 0":"0 → 1");
     String end="Готово   "+order;
     try{
       for(int k=0;k<(single<0?2:1);k++){
         int n=single>=0?single:(rev?1-k:k);
         String head=java.text.DateFormat.getTimeInstance().format(new java.util.Date())+"  thermal "+power.getCurrentThermalStatus();
         for(int g=0;g<3;g++){
           if(stop||power.getCurrentThermalStatus()>=PowerManager.THERMAL_STATUS_SEVERE){
             end=stop?"Остановлено":"Остановлено из-за нагрева";return;
           }
           String step=names[n]+(g==0?"  /  вычисления":g==1?"  /  графика":"  /  AHB");
           prefs.edit().putString("state","▶ "+step).putString("r"+n,head+"\n▶ "+step).commit();syncUI();
           byte[] rgba=g==0?null:new byte[512*288*4];
           String r=runTest(n-1,g,rgba);
           head+="\n"+(g==0?"Compute\n":g==1?"Render\n":"AHB render\n")+r;
           if(!r.contains("PASS ")){head+="\nFAIL";end="Есть ошибки   "+order;}
           else if(g==1)frames[n]=rgba;
           else if(g==2 && frames[n]!=null){
             int delta=0;
             for(int off=0;off<rgba.length;off+=4)
               for(int c=0;c<3;c++)if(Math.abs((rgba[off+c]&255)-(frames[n][off+c]&255))>8){delta++;break;}
             head+="\nAHB vs Render RGB Δ>8: "+delta+" / 147456";
           }
           prefs.edit().putString("r"+n,head).commit();syncUI();
           if(r.contains("VK_ERROR_DEVICE_LOST")||r.contains("VkResult -4"))break;
         }
       }
       if(single<0 && frames[0]!=null){
         StringBuilder d=new StringBuilder();
         for(int n=1;n<2;n++)if(frames[n]!=null){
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
 TextView zipStatus;
 String winState(){
   try {
     android.content.pm.PackageManager pm=getPackageManager();
     android.content.pm.PackageInfo info=pm.getPackageInfo("com.winlator",0);
     boolean storage=pm.checkPermission(android.Manifest.permission.READ_EXTERNAL_STORAGE,"com.winlator")==0;
     return "com.winlator "+info.versionName+" target="+info.applicationInfo.targetSdkVersion+
       " READ_EXTERNAL_STORAGE="+(storage?"granted":"denied");
   } catch(Exception e){return "com.winlator не обнаружен";}
 }
 void zipResult(String message) {
   prefs.edit().putString("zip",message).apply();
   runOnUiThread(()->{if(!isDestroyed())zipStatus.setText(winState()+"\n"+message);});
 }
 void pickDriver(){
   try{
     Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*");
     startActivityForResult(i,62);
   }catch(ActivityNotFoundException e){zipResult("Нет системного выбора файлов");}
 }
 protected void onActivityResult(int request,int result,Intent data){
   super.onActivityResult(request,result,data);
   if(request!=62||result!=RESULT_OK||data==null||data.getData()==null)return;
   android.net.Uri u=data.getData();
   String authority=u.getAuthority(),seg=u.getLastPathSegment();
   boolean primary="com.android.externalstorage.documents".equals(authority)
       &&seg!=null&&seg.regionMatches(true,0,"primary:",0,8)&&seg.length()>8&&seg.indexOf(':',8)<0;
   String route="Provider="+authority+"\nWinlator 11.3 URI: "+
      (primary?"primary, путь распознаётся":"путь не распознаётся. Выбери через внутреннюю память.");
   new Thread(()->{
     try(java.io.InputStream input=getContentResolver().openInputStream(u)){
       if(input==null)throw new java.io.IOException();
       String check=ZipCheck.inspect(input);
       zipResult(route+"\n"+check);
     }catch(Exception e){zipResult(route+"\nZIP: ошибка чтения "+e.getClass().getSimpleName());}
   },"CheckZIP").start();
 }
 void exportDriver(Button button){
   button.setEnabled(false);
   new Thread(()->{
     android.net.Uri out=null;
     ContentResolver resolver=getContentResolver();
     try{
       ContentValues v=new ContentValues();
       v.put("_display_name","AetherVK062.zip"); v.put("mime_type","application/zip");
       v.put("relative_path","Download/AetherVK/"); v.put("is_pending",1);
       out=resolver.insert(android.provider.MediaStore.Downloads.EXTERNAL_CONTENT_URI,v);
       if(out==null)throw new java.io.IOException();
       try(java.io.OutputStream os=resolver.openOutputStream(out);
           java.util.zip.ZipOutputStream z=new java.util.zip.ZipOutputStream(os)){
         String[] names={"meta.json","libvulkan_panfrost.so","NOTICE.txt"};
         byte[] bytes=new byte[32768];
         for(String n:names){
           z.putNextEntry(new java.util.zip.ZipEntry(n));
           try(java.io.InputStream is=n.endsWith(".so")?
               new java.io.FileInputStream(new java.io.File(getApplicationInfo().nativeLibraryDir,n)):getAssets().open(n)){
             int k;while((k=is.read(bytes))!=-1)z.write(bytes,0,k);
           }
           z.closeEntry();
         }
       }
       try(java.io.InputStream verify=resolver.openInputStream(out)){
          if(!ZipCheck.inspect(verify).equals(ZipCheck.OK))throw new java.io.IOException();
       }
       String filename="AetherVK062.zip";
       try(android.database.Cursor c=resolver.query(out,new String[]{"_display_name"},null,null,null)){
         if(c!=null&&c.moveToFirst())filename=c.getString(0);
       }
       v.clear();v.put("is_pending",0);
       if(resolver.update(out,v,null,null)!=1)throw new java.io.IOException();
       out=null;
       zipResult("Сохранено и проверено: внутренняя память / Download / AetherVK / "+filename);
     }catch(Exception e){
       if(out!=null)try{resolver.delete(out,null,null);}catch(Exception ignored){}
       zipResult("Ошибка сохранения ZIP: "+e.getClass().getSimpleName());
     }finally{runOnUiThread(()->button.setEnabled(true));}
   },"SaveZIP").start();
 }

 protected void onResume(){super.onResume();restore();}
}
