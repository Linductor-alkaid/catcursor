// Cat Cursor by Bitan Paul, https://cat-cursor-xi.vercel.app/
// Input, controller transitions and interaction queues are local to each scene.
function createRig(motion) {
  "use strict";
  const kinds = { cat: 0, dog: 1, pug: 2, dachshund: 3, hamster: 4, rabbit: 5 };
  const modules = {
    elevation: (22 * Math.PI) / 180,
    CatClips: { clips: motion.catalog(), animal: "cat", get gaitKind() { return kinds[this.animal]; } },
  };
  (function (UA) {
      const B = () => UA.CatClips,
        {
          sin: z,
          cos: rA,
          abs: qq,
          min: QA,
          max: lA,
          exp: $A,
          PI: JA,
          hypot: OA,
          sign: Gq,
          floor: Iq,
        } = Math,
        IV = () => UA.elevation,
        yq = JA * 2,
        DV = z(IV()),
        Fq = Math.pow(DV, 0.62),
        gq = (lq, _A, SA) => (lq < _A ? _A : lq > SA ? SA : lq),
        Eq = (lq, _A, SA) => ((SA = gq((SA - lq) / (_A - lq), 0, 1)), SA * SA * (3 - 2 * SA)),
        fA = (lq, _A, SA) => lq + (_A - lq) * SA,
        eq = (lq) => lq - Iq(lq),
        iq = (angle) => Math.atan2(Math.sin(angle), Math.cos(angle)),
        HA = -JA / 4,
        LA = { left: "pawLeft", right: "pawRight", both: "pawBoth" },
        pawMask = { left: 1, right: 2, both: 3 },
        gaitName = ["idle", "walk", "run"],
        wA = {
          look: 0.12,
          dash: 0.3,
          jumpPx: 150,
          walkOn: 20,
          sitAfter: 1,
          sleepAfter: 2.2,
          faceAfter: 0.5,
          wakePx: 5,
          runWakePx: 26,
          fastWake: 0.26,
          hard: { strokes: 4, within: 1, len: 55, speed: 1100, each: 420, even: 0.25 },
          soft: {
            strokes: 3,
            min: 0.45,
            within: 2.6,
            lenMin: 7,
            lenMax: 200,
            durMin: 0.06,
            dur: 0.36,
            speedMin: 40,
            speed: 1100,
            even: 0.3,
            grow: 1.5,
          },
          straight: 1.27,
          cooldown: 1.2,
          quiet: 0.35,
          roll: { rate: [1.15, 3], px: [250, 4500], quiet: 0.16, finish: 3.3, up: 0.9, demo: 1.6 },
        };
      class Wq {
        constructor() {
          this.reset();
        }
        reset() {
          ((this.S = []), (this.L = null), (this.k = null));
        }
        add(_A, SA, ZA) {
          const oA = this.L;
          if (!oA)
            return (
              (this.L = { x: _A, y: SA, t: ZA }),
              (this.k = { px: _A, py: SA, pt: ZA, ex: _A, ey: SA, et: ZA, path: 0, pathE: 0 }),
              !1
            );
          const GA = OA(_A - oA.x, SA - oA.y),
            kA = this.k;
          if (GA < 2.5) return (OA(kA.ex - kA.px, kA.ey - kA.py) < 4 && (kA.pt = ZA), !1);
          ((this.L = { x: _A, y: SA, t: ZA }), (kA.path += GA));
          const PA = kA.ex - kA.px,
            Uq = kA.ey - kA.py,
            pq = OA(PA, Uq);
          if (pq < 4) return ((kA.ex = _A), (kA.ey = SA), (kA.et = ZA), (kA.pathE = kA.path), !1);
          const Pq = ((_A - kA.ex) * PA + (SA - kA.ey) * Uq) / pq;
          return Pq >= 0
            ? ((kA.ex = _A), (kA.ey = SA), (kA.et = ZA), (kA.pathE = kA.path), !1)
            : -Pq < lA(5, 0.1 * pq)
              ? !1
              : (this.S.push({
                  len: pq,
                  dur: lA(0.004, (kA.et - kA.pt) / 1e3),
                  path: kA.pathE,
                  ux: PA / pq,
                  uy: Uq / pq,
                  t0: kA.pt,
                  t: kA.et,
                  mx: (kA.ex + kA.px) / 2,
                  my: (kA.ey + kA.py) / 2,
                }),
                this.S.length > 24 && this.S.shift(),
                (this.k = {
                  px: kA.ex,
                  py: kA.ey,
                  pt: kA.et,
                  ex: _A,
                  ey: SA,
                  et: ZA,
                  path: OA(_A - kA.ex, SA - kA.ey),
                  pathE: OA(_A - kA.ex, SA - kA.ey),
                }),
                !0);
        }
        chain(_A, SA) {
          const ZA = [];
          for (let oA = this.S.length - 1; oA >= 0; oA--) {
            const GA = this.S[oA],
              kA = ZA[ZA.length - 1];
            if (
              GA.len < _A ||
              GA.dur > SA ||
              GA.path / GA.len > wA.straight + (GA.len < 32 ? 4.5 : 1.5) / GA.len ||
              (kA && (GA.ux * kA.ux + GA.uy * kA.uy > -0.78 || kA.t0 - GA.t > 60))
            )
              break;
            ZA.push(GA);
          }
          return ZA;
        }
        read(_A) {
          const SA = wA.hard,
            ZA = wA.soft,
            oA = this.chain(ZA.lenMin, 0.6),
            GA = this.k,
            kA = oA.length && _A - oA[0].t < 420 ? oA : [],
            PA = { kind: null, n: kA.length, x: 0, y: 0, len: 0 };
          if (!kA.length) return PA;
          const Uq = kA.slice(0, 2);
          for (const Bq of Uq)
            ((PA.x += Bq.mx / Uq.length), (PA.y += Bq.my / Uq.length), (PA.len = lA(PA.len, Bq.len)));
          const pq = (Bq, $q) => Bq.reduce((xq, RA) => xq + $q(RA), 0),
            Pq = (Bq) => QA(...Bq.map(($q) => $q.len)) / lA(...Bq.map(($q) => $q.len));
          if (kA.length >= SA.strokes) {
            const Bq = kA.slice(0, SA.strokes),
              $q = pq(Bq, (RA) => RA.len),
              xq = pq(Bq, (RA) => RA.dur);
            if (
              xq <= SA.within &&
              $q / Bq.length >= SA.len &&
              $q / xq >= SA.speed &&
              Bq.every((RA) => RA.len / RA.dur >= SA.each) &&
              Pq(Bq) >= SA.even
            )
              return ((PA.kind = "hard"), PA);
          }
          const wq = kA.filter((Bq) => _A - Bq.t0 < ZA.within * 1e3 && Bq.len <= ZA.lenMax && Bq.dur >= ZA.durMin);
          if (
            wq.length >= ZA.strokes &&
            wq.length === kA.slice(0, wq.length).length &&
            wq[wq.length - 1] === kA[wq.length - 1]
          ) {
            const Bq = pq(wq, (M) => M.len),
              $q = pq(wq, (M) => M.dur),
              xq = wq.length,
              RA = (M) => pq(M, (_) => _.len) / pq(M, (_) => _.dur),
              rV = wq.slice(0, ZA.strokes),
              lV = OA(rV[0].mx - rV[rV.length - 1].mx, rV[0].my - rV[rV.length - 1].my),
              RV = lA(0.03, (GA.et - GA.pt) / 1e3),
              eV = OA(GA.ex - GA.px, GA.ey - GA.py),
              MV =
                RA(wq.slice(0, 2)) > ZA.grow * RA(wq.slice(2)) ||
                (eV > 0.6 * wq[0].len && eV / RV > (ZA.grow * 1.25 * Bq) / $q);
            (_A - wq[xq - 1].t0) / 1e3 >= ZA.min &&
              $q / xq <= ZA.dur &&
              Bq / $q >= ZA.speedMin &&
              Bq / $q < ZA.speed &&
              RA(wq.slice(0, 2)) < ZA.speed &&
              Pq(rV) >= ZA.even &&
              lV < (1.1 * Bq) / xq &&
              !MV &&
              (PA.kind = "soft");
          }
          return PA;
        }
      }
      function uV(lq) {
        const _A = Object.assign({ x: 0, y: 0, scale: 1, reducedMotion: !1, heading: HA }, lq),
          SA = motion.reset(B().gaitKind),
          ZA = B().clips,
          oA = SA.reach;
        let GA = _A.scale,
          kA = !!_A.reducedMotion,
          PA = 1 / 0,
          Uq = 1 / 0;
        const pq = { state: new Set(), hit: new Set(), meow: new Set() },
          Pq = (i, I) => {
            for (const E of [...pq[i]]) E(I);
          },
          wq = (i) => i / GA,
          Bq = (i) => i / (GA * DV),
          $q = (i) => i * GA,
          xq = (i) => i * GA * DV,
          RA = { x: _A.x, y: _A.y, t: null, hist: [], seen: !1 },
          rV = new Wq();
        let lV = 0,
          RV = null,
          eV = 0,
          MV = 0,
          M = 0,
          _ = { n: 0, kind: null },
          hA = !0,
          d = -1e9,
          DA = -1e9,
          n = -1e9,
          Y = null,
          s = !1,
          t = { x: 0, z: 0 },
          l = { x: 0, z: 0 },
          q = _A.heading,
          V = 0,
          g = _A.heading;
        const pursuit = new Float64Array(9);
        ((t.x = wq(RA.x) - oA * z(q)), (t.z = Bq(RA.y) - oA * rA(q)));
        let C = { x: wq(RA.x), z: Bq(RA.y) },
          w = null,
          Z = null,
          IA = null,
          zA = null,
          rq = 0,
          nA = "idle",
          hq = 0,
          XA = 0,
          Sq = { x: RA.x, y: RA.y },
          FA = 0,
          pA = { name: "idle", t: 0 },
          mq = !1,
          qV = 0,
          j = null,
          xA = [],
          eA = null,
          yA = "idle",
          tq = null,
          mA = null;
        const bA = { d: 0, dir: 1, rate: 0, until: -1e9, demo: -1e9 };
        let pV = null;
        const Rq = (i) => i === "spinFall" || i === "purr360",
          BV = (i) => i === "sit" || i === "lieDown" || i === "sleep";
        const kV = motion.start;
        function VV(i, I, E) {
          if (Rq(pA.name) || pA.name === "lieDown") {
            const S = motion.takeYaw();
            ((q = iq(q + S)), (g = iq(g + S)), (V = 0));
          }
          ((pA = { name: i, t: E || 0 }), kV(I));
        }
        function YV(i, I, E) {
          if (!isFinite(i) || !isFinite(I)) return;
          ((E == null || !isFinite(E)) && (E = lV), (i = gq(i, 0, PA)), (I = gq(I, 0, Uq)));
          const S = OA(i - RA.x, I - RA.y),
            U = RA.t == null ? 1e9 : E - RA.t;
          U < 0 && (E = RA.t);
          const m = S > wA.jumpPx && (U > 70 || !RA.seen);
          ((RA.x = i),
            (RA.y = I),
            (RA.t = E),
            (RA.seen = !0),
            m && (kq(), rV.reset(), (RA.hist.length = 0)),
            RA.hist.push({ x: i, y: I, t: E }),
            RA.hist.length > 400 && RA.hist.splice(0, 200),
            IA && OA(i - IA.px, I - IA.py) > 18 && (IA = null),
            !(m || IA) && rV.add(i, I, E) && nq(E));
        }
        function nq(i) {
          const I = (_ = rV.read(i));
          (I.n >= 2 && (d = i),
            I.kind &&
              (pA.name === "spinFall" ||
                mA ||
                !hA ||
                i < DA ||
                (I.kind === "soft" && (s || i < n || pA.name === "purr360")) ||
                ((Y = I.kind === "hard" ? "spinFall" : "purr360"), (hA = !1))));
        }
        function kq() {
          const i = OA(wq(RA.x) - t.x, Bq(RA.y) - t.z) - oA;
          w = { v: 0, max: gq(i / wA.dash, 500, 9e3) };
        }
        function Hq(i, I, E) {
          const S = qq(I) >= qq(i) ? +I : +i;
          !S ||
            !isFinite(S) ||
            ((bA.d += gq(S, -600, 600)),
            (bA.dir = Gq(S)),
            (bA.until = lA(bA.until, (E != null && isFinite(E) ? QA(E, lV + 100) : lV) + wA.roll.quiet * 1e3)));
        }
        function o() {
          (rV.reset(), (_ = { n: 0, kind: null }), (RA.seen = !1));
        }
        function Q(i, I, E, S) {
          if (
            (LA[i] || (i = "left"),
            isFinite(I) && isFinite(E) && I != null && E != null && YV(I, E, S),
            (IA = null),
            (zA = null),
            (XA = 0),
            (Sq.x = RA.x),
            (Sq.y = RA.y),
            (FA = 0),
            !(pA.name === "spinFall" || (mA && mA.on)))
          ) {
            if (eA) {
              (eA.push(i), eA.length > 3 && eA.shift());
              return;
            }
            if (w) {
              (y(!0), (eA = [i]));
              return;
            }
            F(i);
          }
        }
        function y(i) {
          const I = pA.name,
            E = (S) => {
              (VV("idle", S), stopGait());
            };
          I === "sit" || I === "loading" || I === "roll" || (I === "lieDown" && pA.t < SA.sitAt + 0.12)
            ? E(0.17)
            : I === "purr360"
              ? E(0.14)
              : I === "lieDown" || I === "sleep"
                ? (VV("wake", I === "sleep" ? 0.05 : 0.12), (pA.full = !i), i && !kA && (hq = 1))
                : I === "wake" && i && pA.full && (pA.t > SA.riseAt ? E(0.16) : (pA.full = !1));
        }
        function F(i) {
          if (
            (pA.name === "purr360" && VV("idle", 0.12),
            (BV(pA.name) || pA.name === "wake" || pA.name === "loading" || pA.name === "roll") &&
              (VV("idle", 0.13), stopGait()),
            !j)
          ) {
            ((j = { side: i, t: 0, hit: !1 }), (xA = []));
            return;
          }
          xA.length < 3 ? xA.push(i) : (xA[2] = i);
        }
        function J(i) {
          if (pA.name === "spinFall") return;
          if (
            ((i = i == null || !isFinite(i) ? 1 : gq(+i, 0, 1)),
            (XA = 0),
            (FA = 0),
            (Sq.x = RA.x),
            (Sq.y = RA.y),
            Pq("meow", { loud: i }),
            (pA.name === "lieDown" || pA.name === "sleep" || pA.name === "wake") &&
              (VV("idle", 0.16), stopGait()),
            !tq)
          ) {
            tq = { t: 0, clock: 0, loud: i, to: i };
            return;
          }
          tq.to = i;
          tq.t = motion.retrigger(tq.t);
        }
        function G(i) {
          if (pA.name === "spinFall") return !1;
          ((i = i || {}),
            (IA = null),
            (Z = null),
            (zA = null),
            (eA = null),
            (j = null),
            (xA = []),
            (FA = 0),
            pA.name !== "idle" && (VV("idle", 0.16), stopGait()));
          const I = mA;
          return (
            (mA = {
              on: !0,
              g: I ? I.g : 0,
              h: i.height || 0,
              dy: i.dy || 0,
              off: I ? I.off : 0,
              t: I ? I.t : 0,
              until: i.until || 1 / 0,
              x: 0,
              z: 0,
              c: 0,
              s: 0,
            }),
            !0
          );
        }
        function X() {
          mA && (mA.on = !1);
        }
        function A(i) {
          if ((mA && mA.until < 1 / 0 && X(), !ZA[i])) return;
          ((IA = null), (w = null), (Z = null), (zA = null));
          const I = () => {
              ((XA = 0), (Sq.x = RA.x), (Sq.y = RA.y), (FA = 24));
            },
            E = Object.keys(LA).find((S) => LA[S] === i);
          if (E) {
            pA.name !== "spinFall" && (F(E), (XA = 0));
            return;
          }
          if (((j = null), (xA = []), (eA = null), Rq(i))) {
            ((Y = i), (hA = !1), I());
            return;
          }
          if (i === "meow") {
            J(1);
            return;
          }
          if (i === "stretch") {
            (I(), G({ until: lV + 2400 }));
            return;
          }
          if (i === "roll") {
            ((bA.dir = 1), (bA.rate = 1800), (bA.demo = lV + wA.roll.demo * 1e3), (bA.until = bA.demo), I());
            return;
          }
          if (i === "loading") {
            ((qV = lV + 4e3), I());
            return;
          }
          if (i === "walk" || i === "run") {
            const S = i === "run" && !kA,
              U = S ? 135 : 46,
              m = S ? 340 : 105,
              D = isFinite(PA) ? wq(PA / 2) - t.x : 1,
              u = isFinite(Uq) ? Bq(Uq / 2) - t.z : 0,
              k = D * rA(q) - u * z(q) >= 0 ? 1 : -1;
            if ((y(!0), pA.name === "spinFall")) return;
            ((IA = { t: 0, dur: (yq * U) / m, r: U, s: k, yaw: q, x: wq(RA.x), z: Bq(RA.y), px: RA.x, py: RA.y }),
              I());
            return;
          }
          if ((I(), BV(i))) {
            if (qq(iq(c() - q)) > 0.05 || pA.name === "spinFall") {
              const restart = pA.name !== "idle";
              if (restart) VV("idle", 0.16);
              stopGait(restart);
              zA = i;
              return;
            }
            e(i);
          } else i === "idle" ? (VV("idle", 0.16), stopGait()) : (VV(i, 0.32), (pA.full = !0));
        }
        function e(i) {
          ((zA = null), (XA = i === "sleep" ? wA.sleepAfter : wA.sitAfter), VV(i, i === "lieDown" ? 0.16 : 0.32));
        }
        function a() {
          const i = RA.hist;
          if (i.length < 2) return { x: 0, y: 0 };
          const I = lA(lV, i[i.length - 1].t),
            E = I - 50;
          let S = i.length - 1;
          for (; S > 0 && i[S].t > E;) S--;
          let U = i[S];
          if (U.t < E && S + 1 < i.length) {
            const D = i[S + 1],
              u = gq((E - U.t) / lA(1, D.t - U.t), 0, 1);
            U = D.t - U.t > 120 ? D : { x: fA(U.x, D.x, u), y: fA(U.y, D.y, u) };
          }
          const m = i[i.length - 1];
          return { x: (m.x - U.x) / 0.05, y: (m.y - U.y) / 0.05 };
        }
        function c() {
          const i = iq(q),
            I = -1.35,
            E = -0.5,
            S = (D) => {
              const u = $q(wq(RA.x) - oA * z(D)),
                k = xq(Bq(RA.y) - oA * rA(D));
              return 0.06 * lA(0, 20 - u / GA, u / GA - (PA / GA - 20)) + (k > 60 * GA && k < Uq ? 0 : 50);
            };
          if (i > I && i < E && !S(i)) return i;
          let U = null,
            m = 1e9;
          for (let D = -20; D <= 20; D++) {
            const u = (D * JA) / 20,
              k = qq(iq(u - i)) + 3 * qq(iq(u - gq(u, I + 0.25, E - 0.25))) + S(u);
            k < m && ((m = k), (U = u));
          }
          return U;
        }
        // Mode, filtered speed and the two grip coordinates.
        const gait = new Float64Array(4);
        function stopGait(restart = true) {
          nA = "idle";
          motion.stopGait(+restart);
        }
        function T(i, I) {
          if (((i = gq(+i || 0, 0, 0.05)), (lV = I != null && isFinite(I) ? I : lV + i * 1e3), i < 1e-4)) {
            if (pV) return pV;
            i = 1e-4;
          }
          const E = a(),
            S = OA(E.x, E.y),
            U = OA(RA.x - Sq.x, RA.y - Sq.y);
          XA += i;
          const m = lA(FA, pA.name === "sleep" || pA.name === "lieDown" ? wA.wakePx : BV(pA.name) ? 3.5 : 2.5),
            D = U > m;
          if (
            (_.n && lV - d > wA.quiet * 1e3 && (_ = { n: 0, kind: null }),
            lV - d > wA.quiet * 1e3 && lV > DA && !Rq(pA.name) && ((hA = !0), (s = !1)),
            mA && ((XA = 0), lV > mA.until && X()),
            Y)
          ) {
            const CA = Y;
            ((Y = null),
              (CA === "purr360" && pA.name === "spinFall") ||
                ((j = null),
                (xA = []),
                (eA = null),
                (Z = null),
                (IA = null),
                (w = null),
                VV(CA, 0.1),
                (pA.hx = eV > 0 ? MV : C.x),
                (pA.hz = eV > 0 ? M : C.z),
                (pA.len = wq(_.len || 40)),
                CA === "purr360" && ((hA = !0), (pA.far = 0)),
                (s = !0)));
          }
          (i > 0 && (bA.rate += ((lV < bA.demo ? 1800 : qq(bA.d) / i) - bA.rate) * (1 - $A(-i / 0.14))),
            (bA.d = 0));
          const u = lV < bA.until;
          if (u && pA.name !== "roll" && pA.name !== "spinFall" && !j && !eA && !mA) {
            ((IA = null), (Z = null), (zA = null), VV("roll", 0.15), (pA.v = 0), (pA.sum = 0));
            const CA = ((65 * JA) / 180) * (z(q) > 0 ? 1 : -1);
            !w && rq < wA.walkOn && (Z = { to: CA, w: 260 / oA });
          }
          const k = pA,
            f = ZA[k.name],
            v = kA && Rq(k.name) ? 1.5 : f.duration;
          if (k.name === "spinFall")
            ((k.t += i / v),
              (XA = 0),
              (Sq.x = RA.x),
              (Sq.y = RA.y),
              k.t >= 1 &&
                (VV("idle", 0.12),
                stopGait(),
                (DA = lV + wA.cooldown * 1e3),
                (hA = !1),
                OA(wq(RA.x) - t.x, Bq(RA.y) - t.z) > oA + 30 && kq()));
          else if (k.name === "purr360") {
            ((k.t += i / v),
              (XA = 0),
              (Sq.x = RA.x),
              (Sq.y = RA.y),
              (k.far = OA(wq(RA.x) - k.hx, Bq(RA.y) - k.hz) > lA(80, k.len * 1.2) ? k.far + i : 0));
            const CA = k.far > 0.14;
            (k.t >= 1 || CA) &&
              (VV("idle", CA ? 0.14 : 0.1), stopGait(), (n = lV + wA.cooldown * 1e3));
          } else if (k.name === "wake") {
            const CA = !k.full;
            ((k.t += i / (CA ? wA.fastWake / SA.riseAt : f.duration)),
              k.full && (U > lA(wA.runWakePx, FA) || (S > 260 && U > FA + 8)) && y(!0),
              (CA ? k.t >= SA.riseAt : k.t >= 1) &&
                (VV("idle", CA ? 0.18 : 0.05),
                stopGait(),
                (XA = 0),
                (Sq.x = RA.x),
                (Sq.y = RA.y),
                (FA = 0)));
          } else if (BV(k.name))
            ((k.t += i / f.duration),
              D || (mq && !j)
                ? y(U > wA.runWakePx || S > 260 || mq)
                : k.name === "lieDown" && k.t >= 1
                  ? VV("sleep", 0.05)
                  : k.name === "sit" && XA > wA.sleepAfter && VV("lieDown", 0.12, SA.sitAt));
          else if (k.name === "loading") k.t += i / f.duration;
          else if (k.name === "roll") {
            const CA = wA.roll;
            XA = 0;
            const sq = u
              ? bA.dir * fA(CA.rate[0], CA.rate[1], Eq(CA.px[0], CA.px[1], bA.rate))
              : (Gq(k.v) || 1) * lA(qq(k.v), CA.finish);
            k.v += (sq - k.v) * (1 - $A(-i / 0.07));
            const Vq = k.t - CA.up;
            ((k.t += k.v * i), (k.sum += qq(k.v) * i));
            const Mq = k.t - CA.up,
              Jq = Iq(Vq) !== Iq(Mq) || kA;
            !u &&
              Jq &&
              (k.sum > 0.6 || kA) &&
              ((k.t = kA ? k.t : CA.up),
              VV("idle", 0.26),
              stopGait(),
              (Sq.x = RA.x),
              (Sq.y = RA.y),
              (FA = 0));
          }
          const BA = XA;
          (D && pA.name !== "wake" && ((XA = 0), (Sq.x = RA.x), (Sq.y = RA.y), (FA = 0), Z && U > 0 && (Z = null)),
            (j || w || IA) && (XA = QA(XA, 0.05)));
          const uA = mq || lV < qV,
            AA = !mA && _.n >= 2 && !Rq(pA.name) && !IA;
          mA && (mA.off += ((mA.on ? mA.dy : 0) - mA.off) * (1 - $A(-i / 0.06)));
          const N = wq(RA.x),
            O = Bq(RA.y + (mA ? mA.off : 0));
          let H = { x: E.x / GA, z: E.y / (GA * DV) },
            aA = { x: N, z: O };
          if (AA) {
            const CA = wq(_.x),
              sq = Bq(_.y);
            (eV < 0.02 && ((MV = CA), (M = sq)),
              (MV += (CA - MV) * (1 - $A(-i / 0.1))),
              (M += (sq - M) * (1 - $A(-i / 0.1))),
              OA(N - MV, O - M) > wq(_.len) * 1.25 + 40 && (_ = { n: 0, kind: null }));
          }
          if (
            ((eV += ((AA ? 1 : 0) - eV) * (1 - $A(-i / 0.05))),
            eV < 0.003 && (eV = 0),
            eV && ((aA.x = fA(aA.x, MV, eV)), (aA.z = fA(aA.z, M, eV)), (H.x *= 1 - eV), (H.z *= 1 - eV)),
            pA.name === "purr360" && ((aA.x = pA.hx), (aA.z = pA.hz), (H.x = H.z = 0)),
            IA)
          ) {
            IA.t += i;
            const CA = QA(1, IA.t / IA.dur),
              sq = (CA - (z(yq * CA) / yq) * 0.35) * yq,
              Vq = IA,
              Mq = Vq.x + Vq.s * Vq.r * rA(Vq.yaw),
              Jq = Vq.z - Vq.s * Vq.r * z(Vq.yaw),
              sV = Vq.yaw - (Vq.s * JA) / 2,
              CV = sV + Vq.s * sq,
              cV = { x: Mq + Vq.r * z(CV), z: Jq + Vq.r * rA(CV) };
            ((H = { x: (cV.x - C.x) / i, z: (cV.z - C.z) / i }), (aA = cV), CA >= 1 && (IA = null));
          }
          if (
            (zA && (D || pA.name !== "idle") && (zA = null),
            zA && !Z && OA(N - t.x - oA * z(q), O - t.z - oA * rA(q)) < 6)
          ) {
            const CA = c();
            qq(iq(CA - q)) > 0.05 ? (Z = { to: CA, w: 150 / oA }) : e(zA);
          }
          const MA = pA.name === "idle" && !mA && !j && !w && !eV && nA === "idle" && !zA;
          if (MA && !Z && !Rq(pA.name) && XA > (uA ? 0.2 : wA.faceAfter)) {
            const CA = c();
            qq(iq(CA - q)) > 0.25 && (Z = { to: CA, w: 95 / oA });
          }
          if (
            (MA && !Z && tq && tq.t < 0.5 && rA(q) < 0.45 && (Z = { to: c(), w: 330 / oA }),
            Z && (qq(iq(Z.to - q)) < 0.03 || j) && (Z = null),
            pA.name === "spinFall" &&
              pA.t > 0.05 &&
              pA.t < 0.4 &&
              ((q = iq(q + iq(HA - q) * QA(1, i / (0.4 - pA.t) / ZA.spinFall.duration))), (g = q)),
            pA.name !== "spinFall" && !BV(pA.name) && !(pA.name === "wake" && pA.full))
          ) {
            motion.pursue(pursuit.buffer, i, t.x, t.z, q, g, V, w?.v ?? 0, w?.max ?? 0,
              C.x, C.z, aA.x, aA.z, H.x, H.z, Fq, oA, eV, Z?.to ?? 0, Z?.w ?? 0);
            t.x = pursuit[0]; t.z = pursuit[1]; q = pursuit[2]; g = pursuit[3]; V = pursuit[4];
            if (pursuit[6]) { w.v = pursuit[5]; w.max = pursuit[6]; }
            else w = null;
            l.x = pursuit[7]; l.z = pursuit[8];
          } else ((l.x = l.z = 0), (V *= $A(-i / 0.05)));
          C = aA;
          if (eA) {
            const CA = OA(N - t.x, O - t.z) - oA,
              sq = w ? CA / lA(w.v, 1) : 0;
            if (!w || sq < 0.07) {
              const Vq = eA;
              eA = null;
              for (const Mq of Vq) F(Mq);
            }
          }
          motion.advanceGait(gait.buffer, i, B().gaitKind, t.x, t.z, q, l.x, l.z, V, Fq,
            +(pA.name === "idle"), +kA, +!!mA, +!!Z);
          nA = gaitName[gait[0]];
          rq = gait[1];
          if (
            (pA.name === "idle" &&
              !j &&
              !eA &&
              !w &&
              !IA &&
              !Z &&
              !eV &&
              nA === "idle" &&
              !zA &&
              (MA || kA) &&
              (uA ? XA > 0.22 && VV("loading", 0.3) : XA > wA.sitAfter && VV("sit", 0.34)),
            pA.name === "loading")
          ) {
            if (D) (VV("idle", 0.16), stopGait());
            else if (!uA) {
              const CA = pA.t;
              (VV("sit", 0.2, CA % 1), (XA = lA(XA, wA.sitAfter)));
            }
          }
          const KA = pA.name;
          if (j) advancePaw(i);
          if (mA) {
            const CA = !w && OA(N - t.x, O - t.z) < oA + 34;
            if (
              ((mA.t += i),
              (mA.g += ((mA.on && CA && KA === "idle" ? 1 : 0) - mA.g) * (1 - $A(-i / 0.075))),
              KA === "spinFall" || (!mA.on && mA.g < 0.01))
            )
              mA = null;
          }
          if (tq) {
            tq.t += i / ZA.meow.duration;
            tq.clock += i;
            tq.loud += (tq.to - tq.loud) * (1 - $A(-i / 0.05));
            XA = QA(XA, 0.1);
            if (tq.t >= 1 || KA === "spinFall") tq = null;
          }
          const mask = j ? pawMask[j.side] : mA && mA.g > 0.02 ? 3 : 0;
          hq = lA(0, hq - i / 0.3);
          const yaw = motion.update(gait.buffer, i, ZA[KA].id, pA.t, q, N + H.x * wA.look - t.x,
            O + H.z * wA.look - t.z, oA, hq, +uA, mask, j?.hit ? j.hx : C.x, j?.hit ? j.hz : C.z,
            j?.t ?? 0, +!!j, +!!j?.chained, j?.mv ?? 0, mA?.g ?? 0,
            mA && !kA ? eq(mA.t / ZA.stretch.duration) : 0, mA?.h ?? 0,
            tq?.t ?? -1, tq?.loud ?? 0, tq && !kA ? tq.clock : 0);
          if (mask && !j) { mA.x = gait[2]; mA.z = gait[3]; }
          const Yq =
            KA === "spinFall"
              ? KA
              : j
                ? LA[j.side]
                : mA && mA.on
                  ? "stretch"
                  : tq
                    ? "meow"
                    : KA === "purr360" || KA === "roll"
                      ? KA
                      : uA
                        ? "loading"
                        : KA === "idle"
                          ? Z
                            ? "walk"
                            : nA
                          : KA;
          if (
            ((pV = {
              yaw,
              x: $q(t.x),
              y: xq(t.z),
              scale: GA,
              state: Yq,
              hotspot: { x: RA.x, y: RA.y },
              grip: mA && mA.g > 0.02 ? { x: $q(mA.x), y: xq(mA.z), g: mA.g, on: mA.on } : null,
              away: OA($q(t.x + oA * z(q)) - RA.x, xq(t.z + oA * rA(q)) - RA.y),
            }),
            Yq !== yA)
          ) {
            const CA = yA;
            ((yA = Yq), Pq("state", { state: Yq, prev: CA }));
          }
          return (j && j.now && ((j.now = !1), Pq("hit", { side: j.side, x: RA.x, y: RA.y })), pV);
        }
        function advancePaw(I) {
          const E = () => LA[j.side],
            S = xA.length ? 1.7 : 1;
          if (
            ((j.t += (I / ZA[E()].duration) * (j.t < SA.hit ? S : S * 1.25)),
            j.t >= SA.hit && !j.hit && ((j.hit = !0), (j.now = !0), (j.hx = C.x), (j.hz = C.z)),
            xA.length &&
              j.hit &&
              !j.now &&
              j.t > SA.hit + 0.08 &&
              ((j = { side: xA.shift(), t: 0.1, hit: !1, chained: !0 }), kV(0.07)),
            j.t >= 1)
          ) {
            ((j = null), (XA = 0));
            return;
          }
          const k = nA === "idle" ? 0 : 1;
          j.mv = j.mv == null ? k : j.mv + (k - j.mv) * (1 - $A(-I / 0.05));
        }
        const b = {
          pointerMove: YV,
          press: Q,
          scroll: Hq,
          meow: J,
          grab: G,
          drop: X,
          trigger: A,
          update: T,
          pointerLeave: o,
          setLoading(i) {
            ((mq = !!i), i || (qV = 0));
          },
          setBounds(i, I) {
            ((PA = i > 0 ? i : 1 / 0), (Uq = I > 0 ? I : 1 / 0));
            const E = gq(RA.x, 0, PA),
              S = gq(RA.y, 0, Uq);
            (E !== RA.x || S !== RA.y) && ((RA.x = E), (RA.y = S), (RA.hist.length = 0), rV.reset(), kq());
          },
          setScale(i) {
            if (!(i > 0) || i === GA) return;
            const I = wq(RA.x),
              E = Bq(RA.y);
            GA = i;
            const S = wq(RA.x) - I,
              U = Bq(RA.y) - E;
            ((t.x += S),
              (t.z += U),
              (C.x += S),
              (C.z += U),
              (MV += S),
              (M += U),
              pA.hx != null && ((pA.hx += S), (pA.hz += U)),
              mA && ((mA.x += S), (mA.z += U)),
              IA && ((IA.x += S), (IA.z += U)),
              j && j.hx != null && ((j.hx += S), (j.hz += U)));
            motion.shiftFeet(S, U);
          },
          setReducedMotion(i) {
            kA !== !!i && ((kA = !!i), kV(0.15));
          },
          on(i, I) {
            return pq[i] ? (pq[i].add(I), () => pq[i].delete(I)) : () => {};
          },
          get state() {
            return yA;
          },
          _: {
            TUNE: wA,
            facts: SA,
            get root() {
              return t;
            },
            get yaw() {
              return q;
            },
            get gait() {
              return nA;
            },
            get hold() {
              return eV;
            },
            get speed() {
              return rq;
            },
          },
        };
        return b;
      }
      const cA = { create: uV, Shake: Wq, TUNE: wA };
      UA.CatController = cA;
    })(modules);
  return modules;
}
