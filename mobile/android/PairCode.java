package com.roundlink.dial;

import com.google.zxing.*;
import com.google.zxing.common.HybridBinarizer;
import com.google.zxing.qrcode.QRCodeReader;
import java.util.Collections;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** QR decoding shared by the camera and the host-side framebuffer test. */
final class PairCode {
    private static final Pattern WIFI=Pattern.compile(
        "WIFI:T:WPA;S:(DIAL-[A-F0-9]{4});P:([0-9]{9});(?:H:false;)?;?");
    final String ssid, key;
    private PairCode(String id,String password){ssid=id;key=password;}

    static PairCode parse(String text) {
        Matcher m=WIFI.matcher(text.trim());
        return m.matches()?new PairCode(m.group(1),m.group(2)):null;
    }

    static String read(byte[] y,int width,int height) {
        if(width<64||height<64||y==null||y.length<width*height)return null;
        int side=Math.min(width,height);
        // First ignore the bright dial rim and the text around the viewfinder.
        // Retry the full frame when the QR isn't centred.
        for(int size:new int[]{side*3/4,0}){
            int w=size==0?width:size,h=size==0?height:size;
            LuminanceSource frame=new PlanarYUVLuminanceSource(y,width,height,(width-w)/2,(height-h)/2,w,h,false);
            try {
                BinaryBitmap b=new BinaryBitmap(new HybridBinarizer(frame));
                return new QRCodeReader().decode(b,Collections.singletonMap(DecodeHintType.TRY_HARDER,Boolean.TRUE)).getText();
            }catch(ReaderException unreadable){ /* next crop or camera frame */ }
        }
        return null;
    }
}
