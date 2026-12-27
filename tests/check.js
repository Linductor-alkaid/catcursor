(async()=>{
  const {handle,controller,rig,actions,clips,ball,state}=window.testApi;
  const wait=t=>new Promise(done=>setTimeout(done,t));
  const check=(ok,label)=>{if(!ok)throw Error(label+' / '+state().name)};
  const seen=new Set();
  controller.on('state',e=>seen.add(e.state));
  const send=(str)=>handle(str);
  check(Object.keys(clips).length===16 && actions.length===11,'clips/actions');
  check(getComputedStyle(document.body).backgroundColor==='rgba(0, 0, 0, 0)','background');
  for(const coat of Object.keys(rig.COATS)){
    send('settings '+coat+' 0');await wait(80);check(rig.coat===coat,coat);
  }
  send('settings black 0');
  send('size 125');await wait(50);send('size 100');
  for(const [id,label] of [[0,'pawLeft'],[2,'pawRight'],[1,'pawBoth']]){
    send('down 440 310 '+id+' '+[1,4,2][id]+' 0');
    send('up 440 310 '+id+' 0 0');
    await wait(820);check(seen.has(label),label);
  }
  send('wheel 0 100');await wait(1000);check(seen.has('roll'),'scroll');
  send('volume 42 1');await wait(1400);check(seen.has('meow'),'volume');
  send('busy 1');await wait(1600);check(seen.has('loading'),'busy');send('busy 0');
  const at=(x,y)=>Math.hypot(ball.center().x*devicePixelRatio-x,ball.center().y*devicePixelRatio-y)<1;
  const stopped=()=>['vx','vy','vz','y'].every(k=>ball.b[k]===0);
  send('areas 0 0 320 670 320 0 1050 460');
  send('yarn 1 reset 745 555 0');await wait(150);
  check(ball.center().y*devicePixelRatio<460,'avoid gap below short monitor');
  send('yarn 1 reset 320 200 0');await wait(120);
  check(at(320,200),'shared edge');
  send('areas 0 0 1050 670');
  send('yarn 0');send('yarn 1 reset 745 505 1');
  check(at(745,505)&&stopped(),'place yarn');
  const thread=JSON.stringify(ball.b.tail);
  ball.push(-550,770,300);
  send('yarn 1 reset 745 505 1');
  check(at(745,505)&&stopped()&&thread===JSON.stringify(ball.b.tail),'repeat recall');
  const p=ball.center(), x=Math.round(p.x*devicePixelRatio), y=Math.round(p.y*devicePixelRatio);
  send('move '+x+' '+y+' -1 0 0');await wait(900);
  send('down '+x+' '+y+' 0 1 0');await wait(420);
  check(state().drag,'grab yarn');
  send('yarn 1 reset 680 445 1');
  check(!state().drag&&at(680,445)&&stopped(),'recall while dragging');
  send('up '+x+' '+y+' 0 0 0');await wait(450);
  send('yarn 0');send('yarn 1 reset '+x+' '+y+' 0');
  send('move '+x+' '+y+' -1 0 0');await wait(650);
  send('down '+x+' '+y+' 0 1 0');await wait(420);
  check(state().drag,'grab again after recall');
  for(let i=0;i<20;i++){send('move '+(x-5*i)+' '+y+' -1 1 0');await wait(22);}
  send('up '+(x-100)+' '+y+' 0 0 0');await wait(400);
  check(!state().drag && Math.abs(ball.center().x-p.x)>8,'drag and drop');
  async function shake(width,interval) {
    const move=x=>send('move '+Math.round(x*devicePixelRatio)+' 260 -1 0 0');
    move(300);await wait(700);
    for(let n=0;n<8;n++){
      for(let step=1;step<=4;step++){
        move(300+width*(n%2===0?step/4:1-step/4));
        await wait(interval/4);
      }
    }
    await wait(2300);
  }
  await shake(48,165);check(seen.has('purr360'),'gentle');
  for(const name of ['sleep','wake','wakeUp'])seen.delete(name);
  await shake(210,68);check(seen.has('spinFall'),'hard');
  // Software compositors can drop frames; wait for the state rather than a fixed frame budget.
  for(let i=0;i<100 && !seen.has('sleep');i++)await wait(100);
  check(seen.has('sleep'),'sleep');
  send('move 120 200 -1 0 0');await wait(650);check(seen.has('wake')||seen.has('wakeUp'),'wake');
  send('settings black 1');await wait(1300);
  const sounds=window.testApi.audio();
  check(sounds.running&&sounds.count>8,'sound decode');
  send('settings black 0');
  window.result={passed:true,sounds,states:[...seen],clips:Object.keys(clips),coats:Object.keys(rig.COATS)};
})().catch(e=>window.result={error:String(e),stack:e.stack});
