#pragma once
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include "hanascript.h"

namespace hana_rules {
// CI4 and CI8 source textures, decoded by the original display lists.
// Each text strip is independent. Preserve its original dimensions,
// palette, scroll order and alpha format.
struct Sheet {
    uint8_t *ram;
    unsigned addr;
    int width,height;
    bool ci8=false;
    void index(int x,int y,unsigned shade) const {
        if(unsigned(x)>=unsigned(width) || unsigned(y)>=unsigned(height)) return;
        unsigned p=y*width+x;
        if(ci8) ram[(addr+p)^3]=uint8_t(shade);
        else {
            auto& b=ram[(addr+p/2)^3];
            b=uint8_t((p&1)?(b&240)|shade:(b&15)|(shade<<4));
        }
    }
    void clear(int x,int y,int w,int h,unsigned shade) const {
        for(int j=0;j<h;++j) for(int i=0;i<w;++i) index(x+i,y+j,shade);
    }
    void letters(int x,int y,int w,int h,const char* label,int color,
                 int scale=1,int border=-1,bool center=true) const {
        int size=0;
        for(auto p=label;*p;++p) size+=hana_script::alphabet[*p-32].advance;
        if(size<2) return;
        int target=(size-1)*scale;
        if(target>w) target=w;
        int v=h>=16?14:h>=11?9:7;
        int x0=x+(center?(w-target)/2:0), y0=y+(h-v)/2;
        for(int pass=border<0?1:0;pass<=1;++pass) {
            int at=0;
            for(auto p=label;*p;++p) {
                const auto& g=hana_script::alphabet[*p-32];
                for(int j=0;j<v;++j) {
                    int bits=g.rows[((2*j+1)*7)/(2*v)];
                    for(int i=0;i<5;++i) if(bits&(16>>i)) {
                        int d=pass?0:1;
                        int left=(at+i)*target/(size-1);
                        int right=(at+i+1)*target/(size-1);
                        clear(x0+left-d,y0+j-d,right-left+d*2,1+2*d,pass?color:border);
                    }
                }
                at+=g.advance;
            }
        }
    }
};
struct Bank {
    uint8_t *ram;
    void paragraph(unsigned addr,int rows,std::initializer_list<const char*> lines) const {
        Sheet page{ram,addr,256,12*rows};
        page.clear(0,0,256,12*rows,15);
        int row=0;
        for(const char* text:lines) {
            int ink=0;
            if(rows>=11 && !row) ink=9;
            if(rows==15 && (row==2 || row==6 || (addr==0x1335e0 && row==10))) ink=10;
            if(rows==11 && row) page.letters(87,12*row,155,12,text,ink,1,-1,false);
            else page.letters(2,12*row,252,12,text,ink);
            ++row;
        }
    }
    void description(unsigned addr,std::initializer_list<const char*> rows) const {
        for(const char* text:rows) {
            Sheet strip{ram,addr,192,12};
            strip.clear(0,0,192,12,15);
            strip.letters(1,0,190,12,text,0,1,-1,false);
            addr+=0x480;
        }
    }
    void badges(std::initializer_list<const char*> names) const {
        unsigned addr=0x10fe80;
        for(auto label:names) {
            Sheet sprite{ram,addr,48,12};
            sprite.clear(0,0,48,12,3);
            sprite.clear(0,0,48,1,0);
            sprite.letters(0,0,48,12,label,2,1,5);
            addr+=0x120;
        }
    }
    void title(unsigned addr,int w,const char *text,int color) const {
        Sheet t{ram,addr,w,24};
        t.clear(0,0,w,24,0);
        t.letters(0,0,w,24,text,color,2,1);
    }
    void callout(int id,int x,int y,int w,int h,const char *label,int bg=3,int ink=56) const {
        Sheet s{ram,unsigned(0x146020+19200*id),160,120,true};
        s.clear(x,y,w,h,bg);
        s.letters(x,y,w,h,label,ink);
    }
};

// The moving orange paper is one repeating 128x128 tile, loaded as
// four CI4 strips. Typeset the diagonal title in the original palette.
inline void paper(uint32_t* ram,const uint8_t* rom) {
    if(ram[0x933c0/4]!=hana_script::cartWord(rom,0x6e7c0) || ram[0x933c4/4]!=hana_script::cartWord(rom,0x6e7c4)) return;
    auto* bytes=reinterpret_cast<uint8_t*>(ram);
    for(unsigned i=0;i<8192;i+=127)
        if(bytes[(0x913c0+i)^3]!=rom[0x6c7c0+i]) return;
    bool shape[9][76]={};
    int cursor=1;
    for(char c:"64 Hanafuda") {
        if(!c) break;
        const auto& g=hana_script::alphabet[c-32];
        for(int j=0;j<7;++j)
            for(int i=0;i<5;++i)
                if(g.rows[j]&(16>>i)) shape[j+1][cursor+i]=true;
        cursor+=g.advance;
    }
    auto at=[&](int x,int y,int shade) {
        if(unsigned(x)>=128 || unsigned(y)>=128) return;
        Sheet part{bytes,0x913c0u+unsigned(x/32)*2048,32,128};
        part.index(x&31,y,shade);
    };
    for(int i=0;i<8192;++i) bytes[0x913c0+i]=0x33;
    // Both complete words and their shadows fit between the tile seams.
    for(int center:{37,91}) {
        for(int layer=0;layer<2;++layer)
            for(int v=1;v<8;++v)
                for(int u=1;u<cursor;++u) if(shape[v][u]) {
                    int x=center+u-cursor/2+v-4;
                    int y=center-u+cursor/2+v-4;
                    if(!layer) {
                        for(int j=-1;j<3;++j)
                            for(int i=-1;i<2;++i) at(x+i,y+j,10);
                    } else {
                        at(x,y,1+v/2);
                        at(x,y+1,1+v/2);
                    }
                }
    }
}

inline void choices(uint32_t* ram,const uint8_t* rom) {
    // Keep the five button textures independent from their animated
    // backgrounds. The game still controls the highlight and dimming.
    if(ram[0x10f6c0/4]!=hana_script::cartWord(rom,0xcb7d0) || ram[0x10fe60/4]!=hana_script::cartWord(rom,0xcbf70)) return;
    auto* bytes=reinterpret_cast<uint8_t*>(ram);
    for(unsigned i=0;i<8000;i+=37)
        if(bytes[(0x10d780+i)^3]!=rom[0xc9890+i]) return;
    constexpr const char* options[]={"Koi-Koi Rules","Hana-Awase Rules",
        "Oicho-Kabu Rules","Koi-Koi Sets","Hana-Awase Sets"};
    for(unsigned i=0;i<5;++i) {
        Sheet label{bytes,0x10d780+i*1600,160,20};
        label.clear(0,0,160,20,0);
        label.letters(7,0,146,20,options[i],9,2,1);
    }
}

inline void koiChoices(uint32_t* ram,const uint8_t* rom) {
    // Two 64x18 CI4 sprites share active and inactive palettes. The game
    // selects the current TLUT and draws each button frame independently.
    if(ram[0x10f300/4]!=hana_script::cartWord(rom,0xb0920) || ram[0x10f320/4]!=hana_script::cartWord(rom,0xb0940)) return;
    auto* bytes=reinterpret_cast<uint8_t*>(ram);
    constexpr unsigned base=0x10ee80, source=0xb04a0;
    for(unsigned i=0;i<0x480;++i)
        if(bytes[(base+i)^3]!=rom[source+i]) return;
    Sheet buttons{bytes,base,64,36};
    buttons.clear(0,0,64,36,15);
    buttons.letters(1,0,62,18,"STOP",1,2,14);
    for(int x:{1,37}) {
        buttons.letters(x,18,8,18,"K",1,2,14);
        buttons.letters(x+10,18,8,18,"O",1,2,14);
        buttons.letters(x+20,18,6,18,"I",1,2,14);
    }
    buttons.letters(29,18,6,18,"-",1,2,14);
    constexpr unsigned shades[]={9,9,8,7,6,5,4,3,2,1,2,3,4,5,6,7,7,7};
    for(int y=0;y<36;++y) for(int x=0;x<64;++x) {
        auto pair=bytes[(base+32*y+x/2)^3];
        if(((pair>>(x&1?0:4))&15)==1) buttons.index(x,y,shades[y%18]);
    }
}

inline void dialogs(uint32_t* ram,const uint8_t* rom) {
    auto* bytes=reinterpret_cast<uint8_t*>(ram);
    // The pause sheet is resident, but the story menu bank is reused by
    // gameplay. Accept only exact original sprites, including on reload.
    auto original=[&](unsigned addr,unsigned source,unsigned n) {
        for(unsigned i=0;i<n;++i)
            if(bytes[(addr+i)^3]!=rom[source+i]) return false;
        return true;
    };
    if(original(0x10fea0,0xc7800,0x1200)) {
        Sheet menu{bytes,0x10fea0,128,72};
        constexpr const char* labels[]={"Save","Continue","Quit"};
        for(int i=0;i<3;++i) {
            int y=i*24;
            // Leave the beveled border and original highlight TLUT intact.
            menu.clear(12,y+3,104,18,5);
            menu.clear(12,y+21,104,1,4);
            menu.clear(12,y+22,104,1,3);
            menu.letters(12,y+3,104,18,labels[i],10,2,0);
        }
    }
    if(original(0x1113c0,0xc8d20,0x300)) {
        Sheet quit{bytes,0x1113c0,96,16};
        quit.clear(0,0,96,16,0);
        quit.letters(1,0,94,16,"Quit?",2,2,4);
    }
    if(original(0x111b00,0xc9460,0x400)) {
        Sheet saved{bytes,0x111b00,128,16};
        saved.clear(0,0,128,16,0);
        saved.letters(1,0,126,16,"Game Saved",8,2,1);
    }
    if(original(0x10ebe0,0xc6540,0xc00)) {
        Sheet prompt{bytes,0x10ebe0,192,32};
        prompt.clear(0,0,192,32,0);
        prompt.letters(2,0,188,32,"Choose an Episode",6,2,1);
    }
    if(original(0x10f800,0xc7160,0x200)) {
        Sheet episode{bytes,0x10f800,64,16};
        for(int y=0;y<16;++y) for(int x=0;x<64;++x) {
            int v=(rom[0xc7160+y*32+x/2]>>(x&1?0:4))&15;
            if(v!=1 && v!=2 && v!=7 && v!=12) episode.index(x,y,2);
        }
        episode.letters(1,1,62,14,"Episode",0,2,11);
    }
    if(original(0xac1a0,0x875a0,0x1b80)) {
        Sheet pause{bytes,0xac1a0,128,110};
        pause.clear(0,0,128,110,15);
        constexpr const char* labels[]={"Resume","Set Progress","Taken Cards","Quit Game"};
        for(int i=0;i<4;++i) pause.letters(2,i*22,124,22,labels[i],11,2,0);
        pause.letters(0,88,56,22,"Yes",11,2,0);
        pause.letters(64,88,56,22,"No",11,2,0);
    }
    if(original(0xaf6c0,0x8aac0,0x780)) {
        Sheet finish{bytes,0xaf6c0,120,32};
        finish.clear(0,0,120,32,0);
        finish.letters(1,0,118,32,"Match Over",9,2,1);
    }
}

// Match results are drawn as two independent 48x48 images on opposite
// sides of each portrait. Keep the English word intact on the left.
inline void verdicts(uint32_t* ram,const uint8_t* rom) {
    auto bytes=reinterpret_cast<uint8_t*>(ram);
    auto replace=[&](unsigned source,int count,int type) {
        const unsigned dst=source+0x5e9e0, length=0x480*count;
        if(bytes[(dst+0x240)^3]!=rom[source+0x240]) return;
        for(unsigned i=0;i<length;++i)
            if(bytes[(dst+i)^3]!=rom[source+i]) return;
        for(int part=0;part<count;++part) {
            Sheet t{bytes,dst+unsigned(part)*0x480,48,48};
            bool mask[48][48]{};
            auto box=[&](int x,int y,int w,int h,bool fill=true) {
                for(int v=y;v<y+h;++v) for(int u=x;u<x+w;++u)
                    if(unsigned(u)<48 && unsigned(v)<48) mask[v][u]=fill;
            };
            int top=13, height=20;
            if(type<2 && part==0) {
                // Bold condensed capitals, with a slight forward pitch.
                auto glyph=[&](char c,int x,int w) {
                    const int wide=type==0 ? 4 : 3;
                    for(int row=0;row<height;++row) {
                        int a=x+(height-1-row)/8;
                        auto bar=[&](int l,int n) {box(a+l,top+row,n,1);};
                        switch(c) {
                        case 'W':
                            bar(row/15,3); bar(w-3-row/15,3);
                            if(row>=6 && row<height-4) bar(w/2-2,4);
                            if(row>=height-6 && row<height-4) {bar(2,5);bar(w-7,5);}
                            if(row>=height-4) {bar(2,4);bar(w-6,4);}
                            break;
                        case 'I': bar(0,w); break;
                        case 'N':
                            bar(0,wide);bar(w-wide,wide);
                            bar((w-wide)*(row*2+1)/(height*2),wide);
                            break;
                        case 'L':
                            bar(0,row>=height-4?w:wide);
                            break;
                        case 'O': case 'S':
                            if(row==0 || row==height-1) bar(2,w-4);
                            else if(row==1 || row==height-2) bar(1,w-2);
                            else if(row<4 || row>=height-4) bar(0,w);
                            else if(c=='O') { bar(0,wide);bar(w-wide,wide); }
                            else if(row<height/2-2) bar(0,wide);
                            else if(row>height/2+2) bar(w-wide,wide);
                            else bar(0,w);
                            break;
                        }
                    }
                };
                if(!type) {glyph('W',3,16);glyph('I',22,4);glyph('N',29,14);}
                else {glyph('L',3,6);glyph('O',12,9);glyph('S',24,8);glyph('S',35,8);}
            } else if(type==0) {
                // Cup, handles, stem and stepped base.
                top=5;height=37;
                for(int side:{0,1}) {
                    int left=side?32:4;
                    box(left,10,12,4);box(side?40:4,13,4,6);
                    for(int i=0;i<7;++i)box(side?39-i:5+i,19+i,4,2);
                    box(side?32:11,25,5,2);
                }
                box(11,5,26,4);box(13,9,22,11);
                for(int i=0;i<10;++i)box(13+i*8/10,20+i,22-2*(i*8/10),1);
                box(21,28,6,9);box(17,35,14,4);box(13,38,22,4);
                box(16,11,2,7,false);box(17,18,2,2,false);
            } else if(type==1) {
                // Two halves of the heart leave a visible lightning-shaped cut.
                top=6;height=35;
                for(int y=0;y<height;++y) {
                    int crack=y<10?25-y/3:y<16?22+(y-10):y<26?28-(y-16):18+(y-26)/2;
                    for(int x=4;x<=43;++x) {
                        int dx=x<24?x-14:x-33;
                        bool round=dx*dx+(y-10)*(y-10)<=106;
                        int d=x<24?23-x:x-24;
                        if((round || (y>=10 && d<=(34-y)*19/23)) && (x<crack-2 || x>crack+1))
                            box(x,top+y,1,1);
                    }
                }
                box(9,12,3,3,false);box(12,10,4,2,false);
            } else {
                const char* word=type==2?"DRAW":"BUST";
                int n=type==3 && part==2 ? 2 : 1;
                const int sx=n==1?6:3, sy=type==2?5:4;
                top=(48-7*sy)/2;height=7*sy;
                int start=(48-(n*6-1)*sx)/2;
                for(int k=0;k<n;++k) {
                    auto& g=hana_script::alphabet[word[part+k]-32];
                    for(int y=0;y<7;++y) for(int x=0;x<5;++x)
                        if(g.rows[y]&(16>>x)) box(start+(k*6+x)*sx,top+y*sy,sx,sy);
                }
            }
            const int clear=type==2?15:0, dark=type==2?14:1, light=type==2?0:type==3?15:3;
            t.clear(0,0,48,48,clear);
            for(int pass=0;pass<3;++pass) for(int y=0;y<48;++y) for(int x=0;x<48;++x) {
                if(!mask[y][x]) continue;
                int ramp=(y-top)*10/(height-1);
                int ink=type==0 ? 5+ramp : type==1 ? (ramp==0?4:5+ramp) :
                        type==2?2+ramp:13-ramp;
                if(pass==0) t.clear(x-2,y-2,5,6,dark);
                if(pass==1) {
                    t.clear(x-1,y-1,3,3,light);
                }
                if(pass==2) t.index(x,y,ink);
            }
        }
    };
    replace(0xb2d40,2,0);
    replace(0xb3660,2,1);
    replace(0xb3f80,4,2);
    replace(0xb61e0,3,3);
}

inline void digits(uint32_t* ram,const uint8_t* rom) {
    // Labels on the Oicho-Kabu reference cards, with original green trim.
    if(ram[0xb0f20/4]!=hana_script::cartWord(rom,0x8c320) || ram[0xb0f24/4]!=hana_script::cartWord(rom,0x8c324)) return;
    auto* bytes=reinterpret_cast<uint8_t*>(ram);
    if(bytes[(0xb0a20+11*8+4)^3]!=rom[0x8be20+11*8+4]) return;
    for(unsigned i=0;i<1280;i+=17) if(bytes[(0xb0a20+i)^3]!=rom[0x8be20+i]) return;
    constexpr const char* numbers[]={"1","2","3","4","5","6","7","8","9","10"};
    Sheet s{bytes,0xb0a20,16,160};
    for(int i=0;i<10;++i) {
        s.clear(1,i*16+1,14,14,1);
        s.letters(1,i*16+1,14,14,numbers[i],5,i==9?1:2);
    }
}

inline void diagrams(Bank bank) {
    // The lesson illustrations are stored as fourteen indexed pictures.
    // Change their embedded labels without changing the cards or players.
    for(int id:{0,1,2,3,4}) {
        bank.callout(id,11,44,32,8,"Rd 1",11);
        bank.callout(id,11,77,10,9,"D",188);
    }
    for(int id:{1,2,3,4}) {
        bank.callout(id,133,49,22,10,"20M",3,74);
        bank.callout(id,133,60,22,10,"20M",3,74);
    }
    bank.callout(0,37,12,30,15,"Deck",11);
    bank.callout(0,68,29,28,14,"Table",188);
    bank.callout(0,103,49,54,22,"8 up",11);
    bank.callout(0,103,93,54,16,"8 each",11);
    bank.callout(1,98,92,37,16,"Hand",11);
    for(int id:{2,3,4}) {
        int y=id==2?54:id==3?67:30;
        bank.callout(id,58,y,39,11,id==3?"Koi!":"Stop",188);
        bank.callout(id,70,id==4?42:81,40,9,"3 mon",3,74);
        bank.callout(id,136,84,18,8,"P",11);
        bank.callout(id,121,103,33,8,"Sets",11);
    }
    bank.callout(3,58,54,39,9,"Stop",11);
    bank.callout(2,58,71,39,9,"Koi!",11);
    bank.callout(4,135,20,19,9,"3L",11);
    bank.callout(4,135,41,19,9,"P",11);
    for(int id:{5,6,8,9,10,11,12,13}) bank.callout(id,8,5,34,10,"Rd 1",11);
    bank.callout(5,14,70,29,14,"Table",188);
    bank.callout(5,92,95,62,18,"7 each",11);
    bank.callout(7,19,16,24,82,"End",11);
    bank.callout(7,65,17,22,81,"Deck",19);
    bank.callout(7,126,17,22,81,"Hand",188);
    bank.callout(8,36,22,30,15,"Deck",11);
    bank.callout(8,50,52,29,14,"Table",188);
    bank.callout(8,5,100,62,15,"Dealer",11);
    for(int id:{8,9,10,11,12,13}) bank.callout(id,9,65,9,9,"D",188);
    bank.callout(11,54,25,64,10,"Draw?",11);
    bank.callout(11,118,43,33,11,"Yes",188);
    bank.callout(11,118,54,33,12,"No",11);
    bank.callout(13,52,43,35,12,"Oicho",188);
    bank.callout(13,10,95,34,12,"Goke",188);
    bank.callout(13,48,79,63,16,"Player wins",11);
}
} // namespace hana_rules

