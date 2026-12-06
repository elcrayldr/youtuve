let stream = null, recorder = null, chunks = [], blob = null, stopped = Promise.resolve(), objectUrl = null;
chrome.runtime.onMessage.addListener((m, s, reply) => {
  if (m.target !== "offscreen") return false;
  (async () => {
    if (m.type === "START") await start(m.streamId);
    else if (m.type === "STOP") await stop();
    else if (m.type === "GET_WAV") {
      reply({ ok: true, url: await getWavUrl() });
      return;
    }
    reply({ ok: true });
  })().catch(e => reply({ ok: false, error: e.message }));
  return true;
});
async function start(streamId) {
  stream = await navigator.mediaDevices.getUserMedia({
    audio: { mandatory: { chromeMediaSource: "tab", chromeMediaSourceId: streamId } }, video: false
  });
  const ctx = new AudioContext();
  ctx.createMediaStreamSource(stream).connect(ctx.destination);
  stream.getAudioTracks()[0].addEventListener("ended", () => chrome.runtime.sendMessage({ type: "CAPTURE_ENDED" }));
  chunks = []; blob = null;
  recorder = new MediaRecorder(stream, { mimeType: "audio/webm;codecs=opus" });
  recorder.ondataavailable = e => { if (e.data.size) chunks.push(e.data); };
  stopped = new Promise(resolve => recorder.onstop = async () => {
    blob = new Blob(chunks, { type: "audio/webm" }); chunks = [];
    stream?.getTracks().forEach(t => t.stop()); await ctx.close(); resolve();
  });
  recorder.start();
}
async function stop() { if (recorder && recorder.state !== "inactive") recorder.stop(); await stopped; }
async function getWavUrl() {
  if (!blob) throw new Error("No captured audio is available.");
  const ctx = new AudioContext();
  const audio = await ctx.decodeAudioData(await blob.arrayBuffer());
  await ctx.close();
  const channels = Math.min(2, audio.numberOfChannels), frames = audio.length;
  const bytes = 44 + frames * channels * 2, buffer = new ArrayBuffer(bytes), view = new DataView(buffer);
  const write = (offset, str) => { for (let i=0;i<str.length;i++) view.setUint8(offset+i,str.charCodeAt(i)); };
  write(0,"RIFF"); view.setUint32(4,bytes-8,true); write(8,"WAVE"); write(12,"fmt ");
  view.setUint32(16,16,true); view.setUint16(20,1,true); view.setUint16(22,channels,true);
  view.setUint32(24,audio.sampleRate,true); view.setUint32(28,audio.sampleRate*channels*2,true);
  view.setUint16(32,channels*2,true); view.setUint16(34,16,true); write(36,"data"); view.setUint32(40,bytes-44,true);
  const left=audio.getChannelData(0), right=channels===2?audio.getChannelData(1):null;
  let offset=44;
  for(let i=0;i<frames;i++) for(let c=0;c<channels;c++) {
    const v=Math.max(-1,Math.min(1,c===0?left[i]:(right?right[i]:left[i])));
    view.setInt16(offset,v<0?v*32768:v*32767,true); offset+=2;
  }
  if(objectUrl) URL.revokeObjectURL(objectUrl);
  objectUrl=URL.createObjectURL(new Blob([buffer],{type:"audio/wav"}));
  return objectUrl;
}
