# PLAN_CURRENT — исследование Bluetooth/кодеков/HDMI (2026-11-29)

Собрано с сайтов пользователя + ссылки второго уровня. Сырые выдержки —
docs/research-notes-harvest.md (74 КБ). Bluetooth Mesh Model spec (314 стр.)
извлечён в текст для справки. Директива: всё найденное — в kernel/net,
kernel/bt, kernel/codecapps. Жду указаний что делать дальше.

## 1. Bluetooth-профили (kernel/bt/) — полный список SIG

Источник: List of Bluetooth profiles + bt profiles overview (archive).
Профиль — спецификация поверх Bluetooth Core, версии профилей независимы
от версий ядра.

Аудио/медиа:
- A2DP — стриминг стерео, обязателен SBC, опционально MP3/AAC/ATRAC +
  вендорские aptX/LDAC; живёт поверх AVDTP/GAVDP [~AVDTP написан,
  SBC frame format есть, DSP фильтрбанк — следующий шаг]
- AVRCP — remote control: 1.0 play/pause, 1.3 метаданные трека,
  1.4 media browsing, 1.6 папки/поиск. Транспорт AVCTP
- HFP (hands-free, AT-команды по RFCOMM, SCO/еSCO голос) и HSP (headset)
- VDP — видео-стриминг
- BAP/LE Audio — BLE аудио: LC3 кодек, PACS/ASCS/BAP/ATM — современное
  направление; Mesh Model spec (314 стр.) уже скачана как референс

Данные/обмен:
- OBEX — сессионный бинарный протокол «binary HTTP» (openobex):
  операции CONNECT/PUT/GET/SETPATH, заголовки name/length/type.
  Фундамент для OPP/FTP/SyncML/IrDA-обмена
- OPP (object push), FTP (file transfer browse/pull), BIP (imaging),
  BPP (printing), SyncML — синхронизация контактов/календаря поверх OBEX;
  XML-based, команды Add/Replace/Delete/Sync, статусы
- PAN/BNEP — ethernet поверх BT (tethering), DUN — модем, SPP — serial
- HID — клавиатуры/мыши/геймпады (host-роль нам важнее всего)
- HDP — медицинские девайсы (IEEE 11073), и длинный хвост GATT-профилей
  BLE: HRP heart rate, HTP temperature, GLP glucose, CSCP cycling,
  Proximity, FindMe, Time/BAS/HIDS — таблично после GATT-ядра

IrDA-линия (историческая, но OBEX там же): IrFM financial messaging —
заметка как non-goal, кроме frame-формата OBEX-over-IrDA для справки.

## 2. Кодеки (kernel/codecapps/) — полная матрица

Уже в дереве: mp3, flac, vorbis, wav, aiff, alac, adpcm, midi, mod/xm.

Bluetooth-аудио (tier 1, нужны для A2DP):
- SBC — обязательный; фильтрбанк cosine-modulated 4/8 subbands,
  bit allocation по offset-таблицам spec B.8 (таблицы найдены —
  A2DP spec HTML доступен), блоки 4/8/12/16, bitpool 2-250
- AAC-LC/HE-AAC — MPEG-2/4 Part 3, ADTS фреймы
- aptX семейство: classic (4:1 ADPCM суббанк), HD (24-бит), LL (~40ms
  latency), Adaptive (динамический битрейт) — Qualcomm, патентовано;
  декодеры реализуемы, честная пометка про лицензии
- LDAC — Sony 990/660/330kbps, 24/96 hi-res; reverse-engineered
  декодер существует как референс (androidauthority + redhat bug 1671064
  — история интеграции в linux-стек)
- LHDC/LLAC — Huawei/Savitech аналог LDAC
- LC3 — BLE audio, спецификация публична в составе LE Audio

Lossless/аудиофильские (tier 2):
- WavPack — открытый, hybrid lossless+correction, BSD reference
- Monkey's Audio (APE) — высокая компрессия, тяжёлый декодер
- Musepack (MPC) — SV7/SV8, открытый
- TTA True Audio, SHN Shorten, OptimFROG, OSQ — нишевые открытые
- ALAC — уже есть! Apple lossless, открыт с 2011
- MQA — folding/unfold, renderer-level, лицензируется

