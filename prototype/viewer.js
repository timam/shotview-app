"use strict";
const $ = id => document.getElementById(id);
const paths = {
  folder: "M2.5 6a2 2 0 0 1 2-2H9l2.5 3h8a2 2 0 0 1 2 2v9a2 2 0 0 1-2 2h-15a2 2 0 0 1-2-2Z",
  open: "M2 18V6a2 2 0 0 1 2-2h5l2.5 3H19a2 2 0 0 1 2 2M2 18l2.4-6A1.6 1.6 0 0 1 6 11h15a1 1 0 0 1 1 1.4l-2.3 6A2.5 2.5 0 0 1 17.4 20H4a2 2 0 0 1-2-2Z",
  down: "m6 9 6 6 6-6",
  grid: "M4 3h5a1 1 0 0 1 1 1v5a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V4a1 1 0 0 1 1-1Zm11 0h5a1 1 0 0 1 1 1v5a1 1 0 0 1-1 1h-5a1 1 0 0 1-1-1V4a1 1 0 0 1 1-1ZM4 14h5a1 1 0 0 1 1 1v5a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1v-5a1 1 0 0 1 1-1Zm11 0h5a1 1 0 0 1 1 1v5a1 1 0 0 1-1 1h-5a1 1 0 0 1-1-1v-5a1 1 0 0 1 1-1Z",
  full: "M3 9V4a1 1 0 0 1 1-1h5m6 0h5a1 1 0 0 1 1 1v5m0 6v5a1 1 0 0 1-1 1h-5m-6 0H4a1 1 0 0 1-1-1v-5",
  exit: "M9 3v6H3m12-6v6h6M3 15h6v6m6 0v-6h6",
  more: "M4 12h.1M12 12h.1M20 12h.1",
  left: "m14.5 5-7 7 7 7", right: "m9.5 5 7 7-7 7",
  star:"M12 2 15 8.5 22 9.3 16.9 14.2 18.3 21.5 12 18 5.7 21.5 7.1 14.2 2 9.3 9 8.5Z",
  info: "M21.5 12a9.5 9.5 0 1 1-19 0 9.5 9.5 0 1 1 19 0ZM12 11v5m0-9v.3",
  ccw: "M3 4v6h6M3.2 10a9 9 0 1 1 1 7", cw: "M21 4v6h-6m5.8 0a9 9 0 1 0-1 7",
  minus: "M5 12h14", plus:"M5 12h14m-7-7v14",
  fit: "M2 8V4h4m12 0h4v4m0 8v4h-4M6 20H2v-4m4-8h12v8H6Z",
  play:"M6 4a1 1 0 0 1 1.5-.9l13 8a1 1 0 0 1 0 1.8l-13 8A1 1 0 0 1 6 20Z",
  pause:"M6 4h4v16H6ZM15 4h4v16h-4Z",
  check:"m5 12 4 4L19 6", close:"M6 6l12 12M6 18 18 6",
  strip:"M2 6h20v12H2ZM8 6v12m8-12v12",
  keys:"M2 5h20v14H2ZM6 9h.1M10 9h.1M14 9h.1M18 9h.1M6 12h.1M10 12h.1M14 12h.1M18 12h.1M9 15h6",
  image:"M3 4h18v16H3ZM3 16l5-5 4 4 3-3 6 6M15 8h.2"
};
function icon(name) {
  const svg = document.createElementNS("http://www.w3.org/2000/svg","svg");
  svg.setAttribute("viewBox","0 0 24 24");
  svg.setAttribute("aria-hidden","true");
  svg.setAttribute("fill", ["play","pause"].includes(name) ? "currentColor" : "none");
  svg.setAttribute("stroke","currentColor");
  svg.setAttribute("stroke-width",name==="more" ? 3.2 : 1.8);
  svg.setAttribute("stroke-linejoin","round");
  svg.setAttribute("stroke-linecap","round");
  const path = document.createElementNS(svg.namespaceURI,"path");
  path.setAttribute("d",paths[name]);
  svg.append(path);
  return svg;
}
document.querySelectorAll("[data-icon]").forEach(el=>el.append(icon(el.dataset.icon)));
function label(button,title) {
  if(button.closest("#tools")) button.removeAttribute("title");
  else button.title=title;
  button.setAttribute("aria-label",title);
}
document.querySelectorAll("button[title]").forEach(b=>label(b,b.title));
function entries(panel, data) {
  const list=panel.querySelector("dl");
  list.replaceChildren();
  for (const [key,value] of data) {
    const dt=document.createElement("dt"), dd=document.createElement("dd");
    dt.textContent=key; dd.textContent=value;
    list.append(dt,dd);
  }
}
entries($("shortcuts"),[
  ["Previous / next","←   →"],["Zoom out / in","−   +"],["Fit / actual size","0   /   1"],
  ["Rotate right / left","R   /   Shift R"],["Favorite","H"],["Photo info","I"],["Show or hide filmstrip","T"],
  ["Cycle control layouts","C"],["Slideshow","Space"],["Grid / viewer","G"],["Full screen","F"],["Open photos","O"],["Close or go back","Esc"]
]);

