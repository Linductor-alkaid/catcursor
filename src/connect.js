{
  let lastBall = "", heartbeat = 0;
  const emit = Host.send;
  // High-refresh displays drive the shared animation loop at 120/144+ fps,
  // re-rasterizing the full-screen transparent overlay every frame for clips
  // and physics authored for 60 Hz. Run every Nth vsync instead: 72 fps on
  // 144 Hz, 60 on 120/240 Hz. Skipping whole vsyncs keeps frame intervals
  // uniform, and real timestamps pass through so speeds and motion are
  // identical to a native 60 Hz display.
  //
  // Every presented frame also costs the renderer, the GPU process and the
  // desktop compositor (DWM) a fixed slice of CPU regardless of canvas size,
  // so the full rate is only used while something is actually happening. A
  // stationary pet settles to 30 fps (standing, sitting, lying down, waking)
  // and sleeps at 20 fps, the slowest rate that still keeps animation speed
  // exact under the page's 50 ms frame-step clamp. Pointer/settings input,
  // the pet easing to a stop, a rolling yarn ball and every other state keep
  // the full rate, and a calm -> active switch takes effect on the next vsync.
  let hot = () => {};
  if (Host.desktop || window.chrome?.webview) {
    const nativeRaf = window.requestAnimationFrame.bind(window);
    const callbacks = new Map();
    let raf = 0, timer = 0, ids = 0, hz = 60, winStart = 0, winTicks = 0, sinceRun = 0;
    let hotUntil = 0, calm = false;
    // While calm the vsync loop is left entirely: Chromium does frame
    // scheduling work for every requestAnimationFrame tick even when the
    // callback skips the frame, so a plain timer drives the few frames instead.
    // Timers jitter by several ms and Chromium coalesces them, so the delay is
    // trimmed and the slowest gap kept at the page's 50 ms step clamp.
    const calmDelay = p => Math.max(12, Math.min(1000 * p / hz - 8, 40));
    const pace = () => {
      const normal = hz > 90 ? Math.max(2, Math.round(hz / 60)) : 1;
      if (!Host.desktop) { calm = false; return normal; }
      if (Host.panel) { calm = false; return Math.max(normal, Math.ceil(hz / 24)); }
      if (performance.now() < hotUntil) { calm = false; return normal; }
      if (lq === "sleep") { calm = true; return Math.max(normal, Math.round(hz / 20)); }
      if (lq === "idle" || lq === "sit" || lq === "lieDown" || lq === "wake") {
        calm = true;
        return Math.max(normal, Math.round(hz / 30));
      }
      calm = false;
      return normal;
    };
    const fire = ts => {
      const batch = callbacks, list = [];
      for (const cb of batch.values()) list.push(cb);
      batch.clear();
      for (const cb of list) cb(ts);
    };
    const pump = () => {
      if (raf) return;
      raf = nativeRaf(ts => {
        raf = 0;
        if (!winStart || ts < winStart) { winStart = ts; winTicks = 0; }
        winTicks++;
        const span = ts - winStart;
        if (span >= 500) {
          const measured = winTicks * 1000 / span;
          if (measured >= 20 && measured <= 1000) hz = measured;
          winStart = ts; winTicks = 0;
        }
        const p = pace();
        if (calm) {
          if (!timer) timer = setTimeout(calmTick, calmDelay(p));
          return;
        }
        if (++sinceRun < p) { pump(); return; }
        sinceRun = 0;
        fire(ts);
        if (callbacks.size && !raf) pump();
      });
    };
    const calmTick = () => {
      timer = 0;
      const p = pace();
      if (calm) {
        fire(performance.now());
        if (calm && callbacks.size && !timer && !raf) timer = setTimeout(calmTick, calmDelay(p));
        return;
      }
      sinceRun = 1e9; // became active again: present on the next vsync
      pump();
    };
    hot = ms => {
      hotUntil = Math.max(hotUntil, performance.now() + ms);
      if (calm) {
        calm = false;
        if (timer) { clearTimeout(timer); timer = 0; }
        sinceRun = 1e9;
        pump();
      }
    };
    window.requestAnimationFrame = cb => {
      const id = ++ids;
      callbacks.set(id, cb);
      if (!raf && !timer && !calm) pump();
      return id;
    };
    window.cancelAnimationFrame = id => { callbacks.delete(id); };
  }
  let areas=[], pulse=0, petX=NaN, petY=NaN, petS=NaN, ballX=NaN, ballY=NaN;
  // The physics model stores ground depth, while the host uses screen pixels.
  function translateBall(dx,dy) {
    const b=oA.b, dz=dy/VA;
    b.x+=dx; b.z+=dz;
    for(const p of b.tail){p.x+=dx;p.z+=dz;}
  }
  function releaseBall() {
    mq();
    if(YA)uq({pointerId:YA.id,type:"blur"});
    _A=null; EA=false; pulse=0;
  }
  function placeBall(x,yPx,flash) {
    releaseBall();
    o=true; y(); // rebuild the thread and zero height, velocity and spin motion
    const center=oA.center();
    translateBall(x/devicePixelRatio-center.x,yPx/devicePixelRatio-center.y);
    if(flash)pulse=performance.now()+1400;
  }
  // Keep a free ball in the union of the work areas. Don't bounce it off a
  // shared monitor edge, and let the pointer carry it across gaps.
  Host.containBall=()=>{
    if(!Host.yarn || !areas.length || YA?.on)return;
    const b=oA.b, ratio=devicePixelRatio, pad=(b.r+5)*ratio;
    const x=b.x*ratio, floor=(b.z*VA-b.r*z)*ratio;
    const inside=(u,v)=>areas.some(([l,t,r,d])=>u>=l && u<=r && v>=t && v<=d);
    if(inside(x-pad,floor-pad)&&inside(x+pad,floor-pad)&&
       inside(x-pad,floor+pad)&&inside(x+pad,floor+pad))return;
    let dx=0,dy=0,best=Infinity;
    for(const [l,t,r,d] of areas) {
      const u=aq(x,l+pad,r-pad)-x, v=aq(floor,t+pad,d-pad)-floor;
      const dist=u*u+v*v;
      if(dist<best){best=dist;dx=u;dy=v;}
    }
    translateBall(dx/ratio,dy/ratio);
    if(dx*b.vx<0)b.vx*=-.72;
    if(dy*b.vz<0)b.vz*=-.72;
  };
  function highlight(center,now) {
    const phase=(1-(pulse-now)/1400)*2, f=phase%1;
    const r=oA.b.r+9+f*32, {x,y}=center;
    iq.save();iq.globalAlpha=1-f;
    iq.beginPath();iq.arc(x,y,r,0,2*Math.PI);
    iq.lineWidth=5;iq.strokeStyle="#fff";iq.stroke();
    iq.lineWidth=2.5;iq.strokeStyle="#e39d12";iq.stroke();iq.restore();
    t.push([x-r-5,y-r-5,x+r+5,y+r+5]);
  }
  // Settings applied by the host also dispatch clicks; never echo partial state.
  let applyingSettings = false;
  const postSettings = () => !applyingSettings && emit("settings " + CatRig.coat + " " + (UA("sound").getAttribute("aria-pressed")==="true"?1:0));
  for (const id of ["cats","sound"]) UA(id).addEventListener("click", postSettings);

  // Draw the same pose to an actual Windows cursor only over shell flyouts.
  // Its hotspot stays on the hardware pointer even when the pet lags behind.
  const sprite=document.createElement("canvas");
  let nextFrame=0;
  function cursorFrame(now,pet) {
    if(!pet||now<nextFrame)return;
    nextFrame=now+(pet.state==="sleep"?80:40);
    const ratio=devicePixelRatio;
    const scale=Math.min(pet.scale*ratio,1.4);
    const side=Math.min(256,Math.max(128,Math.ceil(192*scale/8)*8));
    if(sprite.width!==side)sprite.width=sprite.height=side;
    const ctx=sprite.getContext("2d");
    const px=side/2,py=side*3/4;
    const margin=side*.18;
    const dx=aq((pet.x-pet.hotspot.x)*ratio,
      Math.max(-side*.15,margin-pet.hotspot.x*ratio),
      Math.min(side*.15,(fA-pet.hotspot.x)*ratio-margin));
    const dy=aq((pet.y-pet.hotspot.y)*ratio,-side*.08,side*.1);
    ctx.clearRect(0,0,side,side);
    CatRig.draw(ctx,pet.pose,{x:px+dx,y:py+dy,scale,view:[0,0,side,side]});
    ctx.beginPath();ctx.arc(px,py,Math.max(3,ratio*2.6),0,2*Math.PI);
    ctx.fillStyle="#191919";ctx.fill();
    ctx.strokeStyle="#ffffff";ctx.lineWidth=1.4;ctx.stroke();
    emit("cursor "+sprite.toDataURL("image/png").split(",")[1]);
  }
  Host.frame = () => {
    const now = performance.now();
    // Keep the full rate only while something visibly changes on screen:
    // intro/loading animation, the pet being placed or easing to a stop, and
    // the yarn ball rolling or being dragged.
    if (l.on || xq > 0) hot(200);
    if (ZA) {
      if (Math.abs(ZA.x - petX) > 0.01 || Math.abs(ZA.y - petY) > 0.01 || ZA.scale !== petS) hot(140);
      petX = ZA.x; petY = ZA.y; petS = ZA.scale;
    } else petX = petY = petS = NaN;
    const center = oA.center(), ratio = devicePixelRatio;
    if (Host.yarn && nA) {
      if (Math.abs(center.x - ballX) > 0.01 || Math.abs(center.y - ballY) > 0.01) hot(140);
      ballX = center.x; ballY = center.y;
    } else ballX = ballY = NaN;
    if(Host.panel)cursorFrame(now,ZA);
    else if(Host.aim && ZA){
      const {x,y}=ZA.hotspot;
      iq.save();iq.beginPath();iq.arc(x,y,3,0,2*Math.PI);
      iq.fillStyle="#191919";iq.fill();iq.strokeStyle="#fff";iq.lineWidth=1.4; iq.stroke();iq.restore();
      t.push([x-6,y-6,x+6,y+6]);
    }
    if (now - heartbeat > 450) {
      heartbeat = now;
      emit("alive " + lq + " " + +nA + " " + devicePixelRatio + " " + innerWidth + " " + innerHeight);
    }
    if(Host.yarn && now<pulse)highlight(center,now);
    const pixels = n => Math.round(n * ratio);
    const ball = !Host.yarn || !nA ? "-" : [
      pixels(center.x), pixels(center.y), pixels(oA.b.r),
      ...oA.b.tail.filter((p,i) => !(i%2)).flatMap(p=>[pixels(p.x),pixels(p.z*VA)])
    ].join(" ");
    if (ball !== lastBall) {lastBall = ball; emit("ball " + ball);}
  };
  function handle(raw) {
    const [cmd, arg, val, btn, buttons, ctrl] = raw.split(" ");
    hot(cmd==="move"||cmd==="down"||cmd==="up"||cmd==="cancel"||cmd==="wheel" ? 320 : 1600);
    switch(cmd) {
      case "move": case "down": case "up": case "cancel":
        document.body.dispatchEvent(new PointerEvent("pointer"+cmd, {
          pointerId:1, pointerType:"mouse",isPrimary:true,bubbles:true,cancelable:true,
          clientX:Number(arg)/devicePixelRatio, clientY:Number(val)/devicePixelRatio,
          button:Number(btn), buttons:Number(buttons), ctrlKey:ctrl==="1"
        }));
        break;
      case "aim": Host.aim=arg==="1";break;
      case "panel": Host.panel=arg==="1";nextFrame=0;break;
      case "wheel": cA.scroll(+arg,+val,performance.now()); break;
      case "busy":
        Host.busy = arg==="1";
        if(!l.on&&!xq)cA.setLoading(Host.busy);
        break;
      case "volume":
        M.mute = +arg<0;
        M.level = Math.max(0,+arg);
        _(M.level); hA(); cA.meow(+val);
        break;
      case "settings":
        applyingSettings = true;
        if (Object.prototype.hasOwnProperty.call(CatRig.COATS,arg) && CatRig.coat!==arg)
          document.querySelector('[data-coat="'+arg+'"]').click();
        if ((UA("sound").getAttribute("aria-pressed")==="true") !== (val==="1")) UA("sound").click();
        applyingSettings = false;
        MV.enable();
        break;
      case "size": Host.scale=+arg/100; y(); break;
      case "areas": {
        const values=raw.split(" ").slice(1).map(Number);
        areas=[];
        for(let i=0;i+3<values.length;i+=4)areas.push(values.slice(i,i+4));
        break;
      }
      case "syncBall": lastBall=""; break;
      case "yarn":
        Host.yarn=arg==="1";lastBall="";
        if(!Host.yarn)releaseBall();
        else if(val==="reset")placeBall(+btn,+buttons,ctrl==="1");
        break;
      case "action": lV(arg); break;
      case "view": J(wV[arg] || ["play",false]); break;
      case "resume":
        Host.busy=false; cA.setLoading(!!xq); lastBall=""; heartbeat=0; MV.enable();
        break;
    }
  }
  if(window.webkit?.messageHandlers?.cat) Host.receive=handle;
  window.chrome?.webview?.addEventListener("message", e=>handle(e.data));
  if(Host.test) {
    window.testApi={handle,audio:MV.audio,controller:cA,ball:oA,actions:PA,clips:Kq, rig:CatRig,
      state:()=>({name:lq,attached:nA,drag:!!YA?.on,scene:HA,pose:ZA,player:eA})};
  }
  emit("ready");
  if(Host.desktop)requestAnimationFrame(()=>{
    for(const badge of UA("cats").querySelectorAll("[data-coat]"))
      emit("badge "+badge.dataset.coat+" "+badge.querySelector("canvas").toDataURL().split(",")[1]);
  });
}