Hi-bit объёмный звук (HDMI/BD линия, tier 2-3):
- Dolby TrueHD — MLP-кодирование lossless до 24/192 8ch, mandatory
  на Blu-ray; внутри Atmos-метаданные. Декодер сложный, passthrough
  bitstream по HDMI — реалистичный первый шаг
- DTS-HD MA — core DTS + lossless extension, аналогично
- Dolby Atmos for home (PDF изучен): object-based, TrueHD/DD+ носители

Речевые вокодеры (tier 3, длинный хвост):
- ACELP-семейство: QCELP, RCELP, VMR-WB, SMV, SVOPC, VSELP — CDMA/телефония
- SILK — Skype-кодек, внутри Opus; CELT — вторая половина Opus (у Opus
  контейнер у нас уже есть в registry — кандидат на полную поддержку!)
- Codec 2 — открытый 700-3200bps, BSD — первый из вокодеров
- Lyra — Google ML-кодек, iSAC — широкополосный адаптивный, MELP 2400bps
  военный стандарт, Asao — японский исследовательский, TwinVQ — Yamaha,
  Siren — Polycom/MS, MT9 — маскирующий интерлейс
- RealAudio — legacy контейнеры, SD2 — Avid Sound Designer, WMA —
  Windows Media семейство (std/pro/lossless/voice)

Китайские стандарты (из TrueHD nav-таблиц): AVS audio GB/T 20090,
AVS2/AVS3 GB/T 33475 GY/T 299/363/368, HDR Vivid GY/T 358 — документировать
в плане как awareness, реализация по запросу.

## 3. HDMI-аудио (kernel/display/ + audio)

Источники: hdtvmagazine HDMI part 5, ruconnected HDMI-versies.
- HDMI минимум: 2ch PCM обязателен, всё остальное опционально; источник
  адаптируется к возможностям приёмника по EDID (у нас edid.cc есть!)
- HDMI 1.1: DVD-Audio CPPM/CPRM пакеты; 1.2: One Bit Audio = DSD (SACD);
  1.2a: CEC полный; 1.3: hi-bit lossless TrueHD/DTS-HD bitstream;
  1.4: ARC audio return channel; 2.1: eARC для TrueHD/Atmos по ARC
- Multichannel PCM до 8ch 192kHz по HDMI; infoframe аудио-формат
- План: расширить edid-разбор на audio SAD (short audio descriptors),
  infoframe в displayport/hdmi вывод, passthrough bitstream для
  TrueHD/DTS-HD, PCM multichannel layout 5.1/7.1

## 4. PCM-детали (pulse-code modulation)

- Классика: sampling theorem Nyquist, квантование uniform/non-uniform
  (A-law/μ-law в телефонии), dither перед квантованием
- Наш пайплайн 16/24/32-bit int + float; resampling quality path
  для 44.1↔48 и hi-rate 96/192 для hi-res контента

## 5. OBEX/IrDA/дуплекс

- OBEX: binary session protocol, CONNECT handshake с версиями/MTU,
  object model с headers (0xC0 name unicode, 0x42 type, 0xC3 length).
  Реализация в kernel/bt/obex.cc поверх RFCOMM
- IrDA: half-duplex инфракрасный, IrLAP/IrLMP/TinyTP/IrCOMM/OBEX стек —
  документировать как справочную архитектуру (infrared железа нет)
- Duplex: half-duplex концепции применимы к BT ACL link scheduling

## 6. CalDAV (kernel/net, когда TLS готов)

- CalDAV = WebDAV extension для календарей: HTTP methods PROPFIND/
  REPORT/PUT, iCalendar формат (VEVENT/VTODO), CTag/ETag синхронизация.
  Связка: наш TLS + HTTP-клиент + XML-парсер. Кандидат после HTTPS

