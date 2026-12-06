const $=id=>document.getElementById(id);
async function send(type,extra={}){const r=await chrome.runtime.sendMessage({type,...extra});if(!r?.ok)throw new Error(r?.error||"Capture failed");await render();}
async function render(){const s=await chrome.storage.local.get(["state","error"]);const state=s.state||"idle";$("dot").classList.toggle("on",state==="recording");$("label").textContent=state==="recording"?"CAPTURING":state==="finished"?"READY TO SAVE":s.error||"READY";$("start").disabled=state!=="idle";$("stop").disabled=state!=="recording";$("save").disabled=state!=="finished";}
$("start").onclick=async()=>{const [tab]=await chrome.tabs.query({active:true,currentWindow:true});if(tab?.id!=null)await send("START",{tabId:tab.id});};
$("stop").onclick=()=>send("STOP");$("save").onclick=()=>send("SAVE");
chrome.storage.onChanged.addListener(render);render();