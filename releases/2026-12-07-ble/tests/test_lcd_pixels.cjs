
const cp=require('node:child_process');
const path=require('node:path');
const fs=require('node:fs');
const os=require('node:os');
const assert=require('node:assert/strict');
require('../preview/lcd.js');
require('../preview/arcade_pixels.js');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'white-lcd-'));
try {
 const exe=path.join(dir,'r'),root=path.resolve(__dirname,'..');
 cp.execFileSync(process.env.CXX||'c++',['-std=c++17','-O2','-Itests/stubs','-Itests/board_stubs','-Ifirmware/HapticKnobAutoTune','tests/lcd_reference_fixture.cpp','-o',exe],{cwd:root});
 const bytes=cp.execFileSync(exe,[],{maxBuffer:16*1024*1024});
 const incremental=cp.execFileSync(exe,["--incremental"],{maxBuffer:16*1024*1024});
 assert.equal(bytes.length,91*240*240*2);
 assert.ok(incremental.equals(bytes),"Incremental LCD updates must equal fresh full render");
 console.log("PASS 91 full/incremental RGB565 frame comparisons");
 function compare(index,b) {
   const expected=bytes.subarray(index*b.byteLength,(index+1)*b.byteLength), actual=Buffer.from(b.buffer);
   if(expected.equals(actual))return;
   let diff=0, first=[];
   for(let i=0;i<57600;i++)if(expected.readUInt16LE(2*i)!==b[i]){
      if(first.length<8)first.push([i%240,Math.floor(i/240),expected.readUInt16LE(2*i),b[i]]);
      diff++;
   }
   assert.fail('frame '+index+', '+diff+' pixels differ; '+JSON.stringify(first));
 }
 compare(0,WhiteLCD.bootPixels());
 for(let i=0;i<90;i++) {
   const game=Array.from({length:12},()=>Array(6).fill(0));
   game[i%12][i%6]=1+i%7;
   const f={theme:i%3,large:Boolean(i%2),ring:true,gauge:i*7%101,glyph:i%15,bars:i%6,
    tone:i%5,footerTone:(i+1)%5,ringTone:(i+2)%5,graph:i%7===0,samples:i%2?[1530,4095,1840,120,3000]:[],
    gameVisible:i>=86,gamePhase:i===89?2:1,gameReason:1,gameStatus:i%3,gameLines:i,gameScore:i*100,
    gameNext:i%7,game,heading:'LIGHT',value:['100%','7%','04:59','SYNCHRONIZED'][i%4],
    subtitle:'SETTING APPLIED',detail:'STEP 10%',footer:'WAIT FOR CONFIRMATION'};
   compare(i+1,WhiteLCD.pixels(f));
 }
 console.log('PASS exact C++/browser LCD pixels for boot and 90 combinations of fonts, glyphs, themes, gauges, charts and blocks');
} finally {fs.rmSync(dir,{recursive:true,force:true});}