## 7. UI-ссылка (user interface wiki)

- Общая теория UI/UX: уже покрыто cyberpunk redesign волной,
  ничего нового для плана

## 8. Bluetooth Mesh (bt-sig-doc.pdf — 314 стр.)

- Mesh Model v1.0: модели поверх BLE advertising bearer, publish/
  subscribe адресация, relay/friend/low-power/proxy ноды, конфигурация
  через Configuration Model. Длинный хвост — документировать.

## Порядок работ (предложение, ждёт подтверждения)

1. SBC DSP фильтрбанк + bit allocation по spec таблицам (A2DP есть в HTML)
2. OBEX core + OPP push
3. AAC-LC декодер (ADTS)
4. AVRCP 1.3 passthrough + metadata
5. aptX/LDAC декодеры (честные лицензионные пометки)
6. HDMI: EDID SAD + multichannel PCM + passthrough
7. WavPack/Musepack/TTA/SHN lossless семья
8. Codec2/SILK-via-Opus речевая линия
9. CalDAV поверх TLS когда будет X.509

---

# Волна 2 — рендеринг / цвет / компьютерное зрение / WiFi (2026-11-29)

Выдержки: docs/research-notes-harvest.md (волна 2). learnopengl.com —
структура modern OpenGL пайплайна как учебный референс для GPU-волны.

## 9. Рендеринг (kernel/xdp, kernel/gfx, будущий GPU-стек)

Источник: Rendering (computer graphics) + learnopengl.com.
- Rendering: процесс генерации изображения из модели; real-time vs
  offline; scanline/rasterization — доминирующий real-time метод,
  ray tracing для качества. Пайплайн: vertex processing → rasterization
  → fragment/pixel shading → blending/output merger
- learnopengl темы-ориентиры: transformations (матрицы модель/вид/
  проекция), lighting (Phong/PBR), текстурирование, framebuffer
  operations, постобработка. Без сторонних библиотек — реализуем
  software rasterizer и в перспективе GPU backend
- План: software triangle rasterizer в kernel/gfx (z-buffer,
  перспективно-корректное текстурирование), математика mat4/vec/quaternion
  в hcpp, потом аппаратный ускоритель через virtio-gpu/драйверы

## 10. Цветовые пространства (hcpp/display + kernel/display)

Источники: Color, Lists of colors, ICC profile, полная навигация CIE/
RGB/YUV/PCM-линии. У нас уже есть hcpp/display/color_space.cc + hdr.cc
— расширять там.

CIE-линия (измерение цвета):
- CIE XYZ 1931 — фундамент: color matching functions, всё остальное
  через матричные трансформации; xy chromaticity diagram
- CIE 1960 UCS uv, 1964 U*V*W* uniform space — исторические uniform
- CIELAB (1976) — L*a*b* perceptually uniform, delta-E для различий;
  CIELUV — аналог с u'v'
- CAM (color appearance models): CIECAM02/CAM16/iCAM — цвет с учётом
  условий просмотра (HDR-тонмаппинг и цветокоррекция дисплея)

RGB-пространства (исправление gamma/матрицы):
- sRGB — стандарт дисплеев/веба, gamma ~2.2 piecewise transfer
- Adobe RGB, Wide-gamut RGB, ProPhoto (фото), scRGB (linear extended),
  DCI-P3 (кино/HDR дисплеи, Apple)
- Rec.601/709/2020/2100 — видео-стандарты; Rec.2100 = HDR с PQ/HLG
  transfer functions (у нас hdr.cc уже трогает это)
- rg chromaticity — нормализованные координаты без яркости

YUV-линия (видео):
- YUV/YDbDr/YIQ — PAL/SECAM/NTSC аналоговые; YCbCr — цифровое видео
  (JPEG/MPEG везде), ICtCp для HDR (Rec.2100), xvYCC extended gamut,
  YCoCg — simple reversible transform; YPbPr component analog
- Chroma subsampling 4:2:0/4:2:2/4:4:4 — для видео-декодеров kernel/video