const samples = [["IMG_2841.jpg",455466,"Clouds over green cliffs"],
  ["IMG_2842.jpg",598046,"Rowboats at a mountain lake"],
  ["IMG_2843.jpg",1489230,"Deer in a sunlit meadow"],
  ["IMG_2844.jpg",666465,"A river through misty woods"],
  ["IMG_2845.jpg",137682,"Sunrise over layers of hills"],
  ["IMG_2846.jpg",742587,"A boat on a turquoise lake"],
  ["IMG_2847.jpg",375539,"Sunset above a sea of clouds"],
  ["IMG_2848.jpg",850202,"A forest lake"],
  ["IMG_2849.jpg",351162,"Hikers on rocky peaks"],
  ["IMG_2850.jpg",581801,"A cabin by a lake"],
  ["IMG_2851.jpg",531908,"A tent at sunset"],
  ["IMG_2852.jpg",885197,"Snowy peaks reflected in water"],
  ["IMG_2853.jpg",567522,"Stars above a mountain ridge"]];
const previews=typeof samplePreviews==="undefined" ? {} : samplePreviews;
const albums=[{name:"Mountain Trails", photos:samples.map(([name,size,alt])=>({name,size,alt,src:"photos/"+name,preview:previews[name],turn:0}))}];
const viewer=$("viewer"), photo=$("photo"), surface=$("surface"), strip=$("strip"), track=$("track");
let album=albums[0], photos=album.photos, index=6;
let scale=1, fitScale=1, fitting=true, panX=0, panY=0;
let timer, idle, toastTimer, lastAlbum=album;
const current=()=>photos[index];
const favorites=()=>albums.flatMap(a=>a.photos.filter(p=>p.favorite));
function toast(message) {
  $("toast").textContent=message;
  $("toast").hidden=false;
  clearTimeout(toastTimer);
  toastTimer=setTimeout(()=>$("toast").hidden=true,2400);
}
function closeMenus() {
  for (const [id,trigger] of [["collections","albums"],["options","more"],["details","info"]]) {
    $(id).hidden=true;
    $(trigger).setAttribute("aria-expanded","false");
  }
}
function toggleMenu(id,trigger) {
  const open=$(id).hidden;
  closeMenus();
  $(id).hidden=!open;
  $(trigger).setAttribute("aria-expanded",String(open));
}
document.addEventListener("pointerdown",e=>{
  if(!e.target.closest(".popup,#more,#albums,#info,#next,#prev,#strip")) closeMenus();
});
function showAlbums() {
  $("albumList").replaceChildren(...albums.map(a=>{
    const button=document.createElement("button"), name=document.createElement("span");
    name.className="name"; name.textContent=a.name;
    button.append(icon("folder"),name);
    if(a===album) button.append(icon("check"));
    button.onclick=()=>chooseAlbum(a);
    return button;
  }));
  $("favCount").textContent=favorites().length;
  toggleMenu("collections","albums");
}
function chooseAlbum(a) {
  closeMenus();
  stop();
  const previous=current();
  if(album) {album.selected=current();lastAlbum=album;}
  album=a;
  photos=a ? a.photos : favorites();
  $("albumName").textContent=a ? a.name : "Favorites";
  index=Math.max(0,photos.indexOf(a?.selected || previous));
  if(!photos.length || viewer.hidden) showGrid();
  else showViewer();
}
function thumbnail(p,i,grid) {
  const b=document.createElement("button"), img=new Image();
  b.className=grid ? "tile" : "thumb";
  if(grid) b.title=p.name;
  else {
    b.tabIndex=-1;
    b.style.setProperty("--item",i);
  }
  img.alt=p.name;
  img.loading=p.preview && !grid ? "eager" : "lazy";
  let fallback=grid ? p.preview : p.preview && p.src;
  img.onerror=()=>{
    if(fallback) {
      img.src=fallback;
      fallback=null;
    } else {
      img.replaceWith(icon("image"));
      label(b,p.name+" (preview unavailable)");
    }
  };
  img.src=grid ? p.src : p.preview || p.src;
  b.append(img);
  if(p.favorite) {
    const star=icon("star");
    star.classList.add("liked");b.append(star);
  }
  b.onclick=()=>{index=i; if(grid) showViewer(); else select(i);};
  return b;
}
function switchView(grid) {
  clearPreview();
  closeMenus();stop();
  setZoomOverlay(false);
  viewer.hidden=grid;
  $("library").hidden=!grid;
  $("layouts").hidden=grid;
  $("hideStrip").hidden=grid;
  $("grid").replaceChildren(icon(grid ? "image":"grid"));
  label($("grid"),grid?"Photo view (G)":"Grid view (G)");
}
function showGrid() {
  switchView(true);
  $("library").querySelector("h1").textContent=$("albumName").textContent;
  $("library").querySelector(".heading span").textContent=photos.length+" photo"+(photos.length===1?"":"s");
  $("tiles").replaceChildren(...photos.map((p,i)=>thumbnail(p,i,true)));
  $("empty").hidden=!!photos.length;
  $("tiles").children[index]?.scrollIntoView({block:"nearest"});
}
function showViewer() {
  if(!photos.length) {chooseAlbum(lastAlbum);return showViewer();}
  switchView(false);
  track.replaceChildren(...photos.map((p,i)=>thumbnail(p,i,false)));
  strip.style.setProperty("--photos",photos.length);
  select(index);
}
function markSelected() {
  const previous=track.querySelector("[aria-current]");
  if(previous) {
    previous.removeAttribute("aria-current");
    previous.tabIndex=-1;
  }
  const b=track.children[index];
  b.setAttribute("aria-current","true");
  b.tabIndex=0;
  track.style.setProperty("--index",index);
  if(strip.contains(document.activeElement)) b.focus({preventScroll:true});
}
function select(n) {
  setZoomOverlay(false);
  index=Math.max(0,Math.min(n,photos.length-1));
  const p=current();
  fitting=true;panX=panY=0;
  $("filename").textContent=p.name;
  $("count").textContent=(index+1)+" / "+photos.length;
  $("ambient").style.setProperty("--image",'url("'+p.src+'")');
  photo.alt=p.alt||p.name;
  photo.src=p.src;
  photo.hidden=!photo.naturalWidth;
  $("prev").disabled=index===0;
  $("next").disabled=index===photos.length-1;
  $("play").disabled=photos.length<2;
  updateFavorite();
  markSelected();
  layout();
  updateInfo();
  if(timer) start();
}
photo.onload=()=>{photo.hidden=false;layout();updateInfo();};
photo.onerror=()=>{photo.hidden=true;stop();toast("This photo could not be displayed.");};
function updateFavorite() {
  $("favorite").setAttribute("aria-pressed",!!current().favorite);
  label($("favorite"),current().favorite?"Remove from favorites (H)":"Add to favorites (H)");
}
function favorite() {
  const p=current();
  p.favorite=!p.favorite;
  if(!album) {
    photos=favorites();
    index=Math.min(index,photos.length-1);
    if(!photos.length) return showGrid();
    return showViewer();
  }
  updateFavorite();
  track.children[index].replaceWith(thumbnail(p,index,false));
  markSelected();
}
function updateInfo() {
  if($("details").hidden) return;
  const p=current(), mb=p.size/1048576;
  const data=[["File name",p.name],["Album",albums.find(a=>a.photos.includes(p)).name],
    ["Dimensions",photo.naturalWidth? photo.naturalWidth+" × "+photo.naturalHeight+" px":"…"],
    ["File size",mb>=1?mb.toFixed(2)+" MB":Math.ceil(p.size/1024)+" KB"]];
  if(p.modified) data.push(["Modified",new Date(p.modified).toLocaleDateString()]);
  entries($("details"),data);
}

