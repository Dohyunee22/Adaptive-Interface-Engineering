
#include "AccessibleEdition.h"
#include "src/accessible_kit/angle_port.h"
#include "src/accessible_kit/rotary_ui.h"
#include "src/accessible_kit/white_ui_view.h"
#include "src/accessible_kit/studio_services.h"
#include "src/accessible_kit/time_session.h"
#include "src/accessible_kit/context_services.h"
#include "src/accessible_kit/sonic_audio.h"
#include "src/accessible_kit/matrix_extended.h"
#include "src/accessible_kit/matrix_frame.h"

#include <stdarg.h>
extern "C" void* memset(void* p,int c,size_t n){auto*q=(unsigned char*)p;for(size_t i=0;i<n;i++)q[i]=c;return p;}
extern "C" void* memcpy(void* p,const void* s,size_t n){auto*q=(unsigned char*)p;auto*r=(const unsigned char*)s;for(size_t i=0;i<n;i++)q[i]=r[i];return p;}
extern "C" int strncmp(const char*a,const char*b,size_t n){while(n&&*a&&*a==*b){a++;b++;n--;}return n?(unsigned char)*a-(unsigned char)*b:0;}
extern "C" int strcmp(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return (unsigned char)*a-(unsigned char)*b;}
extern "C" size_t strlen(const char*a){size_t n=0;while(a[n])n++;return n;}

extern "C" int snprintf(char* out,size_t cap,const char* f,...){va_list a;va_start(a,f);size_t n=0;auto put=[&](char c){if(n+1<cap)out[n]=c;n++;};while(*f){if(*f!='%'){put(*f++);continue;}++f;int l=0;while(*f=='l'){++l;++f;}char t=*f++;if(t=='%'){put('%');continue;}if(t=='s'){const char*s=va_arg(a,const char*);while(*s)put(*s++);continue;}uint64_t v=0;if(t=='d'){int x=va_arg(a,int);if(x<0){put('-');v=uint64_t(-int64_t(x));}else v=x;}else if(t=='u'){v=l==2?va_arg(a,unsigned long long):l==1?va_arg(a,unsigned long):va_arg(a,unsigned int);}else{put('?');continue;}char b[24];int i=0;do{b[i++]=char('0'+v%10);v/=10;}while(v);while(i)put(b[--i]);}va_end(a);if(cap)out[n<cap?n:cap-1]=0;return n;}
extern "C" {
#include "src/accessible_kit/VirtualServices.hpp"
#include "src/accessible_kit/AngleReplay.hpp"
#include "src/accessible_kit/ClickControls.hpp"
int viewBars(){projectIfDirty();return view.bars;}
int pressButton(int code,uint32_t at){return clickButton(code,at);}
int selectOption(int page,int option,uint32_t at){
 if(!inputFresh(at)||!inputConfirmed()||page!=int(rotaryModel.page)||option<0||option>=menuCount(page))return 0;
 return page==0?enterClicked(at):webAction(page,option,at);
}
}