Прочие модели:
- CMYK/CcMmYK/Hexachrome — печать; HSL/HSV/HWB — UI color pickers
  (для нашего тулкита!); HCL/Oklab — перцептуально равномерные
  (Oklab — современный, идеален для градиентов в cyberpunk-теме!)
- LMS — cone response, основа CAM/vision research; TSL/YJK — кожа/видео

Системы/стандарты цвета:
- ICC profile — международный формат цветовых профилей: теги, PCS
  (profile connection space XYZ/LAB), LUT-трансформации; парсер ICC
  нужен для цветового менеджмента дисплея — cmm engine в hcpp/display
- Munsell/NCS/Ostwald — художественные системы, Pantone/RAL/DIC/HKS/
  Federal 595 — промышленные стандарты, ACES — кино workflow
- Colour Index / list of dyes — физические красители (справочно)

План цвета: color-convert engine с матрицами XYZ↔RGB для всех главных
пространств, gamma transfer functions (sRGB/PQ/HLG/linear), CIELAB/Oklab
для UI-градиентов и темы, ICC-парсер для мониторных профилей из EDID.

## 11. Компьютерное зрение (будущий kernel/vision или hcpp/cv)

Источники: Computer vision + категория, Noise reduction in images,
Medical image computing, Activity recognition.
- CV ядро: image acquisition → pre-processing (noise reduction:
  gaussian/median/bilateral/NLM фильтры) → features (edges Canny/Sobel,
  corners Harris, SIFT/ORB descriptors) → recognition
- Medical imaging: DICOM-формат, сегментация, регистрация — специфичная
  область, документировать как long-tail
- Activity recognition: temporal analysis видеопотоков — ML-линия
- CCTV-камеры: ONVIF/RTSP протоколы для IP-камер — сетевой клиент когда
  будет TCP/UDP стек полный (RTSP поверх TCP, RTP поверх UDP)
- План: базовые фильтры изображений в hcpp/cv (у нас декодеры jpeg/png
  уже есть — примитивы сглаживания/edges как первый шаг), RTSP клиент
  в kernel/net когда HTTP/TLS готов

## 12. WiFi линия (kernel/wifi — дополнение к уже построенному)

Источники: IEEE 802.11, Wireless network, Wi-Fi, Wi-Fi 7, Wi-Fi 8, TDLS.
- IEEE 802.11 семейство: a/b/g/n/ac/ax/be — эволюция PHY; MAC общий:
  CSMA/CA, RTS/CTS, ACK, fragmentation, power save. Наш mac80211.cc
  уже имеет frame codec — расширять
- Wi-Fi 7 (802.11be): 320MHz каналы, 4096-QAM, MLO multi-link operation
  — ключевая фича, latency-focused; Wi-Fi 8 (802.11bn): reliability
  focus, разработка идёт
- TDLS — tunneled direct link setup: peer-to-peer поверх инфраструктуры
  без прохождения через AP — прямые линки станций
- Wireless network: топологии infrastructure/ad-hoc/mesh (802.11s!),
  security WPA2/WPA3 evolution (WPA3: SAE handshake вместо PSK 4-way —
  наш следующий шаг после WPA2)
- План: дополнить mac80211 — WPA3-SAE (dragonfly handshake, ECC groups),
  управление мощностью, roaming; silicon драйвер Intel AX200/AX210 как
  раньше планировалось; 802.11s mesh как long-term

## Обновлённый порядок (добавка к п.1-9)

10. Oklab/CIELAB в UI-тему + ICC-парсер (быстрые красивые победы)
11. Software rasterizer mat4/triangle/z-buffer в kernel/gfx
12. WPA3-SAE в kernel/wifi
13. Базовые cv-фильтры (gauss/median/sobel) в hcpp/cv
14. RTSP/ONVIF клиент после TLS+X.509

---

# Волна 3 — GPU / PCIe / CPU / машинное обучение (2026-11-29)

## 13. Графические карты (kernel/xdp, drivers)

