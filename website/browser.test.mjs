// Browser smoke test, run only against the local synthetic observatory.
import assert from "node:assert/strict";
import {readFile} from "node:fs/promises";
import {chromium} from "playwright";

let browser;
try{
 browser=await chromium.launch({headless:true});
 const publicHtml=await readFile("public-observatory/index.html","utf8");
 for(const viewport of [{width:1280,height:800},{width:390,height:844}]){
  const page=await browser.newPage({viewport});
  const errors=[];page.on("pageerror",e=>errors.push(e.message));
  await page.goto("http://127.0.0.1:8080/");
  await page.getByRole("heading",{name:"A little world. Endless stories."}).waitFor();
  assert.match(await page.locator(".test-banner").innerText(),/TEST CIVILIZATION/);
  await page.getByRole("heading",{name:"Pixel of the Year",exact:true}).waitFor();
  assert.match(await page.locator(".award-featured").innerText(),/Elara #152/);
  await page.locator(".award-featured").getByRole("link",{name:"Elara #152",exact:true}).click();
  await page.getByRole("heading",{name:"Life story",exact:true}).waitFor();
  assert.match(await page.locator("main").innerText(),/Elara #152/);
  await page.getByRole("link",{name:"Home",exact:true}).click();
  await page.getByRole("heading",{name:"Pixel of the Year",exact:true}).waitFor();
  assert.ok(await page.evaluate(()=>document.documentElement.scrollWidth<=window.innerWidth),"Awards homepage overflow");
  await page.getByRole("link",{name:"About the Experiment",exact:true}).click();
  await page.getByRole("heading",{name:"What is PocketGenesis?"}).waitFor();
  assert.match(await page.locator("main").innerText(),/not a game you control/);
  await page.getByRole("link",{name:"Alive & Thrive",exact:true}).click();
  await page.getByRole("heading",{name:"Alive & Thrive",exact:true,level:1}).waitFor();
  await page.getByRole("searchbox",{name:"Search Pixels"}).fill("Tibias");
  assert.equal(await page.locator(".pixel-card").count(),1);
  await page.getByRole("link",{name:"View life story of Tibias #147"}).click();
  await page.getByRole("heading",{name:"Life story",exact:true}).waitFor();
  assert.match(await page.locator("main").innerText(),/Charcoal filtration/);
  const url=page.url();
  await page.reload();
  await page.getByRole("heading",{name:"Life story",exact:true}).waitFor();
  assert.equal(page.url(),url);
  await page.getByRole("link",{name:"In Memoriam",exact:true}).click();
  await page.getByRole("heading",{name:"In Memoriam",exact:true,level:1}).waitFor();
  assert.match(await page.locator(".memorial").innerText(),/Cause: Old age/);
  await page.getByRole("link",{name:"Hall of Fame",exact:true}).click();
  await page.getByRole("heading",{name:"Hall of Fame",exact:true,level:1}).waitFor();
  assert.match(await page.locator("main").innerText(),/Tibias #147/);
  await page.getByRole("heading",{name:"The annual honors archive"}).waitFor();
  await page.getByRole("searchbox",{name:"Search annual honors"}).fill("85");
  const archive=page.locator(".museum-controls + p + .awards-grid");
  assert.equal(await archive.locator(".award-card").count(),1);
  await archive.getByRole("link",{name:"Tibias #147",exact:true}).click();
  await page.getByRole("heading",{name:"Life story",exact:true}).waitFor();
  assert.match(await page.locator(".personal-honors").innerText(),/3 Pixel of the Year honors/);
  await page.locator(".personal-honor").first().locator("summary").click();
  assert.match(await page.locator(".personal-honor").first().innerText(),/Charcoal filtration/);
  await page.getByRole("link",{name:"Tree of Life",exact:true}).click();
  await page.getByRole("heading",{name:"Tree of Life",exact:true}).waitFor();
  await page.getByRole("searchbox",{name:"Search family records"}).fill("Aldric");
  await page.getByRole("link",{name:"Aldric #28",exact:true}).click();
  await page.getByRole("heading",{name:"Children",exact:true}).waitFor();
  assert.match(await page.locator("main").innerText(),/Tibias #147/);
  assert.match(await page.locator("main").innerText(),/DECEASED/);
  await page.getByRole("link",{name:"Chronicle",exact:true}).click();
  await page.getByRole("heading",{name:"World Chronicle",exact:true}).waitFor();
  assert.match(await page.locator("main").innerText(),/Aldric died of old age/);
  assert.ok(await page.evaluate(()=>document.documentElement.scrollWidth<=window.innerWidth),"Horizontal overflow");
  assert.deepEqual(errors,[]);
  await page.close();
  // A public visitor must understand the project before any report is available.
  const publicPage=await browser.newPage({viewport});
  await publicPage.route("http://127.0.0.1:8080/",route=>route.fulfill({contentType:"text/html",body:publicHtml}));
  await publicPage.route("**/api/annual",route=>route.fulfill({json:{status:"waiting"}}));
  await publicPage.goto("http://127.0.0.1:8080/");
  await publicPage.getByRole("heading",{name:"What is PocketGenesis?"}).waitFor();
  assert.equal(await publicPage.locator(".awards-section").count(),0);
  assert.equal(await publicPage.locator("#follow-trial").isVisible(),false);
  await publicPage.getByRole("link",{name:"Alive & Thrive",exact:true}).click();
  await publicPage.getByRole("heading",{name:"Awaiting the first annual report",exact:true}).waitFor();
  await publicPage.getByRole("link",{name:"About the Experiment",exact:true}).click();
  await publicPage.getByRole("heading",{name:"What is PocketGenesis?"}).waitFor();
  assert.ok(await publicPage.evaluate(()=>document.documentElement.scrollWidth<=window.innerWidth),"Public intro overflow");
  await publicPage.getByRole("link",{name:"World Rules",exact:true}).click();
  await publicPage.getByRole("heading",{name:"The laws of a little world."}).waitFor();
  assert.match(await publicPage.locator("main").innerText(),/43,200/);
  assert.match(await publicPage.locator("main").innerText(),/one point per distinct credited achievement/);
  assert.equal(await publicPage.getByRole("link",{name:"Explore the source repository ↗"}).getAttribute("href"),"https://github.com/cbw29512/PocketGenisis");
  assert.ok(await publicPage.evaluate(()=>document.documentElement.scrollWidth<=window.innerWidth),"World Rules overflow");
  await publicPage.close();
  console.log("Browser checks passed",viewport);
 }
}catch(error){console.error("Browser smoke test failed",error);process.exitCode=1}
finally{if(browser)await browser.close()}