inline void hanaRules(uint32_t* ram,size_t ramSize,const uint8_t* rom,size_t romSize) {
    using namespace hana_rules;
    if(!ram || ramSize<0x187c20 || !rom || romSize!=0x800000) return;
    paper(ram,rom);
    choices(ram,rom);
    koiChoices(ram,rom);
    dialogs(ram,rom);
    verdicts(ram,rom);
    digits(ram,rom);
    // Only the help scene maps this entire bank. Verify source palettes
    // and original text slices before writing once per load.
    if(ram[0x11afc0/4]!=hana_script::cartWord(rom,0xd70d0) || ram[0x187a20/4]!=hana_script::cartWord(rom,0x143b30) ||
       ram[0x1457c0/4]!=hana_script::cartWord(rom,0x1018d0) || ram[0x111620/4]!=hana_script::cartWord(rom,0xcd730)) return;
    auto* bytes=reinterpret_cast<uint8_t*>(ram);
    for(unsigned address:{0x10fe80u,0x1119c0u,0x1257e0u,0x138fe0u,0x145e00u,0x146020u,0x187a20u})
        for(unsigned i=0;i<64;i+=3)
            if(bytes[(address+i)^3]!=rom[address+i-0x43ef0]) return;
    Bank bank{bytes};
    bank.paragraph(0x1119c0, 5, {
        "Koi-Koi is a two-player matching game. Make a",
        "scoring set before your opponent to earn its",
        "value in mon. Deal eight cards to each player",
        "and eight to the table."
    });
    bank.paragraph(0x1137c0, 5, {
        "The dealer starts. Play one card from your",
        "hand, then turn over the top card of the deck.",
        "Take matching pairs. Unmatched cards stay on",
        "the table."
    });
    bank.paragraph(0x1155c0, 5, {
        "When you complete a set, choose Stop or",
        "Koi-Koi. If you choose Stop, the round ends.",
        "Your opponent pays you the value of your",
        "scoring sets."
    });
    bank.paragraph(0x1173c0, 5, {
        "",
        "Call Koi-Koi to keep playing for a bigger",
        "score. When you complete another scoring set,",
        "you get another chance to stop."
    });
    bank.paragraph(0x1191c0, 5, {
        "",
        "After you call Koi-Koi, your opponent could",
        "complete a set and call Stop first. If that",
        "happens, your sets score nothing."
    });
    bank.paragraph(0x11afe0, 6, {
        "Hana-Awase (Baka-Bana) is for three players.",
        "Collect high cards and form sets. Deal seven",
        "cards each and six face up to the table.",
        "Stack the rest face down."
    });
    bank.paragraph(0x11d3e0, 5, {
        "",
        "The dealer starts. Play one card, then turn",
        "over the top card of the deck. Take matching",
        "pairs. Unmatched cards stay on the table."
    });
    bank.paragraph(0x11f1e0, 2, {
        "The round ends when the players' hands, table",
        "and deck are all empty."
    });
    bank.paragraph(0x11fde0, 15, {
        "Hana-Awase special rules",
        "",
        "Low score",
        "A hand worth 20 points or less voids the round.",
        "No points change hands. Deal again.",
        "",
        "Rain and wild cards",
        "Choose one of three rules for the Rain card.",
        "1. Void set bonuses and count only the cards.",
        "2. Score Rain as a 20-point set. No wild card.",
        "3. Use the willow plain as a wild card.",
        "   In that case, the Rain rule is off."
    });
    bank.paragraph(0x1257e0, 5, {
        "In Oicho-Kabu you play against the dealer.",
        "With two or three cards, get as close as",
        "possible to nine. Only the last digit of the",
        "total counts."
    });
    bank.paragraph(0x1275e0, 3, {
        "Lay four cards face up. Stack the rest face",
        "down. The dealer draws one card from the deck."
    });
    bank.paragraph(0x1287e0, 2, {
        "The other players bet on the face-up cards.",
        "The dealer cannot bet."
    });
    bank.paragraph(0x1293e0, 3, {
        "Deal a second card face down on each table",
        "card. Check the total of the hand you backed."
    });
    bank.paragraph(0x12a5e0, 3, {
        "Choose Yes to draw one more card, or No to",
        "stand with two. Choosing Yes gives you a third",
        "card."
    });
    bank.paragraph(0x12b7e0, 6, {
        "",
        "The dealer draws a second card and may take a",
        "third. With a two-card total of six, the dealer",
        "may settle one hand before drawing the third",
        "card."
    });
    bank.paragraph(0x12dbe0, 4, {
        "Showdown! Reveal each total and compare it to",
        "the dealer's. The dealer collects on winning",
        "hands and pays out on losing hands."
    });
    bank.paragraph(0x12f3e0, 11, {
        "Names of the scores",
        "1    Pin",
        "2    Nizou",
        "3    Santa",
        "4    Yosha",
        "5    Goke",
        "6    Roppou",
        "7    Shichiken",
        "8    Oicho",
        "9    Kabu",
        "10   Buta"
    });
    bank.paragraph(0x1335e0, 15, {
        "Oicho-Kabu special rules",
        "",
        "Passing the deal",
        "Change dealers if the dealer loses the bank",
        "or doubles the amount they started with.",
        "",
        "The dealer's special win",
        "A dealer's four or nine followed by a one",
        "wins automatically unless beaten by triples.",
        "",
        "Triples",
        "Three cards of one rank pay triple, even",
        "against the dealer's special win. If both",
        "sides have triples, compare the totals."
    });
    bank.description(0x138fe0, {
        "Crane, curtain and moon,",
        "Rain Man and phoenix",
        "All four brights",
        "other than Rain",
        "Rain and any three",
        "of the other brights",
        "Three brights",
        "other than Rain",
        "Peony, mum and maple ribbons",
        "Pine, plum and cherry ribbons",
        "Boar, deer and butterflies",
        "Moon with sake cup",
        "Curtain with sake cup",
        "Five animal cards",
        "+1 mon for each extra",
        "Five ribbons",
        "+1 mon for each extra",
        "Ten plain cards",
        "+1 mon for each extra"
    });
    bank.description(0x13e560, {
        "Crane, curtain and moon,",
        "Rain Man and phoenix",
        "All four brights",
        "other than Rain",
        "Peony, mum and maple ribbons",
        "Pine, plum and cherry ribbons",
        "7 ribbons, no willow",
        "6 ribbons, no willow",
        "Moon, curtain and sake cup",
        "Crane, warbler and curtain",
        "Boar, deer and butterflies",
        "Crane, phoenix and moon",
        "Moon with sake cup",
        "Curtain with sake cup",
        "Wisteria, iris and bush clover",
        "All four wisteria cards",
        "All four paulownia cards",
        "All four willow cards"
    });
    bank.badges({
        "Wisteria",
        "Paulow.",
        "Willow",
        "Animals",
        "Birds",
        "5 Lights",
        "4 Lights",
        "3 Lights",
        "4 Rain",
        "Blue",
        "Poetry",
        "6 Strips",
        "7 Strips",
        "Moon",
        "Flowers",
        "Beasts",
        "Ribbons",
        "Plains",
        "Cup",
        "Grass",
        "Spring"
    });

    bank.title(0x143660,176,"Koi-Koi Rules",4);
    bank.title(0x143ec0,176,"Hana-Awase Rules",2);
    bank.title(0x144720,224,"Oicho-Kabu Rules",4);
    bank.title(0x1451c0,128,"Koi-Koi Sets",4);
    bank.title(0x1457e0,128,"Hana-Awase Sets",2);
    Sheet units{bytes,0x111640,12,144};
    units.clear(0,120,12,24,0);
    units.letters(0,120,12,12,"pt",12);
    units.letters(0,132,12,12,"M",12);
    Sheet arrows{bytes,0x145e00,16,64};
    arrows.clear(0,0,16,32,0);
    arrows.letters(0,1,16,14,"Up",3,1,1);
    arrows.letters(0,17,16,14,"Dn",3,1,8);
    diagrams(bank);
}