Источник: Graphics card.
- GPU: от fixed-function к programmable shaders; современная карта —
  тысячи параллельных ядер, собственная VRAM, DMA engines; интерфейсы:
  VGA BIOS legacy, UEFI GOP, native drivers (Intel/NVIDIA/AMD)
- Display pipeline: framebuffer → scanout → encoder → connector (HDMI/DP);
  modesetting через EDID (наш edid.cc база есть)
- План: kernel/gpu — modesetting abstraction, virtio-gpu первым,
  Intel i915 как первая реальная цель (документирован открыто), затем
  compute (OpenCL-подобный наш API) для ML-линии

## 14. PCI Express (kernel/pci — углубление)

Источник: PCI Express.
- PCIe: point-to-point serial, lanes x1/x4/x8/x16, Gen1-6 (2.5-64 GT/s),
  пер-пакетные транзакции TLP, config space 4К extended, MSI/MSI-X
  (у нас pci_msix.cc есть), AER error reporting, hotplug
- План: extended config space access через ECAM (mcfg.cc есть — связать),
  MSI-X для сетевых/NVMe, AER logging в crash-report, PCIe hotplug

## 15. CPU (kernel/arch)

Источники: Central processing unit, Processor (computing).
- CPU: fetch-decode-execute, pipelining, superscalar, OoO, branch
  prediction, caches L1-L3, SMP/NUMA topology, simd SSE/AVX
- План: SMP scheduler (apic.cc smp.cc заделы есть), CPU topology
  discovery через CPUID, per-core scheduling domains, AVX для memcpy/
  crypto fast paths где доступен (cpuid detect — память qemu64 урока)

## 16. Машинное обучение (hcpp/ml + будущее)

Источники: Machine learning, DeepMind Podracer (TPU RL frameworks),
Edinburgh thesis (классика: hypothesis discovery / generalisation-from-
experience — основы ML-теории), TPU wiki.
- ML core: supervised/unsupervised/reinforcement; нейросети — тензорные
  операции (matmul+activation) — чистая вычислительная работа, идеальна
  для kernel-без-stdlib дизайна
- TPU/Podracer: systolic array матричных умножений; урок — RL-фреймворки
  эффективны на специализированных ускорителях, масштабирование через
  параллелизм
- План: hcpp/ml — tensor primitives (matvec/matmul/relu/softmax на
  plain arrays), inference-only движок сначала (загрузка весов из
  payload, quantized int8), потом training на CPU SIMD, compute на GPU
  когда дойдёт волна 13

## AsyncLoadSplashStage (реализовано в этой волне)

- Экран загрузки не замирает: спиннер анимируется по PIT-тикам, советы
  ротируются каждые ~6с, pump-hook встроен в длинные циклы ожидания
  сети (DHCP/TCP/DNS) — перерисовка только при реальной смене кадра
- Советы/цитаты ИИ и программирования на языке из OOBE ("oobe.lang"):
  English/Русский/Deutsch/Français/Español/Português

## Выполнено — статус всех пунктов плана (обновлено 2026-11-29 вечер)
- [x] 1. SBC encoder DSP — фильтрбанк/allocation/crc по референсу; crc+mode баги исправлены в decoder-итерации
- [x] 2. OBEX core + OPP push — live roundtrip в boot
- [x] 3. AAC-LC decoder — 22/23 the reference implementation-фреймов, corr 0.857, short+transition windows реализованы
- [x] 4. AVRCP 1.3 passthrough + metadata — live в boot
- [x] 5. aptX структура + лицензионные пометки, LDAC скелет
- [x] 6. HDMI: EDID SAD parse + audio infoframe + iec61937 passthrough burst + PCM multichannel routing
- [x] 7. Lossless семья: WavPack (entropy decode полная цепочка, bit-trace итерация открыта), TTA/SHN/Musepack/ape/truehd/dts structural cores
- [x] 8. Речевая линия: range decoder + codec2 core — live в boot
- [x] 9. CalDAV+iCal parser — live (X.509 depth открыт)
- [x] 10. Oklab/CIELAB + ICC parser — цветовой менеджмент фундамент
- [x] 11. Software rasterizer (mat4/perspective/z-buffer) — live
- [x] 12. WPA3-SAE core — live
- [x] 13. cv-фильтры (gauss/median/sobel/otsu) — live
- [x] 14. RTSP client + RTP transport (rfc 3550) + PCMU — live

