#pragma once
#include "game.hpp"
#include "../../src/desktop/app.hpp"
#include <initializer_list>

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
// Adapted from the supplied fuse-bead grids. O is eye white, X is pupil.
constexpr const char *duckBeads[]={
    "................#...##.................",
    "...............###..##.................",
    "................##..##.................",
    ".................##.##.................",
    "...........####...####.................",
    "...........###############.............",
    ".............###############...##......",
    "...........#####MMMMMMMMMMMM#.#MM#.....",
    "..........##MMMMMMMMMMMMMMMMM##MMM#....",
    "........##MMMMMMMMMMMMMMMMMMMM#MMM#....",
    "......##MMMMMMM###MMMMMMMM###MM#MMM#...",
    ".....#MM#MMMM##OOO##MMMM##OOO###MMM#...",
    ".....#MMM#MM#OOOOOOO#MM#OOOOOOO#MMM#...",
    ".....#MMM#MM#OOOXOOO#MM#OOOXOOO#MMM#...",
    "....#MMMM#MM#OOOOOOO#MM#OOOOOOO#MMM#...",
    "....#MMMM#MMM##OOO##MMMM##OOO##MMM#....",
    "....#MMMM#MMMMM###MMM###MM###MMMMM#....",
    "...#MMMMM#MMMMMMMMMM#WWW#MMMMM#MMM#....",
    "...#MMMMM#MMMM#####WWTWTW####MM#MM#....",
    "...#MMMMM#MMM#WWWWWWWWWWWWWWW##MM#.....",
    "...#MMMMMM###WWWWWWWWWWWWWWWWW#MM#.....",
    "...#MMMMMMM##WWWWWWWWWWWWWWWWWW##......",
    "...#MMMMMMM#WWWWWWWWWWWWWWWWWWW#.......",
    "....#MMMMMM#WWWWWWWWWWWWWWWWWWW#.......",
    ".....#MMMM#M#WWWWWWWWWWWWWWWWW#M#......",
    "......####MMM##WWWWWWWWWWWWW##MMM#.....",
    ".......#MMMMMMM#############MMMMM#.....",
    ".......#MMMMMMMMMMMMMMMMMMMMMMMMMM#....",
    ".......#MMMMMMMMMMMMMMMMMMMMMMMMMM#....",
    "....##.#MMMMMMMMMMMMMMMMMMMMMMMMMM#....",
    "...#MM##MMMMMMMMMMMMMMMMMMMMMMMMM#.....",
    "...#MMMMMMMMMMMMMMMMMMMMMMMMMMMM#......",
    "....#MMMMMMMMMMMMMMMMMMMMMMMMMM#.......",
    ".....###SSMMMMMMMMMMMMMMMMMMMM#........",
    "........###SSMMMMMMMMMMMMMSS##.........",
    "..........###SSSMMMMMMMMSS###..........",
    ".........#WWW####SSSSS####WWW#.........",
    "........#WWWWWWW######WWWWWWWW#........",
    ".......#WW#WWW#WW#...#WW#WWW#WW#.......",
};
constexpr const char *pigBeads[]={
    "..............................##.......",
    ".......####.................##MM#......",
    "......#MMMM##...##########.#MMPPM#.....",
    "......#MPPPMM###BBBBBBBBBB#MMPPPM#.....",
    "......#MPPPM#BBBBBBBBBBBBBB#MPPM#......",
    ".......#MPM#BBBBBBBWBBBBBBBB#MM#.......",
    "........#M#BBBBBBWWWWBBBBBBBB##........",
    ".........#BBBBBBBBBBBBBBBBBBBBB#.......",
    ".........#BBBBB#########BBBBBBB#.......",
    "........#BB####MMMMMMMMM####BBB#.......",
    "........###MMMMMMMMMMMMMMMMM####.......",
    ".......#MMMMMMMMMMMMMMMMMMMMMMM#.......",
    ".......#MMMMMXXMMMMMMMMXXMMMMMMM#......",
    "......#MMMMMMXXM######MXXMMMMMMM#......",
    "......#MMPPPMM##PPPPPP##MMPPPMMMM#.....",
    "......#MPPPPPM#PPTPPTPP#MPPPPPMMM#.....",
    "......#MMPPPMM#PPTPPTPP#MMPPPMMMM#.....",
    ".......#MMMMMMM##PPPP##MMMMMMMMMM#.....",
    "........#MMMMMMMM####MMMMMMMMMMMM#.....",
    "........#MMMMM#######MMMMMMMMMMMM#.....",
    "........#MMMM#WWWWWWW#MMMMMMMMMMM#.....",
    ".......#MMMMM#WWWWWWW#M######MMMM#.....",
    ".......#MMMMM#WWWWWWWM#MMTTTT#MMM#.....",
    ".......#MMMMM#WWWWWW#MMMTTTTT#MMM#.....",
    ".....###MMMMM#WWWWWW#MMMTTTTT#MMM#.....",
    "....#TTT#MMMM#WWWWWWW###TTTT#MMMM#.....",
    "...#TTTT#MMMMM#######MMM####MMMMM#.....",
    "....#TTT#MMMMMMMMMMMMMMMMMMMMMMMM#.....",
    ".....###MMMMMMMMMMMMMMMMMMMMMMMMS#.....",
    ".......#SSSSSSSSSSSSSSSSSSSSSSSS#......",
    "........########################.......",
    "........#WWWWWWWWWWWWWWWWWWWWWW#.......",
    ".........#WWWWWWWWWWWWWWWWWWWW#........",
    "..........#WWWWWWWWWWWWWWWWWW#.........",
    "...........###WWWWWWWWWWWW###..........",
    "..............##WWWWWWWW##.............",
    "...............#WWWWWWWW#..............",
    ".............##WWWWWWWWWW##............",
    "............################...........",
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
    {santa,0xE1C9,0xC638,ink,snow,0x252C},
    {duckBeads,0xFDC0,0xFCA1,ink,0xFFF4,ink},
    {pigBeads,0xFF39,0xF611,0x9307,snow,0xD44F}
};
static_assert(sizeof(dogs)/sizeof(Breed)==originalKinds);

