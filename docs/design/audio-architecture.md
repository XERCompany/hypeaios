# HypeAI OS audio architecture: processes and DynamicPipe IPC

## Sound chip research summary

### Intel High Definition Audio (HDA / Azalia, PCI class 0x0403)
The dominant standard since 2004. Controller exposes MMIO BAR; the driver
programs streams through ring buffers (CORB = command outbound ring,
RIRB = response inbound ring). Codecs on the HD-link bus are addressed
by codec address + node id; every widget (DAC, ADC, pin, mixer) answers
verbs: get_parameter, connection_list, set_stream_channel, set_format.
Realtek codecs: ALC268/ALC662/ALC888/ALC892/ALC1220 — topology differs
per part: pin complex -> DAC selection through connection lists, amp
gains in 0.75 dB steps, unmute verbs. QEMU exposes intel-hda with an
ICH9 controller + codec — exactly what kernel/audio/hda.cс already
drives (verbs, widget walk, stream format programming).

### Legacy parts still worth the driver
- AC97 (Intel ICH0-ICH6, class 0x0401): fixed-rate mixer registers,
  realtek ALC650/ADI188x codecs — kernel/audio/audioac97.cc.
- SB16/ES1370/emu10k1: ISA/PCI classics, qemu can emulate all three.
- virtio-snd: paravirt, best long-term for VMs (not yet implemented).

### PCI enumeration
Class 0x04xx subclasses: 0x0403 HDA, 0x0401 AC97, 0x0400 legacy.
kernel/audio/audiopcicard.cc already walks the PCI bus; AudioDevice
consumes exactly this inventory and binds the best driver per card.

## Process topology (user-mandated names, no hx* prefixes)

    AudioPlayer.hxer        user app: opens file, decodes through
                            HypeAICodecsApps (mp3/flac/ogg/wav...),
                            pushes PCM frames into the pipe.
        |
        v  (pipe channel "audio.out")
    AudioProvider.hxersys   mixer/policy service: per-app volumes,
                            resample to device rate, format conversion
                            (s16le float32), ducking priorities.
        |
        v  (pipe channel "audio.device")
    AudioDevice.hxersys     hardware service: enumerates PCI audio
                            cards, binds kernel/audio drivers (HDA
                            first), programs streams, DMA output.
    ShellEnginePanel.hxersys  shell-control surface: volume UI,
                            device selection, meter data.
    System.hxersys          registry of system services: service
                            lookup, boot ordering, health.

## HypeAIDynamicPipe.hxersys — DynamicServer IPC

Named channels between processes. Frame header 32 bytes:
magic "HYDP", channel hash, opcode, payload bytes, uncompressed size,
compressed size. Payloads may be raw or HypeAIZText-compressed
(kernel/ztext) — audio PCM compresses poorly but silence-heavy and
image buffers compress well; compression is negotiated per channel
(flag bit). Large buffers transfer in 64 KiB chunks with credit-based
flow control; throughput target 1 GB/s in-memory (zero-copy when both
ends are kernel-resident services, copy only into ring3 processes).

Opcodes: OPEN, CLOSE, WRITE, WRITE_ZTEXT, READ_ACK, GRANT, REVOKE.
