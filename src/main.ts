import * as pdfjs from "pdfjs-dist";
import workerUrl from "pdfjs-dist/build/pdf.worker.min.mjs?url";
import { open } from "@tauri-apps/plugin-dialog";
import { readFile } from "@tauri-apps/plugin-fs";
import { invoke } from "@tauri-apps/api/core";
import "./style.css";

pdfjs.GlobalWorkerOptions.workerSrc = workerUrl;

type RecentDoc = { id:string; name:string; source:string; path:string; url?:string; page:number; zoom:number; opened:number };
type Stroke = { tool:string; color:string; points:{x:number;y:number}[] };
const $ = <T extends HTMLElement = HTMLInputElement>(id:string) => document.getElementById(id) as T;
const storeKey = "pinpoint-library-v2";
let library:RecentDoc[] = JSON.parse(localStorage.getItem(storeKey) || "[]");
let pdf:any = null, active:RecentDoc|null = null, renderTask:any = null, pageScale = 1, pageRotation = 0, pendingScroll:{left:number;top:number}|null = null;
let strokes:Stroke[] = [], redo:Stroke[] = [], current:Stroke|null = null, tool = "pen", colour = "#e5a934";
let searchMatches:{page:number;index:number}[] = [], searchIndex = -1;
const home = $("home-view"), reader = $("reader-view"), canvas = $("draw-canvas") as HTMLCanvasElement, ctx = canvas.getContext("2d")!;
const pdfCanvas = $("pdf-canvas") as HTMLCanvasElement, pdfCtx = pdfCanvas.getContext("2d")!;
const pdfStage = $("pdf-stage"), paper = $("paper"), canvasScroll = $("canvas-scroll");
function persist(){localStorage.setItem(storeKey,JSON.stringify(library));}
function toast(message:string){const el=$("toast");el.textContent=message;el.classList.remove("hidden");window.setTimeout(()=>el.classList.add("hidden"),3200);}
function parseDestination(raw:string){const u=new URL(raw);const hash=u.hash.replace(/^#/,"");const p=new URLSearchParams(hash);const page=Math.max(1,Number(p.get("page")||1));const z=(p.get("zoom")||"").split(",");return {page,zoom:z[0]&&Number(z[0])>0?Math.min(3,Math.max(.4,Number(z[0])/100)):1,left:Number(z[1]||0),top:Number(z[2]||0)};}
function showHome(){reader.classList.add("hidden");home.classList.remove("hidden");$("top-context").textContent="Your study library";renderLibrary();}
function renderLibrary(){
 const grid=$("recent-grid");grid.innerHTML="";$("library-count").textContent=library.length+" document"+(library.length===1?"":"s");
 $("empty-library").classList.toggle("hidden",library.length>0);
 [...library].sort((a,b)=>b.opened-a.opened).forEach(doc=>{const card=document.createElement("button");card.className="document-card";card.innerHTML='<div class="doc-cover">PDF</div><div class="doc-card-name"></div><div class="doc-card-meta"></div>';card.querySelector(".doc-card-name")!.textContent=doc.name;card.querySelector(".doc-card-meta")!.textContent=(doc.source==="url"?"Online PDF":"On this device")+" · Page "+doc.page;card.addEventListener("click",()=>reopen(doc));grid.append(card);});
}
function upsert(doc:RecentDoc){const i=library.findIndex(d=>d.id===doc.id);if(i>=0)library[i]=doc;else library.unshift(doc);library=library.slice(0,30);persist();renderLibrary();}
function updateDoc(){if(!active)return;active.page=Number($("page-input").value)||1;active.zoom=pageScale;active.opened=Date.now();upsert(active);}
async function openLocal(){
 const selected=await open({multiple:false,filters:[{name:"PDF documents",extensions:["pdf"]}]});if(!selected||Array.isArray(selected))return;
 try{const bytes=await readFile(selected);const name=selected.split(/[\\/]/).pop()||"Document.pdf";const id="local:"+selected;const doc:RecentDoc={id,name,source:"local",path:selected,page:1,zoom:1,opened:Date.now()};await loadDocument(doc,bytes);}
 catch(e){toast("Could not open file: "+String(e));}
}
async function openUrl(raw:string){
 try{const url=new URL(raw);if(!["http:","https:"].includes(url.protocol))throw new Error("Use an HTTP or HTTPS PDF link.");const dest=parseDestination(raw);const path=await invoke<string>("cache_remote_pdf",{url:raw.split("#")[0]});const bytes=await readFile(path);const name=decodeURIComponent(url.pathname.split("/").pop()||"Online PDF.pdf");const id="url:"+url.origin+url.pathname;const doc:RecentDoc={id,name,source:"url",path,url:raw,page:dest.page,zoom:dest.zoom,opened:Date.now()};await loadDocument(doc,bytes,dest.page,dest.zoom,dest.left,dest.top);}
 catch(e){toast("Could not open PDF: "+String(e));}
}
async function reopen(doc:RecentDoc){try{const bytes=await readFile(doc.path);const dest=doc.url?parseDestination(doc.url):{page:doc.page,zoom:doc.zoom,left:0,top:0};await loadDocument({...doc,opened:Date.now()},bytes,doc.page,dest.zoom,dest.left||0,dest.top||0);}catch(e){toast("This file is no longer available. Please locate it again.");}}
async function loadDocument(doc:RecentDoc,bytes:Uint8Array,page=doc.page,zoom=doc.zoom,left=0,top=0){
 try{$("pdf-loading").classList.remove("hidden");home.classList.add("hidden");reader.classList.remove("hidden");active=doc;pdf=await pdfjs.getDocument({data:bytes}).promise;pageScale=zoom;pendingScroll={left,top};strokes=[];redo=[];$("document-name").textContent=doc.name;$("document-origin").textContent=doc.source==="url"?"Downloaded from web":"Local document";$("page-total").textContent=String(pdf.numPages);$("page-input").setAttribute("max",String(pdf.numPages));$("page-input").value=String(Math.min(pdf.numPages,Math.max(1,page)));$("zoom-value").textContent=Math.round(pageScale*100)+"%";$("top-context").textContent=doc.name;renderThumbnails();await renderPage(Number($("page-input").value));upsert({...doc,page:Number($("page-input").value),zoom:pageScale,opened:Date.now()});}
 catch(e){toast("PDF could not be rendered: "+String(e));showHome();}
 finally{$("pdf-loading").classList.add("hidden");}
}
async function renderPage(n:number){
 if(!pdf||!active)return;n=Math.min(pdf.numPages,Math.max(1,n));$("page-input").value=String(n);active.page=n;
 const page=await pdf.getPage(n);const base=page.getViewport({scale:1});const maxWidth=Math.max(260,pdfStage.clientWidth-64);const fit=Math.min(maxWidth/base.width,(pdfStage.clientHeight-44)/base.height);const scale=pageScale||fit;const viewport=page.getViewport({scale,rotation:pageRotation});
 pdfCanvas.width=Math.floor(viewport.width*devicePixelRatio);pdfCanvas.height=Math.floor(viewport.height*devicePixelRatio);pdfCanvas.style.width=viewport.width+"px";pdfCanvas.style.height=viewport.height+"px";
 const wrap=$("pdf-page-wrap");wrap.style.width=viewport.width+"px";wrap.style.height=viewport.height+"px";
 if(renderTask){try{renderTask.cancel();}catch{}}
 renderTask=page.render({canvasContext:pdfCtx,viewport,transform:devicePixelRatio!==1?[devicePixelRatio,0,0,devicePixelRatio,0,0]:null});
 try{await renderTask.promise;}catch(e:any){if(e?.name!=="RenderingCancelledException")throw e;} if(pendingScroll){pdfStage.scrollLeft=Math.max(0,pendingScroll.left*pageScale);pdfStage.scrollTop=Math.max(0,pendingScroll.top*pageScale);pendingScroll=null;}
 $("zoom-value").textContent=Math.round(pageScale*100)+"%";await loadStrokes();drawOverlay();updateDoc();
 document.querySelectorAll(".thumb-item").forEach(el=>el.classList.toggle("active",Number((el as HTMLElement).dataset.page)===n));
}
async function renderThumbnails(){const list=$("thumbnail-list");list.innerHTML="";for(let n=1;n<=pdf.numPages;n++){const item=document.createElement("div");item.className="thumb-item";item.dataset.page=String(n);const c=document.createElement("canvas");const label=document.createElement("span");label.textContent=String(n);item.append(c,label);item.addEventListener("click",()=>renderPage(n));list.append(item);if(n<=80||n%5===0){try{const p=await pdf.getPage(n);const v=p.getViewport({scale:0.12});c.width=v.width*2;c.height=v.height*2;await p.render({canvasContext:c.getContext("2d")!,viewport:p.getViewport({scale:0.24})}).promise;}catch{}}}}
function strokeKey(){return "pinpoint-strokes:"+active!.id+":"+active!.page;}
async function loadStrokes(){if(!active)return;strokes=JSON.parse(localStorage.getItem(strokeKey())||"[]");redo=[];resizeDrawCanvas();}
function saveStrokes(){if(!active)return;localStorage.setItem(strokeKey(),JSON.stringify(strokes));$("saved-indicator").style.background="#78b99b";}
function resizeDrawCanvas(){const rect=paper.getBoundingClientRect();const width=Math.max(canvasScroll.clientWidth,rect.width);const height=Math.max(canvasScroll.clientHeight,rect.height);paper.style.width=width+"px";paper.style.height=height+"px";canvas.width=Math.round(width*devicePixelRatio);canvas.height=Math.round(height*devicePixelRatio);canvas.style.width=width+"px";canvas.style.height=height+"px";ctx.setTransform(devicePixelRatio,0,0,devicePixelRatio,0,0);}
function drawOne(s:Stroke){if(!s.points.length)return;ctx.save();ctx.lineCap="round";ctx.lineJoin="round";ctx.lineWidth=s.tool==="highlighter"?17:s.tool==="marker"?7:s.tool==="eraser"?28:2.6;ctx.globalAlpha=s.tool==="highlighter"?.3:s.tool==="marker"?.85:1;ctx.globalCompositeOperation=s.tool==="eraser"?"destination-out":"source-over";ctx.strokeStyle=s.color;ctx.beginPath();ctx.moveTo(s.points[0].x,s.points[0].y);for(let i=1;i<s.points.length;i++)ctx.lineTo(s.points[i].x,s.points[i].y);ctx.stroke();ctx.restore();}
function drawOverlay(){ctx.clearRect(0,0,canvas.width,canvas.height);strokes.forEach(drawOne);if(current)drawOne(current);}
function point(e:PointerEvent){const r=canvas.getBoundingClientRect();return{x:e.clientX-r.left,y:e.clientY-r.top};}
canvas.addEventListener("pointerdown",e=>{if(e.button!==0)return;canvas.setPointerCapture(e.pointerId);current={tool,color:colour,points:[point(e)]};drawOverlay();});
canvas.addEventListener("pointermove",e=>{if(!current)return;current.points.push(point(e));drawOverlay();});
function finishStroke(){if(!current)return;strokes.push(current);current=null;redo=[];drawOverlay();saveStrokes();}
canvas.addEventListener("pointerup",finishStroke);canvas.addEventListener("pointercancel",finishStroke);
function undo(){const s=strokes.pop();if(s){redo.push(s);drawOverlay();saveStrokes();}}
function redoStroke(){const s=redo.pop();if(s){strokes.push(s);drawOverlay();saveStrokes();}}
function setTool(name:string){tool=name;document.querySelectorAll("[data-tool]").forEach(b=>b.classList.toggle("active",(b as HTMLElement).dataset.tool===name));canvas.style.cursor=name==="eraser"?"cell":"crosshair";}
function setZoom(z:number){pageScale=Math.max(.4,Math.min(3,z));if(pdf)renderPage(Number($("page-input").value));}
async function searchPdf(query:string){searchMatches=[];searchIndex=-1;if(!query.trim()||!pdf)return;for(let n=1;n<=pdf.numPages;n++){const p=await pdf.getPage(n);const c=await p.getTextContent();if(c.items.some((i:any)=>String(i.str||"").toLowerCase().includes(query.toLowerCase())))searchMatches.push({page:n,index:0});} $("search-status").textContent=searchMatches.length+" page matches";if(searchMatches.length){searchIndex=0;renderPage(searchMatches[0].page);}}
function openUrlModal(){ $("url-modal").classList.remove("hidden");$("url-field").focus();}
$("open-local").addEventListener("click",openLocal);$("home-open-local").addEventListener("click",openLocal);
$("open-url").addEventListener("click",openUrlModal);$("home-open-url").addEventListener("click",openUrlModal);
$("close-modal").addEventListener("click",()=>$("url-modal").classList.add("hidden"));$("cancel-url").addEventListener("click",()=>$("url-modal").classList.add("hidden"));
$("url-form").addEventListener("submit",async e=>{e.preventDefault();const url=($("url-field") as HTMLInputElement).value.trim();$("url-modal").classList.add("hidden");await openUrl(url);});
$("home-button").addEventListener("click",showHome);$("back-library").addEventListener("click",()=>{if(active)updateDoc();showHome();});
$("refresh-library").addEventListener("click",renderLibrary);
$("prev-page").addEventListener("click",()=>renderPage(Number($("page-input").value)-1));$("next-page").addEventListener("click",()=>renderPage(Number($("page-input").value)+1));
$("page-input").addEventListener("change",()=>renderPage(Number(($("page-input") as HTMLInputElement).value)));
$("zoom-in").addEventListener("click",()=>setZoom(pageScale+.1));$("zoom-out").addEventListener("click",()=>setZoom(pageScale-.1));
$("fit-page").addEventListener("click",async()=>{if(!pdf)return;const p=await pdf.getPage(Number($("page-input").value));const v=p.getViewport({scale:1});pageScale=Math.min((pdfStage.clientWidth-64)/v.width,(pdfStage.clientHeight-44)/v.height);renderPage(Number($("page-input").value));});
$("toggle-thumbs").addEventListener("click",()=>$("thumbnail-rail").classList.toggle("hidden"));
$("focus-canvas").addEventListener("click",()=>$("workspace").classList.toggle("focus-notes"));
$("search-toggle").addEventListener("click",()=>$("search-bar").classList.toggle("hidden"));
$("search-close").addEventListener("click",()=>$("search-bar").classList.add("hidden"));
$("search-input").addEventListener("keydown",e=>{if(e.key==="Enter")searchPdf(($("search-input") as HTMLInputElement).value);});
$("search-next").addEventListener("click",()=>{if(searchMatches.length){searchIndex=(searchIndex+1)%searchMatches.length;renderPage(searchMatches[searchIndex].page);}});
$("search-prev").addEventListener("click",()=>{if(searchMatches.length){searchIndex=(searchIndex-1+searchMatches.length)%searchMatches.length;renderPage(searchMatches[searchIndex].page);}});
document.querySelectorAll("[data-tool]").forEach(b=>b.addEventListener("click",()=>setTool((b as HTMLElement).dataset.tool!)));
document.querySelectorAll("[data-color]").forEach(b=>b.addEventListener("click",()=>{colour=(b as HTMLElement).dataset.color!;document.querySelectorAll("[data-color]").forEach(x=>x.classList.toggle("active",x===b));if(tool==="eraser")setTool("pen");}));
$("undo-stroke").addEventListener("click",undo);$("redo-stroke").addEventListener("click",redoStroke);
$("clear-page").addEventListener("click",()=>{if(confirm("Clear all notes on this PDF page?")){strokes=[];redo=[];drawOverlay();saveStrokes();}});
window.addEventListener("keydown",e=>{if((e.ctrlKey||e.metaKey)&&e.key.toLowerCase()==="o"){e.preventDefault();openLocal();}if((e.ctrlKey||e.metaKey)&&e.key.toLowerCase()==="z"){e.preventDefault();e.shiftKey?redoStroke():undo();}});
new ResizeObserver(()=>{if(pdf&&!reader.classList.contains("hidden"))renderPage(Number($("page-input").value));}).observe(pdfStage);
new ResizeObserver(()=>{if(active){resizeDrawCanvas();drawOverlay();}}).observe(canvasScroll);
renderLibrary();
