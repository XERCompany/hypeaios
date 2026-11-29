# WiFi + Bluetooth + RAM-adaptive system plan (user directive 2026-11-29)

## WiFi — full-stack implementation research
References: Linux kernel wireless stack (cfg80211/mac80211 architecture),
iwlwifi/ath9k/rtw88 driver sources, FreeBSD net80211, IEEE 802.11-2020 spec,
wpa_supplicant docs.

### Hardware reality
- WiFi chips need per-family drivers — Intel (iwlwifi: AX200/AX210/BE200 —
  modern laptops dominant), Realtek (rtl8821/8852), Atheros/Qualcomm
  (ath9k/ath10k/ath11k), MediaTek (mt76xx), Broadcom (brcmfmac, worst docs).
- Target order: Intel AX200/AX210 first (best documented, most common),
  then Realtek 8852, MediaTek mt7921.

### Stack layers to implement (self-written, kernel/wifi/)
1. PCI enumeration + firmware load: modern Intel chips need proprietary
   firmware blobs loaded via PCIe DMA. Firmware is data not library —
   same category as CPU microcode.
2. mac80211-equivalent: frame build/parse (mgmt/auth/assoc/data), scan
   state machine, rate control, TX/RX queues, software CCMP/GCMP.
3. WPA2/WPA3 supplicant: 4-way handshake (PBKDF2/PMK, AES-CMAC), SAE for
   WPA3, CCMP-128/GCMP-256 cipher.
4. Integration: wifi interface joins the net stack as another L2 device
   next to virtio-net; OOBE network step scans SSIDs, passphrase field,
   DHCP on assoc.
5. Scan/join/auth/assoc/roam state machines.

### Estimate
Minimal client-only path realistically 15-30k lines kernel code.
Phased: scan+open network → WPA2-PSK → DHCP over wifi → WPA3.

## Bluetooth — full-stack implementation research
References: Bluetooth Core Spec 5.x, Linux BlueZ architecture, USB HCI
transport (most dongles + Intel/Realtek integrated expose USB HCI).

### Stack layers (kernel/bt/)
1. HCI transport: USB first (xhci work already present), UART/SDIO later.
2. HCI command/event layer: reset, inquiry scan, connect, pairing
   (legacy PIN + SSP numeric comparison).
3. L2CAP channel mux + ACL data.
4. Profiles by priority:
   - A2DP source — the OOBE "Bluetooth Audio Output": SBC-encoded PCM
     to headphones/speaker. SBC codec is simple, spec-documented.
   - HID over GATT / classic HID — keyboards/mice.
   - BLE GATT for modern LE-only devices. HFP later.
5. Pairing/bonding store in sql; auto-reconnect known devices.

## RAM-adaptive operation (8–128 GB)
Machine RAM sizes per user: 8, 12, 14, 16, 24, 32, 52, 64, 86, 92, 128 GB.

### Design
- PMM already scales via E820; policy constants must adapt:
  1. Cache budgets (vfs, codec arenas, compositor) as % of RAM with caps.
  2. Process limits and per-process ceilings by tier.
  3. Font/glyph caches bigger on large RAM.
  4. memfs payload capacity scale.
- Boot-time tier detection: total_pages → tier struct {cache_pages,
  max_procs, arena_pages} published kernel-wide.
- Tier table: 8GB minimal, 16GB standard, 32GB performance, 64GB+
  workstation, 128GB max (everything resident).
- sysinfo + boot serial print detected tier.
