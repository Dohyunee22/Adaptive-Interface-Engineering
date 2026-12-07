"""Optional browser integration test. Pass the accessible_panel_fixture output path."""
from pathlib import Path
import os
import sys
from playwright.sync_api import expect, sync_playwright

ROOT = Path(__file__).resolve().parents[1]


MOCK = """
(() => {
  const device = new EventTarget();
  let ingress;
  const port = {
    async open(options) {
      window.baud = options.baudRate;
      this.readable = new ReadableStream({start(controller) { ingress = controller; }});
      this.writable = new WritableStream({write(data) { window.tx.push(new TextDecoder().decode(data).trim()); }});
    },
    async close() { window.closedPort = true; }
  };
  device.requestPort = async () => port;
  Object.defineProperty(navigator, 'serial', {configurable:true,value:device});
  window.tx = [];
  window.pushLines = lines => {
    const bytes = new TextEncoder().encode(lines.join('\\n')+'\\n');
    for (let i=0;i<bytes.length;i+=7) ingress.enqueue(bytes.slice(i,i+7));
  };
  window.tones = [];
  window.AudioContext = class {
    constructor(){this.currentTime=1;this.destination={};}
    async resume(){}
    createGain(){return {gain:{setValueAtTime(){},linearRampToValueAtTime(){}},connect(){},disconnect(){}};}
    createOscillator(){return {frequency:{value:0},connect(){},disconnect(){},start(t){this.at=t;},stop(t){
      if(t!==undefined)window.tones.push([this.frequency.value,Math.round((t-this.at)*1000)]);
    }};}
  };
  const realCreate=URL.createObjectURL.bind(URL);
  URL.createObjectURL = blob => {if(blob.type.startsWith('text/csv'))blob.text().then(x=>window.capturedCsv=x);return realCreate(blob);};
  const click=HTMLAnchorElement.prototype.click;
  HTMLAnchorElement.prototype.click = function(){if(this.download)return;return click.call(this);};
})();
"""


def sections(wire):
    groups = {}
    for line in Path(wire).read_text().splitlines():
        if line.startswith('#'):
            group = groups.setdefault(line[1:], [])
        elif line.startswith('APP'):
            group.append(line)
    return groups


def main():
    groups = sections(sys.argv[1])
    with sync_playwright() as playwright:
        kwargs = {'executable_path': os.environ['CHROMIUM']} if 'CHROMIUM' in os.environ else {}
        browser = playwright.chromium.launch(**kwargs)
        page = browser.new_page()
        errors = []
        page.on('pageerror', lambda e: errors.append(str(e)))
        page.add_init_script(MOCK)
        page.goto((ROOT / 'accessible/index.html').as_uri())
        page.locator('#connect').click()
        page.wait_for_function("window.baud === 115200 && tx.includes('APP STATUS')")
        assert page.evaluate("tx.every(cmd=>cmd==='APP STATUS')")
        push = lambda lines: page.evaluate("lines=>window.pushLines(lines)", lines)
        push(groups['initial'])
        expect(page.locator('#actual')).to_have_text('75%')
        expect(page.locator('#liveLcd')).to_be_visible()
        assert page.evaluate("new Set(document.getElementById('liveLcd').getContext('2d').getImageData(0,0,240,240).data).size>10")
        page.locator('.motor-settings summary').click()
        page.locator('#motorMode').select_option('16')
        page.locator('#setMode').click()
        page.wait_for_function("tx.includes('MODE 16')")
        page.locator('#volts').fill('0.60')
        page.locator('#setVolts').click()
        page.wait_for_function("tx.includes('VOLT 0.60')")
        assert not page.evaluate("tx.includes('START')")
        page.locator('#pages').select_option('7')
        page.locator('#go').click()
        page.wait_for_function("tx.includes('APP PAGE 7')")
        expect(page.locator('#pageIndex')).to_have_text('1 / 16')
        push(groups['pending'])
        expect(page.locator('#want')).to_have_text('76%')
        expect(page.locator('#actual')).to_have_text('75%')
        expect(page.locator('#ack')).to_contain_text('대기')
        push(groups['applied'])
        expect(page.locator('#actual')).to_have_text('76%')
        page.locator('#sound').click()
        push([s for s in groups['note'] if not s.startswith('APPNOTES')])
        rev=groups['note'][0].split(',')[21]
        page.wait_for_function("r=>tx.includes('APP NOTES '+r+' 0')",arg=rev)
        audio = [s for s in groups['note'] if s.startswith('APPNOTES')]
        push([audio[0]])
        page.wait_for_function("r=>tx.includes('APP NOTES '+r+' 10')",arg=rev)
        push([audio[1]])
        page.wait_for_function('tones.length===10')
        assert page.evaluate('tones[0]') == [440, 300]
        push(groups['game'])
        expect(page.locator('#gameView')).to_be_visible()
        expect(page.locator('#gameScore')).to_contain_text('0점')
        page.locator('#record').click()
        page.wait_for_function("tx.includes('APP RAW 1')")
        push(groups['raw'])
        expect(page.locator('#samples')).to_have_text('4')
        page.locator('#recordStop').click()
        page.locator('#saveCsv').click()
        page.wait_for_function('typeof capturedCsv === "string"')
        assert page.evaluate('capturedCsv')=='ms,angle,valid\n0,512,1\n20,512,1\n40,513,0\n60,514,1\n'
        expect(page.locator('#connection')).to_have_text('수신 지연',timeout=4000)
        expect(page.locator('#go')).to_be_disabled()
        expect(page.locator('#stop')).to_be_enabled()
        page.locator('#stop').click()
        page.wait_for_function("tx.includes('STOP')")
        push(groups['lost'])
        expect(page.locator('#actual')).to_have_text('—')
        expect(page.locator('#ack')).to_contain_text('끊김')
        page.locator('#disconnect').click()
        page.wait_for_function('window.closedPort===true')
        assert not errors, errors
        browser.close()
    print('PASS accessible UI with simulated USB and audio sink, real firmware projections, RAW CSV and stale STOP')


if __name__=='__main__':
    main()
