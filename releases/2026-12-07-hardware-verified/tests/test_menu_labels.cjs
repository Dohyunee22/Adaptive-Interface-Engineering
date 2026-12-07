'use strict';
const assert=require('node:assert/strict');
const {create}=require('../porting_kit/replay.cjs');
global.window={};
require('../accessible/menus.js');
(async()=>{
  const e=await create();
  e.init(0);
  const bytes=new Uint8Array(e.memory.buffer);
  const text=ptr=>new TextDecoder().decode(bytes.subarray(ptr,bytes.indexOf(0,ptr)));
  const menus=window.dialMenuLabels;
  assert.equal(menus.length,16);
  let count=0;
  for(let page=0;page<menus.length;page++){
    assert.equal(menus[page].length,e.menuCount(page)+(page===7?1:0));
    for(let i=0;i<e.menuCount(page);i++){
      assert.equal(menus[page][i],text(e.menuLabel(page,i)));count++;
    }
  }
  assert.equal(count,89);assert.equal(menus[7][11],'CLICK / DWELL INPUT');
  console.log('PASS all 89 USB menu strings, IDs and ordering match original WASM; accessibility option 90 present');
})().catch(error=>{console.error(error);process.exitCode=1;});
