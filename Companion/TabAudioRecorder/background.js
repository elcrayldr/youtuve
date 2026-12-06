const setState = async (state, extra = {}) => {
  await chrome.storage.local.set({ state, ...extra });
  await chrome.action.setBadgeText({ text: state === "recording" ? "REC" : state === "finished" ? "1" : "" });
  await chrome.action.setBadgeBackgroundColor({ color: state === "recording" ? "#16a34a" : "#64748b" });
};
const hasOffscreen = async () => (await chrome.runtime.getContexts({ contextTypes: ["OFFSCREEN_DOCUMENT"] })).length > 0;
async function ensureOffscreen() {
  if (!await hasOffscreen()) await chrome.offscreen.createDocument({
    url: "offscreen.html", reasons: ["USER_MEDIA"], justification: "Capture audio from the selected browser tab"
  });
}
async function sendOffscreen(type, data = {}) {
  const result = await chrome.runtime.sendMessage({ target: "offscreen", type, ...data });
  if (!result?.ok) throw new Error(result?.error || "Capture engine did not respond");
  return result;
}
async function start(tabId) {
  const { state = "idle" } = await chrome.storage.local.get("state");
  if (state !== "idle") throw new Error("A capture is already active or waiting to be saved.");
  await ensureOffscreen();
  try {
    const streamId = await chrome.tabCapture.getMediaStreamId({ targetTabId: tabId });
    await sendOffscreen("START", { streamId });
    await setState("recording", { startedAt: Date.now(), lastFile: null, error: null });
  } catch (e) {
    if (await hasOffscreen()) await chrome.offscreen.closeDocument();
    await setState("idle", { error: e.message });
    throw e;
  }
}
async function stop() {
  await sendOffscreen("STOP");
  await setState("finished");
}
async function save() {
  const { state } = await chrome.storage.local.get("state");
  if (state !== "finished") throw new Error("No finished recording is available.");
  const { url } = await sendOffscreen("GET_WAV");
  const stamp = new Date().toISOString().replace(/[:.]/g, "-");
  const id = await chrome.downloads.download({
    url, filename: `CRAY LDR Sample Grabber/Captures/Sample-${stamp}.wav`,
    saveAs: false, conflictAction: "uniquify"
  });
  await chrome.storage.local.set({ downloadId: id });
}
chrome.runtime.onMessage.addListener((m, sender, reply) => {
  if (m.target === "offscreen") return false;
  (async () => {
    if (m.type === "CAPTURE_ENDED") await setState("finished");
    else if (m.type === "START") await start(m.tabId);
    else if (m.type === "STOP") await stop();
    else if (m.type === "SAVE") await save();
    else if (m.type === "DISCARD") {
      if (await hasOffscreen()) await chrome.offscreen.closeDocument();
      await setState("idle", { error: null });
    }
    reply({ ok: true });
  })().catch(e => reply({ ok: false, error: e.message }));
  return true;
});
chrome.commands.onCommand.addListener(async command => {
  if (command !== "toggle-recording") return;
  try {
    const { state = "idle" } = await chrome.storage.local.get("state");
    if (state === "idle") {
      const [tab] = await chrome.tabs.query({ active: true, currentWindow: true });
      if (tab?.id != null) await start(tab.id);
    } else if (state === "recording") await stop();
    else if (state === "finished") await save();
  } catch (e) {
    await chrome.storage.local.set({ error: e.message });
  }
});
chrome.downloads.onChanged.addListener(async delta => {
  const { downloadId } = await chrome.storage.local.get("downloadId");
  if (delta.id !== downloadId || delta.state?.current !== "complete") return;
  if (await hasOffscreen()) await chrome.offscreen.closeDocument();
  await setState("idle", { downloadId: null });
});
