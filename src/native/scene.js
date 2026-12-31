// Cat Cursor by Bitan Paul, https://cat-cursor-xi.vercel.app/
// Local inputs and canvas dispatch for the original controller and yarn physics.
// A separate closure per Engine keeps controls, contacts and clocks isolated.
(function (buffer, canvas) {
  "use strict";
  const { CatRig, CatClips, CatController } = createRig(canvas);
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
    _A = null,
    Sq = null,
    EA = false,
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
  const collide = function (A, e) {
    const a = A.scale,
      c = oA.b,
      h = A.pose.root.yaw,
      p = A.y / VA,
      T = A.x + Math.sin(h) * 6 * a,
      R = p + Math.cos(h) * 6 * a,
      iA = _A ? (A.x - _A.x) / e : 0,
      W = _A ? (p - _A.z) / e : 0;
    if (((_A = { x: A.x, z: p }), c.y > c.r * 1.5)) return;
    const b = c.x - T,
      qA = c.z - R,
      i = Math.hypot(b, qA) || 1,
      I = 13 * a + c.r;
    if (i >= I) return;
    const E = b / i,
      S = qA / i,
      U = (iA - c.vx) * E + (W - c.vz) * S;
    ((c.x += E * (I - i)), (c.z += S * (I - i)), U > 0 && oA.push(E * U * 1.12, S * U * 1.12, U > 500 ? 90 : 0));
  };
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
  function nearYarn(x, y, aim = false) {
    const center = oA.center(),
      ball = oA.b;
    const distance = Math.hypot(x - center.x, y - center.y);
    if (aim) return distance < ball.r + 34;
    return (
      (Math.hypot(ball.vx, ball.vz) > 25 && distance < ball.r + 130) ||
      distance < ball.r + 14 ||
      ball.tail.some((p) => Math.hypot(x - p.x, y - p.z * VA) < 12)
    );
  }
  function grab() {
    const radius = oA.b.r;
    return cA.grab({ height: (radius * 1.45) / tV(), dy: radius * z });
  }
  function grip() {
    if (!YA || YA.on) return;
    if (grab()) YA.on = true;
    else YA = null;
  }
  function startDemo() {
    if (Sq || YA?.on) return;
    const center = oA.center();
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
      const center = oA.center();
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
      oA.b.vx = oA.b.vz = 0;
    }
    if (SA) cA.pointerMove(SA.x, SA.y, now);
  }
  function release(clicked) {
    const gesture = YA,
      ball = oA.b;
    YA = null;
    if (gesture.on) {
      cA.drop();
      const speed = Math.hypot(ball.vx, ball.vz);
      const factor = speed < 60 ? 0 : Math.min(1, 1100 / speed);
      ball.vx *= factor;
      ball.vz *= factor;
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
    ZA = YA = _A = Sq = null;
    EA = false;
    xq = 0;
    cA = CatController.create({ x, y, scale: tV() });
    cA.setBounds(fA, height);
    cA.pointerMove(x, y, now);
    const oA = (() => {
        const A = {
            x: 0,
            z: 0,
            y: 0,
            vx: 0,
            vz: 0,
            vy: 0,
            r: 20,
            tail: [],
            m: [0.8, 0.36, 0.48, -0.6, 0.48, 0.64, 0, -0.8, 0.6],
          },
          e = { x0: 0, x1: 1, z0: 0, z1: 1 };
        let a = !1;
        const c = [];
        for (let E = 0; E < 3; E++)
          for (const S of [1, -1])
            for (let U = -2; U <= 2; U++) {
              const m = (E + 1) % 3,
                D = U * 0.27,
                u = Math.sqrt(1 - D * D),
                k = [];
              for (let f = -9; f <= 9; f++) {
                const v = (f / 9) * 0.86,
                  BA = [0, 0, 0];
                ((BA[m] = D),
                  (BA[E] = S * u * Math.cos(v)),
                  (BA[3 - E - m] = u * Math.sin(v)),
                  Math.abs(BA[E]) >= Math.max(Math.abs(BA[m]), Math.abs(BA[3 - E - m])) - 0.03 && k.push(BA));
              }
              k.length > 1 && c.push(k);
            }
        function h(E, S, U, m, D, u) {
          ((A.r = 17 * D), u && ((a = !1), (A.tail = []), (A.vx = A.vz = A.vy = A.y = 0)));
          const k = A.r + 8;
          if (
            ((e.x0 = E + k),
            (e.x1 = E + S - k - A.r * 0.4),
            (e.z0 = (U + k * 1.2) / VA),
            (e.z1 = (m - A.r * 0.6) / VA),
            !a)
          ) {
            ((a = !0),
              (A.x = E + S * (S < 560 ? 0.8 : 0.74)),
              (A.z = (U + (m - U) * (S < 560 ? 0.88 : 0.78)) / VA));
            for (let f = 0; f < 15; f++)
              A.tail.push({
                x: A.x + A.r * 0.2 + f * A.r * 0.2,
                z: A.z + A.r * 0.5 + Math.sin(f * 0.62) * A.r * 0.42,
              });
          }
          ((A.x = aq(A.x, e.x0, e.x1)), (A.z = aq(A.z, e.z0, e.z1)));
        }
        function p(E, S) {
          const U = Math.hypot(E, S);
          if (U < 1e-4) return;
          const m = U / A.r,
            D = S / U,
            u = -E / U,
            k = Math.cos(m),
            f = Math.sin(m),
            v = 1 - k,
            BA = [v * D * D + k, -f * u, v * D * u, f * u, k, -f * D, v * D * u, f * D, v * u * u + k],
            uA = A.m,
            AA = [];
          for (let N = 0; N < 3; N++)
            for (let O = 0; O < 3; O++)
              AA.push(BA[N * 3] * uA[O] + BA[N * 3 + 1] * uA[3 + O] + BA[N * 3 + 2] * uA[6 + O]);
          A.m = AA;
        }
        function T(E, S, U) {
          ((A.vx += E), (A.vz += S), (A.vy = Math.max(A.vy, U || 0)));
          const m = Math.hypot(A.vx, A.vz),
            D = 1500;
          m > D && ((A.vx *= D / m), (A.vz *= D / m));
        }
        function R(E, S, U) {
          const m = E - A.x,
            D = S - A.z,
            u = 1 - Math.exp(-U / 0.06),
            k = 1 / Math.max(U, 0.004);
          ((A.x = E),
            (A.z = S),
            (A.y = A.vy = 0),
            p(m, D),
            (A.vx += (m * k - A.vx) * u),
            (A.vz += (D * k - A.vz) * u));
        }
        function iA(E, S) {
          const U = S ? 0 : Math.hypot(A.vx, A.vz),
            m = 1 - Math.exp(-E / 0.09);
          if (!S)
            for (const [f, v, BA] of [
              ["x", e.x0, e.x1],
              ["z", e.z0, e.z1],
            ]) {
              const uA = A[f] < v ? v - A[f] : A[f] > BA ? BA - A[f] : 0;
              uA && ((A[f] += Math.abs(uA) < 0.5 ? uA : uA * m), (A["v" + f] = 0));
            }
          if (U > 0) {
            const f = Math.max(0, U * Math.exp(-1.05 * E) - 46 * E),
              v = f / U;
            ((A.vx *= v), (A.vz *= v));
            const BA = A.vx * E,
              uA = A.vz * E;
            ((A.x += BA),
              (A.z += uA),
              p(BA, uA),
              A.x < e.x0 && A.vx < 0 && ((A.x = e.x0), (A.vx = Math.abs(A.vx) * 0.72)),
              A.x > e.x1 && A.vx > 0 && ((A.x = e.x1), (A.vx = -Math.abs(A.vx) * 0.72)),
              A.z < e.z0 && A.vz < 0 && ((A.z = e.z0), (A.vz = Math.abs(A.vz) * 0.72)),
              A.z > e.z1 && A.vz > 0 && ((A.z = e.z1), (A.vz = -Math.abs(A.vz) * 0.72)));
          }
          (A.y > 0 || A.vy > 0) &&
            ((A.vy -= 1500 * E),
            (A.y += A.vy * E),
            A.y <= 0 && ((A.y = 0), (A.vy = A.vy < -90 ? -A.vy * 0.42 : 0)));
          let D = A.x,
            u = A.z,
            k = A.r * 0.55;
          for (let f = 0; f < A.tail.length; f++) {
            const v = A.tail[f],
              BA = v.x - D,
              uA = v.z - u,
              AA = Math.hypot(BA, uA) || 1;
            if (AA > k) {
              const N = BA / AA,
                O = uA / AA,
                H = Math.min(AA - k, k) * 0.5 * Math.sin(f * 0.75);
              ((v.x = D + N * k - O * H), (v.z = u + O * k + N * H));
            }
            ((D = v.x), (u = v.z), (k = A.r * 0.24));
          }
        }
        function W(E, S) {
          (E.beginPath(), E.moveTo(S[0].x, S[0].y));
          for (let m = 1; m < S.length - 1; m++)
            E.quadraticCurveTo(S[m].x, S[m].y, (S[m].x + S[m + 1].x) / 2, (S[m].y + S[m + 1].y) / 2);
          const U = S[S.length - 1];
          E.lineTo(U.x, U.y);
        }
        const b = () => ({ x: A.x, y: A.z * VA - (A.y + A.r) * z });
        function qA(E) {
          const S = A.r,
            U = A.x + S * 0.5 + A.y * 0.34,
            m = A.z * VA + S * 0.1 + A.y * 0.08;
          E.fillStyle = "rgba(0,0,0,.03)";
          for (let D = 0; D < 6; D++) {
            const u = S * (1.22 - D * 0.12);
            (E.beginPath(), E.ellipse(U, m, u, u * VA), E.fill());
          }
        }
        function drawYarn() {
          const E = canvas,
            S = A.r,
            U = b();
          (E.save(), (E.lineCap = E.lineJoin = "round"), qA(E));
          const m = [{ x: A.x, y: A.z * VA - 2 }].concat(A.tail.map((u) => ({ x: u.x, y: u.z * VA - 1.5 })));
          (W(E, m),
            (E.strokeStyle = "#F6F6F3"),
            (E.lineWidth = S * 0.135 + 5),
            E.stroke(),
            E.beginPath(),
            E.arc(U.x, U.y, S + 3.4, 0, B),
            (E.fillStyle = "#F6F6F3"),
            E.fill(),
            W(E, m),
            (E.strokeStyle = "#E9B53A"),
            (E.lineWidth = S * 0.135),
            E.stroke(),
            E.beginPath(),
            E.arc(U.x, U.y, S, 0, B),
            (E.fillStyle = "#E9B53A"),
            E.fill(),
            E.clip(),
            (E.strokeStyle = "#B98717"),
            (E.lineWidth = Math.max(1.3, S * 0.085)),
            E.beginPath());
          const D = A.m;
          for (const u of c) {
            let k = !1;
            for (const f of u) {
              const v = D[0] * f[0] + D[1] * f[1] + D[2] * f[2],
                BA = D[3] * f[0] + D[4] * f[1] + D[5] * f[2],
                uA = D[6] * f[0] + D[7] * f[1] + D[8] * f[2];
              if (uA * z + BA * VA < 0) {
                k = !1;
                continue;
              }
              const AA = U.x + v * S,
                N = U.y + (uA * VA - BA * z) * S;
              (k ? E.lineTo(AA, N) : E.moveTo(AA, N), (k = !0));
            }
          }
          (E.stroke(), E.restore());
        }
        return { b: A, bounds: h, push: T, step: iA, carry: R, center: b, drawYarn };
      })(),
      GA = [];
    cA.on("hit", ({ side: A, x: e, y: a }) => {
      const c = tV(),
        h = oA.b,
        p = ZA ? ZA.pose.root.yaw : rA;
      GA.push({ x: e, y: a, t: 0, s: A === "both" ? c * 1.4 : c });
      const T = h.x - e,
        R = h.z - a / VA,
        iA = Math.hypot(T, R);
      if (!yarn || (iA > h.r + 26 * c && Math.hypot(T, oA.center().y - a) > h.r)) return;
      const W = A === "both" ? 0 : A === "left" ? -0.22 : 0.22,
        b = p + W,
        qA = iA > 4 ? 0.45 / iA : 0;
      let i = Math.sin(b) + T * qA,
        I = Math.cos(b) + R * qA;
      const E = Math.hypot(i, I) || 1,
        S = (760 + 160 * c) * (A === "both" ? 1.4 : 1);
      ((h.vx *= 0.2), (h.vz *= 0.2), oA.push((i / E) * S, (I / E) * S, 210));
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
    return { toy: oA, ripples: GA };
  }
  let oA, GA;
  function layout(fresh) {
    cA.setBounds(fA, height);
    cA.setScale(tV());
    oA.bounds(0, fA, 0, height, toySize(), fresh);
  }
  function translate(dx, dy) {
    const ball = oA.b;
    ball.x += dx;
    ball.z += dy / VA;
    for (const p of ball.tail) {
      p.x += dx;
      p.z += dy / VA;
    }
  }
  function drop() {
    stopDemo();
    if (YA) release(false);
    _A = null;
    EA = false;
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
    if (!button && !ctrl && yarn && nearYarn(x, y)) {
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
      const R = YA && YA.on,
        iA = oA.b;
      if (R) {
        YA.t += A;
        const W = c.grip ? c.grip.g : 0,
          b = c.hotspot.x,
          qA = c.hotspot.y + iA.r * z,
          i = Math.max(1 - Math.exp(-A / 0.035), Math.min(1, YA.t / 0.3)),
          I = c.pose.root.yaw,
          E = c.grip ? c.grip.x + Math.sin(I) * iA.r * 0.85 : 0,
          S = c.grip ? c.grip.y + Math.cos(I) * iA.r * 0.85 * VA : 0,
          U = b + (E - b) * W,
          m = qA + (S - qA) * W;
        (oA.carry(iA.x + (U - iA.x) * i, iA.z + (m / VA - iA.z) * i, A), (_A = null));
      } else !(SA && !Sq && nearYarn(SA.x, SA.y, true)) ? collide(c, A) : (_A = null);
      ((EA =
        (R && !!c.grip) ||
        (EA && !!c.grip) ||
        (EA && Math.hypot(iA.x - c.x, iA.z - c.y / VA) < 30 * c.scale + iA.r)),
        oA.step(A, !!(YA && YA.on)));
    }
    for (let i = GA.length - 1; i >= 0; --i) if ((GA[i].t += A) >= 0.5) GA.splice(i, 1);
  }
  function publish() {
    const b = oA.b,
      center = oA.center();
    if (ZA) {
      out[0] = ZA.x * dpi;
      out[1] = ZA.y * dpi;
      out[2] = ZA.scale * dpi;
      out[3] = ZA.pose.root.yaw;
      out[4] = animations.indexOf(ZA.state);
      out[11] = ZA.grip?.g || 0;
    }
    out[5] = center.x * dpi;
    out[6] = center.y * dpi;
    out[7] = b.r * dpi;
    out[8] = !!(EA || !ZA || b.z * VA <= ZA.y);
    out[9] = b.tail.length;
    out[10] = !!YA;
    out[13] = yarn && (Math.hypot(b.vx, b.vz) > 0.01 || b.y > 0 || b.vy !== 0 || !!Sq);
    out[14] = b.z * VA * dpi - b.r * z * dpi;
    out[15] = b.y * dpi;
    out[16] = GA.length;
    for (let i = 0; i < b.tail.length; i++) {
      out[17 + 2 * i] = b.tail[i].x * dpi;
      out[18 + 2 * i] = b.tail[i].z * VA * dpi;
    }
  }
  return function dispatch(op, a, b, c, d, e, f) {
    switch (op) {
      case 0: {
        const init = reset(a / dpi, b / dpi);
        oA = init.toy;
        GA = init.ripples;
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
        const p = oA.center();
        translate(a / dpi - p.x, b / dpi - p.y);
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
        translate(a / dpi, b / dpi);
        if (a * oA.b.vx < 0) oA.b.vx *= -0.72;
        if (b * oA.b.vz < 0) oA.b.vz *= -0.72;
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
        const p = oA.center();
        canvas.scale(dpi, dpi);
        canvas.translate(a / dpi - p.x, b / dpi - p.y);
        oA.drawYarn();
        if (c > 0) {
          const phase = ((1.4 - c) / 0.7) % 1;
          const r = oA.b.r + 9 + 32 * phase;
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