// At actual size one image pixel occupies one CSS pixel.
const clamp=(n,limit)=>Math.min(limit,Math.max(-limit,n));
const stage=$("stage"), dock=$("dock");
let zoomOverlay=false;
function setZoomOverlay(active) {
  if(active===zoomOverlay) return;
  zoomOverlay=active;
  document.body.classList.toggle("zoomed",active);
  if(active) conceal();
  else wake();
}
function layout() {
  if(viewer.hidden || !photo.naturalWidth) return;
  // Measure fit against the normal layout even while the photo spans the viewport.
  const p=current(), w=stage.clientWidth, h=stage.clientHeight;
  const width=p.turn%2?photo.naturalHeight:photo.naturalWidth;
  const height=p.turn%2?photo.naturalWidth:photo.naturalHeight;
  const margin=document.body.classList.contains("immersive")?0:w<740?16:Math.min(260,w*.2);
  fitScale=Math.min((w-margin)/width,h/height,1);
  if(fitting) scale=fitScale;
  setZoomOverlay(scale>fitScale);
  const dx=Math.max(0,(width*scale-surface.clientWidth)/2);
  const extraHeight=(height*scale-surface.clientHeight)/2;
  const dy=Math.max(0,extraHeight);
  // Center between the toolbars at fit, then use the whole window as the photo grows.
  const centerY=stage.getBoundingClientRect().top+(h-surface.clientHeight)/2;
  panX=clamp(panX,dx);
  panY=extraHeight<0 ? clamp(centerY,-extraHeight) : clamp(panY,dy);
  surface.classList.toggle("enlarged",dx+dy>.01);
  photo.style.width=photo.naturalWidth*scale+"px";
  photo.style.height=photo.naturalHeight*scale+"px";
  photo.style.transform="translate("+panX+"px,"+panY+"px) rotate("+p.turn*90+"deg)";
  $("zoom").textContent=Math.round(scale*100)+"%";
  $("minus").disabled=scale<=Math.min(.1,fitScale);
  $("plus").disabled=scale>=5;
}
new ResizeObserver(layout).observe(stage);
function zoom(to,x=0,y=0) {
  fitting=to===null || (scale>fitScale && to<=fitScale);
  const next=fitting ? fitScale : Math.min(5,Math.max(to,Math.min(.1,fitScale)));
  panX=x-(x-panX)*next/scale;
  panY=y-(y-panY)*next/scale;
  scale=next;
  layout();
  if(zoomOverlay) conceal();
  else wake();
}
function rotate(by) {
  current().turn=(current().turn+by+4)%4;
  panX=panY=0;layout();
}
function relative(e) {
  const r=surface.getBoundingClientRect();
  return [e.clientX-r.left-r.width/2,e.clientY-r.top-r.height/2];
}
surface.onwheel=e=>{
  e.preventDefault();
  zoom(scale*Math.exp(-Math.max(-100,Math.min(100,e.deltaY))*.0025),...relative(e));
};
// Preview while scrubbing. The main image changes only on release.
const peek=$("peek");
let scrubPointer=null;
function clearPreview() {
  peek.hidden=true;
  if(scrubPointer!==null) strip.releasePointerCapture(scrubPointer);
  scrubPointer=null;
}
function previewAt(x) {
  const bounds=strip.getBoundingClientRect();
  const fraction=Math.max(0,Math.min(1,(x-bounds.left)/bounds.width));
  const i=Math.min(photos.length-1,Math.floor(fraction*photos.length));
  const p=photos[i];
  if(peek.hidden || peek.dataset.index!==String(i)) {
    peek.dataset.index=i;
    peek.firstElementChild.src=p.preview || p.src;
    peek.lastElementChild.textContent=(i+1)+" · "+p.name;
  }
  peek.hidden=false;
  const left=bounds.left+fraction*bounds.width-peek.offsetWidth/2;
  peek.style.left=Math.max(6,Math.min(left,dock.clientWidth-peek.offsetWidth-6))+"px";
  return i;
}
strip.onpointerdown=e=>{
  if(document.body.dataset.layout!=="loupe" || !e.isPrimary || e.button!==0) return;
  scrubPointer=e.pointerId;
  strip.setPointerCapture(scrubPointer);
  previewAt(e.clientX);
};
strip.onpointermove=e=>{
  if(document.body.dataset.layout==="loupe" && e.isPrimary) previewAt(e.clientX);
};
strip.onpointerup=e=>{
  if(e.pointerId!==scrubPointer) return;
  const i=previewAt(e.clientX);
  clearPreview();
  select(i);
};
strip.onpointerleave=()=>{if(scrubPointer===null) clearPreview();};
strip.onpointercancel=clearPreview;
// A wheel notch changes the selected image. Group smaller trackpad deltas.
let wheelTravel=0, lastWheel=0, lastStep=-Infinity;
strip.onwheel=e=>{
  e.preventDefault();
  const delta=Math.abs(e.deltaX)>Math.abs(e.deltaY)?e.deltaX:e.deltaY;
  if(!delta || photos.length<2) return;
  const now=performance.now();
  if(now-lastWheel>180 || Math.sign(delta)!==Math.sign(wheelTravel)) wheelTravel=0;
  lastWheel=now;
  if(now-lastStep<90) return;
  wheelTravel+=e.deltaMode ? Math.sign(delta)*40 : delta;
  if(Math.abs(wheelTravel)<32) return;
  select(index+Math.sign(delta));
  lastStep=now;
  wheelTravel=0;
};
surface.ondblclick=e=>zoom(fitting?1:null,...relative(e));
let gesture;
surface.onpointerdown=e=>{
  if(!e.isPrimary||e.button!==0) return;
  surface.setPointerCapture(e.pointerId);
  gesture={x:e.clientX,y:e.clientY,panX,panY,drag:surface.classList.contains("enlarged")};
};
surface.onpointermove=e=>{
  if(!gesture||!e.isPrimary||!gesture.drag) return;
  panX=gesture.panX+e.clientX-gesture.x;
  panY=gesture.panY+e.clientY-gesture.y;
  layout();
};
surface.onpointerup=e=>{
  if(!gesture||!e.isPrimary) return;
  const dx=e.clientX-gesture.x,dy=e.clientY-gesture.y;
  if(!gesture.drag && Math.abs(dx)>Math.max(45,Math.abs(dy))) select(index-Math.sign(dx));
  if(zoomOverlay && e.pointerType==="touch" && Math.hypot(dx,dy)<8) {
    e.stopPropagation();
    wake();
  }
  gesture=null;
};
surface.onpointercancel=()=>gesture=null;

