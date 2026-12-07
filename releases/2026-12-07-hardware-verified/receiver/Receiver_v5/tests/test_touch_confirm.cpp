#include "touch_confirm.h"
#include <assert.h>
#include <stdio.h>
int main(){
 TouchConfirm t;
 assert(!t.update(true,0));assert(!t.update(true,100));
 assert(!t.update(false,101));assert(!t.update(false,151));
 assert(!t.update(true,152));assert(!t.update(false,175));
 assert(!t.update(true,176));assert(!t.update(true,225));assert(t.update(true,226));
 for(unsigned i=227;i<1000;++i)assert(!t.update(true,i));
 assert(!t.update(false,1000));assert(!t.update(false,1049));assert(!t.update(true,1050));assert(!t.update(true,1100));
 assert(!t.update(false,1101));assert(!t.update(false,1151));assert(!t.update(true,1152));assert(t.update(true,1202));
 TouchConfirm w;assert(!w.update(false,UINT32_MAX-60));assert(!w.update(false,UINT32_MAX-10));assert(!w.update(true,UINT32_MAX-9));assert(!w.update(true,39));assert(w.update(true,40));
 puts("PASS: optional touch confirmation boot-held, debounce, hold, rearm and uint32 wrap");
}
