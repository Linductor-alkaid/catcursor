// Cat Cursor by Bitan Paul, https://cat-cursor-xi.vercel.app/
// Pose, rig, species, clips and controller adapted from the v0.3.7 archive.
// Actions and state transitions run in a separate QuickJS context per scene.
function createRig(motion) {
  "use strict";
  const modules = { elevation: (22 * Math.PI) / 180 };
  ((function (UA) {
    function merge(pose, overrides) {
      for (const group in overrides) if (pose[group]) Object.assign(pose[group], overrides[group]);
      return pose;
    }
    UA.CatPose = {
      make: (overrides) => merge(motion.rest(), overrides), merge,
      wrap: (angle) => Math.atan2(Math.sin(angle), Math.cos(angle)), DEG: Math.PI / 180,
    };
  })(modules),
    (function (UA) {
      const Kq = UA.CatPose,
        { make: aV, DEG: B } = Kq,
        VA = Math.PI * 2,
        z = (q) => Math.sin(q * VA),
        rA = (q) => Math.cos(q * VA),
        aq = (q, V = 0, r = 1) => (q < V ? V : q > r ? r : q),
        qq = (q, V, r) => q + (V - q) * r,
        QA = (q, V, r) => ((r = aq((r - q) / (V - q))), r * r * (3 - 2 * r)),
        lA = (q) => q - Math.floor(q),
        $A = (q, V, r) => {
          const g = Math.abs(q - V) / r;
          return g >= 1 ? 0 : (1 + Math.cos(g * Math.PI)) / 2;
        },
        JA = (q, V, r, g) => QA(V, V + g, q) * (1 - QA(r - g, r, q)),
        OA = motion.clone,
        jA = (q, V) => Kq.merge(OA(q), V),
        Gq = (q, V) => {
          for (const r in V) for (const g in V[r]) q[r][g] += V[r][g];
          return q;
        };
      function Iq(keys, delays = {}) {
        const clip = motion.compile(keys, delays);
        return (phase) => motion.sample(clip, phase);
      }
      const IV = (q) =>
          Kq.merge(
            aV({ pelvis: { y: 28, z: -16.5 }, chest: { y: 29.5, z: 14 }, head: { y: 53, z: 23 } }),
            q || {},
          );
      motion.setIdle(IV({ tail: { lift: 50 * B, curlUp: 55 * B, side: 0, curlSide: 0 } }));
      const DV = (phase) => motion.idle(phase);
      const Fq = DV(0);
      const kinds = { cat: 0, dog: 1, pug: 2, dachshund: 3, hamster: 4, rabbit: 5 };
      const LA = aV({
        pelvis: { y: 14, z: -6 },
        chest: { y: 33, z: 3.5 },
        head: { y: 62.5, z: 12, yaw: 0.47, roll: 0.15, pitch: -0.04 },
        legFL: { x: 7.5, z: 18 },
        legFR: { x: -7.5, z: 18 },
        legBL: { x: 16, z: 8 },
        legBR: { x: -16, z: 8 },
        tail: { lift: 0, side: 2.35, curlUp: 0, curlSide: -2.1 },
      });
      function tA(q) {
        const V = OA(LA),
          r = 0.5 - 0.5 * rA(2 * q);
        ((V.chest.y += 0.9 * r),
          (V.head.y += 1.3 * (0.5 - 0.5 * rA(2 * q - 0.08))),
          (V.head.x += 0.5 * z(q)),
          (V.head.roll += 3 * B * z(q)),
          (V.tail.curlSide += 16 * B * z(q - 0.1)),
          (V.tail.side += 4 * B * z(q)),
          (V.tail.curlUp += 14 * B * $A(q, 0.55, 0.13)),
          (V.eyes.open = 1 - $A(q, 0.4, 0.035)));
        const g = $A(q, 0.7, 0.025);
        return ((V.earR.splay += 22 * B * g), (V.earR.pitch += 12 * B * g), V);
      }
      function Qq(q) {
        const V = OA(LA),
          r = 0.5 - 0.5 * rA(2 * q);
        ((V.chest.y += 0.8 * r), (V.head.y += 1.3 * (0.5 - 0.5 * rA(2 * q - 0.08))));
        const g = JA(q, 0.12, 0.46, 0.09),
          C = JA(q, 0.58, 0.92, 0.09);
        return (
          (V.head.roll += 9 * B * g - 8 * B * C),
          (V.head.x += 1.6 * g - 1.4 * C),
          (V.earL.splay += 5 * B * g),
          (V.earR.splay += 5 * B * C),
          (V.eyes.lookX = 0),
          (V.eyes.open = 1 - $A(q, 0.53, 0.03)),
          (V.tail.curlSide += 16 * B * z(q - 0.1)),
          (V.tail.side += 4 * B * z(q)),
          (V.spinner.alpha = 1),
          (V.spinner.phase = lA(0.75 + 4 * q)),
          V
        );
      }
      const wA = aV({
        pelvis: { x: 6, y: 12, z: -15 },
        chest: { x: -2, y: 12, z: 5 },
        head: { x: 4, y: 14, z: 22, yaw: 52 * B, pitch: 10 * B, roll: 14 * B },
        earL: { pitch: 8 * B, splay: 6 * B },
        earR: { pitch: 8 * B, splay: 4 * B },
        legFL: { x: 13, z: 9, curl: 1 },
        legFR: { x: -4, z: 16, curl: 1 },
        legBL: { x: 17, z: 1, curl: 0.6 },
        legBR: { x: -9, z: -10, curl: 0.6 },
        tail: { lift: -10 * B, side: 84 * B, curlUp: 0, curlSide: 140 * B },
        eyes: { open: 0 },
        shadow: { scale: 1.05 },
      });
      function Wq(q) {
        const V = OA(wA),
          r = 0.5 - 0.5 * rA(q);
        ((V.root.squash = 1 + 0.035 * r),
          (V.chest.y += 1.3 * r),
          (V.pelvis.y += 1 * r),
          (V.head.y += 0.7 * (0.5 - 0.5 * rA(q - 0.08))),
          (V.tail.curlSide += 5 * B * r));
        const g = $A(q, 0.72, 0.03) + 0.6 * $A(q, 0.79, 0.03);
        return ((V.earL.splay += 14 * B * g), (V.fx.zzz = 1), (V.fx.phase = q), V);
      }
      const tV = Wq(0),
        fq = (() => {
          const q = jA(LA, { eyes: { open: 1 }, head: { pitch: 3 * B } }),
            V = jA(LA, {
              pelvis: { y: 11, z: -12 },
              chest: { y: 12, z: 6 },
              head: { y: 32, z: 16, pitch: 6 * B, yaw: 8 * B },
              legFL: { x: 8, z: 24 },
              legFR: { x: -8, z: 24 },
              legBL: { x: 13, z: -5 },
              legBR: { x: -12, z: -6 },
              tail: { side: 112 * B, curlSide: 0 },
              eyes: { open: 0.78 },
            }),
            r = jA(wA, {
              pelvis: { y: 13 },
              head: { y: 22, x: 5, z: 21, yaw: 36 * B, roll: 5 * B, pitch: 2 * B },
              chest: { y: 13 },
              legFL: { z: 19, curl: 0.6 },
              legFR: { z: 19, curl: 0.6 },
              tail: { curlSide: 100 * B },
              eyes: { open: 0.08 },
            }),
            g = jA(tV, { root: { squash: 0.95 }, head: { y: 13.2 }, fx: { zzz: 0 } });
          return Iq(
            [
              [0, Fq],
              [0.26, q],
              [0.36, jA(q, { head: { y: 61 } })],
              [0.58, V],
              [0.78, r],
              [0.9, g],
              [1, tV],
            ],
            { tail: 0.05, earL: 0.03, earR: 0.03, head: 0.02 },
          );
        })();
      function Oq(q) {
        const V = fq(q);
        return (
          (V.eyes.open *= 1 - $A(q, 0.33, 0.045)),
          (V.legBL.y += 3.5 * $A(q, 0.12, 0.07)),
          (V.legBR.y += 3.5 * $A(q, 0.19, 0.07)),
          (V.legFL.y += 3 * $A(q, 0.43, 0.05)),
          (V.legFR.y += 3 * $A(q, 0.5, 0.05)),
          (V.fx.zzz = QA(0.92, 1, q)),
          (V.fx.phase = 0),
          V
        );
      }
      const wV = (() => {
        const q = jA(wA, {
            head: { y: 24, x: 8, yaw: 26 * B, roll: 4 * B, pitch: 0 },
            eyes: { open: 0.55 },
            fx: { zzz: 0 },
          }),
          V = jA(Fq, {
            pelvis: { y: 21, z: -14 },
            chest: { y: 19, z: 7 },
            head: { y: 40, z: 18, pitch: 4 * B },
            legFL: { z: 20 },
            legFR: { z: 20 },
            tail: { lift: 30 * B, side: 20 * B, curlSide: 30 * B },
            eyes: { open: 0.6 },
          }),
          r = jA(Fq, {
            pelvis: { y: 32, z: -18 },
            chest: { y: 13, z: 7 },
            head: { y: 27, z: 21, pitch: -8 * B },
            legFL: { x: 11, z: 38 },
            legFR: { x: -11, z: 38 },
            legBL: { x: 11, z: -18 },
            legBR: { x: -11, z: -18 },
            earL: { pitch: 13 * B, splay: 10 * B },
            earR: { pitch: 13 * B, splay: 10 * B },
            tail: { lift: 88 * B, curlUp: 55 * B },
            eyes: { open: 0 },
          }),
          g = jA(r, {
            pelvis: { y: 33.5, z: -19 },
            chest: { y: 11.5 },
            head: { y: 25, pitch: -14 * B },
            legFL: { z: 40 },
            legFR: { z: 40 },
            tail: { lift: 96 * B, curlUp: 40 * B },
          }),
          C = jA(Fq, {
            pelvis: { y: 27 },
            chest: { y: 31, z: 15 },
            head: { y: 55, z: 24, pitch: -3 * B },
            eyes: { open: 0.35 },
          });
        return Iq(
          [
            [0, tV],
            [0.13, q],
            [0.2, jA(q, { head: { y: 24.6 } })],
            [0.34, V],
            [0.46, r],
            [0.6, g],
            [0.74, C],
            [0.9, jA(Fq, {})],
            [1, Fq],
          ],
          { tail: 0.035, earL: 0.025, earR: 0.025 },
        );
      })();
      function _q(q) {
        const V = wV(q);
        ((V.fx.zzz = 1 - QA(0, 0.09, q)),
          (V.fx.phase = 0),
          (V.legFL.y += 4 * $A(q, 0.27, 0.05) + 3 * $A(q, 0.4, 0.05) + 5 * $A(q, 0.66, 0.05)),
          (V.legFR.y += 4 * $A(q, 0.31, 0.05) + 3 * $A(q, 0.43, 0.05) + 5 * $A(q, 0.7, 0.05)));
        const r = JA(q, 0.44, 0.62, 0.05) * Math.sin(q * 230);
        return (
          (V.tail.curlSide += 8 * B * r),
          iV(V, q, 0.76, 0.93, 3.5),
          (V.eyes.open *= 1 - $A(q, 0.17, 0.03)),
          V
        );
      }
      function iV(q, V, r, g, C) {
        if (V <= r || V >= g) return;
        const w = (V - r) / (g - r),
          L = Math.pow(Math.sin(Math.PI * w), 1.2),
          P = z(C * w),
          EA = z(C * w - 0.16);
        ((q.head.roll += 15 * B * L * P),
          (q.head.yaw += 13 * B * L * P),
          (q.earL.splay += 20 * B * L * (0.6 - EA)),
          (q.earR.splay += 20 * B * L * (0.6 + EA)),
          (q.chest.roll += 4 * B * L * z(C * w - 0.1)),
          (q.tail.curlSide -= 14 * B * L * z(C * w - 0.3)),
          (q.eyes.open *= 1 - 0.95 * QA(0, 0.2, w) * (1 - QA(0.8, 1, w))));
      }
      const Tq = 0.4,
        gV = { x: 5, z: 40 };
      const uV = motion.mirror;
      const cA = (q, V) => {
          const r = V
            ? jA(q, {
                root: { yaw: 24 * B },
                pelvis: { x: 0, y: 21, z: -13 },
                chest: { x: -4, y: 36, z: 7, roll: 10 * B },
                head: { x: -9, y: 57, z: 14, yaw: 2 * B, pitch: 2 * B, roll: -16 * B },
                legFL: { x: 38, y: 55, z: 10, curl: 0.1 },
              })
            : jA(q, {
                root: { yaw: 0 },
                pelvis: { x: 0, y: 21, z: -15 },
                chest: { x: -4, y: 36, z: 2, roll: 10 * B },
                head: { x: -9, y: 57, z: 6, yaw: 4 * B, pitch: 2 * B, roll: -14 * B },
                legFL: { x: 27, y: 47, z: 26, curl: 0.15 },
              });
          Kq.merge(r, {
            legFR: { z: 16 },
            earL: { pitch: 10 * B },
            earR: { pitch: 10 * B },
            tail: { side: -10 * B, curlSide: -24 * B },
          });
          const g = jA(q, {
              pelvis: { x: 0, y: 26.5, z: -12 },
              chest: { x: 2, y: 20.5, z: 18, roll: 7 * B },
              head: { x: 0, y: 39, z: 25, yaw: 6 * B, pitch: 14 * B, roll: 5 * B },
              legFL: { x: gV.x, y: 0, z: gV.z, curl: 0 },
              legFR: { z: 16 },
              earL: { pitch: 24 * B, splay: 6 * B },
              earR: { pitch: 24 * B, splay: 6 * B },
              tail: { lift: 60 * B, side: 4 * B, curlSide: 4 * B },
            }),
            C = jA(g, { chest: { y: 19.8 }, head: { y: 38 }, legFL: { z: gV.z + 0.6 } }),
            w = jA(q, {
              chest: { y: 28, z: 14.5 },
              head: { y: 50, z: 23.5, pitch: 4 * B },
              legFL: { x: 9, y: 7, z: 25, curl: 0.5 },
            });
          return motion.compile(
            [
              [0, q],
              [0.24, r],
              [Tq, g, true /* hit */],
              [0.55, C],
              [0.76, w],
              [1, q],
            ],
            { tail: 0.07, earL: 0.03, earR: 0.03 },
          );
        },
        lq = (q) => {
          const V = cA(q, !0),
            r = cA(q, !1);
          return (phase, weight) => motion.sample(r, phase, V, weight);
        },
        _A = lq(Fq),
        SA = lq(uV(Fq)),
        ZA = -45 * B;
      function oA(q, V, r) {
        let g = (r > 0 ? _A : SA)(q, V);
        const C = Math.cos(g.root.yaw),
          w = Math.sin(g.root.yaw);
        for (const L of ["legFR", "legBL", "legBR"]) {
          const P = g[L],
            EA = P.x,
            Z = P.z;
          ((P.x = EA * C - Z * w), (P.z = Z * C + EA * w));
        }
        return (
          (g.fx.impactL = q < Tq ? 0 : Math.pow(aq(1 - (q - Tq) / 0.36), 1.4)),
          q >= Tq && (g.fx.phase = q < 1 ? aq((q - Tq) / 0.36) : 0),
          r > 0 ? g : uV(g)
        );
      }
      const GA = (q, V) => Math.max(QA(-0.6, 0.6, -V * Math.sin(q)), QA(-0.1, 0.6, -Math.cos(q))),
        kA = (q, V = ZA) => oA(q, GA(V, 1), 1),
        PA = (q, V = ZA) => oA(q, GA(V, -1), -1),
        Uq = (() => {
          const q = (L, P) => jA(Fq, Object.assign(L, { legFL: P, legFR: Object.assign({}, P, { x: -P.x }) })),
            V = q(
              {
                pelvis: { y: 22, z: -15 },
                chest: { y: 25, z: 9 },
                head: { x: 0, y: 46, z: 19, pitch: 6 * B },
                earL: { pitch: 8 * B },
                earR: { pitch: 8 * B },
              },
              { x: 11, y: 4, z: 19, curl: 0.5 },
            ),
            r = q(
              {
                pelvis: { x: 0, y: 21, z: -13 },
                chest: { x: 0, y: 43, z: 0 },
                head: { x: 0, y: 65, z: 6, yaw: 0, pitch: -4 * B, roll: 0 },
                earL: { pitch: 10 * B, splay: 8 * B },
                earR: { pitch: 10 * B, splay: 8 * B },
                tail: { lift: 25 * B, curlUp: 50 * B, side: 0, curlSide: 0 },
                eyes: { open: 1.12 },
              },
              { x: 39, y: 58, z: 9, curl: 0.1 },
            ),
            g = q(
              {
                pelvis: { x: 0, y: 28, z: -11 },
                chest: { x: 0, y: 19.5, z: 18 },
                head: { x: 0, y: 37, z: 26, yaw: 0, pitch: 16 * B, roll: 0 },
                earL: { pitch: 28 * B, splay: 10 * B },
                earR: { pitch: 28 * B, splay: 10 * B },
                tail: { lift: 72 * B, side: 0, curlSide: 0 },
              },
              { x: 7.5, y: 0, z: gV.z, curl: 0 },
            ),
            C = jA(g, { chest: { y: 18.6 }, head: { y: 35.5 } }),
            w = q(
              { chest: { y: 28, z: 14.5 }, head: { x: 0, y: 50, z: 23.5, pitch: 4 * B } },
              { x: 9.5, y: 6, z: 25, curl: 0.5 },
            );
          return Iq(
            [
              [0, Fq],
              [0.07, V],
              [0.27, r],
              [Tq, g, true /* hit */],
              [0.56, C],
              [0.78, w],
              [1, Fq],
            ],
            { tail: 0.07, earL: 0.03, earR: 0.03 },
          );
        })();
      function pq(q, V = ZA) {
        const r = Uq(q),
          g = -38 * B * Math.sin(V) * QA(0.04, 0.24, q) * (1 - QA(0.28, Tq, q));
        r.root.yaw += g;
        for (const C of ["legBL", "legBR"]) {
          const w = r[C],
            L = w.x,
            P = w.z;
          ((w.x = L * Math.cos(g) - P * Math.sin(g)), (w.z = P * Math.cos(g) + L * Math.sin(g)));
        }
        return (
          (r.fx.impactL = r.fx.impactR = q < Tq ? 0 : Math.pow(aq(1 - (q - Tq) / 0.36), 1.4)),
          q >= Tq && (r.fx.phase = q < 1 ? aq((q - Tq) / 0.36) : 0),
          r
        );
      }
      function Pq(q, V, r, g, C, w, L) {
        for (const P in L) {
          const EA = lA(V / r - L[P]),
            Z = q[P];
          let IA,
            zA = 0,
            rq = 0;
          if (EA < g) IA = r * (g / 2 - EA);
          else {
            const WA = (EA - g) / (1 - g);
            ((IA = r * g * (QA(0, 1, WA) - 0.5)), (zA = Math.sin(Math.PI * WA)), (rq = zA * zA));
          }
          IA *= w;
          const nA = Z.x,
            vA = Z.z;
          ((Z.x = nA * Math.cos(IA) + vA * Math.sin(IA)),
            (Z.z = vA * Math.cos(IA) - nA * Math.sin(IA)),
            (Z.y += C * w * zA),
            (Z.curl = Math.max(Z.curl, 0.9 * w * rq)));
        }
      }
      const wq = { legFL: 0, legBR: 0.04, legFR: 0.5, legBL: 0.54 },
        Bq = (() => {
          const q = jA(Fq, {
              chest: { y: 27 },
              head: { y: 49, pitch: 6 * B },
              pelvis: { y: 26 },
              tail: { lift: 60 * B },
            }),
            V = jA(Fq, {
              chest: { y: 32, z: 14 },
              pelvis: { y: 29.5 },
              head: { y: 57, z: 22, pitch: -7 * B },
              tail: { lift: 90 * B, curlUp: 6 * B },
            });
          return Iq(
            [
              [0, Fq],
              [0.07, q],
              [0.17, V],
              [0.84, V],
              [0.93, jA(Fq, { chest: { y: 28.5 }, head: { y: 51 } })],
              [1, Fq],
            ],
            { tail: 0.03, earL: 0.02, earR: 0.02 },
          );
        })();
      function $q(q) {
        const V = Bq(q),
          r = JA(q, 0.07, 0.95, 0.1),
          g = aq((q - 0.09) / 0.8),
          C = 0.16,
          w =
            (VA * (g < C ? (g * g) / (2 * C) : g > 1 - C ? 1 - C - ((1 - g) * (1 - g)) / (2 * C) : g - C / 2)) /
            (1 - C);
        V.root.yaw = q >= 0.89 ? VA : w;
        const L = 6,
          P = (V.root.yaw / VA) * L;
        Pq(V, V.root.yaw, VA / L, 0.56, 12, JA(q, 0.08, 0.92, 0.07), wq);
        const EA = 0.5 - 0.5 * rA(2 * P - 0.05);
        return (
          (V.chest.y += 1.9 * r * EA),
          (V.pelvis.y += 1.6 * r * (0.5 - 0.5 * rA(2 * P - 0.12))),
          (V.head.y += 2 * r * (0.5 - 0.5 * rA(2 * P - 0.16))),
          (V.head.roll += 7 * B * r * z(P - 0.1)),
          (V.head.yaw += 14 * B * r),
          (V.chest.roll += 4 * B * r * z(P)),
          (V.pelvis.roll -= 4 * B * r * z(P)),
          (V.tail.wave += 0.1 * r),
          (V.tail.phase = -VA * 9 * q),
          (V.tail.curlSide += 9 * B * r * Math.sin(VA * 17 * q) - 10 * B * r * JA(q, 0.1, 0.9, 0.15)),
          (V.eyes.happy = QA(0.09, 0.14, q) * (1 - QA(0.9, 0.95, q))),
          (V.fx.purr = r),
          (V.fx.hearts = JA(q, 0.16, 0.97, 0.1)),
          (V.fx.phase = q < 1 ? lA(q * 2) : 0),
          V
        );
      }
      const xq = { a: 0.05, b: 0.4, turns: 3 },
        RA = (() => {
          const V = (g) => Math.min(1, g / 0.14) * Math.pow(1 - g, 0.75),
            r = [0];
          for (let g = 0; g < 200; g++) r.push(r[g] + V((g + 0.5) / 200));
          return (g) => {
            const C = aq((g - xq.a) / (xq.b - xq.a)) * 200,
              w = Math.min(199, Math.floor(C));
            return (xq.turns * VA * qq(r[w], r[w + 1], C - w)) / r[200];
          };
        })(),
        rV = (() => {
          const q = {
              legFL: { x: 14, z: 19 },
              legFR: { x: -14, z: 19 },
              legBL: { x: 14, z: -19 },
              legBR: { x: -14, z: -19 },
            },
            V = jA(Fq, {
              root: { yaw: -26 * B },
              chest: { y: 22 },
              pelvis: { y: 21 },
              head: { y: 42, yaw: -14 * B },
              tail: { side: 20 * B, curlSide: 40 * B },
              earL: { pitch: 8 * B },
              earR: { pitch: 8 * B },
            }),
            r = jA(jA(Fq, q), {
              chest: { y: 26 },
              pelvis: { y: 24 },
              head: { y: 48, pitch: -2 * B },
              earL: { pitch: 8 * B, splay: 14 * B },
              earR: { pitch: 8 * B, splay: 14 * B },
              tail: { lift: 30 * B, curlUp: 10 * B, side: -25 * B, curlSide: -95 * B },
              eyes: { dizzy: 0.7 },
            }),
            g = jA(jA(Fq, q), {
              root: { roll: -10 * B },
              chest: { x: 6, y: 24 },
              pelvis: { x: 3, y: 22 },
              head: { x: 12, y: 44, roll: -18 * B, pitch: 4 * B },
              tail: { lift: 45 * B, side: 25 * B, curlSide: 60 * B },
              eyes: { dizzy: 1 },
              legFR: { y: 9, x: -14, z: 21, curl: 0.3 },
              legBR: { y: 4 },
            }),
            C = jA(jA(Fq, q), {
              root: { roll: 13 * B, yaw: -10 * B },
              chest: { x: -6, y: 25 },
              pelvis: { x: -4, y: 22 },
              head: { x: -14, y: 45, roll: 20 * B, pitch: -6 * B },
              tail: { lift: 60 * B, side: -20 * B, curlSide: -50 * B },
              eyes: { dizzy: 1 },
              legFL: { y: 17, x: 18, z: 22, curl: 0.2 },
              legBL: { y: 9, x: 17 },
            }),
            w = jA(Fq, {
              root: { roll: 90 * B, yaw: -30 * B, x: 24, z: 6, y: 7 },
              chest: { y: 25, z: 11 },
              pelvis: { y: 25 },
              head: { x: -2, y: 38, z: 27, yaw: 8 * B, pitch: 40 * B },
              legFL: { x: 12, y: -6, z: 18 },
              legFR: { x: -6, y: -8, z: 23 },
              legBL: { x: 12, y: -6, z: -18 },
              legBR: { x: -6, y: -8, z: -23 },
              tail: { lift: 25 * B, side: -10 * B, curlUp: 25 * B, curlSide: 0 },
              eyes: { dizzy: 1 },
            }),
            L = jA(w, {
              root: { roll: 150 * B, yaw: -35 * B, x: 12, z: 9, y: 9 },
              head: { y: 34, yaw: -25 * B, pitch: 62 * B },
              legFL: { x: 24, y: -13, z: 13 },
              legFR: { x: -24, y: -9, z: 12 },
              legBL: { x: 26, y: -8, z: -22 },
              legBR: { x: -18, y: -13, z: -22 },
              tail: { side: 0, curlUp: -20 * B, curlSide: -55 * B },
            }),
            P = jA(L, {
              root: { roll: 162 * B, y: 13 },
              head: { pitch: 50 * B },
              legFL: { x: 28, y: -14, z: 18 },
              legBL: { x: 30, y: -8, z: -28 },
              legFR: { x: -23, y: -10 },
              legBR: { x: -21, y: -14 },
              tail: { curlUp: 20 * B },
            }),
            EA = jA(Fq, {
              root: { roll: 34 * B, yaw: -14 * B, x: 8, y: 3 },
              chest: { y: 18 },
              pelvis: { y: 17 },
              head: { x: 5, y: 37, z: 21, pitch: 14 * B, roll: -16 * B },
              eyes: { dizzy: 0.5 },
              legFL: { x: 15, z: 20 },
              legFR: { x: -6, z: 17 },
              legBL: { x: 14 },
              legBR: { x: -7 },
            }),
            Z = jA(jA(Fq, q), { chest: { y: 25 }, pelvis: { y: 23.5 }, head: { y: 46, pitch: 5 * B } });
          return Iq(
            [
              [0, Fq],
              [0.05, V],
              [0.13, r],
              [0.34, r],
              [0.43, g],
              [0.51, C],
              [0.57, w, true /* hit */],
              [0.61, P],
              [0.65, L],
              [0.82, L],
              [0.885, EA],
              [0.925, Z],
              [1, Fq],
            ],
            { tail: 0.02, earL: 0.012, earR: 0.012 },
          );
        })();
      function lV(q) {
        const V = q.root.x,
          r = q.root.z,
          g = Math.cos(q.root.roll),
          C = Math.sin(q.root.roll);
        q.root.x = q.root.z = 0;
        for (const w of ["pelvis", "chest", "head", "legFL", "legFR", "legBL", "legBR"])
          ((q[w].x += V * g), (q[w].y -= V * C), (q[w].z += r));
        return q;
      }
      function RV(q) {
        const V = lV(rV(q)),
          r = aq((q - xq.a) / (xq.b - xq.a)),
          g = RA(q),
          C = JA(q, 0.07, 0.43, 0.05);
        ((V.root.yaw += g),
          Pq(V, g, VA * 0.42, 0.5, 12, C, wq),
          (V.root.x += 3.5 * C * z(g / VA)),
          (V.root.z += 3.5 * C * rA(g / VA)),
          (V.root.roll += 6 * B * C * z(r * 3)),
          (V.head.roll += 9 * B * C * z(r * 3 - 0.12)));
        const w = JA(q, 0.64, 0.85, 0.05),
          L = (q - 0.64) / 0.115;
        return (
          (V.legFL.z += 3.5 * w * z(L)),
          (V.legBL.z += 3 * w * z(L - 0.3)),
          (V.legFR.z += 2 * w * z(L - 0.5)),
          (V.legBR.y += 2 * w * z(L - 0.2)),
          (V.head.roll += 7 * B * w * z(L * 0.5)),
          (V.tail.curlUp += 40 * B * $A(q, 0.745, 0.05)),
          (V.eyes.dizzy = QA(0.12, 0.2, q) * (1 - QA(0.885, 0.9, q))),
          iV(V, q, 0.885, 0.985, 3),
          (V.eyes.phase = q < 0.92 ? 3 * q * VA : 0),
          (V.fx.stars = QA(0.52, 0.6, q) * (1 - QA(0.85, 0.9, q))),
          (V.fx.phase = q < 0.95 ? lA(q * 3) : 0),
          V
        );
      }
      function eV(q, V) {
        const r = aq(V / 34),
          g = 0.5 - 0.5 * rA(2 * q),
          C = 0.5 - 0.5 * rA(q),
          w = jA(Fq, {
            pelvis: { x: 0, y: 32 - 2 * r, z: -20 - 1.5 * C },
            chest: { x: 0, y: 15.5 + 8 * r + 0.6 * g, z: 11 - C },
            head: {
              x: 0,
              y: 32 + 27 * r + 0.8 * g,
              z: 21 - 9 * r - C,
              yaw: 0,
              roll: 3 * B * z(q),
              pitch: (4 - 2 * r) * B,
            },
            earL: { pitch: 14 * B, splay: 8 * B },
            earR: { pitch: 14 * B, splay: 8 * B },
            tail: { lift: 74 * B, curlUp: 34 * B, side: 12 * B * z(q), curlSide: 34 * B * z(q - 0.14) },
          });
        for (const L of [1, -1]) {
          const P = w[L > 0 ? "legFL" : "legFR"],
            EA = w[L > 0 ? "legBL" : "legBR"];
          ((P.x = L * (6.5 - r)), (P.y = V), (P.z = gV.z), (P.curl = 0), (EA.z = -22));
        }
        return ((w.eyes.open = 1 - $A(q, 0.5, 0.05)), w);
      }
      const MV = (q) => eV(q, 0),
        M = {
          pelvis: { y: -1.5 },
          chest: { y: 3, z: 1.5 },
          head: { y: 6, z: 3, pitch: -19 * B },
          earL: { pitch: 20 * B, splay: 16 * B },
          earR: { pitch: 20 * B, splay: 16 * B },
          tail: { lift: 16 * B, curlUp: -22 * B },
        },
        _ = { up: 0.17, down: 0.72, end: 0.95 },
        hA = (q) => QA(0.03, _.up, q) * (1 - QA(_.down, _.end, q)) - 0.16 * $A(q, 0.03, 0.05);
      function d(q, V, r, g) {
        const C = V * (0.6 + 0.4 * r),
          w = aq(V),
          L = Math.max(0, V) * r;
        for (const P in M) for (const EA in M[P]) q[P][EA] += M[P][EA] * C;
        return (
          (q.mouth.open = Math.max(q.mouth.open, w * (0.62 + 0.38 * r) * (1 + 0.07 * Math.sin(g * 41)))),
          (q.head.x += 0.5 * L * Math.sin(g * 67)),
          (q.head.roll += 1.6 * B * L * Math.sin(g * 53)),
          (q.eyes.happy = Math.max(q.eyes.happy, QA(0.3, 0.7, V))),
          (q.fx.meow = Math.max(q.fx.meow, w)),
          (q.fx.loud = r),
          (q.fx.boil = Math.floor(g * 7) % 3),
          q
        );
      }
      function DA(q) {
        return d(OA(Fq), hA(q), 1, q * 1.1);
      }
      const n = aV({
        root: { pivotY: 22 },
        pelvis: { y: 18, z: -10 },
        chest: { y: 26, z: 0 },
        head: { y: 21, z: 14, pitch: 32 * B },
        legFL: { x: 7, y: 3, z: 6, curl: 1 },
        legFR: { x: -7, y: 3, z: 6, curl: 1 },
        legBL: { x: 9, y: 2, z: -2, curl: 1 },
        legBR: { x: -9, y: 2, z: -2, curl: 1 },
        tail: { lift: -115 * B, curlUp: -120 * B, ground: 0 },
      });
      function Y(q) {
        const V = OA(n),
          r = VA * q;
        V.root.pitch = r;
        const g = Math.pow(0.5 + 0.5 * Math.cos(r - 130 * B), 1.5);
        return (
          (V.earL.pitch = V.earR.pitch = (10 + 85 * g) * B),
          (V.root.y = 2 * g),
          (V.shadow.scale = 1 - 0.06 * g),
          V
        );
      }
      const s = {
          idle: { label: "Idle", duration: 4, loop: !0, frames: 32, pose: DV },
          walk: { label: "Walk", duration: 0.72, loop: !0, frames: 16, pose: (t) => motion.gaitPose(kinds[l], 0, t) },
          run: { label: "Run", duration: 0.44, loop: !0, frames: 12, pose: (t) => motion.gaitPose(kinds[l], 1, t) },
          sit: { label: "Sit", duration: 4, loop: !0, frames: 32, pose: tA },
          loading: { label: "Loading", duration: 3.2, loop: !0, frames: 32, pose: Qq },
          lieDown: { label: "Lie down", duration: 2.1, loop: !1, frames: 32, pose: Oq, next: "sleep" },
          sleep: { label: "Sleep", duration: 3.6, loop: !0, frames: 32, pose: Wq },
          wake: { label: "Wake up", duration: 2.8, loop: !1, frames: 42, pose: _q, next: "idle" },
          pawLeft: {
            label: "Left paw",
            duration: 0.42,
            loop: !1,
            frames: 16,
            pose: kA,
            next: "idle",
            hit: Tq,
            reach: { x: gV.x, z: gV.z },
          },
          pawRight: {
            label: "Right paw",
            duration: 0.42,
            loop: !1,
            frames: 16,
            pose: PA,
            next: "idle",
            hit: Tq,
            reach: { x: -gV.x, z: gV.z },
          },
          pawBoth: {
            label: "Both paws",
            duration: 0.52,
            loop: !1,
            frames: 20,
            pose: pq,
            next: "idle",
            hit: Tq,
            reach: { x: 0, z: gV.z },
          },
          spinFall: { label: "Spin and fall", duration: 3.6, loop: !1, frames: 48, pose: RV, next: "idle" },
          purr360: { label: "Purr and turn", duration: 2.6, loop: !1, frames: 40, pose: $q, next: "idle" },
          stretch: { label: "Stretch", duration: 2.8, loop: !0, frames: 24, pose: MV },
          meow: { label: "Meow", duration: 1.1, loop: !1, frames: 28, pose: DA, next: "idle" },
          roll: { label: "Roll", duration: 0.64, loop: !0, frames: 24, pose: Y },
        },
        t = {};
      let l = "cat";
      for (const q in s) {
        if (q === "walk" || q === "run") continue;
        const V = s[q].pose;
        s[q].pose = (r, g) => {
          const C = t[l] && t[l][q];
          return C ? C(r, g, V) : V(r, g);
        };
      }
      UA.CatClips = {
        own: t,
        get animal() {
          return l;
        },
        set animal(q) {
          l = q;
        },
        tools: {
          sin: z,
          cos: rA,
          clamp: aq,
          mix: qq,
          ss: QA,
          frac: lA,
          bump: $A,
          win: JA,
          clone: OA,
          over: jA,
          add: Gq,
          seq: Iq,
          DEG: B,
          TAU: VA,
        },
        clips: s,
        scream: d,
        meowAt: hA,
        MEOW: _,
        stretchAt: eV,
        names: Object.keys(s),
        get gaitKind() { return kinds[l]; },
      };
    })(modules),
    (function (UA) {
      "use strict";
      const B = UA.CatClips,
        { sin: VA, cos: z, max: QA, PI: OA } = Math;
      const {
          sin: wA,
          cos: Wq,
          clamp: tV,
          mix: fq,
          ss: Oq,
          frac: wV,
          bump: _q,
          win: iV,
          clone: Tq,
          over: gV,
          seq: uV,
          DEG: cA,
          TAU: lq,
        } = B.tools,
        _A = B.clips,
        SA = (() => {
          const s = B.animal;
          B.animal = "cat";
          const t = [_A.idle.pose(0), _A.sit.pose(0)];
          return ((B.animal = s), t);
        })(),
        ZA = SA[0],
        oA = SA[1],
        GA = (s, t, l, q) => {
          ((s.tail.side += q * wA(l * t)), (s.tail.curlSide += q * 1.1 * (wA(l * t - 0.16) + wA(0.16))));
        },
        kA = (s, t, l, q) => {
          s.mouth.open = QA(s.mouth.open, t * (0.5 + 0.1 * wA(q * l)));
        },
        PA = (s, t, l, q = 0) => {
          ((s.earL.splay += t), (s.earR.splay += l), (s.earL.pitch += q), (s.earR.pitch += q));
        },
        Uq = { legFL: 0, legBR: 0.04, legFR: 0.5, legBL: 0.54 };
      function pq(s, t, l, q, V, r) {
        for (const g in Uq) {
          const C = wV(t / l - Uq[g]),
            w = s[g];
          let L,
            P = 0,
            EA = 0;
          if (C < q) L = l * (q / 2 - C);
          else {
            const zA = (C - q) / (1 - q);
            ((L = l * q * (Oq(0, 1, zA) - 0.5)), (P = VA(OA * zA)), (EA = P * P));
          }
          L *= r;
          const Z = w.x,
            IA = w.z;
          ((w.x = Z * z(L) + IA * VA(L)),
            (w.z = IA * z(L) - Z * VA(L)),
            (w.y += V * r * P),
            (w.curl = QA(w.curl, 0.9 * r * EA)));
        }
      }
      function Pq(s, t, l, q, V) {
        if (t <= l || t >= q) return;
        const r = (t - l) / (q - l),
          g = Math.pow(VA(OA * r), 1.2),
          C = wA(V * r),
          w = wA(V * r - 0.17);
        ((s.head.roll += 17 * cA * g * C),
          (s.head.yaw += 14 * cA * g * C),
          (s.chest.roll += 6 * cA * g * wA(V * r - 0.1)),
          (s.pelvis.roll += 5 * cA * g * wA(V * r - 0.22)),
          PA(s, g * (0.55 - 0.5 * w), g * (0.55 + 0.5 * w)),
          (s.tail.side -= 0.3 * g * wA(V * r - 0.3)),
          (s.eyes.open *= 1 - 0.95 * Oq(0, 0.2, r) * (1 - Oq(0.8, 1, r))));
      }
      const wq = gV(ZA, {
        pelvis: { x: 0, y: 11.5, z: -15, roll: 0 },
        chest: { x: 0, y: 12, z: 6, roll: 0 },
        head: { x: 3, y: 21.8, z: 21, yaw: 20 * cA, pitch: 9 * cA, roll: 7 * cA },
        earL: { pitch: 0, splay: 0 },
        earR: { pitch: 0, splay: 0 },
        legFL: { x: 13, y: 0, z: 45, curl: 0 },
        legFR: { x: -9, y: 0, z: 43, curl: 0 },
        legBL: { x: 21, y: 0, z: -9, curl: 0 },
        legBR: { x: -20, y: 0, z: -10, curl: 0 },
        tail: { lift: -8 * cA, side: 66 * cA, curlUp: 0, curlSide: 62 * cA },
        eyes: { open: 0 },
        shadow: { scale: 1.05 },
      });
      function Bq(s) {
        const t = Tq(wq),
          l = 0.5 - 0.5 * Wq(s);
        ((t.root.squash = 1 + 0.035 * l),
          (t.chest.y += 1.4 * l),
          (t.pelvis.y += l),
          (t.head.y += 0.6 * (0.5 - 0.5 * Wq(s - 0.08))));
        const q = _q(s, 0.7, 0.03) + 0.7 * _q(s, 0.77, 0.03);
        return ((t.earL.splay += 0.25 * q), (t.tail.curlSide += 16 * cA * q), (t.fx.zzz = 1), (t.fx.phase = s), t);
      }
      const $q = Bq(0),
        xq = (() => {
          const s = gV(oA, { head: { pitch: 3 * cA } }),
            t = gV(ZA, {
              pelvis: { y: 21, z: -14 },
              chest: { y: 21, z: 11 },
              head: { y: 38, z: 21, yaw: 16 * cA, pitch: 17 * cA },
              tail: { lift: 34 * cA, curlUp: 40 * cA },
            }),
            l = gV($q, {
              pelvis: { y: 13 },
              chest: { y: 13.5, z: 6 },
              head: { x: 1, y: 33, z: 23, yaw: 12 * cA, pitch: 4 * cA, roll: 2 * cA },
              eyes: { open: 0.6 },
              fx: { zzz: 0 },
            }),
            q = gV($q, { root: { squash: 0.95 }, head: { y: 20.5 }, fx: { zzz: 0 } });
          return uV(
            [
              [0, ZA],
              [0.15, s],
              [0.19, s],
              [0.29, t],
              [0.6, t],
              [0.75, l],
              [0.81, gV(l, { head: { y: 32 } })],
              [0.92, q],
              [1, $q],
            ],
            { tail: 0.03, earL: 0.02, earR: 0.02, head: 0.015 },
          );
        })();
      function RA(s) {
        const t = xq(s),
          l = Oq(0.22, 0.68, s) * 0.45 + tV((s - 0.22) / 0.46) * 0.55,
          q = lq * l,
          V = iV(s, 0.21, 0.69, 0.08);
        ((t.root.yaw = q), pq(t, q, lq / 4, 0.56, 8, V));
        const r = (q / lq) * 4;
        return (
          (t.chest.y += 1.2 * V * Wq(2 * r)),
          (t.pelvis.y += 1.1 * V * Wq(2 * r - 0.2)),
          (t.head.y += 1.5 * V * Wq(2 * r - 0.15)),
          (t.pelvis.roll += 4 * cA * V * wA(r)),
          PA(t, 0.12 * V * (1 + Wq(2 * r - 0.3)), 0.12 * V * (1 + Wq(2 * r - 0.3))),
          PA(t, 0.35 * _q(s, 0.91, 0.06), 0.35 * _q(s, 0.91, 0.06)),
          (t.tail.side += 0.3 * iV(s, 0.02, 0.26, 0.06) * wA(s * 14)),
          (t.fx.zzz = Oq(0.93, 1, s)),
          (t.fx.phase = 0),
          t
        );
      }
      const rV = (() => {
        const s = gV($q, {
            head: { y: 30, z: 25, yaw: 10 * cA, pitch: 2 * cA, roll: 8 * cA },
            eyes: { open: 0.6 },
            fx: { zzz: 0 },
          }),
          t = gV(ZA, {
            pelvis: { y: 22, z: -15 },
            chest: { y: 17, z: 7 },
            head: { y: 37, z: 20, pitch: 4 * cA },
            legFL: { z: 24 },
            legFR: { z: 24 },
            eyes: { open: 0.7 },
          }),
          l = gV(ZA, {
            pelvis: { y: 32, z: -18 },
            chest: { y: 13, z: 7 },
            head: { y: 30, z: 20, pitch: -8 * cA },
            legFL: { x: 11, z: 38 },
            legFR: { x: -11, z: 38 },
            legBL: { x: 11, z: -18 },
            legBR: { x: -11, z: -18 },
            tail: { lift: 70 * cA },
            eyes: { open: 0 },
          }),
          q = gV(l, {
            pelvis: { y: 33.5, z: -19 },
            chest: { y: 11.5 },
            head: { y: 28.5, pitch: -15 * cA },
            legFL: { z: 40 },
            legFR: { z: 40 },
            mouth: { open: 0.75 },
          }),
          V = gV(ZA, { chest: { y: 30.5, z: 15 }, head: { y: 54, z: 24 }, eyes: { open: 0.8 } });
        return uV(
          [
            [0, $q],
            [0.13, s],
            [0.2, gV(s, { head: { y: 31, roll: -4 * cA } })],
            [0.34, t],
            [0.46, l],
            [0.59, q],
            [0.72, V],
            [0.92, ZA],
            [1, ZA],
          ],
          { tail: 0.03, earL: 0.02, earR: 0.02 },
        );
      })();
      function lV(s) {
        const t = rV(s);
        return (
          (t.fx.zzz = 1 - Oq(0, 0.09, s)),
          (t.fx.phase = 0),
          (t.legFL.y += 4 * _q(s, 0.27, 0.05) + 3 * _q(s, 0.4, 0.05) + 5 * _q(s, 0.66, 0.05)),
          (t.legFR.y += 4 * _q(s, 0.31, 0.05) + 3 * _q(s, 0.43, 0.05) + 5 * _q(s, 0.7, 0.05)),
          (t.eyes.open *= 1 - _q(s, 0.17, 0.03)),
          Pq(t, s, 0.71, 0.9, 4),
          (t.tail.side += 0.45 * iV(s, 0.46, 0.7, 0.06) * wA(s * 20) + 0.4 * iV(s, 0.88, 1, 0.05) * wA(s * 20)),
          t
        );
      }
      function RV(s, t, l) {
        const q = l(s, t),
          V = tV(t / 34);
        return (
          (q.head.y += 3.5 - 2 * V),
          (q.head.pitch -= 9 * cA),
          (q.head.roll += 5 * cA * wA(s)),
          (q.pelvis.y += 1.2 * (0.5 - 0.5 * Wq(4 * s))),
          (q.earL.pitch = q.earR.pitch = 0.04),
          (q.earL.splay = q.earR.splay = 0.08 + 0.06 * Wq(4 * s - 0.2)),
          (q.tail.side = 0),
          (q.tail.curlSide = 0),
          GA(q, s, 8, 34 * cA),
          (q.pelvis.x += 1.5 * wA(8 * s - 0.1)),
          kA(q, 1, s, 8),
          q
        );
      }
      function eV(s, t, l, q, V) {
        const r = q / 0.36,
          g = Math.pow(0.5 - 0.5 * Wq(r - 0.02), 0.7),
          C = tV(t),
          w = s.mouth.open,
          L = s.eyes.happy;
        ((s.mouth.open = 0),
          V(s, t * (0.3 + 0.7 * g), l, q),
          (s.mouth.open = fq(w, C * (0.3 + 0.75 * g) * (0.7 + 0.3 * l), Oq(0, 0.3, C))),
          (s.fx.meow = QA(s.fx.meow, C)),
          (s.eyes.happy = QA(L, Oq(0.3, 0.7, C))));
        const P = C * (0.55 + 0.45 * l);
        return (
          (s.head.pitch -= 5 * cA * P * g),
          (s.head.z += 2.5 * P * g),
          (s.chest.y += 1.5 * P * g),
          (s.pelvis.y -= P * g),
          (s.earL.pitch = s.earR.pitch = fq((s.earL.pitch + s.earR.pitch) / 2, 0.15, C)),
          (s.earL.splay = s.earR.splay =
            fq((s.earL.splay + s.earR.splay) / 2, 0.1 + 0.6 * Math.pow(0.5 - 0.5 * Wq(r - 0.2), 0.7), C)),
          s
        );
      }
      const MV = B.scream,
        M = B.stretchAt,
        _ = () => B.animal === "dog" || B.animal === "pug" || B.animal === "dachshund";
      ((B.scream = (s, t, l, q) => (_() ? eV(s, t, l, q, MV) : MV(s, t, l, q))),
        (B.stretchAt = (s, t) => (_() ? n(RV(s, t, M), "stretch", s) : M(s, t))),
        (B.own.dog = {
          idle(s, t, l) {
            const q = l(s);
            return (
              GA(q, s, 9, 24 * cA),
              (q.head.roll += 12 * cA * iV(s, 0.4, 0.8, 0.09)),
              (q.head.y -= iV(s, 0.4, 0.8, 0.09)),
              (q.pelvis.x += 0.8 * wA(9 * s)),
              q
            );
          },
          sit(s, t, l) {
            const q = l(s),
              V = iV(s, 0.05, 0.93, 0.05);
            return (
              (q.earR.splay = q.earR.pitch = 0),
              (q.tail.curlSide = -100 * cA),
              (q.tail.side = 128 * cA),
              (q.tail.curlUp = 0),
              GA(q, s, 10, 17 * cA),
              (q.chest.y += 0.5 * V * (0.5 - 0.5 * Wq(16 * s))),
              kA(q, V, s, 16),
              (q.head.pitch -= 4 * cA * V),
              q
            );
          },
          loading(s, t, l) {
            const q = l(s),
              V = iV(s, 0.1, 0.48, 0.08),
              r = iV(s, 0.56, 0.94, 0.08);
            return (
              (q.head.roll += 3 * cA * V - 17 * cA * r),
              (q.head.pitch += 7 * cA),
              (q.head.x += 1.5 * V - 2 * r),
              (q.head.yaw -= 8 * cA * r),
              (q.earL.splay = q.earR.splay = 0),
              PA(
                q,
                0.14 * (_q(s, 0.19, 0.07) + _q(s, 0.65, 0.07)),
                0.14 * (_q(s, 0.19, 0.07) + _q(s, 0.65, 0.07)),
              ),
              (q.tail.curlSide = -100 * cA),
              (q.tail.side = 128 * cA),
              GA(q, s, 5, 13 * cA),
              q
            );
          },
          lieDown: RA,
          sleep: Bq,
          wake: lV,
          purr360(s, t, l) {
            const q = l(s),
              V = iV(s, 0.05, 0.97, 0.09),
              r = 0.5 + 0.5 * Wq(12 * s - 0.2);
            ((q.fx.purr = 0),
              (q.tail.wave = 0),
              (q.tail.curlSide = 0),
              (q.tail.lift = fq(q.tail.lift, 62 * cA, V)),
              (q.tail.curlUp = fq(q.tail.curlUp, 45 * cA, V)),
              (q.tail.side = 0));
            const g = V * wA(12 * s);
            return (
              (q.tail.side += 42 * cA * g),
              (q.tail.curlSide += 50 * cA * V * wA(12 * s - 0.15) + ZA.tail.curlSide * (1 - V)),
              (q.pelvis.x += 2.6 * g),
              (q.pelvis.roll -= 6 * cA * g),
              (q.chest.x -= 1.2 * g),
              PA(q, 0.1 * V + 0.4 * V * r, 0.1 * V + 0.4 * V * r),
              kA(q, iV(s, 0.1, 0.92, 0.07), s, 9),
              q
            );
          },
          spinFall(s, t, l) {
            const q = l(s),
              V = iV(s, 0.07, 0.46, 0.06);
            return (
              PA(q, 0.75 * V, 0.75 * V),
              (q.earL.pitch *= 1 - V),
              (q.earR.pitch *= 1 - V),
              kA(q, iV(s, 0.6, 0.87, 0.04), s, 14),
              q
            );
          },
          stretch: (s) => B.stretchAt(s, 0),
          meow: (s) => B.scream(Tq(ZA), B.meowAt(s), 1, s * 1.1),
          roll(s, t, l) {
            const q = l(s),
              V = Math.pow(0.5 + 0.5 * z(lq * s - 130 * cA), 1.5);
            return (
              (q.root.y = 2 * V),
              (q.shadow.scale = 1 - 0.06 * V),
              (q.earL.pitch = q.earR.pitch = 2),
              (q.earL.splay = q.earR.splay = -0.1),
              q
            );
          },
        }));
      const hA = {},
        d = { dog: {} },
        DA = {
          idle: [9, 0.34],
          sit: [10, 0.36],
          loading: [5, 0.26],
          stretch: [8, 0.5],
          purr360: [12, 0.6, 0.05, 0.97],
          wake: [20, 0.4, 0.46, 1],
          lieDown: [14, 0.3, 0.02, 0.26],
        };
      function n(s, t, l) {
        const q = d[B.animal];
        if (!q) return s;
        if (!q.curl) return (q.trait && q.trait(s, t, l)) || s;
        const V = DA[t],
          r = V ? V[1] * (V[2] == null ? 1 : iV(l, V[2], V[3], 0.06)) : 0,
          g = V ? wA(V[0] * l) * r : 0,
          C = V ? (wA(V[0] * l - 0.12) - (V[2] == null ? wA(-0.12) : 0)) * r : 0;
        return (
          Object.assign(s.tail, {
            lift: q.curl.lift,
            curlUp: q.curl.up,
            side: q.curl.side + g,
            curlSide: q.curl.out + 0.5 * C,
            wave: 0,
            phase: 0,
            ground: 0,
          }),
          (q.trait && q.trait(s, t, l)) || s
        );
      }
      function Y(s, t) {
        d[s] = t;
        const l = B.own.dog,
          q = (B.own[s] = {});
        for (const V of B.names)
          q[V] =
            V === "stretch"
              ? l.stretch
              : V === "meow"
                ? (r) =>
                    B.scream(
                      q.idle(0, 0, () => Tq(ZA)),
                      B.meowAt(r),
                      1,
                      r * 1.1,
                    )
                : (r, g, C) => n(l[V] ? l[V](r, g, C) : C(r, g), V, r);
      }
      (Y("pug", {
        curl: { lift: 0.05, up: 5.5, side: 0, out: 0.12 },
        trait(s, t, l) {
          if (t === "sit" || t === "loading") { s.tail.lift = 0; s.tail.curlUp = 4.4; }
          if (t === "roll") { s.tail.lift = 1.4; s.tail.curlUp = 6; }
          if (t === "sit") s.head.roll += 17 * cA * iV(l, 0.2, 0.44, 0.05) - 15 * cA * iV(l, 0.58, 0.8, 0.05);
        },
      }),
        Y("dachshund", {
          trait(s, t, l) {
            if (t === "idle") {
              const q = iV(l, 0.28, 0.92, 0.25);
              ((s.head.roll -= 12 * cA * q),
                (s.head.y -= 7 * q),
                (s.head.z += 2 * q),
                (s.head.pitch += cA * q * (17 + 4 * wA(9 * l))),
                (s.head.yaw += 14 * cA * q * wA(4 * l)));
            }
            if (t === "roll") {
              for (const q of ["pelvis", "chest", "head"]) ((s[q].y += 10), (s[q].z += q === "pelvis" ? 8 : -8));
              ((s.head.z -= 4), (s.head.pitch += 0.25));
            }
          },
        }));
    })(modules),
    (function (UA) {
      "use strict";
      const B = UA.CatClips,
        { sin: VA, cos: z, sqrt: rA, max: aq, min: qq, abs: QA, PI: lA, hypot: $A } = Math,
        JA = lA * 2,
        OA = B.tools,
        { clamp: jA, mix: Gq, ss: Iq, bump: IV, win: yq, clone: DV, over: Fq, add: gq, seq: Eq, DEG: fA } = OA;
      const cA = (M, _, hA, d, DA) => (
          (M.tail.phase = 1.5 * yq(_, hA, d, (d - hA) * 0.25) * OA.sin((DA * (_ - hA)) / (d - hA))),
          M
        ),
        lq = (M, _, hA) => {
          if (hA) for (const d in _) for (const DA in _[d]) M[d][DA] += _[d][DA] * hA;
          return M;
        },
        _A = (M, _) => {
          const hA = {};
          for (const d in M) {
            hA[d] = {};
            for (const DA in M[d]) hA[d][DA] = M[d][DA] - _[d][DA];
          }
          return hA;
        },
        SA = (M) => {
          const _ = B.animal;
          B.animal = "cat";
          const hA = B.clips[M].pose(0);
          return ((B.animal = _), hA);
        },
        ZA = (M) => (
          gq(M, { pelvis: { y: 2 }, chest: { y: 6 }, head: { y: 5, roll: -0.05 } }),
          Object.assign(M.legFL, { x: 5.4, y: 21, z: 20.5, curl: 0.4 }),
          Object.assign(M.legFR, { x: -5.4, y: 21, z: 20.5, curl: 0.4 }),
          M
        ),
        oA = (M, _, hA) => {
          const d = cA(hA(M), M, 0.08, 0.26, 5);
          return (
            M > 0.6 && cA(d, M, 0.76, 0.96, 6),
            (d.tail.wave = 0.75 * yq(M, 0.36, 0.72, 0.08) * (0.85 + 0.15 * OA.cos(8 * M))),
            d
          );
        },
        GA = (M, _, hA) => {
          const d = cA(ZA(hA(M)), M, 0.06, 0.34, 9);
          M > 0.5 && cA(d, M, 0.62, 0.94, 10);
          const DA = yq(M, 0.62, 0.94, 0.08) * OA.sin(5 * M),
            n = yq(M, 0.08, 0.36, 0.08);
          return (
            (d.legFL.y += 1.5 * DA),
            (d.legFR.y -= 1.5 * DA),
            (d.head.y += 1.5 * n),
            (d.head.pitch -= 7 * fA * n),
            d
          );
        },
        kA = (M, _, hA) => {
          const d = ZA(hA(M)),
            DA = OA.sin(4 * M);
          return ((d.legFL.y += 0.8 * DA), (d.legFR.y += 0.8 * DA), (d.head.y += 0.5 * DA), cA(d, M, 0, 1, 16));
        },
        PA = (M) => (
          Object.assign(M.pelvis, { x: 2, y: 22, z: -7 }),
          Object.assign(M.chest, { x: 0, y: 19, z: 3 }),
          Object.assign(M.head, { x: 3, y: 8, z: 7, yaw: 38 * fA, pitch: 20 * fA, roll: 8 * fA }),
          Object.assign(M.legFL, { x: 12, z: 6, curl: 0 }),
          Object.assign(M.legFR, { x: -5, z: 9, curl: 0 }),
          (M.tail.ground = 0),
          Object.assign(M.legBL, { x: 11, z: 2 }),
          Object.assign(M.legBR, { x: -9, z: -6 }),
          M
        ),
        Uq = (M, _, hA) => {
          const d = hA(M),
            DA = 0.5 - 0.5 * OA.cos(M);
          return (PA(d), (d.pelvis.y += 3 * DA), (d.chest.y += 3 * DA), (d.head.y += 1.2 * DA), d);
        },
        pq = _A(PA(SA("sleep")), SA("sleep")),
        Pq = _A(ZA(SA("sit")), SA("sit")),
        wq = (M, _, hA) => lq(lq(hA(M), Pq, Iq(0.05, 0.24, M) * (1 - Iq(0.36, 0.56, M))), pq, Iq(0.56, 0.9, M)),
        Bq = (M, _, hA) => lq(hA(M), pq, 1 - Iq(0.06, 0.32, M)),
        RA = (M) => Math.atan2(VA(M), z(M)),
        rV = (() => {
          const M = SA("idle"),
            _ = ZA(
              Fq(SA("sit"), {
                head: { x: 0, z: 13, yaw: 0, roll: 0, pitch: 6 * fA },
                legBL: { x: 13, z: 8 },
                legBR: { x: -13, z: 8 },
                tail: M.tail,
              }),
            ),
            hA = Fq(M, { pelvis: { y: 20 }, chest: { y: 24 }, head: { y: 44 } });
          return Eq([
            [0, M],
            [0.06, hA],
            [0.2, _],
            [0.84, _],
            [1, M],
          ]);
        })(),
        lV = (M, _, hA) => {
          const d = rV(M),
            DA = hA(M),
            n = -0.9 * RA(_ ?? -lA / 4),
            Y = yq(M, 0.2, 0.86, 0.08),
            s = (6 * (M - 0.2)) / 0.66;
          d.root.yaw = n * Iq(0.06, 0.2, M) * (1 - Iq(0.86, 0.98, M));
          const t = (IV(M, 0.13, 0.07) + IV(M, 0.92, 0.06)) * qq(1, 0.35 + QA(n));
          ((d.root.y = 9 * t), (d.shadow.scale = 1 - 0.1 * t));
          for (const l of [1, -1]) {
            const q = l > 0 ? d.legFL : d.legFR,
              V = OA.sin(s + (l > 0 ? 0 : 0.08));
            ((q.x += l * (7.5 - 1.5 * V) * Y),
              (q.y += (10 + 6 * V) * Y),
              (q.z += (8 + 2 * V) * Y),
              (q.curl = Gq(q.curl, 0.3, Y)));
          }
          return (
            (d.head.pitch += (7 + 6 * OA.sin(s - 0.1)) * fA * Y),
            (d.head.roll = 5 * fA * Y * OA.sin(s / 2)),
            (d.head.y -= 1.5 * Y * OA.sin(s)),
            (d.eyes.happy = DA.eyes.happy),
            Object.assign(d.fx, DA.fx),
            d
          );
        },
        RV = Fq(SA("roll"), {
          root: { pivotY: 20.5, pitch: 0, y: 0 },
          pelvis: { y: 26, z: -2 },
          chest: { y: 26, z: 2 },
          head: { y: 20, z: 3, pitch: 20 * fA },
          earL: { pitch: 1.5, splay: 0 },
          earR: { pitch: 1.5, splay: 0 },
          shadow: { scale: 1 },
          legFL: { x: 7.5, y: 10, z: 11 },
          legFR: { x: -7.5, y: 10, z: 11 },
          legBL: { x: 10, y: 8, z: -3 },
          legBR: { x: -10, y: 8, z: -3 },
        }),
        eV = (M) => {
          const _ = DV(RV);
          return ((_.root.pitch = JA * M), _);
        },
        MV = (M, _, hA) => {
          const d = hA(M),
            DA = Iq(0.5, 0.57, M) * (1 - Iq(0.86, 0.91, M));
          ((d.root.pivotY = 20.5 * Iq(0, 0.05, M) * (1 - Iq(0.95, 1, M))),
            (d.root.y *= 1 - DA),
            (d.tail.ground = 1 - DA));
          for (const n of ["legFL", "legFR", "legBL", "legBR"]) {
            const Y = d[n];
            ((Y.y = Y.y < 0 ? 0.45 * Y.y : Y.y), (Y.x *= 1 - 0.35 * DA), (Y.z *= 1 - 0.2 * DA));
          }
          return d;
        };
      B.own.hamster = {
        idle: oA,
        sit: GA,
        loading: kA,
        lieDown: wq,
        sleep: Uq,
        wake: Bq,
        purr360: lV,
        roll: eV,
        spinFall: MV,
      };
    })(modules),
    (function (UA) {
      "use strict";
      const B = UA.CatClips,
        { sin: VA, cos: z, sqrt: rA, max: aq, min: qq, abs: QA, PI: lA, hypot: $A } = Math,
        JA = lA * 2,
        OA = B.tools,
        {
          clamp: jA,
          mix: Gq,
          ss: Iq,
          bump: IV,
          win: yq,
          clone: DV,
          over: Fq,
          add: gq,
          seq: Eq,
          DEG: eq,
        } = OA;
      const ZA = OA.sin,
        oA = OA.cos,
        GA = (n, Y, s) => {
          if (s) for (const t in Y) for (const l in Y[t]) n[t][l] += Y[t][l] * s;
          return n;
        },
        kA = (n, Y) => {
          const s = {};
          for (const t in n) {
            s[t] = {};
            for (const l in n[t]) s[t][l] = n[t][l] - Y[t][l];
          }
          return s;
        },
        PA = (n) => {
          const Y = B.animal;
          B.animal = "cat";
          const s = B.clips[n].pose(0);
          return ((B.animal = Y), s);
        },
        Uq = {},
        pq = (n, Y, s = 0) => (
          (n.earL.pitch += Y),
          (n.earR.pitch += Y),
          (n.earL.splay += s),
          (n.earR.splay += s),
          n
        ),
        Pq = (n, Y, s) => ((n.tail.wave = 0), (n.tail.phase = JA * s * Y), n);
      Uq.idle = (n, Y, s) => {
        const t = Pq(s(n), n, 14),
          l = yq(n, 0.66, 0.92, 0.06);
        return ((t.earR.splay += 0.3 * l), (t.earR.pitch += 0.2 * l), pq(t, 0.04 * (1 - oA(n))), t);
      };
      const xq = (n) => gq(n, { pelvis: { y: 1 }, chest: { y: 1 }, head: { y: 1, roll: -0.06 } });
      ((Uq.sit = (n, Y, s) => {
        const t = Pq(xq(s(n)), n, 14),
          l = yq(n, 0.14, 0.36, 0.05),
          q = yq(n, 0.58, 0.86, 0.05);
        return (
          (t.earL.splay += 0.45 * l),
          (t.earL.pitch += 0.25 * l),
          (t.earR.splay += 0.45 * q),
          (t.earR.pitch += 0.3 * q),
          (t.head.yaw += 5 * eq * (l - q)),
          t
        );
      }),
        (Uq.loading = (n, Y, s) => {
          const t = Pq(xq(s(n)), n, 12);
          for (const l of [1, -1]) {
            const q = l > 0 ? t.earL : t.earR,
              V = 2 * n + (l > 0 ? 0 : 0.5);
            ((q.pitch += 0.38 - 0.38 * oA(V)), (q.splay += 0.1 - 0.1 * oA(V - 0.08)));
          }
          return ((t.tail.wave = 0), t);
        }));
      const RA = (n) => (
        Object.assign(n.pelvis, { x: 1, y: 20, z: -11 }),
        Object.assign(n.chest, { x: 0, y: 14.5, z: 7 }),
        Object.assign(n.head, { x: 1, y: 26, z: 17, yaw: 14 * eq, pitch: 7 * eq, roll: 4 * eq }),
        Object.assign(n.legFL, { x: 7, z: 14, curl: 0.4 }),
        Object.assign(n.legFR, { x: -6, z: 15, curl: 0.4 }),
        Object.assign(n.legBL, { x: 11, z: -1, curl: 0 }),
        Object.assign(n.legBR, { x: -11, z: -1, curl: 0 }),
        Object.assign(n.earL, { pitch: 1.42, splay: -0.1 }),
        Object.assign(n.earR, { pitch: 1.42, splay: -0.1 }),
        (n.tail.wave = 0.45),
        (n.tail.phase = 0),
        n
      );
      Uq.sleep = (n, Y, s) => {
        const t = s(n),
          l = 0.5 - 0.5 * oA(n),
          q = IV(n, 0.72, 0.03) + 0.6 * IV(n, 0.79, 0.03);
        return (
          RA(t),
          (t.pelvis.y += 2 * l),
          (t.chest.y += 2 * l),
          (t.head.y += 1.6 * (0.5 - 0.5 * oA(n - 0.08))),
          (t.earL.pitch -= 0.25 * q),
          t
        );
      };
      const rV = kA(
          Uq.sleep(0, 0, () => PA("sleep")),
          PA("sleep"),
        ),
        lV = kA(xq(PA("sit")), PA("sit"));
      ((Uq.lieDown = (n, Y, s) => {
        const t = GA(GA(s(n), lV, Iq(0.05, 0.24, n) * (1 - Iq(0.36, 0.56, n))), rV, Iq(0.5, 0.88, n));
        return ((t.tail.phase = JA * 6 * qq(1, n / 0.8)), (t.tail.wave = 0.45 * Iq(0.5, 0.88, n)), t);
      }),
        (Uq.wake = (n, Y, s) => {
          const t = GA(s(n), rV, 1 - Iq(0.04, 0.3, n));
          return (
            (t.tail.phase = JA * 9 * n),
            (t.tail.wave = 0.45 * (1 - Iq(0.04, 0.3, n)) + 0.3 * yq(n, 0.4, 0.68, 0.1)),
            pq(t, 0.6 * yq(n, 0.4, 0.68, 0.1)),
            t
          );
        }));
      const RV = (n, Y, s) => {
        const t = s(n, Y);
        ((t.tail.wave = 0), (t.tail.phase = JA * 2 * n));
        const l = 0.35 * IV(n, 0.3, 0.14) - 0.3 * IV(n, 0.47, 0.1);
        return (pq(t, l), (t.tail.wave = 0.9 * l), t);
      };
      Uq.pawLeft = Uq.pawRight = Uq.pawBoth = RV;
      const eV = (() => {
        const n = PA("idle"),
          Y = Fq(n, { pelvis: { y: 19 }, chest: { y: 20 }, head: { y: 41, pitch: 5 * eq } }),
          s = Fq(n, {
            pelvis: { y: 31, z: -19 },
            chest: { y: 33, z: 17 },
            head: { y: 58, z: 26, pitch: -10 * eq },
            legFL: { y: 7, z: 24, curl: 0.5 },
            legFR: { y: 7, z: 24, curl: 0.5 },
            legBL: { y: 3, z: -27 },
            legBR: { y: 3, z: -27 },
          }),
          t = Fq(xq(PA("sit")), {
            head: { x: 0, yaw: 0.1, roll: 0 },
            legBL: { x: 11, z: -10 },
            legBR: { x: -11, z: -10 },
            legFL: { x: 8.6, z: 17 },
            legFR: { x: -8.6, z: 17 },
            pelvis: { y: 17, z: -11 },
          });
        return Eq([
          [0, n],
          [0.09, Y],
          [0.2, s],
          [0.36, Y],
          [0.42, Y],
          [0.53, s],
          [0.69, Y],
          [0.77, t],
          [0.88, t],
          [1, n],
        ]);
      })();
      ((Uq.purr360 = (n, Y, s) => {
        const t = eV(n),
          l = s(n),
          q = s(n).fx;
        let V = 0,
          r = 0,
          g = 0;
        for (const w of [0.12, 0.45]) {
          const L = jA((n - w) / 0.23);
          ((V += 4 * L * (1 - L)),
            (r += lA * Iq(0, 1, L)),
            (g += (w < 0.3 ? 1 : -1) * VA(JA * L) * (L > 0 && L < 1 ? 1 : 0) * VA(lA * L)));
        }
        ((t.root.yaw = r),
          (t.root.y = 27 * V),
          (t.shadow.scale = 1 - 0.3 * V),
          (t.shadow.alpha = 1 - 0.45 * V),
          (t.pelvis.roll = 0.5 * g),
          (t.chest.roll = -0.3 * g),
          (t.root.roll = 0.26 * g),
          (t.head.roll += 0.35 * g),
          (t.legBL.x += 7 * g),
          (t.legBR.x += 7 * g));
        const C = (w) => {
          let L = 0;
          for (const P of [0.12, 0.45])
            L += 0.55 * IV(w, P + 0.05, 0.07) - 0.35 * IV(w, P + 0.18, 0.07) + 0.45 * IV(w, P + 0.27, 0.05);
          return L;
        };
        return (
          pq(t, C(n) + 0.12 * yq(n, 0.74, 0.95, 0.06), 0.25 * V),
          (t.tail.wave = 1.2 * C(n - 0.02) * yq(n, 0.02, 0.98, 0.04)),
          (t.tail.phase = JA * 8 * n),
          (t.eyes.happy = l.eyes.happy),
          Object.assign(t.fx, q),
          t
        );
      }),
        (Uq.spinFall = (n, Y, s) => {
          const t = s(n),
            l = Iq(0.5, 0.57, n) * (1 - Iq(0.86, 0.91, n)),
            q = yq(n, 0.07, 0.46, 0.08),
            V = 0.3 * ZA((n - 0.64) / 0.115) * yq(n, 0.62, 0.86, 0.05);
          ((t.root.pivotY = 20 * Iq(0, 0.05, n) * (1 - Iq(0.95, 1, n))), (t.root.y *= 1 - l));
          for (const r of ["legFL", "legFR", "legBL", "legBR"]) {
            const g = t[r];
            ((g.y = g.y < 0 ? 0.6 * g.y : g.y), (g.x *= 1 - 0.3 * l), (g.z *= 1 - 0.15 * l));
          }
          return (
            pq(t, 0.35 * q + 0.5 * l + V, 1 * q + 0.25 * l),
            (t.tail.wave = 0.2 * q + V),
            (t.tail.phase = 0),
            (t.tail.ground = 1),
            t
          );
        }));
      const MV = Fq(PA("roll"), {
        root: { pivotY: 21, pitch: 0, y: 0 },
        pelvis: { y: 23.5, z: -4 },
        chest: { y: 25.5, z: 3 },
        head: { y: 24, z: 5, pitch: 22 * eq },
        earL: { pitch: 1.95, splay: -0.05 },
        earR: { pitch: 1.95, splay: -0.05 },
        shadow: { scale: 1 },
        tail: { wave: 1.3, phase: 0, ground: 0 },
        legFL: { x: 7, y: 9, z: 10 },
        legFR: { x: -7, y: 9, z: 10 },
        legBL: { x: 9, y: 8, z: 0 },
        legBR: { x: -9, y: 8, z: 0 },
      });
      Uq.roll = (n) => {
        const Y = DV(MV);
        return ((Y.root.pitch = JA * n), Y);
      };
      const M = (n) => {
        let Y = 0,
          s = 0;
        const t = Math.round((n - 0.12) / 0.36);
        for (let l = aq(0, t - 1); l <= t + 1; l++) {
          if (l % 3 === 2) continue;
          const q = n - 0.12 - 0.36 * l;
          (q > -0.12 && q < 0 && (Y += q < -0.05 ? Iq(-0.12, -0.05, q) : 1 - ((q + 0.05) / 0.05) ** 2),
            q >= 0 && q < 0.24 && (s += Iq(0, 0.03, q) * (1 - q / 0.24) ** 2 * z(q * 26)));
        }
        return [Y, s];
      };
      function _(n, Y, s, t) {
        const l = jA(Y),
          q = Iq(0, 0.1, Y) * (0.6 + 0.4 * s),
          [V, r] = M(t);
        ((n.pelvis.y += (-2.5 * l + 7 * V - 3.5 * r) * q),
          (n.pelvis.roll += 0.14 * V * q),
          (n.chest.y += (2.5 * l - 1.6 * r) * q),
          (n.head.y += (3.5 * l - 2.4 * r) * q),
          (n.head.pitch -= 5 * eq * l * q),
          (n.legBL.y += 22 * V * q),
          (n.legBL.z -= 5 * V * q),
          (n.legBL.x += 3 * V * q));
        for (const g of [n.earL, n.earR])
          ((g.pitch = Gq(g.pitch, 0.02 + 0.16 * r * s, l)), (g.splay = Gq(g.splay, -0.06 + 0.05 * r, l)));
        return (
          (n.tail.wave = Gq(n.tail.wave, 0.35 * r * s, l)),
          (n.eyes.open = aq(n.eyes.open, Gq(n.eyes.open, 1.12, l))),
          (n.fx.meow = aq(n.fx.meow, l)),
          (n.fx.loud = s),
          (n.fx.boil = Math.floor(t * 7) % 3),
          n
        );
      }
      const hA = B.scream;
      B.scream = (n, Y, s, t) => (B.animal === "rabbit" ? _(n, Y, s, t) : hA(n, Y, s, t));
      const d = PA("idle");
      Uq.meow = (n) => {
        const Y = _(DV(d), B.meowAt(n), 1, n * 1.1);
        return ((Y.tail.phase = JA * 3 * n), Y);
      };
      const DA = B.stretchAt;
      ((B.stretchAt = (n, Y) => {
        const s = DA(n, Y);
        return (
          B.animal !== "rabbit" ||
            ((s.pelvis.y -= 3 - 2.4 * jA(Y / 32)),
            pq(s, 1.05 - 0.4 * jA(Y / 34) + 0.05 * ZA(n)),
            (s.tail.wave = 0.15),
            (s.tail.phase = JA * 10 * n)),
          s
        );
      }),
        (Uq.stretch = (n) => B.stretchAt(n, 0)),
        (B.own.rabbit = Uq));
    })(modules),
    (function (UA) {
      "use strict";
      const aV = UA.CatPose,
        B = () => UA.CatClips,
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
        iq = aV.wrap,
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
      function gV() {
        const lq = B().clips,
          _A = { C: lq },
          SA = (GA, kA, PA, Uq) => {
            let pq = kA,
              Pq = 1e9;
            for (let wq = 0; wq <= 80; wq++) {
              const Bq = fA(kA, PA, wq / 80),
                $q = lq[GA].pose(Bq);
              let xq = 0;
              for (const RA of ["pelvis", "chest", "head"])
                for (const rV of ["x", "y", "z"]) xq += ($q[RA][rV] - Uq[RA][rV]) ** 2;
              xq < Pq && ((Pq = xq), (pq = Bq));
            }
            return pq;
          };
        _A.sitAt = SA("lieDown", 0, 0.6, lq.sit.pose(0));
        const ZA = lq.idle.pose(0);
        _A.riseAt = 0.35;
        for (let GA = 0; GA <= 100; GA++)
          if (lq.wake.pose(GA / 100).pelvis.y > 0.8 * ZA.pelvis.y) {
            _A.riseAt = GA / 100;
            break;
          }
        const oA = lq.pawLeft;
        return (
          (_A.hit = oA.hit || 0.4),
          (_A.reach = ((oA.reach && oA.reach.z) || lq.pawLeft.pose(_A.hit).legFL.z) + 1.8),
          (_A.spin =
            ((lq.loading.pose(0.02).spinner.phase - lq.loading.pose(0).spinner.phase + 1) % 1) /
            0.02 /
            lq.loading.duration),
          (_A.spin0 = lq.loading.pose(0).spinner.phase),
          _A
        );
      }
      function uV(lq) {
        const _A = Object.assign({ x: 0, y: 0, scale: 1, reducedMotion: !1, heading: HA }, lq),
          SA = gV(),
          ZA = SA.C,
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
          const I = B().MEOW,
            E = B().meowAt;
          if (((tq.to = i), tq.t > I.down)) {
            const S = E(tq.t);
            let U = 0.05,
              m = I.up;
            for (let D = 0; D < 12; D++) {
              const u = (U + m) / 2;
              E(u) < S ? (U = u) : (m = u);
            }
            tq.t = U;
          } else tq.t > I.up && (tq.t = I.up);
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
        // Mode, filtered speed, idle phase, slip and the two grip coordinates.
        const gait = new Float64Array(6);
        function stopGait(restart = true) {
          nA = "idle";
          if (restart) gait[2] = 0;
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
            +(pA.name === "idle"), +kA, +!!mA, +!!Z, ZA.idle.duration);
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
          let $;
          const KA = pA.name;
          if (KA === "idle") {
            const resting = nA === "idle" || (kA && gait[3] > 0);
            // Only materialize a script pose for species overrides or an overlay.
            if (!j && !mA && !tq && (!resting || B().animal === "cat")) $ = null;
            else if (resting) $ = ZA.idle.pose(kA ? 0 : eq(gait[2]));
            else $ = motion.livePose(B().gaitKind);
          } else
            kA && KA === "roll"
              ? ($ = ZA.roll.pose(0.86))
              : kA && Rq(KA)
                ? (($ = ZA[KA].pose(KA === "spinFall" ? 0.74 : 0.5)), KA === "purr360" && ($.root.yaw = 0))
                : ($ = ZA[KA].pose(ZA[KA].loop ? eq(pA.t) : QA(1, pA.t), q));
          if ((j && R($, i), mA)) {
            const CA = !w && OA(N - t.x, O - t.z) < oA + 34;
            if (
              ((mA.t += i),
              (mA.g += ((mA.on && CA && KA === "idle" ? 1 : 0) - mA.g) * (1 - $A(-i / 0.075))),
              KA === "spinFall" || (!mA.on && mA.g < 0.01))
            )
              mA = null;
            else {
              const reach = B().stretchAt(kA ? 0 : eq(mA.t / ZA.stretch.duration), mA.h);
              motion.stretch($, reach, mA.g);
            }
          }
          tq &&
            ((tq.t += i / ZA.meow.duration),
            (tq.clock += i),
            (tq.loud += (tq.to - tq.loud) * (1 - $A(-i / 0.05))),
            (XA = QA(XA, 0.1)),
            tq.t >= 1 || KA === "spinFall"
              ? (tq = null)
              : B().scream($, B().meowAt(tq.t), tq.loud, kA ? 0 : tq.clock));
          const mask = j ? pawMask[j.side] : mA && mA.g > 0.02 ? 3 : 0;
          const target = j ? ZA[LA[j.side]].pose(SA.hit, q) : null;
          const follow = KA === "idle" && !kA ? 1 : KA === "sit" || KA === "loading" ? 0.25 : 0;
          hq = lA(0, hq - i / 0.3);
          const yaw = motion.update($, i, N + H.x * wA.look - t.x, O + H.z * wA.look - t.z, oA, follow,
            +!!j, +(KA === "idle" || KA === "sit" || KA === "loading"), mask,
            j?.hit ? j.hx : C.x, j?.hit ? j.hz : C.z, mA?.g ?? 0, j?.t ?? 0, SA.hit,
            target?.legFL.x ?? 0, target?.legFL.z ?? 0, target?.legFR.x ?? 0, target?.legFR.z ?? 0,
            hq, gait.buffer, B().gaitKind, +(KA === "sleep" || Rq(KA)), +(KA === "spinFall"), +uA);
          if (mask && !j) { mA.x = gait[4]; mA.z = gait[5]; }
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
        function R(i, I) {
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
          const U = ZA[E()],
            m = U.pose(j.t, q),
            D = U.pose(0, q),
            mask = pawMask[j.side],
            k = nA === "idle" ? 0 : 1;
          j.mv = j.mv == null ? k : j.mv + (k - j.mv) * (1 - $A(-I / 0.05));
          const weight = (j.chained ? 1 : Eq(0, 0.1, j.t)) * (1 - Eq(0.76, 1, j.t));
          motion.strike(i, m, D, mask, weight, j.mv);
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
        motion.reset(ZA.idle.pose(0), B().gaitKind, SA.spin0, SA.spin);
        return b;
      }
      const cA = { create: uV, Shake: Wq, TUNE: wA };
      UA.CatController = cA;
    })(modules));
  return modules;
}
