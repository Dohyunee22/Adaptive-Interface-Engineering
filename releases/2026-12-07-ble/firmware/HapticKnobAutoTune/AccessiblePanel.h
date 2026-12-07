


#pragma once

#include <Arduino.h>
#include <Adafruit_GFX.h>

#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeSans18pt7b.h>
#include <Fonts/FreeSans24pt7b.h>

#include <math.h>

#include "AccessibleEdition.h"
#include "AccessibleView.h"
#include "src/accessible_kit/white_ui_view.h"

namespace WhiteUI {

constexpr uint16_t rgb(
    uint8_t r,uint8_t g,uint8_t b
) {
    return ((r & 248) << 8)
         | ((g & 252) << 3)
         | (b >> 3);
}

struct Palette {

    uint16_t bg;
    uint16_t fg;
    uint16_t muted;
    uint16_t track;

    uint16_t blue;
    uint16_t gold;
    uint16_t red;
    uint16_t green;
};

inline Palette palette(unsigned theme) {

    if (theme == 1) {
        return {
            rgb(11,11,15),
            rgb(245,245,247),
            rgb(180,180,185),
            rgb(48,48,54),
            rgb(112,147,255),
            rgb(242,204,69),
            rgb(255,100,90),
            rgb(83,211,132)
        };
    }

    if (theme == 2) {
        return {
            0xFFFF,
            0x0000,
            rgb(65,65,65),
            rgb(190,190,190),
            rgb(0,40,170),
            rgb(125,80,0),
            rgb(170,0,0),
            rgb(0,100,45)
        };
    }



    return {
        rgb(245,242,233),
        rgb(25,25,25),
        rgb(89,87,79),
        rgb(218,214,204),
        rgb(35,75,190),
        rgb(158,117,12),
        rgb(198,55,45),
        rgb(35,120,75)
    };
}

class Renderer {

    bool drawn = false;
    bool blanked = false;

    uint8_t oldTheme = 255;

    View old;



    static unsigned themeOf(const accessible_ui::Snapshot& s) {
        return s.contrast ? 2u : s.dark ? 1u : 0u;
    }

    static View project(const accessible_ui::Snapshot& s) {
        View result;
        Frame& f=result.frame;
        memcpy(f.heading,s.heading,sizeof(f.heading));
        memcpy(f.value,s.value,sizeof(f.value));
        memcpy(f.subtitle,s.subtitle,sizeof(f.subtitle));
        memcpy(f.detail,s.detail,sizeof(f.detail));
        memcpy(f.footer,s.footer,sizeof(f.footer));
        f.large=s.large;
        f.graph=s.graph;
        f.count=s.graphCount;
        memcpy(f.samples,s.samples,sizeof(f.samples));
        result.glyph=static_cast<Glyph>(s.glyph);
        result.tone=static_cast<Tone>(s.tone);
        result.ringTone=static_cast<Tone>(s.ringTone);
        result.footerTone=static_cast<Tone>(s.footerTone);
        result.ring=s.ring;
        result.gauge=s.gauge;
        result.bars=s.bars;
        return result;
    }

    static uint16_t color(
        Tone tone,const Palette& p
    ) {
        switch (tone) {
            case Tone::Gold: return p.gold;
            case Tone::Red: return p.red;
            case Tone::Green: return p.green;
            case Tone::Gray: return p.muted;
            default: return p.blue;
        }
    }


    static void text(
        Adafruit_GFX& g,
        const char* value,
        int y,int width,int height,
        unsigned level,uint16_t fg
    ) {

        g.setTextWrap(false);
        g.setTextSize(1);
        g.setTextColor(fg);

        const GFXfont* fonts[] = {
            nullptr,
            &FreeSans12pt7b,
            &FreeSans18pt7b,
            &FreeSans24pt7b
        };

        if (level > 3) level = 3;

        int16_t x1=0,y1=0;
        uint16_t w=0,h=0;

        for (;;) {

            g.setFont(fonts[level]);

            g.getTextBounds(
                value,0,0,&x1,&y1,&w,&h
            );

            if (
                (int(w)<=width && int(h)<=height) ||
                level==0
            ) break;

            --level;
        }

        char shortened[32];

        if (int(w)>width) {

            unsigned limit=unsigned(width)/6u;

            if (limit>31) limit=31;

            if (limit >= 3u) {
                snprintf(
                    shortened,sizeof(shortened),
                    "%.*s...",int(limit-3u),value
                );
            } else {
                snprintf(
                    shortened,sizeof(shortened),
                    "%.*s",int(limit),value
                );
            }

            value=shortened;

            g.getTextBounds(
                value,0,0,&x1,&y1,&w,&h
            );
        }

        g.setCursor(
            120-int(w)/2-x1,
            y+(height-int(h))/2-y1
        );

        g.print(value);
        g.setFont(nullptr);
    }

