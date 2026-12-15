// Both tools provide a pair of native-resolution, two-colour screens.
// Only the export surface is enlarged. No editor handles or page content.
(() => {
  const bytes = (...values) => Uint8Array.from(values);
  const le16 = n => [n, n >>> 8];
  const le24 = n => [...le16(n), n >>> 16];
  const encode = (canvas, type) => new Promise((resolve, reject) => {
    canvas.toBlob(blob => blob?.type === type ? resolve(blob) :
      reject(Error('This browser cannot encode ' + type.split('/')[1] + '. Try GIF or PNG.')), type, 1);
  });

  // Wrap the browser's opaque WebP frames in a looping RIFF animation.
  function chunk(name, body) {
    return new Blob([name, bytes(...le24(body.size), body.size >>> 24), body, bytes(...(body.size % 2 ? [0] : []))]);
  }
  async function webp(canvas) {
    const blob = await encode(canvas, 'image/webp');
    const data = new DataView(await blob.arrayBuffer());
    for (let i = 12; i + 8 <= data.byteLength;) {
      const tag = data.getUint32(i);
      const n = data.getUint32(i + 4, true);
      const end = i + 8 + n + n % 2;
      if (tag === 0x56503820 || tag === 0x5650384c) return blob.slice(i, end); // VP8 or VP8L
      i = end;
    }
    throw Error('Could not read the WebP frame.');
  }

  // A 256-entry GIF table keeps the LZW code width at nine bits. Reset
  // before the dictionary reaches 512 entries, even on a noisy screen.
  function gifFrame(ctx, palette) {
    const {width, height} = ctx.canvas;
    const rgba = ctx.getImageData(0, 0, width, height).data;
    const dictionary = new Map(), packed = [];
    let bits = 0, count = 0, prefix = -1;
    function write(code) {
      bits |= code << count;
      count += 9;
      while (count >= 8) { packed.push(bits & 255); bits >>>= 8; count -= 8; }
    }
    write(256);
    for (let i = 0; i < rgba.length; i += 4) {
      const color = (rgba[i] << 16) | (rgba[i+1] << 8) | rgba[i+2];
      if (!palette.has(color)) {
        if (palette.size === 256) throw Error('Too many colours for GIF.');
        palette.set(color, palette.size);
      }
      const symbol = palette.get(color);
      if (prefix < 0) { prefix = symbol; continue; }
      const pair = (prefix << 8) | symbol;
      const code = dictionary.get(pair);
      if (code !== undefined) { prefix = code; continue; }
      write(prefix);
      if (dictionary.size < 252) dictionary.set(pair, dictionary.size + 258);
      else { write(256); dictionary.clear(); }
      prefix = symbol;
    }
    write(prefix);
    write(257);
    if (count) packed.push(bits & 255);
    const blocks = [0x21,249,4,4,10,0,0,0, 0x2c,0,0,0,0,...le16(width),...le16(height),0,8];
    for (let i = 0; i < packed.length; i += 255) {
      blocks.push(Math.min(255, packed.length-i), ...packed.slice(i, i+255));
    }
    blocks.push(0);
    return Uint8Array.from(blocks);
  }

  async function makeFile(frames, format, active) {
    const canvas = document.createElement('canvas');
    const ctx = canvas.getContext('2d', {alpha:false});
    canvas.width = frames[0].width * 3;
    canvas.height = frames[0].height * 3;
    const {width, height} = canvas;
    const size = [...le24(width-1), ...le24(height-1)];
    const parts = [], palette = new Map();
    ctx.imageSmoothingEnabled = false;
    for (const frame of frames) {
      if (!active()) return;
      ctx.drawImage(frame, 0, 0, width, height);
      if (format === 'png') return encode(canvas, 'image/png');
      if (format === 'gif') {
        parts.push(gifFrame(ctx, palette));
        if (parts.length % 4 === 0) await new Promise(resolve => setTimeout(resolve, 0));
      } else {
        parts.push(chunk('ANMF', new Blob([bytes(0,0,0,0,0,0,...size,100,0,0,2), await webp(canvas)])));
      }
    }
    if (format === 'gif') {
      const table = new Uint8Array(768);
      palette.forEach((index, rgb) => table.set([rgb >> 16, rgb >> 8, rgb], index * 3));
      return new Blob(['GIF89a', bytes(...le16(width),...le16(height),247,0,0), table,
        bytes(33,255,11), 'NETSCAPE2.0', bytes(3,1,0,0,0), ...parts, bytes(59)], {type:'image/gif'});
    }
    const header = chunk('VP8X', new Blob([bytes(2,0,0,0,...size)]));
    const loop = chunk('ANIM', new Blob([new Uint8Array(6)]));
    return new Blob([chunk('RIFF', new Blob(['WEBP', header, loop, ...parts]))], {type:'image/webp'});
  }

  function pair([left, right]) {
    const canvas = document.createElement('canvas');
    canvas.width = 2 * left.width + 18;
    canvas.height = left.height + 12;
    const ctx = canvas.getContext('2d');
    ctx.fillStyle = '#0b111b';
    ctx.fillRect(0, 0, canvas.width, canvas.height);
    ctx.drawImage(left, 6, 6);
    ctx.drawImage(right, left.width + 12, 6);
    return canvas;
  }

  window.bindPreviewExport = (button, snapshot) => {
    const dialog = document.createElement('dialog');
    dialog.className = 'export-dialog';
    dialog.setAttribute('aria-labelledby', 'export-title');
    dialog.innerHTML = `
      <div class="section-head"><strong id="export-title">Export preview</strong>
        <button class="btn close" aria-label="Close">×</button></div>
      <div class="export-sample"></div>
      <div class="display-switch" role="group" aria-label="File format">
        <button data-format="png">PNG</button><button data-format="webp">WebP</button><button data-format="gif">GIF</button>
      </div>
      <div class="section-head export-info">
        <span class="resolution"></span>
        <label><input type="checkbox" checked> Simulate typing</label>
      </div>
      <p role="status"></p>
      <button class="btn primary download">Download</button>`;
    document.body.append(dialog);
    const find = selector => dialog.querySelector(selector);
    const download = find('.download'), typing = find('input'), status = find('p');
    const sample = find('.export-sample');
    let source, frames, format, timer, revision = 0;
    async function preview(next) {
      const request = ++revision;
      clearInterval(timer);
      format = next;
      const still = format === 'png';
      for (const btn of dialog.querySelectorAll('[data-format]')) {
        btn.classList.toggle('active', btn.dataset.format === format);
        btn.setAttribute('aria-pressed', btn.dataset.format === format);
      }
      typing.parentElement.style.visibility = still ? 'hidden' : 'visible';
      typing.disabled = still;
      download.disabled = true;
      download.textContent = 'Download ' + (format === 'webp' ? 'WebP' : format.toUpperCase());
      status.textContent = 'Preparing preview…';
      const result = [];
      try {
        for (let i = 0; i < (still ? 1 : 24); i++) {
          const screens = await source.frame(i, !still && typing.checked);
          if (request !== revision) return;
          result.push(pair(screens));
        }
        frames = result;
        find('.resolution').textContent = frames[0].width * 3 + ' × ' + frames[0].height * 3 + ' px';
        let i = 0;
        sample.replaceChildren(frames[0]);
        if (!still) timer = setInterval(() => sample.replaceChildren(frames[++i % frames.length]), 100);
        status.textContent = still ? 'Still image · Both screens' : '2.4 second loop · Both screens';
        download.disabled = false;
      } catch (error) { if (request === revision) status.textContent = error.message; }
    }
    button.onclick = () => {
      source = snapshot();
      dialog.showModal();
      preview('png');
    };
    find('.close').onclick = () => dialog.close();
    dialog.onclose = () => { if (dialog.open) return; ++revision; clearInterval(timer); frames = source = null; sample.replaceChildren(); };
    typing.onchange = () => preview(format);
    for (const btn of dialog.querySelectorAll('[data-format]')) btn.onclick = () => preview(btn.dataset.format);
    download.onclick = async () => {
      const request = revision;
      download.disabled = true;
      try {
        const file = await makeFile(frames, format, () => request === revision);
        if (request !== revision) return;
        const a = document.createElement('a');
        a.href = URL.createObjectURL(file);
        a.download = 'keebart-' + source.display + '-preview.' + format;
        a.click();
        setTimeout(() => URL.revokeObjectURL(a.href), 10000);
        status.textContent = 'Attach the file to your pull request.';
      } catch (error) { if (request === revision) status.textContent = error.message; }
      finally { if (request === revision) download.disabled = false; }
    };
  };
})();
