// This is a libretro frontend. The WebAssembly module emulates the PS1,
// including controller I/O, CD, audio processor and GPU.
import createPSX from "./emu/psx.mjs";

export class Console {
  constructor(canvas) {
    this.canvas = canvas;
    this.ctx = canvas.getContext("2d", {alpha:false});
    this.muted = false;
    this.nextSound = 0;
    this.paused = false;
    this.clock = 0;
    this.pendingPaint = false;
  }

  async boot() {
    const embedded = window.embedded;
    const wasm = embedded && URL.createObjectURL(new Blob([embedded.wasm],{type:"application/wasm"}));
    const loadDisc = async () => {
      if (embedded) return embedded.disc;
      const response = await fetch(document.getElementById("download").href);
      if (!response.ok) throw new Error("Cannot read LeakyPigeon.iso");
      return new Uint8Array(await response.arrayBuffer());
    };
    const [core, data] = await Promise.all([
      createPSX({
        ...(embedded && {locateFile: () => wasm}),
        printErr: msg => console.debug("[PCSX]",msg)
      }), loadDisc()
    ]);
    if (wasm) URL.revokeObjectURL(wasm);
    const path = "/LeakyPigeon.iso";
    core.FS.writeFile(path, data);
    if (!core.ccall("boot","number",["string"],[path])) throw new Error("Disc load failed");
    this.core = core;
    this.samples = core._frame_audio()/2;
    // Wait until the console switches to the game's 320x240 mode.
    for (let n=0; n<120; n++) {
      core._frame(0);
      if (core._frame_width()===320 && core._frame_height()===240) {
        const fb = new Uint8ClampedArray(core.HEAPU8.buffer,core._frame_pixels(),320*240*4);
        if (fb[4000] || fb[4001] || fb[4002]) {
          this.picture = new ImageData(fb,320,240);
          this.paint();
          return;
        }
      }
      if (n%6===5) await new Promise(requestAnimationFrame);
    }
    throw new Error("No video signal");
  }

  sound() {
    if (this.muted || this.paused) return;
    if (!this.audio) {
      const Context = window.AudioContext || window.webkitAudioContext;
      if (!Context) return;
      // Use the output device's native rate. Each buffer still has its real
      // 44.1 kHz rate, which the AudioContext can convert when necessary.
      try { this.audio = new Context({latencyHint:"interactive"}); }
      catch { return; } // A blocked audio device must not prevent input.
      this.gain = this.audio.createGain();
      this.gain.gain.value = .84;
      this.gain.connect(this.audio.destination);
    }
    if (this.audio.state !== "running") this.audio.resume().catch(()=>{});
  }

  mute(muted) {
    this.muted = muted;
    if (!muted) this.sound();
    if (this.gain) this.gain.gain.setTargetAtTime(muted?0:.84, this.audio.currentTime,.01);
  }

  suspend(paused) {
    this.clock = 0;
    this.paused = paused;
    if (!this.audio) return;
    if (paused) this.audio.suspend().catch(()=>{});
    else this.sound();
  }

  sendAudio(n) {
    const a = this.audio;
    if (!n || !a || a.state !== "running" || this.muted) return;
    if (this.nextSound < a.currentTime || this.nextSound-a.currentTime>.17)
      this.nextSound = a.currentTime + .065;
    const data = a.createBuffer(2,n,44100);
    const left = data.getChannelData(0), right = data.getChannelData(1);
    const samples = this.core.HEAP16;
    for (let i=0,p=this.samples; i<n; i++) {
      left[i] = samples[p++]/32768;
      right[i] = samples[p++]/32768;
    }
    const source = a.createBufferSource();
    source.buffer = data;
    source.connect(this.gain);
    source.start(this.nextSound);
    this.nextSound += n/44100;
  }

  paint() {
    this.pendingPaint=false;
    this.ctx.putImageData(this.picture,0,0);
  }

  update(now, poll) {
    if (this.paused) return 50;
    // The NTSC core emits 735 stereo frames per field. Run 60 fields per
    // second regardless of display refresh, limiting catch-up after a stall.
    const dt = 1000/60;
    if (!this.clock || now-this.clock>200) this.clock=now;
    let count = 0;
    while (this.clock<=now+1 && count<4) {
      this.sendAudio(this.core._frame(poll()));
      this.clock+=dt;
      count++;
    }
    if (count && !this.pendingPaint) {
      this.pendingPaint=true;
      requestAnimationFrame(()=>this.paint());
    }
    return Math.max(0,this.clock-performance.now());
  }

  restart() {
    this.core?._power_cycle();
    this.clock=0;
  }
}
