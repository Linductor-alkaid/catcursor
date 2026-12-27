const fs = require("fs");
const crypto = require("crypto");
const out = "dist/web/";
fs.mkdirSync(out, {recursive: true});
function snapshot(name, digest) {
  const data = fs.readFileSync("upstream/" + name);
  if (crypto.createHash("sha256").update(data).digest("hex") !== digest)
    throw new Error("Unexpected upstream snapshot: " + name);
  return data.toString("utf8");
}
let html = snapshot("index.html", "a7f83eac9db313092e711e3940c3e4ebd5f68fe05b939b7ca7d394f4b1935914");
let js = snapshot("app.js", "3305bf0f2995f1d3fee572dc7f1dfe07731255032ff63a42fe1a642073837dcf");
html = html.replace(/<link rel="(?:preconnect|apple-touch-icon)"[^>]*>/g, "")
  .replace(/https:\/\/fonts\.googleapis\.com\/css2[^"]+/, "figtree.css")
  .replace('<script src="app.js">', '<script src="host.js"></script><script src="app.js">')
  .replace("</head>", '<link rel="stylesheet" href="desktop.css"></head>')
  .replace('<meta charset="utf-8">', '<meta charset="utf-8"><meta http-equiv="Content-Security-Policy" content="default-src \'none\'; script-src \'self\'; style-src \'self\' \'unsafe-inline\'; font-src \'self\' data:; img-src \'self\' data:">');
function patch(src, dest, count=1) {
  if(js.split(src).length !== count+1) throw Error("Patch mismatch: " + src);
  js = js.split(src).join(dest);
}
// Connect to the existing controller within its closure, preserving the rig and clips.
patch("let G=0;document.addEventListener", fs.readFileSync("src/connect.js","utf8") + "\nlet G=0;document.addEventListener");
patch('Iq=A=>!!CatRig.COATS[A].animal','Iq=A=>false');
patch('tV=()=>fq()', 'tV=()=>Host.scale*fq()');
patch('q=()=>LA?tA.y+62','q=()=>Host.desktop?0:LA?tA.y+62');
patch('V=()=>LA?tA.y+tA.q-246','V=()=>Host.desktop?eq-16:LA?tA.y+tA.q-246');
patch('s.add("meow.txt","txt")','!Host.desktop&&s.add("meow.txt","txt")');
patch('!WA.matches||!SA&&A.type','!Host.desktop&&!WA.matches||!SA&&A.type');
patch('HA==="play")eV(e);else', 'HA==="play"){if(!Host.desktop)eV(e);else Host.frame()}else');
patch('CatRig.draw(h?C:iq,c.pose,','!Host.panel&&CatRig.draw(h?C:iq,c.pose,');
patch('oA.step(A,!!(YA&&YA.on&&YA.what==="yarn"));', 'oA.step(A,!!(YA&&YA.on&&YA.what==="yarn"));Host.containBall();');
patch('oA.draw(iq)','Host.yarn&&oA.draw(iq)',2);
patch('?kA(c,A):_A=null','&&Host.yarn?kA(c,A):_A=null');
patch('vq=function(A){','vq=function(A){if(!Host.yarn||Host.panel)return false;');
patch('if(iA>h.r+26*c)return;', 'if(!Host.yarn||iA>h.r+26*c)return;');
patch('LA?fq():Qq()?1.2:1.15,o)', 'Host.scale*(LA?fq():Qq()?1.2:1.15),o)');
patch('uA(),{meow:D,paw:k','uA(),{audio:()=>({running:p?.state==="running",count:Object.keys(e).length}),enable:iA,meow:D,paw:k');
patch('const c=ZA=cA.update', 'if(Host.busy&&!l.on)cA.setLoading(true);const c=ZA=cA.update');

for (const name of fs.readdirSync("web")) fs.copyFileSync("web/"+name,out+name);
fs.writeFileSync(out + "app.js", js);
fs.writeFileSync(out + "index.html", html);

// The ICO holds PNG frames. GTK's ICO loader cannot read compressed frames.
const ico = fs.readFileSync("src/cat.ico");
const frame = 6 + 16 * (ico.readUInt16LE(4) - 1);
const offset = ico.readUInt32LE(frame + 12);
fs.writeFileSync(out + "cat.png", ico.slice(offset, offset + ico.readUInt32LE(frame + 8)));
