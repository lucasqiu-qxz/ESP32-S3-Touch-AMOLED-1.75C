package com.roundlink.dial;

/** Source edges are fractions of the original. Screen coordinates use one dial diameter. */
final class RoundCrop {
    static final int LEFT=1, TOP=2, RIGHT=4, BOTTOM=8, MOVE=16;
    static final float MAX_ZOOM=6f;
    final int width,height;
    float left=0,top=0,right=1,bottom=1;
    float zoom=1,dx=0,dy=0;

    RoundCrop(int w,int h){
        if(w<=0||h<=0)throw new IllegalArgumentException();
        width=w;height=h;
    }
    RoundCrop(RoundCrop original){
        this(original.width,original.height);
        left=original.left;top=original.top;right=original.right;bottom=original.bottom;
        zoom=original.zoom;dx=original.dx;dy=original.dy;
    }
    static float clamp(float value,float lo,float hi){return Math.max(lo,Math.min(value,hi));}
    float cropWidth(){return (right-left)*width;}
    float cropHeight(){return (bottom-top)*height;}
    float shortSide(){return Math.min(cropWidth(),cropHeight());}
    // Fit the diagonal, since a rectangle that fits in a square can lose its corners on a dial.
    float minZoom(){return shortSide()/(float)Math.hypot(cropWidth(),cropHeight());}
    void center(boolean fit){
        dx=dy=0;
        zoom=fit?minZoom():1;
    }
    float spanX(){return width*zoom/shortSide();}
    float spanY(){return height*zoom/shortSide();}
    float originX(){return .5f+dx-(left+right)*.5f*spanX();}
    float originY(){return .5f+dy-(top+bottom)*.5f*spanY();}
    // Keep the point under the pinch midpoint fixed, then apply translation.
    void transform(float target,float focusX,float focusY,float moveX,float moveY){
        float next=clamp(target,minZoom(),MAX_ZOOM),ratio=next/zoom;
        zoom=next;
        // A smaller picture can move within its black margins. A larger one
        // must continue covering the dial when dragged to its limit.
        float limitX=Math.abs((right-left)*spanX()-1)*.5f;
        float limitY=Math.abs((bottom-top)*spanY()-1)*.5f;
        dx=clamp(focusX+(dx-focusX)*ratio+moveX,-limitX,limitX);
        dy=clamp(focusY+(dy-focusY)*ratio+moveY,-limitY,limitY);
    }
    float zoomAt(float progress){
        return (float)(minZoom()*Math.pow(MAX_ZOOM/minZoom(),progress));
    }
    float progress(){
        return (float)(Math.log(zoom/minZoom())/Math.log(MAX_ZOOM/minZoom()));
    }
    int hit(float x,float y,float padX,float padY){
        if(x<left-padX||x>right+padX||y<top-padY||y>bottom+padY)return 0;
        int edge=0;
        if(Math.min(Math.abs(x-left),Math.abs(x-right))<=Math.min(padX,(right-left)*.35f))
            edge|=x<(left+right)*.5f?LEFT:RIGHT;
        if(Math.min(Math.abs(y-top),Math.abs(y-bottom))<=Math.min(padY,(bottom-top)*.35f))
            edge|=y<(top+bottom)*.5f?TOP:BOTTOM;
        if(edge!=0)return edge;
        return x>=left&&x<=right&&y>=top&&y<=bottom?MOVE:0;
    }
    void trim(int edge,float deltaX,float deltaY){
        if(edge==MOVE){
            float x=clamp(deltaX,-left,1-right),y=clamp(deltaY,-top,1-bottom);
            left+=x;right+=x;top+=y;bottom+=y;
        }else{
            if((edge&LEFT)!=0)left=clamp(left+deltaX,0,right-.08f);
            if((edge&RIGHT)!=0)right=clamp(right+deltaX,left+.08f,1);
            if((edge&TOP)!=0)top=clamp(top+deltaY,0,bottom-.08f);
            if((edge&BOTTOM)!=0)bottom=clamp(bottom+deltaY,top+.08f,1);
        }
        center(false);
    }
}
