package com.roundlink.dial;

import android.content.Context;
import android.graphics.*;
import android.media.MediaMetadataRetriever;
import android.net.Uri;
import java.io.ByteArrayOutputStream;
import java.io.IOException;

/** Open, decode, encode and release on Dial's serial worker. */
final class RoundMedia {
    private MediaMetadataRetriever video;
    private Bitmap photo;
    private long durationMs;
    int frames=1;

    Bitmap open(Context context,Uri uri)throws IOException{
        String type=context.getContentResolver().getType(uri);
        if(type!=null&&type.startsWith("video/")){
            video=new MediaMetadataRetriever();
            video.setDataSource(context,uri);
            long length=Long.parseLong(video.extractMetadata(MediaMetadataRetriever.METADATA_KEY_DURATION));
            if(length<=0)throw new IOException("无法读取视频时长");
            durationMs=Math.min(12000,length);
            frames=(int)Math.max(2,(durationMs+124)/125);
        }else{
            photo=ImageDecoder.decodeBitmap(ImageDecoder.createSource(context.getContentResolver(),uri),(decoder,info,src)->{
                decoder.setAllocator(ImageDecoder.ALLOCATOR_SOFTWARE);
                android.util.Size s=info.getSize();
                int w=s.getWidth(),h=s.getHeight(),longest=Math.max(w,h);
                if(longest>2304){
                    float scale=2304f/longest;
                    decoder.setTargetSize(Math.max(1,Math.round(w*scale)),Math.max(1,Math.round(h*scale)));
                }
            });
        }
        return frame(0);
    }
    Bitmap frame(int index)throws IOException{
        if(video==null)return photo;
        long timeUs=Math.min((durationMs-1)*1000,index*125000L);
        Bitmap frame=video.getScaledFrameAtTime(timeUs,MediaMetadataRetriever.OPTION_CLOSEST,960,960);
        if(frame==null)throw new IOException("无法解码视频帧");
        return frame;
    }
    interface Progress { void update(int current,int total)throws InterruptedException; }
    byte[] encode(RoundCrop crop,Progress progress)throws IOException,InterruptedException{
        int size=frames==1?466:240;
        Bitmap tile=Bitmap.createBitmap(size,size,Bitmap.Config.ARGB_8888);
        Canvas canvas=new Canvas(tile);
        ByteArrayOutputStream out=new ByteArrayOutputStream(),jpeg=new ByteArrayOutputStream();
        try{
            for(int i=0;i<frames;i++){
                progress.update(i+1,frames);
                Bitmap bitmap=frame(i);
                try{
                    canvas.drawColor(Color.BLACK);
                    RoundPreview.render(canvas,bitmap,crop,0,0,size);
                }finally{
                    if(video!=null)bitmap.recycle();
                }
                jpeg.reset();
                if(!tile.compress(Bitmap.CompressFormat.JPEG,frames==1?89:68,jpeg))
                    throw new IOException("画面编码失败");
                int len=jpeg.size();
                if(len>512*1024||out.size()+len+4>3*1024*1024)
                    throw new IOException("超出圆屏容量限制，请选择较短的视频");
                for(int shift=0;shift<32;shift+=8)out.write(len>>shift);
                jpeg.writeTo(out);
            }
            return out.toByteArray();
        }finally{tile.recycle();}
    }
    void release(){
        photo=null;
        if(video!=null){
            try{video.release();}catch(Exception ignored){}
            video=null;
        }
    }
}
