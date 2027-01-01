// Optional. Run against a local item export with playwright-core and a Chrome binary.
'use strict';
const {chromium} = require('playwright-core');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {pathToFileURL,fileURLToPath} = require('node:url');

async function check() {
  const file=path.resolve(process.argv[2]||path.join(__dirname,'../local/逍遥服/decoded/物品查询.html'));
  const browser=await chromium.launch({executablePath:process.env.FZ_CHROME,headless:true});
  try {
    const ctx=await browser.newContext({offline:true,viewport:{width:1280,height:800}});
    const page=await ctx.newPage(), errors=[];
    page.on('pageerror', e=>errors.push(e.message));
    page.on('request', r=>{if (!r.url().startsWith('file:')) errors.push('Unexpected URL '+r.url())});
    await page.goto(pathToFileURL(file).href);
    const count=async()=>parseInt((await page.innerText('#total')).replace(/,/g,''),10);
    assert.equal(await count(),16701);
    assert.equal(await page.locator('#results section').count(),40);
    assert.equal(await page.innerText('#page'),'1 / 418');
    assert(await page.isDisabled('#prev'));
    await page.click('#next');
    assert.equal(await page.innerText('#page'),'2 / 418');
    assert.equal(await page.locator('section .id').first().innerText(),'40');
    await page.click('#prev');
    assert.equal(await page.innerText('#page'),'1 / 418');
    for (const query of ['12826','１２８２６','冻王龙的冰鳞','凍王龍的冰鱗','GU 23260','gu#23260']) {
      await page.fill('#q',query);
      assert.equal(await count(),1,query);
      assert.equal(await page.innerText('section .id'),'12826');
      assert.equal(await page.innerText('section b'),'冻王龙的冰鳞');
      assert((await page.innerText('section')).includes('凍王龍的冰鱗'));
      assert.equal(await page.innerText('section .mapped'),'GU 23260');
    }
    await page.click('summary');
    await page.waitForSelector('.uses p');
    assert((await page.innerText('.uses')).includes('凍王龍頭奎　生产 ×3'));
    await page.click('summary');
    await page.click('summary');
    assert.equal(await page.locator('.uses').count(),1);
    await page.fill('#q','这串字应该无法查到任何物品000000000000000000000');
    assert.equal(await count(),0);
    assert.equal(await page.innerText('#results'),'没有匹配项');
    assert(await page.isDisabled('#prev') && await page.isDisabled('#next'));
    await page.click('#reset');
    assert.equal(await page.locator('#hunt option').count(),7);
    const hunts={11914001:16,11914002:16,11915001:16,11974001:29,11974002:17,11974003:14};
    for (const [q,n] of Object.entries(hunts)){
      await page.selectOption('#hunt',q);
      assert.equal(await count(),n,q);
      assert(await page.locator('section').evaluateAll((rows,id)=>rows.every(r=>r.querySelector('.hunt')&&r.innerText.includes(id)),q));
      await page.click('#reset');
      await page.fill('#q',q);
      assert.equal(await count(),n,q);
      await page.click('#reset');
    }
    await page.selectOption('#hunt','11915001');
    await page.fill('#q','GU 23273');
    assert.equal(await count(),1);
    assert((await page.innerText('.hunt')).includes('断尾 75%'));
    assert((await page.innerText('.hunt')).includes('基本报酬 11%'));
    await page.selectOption('#which','眠鸟');
    assert.equal(await count(),0);
    await page.click('#reset');
    await page.fill('#q','雪山冻王');
    assert.equal(await count(),16);
    await page.click('#reset');
    for (const [grade,n] of Object.entries({4:14,5:1,6:22,7:9,8:34,9:21})){
      await page.selectOption('#rare',grade);
      assert.equal(await count(),n,grade);
      assert.equal(await page.locator('section .rare[data-grade="'+grade+'"]').count(),n,grade);
    }
    await page.selectOption('#hunt','11915001');
    assert.equal(await count(),2);
    await page.fill('#q','古龙的大宝玉');
    assert.equal(await count(),2);
    await page.fill('#q','GU 23270');
    assert.equal(await count(),1);
    assert((await page.innerText('section')).includes('原版参照 · 古龙的大宝玉'));
    assert((await page.innerText('section')).includes('本体 2%、破坏角 4%、基本报酬 1%'));
    assert((await page.innerText('section')).includes('本体　3%'));
    await page.click('#reset');
    assert.equal(await count(),16701);
    const groups={'眠鸟':27,'苍眠鸟':12,'苍白眠鸟':10,'司银龙':16,'辿异种司银龙':16,'凍王龍':15,gu:101,all:96};
    for (const [value,n] of Object.entries(groups)) {
      await page.selectOption('#which',value);
      assert.equal(await count(),n,value);
      assert.equal(await page.locator('#results section').count(),Math.min(n,40));
      assert(await page.locator('section em').count()>0,value);
    }
    await page.click('#next'); await page.click('#next');
    assert.equal(await page.innerText('#page'),'3 / 3');
    assert.equal(await page.locator('#results section').count(),16);
    assert(await page.isDisabled('#next'));
    await page.click('#reset');
    assert.equal(await count(),16701);
    for (const url of await page.locator('footer a').evaluateAll(links=>links.map(a=>a.href))) {
      assert(fs.statSync(fileURLToPath(url)).size>0,url);
    }
    for (const width of [320,375,650,768,1280]) {
      await page.setViewportSize({width,height:800});
      for(const value of ['','凍王龍','辿异种司银龙']) {
        await page.selectOption('#which',value);
        assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),String(width));
        assert(await page.evaluate(()=>Array.from(document.querySelectorAll('section')).every(el=>el.scrollWidth<=el.clientWidth)),value);
      }
    }
    assert.deepEqual(errors,[]);
    console.log('PASS: offline item catalog, 16701 IDs, 96 targeted hints, 101 GU IDs, 6 monsters, 6 GU quest filters, 6 rarity tiers, raw and balanced rates, equipment links, search, pagination, download links, 320-1280px');
  } finally {await browser.close()}
}
check().catch(e=>{console.error(e);process.exitCode=1});