    static void row(
        Adafruit_GFX& g,
        const char* value,
        int y,int width,int height,
        unsigned level,uint16_t fg,
        const Palette& p
    ) {

        g.fillRect(
            120-width/2,y,width,height,p.bg
        );

        text(g,value,y,width,height,level,fg);
    }


    static void heading(
        Adafruit_GFX& g,
        const char* value,
        const Palette& p
    ) {

        g.fillRect(60,33,120,14,p.bg);

        g.setFont(nullptr);
        g.setTextSize(1);
        g.setTextWrap(false);
        g.setTextColor(p.muted);

        const size_t n=strlen(value);

        if (!n) return;

        if (n>16) {
            text(g,value,33,120,14,0,p.muted);
            return;
        }

        const int spacing=7;

        const int start=
            120-(int(n)*spacing-1)/2;

        for (size_t i=0;i<n;++i) {

            g.setCursor(
                start+int(i)*spacing,36
            );

            g.print(value[i]);
        }
    }


    static bool percentValue(
        Adafruit_GFX& g,
        const char* value,
        bool large,
        uint16_t fg
    ) {

        size_t n=strlen(value);

        if (n<2 || n>4 || value[n-1]!='%') {
            return false;
        }

        for (size_t i=0;i<n-1;++i) {
            if (value[i]<'0' || value[i]>'9') {
                return false;
            }
        }

        char number[5]={};

        memcpy(number,value,n-1);

        int16_t nx,ny,ux,uy;
        uint16_t nw,nh,uw,uh;

        const GFXfont* mainFont =
            large ? &FreeSans24pt7b
                  : &FreeSans18pt7b;

        g.setTextSize(1);
        g.setFont(mainFont);

        g.getTextBounds(
            number,0,0,&nx,&ny,&nw,&nh
        );

        g.setFont(&FreeSans12pt7b);

        g.getTextBounds(
            "%",0,0,&ux,&uy,&uw,&uh
        );

        int total=int(nw)+5+int(uw);

        int baseline=
            86+(50-int(nh))/2-ny;

        if (
            total>176 ||
            nh>50 ||
            baseline+uy<86 ||
            baseline+uy+int(uh)>136
        ) {

            g.setFont(nullptr);
            return false;
        }

        int left=120-total/2;

        g.setTextColor(fg);

        g.setFont(mainFont);

        g.setCursor(left-nx,baseline);

        g.print(number);

        g.setFont(&FreeSans12pt7b);

        g.setCursor(
            left+int(nw)+5-ux,
            baseline
        );

        g.print("%");

        g.setFont(nullptr);

        return true;
    }

    static void arc(
        Adafruit_GFX& g,
        int cx,int cy,int radius,
        float start,float end,
        uint16_t c
    ) {

        constexpr float rad=0.01745329252f;

        int px=cx+int(roundf(
            cosf(start*rad)*radius
        ));

        int py=cy+int(roundf(
            sinf(start*rad)*radius
        ));

        while (start<end) {

            start+=5.0f;

            if (start>end) start=end;

            int x=cx+int(roundf(
                cosf(start*rad)*radius
            ));

            int y=cy+int(roundf(
                sinf(start*rad)*radius
            ));

            g.drawLine(px,py,x,y,c);

            px=x;
            py=y;
        }
    }

    static void segment(
        Adafruit_GFX& g,
        unsigned index,
        uint16_t c
    ) {

        float a=-90.0f+float(index)*3.6f;

        for (int r=106;r<=109;++r) {

            arc(g,120,120,r,a,a+3.6f,c);
        }
    }



    void updateRing(
        Adafruit_GFX& g,
        const View& v,
        const Palette& p,
        bool full
    ) {

        if (!v.ring) {

            if (!full && old.ring) {
                for (unsigned i=0; i<100; ++i) {
                    segment(g, i, p.bg);
                }
            }
            return;
        }

        const int gauge =
            v.gauge < 0 ? 0 :
            v.gauge > 100 ? 100 : v.gauge;

        for (unsigned i=0; i<100; ++i) {
            segment(g, i, p.track);
        }

        const uint16_t active =
            color(v.ringTone, p);

        for (unsigned i=0; i<unsigned(gauge); ++i) {
            segment(g, i, active);
        }
    }

