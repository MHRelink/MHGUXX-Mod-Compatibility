// Offline check of the portable six-hunt guide. Requires playwright-core and a Chrome binary.
'use strict';
const {chromium}=require('playwright-core');
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const {pathToFileURL}=require('node:url');

async function verify(){
  const guide=path.resolve(process.argv[2]||path.join(__dirname,'../docs/掉落查询.html'));
  const browser=await chromium.launch({executablePath:process.env.FZ_CHROME,headless:true});
  try{
    const ctx=await browser.newContext({offline:true,acceptDownloads:true,viewport:{width:1340,height:888}});
    const p=await ctx.newPage(),errors=[];
    p.on('pageerror',e=>errors.push(e.message));
    p.on('request',r=>{if(!r.url().startsWith('file:')&&!r.url().startsWith('blob:'))errors.push(r.url())});
    p.on('console',m=>{if(m.type()==='error')errors.push(m.text())});
    await p.goto(pathToFileURL(guide).href);
    const count=()=>p.locator('.item').count();
    const text=sel=>p.locator(sel).innerText();
    const reset=()=>p.click('#reset');
    const select=(sel,value)=>p.selectOption(sel,String(value));
    const recordCount=async()=>parseInt(await text('#records'));
    const bot=async(q)=>p.click('nav [data-q="'+q+'"]');
    const ids=()=>p.locator('.item').evaluateAll(list=>list.map(el=>Number(el.dataset.id)));
    assert.equal(await count(),101);
    assert.equal(await recordCount(),183);
    assert.equal(await p.locator('nav img').count(),6);
    assert(await p.locator('nav img').evaluateAll(imgs=>imgs.every(im=>im.naturalWidth>0)));
    assert.equal(await text('h2'),'冻王龙的稀宝玉');
    assert.deepEqual(await p.locator('.now b').allTextContents(),['2%','4%','1%']);
    assert.deepEqual(await p.locator('.old').allTextContents(),['3%','2%','2%']);
    assert.equal(await text('.result b'),'7.76%');
    assert((await text('.result small')).includes('11.47%'));
    await select('select[data-route="破坏角"]',1);
    await select('select[data-route="基本报酬"]',3);
    assert.equal(await text('.result b'),'14.08%');
    await select('select[data-route="破坏角"]',0);
    await select('select[data-route="基本报酬"]',0);
    await select('select[data-route="本体"]',0);
    assert.equal(await text('.result b'),'0.00%');
    for(const [q,n] of Object.entries({11915001:16,11974001:29,11974002:17,11974003:14,11914001:16,11914002:16})){
      await bot(q);
      assert.equal(await count(),n,q);
      assert.equal(await p.locator('.hunt').count(),1);
      assert.equal(await p.locator('.hunt').getAttribute('data-q'),q);
      await reset();await p.fill('#query',q);
      assert.equal(await count(),n,q);
      await reset();
    }
    for(const [r,n] of Object.entries({4:14,5:1,6:22,7:9,8:34,9:21})){
      await select('#rare',r);
      assert.equal(await count(),n,r);
      assert.equal(await p.locator('.item .grade[data-r="'+r+'"]').count(),n);
    }
    await reset();
    for(const [k,n,m] of [['本体',28,30],['断尾',4,4],['落物',7,9],['部位破坏',26,41],['基本报酬',97,99]]){
      await select('#route',k);
      assert.equal(await count(),n,k);
      assert.equal(await recordCount(),m,k);
    }
    await reset();
    for(const word of ['凍王龍的稀寶玉','冻王龙的稀宝玉','GU 23270','fz#12836','１２８３６']){
      await p.fill('#query',word);
      assert.deepEqual(await ids(),[23270],word);
    }
    await p.fill('#query','龙的虹色泪水');
    assert.equal(await count(),1);
    assert.deepEqual(await p.locator('.now b').allTextContents(),['75%','65%','74%']);
    assert.deepEqual(await p.locator('.result b').allTextContents(),['75.00%','65.00%','74.00%']);
    await bot(11974002);
    assert.equal(await text('.result b'),'65.00%');
    await p.click('details summary');
    assert((await text('.method')).includes('来源表 1018'));
    await reset();
    await select('#sort','rate');
    assert.equal(await text('h2'),'司银龙的极绝头');
    await select('#route','部位破坏');
    await p.fill('#query','16438');
    assert.equal(await text('.result b'),'100.00%');
    await select('.roll',0);
    assert.equal(await text('.result b'),'0.00%');
    await reset();
    await select('#sort','id');
    const ordered=await ids();
    assert.deepEqual(ordered,[...ordered].sort((a,b)=>a-b));
    await bot(11915001);
    await select('#route','本体');
    await select('#rare',9);
    assert.deepEqual(await ids(),[23270,23275]);
    await p.click('.item[data-id="23270"]');
    assert.equal(await text('.result b'),'7.76%');
    const [download]=await Promise.all([p.waitForEvent('download'),p.click('#export')]);
    assert.equal(download.suggestedFilename(),'素材掉落_11915001_2条.csv');
    const csv=fs.readFileSync(await download.path(),'utf8');
    assert(csv.startsWith('\ufeff"星级"'));
    assert.equal(csv.trim().split('\r\n').length,3);
    assert(csv.includes('"冻王龙的稀宝玉"')&&csv.includes('"始渊的黎玉"')&&!csv.includes('"破坏角"'));
    await p.fill('#query','不存在的物品 99999999');
    assert.equal(await count(),0);
    assert(await p.isDisabled('#export'));
    await reset();
    const visited=await p.evaluate(()=>{
      const rows=JSON.parse(document.getElementById('source').textContent).rows;
      const views=[];
      for(const el of document.querySelectorAll('.item')){
        el.click();
        for(const hunt of document.querySelectorAll('.hunt')){
          for(const m of hunt.querySelectorAll('.method')){
            const t=sel=>m.querySelector(sel).textContent;
            const source=rows.filter(r=>r.GU_ID===Number(el.dataset.id)&&r.任务号===Number(hunt.dataset.q)&&r.获取方式===t('.route'));
            if(source.length!==1||source[0].单次权重+'%'!==t('.now b')||
               source[0].调整前权重+'%'!==t('.old')||source[0].GU稀有度!==Number(el.querySelector('.grade').dataset.r))
              throw Error('display mismatch '+el.dataset.id);
            views.push([el.dataset.id,hunt.dataset.q,t('.route')].join('/'));
          }
        }
      }
      return views;
    });
    assert.equal(visited.length,183);
    assert.equal(new Set(visited).size,183);
    for(const width of [320,360,375,540,600,670,671,768,900,901,1024,1141,1280,1340]){
      await p.setViewportSize({width,height:800});
      await reset();
      for(const q of [0,11914002,11974003]){
        await bot(q);
        const problem=await p.evaluate(()=>{
          if(document.documentElement.scrollWidth>innerWidth)return 'document';
          const els=[...document.querySelectorAll('nav button,.item,.method,.calc,.head,.row,article')];
          return els.find(el=>el.scrollWidth>el.clientWidth+1)?.className??null;
        });
        assert.equal(problem,null,String(width)+'px '+q);
      }
    }
    assert.deepEqual(errors,[]);
    console.log('PASS: offline drop guide, 101 items, all 183 routes, six hunts, rarity and route filters, multi-roll odds, filtered CSV, 320-1340px');
  }finally{await browser.close()}
}
verify().catch(e=>{console.error(e);process.exitCode=1});
