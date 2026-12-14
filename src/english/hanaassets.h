#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <cstring>
#include <string>

// Decoded banks in NHFJ. Match the entire unmodified source record before
// changing any texel. All coordinates here are native tile coordinates.
namespace nhfj {
using Tile=std::vector<uint8_t>;
using Glyph=std::array<uint8_t,7>;
inline Glyph glyph(char c) {
    static constexpr Glyph table[]={

            {0,0,0,0,0,0,0},{4,4,4,4,4,0,4},{10,10,10,0,0,0,0},{10,31,10,10,31,10,0},
            {4,15,20,14,5,30,4},{25,25,2,4,8,19,19},{12,18,20,8,21,18,13},{4,4,8,0,0,0,0},
            {2,4,8,8,8,4,2},{8,4,2,2,2,4,8},{0,21,14,31,14,21,0},{0,4,4,31,4,4,0},
            {0,0,0,0,0,4,8},{0,0,0,31,0,0,0},{0,0,0,0,0,0,4},{1,1,2,4,8,16,16},
            {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
            {2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},
            {14,17,17,14,17,17,14},{14,17,17,15,1,2,12},{0,0,4,0,0,4,0},{0,0,4,0,0,4,8},
            {2,4,8,16,8,4,2},{0,0,31,0,31,0,0},{8,4,2,1,2,4,8},{14,17,1,2,4,0,4},
            {14,17,23,21,23,16,14},
            {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},
            {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
            {15,16,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
            {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
            {17,27,21,21,17,17,17},{17,25,21,21,19,17,17},{14,17,17,17,17,17,14},
            {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
            {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
            {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
            {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
            {14,8,8,8,8,8,14},{16,16,8,4,2,1,1},{14,2,2,2,2,2,14},{4,10,17,0,0,0,0},
            {0,0,0,0,0,0,31},{8,4,2,0,0,0,0},
            {0,0,14,1,15,17,15},{16,16,30,17,17,17,30},{0,0,15,16,16,16,15},
            {1,1,15,17,17,17,15},{0,0,14,17,31,16,15},{6,9,8,28,8,8,8},
            {0,0,15,17,15,1,14},{16,16,30,17,17,17,17},{4,0,12,4,4,4,14},
            {2,0,6,2,2,18,12},{16,16,18,20,24,20,18},{12,4,4,4,4,4,14},
            {0,0,26,21,21,21,21},{0,0,30,17,17,17,17},{0,0,14,17,17,17,14},
            {0,0,30,17,30,16,16},{0,0,15,17,15,1,1},{0,0,22,25,16,16,16},
            {0,0,15,16,14,1,30},{8,8,28,8,8,9,6},{0,0,17,17,17,19,13},
            {0,0,17,17,17,10,4},{0,0,17,17,21,21,10},{0,0,17,10,4,10,17},
            {0,0,17,17,15,1,14},{0,0,31,2,4,8,31},
            {2,4,4,8,4,4,2},{4,4,4,4,4,4,4},{8,4,4,2,4,4,8},{0,0,9,21,18,0,0}

    };
    return table[(c>=32 && c<=126 ? c : '?')-32];
}
struct Edit {
    size_t dst;
    std::vector<uint32_t> source,target;
    Edit(size_t ram,const uint8_t* data,size_t len):dst(ram/4),source(len/4) {
        for(size_t i=0;i<len;++i) source[i/4]|=uint32_t(data[i])<<(24-8*(i%4));
    }
    void finish(const Tile& pixels,bool four) {
        target.resize(source.size());
        for(size_t i=0;i<pixels.size();++i) {
            size_t k=four?8:4;
            target[i/k]|=uint32_t(pixels[i])<<((k-1-i%k)*(32/k));
        }
    }
    void replace(uint32_t* ram,size_t size) const {
        if(dst+source.size()<=size/4 && !std::memcmp(ram+dst,source.data(),4*source.size()))
            std::memcpy(ram+dst,target.data(),4*target.size());
    }
};
struct Palette {
    const uint8_t* p;
    uint8_t operator()(int rgb) const {
        int best=10000; uint8_t index=0;
        for(int i=0;i<256;++i) {
            int v=p[2*i]*256+p[2*i+1];
            if(!(v&1)) continue;
            int r=(v>>11)-(rgb>>19),g=((v>>6)&31)-((rgb>>11)&31),b=((v>>1)&31)-((rgb>>3)&31);
            int diff=r*r+g*g+b*b;
            if(diff<best){best=diff;index=uint8_t(i);}
        }
        return index;
    }
};
inline int mix(int a,int b,int t) {
    int col=0;
    for(int n:{0,8,16}) col|=((((a>>n)&255)*(100-t)+((b>>n)&255)*t)/100)<<n;
    return col;
}
// Construct the curved, beveled wordmark as a pair of CI8 sprites.
// Preserve only the separate numerals on the left of the first tile.
inline Tile logo(const uint8_t* rom) {
    constexpr int w=208,h=64;
    Tile tile(w*h);
    for(int y=0;y<h;++y) std::memcpy(tile.data()+w*y,rom+0x939e0+w*y,80);
    Palette index{rom+0x96de0};
    auto distance=[](char c,float x,float y) {
        float d=999;
        auto stroke=[&](float ax,float ay,float bx,float by) {
            float u=bx-ax,v=by-ay;
            float t=std::clamp(((x-ax)*u+(y-ay)*v)/(u*u+v*v),0.f,1.f);
            float dx=x-ax-u*t,dy=y-ay-v*t;
            d=std::min(d,std::sqrt(dx*dx+dy*dy));
        };
        switch(c) {
        case 'H': stroke(4,3,4,21); stroke(20,3,20,21); stroke(4,12,20,12);break;
        case 'A': stroke(3,21,11,3); stroke(13,3,21,21); stroke(7,15,17,15);break;
        case 'N': stroke(4,21,4,3); stroke(4,3,20,21); stroke(20,21,20,3);break;
        case 'F': stroke(5,3,5,21); stroke(5,3,21,3); stroke(5,12,17,12);break;
        case 'U': stroke(4,3,4,15); stroke(20,3,20,15);
            if(y>=15) d=std::min(d,std::abs(std::hypot(x-12,(y-15)*1.25f)-8));break;
        case 'D': stroke(4,3,4,21);stroke(4,3,11,3);stroke(4,21,11,21);
            if(x>=11) d=std::min(d,std::abs(std::hypot(x-11,y-12)-9));break;
        }
        return d;
    };
    for(int pass=0;pass<4;++pass)
        for(int k=0;k<8;++k) {
            int col=k%4;
            int ox=84+col*30,oy=4+(k/4)*28+(col==0||col==3?2:0);
            for(int i=-5;i<=29;++i)for(int j=-5;j<=30;++j) {
                int x=ox+i,y=oy+j;
                if(x<80||x>=w||y<0||y>=h)continue;
                float u=i+(j-12)*.095f,v=float(j);
                char c="HANAFUDA"[k];
                float d=distance(c,u,v);
                int color;
                if(pass==0) {if(distance(c,u-1,v-3)>5.65f)continue;color=0x201036;}
                else if(pass==1) {if(d>5.45f)continue;color=0x831021;}
                else if(pass==2) {if(d>4.25f)continue;color=0xff360e;}
                else {
                    if(d>3.4f)continue;
                    color=mix(0xfff728,0xff7d05,std::clamp((j+1)*100/25,0,100));
                    if(distance(c,u,v-1)>3.35f || distance(c,u-1,v)>3.38f)color=0xffffb5;
                    else if(distance(c,u,v+1)>3.4f)color=0xf26000;
                    else if(j<9 && ((x^y)&1))color=0xffea0c;
                }
                tile[y*w+x]=index(color);
            }
        }
    return tile;
}
inline Tile silk(const uint8_t* rom) {
    constexpr int w=208,h=56;
    Tile out(w*h);
    Palette index{rom+0x99d60};
    for(int x=3;x<w-3;++x) {
        int u=std::abs(x-104);
        for(int y=0;y<32;++y) {
            int col;
            if(u>=81) {
                if(u>100-y/3 || y>24) continue;
                col=(y==0||y==24)?0x110a3e:mix(0x3549c7,0x12104f,y*4);
            } else {
                col=y<16?mix(0x6637ac,0xb76bed,y*6):mix(0x8148d1,0x1a27aa,(y-16)*6);
                if(y==0||y==31||u==80)col=0x130c30;
                else if(y==1||y==30||u==79)col=0xffca85;
            }
            int yy=u>=81?y+9-(u-81)/3:y+17-u*u/1100;
            out[yy*w+x]=index(col);
        }
    }
    std::string title="The Angel's Promise";
    for(int layer:{0,1})for(int k=0;k<int(title.size());++k) {
        auto g=glyph(title[k]);
        for(int i=0;i<7;++i)for(int j=0;j<14;++j) if(g[j/2]&(16>>(i*5/7))) {
            int x=29+8*k+i,y=25+j-(x-104)*(x-104)/1100;
            if(!layer)for(int a=-1;a<=1;++a)for(int b=-1;b<=2;++b)out[(y+b)*w+x+a]=index(0x170829);
            else out[y*w+x]=index(mix(0xffffff,0xffdae1,7*j));
        }
    }
    return out;
}
struct Bank {
    std::vector<Edit> edits;
    explicit Bank(const uint8_t* rom) {
        edits.emplace_back(0x10d780,rom+0x939e0,208*64);
        edits.back().finish(logo(rom),false);
        edits.emplace_back(0x110d80,rom+0x96fe0,208*56);
        edits.back().finish(silk(rom),false);
        auto style=[&](size_t addr,size_t src,int w,int h,int kind,std::initializer_list<const char*> labels) {
            int total=h*int(labels.size());
            Tile tile(w*total);
            auto put=[&](int x,int y,int v) {
                if(x>=0 && x<w && y>=0 && y<total) tile[y*w+x]=uint8_t(v);
            };
            int row=0;
            for(std::string label:labels) {
                int top=row++*h;
                int blank=kind==19?8:kind==13?1:kind==14||kind==15?8:kind==16?1:kind==1?13:kind==2||kind==10?15:kind==4?11:kind==9?1:0;
                for(int y=0;y<h;++y) for(int x=0;x<w;++x) {
                    int bg=blank;
                    if(kind==1&&(y==1||y==h-2||x==1||x==w-2)&&x>0&&x<w-1&&y>0&&y<h-1)bg=14;
                    put(x,y+top,bg);
                }
                if(kind==15 && label=="Plain") {
                    // The game adds a two-digit count in the right half of the junk tag.
                    constexpr unsigned strokes[][7]={{7,1,1,1,1,5,7},{0,0,5,5,5,5,7},{0,0,6,5,5,5,5},{4,4,5,5,6,5,5}};
                    for(int k=0;k<4;++k)for(int j=0;j<9;++j)for(int i=0;i<3;++i)
                        if(strokes[k][j*7/9]&(4>>i))put(2+4*k+i,top+3+j,14);
                    continue;
                }
                if(label.empty())continue;
                int cell=std::min((w-2)/int(label.size()),h>=24?18:10);
                int gw=std::max(5,cell-std::max(1,cell/6)),gh=h>=24?21:11;
                if(kind==15||kind==14)gh=9;
                if(kind==15||kind==19) {cell=6;gw=5;}
                int x0=(w-cell*int(label.size())+cell-gw)/2,y0=top+(h-gh)/2;
                if(kind==19 && label=="Junk")x0=3;
                for(int layer:{0,1})for(int k=0;k<int(label.size());++k){
                    auto g=glyph(label[k]);
                    for(int y=0;y<gh;++y)for(int x=0;x<gw;++x)if(g[y*7/gh]&(16>>(x*5/gw))) {
                        int xx=x0+k*cell+x,yy=y0+y;
                        int ink=kind==0?(y<3?4:y<6?7:y<9?10:12):
                                kind==1?0:kind==2?std::clamp((y-3)/2,0,4):y<6?2:y<8?8:13;
                        int edge=kind==1?9:kind==2?14:1;
                        if(kind==4){ink=y<5?0:3;edge=10;}
                        if(kind==5){ink=y<5?4:y<11?7:12;edge=1;}
                        if(kind==6){ink=y<6?4:y<13?9:13;edge=3;}
                        if(kind==7){ink=y<6?5:y<13?9:8;edge=2;}
                        if(kind==8){ink=src==0xab5e0?6:src==0xaaec0?5:src==0xabd00?6:7;edge=2;}
                        if(kind==13){ink=4;edge=src==0x86c60?0:11;}
                        if(kind==14){ink=1;edge=12;}
                        if(kind==15){ink=14;edge=8;}
                        if(kind==16){ink=3;edge=6;}
                        if(kind==17){ink=y<4?3:y<8?8:11;edge=1;}
                        if(kind==18){ink=4;edge=2;}
                        if(kind==19){ink=12;edge=8;}
                        if(kind==9){ink=13;edge=8;}
                        if(kind==10){ink=0;edge=14;}
                        if(kind==11){ink=13;edge=2;}
                        if(kind==12){ink=1;edge=12;}
                        if(!layer)for(int a=-1;a<=1;++a)for(int b=-1;b<=(gh>=20?2:1);++b)put(xx+a,yy+b,edge);
                        else put(xx,yy,ink);
                    }
                }
            }
            if(kind==15 || kind==19) {
                // Preserve the narrow border around each original scoring tag.
                for(int i=0;i<w*total;++i) if(i%w<2||i%w>=w-2||i/w%16<2||i/w%16>=14)
                    tile[i]=uint8_t((rom[src+i/2]>>(i%2?0:4))&15);
            }
            if(src==0xa98a0){
                std::fill(tile.begin()+32*48,tile.end(),uint8_t(11));
                for(int half:{0,1}) {
                    std::string label=half?"Off":"On";
                    int cw=half?5:7;
                    for(int j=0;j<int(label.size());++j) {
                        auto g=glyph(label[j]);
                        for(int x=0;x<5;++x)for(int y=0;y<10;++y)
                            if(g[y*7/10]&(16>>x))
                                tile[32*(51+y)+half*16+1+cw*j+x]=0;
                    }
                }
            }
            if(kind==6||kind==7){
                Tile split(tile.size());
                for(int i=0;i<w*h;++i) split[i/ w*(w/2)+(i%(w/2))+(i%w>=w/2?w*h/2:0)]=tile[i];
                tile.swap(split);
            }
            edits.emplace_back(addr,rom+src,tile.size()/2);
            edits.back().finish(tile,true);
        };
        style(0x11dca0,0xa3f00,80,16,0,{"Story","Free Play","Rules"});
        style(0x10dba0,0xc5500,128,32,1,{"New Game","Continue"});
        style(0xaf060,0x8a460,96,16,3,{"Proceed?"});
        style(0xaf380,0x8a780,48,16,3,{"Yes","No"});
        style(0x1110c0,0xc8a20,96,16,3,{"Overwrite?"});
        style(0x10d780,0xa4b70,80,16,5,{"Koi-Koi","Hana-Awase","Oicho-Kabu"});
        style(0x10e980,0xa5d70,240,32,6,{"Choose a Game"});
        style(0xb0f40,0x8c340,208,32,7,{"Choose Players"});
        style(0x10df20,0xa5310,32,32,9,{"VS"});
        style(0x111080,0xaa5a0,144,32,8,{"Rules"});
        style(0x1119a0,0xaaec0,112,32,8,{"Awase"});
        style(0x1120c0,0xab5e0,112,32,8,{"Koi-Koi"});
        style(0x1127e0,0xabd00,160,32,8,{"Oicho-Kabu"});
        style(0x10f180,0xa86a0,64,16,2,{"Timer","Length","Hints","Viewing","Dealer","Bust"});
        style(0x10fd80,0xa92a0,64,16,2,{"Wild","Rain"});
        style(0x110180,0xa96a0,64,16,2,{"Duel"});
        style(0x10efe0,0xa8500,48,16,2,{"OK"});
        style(0x110380,0xa98a0,32,16,4,{"5s","10s","20s","OnOff"});
        style(0x110780,0xa9ca0,48,16,4,{"6 rds","12 rds","Win 4"});
        style(0x110c00,0xaa120,48,16,4,{"20 pts","Void"});
        style(0x10d780,0xac730,192,32,8,{"Pick Dealer"});
        style(0x110240,0xbc890,64,16,10,{"Pass"});
        style(0xab860,0x86c60,16,16,13,{"D"});
        style(0xab8e0,0x86ce0,16,16,13,{"P"});
        style(0x10d780,0xaeda0,32,16,15,{"5 Br","4 Br","Rain","3 Br","Blue","Red","Trio","Moon","Bloom","Beast","Strip","Plain","7 Rib","6 Rib","Pair","Pine","Grass","Wist","Paul","Rain","Cup"});
        style(0x10e9e0,0xbb030,128,16,16,{"Another card?"});
        style(0x110040,0xbc690,64,16,10,{"Draw"});
        style(0x110440,0xbca90,64,16,10,{"Duel"});
        {
            // The game draws its number before the suffix in this ribbon.
            Tile tile(64*16);
            for(int i=0;i<64*16;++i) tile[i]=(rom[0x865c0+i/2]>>(i%2?0:4))&15;
            for(int y=1;y<13;++y)for(int x=27;x<54;++x)tile[y*64+x]=8;
            for(int j=0;j<3;++j) {
                auto g=glyph("Rnd"[j]);
                for(int y=0;y<9;++y)for(int x=0;x<5;++x)
                    if(g[y*7/9]&(16>>x)) tile[(y+3)*64+31+6*j+x]=1;
            }
            edits.emplace_back(0xab1c0,rom+0x865c0,512);
            edits.back().finish(tile,true);
        }
        style(0xaa0e0+112*11,0x854e0+112*11,14,16,17,{"M","Su","m","pt"});
        style(0x10f740,0xb0d60,128,32,18,{"Results"});
        style(0x10ff60,0xb1580,48,16,19,{"5 Light","4 Light","4 Rain","3 Light",
              "Blue","Red","Trio","Moon","Bloom","Beasts","Ribbons","Junk","Dealer"});
    }
};
} // namespace nhfj
inline void hanaAssets(uint32_t* r,size_t n,const uint8_t* rom,size_t len) {
    if(!r||n<0x400000||!rom||len!=0x800000||std::memcmp(rom+59,"NHFJ",4))return;
    static const nhfj::Bank bank(rom);
    for(const auto& edit:bank.edits)edit.replace(r,n);
}