    static void drawGlyph(
        Adafruit_GFX& g,
        const View& v,
        const Palette& p
    ) {

        g.fillRect(80,48,80,38,p.bg);

        const uint16_t c=color(v.tone,p);

        switch (v.glyph) {

        case Glyph::Check:

            g.drawCircle(120,66,15,c);
            g.drawCircle(120,66,14,c);

            for (int i=0;i<3;++i) {

                g.drawLine(
                    110,65+i,117,72+i,c
                );

                g.drawLine(
                    117,72+i,130,58+i,c
                );
            }
            break;

        case Glyph::Sun:

            g.drawCircle(120,66,9,c);
            g.drawCircle(120,66,8,c);

            for (int i=0;i<8;++i) {

                float a=i*0.7853981634f;

                g.drawLine(
                    120+int(cosf(a)*12),
                    66+int(sinf(a)*12),
                    120+int(cosf(a)*17),
                    66+int(sinf(a)*17),c
                );
            }
            break;

        case Glyph::Moon:

            g.fillCircle(120,66,16,c);

            g.fillCircle(128,58,14,p.bg);
            break;

        case Glyph::Bars:

            for (int i=0;i<5;++i) {

                int h=7+i*6;

                g.fillRect(
                    94+i*11,80-h,7,h,
                    i<v.bars ? c : p.track
                );
            }
            break;

        case Glyph::Wifi:

            for (int i=0;i<3;++i) {

                int r=10+i*8;

                arc(g,120,80,r,-140,-40,c);
                arc(g,120,80,r-1,-140,-40,c);
            }

            g.fillCircle(120,80,3,c);
            break;

        case Glyph::Warning:

            g.drawTriangle(
                120,49,141,82,99,82,c
            );

            g.drawTriangle(
                120,52,138,80,102,80,c
            );

            g.fillRoundRect(
                118,60,4,11,2,c
            );

            g.fillCircle(120,76,2,c);
            break;

        case Glyph::Wave: {

            const int heights[]={8,19,32,19,8};

            for (int i=0;i<5;++i) {

                g.fillRoundRect(
                    96+i*11,
                    66-heights[i]/2,
                    5,heights[i],2,c
                );
            }
            break;
        }

        case Glyph::Clock:

            g.drawCircle(120,66,15,c);
            g.drawCircle(120,66,14,c);

            g.drawLine(120,66,120,55,c);
            g.drawLine(120,66,129,70,c);
            break;

        case Glyph::Star: {

            int px=120;
            int py=50;

            for (int i=1;i<=10;++i) {

                float a=
                    i*0.62831853f-1.5707963f;

                int r=i%2 ? 7 : 16;

                int x=120+int(cosf(a)*r);
                int y=66+int(sinf(a)*r);

                g.drawLine(px,py,x,y,c);

                px=x;
                py=y;
            }
            break;
        }

        case Glyph::Trend:

            g.drawFastHLine(96,79,48,p.track);

            g.drawLine(97,76,108,64,c);
            g.drawLine(108,64,119,70,c);
            g.drawLine(119,70,131,53,c);
            g.drawLine(131,53,143,58,c);

            g.fillCircle(143,58,2,c);
            break;

        case Glyph::Sensor:

            g.drawRect(108,54,24,24,c);
            g.drawRect(113,59,14,14,c);

            for (int i=0;i<3;++i) {

                int y=58+i*8;
                int x=112+i*8;

                g.drawFastHLine(102,y,6,c);
                g.drawFastHLine(132,y,6,c);

                g.drawFastVLine(x,49,5,c);
                g.drawFastVLine(x,78,5,c);
            }
            break;

        case Glyph::Info:

            g.drawCircle(120,66,15,c);
            g.fillCircle(120,58,2,c);
            g.fillRect(118,64,4,12,c);
            break;

        case Glyph::Logo:

            g.fillCircle(118,66,16,p.blue);
            g.fillCircle(118,66,11,p.bg);
            g.fillCircle(118,66,5,p.gold);

            g.fillRect(118,50,20,4,p.red);
            break;

        case Glyph::Sliders:

            for (int i=0;i<3;++i) {

                int y=55+i*11;

                g.drawFastHLine(96,y,48,c);

                int x=i==1 ? 132 : 110;

                g.fillCircle(x,y,5,p.bg);
                g.drawCircle(x,y,4,c);
            }
            break;

        default:
            break;
        }
    }