const hint=$("hint");
let hintTimer;
function clearHint() {
  clearTimeout(hintTimer);
  hint.hidden=true;
}
for(const button of $("tools").querySelectorAll("button")) {
  button.onpointerenter=e=>{
    if(e.pointerType==="touch" || button.disabled) return;
    clearHint();
    hintTimer=setTimeout(()=>{
      const title=button.getAttribute("aria-label");
      const split=title.lastIndexOf(" (");
      hint.firstElementChild.textContent=title.slice(0,split);
      hint.lastElementChild.textContent=title.slice(split+2,-1);
      hint.hidden=false;
      const bounds=button.getBoundingClientRect();
      const x=bounds.left+(bounds.width-hint.offsetWidth)/2;
      hint.style.left=Math.max(6,Math.min(x,dock.clientWidth-hint.offsetWidth-6))+"px";
    },600);
  };
  button.onpointerleave=button.onpointerdown=clearHint;
}
function conceal() {
  clearPreview();
  clearHint();
  clearTimeout(idle);
  delete document.body.dataset.edge;
  document.body.classList.add("focus");
}
function hideControls() {
  if(viewer.hidden || gesture || scrubPointer!==null || document.querySelector(".popup:not([hidden]),dialog[open],#drop:not([hidden])")) return;
  if(document.querySelector("button:active")) return;
  conceal();
}
function pointerEdge(y) {
  if(y<=document.querySelector("header").offsetHeight) return "top";
  if(y>=dock.getBoundingClientRect().top-18) return "bottom";
  return null;
}
function wake(event) {
  if(zoomOverlay && event) {
    if(event.target.closest(".popup,dialog")) return;
    if(event.type==="wheel" && surface.contains(event.target)) return;
    if(event.type.startsWith("pointer")) {
      if(gesture || event.pointerType==="touch") return;
      const edge=pointerEdge(event.clientY);
      if(!edge) return conceal();
      document.body.dataset.edge=edge;
    } else if(event.type==="focusin") {
      if(event.target.closest("header")) document.body.dataset.edge="top";
      if(event.target.closest("#dock")) document.body.dataset.edge="bottom";
    }
  } else {
    delete document.body.dataset.edge;
  }
  clearTimeout(idle);
  document.body.classList.remove("focus");
  if(event?.type!=="focusin" || !event.target.matches(":focus-visible")) idle=setTimeout(hideControls,2000);
}
function updateStage() {
  const full=document.fullscreenElement || document.webkitFullscreenElement;
  document.body.classList.toggle("immersive",!!(timer || full));
}
function start() {
  clearTimeout(timer);
  timer=setTimeout(()=>select((index+1)%photos.length),4000);
  $("play").replaceChildren(icon("pause"));
  label($("play"),"Pause slideshow (Space)");
}
function stop() {
  clearTimeout(timer);timer=null;
  updateStage();
  wake();
  $("play").replaceChildren(icon("play"));
  label($("play"),"Start slideshow (Space)");
}
function play() {
  if(timer) return stop();
  if(photos.length>1) {closeMenus();start();updateStage();wake();}
}
for(const event of ["pointermove","pointerdown","pointerup","wheel","focusin"]) {
  document.addEventListener(event,wake,{passive:true});
}
$("shortcuts").addEventListener("close",wake);
function fullscreenState() {
  updateStage();
  wake();
  const full=!!(document.fullscreenElement||document.webkitFullscreenElement);
  $("full").replaceChildren(icon(full?"exit":"full"));
  label($("full"),full?"Exit full screen (F)":"Full screen (F)");
}
async function fullscreen() {
  try {
    const root=document.documentElement;
    if(document.fullscreenElement||document.webkitFullscreenElement)
      await (document.exitFullscreen||document.webkitExitFullscreen).call(document);
    else await (root.requestFullscreen||root.webkitRequestFullscreen).call(root);
  } catch {toast("Full screen is unavailable in this browser.");}
}
document.addEventListener("fullscreenchange",fullscreenState);
document.addEventListener("webkitfullscreenchange",fullscreenState);
if(!document.documentElement.requestFullscreen&&!document.documentElement.webkitRequestFullscreen) $("full").hidden=true;

