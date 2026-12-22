package com.roundlink.dial;

import android.graphics.*;
import android.view.MotionEvent;
import android.view.View;

/** The view and JPEG encoder use the same source-to-dial mapping. */
final class RoundPreview extends View {
    private final Dial host;
    private final Paint pen=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.FILTER_BITMAP_FLAG);
    private final RectF source=new RectF();
    private final Runnable changed;
    private Bitmap image;
    private RoundCrop crop,draft;
    private float diameter,previousX,previousY,previousSpan;
    private int handle;
    private boolean touching;

    RoundPreview(Dial host,Runnable changed){
        super(host);
        this.host=host;
        this.changed=changed;
        setMinimumHeight(host.dp(214));
        setContentDescription("圆屏取景，单指拖动，双指缩放");
    }
    void showFrame(Bitmap frame){
        image=frame;
        if(crop==null)crop=new RoundCrop(frame.getWidth(),frame.getHeight());
        invalidate();
    }
    RoundCrop crop(){return crop;}
    boolean trimming(){return draft!=null;}
    void startTrim(){
        draft=new RoundCrop(crop);
        setContentDescription("拖动四边或四角裁剪，拖动中间移动选区");
        invalidate();
    }
    void finishTrim(boolean apply){
        if(apply)crop=draft;
        draft=null;
        setContentDescription("圆屏取景，单指拖动，双指缩放");
        invalidate();
    }
    void reset(){
        if(trimming())draft=new RoundCrop(crop.width,crop.height);
        else crop=new RoundCrop(crop.width,crop.height);
        invalidate();
    }
    static void render(Canvas canvas,Bitmap bitmap,RoundCrop c,float x,float y,float size){
        Paint paint=new Paint(Paint.FILTER_BITMAP_FLAG|Paint.ANTI_ALIAS_FLAG);
        float w=size*c.spanX(),h=size*c.spanY();
        float l=x+size*c.originX(),t=y+size*c.originY();
        canvas.save();
        Path circle=new Path();
        circle.addCircle(x+size/2,y+size/2,size/2,Path.Direction.CW);
        canvas.clipPath(circle);
        canvas.drawColor(Color.BLACK);
        canvas.clipRect(l+w*c.left,t+h*c.top,l+w*c.right,t+h*c.bottom);
        canvas.drawBitmap(bitmap,null,new RectF(l,t,l+w,t+h),paint);
        canvas.restore();
    }
    @Override protected void onDraw(Canvas canvas){
        if(image==null)return;
        float cx=getWidth()/2f,cy=getHeight()/2f;
        float safe=host.dp(18);
        diameter=Math.max(1,Math.min(getWidth(),getHeight())-host.dp(10));
        if(!trimming()){
            float r=diameter/2;
            render(canvas,image,crop,cx-r,cy-r,diameter);
            pen.setStyle(Paint.Style.STROKE);
            pen.setStrokeWidth(host.dp(2));pen.setColor(Dial.MINT);
            canvas.drawCircle(cx,cy,r,pen);
            if(touching){
                pen.setStrokeWidth(1);pen.setColor(0x88ffffff);
                float span=r*.94f;
                for(int sign:new int[]{-1,1}){
                    float d=sign*r/3;
                    canvas.drawLine(cx+d,cy-span,cx+d,cy+span,pen);
                    canvas.drawLine(cx-span,cy+d,cx+span,cy+d,pen);
                }
            }
            return;
        }
        float scale=Math.min(Math.max(1,getWidth()-2*safe)/crop.width,Math.max(1,getHeight()-2*safe)/crop.height);
        float w=crop.width*scale,h=crop.height*scale;
        source.set(cx-w/2,cy-h/2,cx+w/2,cy+h/2);
        pen.setStyle(Paint.Style.FILL);pen.setColor(Color.WHITE);
        canvas.drawBitmap(image,null,source,pen);
        float l=source.left+w*draft.left,t=source.top+h*draft.top;
        float r=source.left+w*draft.right,b=source.top+h*draft.bottom;
        canvas.save();
        canvas.clipOutRect(l,t,r,b);
        canvas.drawColor(0xaa050a14);
        canvas.restore();
        pen.setStyle(Paint.Style.STROKE);pen.setColor(Dial.MINT);pen.setStrokeWidth(host.dp(2));
        canvas.drawRect(l,t,r,b,pen);
        pen.setStyle(Paint.Style.FILL);
        float radius=host.dp(5);
        for(float px:new float[]{l,r}){
            canvas.drawCircle(px,t,radius,pen);
            canvas.drawCircle(px,b,radius,pen);
            canvas.drawCircle(px,(t+b)/2,radius,pen);
        }
        canvas.drawCircle((l+r)/2,t,radius,pen);
        canvas.drawCircle((l+r)/2,b,radius,pen);
    }
    @Override public boolean onTouchEvent(MotionEvent event){
        if(image==null||!isEnabled()||diameter<=0)return false;
        int action=event.getActionMasked();
        if(action==MotionEvent.ACTION_CANCEL||action==MotionEvent.ACTION_UP){
            touching=false;handle=0;invalidate();
            getParent().requestDisallowInterceptTouchEvent(false);
            return true;
        }
        if(action==MotionEvent.ACTION_DOWN){
            getParent().requestDisallowInterceptTouchEvent(true);
            touching=true;
            if(trimming()&&source.width()>0&&source.height()>0){
                float pad=host.dp(24);
                handle=draft.hit((event.getX()-source.left)/source.width(),(event.getY()-source.top)/source.height(),
                    pad/source.width(),pad/source.height());
            }
        }
        // Rebase on every pointer transition to avoid jumps when one finger lifts.
        int skip=action==MotionEvent.ACTION_POINTER_UP?event.getActionIndex():-1;
        int first=skip==0?1:0,second=first+1;
        if(second==skip)second++;
        float x=event.getX(first),y=event.getY(first),span=0;
        if(!trimming()&&second<event.getPointerCount()){
            float bx=event.getX(second),by=event.getY(second);
            span=(float)Math.hypot(x-bx,y-by);
            x=(x+bx)/2;y=(y+by)/2;
        }
        if(action==MotionEvent.ACTION_MOVE){
            if(trimming()){
                if(handle!=0)draft.trim(handle,(x-previousX)/source.width(),(y-previousY)/source.height());
            }else{
                float ratio=previousSpan>1&&span>1?span/previousSpan:1;
                crop.transform(crop.zoom*ratio,(previousX-getWidth()/2f)/diameter,
                    (previousY-getHeight()/2f)/diameter,(x-previousX)/diameter,(y-previousY)/diameter);
                changed.run();
            }
        }
        previousX=x;previousY=y;previousSpan=span;
        invalidate();
        return true;
    }
}
