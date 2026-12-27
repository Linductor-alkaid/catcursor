(async () => {
  const wait = ms => new Promise(resolve => setTimeout(resolve, ms));
  const report = name => Host.send('test ' + name);
  const {handle, state, ball} = testApi;
  if (Host.desktop) {
    await wait(750); report('intro');
    await wait(2350);
    if (!state().attached) throw Error('Animation not attached');
    handle('move 440 310 -1 0 0');
    await wait(650); report('desktop'); await wait(400);
    handle('yarn 1 reset 525 335 1');
    await wait(280); report('recall');
    if (Math.abs(ball.center().x * devicePixelRatio - 525) > 1) throw Error('Recall center');
    checkDesktop();
    while (!window.result) await wait(150);
    report('result ' + JSON.stringify(result));
    if (!result.passed) throw Error(result.error);
    report('sheet');
  } else {
    handle("move 545 410 -1 0 0");
    await wait(650); report('sheet-view'); await wait(400);
    if (document.querySelectorAll('#clips button').length !== 16) throw Error('Clip count');
    for (const selector of ['[data-clip=meow]', '#next', '#bones', '#dirs button', '#speed button'])
      document.querySelector(selector).click();
    const p = state().player;
    if (p.clip !== 'meow' || p.frame !== 1 || p.on || !p.bones || p.dir !== 5 || p.speed !== .25)
      throw Error('Player controls');
    handle('view #x-mechanism');
    await wait(600); report('bones'); await wait(400);
    handle('view #play');
    await wait(3100); report('play');
    await wait(700); report('done');
  }
})().catch(error => Host.send('error ' + error + ' ' + error.stack));