function openFiles(input) {
  const files=Array.from(input).filter(f=>f.type.startsWith("image/"));
  if(!files.length) return toast("Choose image files to open.");
  files.sort((a,b)=>a.name.localeCompare(b.name,undefined,{numeric:true}));
  let name=files[0].webkitRelativePath?.split("/")[0]||"My photos";
  const base=name;
  for(let n=2;albums.some(a=>a.name===name);n++) name=base+" "+n;
  const a={name,photos:files.map(f=>({name:f.name,src:URL.createObjectURL(f),size:f.size,modified:f.lastModified,turn:0}))};
  albums.push(a);
  chooseAlbum(a);
  if(viewer.hidden) showViewer();
}
for(const id of ["files","directory"]) {
  $(id).onchange=e=>{openFiles(e.target.files);e.target.value="";};
}
document.ondragover=e=>{e.preventDefault();$("drop").hidden=false;};
document.ondragleave=e=>{if(!e.relatedTarget) $("drop").hidden=true;};
document.ondrop=e=>{e.preventDefault();$("drop").hidden=true;openFiles(e.dataTransfer.files);};

function changeLayout() {
  clearPreview();
  const buttons=Array.from($("layouts").children);
  const selected=buttons.find(b=>b.dataset.layout===location.hash.slice(1)) || buttons[0];
  document.body.dataset.layout=selected.dataset.layout;
  for(const button of buttons) button.setAttribute("aria-pressed",button===selected);
  clearHint();
  wake();
}
for(const button of $("layouts").children) {
  button.onclick=()=>{location.hash=button.dataset.layout;};
}
window.addEventListener("hashchange",changeLayout);
changeLayout();

