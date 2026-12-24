#pragma once
// Included by art.hpp after the common bead drawing routines.
namespace pixpet {
constexpr const char *plotArt[][9]={
    {"....Y....",".Y.YYY.Y.","YY..Y..YY",".Y.YYY.Y.","YY..M..YY",".M.MMM.M.","..M.M.M..","BBBBBBBBB","SSSSSSSSS"},
    {"..TTTTT..",".TWWTWWT.","TWWTWWTWW","TTTTTTTTT",".WYYYYYW.",".WYBWWYW.",".WWBBWWW.",".WBYYWBW.",".BBBBBBB."},
    {"...###...","..#SSS#..",".#SSSSS#.","#SBBBBBS#","#SB###BS#","#SB#Y#BS#","SSBYYYBSS","..YYYYYY.",".YYWYYYYY"},
    {"....W..Y.","...#W#Y..","...#WY...","..#MY#...","..#Y##...","TTY......",".YTT.....","Y..TT....","T........"},
    {"....W....",".WWWWWWW.","WMMMWMMMW","WMMMWMMMW","WMMMWMMMW",".WMMWMMW.",".WMMWMMW.","..WWWWW..","....W...."},
    {"..Y....W.","...Y..WWW","..YYYY.W.","...YMY...","..Y.Y.Y..",".Y...B...","....B..Y.","...B..YYY","..B....Y."},
    {"...WWW...","..WMMMW..",".WMMWMMW.","WMMWWWMMW","WMWYYYYMW","WMMWWWMMW",".WMMWMMW.","..WMMMW..","...WWW..."},
    {"....T...Y","...TTT...","...WWW...","..WWMWW..","..WMMMW..",".TWWMWWT.",".TTWWWTT.","TT.WWW.TT","...YTY..."}
};
constexpr bool validPlots() {
    for (auto &shape:plotArt) if (!validPattern(shape,9)) return false;
    return true;
}
static_assert(validPlots());
inline void plotIcon(int x,int y,unsigned id,int scale=3) {
    if (id<2 || id>=buildingCount) return;
    static constexpr uint16_t main[]={0x4D4A,0xD308,0xA516,0xB0E6,0x22DB,0x922F,0x837E,0x1C91};
    Breed colors{nullptr,main[id-2],0x69C5,0x8C73,snow,id==9?uint16_t(0xD922):uint16_t(0xD208)};
    beads(plotArt[id-2],9,x,y,scale,colors);
}

// The colour comes from the festival. The motif selects the item's silhouette.
inline void motif(const Offer &o,int x,int y,int size) {
    int s=size/9;
    if (!s) return;
    auto c=o.color;
    auto box=[&](int u,int v,int w,int h,uint16_t color) {
        screen.fillRect(x+(u-4)*s-s/2,y+(v-4)*s-s/2,w*s,h*s,color);
    };
    auto dot=[&](int u,int v,uint16_t color) {box(u,v,1,1,color);};
    auto ball=[&](int u,int v,int r,uint16_t color) {
        screen.fillCircle(x+(u-4)*s,y+(v-4)*s,r*s,color);
    };
    auto round=[&]() {ball(4,4,4,ink);ball(4,4,3,c);dot(3,2,snow);};
    auto ears=[&]() {box(1,0,2,5,c);box(6,0,2,5,c);box(2,1,1,3,coral);box(6,1,1,3,coral);};
    auto face=[&]() {ball(4,5,3,c);box(1,4,7,3,c);dot(2,5,ink);dot(6,5,ink);dot(4,6,honey);};
    auto m=Motif(o.icon);
    switch (m) {
        case Motif::M兔:ears();face();break;
        case Motif::M狮:case Motif::M熊:
            ball(2,2,2,c);ball(6,2,2,c);face();
            if (m==Motif::M狮) {box(1,3,7,2,honey);dot(4,2,snow);box(2,7,5,1,snow);}
            break;
        case Motif::M鸡:case Motif::M鸟:
            box(3,0,2,3,coral);face();box(3,5,3,1,honey);box(0,6,2,1,snow);box(7,6,2,1,snow);break;
        case Motif::M尾:ball(4,4,4,c);ball(4,4,3,snow);dot(2,3,honey);break;
        case Motif::M镜:
            box(0,2,9,2,ink);
            for (int u:{2,6}) {ball(u,4,2,ink);ball(u,4,1,c);dot(u,3,snow);}
            break;
        case Motif::M巾:case Motif::M链:
            if (m==Motif::M巾) {box(0,2,9,3,c);box(5,4,3,4,c);box(5,6,3,1,snow);}
            else {for (int i=0;i<4;i++) {dot(i,2+i,c);dot(8-i,2+i,c);}ball(4,6,1,honey);}
            break;
        case Motif::M衣:
            for (int i=0;i<4;i++) box(3-i,i*2,3+2*i,2,c);
            box(4,1,1,7,honey);box(2,2,5,1,snow);dot(5,5,ink);break;
        case Motif::M帽:case Motif::M礼:case Motif::M尖:case Motif::M笠:
            for (int i=0;i<4;i++) {
                int r=m==Motif::M礼?2:m==Motif::M帽?2+(i>0):i;
                box(4-r,i+2,2*r+1,1,c);
            }
            if (m==Motif::M礼) box(2,1,5,1,c);
            if (m==Motif::M尖) ball(4,1,1,snow);
            box(0,6,9,1,m==Motif::M尖?snow:ink);box(3,4,2,2,honey);break;
        case Motif::M叶:case Motif::M角:
            for (int i=0;i<4;i++) {box(i,1+i,2,2,c);box(7-i,1+i,2,2,c);}
            box(4,5,1,3,c);if (m==Motif::M角) {box(1,0,1,4,c);box(7,0,1,4,c);}
            break;
        case Motif::M心:case Motif::M星:case Motif::M冠:case Motif::M结: {
            Breed colors{nullptr,c,c,c,snow,c};
            beads(m==Motif::M心?heart:m==Motif::M星?star:m==Motif::M冠?crown:bow,9,x,y,s,colors);
            break;
        }
        case Motif::M蝶:case Motif::M翼:case Motif::M糖:
            for (int i=0;i<4;i++) {
                box(i,1+i/2,1,6-i,c);box(8-i,1+i/2,1,6-i,c);
            }
            if (m==Motif::M翼) {box(1,6,2,2,c);box(6,6,2,2,c);}
            else ball(4,4,m==Motif::M糖?2:1,honey);
            break;
        case Motif::M虹:case Motif::M环:case Motif::M圈:
            for (int i=0;i<2*s;i++) screen.drawCircle(x,y,s*4-i,i<s?c:honey);
            if (m==Motif::M虹) {box(0,5,3,3,snow);box(6,5,3,3,snow);}
            if (m==Motif::M圈) {dot(3,1,snow);dot(6,6,coral);}
            break;
        case Motif::M花:case Motif::M焰:
            for (int i:{-1,1}) for (int j:{-1,1})
                if (m==Motif::M花) ball(4+2*i,4+2*j,2,c);
                else {dot(4+3*i,4+3*j,c);dot(4+i,4+j,honey);box(4+3*i,4,1,1,coral);dot(4,4+3*j,sky);}
            ball(4,4,1,honey);break;
        case Motif::M包:case Motif::M灯:
            box(2,0,5,3,ink);box(3,1,3,2,honey);box(1,2,7,6,c);
            box(1,4,7,1,honey);dot(4,5,ink);if (m==Motif::M灯) box(3,7,3,2,honey);
            break;
        case Motif::M月:
            for (int i=0;i<=4;i++) {box(i,4-i,2,1,c);box(i,4+i,2,1,c);}
            box(2,3,1,3,c);dot(6,3,honey);dot(7,6,honey);break;
        case Motif::M粽:case Motif::M舟:case Motif::M饺:
            for (int i=0;i<4;i++) box(3-i,m==Motif::M粽?2+i:7-i,3+2*i,1,c);
            box(1,5,7,1,snow);box(4,2,1,5,honey);
            if (m==Motif::M舟) {box(0,1,2,4,c);dot(1,2,ink);}
            break;
        case Motif::M鱼:ball(3,4,3,c);dot(2,3,ink);box(6,3,2,3,honey);box(8,2,1,5,c);break;
        case Motif::M鞋:
            for (int u:{1,5}) {box(u,1,3,7,c);box(u,3,3,2,honey);dot(u+1,2,coral);}
            break;
        case Motif::M幽:face();box(1,6,7,2,c);for(int i:{1,4,7}) dot(i,8,c);break;
        case Motif::M瓜:round();box(4,0,1,2,0x546A);dot(2,4,ink);dot(6,4,ink);box(3,6,3,1,ink);break;
        case Motif::M串:box(4,0,1,9,ink);ball(4,1,1,c);ball(4,3,1,honey);ball(4,5,1,coral);break;
        case Motif::M扇:case Motif::M球:case Motif::M果:
            box(4,4,1,5,ink);ball(4,3,3,c);dot(3,2,snow);
            if (m==Motif::M果) box(4,0,2,1,0x4DEB);
            if (m==Motif::M扇) box(2,4,5,1,honey);
            break;
        case Motif::M冻:case Motif::M糕:case Motif::M堡:
            box(1,4,7,4,c);box(2,2,5,3,m==Motif::M堡?honey:c);
            box(1,5,7,1,m==Motif::M堡?0x7903:snow);box(0,7,9,1,honey);
            if (m==Motif::M糕) {box(1,3,7,1,snow);ball(4,2,1,coral);}
            break;
        case Motif::M杯:case Motif::M碗:case Motif::M饭:
            ball(4,4,3,snow);box(1,4,7,2,c);box(2,6,5,2,c);
            if (m==Motif::M杯) {box(2,2,5,3,c);box(5,0,1,4,coral);}
            else {dot(3,2,c);dot(5,3,honey);}
            break;
        case Motif::M肉:box(5,5,3,2,snow);ball(3,3,3,0xA2A6);dot(2,2,honey);break;
        case Motif::M圆:round();ball(5,5,2,snow);dot(5,5,coral);break;
        case Motif::M蛋:round();box(1,4,7,1,snow);box(2,6,5,1,honey);break;
        case Motif::M饼:round();for(int u:{2,5}) for(int v:{3,5}) dot(u,v,honey);break;
        case Motif::None:break;
    }
}
} // namespace pixpet
