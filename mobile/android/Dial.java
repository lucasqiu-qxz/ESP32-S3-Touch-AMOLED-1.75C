package com.roundlink.dial;

import android.Manifest;
import android.app.*;
import android.content.*;
import android.content.pm.PackageManager;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.hardware.Camera;
import android.location.*;
import android.net.*;
import android.net.wifi.WifiManager;
import android.net.wifi.WifiNetworkSpecifier;
import android.net.wifi.WifiNetworkSuggestion;
import android.os.*;
import android.provider.Settings;
import android.text.InputType;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.net.*;
import java.util.*;
import java.util.concurrent.*;
import com.roundlink.dial.DialProtocol.Step;

@SuppressWarnings("deprecation")
public class Dial extends Activity implements LocationListener {
    static final int BG=0xff0c1321, PANEL=0xff182437, MINT=0xff68e6cc, MUTED=0xffacbed7, WHITE=0xfff6f8ff;
    final Handler main=new Handler(Looper.getMainLooper());
    final ExecutorService worker=Executors.newSingleThreadExecutor();
    final ExecutorService verifier=Executors.newSingleThreadExecutor();
    final ExecutorService decoder=Executors.newSingleThreadExecutor();
    SharedPreferences prefs;
    ConnectivityManager cm;
    ConnectivityManager.NetworkCallback callback;
    LocationManager lm;
    volatile Network network;
    volatile boolean busy, sending;
    volatile int attempt;
    boolean connected,tracking,visible,pending,existingOnly;
    int permissionAttempt,settingsAttempt,missed;
    long last;
    String ssid,pin;
    TextView status, number, state, sendState;
    Button connect, send, chooseWifi;
    ScannerDialog scanner;
    RoundEditor editor;
    int pickerAttempt;
    int dp(int n){return Math.round(n*getResources().getDisplayMetrics().density);}
    GradientDrawable shape(int color,int r){
        GradientDrawable d=new GradientDrawable(); d.setColor(color);d.setCornerRadius(dp(r));return d;
    }
    void add(LinearLayout parent,View view,int h,int gap) {
        LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,h<0?h:dp(h));
        lp.topMargin=dp(gap); parent.addView(view,lp);
    }
    LinearLayout box(LinearLayout parent){
        LinearLayout v=new LinearLayout(this);v.setOrientation(LinearLayout.VERTICAL);
        v.setPadding(dp(18),dp(18),dp(18),dp(18));v.setBackground(shape(PANEL,24));
        add(parent,v,-2,16);return v;
    }
    TextView line(LinearLayout v,String s,int size,int color,int gap){
        TextView t=new TextView(this);t.setText(s);t.setTextColor(color);t.setTextSize(size);
        t.setIncludeFontPadding(false);add(v,t,-2,gap);return t;
    }
    Button button(LinearLayout v,String s,int bg,View.OnClickListener action){
        Button b=new Button(this);b.setText(s);b.setTextSize(16);b.setAllCaps(false);
        b.setTextColor(bg==MINT?BG:WHITE);b.setBackground(shape(bg,25));b.setOnClickListener(action);
        add(v,b,52,14);return b;
    }
    public void onCreate(Bundle b) {
        super.onCreate(b);
        cm=getSystemService(ConnectivityManager.class);
        lm=getSystemService(LocationManager.class);
        prefs=getSharedPreferences("dial",MODE_PRIVATE);
        ssid=prefs.getString("ssid","");pin=prefs.getString("pin","");
        ScrollView sc=new ScrollView(this);sc.setBackgroundColor(BG);
        sc.setOnApplyWindowInsetsListener((v,i)->{
            v.setPadding(0,i.getSystemWindowInsetTop(),0,i.getSystemWindowInsetBottom());return i;});
        LinearLayout root=new LinearLayout(this);root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(dp(21),dp(26),dp(21),dp(24));sc.addView(root);
        line(root,"ROUND   /   LINK",13,MINT,0).setLetterSpacing(.18f);
        line(root,"圆屏助手",30,WHITE,8).setTypeface(Typeface.DEFAULT_BOLD);
        status=line(root,"",14,MUTED,9);
        connect=button(root,"",MINT,v->{
            if(pending||connected)disconnect(connected?"已断开":"已取消连接");
            else if(ssid.isEmpty())scan();
            else request(false);
        });
        button(root,"重新扫码",PANEL,v->scan());
        chooseWifi=button(root,"打开系统 Wi-Fi",PANEL,v->{
            disconnect("");
            existingOnly=false;
            pending=true;
            connect.setText("取消连接");
            settings(Settings.ACTION_WIFI_SETTINGS,9,"选择 "+ssid+" 并保持连接，返回后自动验证");
        });
        button(root,"使用已连接的圆屏 Wi-Fi",PANEL,v->request(true));
        line(root,"手动输入设备和密码",15,MINT,16).setOnClickListener(v->manual());
        LinearLayout gauge=box(root);
        state=line(gauge,"实时速度",15,MINT,0);
        number=line(gauge,"0",67,WHITE,4);
        number.setGravity(Gravity.CENTER);number.setTypeface(Typeface.create("sans-serif-medium",0));
        line(gauge,"km/h",14,MUTED,2).setGravity(Gravity.CENTER);
        line(gauge,"请保持本页打开，到室外开阔处持续步行。GPS 测速低于 1.8 km/h 显示 0，原地晃动无法可靠测速。",13,MUTED,14);
        LinearLayout gallery=box(root);
        line(gallery,"相册投放",20,WHITE,0);
        sendState=line(gallery,"选择后先预览，可缩放、拖动和裁边。视频保留前 12 秒，无声音。",13,MUTED,8);
        send=button(gallery,"选择照片或视频",0xff314765,v->{
            pickerAttempt=attempt;
            Intent pick=new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("*/*").addCategory(Intent.CATEGORY_OPENABLE);
            pick.putExtra(Intent.EXTRA_MIME_TYPES,new String[]{"image/*","video/*"});
            startActivityForResult(pick,5);
        });
        line(root,"圆屏助手 1.0.3  ·  圆屏端请保持码表或相册打开。若系统提示无法上网，请选择保持连接。",13,MUTED,19);
        setContentView(sc);disconnect("");
    }
    boolean allowed(String p){return checkSelfPermission(p)==PackageManager.PERMISSION_GRANTED;}
    boolean nearbyAllowed(){
        return Build.VERSION.SDK_INT<33||allowed(Manifest.permission.NEARBY_WIFI_DEVICES);
    }
    void request(boolean existing){
        disconnect(existing?"正在检测已连接的圆屏 Wi-Fi…":"准备连接 "+ssid);
        existingOnly=existing;
        pending=true;
        connect.setText("取消连接");
        ArrayList<String> need=new ArrayList<>();
        if(!allowed(Manifest.permission.ACCESS_FINE_LOCATION)){
            need.add(Manifest.permission.ACCESS_COARSE_LOCATION);
            need.add(Manifest.permission.ACCESS_FINE_LOCATION);
        }
        if(!existing&&!nearbyAllowed())need.add(Manifest.permission.NEARBY_WIFI_DEVICES);
        if(!need.isEmpty()){
            permissionAttempt=attempt;
            status.setText("请按提示允许权限，实时速度需要精确定位");
            requestPermissions(need.toArray(new String[0]),2);
        }else join(0);
    }
    public void onRequestPermissionsResult(int id,String[] p,int[] g){
        super.onRequestPermissionsResult(id,p,g);
        if(permissionAttempt!=attempt)return;
        if(id==1){
            if(allowed(Manifest.permission.CAMERA))scan();
            else{status.setText("相机未授权，请手动输入或在系统设置中允许相机");manual();}
        }else if(id==2){
            boolean wifiAllowed=Build.VERSION.SDK_INT>=33?nearbyAllowed():allowed(Manifest.permission.ACCESS_FINE_LOCATION);
            if(existingOnly||wifiAllowed)join(0);
            else connectionFailed("请在应用权限中允许"+(Build.VERSION.SDK_INT>=33?"附近设备":"精确定位")+"，或在系统中选择圆屏热点");
        }
    }
    void disconnect(String why){
        ++attempt;
        pending=false;
        main.removeCallbacks(heartbeat);
        main.removeCallbacks(deadline);
        stopGps();
        ConnectivityManager.NetworkCallback old=callback;
        callback=null;network=null;connected=false;missed=0;
        if(editor!=null)editor.dismiss();
        if(old!=null)try{cm.unregisterNetworkCallback(old);}catch(IllegalArgumentException ignored){}
        connect.setText(ssid.isEmpty()?"扫码连接圆屏":"一键连接  "+ssid);
        chooseWifi.setVisibility(View.GONE);
        status.setText(why.isEmpty()?(ssid.isEmpty()?"打开圆屏的码表，轻触顶部显示配对码":"已记住 "+ssid):why);
        send.setEnabled(false);send.setAlpha(.55f);state.setText("等待连接");
    }
    void connectionFailed(String why){
        disconnect(why);
        if(!ssid.isEmpty()){
            chooseWifi.setText("打开系统 Wi-Fi 选择 "+ssid);
            chooseWifi.setVisibility(View.VISIBLE);
        }
    }
    void settings(String action,int id,String tip){
        settingsAttempt=attempt;
        status.setText(tip);
        try{startActivityForResult(new Intent(action),id);}
        catch(ActivityNotFoundException e){disconnect(tip);}
    }
    void join(int returnedFrom){
        WifiManager wifi=getApplicationContext().getSystemService(WifiManager.class);
        if(wifi==null||!wifi.isWifiEnabled()){
            if(returnedFrom==0)settings(Settings.Panel.ACTION_WIFI,6,"请打开 Wi-Fi 再返回助手");
            else disconnect("Wi-Fi 未开启，请打开后重试");
            return;
        }
        if(!existingOnly&&!lm.isLocationEnabled()&&Build.VERSION.SDK_INT<33){
            if(returnedFrom!=7)settings(Settings.ACTION_LOCATION_SOURCE_SETTINGS,7,"请开启系统定位再返回助手");
            else disconnect("定位仍未开启，请开启后重试");
            return;
        }
        findExisting(existingOnly?Step.MANUAL:Step.AUTO,existingOnly?5000:0);
    }
    final Runnable deadline=()->{
        if(pending)connectionFailed("连接超时，请确认圆屏停在码表或相册");
    };
    boolean hasDialSubnet(Network n){
        LinkProperties lp=cm.getLinkProperties(n);
        if(lp==null)return false;
        for(LinkAddress l:lp.getLinkAddresses()){
            InetAddress ip=l.getAddress();
            if(ip instanceof Inet4Address && ip.getHostAddress().startsWith("192.168.4."))return true;
        }
        return false;
    }
    void findExisting(Step step,int waitMs){
        final int id=attempt;
        status.setText(step==Step.SAVED?"正在等待系统切换到 "+ssid+" 并分配 IP…":"正在确认圆屏设备…");
        final String expected=existingOnly?"":ssid;
        verifier.execute(()->{
            // A local-only connection need not be Android's default network.
            // A system save result doesn't mean DHCP or the HTTP service is ready.
            long until=SystemClock.elapsedRealtime()+waitMs;
            boolean onWifi=false;
            while(id==attempt){
                for(Network n:cm.getAllNetworks()){
                    NetworkCapabilities caps=cm.getNetworkCapabilities(n);
                    if(caps==null||!caps.hasTransport(NetworkCapabilities.TRANSPORT_WIFI))continue;
                    onWifi=true;
                    if(!hasDialSubnet(n))continue;
                    String found=probe(n,expected);
                    if(found!=null){
                        main.post(()->{if(id==attempt&&pending)ready(n,found);});
                        return;
                    }
                }
                if(id!=attempt)return;
                if(SystemClock.elapsedRealtime()>=until)break;
                SystemClock.sleep(500);
            }
            DialProtocol.Action action=DialProtocol.afterMiss(step,Build.VERSION.SDK_INT,onWifi);
            main.post(()->{
                if(id!=attempt||!pending)return;
                switch(action){
                    case SAVE: saveAndSwitch(); break;
                    case REQUEST: requestLocal(); break;
                    case STOP: connectionFailed("未找到圆屏。请连接 DIAL- 开头的热点并保持连接"); break;
                }
            });
        });
    }
    // Android 11+ can make a user-confirmed switch from the current Wi-Fi.
    // A local-only request alone can leave the other network as the primary one.
    void saveAndSwitch(){
        try{
            ArrayList<WifiNetworkSuggestion> networks=new ArrayList<>();
            networks.add(new WifiNetworkSuggestion.Builder().setSsid(ssid).setWpa2Passphrase(pin).build());
            Intent intent=new Intent(Settings.ACTION_WIFI_ADD_NETWORKS)
                .putParcelableArrayListExtra(Settings.EXTRA_WIFI_NETWORK_LIST,networks);
            settingsAttempt=attempt;
            status.setText("请在系统窗口确认保存并连接 "+ssid);
            startActivityForResult(intent,8);
        }catch(ActivityNotFoundException|SecurityException|IllegalArgumentException e){requestLocal();}
    }
    void requestLocal(){
        status.setText("正在连接 "+ssid+"，如有系统弹窗请选择连接");
        main.postDelayed(deadline,45000);
        try {
            WifiNetworkSpecifier spec=new WifiNetworkSpecifier.Builder().setSsid(ssid).setWpa2Passphrase(pin).build();
            NetworkRequest req=new NetworkRequest.Builder().addTransportType(NetworkCapabilities.TRANSPORT_WIFI)
                .removeCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET).setNetworkSpecifier(spec).build();
            callback=new ConnectivityManager.NetworkCallback(){
                public void onUnavailable(){
                    if(callback==this)connectionFailed("系统未能连接 "+ssid+"。可从下方打开 Wi-Fi，选好后返回助手");
                }
                public void onLost(Network n){
                    if(callback!=this||!n.equals(network))return;
                    network=null;
                    if(connected)connectionFailed("设备已离线，请重新连接");
                }
                public void onAvailable(Network n){
                    if(callback!=this||!pending||n.equals(network))return;
                    network=n;
                    status.setText("已接入 Wi-Fi，正在验证 "+ssid);
                    final int id=attempt;
                    final String expected=ssid;
                    verifier.execute(()->{
                        long until=SystemClock.elapsedRealtime()+12000;
                        while(id==attempt&&network==n&&SystemClock.elapsedRealtime()<until){
                            if(hasDialSubnet(n)&&probe(n,expected)!=null){
                                main.post(()->{if(id==attempt&&network==n&&pending)ready(n,expected);});
                                return;
                            }
                            SystemClock.sleep(350);
                        }
                        main.post(()->{if(id==attempt&&network==n)connectionFailed("Wi-Fi 已接入，圆屏未响应，请确认圆屏固件和配对码");});
                    });
                }
            };
            cm.requestNetwork(req,callback,main,35000);
        }catch(RuntimeException e){connectionFailed("连接请求未能发出，请检查 Wi-Fi 和定位权限");}
    }
    static String probe(Network n,String expected){
        try{
            if(!"DIAL/1".equals(http(n,"/info",null)))return null;
            String found=http(n,"/device",null);
            if(DialProtocol.matches(expected,found))return found;
        }catch(IOException ignored){}
        return null;
    }
    String attached;
    void ready(Network n,String device){
        main.removeCallbacks(deadline);
        pending=false;
        network=n;
        connected=true;
        attached=device;
        if(!existingOnly)prefs.edit().putString("ssid",ssid).putString("pin",pin).apply();
        status.setText("已连接  ·  "+device);
        connect.setText("断开连接");
        send.setEnabled(!busy);send.setAlpha(1);
        if(visible)syncTime();
        startGps();
        main.postDelayed(heartbeat,6500);
    }
    void syncTime(){
        final Network n=network;
        final int id=attempt;
        verifier.execute(()->{
            if(id!=attempt||network!=n)return;
            try{
                String path="/clock?s="+DialProtocol.seconds(Calendar.getInstance());
                boolean ok="ok".equals(http(n,path,null));
                main.post(()->{
                    if(id==attempt&&connected)status.setText("已连接  ·  "+attached+
                        (ok?"  ·  时间已同步":"  ·  独立授时需更新圆屏固件"));
                });
            }catch(IOException ignored){ /* Retry on the next verified heartbeat. */ }
        });
    }
    final Runnable heartbeat=this::checkConnection;
    void checkConnection(){
        if(!connected)return;
        if(busy||!visible){main.postDelayed(heartbeat,1500);return;}
        final Network n=network;
        final int id=attempt;
        final String expected=attached;
        verifier.execute(()->{
            boolean ok=probe(n,expected)!=null;
            main.post(()->{
                if(attempt!=id||!connected)return;
                missed=ok?0:missed+1;
                if(ok&&visible&&!busy)syncTime();
                if(missed>=2)disconnect("圆屏连接已断开，请重新连接");
                else main.postDelayed(heartbeat,ok?6500:1200);
            });
        });
    }
    static String http(Network n,String path,byte[] bytes)throws IOException{
        HttpURLConnection c=(HttpURLConnection)n.openConnection(new URL("http://192.168.4.1"+path),java.net.Proxy.NO_PROXY);
        c.setInstanceFollowRedirects(false);c.setConnectTimeout(bytes==null?1600:3500);c.setReadTimeout(bytes==null?2400:60000);
        c.setRequestProperty("Connection","close"); c.setUseCaches(false);
        try {
            if(bytes!=null){
                c.setRequestMethod("POST");c.setDoOutput(true);c.setFixedLengthStreamingMode(bytes.length);
                c.setRequestProperty("Content-Type","application/octet-stream");
                try(OutputStream out=c.getOutputStream()){out.write(bytes);}
            }
            int code=c.getResponseCode();
            if(code==404&&path.startsWith("/clock?"))return "legacy";
            if(code!=200)throw new IOException("设备请求失败 HTTP "+code);
            try(BufferedReader in=new BufferedReader(new InputStreamReader(c.getInputStream()))){return in.readLine();}
        }finally{c.disconnect();}
    }
    void startGps(){
        if(!visible||!connected||tracking)return;
        if(!allowed(Manifest.permission.ACCESS_FINE_LOCATION)||!lm.isLocationEnabled()){
            state.setText("测速需开启系统定位和精确定位权限，开启后返回助手");return;
        }
        if(!lm.isProviderEnabled(LocationManager.GPS_PROVIDER)){
            state.setText("GPS 不可用，请检查卫星定位设置");return;
        }
        state.setText("等待 GPS 定位，请到室外开阔处");
        try{
            lm.requestLocationUpdates(LocationManager.GPS_PROVIDER,500,0,this);
            tracking=true;getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        }catch(Exception e){state.setText("定位不可用，相册仍可使用");}
    }
    final Runnable stale=()->gpsUnavailable("超过 3.5 秒未收到有效 GPS 速度");
    void gpsUnavailable(String reason){
        main.removeCallbacks(stale);
        number.setText("0");state.setText(reason);
    }
    void stopGps(){
        if(tracking)lm.removeUpdates(this);
        tracking=false;main.removeCallbacks(stale);number.setText("0");
        getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    }
    public void onLocationChanged(Location l){
        final Network n=network;
        if(!tracking||!visible||n==null||busy||sending||l.getElapsedRealtimeNanos()<=last)return;
        last=l.getElapsedRealtimeNanos();
        long age=SystemClock.elapsedRealtimeNanos()-last;
        String problem=DialProtocol.gpsProblem(age,
            l.hasAccuracy()?l.getAccuracy():Float.NaN,l.hasSpeed()?l.getSpeed():Float.NaN);
        if(problem!=null){
            gpsUnavailable(problem);
            // Forward a real, imprecise fix so the board breaks its distance
            // integration immediately. Never substitute a missing speed.
            if(!l.hasSpeed()||!l.hasAccuracy()||age>3000000000L||
                !Float.isFinite(l.getSpeed())||!Float.isFinite(l.getAccuracy())||l.getAccuracy()<=35)return;
        }
        String url=DialProtocol.fix(l.getSpeed(),last,l.getAccuracy(),Calendar.getInstance());
        final long stamp=last;
        sending=true;
        worker.execute(()->{
            String reply=null;
            try{if(n==network)reply=http(n,url,null);}catch(IOException ignored){}
            final String result=reply;
            main.post(()->{
                sending=false;
                if(!visible||network!=n||!tracking||last!=stamp||problem!=null)return;
                main.removeCallbacks(stale);
                if(!"ok".equals(result)){
                    gpsUnavailable(result==null?"GPS 已定位，发送失败，请检查 Wi-Fi":"圆屏未采纳本次 GPS 数据");
                    return;
                }
                int kmh=DialProtocol.kmh(l.getSpeed());
                number.setText(String.valueOf(kmh));
                state.setText((kmh==0?"GPS 已定位 · 静止":"GPS 测速中")+" · 精度 "+Math.round(l.getAccuracy())+" m");
                main.postDelayed(stale,3500);
            });
        });
    }
    public void onProviderEnabled(String p){if(tracking)gpsUnavailable("等待 GPS 定位，请到室外开阔处");}
    public void onProviderDisabled(String p){if(tracking)gpsUnavailable("GPS 已关闭，请开启系统定位");}
    public void onStatusChanged(String p,int s,Bundle b){}
    protected void onStart(){super.onStart();visible=true;if(connected)syncTime();startGps();}
    protected void onStop(){visible=false;stopGps();if(scanner!=null)scanner.dismiss();if(editor!=null)editor.pause();super.onStop();}
    protected void onDestroy(){disconnect("");worker.shutdown();verifier.shutdownNow();decoder.shutdownNow();super.onDestroy();}
    void pair(String id,String key){
        if(!id.matches("DIAL-[A-F0-9]{4}")||!key.matches("[0-9]{9}")){status.setText("设备编号或密码格式有误");return;}
        ssid=id;pin=key;
        Toast.makeText(this,"已识别 "+id+"，正在连接",Toast.LENGTH_SHORT).show();
        request(false);
    }
    void manual(){
        disconnect("请按圆屏配对页输入设备名和密码");
        LinearLayout v=new LinearLayout(this);v.setOrientation(LinearLayout.VERTICAL);v.setPadding(dp(18),0,dp(18),0);
        EditText id=new EditText(this), key=new EditText(this);id.setHint("DIAL-XXXX");id.setText(ssid);
        key.setHint("屏幕上的九位密码");key.setInputType(InputType.TYPE_CLASS_NUMBER|InputType.TYPE_NUMBER_VARIATION_PASSWORD);
        v.addView(id);v.addView(key);
        new AlertDialog.Builder(this).setTitle("手动配对").setView(v).setNegativeButton("取消",null)
        .setPositiveButton("连接",(d,w)->pair(id.getText().toString().trim().toUpperCase(Locale.ROOT),key.getText().toString().trim())).show();
    }
    void scan(){
        // Cancel the previous Android network request before opening the camera.
        // A late onLost/onUnavailable from it must not dismiss the next attempt.
        if(scanner!=null)scanner.dismiss();
        disconnect("请对准圆屏上的配对码");
        if(!allowed(Manifest.permission.CAMERA)){
            permissionAttempt=attempt;
            requestPermissions(new String[]{Manifest.permission.CAMERA},1);
            return;
        }
        scanner=new ScannerDialog();
        scanner.show();
        scanner.getWindow().setLayout(-1,-1);
    }

    final class ScannerDialog extends Dialog implements TextureView.SurfaceTextureListener {
        final TextureView preview;
        final TextView hint;
        Camera camera;
        boolean decoding;
        long lastFrame;
        int width,height;
        final Runnable help=()->showHint("请将二维码移到画面中央，轻点画面对焦，或手动输入");
        void showHint(String message){if(scanner==this)hint.setText(message);}
        ScannerDialog(){
            super(Dial.this,android.R.style.Theme_Material_NoActionBar);
            LinearLayout root=new LinearLayout(Dial.this);
            root.setOrientation(LinearLayout.VERTICAL);
            root.setPadding(dp(18),dp(46),dp(18),dp(44));
            root.setBackgroundColor(BG);
            line(root,"扫码连接圆屏",23,WHITE,0);
            hint=line(root,"将圆屏上的二维码放在画面中央",15,MINT,12);
            hint.setMinHeight(dp(58));
            preview=new TextureView(Dial.this);
            preview.setSurfaceTextureListener(this);
            preview.setOnClickListener(v->focus());
            root.addView(preview,new LinearLayout.LayoutParams(-1,0,1));
            button(root,"手动输入设备和密码",PANEL,v->{dismiss();manual();});
            button(root,"取消扫码",PANEL,v->cancel());
            setContentView(root);
            getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
            setOnCancelListener(d->{if(scanner==this||scanner==null&&!pending)status.setText("已取消扫码，可重新扫码或一键连接");});
            main.postDelayed(help,6500);
        }
        public void dismiss(){
            if(scanner==this)scanner=null;
            main.removeCallbacks(help);
            releaseCamera();
            super.dismiss();
        }
        void releaseCamera(){
            Camera c=camera;camera=null;
            if(c==null)return;
            try{c.setPreviewCallback(null);c.stopPreview();}catch(RuntimeException ignored){}
            c.release();
        }
        void fail(){
            if(scanner!=this)return;
            dismiss();
            Toast.makeText(Dial.this,"相机启动失败，请检查相机权限或手动配对",Toast.LENGTH_LONG).show();
            manual();
        }
        void focus(){
            if(camera==null)return;
            try{
                camera.cancelAutoFocus();
                camera.autoFocus((ok,c)->{
                    if(c==camera){
                        showHint(ok?"已对焦，保持二维码在画面中央":"请稍微拉远手机后再次点按");
                        try{c.cancelAutoFocus();}catch(RuntimeException ignored){}
                    }
                });
            }catch(RuntimeException ignored){showHint("请稍微拉远手机，让二维码清晰显示");}
        }
        void fit(int w,int h){
            if(w<=0||h<=0||width<=0||height<=0)return;
            float scale=Math.max((float)w/width,(float)h/height);
            Matrix m=new Matrix();
            m.setScale(scale*width/w,scale*height/h,w/2f,h/2f);
            preview.setTransform(m);
        }
        public void onSurfaceTextureAvailable(SurfaceTexture t,int w,int h){
            if(scanner!=this)return;
            try{
                Camera.CameraInfo info=new Camera.CameraInfo();
                int index=0;
                for(;index<Camera.getNumberOfCameras();index++){
                    Camera.getCameraInfo(index,info);
                    if(info.facing==Camera.CameraInfo.CAMERA_FACING_BACK)break;
                }
                if(index==Camera.getNumberOfCameras()){fail();return;}
                camera=Camera.open(index);
                int rotation=Dial.this.getWindowManager().getDefaultDisplay().getRotation()*90;
                int orientation=(info.orientation-rotation+360)%360;
                camera.setDisplayOrientation(orientation);
                camera.setPreviewTexture(t);
                camera.setErrorCallback((e,c)->{if(camera==c)fail();});
                Camera.Parameters p=camera.getParameters();
                Camera.Size best=null;
                for(Camera.Size s:p.getSupportedPreviewSizes()){
                    if(s.width>1600||s.height>1200)continue;
                    if(best==null||Math.abs(s.width-1280)<Math.abs(best.width-1280))best=s;
                }
                if(best!=null)p.setPreviewSize(best.width,best.height);
                p.setPreviewFormat(ImageFormat.NV21);
                List<String> modes=p.getSupportedFocusModes();
                if(modes.contains(Camera.Parameters.FOCUS_MODE_CONTINUOUS_PICTURE))
                    p.setFocusMode(Camera.Parameters.FOCUS_MODE_CONTINUOUS_PICTURE);
                else if(modes.contains(Camera.Parameters.FOCUS_MODE_CONTINUOUS_VIDEO))
                    p.setFocusMode(Camera.Parameters.FOCUS_MODE_CONTINUOUS_VIDEO);
                else if(modes.contains(Camera.Parameters.FOCUS_MODE_AUTO))
                    p.setFocusMode(Camera.Parameters.FOCUS_MODE_AUTO);
                try{camera.setParameters(p);}catch(RuntimeException unsupported){
                    p=camera.getParameters();p.setPreviewFormat(ImageFormat.NV21);camera.setParameters(p);
                }
                Camera.Size frame=camera.getParameters().getPreviewSize();
                width=orientation%180==0?frame.width:frame.height;
                height=orientation%180==0?frame.height:frame.width;
                fit(w,h);
                camera.setPreviewCallback((data,c)->{
                    if(c!=camera||scanner!=this||decoding||data==null||data.length<frame.width*frame.height)return;
                    long now=SystemClock.elapsedRealtime();
                    if(now-lastFrame<125)return;
                    decoding=true;lastFrame=now;
                    // The camera owns the preview buffer. Only the Y plane is needed.
                    byte[] luminance=Arrays.copyOf(data,frame.width*frame.height);
                    decoder.execute(()->{
                        try{
                            String raw=PairCode.read(luminance,frame.width,frame.height);
                            if(raw!=null)main.post(()->identified(raw));
                        }catch(RuntimeException e){main.post(()->showHint("画面解析失败，请重试或手动输入"));}
                        finally{main.post(()->decoding=false);}
                    });
                });
                camera.startPreview();
                if(Camera.Parameters.FOCUS_MODE_AUTO.equals(p.getFocusMode()))focus();
            }catch(IOException|RuntimeException e){fail();}
        }
        void identified(String raw){
            if(scanner!=this||!isShowing())return;
            PairCode code=PairCode.parse(raw);
            if(code==null){showHint("不是圆屏配对码，请扫码表或相册内的二维码");return;}
            dismiss();
            pair(code.ssid,code.key);
        }
        public boolean onSurfaceTextureDestroyed(SurfaceTexture t){releaseCamera();return true;}
        public void onSurfaceTextureSizeChanged(SurfaceTexture t,int w,int h){fit(w,h);}
        public void onSurfaceTextureUpdated(SurfaceTexture t){}
    }
    protected void onActivityResult(int request,int result,Intent data){
        super.onActivityResult(request,result,data);
        if(request==8||request==9){
            if(!pending||settingsAttempt!=attempt)return;
            if(request==9){findExisting(Step.MANUAL,10000);return;}
            if(result!=RESULT_OK){
                connectionFailed("系统未确认保存 "+ssid+"，可手动选择后返回助手");
                return;
            }
            ArrayList<Integer> results=data==null?null:data.getIntegerArrayListExtra(Settings.EXTRA_WIFI_NETWORK_RESULT_LIST);
            if(results!=null&&results.contains(Settings.ADD_WIFI_RESULT_ADD_OR_UPDATE_FAILED))requestLocal();
            else findExisting(Step.SAVED,12000);
            return;
        }
        if(request==6||request==7){
            if(pending&&settingsAttempt==attempt)join(request);
            return;
        }
        if(request!=5||result!=RESULT_OK||data==null||data.getData()==null||busy)return;
        if(!connected||network==null||pickerAttempt!=attempt){sendState.setText("连接已变化，请重新选择文件");return;}
        if(editor!=null)return;
        editor=new RoundEditor(this);
        editor.open(data.getData());
    }
}
