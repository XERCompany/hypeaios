# Bluetooth Profiles + Codec Expansion Plan

User directive (2026-11-29): OS must support the full Bluetooth profile
list and the wide codec family — sources: en.wikipedia List of Bluetooth
profiles, Bluetooth SIG core specs (lindy 52202.pdf = HCI/USB transport,
bluetooth.org doc 429634), OBEX, SyncML, IrDA-family object exchange,
LDAC/aptX codec landscape, HDMI audio formats (TrueHD/DTS-HD/Atmos/PCM).

## Part 1 — Bluetooth profiles (kernel/bt/)

Profiles sit on top of the stack we already have:
HCI transport (usbbt) → L2CAP → SDP/AVDTP/AVCTP/ATT.

Tier 1 — audio & control (OOBE audio output depends on these):
- [~] A2DP source: AVDTP signaling written, SBC encoder frame format
  written, DSP polyphase filterbank is the missing core
- [ ] AVRCP target: AVCTP channel, passthrough commands (play/pause/next)
- [ ] HFP/HSP: SCO links, AT command channel over RFCOMM
- [ ] BLE audio: LC3 codec + PACS/ASCS/BAP — modern direction,
  complements classic A2DP

Tier 2 — data & files:
- [ ] OBEX core: object exchange sessions (openobex lineage,
  wayback reference) — foundation for OPP/FTP/SyncML
- [ ] OPP/FTP: push and browse files to phones
- [ ] SyncML: contacts/calendar sync over OBEX
- [ ] PAN/BNEP: network over bluetooth (tethering)
- [ ] HID host: keyboards/mice/gamepads — HCI already carries input

Tier 3 — everything else from the SIG list:
- [ ] HDP health devices, DUN modem, SPP serial, GATT/BLE profiles
  (HRP, HTP, GLP etc. — long tail, table-driven once GATT core exists)
- [ ] IrFM/legacy IrDA interop notes documented as non-goals except
  OBEX-over-IrDA frame format for reference

## Part 2 — codecs (kernel/codecapps/)

Already in tree: mp3, flac, vorbis/opus-container, wav, aiff, alac,
adpcm, midi, mod/xm/tracker.

Tier 1 — bluetooth audio chain:
- [ ] SBC decode+encode complete (see BT tier 1)
- [ ] AAC-LC decoder+encoder (ADTS frames) — required for A2DP AAC
- [ ] LDAC decoder (Sony, 990kbps) — spec partially public, reverse-
  engineered implementations exist as reference
- [ ] aptX/aptX-HD/aptX-LL/aptX-Adaptive decoders (Qualcomm, licensed;
  implement decoder-only, document encoder licensing honestly)
- [ ] LC3 (BLE audio, spec public in BLE audio docs)

Tier 2 — lossless/audiophile family:
- [ ] WavPack (spec open, reference implementation BSD)
- [ ] Monkey's Audio, Musepack, TTA, SHN, OptimFROG, OSQ (open formats)
- [ ] Dolby TrueHD/MLP decoder, DTS-HD MA core+extension — HDMI/BD
  passthrough formats; decode for local playback, passthrough bitstream
  over HDMI audio
- [ ] MQA unfold (documented as renderer-level; licensing noted)

Tier 3 — speech/voice vocoders (long tail):
- ACELP/CELT/Codec2/Lyra/SILK/MELP/QCELP/SMV/SVOPC/VSELP/iSAC/Asao/VMR-WB
  — voice codecs for telephony/voice-notes; implement the open ones first
  (Codec2 BSD, CELT=Opus lineage), licensed ones documented honestly

## Part 3 — HDMI/PCM plumbing
- [ ] HDMI audio infoframe: PCM multichannel, passthrough bitstreams
  (TrueHD/DTS-HD/Atmos metadata) — research: hdtvmagazine HDMI audio
  article + ruconnected HDMI versions reference
- [ ] PCM core already routes 48k stereo; extend channel map/rate table
  for 5.1/7.1 and 96/192kHz

## Honest constraints
- Licensed codecs (aptX, LDAC encode, Dolby/DTS): implement decoders
  where patents/format docs allow; encoders flagged as licensing-limited
- No third-party libs rule stands: everything written in-tree, reference
  implementations used only as documentation sources
