
const assert=require('node:assert/strict'),cp=require('node:child_process'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const protocol=require('../accessible/protocol.js');
require('../preview/arcade_pixels.js');
const clone=v=>JSON.parse(JSON.stringify(v));
const f={gamePhase:1,gameReason:0,gameStatus:0,gameNext:0,gameLines:5,gameScore:1240,arcadePaused:false,
 charge:100,combo:0,shipColumn:2,pulseColumn:255,pulseRow:255,pulseLife:0,game:Array.from({length:12},()=>Array(6).fill(0)),ghost:Array(12).fill(0),activePiece:Array(12).fill(0)};
const frames=[],record=()=>frames.push(clone(f));
record();f.game[11][1]=3;record();
for(let y=8;y<12;y++)for(let x=0;x<6;x++)if((x+2*y)%7!==1&&x!==3&&x+y>8)f.game[y][x]=1+(2*x+y)%7;
f.shipColumn=3;f.ghost[7]=28;f.ghost[8]=8;f.activePiece[2]=8;f.activePiece[3]=28;
for(let y=2;y<=3;y++)for(let x=0;x<6;x++)if(f.activePiece[y]&(1<<x))f.game[y][x]=3;
f.combo=2;f.gameNext=5;record();f.charge=0;f.pulseColumn=3;f.pulseRow=10;f.pulseLife=100;record();
for(const charge of [1,24,62,88,100]){f.charge=charge;f.pulseLife=Math.max(0,f.pulseLife-20);record();}
for(let y=0;y<12;y++){
 f.pulseRow=y;f.pulseColumn=y%6;f.shipColumn=y%6;f.gameNext=y%7;f.gameStatus=y%3;f.combo=y;
 f.gameScore+=932;f.gameLines+=7;
 for(let i=1;i<=5;i++){f.pulseLife=i*20;record();}
}
f.pulseLife=0;f.gameLines=65535;
for(const paused of [true,false]){f.arcadePaused=paused;record();}
for(const reason of [1,2,3,0]){f.gamePhase=2;f.gameReason=reason;record();}
const keys=['gamePhase','gameReason','gameStatus','gameNext','gameLines','gameScore','arcadePaused','charge','combo','shipColumn','pulseColumn','pulseRow','pulseLife'];
const input=[frames.length,...frames.map(f=>[...keys.map(k=>Number(f[k])),...f.game.flat(),...f.ghost,...f.activePiece].join(' '))].join('\n')+'\n';
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'arcade-')),exe=path.join(dir,'fixture');
try{
 const root=path.resolve(__dirname,'..');
 cp.execFileSync(process.env.CXX||'c++',['-std=c++17','-O2','-Ifirmware/HapticKnobAutoTune','tests/arcade_frame_fixture.cpp','-o',exe],{cwd:root});
 const result=cp.spawnSync(exe,[],{input,encoding:null,maxBuffer:20*1024*1024});
 assert.equal(result.status,0,result.stderr.toString());
 assert.equal(result.stdout.length,frames.length*115200);
 for(let i=0;i<frames.length;i++){
   const actual=ArcadePixels.pixels(frames[i]),expected=result.stdout.subarray(i*115200,(i+1)*115200);
   for(let j=0;j<actual.length;j++)if(actual[j]!==expected.readUInt16LE(2*j))assert.fail('RGB565 difference at frame '+i+' x='+j%240+' y='+Math.floor(j/240));
 }
 if(process.env.ARCADE_FIXTURE_DIR)for(const [i,n] of [[2,'field'],[3,'pulse'],[69,'paused']])fs.writeFileSync(path.join(process.env.ARCADE_FIXTURE_DIR,n+'.rgb565'),result.stdout.subarray(i*115200,(i+1)*115200));
 const prefix='APPARCADE,15,0,88,2,4,3,11,100,4294967295,',masks='00000000001C080000000000';
 assert.equal(protocol.parse(prefix+masks+','+masks).activePiece[5],28);
 for(const invalid of [prefix+'ff'+masks.slice(2)+','+masks,prefix+masks+','+masks.slice(2),prefix.replace(',3,11,100',',255,11,100')+masks+','+masks])
   assert.equal(protocol.parse(invalid),null);
 assert.equal(protocol.parse('APPINPUT,42,1').clickMode,true);assert.equal(protocol.parse('APPINPUT,42,2'),null);
 console.log(result.stderr.toString().trim());console.log('PASS same '+frames.length+' full arcade frames across native tiles, uncached native scene and browser pixels; wire bounds.');
}finally{fs.rmSync(dir,{recursive:true,force:true});}
