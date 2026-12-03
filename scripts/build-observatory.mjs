// Publish only browser assets, not test scripts, logs or publisher code.
import {mkdir,readFile,writeFile,copyFile} from "node:fs/promises";
try{
 const dest="public-observatory";
 await mkdir(dest,{recursive:true});
 for(const file of ["build.html","support.html","community.html","community.mjs","technical.html","style.css","app.mjs","model.mjs","cards.mjs","data.mjs","follow.mjs","awards.mjs","award_cards.mjs","public_follow.mjs", "lineage.mjs", "tree_view.mjs","ticker.mjs","ticker_model.mjs","research_follow.mjs","research_model.mjs","world_source.mjs","stories.mjs","mortality_view.mjs"])
  await copyFile("website/"+file,dest+"/"+file);
 const html=await readFile("website/index.html","utf8");
 await writeFile(dest+"/index.html",html.replace("<body>","<body data-public-observatory>"));
}catch(error){console.error("Public build failed",error);process.exitCode=1}