constexpr const char *kitten[]={
    "...#...........#...","..#M##.......##M#..","..#MPM#######MPM#..",
    "..#MPPMMMMMMMPPM#..","..#MMMBMBMBMBMMM#..",".#MMMMMMMMMMMMMMM#.",
    ".#MMMXMMMMMMMXMMM#.",".#MMMXMMWWWMMXMMM#.","##BPPWWWWXWWWWPPB##",
    ".#BWWWWWWXWWWWWWB#.","..#WWWWWXWXWWWWW#..","...##WWWWWWWWW##...",
    "....#MTTTYTTTM#..#.","...#MMWWWWWWWMM##M#","...#MMWWWWWWWMM#SM#",
    "...#MSMWWWWWMMS#M#.","...#MSMWWWWWMMS##..","...#WWW#MMM#WWW#...",
    "....###########...."
};
constexpr const char *bunny[]={
    "....##.......##....","...#MM#.....#MM#...","...#MP#.....#PM#...",
    "....#MM#####MM#....","...#MMMMMMMMMMM#...","..#MMMMMMMMMMMMM#..",
    ".#MMMXMMMMMMMXMMM#.",".#MMMXMMMMMMMXMMM#.",".#MPPWWWWPWWWWPPM#.",
    ".#MMWWWWXXXWWWWMM#.","..#WWWWWWPWWWWWW#..","...##WWWWWWWWW##...",
    "....#MTTTTTTTM#....","...#MMWWWWWWWMM#...","..#MMMWWWWWWWMMM#..",
    "..#WWSWWWWWWWSWW#..","...#SSWWWWWWWSS#...","..#WWWW####WWWWW#..",
    "...####....#####..."
};
constexpr const char *mochi[]={
    "...................",".......####........",".....##WWMM##......",
    "....#WWMMMMMM#.....","...#WMMMMMMMMM#....","..#MMMMMMMMMMMM#...",
    ".#MMMXMMMMMMMXMM#..",".#MMMXMMMMMMMXMMM#.",".#MPPMMMMXMMMMPPM#.",
    "#MMMMMMMXWXMMMMMMM#","#MMMMMMMMMMMMMMMMM#","#M##MWWWWWWWWW##MM#",
    "#MWWWWWWWWWWWWWWMM#",".#MSWWWWWWWWWWWMM#.",".#MMSWWWWWWWWWSSM#.",
    "..#MMSSWWWWWSSSM#..","...##MMMMMMMMM##...","....###########....",
    "..................."
};
constexpr const char *songbird[]={
    "........#..##......",".......#M##M#......",".....##MMMMM##.....",
    "....#MMMMMMMMM#....","...#MMMMMMMMMMM#...","...#MMWWMMMWWMM#...",
    "..#MMXWWMMMWWXMM#..","..#MMXWYYYYYWXMM#..","..#MPPWWYYYWWWPP#..",
    "...#MMWWWYWWWMM#...","..#B#MWWWWWWWM#B#..",".#BBMWWWWWWWWWMBB#.",
    "#BBBMWWWWWWWWWMBBB#","###MMWWWWWWWWWMM###","...#SMWWWWWWWMS#...",
    "....##SSMMMSS##....","......#######......","......Y.....Y......",
    ".....YYY...YYY....."
};
constexpr const char *wisp[]={
    ".........##........",".......##M#........","......#MMM###......",
    ".....#MMMMMMM#.....","....#MMMMMMMMM#....","...#MMMMMMMMMMM#...",
    "..#MMXMMMMMMMXMM#..","..#MMXMMMMMMMXMM#..","..#PPMMMWXWMMMPP#..",
    ".#MMMMMMWWWMMMMMM#.","#WW#MMMMMMMMMMM#WW#","###MWWWWWWWWWWWM###",
    "..#MWWWWWWWWWWWM#..","..#MSWWWWWWWWWMS#..","..#MSMWWWWWWWMSM#..",
    "...#SMMMMSMMMMSS#..","...#S##SS#SS##S#...","....#..##.##..#....",
    "..................."
};
constexpr Pattern festivalShapes[]={kitten,bunny,spitz,mochi,songbird,wisp,deer};
inline Breed appearance(unsigned id) {
    if (id<originalKinds) return dogs[id];
    auto &art=festivalArt[id-originalKinds];
    return {festivalShapes[art.body],art.color,uint16_t((art.color>>1)&0x7BEF),art.accent,snow,art.accent};
}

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
static_assert(validPattern(kitten,19) && validPattern(bunny,19) && validPattern(mochi,19) &&
              validPattern(songbird,19) && validPattern(wisp,19));