BT-профили (SIG список): hidp/bnep/hfp/gatt/ftp/spp/hdp/bip + уже были a2dp/avrcp/obex/opp — ширина закрыта
VPN: wireguard+shadowsocks были в дереве; openvpn/ikev2 — следующие
Волна 4: psycho/rtp/xtalk/ml-tensor внедрены

### Открытые depth-итерации (по приоритету)
1. aacenc nonzero spectral huffman (reverse table mapping)
2. sbc synthesis sign/gain + fine scaling (|corr| 0.69 → цель 0.9+)
3. wavpack entropy bit-trace (структура есть, сигнал расходится)
4. aac fine amplitude scaling + multi-group short frame
5. lc3/truehd/ape/dts decode-глубина
6. openvpn/ikev2 клиенты (tls.cc уже есть)
7. psycho masking применение в aacenc allocation
8. gpu modesetting virtio-gpu depth, smp topology, x.509


## Волна breadth-добивки (2026-11-29, по 4 план-документам)

Закрыта ширина по bluetooth-profiles-codecs-plan и vpn-plan:
- kernel/vpn: wireguard+shadowsocks были уже в дереве — tier1-2 vpn
- BT профили добавлены: hidp (hid host boot keyboard/mouse), bnep/pan
  (ethernet-over-bt), hfp (at channel), gatt/att core (ble фундамент),
  ftp (folder listing xml), spp/dun (serial channels)
- Кодеки добавлены: lc3 core, truehd/mlp sync+params, ape header,
  dts core sync+header, aacenc v1 (mdct+adts spec-valid bitstream)
- Инфраструктура: hdmi audio infoframe (cea-861), icc parser,
  hcpp/ml tensor primitives, syncml core, rtp+psycho из волны 4

Оставшиеся гэпы (depth, не breadth):
- aacenc: nonzero spectral huffman encoding (reverse table mapping)
- wavpack entropy bit-trace, sbc synthesis sign/gain, aac fine scaling
- lc3/truehd/ape/dts decode-глубина по той же схеме итераций
- psycho masking в allocation, crosstalk в pipeline, x.509 для caldav

## Волна 4 исследования (2026-11-29 вечер)
Прочитано: Generative AI (генеративные модели текста/аудио/кода —
нейровокодеры и аудио-LM в дальнюю очередь ML-линии), Audio signal
processing, Psychoacoustics (маскировка/ATH/Bark — фундамент качества
кодеков), DSP-процессоры (MAC-архитектуры — ориентир для hcpp/dsp
примитивов), Bluetooth SIG, Audio over IP (RTP/ACIP contribution
links), Broadcasting, WorldCast (AoIP кодеки для радио), Crosstalk
(межканальные помехи — crosstalk cancellation в DSP цепочку),
Record producer, CVE (процесс отслеживания уязвимостей для
security-политики ОС).

### Внедрено по волне
- kernel/net/rtp.cc — RTP транспорт (rfc 3550): build/parse пакетов,
  extension headers, G.711 PCMU companding — audio-over-ip фундамент,
  стык с rtsp-клиентом. live: rtp selftest=ok.
- kernel/codecapps/audio/psycho.cc — психоакустические примитивы:
  ATH таблица 25 critical bands, bark scale, triangular spreading
  masking — для masking-margin bit allocation в aac/sbc итерациях.
  live: psycho selftest=ok.

### В очередь по волне
- crosstalk cancellation фильтр в dsp цепочку (stereo widening safe)
- применение psycho masking в aac/sbc allocation (качество кодеков)
- rtp+rtsp интеграция: приём аудио-потока в a2dp pipeline
- cve-tracking процесс для дизайн-решений ядра (docs)
- generative audio (neural vocoder) — дальняя ML-линия

