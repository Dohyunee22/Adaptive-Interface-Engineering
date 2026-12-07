
(() => {
  "use strict";
  if (location.protocol !== "http:" || location.hostname !== "127.0.0.1") return;
  const supplied = new URLSearchParams(location.hash.slice(1)).get("bridge");
  let token = supplied;
  try {
    if (!token) token = sessionStorage.getItem("dialConsoleToken");
    if (supplied && /^[A-Za-z0-9_-]{40,64}$/.test(supplied))
      sessionStorage.setItem("dialConsoleToken", supplied);
  } catch {}
  if (!token || !/^[A-Za-z0-9_-]{40,64}$/.test(token)) return;
  const api = async (verb, data, signal) => {
    const response = await fetch("/api/" + verb, {
      method: "POST", credentials:"omit", cache:"no-store", redirect:"error",
      headers: {"Content-Type":"application/json", Authorization:"Bearer "+token},
      body:JSON.stringify(data), signal
    });
    const obj = await response.json();
    if (!response.ok) throw new Error(obj.error || "로컬 연결에 실패했습니다.");
    return obj;
  };
  class ConsolePort {
    async open() {
      const result = await api("open", {});
      this.client = result.client;
      let cursor = result.cursor;
      const controller = new AbortController();
      const encoder = new TextEncoder();
      const read = async () => {
        while (!controller.signal.aborted && this.client) {
          try {
            const reply = await api("events", {client:this.client,cursor}, controller.signal);
            if (controller.signal.aborted) break;
            cursor = reply.cursor;
            if (reply.lines.length)
              return {done:false,value:encoder.encode(reply.lines.join("\n")+"\n")};
          } catch (error) {
            if (!controller.signal.aborted) throw error;
          }
        }
        return {done:true};
      };
      const write = bytes => {
        const line = new TextDecoder().decode(bytes);
        if (!/^[^\r\n]+\n$/.test(line)) throw new Error("USB 명령 형식 오류");
        return api("send", {client:this.client,command:line.slice(0,-1)});
      };


      this.readable = {getReader: () => ({read, cancel:() => controller.abort(), releaseLock(){}})};
      this.writable = {getWriter: () => ({write,releaseLock(){}})};
      this.abort = () => controller.abort();
    }
    async close() {
      if (!this.client) return;
      this.abort();
      const client=this.client;
      this.client=null;
      await api("close", {client});
    }
  }
  const bridge = new EventTarget();
  bridge.requestPort = async () => new ConsolePort();
  window.DialBridgeSerial = bridge;
})();