static_assert(validPattern(duckBeads,39) && validPattern(pigBeads,39));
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
        uint16_t color=pattern==pigBeads?0x69C5:ink;
        switch (id) {
            case 'M': color=coat.main; break;
            case 'W': color=coat.bib; break;
            case 'B': color=coat.ear; break;
            case 'S': color=coat.shade; break;
            case 'T': color=coat.collar; break;
            case 'Y': color=honey; break;
            case 'P': color=pattern==pigBeads?0xF4B0:0xFBD2; break;
            case 'O': color=blink?coat.main:snow;break;
            case 'X':
                if (blink && pattern==duckBeads) color=coat.main;
                else if (blink && pattern==pigBeads && row==12) color=coat.main;
                else if (blink && (col==5 || col==13) && row+1<side && pattern[row+1][col]=='X') color=coat.main;
                break;
        }
        int bx=left+col*scale, by=top+row*scale;
        screen.fillRect(bx,by,scale,scale,color);
        if (side==39 && scale>=4 && id!='X') {
            uint16_t shade=(color>>1)&0x7BEF;
            screen.drawFastHLine(bx+1,by,scale-2,shade+0x7BEF);
            screen.fillRect(bx+1,by+1,2,2,shade+((shade>>1)&0x7BEF));
        } else if (scale>=5 && id=='X' && color==ink) {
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
constexpr const char *sprout[]={".........",".........","MM....MMM","MMM..MMMM",".MMM.MM..","...MM....","....M....","....M....","........."};
constexpr const char *bow[]={".........",".........","PP.....PP","PPPP.PPPP","PPPPYPPPP","PPPP.PPPP","PP.....PP",".........","........."};
constexpr const char *capBlue[]={".........","...###...","..#TTT#..",".#TTWTT#.",".#TTTTT#.","#WWWWWWW#","#########",".........","........."};
constexpr const char *flowers[]={".........",".........","....P....",".Y.PWP.Y.","YPY.P.YPY",".Y.MMM.Y.","..M...M..",".........","........."};
constexpr const char *crown[]={".........","....Y....","Y..YYY..Y","YY.YYY.YY","YYYYYYYYY","YYPYYYPYY","YYYYYYYYY",".........","........."};
constexpr Pattern hatArt[]={sprout,bow,star,capBlue,flowers,crown};
static_assert(sizeof(hatArt)/sizeof(Pattern)==hatCount);
static_assert(validPattern(sprout,9) && validPattern(bow,9) && validPattern(capBlue,9) &&
              validPattern(flowers,9) && validPattern(crown,9));
} // namespace pixpet
#include "icons.hpp"
namespace pixpet {
inline void accessory(int x,int y,int scale,unsigned item) {
    if (item>hatCount && item<=totalHats) {
        motif(outfits[item-hatCount-1],x,y,scale*9);
        return;
    }
    if (!item || item>hatCount) return;
    Breed colors{nullptr,0x56EB,0,0,snow,0x347E};
    beads(hatArt[item-1],9,x,y,scale,colors);
}
inline void dog(int x,int y,int scale,unsigned id,bool blink=false,bool shiny=false,unsigned item=0) {
    if (id>=allKinds) return;
    Breed coat=appearance(id);
    if (shiny) {
        coat.main=0x6EDE; coat.shade=0x5B76; coat.bib=0xFFF1; coat.ear=0x91B8; coat.collar=0xFC06;
        beads(star,9,x-8*scale,y-7*scale,scale>4?2:1,coat);
        beads(star,9,x+8*scale,y+5*scale,scale>4?2:1,coat);
    }
    if (privatePet(id)) {
        int unit=scale>1?scale/2:1;
        beads(coat.shape,39,x,y,unit,coat,blink);
        if (blink && id==duckId) {
            for (int i=0;i<2;i++)
                screen.fillRect(x+(11*i-6)*unit,y-6*unit,6*unit,unit,ink);
        }
    } else beads(coat.shape,19,x,y,scale,coat,blink);
    if (id>=originalKinds) {
        auto &art=festivalArt[id-originalKinds];
        Offer badge{};
        badge.icon=art.icon;badge.color=art.accent;
        motif(badge,x,y+4*scale,9*(scale>1?scale-1:1));
    }
    int dx=item==2?5:0,dy=-7;
    if (item>hatCount && item<=totalHats) {
        switch (Motif(outfits[item-hatCount-1].icon)) {
            case Motif::M镜:dy=-2;break;
            case Motif::M衣:case Motif::M巾:case Motif::M链:dy=4;break;
            case Motif::M鞋:dy=7;break;
            case Motif::M包:case Motif::M尾:case Motif::M球:case Motif::M扇:dx=6;dy=3;break;
            case Motif::M翼:
                accessory(x-8*scale,y+scale,scale>2?scale-2:1,item);dx=8;dy=1;break;
            default:break;
        }
    }
    accessory(x+dx*scale,y+dy*scale,scale>2?scale-1:scale,item);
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