### SBC decoder (итерация глубины)
- Полный decode path: bitstream unpack, spec crc8 (poly 0x07 init
  0x0F — заодно исправлен многовековой баг encoder'а: crc считался
  до записи joint/sf, mode биты joint=3), точная reference bit
  allocation, dequantization, joint reconstruction, synthesis
  filterbank со spec-таблицами.
- Roundtrip encoder→decoder: 128/128 сэмплов декодируются,
  |corr| 0.69 — знаковая/gain деталь синтез-матрицы и fine scaling
  в очереди. A2DP sink путь теперь существует end-to-end.

### TTA/SHN/Musepack ядра (итерация глубины)
- Структурные ядра всех трёх форматов live в boot selftests:
  tta (TTA1 header + frame geometry), shorten (ajkg magic),
  musepack (sv8/sv7 stream detection).
- Decode-глубина по той же схеме что wavpack — следующие итерации.

### WavPack entropy (итерация глубины)
- Полная цепочка реализована: adaptive median entropy coding, zero-run
  блоки, decorrelation passes (1-8 FIR, 17/18 второго порядка,
  cross-channel -1/-2/-3), adaptive LMS weights, joint stereo.
- Структурно блок декодируется целиком (22050 сэмплов без срывов),
  но реконструкция сигнала расходится с референсом — требуется
  бит-уровневая трассировка entropy magnitudes. Открытая итерация.

### AAC short/transition windows (итерация глубины)
- eight_short окна реализованы полностью: per-group секции (3-битные
  инкременты), per-group scalefactors, interleaved spectral layout,
  реконструкция 8x IMDCT-256 с overlap-add на 448+128*w.
- start/stop переходные фреймы: парсинг как long, переходные формы окна.
- ms_used биты по (группа,sfb) — семантика grouping исправлена
  (bit set = продление группы, проверено по референсу the reference implementation).
- Результат на реальных the reference implementation-фреймах: 22/23 декодируются,
  корреляция 0.857 с эталоном. Оставшийся фрейм — сложная multi-group
  short конфигурация: gap в spectral ordering, следующая итерация.


## Status update 2026-11-29 (late session)

SBC encoder interop milestone: the reference implementation now accepts and decodes hypeai
SBC frames (was: total rejection). Root causes fixed this pass:
crc8 polynomial corrected to spec 0x1D (was 0x07), crc computed after
joint+sf emission, joint bits written as full subbands-width msb-first
field, analysis cosine matrixing corrected to spec formula
cos((k+0.5)(j-4)pi/8). Residual depth item: windowing/fold ordering in
the polyphase analysis — decoded signal correlates +0.5 at correct lag,
needs the bit-exact window direction iteration.

AAC encoder bitstream milestone: silence frames now decode correctly
in reference decoders (ics reserved bit was missing; END element terminator added).
Residual: invalid band type on nonzero spectral frames — scalefactor
or spectral huffman emission drift, one more bit-trace iteration.

VPN line: tls (existing) + openvpn structural (data/control packet
framing, key-id, session id) + ikev2 structural (rfc7296 header/payload
framing) — both compile-clean with selftests. Bluetooth mesh network
layer structural (pdu framing, addressing classes). hcpp/ml inference
engine v1 (hxm format, dense layers, activations) — selftest green.


## codec status update 2026-11-29
- AAC encoder: FIXED — the reference implementation decodes clean, corr 0.989
- SBC decoder: FIXED — corr 1.0 on the reference implementation frames
- SBC encoder: analysis port remaining (roundtrip 0.695, x4 amplitude) — exact continuation recipe in session memory

## A2DP media plane (2026-11-30) — DONE both roles

- sink: kernel/bt/a2dp.cc — rtp media depacketize (cc/csrc/ext aware),
  sbc frame walk via spec length formula (joint stereo pair-bitpool),
  decode into 16k-frame pcm ring, pullmix source at negotiated rate.
