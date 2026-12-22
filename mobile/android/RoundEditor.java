package com.roundlink.dial;

import android.app.Dialog;
import android.content.res.ColorStateList;
import android.graphics.Bitmap;
import android.graphics.Typeface;
import android.net.Network;
import android.net.Uri;
import android.os.SystemClock;
import android.view.*;
import android.widget.*;
import java.io.IOException;
import java.util.Locale;
import static com.roundlink.dial.Dial.*;

/** A preview session belongs to exactly one verified device connection. */
final class RoundEditor extends Dialog {
    private final Dial host;
    private final int session;
    private final Network network;
    private final String device;
    private final RoundMedia media=new RoundMedia();
    private final RoundPreview preview;
    private final TextView title,info,hint,percent,time;
    private final LinearLayout tools,zoomRow,timeline;
    private final Button reset,cancel,confirm,play;
    private final SeekBar zoom,seek;
    private boolean ready,exporting,playing,decoding;
    private volatile boolean closed;
    private int requested,shown;
    private final Runnable advance=()->{
        if(playing)selectFrame((shown+1)%media.frames);
    };

    RoundEditor(Dial host){
        super(host,android.R.style.Theme_Material_NoActionBar);
        this.host=host;
        session=host.attempt;
        network=host.network;
        device=host.attached;
        setCanceledOnTouchOutside(false);
        LinearLayout root=new LinearLayout(host);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(BG);
        root.setOnApplyWindowInsetsListener((v,i)->{
            v.setPadding(host.dp(16),i.getSystemWindowInsetTop()+host.dp(10),
                host.dp(16),i.getSystemWindowInsetBottom()+host.dp(12));
            return i;
        });
        LinearLayout header=row(root,0);
        title=label(header,"圆屏预览",22,WHITE);
        title.setLayoutParams(new LinearLayout.LayoutParams(0,-2,1));
        title.setTypeface(Typeface.DEFAULT_BOLD);
        reset=action(header,"重置",PANEL,0,v->previewReset());
        info=host.line(root,"正在读取所选文件…",13,MUTED,6);
        ScrollView scroll=new ScrollView(host);
        scroll.setFillViewport(true);
        root.addView(scroll,new LinearLayout.LayoutParams(-1,0,1));
        LinearLayout body=new LinearLayout(host);
        body.setOrientation(LinearLayout.VERTICAL);
        scroll.addView(body);
        preview=new RoundPreview(host,this::updateZoom);
        LinearLayout.LayoutParams area=new LinearLayout.LayoutParams(-1,host.dp(214),1);
        area.topMargin=host.dp(10);
        body.addView(preview,area);
        hint=host.line(body,"",14,MUTED,8);
        hint.setGravity(Gravity.CENTER);
        timeline=row(body,6);
        play=action(timeline,"播放",PANEL,0,v->togglePlayback());
        seek=slider(timeline,value->{pause();selectFrame(value);});
        time=label(timeline,"",12,MUTED);
        zoomRow=row(body,6);
        label(zoomRow,"缩放",14,WHITE);
        zoom=slider(zoomRow,value->{
            RoundCrop c=preview.crop();
            c.transform(c.zoomAt(value/1000f),0,0,0,0);
            updateZoom();preview.invalidate();
        });
        zoom.setMax(1000);
        percent=label(zoomRow,"100%",14,MINT);
        percent.setMinWidth(host.dp(50));percent.setGravity(Gravity.END|Gravity.CENTER_VERTICAL);
        tools=row(body,4);
        action(tools,"裁边",PANEL,1,v->{pause();preview.startTrim();refresh();});
        action(tools,"铺满圆屏",PANEL,1,v->center(false));
        action(tools,"完整显示",PANEL,1,v->center(true));
        LinearLayout footer=row(root,14);
        cancel=action(footer,"取消",PANEL,1,v->cancel());
        confirm=action(footer,"确认投放",MINT,2,v->accept());
        setContentView(root);
        refresh();
    }
    private LinearLayout row(LinearLayout parent,int spacing){
        LinearLayout bar=new LinearLayout(host);
        bar.setGravity(Gravity.CENTER_VERTICAL);
        host.add(parent,bar,-2,spacing);
        return bar;
    }
    private TextView label(LinearLayout bar,String text,int size,int color){
        TextView t=new TextView(host);
        t.setTextSize(size);t.setTextColor(color);t.setText(text);
        bar.addView(t,new LinearLayout.LayoutParams(-2,-2));
        return t;
    }
    private Button action(LinearLayout bar,String text,int color,float weight,View.OnClickListener click){
        Button button=new Button(host);
        button.setText(text);button.setTextSize(15);button.setTextColor(color==MINT?BG:WHITE);
        button.setBackground(host.shape(color,22));
        button.setMinimumWidth(0);button.setMinWidth(0);
        button.setPadding(host.dp(8),0,host.dp(8),0);
        button.setOnClickListener(click);
        LinearLayout.LayoutParams params=new LinearLayout.LayoutParams(weight==0?-2:0,host.dp(48),weight);
        if(bar.getChildCount()>0)params.leftMargin=host.dp(8);
        bar.addView(button,params);
        return button;
    }
    interface Slide { void change(int value); }
    private SeekBar slider(LinearLayout bar,Slide input){
        SeekBar slider=new SeekBar(host);
        slider.setThumbTintList(ColorStateList.valueOf(MINT));
        slider.setProgressTintList(ColorStateList.valueOf(MINT));
        slider.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){
            public void onProgressChanged(SeekBar b,int value,boolean fromUser){if(fromUser)input.change(value);}
            public void onStartTrackingTouch(SeekBar b){}
            public void onStopTrackingTouch(SeekBar b){}
        });
        bar.addView(slider,new LinearLayout.LayoutParams(0,host.dp(44),1));
        return slider;
    }
    void open(Uri uri){
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        show();
        getWindow().setLayout(-1,-1);
        host.send.setEnabled(false);
        host.sendState.setText("正在预览，确认后才会投放");
        host.worker.execute(()->{
            try{
                if(closed)return;
                Bitmap bitmap=media.open(host,uri);
                host.main.post(()->{
                    if(closed)return;
                    preview.showFrame(bitmap);
                    seek.setMax(media.frames-1);updateTime();
                    info.setText(media.frames==1?"照片  ·  466 × 466  ·  "+device:
                        "无声视频  ·  240 × 240  ·  8 帧/秒  ·  最长 12 秒");
                    ready=true;refresh();
                });
            }catch(Exception|OutOfMemoryError error){
                host.main.post(()->{
                    if(closed)return;
                    info.setText("预览失败");
                    hint.setText("请检查文件是否可用，或换一张照片或视频");
                });
            }
        });
    }
    private void previewReset(){
        preview.reset();
        updateZoom();
    }
    private void center(boolean fit){
        preview.crop().center(fit);
        preview.invalidate();updateZoom();
    }
    private void updateZoom(){
        RoundCrop c=preview.crop();
        zoom.setProgress(Math.round(1000*c.progress()));
        percent.setText(Math.round(c.zoom*100)+"%");
    }
    private void refresh(){
        boolean trim=preview.trimming(),editable=ready&&!exporting;
        title.setText(trim?"裁剪边缘":"圆屏预览");
        reset.setVisibility(editable?View.VISIBLE:View.GONE);
        preview.setEnabled(editable);
        tools.setVisibility(editable&&!trim?View.VISIBLE:View.GONE);
        zoomRow.setVisibility(tools.getVisibility());
        timeline.setVisibility(editable&&!trim&&media.frames>1?View.VISIBLE:View.GONE);
        confirm.setEnabled(editable);confirm.setAlpha(editable?1:.5f);
        cancel.setEnabled(!exporting);cancel.setAlpha(exporting?.5f:1);
        cancel.setText(trim?"返回":"取消");
        confirm.setText(trim?"应用裁边":exporting?"处理中…":"确认投放");
        if(editable){
            hint.setText(trim?"拖动四边或四角裁剪，拖动中间移动选区":"单指拖动画面，双指缩放。只投放圆内的内容。");
            updateZoom();
        }
    }
    private void updateTime(){
        time.setText(String.format(Locale.ROOT,"%.1f / %.1f s",shown/8f,media.frames/8f));
    }
    private void togglePlayback(){
        if(playing){pause();return;}
        playing=true;play.setText("暂停");
        if(!decoding)advance.run();
    }
    void pause(){
        playing=false;play.setText("播放");
        host.main.removeCallbacks(advance);
    }
    // Coalesce rapid scrub requests. Only one decoded preview is queued at a time.
    private void selectFrame(int index){
        requested=index;
        if(decoding)return;
        if(index==shown){
            if(playing)host.main.postDelayed(advance,125);
            return;
        }
        decoding=true;
        long start=SystemClock.uptimeMillis();
        host.worker.execute(()->{
            if(closed)return;
            try{
                Bitmap bitmap=media.frame(index);
                host.main.post(()->{
                    decoding=false;
                    if(closed||exporting)return;
                    if(requested!=index){selectFrame(requested);return;}
                    preview.showFrame(bitmap);shown=index;seek.setProgress(index);updateTime();
                    if(playing)host.main.postAtTime(advance,start+125);
                });
            }catch(Exception|OutOfMemoryError error){
                host.main.post(()->{
                    decoding=false;
                    if(closed||exporting)return;
                    pause();seek.setProgress(shown);
                    hint.setText("无法预览此帧，请拖动进度条查看其他位置");
                });
            }
        });
    }
    private void accept(){
        if(!ready||exporting)return;
        if(preview.trimming()){preview.finishTrim(true);refresh();return;}
        pause();
        RoundCrop snapshot=new RoundCrop(preview.crop());
        exporting=true;host.busy=true;refresh();
        hint.setText("正在准备画面…");
        host.worker.execute(()->{
            String failure=null;
            try{
                byte[] bytes=media.encode(snapshot,(i,total)->{
                    if(closed||session!=host.attempt)throw new InterruptedException();
                    host.main.post(()->{if(!closed)hint.setText("正在转换  "+i+" / "+total);});
                });
                if(closed||session!=host.attempt)return;
                if(Dial.probe(network,device)==null)failure="圆屏未响应，请确认连接后重试";
                else{
                    if(closed||session!=host.attempt)return;
                    host.main.post(()->{if(!closed)hint.setText("正在投放，请保持连接…");});
                    try{
                        if(!"saved".equals(Dial.http(network,"/media",bytes)))failure="圆屏未保存，请检查剩余容量";
                    }catch(IOException e){failure="投放失败，请检查连接或重试";}
                }
            }catch(InterruptedException cancelled){return;}
            catch(IOException e){failure=e.getMessage()==null?"画面编码失败":e.getMessage();}
            catch(RuntimeException|OutOfMemoryError e){failure="转换失败，请尝试其他照片或视频";}
            final String error=failure;
            host.main.post(()->{
                if(closed)return;
                exporting=false;host.busy=false;
                if(error!=null){refresh();hint.setText(error);return;}
                dismiss();
                host.sendState.setText("已保存，打开圆屏相册即可查看");
            });
        });
    }
    @Override public void cancel(){
        if(exporting)return;
        if(preview.trimming()){preview.finishTrim(false);refresh();return;}
        super.cancel();
    }
    @Override public void dismiss(){
        if(closed)return;
        closed=true;pause();
        host.editor=null;
        if(exporting)host.busy=false;
        host.send.setEnabled(host.connected);
        host.sendState.setText("未投放，选择照片或视频可重新预览");
        host.worker.execute(media::release);
        super.dismiss();
    }
}
