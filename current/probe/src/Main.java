package org.blohan.vkprobe10;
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
 native int probe(boolean custom,int atomic);
 synchronized void line(String s){
  android.util.Log.i("VolgaVKProbe",s); buf.append(s).append("\n");
  try(FileOutputStream out=openFileOutput("last.txt",MODE_APPEND)){out.write((s+"\n").getBytes("UTF-8")); out.getFD().sync();}catch(Exception e){android.util.Log.e("VolgaVKProbe",e.toString());}
  String v=buf.toString();runOnUiThread(()->{log.setText(v);scroll.post(()->scroll.fullScroll(View.FOCUS_DOWN));});
 }
 int failures,review,partial;
 String exportData;
 void result(String name,int code){
  if(code==1)failures++;else if(code==3)review++;else if(code==2)partial++;
  line(name+" "+(code==0?"PASS":code==3?"CHECK":code==2?"PARTIAL":"FAIL"));
 }
 void save(){
  if(running||buf.length()==0){Toast.makeText(this,"Дождись окончания теста",Toast.LENGTH_SHORT).show();return;}
  exportData=buf.toString();
  Intent i=new Intent(Intent.ACTION_CREATE_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("text/plain").putExtra(Intent.EXTRA_TITLE,"VolgaVK-Probe-072A-"+System.currentTimeMillis()+".txt");
  try{startActivityForResult(i,7);}catch(Exception e){share();}
 }
 void share(){
  if(buf.length()>0)startActivity(Intent.createChooser(new Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT,buf.toString()),"Отправить отчёт"));
 }
 protected void onActivityResult(int request,int result,Intent data){
  super.onActivityResult(request,result,data);
  if(request==7&&result==RESULT_OK&&data!=null){
   try(OutputStream stream=getContentResolver().openOutputStream(data.getData())){
    stream.write((exportData==null?buf.toString():exportData).getBytes("UTF-8"));Toast.makeText(this,"Отчёт сохранён",Toast.LENGTH_SHORT).show();
   }catch(Exception ex){Toast.makeText(this,ex.toString(),Toast.LENGTH_LONG).show();}
  }
 }
 void runOne(boolean custom){
  String label=custom?"VOLGAVK":"STOCK";
  runOnUiThread(()->state.setText(label+"   /   256 × 256"));
  if(sub==0){
   line(label+" START compute");result(label+" COMPUTE",probe(custom,0));
   line(label+" START CTS shader atomic_barrier_sum_small");result(label+" atomic_barrier_sum_small",probe(custom,1));
   line(label+" START CTS shader read_xor64");result(label+" read_xor64",probe(custom,2));
   for(int id=3;id<=7;id++){
    String n=label+" / "+new String[]{"D24S8","D32S8","MSAA 4x","Два прохода","Cubemap"}[id-3];
    runOnUiThread(()->state.setText(n));result(n,graphics(custom,null,id));
   }
  }
  runOnUiThread(()->state.setText(label+" / 3D + BC"));
  Surface w=preview.getHolder().getSurface();
  int code=graphics(custom,w.isValid()?w:null,sub);
  result(label+" GRAPHICS",code);
 }
 void start(String mode){
  if(running)return;
  failures=review=partial=0;getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);running=true;buf.setLength(0);deleteFile("last.txt");
  new Thread(()->{try{
    line(Build.MODEL+" / Android "+Build.VERSION.RELEASE+" / SDK "+Build.VERSION.SDK_INT);
    line("Build "+Build.DISPLAY+" / "+mode+" / part "+sub+" / probe 1.0.1"); System.loadLibrary("probe");
    if(!mode.equals("custom"))runOne(false);
    if(!mode.equals("stock"))runOne(true);
    String summary="FAIL "+failures+"   CHECK "+review+"   PARTIAL "+partial;
    line("END / groups: "+summary);runOnUiThread(()->{state.setText(summary);state.setTextColor(failures>0?0xffff9988:review>0?0xffffcc77:0xff60e8bc);});
  }catch(Throwable e){line("ERROR "+e);}finally{runOnUiThread(()->{running=false;getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);});}}).start();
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
  title.addView(text("VOLGA   /   PROBE 1.0.1",11,0xff60e8bc));
  title.addView(text("VolgaVK",24,Color.WHITE));title.addView(text("Драйвер 0.7.2A • встроен",13,0xffbacce0));
  state=text("Vulkan  /  256 × 256",12,0xff60e8bc);title.addView(state);
  LinearLayout bar=new LinearLayout(this);root.addView(bar);String[] modes={"both","stock","custom"};int j=0;
  for(String m:modes){Button k=new Button(this);k.setText(new String[]{"Оба","Сток","VolgaVK"}[j++]);k.setTextSize(13);k.setOnClickListener(v->{if(!running){sub=0;start(m);}});bar.addView(k,new LinearLayout.LayoutParams(0,-2,1));}
  scroll=new ScrollView(this);log=text("",13,0xffb7f3df);log.setTypeface(Typeface.MONOSPACE);log.setTextIsSelectable(true);scroll.addView(log);root.addView(scroll,new LinearLayout.LayoutParams(-1,0,1));
  LinearLayout actions=new LinearLayout(this);root.addView(actions);
  for(String label:new String[]{"Сохранить","Поделиться"}){
   Button action=new Button(this);action.setAllCaps(false);action.setText(label);
   action.setOnClickListener(v->{if(label.equals("Сохранить"))save();else if(!running)share();});
   actions.addView(action,new LinearLayout.LayoutParams(0,-2,1));
  }
  setContentView(root);
  try(BufferedReader r=new BufferedReader(new InputStreamReader(openFileInput("last.txt")))){String s;while((s=r.readLine())!=null)buf.append(s).append("\n");log.setText(buf);state.setText(buf.indexOf("END /")<0?"Прерван • сохрани журнал":"Прошлый отчёт");}catch(Exception ignored){}
  sub=getIntent().getIntExtra("part",0);if(sub<0||sub>2)sub=0;
  String m=getIntent().getStringExtra("mode");if(b==null&&("both".equals(m)||"custom".equals(m)||"stock".equals(m)))root.postDelayed(()->start(m),500);else if(b==null&&(buf.length()==0||buf.indexOf("probe 1.0.1")<0))root.postDelayed(()->start("both"),500);else if(buf.length()>0)scroll.post(()->scroll.fullScroll(View.FOCUS_DOWN));
 }
}
