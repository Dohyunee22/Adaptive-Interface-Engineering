
'use strict';
(() => {
  const base='-b5a3-f393-e0a9-e50e24dcca9e';
  const service='6e400001'+base, input='6e400002'+base, output='6e400003'+base;
  const encode=new TextEncoder();

  class Pipe {
    constructor(onLine, onLost) {
      this.onLine=onLine;
      this.onLost=onLost;
      this.decoder=new TextDecoder();
      this.buffer='';
      this.queue=Promise.resolve();
      this.closed=false;
      this.pending=null;
    }
    data(bytes) {
      if(this.closed)return;
      this.buffer+=this.decoder.decode(bytes,{stream:true});
      let newline;
      while((newline=this.buffer.indexOf('\n'))>=0) {
        const line=this.buffer.slice(0,newline).replace(/\r$/,'');
        this.buffer=this.buffer.slice(newline+1);
        if(!line)continue;
        if(line.length>4096){this.lost(new Error('기기 응답 한 줄의 길이가 초과됐습니다.'));return;}
        this.onLine(line);
        const p=this.pending;
        if(!p)continue;
        if(/^(ERR |INVALID)/.test(line)){p.finish(new Error(line));continue;}
        try {
          const result=p.match(line);
          if(result!==undefined)p.finish(null,result);
        } catch(e){p.finish(e);}
      }
      if(this.buffer.length>4096)this.lost(new Error('기기 응답 경계를 확인하지 못했습니다.'));
    }
    request(command,match,timeout=3800,retryIdentityMs=0) {
      const run=()=>new Promise((resolve,reject)=>{
        if(this.closed)return reject(new Error('연결이 종료됐습니다.'));
        if(!/^[\x20-\x7e]{1,120}$/.test(command))return reject(new Error('명령 형식 오류'));
        const p={match,finish:(error,value)=>{
          if(this.pending!==p)return;
          this.pending=null;
          clearTimeout(timer);clearInterval(retry);
          if(error)reject(error);else resolve(value);
        }};
        const timer=setTimeout(()=>this.lost(new Error(command.split(' ').slice(0,2).join(' ')+' 응답 시간 초과')),timeout);

        const retry=retryIdentityMs&&['STATUS','APP ID'].includes(command)?setInterval(()=>{
          if(this.pending===p&&!this.closed)this.transmit(encode.encode(command+'\n')).catch(e=>this.lost(e));
        },retryIdentityMs):0;
        this.pending=p;
        Promise.resolve().then(()=>this.transmit(encode.encode(command+'\n'))).catch(e=>this.lost(e));
      });
      const promise=this.queue.then(run);
      this.queue=promise.catch(()=>{});
      return promise;
    }
    lost(error) {
      if(this.closed)return;
      this.closed=true;
      if(this.pending)this.pending.finish(error);
      this.onLost(error);
      void this.release().catch(()=>{});
    }
    async close() {
      if(this.closed)return;
      this.closed=true;
      if(this.pending)this.pending.finish(new Error('연결을 해제했습니다.'));
      await this.release();
    }
  }

  class BlePipe extends Pipe {
    async open() {
      if(!navigator.bluetooth)throw new Error('Web Bluetooth를 지원하는 Chrome에서 HTTPS 또는 localhost로 열어 주세요.');
      this.device=await navigator.bluetooth.requestDevice({filters:[{services:[service]}]});
      if(this.closed)throw new Error('연결 선택이 취소됐습니다.');
      this.drop=()=>this.lost(new Error('S3 블루투스 연결이 끊겼습니다.'));
      this.device.addEventListener('gattserverdisconnected',this.drop);
      const gatt=await this.device.gatt.connect();
      if(this.closed){gatt.disconnect();throw new Error('블루투스 연결이 취소됐습니다.');}
      const uart=await gatt.getPrimaryService(service);
      this.rx=await uart.getCharacteristic(input);
      this.tx=await uart.getCharacteristic(output);
      this.notice=e=>this.data(e.target.value);
      this.tx.addEventListener('characteristicvaluechanged',this.notice);
      await this.tx.startNotifications();
      return this.device.name||'HapticDial-V2';
    }
    async transmit(bytes) {
      for(let i=0;i<bytes.length;i+=20) {
        if(this.closed)throw new Error('블루투스 연결이 종료됐습니다.');
        const part=bytes.subarray(i,i+20);
        if(this.rx.writeValueWithResponse)await this.rx.writeValueWithResponse(part);
        else await this.rx.writeValue(part);
      }
    }
    async release() {
      if(this.tx&&this.notice)this.tx.removeEventListener('characteristicvaluechanged',this.notice);
      if(this.device&&this.drop)this.device.removeEventListener('gattserverdisconnected',this.drop);
      if(this.device&&this.device.gatt.connected)this.device.gatt.disconnect();
    }
  }

  class SerialPipe extends Pipe {
    async open() {
      if(!navigator.serial)throw new Error('이 브라우저에서는 Web Serial을 사용할 수 없습니다. 데스크톱 Chrome에서 열어 주세요.');
      this.port=await navigator.serial.requestPort();
      if(this.closed)throw new Error('포트 선택이 취소됐습니다.');
      await this.port.open({baudRate:115200});
      if(this.closed){await this.port.close();throw new Error('USB 연결이 취소됐습니다.');}
      this.reader=this.port.readable.getReader();
      this.writer=this.port.writable.getWriter();
      this.readTask=this.read();
      return 'USB 115200';
    }
    async read() {
      try {
        while(!this.closed){
          const {value,done}=await this.reader.read();
          if(done){if(!this.closed)this.lost(new Error('USB 포트가 닫혔습니다.'));break;}
          if(value)this.data(value);
        }
      }catch(e){if(!this.closed)this.lost(e);}
    }
    async transmit(bytes){await this.writer.write(bytes);}
    async release() {
      if(this.reader){
        try{await this.reader.cancel();}catch{}
        try{this.reader.releaseLock();}catch{}
      }
      if(this.writer){try{this.writer.releaseLock();}catch{}}
      if(this.port){try{await this.port.close();}catch{}}
    }
  }
  globalThis.KeplerPipes={BlePipe,SerialPipe,service};
})();
