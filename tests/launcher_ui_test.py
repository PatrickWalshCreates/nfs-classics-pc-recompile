#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Opens every screen of the launcher in a browser with made-up events; fails on a script error. Needs Playwright."""
import json,sys
from playwright.sync_api import sync_playwright
import os,tempfile
U='file://'+os.path.abspath(os.path.join(os.path.dirname(__file__),'..','launcher','ui','index.html'))
out=os.path.join(tempfile.mkdtemp(),'%02d.png'); n=0
with sync_playwright() as p:
    b=p.chromium.launch(); pg=b.new_page(viewport={'width':1280,'height':800}); errs=[]
    pg.on('pageerror',lambda e: errs.append(str(e))); pg.on('console',lambda m: errs.append(m.text) if m.type in('error','warning') else None)
    pg.add_init_script("window.sent=[];window.nfsSent=m=>sent.push(m)")
    pg.goto(U); ev=lambda e: pg.evaluate("e=>nfs.event(e)",e)
    def shot(t):
        global n; n+=1; pg.wait_for_timeout(420); pg.screenshot(path=out%n); print(n,t)
    S=lambda **k: {'type':'state','version':'0.2.0','tools':True,'selected':'nfs3','games':{g:{'installed':g in('nfs1','nfs2','nfs3'),'running':False,'played':1798200000 if g=='nfs3' else 0} for g in('nfs1','nfs2','nfs3','nfs4','nfs5')},**k}
    ev(S()); shot('library')
    pg.keyboard.press('ArrowRight'); shot('high stakes, not installed')
    pg.click('#race'); shot('needs')
    ev({'type':'checking','path':'/a/Need For Speed High Stakes.ISO'}); shot('checking')
    ev({'type':'identified','kind':'protected','game':'nfs4','name':'Need For Speed High Stakes.ISO','path':'/a/Need For Speed High Stakes.ISO','missing':[]}); shot('right disc')
    ev({'type':'identified','kind':'patch','game':'nfs4','name':'nfs4_modern_patch.7z','path':'/a/nfs4_modern_patch.7z','missing':[]})
    ev({'type':'progress','stage':'prepare','pct':40,'text':'Reading your disc (240 MB of 520 MB)'}); shot('prepare')
    ev({'type':'progress','stage':'install','pct':42,'text':'Compiling the game (3 of 60 files)'}); pg.wait_for_timeout(1500); ev({'type':'progress','stage':'install','pct':70,'text':'Compiling the game (36 of 60 files)'}); shot('build')
    ev({'type':'done','ok':False,'error':'Building Need for Speed: High Stakes (PC) failed.'}); shot('failed')
    pg.keyboard.press('Escape'); pg.keyboard.press('ArrowLeft'); pg.click('text=Options'); shot('options')
    pg.keyboard.press('Escape'); pg.click('#aboutbtn'); shot('about'); pg.keyboard.press('Escape')
    pg.click('#addbtn'); shot('add')
    ev({'type':'identified','kind':'unknown','game':None,'name':'holiday photos.zip','path':'/x','missing':[],'message':"This is an archive. Unzip it first, then add the disc image that's inside."}); shot('unknown')
    ev({'type':'identified','kind':'game','game':'nfs5','name':'NFS_5','path':'/x/NFS_5','missing':['the movies','the music','the Porsche Chronicle pictures']}); shot('missing')
    ev({'type':'identified','kind':'game','game':'nfs3','name':'NFS3.iso','path':'/x/NFS3.iso','missing':[]}); shot('already')
    pg.click('button:has-text("Replace it")'); ev({'type':'done','ok':True}); shot('done')
    pg.keyboard.press('Escape'); ev({'type':'over','on':True}); shot('drag'); ev({'type':'over','on':False})
    ev(S(tools=False)); pg.click('#addbtn'); shot('tools')
    s=S()
    for g in('nfs1','nfs2','nfs3'): s['games'][g]['old']=True
    ev(s); pg.keyboard.press('Escape'); shot('updates ready'); pg.evaluate('sent.length=0'); pg.click('#update'); shot('updating 1 of 3')
    for i in range(3): ev({'type':'done','ok':True})
    assert [m['game'] for m in pg.evaluate('sent') if m['cmd']=='install']==['nfs3','nfs1','nfs2']; shot('all updated')
    ev(S()); pg.click('text=Choose a game'); assert not pg.query_selector('#update'); pg.click('#addbtn')
    pg.keyboard.press('Escape'); pg.set_viewport_size({'width':980,'height':640}); ev(S()); shot('small library'); pg.keyboard.press('ArrowRight'); pg.keyboard.press('ArrowRight'); pg.click('#race'); shot('small needs')
    # overflow check
    b.close()
    if errs: sys.exit('errors: %s' % errs)
    print('launcher screens: ok, pictures in', os.path.dirname(out))
