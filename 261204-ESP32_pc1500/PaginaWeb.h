#ifndef PAGINA_WEB_PC1500_H
#define PAGINA_WEB_PC1500_H

// Pagina autonoma: nessun font, script o foglio di stile viene da Internet.
static const char PAGINA_WEB[] PROGMEM = R"SHARPHTML(<!doctype html>
<html lang="it">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="light">
<title>Sharp PC-1500 · Upload</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#eff3f5;color:#192c38;font:16px/1.55 system-ui,-apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif}
main{width:100%;max-width:560px;margin:0 auto;padding:38px 20px 28px}.eyebrow{font:12px/1.4 monospace;letter-spacing:.1em;color:#526a78;text-transform:uppercase}
h1{font-size:32px;line-height:1.1;letter-spacing:-.04em;margin:14px 0 10px}.intro{color:#526572;margin:0 0 26px}.card{background:#fff;border:1px solid #dbe3e8;border-radius:18px;padding:24px;box-shadow:0 5px 22px #17384c08}
.label{font-size:12px;color:#627784;letter-spacing:.06em;text-transform:uppercase}.program{font:600 25px/1.3 monospace;margin:5px 0 8px;overflow-wrap:break-word}.meta{font-size:14px;color:#657582;min-height:22px}
.status{display:inline-block;margin:22px 0 10px;border-radius:20px;background:#e9eff4;color:#385769;padding:5px 11px;font-size:13px;font-weight:600}.status[data-phase="invio"]{background:#e1edff;color:#174d9c}.status[data-phase="completato"]{background:#e0f3e7;color:#23603c}.status[data-phase="errore"]{background:#ffeded;color:#9a3030}
#messaggio{font-size:15px;min-height:70px;margin:0 0 14px}progress{display:block;width:100%;height:12px;accent-color:#245fcb;border:0;border-radius:12px;overflow:hidden}progress::-webkit-progress-bar{background:#eaf0f4}progress::-webkit-progress-value{background:#245fcb}progress::-moz-progress-bar{background:#245fcb}
.progress-text{display:flex;justify-content:space-between;gap:12px;font-size:12px;color:#657582;margin:7px 0 20px}select{display:block;width:100%;min-height:44px;margin:6px 0 17px;padding:8px;font:inherit;border:1px solid #a5b5c6;border-radius:8px;background:#fff;color:#243746}button{width:100%;min-height:58px;padding:15px;border:0;border-radius:11px;background:#225fc9;color:#fff;font-size:16px;font-weight:700;line-height:1.3;font-family:inherit;cursor:pointer;touch-action:manipulation}button:hover:not(:disabled){background:#174da8}button:disabled{background:#a5b5c6;cursor:default}button:focus-visible{outline:3px solid #9bbff9;outline-offset:4px}
.instructions{padding:22px 4px 0;font-size:14px;color:#445c6c}.instructions p{margin:0 0 10px}.key{font:600 12px monospace;background:#e3eaf0;border:1px solid #cdd8e0;border-radius:4px;padding:2px 5px;white-space:nowrap}.network{border-top:1px solid #d9e2e8;margin-top:22px;padding-top:16px;font:12px/1.7 monospace;color:#657b89}.quiet{font-size:12px;color:#657582;margin:12px 0 0}
@media(max-width:360px){main{padding:24px 14px}.card{padding:20px}h1{font-size:28px}}
</style>
</head>
<body>
<main>
  <div class="eyebrow">Interfaccia cassette · CE-150</div>
  <h1>Sharp PC-1500</h1>
  <p class="intro">Invia il programma allo Sharp via audio.</p>
  <section class="card" aria-label="Invio del programma">
    <label class="label" for="catalogo">Scegli il programma</label>
    <select id="catalogo" disabled></select>
    <div class="label">Programma dell’invio</div>
    <div id="programma" class="program">—</div>
    <div id="metadati" class="meta">Lettura del dispositivo...</div>
    <div id="stato" class="status" data-phase="avvio">Connessione...</div>
    <p id="messaggio" role="status" aria-live="polite">Attendi il collegamento all’ESP32.</p>
    <progress id="avanzamento" value="0" max="100" aria-label="Avanzamento dell’invio"></progress>
    <div class="progress-text"><span id="percentuale">0%</span><span id="tempo">—</span></div>
    <button id="upload" type="button" disabled>Upload allo Sharp</button>
    <p class="quiet">Attendi la fine dell’invio prima di scollegare.</p>
    <noscript><p>Abilita JavaScript per usare il pulsante di upload.</p></noscript>
  </section>
  <div class="instructions">
    <p><strong>1.</strong> Sullo Sharp seleziona <span class="key">RUN</span>, digita <span class="key">CLOAD</span> e premi <span class="key">ENTER</span>.</p>
    <p><strong>2.</strong> Premi <strong>Upload allo Sharp</strong> e attendi il caricamento.</p>
    <p><strong>3.</strong> Al termine, digita <span class="key">RUN</span> e premi <span class="key">ENTER</span>.</p>
  </div>
  <div class="network">Rete: sharp-pc-1500<br>Pagina: http://192.168.4.1</div>
</main>
<script>
(function () {
  'use strict';
  var pending = false, generation = 0, loaded = false;
  var button = document.getElementById('upload');
  var catalogo = document.getElementById('catalogo');
  var phaseLabels = {avvio:'Avvio',pronto:'Pronto',preparazione:'Preparazione',invio:'Invio in corso',completato:'Invio terminato',errore:'Errore'};
  function text(id, value) { document.getElementById(id).textContent = value; }
  function duration(ms) {
    if (ms < 60000) return (ms / 1000).toFixed(1).replace('.', ',') + ' s';
    var sec = Math.ceil(ms / 1000);
    return Math.floor(sec / 60) + ' min ' + (sec % 60) + ' s';
  }
  function render(data) {
    text('programma', data.id ? data.nome : '—');
    text('metadati', data.byteImg ? data.righe + (data.righe === 1 ? ' riga' : ' righe') + ' · ' + data.byteImg + ' byte · ' + duration(data.durataMs) : '');
    text('stato', phaseLabels[data.fase] || 'Stato sconosciuto');
    document.getElementById('stato').setAttribute('data-phase', data.fase);
    text('messaggio', loaded && !catalogo.options.length && data.disponibile ? 'Nessun programma disponibile.' : data.messaggio);
    document.getElementById('avanzamento').value = data.percentuale;
    text('percentuale', data.percentuale + '%');
    text('tempo', data.fase === 'invio' ? 'Circa ' + duration(Math.max(0, data.durataMs - data.trascorsiMs)) + ' rimanenti' : data.fase === 'completato' ? 'Invio completato' : data.durataMs ? 'Durata: ' + duration(data.durataMs) : '—');
    catalogo.disabled = pending || data.occupato || !catalogo.options.length;
    button.disabled = catalogo.disabled || !data.disponibile;
    button.textContent = data.fase === 'preparazione' ? 'Preparazione...' : data.fase === 'invio' ? 'Invio in corso...' : data.fase === 'errore' && data.disponibile ? 'Riprova upload' : 'Upload allo Sharp';
  }
  function offline() {
    button.disabled = true;
    catalogo.disabled = true;
    loaded = false;
    catalogo.innerHTML = '';
    text('stato', 'Connessione interrotta');
    document.getElementById('stato').setAttribute('data-phase', 'errore');
    text('messaggio', 'Ricollegati alla rete sharp-pc-1500. Lo stato verrà aggiornato automaticamente.');
  }
  function request(method, url, callback) {
    var xhr = new XMLHttpRequest(), finished = false;
    function finish(error, status, data) {
      if (finished) return;
      finished = true;
      callback(error, status, data);
    }
    xhr.open(method, url, true);
    xhr.timeout = 5000;
    xhr.onreadystatechange = function () {
      if (xhr.readyState !== 4) return;
      if (!xhr.status) { finish(true, 0, null); return; }
      try { finish(false, xhr.status, JSON.parse(xhr.responseText)); }
      catch (error) { finish(true, xhr.status, null); }
    };
    xhr.onerror = xhr.ontimeout = function () { finish(true, 0, null); };
    xhr.send(null);
  }
  function poll() {
    if (pending) { setTimeout(poll, 1000); return; }
    var started = generation;
    request('GET', '/api/stato', function (error, status, data) {
      if (started === generation && !pending) {
        if (error || status !== 200) offline();
        else if (!loaded) caricaCatalogo(data);
        else render(data);
      }
      setTimeout(poll, 1000);
    });
  }
  function caricaCatalogo(stato) {
    request('GET', '/api/programmi', function (error, status, programmi) {
      if (error || status !== 200 || !Array.isArray(programmi)) {
        button.disabled = true; catalogo.disabled = true;
        text('stato', 'Errore'); document.getElementById('stato').setAttribute('data-phase', 'errore');
        text('messaggio', 'Elenco programmi non disponibile.'); return;
      }
      if (loaded) return;
      loaded = true;
      programmi.sort(function(a,b){return a.nome.localeCompare(b.nome);});
      programmi.forEach(function (programma) {
        var opzione = document.createElement('option');
        opzione.value = programma.nome;
        opzione.textContent = programma.titolo;
        catalogo.appendChild(opzione);
      });
      render(stato);
    });
  }
  button.onclick = function () {
    if (pending || button.disabled) return;
    pending = true;
    generation += 1; // Ignora risposte di stato iniziate prima del click.
    button.disabled = true;
    button.textContent = 'Avvio upload...';
    catalogo.disabled = true;
    request('POST', '/api/invia?programma=' + encodeURIComponent(catalogo.value), function (error, status, data) {
      pending = false;
      // Nessun reinvio automatico: anche un timeout potrebbe aver avviato l'audio.
      if (error) offline();
      else if (status === 400) {text('messaggio', data.messaggio); button.disabled=false; catalogo.disabled=false;}
      else render(data);
    });
  };
  poll();
}());
</script>
</body>
</html>)SHARPHTML";

#endif
