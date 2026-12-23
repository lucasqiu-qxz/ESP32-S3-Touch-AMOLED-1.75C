#pragma once
#include "game.hpp"
#include "../../src/desktop/app.hpp"

namespace pixpet {
using desk::screen;
constexpr uint16_t ink=0x18E6, snow=0xFFFF, paper=0xFFDD, mint=0x868F, honey=0xFE48,
                   coral=0xFAEA, lake=0x1C91, sky=0xA73F, lilac=0xC59F, muted=0x530E;

// Bead patterns use one palette per coat. These are screen pixels, no image decoder.
using Pattern = const char *const *;
constexpr const char *woodFish[]={
    "...............",
    "...............",
    ".....#####.....",
    "...##YYYYM##...",
    "..#YYMMMMMMM#..",
    ".#YWMMMMMMMMS#.",
    ".#YMMMMM###MS#.",
    "#YMMMMM#######.",
    "#MMMMMMM###SS#.",
    ".#MSSMMMMMSS#..",
    "..#SSSSSSSS#...",
    "...########....",
    "..#TTTTTTTT#...",
    "..##########...",
    "...............",
};
constexpr const char *mallet[]={
    "..###..",".#YYY#.","#YWWMM#","#YMMMM#","#MMMMS#",".#SSS#.","..###.."
};
constexpr const char *spitz[]={
    "...##.........##...",
    "..#MM#.......#MM#..",
    "..#MPM#######MPM#..",
    "..#MPMMMMMMMMMPM#..",
    "..#MMMMMMMMMMMMM#..",
    ".#MMMMMMMWMMMMMMM#.",
    ".#MMMWWMWWWMWWMMM#.",
    ".#MMMXMMWWWMMXMMM#.",
    ".#MMMXMWWWWWMXMMM#.",
    ".#MPPWWWWXWWWWPPM#.",
    ".#WWWWWWXXXWWWWWW#.",
    "..#WWWWWXWXWWWWW#..",
    "...##WWWWPWWWW##...",
    "..#MS#TTTYTTT#SM#..",
    ".#MMSM#WWWWW#MSMM#.",
    ".#SMSM#WWWWW#MSMS#.",
    ".#SMWW#WWWWW#WWMS#.",
    ".#S#WW#SSSSS#WW#S#.",
    "..################.",
};
constexpr const char *spaniel[]={
    "......#######......",
    "....##MMMWMMM##....",
    "..##MMMMWWWMMMM##..",
    ".#BBMMMWWWWWMMMBB#.",
    "#BBBMMMWWWWWMMMBBB#",
    "#BB#MMMMWWWMMMM#BB#",
    "#BB#MXMMWWWMMXM#BB#",
    "#BB#MXMWWWWWMXM#BB#",
    "#BB#PPWWWXWWWPP#BB#",
    ".#B#WWWWXXXWWWW#B#.",
    "..##WWWWWPWWWWW##..",
    "....##WWWWWWW##....",
    "....#BTTTYTTTB#....",
    "...#MBMWWWWWMBM#...",
    "..#MM#MWWWWWM#MM#..",
    "..#SM#MWWWWWM#MS#..",
    "..#SS#WWWSWWW#SS#..",
    "..#S#WWW#S#WWW#S#..",
    "...#############...",
};
constexpr const char *poodle[]={
    ".......#####.......",
    "....###MMMMM###....",
    "..##MMMMMMMMMMM##..",
    ".#BBMMMMMMMMMMMBB#.",
    ".#BMMMMMMMMMMMMMB#.",
    "#BBBMMMMMMMMMMMBBB#",
    "#BB#MXMMMMMMMXM#BB#",
    "#BB#MXMWWWWWMXM#BB#",
    ".#B#PPWWXXXWWPP#B#.",
    "..##MWWWXWXWWWM##..",
    "...#SMWWWPWWWMS#...",
    "....##SSSSSSS##....",
    "....#MTTTYTTTM#....",
    "...#MMMWWWWWMMM#...",
    "..#MM#MWWWWWM#MM#..",
    ".#SMM#MMWWWMM#MMS#.",
    ".#SSS#MMMSMMM#SSS#.",
    "..#S#WWW#S#WWW#S#..",
    "...#############...",
};

constexpr const char *sock[]={
    "....############...",
    "...#WWWWWWWWWWWW#..",
    "...#WSWWWSWWWSWW#..",
    "...#WWWWWWWWWWWW#..",
    "....#MMMMMMMMMM#...",
    "....#MMMMTYTMMM#...",
    "....#MMMMMYMMMM#...",
    "....#MMMMMMMMMM#...",
    "....#MXXMMMMXXM#...",
    "...#MMXXMMMMXXM#...",
    "..#WWPPMMXXMMPPM#..",
    ".#WWWMMMMMMPMMMM#..",
    "#WWWWMMMMMMMMWWW#..",
    "#WWWWMMMYMMMMWWW#..",
    "#SWWMMMMMMMMMMW#...",
    ".#SSSSSSSSSSSS#....",
    "..############.....",
    "....#BB#...#BB#....",
    "....####...####....",
};
constexpr const char *cap[]={
    "........####.......",
    ".......#MMMM##.....",
    "......#MMMMMMM#....",
    ".....#MMMMMMMMM#...",
    "....#MMMYMMMMMMM#..",
    "....#MMYYYMMM#MM#..",
    "...#MMMMYMMMMM###..",
    "...#MMMMMMMMMM#WW#.",
    "..#MMMMMMMMMM#WWW#.",
    ".##############WW#.",
    "#WWWWWWWWWWWWWW##..",
    "#WWWWXWWWWWWWXWW#..",
    "#WWWWXWWWWWWWXWW#..",
    "#WWPPWWWXXXWWWPP#..",
    ".#WWWWWWWPWWWWW#...",
    "..#############....",
    "....#BB#...#BB#....",
    "...#BBB#...#BBB#...",
    "...#####...#####...",
};
constexpr const char *deer[]={
    "..#..#.......#..#..",
    ".#B##B#.....#B##B#.",
    "..#BBB#.....#BBB#..",
    "...##B#.....#B##...",
    ".##..#B#####B#..##.",
    "#MP##MMMMMMMMM##PM#",
    "#MMMMMMWWWWWMMMMMM#",
    ".##MMMMMMMMMMMMM##.",
    "...#MXMMMMMMMXM#...",
    "...#MXMMWWWMMXM#...",
    "...#PPWWTTTWWPP#...",
    "....#WWWWXWWWW#....",
    ".....##WWPWW##.....",
    "....#TTTTYTTTT#....",
    "....#MMWWWWWMM#....",
    "....#MMWWWWWMM#....",
    "....#SSWWSWWSS#....",
    "....#BB#...#BB#....",
    "....####...####....",
};
constexpr const char *santa[]={
    ".......######......",
    ".....##MMMMMM##....",
    "....#MMMMMMMMMM#...",
    "...#MMMMMMMMMMMM#..",
    "..#MMMMMMMMMMM#MM#.",
    "..#############WW#.",
    ".#WWWWWWWWWWWWW##..",
    "..#WPPPPPPPPPPW#...",
    "..#WPXPPPPPPPXPW#..",
    "..#WPXPPYYYPPXW#...",
    "..#WWWWWWWWWWWW#...",
    "..#WWWWWXXXWWWW#...",
    "...#WWWWWPWWWW#....",
    "..#MM#WWWWWWW#MM#..",
    ".#WMMB##WWW##BMMW#.",
    ".#WWMBBBBYBBBBMWW#.",
    "..##MMMMMMMMMMM##..",
    "....#BB##.##BB#....",
    "....####...####....",
};
struct Breed { Pattern shape; uint16_t main, shade, ear, bib, collar; };
constexpr Breed dogs[]={
    {spitz,0xFC64,0xC2C3,0xC2C3,paper,0x2595},
    {spaniel,0xBC27,0x8266,0x61C6,snow,0xE30B},
    {poodle,0xDCEB,0xABE8,0xB3A7,0xFF13,0x4636},
    {spitz,0x5B0D,0x39E9,ink,snow,0xE34B},
    {spaniel,0x39E9,0x2126,0x29A8,snow,0xAED0},
    {poodle,0xFFFF,0xC699,0xEF9D,0xFFBC,0xC351},
    {spitz,0xDD07,0xA305,0x7102,0xFF96,0xEA8A},
    {spaniel,0xFE0C,0xDC26,0xCC69,0xFF55,0x429F},
    {sock,0xE1C9,0xA165,ink,snow,0x252C},
    {cap,0xE1C9,0xC638,ink,snow,0x252C},
    {deer,0xBB87,0x9286,0x49A5,paper,0xE125},
    {santa,0xE1C9,0xC638,ink,snow,0x252C}
};
static_assert(sizeof(dogs)/sizeof(Breed)==species);

constexpr const char *egg[]={
    ".....#####.....","....#WWWWW#....","...#WWWWWWW#...",
    "..#WWWWTTWWW#..","..#WWWTTTTWW#..",".#WWWWWTTWWWW#.",
    ".#WYYWWWWWWWW#.","#WYYYYWWWWWYYW#","#WWYYWWWWWYYYY#",
    "#WWWWWWTTWWYYW#","#WWWWWTTTTWWWS#",".#WWWWWTTWWWS#.",
    ".#SWWWWWWWWSS#.","..##SSSSSSS##..","....#######...."
};
constexpr const char *star[]={
    "....Y....","...YYY...","...YYY...","YYYYYYYYY",".YYYYYYY.",
    "..YYYYY..","..YYYYY..",".YYY.YYY.",".Y.....Y."
};
constexpr const char *heart[]={
    ".PP...PP.","PPPP.PPPP","PPPPPPPPP","PPPPPPPPP","PPPPPPPPP",
    ".PPPPPPP.","..PPPPP..","...PPP...","....P...."
};
constexpr const char *paw[]={
    "..P...P..",".PPP.PPP.",".PPP.PPP.","P.......P","PP..Y..PP",
    "...YYY...","..YYYYY..",".YYYYYYY.",".YY...YY."
};
constexpr const char *cup[]={
    "..YYYYY..","YYYYYYYYY","Y.YYYYY.Y",".YYYYYYY.","...YYY...",
    "....Y....","....Y....","...TTT...","..TTTTT.."
};

constexpr bool validPattern(Pattern pattern,int size) {
    for (int y=0;y<size;y++) {
        int w=0;
        while (pattern[y][w]) ++w;
        if (w!=size) return false;
    }
    return true;
}
static_assert(validPattern(woodFish,15) && validPattern(mallet,7));
static_assert(validPattern(sock,19) && validPattern(cap,19) &&
              validPattern(deer,19) && validPattern(santa,19) && validPattern(spitz,19) && validPattern(spaniel,19) &&
              validPattern(poodle,19) && validPattern(egg,15) &&
              validPattern(heart,9) && validPattern(star,9) &&
              validPattern(paw,9) && validPattern(cup,9));

inline void beads(Pattern pattern,int side,int x,int y,int scale,const Breed &coat,bool blink=false) {
    int left=x-side*scale/2, top=y-side*scale/2;
    for (int row=0;row<side;row++) for (int col=0;col<side;col++) {
        char id=pattern[row][col];
        if (id=='.') continue;
        uint16_t color=ink;
        switch (id) {
            case 'M': color=coat.main; break;
            case 'W': color=coat.bib; break;
            case 'B': color=coat.ear; break;
            case 'S': color=coat.shade; break;
            case 'T': color=coat.collar; break;
            case 'Y': color=honey; break;
            case 'P': color=0xFBD2; break;
            case 'X': if (blink && (col==5 || col==13) && row+1<side && pattern[row+1][col]=='X') color=coat.main; break;
        }
        int bx=left+col*scale, by=top+row*scale;
        screen.fillRect(bx,by,scale,scale,color);
        if (scale>=5 && id=='X' && color==ink) {
            if ((col==5 || col==13) && row+1<side && pattern[row+1][col]=='X')
                screen.fillRect(bx+1,by+1,2,2,snow);
        } else if (scale>=5 && id!='#') {
            // Inset center hole, raised highlight and a one-pixel seam.
            uint16_t shade=(color>>1)&0x7BEF;
            screen.drawFastHLine(bx,by+scale-1,scale,shade);
            screen.drawFastVLine(bx+scale-1,by,scale,shade);
            screen.drawFastHLine(bx+1,by,scale-2,shade+0x7BEF);
            screen.fillRect(bx+scale/2-1,by+scale/2-1,2,2,shade);
        }
    }
}
inline void dog(int x,int y,int scale,unsigned id,bool blink=false,bool shiny=false) {
    if (id>=species) return;
    Breed coat=dogs[id];
    if (shiny) {
        coat.main=0x6EDE; coat.shade=0x5B76; coat.bib=0xFFF1; coat.ear=0x91B8; coat.collar=0xFC06;
        beads(star,9,x-8*scale,y-7*scale,scale>4?2:1,coat);
        beads(star,9,x+8*scale,y+5*scale,scale>4?2:1,coat);
    }
    beads(coat.shape,19,x,y,scale,coat,blink);
}
inline void shell(int x,int y,int scale,unsigned grade=0) {
    Breed coat=dogs[0];
    if (grade==1) {coat.bib=0xCF3F; coat.collar=0x43FD;}
    if (grade==2) {coat.bib=0xE5FF; coat.collar=0x9219;}
    beads(egg,15,x,y,scale,coat);
}
inline void sparkle(int x,int y,int d,uint16_t color) {
    screen.fillRect(x-d,y-2,2*d,4,color);
    screen.fillRect(x-2,y-d,4,2*d,color);
    screen.fillRect(x-4,y-4,8,8,color);
}
} // namespace pixpet