    static void graph(
        Adafruit_GFX& g,
        const Frame& f,
        const Palette& p
    ) {

        g.fillRect(32,86,176,50,p.bg);

        g.drawFastHLine(42,132,156,p.track);

        if (f.count<2 || f.count>24) {

            text(
                g,"NO HISTORY",
                95,156,25,1,p.muted
            );

            return;
        }

        for (unsigned i=1;i<f.count;++i) {

            int x0=44+(i-1)*152/(f.count-1);
            int x1=44+i*152/(f.count-1);

            int y0=130-int(f.samples[i-1])*40/4095;
            int y1=130-int(f.samples[i])*40/4095;

            g.drawLine(x0,y0,x1,y1,p.blue);

            g.fillCircle(x1,y1,1,p.blue);
        }
    }

#if DIAL_BLOCKS_GAME

    bool gameDrawn=false;
    uint8_t oldCells[Blocks::Game::H][Blocks::Game::W]={};
    uint32_t oldGameScore=UINT32_MAX;
    uint16_t oldGameLines=UINT16_MAX;
    int oldGamePhase=-1,oldGameReason=-1,oldGameNext=-1,oldGameStatus=-1;
    static uint16_t blockColor(uint8_t n,const Palette& p){
        switch(n){case 1:case 5:case 6:return p.blue;case 2:case 4:return p.gold;case 3:case 7:return p.red;default:return p.bg;}
    }
    void drawGame(Adafruit_GFX& g,const accessible_ui::Snapshot& m,const Palette& p){
        const bool full=!gameDrawn||oldTheme!=themeOf(m);
        constexpr int X=86,Y=50,C=10;
        if(full){g.fillScreen(p.bg);g.drawRect(X-1,Y-1,Blocks::Game::W*C+2,Blocks::Game::H*C+2,p.track);
          text(g,"BLOCKS",20,130,18,1,p.fg);
          g.fillRect(X,Y,Blocks::Game::W*C,Blocks::Game::H*C,p.bg);
          g.setFont(nullptr);g.setTextSize(1);g.setTextColor(p.muted);g.setCursor(157,64);g.print("NEXT");g.setCursor(40,70);g.print("LINES");
        }
        for(int j=0;j<Blocks::Game::H;++j)for(int i=0;i<Blocks::Game::W;++i){uint8_t n=m.game[j][i];if(full||n!=oldCells[j][i]){g.fillRect(X+i*C,Y+j*C,C,C,p.bg);if(n)g.fillRect(X+i*C+1,Y+j*C+1,C-2,C-2,blockColor(n,p));else g.drawPixel(X+i*C+5,Y+j*C+5,p.track);oldCells[j][i]=n;}}
        if(full||oldGameNext!=m.gameNext){g.fillRect(153,78,36,36,p.bg);uint16_t mask=Blocks::Game::shape(m.gameNext,0);for(int j=0;j<4;++j)for(int i=0;i<4;++i)if(mask&(1u<<(j*4+i)))g.fillRect(154+i*8,80+j*8,7,7,blockColor(m.gameNext+1,p));oldGameNext=m.gameNext;}
        if(full||oldGameLines!=m.gameLines){char buf[8];snprintf(buf,sizeof(buf),"%u",unsigned(m.gameLines));g.fillRect(39,84,42,18,p.bg);g.setFont(nullptr);g.setTextSize(1);g.setTextColor(p.fg);g.setCursor(40,89);g.print(buf);oldGameLines=m.gameLines;}
        if(full||oldGameScore!=m.gameScore){char buf[24];snprintf(buf,sizeof(buf),"SCORE %lu",(unsigned long)m.gameScore);g.fillRect(60,174,120,12,p.bg);text(g,buf,174,120,12,0,p.fg);oldGameScore=m.gameScore;}
        int status=m.gameStatus;
        if(full||oldGamePhase!=int(m.gamePhase)||oldGameReason!=int(m.gameReason)||oldGameStatus!=status){
            g.fillRect(48,188,144,24,p.bg);
            if(m.gamePhase==Blocks::Game::Running){text(g,"TURN L/R / REST: ROTATE",188,144,12,0,p.fg);text(g,"STILL 8S TO EXIT",201,132,10,0,p.muted);}
            else {const char* msg=m.gameReason==Blocks::Game::StackFull?"GAME OVER":m.gameReason==Blocks::Game::SensorLost?"SENSOR CHECK":"SESSION ENDED";text(g,msg,188,144,12,0,p.red);text(g,"TURN TO BROWSE",201,132,10,0,p.muted);}
            g.fillRect(67,39,106,10,p.bg);text(g,status==2?"SENSOR CHECK":status==1?"LOCAL / NOT SYNCED":"LOCAL GAME",39,106,10,0,status?p.red:p.muted);
            oldGamePhase=m.gamePhase;oldGameReason=m.gameReason;oldGameStatus=status;
        }
        oldTheme=themeOf(m);gameDrawn=true;drawn=false;blanked=false;
    }
#endif

public:



