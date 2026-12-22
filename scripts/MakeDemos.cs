// Build the two original, indexed 240 px loops with the Windows WIC encoders.
using System;
using System.IO;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Collections.Generic;

class MakeDemos {
    const int W=240, N=36;
    const double Tau=Math.PI*2;
    static Color Hex(int c) {return Color.FromRgb((byte)(c>>16),(byte)(c>>8),(byte)c);}
    static BitmapPalette Palette(bool planet) {
        var result = new List<Color>();
        int[] stops = planet
            ? new[] {0x071020,0x16254c,0x3c3989,0x7852ce,0xe45a9e,0xff9360,0xffdf91,0xfff9de}
            : new[] {0x070d20,0x173f8c,0x146fd9,0x19f6e8,0xd2fff0,0xd36dff,0xff398e,0xffcb63};
        for (int i=0;i<256;i++) {
            double k=i*7.0/255; int j=Math.Min(6,(int)k);
            var a=Hex(stops[j]); var b=Hex(stops[j+1]); k-=j;
            result.Add(Color.FromRgb((byte)(a.R*(1-k)+b.R*k),(byte)(a.G*(1-k)+b.G*k),(byte)(a.B*(1-k)+b.B*k)));
        }
        return new BitmapPalette(result);
    }

    static void Orb(byte[] pixels, double x,double y,int r,int color) {
        for (int j=-r;j<=r;j++) for(int i=-r;i<=r;i++) {
            double q=(i*i+j*j)/(double)(r*r);
            int xx=(int)Math.Round(x+i), yy=(int)Math.Round(y+j);
            if(q>1 || xx<0 || yy<0 || xx>=W || yy>=W) continue;
            pixels[yy*W+xx]=(byte)Math.Max(2, color - (int)(q*28+i*16.0/r+j*12.0/r));
        }
    }
    static void Planet(byte[] p, double t) {
        var rng=new Random(73);
        for (int i=0;i<90;i++) p[rng.Next(W*W)]=(byte)(40+75*(1+Math.Sin(t+i)));
        double u=102*Math.Cos(t), v=34*Math.Sin(t);
        if(v<0) Orb(p,120+u*.92+v*.39,120-u*.39+v*.92,9,225);
        for (int y=-119;y<120;y++) for (int x=-119;x<120;x++) {
            double a=x*.92-y*.39, b=y*.92+x*.39;
            double ring=Math.Sqrt(a*a+b*b*10);
            int idx=(y+120)*W+x+120;
            double d=56*56-a*a-b*b;
            if(d>=0) {
                double z=Math.Sqrt(d);
                double light=Math.Max(0,(-a*.48-b*.60+z*.64)/56);
                double stripe=11*Math.Sin(b*.34+2*Math.Cos(t+Math.Atan2(a,z)*2)) + 6*Math.Sin(b*.64+t);
                p[idx]=(byte)Math.Max(14,Math.Min(247,44+169*light+stripe));
            }
            if((d<0 || b>0) && ((ring>68&&ring<83)||(ring>87&&ring<97)||Math.Abs(ring-102)<1.4))
                p[idx]=(byte)(ring<83?172:ring<97?216:110);
        }
        if(v>=0) Orb(p,120+u*.92+v*.39,120-u*.39+v*.92,9,225);
    }
    static void Knot(byte[] p, double t) {
        var coords=new List<double[]>();
        for(int i=0;i<400;i++) {
            double a=Tau*i/400.0;
            double r=68+26*Math.Cos(3*a+t);
            double x=r*Math.Cos(2*a), y=r*Math.Sin(2*a), z=33*Math.Sin(3*a+t);
            coords.Add(new[]{120+x,120+y*.88-z*.48,y*.48+z*.88,a});
        }
        coords.Sort((a,b)=>a[2].CompareTo(b[2]));
        foreach(var c in coords)
            Orb(p,c[0],c[1],10,(int)(155+80*Math.Sin(c[3]*2-t)+c[2]*.13));
    }
    static void Save(bool planet) {
        BitmapEncoder enc=planet?(BitmapEncoder)new TiffBitmapEncoder{Compression=TiffCompressOption.Lzw}:new GifBitmapEncoder();
        var palette=Palette(planet);
        for(int n=0;n<N;n++) {
            byte[] p=new byte[W*W];
            if(planet) Planet(p,Tau*n/N); else Knot(p,Tau*n/N);
            // Keep flat runs long on the small panel.
            for(int i=0;i<p.Length;i++) p[i]=(byte)(p[i]&0xf8);
            var frame=BitmapSource.Create(W,W,96,96,PixelFormats.Indexed8,palette,p,W);
            BitmapMetadata meta=null;
            if(!planet) {
                meta=new BitmapMetadata("gif");
                meta.SetQuery("/grctlext/Delay",(ushort)6);
                meta.SetQuery("/grctlext/Disposal",(byte)1);
            }
            enc.Frames.Add(BitmapFrame.Create(frame,null,meta,null));
        }
        string path="media/"+(planet?"orbit.tif":"ribbon.gif");
        using(var file=File.Create(path)) enc.Save(file);
        using(var stream=File.OpenRead(path)) {
            var decoded=BitmapDecoder.Create(stream,BitmapCreateOptions.PreservePixelFormat,BitmapCacheOption.OnLoad);
            Console.WriteLine("{0}: {1} frames, {2}, {3} bytes",path,decoded.Frames.Count,decoded.Frames[0].Format,stream.Length);
            if(decoded.Frames.Count!=N) throw new Exception("Incomplete animation");
            uint hash=2166136261;
            foreach(var frame in decoded.Frames) {
                var px=new byte[W*W];
                frame.CopyPixels(px,W,0);
                foreach(byte index in px) hash=unchecked((hash ^ index) * 16777619);
            }
            Console.WriteLine("Index checksum: {0:x8}",hash);
        }
    }
    [STAThread] static void Main() { Directory.CreateDirectory("media"); Save(true); Save(false); }
}
