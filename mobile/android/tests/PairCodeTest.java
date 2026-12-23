package com.roundlink.dial;

import java.nio.file.*;
import java.util.Arrays;
import com.google.zxing.BarcodeFormat;
import com.google.zxing.common.BitMatrix;
import com.google.zxing.qrcode.QRCodeWriter;

// CI generates a test QR. An optional private USB framebuffer stays local.
public final class PairCodeTest {
    private static byte[] sample() throws Exception {
        BitMatrix qr = new QRCodeWriter().encode("WIFI:T:WPA;S:DIAL-012F;P:123456789;;",
                                                BarcodeFormat.QR_CODE, 466, 466);
        byte[] frame = new byte[466*466*2];
        for (int y=0; y<466; y++) for (int x=0; x<466; x++) {
            if (!qr.get(x,y)) {
                int pos = 2*(y*466+x);
                frame[pos] = frame[pos+1] = (byte)255;
            }
        }
        return frame;
    }

    private static void check(boolean passed){
        if(!passed)throw new AssertionError("Unexpected pairing result");
    }
    public static void main(String[] args)throws Exception {
        check(PairCode.parse("WIFI:T:WPA;S:DIAL-012F;P:123456789;;")!=null);
        check(PairCode.parse("WIFI:T:WPA;S:DIAL-012F;P:123456789;H:false;;")!=null);
        check(PairCode.parse("WIFI:T:WPA;S:OTHER;P:123456789;;")==null);
        check(PairCode.parse("WIFI:T:WPA;S:DIAL-012F;P:12345678;;")==null);
        check(PairCode.parse("https://example.org/")==null);
        check(PairCode.read(new byte[0],1280,720)==null);
        byte[] raw=args.length == 0 ? sample() : Files.readAllBytes(Paths.get(args[0]));
        check(raw.length==466*466*2);
        byte[] gray=new byte[466*466];
        for(int i=0;i<gray.length;i++){
            int px=(raw[2*i]&255)|((raw[2*i+1]&255)<<8);
            gray[i]=(byte)((px>>3)&252);
        }
        String payload=PairCode.read(gray,466,466);
        check(payload!=null&&PairCode.parse(payload)!=null);
        for(int side:new int[]{300,466,612}){
            byte[] camera=new byte[1280*720];
            Arrays.fill(camera,(byte)95);
            for(int y=0;y<side;y++)for(int x=0;x<side;x++)
                camera[(360-side/2+y)*1280+640-side/2+x]=gray[(y*466/side)*466+x*466/side];
            for(int rotation=0;rotation<4;rotation++){
                check(payload.equals(PairCode.read(camera,1280,720)));
                byte[] next=camera.clone();
                for(int y=0;y<side;y++)for(int x=0;x<side;x++)
                    next[(360-side/2+x)*1280+640-side/2+side-1-y]=camera[(360-side/2+y)*1280+640-side/2+x];
                camera=next;
            }
        }
        System.out.println("PASS QR, 12 camera orientations/scales, format validation");
    }
}
