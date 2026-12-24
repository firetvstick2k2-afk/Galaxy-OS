# JS8 RX Wörterbuch (MIT)

`js8.jsc` enthält alle 262144 JSC-Originalwörter (Latin-1) aus [js8call/jsc](https://github.com/js8call/jsc/tree/657a6eceb7af9aca816d1350aac12a473fbf0343), Upstream-Map-Blob 42214afd4a190a4bfc8df97aa668484923003601, unter der offiziellen [MIT-Lizenz](JSC-MIT.LICENSE.txt). Unveränderte Wortinhalte in einem eigenen, blockweise zlib-komprimierten Format (JSC1, 128 Wörter/Block). Keine fremden Programmteile.

- Größe: 1.123.572 Bytes
- SHA-256: `99f3b584f10b74b18211cd68b5cc10bd1999f6f27099747ed857de817e806bb8`
- Git-Blob: `f8b54d5d60a15c17718643c46a0dd170e9d73ea4`

Das Paket ist **nicht im Firmware-Image**. Später einmalig per WLAN in LittleFS unter festem Namen herunterladen; vorher Freiplatz und SHA-256 verifizieren, atomar übernehmen und kein vorhandenes anderes File löschen oder Partition formatieren. Anschließend vollständig offline lesbar, auch ohne Internet. Hosttest prüft alle Wörter gegen die gepinnte MIT-Quelle. Erzeugung: `firmware/galaxy-os/tests/pack_js8_jsc_dictionary.py`.

Die Datei bleibt dauerhaft im LittleFS, kann separat gesichert und wiederhergestellt werden. Beim nächsten Start vorhandene gültige Datei wiederverwenden, nicht erneut herunterladen.
