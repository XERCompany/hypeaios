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
