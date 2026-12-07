#pragma once
#include <stdint.h>
namespace ContextServices {
inline int classify(bool valid,int raw,int threshold,bool lowIsDark){if(!valid||raw<0||raw>4095||threshold<64||threshold>4031)return -1;int d=raw-threshold;if(d>-64&&d<64)return -1;return (lowIsDark?d<0:d>0)?0:1;}
inline int scene(int index){return index==0?25:index==1?65:index==2?85:-1;}
// Explicitly taught, session-only preferences. No background actuation.
struct Preferences {
 struct Band {int value=-1;unsigned count=0;int recent[8]={};unsigned used=0;};
 Band bands[2]; bool previewed=false; int previewBand=-1,previewValue=-1;uint32_t at=0;
 void clearPreview(){previewed=false;previewBand=-1;previewValue=-1;}
 void clear(){bands[0]=Band{};bands[1]=Band{};clearPreview();}
 static int band(bool valid,bool dark){return valid?(dark?0:1):-1;}
 bool teach(int b,int actual){if(b<0||b>1||actual<0||actual>100)return false;auto& x=bands[b];if(x.used<8)x.recent[x.used++]=actual;else{for(int i=0;i<7;i++)x.recent[i]=x.recent[i+1];x.recent[7]=actual;}if(!x.count){x.value=actual;x.count=1;}else{unsigned n=x.count<8?x.count:7;x.value=(x.value*int(n)+actual+int((n+1)/2))/int(n+1);x.count=n+1;}clearPreview();return true;}
 int get(int b)const{return b>=0&&b<=1&&bands[b].count?bands[b].value:-1;}
 int preview(int b,uint32_t now){clearPreview();int v=get(b);if(v>=0){previewed=true;previewBand=b;previewValue=v;at=now;}return v;}
 void validate(int b,uint32_t now){if(previewed&&(b!=previewBand||uint32_t(now-at)>=30000u||get(b)!=previewValue))clearPreview();}
 int apply(int b,uint32_t now){validate(b,now);int v=previewed?previewValue:-1;clearPreview();return v;}
};
inline const char* previewText(int v){
 static const char* const a[]={
"PREVIEW 0%",
"PREVIEW 1%",
"PREVIEW 2%",
"PREVIEW 3%",
"PREVIEW 4%",
"PREVIEW 5%",
"PREVIEW 6%",
"PREVIEW 7%",
"PREVIEW 8%",
"PREVIEW 9%",
"PREVIEW 10%",
"PREVIEW 11%",
"PREVIEW 12%",
"PREVIEW 13%",
"PREVIEW 14%",
"PREVIEW 15%",
"PREVIEW 16%",
"PREVIEW 17%",
"PREVIEW 18%",
"PREVIEW 19%",
"PREVIEW 20%",
"PREVIEW 21%",
"PREVIEW 22%",
"PREVIEW 23%",
"PREVIEW 24%",
"PREVIEW 25%",
"PREVIEW 26%",
"PREVIEW 27%",
"PREVIEW 28%",
"PREVIEW 29%",
"PREVIEW 30%",
"PREVIEW 31%",
"PREVIEW 32%",
"PREVIEW 33%",
"PREVIEW 34%",
"PREVIEW 35%",
"PREVIEW 36%",
"PREVIEW 37%",
"PREVIEW 38%",
"PREVIEW 39%",
"PREVIEW 40%",
"PREVIEW 41%",
"PREVIEW 42%",
"PREVIEW 43%",
"PREVIEW 44%",
"PREVIEW 45%",
"PREVIEW 46%",
"PREVIEW 47%",
"PREVIEW 48%",
"PREVIEW 49%",
"PREVIEW 50%",
"PREVIEW 51%",
"PREVIEW 52%",
"PREVIEW 53%",
"PREVIEW 54%",
"PREVIEW 55%",
"PREVIEW 56%",
"PREVIEW 57%",
"PREVIEW 58%",
"PREVIEW 59%",
"PREVIEW 60%",
"PREVIEW 61%",
"PREVIEW 62%",
"PREVIEW 63%",
"PREVIEW 64%",
"PREVIEW 65%",
"PREVIEW 66%",
"PREVIEW 67%",
"PREVIEW 68%",
"PREVIEW 69%",
"PREVIEW 70%",
"PREVIEW 71%",
"PREVIEW 72%",
"PREVIEW 73%",
"PREVIEW 74%",
"PREVIEW 75%",
"PREVIEW 76%",
"PREVIEW 77%",
"PREVIEW 78%",
"PREVIEW 79%",
"PREVIEW 80%",
"PREVIEW 81%",
"PREVIEW 82%",
"PREVIEW 83%",
"PREVIEW 84%",
"PREVIEW 85%",
"PREVIEW 86%",
"PREVIEW 87%",
"PREVIEW 88%",
"PREVIEW 89%",
"PREVIEW 90%",
"PREVIEW 91%",
"PREVIEW 92%",
"PREVIEW 93%",
"PREVIEW 94%",
"PREVIEW 95%",
"PREVIEW 96%",
"PREVIEW 97%",
"PREVIEW 98%",
"PREVIEW 99%",
"PREVIEW 100%"};
 return v>=0&&v<=100?a[v]:"NO TAUGHT VALUE";
}
// Independent elapsed-time tool, no actuator effect and no indefinite wrap.
struct Stopwatch {
 static constexpr uint32_t Limit=99u*60000u;
 bool running=false;uint32_t started=0,held=0;
 uint32_t elapsed(uint32_t now)const{if(!running)return held;uint32_t e=now-started;return e>=Limit?Limit:e;}
 void tick(uint32_t now){if(running&&elapsed(now)>=Limit){held=Limit;running=false;}}
 void toggle(uint32_t now){tick(now);if(running){held=elapsed(now);running=false;}else if(held<Limit){started=now-held;running=true;}}
 int minutes(uint32_t now)const{return int(elapsed(now)/60000u);}
};
inline const char* elapsedText(int n){static const char* const a[]={"ELAPSED 0 MIN","ELAPSED 1 MIN","ELAPSED 2 MIN","ELAPSED 3 MIN","ELAPSED 4 MIN","ELAPSED 5 MIN","ELAPSED 6 MIN","ELAPSED 7 MIN","ELAPSED 8 MIN","ELAPSED 9 MIN","ELAPSED 10 MIN","ELAPSED 11 MIN","ELAPSED 12 MIN","ELAPSED 13 MIN","ELAPSED 14 MIN","ELAPSED 15 MIN","ELAPSED 16 MIN","ELAPSED 17 MIN","ELAPSED 18 MIN","ELAPSED 19 MIN","ELAPSED 20 MIN","ELAPSED 21 MIN","ELAPSED 22 MIN","ELAPSED 23 MIN","ELAPSED 24 MIN","ELAPSED 25 MIN","ELAPSED 26 MIN","ELAPSED 27 MIN","ELAPSED 28 MIN","ELAPSED 29 MIN","ELAPSED 30 MIN","ELAPSED 31 MIN","ELAPSED 32 MIN","ELAPSED 33 MIN","ELAPSED 34 MIN","ELAPSED 35 MIN","ELAPSED 36 MIN","ELAPSED 37 MIN","ELAPSED 38 MIN","ELAPSED 39 MIN","ELAPSED 40 MIN","ELAPSED 41 MIN","ELAPSED 42 MIN","ELAPSED 43 MIN","ELAPSED 44 MIN","ELAPSED 45 MIN","ELAPSED 46 MIN","ELAPSED 47 MIN","ELAPSED 48 MIN","ELAPSED 49 MIN","ELAPSED 50 MIN","ELAPSED 51 MIN","ELAPSED 52 MIN","ELAPSED 53 MIN","ELAPSED 54 MIN","ELAPSED 55 MIN","ELAPSED 56 MIN","ELAPSED 57 MIN","ELAPSED 58 MIN","ELAPSED 59 MIN","ELAPSED 60 MIN","ELAPSED 61 MIN","ELAPSED 62 MIN","ELAPSED 63 MIN","ELAPSED 64 MIN","ELAPSED 65 MIN","ELAPSED 66 MIN","ELAPSED 67 MIN","ELAPSED 68 MIN","ELAPSED 69 MIN","ELAPSED 70 MIN","ELAPSED 71 MIN","ELAPSED 72 MIN","ELAPSED 73 MIN","ELAPSED 74 MIN","ELAPSED 75 MIN","ELAPSED 76 MIN","ELAPSED 77 MIN","ELAPSED 78 MIN","ELAPSED 79 MIN","ELAPSED 80 MIN","ELAPSED 81 MIN","ELAPSED 82 MIN","ELAPSED 83 MIN","ELAPSED 84 MIN","ELAPSED 85 MIN","ELAPSED 86 MIN","ELAPSED 87 MIN","ELAPSED 88 MIN","ELAPSED 89 MIN","ELAPSED 90 MIN","ELAPSED 91 MIN","ELAPSED 92 MIN","ELAPSED 93 MIN","ELAPSED 94 MIN","ELAPSED 95 MIN","ELAPSED 96 MIN","ELAPSED 97 MIN","ELAPSED 98 MIN","ELAPSED 99 MIN"};return n>=0&&n<=99?a[n]:"WATCH UNAVAILABLE";}

}
