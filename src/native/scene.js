// Cat Cursor by Bitan Paul, https://cat-cursor-xi.vercel.app/
// Local inputs and canvas dispatch for the controller and native yarn simulation.
// A separate closure per Engine keeps controls, contacts and clocks isolated.
(function (buffer, canvas, motion) {
  "use strict";
  const { CatRig, CatClips, CatController } = createRig(canvas, motion);
  const out = new Float64Array(buffer);
  const B = 2 * Math.PI,
    VA = Math.sin(CatRig.ELEVATION),
    z = Math.cos(CatRig.ELEVATION);
  const rA = -Math.PI / 4,
    aq = (x, a, b) => Math.max(a, Math.min(b, x));
  const coats = Object.keys(CatRig.COATS),
    animations = Object.keys(CatClips.clips);
  const actions = ["move", "left", "right", "both", "drag", "load", "scroll", "meow", "gentle", "hard", "rest"];
  let now = 0,
    dpi = 1,
    size = 1,
    fA = 1920,
    height = 1080,
    yarn = true,
    loading = false;
  // 17 scene values, 15 projected yarn points, then the clip catalog.
  if (47 + animations.length * 2 !== out.length) throw Error("Clip catalog mismatch");
  animations.forEach((name, i) => {
    const clip = CatClips.clips[name];
    out[47 + 2 * i] = clip.frames;
    out[48 + 2 * i] = clip.duration;
  });
  const tV = () => size * (Math.min(fA, height) < 560 ? 1.3 : 1.16) * (CatRig.ANIMALS[CatRig.animal].scale || 1);
  const toySize = () => size * (Math.min(fA, height) < 560 ? 1.2 : 1.15);
  let cA,
    SA = null,
    ZA = null,
    YA = null,
    Sq = null,
    xq = 0;
  let previousVoice = 0,
    lastCall = -1e6,
    repeat = null;
  const voices = {
    cat: { loud: ["meow1", "meow2", "meow3", "meow4"], soft: ["mew1", "mew2"], happy: "purr", sleep: "sleep" },
    dog: {
      loud: ["bark1", "bark2", "bark3", "bark4"],
      soft: ["boof1", "boof2"],
      happy: "pant",
      sleep: "dogsleep",
      again: 0.36,
    },
    hamster: {
      loud: ["squeak1", "squeak2", "squeak3", "squeak4"],
      soft: ["peep1", "peep2"],
      happy: "nibble",
      sleep: "hamsleep",
      again: 0.3,
    },
    pug: {
      loud: ["arf1", "arf2", "arf3"],
      soft: ["boof1", "boof2"],
      happy: "pant",
      sleep: "dogsleep",
      again: 0.36,
    },
    dachshund: {
      loud: ["ruff1", "ruff2", "ruff3"],
      soft: ["boof1", "boof2"],
      happy: "pant",
      sleep: "dogsleep",
      again: 0.36,
    },
    rabbit: {
      loud: ["thump1", "thump2", "thump3"],
      soft: ["thumplow1", "thumplow2"],
      happy: "munch",
      sleep: "rabbitsleep",
      wait: 0.1,
      again: 0.36,
    },
  };
  const centerOfBall = () => ({ x: motion.ballX(), y: motion.ballY() });
  function action(name) {
    if (name === "load") {
      stopDemo();
      xq = xq > 0 ? 0 : 4;
      cA.setLoading(xq > 0);
      return;
    }
    if (xq > 0) {
      xq = 0;
      cA.setLoading(false);
    }
    if (name === "drag") {
      startDemo();
      return;
    }
    stopDemo();
    cA.trigger(
      {
        move: "walk",
        left: "pawLeft",
        right: "pawRight",
        both: "pawBoth",
        gentle: "purr360",
        hard: "spinFall",
        scroll: "roll",
        meow: "meow",
        rest: "lieDown",
      }[name],
    );
  }
  function grab() {
    const radius = motion.ballSize();
    return cA.grab({ height: (radius * 1.45) / tV(), dy: radius * z });
  }
  function grip() {
    if (!YA || YA.on) return;
    if (grab()) YA.on = true;
    else YA = null;
  }
  function startDemo() {
    if (Sq || YA?.on) return;
    const center = centerOfBall();
    Sq = {
      t: 0,
      wait: 0,
      x: center.x,
      y: center.y,
      dir: center.x > fA / 2 ? -1 : 1,
      w: Math.min(300, fA * 0.5),
      h: Math.min(110, center.y * 0.4),
    };
    cA.pointerMove(center.x, center.y, now);
  }
  function advanceDemo(pose, dt) {
    const demo = Sq;
    if (!YA) {
      const center = centerOfBall();
      demo.wait += dt;
      demo.x = center.x;
      demo.y = center.y;
      cA.pointerMove(center.x, center.y, now);
      if (pose.away > 40 && demo.wait < 2.5) return;
      if (!grab()) {
        stopDemo();
        return;
      }
      YA = { id: -1, on: true, t: 0 };
    }
    demo.t += dt;
    const h = aq((demo.t - 0.35) / 2.9, 0, 1),
      phase = h * h * (3 - 2 * h) * B;
    cA.pointerMove(
      demo.x + (demo.dir * demo.w * (1 - Math.cos(phase))) / 2,
      demo.y - (demo.h * (1 - Math.cos(phase))) / 2 - demo.h * 0.35 * Math.sin(phase),
      now,
    );
    if (demo.t > 3.6) stopDemo();
  }
  function stopDemo() {
    if (!Sq) return;
    Sq = null;
    if (YA?.id === -1) {
      YA = null;
      cA.drop();
      motion.ballRelease(1);
    }
    if (SA) cA.pointerMove(SA.x, SA.y, now);
  }
  function release(clicked) {
    const gesture = YA;
    YA = null;
    if (gesture.on) {
      cA.drop();
      motion.ballRelease(0);
    } else if (clicked) cA.press("left", gesture.x, gesture.y, now);
  }
  const drawImpact = function (A) {
    const e = A.t / 0.5,
      a = 1 - Math.pow(1 - e, 3),
      c = A.s * (8 + 34 * a);
    (canvas.beginPath(),
      canvas.ellipse(A.x, A.y, c, c * VA),
      (canvas.fillStyle = `rgba(0,0,0,${0.07 * (1 - e)})`),
      canvas.fill(),
      (canvas.lineWidth = 2.5 * (1 - e) + 0.5),
      (canvas.strokeStyle = `rgba(246,246,243,${1 - e})`),
      canvas.stroke());
  };

  function sound(name) {
    if (name) nextSound = name;
  }
  let nextSound = "";
  function voice() {
    return voices[CatRig.animal] || voices.cat;
  }
  function reset(x, y) {
    SA = { x, y };
    ZA = YA = Sq = null;
    xq = 0;
    cA = CatController.create({ x, y, scale: tV() });
    cA.setBounds(fA, height);
    cA.pointerMove(x, y, now);
    motion.ballReset();
    GA = [];
    cA.on("hit", ({ side: A, x: e, y: a }) => {
      const c = tV(),
      p = ZA ? ZA.pose.root.yaw : rA;
      GA.push({ x: e, y: a, t: 0, s: A === "both" ? c * 1.4 : c });
      if (yarn) motion.ballHit(e, a, c, p, A === "both" ? 0 : A === "left" ? -1 : 1);
    });
    cA.on("hit", ({ side }) => {
      out[12]++;
      sound(side === "both" ? "pats" : "pat");
    });
    cA.on("state", ({ state, prev }) => {
      if (state === "stretch") sound("rub");
      else if (state === "spinFall") sound("fall");
      else if (state === "purr360") sound(voice().happy);
      else if (state === "sleep") sound(voice().sleep);
      else if (state === "roll") sound("roll");
      else if (prev === "stretch") sound("drop");
    });
    cA.on("meow", ({ loud }) => {
      if (now - lastCall < (loud > 0.5 ? 700 : 350)) return;
      lastCall = now;
      const v = voice(),
        list = loud > 0.5 ? v.loud : v.soft;
      previousVoice = (previousVoice + 1 + Math.floor(Math.random() * 2)) % list.length;
      sound(list[previousVoice]);
      repeat =
        loud > 0.5 && v.again
          ? { when: now + v.again * 1000, file: list[(previousVoice + 1) % list.length] }
          : null;
    });
  }
  let GA;
  function layout(fresh) {
    cA.setBounds(fA, height);
    cA.setScale(tV());
    motion.ballLayout(fA, height, toySize(), +fresh);
  }
  function drop() {
    stopDemo();
    if (YA) release(false);
    motion.ballDrop();
  }
  function move(x, y) {
    SA = { x, y };
    if (Sq) return;
    if (YA && !YA.on && Math.hypot(x - YA.x, y - YA.y) > 4) grip();
    cA.pointerMove(x, y, now);
  }
  function button(button, down, ctrl) {
    if (!down) {
      if (button === 0 && YA && YA.id === 1) release(true);
      return;
    }
    stopDemo();
    const { x, y } = SA;
    if (!button && !ctrl && yarn && motion.ballNear(x, y, 0)) {
      // The first 220 ms distinguish a paw strike from a grip. Movement
      // over four pixels starts the grip immediately.
      YA = { id: 1, x, y, on: false, t: 0, late: now + 220 };
    } else cA.press(button === 1 ? "both" : button === 2 || ctrl ? "right" : "left", x, y, now);
  }
  function advance(A) {
    now += A * 1000;
    if (repeat && now >= repeat.when) {
      sound(repeat.file);
      repeat = null;
    }
    if (YA && !YA.on && now >= YA.late) grip();
    if (xq > 0) xq = Math.max(0, xq - A);
    cA.setLoading(loading || xq > 0);
    const c = (ZA = cA.update(A, now));
    if (yarn) {
      Sq && advanceDemo(c, A);
      const held = YA?.on ? (YA.t += A) : -1;
      const aiming = held < 0 && SA && !Sq && motion.ballNear(SA.x, SA.y, 1);
      motion.ballStep(A, c.x, c.y, c.scale, c.pose.root.yaw, +!!c.grip,
        c.grip?.x ?? 0, c.grip?.y ?? 0, c.grip?.g ?? 0, held,
        held < 0 ? 0 : c.hotspot.x, held < 0 ? 0 : c.hotspot.y, +!!aiming);
    }
    for (let i = GA.length - 1; i >= 0; --i) if ((GA[i].t += A) >= 0.5) GA.splice(i, 1);
  }
  function publish() {
    motion.ballPublish(buffer, dpi, +yarn, +!!Sq, +!!ZA, ZA?.y ?? 0);
    if (ZA) {
      out[0] = ZA.x * dpi;
      out[1] = ZA.y * dpi;
      out[2] = ZA.scale * dpi;
      out[3] = ZA.pose.root.yaw;
      out[4] = animations.indexOf(ZA.state);
      out[11] = ZA.grip?.g || 0;
    }
    out[10] = !!YA;
    out[16] = GA.length;
  }
  return function dispatch(op, a, b, c, d, e, f) {
    switch (op) {
      case 0: {
        reset(a / dpi, b / dpi);
        layout(true);
        break;
      }
      case 1: {
        dpi = c;
        size = d;
        fA = a / dpi;
        height = b / dpi;
        if (!e && yarn && cA) drop();
        yarn = !!e;
        if (CatRig.coat !== coats[f]) {
          CatRig.coat = coats[f];
          CatClips.animal = CatRig.animal;
          repeat = null;
        }
        if (cA) layout(false);
        return;
      }
      case 2: {
        drop();
        layout(true);
        const p = centerOfBall();
        motion.ballMove(a / dpi - p.x, b / dpi - p.y, 0);
        break;
      }
      case 3:
        move(a / dpi, b / dpi);
        return;
      case 4:
        button(a, b, c);
        break;
      case 5:
        cA.scroll(0, a, now);
        return;
      case 6:
        cA.meow(a);
        return;
      case 7:
        loading = !!a;
        return;
      case 8:
        action(actions[a]);
        return;
      case 9:
        a ? cA.grab({ height: 2, dy: 0 }) : cA.drop();
        return;
      case 10: {
        // Preserve elapsed time under the original 50 ms integration limit.
        const steps = Math.ceil(a / 0.05);
        for (let i = 0; i < steps; ++i) advance(a / steps);
        break;
      }
      case 11: {
        motion.ballMove(a / dpi, b / dpi, 1);
        break;
      }
      case 12:
        if (!ZA) return;
        canvas.scale(dpi, dpi);
        canvas.translate(a / dpi - ZA.x, b / dpi - ZA.y);
        for (const impact of GA) drawImpact(impact);
        CatRig.drawPose(ZA.pose, { x: ZA.x, y: ZA.y, scale: ZA.scale, view: [0, 0, fA, height] }, dpi);
        return;
      case 14: {
        // Discrete viewing angles only apply to the frame inspector.
        const clip = CatClips.clips[animations[a]],
          yaw = (b * Math.PI) / 4;
        const phase = c / (clip.loop ? clip.frames : clip.frames - 1);
        const pose = clip.pose(phase, yaw);
        pose.root.yaw += yaw;
        CatRig.drawPose(pose, { x: e / 2, y: e * 0.75, scale: e / 192, debug: !!d, view: [0, 0, e, e] }, 1);
        return;
      }
      case 13: {
        const p = centerOfBall();
        canvas.scale(dpi, dpi);
        canvas.translate(a / dpi - p.x, b / dpi - p.y);
        canvas.yarn();
        if (c > 0) {
          const phase = ((1.4 - c) / 0.7) % 1;
          const r = motion.ballSize() + 9 + 32 * phase;
          canvas.globalAlpha = 1 - phase;
          canvas.beginPath();
          canvas.arc(p.x, p.y, r, 0, B);
          canvas.lineWidth = 5;
          canvas.strokeStyle = "#ffffff";
          canvas.stroke();
          canvas.lineWidth = 2.5;
          canvas.strokeStyle = "#e39d12";
          canvas.stroke();
        }
        return;
      }
    }
    publish();
    if (nextSound) {
      const file = nextSound;
      nextSound = "";
      return file;
    }
  };
});
