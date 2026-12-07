
(() => {
  'use strict';
  const modes={offline:'전체 시뮬레이션',ble:'Bluetooth · 내 S3 + 가상 케플러',usb:'USB · 내 S3 + 가상 케플러',serial:'실물 S3 + 실물 케플러'};
  const labels=window.dialMenuLabels, pages=DialProtocol.pages;
  const key='haptic-v2-ble-functional-checks-v1';
  const root=document.getElementById('coverage');
  const fresh=()=>({started:new Date().toISOString(),pages:{},actions:{},observed:{}});
  const runs=Object.fromEntries(Object.keys(modes).map(m=>[m,fresh()]));
  try{
    const saved=JSON.parse(localStorage.getItem(key)||'{}');
    for(const mode of Object.keys(modes)){
      const v=saved[mode];
      if(v&&typeof v.started==='string'&&['pages','actions','observed'].every(k=>v[k]&&typeof v[k]==='object'))runs[mode]=v;
    }
  }catch{}
  let current='offline',group=0,opened=false;
  function save(){try{localStorage.setItem(key,JSON.stringify(runs));}catch{}}
  function el(tag,text,cls){
    const node=document.createElement(tag);
    if(text!==undefined)node.textContent=text;
    if(cls)node.className=cls;
    return node;
  }
  const details=el('details',undefined,'tools coverage-panel'),summary=el('summary','메뉴별 시험 기록');
  const body=el('div',undefined,'detail-body'), totals=el('p','', 'reading');
  const note=el('p','페이지를 열면 방문으로, 실행 버튼의 명령을 앱이 수락하면 접수로 기록합니다. 동작 결과를 확인한 항목은 직접 체크하세요. 기록은 이 브라우저에 구성별로 저장됩니다.','hint');
  const picker=el('select'),pickerLabel=el('label','시험할 페이지 ');
  for(const [i,name] of pages.entries())picker.add(new Option(name,String(i)));
  pickerLabel.append(picker);picker.addEventListener('change',()=>{group=Number(picker.value);draw();});
  const list=el('div'),buttons=el('div',undefined,'actions'),download=el('button','현재 구성 기록 저장'),restart=el('button','새 시험 시작');
  details.append(summary,body);body.append(totals,note,pickerLabel,list,buttons);buttons.append(download,restart);root.append(details);
  const totalOptions=labels.reduce((sum,page)=>sum+page.length,0);
  function cases(page){return labels[page].length?labels[page]:['화면 값과 표시 상태 확인'];}
  function draw(){
    const rec=runs[current],visited=Object.keys(rec.pages).length,acts=Object.keys(rec.actions).length,seen=Object.keys(rec.observed).length;
    summary.textContent='메뉴별 시험 기록 · '+visited+'/16페이지 · 명령 '+acts+'/'+totalOptions;
    if(!opened)return;
    totals.textContent=modes[current]+' · 직접 확인 '+seen+'건';
    list.textContent='';
    for(const [i,item] of cases(group).entries()){
      const id=group+'/'+i, row=el('div',undefined,'check-row'),label=el('label'),check=el('input');
      check.type='checkbox';check.checked=Boolean(rec.observed[id]);
      check.setAttribute('aria-label',pages[group]+' '+item+' 결과 직접 확인');
      check.onchange=()=>{
        if(check.checked)rec.observed[id]=new Date().toISOString();else delete rec.observed[id];
        save();draw();
      };
      label.append(check,document.createTextNode(' '+item));
      const text=!labels[group].length?(rec.pages[group]?'페이지 확인':'방문 전'):(rec.actions[id]?'명령 접수':'접수 기록 없음');
      row.append(label,el('span',text,'check-state'+(rec.actions[id]||(!labels[group].length&&rec.pages[group])?' ok':'')));list.append(row);
    }
  }
  details.ontoggle=()=>{opened=details.open;draw();};
  download.onclick=()=>{
    const rec=runs[current];
    const report={format:'Accessible Dial BLE Lab Test 1',mode:current,configuration:modes[current],started:rec.started,
      exported:new Date().toISOString(),scope:'Current browser run; device input acceptance and human observation recorded separately.',
      pages:pages.map((name,page)=>({page,name,visitedAt:rec.pages[page]||null,items:cases(page).map((label,option)=>({
        option:labels[page].length?option:null,label,acceptedAt:rec.actions[page+'/'+option]||null,
        observedAt:rec.observed[page+'/'+option]||null}))}))};
    const url=URL.createObjectURL(new Blob([JSON.stringify(report,null,2)],{type:'application/json'}));
    const a=el('a');a.href=url;a.download='Haptic-Test-'+current+'-'+new Date().toISOString().substring(0,10)+'.json';
    a.click();setTimeout(()=>URL.revokeObjectURL(url),3000);
  };
  restart.onclick=()=>{
    if(!confirm('현재 구성의 기록을 비우고 새 시험을 시작할까요? 이전 기록이 필요하면 먼저 저장하세요.'))return;
    runs[current]=fresh();save();draw();
  };
  window.DialCoverage={
    mode(mode){if(modes[mode]){current=mode;draw();}},
    page(mode,page,verifiedRoute=true){
      if(mode!==current||!verifiedRoute||!Number.isInteger(page)||!pages[page]||runs[mode].pages[page])return;
      runs[mode].pages[page]=new Date().toISOString();save();draw();
    },
    action(mode,page,option){
      if(mode!==current||!labels[page]||!labels[page][option])return;
      const run=runs[mode],id=page+'/'+option;
      if(!run.actions[id]){run.actions[id]=new Date().toISOString();save();draw();}
    },
    link(){}
  };
  draw();
})();
