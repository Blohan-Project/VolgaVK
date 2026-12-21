package org.blohan.vkprobe;
import android.app.Activity;
import android.os.*;
import android.view.*;
import android.widget.*;
import android.content.*;
import android.graphics.*;
import java.io.*;
public class Main extends Activity {
 TextView log; ScrollView scroll; StringBuilder buf=new StringBuilder(); boolean running;
 SurfaceView preview; int sub; TextView state;
 native int graphics(boolean custom,Surface window,int sub);
 native int probe(boolean custom);
 synchronized void line(String s){
  android.util.Log.i("AetherProbe",s); buf.append(s).append("\n");
  try(FileOutputStream out=openFileOutput("last.txt",MODE_APPEND)){out.write((s+"\n").getBytes("UTF-8")); out.getFD().sync();}catch(Exception e){android.util.Log.e("AetherProbe",e.toString());}
  String v=buf.toString();runOnUiThread(()->{log.setText(v);scroll.post(()->scroll.fullScroll(View.FOCUS_DOWN));});
 }
 void runOne(boolean custom){
  String label=custom?"AETHER":"STOCK";
  runOnUiThread(()->state.setText(label+"   /   256 × 256"));
  if(sub==0)line(label+" COMPUTE "+(probe(custom)==0?"PASS":"FAIL"));
  Surface w=preview.getHolder().getSurface();
  int code=graphics(custom,w.isValid()?w:null,sub);
  line(label+" GRAPHICS "+(code==0?"PASS":code==3?"CHECK":code==2?"PARTIAL":"FAIL"));
 }
 void start(String mode){
  if(running)return;
  running=true;buf.setLength(0);deleteFile("last.txt");
  new Thread(()->{try{
    line(Build.MODEL+" / Android "+Build.VERSION.RELEASE+" / SDK "+Build.VERSION.SDK_INT);
    line("Build "+Build.DISPLAY+" / "+mode+" / part "+sub+" / probe 0.9.0"); System.loadLibrary("probe");
    if(!mode.equals("custom"))runOne(false);
    if(!mode.equals("stock"))runOne(true);
    line("END");runOnUiThread(()->state.setText("Готово  /  журнал ниже"));
  }catch(Throwable e){line("ERROR "+e);}finally{runOnUiThread(()->running=false);}}).start();
 }
 TextView text(String s,int size,int color){TextView t=new TextView(this);t.setText(s);t.setTextSize(size);t.setTextColor(color);return t;}
 public void onCreate(Bundle b){
  super.onCreate(b);LinearLayout root=new LinearLayout(this);root.setOrientation(1);root.setBackgroundColor(0xff09121d);
  int p=(int)(18*getResources().getDisplayMetrics().density);root.setPadding(p,p,p,p);
  root.setOnApplyWindowInsetsListener((v,i)->{android.graphics.Insets a=i.getInsets(WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout());v.setPadding(p+a.left,p+a.top,p+a.right,p+a.bottom);return i;});
  LinearLayout header=new LinearLayout(this);header.setGravity(Gravity.CENTER_VERTICAL);root.addView(header);
  preview=new SurfaceView(this);int side=Math.min(6*p,getResources().getDisplayMetrics().heightPixels/5);
  header.addView(preview,new LinearLayout.LayoutParams(side,side));
  LinearLayout title=new LinearLayout(this);title.setPadding(p/2,0,0,0);title.setOrientation(1);header.addView(title);
  title.addView(text("BLOHAN   /   PROBE 0.9.0",11,0xff60e8bc));
  title.addView(text("AetherVK",24,Color.WHITE));title.addView(text("Драйвер 0.7.1 EXP",13,0xffbacce0));
  state=text("Vulkan  /  256 × 256",12,0xff60e8bc);title.addView(state);
  LinearLayout bar=new LinearLayout(this);root.addView(bar);String[] modes={"both","stock","custom"};int j=0;
  for(String m:modes){Button k=new Button(this);k.setText(new String[]{"Оба","Сток","AetherVK"}[j++]);k.setTextSize(13);k.setOnClickListener(v->{if(!running){sub=0;start(m);}});bar.addView(k,new LinearLayout.LayoutParams(0,-2,1));}
  scroll=new ScrollView(this);log=text("",13,0xffb7f3df);log.setTypeface(Typeface.MONOSPACE);log.setTextIsSelectable(true);scroll.addView(log);root.addView(scroll,new LinearLayout.LayoutParams(-1,0,1));
  Button copy=new Button(this);copy.setText("Скопировать журнал");copy.setOnClickListener(v->getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("AetherVK",log.getText())));root.addView(copy);
  setContentView(root);
  try(BufferedReader r=new BufferedReader(new InputStreamReader(openFileInput("last.txt")))){String s;while((s=r.readLine())!=null)buf.append(s).append("\n");log.setText(buf);}catch(Exception ignored){}
  sub=getIntent().getIntExtra("part",0);if(sub<0||sub>2)sub=0;
  String m=getIntent().getStringExtra("mode");if(b==null&&("both".equals(m)||"custom".equals(m)||"stock".equals(m)))root.postDelayed(()->start(m),500);else if(b==null&&(buf.length()==0||buf.indexOf("probe 0.9.0")<0))root.postDelayed(()->start("both"),500);else if(buf.length()>0)scroll.post(()->scroll.fullScroll(View.FOCUS_DOWN));
 }
}
