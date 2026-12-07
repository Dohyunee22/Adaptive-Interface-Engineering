


(() => {
'use strict';
const getFields=[0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,18,29,30];
const fieldNames=['페이지','적용값','요청값','단계','테마','편집','진입 대기','선택','링','게이지','글리프','색','하단 색','링 색','매트릭스 모드','매트릭스 값','수신 상태','음표 수','타이머','스톱워치','제목','값','부제','상세','하단','알림'];
const browse=[0,13,14,9,15,1,3,4,5,7,12,8,2,10,6,11];
const decoder=new TextDecoder();
function str(e,p){const data=new Uint8Array(e.memory.buffer);return decoder.decode(data.subarray(p,data.indexOf(0,p)));}
function replay(e,page,option,onSample) {
 e.replayInit(0);let raw=1000,time=0;
 function sample(){time+=25;if(onSample)onSample(time,raw);e.replayAngle(raw,1,0,time);}
 function rest(ms){for(let t=0;t<ms;t+=25)sample();}
 function turn(dir){raw=(raw+4096+dir*342)%4096;sample();rest(150);}
 function dir(current,target,count){return (target-current+count)%count>count/2?-1:1;}
 sample();
 if(page===0){turn(1);turn(-1);}
 for(let i=0;i<32&&e.get(0)!==page;i++)turn(dir(browse.indexOf(e.get(0)),browse.indexOf(page),browse.length));
 if(e.get(0)!==page)throw Error('페이지 탐색 실패 · 도착 '+e.get(0));
 rest(1550);
 if(e.get(5)!==1)throw Error('1.55초 정지 후 편집 진입 실패');
 if(page!==0){
   const count=e.menuCount(page);
   if(e.get(7)===option)turn(1);
   for(let i=0;i<40&&e.get(7)!==option;i++)turn(dir(e.get(7),option,count));
   if(e.get(7)!==option)throw Error('메뉴 선택 실패 · 도착 '+e.get(7));
   rest(2050);rest(200);
 }
 const state=getFields.map(k=>String(e.get(k)));
 for(let i=0;i<6;i++)state.push(str(e,e.text(i)));
 for(let i=0;i<72;i++)state.push(String(e.pixel(i)));
 return state;
}
function describe(list) {
 return [list[20],list[21],list[25]||list[24]].filter(Boolean).join(' · ');
}
function compare(expect,got){
 const i=expect.findIndex((v,k)=>v!==got[k]);
 if(i<0&&expect.length===got.length)return '';
 if(i<0)return '상태 필드 수 '+expect.length+' / '+got.length;
 const field=i<fieldNames.length?fieldNames[i]:'매트릭스 ('+((i-26)%9)+', '+Math.floor((i-26)/9)+')';
 return field+' · 예상 '+JSON.stringify(expect[i])+' / 관측 '+JSON.stringify(got[i]);
}
async function verify(createCore,onProgress){
 const cases=globalThis.DialMenuExpected;
 if(!Array.isArray(cases)||cases.length!==89)throw Error('89개 펌웨어 기준값을 읽을 수 없습니다.');
 const result=[];
 for(let i=0;i<cases.length;i++){
   const [page,option,label,line]=cases[i],expect=line.split('\t');let actual=[],detail='';
   try{
     const e=await createCore();
     if(str(e,e.menuLabel(page,option))!==label)throw Error('메뉴 이름이 펌웨어 버전과 다릅니다.');
     actual=replay(e,page,option);detail=compare(expect,actual);
   }catch(err){detail=err.message;}
   result.push({page,option,label,ok:!detail,detail,expected:describe(expect),actual:describe(actual)});
   if((i+1)%8===0||i+1===cases.length){
     if(onProgress)onProgress(i+1,cases.length);

     await new Promise(done=>{
       const ch=new MessageChannel();
       ch.port1.onmessage=()=>{ch.port1.close();ch.port2.close();done();};
       ch.port2.postMessage(0);
     });
   }
 }
 return result;
}
globalThis.DialMenuPaths={replay,verify};
})();