    void boot(Adafruit_GFX& g) {

        const Palette p=palette(0);

        g.fillScreen(p.bg);

        g.fillCircle(112,73,32,p.blue);

        g.fillCircle(112,73,23,p.bg);

        g.fillRect(112,41,42,9,p.red);

        g.fillCircle(
            112,73,11,rgb(212,160,23)
        );

        text(
            g,"Accessible",
            112,164,28,1,p.fg
        );

        text(
            g,"Dial",
            140,140,24,1,p.fg
        );

        text(
            g,"WHITE EDITION",
            170,132,14,0,p.muted
        );

        g.fillRect(96,192,13,4,p.blue);

        g.fillRect(
            113,192,13,4,
            rgb(212,160,23)
        );

        g.fillRect(130,192,13,4,p.red);

        drawn=false;
        blanked=false;
    }

    void draw(
        Adafruit_GFX& g,
        const accessible_ui::Snapshot& m
    ) {

        const Palette p=palette(
            themeOf(m)
        );

#if DIAL_BLOCKS_GAME
        if(m.gameVisible){drawGame(g,m,p);return;}
        if(gameDrawn){gameDrawn=false;drawn=false;}
#endif
        if (m.blank && m.sensorHealthy) {

            if (!blanked ||
                oldTheme != themeOf(m)) {

                g.fillScreen(p.bg);
            }

            oldTheme = themeOf(m);
            blanked=true;
            drawn=false;

            return;
        }

        const View v=project(m);

        const Frame& f=v.frame;
        const Frame& before=old.frame;

        const bool full=
            !drawn ||
            blanked ||
            oldTheme!=themeOf(m);

        if (full) {
            g.fillScreen(p.bg);
        }

        if (
            full ||
            old.ring!=v.ring ||
            old.gauge!=v.gauge ||
            old.ringTone!=v.ringTone
        ) {

            updateRing(g,v,p,full);
        }

        if (
            full ||
            strcmp(before.heading,f.heading)
        ) {

            heading(g,f.heading,p);
        }

        if (
            full ||
            old.glyph!=v.glyph ||
            old.tone!=v.tone ||
            old.bars!=v.bars
        ) {

            drawGlyph(g,v,p);
        }

        const bool graphChanged=
            full ||
            before.graph!=f.graph ||
            before.count!=f.count ||
            memcmp(
                before.samples,f.samples,
                sizeof(f.samples)
            )!=0;

        if (f.graph) {

            if (graphChanged) {
                graph(g,f,p);
            }

        } else if (
            graphChanged ||
            before.large!=f.large ||
            strcmp(before.value,f.value)
        ) {

            g.fillRect(32,86,176,50,p.bg);

            if (!percentValue(
                    g,f.value,f.large,p.fg
                )) {

                text(
                    g,f.value,86,176,50,
                    f.large ? 3 : 2,p.fg
                );
            }
        }

        if (
            full ||
            strcmp(before.subtitle,f.subtitle)
        ) {

            row(
                g,f.subtitle,
                140,176,14,0,p.muted,p
            );
        }

        if (
            full ||
            strcmp(before.detail,f.detail)
        ) {

            row(
                g,f.detail,
                157,164,13,0,p.fg,p
            );
        }

        if (
            full ||
            old.footerTone!=v.footerTone ||
            strcmp(before.footer,f.footer)
        ) {

            g.drawFastHLine(
                78,175,84,p.track
            );

            g.fillCircle(
                120,184,3,
                color(v.footerTone,p)
            );

            row(
                g,f.footer,
                191,120,13,0,
                color(v.footerTone,p),p
            );
        }

        old=v;

        oldTheme=themeOf(m);

        drawn=true;
        blanked=false;
    }
};

}

namespace accessible_ui {
class AppPanel {
  WhiteUI::Renderer renderer_{};
public:
  void boot(Adafruit_GFX& lcd){invalidate();renderer_.boot(lcd);}
  void invalidate(){renderer_=WhiteUI::Renderer{};}
  template<class Display> void show(Display& lcd,const Snapshot& frame){renderer_.draw(lcd,frame);}
};
}
