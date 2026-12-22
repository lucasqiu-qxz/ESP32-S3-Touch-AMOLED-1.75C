package com.roundlink.dial;

import java.util.Random;
import static com.roundlink.dial.RoundCrop.*;

public final class RoundCropTest {
    private static void check(boolean ok){
        if(!ok)throw new AssertionError();
    }
    private static void near(float a,float b){
        if(Math.abs(a-b)>.0001f||!Float.isFinite(a))throw new AssertionError(a+" != "+b);
    }
    private static void invariant(RoundCrop c){
        check(c.left>=0&&c.right<=1&&c.top>=0&&c.bottom<=1);
        check(c.right-c.left>=.07999f&&c.bottom-c.top>=.07999f);
        check(c.zoom>=c.minZoom()&&c.zoom<=MAX_ZOOM);
        near(c.zoomAt(c.progress()),c.zoom);
        near(c.spanX()/c.width,c.spanY()/c.height);
        float x0=c.originX()+c.left*c.spanX(),x1=c.originX()+c.right*c.spanX();
        float y0=c.originY()+c.top*c.spanY(),y1=c.originY()+c.bottom*c.spanY();
        if(c.zoom>=1)check(x0<=.0001f&&x1>=.9999f&&y0<=.0001f&&y1>=.9999f);
        if(c.zoom==c.minZoom()&&c.dx==0&&c.dy==0)
            near((float)Math.hypot(x1-x0,y1-y0),1);
    }
    public static void main(String[] args){
        RoundCrop wide=new RoundCrop(1600,800);
        near(wide.originX(),-.5f);near(wide.originY(),0);
        wide.transform(1,0,0,4,2);
        near(wide.originX(),0);near(wide.originY(),0);
        wide.transform(1,0,0,-4,-2);
        near(wide.originX(),-1);
        wide.center(true);invariant(wide);
        wide.transform(wide.zoom,0,0,0,.1f);near(wide.dy,.1f);
        RoundCrop tall=new RoundCrop(500,1500);
        near(tall.originX(),0);near(tall.originY(),-1);
        tall.transform(2,.25f,-.25f,0,0);
        near(tall.originX()+tall.spanX()*.75f,.75f);
        near(tall.originY()+tall.spanY()*(1.25f/3),.25f);
        RoundCrop edit=new RoundCrop(tall);
        check(edit.hit(0,0,.04f,.04f)==(TOP|LEFT));
        check(edit.hit(1,.5f,.04f,.04f)==RIGHT);
        check(edit.hit(.5f,1,.04f,.04f)==BOTTOM);
        check(edit.hit(.5f,.5f,.04f,.04f)==MOVE);
        edit.trim(TOP|LEFT,.1f,.25f);
        edit.trim(BOTTOM|RIGHT,-.2f,-.25f);
        near(edit.cropWidth(),350);near(edit.cropHeight(),750);
        near(edit.originX()+edit.left*edit.spanX(),0);
        near(edit.originX()+edit.right*edit.spanX(),1);
        edit.trim(MOVE,10,-10);near(edit.right,1);near(edit.top,0);
        near(edit.cropWidth(),350);near(edit.cropHeight(),750);
        near(tall.zoom,2);near(tall.left,0);near(tall.top,0);
        Random rng=new Random(175);
        for(int[] size:new int[][]{{466,466},{240,240},{4000,3000},{1080,1920},{5000,220},{250,5500}}){
            RoundCrop crop=new RoundCrop(size[0],size[1]);
            for(int i=0;i<1000;i++){
                if(i%17==0)crop.trim(new int[]{LEFT,RIGHT,TOP,BOTTOM,LEFT|BOTTOM,RIGHT|TOP,MOVE}[rng.nextInt(7)],
                    rng.nextFloat()-.5f,rng.nextFloat()-.5f);
                if(i%19==0)crop.center(true);
                invariant(crop);
                crop.transform(rng.nextFloat()*8,rng.nextFloat()-.5f,rng.nextFloat()-.5f,
                    rng.nextFloat()*3-1.5f,rng.nextFloat()*3-1.5f);
                invariant(crop);
            }
        }
        System.out.println("PASS round fit, pinch anchor, four edges, corners, translation, cancel, 6000 crop operations");
    }
}
