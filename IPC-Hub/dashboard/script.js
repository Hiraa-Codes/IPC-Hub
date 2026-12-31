"use strict";
const $ = id => document.getElementById(id);
const specs = [
  {key:"pipe",title:"Pipes",desc:"One-way byte stream between related processes.",calls:"pipe() · write() · read()"},
  {key:"shared",title:"Shared memory",desc:"Parent and child access the same memory segment.",calls:"shmget() · shmat() · shmdt()"},
  {key:"queue",title:"Message queues",desc:"Store messages and retrieve them in FIFO order.",calls:"msgget() · msgsnd() · msgrcv()"},
  {key:"semaphore",title:"Semaphores",desc:"Coordinate access to a protected shared resource.",calls:"semget() · semop() · semctl()"}
];
let rows = [], prior = null, reading = false;
const create = (tag, text, cls) => {
  const el = document.createElement(tag); el.textContent = text;
  if (cls) el.className = cls;
  return el;
};
function timeLabel(t) {
  const d = new Date(t);
  return Number.isNaN(d.getTime()) ? String(t) : d.toLocaleTimeString([], {hour12:false,hour:"2-digit",minute:"2-digit",second:"2-digit",fractionalSecondDigits:3});
}
function count(actions) { return rows.filter(r=>actions.includes(r.action)).length; }
function renderCards() {
  $("mechanismGrid").replaceChildren();
  for (const spec of specs) {
    const events=rows.filter(r=>r.module===spec.key), last=events.at(-1);
    const card=create("article","","mechanism"), head=create("div","","mechanism-head");
    const pass=events.some(r=>r.action==="PASS");
    const state=pass?"Passed":last?(last.status==="wait"?"Waiting logged":"Events recorded"):"Not run";
    head.append(create("h3",spec.title),create("span",state,"pill "+(pass?"success":last?.status==="wait"?"wait":last?"info":"")));
    card.append(head,create("p",spec.desc),create("code",spec.calls),create("div",last?last.detail:"No events recorded.","mechanism-result"));
    $("mechanismGrid").append(card);
  }
}
function raceResult(action,valueId,barId,noteId) {
  const r=rows.find(e=>e.module==="race"&&e.action===action);
  const m=r?.detail.match(/actual=(\d+)/);
  const value=m?Number(m[1]):null;
  $(valueId).textContent=value===null?"—":String(value);
  $(barId).style.width=value===null?"0%":Math.min(100,50*value)+"%";
  $(noteId).textContent=r?r.detail:"No result recorded";
}
function renderTable() {
  const selected=$("filter").value;
  const filtered=rows.filter(r=>selected==="all"||r.module===selected);
  const frag=document.createDocumentFragment();
  for (const r of filtered) {
    const tr=document.createElement("tr");
    for (const v of [timeLabel(r.time),String(r.pid),r.module,r.action,r.detail]) tr.append(create("td",v));
    const status=create("td",""), cls=r.status==="ok"?"success":r.status==="warn"?"warning":r.status==="wait"?"wait":"info";
    status.append(create("span",r.status,"pill "+cls)); tr.append(status); frag.append(tr);
  }
  $("activityRows").replaceChildren(frag);
  $("empty").hidden=filtered.length>0;
  $("empty").textContent=rows.length?"No events match this filter.":"No activity yet. Run make run in your terminal.";
  $("eventCount").textContent=filtered.length+" of "+rows.length+" events";
}
function render() {
  $("pids").textContent=new Set(rows.map(r=>r.pid)).size;
  $("sent").textContent=count(["SEND","ENQUEUE"]);
  $("received").textContent=count(["RECEIVE","DEQUEUE"]);
  $("passed").replaceChildren(document.createTextNode(new Set(rows.filter(r=>r.action==="PASS").map(r=>r.module)).size),create("span","/6","denom"));
  const start=rows.find(r=>r.action==="RUN_START"), done=rows.some(r=>r.action==="RUN_COMPLETE");
  $("runTitle").textContent=!start?"Waiting for a run":done?"Run completed":"Run recorded — completion not yet logged";
  $("runDetail").textContent=start?"Command: "+start.detail+" · "+(done?"All requested checks passed":"Watching activity log"): "Run make run from the project folder.";
  $("runTime").textContent=start?new Date(start.time).toLocaleString():"";
  renderCards();
  raceResult("UNLOCKED_RESULT","unlockedValue","unlockedBar","unlockedNote");
  raceResult("LOCKED_RESULT","lockedValue","lockedBar","lockedNote");
  renderTable();
}
async function refresh() {
  if(reading)return; reading=true;
  try {
    const res=await fetch("activity.jsonl",{cache:"no-store"});
    if(res.status===404){ $("indicator").className="dot"; $("connection").textContent="No log yet"; if(prior!==null){prior=null;rows=[];render();} return; }
    if(!res.ok)throw new Error("HTTP "+res.status);
    const data=await res.text();
    $("indicator").className="dot online"; $("connection").textContent="Log connected";
    if(data===prior)return;
    const parsed=[];
    for(const line of data.split("\n")) {
      if(!line.trim())continue;
      const r=JSON.parse(line);
      if(r && typeof r.time==="string" && Number.isInteger(r.pid) && ["module","action","status","detail"].every(k=>typeof r[k]==="string")) parsed.push(r);
    }
    prior=data; rows=parsed; render();
  } catch(e) {
    $("indicator").className="dot"; $("connection").textContent="Log unavailable";
  } finally {reading=false;}
}
$("filter").addEventListener("change",renderTable);
document.querySelectorAll(".nav-link").forEach(link=>link.addEventListener("click",()=>{document.querySelectorAll(".nav-link").forEach(a=>a.classList.remove("active"));link.classList.add("active");}));
render();refresh();setInterval(refresh,1000);