const actions={
  albums:showAlbums, favorites:()=>chooseAlbum(null), browse:()=>chooseAlbum(lastAlbum),
  open:()=>{closeMenus();stop();$("files").click();},
  folder:()=>{closeMenus();stop();$("directory").click();},
  full:fullscreen, grid:()=>viewer.hidden?showViewer():showGrid(),
  more:()=>toggleMenu("options","more"),
  keys:()=>{closeMenus();stop();$("shortcuts").showModal();},
  hideStrip:()=>{
    clearPreview();
    $("reel").hidden=!$("reel").hidden;
    if(!$("reel").hidden) markSelected();
    $("hideStrip").children[1].textContent=$("reel").hidden?"Show filmstrip":"Hide filmstrip";
    closeMenus();
  },
  info:()=>{toggleMenu("details","info");updateInfo();},
  prev:()=>select(index-1),next:()=>select(index+1),
  minus:()=>zoom(scale/1.25),plus:()=>zoom(scale*1.25),
  zoom:()=>zoom(1),fit:()=>zoom(null),
  rotateLeft:()=>rotate(-1),rotateRight:()=>rotate(1),
  favorite,play
};
for(const [id,action] of Object.entries(actions)) $(id).onclick=action;
$("details").querySelector("button").onclick=closeMenus;
$("shortcuts").querySelector("button").onclick=()=>$("shortcuts").close();
document.addEventListener("keydown",e=>{
  if(e.altKey||e.ctrlKey||e.metaKey||$("shortcuts").open) return;
  wake();
  const key=e.key.toLowerCase();
  if(key==="escape") {
    if(document.querySelector(".popup:not([hidden])")) closeMenus();
    else if(timer) stop();
    else actions.grid();
    return;
  }
  if(key==="c" && !viewer.hidden) {
    const active=$("layouts").querySelector('[aria-pressed="true"]');
    (active.nextElementSibling || $("layouts").firstElementChild).click();
    return;
  }
  const global={g:"grid",o:"open",f:"full","?":"keys"};
  const local={arrowleft:"prev",arrowright:"next"," ":"play",h:"favorite",i:"info",
    r:e.shiftKey?"rotateLeft":"rotateRight","0":"fit","1":"zoom","-":"minus","+":"plus","=":"plus",t:"hideStrip"};
  const id=global[key]||(!viewer.hidden&&local[key]);
  if(id) {e.preventDefault();$(id).click();}
});
showViewer();
