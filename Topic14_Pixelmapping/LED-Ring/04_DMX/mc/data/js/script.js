/* ------------------------------------------------------------------
   script.js — Art-Net Box Konfiguration (Captive Portal)
   Wird per LittleFS hochgeladen, eingebunden in index.html.
   - Tab-Steuerung der drei Formulare
   - lädt die aktuellen Einstellungen von /config (wlan.h -> handleConfig())
     und füllt das Art-Net-Formular vor
   - zeigt live an, welche Universes / Kanäle belegt werden
------------------------------------------------------------------ */

const PIXELS_PER_UNIVERSE = 170;

function showTab(which) {
  for (const name of ['home', 'school', 'artnet']) {
    document.getElementById('tab-' + name).classList.toggle('active', which === name);
    document.getElementById('form-' + name).classList.toggle('active', which === name);
  }
}

// Gleiche Berechnung wie in settings.h (pixelsInFirstUniverse, universeCount)
function updateMapping() {
  const form = document.getElementById('form-artnet');
  const val = (name, fallback) => {
    const v = parseInt(form.elements[name].value);
    return isNaN(v) ? fallback : v;
  };
  const net = val('net', 0), subnet = val('subnet', 0), universe = val('universe', 0);
  const start = val('startaddr', 1), pixels = val('pixels', 12);

  const portAddress = (net << 8) | (subnet << 4) | universe;
  const firstCapacity = Math.min(PIXELS_PER_UNIVERSE, Math.floor((512 - (start - 1)) / 3));
  const rest = pixels - firstCapacity;
  const count = rest <= 0 ? 1 : 1 + Math.ceil(rest / PIXELS_PER_UNIVERSE);

  let text = `Belegt: Universe ${portAddress}`;
  if (count > 1) text += ` bis ${portAddress + count - 1}`;
  if (count === 1) text += `, Kanäle ${start}–${start + pixels * 3 - 1}`;
  if (count > 4) text = 'Zu viele Pixel: höchstens 4 Universes möglich.';
  document.getElementById('mapping').textContent = text;
}

async function loadConfig() {
  try {
    const res = await fetch('/config');
    const cfg = await res.json();
    document.getElementById('title').textContent = 'Art-Net Box ' + cfg.boxid;
    document.getElementById('status').textContent =
      cfg.ssid ? `Gespeichertes WLAN: ${cfg.ssid}` : 'Noch kein WLAN gespeichert';

    const form = document.getElementById('form-artnet');
    for (const key of ['net', 'subnet', 'universe', 'startaddr', 'pixels', 'brightness', 'boxid']) {
      form.elements[key].value = cfg[key];
    }
    form.elements.colororder.value = cfg.colororder;
  } catch (e) {
    console.log('Konnte /config nicht laden', e);
  }
  updateMapping();
}

document.getElementById('form-artnet').addEventListener('input', updateMapping);
loadConfig();
