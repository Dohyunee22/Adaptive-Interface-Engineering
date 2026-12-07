"""Open the offline file directly and exercise the V2 WASM, rendering, menus and virtual input."""
from pathlib import Path
import os, shutil
from playwright.sync_api import expect, sync_playwright

root=Path(__file__).resolve().parents[1]
with sync_playwright() as p:
    b=p.chromium.launch(executable_path=os.environ.get("CHROMIUM"))
    page=b.new_page()
    errors=[]
    page.on("pageerror",lambda e:errors.append(str(e)))
    page.goto((root/"preview"/"index.html").as_uri())
    expect(page.locator("#lab")).not_to_have_attribute("inert","")
    expect(page.locator("#lcdText")).to_contain_text("75%")
    assert len(page.locator("#page option").all())==16
    page.locator("#page").select_option("13"); expect(page.locator("#lcdText")).to_contain_text("TIMER")
    page.locator("#option").select_option("1"); page.locator("#apply").click()
    expect(page.locator("#lcdText")).to_contain_text("TURN L/R TO STOP")
    page.locator("#right").click();page.wait_for_timeout(850);page.locator("#right").click()
    page.locator("#page").select_option("15");page.locator("#option").select_option("1");page.locator("#apply").click()
    expect(page.locator("#lcdText")).to_contain_text("BLOCKS")
    page.reload();expect(page.locator("#lcdText")).to_contain_text("75%")
    page.locator("#apply").click()
    page.locator("#right").click();expect(page.locator("#actual")).to_have_text("76%")
    page.locator("summary").click();page.locator("#link").uncheck()
    expect(page.locator("#lcdText")).to_contain_text("NOT READY");page.locator("#link").check()
    page.locator("#page").select_option("9");page.locator("#option").select_option("2");page.locator("#apply").click()
    expect(page.locator("#lcdText")).to_contain_text("TIMER")
    assert not errors,errors
    b.close()
    print("PASS desktop file:// offline WASM, 16 pages, rotary input, virtual ACK, lock/unlock timer, blocks, link loss and Activity shortcut")
