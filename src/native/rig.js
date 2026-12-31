// Cat Cursor by Bitan Paul, https://cat-cursor-xi.vercel.app/
// Pose, rig, species, clips and controller adapted from the v0.3.7 archive.
// Native kernels solve the skeleton, project shapes and draw the field, shadow and tabby markings.
// This code runs in its own QuickJS context. See README.md for provenance.
// The engine supplies one PlutoVG binding for geometry and drawing. Keep all
// rig state private to this scene instead of publishing globals.
function createRig(__rig, motion) {
  "use strict";
  const modules = {};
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
      "use strict";
      const Kq = { elev: 22, head: 0.8, headPull: 0.85 },
        aV = (Kq.elev * Math.PI) / 180,
        B = Math.sin(aV),
        VA = Math.cos(aV),
        { sin: z, cos: rA, sqrt: aq, abs: qq, min: QA, max: lA, PI: $A, hypot: JA, atan2: OA } = Math,
        jA = $A * 2,
        Gq = {
          ink: "#050505",
          sticker: "#F6F6F3",
          rim: "#414141",
          amber: "#EAB73C",
          grey: "#8d8d8d",
          shadow: "0,0,0",
        },
        Iq = {
          skull: [26, 20, 21.5],
          thigh: 11.5,
          shin: 11,
          upper: 10.5,
          fore: 10.5,
          tailN: 12,
          tailLen: 52,
          tailR0: 4.5,
          tailR1: 1.7,
          outline: 3.1,
          eyeAz: 0.485,
          eyeEl: 0.12,
          eyeR: 5.6,
          eyeW: 1.5,
          spinEl: 0.99,
          spinR: 7.4,
          spokeL: 5.4,
          spokeW: 3.5,
        },
        IV = {
          black: {
            label: "Black cat",
            fur: Gq.ink,
            rim: Gq.rim,
            eye: Gq.amber,
            lid: Gq.amber,
            pupil: null,
            spin: [
              [255, 255, 255],
              [62, 62, 62],
            ],
            stripe: null,
            mouth: "#A32A38",
          },
          orange: {
            label: "Orange striped cat",
            fur: "#EE8E35",
            rim: "#B4520F",
            eye: "#FFF3D6",
            lid: "#4A1F06",
            pupil: "#1D0D04",
            spin: [
              [255, 255, 255],
              [190, 92, 20],
            ],
            stripe: "#C55F14",
            mouth: "#6B1420",
          },
        },
        yq = {
          dim: Iq,
          head: Kq.head,
          headPull: Kq.headPull,
          scale: 1,
          body: {
            pelvis: [14.8, 19],
            mid: [14.4, 19],
            chest: [14.6, 16.4],
            neck: [10.6, 12.6],
            front: [7.4, 6.4],
            back: [
              [8.6, 12],
              [7.2, 9.5],
            ],
            paw: 5.1,
            foot: [4.5, 7, 5.2],
          },
          earMelt: 2,
          word: "MEOW",
          mouth: !0,
        },
        DV = { cat: yq };
      let Fq = "black",
        gq = IV.black,
        Eq = yq,
        fA = Iq;
      function eq(o) {
        ((gq = IV[o] || IV[Fq]), (Eq = DV[gq.animal || "cat"]), (fA = Eq.dim));
      }
      function iq(o, Q) {
        const y = (DV[o] = Object.assign({}, yq, Q, {
          dim: Object.assign({}, Iq, Q.dim),
          body: Object.assign({}, yq.body, Q.body),
        }));
        for (const F in Q.coats) IV[F] = Object.assign({ animal: o, stripe: null }, Q.coats[F]);
        return y;
      }
      const cq = (o, Q, y) => (o < Q ? Q : o > y ? y : o),
        HA = (o, Q, y) => {
          const F = cq((o - Q) / (y - Q), 0, 1);
          return F * F * (3 - 2 * F);
        },
        LA = (o, Q, y) => o + (Q - o) * y,
        tA = (o, Q, y) => ({ x: o, y: Q, z: y }),
        Qq = (o, Q, y = 1) => tA(o.x + Q.x * y, o.y + Q.y * y, o.z + Q.z * y),
        wA = (o, Q) => tA(o.x - Q.x, o.y - Q.y, o.z - Q.z),
        Wq = (o, Q) => o.x * Q.x + o.y * Q.y + o.z * Q.z,
        tV = (o) => JA(o.x, o.y, o.z),
        fq = (o, Q) => {
          const y = tV(o);
          return y > 1e-6 ? tA(o.x / y, o.y / y, o.z / y) : Q || tA(0, 0, 1);
        },
        Oq = (o, Q, y) => tA(LA(o.x, Q.x, y), LA(o.y, Q.y, y), LA(o.z, Q.z, y)),
        wV = (o, Q) => tA(o.y * Q.z - o.z * Q.y, o.z * Q.x - o.x * Q.z, o.x * Q.y - o.y * Q.x),
        _q = (o, Q, y, F) => {
          const J = 1 - F,
            G = J * J,
            X = 2 * J * F,
            A = F * F;
          return tA(o.x * G + Q.x * X + y.x * A, o.y * G + Q.y * X + y.y * A, o.z * G + Q.z * X + y.z * A);
        },
        iV = (o, Q, y) => {
          const F = rA(y),
            J = z(y),
            G = Wq(o, Q) * (1 - F),
            X = wV(Q, o);
          return tA(o.x * F + X.x * J + Q.x * G, o.y * F + X.y * J + Q.y * G, o.z * F + X.z * J + Q.z * G);
        },
        Tq = (o) => ({ x: o.x, y: o.z * B - o.y * VA, depth: o.z * VA + o.y * B });
      const zA = 0, rq = 5, nA = 6, vA = 7, WA = 8;
      function hq(x, y, mask) {
        return __rig.depth(x, y, mask || 0);
      }
      // Geometry::solve replaces the input with world-space landmarks. Keep
      // the drawing callbacks' object view alive across frames, not the samples.
      const joints = new Float64Array(160), shapes = new Float64Array(2048);
      const point = () => tA(0, 0, 0);
      const leg = (_front) => ({
        hip: point(), knee: point(), paw: point(), foot: point(), toe: point(), dir: point(), _front,
      });
      const axes = { x: point(), y: point(), z: point() };
      const head = point();
      let cy, sy, cp, sp, cr, sr;
      function dir(v) {
        const x = v.x * cr - v.y * sr, y = v.x * sr + v.y * cr, z = y * sp + v.z * cp;
        return tA(x * cy + z * sy, y * cp - v.z * sp, -x * sy + z * cy);
      }
      function hp(x, y, z) {
        return tA(head.x + axes.x.x * x + axes.y.x * y + axes.z.x * z,
                  head.y + axes.x.y * x + axes.y.y * y + axes.z.y * z,
                  head.z + axes.x.z * x + axes.y.z * y + axes.z.z * z);
      }
      const landmarks = {
        pelvis: point(), chest: point(), spine: point(), neck: point(), head, headAxes: axes,
        earL: { tip: point(), base: point() }, earR: { tip: point(), base: point() },
        legFL: leg(true), legFR: leg(true), legBL: leg(false), legBR: leg(false),
        tail: Array.from({ length: 13 }, point),
        _: { F: { dir }, mid: point(), back: point(), hp },
      };
      function solvePose(Q) {
        const p = landmarks, b = Eq.body, t = Q.tail, data = joints;
        let i = 0;
        function put(v) { data[i++] = v.x; data[i++] = v.y; data[i++] = v.z; }
        function angles(v) { data[i++] = v.yaw; data[i++] = v.pitch; data[i++] = v.roll; }
        function paw(v) { put(v); data[i++] = v.curl || 0; }
        put(Q.root); angles(Q.root); data[i++] = Q.root.squash ?? 1; data[i++] = Q.root.pivotY || 0;
        put(Q.pelvis); data[i++] = Q.pelvis.roll || 0;
        put(Q.chest); data[i++] = Q.chest.roll || 0;
        put(Q.head); angles(Q.head);
        paw(Q.legFL); paw(Q.legFR); paw(Q.legBL); paw(Q.legBR);
        data.set([t.lift, t.side, t.curlUp || 0, t.curlSide || 0, t.wave || 0, t.phase || 0, t.ground ?? 1,
                  Q.earL.pitch || 0, Q.earL.splay || 0, Q.earR.pitch || 0, Q.earR.splay || 0,
                  ...fA.skull, ...b.foot, Eq.head, Eq.headPull, fA.upper, fA.fore, fA.thigh, fA.shin,
                  fA.tailLen, fA.tailR0, fA.tailR1, ...b.pelvis, ...b.mid, ...b.chest, ...b.neck,
                  ...b.front, ...b.back[0], ...b.back[1], b.paw, Eq.earMelt, +!!Eq.ears, +!!Eq.earLoose], i);
        __rig.solve(data.buffer);
        i = 0;
        function read(v) { v.x = data[i++]; v.y = data[i++]; v.z = data[i++]; }
        function limb(v) { read(v.hip); read(v.knee); read(v.paw); read(v.foot); read(v.toe); read(v.dir); }
        p.root = Q.root;
        read(p.pelvis); read(p._.mid); read(p.chest); read(p.spine); read(p.neck); read(head); read(p._.back);
        p._.up = data[i++];
        read(axes.x); read(axes.y); read(axes.z);
        limb(p.legFL); limb(p.legFR); limb(p.legBL); limb(p.legBR);
        for (const v of p.tail) read(v);
        cy = data[i++]; sy = data[i++]; cp = data[i++]; sp = data[i++]; cr = data[i++]; sr = data[i++];
        function ear(dst, side, pose) {
          if (!Eq.ears) { read(dst.tip); read(dst.base); return; }
          const sections = Eq.ears(side, pose, false, nq), a = sections[0], b = sections[sections.length - 1];
          dst.tip = hp(a.x, a.y, a.z); dst.base = hp(b.x, b.y, b.z);
        }
        ear(p.earL, 1, Q.earL); ear(p.earR, -1, Q.earR);
        return p;
      }
      function buildSamples(p, Q, hi) {
        // Preserve callback order: the rabbit skull updates ear flexion.
        const data = shapes;
        let i = 0;
        function put(v) { data[i++] = v.x; data[i++] = v.y; data[i++] = v.z; }
        const skull = Eq.skull ? Eq.skull(Q, nq) : [];
        data[i++] = skull.length;
        for (const group of skull) {
          data[i++] = group.length;
          for (const v of group) { put(v); data[i++] = v.r[0]; data[i++] = v.r[1]; data[i++] = v.r[2]; }
        }
        const lumps = Eq.lumps ? Eq.lumps(p, Q, nq) : [];
        data[i++] = lumps.length;
        for (const group of lumps) {
          data[i++] = group.length;
          for (const v of group) { put(v.p); data[i++] = v.r; data[i++] = +!!v.free; }
        }
        function ear(side, pose) {
          const sections = Eq.ears(side, pose, hi, nq);
          data[i++] = sections.length;
          for (const v of sections) {
            put(v); data[i++] = v.hw; data[i++] = v.hh; data[i++] = v.th; data[i++] = v.a; data[i++] = v.b;
          }
        }
        if (Eq.ears) { ear(1, Q.earL); ear(-1, Q.earR); }
        __rig.samples(data.buffer, i, +hi);
      }
      function dq(o, scale) {
        o.fillStyle = gq.rim;
        __rig.rim(scale);
      }
      function drawFace(pose, scale) {
        // Animated channels first, then immutable dimensions and RGB palettes.
        if (!gq.faceData) {
          const rgb = (color) => color ? parseInt(color.slice(1), 16) : -1;
          const kind = gq.animal === "hamster" ? 2 : gq.animal === "rabbit" ? 3 : Eq.mouth ? 1 : 0;
          gq.faceData = new Float64Array(30);
          gq.faceData.set([fA.eyeAz, fA.eyeEl, fA.eyeR, fA.eyeW, fA.spinEl, fA.spinR, fA.spokeL, fA.spokeW,
            rgb(gq.eye), rgb(gq.lid), rgb(gq.pupil), rgb(gq.mouth), rgb(gq.nose), kind, ...gq.spin[0], ...gq.spin[1]], 10);
        }
        const eyes = pose.eyes, data = gq.faceData;
        data[0] = eyes.open; data[1] = eyes.lookX; data[2] = eyes.lookY;
        data[3] = eyes.happy; data[4] = eyes.dizzy; data[5] = eyes.phase;
        data[6] = pose.mouth.open; data[7] = pose.spinner.alpha; data[8] = pose.spinner.phase;
        data[9] = pose.ham?.nose || pose.rab?.nose || 0;
        __rig.face(data.buffer, scale);
      }
      function AV(o, Q, y, F, J, G) {
        ((o.lineJoin = o.lineCap = "round"),
          (o.strokeStyle = Gq.sticker),
          (o.lineWidth = (F ? J : 0) + 2.6),
          Q(),
          o.stroke(),
          y && ((o.fillStyle = y), Q(), o.fill()),
          F && ((o.strokeStyle = F), (o.lineWidth = J), Q(), o.stroke()));
      }
      const oV = {
          M: [
            10.6,
            [
              [0.2, 10.3],
              [0.9, 0.1],
              [4.7, 6.6],
              [8.5, -0.3],
              [9.5, 10],
            ],
          ],
          E: [
            6.6,
            [
              [6.3, 0.2],
              [0.5, 0],
              [0, 9.8],
              [6.6, 10.1],
            ],
            [
              [-0.3, 5.1],
              [5.3, 4.6],
            ],
          ],
          O: [
            9.4,
            [
              [5.4, -0.2],
              [1.5, 0.9],
              [-0.1, 5.2],
              [1.8, 9.4],
              [5.2, 10.1],
              [8.8, 8],
              [9.3, 4],
              [7.3, 0.6],
              [4, 0.1],
            ],
          ],
          W: [
            12,
            [
              [0, -0.2],
              [2.8, 10.1],
              [6, 2.6],
              [8.9, 9.8],
              [12.1, -0.6],
            ],
          ],
          "!": [
            1.2,
            [
              [0.9, -0.9],
              [0.4, 6.3],
            ],
            [
              [0.1, 9.7],
              [0.4, 10],
            ],
          ],
        },
        pV = [
          [-7, 0.7],
          [4, -0.8],
          [-3, 0.5],
          [6, -0.3],
          [9, -0.9],
        ],
        Rq = (o) => {
          const Q = Math.sin(o * 127.1 + 3.7) * 43758.5453;
          return (Q - Math.floor(Q)) * 2 - 1;
        };
      function BV(o, Q, y) {
        const F = Q.length,
          J = [],
          G = [];
        (Q.forEach((X, A) => {
          const e = Q[lA(0, A - 1)],
            a = Q[QA(F - 1, A + 1)],
            c = JA(a[0] - e[0], a[1] - e[1]) || 1,
            h = y(A / (F - 1)) / 2,
            p = (-(a[1] - e[1]) / c) * h,
            T = ((a[0] - e[0]) / c) * h;
          (J.push([X[0] + p, X[1] + T]), G.push([X[0] - p, X[1] - T]));
        }),
          o.beginPath(),
          J.concat(G.reverse()).forEach((X, A) => (A ? o.lineTo(X[0], X[1]) : o.moveTo(X[0], X[1]))),
          o.closePath(),
          o.fill());
        for (const [X, A] of [
          [Q[0], 0],
          [Q[F - 1], 1],
        ])
          (o.beginPath(), o.arc(X[0], X[1], y(A) / 2, 0, jA), o.fill());
      }
      function kV(o, Q, y, F, J) {
        const G = y.loud == null ? 1 : cq(y.loud, 0, 1),
          X = cq(y.meow, 0, 1),
          A = Eq.word + (G > 0.5 ? "!" : ""),
          e = 3.1,
          a = (y.boil || 0) * 31,
          c = LA(0.72, 1, G) * LA(0.35, 1, X),
          h = [...A].reduce((D, u) => D + oV[u][0] + e, -e),
          p = (h / 2 + 10.5) * c,
          T = 13.6 * c,
          R = Tq(Q.head),
          iA = cq((Q.headAxes.z.x / Eq.head) * 1.5, -1, 1);
        let W = R.x + iA * 24,
          b = R.y - 53.5 - 4 * G - (Eq.bubble || 0);
        F.view && ((W = cq(W, F.view[0] + p + 5, F.view[2] - p - 5)), (b = cq(b, F.view[1] + T + 4.5, F.view[3])));
        const qA = (D, u, k, f, v, BA, uA) => {
            const AA = rA(v),
              N = z(v),
              O = 1 + uA * (z(2 * v + BA) * 0.5 + z(3 * v + BA * 1.7) * 0.35 + z(5 * v + BA * 2.3) * 0.18),
              H = k > 9 * c ? 0.86 : 1;
            return [
              D + Math.sign(AA) * Math.pow(qq(AA), H) * k * O,
              u + Math.sign(N) * Math.pow(qq(N), H) * f * O,
            ];
          },
          i = (D, u, k, f, v, BA, uA, AA) => {
            const N = (MA) => qA(D, u, k, f, MA, v, BA),
              O = k > 9 * c ? 64 : 24,
              H = -2.2;
            ((o.fillStyle = "#FFFFFF"), o.beginPath());
            for (let MA = 0; MA < O; MA++) {
              const x = N(H + (MA / O) * jA);
              MA ? o.lineTo(x[0], x[1]) : o.moveTo(x[0], x[1]);
            }
            (o.closePath(), o.fill());
            const aA = [];
            for (let MA = 0; MA <= O; MA++) {
              const x = MA / O,
                gA = H + x * (jA + uA),
                TA = N(gA),
                NA = 1 + BA * 1.5 * (HA(x, 0.8, 1) - HA(1 - x, 0.86, 1) * 0.5);
              aA.push([D + (TA[0] - D) * NA, u + (TA[1] - u) * NA]);
            }
            (k < 9 * c && ((o.strokeStyle = "#FFFFFF"), (o.lineWidth = AA + 3 * c), o.stroke()),
              (o.fillStyle = Gq.ink),
              BV(
                o,
                aA,
                (MA) =>
                  AA * (0.8 + 0.3 * z(MA * 9 + v) * z(MA * 4 + 1)) * (0.45 + 0.55 * HA(QA(MA, 1 - MA), 0, 0.09)),
              ));
          };
        ((o.globalAlpha = J * HA(X, 0.05, 0.4)), (o.lineJoin = o.lineCap = "round"));
        const I = R.x + iA * 5,
          E = W + cq((I - W) * 0.55, -p * 0.62, p * 0.62),
          S = T * Math.sqrt(1 - Math.pow((E - W) / p, 2)) + 1.2 * c,
          U = cq(I - E, -8, 8) * c;
        (i(E + U * 0.35, b + S + 4.6 * c, 3.9 * c, 3 * c, 1.3 + a, 0.1, 0.4, 1.7 * c),
          i(E + U, b + S + 11.2 * c, 2.2 * c, 1.8 * c, 4.1 + a, 0.1, 0.4, 1.4 * c),
          i(W, b, p, T, 0.6 + a * 0.4, 0.045, 0.3, 3 * c),
          (o.strokeStyle = Gq.ink));
        let m = W - (h / 2) * c;
        [...A].forEach((D, u) => {
          const [k, ...f] = oV[D],
            v = pV[u % pV.length],
            BA = ((v[0] + 1.6 * Rq(u + a)) * $A) / 180,
            uA = rA(BA),
            AA = z(BA);
          (f.forEach((N, O) => {
            const H = N.map(([aA, MA], x) => {
              const gA = u * 40 + O * 9 + x + a,
                TA = (aA - k / 2 + Rq(gA) * 0.32) * c,
                NA = (MA - 5 + Rq(gA + 0.5) * 0.32) * c;
              return [m + (k / 2) * c + TA * uA - NA * AA, b + v[1] * c + TA * AA + NA * uA];
            });
            ((o.lineWidth = (2.45 + 0.35 * Rq(u * 3 + O)) * c), o.beginPath(), o.moveTo(H[0][0], H[0][1]));
            for (let aA = 1; aA < H.length; aA++) {
              const MA = H[aA - 1],
                x = H[aA];
              if (D === "O") {
                const gA = H[aA + 1];
                gA ? o.quadraticCurveTo(x[0], x[1], (x[0] + gA[0]) / 2, (x[1] + gA[1]) / 2) : o.lineTo(x[0], x[1]);
              } else {
                const gA = 0.045 * Rq(u * 7 + O * 3 + aA);
                o.quadraticCurveTo(
                  (MA[0] + x[0]) / 2 - (x[1] - MA[1]) * gA,
                  (MA[1] + x[1]) / 2 + (x[0] - MA[0]) * gA,
                  x[0],
                  x[1],
                );
              }
            }
            o.stroke();
          }),
            (m += (k + e) * c));
        });
      }
      function VV(o, Q, y, F) {
        const J = y || {},
          G = Q.fx || {},
          X = J.layer;
        if (!(
          (G.zzz || 0) > 0.01 ||
          (G.hearts || 0) > 0.01 ||
          (G.stars || 0) > 0.01 ||
          (G.impactL || 0) > 0.01 ||
          (G.impactR || 0) > 0.01 ||
          (G.purr || 0) > 0.01 ||
          (G.meow || 0) > 0.01
        ))
          return;
        const A = F,
          e = (((G.phase || 0) % 1) + 1) % 1,
          a = X !== "back",
          c = X !== "front";
        o.save();
        const h = Tq(A.head),
          p = o.globalAlpha;
        if (G.stars > 0.01) {
          const qA = 24 * (0.7 + 0.3 * G.stars),
            i = A.head.y + 40,
            I = [];
          for (let E = 0; E < 5; E++) {
            const S = (E / 5 + e) * jA;
            I.push(tA(A.head.x + rA(S) * qA, i + 1.5 * z(S * 2), A.head.z + z(S) * qA));
          }
          I.sort((E, S) => E.z - S.z);
          for (const E of I) {
            if (E.z < A.head.z ? !c : !a) continue;
            const U = Tq(E),
              m = 4.1 * (0.85 + (0.15 * (E.z - A.head.z)) / qA) * LA(0.4, 1, G.stars);
            ((o.globalAlpha = p * cq(G.stars * 1.5, 0, 1)),
              AV(
                o,
                () => {
                  o.beginPath();
                  for (let D = 0; D < 10; D++) {
                    const u = -$A / 2 + (D * $A) / 5,
                      k = D & 1 ? m * 0.52 : m;
                    D ? o.lineTo(U.x + rA(u) * k, U.y + z(u) * k) : o.moveTo(U.x + rA(u) * k, U.y + z(u) * k);
                  }
                  o.closePath();
                },
                Gq.amber,
                null,
                0,
              ));
          }
        }
        if (a && G.zzz > 0.01)
          for (let b = 0; b < 3; b++) {
            const qA = (e + b / 3) % 1,
              i = HA(qA, 0, 0.18) * (1 - HA(qA, 0.72, 1)) * G.zzz;
            if (i < 0.02) continue;
            const I = LA(2.4, 5.4, qA),
              E = h.x + 17 + qA * 17 + z(qA * 7) * 2.2,
              S = h.y - 20 - qA * 30,
              U = -0.14 + 0.1 * z(qA * 6);
            ((o.globalAlpha = p * i),
              o.save(),
              o.translate(E, S),
              o.rotate(U),
              AV(
                o,
                () => {
                  (o.beginPath(),
                    o.moveTo(-I * 0.8, -I),
                    o.lineTo(I * 0.8, -I),
                    o.lineTo(-I * 0.8, I),
                    o.lineTo(I * 0.8, I));
                },
                null,
                "#3a3a3a",
                LA(1.5, 2.2, qA),
              ),
              o.restore());
          }
        if (a && G.hearts > 0.01)
          for (let b = 0; b < 3; b++) {
            const qA = (e + b / 3) % 1,
              i = HA(qA, 0, 0.15) * (1 - HA(qA, 0.7, 1)) * G.hearts;
            if (i < 0.02) continue;
            const I = b === 1 ? -1 : 1,
              E = LA(2.6, 4.8, HA(qA, 0, 0.5)),
              S = h.x + I * (22 + 9 * qA + 2.5 * z(qA * 9 + b)),
              U = h.y - 14 - qA * 32;
            ((o.globalAlpha = p * i), o.save(), o.translate(S, U), o.rotate(0.16 * z(qA * 8 + b)), o.scale(E, E));
            const m = () => {
              (o.beginPath(),
                o.moveTo(0, 1),
                o.bezierCurveTo(-1.5, -0.05, -1.15, -1.15, -0.5, -1.05),
                o.bezierCurveTo(-0.2, -1, 0, -0.75, 0, -0.5),
                o.bezierCurveTo(0, -0.75, 0.2, -1, 0.5, -1.05),
                o.bezierCurveTo(1.15, -1.15, 1.5, -0.05, 0, 1),
                o.closePath());
            };
            ((o.lineJoin = "round"),
              (o.strokeStyle = Gq.sticker),
              (o.lineWidth = 2.6 / E),
              m(),
              o.stroke(),
              (o.fillStyle = Gq.amber),
              o.fill(),
              o.restore());
          }
        if ((a && G.meow > 0.01 && kV(o, A, G, J, p), c && G.purr > 0.01)) {
          const b = Tq(Oq(A.chest, A.head, 0.15)),
            qA = A.pelvis.x,
            i = A.chest.x,
            I = QA(qA - 17, i - 18, h.x - 24),
            E = lA(qA + 17, i + 18, h.x + 24);
          o.lineCap = "round";
          for (const S of [-1, 1])
            for (let U = 0; U < 3; U++) {
              const m = (e * 2 + U / 3) % 1,
                D = 29 + m * 11,
                u = HA(m, 0, 0.25) * (1 - HA(m, 0.55, 1)) * G.purr;
              if (u < 0.02) continue;
              ((o.globalAlpha = p * u), (o.strokeStyle = Gq.grey), (o.lineWidth = 1.5));
              const k = 0.3;
              (o.beginPath(),
                o.arc(S > 0 ? E - 24 : I + 24, b.y, D, S > 0 ? -k : $A - k, S > 0 ? k : $A + k),
                o.stroke());
            }
        }
        const T = A._.F.dir(tA(0, 0, 1)),
          R = G.impactL || 0,
          iA = G.impactR || 0,
          W = R > 0.01 && iA > 0.01;
        if (T.z > 0.1 ? a : c)
          for (const [b, qA] of W
            ? [[lA(R, iA), Oq(A.legFL.foot, A.legFR.foot, 0.5)]]
            : [
                [R, A.legFL.foot],
                [iA, A.legFR.foot],
              ]) {
            if (b < 0.01) continue;
            const i = qA,
              I = Q.root.y,
              E = (W ? 17 : 11) + (1 - b) * 7,
              S = (3 + 5 * b) * (W ? 1.15 : 1),
              U = OA(T.x, T.z);
            ((o.globalAlpha = p * cq(b * 1.8, 0, 1)), (o.lineCap = "round"));
            for (const m of [0, 1]) {
              o.beginPath();
              for (let D = -2; D <= 2; D++) {
                const u = U + D * 0.62,
                  k = D & 1 ? 0.6 : 1,
                  f = z(u),
                  v = rA(u);
                (o.moveTo(i.x + f * E, (i.z + v * E) * B - I * VA),
                  o.lineTo(i.x + f * (E + S * k), (i.z + v * (E + S * k)) * B - I * VA));
              }
              ((o.strokeStyle = m ? "#2b2b2b" : Gq.sticker), (o.lineWidth = m ? 2 : 4.4), o.stroke());
            }
          }
        o.restore();
      }
      function xV(o, Q, y) {
        const F = 1 / y,
          J = (G, X) => {
            ((o.strokeStyle = X),
              (o.lineWidth = lA(1.1, 1.4 * F)),
              o.beginPath(),
              G.forEach((A, e) => {
                const a = Tq(A);
                e ? o.lineTo(a.x, a.y) : o.moveTo(a.x, a.y);
              }),
              o.stroke(),
              (o.fillStyle = "#fff"),
              G.forEach((A) => {
                const e = Tq(A);
                (o.beginPath(),
                  o.arc(e.x, e.y, lA(1.15, 1.5 * F), 0, jA),
                  o.fill(),
                  (o.lineWidth = lA(0.5, 0.7 * F)),
                  o.stroke());
              }));
          };
        ((o.lineCap = o.lineJoin = "round"),
          J([Q.chest, Q.legFL.hip, Q.legFL.knee, Q.legFL.paw, Q.legFL.toe], "#33b5e5"),
          J([Q.pelvis, Q.legBL.hip, Q.legBL.knee, Q.legBL.paw, Q.legBL.toe], "#33b5e5"),
          J([Q.chest, Q.legFR.hip, Q.legFR.knee, Q.legFR.paw, Q.legFR.toe], "#ff5d73"),
          J([Q.pelvis, Q.legBR.hip, Q.legBR.knee, Q.legBR.paw, Q.legBR.toe], "#ff5d73"),
          J([Q.pelvis].concat(Q.tail), "#b07cff"),
          J([Q.head, Q.earL.base, Q.earL.tip], "#5fd38d"),
          J([Q.head, Q.earR.base, Q.earR.tip], "#5fd38d"),
          J([Q.pelvis, Q.spine, Q.chest, Q.neck, Q.head], "#EAB73C"));
      }
      function drawPose(Q, { x, y, scale, view, debug }, dpi) {
        const o = __rig;
        eq();
        if (Eq.pose) Q = Eq.pose(Q, nq);
        const physicalScale = scale * dpi,
          hi = physicalScale > 3,
          pose = solvePose(Q);
        buildSamples(pose, Q, false);
        o.save();
        o.translate(x, y);
        o.scale(scale, scale);
        o.shadow(Q.shadow.alpha, Q.shadow.scale ?? 1, Q.root.x, Q.root.z, +hi);
        VV(o, Q, { layer: "back" }, pose);
        if (hi) buildSamples(pose, Q, true);
        const left = Tq(pose.earL.tip), right = Tq(pose.earR.tip);
        o.field(physicalScale, left.x, left.y, right.x, right.y);
        o.fillStyle = Gq.sticker;
        o.contour(fA.outline, 6);
        o.fill();
        o.fillStyle = gq.fur;
        o.contour(0, 1);
        o.fill();
        if (Eq.paint) {
          o.save();
          o.clip();
          Eq.paint(o, pose, Q, nq, { hi, coat: gq });
          o.restore();
          if (gq.stripe) o.contour(0, 1);
        }
        if (gq.stripe) {
          o.save();
          o.clip();
          o.fillStyle = gq.stripe;
          o.stripes(+hi, Q.spinner.alpha || 0);
          o.restore();
        }
        drawFace(Q, physicalScale);
        dq(o, physicalScale, pose);
        VV(o, Q, {
          layer: "front",
          view: [(view[0] - x) / scale, (view[1] - y) / scale, (view[2] - x) / scale, (view[3] - y) / scale],
        }, pose);
        if (debug) xV(o, pose, scale);
        o.restore();
      }
      const nq = {
          V: tA,
          add: Qq,
          sub: wA,
          dot: Wq,
          len: tV,
          nrm: fq,
          lerpV: Oq,
          cross: wV,
          bez: _q,
          rot: iV,
          mix: LA,
          clamp: cq,
          smooth: HA,
          project: Tq,
          inkLine: BV,
          sticker: AV,
          LETTERS: oV,
          COL: Gq,
          SE: B,
          CE: VA,
          TAU: jA,
          depthAt: hq,
          BODY: zA,
          TAIL: rq,
          SKULL: nA,
          EARL: vA,
          EARR: WA,
          get DIM() {
            return fA;
          },
          hp: (o, Q, y, F) => o._.hp(Q, y, F),
          dir: (o, Q) => o._.F.dir(Q),
          up: (o) => o._.up,
          back: (o) => o._.back,
          spine: (o, Q) => _q(o.pelvis, o._.mid, o.chest, Q),
          lump: (o, Q, y, F, J, G, X, A) => {
            const e = Q.headAxes,
              a = Tq(Q._.hp(y, F, J)),
              c = [Tq(e.x), Tq(e.y), Tq(e.z)],
              h = [G, X, A];
            for (let p = 0; p < 40; p++) {
              const T = (p / 40) * jA,
                R = rA(T),
                iA = z(T);
              let W = 0,
                b = 0,
                qA = 0;
              const i = c.map((I, E) => {
                const S = (I.x * R + I.y * iA) * h[E];
                return ((qA += S * S), S);
              });
              ((qA = aq(qA) || 1),
                c.forEach((I, E) => {
                  ((W += (I.x * h[E] * i[E]) / qA), (b += (I.y * h[E] * i[E]) / qA));
                }),
                p ? o.lineTo(a.x + W, a.y + b) : o.moveTo(a.x + W, a.y + b));
            }
            o.closePath();
          },
        },
        Hq = {
          drawPose,
          addAnimal: iq,
          ANIMALS: DV,
          get animal() {
            return IV[Fq].animal || "cat";
          },
          get DIM() {
            return fA;
          },
          COLORS: Gq,
          COATS: IV,
          ELEVATION: aV,
          get coat() {
            return Fq;
          },
          set coat(o) {
            IV[o] && (Fq = o);
          },
        };
      UA.CatRig = Hq;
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
          ),
        yq = IV({ tail: { lift: 50 * B, curlUp: 55 * B, side: 0, curlSide: 0 } });
      const DV = (phase) => motion.idle(yq, phase);
      const Fq = DV(0),
        gq = { stride: 40, duty: 0.62 },
        Eq = { legBL: 0, legFL: 0.25, legBR: 0.5, legFR: 0.75 };
      function fA(q, V, r, g) {
        q = lA(q);
        const C = (V * r) / 2;
        if (q < r) return { z: C - V * q, y: 0, curl: 0, swing: 0 };
        const w = (q - r) / (1 - r),
          L = 1 - r,
          P = -V * L,
          EA = w * w,
          Z = EA * w,
          IA = (2 * Z - 3 * EA + 1) * -C + (Z - 2 * EA + w) * P + (3 * EA - 2 * Z) * C + (Z - EA) * P,
          zA = g * Math.pow(Math.sin(Math.PI * Math.pow(w, 0.85)), 1.25);
        return {
          z: IA,
          y: zA,
          curl: Math.pow(Math.sin(Math.PI * Math.pow(w, 0.7)), 2),
          swing: Math.sin(Math.PI * w),
        };
      }
      function eq(q) {
        const V = IV();
        for (const r in Eq) {
          const g = fA(q - Eq[r], gq.stride, gq.duty, r[3] === "F" ? 10.5 : 9),
            C = r[4] === "L" ? 1 : -1,
            w = V[r];
          ((w.z += g.z), (w.y = g.y), (w.curl = 0.8 * g.curl), (w.x = C * (8.6 - 1.4 * g.swing)));
        }
        return (
          (V.pelvis.y = 27.4 + 1.3 * rA(2 * q - 0.62)),
          (V.chest.y = 29 + 1.3 * rA(2 * q - 0.62 - 0.5)),
          (V.pelvis.x = 1.6 * rA(q - 0.31)),
          (V.chest.x = 1.4 * rA(q - 0.56)),
          (V.pelvis.roll = 6 * B * rA(q - 0.31)),
          (V.chest.roll = 5 * B * rA(q - 0.56)),
          (V.head.y = 52 + 1.2 * rA(2 * q - 1.28)),
          (V.head.z = 24.5 + 0.8 * rA(2 * q - 0.3)),
          (V.head.x = 1 * rA(q - 0.62)),
          (V.head.pitch = 3 * B + 2.2 * B * rA(2 * q - 0.2)),
          (V.head.roll = -2 * B * rA(q - 0.6)),
          (V.earL.pitch = V.earR.pitch = 5 * B + 3 * B * rA(2 * q - 0.45)),
          Object.assign(V.tail, {
            lift: 48 * B + 4 * B * rA(2 * q - 0.8),
            curlUp: 62 * B + 9 * B * rA(2 * q - 1.05),
            side: 12 * B * rA(q - 0.45),
            curlSide: 30 * B * rA(q - 0.68),
          }),
          V
        );
      }
      const iq = { stride: 100, duty: 0.27 },
        cq = { legBL: 0, legBR: 0.07, legFR: 0.43, legFL: 0.51 };
      function HA(q) {
        const V = IV(),
          r = rA(q - 0.36),
          g = 0.5 + 0.5 * rA(2 * q - 0.74);
        for (const C in cq) {
          const w = C[3] === "F",
            L = C[4] === "L" ? 1 : -1,
            P = fA(q - cq[C], iq.stride, iq.duty, w ? 13 : 12),
            EA = V[C];
          ((EA.z = (w ? 22 : -16) + P.z), (EA.y = P.y), (EA.curl = 0.9 * P.curl), (EA.x = L * (w ? 7.5 : 9)));
        }
        return (
          (V.pelvis.y = 26 + 4 * g + 4.5 * rA(q - 0.86)),
          (V.chest.y = 27 + 4 * g + 4 * rA(q - 0.3)),
          (V.pelvis.z = -16 - 4.5 * r),
          (V.chest.z = 14 + 5 * r),
          (V.head.y = 47 + 4 * g + 2.6 * rA(q - 0.36)),
          (V.head.z = 27 + 5 * r),
          (V.head.pitch = 7 * B - 6 * B * rA(q - 0.42)),
          (V.earL.pitch = V.earR.pitch = 18 * B + 7 * B * rA(q - 0.62)),
          (V.earL.splay = V.earR.splay = 6 * B),
          Object.assign(V.tail, {
            lift: 20 * B + 13 * B * rA(q - 0.16),
            curlUp: 12 * B + 28 * B * rA(q - 0.42),
            side: 5 * B * z(q),
            curlSide: 10 * B * z(q - 0.15),
            wave: 0.1,
            phase: -VA * q,
          }),
          (V.shadow.scale = 1 - 0.1 * g),
          (V.shadow.alpha = 1 - 0.15 * g),
          V
        );
      }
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
          walk: { label: "Walk", duration: 0.72, loop: !0, frames: 16, pose: eq, strideLength: gq.stride },
          run: { label: "Run", duration: 0.44, loop: !0, frames: 12, pose: HA, strideLength: iq.stride },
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
        strideLength: { walk: gq.stride, run: iq.stride },
      };
    })(modules),
    (function (UA) {
      "use strict";
      const aV = UA.CatRig,
        B = UA.CatClips,
        { sin: VA, cos: z, sqrt: rA, abs: aq, min: qq, max: QA, atan2: lA, asin: $A, hypot: JA, PI: OA } = Math,
        jA = [0, -1, 0],
        Gq = ["legFL", "legFR", "legBL", "legBR"],
        Iq = {
          F: [
            6.4,
            [
              [6.4, 0],
              [0.4, 0.2],
              [0.1, 10.3],
            ],
            [
              [-0.2, 5.2],
              [5, 4.7],
            ],
          ],
          A: [
            8.6,
            [
              [-0.2, 10.2],
              [4.4, -0.3],
              [8.7, 9.9],
            ],
            [
              [1.9, 6.7],
              [6.9, 6.3],
            ],
          ],
          R: [
            7,
            [
              [0.3, 10.3],
              [0.2, 0.1],
            ],
            [
              [-0.3, 0.3],
              [4.4, -0.2],
              [6.4, 2.4],
              [4.2, 5.1],
              [0.4, 5.5],
            ],
            [
              [2.9, 5.4],
              [7.1, 10.2],
            ],
          ],
        };
      function IV(s) {
        let t = 0,
          l = -1,
          q = 0,
          V;
        const r = (g) => {
          let C = z(g.yaw),
            w = VA(g.yaw);
          ((V = t * C - q * w),
            (q = t * w + q * C),
            (t = V),
            (C = z(g.pitch)),
            (w = VA(g.pitch)),
            (V = l * C + q * w),
            (q = -l * w + q * C),
            (l = V),
            (C = z(g.roll)),
            (w = VA(g.roll)),
            (V = t * C + l * w),
            (l = -t * w + l * C),
            (t = V));
        };
        return (r(s.root), r(s.head), [t, l, q]);
      }
      const yq = (s, t, l, q, V, r) => ({ x: s, y: t, z: l, r: [q, V, r] }),
        DV = (s) => Math.max(0, qq(1.1, (s.mouth && s.mouth.open) || 0)),
        Fq = (s, t) => {
          const l = QA(0, qq(1, (t - 0.12) / 0.3)),
            q = 1 - QA(0, qq(1, (s.fx.meow || 0) * 10));
          return l * l * (3 - 2 * l) * q;
        },
        markingData = new Float64Array(32 * 11);
      // Keep the breed-specific paint order here. C++ constructs the entire
      // projected contour, rather than crossing the bridge for each vertex.
      const ellipsoid = (point, padding, scale = 1) => ({ point, padding, scale });
      const sphere = (point, radius) => ({ point, radius });
      function HA(canvas, color, ...chains) {
        canvas.fillStyle = color;
        canvas.beginPath();
        for (const chain of chains) {
          let i = 0;
          for (const { point: p, radius, padding, scale } of chain) {
            const local = radius === undefined;
            markingData[i++] = +local;
            markingData[i++] = p.x; markingData[i++] = p.y; markingData[i++] = p.z;
            if (local) {
              markingData[i++] = p.r ? p.r[0] : p.hw;
              markingData[i++] = p.r ? p.r[1] : p.hh;
              markingData[i++] = p.r ? p.r[2] : p.th;
              markingData[i++] = p.a || 0; markingData[i++] = p.b || 0;
              markingData[i++] = padding; markingData[i++] = scale;
            } else {
              markingData[i++] = radius;
              i += 6;
            }
          }
          canvas.marking(markingData.buffer, chain.length);
        }
        canvas.fill();
      }
      function LA(s, t, l, q, V, r, g, C) {
        const w = t.V(0, t.SE, t.CE),
          L = [q, V, r].map((oq) => t.dot(oq, w) / t.dot(oq, oq)),
          P = JA(...L),
          EA = L.map((oq) => oq / P),
          Z = JA(...g),
          IA = g.map((oq) => oq / Z),
          zA = aq(IA[1]) < 0.9 ? [0, 1, 0] : [1, 0, 0],
          rq = (oq, XA) => [
            oq[1] * XA[2] - oq[2] * XA[1],
            oq[2] * XA[0] - oq[0] * XA[2],
            oq[0] * XA[1] - oq[1] * XA[0],
          ];
        let nA = rq(IA, zA);
        {
          const oq = JA(...nA);
          nA = nA.map((XA) => XA / oq);
        }
        const vA = rq(IA, nA),
          WA = z(C),
          jq = VA(C),
          YA = [];
        let vq = IA[0] * EA[0] + IA[1] * EA[1] + IA[2] * EA[2] > 0;
        for (let oq = 0; oq < 28; oq++) {
          const XA = VA((oq / 28) * 2 * OA) * jq,
            Sq = z((oq / 28) * 2 * OA) * jq;
          let FA = [0, 1, 2].map((mq) => IA[mq] * WA + nA[mq] * Sq + vA[mq] * XA);
          const pA = FA[0] * EA[0] + FA[1] * EA[1] + FA[2] * EA[2];
          if (pA > 0) vq = !0;
          else {
            FA = FA.map((qV, uq) => qV - pA * EA[uq]);
            const mq = JA(...FA) || 1;
            FA = FA.map((qV) => (qV / mq) * 1.05);
          }
          YA.push(
            t.project(
              t.V(
                l.x + q.x * FA[0] + V.x * FA[1] + r.x * FA[2],
                l.y + q.y * FA[0] + V.y * FA[1] + r.y * FA[2],
                l.z + q.z * FA[0] + V.z * FA[1] + r.z * FA[2],
              ),
            ),
          );
        }
        if (!vq) return ((YA.length = 0), YA);
        let hq = YA[27];
        return (
          s.moveTo((hq.x + YA[0].x) / 2, (hq.y + YA[0].y) / 2),
          YA.forEach((oq, XA) => {
            const Sq = YA[(XA + 1) % 28];
            s.quadraticCurveTo(oq.x, oq.y, (oq.x + Sq.x) / 2, (oq.y + Sq.y) / 2);
          }),
          s.closePath(),
          YA
        );
      }
      function tA(s, t) {
        const {
            HEAD: l,
            SK: q,
            BODY: V,
            EAR: r,
            UPPER: g,
            NOSE: C,
            CORNER: w,
            LIP: L,
            JAW: P,
            MARKS: EA,
            SICKLE: Z = 0,
            TIP: IA = !0,
            LOW: zA = 0,
            LONG: rq = 0,
            SWIRL: nA,
            SOCKS: vA,
            MASK: WA,
          } = t,
          jq = 0.12;
        function YA(j, xA, eA, yA) {
          const tq = eA ? 17 : 8,
            mA = 20,
            bA = xA.g || jA,
            Xq = (xA.floor == null ? 99 : xA.floor) - 2.6,
            zq = 1.5 * (xA.splay || 0),
            Nq = 1.1 * (xA.pitch || 0);
          let Zq = bA[0] + j * (zq + r.flare),
            Aq = bA[1] - 0.25,
            dq = yA.clamp(bA[2], -0.8, 0.4) - Nq;
          {
            const AV = JA(Zq, Aq, dq) || 1;
            ((Zq /= AV), (Aq /= AV), (dq /= AV));
          }
          const Lq = [[j * r.x, r.y, r.z]];
          let nV = Lq[0][0],
            SV = Lq[0][1],
            EV = Lq[0][2];
          for (let AV = 1; AV <= mA; AV++) {
            const oV = yA.smooth(AV / mA, 0, 0.45);
            let pV = j * 0.5 * (1 - oV) + Zq * oV,
              Rq = -0.8 * (1 - oV) + Aq * oV,
              BV = dq * oV,
              kV = nV * bA[0] + SV * bA[1] + EV * bA[2] - Xq;
            if (kV > -3) {
              const YV = yA.smooth(kV, -3, 0),
                nq = QA(0, pV * bA[0] + Rq * bA[1] + BV * bA[2]) * YV;
              ((pV += j * 0.35 * YV - nq * bA[0]), (Rq -= nq * bA[1]), (BV -= nq * bA[2]));
            }
            const VV = r.len / mA / (JA(pV, Rq, BV) || 1);
            ((nV += pV * VV),
              (SV += Rq * VV),
              (EV += BV * VV),
              (kV = nV * bA[0] + SV * bA[1] + EV * bA[2] - Xq),
              kV > 0 && ((nV -= kV * bA[0]), (SV -= kV * bA[1]), (EV -= kV * bA[2])));
            const xV = JA(nV / (q[0] + 1.6), SV / (q[1] + 1.6), EV / (q[2] + 1.6));
            (xV < 1 && ((nV /= xV), (SV /= xV), (EV /= xV)), Lq.push([nV, SV, EV]));
          }
          for (let AV = 0; AV < 14; AV++)
            for (let oV = 1, pV = Lq[0]; oV < mA; oV++) {
              const Rq = Lq[oV],
                BV = Lq[oV + 1];
              ((Lq[oV] = [
                (pV[0] + 2 * Rq[0] + BV[0]) / 4,
                (pV[1] + 2 * Rq[1] + BV[1]) / 4,
                (pV[2] + 2 * Rq[2] + BV[2]) / 4,
              ]),
                (pV = Rq));
            }
          const mV = [];
          for (let AV = 0; AV < tq; AV++) {
            const oV = 1 - AV / (tq - 1),
              pV = qq(mA - 1, Math.floor(oV * mA)),
              Rq = oV * mA - pV,
              BV = Lq[pV],
              kV = Lq[pV + 1],
              VV = Lq[QA(0, pV - 1)],
              xV = Lq[qq(mA, pV + 2)];
            let YV = xV[0] - VV[0],
              nq = xV[1] - VV[1],
              kq = xV[2] - VV[2];
            const Hq = JA(YV, nq, kq) || 1;
            ((YV /= Hq), (nq /= Hq), (kq /= Hq));
            const o = oV * 4,
              Q = qq(3, Math.floor(o)),
              y = (F) => yA.mix(F[Q], F[Q + 1], yA.smooth(o - Q, 0, 1));
            mV.push({
              x: BV[0] + (kV[0] - BV[0]) * Rq,
              y: BV[1] + (kV[1] - BV[1]) * Rq,
              z: BV[2] + (kV[2] - BV[2]) * Rq,
              hw: y(r.thick),
              hh: 3.6,
              th: y(r.wide),
              a: $A(yA.clamp(-kq, -0.96, 0.96)),
              b: lA(YV, -nq),
            });
          }
          return mV;
        }
        function vq(j) {
          const xA = 0.95 * j,
            eA = z(xA),
            yA = VA(xA),
            { hy: tq, hz: mA, y: bA, z: Xq, r: zq } = P;
          return [g[1], yq(0, tq + bA * eA - Xq * yA, mA + bA * yA + Xq * eA, zq, 3.5, 5)];
        }
        function hq(j, xA) {
          const eA = vq(j)[1];
          return [
            yq(0, eA.y + 2.2, eA.z - 3, 4.4, 2, 4),
            yq(0, eA.y + 1.4 - 0.6 * xA, eA.z + 3.4, 4.5, 1.9, 2.6),
            yq(0, eA.y - 1 - 5.6 * xA, eA.z + 3.6 + 1.5 * xA, 4.1, 2.6, 1.7),
          ];
        }
        function oq(j) {
          const xA = vq(j)[1];
          return [w, L, yq(0, xA.y + 2.7, xA.z + 0.2, P.lip, 1.8, 3.8), w];
        }
        function XA(j) {
          const xA = DV(j),
            eA = [g, [g[2], C]];
          if (xA > 0.02) {
            const yA = vq(xA),
              tq = Fq(j, xA);
            (eA.push(yA, oq(xA)), tq > 0.02 && eA.push(hq(xA, tq).slice(1)));
          }
          return eA;
        }
        function Sq(j, xA, eA, yA, tq, mA) {
          const bA = xA.headAxes.x,
            Xq = xA.headAxes.y,
            zq = xA.headAxes.z,
            Nq = (Aq, dq) => eA.V(Aq.x * dq, Aq.y * dq, Aq.z * dq),
            Zq = [];
          ((j.fillStyle = yA.tan), j.beginPath());
          for (const [Aq, dq, Lq] of EA)
            for (const nV of Aq ? [1, -1] : [1])
              Zq.push(
                ...LA(
                  j,
                  eA,
                  xA.head,
                  Nq(bA, q[0]),
                  Nq(Xq, q[1]),
                  Nq(zq, q[2]),
                  [nV * VA(Aq) * z(dq), VA(dq), z(Aq) * z(dq)],
                  Lq,
                ).filter((SV, EV) => EV % 4 === 0),
              );
          (j.fill(),
            Zq.forEach((Aq) => {
              Aq.depth += 1.5;
            }),
            tq(Zq, mA));
        }
        function FA(j, xA, eA, yA, tq, mA) {
          const bA = xA.tail,
            Xq = eA.DIM.tailN,
            zq = [],
            Nq = eA.nrm(eA.cross(eA.sub(bA[1], bA[0]), eA.sub(bA[4], bA[3]))),
            Zq = 1.5 * eA.smooth(aq(Nq.y * eA.SE + Nq.z * eA.CE), 0.2, 0.5);
          if (!(Zq < 0.1)) {
            for (let Aq = nA; Aq < Xq; Aq++) {
              const dq = eA.sub(bA[Aq], bA[Aq - 1]),
                Lq = eA.sub(bA[Aq + 1], bA[Aq]),
                nV = eA.sub(Lq, dq),
                SV = JA(nV.x, nV.y, nV.z) || 1,
                EV = eA.mix(eA.DIM.tailR0, eA.DIM.tailR1, Math.pow(Aq / Xq, 0.9)) * eA.mix(0.4, 0.95, Aq / Xq);
              zq.push(
                eA.project(
                  eA.V(bA[Aq].x + (nV.x / SV) * EV, bA[Aq].y + (nV.y / SV) * EV, bA[Aq].z + (nV.z / SV) * EV),
                ),
              );
            }
            ((j.strokeStyle = yA.rim),
              (j.lineWidth = Zq),
              (j.lineCap = j.lineJoin = "round"),
              j.beginPath(),
              j.moveTo(zq[0].x, zq[0].y));
            for (let Aq = 1; Aq < zq.length - 1; Aq++)
              j.quadraticCurveTo(zq[Aq].x, zq[Aq].y, (zq[Aq].x + zq[Aq + 1].x) / 2, (zq[Aq].y + zq[Aq + 1].y) / 2);
            (j.stroke(),
              zq.forEach((Aq) => {
                Aq.depth += 8;
              }),
              tq(zq, [eA.BODY, 1, 2, 3, 4]),
              !mA &&
                zq.some((Aq) => eA.depthAt(Aq.x, Aq.y, 1 << eA.SKULL) > Aq.depth) &&
                HA(j, yA.fur, [ellipsoid(yq(0, 0, 0, ...q), 1.2)]));
          }
        }
        function pA(j, xA, eA, yA, tq) {
          const mA = (Nq, Zq) => {
              const Aq = eA.sub(Nq, Zq);
              return (Aq.y * eA.SE + Aq.z * eA.CE) / (JA(Aq.x, Aq.y, Aq.z) || 1);
            },
            bA = mA(xA.chest, xA.pelvis),
            Xq = mA(xA.legFL.hip, xA.legFR.hip);
          mq.map((Nq, Zq) => {
            const Aq = xA[Nq],
              dq = QA(0, Zq < 2 ? -bA : bA) + QA(0, Zq % 2 ? Xq : -Xq),
              Lq = 1 - eA.smooth(dq, 0.68, 0.86),
              nV = eA.project(Aq.paw);
            return (
              (nV.depth += 12),
              {
                i: Zq,
                q: nV,
                w: Lq,
                foot: (EV) => [
                  sphere(eA.lerpV(Aq.paw, Aq.knee, vA), 6.6 * Lq + EV),
                  sphere(Aq.paw, 7.2 * Lq + EV),
                  sphere(Aq.foot, 7 * Lq + EV),
                ],
              }
            );
          })
            .sort((Nq, Zq) => Nq.q.depth - Zq.q.depth)
            .forEach(({ i: Nq, q: Zq, w: Aq, foot: dq }) => {
              Aq < 0.05 ||
                (HA(j, yA.fur, dq(1.3 * Aq)),
                HA(j, yA.tan, dq(0)),
                tq(
                  [Zq],
                  [eA.BODY, 1, 2, 3, 4].filter((Lq) => Lq !== Nq + 1),
                ));
            });
        }
        const mq = ["legFL", "legFR", "legBL", "legBR"];
        function qV(j, xA, eA, yA, tq) {
          const mA = tq.coat,
            bA = DV(eA),
            Xq = yA.V(0, yA.SE, yA.CE),
            zq = yA.up(xA),
            Nq = 511,
            Zq = (...nq) => nq.reduce((kq, Hq) => kq & ~(1 << Hq), Nq),
            Aq = (nq, kq = 0.5, Hq = 1) => ellipsoid(nq, kq, Hq),
            dq = (nq) => {
              if (nq === yA.TAIL)
                return xA.tail.map((G, X) =>
                  sphere(G, yA.mix(yA.DIM.tailR0, yA.DIM.tailR1, Math.pow(X / yA.DIM.tailN, 0.9))),
                );
              if (nq === yA.BODY)
                return [0, 0.25, 0.5, 0.75, 1].map((G) => {
                  const X = (1 - G) * (1 - G),
                    A = 2 * G * (1 - G),
                    e = G * G,
                    a = (c) => yA.mix(V[c][0], V[c][1], zq);
                  return sphere(yA.spine(xA, G), (X * a("pelvis") + A * a("mid") + e * a("chest")) * 0.96);
                });
              const kq = xA[mq[nq - 1]],
                Hq = yA.lerpV(kq.hip, kq._front ? xA.chest : xA.pelvis, 0.22),
                o = (G) => kq.knee[G] * 1.7 - (kq.hip[G] + kq.paw[G]) * 0.35,
                Q = yA.V(o("x"), o("y"), o("z")),
                y = aV.ANIMALS[s].body,
                F = kq._front ? y.front[0] : yA.mix(...y.back[0], zq),
                J = kq._front ? y.front[1] : yA.mix(...y.back[1], zq);
              return [0, 0.25, 0.5, 0.75, 1]
                .map((G) =>
                  sphere(yA.bez(Hq, Q, kq.paw, G), (1 - G) * (1 - G) * F + 2 * G * (1 - G) * J + G * G * y.paw),
                )
                .concat([sphere(kq.foot, 5)]);
            },
            Lq = (nq, kq) => {
              const Hq = Zq(...kq);
              let o = kq.slice(),
                Q = [];
              for (const y of nq)
                if (o.length && yA.depthAt(y.x, y.y, Hq) > y.depth + 1)
                  for (const F of o.slice())
                    yA.depthAt(y.x, y.y, Zq(F)) > y.depth + 1 && (Q.push(F), (o = o.filter((J) => J !== F)));
              Q.length && HA(j, mA.fur, ...Q.map(dq));
            },
            nV = [yA.BODY, 1, 2, 3, 4, yA.TAIL],
            SV = (nq) => {
              const kq = yA.mix(0.74, 1, yA.smooth(-nq, -jq, 0.38 - jq));
              nq < jq && HA(j, mA.fur, [Aq(yq(0, 0, 0, ...q), 0, kq)]);
            },
            EV = () => {
              if (!IA) return;
              const nq = xA.tail,
                kq = yA.DIM.tailN,
                Hq = yA.project(nq[kq]);
              if (yA.depthAt(Hq.x, Hq.y, 1 << yA.TAIL) > Hq.depth + 14) return;
              const o = [0.72, 0.8, 0.88, 0.94, 1].map((Q) => {
                const y = qq(kq - 1, Math.floor(Q * kq));
                return yA.lerpV(nq[y], nq[y + 1], Q * kq - y);
              });
              (HA(
                j,
                mA.tan,
                o.map((Q, y) => sphere(Q, 4.6 + (0.4 * (y + 1)) / 5)),
              ),
                Lq(o.map(yA.project), [yA.BODY, 1, 2, 3, 4]),
                o.some((Q) => {
                  const y = yA.project(Q);
                  return yA.depthAt(y.x, y.y, Zq(yA.SKULL)) > y.depth;
                }) && HA(j, mA.fur, [Aq(yq(0, 0, 0, ...q), 1.2)]));
            },
            mV =
              xA.tail[yA.DIM.tailN].z * yA.CE + xA.tail[yA.DIM.tailN].y * yA.SE >
              xA.head.z * yA.CE + xA.head.y * yA.SE;
          (mV || EV(), nA && !mV && FA(j, xA, yA, mA, Lq, !1));
          const AV = [1, -1]
              .map((nq) => {
                const kq = YA(nq, nq > 0 ? eA.earL : eA.earR, tq.hi, yA),
                  Hq = xA.headAxes,
                  o = (kq.length >> 1) + 1;
                let Q = 0,
                  y = 0,
                  F = 0;
                for (let G = 0; G < o; G++) ((Q += kq[G].x / q[0]), (y += kq[G].y / q[1]), (F += kq[G].z / q[2]));
                const J =
                  yA.dot(
                    yA.V(
                      Hq.x.x * Q + Hq.y.x * y + Hq.z.x * F,
                      Hq.x.y * Q + Hq.y.y * y + Hq.z.y * F,
                      Hq.x.z * Q + Hq.y.z * y + Hq.z.z * F,
                    ),
                    Xq,
                  ) /
                  l /
                  (JA(Q, y, F) || 1);
                return { L: kq, f: J };
              })
              .sort((nq, kq) => nq.f - kq.f),
            oV = (nq) =>
              mA.ear &&
              HA(
                j,
                mA.ear,
                nq.L.map((kq) => Aq(kq, 0.6)),
              ),
            pV = (nq) => {
              if (!mA.ear) return;
              const kq = [],
                Hq = xA.headAxes.z;
              (nq.L.forEach((o, Q) => {
                if (Q % 2 === 0)
                  for (const y of [-0.75, 0, 0.75]) {
                    const F = yA.project(yA.add(yA.hp(xA, o.x, o.y, o.z), Hq, o.th * y));
                    ((F.depth += 2), kq.push(F));
                  }
              }),
                Lq(kq, nV));
            },
            Rq = yA.dot(xA.headAxes.z, Xq) / l,
            BV = bA > 0.02 ? vq(bA) : null,
            kV = BV ? Fq(eA, bA) : 0,
            VV = () => {
              const nq = [];
              if (
                (BV && (nq.push([mA.tan, BV], [mA.mouth, oq(bA)]), kV > 0.02 && nq.push([mA.tongue, hq(bA, kV)])),
                nq.push([mA.tan, g.slice(1)], [mA.nose, [C]]),
                Rq < -0.1)
              ) {
                const kq = nq.pop(),
                  Hq = nq[2] && nq[2][0] === mA.tongue ? nq.splice(2, 1) : [];
                nq.unshift(kq, ...Hq);
              }
              vA &&
                HA(
                  j,
                  mA.fur,
                  g.slice(1).map((kq) => Aq(kq, 2.2)),
                  ...(BV ? [[Aq(BV, 2.2)]] : []),
                );
              for (const [kq, Hq] of nq)
                HA(
                  j,
                  kq,
                  Hq.map((o) => Aq(o, kq === mA.tan ? 0.7 : 0.2)),
                );
            },
            xV = () =>
              Lq(
                g
                  .slice(1)
                  .concat(C)
                  .map((nq) => {
                    const kq = yA.project(yA.hp(xA, nq.x, nq.y, nq.z));
                    return ((kq.depth += nq.r[2] * 0.6), kq);
                  }),
                nV,
              ),
            YV = () => {
              WA &&
                Rq < 0.3 &&
                HA(j, mA.fur, [Aq(yq(0, 0, 0, ...q), 0, yA.mix(0.05, 1, yA.smooth(-Rq, -0.3, 0.12)))]);
            };
          Rq < 0 && (VV(), WA ? YV() : SV(Rq));
          for (const nq of AV) nq.f < jq && (oV(nq), pV(nq), SV(nq.f));
          (vA && pA(j, xA, yA, mA, Lq), EA && Sq(j, xA, yA, mA, Lq, nV), Rq >= 0 && (VV(), YV()), xV());
          for (const nq of AV)
            nq.f >= jq &&
              (mA.ear === mA.tan &&
                HA(
                  j,
                  mA.fur,
                  nq.L.map((kq) => Aq(kq, 2.4)),
                ),
              oV(nq),
              pV(nq));
          (mV && EV(), nA && mV && FA(j, xA, yA, mA, Lq, !0));
        }
        function uq(j) {
          const xA = QA(0, qq(1, (j.pelvis.y - 12) / 10)),
            eA = xA * xA * (3 - 2 * xA),
            yA = (tq, mA) => Object.assign({}, tq, { y: tq.y - zA * eA, z: tq.z + mA * eA });
          return Object.assign({}, j, { pelvis: yA(j.pelvis, -rq), chest: yA(j.chest, rq), head: yA(j.head, rq) });
        }
        function yV(j, xA) {
          for (const mV in Iq) xA.LETTERS[mV] || (xA.LETTERS[mV] = Iq[mV]);
          zA && (j = uq(j));
          const eA = Object.assign({}, j),
            yA = IV(j),
            tq = j.tail,
            mA = QA(0, qq(1, (tq.lift - 0.2) / 0.5)),
            bA = j.root,
            Xq = bA.squash || 1,
            zq = bA.pivotY || 0,
            Nq = 1 / rA(Xq),
            Zq = (mV, AV, oV) =>
              (mV * Nq * VA(bA.roll) + (AV * Xq - zq) * z(bA.roll)) * z(bA.pitch) - oV * Nq * VA(bA.pitch) + zq,
            Aq = j.pelvis,
            dq = j.chest,
            Lq = j.head,
            nV = aV.ANIMALS[s].headPull,
            SV = QA(0, 8 - qq(Zq(Aq.x, Aq.y, Aq.z), Zq(dq.x, dq.y, dq.z))),
            EV =
              QA(
                Zq(xA.mix(dq.x, Lq.x, nV), xA.mix(dq.y, Lq.y, nV), xA.mix(dq.z, Lq.z, nV)) + SV,
                JA(yA[0] * q[0], yA[1] * q[1], yA[2] * q[2]) * l,
              ) / l;
          return (
            (eA.earL = Object.assign({}, j.earL, { g: yA, floor: EV })),
            (eA.earR = Object.assign({}, j.earR, { g: yA, floor: EV })),
            (eA.tail = Object.assign({}, tq, { curlUp: tq.curlUp + Z * mA })),
            eA
          );
        }
        return {
          kind: "dog",
          head: l,
          mouth: !1,
          ears: YA,
          skull: XA,
          paint: qV,
          pose: yV,
          body: V,
          dim: Object.assign({ skull: q }, t.dim),
          earLoose: !0,
          earMelt: 3,
        };
      }
      const Qq = {
        eye: "#FFE9C6",
        lid: "#2B1509",
        pupil: "#1D0D04",
        mouth: "#701B27",
        tongue: "#F08C91",
        nose: "#17100D",
      };
      if (
        (aV.addAnimal(
          "dog",
          Object.assign(
            tA("dog", {
              HEAD: 0.88,
              SK: [25.2, 21.3, 21],
              BODY: { pelvis: [14.2, 18.4], mid: [13.6, 18.4], chest: [15.6, 17.4], neck: [11.6, 13.4] },
              SICKLE: 0.45,
              EAR: {
                x: 18.6,
                y: 12.6,
                z: -3,
                len: 27.5,
                flare: 0.16,
                thick: [2.6, 3.5, 4.1, 3.9, 3],
                wide: [6.6, 8.4, 9, 8.5, 5.4],
              },
              UPPER: [
                yq(0, -6.8, 11, 13, 8.4, 9),
                yq(0, -7.2, 20.5, 10.6, 7.6, 8),
                yq(0, -7.4, 27.8, 8.8, 6.4, 6.4),
              ],
              NOSE: yq(0, -3.6, 32.2, 4.4, 3.4, 3.1),
              CORNER: yq(0, -9.2, 18, 5.4, 1.6, 2.6),
              LIP: yq(0, -9.6, 27, 6.9, 2.8, 5),
              JAW: { hy: -8.5, hz: 11, y: -2, z: 14, r: 7.4, lip: 5.6 },
              dim: {
                tailLen: 36,
                tailR0: 5.3,
                tailR1: 3.3,
                eyeAz: 0.44,
                eyeEl: 0.24,
                eyeR: 5.3,
                spinEl: 1.14,
                spinR: 7,
              },
            }),
            {
              scale: 1,
              badge: [25, 55.5, 0.66],
              word: "WOOF",
              coats: {
                dog: Object.assign({}, Qq, {
                  label: "Brown dog",
                  fur: "#93603C",
                  rim: "#56331E",
                  ear: "#56331E",
                  tan: "#EFCB99",
                  spin: [
                    [255, 255, 255],
                    [84, 48, 25],
                  ],
                }),
              },
            },
          ),
        ),
        aV.addAnimal(
          "pug",
          Object.assign(
            tA("pug", {
              HEAD: 0.95,
              SK: [27, 20.8, 19.6],
              BODY: { pelvis: [14, 19], mid: [14.8, 19.4], chest: [17, 18.8], neck: [13.6, 15.4] },
              TIP: 0,
              LOW: 3,
              SWIRL: 2,
              MASK: !0,
              EAR: {
                x: 20,
                y: 14.6,
                z: -1,
                len: 14,
                flare: 0.45,
                thick: [2.4, 3, 3.2, 3, 2.4],
                wide: [6, 7, 6.6, 5.4, 3.2],
              },
              UPPER: [
                yq(0, -5.8, 9, 13.6, 9, 8.5),
                yq(0, -6.8, 11.8, 15.4, 9.4, 8.6),
                yq(0, -7, 19.6, 11.4, 8, 6.2),
              ],
              NOSE: yq(0, -1.6, 24.8, 4.4, 3, 2.4),
              CORNER: yq(0, -9.6, 13, 6, 1.6, 2.6),
              LIP: yq(0, -9.8, 18.8, 8.4, 2.6, 5),
              JAW: { hy: -9, hz: 6, y: -2, z: 12.4, r: 8.8, lip: 6.8 },
              dim: {
                tailLen: 45,
                tailR0: 5.5,
                tailR1: 5,
                eyeAz: 0.55,
                eyeEl: 0.17,
                eyeR: 5.8,
                spinEl: 1.12,
                spinR: 7,
              },
            }),
            {
              scale: 0.95,
              badge: [25, 55.5, 0.66],
              word: "ARF",
              coats: {
                pug: Object.assign({}, Qq, {
                  label: "Pug",
                  fur: "#D8C2A0",
                  rim: "#46362F",
                  tan: "#46362F",
                  ear: "#46362F",
                  mouth: "#B4384A",
                  nose: "#120C0B",
                  spin: [
                    [255, 255, 255],
                    [128, 102, 68],
                  ],
                }),
              },
            },
          ),
        ),
        aV.addAnimal(
          "dachshund",
          Object.assign(
            tA("dachshund", {
              HEAD: 0.8,
              SK: [22.2, 19.4, 21.6],
              BODY: { pelvis: [12, 16.4], mid: [11.6, 16.4], chest: [13.4, 15.6], neck: [10, 12] },
              TIP: 0,
              LOW: 10,
              LONG: 8,
              MARKS: [[0.34, 0.64, 0.18]],
              SOCKS: 0.2,
              EAR: {
                x: 17,
                y: 11.4,
                z: -4,
                len: 31,
                flare: 0.12,
                thick: [2.6, 3.4, 4, 3.8, 3],
                wide: [6, 7.6, 9, 9, 6],
              },
              UPPER: [yq(0, -5.8, 11, 11, 8, 9), yq(0, -6.8, 25, 8.4, 6.6, 9), yq(0, -7.4, 38, 6.6, 5.2, 6)],
              NOSE: yq(0, -4.4, 42.4, 3.9, 3.1, 2.8),
              CORNER: yq(0, -8.6, 21, 4.4, 1.6, 2.6),
              LIP: yq(0, -9, 36, 5.4, 2.4, 5),
              JAW: { hy: -8, hz: 12, y: -2, z: 22, r: 5.8, lip: 4.3 },
              dim: {
                tailLen: 40,
                tailR0: 4.2,
                tailR1: 1.9,
                eyeAz: 0.44,
                eyeEl: 0.26,
                eyeR: 4.9,
                spinEl: 1.14,
                spinR: 6.6,
              },
            }),
            {
              scale: 1,
              badge: [25, 55.5, 0.66],
              word: "WOOF",
              coats: {
                dachshund: Object.assign({}, Qq, {
                  label: "Dachshund",
                  lid: "#F0CB98",
                  fur: "#2D221E",
                  rim: "#584336",
                  ear: "#584336",
                  tan: "#CB8742",
                  spin: [
                    [255, 255, 255],
                    [90, 76, 70],
                  ],
                }),
              },
            },
          ),
        ),
        !B)
      )
        return;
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
        _ = () => (aV.ANIMALS[B.animal] || {}).kind === "dog";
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
          walk(s, t, l) {
            const q = l(s);
            GA(q, s, 2, 26 * cA);
            const V = 0.5 + 0.5 * Wq(2 * s - 0.55);
            return (
              (q.earL.pitch = q.earR.pitch = 0.05),
              PA(q, 0.05 + 0.2 * V, 0.05 + 0.2 * V),
              (q.pelvis.roll += 2 * cA * wA(2 * s)),
              q
            );
          },
          run(s, t, l) {
            const q = l(s),
              V = 0.5 + 0.5 * Wq(s - 0.72);
            return (
              (q.earL.pitch = q.earR.pitch = 0.75 - 0.35 * V),
              (q.earL.splay = q.earR.splay = 0.15 + 0.75 * V),
              (q.tail.lift += 12 * cA),
              (q.tail.curlUp += 10 * cA),
              kA(q, 1, s, 1),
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
          walk: [2, 0.3],
          run: [2, 0.2],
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
          if (
            ((t === "sit" || t === "loading") && ((s.tail.lift = 0), (s.tail.curlUp = 4.4)),
            t === "roll" && ((s.tail.lift = 1.4), (s.tail.curlUp = 6)),
            t === "sit" && (s.head.roll += 17 * cA * iV(l, 0.2, 0.44, 0.05) - 15 * cA * iV(l, 0.58, 0.8, 0.05)),
            t === "walk" || t === "run")
          ) {
            const q = wA(l - 0.1) * (t === "walk" ? 1 : 0.5);
            ((s.pelvis.roll += 6 * cA * q), (s.pelvis.x += 1.6 * q), (s.chest.roll += 4 * cA * q));
          }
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
      const aV = UA.CatRig,
        B = UA.CatClips,
        { sin: VA, cos: z, sqrt: rA, max: aq, min: qq, abs: QA, PI: lA, hypot: $A } = Math,
        JA = lA * 2,
        OA = B.tools,
        { clamp: jA, mix: Gq, ss: Iq, bump: IV, win: yq, clone: DV, over: Fq, add: gq, seq: Eq, DEG: fA } = OA,
        eq = {
          head: 0.92,
          skull: [24.5, 20.5, 21],
          cheek: [12, 10, 11],
          cx: 15,
          cy: -8.5,
          cz: 6,
          bodyR: 18,
          earX: 19,
          earY: 16,
          earR: 7.2,
          bz: 0.55,
          hy: 0.62,
          hz: 0.6,
          hz0: 4,
          by: 10.5,
          tl: -40,
          tlen: 11.5,
          tr: [3, 2.6],
        };
      function iq(M, _, hA) {
        const d = { x: 0, y: M.SE, z: M.CE },
          DA = M.nrm(M.V(...hA.map((l) => M.dot(l, d) / M.dot(l, l)))),
          n = M.nrm(M.cross(QA(DA.y) < 0.9 ? M.V(0, 1, 0) : M.V(1, 0, 0), DA)),
          Y = M.cross(DA, n),
          s = M.project(_),
          t = hA.map(M.project);
        return {
          q: DA,
          e1: n,
          e2: Y,
          at: (l, q, V) => [
            s.x + t[0].x * l + t[1].x * q + t[2].x * V,
            s.y + t[0].y * l + t[1].y * q + t[2].y * V,
          ],
          depth: s.depth,
          rim(l) {
            const q = z(l),
              V = VA(l);
            return this.at(n.x * q + Y.x * V, n.y * q + Y.y * V, n.z * q + Y.z * V);
          },
        };
      }
      const cq = (M, _) => {
          (_.forEach((hA, d) => (d ? M.lineTo(hA[0], hA[1]) : M.moveTo(hA[0], hA[1]))), M.closePath());
        },
        HA = (M, _, hA, d, DA) => {
          const n = $A(d.x - _.x, d.y - _.y),
            Y = Math.atan2(d.y - _.y, d.x - _.x),
            s = Math.acos(aq(-1, qq(1, (hA - DA) / aq(n, 0.001))));
          if (n <= QA(hA - DA)) {
            const [t, l] = hA > DA ? [_, hA] : [d, DA];
            (M.moveTo(t.x + l, t.y), M.arc(t.x, t.y, l, 0, JA));
            return;
          }
          (M.arc(_.x, _.y, hA, Y + s, Y - s + JA), M.arc(d.x, d.y, DA, Y - s, Y + s), M.closePath());
        },
        LA = (M, _, hA = 28) =>
          cq(
            M,
            Array.from({ length: hA }, (d, DA) => _.rim((DA / hA) * JA)),
          );
      function tA(M, _, hA, d, DA, n, Y = 24) {
        d = _.nrm(d);
        const s = hA.q,
          t = _.dot(d, s),
          l = rA(1 - DA * DA),
          q = _.sub(s, _.V(d.x * t, d.y * t, d.z * t)),
          V = _.len(q),
          r = _.nrm(q, QA(d.y) < 0.9 ? _.nrm(_.V(d.z, 0, -d.x)) : _.V(1, 0, 0)),
          g = _.cross(d, r),
          C = V < 1e-5 ? (t > 0 ? -2 : 2) : (-DA * t) / (l * V);
        if (C >= 1 && t < DA) return;
        const w = [],
          L = C >= 1 ? 0 : C <= -1 ? lA : Math.acos(C),
          P = (EA) => {
            const Z = l * z(EA),
              IA = l * VA(EA);
            return _.V(
              d.x * DA + r.x * Z + g.x * IA,
              d.y * DA + r.y * Z + g.y * IA,
              d.z * DA + r.z * Z + g.z * IA,
            );
          };
        if (((M.fillStyle = n), M.beginPath(), !L)) LA(M, hA, 40);
        else {
          const EA = aq(6, Math.ceil((Y * L) / lA));
          for (let Z = 0; Z <= EA; Z++) {
            const IA = P(L * ((2 * Z) / EA - 1));
            w.push(hA.at(IA.x, IA.y, IA.z));
          }
          if (L < lA) {
            const Z = P(L),
              IA = Math.atan2(_.dot(Z, hA.e2), _.dot(Z, hA.e1)),
              zA = Math.atan2(_.dot(d, hA.e2), _.dot(d, hA.e1)) - IA,
              rq = Math.atan2(VA(zA), z(zA)),
              nA = Math.ceil(QA(rq) * 6);
            for (let vA = 1; vA < 2 * nA; vA++) w.push(hA.rim(IA + (rq * vA) / nA));
          }
          cq(M, w);
        }
        M.fill();
      }
      const Qq = (() => {
        const M = (l) => {
            const q = $A(...l);
            return l.map((V) => V / q);
          },
          _ = (l, q) => l[0] * q[0] + l[1] * q[1] + l[2] * q[2],
          d = [],
          DA = [
            [M([0.62, -0.5, 0.62]), 0.79],
            [M([-0.62, -0.5, 0.62]), 0.79],
            [M([0, -0.6, 1]), 0.82],
          ],
          n = M([0, -0.62, 1]),
          Y = [1, 0, 0],
          s = [0, n[2], -n[1]],
          t = (l, q) => [0, 1, 2].map((V) => n[V] * z(q) + (Y[V] * z(l) + s[V] * VA(l)) * VA(q));
        for (let l = 0; l < 64; l++) {
          let q = 1.6;
          for (; q > 0.1 && !DA.some(([V, r]) => _(t((l / 64) * JA, q), V) > r);) q -= 0.005;
          d.push(q);
        }
        for (let l = 0; l < 5; l++) {
          const q = d.slice();
          for (let V = 0; V < 64; V++) d[V] = (q[(V + 64 - 1) % 64] + 2 * q[V] + q[(V + 1) % 64]) / 4;
        }
        return d.map((l, q) => {
          const V = t((q / 64) * JA, l);
          return { x: V[0], y: V[1], z: V[2] };
        });
      })();
      function wA(M, _, hA, d) {
        const DA = Qq,
          n = DA.length,
          Y = DA.map((g) => _.dot(g, hA.q));
        let s = 0;
        for (; s < n && Y[s] > 0;) s++;
        if (s < n) {
          let g = 0;
          for (; g < n && Y[(s + g) % n] <= 0;) g++;
          if (g === n) return;
        }
        const t = [],
          l = (g, C) => {
            const w = Y[g] / (Y[g] - Y[C]),
              L = _.lerpV(DA[g], DA[C], w);
            return Math.atan2(_.dot(L, hA.e2), _.dot(L, hA.e1));
          };
        let q = null,
          V = null;
        const r = (g, C) => {
          let w = (C - g) % JA;
          (w < 0 && (w += JA), w > lA * 1.5 && (w -= JA));
          const L = Math.ceil(QA(w) * 6);
          for (let P = 1; P < L; P++) t.push(hA.rim(g + (w * P) / L));
        };
        for (let g = 0; g < n; g++) {
          const C = (s + g) % n,
            w = (C + 1) % n;
          if ((Y[C] > 0 && t.push(hA.at(DA[C].x, DA[C].y, DA[C].z)), Y[C] > 0 != Y[w] > 0)) {
            const L = l(C, w);
            (Y[w] > 0 ? (q != null ? r(q, L) : (V = L)) : (q = L), t.push(hA.rim(L)));
          }
        }
        (q != null && V != null && r(q, V), (M.fillStyle = d), M.beginPath(), cq(M, t), M.fill());
      }
      const Wq = (M, _) => ({ x: M.x * _, y: M.y * _, z: M.z * _ }),
        tV = (M) => {
          const _ = (M.ham || {}).cheek || 0;
          return {
            x: eq.cx + 2.5 * _,
            y: eq.cy,
            z: eq.cz,
            r: [eq.cheek[0] + 3.4 * _, eq.cheek[1] + 2.6 * _, eq.cheek[2] + 2 * _],
          };
        };
      function fq(M) {
        const _ = tV(M);
        return [[Object.assign({}, _), Object.assign({}, _, { x: -_.x })]];
      }
      const Oq = (M, _) => {
        const hA = -jA(_.pitch, -0.5, 1.7) * 0.8,
          d = -0.52 - 0.5 * jA(_.splay, -0.6, 1),
          DA = eq.earR,
          n = eq.earX - 4,
          Y = eq.earY - 5,
          s = -2,
          t = DA * 0.95 * z(hA),
          l = DA * 0.95 * VA(hA);
        return { x: M * (n - t * VA(d)), y: Y + t * z(d), z: s + l, a: hA, b: M * d, r: DA };
      };
      function wV(M, _) {
        const hA = Oq(M, _),
          d = [];
        for (let DA = 0; DA < 3; DA++) {
          const n = 1 - DA * 0.18;
          d.push({
            x: hA.x * n + M * (eq.earX - 6) * (1 - n),
            y: hA.y * n + (eq.earY - 7) * (1 - n),
            z: hA.z * n - 2 * (1 - n),
            hw: hA.r,
            hh: hA.r,
            th: hA.r,
            a: hA.a,
            b: hA.b,
          });
        }
        return d;
      }
      const _q = {
        S: [
          7,
          [
            [6.9, 1.6],
            [5.4, 0.1],
            [2.6, -0.1],
            [0.5, 1.7],
            [1.1, 3.9],
            [3.6, 5],
            [6.1, 6.3],
            [6.6, 8.3],
            [4.7, 10],
            [2, 10],
            [-0.2, 8.3],
          ],
        ],
        Q: [
          10.2,
          [
            [5.4, -0.2],
            [2.3, 0.4],
            [0.3, 2.8],
            [0, 6],
            [1.5, 9],
            [4.4, 10.2],
            [7.4, 9],
            [9.1, 6.2],
            [9, 3],
            [7.1, 0.6],
            [4.2, -0.1],
          ],
          [
            [5.4, 6.9],
            [9.8, 10.9],
          ],
        ],
        U: [
          8.4,
          [
            [0.1, -0.2],
            [0, 4.2],
            [0.5, 7.6],
            [1.9, 9.6],
            [4.1, 10.2],
            [6.3, 9.6],
            [7.8, 7.5],
            [8.2, 4],
            [8.3, -0.4],
          ],
        ],
        A: [
          8.8,
          [
            [-0.2, 10.2],
            [4.3, -0.4],
            [8.9, 10],
          ],
          [
            [1.7, 6.8],
            [7.2, 6.5],
          ],
        ],
        K: [
          7.4,
          [
            [0.4, -0.3],
            [0.2, 10.2],
          ],
          [
            [7, -0.2],
            [0.6, 5.6],
          ],
          [
            [2.5, 4.2],
            [7.6, 10.2],
          ],
        ],
      };
      function iV(M, _) {
        for (const g in _q) _.LETTERS[g] || (_.LETTERS[g] = _q[g]);
        M = DV(M);
        const hA = M.pelvis,
          d = M.chest,
          DA = M.head,
          n = DA.x - d.x,
          Y = DA.y - d.y,
          s = DA.z - d.z,
          t = d.y - hA.y;
        ((hA.y = eq.by + 1 + 0.36 * hA.y),
          (d.y = hA.y - 1 + 0.62 * t),
          (hA.z *= eq.bz),
          (d.z *= eq.bz),
          (DA.x = d.x + 0.75 * n),
          (DA.y = d.y + eq.hy * Y),
          (DA.z = d.z + eq.hz * s + eq.hz0));
        const l = M.legFL,
          q = M.legFR,
          V = Iq(0, 34, qq(l.y, q.y)) * Iq(28, 38, qq(l.z, q.z));
        ((d.y += 11 * V), (d.z += 4 * V), (DA.y += 11 * V), (DA.z += 3 * V));
        for (const g of [M.legBL, M.legBR]) g.y > 0 && (g.y *= 0.5);
        const r = M.eyes.open;
        return (
          (M.eyes.open = r < 0.42 ? 0.1 * r : Gq(0.042, aq(r, 0.6), Iq(0.42, 0.5, r))),
          (M.ham = {
            cheek: jA(aq(M.tail.wave, M.spinner.alpha * (0.72 + 0.28 * OA.sin(M.spinner.phase)))),
            nose: VA(M.tail.phase),
          }),
          (M.tail = Object.assign(M.tail, {
            lift: Gq(180, Gq(eq.tl, 35, Iq(4, 16, t)), jA(M.tail.ground)) * fA,
            curlUp: 0.6,
            side: 0.4 * jA(M.tail.side, -0.6, 0.6),
            curlSide: 0,
            wave: 0,
            phase: 0,
          })),
          M
        );
      }
      function Tq(M, _, hA, d, DA) {
        const n = hA.headAxes,
          Y = [n.x, n.y, n.z].map(_.project),
          s = _.project(_.hp(hA, 0, d.y * DA, d.z * DA)),
          t = Y[0].x * d.x * DA,
          l = Y[0].y * d.x * DA,
          q = [];
        for (let V = 0; V < 40; V++) {
          const r = (V / 40) * JA,
            g = z(r),
            C = VA(r),
            w = Y.map((IA, zA) => (IA.x * g + IA.y * C) * d.r[zA] * DA),
            L = $A(...w) || 1,
            P = t * g + l * C > 0 ? 1 : -1;
          let EA = s.x + P * t,
            Z = s.y + P * l;
          (Y.forEach((IA, zA) => {
            ((EA += (IA.x * d.r[zA] * DA * w[zA]) / L), (Z += (IA.y * d.r[zA] * DA * w[zA]) / L));
          }),
            q.push([EA, Z]));
        }
        cq(M, q);
      }
      function gV(M, _, hA, d, { coat: DA }) {
        const { V: n, project: Y, smooth: s } = d,
          t = _.headAxes,
          l = d.DIM.skull,
          q = Y(_.head).depth,
          V = d.nrm(d.sub(_.chest, _.pelvis), n(0, 1, 0)),
          r = d.back(_),
          g = d.cross(r, V),
          C = d.len(d.sub(_.chest, _.pelvis)) / 2,
          w = eq.bodyR + 1.5,
          L = d.up(_),
          P = iq(d, d.lerpV(_.pelvis, _.chest, 0.5), [Wq(g, w), Wq(r, w), Wq(V, C + w)]),
          EA = ["legFL", "legFR", "legBL", "legBR"]
            .map((vA) => {
              const WA = _[vA],
                jq = Y(WA._front ? d.lerpV(WA.hip, _.chest, 0.22) : WA.knee),
                YA = Y(WA.paw),
                vq = WA.dir,
                hq = d.nrm(d.cross(n(0, 1, 0), vq), n(1, 0, 0)),
                oq = iq(d, WA.foot, [Wq(hq, 5.4), Wq(d.cross(vq, hq), 4.8), Wq(vq, 7.2)]),
                XA = Y(WA.foot),
                Sq = WA._front ? s(WA.paw.y - hA.root.y, 12, 26) : 1,
                FA = s(oq.depth - P.depth, -7, -1),
                pA = qq(FA, s(oq.depth - q, 3, 9)),
                mq = (uq) => {
                  uq > 0 &&
                    Sq > 0 &&
                    ((M.fillStyle = DA.fur),
                    M.beginPath(),
                    WA._front ? HA(M, jq, 5 * Sq * uq, YA, 4.6 * Sq * uq) : HA(M, jq, 8.2 * uq, YA, 5 * uq),
                    M.fill());
                },
                qV = (uq) => {
                  uq <= 0 ||
                    ((M.fillStyle = DA.pink),
                    M.beginPath(),
                    cq(
                      M,
                      Array.from({ length: 20 }, (yV, j) => {
                        const xA = oq.rim((j / 20) * JA);
                        return [XA.x + (xA[0] - XA.x) * uq, XA.y + (xA[1] - XA.y) * uq];
                      }),
                    ),
                    M.fill());
                };
              return { depth: oq.depth, overBody: FA, overHead: pA, fur: mq, paw: qV };
            })
            .sort((vA, WA) => vA.depth - WA.depth),
          Z = (vA) => {
            for (const WA of EA) WA.fur(vA(WA));
            for (const WA of EA) WA.paw(vA(WA));
          },
          IA = tV(hA),
          zA = iq(d, _.head, [Wq(t.x, l[0] * 1.14), Wq(t.y, l[1] * 1.06), Wq(t.z, l[2] * 1.05)]),
          rq = (vA) => {
            vA <= 0 ||
              (M.save(),
              M.beginPath(),
              d.lump(M, _, 0, 0, 0, l[0] * vA, l[1] * vA, l[2] * vA),
              Tq(M, d, _, IA, vA),
              (M.fillStyle = DA.fur),
              M.fill(),
              M.clip(),
              wA(M, d, zA, DA.cream),
              M.restore());
          },
          nA = s(q - P.depth, -8, 0);
        (Z((vA) => (vA.overBody < 1 ? 1 : 0)),
          nA < 1 && rq(1),
          (M.fillStyle = DA.fur),
          M.beginPath(),
          LA(M, P),
          M.fill(),
          tA(M, d, P, n(0, -1, Gq(0.35, 0.1, L)), Gq(0.56, 0.42, L), DA.cream),
          Z((vA) => (vA.overHead < 1 ? vA.overBody : 0)),
          rq(nA));
        for (const vA of [1, -1]) {
          const WA = Oq(vA, vA > 0 ? hA.earL : hA.earR),
            jq = z(WA.a),
            YA = VA(WA.a),
            vq = z(WA.b),
            hq = VA(WA.b),
            oq = (pA, mq, qV) => {
              const uq = mq * jq - qV * YA,
                yV = mq * YA + qV * jq,
                j = pA * vq - uq * hq,
                xA = pA * hq + uq * vq;
              return n(
                t.x.x * j + t.y.x * xA + t.z.x * yV,
                t.x.y * j + t.y.y * xA + t.z.y * yV,
                t.x.z * j + t.y.z * xA + t.z.z * yV,
              );
            },
            XA = iq(d, d.hp(_, WA.x, WA.y, WA.z), [oq(WA.r, 0, 0), oq(0, WA.r, 0), oq(0, 0, WA.r)]),
            Sq = Y((vA > 0 ? _.earL : _.earR).tip),
            FA =
              s(Sq.depth + WA.r - d.depthAt(Sq.x, Sq.y, (1 << d.EARL) | (1 << d.EARR) | (1 << d.SKULL)), 2, 7) *
              s(XA.depth - q, -16, -9);
          FA <= 0 || tA(M, d, XA, n(vA * 0.6, 0.05, 1), Gq(1, 0.72, FA), DA.pink, 16);
        }
        for (const vA of EA) vA.fur(vA.overHead ** 4);
        for (const vA of EA) vA.paw(vA.overHead);
      }
      aV.addAnimal("hamster", {
        coats: {
          hamster: {
            label: "Golden hamster",
            fur: "#EDBB72",
            rim: "#D99F52",
            eye: "#FFF6E2",
            lid: "#5A3512",
            pupil: "#1D0D04",
            spin: [
              [255, 255, 255],
              [176, 112, 42],
            ],
            mouth: "#7A1E2A",
            cream: "#FFF3DC",
            pink: "#F2A79B",
            nose: "#D9695F",
          },
        },
        dim: {
          skull: eq.skull,
          thigh: 9,
          shin: 8.5,
          upper: 10,
          fore: 10,
          tailN: 12,
          tailLen: eq.tlen,
          tailR0: eq.tr[0],
          tailR1: eq.tr[1],
          eyeAz: 0.45,
          eyeEl: 0.16,
          eyeR: 5.7,
          eyeW: 1.5,
          spinEl: 0.92,
          spinR: 6.6,
          spokeL: 4.8,
          spokeW: 3.1,
        },
        head: eq.head,
        headPull: 1,
        scale: 0.94,
        badge: [23, 52, 0.68],
        body: {
          pelvis: [eq.bodyR + 2, eq.bodyR + 2.5],
          mid: [eq.bodyR + 1, eq.bodyR + 1],
          chest: [eq.bodyR - 1.5, eq.bodyR - 1],
          neck: [eq.bodyR - 2, eq.bodyR - 0.5],
          front: [6.4, 5.4],
          back: [
            [8, 10],
            [6.6, 8],
          ],
          paw: 4.5,
          foot: [4.2, 6.4, 4.8],
        },
        earMelt: 3,
        earLoose: !0,
        word: "SQUEAK",
        mouth: !1,
        skull: fq,
        ears: wV,
        pose: iV,
        paint: gV,
      });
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
        $q = (M, _, hA) => {
          const d = hA(M);
          return (
            (d.pelvis.x += 1.2 * OA.cos(M - 0.31)),
            (d.pelvis.y += 1.6 * OA.cos(4 * M)),
            (d.chest.y += 1.6 * OA.cos(4 * M - 0.3)),
            (d.head.y -= 1.5),
            d
          );
        },
        xq = (M, _, hA) => {
          const d = hA(M),
            DA = 0.35;
          for (const Y of ["pelvis", "chest", "head"])
            for (const s of ["y", "z"])
              d[Y][s] = Gq(
                { pelvis: { y: 27, z: -16.5 }, chest: { y: 26, z: 15 }, head: { y: 46, z: 29 } }[Y][s],
                d[Y][s],
                DA,
              );
          const n = 1.6 * OA.cos(4 * M);
          return (
            (d.pelvis.y += n),
            (d.chest.y += n),
            (d.head.y += 0.6 * n),
            (d.earL.pitch += 0.2),
            (d.earR.pitch += 0.2),
            d
          );
        },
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
        walk: $q,
        run: xq,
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
      const aV = UA.CatRig,
        B = UA.CatClips,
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
          frac: fA,
          DEG: eq,
        } = OA,
        iq = {
          head: 0.84,
          skull: [22.5, 20.5, 21.5],
          cheek: [9, 8.5, 9.5],
          cx: 12,
          cy: -8,
          cz: 8,
          earLen: 35,
          earW: 6.6,
          earT: 4,
          earX: 8.5,
          earY: 12,
          earZ: -3,
          splay: 0.2,
          fold: [0, 0],
        };
      function cq(n, Y, s) {
        const t = { x: 0, y: n.SE, z: n.CE },
          l = n.nrm(n.V(...s.map((C) => n.dot(C, t) / n.dot(C, C)))),
          q = n.nrm(n.cross(QA(l.y) < 0.9 ? n.V(0, 1, 0) : n.V(1, 0, 0), l)),
          V = n.cross(l, q),
          r = n.project(Y),
          g = s.map(n.project);
        return {
          q: l,
          e1: q,
          e2: V,
          at: (C, w, L) => [
            r.x + g[0].x * C + g[1].x * w + g[2].x * L,
            r.y + g[0].y * C + g[1].y * w + g[2].y * L,
          ],
          depth: r.depth,
          rim(C) {
            const w = z(C),
              L = VA(C);
            return this.at(q.x * w + V.x * L, q.y * w + V.y * L, q.z * w + V.z * L);
          },
        };
      }
      const HA = (n, Y) => {
          (Y.forEach((s, t) => (t ? n.lineTo(s[0], s[1]) : n.moveTo(s[0], s[1]))), n.closePath());
        },
        LA = (n, Y, s, t, l) => {
          const q = $A(t.x - Y.x, t.y - Y.y),
            V = Math.atan2(t.y - Y.y, t.x - Y.x),
            r = Math.acos(aq(-1, qq(1, (s - l) / aq(q, 0.001))));
          if (q <= QA(s - l)) {
            const [g, C] = s > l ? [Y, s] : [t, l];
            (n.moveTo(g.x + C, g.y), n.arc(g.x, g.y, C, 0, JA));
            return;
          }
          (n.arc(Y.x, Y.y, s, V + r, V - r + JA), n.arc(t.x, t.y, l, V - r, V + r), n.closePath());
        },
        tA = (n, Y, s = 28) =>
          HA(
            n,
            Array.from({ length: s }, (t, l) => Y.rim((l / s) * JA)),
          );
      function Qq(n, Y, s, t, l, q, V = 24) {
        t = Y.nrm(t);
        const r = s.q,
          g = Y.dot(t, r),
          C = rA(1 - l * l),
          w = Y.sub(r, Y.V(t.x * g, t.y * g, t.z * g)),
          L = Y.len(w),
          P = Y.nrm(w, QA(t.y) < 0.9 ? Y.nrm(Y.V(t.z, 0, -t.x)) : Y.V(1, 0, 0)),
          EA = Y.cross(t, P),
          Z = L < 1e-5 ? (g > 0 ? -2 : 2) : (-l * g) / (C * L);
        if (Z >= 1 && g < l) return;
        const IA = [],
          zA = Z >= 1 ? 0 : Z <= -1 ? lA : Math.acos(Z),
          rq = (nA) => {
            const vA = C * z(nA),
              WA = C * VA(nA);
            return Y.V(
              t.x * l + P.x * vA + EA.x * WA,
              t.y * l + P.y * vA + EA.y * WA,
              t.z * l + P.z * vA + EA.z * WA,
            );
          };
        if (((n.fillStyle = q), n.beginPath(), !zA)) tA(n, s, 40);
        else {
          const nA = aq(6, Math.ceil((V * zA) / lA));
          for (let vA = 0; vA <= nA; vA++) {
            const WA = rq(zA * ((2 * vA) / nA - 1));
            IA.push(s.at(WA.x, WA.y, WA.z));
          }
          if (zA < lA) {
            const vA = rq(zA),
              WA = Math.atan2(Y.dot(vA, s.e2), Y.dot(vA, s.e1)),
              jq = Math.atan2(Y.dot(t, s.e2), Y.dot(t, s.e1)) - WA,
              YA = Math.atan2(VA(jq), z(jq)),
              vq = Math.ceil(QA(YA) * 6);
            for (let hq = 1; hq < 2 * vq; hq++) IA.push(s.rim(WA + (YA * hq) / vq));
          }
          HA(n, IA);
        }
        n.fill();
      }
      const wA = (() => {
        const n = (C) => {
            const w = $A(...C);
            return C.map((L) => L / w);
          },
          Y = (C, w) => C[0] * w[0] + C[1] * w[1] + C[2] * w[2],
          t = [],
          l = [
            [n([0.3, -0.52, 0.85]), 0.86],
            [n([-0.3, -0.52, 0.85]), 0.86],
          ],
          q = n([0, -0.55, 0.9]),
          V = [1, 0, 0],
          r = [0, q[2], -q[1]],
          g = (C, w) => [0, 1, 2].map((L) => q[L] * z(w) + (V[L] * z(C) + r[L] * VA(C)) * VA(w));
        for (let C = 0; C < 64; C++) {
          let w = 1.6;
          for (; w > 0.1 && !l.some(([L, P]) => Y(g((C / 64) * JA, w), L) > P);) w -= 0.005;
          t.push(w);
        }
        for (let C = 0; C < 6; C++) {
          const w = t.slice();
          for (let L = 0; L < 64; L++) t[L] = (w[(L + 64 - 1) % 64] + 2 * w[L] + w[(L + 1) % 64]) / 4;
        }
        return t.map((C, w) => {
          const L = g((w / 64) * JA, C);
          return { x: L[0], y: L[1], z: L[2] };
        });
      })();
      function Wq(n, Y, s, t) {
        const l = wA,
          q = l.length,
          V = l.map((EA) => Y.dot(EA, s.q));
        let r = 0;
        for (; r < q && V[r] > 0;) r++;
        if (r < q) {
          let EA = 0;
          for (; EA < q && V[(r + EA) % q] <= 0;) EA++;
          if (EA === q) return;
        }
        const g = [],
          C = (EA, Z) => {
            const IA = V[EA] / (V[EA] - V[Z]),
              zA = Y.lerpV(l[EA], l[Z], IA);
            return Math.atan2(Y.dot(zA, s.e2), Y.dot(zA, s.e1));
          };
        let w = null,
          L = null;
        const P = (EA, Z) => {
          let IA = (Z - EA) % JA;
          (IA < 0 && (IA += JA), IA > lA * 1.5 && (IA -= JA));
          const zA = Math.ceil(QA(IA) * 6);
          for (let rq = 1; rq < zA; rq++) g.push(s.rim(EA + (IA * rq) / zA));
        };
        for (let EA = 0; EA < q; EA++) {
          const Z = (r + EA) % q,
            IA = (Z + 1) % q;
          if ((V[Z] > 0 && g.push(s.at(l[Z].x, l[Z].y, l[Z].z)), V[Z] > 0 != V[IA] > 0)) {
            const zA = C(Z, IA);
            (V[IA] > 0 ? (w != null ? P(w, zA) : (L = zA)) : (w = zA), g.push(s.rim(zA)));
          }
        }
        (w != null && L != null && P(w, L), (n.fillStyle = t), n.beginPath(), HA(n, g), n.fill());
      }
      const tV = (n, Y) => ({ x: n.x * Y, y: n.y * Y, z: n.z * Y }),
        fq = { x: iq.cx, y: iq.cy, z: iq.cz, r: iq.cheek },
        Oq = () => [[Object.assign({}, fq), Object.assign({}, fq, { x: -fq.x })]],
        wV = (n) =>
          0.62 + 0.38 * Math.sin((Math.min(1, n / 0.62) * lA) / 2) - 0.5 * Math.pow(jA((n - 0.62) / 0.38), 2);
      function _q(n, Y, s, t) {
        const l = [],
          q = { x: n * iq.earX, y: iq.earY, z: iq.earZ },
          V = iq.earLen / t,
          r = iq.fold[n > 0 ? 0 : 1];
        for (let g = 0; g <= t; g++) {
          const C = g / t,
            w = -(jA(Y.pitch, -0.6, 2.4) * Gq(0.8, 1.06, C) + (0.12 + s) * C * C),
            L = -(iq.splay + jA(Y.splay, -0.7, 2.2) - 0.16 * C + r * Iq(0.3, 0.62, C)) * n,
            P = wV(C);
          (l.push({ x: q.x, y: q.y, z: q.z, a: w, b: L, hw: iq.earW * P, hh: 2.6 + 0.6 * P, th: iq.earT * P }),
            (q.x += -Math.sin(L) * z(w) * V),
            (q.y += z(L) * z(w) * V),
            (q.z += VA(w) * V));
        }
        return l;
      }
      let iV = 0;
      const Tq = (n, Y, s) => _q(n, Y, iV, s ? 12 : 7).reverse(),
        gV = {
          T: [
            8,
            [
              [-0.2, 0.3],
              [8.3, -0.1],
            ],
            [
              [4.2, 0.2],
              [3.9, 10.3],
            ],
          ],
          H: [
            8.2,
            [
              [0.3, -0.3],
              [0.1, 10.2],
            ],
            [
              [8, -0.2],
              [8.1, 10],
            ],
            [
              [0.2, 5.2],
              [8, 4.8],
            ],
          ],
          U: [
            8.4,
            [
              [0.1, -0.2],
              [0, 4.2],
              [0.5, 7.6],
              [1.9, 9.6],
              [4.1, 10.2],
              [6.3, 9.6],
              [7.8, 7.5],
              [8.2, 4],
              [8.3, -0.4],
            ],
          ],
          M: [
            10.6,
            [
              [0.2, 10.3],
              [0.9, 0.1],
              [4.7, 6.6],
              [8.5, -0.3],
              [9.5, 10],
            ],
          ],
          P: [
            7,
            [
              [0.4, 10.3],
              [0.2, 0],
            ],
            [
              [0.1, 0.2],
              [4.4, -0.1],
              [6.6, 1.2],
              [6.8, 3.4],
              [5.2, 5.2],
              [0.4, 5.8],
            ],
          ],
        };
      function uV(n, Y) {
        for (const Z in gV) Y.LETTERS[Z] || (Y.LETTERS[Z] = gV[Z]);
        n = DV(n);
        const s = n.pelvis,
          t = n.chest,
          l = n.head,
          q = l.x - t.x,
          V = l.y - t.y,
          r = l.z - t.z,
          g = t.y - s.y;
        ((s.y = 3.5 + 0.74 * s.y),
          (t.y = s.y - 2 + 0.86 * g),
          (s.z *= 0.72),
          (t.z *= 0.74),
          (l.x = t.x + 0.85 * q),
          (l.y = t.y + 0.76 * V),
          (l.z = t.z + 0.66 * r + 2.5));
        const C = n.legFL,
          w = n.legFR,
          L = Iq(8, 34, qq(C.y, w.y)) * Iq(28, 38, qq(C.z, w.z));
        ((t.y += 7 * L), (t.z += 5 * L), (l.y += 7 * L), (l.z += 4 * L));
        const P = n.eyes.open;
        ((n.eyes.open = P < 0.42 ? 0.1 * P : Gq(0.042, aq(P, 0.6), Iq(0.42, 0.5, P))),
          (n.rab = { tip: jA(n.tail.wave, -1.6, 2.2), nose: VA(n.tail.phase) }));
        const EA = jA(Math.atan2(t.y - s.y, aq(4, $A(t.x - s.x, t.z - s.z))), -0.6, 0.5) * (1 - Iq(8, 18, g));
        return (
          Object.assign(n.tail, {
            lift: Gq(180, Gq(-42 - 22 * EA, 12, Iq(8, 18, g)), jA(n.tail.ground)) * eq,
            curlUp: 0,
            side: 0,
            curlSide: 0,
            wave: 0,
            phase: 0,
            ground: 0,
          }),
          n
        );
      }
      const cA = (n, Y, s) =>
        ["legBL", "legBR"].map((t) => {
          const l = n[t];
          return [
            { p: s.add(l.foot, l.dir, -1), r: 4.4 },
            { p: s.add(l.foot, l.dir, 7), r: 3.9 },
          ];
        });
      function lq(n, Y, s, t, l) {
        const q = s.headAxes,
          V = [q.x, q.y, q.z].map(Y.project),
          r = Y.project(Y.hp(s, 0, t.y * l, t.z * l)),
          g = V[0].x * t.x * l,
          C = V[0].y * t.x * l,
          w = [];
        for (let L = 0; L < 40; L++) {
          const P = (L / 40) * JA,
            EA = z(P),
            Z = VA(P),
            IA = V.map((WA, jq) => (WA.x * EA + WA.y * Z) * t.r[jq] * l),
            zA = $A(...IA) || 1,
            rq = g * EA + C * Z > 0 ? 1 : -1;
          let nA = r.x + rq * g,
            vA = r.y + rq * C;
          (V.forEach((WA, jq) => {
            ((nA += (WA.x * t.r[jq] * l * IA[jq]) / zA), (vA += (WA.y * t.r[jq] * l * IA[jq]) / zA));
          }),
            w.push([nA, vA]));
        }
        (w.reduce((L, P, EA) => {
          const Z = w[(EA + 1) % w.length];
          return L + P[0] * Z[1] - Z[0] * P[1];
        }, 0) < 0 && w.reverse(),
          HA(n, w));
      }
      function _A(n, Y, s, t, { hi: l, coat: q }) {
        const { V, project: r, smooth: g } = t,
          C = Y.headAxes,
          w = t.DIM.skull,
          L = r(Y.head).depth,
          P = t.up(Y),
          EA = t.nrm(t.sub(Y.chest, Y.pelvis), V(0, 1, 0)),
          Z = t.back(Y),
          IA = t.cross(Z, EA),
          zA = t.len(t.sub(Y.chest, Y.pelvis)) / 2,
          rq = 17.5,
          nA = cq(t, t.lerpV(Y.pelvis, Y.chest, 0.55), [tV(IA, rq), tV(Z, rq), tV(EA, zA + rq)]),
          vA = 1 - g(s.rab.tip, 0.75, 1.15),
          WA = vA * aq(g(P, 0.5, 0.9), g(t.dot(nA.q, V(0, -1, 0.35)), 0.3, 0.6));
        WA > 0 && Qq(n, t, nA, V(0, -1, 0.35), Gq(1, 0.5, WA), q.light);
        const jq = ["legFL", "legFR", "legBL", "legBR"].map((hq) => {
          const oq = Y[hq],
            XA = r(oq._front ? t.lerpV(oq.hip, Y.chest, 0.22) : oq.knee),
            Sq = r(oq.paw),
            FA = r(oq.foot),
            pA = oq._front ? aq(g(oq.paw.y - s.root.y, 12, 24), 1 - g(P, 0.35, 0.55)) : 1,
            mq = vA * pA * g(FA.depth - nA.depth, -16, -8);
          return {
            over: mq,
            top: qq(mq, g(FA.depth - L, 6, 12)),
            draw(qV) {
              qV <= 0 ||
                ((n.fillStyle = q.fur),
                n.beginPath(),
                oq._front ? LA(n, XA, 5.2 * qV, Sq, 4.8 * qV) : LA(n, XA, 9.5 * qV, Sq, 5 * qV),
                n.fill(),
                n.beginPath(),
                LA(n, Sq, 4.8 * qV, FA, 5 * qV),
                n.fill());
            },
          };
        });
        for (const hq of jq) hq.draw(hq.over);
        const YA = g(L - nA.depth, -8, 0);
        if (YA > 0) {
          const hq = cq(t, Y.head, [tV(C.x, w[0] * 1.08), tV(C.y, w[1] * 1.06), tV(C.z, w[2] * 1.05)]);
          (n.save(),
            n.beginPath(),
            t.lump(n, Y, 0, 0, 0, w[0] * YA, w[1] * YA, w[2] * YA),
            lq(n, t, Y, fq, YA),
            (n.fillStyle = q.fur),
            n.fill(),
            n.clip(),
            Wq(n, t, hq, q.light),
            n.restore());
        }
        const vq = [1, -1]
          .map((hq) => {
            const oq = hq > 0 ? s.earL : s.earR,
              XA = _q(hq, oq, s.rab.tip, 12),
              Sq = [],
              FA = [];
            let pA = 0;
            return (
              XA.forEach((mq, qV) => {
                const uq = z(mq.a),
                  yV = VA(mq.a),
                  j = z(mq.b),
                  xA = VA(mq.b),
                  eA = t.hp(Y, mq.x, mq.y, mq.z),
                  yA = (Nq, Zq, Aq) =>
                    V(
                      C.x.x * Nq + C.y.x * Zq + C.z.x * Aq,
                      C.x.y * Nq + C.y.y * Zq + C.z.y * Aq,
                      C.x.z * Nq + C.y.z * Zq + C.z.z * Aq,
                    ),
                  tq = yA(j, xA, 0),
                  mA = yA(xA * yV, -j * yV, uq),
                  bA = 0.5 * hq,
                  Xq = t.nrm(t.add(tV(mA, z(bA)), tq, VA(bA))),
                  zq = Xq.y * t.SE + Xq.z * t.CE;
                if ((FA.push([r(eA), mq.hw * iq.head]), qV > 1 && qV < 12)) {
                  const Nq = Math.sin(lA * jA((qV - 1) / 11.4)) ** 0.7 * 0.56 * g(zq, 0.02, 0.4);
                  pA = aq(pA, Nq);
                  const Zq = t.add(t.add(eA, mA, mq.th * z(bA)), tq, mq.hw * VA(bA) * 0.7),
                    Aq = tV(tq, z(bA)),
                    dq = tV(mA, -VA(bA)),
                    Lq = t.add(Aq, dq);
                  Sq.push([r(t.add(Zq, Lq, mq.hw * Nq)), r(t.add(Zq, Lq, -mq.hw * Nq))]);
                }
              }),
              { depth: FA[8][0].depth, P: Sq, F: FA, face: pA }
            );
          })
          .sort((hq, oq) => hq.depth - oq.depth);
        vq.forEach((hq, oq) => {
          if (oq && vq[0].face >= 0.05) {
            const FA = (pA) => hq.F[pA][1] * g(hq.F[pA][0].depth - L, -12, -4);
            n.fillStyle = q.fur;
            for (let pA = 3; pA < 12; pA++)
              FA(pA) > 0 &&
                FA(pA + 1) > 0 &&
                (n.beginPath(), LA(n, hq.F[pA][0], FA(pA), hq.F[pA + 1][0], FA(pA + 1)), n.fill());
          }
          if (hq.face < 0.05) return;
          const XA = hq.P.map((FA) => FA[0]).concat(hq.P.map((FA) => FA[1]).reverse()),
            Sq = XA.length;
          ((n.fillStyle = q.pink),
            n.beginPath(),
            n.moveTo((XA[Sq - 1].x + XA[0].x) / 2, (XA[Sq - 1].y + XA[0].y) / 2),
            XA.forEach((FA, pA) => {
              const mq = XA[(pA + 1) % Sq];
              n.quadraticCurveTo(FA.x, FA.y, (FA.x + mq.x) / 2, (FA.y + mq.y) / 2);
            }),
            n.closePath(),
            n.fill());
        });
        for (const hq of jq) hq.draw(hq.top);
        {
          const hq = Y.tail[Y.tail.length - 1],
            oq = r(hq),
            XA =
              g(oq.depth + 11 - t.depthAt(oq.x, oq.y, 1 << t.TAIL), 0, 5) *
              g(oq.depth - r(Y.pelvis).depth, -17.5, -14);
          XA > 0 && ((n.fillStyle = q.light), n.beginPath(), n.arc(oq.x, oq.y, 5 * XA, 0, JA), n.fill());
        }
      }
      aV.addAnimal("rabbit", {
        kind: "rabbit",
        bubble: 18,
        coats: {
          rabbit: {
            label: "Grey rabbit",
            fur: "#98A2AF",
            rim: "#78828F",
            eye: "#FFFFFF",
            lid: "#2E343C",
            pupil: "#14171B",
            spin: [
              [255, 255, 255],
              [92, 101, 112],
            ],
            mouth: "#7A1E2A",
            light: "#EDEFF2",
            pink: "#F0A9AC",
            nose: "#E07C86",
          },
        },
        dim: {
          skull: iq.skull,
          thigh: 11,
          shin: 10,
          upper: 10.5,
          fore: 10.5,
          tailN: 12,
          tailLen: 13,
          tailR0: 5.6,
          tailR1: 6,
          eyeAz: 0.52,
          eyeEl: 0.12,
          eyeR: 5.5,
          eyeW: 1.5,
          spinEl: 0.86,
          spinR: 6.4,
          spokeL: 4.7,
          spokeW: 3,
        },
        head: iq.head,
        headPull: 1,
        scale: 1,
        badge: [24, 54, 0.6],
        body: {
          pelvis: [18.5, 19.5],
          mid: [19.5, 18],
          chest: [13.8, 14.5],
          neck: [11.5, 13],
          front: [6.6, 5.4],
          back: [
            [10.5, 13],
            [8.5, 10.5],
          ],
          paw: 4.6,
          foot: [4.3, 6.8, 4.9],
        },
        earMelt: 3,
        earLoose: !0,
        word: "THUMP",
        mouth: !1,
        skull: (n) => ((iV = n.rab ? n.rab.tip : 0), Oq()),
        ears: Tq,
        lumps: cA,
        pose: uV,
        paint: _A,
      });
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
      const wq = B.strideLength.walk,
        Bq = { legBL: [0, 0.44], legBR: [0.02, 0.44], legFL: [0.52, 0.4], legFR: [0.6, 0.4] };
      function $q(n, Y, s) {
        n = fA(n);
        const t = (wq * Y) / 2;
        if (n < Y) return { z: t - wq * n, y: 0, curl: 0 };
        const l = 1 - Y,
          q = (n - Y) / l,
          V = -wq * l,
          r = q * q,
          g = r * q;
        return {
          z: (2 * g - 3 * r + 1) * -t + (g - 2 * r + q) * V + (3 * r - 2 * g) * t + (g - r) * V,
          y: s * Math.pow(VA(lA * Math.pow(q, 0.85)), 1.25),
          curl: Math.pow(VA(lA * Math.pow(q, 0.7)), 2),
        };
      }
      ((Uq.walk = (n, Y, s) => {
        const t = Pq(s(n), n, 2),
          l = PA("idle");
        for (const V in Bq) {
          const r = $q(n - Bq[V][0], Bq[V][1], V[3] === "F" ? 9 : 10),
            g = t[V];
          ((g.x = (V[4] === "L" ? 1 : -1) * 8.6),
            (g.z = (V[3] === "F" ? 17 : -17) + r.z),
            (g.y = r.y),
            (g.curl = 0.6 * r.curl));
        }
        const q = oA(n - 0.46);
        return (
          Object.assign(t.pelvis, { x: 0, y: 27.5 + 5.5 * oA(n - 0.72), z: -15.5 - 3 * q, roll: 0 }),
          Object.assign(t.chest, { x: 0, y: 28.5 + 5 * oA(n - 0.28), z: 13.5 + 3 * q, roll: 0 }),
          Object.assign(t.head, {
            x: 0,
            y: 53 + 5.5 * oA(n - 0.33),
            z: 24 + 3 * q,
            yaw: 0,
            roll: 0,
            pitch: 3 * eq - 7 * eq * oA(n - 0.24),
          }),
          pq(t, 0.3 + 0.26 * oA(n - 0.4) - t.earL.pitch),
          (t.earL.splay = t.earR.splay = -0.16),
          (t.tail.wave = 0.15 + 0.4 * oA(n - 0.52)),
          (t.shadow.scale = 1 - 0.05 * (0.5 + 0.5 * q)),
          t
        );
      }),
        (Uq.run = (n, Y, s) => {
          const t = Pq(s(n), n, 2),
            l = oA(n - 0.36),
            q = 0.5 + 0.5 * oA(2 * n - 0.74);
          return (
            (t.pelvis.y = 25 + 5 * q + 6 * oA(n - 0.74)),
            (t.chest.y = 26 + 5 * q + 6 * oA(n - 0.22)),
            (t.pelvis.z = -16 - 5 * l),
            (t.chest.z = 14 + 6 * l),
            (t.head.y = 47 + 5 * q + 6 * oA(n - 0.27)),
            (t.head.z = 27 + 5 * l),
            (t.head.pitch = 5 * eq - 9 * eq * oA(n - 0.2)),
            (t.earL.pitch = t.earR.pitch = 0.95 + 0.25 * oA(n - 0.36)),
            (t.earL.splay = t.earR.splay = 0.02),
            (t.tail.wave = 0.25 + 0.35 * oA(n - 0.5)),
            t
          );
        }));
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
        VA = () => UA.CatClips,
        {
          sin: z,
          cos: rA,
          sqrt: aq,
          abs: qq,
          min: QA,
          max: lA,
          exp: $A,
          PI: JA,
          hypot: OA,
          atan2: jA,
          sign: Gq,
          floor: Iq,
        } = Math,
        IV = () => UA.CatRig.ELEVATION,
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
        tA = { left: ["legFL"], right: ["legFR"], both: ["legFL", "legFR"] },
        Qq = ["legFL", "legFR", "legBL", "legBR"],
        wA = {
          tow: 0.026,
          towMax: 34,
          back: 200,
          backLag: 0.06,
          lead: [0.045, 0.115],
          look: 0.12,
          turn: 21,
          turnMax: 17,
          dash: 0.3,
          jumpPx: 150,
          walkOn: 20,
          walkOff: 9,
          runOn: 185,
          runOff: 130,
          walkRate: 3.5,
          runRate: 4.6,
          stretch: [1.32, 1.8],
          ease: { walk: 2.4, run: 2.9 },
          stepAt: 9,
          stepMax: 17,
          settleAt: 2.2,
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
        const lq = VA().clips,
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
        _A.gait = {};
        for (const GA of ["walk", "run"]) {
          const PA = {
            stride: lq[GA].strideLength || (VA().strideLength || {})[GA] || 60,
            mid: {},
            air: [],
            down: {},
          };
          for (const pq of Qq) PA.mid[pq] = [1e9, -1e9];
          const Uq = [];
          for (let pq = 0; pq < 72; pq++) {
            const Pq = lq[GA].pose(pq / 72);
            let wq = 1e9;
            for (const Bq of Qq)
              ((wq = QA(wq, Pq[Bq].y)),
                (PA.mid[Bq][0] = QA(PA.mid[Bq][0], Pq[Bq].z)),
                (PA.mid[Bq][1] = lA(PA.mid[Bq][1], Pq[Bq].z)));
            Uq.push(wq > 0.4);
          }
          for (const pq of Qq) PA.mid[pq] = (PA.mid[pq][0] + PA.mid[pq][1]) / 2;
          for (let pq = 0; pq < 72; pq++) {
            if (!Uq[pq]) {
              PA.air.push(-1);
              continue;
            }
            let Pq = 0,
              wq = 0;
            for (; Pq < 72 && Uq[(pq - Pq - 1 + 72) % 72];) Pq++;
            for (; wq < 72 && Uq[(pq + wq + 1) % 72];) wq++;
            PA.air.push((Pq + 0.5) / (Pq + wq + 1));
          }
          ((PA.airAt = (pq) => PA.air[Iq(eq(pq) * 72) % 72]), (_A.gait[GA] = PA));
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
          r = 0,
          g = _A.heading;
        ((t.x = wq(RA.x) - oA * z(q)), (t.z = Bq(RA.y) - oA * rA(q)));
        let C = { x: wq(RA.x), z: Bq(RA.y) },
          w = null,
          L = 0,
          P = !1,
          EA = 0,
          Z = null,
          IA = null,
          zA = null,
          rq = 0,
          nA = "idle",
          vA = 0,
          WA = 0,
          jq = 0,
          YA = 0,
          vq = 0,
          hq = 0,
          oq = 0,
          XA = 0,
          Sq = { x: RA.x, y: RA.y },
          FA = 0,
          pA = { name: "idle", t: 0 },
          mq = !1,
          qV = 0,
          uq = 0,
          yV = 0,
          j = null,
          xA = [],
          eA = null,
          yA = "idle",
          tq = null,
          mA = null;
        const bA = { d: 0, dir: 1, rate: 0, until: -1e9, demo: -1e9 }, oV = {};
        let nV = 0, SV = 0;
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
              (VV("idle", S), (nA = "idle"), (WA = 0));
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
              (VV("idle", 0.13), (WA = 0), (nA = "idle")),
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
              (VV("idle", 0.16), (WA = 0), (nA = "idle")),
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
            pA.name !== "idle" && (VV("idle", 0.16), (WA = 0), (nA = "idle")));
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
              (pA.name !== "idle" && (VV("idle", 0.16), (WA = 0)), (nA = "idle"), (zA = i));
              return;
            }
            e(i);
          } else i === "idle" ? (VV("idle", 0.16), (WA = 0), (nA = "idle")) : (VV(i, 0.32), (pA.full = !0));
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
        function h(i, I, E) {
          let S = I.x - t.x,
            U = I.z - t.z,
            m = OA(S, U) || 1e-6;
          const D = OA(E.x, E.z * Fq);
          (!P && L > 7 && D > 110 && !eV && !Z && (P = !0),
            P && (D < 70 || eV || S * E.x + U * E.z > 0.3 * oA * OA(E.x, E.z)) && (P = !1));
          const u = fA(wA.lead[0], wA.lead[1], Eq(150, 420, D)) * (1 - eV);
          let k = E.x * u,
            f = E.z * u;
          const v = OA(k, f),
            BA = 1.6 * oA;
          v > BA && ((k *= BA / v), (f *= BA / v));
          const uA = S + k,
            AA = U + f;
          Z
            ? (g = iq(g + gq(iq(Z.to - g), -Z.w * i, Z.w * i)))
            : P
              ? (g = jA(E.x, E.z))
              : eV < 0.3 && OA(uA, AA) > fA(0.45, 0.2, Eq(150, 420, D)) * oA && (g = jA(uA, AA));
          let N = iq(g - q);
          (qq(N) > 2.6 && !r && (r = z(q) > 0 ? -1 : 1),
            qq(N) > 2.4 && r && Gq(N) !== r ? (N += yq * r) : (r = qq(N) > 0.6 ? Gq(N) : 0));
          const O = wA.turn,
            H = O * O * N - 2 * O * V;
          ((V = gq(V + H * i, -wA.turnMax, wA.turnMax)), (q = iq(q + V * i)));
          const aA = t.x,
            MA = t.z;
          if (Z) {
            const x = I.x - oA * z(q) - t.x,
              gA = I.z - oA * rA(q) - t.z,
              TA = QA(1, (700 * i) / (OA(x, gA) || 1));
            ((t.x += x * TA), (t.z += gA * TA));
          } else if (m > oA) {
            let x = m - oA,
              gA;
            (w
              ? ((w.max = lA(w.max, x / 0.35)),
                (w.v = QA(w.v + (w.max / 0.07) * i, w.max, x / 0.055 + 40)),
                (gA = lA(0, x - w.v * i)),
                gA < 5 && (w = null))
              : (gA = QA(x * $A(-i / wA.tow), wA.towMax)),
              (t.x += (S / m) * (x - gA)),
              (t.z += (U / m) * (x - gA)));
          } else w = null;
          if (!Z && !w) {
            ((S = I.x - t.x), (U = I.z - t.z), (m = OA(S, U) || 1e-6));
            const x = z(q),
              gA = rA(q),
              TA = m < 0.45 * oA ? 1 : Eq(-0.1, 0.7, (S * x + U * gA) / m),
              NA = S - oA * x,
              Cq = U - oA * gA,
              K = OA(NA, Cq),
              sA =
                wA.back *
                (K / (OA(NA, Cq * Fq) || 1)) *
                TA *
                (1 - 0.92 * Eq(260, 700, D)) *
                (m < oA + 0.5 ? 1 : 0.4) *
                (P ? 0.15 : 1),
              dA = Eq(4, 13, L) * (1 - Eq(95, 125, D)),
              $ = E.x * x + E.z * gA,
              KA = (1 - 0.85 * dA * Eq(4, 25, -$)) * QA(K * (1 - $A(-i / wA.backLag)), sA * i);
            if ((K > 1e-6 && ((t.x += (NA / K) * KA), (t.z += (Cq / K) * KA)), $ < -4)) {
              L = QA(60, L - $ * i * OA(x, gA * Fq));
              const Dq = E.x * gA - E.z * x;
              (qq(Dq) > 0.3 * D ? L < 10 : !EA) && (EA = qq(Dq) > 0.3 * D ? (Dq > 0 ? -1 : 1) : x > 0 ? 1 : -1);
              const bq = QA(5.5 * dA * -$, 430) * i;
              ((t.x += gA * bq * EA), (t.z -= x * bq * EA));
            } else ((L = lA(0, L - 40 * i - lA(0, $) * i)), L || (EA = 0));
          }
          ((l.x = (t.x - aA) / i), (l.z = (t.z - MA) / i));
        }
        function p(i) {
          let I = 0,
            E = 1e9;
          const S = rA(q),
            U = z(q);
          for (let m = 0; m < 24; m++) {
            const D = ZA[i].pose(m / 24);
            let u = 0;
            for (const k of Qq) {
              const f = oV[k];
              if (!f) return 0;
              const v = f.x - t.x,
                BA = f.z - t.z,
                uA = v * U + BA * S;
              u += (uA - D[k].z) ** 2 + 2 * (f.y - D[k].y) ** 2;
            }
            u < E && ((E = u), (I = m / 24));
          }
          return I;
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
                (nA = "idle"),
                (WA = 0),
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
              (VV("idle", CA ? 0.14 : 0.1), (nA = "idle"), (WA = 0), (n = lV + wA.cooldown * 1e3));
          } else if (k.name === "wake") {
            const CA = !k.full;
            ((k.t += i / (CA ? wA.fastWake / SA.riseAt : f.duration)),
              k.full && (U > lA(wA.runWakePx, FA) || (S > 260 && U > FA + 8)) && y(!0),
              (CA ? k.t >= SA.riseAt : k.t >= 1) &&
                (VV("idle", CA ? 0.18 : 0.05),
                (nA = "idle"),
                (WA = 0),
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
              (nA = "idle"),
              (WA = 0),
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
            const CA = lA(1, Math.ceil(i / 0.006)),
              sq = i / CA;
            let Vq = 0,
              Mq = 0;
            for (let Jq = 1; Jq <= CA; Jq++)
              (h(sq, { x: fA(C.x, aA.x, Jq / CA), z: fA(C.z, aA.z, Jq / CA) }, H),
                (Vq += l.x / CA),
                (Mq += l.z / CA));
            ((l.x = Vq), (l.z = Mq));
          } else ((l.x = l.z = 0), (V *= $A(-i / 0.05)));
          C = aA;
          const x = rA(q),
            gA = z(q),
            TA = OA(gA, x * 0.72),
            NA = l.x * gA + l.z * x,
            Cq = OA(l.x, l.z);
          if (((rq += (OA(NA, 0.45 * (l.x * x - l.z * gA)) - rq) * (1 - $A(-i / 0.045))), eA)) {
            const CA = OA(N - t.x, O - t.z) - oA,
              sq = w ? CA / lA(w.v, 1) : 0;
            if (!w || sq < 0.07) {
              const Vq = eA;
              eA = null;
              for (const Mq of Vq) F(Mq);
            }
          }
          const K = rq * TA;
          if (pA.name === "idle") {
            const CA = nA;
            (mA && nA === "run" && (nA = "walk"),
              (jq = K < wA.walkOff ? jq + i : 0),
              kA
                ? (nA = K > wA.walkOn ? "walk" : jq > 0.05 ? "idle" : nA)
                : nA === "run"
                  ? K < wA.runOff && (nA = K < wA.walkOn ? "idle" : "walk")
                  : K > wA.runOn && !mA && (YA += i) > 0.07 * (1 - Eq(190, 290, K))
                    ? (nA = "run")
                    : nA === "walk"
                      ? jq > 0.05 && (nA = "idle")
                      : K > wA.walkOn && !Z && (nA = "walk"),
              K <= wA.runOn && (YA = 0),
              nA !== CA &&
                (nA === "idle" ? ((WA = 0), kV(0.17)) : ((vA = p(nA)), kV(CA === "idle" ? 0.13 : 0.11))),
              nA === "idle" && (WA += i / ZA.idle.duration));
          }
          let sA = 1;
          vq = 0;
          let dA = 0;
          if (pA.name === "idle" && nA !== "idle") {
            const CA = SA.gait[nA],
              sq = nA === "walk" ? wA.walkRate : wA.runRate,
              Vq = fA(wA.stretch[0], wA.stretch[1], x ** 4);
            sA = gq(rq / (CA.stride * wA.ease[nA]), 1, Vq);
            let Mq = (qq(NA) > 0.4 * Cq ? NA : 0) / (CA.stride * sA);
            const Jq = sq * 1.02;
            if (((vq = nA === "run" || kA ? Eq(1, 1.25, qq(Mq) / Jq) : 0), nA === "run" && vq > 0)) {
              const sV = gq(qq(Mq) / Jq, 1, 4),
                CV = CA.airAt(vA);
              ((Mq = Gq(Mq) * (CV >= 0 ? fA(Jq, 2.7, Eq(1, 2, sV)) : Jq * fA(1, 1.45, Eq(1, 2, sV)))),
                (dA = CV >= 0 ? z(JA * CV) * 9 * Eq(1, 2.4, sV) : 0));
            } else Mq = gq(Mq, -Jq, Jq);
            (nA === "run" && qq(Mq) < 1.6 && (Mq = Mq < -0.3 ? Mq : 1.6), (vA = eq(vA + Mq * i)));
          }
          if (
            ((oq += (dA - oq) * (1 - $A(-i / 0.03))),
            pA.name === "idle" &&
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
            if (D) (VV("idle", 0.16), (nA = "idle"), (WA = 0));
            else if (!uA) {
              const CA = pA.t;
              (VV("sit", 0.2, CA % 1), (XA = lA(XA, wA.sitAfter)));
            }
          }
          let $;
          const KA = pA.name;
          if (KA === "idle") {
            if (nA === "idle") $ = ZA.idle.pose(kA ? 0 : eq(WA));
            else if (kA && vq > 0) $ = ZA.idle.pose(0);
            else if ((($ = ZA[nA].pose(vA)), sA > 1))
              for (const CA of Qq) $[CA].z = SA.gait[nA].mid[CA] + ($[CA].z - SA.gait[nA].mid[CA]) * sA;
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
          const Dq = j ? tA[j.side] : mA && mA.g > 0.02 ? tA.both : [];
          const follow = KA === "idle" && !kA ? 1 : KA === "sit" || KA === "loading" ? 0.25 : 0;
          motion.update($, i, l.x, l.z, V, q, N + H.x * wA.look - t.x, O + H.z * wA.look - t.z,
            oA, follow, +kA, +!!j);
          ((nV = { sleep: 1, spinFall: 1, purr360: 1 }[KA] ? $.fx.phase : eq(nV + i * 0.35)),
            ($.fx.phase = nV),
            KA === "spinFall" ? (SV = $.eyes.phase) : ($.eyes.phase = SV),
            (yV += ((uA ? 1 : 0) - yV) * (1 - $A(-i / 0.06))),
            yV < 0.004 ? ((yV = 0), (uq = 0)) : (uq += i * SA.spin),
            ($.spinner.alpha = QA(1, yV * 1.02)),
            ($.spinner.phase = eq(SA.spin0 + uq)),
            (hq = lA(0, hq - i / 0.3)));
          const QV = kA ? 0 : 4.5 * Eq(9, 15, qq(V)) * (KA === "idle" ? 1 : 0),
            hV = kA ? 0 : oq + 11 * z(JA * hq) + QV;
          (hV > 0 && (($.root.y += hV), ($.shadow.scale *= 1 - 0.012 * hV), ($.shadow.alpha *= 1 - 0.015 * hV)),
            W($, i, KA, Dq, hV),
            ($.root.yaw += q));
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
              pose: $,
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
            mask = j.side === "left" ? 1 : j.side === "right" ? 2 : 3,
            k = nA === "idle" ? 0 : 1;
          j.mv = j.mv == null ? k : j.mv + (k - j.mv) * (1 - $A(-I / 0.05));
          const weight = (j.chained ? 1 : Eq(0, 0.1, j.t)) * (1 - Eq(0.76, 1, j.t));
          motion.strike(i, m, D, mask, weight, j.mv);
        }
        function W(i, I, E, S, U) {
          const m = q + i.root.yaw,
            D = rA(m),
            u = z(m),
            k = t.x + i.root.x,
            f = t.z + i.root.z,
            v = E === "idle" || E === "sit" || E === "loading",
            BA = U > 1.2 || !v,
            uA = Qq.filter((TA) => oV[TA] && oV[TA].step),
            AA = rq < 14 && qq(V) < 0.6,
            N = OA(l.x, l.z * Fq) + qq(V) * 20,
            O = gq(0.17 - N * 2e-4, 0.09, 0.17),
            H = [];
          for (const TA of Qq) {
            const NA = i[TA],
              Cq = k + NA.x * D + NA.z * u,
              K = f - NA.x * u + NA.z * D,
              sA = oV[TA] || (oV[TA] = { x: Cq, z: K, y: NA.y, rx: 0, rz: 0, h: 0, step: null, down: !0 });
            if (
              ((sA.bx = Cq), (sA.bz = K), (sA.curl = NA.curl), (sA.by = NA.y), BA || NA.y > 0.9 || S.includes(TA))
            ) {
              ((sA.step = null), (sA.down = !1));
              const $ = $A(-I / (S.includes(TA) ? 0.03 : BA ? 0.05 : 0.04));
              ((sA.rx *= $), (sA.rz *= $), (sA.h *= $));
            } else if (sA.step) {
              const $ = sA.step;
              $.u = QA(1, $.u + I / $.dur);
              const KA = Eq(0, 1, $.u),
                Dq = $.tx == null ? 1 : 1 - Eq(0.35, 0.7, $.u),
                bq = Cq + gq(l.x * $.dur * 0.6, -14, 14),
                QV = K + gq(l.z * $.dur * 0.6, -14, 14);
              (($.tx = Dq === 1 ? bq : fA($.tx, bq, Dq)),
                ($.tz = Dq === 1 ? QV : fA($.tz, QV, Dq)),
                (sA.rx = fA($.x, $.tx, KA) - Cq),
                (sA.rz = fA($.z, $.tz, KA) - K),
                (sA.h = $.h * z(JA * $.u)),
                (sA.curl = lA(sA.curl, 0.5 * z(JA * $.u))),
                $.u >= 1 && ((sA.step = null), (sA.down = !0), (sA.h = 0)));
            } else {
              if (
                (sA.down ? ((sA.rx = sA.x - Cq), (sA.rz = sA.z - K)) : (sA.down = !0),
                (sA.h *= $A(-I / 0.03)),
                vq > 0 && nA !== "idle")
              ) {
                const $ = $A((-I / 0.05) * vq);
                ((sA.rx *= $), (sA.rz *= $));
              }
              H.push([OA(sA.rx, sA.rz * Fq), TA, sA]);
            }
          }
          H.sort((TA, NA) => NA[0] - TA[0]);
          const aA = { legFL: "legFR", legFR: "legFL", legBL: "legBR", legBR: "legBL" },
            MA = AA && nA === "idle" ? wA.settleAt : wA.stepAt,
            x = wA.stepMax * (nA === "run" ? 1.4 : 1);
          let gA = uA.length;
          for (const [TA, NA, Cq] of H)
            (TA > x || (TA > MA && gA < 2 && !oV[aA[NA]].step)) &&
              ((Cq.step = { u: 0, dur: TA > x ? O * 0.75 : O, x: Cq.x, z: Cq.z, h: gq(3 + TA * 0.35, 3, 9) }),
              gA++);
          for (const TA of Qq) {
            const NA = oV[TA],
              Cq = i[TA];
            let K = NA.bx + NA.rx,
              sA = NA.bz + NA.rz,
              dA = 0;
            if (mA && !j && S.includes(TA)) {
              const Dq = rA(q),
                bq = z(q),
                QV = mA.g;
              let hV = C.x - (t.x + oA * bq),
                Yq = C.z - (t.z + oA * Dq);
              const CA = OA(hV, Yq),
                sq = 26;
              (CA > sq && ((hV *= sq / CA), (Yq *= sq / CA)),
                (mA.x = t.x + oA * bq + hV),
                (mA.z = t.z + oA * Dq + Yq),
                (K += hV * QV),
                (sA += Yq * QV),
                (i.chest.x += (hV * Dq - Yq * bq) * 0.15 * QV),
                (i.chest.z += (hV * bq + Yq * Dq) * 0.15 * QV));
            } else if (S.includes(TA)) {
              const Dq = ZA[LA[j.side]],
                bq = Dq.pose(SA.hit, q)[TA],
                QV = { x: S.length > 1 ? 0 : bq.x, z: bq.z },
                hV = 0.25 / S.length,
                Yq = Eq(0.12, SA.hit, j.t) * (1 - Eq(0.56, 0.86, j.t)),
                CA = rA(q),
                sq = z(q),
                Vq = QV.z + 1.8,
                Mq = j.hit ? j.hx : C.x,
                Jq = j.hit ? j.hz : C.z;
              let sV = Mq - (t.x + QV.x * CA + Vq * sq),
                CV = Jq - (t.z - QV.x * sq + Vq * CA);
              const cV = OA(sV, CV),
                UV = 26;
              (cV > UV && ((sV *= UV / cV), (CV *= UV / cV)),
                (j.cx = sV * Yq),
                (j.cz = CV * Yq),
                (K += j.cx),
                (sA += j.cz),
                (dA = 0),
                (i.chest.x += (j.cx * CA - j.cz * sq) * hV),
                (i.chest.z += (j.cx * sq + j.cz * CA) * hV),
                (NA.lx = K),
                (NA.lz = sA),
                (NA.wasHit = !0));
            } else NA.wasHit && (NA.wasHit = !1);
            ((NA.x = K), (NA.z = sA), (NA.y = Cq.y + NA.h + dA));
            const $ = K - k,
              KA = sA - f;
            ((Cq.x = $ * D - KA * u), (Cq.z = $ * u + KA * D), (Cq.y = NA.y), (Cq.curl = NA.curl));
          }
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
            for (const m in oV) {
              const D = oV[m];
              ((D.x += S),
                (D.z += U),
                D.step &&
                  ((D.step.x += S), (D.step.z += U), D.step.tx != null && ((D.step.tx += S), (D.step.tz += U))));
            }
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
            get feet() {
              return oV;
            },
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
        motion.reset(ZA.idle.pose(0));
        return b;
      }
      const cA = { create: uV, Shake: Wq, TUNE: wA };
      UA.CatController = cA;
    })(modules));
  return modules;
}