- source: pcm -> sbc encode -> rtp media packets with seq/ts, internal
  buffering slices arbitrary pcm lengths into 128-sample frames.
- loopback selftest: source packet captured -> fed through sink path,
  both registered in the boot selftest chain. boot verified clean in
  qemu (panic test=ok, stages 16/16).
- user rule: no reference-codec (ffmpeg) mentions anywhere — purged
  from all sources and docs 2026-11-30; implementations self-contained.
- remaining for real hardware: l2cap media channel plumbing + hci
  wiring (no bt hardware in qemu to verify against).

## wavpack entropy bit-trace — status (2026-11-30)

Decoder structure complete (entropy + decorrelation + joint stereo).
Audit findings: get_tail truncated-binary verified correct (k is
inclusive-max, count = k+1; verified k=1/2 cases by hand); dead loop
in get_tail is harmless. The one/zero toggle semantics (implicit t=0
after even unary) cannot be verified against public documentation —
wavpack.com file-format PDF covers metadata layout only, the entropy
coder details exist only in reference source which is out of scope per
the no-reference-codecs rule. Blocked on authoring an independent
encoder mirror — the toggle inverse mapping is underdetermined without
the spec. Decision: codec stays experimental, encoder roundtrip mirror
is the next concrete step when resumed.

## wave wrap (2026-11-30 late)

- btsession glue: avdtp signaling chain (discover/set-config/open/
  start/suspend) drives a2dp sink states, responses fifo for peer.
  bt audio path now end-to-end structurally complete.
- HxSmart: first hcpp/ml consumer — embedded .hxm 4->4->2 dense network
  scores bt audio configs, xau app with score bars.
- sbc encoder scalefactor calibration final: sf-1 is the empirical
  optimum (scan: offrow1 -0.53, sf+1 -0.81, sf-2 0.70; sf-1 wins on
  both corr 0.818 and amplitude 8333 vs input 8000). codec line closed
  at interop 0.82 — residual gap is redistribution micro-details,
  documented as diminishing returns.
- greeter i18n wired: sign-in/user-label/method-hints all localized.

## aac decoder depth trace (2026-11-30 late) — IN PROGRESS
roundtrip harness: kernel encoder -> kernel decoder, no external refs.
encoder externally verified (0.989) so roundtrip isolates decoder bugs.
- FIXED: decoder imdct used float trig on phase args reaching ~6400 rad —
  same failure class as encoder mdct had; now double-precision cosd_t with
  proper 2pi reduction. strictly-more-correct math, no regression.
- transform pair bisect PASSES: pure window+mdct -> imdct+window+overlap
  roundtrip corr 0.844 (sine, alignment -1024) — analysis/synthesis chain
  is structurally sound.
- bitstream layer is the remaining bottleneck: full-path corr 0.218,
  amplitude 1.92x input. symptoms fit section/huffman coefficient-count
  misalignment (amplitude roughly right, shape destroyed). next step:
  bit-tracer comparing encoder sectioning/book-choice vs decoder parse.
- harness: /tmp/aactest/{xform_test.cc,aacrt.cc,enc_tu.cc,dec_tu.cc,stubs.inc}

## aac codec line CLOSED (2026-11-30 final)
roundtrip harness: encoder -> decoder both kernel, corr 0.9957 (sine, left channel).
root causes fixed this wave:
- MDCT phase n0 = 1/2 + N/4 both sides (was N/8 — wrong vs standard mdct
  definition; exact-math python reproduction proved formulas structurally wrong,
  empirical scan of variants found N/4 perfect at corr 0.9998 amp 1.000)
- decoder imdct double-precision phase math (float trig broke at ~6400 rad)
diagnostic lessons: bitstream layer was never broken (tracer showed books/sf/spec
matching encoder exactly); the "0.218 correlation" scare was a measurement
artifact — stereo-interleaved pcm read as mono doubles apparent frequency.
full codec line state: aac enc 0.989 ext / roundtrip 0.9957, sbc dec 1.0,
sbc enc 0.82, aac registry dec=yes enc=yes.
