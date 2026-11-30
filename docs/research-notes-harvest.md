# Harvested research notes (auto-generated 2026-11-29)

## List of Bluetooth profiles

In order to use Bluetooth, a device must be compatible with the subset of Bluetooth profiles (often called services or functions) necessary to use the desired services. A Bluetooth profile is a specification regarding an aspect of Bluetooth-based wireless communication between devices. It resides on top of the Bluetooth Core Specification and (optionally) additional protocols. While the profile may use certain features of the core specification, specific versions of profiles are rarely tied to specific versions of the core specification, making them independent of each other. For example, there are Hands-Free Profile (HFP) 1.5 implementations using both Bluetooth 2.0 and Bluetooth 1.2 core specifications.
The way a device uses Bluetooth depends on its profile capabilities. The profiles provide standards that manufacturers follow to allow devices to use Bluetooth in the intended manner. For the Bluetooth Low Energy stack, according to Bluetooth 4.0 a special set of profiles applies.
A host operating system can expose a basic set of profiles (namely OBEX, HID and Audio Sink) and manufacturers can add additional profiles to their drivers and stack to enhance what their Bluetooth devices can do. Devices such as mobile phones can expose additional profiles by installing appropriate apps.
At a minimum, each profile specification contains information on the following topics:

Dependencies on other formats
Suggested user interface formats
Specific parts of the Bluetooth protocol stack used by the profile. To perform its task, each profile uses particular options and parameters at each layer of the stack. This may include an outline of the required service record, if appropriate.
This article summarizes the current definitions of profiles defined and adopted by the Bluetooth SIG and possible applications of each profile.


== Advanced Audio Distribution Profile (A2DP) ==
This profile defines how multimedia audio can be streamed from one device to another over a Bluetooth connection (it is also called Bluetooth Audio Streaming). For example, music can be streamed from a mobile phone, laptop, or desktop to a wireless headset, hearing aid/cochlear implant streamer, or car audio; voice can be streamed from a microphone device to a recorder on a mobile phone or computer. The Audio/Video Remote Control Profile (AVRCP) is often used in conjunction with A2DP for remote control on devices such as headphones, car audio systems, or stand-alone speaker units. These systems often also implement Headset (HSP) or Hands-Free (HFP) profiles for telephone calls, which may be used separately.
Each A2DP service, of possibly many, is designed to uni-directionally transfer an audio stream in up to 2 channel stereo, either to or from the Bluetooth host. This profile relies on AVDTP and GAVDP. It includes mandatory support for the low-complexity but the low-bitrate SBC codec (not to be confused with Bluetooth's voice-signal codecs such as CVSDM), and supports optionally MPEG-1 P

Links: OBject EXchange, Bluetooth mesh networking, Personal area network, A2DP, 3G, 3G-324M, A-law algorithm, ATRAC, AVDTP, AVRCP, Acura, Acura TL, Advanced Audio Coding, Alcatel (mobile device brand), Android (operating system), Apple Inc., AptX, Asus, Audi, Audi A3, Audi A4, Audi A4 B8, Audi A5, Audi A6, Audi A7, Audi A8, Audi Q3, Audi Q5, Audi Q7, BMW

## OBject EXchange

OBEX (abbreviation of OBject EXchange, also termed IrOBEX) is a communication protocol that facilitates the exchange of binary objects between devices. It is maintained by the Infrared Data Association but has also been adopted by the Bluetooth Special Interest Group and the SyncML wing of the Open Mobile Alliance (OMA). One of OBEX's earliest popular applications was in the Palm III. This PDA and its many successors use OBEX to exchange business cards, data, even applications.
Although OBEX was initially designed for infrared, it has now been adopted by Bluetooth, and is also used over RS-232, USB, WAP and in devices such as Livescribe smartpens.


== Comparison to HTTP ==
OBEX is similar in design and function to HTTP in providing the client with a reliable transport for connecting to a server and may then request or provide objects. But OBEX differs in many important respects:

HTTP is normally layered above a TCP/IP link. OBEX can also be, but is commonly implemented on an IrLAP/IrLMP/Tiny TP stack on an IrDA device. In Bluetooth, OBEX is implemented on a Baseband/ACL/L2CAP (and, for legacy uses, RFCOMM) stack. Other such "bindings" of OBEX are possible, such as over USB.
HTTP uses human-readable text, but OBEX uses binary-formatted type–length–value triplets named "Headers" to exchange information about a request or an object. These are much easier to parse by resource-limited devices.
HTTP transactions are inherently stateless; generally an HTTP client opens a connection, makes a single request, receives its response, and either closes the connection or makes other unrelated requests. In OBEX, a single transport connection may bear many related operations. In fact, recent additions to the OBEX specification allow an abruptly closed transaction to be resumed with all state information intact.


== Objects ==
OBEX works by exchanging objects, which are used for a variety of purposes: establishing the parameters of a connection, sending and requesting data, changing the current path or the attributes of a file.
Objects are fields and headers.  As an example, the following may be the object used for requesting the phonebook from a mobile:

This object contains two fields (command and length) and two headers. The first field (command) specifies that it is a request for data (GET). The second field is the total size of the object, including the two fields.
This object also contains two headers, specifically a "Connection ID" and a "Name". The first byte of each header is the header's name and its content type. In this case:

0xCB means that this header is a "Connection ID", a number obtained previously; the two highest-order bits of 0xCB are 11, and this pair specifies that this as a 4-byte quantity;
the first byte of the second header is 0x01; this byte identifies this header as a "Name" one; the first two bits of 0x01 are 00, meaning that the content of this header is a null-terminated Unicode string (in UCS-2 form), prefixed by the number of b

Links: Obex, OBEX, Android (operating system), Android Eclair, Baseband, Bluetooth, Bluetooth Special Interest Group, Bluetooth profiles, Bluetooth protocols, C programming language, Communication protocol, FTP, HTC Corporation, HTTP, HTTP persistent connection, Header file, Infrared Data Association, IrDA, IrFM, IrLAP, IrLMP, IrMC, Java APIs for Bluetooth, Java programming language, LG enV Touch, List of Bluetooth profiles, Livescribe, Motorola, Nokia, Open Mobile Alliance

## SyncML

SyncML, or Synchronization Markup Language, was originally developed as a platform-independent standard for information synchronization. Established by the SyncML Initiative, this project has evolved to become a key component in data synchronization and device management. The project is currently referred to as Open Mobile Alliance Data Synchronization and Device Management. The purpose of SyncML is to offer an open standard as a replacement for existing data synchronization solutions; which have mostly been somewhat vendor, application, or operating system specific. SyncML 1.0 specification was released on December 17, 2000, and 1.1 on February 26, 2002. The most recent development with SyncML has been related to MDM(Mobile Device Management), which has seen active development in 2019.
A SyncML message is a well-formed XML document that adheres to the document type definition (DTD), but which does not require validation.


== Internals ==
SyncML works by exchanging commands, which can be requests and responses. As an example:

the mobile phone sends an Alert command for signaling the wish to begin a refresh-only synchronization
the computer responds with a Status command for accepting the request
the phone sends one or more Sync command containing an Add sub-command for each item (e.g., phonebook entry); if the number of entries is large, it does not include the <Final/> tag;
in the latter case, the computer requests to continue with an appropriate Alert message, and the mobile sends another chunk of items; otherwise, the computer confirms it received all data with a Status command
Commands (Alert, Sync, Status, etc.) are grouped into messages. Each message and each of its commands has an identifier, so that the pair (MsgID, CmdID) uniquely determines a command. Responses like Status commands include the pair identifying the command they are responding to.
Before commands, messages contain a header specifying various data regarding the transaction. An example message containing the Alert command for begin a refresh synchronization, like in the previous example, is:

The response from the computer could be an XML document like (comments added
for the sake of explanation):

The transaction then proceeds with a message from the mobile containing the Sync command, and so on.
This example is a refresh where the mobile sends all its data to the computer and nothing in the other way around. Different codes in the initial Alert command can be used to initiate other kinds of synchronizations. For example, in a "two-way sync", only the changes from the last synchronization are sent to the computer, which does the same.
The Last and Next tags are used to keep track of a possible loss of sync. Last represents the time of the last operation of synchronization, as measured by each device. For example, a mobile may use progressive numbers (1, 2, 3, ...) to represent time, while the computer uses strings like "20140112T213401Z". Next is the current time in the 

Links: Android (operating system), Application software, BlackBerry, CalDAV, CardDAV, Command-line interface, Computer, Critical Path, Inc., Data synchronization, Database transaction, Document type definition, EGroupWare, GNU Affero General Public License, Horde (software), ICalendar, IOS, J2ME, Linux, Logbook, Maemo, Mobile device management, Mobile phone, Nokia, Open Mobile Alliance, Open standard, Operating system, Palm OS, Phonebook, Platform-independent, Specification (technical standard)

## IrDA

IrDA is a wireless standard designed for data transmission using infrared (IR). Infrared ports for this purpose have been implemented in portable electronic devices such as mobile telephones, laptops, cameras, printers, and medical devices. The main characteristics of this kind of wireless optical communication are short-range bidirectional data transfer, at serial cable speeds, with a line-of-sight using point-and-shoot principles. IrDA has been made dormant by newer improved technologies like Bluetooth. It was popular on PDAs, laptops and some desktops from the late 1990s through the early 2000s. The IrDA specifications include mandatory layers such as IrPHY, IrLAP, and IrLMP.


== History ==

The protocols and specifications of the standard were developed by the Infrared Data Association (abbreviated IrDA, giving the name to the standard itself), an industry-driven interest group that was founded in 1993 by around 50 companies. Before IrDA, a number of proprietary standards existed for data exchange using infrared beams but the new association aimed to create an industry standard. The IrDA specifications were published in June 1994. In November 1995, Microsoft announced that it will support in Windows 95. The majority of PCs shipped in 1996 included an infrared port to utilize IrDA connectivity and the same year the first digital camera (Sony DSC-F1) was released for infrared connectivity with a PC or printer.
The Infrared Data Association released the IrDA 1.0 specification in June 1994. In October 1995, IrDA 1.1 was specified that included improved theoretical data transmission speeds. IrDA 1.2 was approved in October 1997 designed to be low power, reducing costs. Version 1.3 was released in 1998 and the IrDA 1.4 implementation was released in 2001.
Development of the standard slowed because of the competing radio wave based Bluetooth standard. Between 2000 and 2002 several members of the Infrared Data Association, including Apple, IBM and Nokia, left the organisation and had joined the Bluetooth Special Interest Group. However the organisation continued to build on the technology and published the Ultra Fast (UFIR) IrDA standard in 2006 with a net data rate of 96 Mbps. In 2009, the Infrared Data Association (IrDA) published Giga-IR which aims for data speeds of 512 Mbps or 1 Gbps.
The association also adopted new standard called IrSimple in August 2005. The development of IrSimple is credited to NTT Docomo, Sharp, ITX E-globaledge and Waseda University. IrSimple provides significantly faster data transmission but maintains backward compatibility with the existing IrDA-enabled protocols. The IrSimple protocols provide sub-1-second transfers of pictures between cell phones, printers, and display devices. For example, some Pentax DSLRs (K-x, K-r) incorporated IrSimple for image transfer and gaming.


== Usage ==

IrDA was popular on PDAs, laptops and some desktops from the late 1990s through the early 2000s. It was a cable-free means of transf

Links: 8b/10b encoding, Amplitude-shift keying, Apple Computer, Baseband, Bit stuffing, Bluetooth, Bluetooth Special Interest Group, Byte, CNET, Consumer IR, Cyclic redundancy check, Data communication, Data link layer, Digital camera, Free-space optical communication, Full-duplex, Half-duplex, IBM, IEC 62056, ISBN (identifier), Infrared, Irradiance, Li-Fi, Line-of-sight propagation, List of device bandwidths, Microsoft, NRZI, NTT Docomo, Nokia, Non-return-to-zero

## Duplex (telecommunications)

A duplex communication system is a point-to-point system composed of two or more connected parties or devices that can communicate with one another in both directions. Duplex systems are employed in many communications networks, either to allow for simultaneous communication in both directions between two connected parties or to provide a reverse path for the monitoring and remote adjustment of equipment in the field. There are two types of duplex communication systems: full-duplex (FDX) and half-duplex (HDX).
In a full-duplex system, both parties can communicate with each other simultaneously.  An example of a full-duplex device is plain old telephone service; the parties at both ends of a call can speak and be heard by the other party simultaneously. The earphone reproduces the speech of the remote party as the microphone transmits the speech of the local party. There is a two-way communication channel between them, or more strictly speaking, there are two communication channels between them.
In a half-duplex  or semiduplex system, both parties can communicate with each other, but not simultaneously; the communication is one direction at a time. An example of a half-duplex device is a walkie-talkie, a two-way radio that has a push-to-talk button. When the local user wants to speak to the remote person, they push this button, which turns on the transmitter and turns off the receiver, preventing them from hearing the remote person while talking. To listen to the remote person, they release the button, which turns on the receiver and turns off the transmitter. This terminology is not completely standardized, and some sources define this mode as simplex.
Systems that do not need duplex capability may instead use simplex communication, in which one device transmits and the others can only listen. Examples are broadcast radio and television, garage door openers, baby monitors, wireless microphones, and surveillance cameras. In these devices, the communication is only in one direction.


== Simplex ==
 
Simplex communication is a communication channel that sends information in one direction only.
The International Telecommunication Union definition is a communications channel that operates in one direction at a time, but that may be reversible; this is termed half duplex in other contexts. 
For example, in TV and radio broadcasting, information flows only from the transmitter site to multiple receivers. A pair of walkie-talkie two-way radios provides a simplex circuit in the ITU sense; only one party at a time can talk, while the other listens until it can hear an opportunity to transmit. The transmission medium (the radio signal over the air) can carry information in only one direction. 
The Western Union company used the term simplex when describing the half-duplex and simplex capacity of their new transatlantic telegraph cable completed between Newfoundland and the Azores in 1928. The same definition for a simplex radio channel was used by the Nati

Links: Frequency-division multiplexing, 1000BASE-T, 3G, 4G, ADSL, ALOHAnet, ARPANET, AX.25, Alexander Graham Bell, Alexander Stepanovich Popov, Alfred Vail, Almon Brown Strowger, Amos Dolbear, Andrew S. Tanenbaum, Antonio Meucci, Asymmetry, Audio coding format, Azores, BITNET, Baby monitor, Bandwidth (computing), Bandwidth (signal processing), Beacon, Bluetooth, Bob Kahn, Broadcast, Broadcasting, CDMA2000, CSMA/CARP, CYCLADES

## LDAC (codec)

LDAC is a proprietary, lossy audio coding technology developed by Sony, designed for streaming audio over Bluetooth connections at up to 990 kbps at 32 bits/96 kHz (high-resolution audio quality). It is used by various products, including headphones, earphones, smartphones, portable media players, active speakers, and home theaters.
The encoder of LDAC is open-source under Apache License 2.0, so that any device can be coded to transmit LDAC streams without patent or licensing issues. The decoder design remains proprietary.


== Audio coding ==
LDAC is an alternative to Bluetooth SIG's SBC codec. Its main competitors are Huawei's L2HC, Qualcomm's aptX-HD/aptX Adaptive and the HWA Union/Savitech's LHDC.
LDAC is a streaming only ATRAC9 variant. By default, LDAC audio bitrate settings are set to Best Effort, which switches between discrete bitrate steps (CBR) 330/660/990 kbps depending on connection strength; however, audio bitrate and resolution can be manually adjusted on Linux (when using PipeWire), some Android platforms (which generally requires access to the "Developer Settings" menu), and Sony's own smartphones and Walkman devices at the following rates; 330/660/990 kbps at 96/48 kHz and 303/606/909 kbps at 88.2/44.1 kHz with depth of 32, 24 or 16 bits.
Starting from Android 8.0 "Oreo", LDAC is part of the Android Open Source Project, enabling every OEM to integrate this standard into their own Android devices freely. The encoder library is open source and the implementation for Linux is already present in bluez-alsa, pulseaudio-modules-bt, and in PipeWire's bluez5 module. It is available on Fedora since Fedora 29. However the decoder library is proprietary, so receiving devices require licenses, but the decoder Sony code became available in 2025. 
On 17 September 2019, the Japan Audio Society (JAS) certified LDAC with their Hi-Res Audio Wireless certification. As of June 2024, the codecs certified by the JAS to bear the Hi-Res Audio Wireless logo are LHDC, LDAC, SCL6, LC3plus, SHDC, and aptX Adaptive.
Currently LDAC is still not supported by iOS, iPadOS, macOS and Windows. In macOS and Windows, an additional Bluetooth audio transmitter that supports LDAC can be used, but a special driver from manufacturer is required for LDAC. On Apple and Microsoft operating systems, the AAC wireless codec can be used as a fallback codec.


== See also ==
Lossy data compression
List of codecs


== References ==


== External links ==
Official website
LDAC codec source code in the Android Open Source Project

Links: .m2ts, 3GPP, 3GP and 3G2, A-law algorithm, AAC-LD, AMV video format, APNG, ATRAC, AV1, AV2, AVIF, Active speakers, Adaptive Multi-Rate Wideband, Adaptive Multi-Rate audio codec, Adaptive Transform Acoustic Coding, Adaptive differential pulse-code modulation, Advanced Audio Coding, Advanced Systems Format, Advanced Video Coding, Algebraic code-excited linear prediction, Alliance for Open Media, Android 8.0, Android Open Source Project, Android version history, Apache License 2.0, Apple Lossless Audio Codec, Apple ProRes, Apple Video, AptX, AptX Adaptive

## CalDAV

Calendaring Extensions to WebDAV, or CalDAV, is an Internet standard allowing a client to access and manage calendar data along with the ability to schedule meetings with users on the same or on remote servers. It lets multiple users in different locations share, search and synchronize calendar data. It extends the WebDAV (HTTP-based protocol for data manipulation) specification and uses the iCalendar format for the calendar data. The access protocol is defined by RFC 4791. Extensions to CalDAV for scheduling are standardized as RFC 6638. The protocol is used by many important open-source applications.


== History ==
The CalDAV specification was first published in 2003 as an Internet Draft submitted to the Internet Engineering Task Force (IETF) by Lisa Dusseault. In March 2007, the CalDAV specification was finished and published by the IETF as RFC 4791, authored by Cyrus Daboo (Apple),  Bernard Desruissaux (Oracle), and Lisa Dusseault (CommerceNet). CalDAV is designed for implementation by any collaborative software, client or server, that needs to maintain, access or share collections of events. It is developed as an open standard to foster interoperability between software from different vendors.


== Specification ==
The architecture of CalDAV (partially inherited from the underlying specifications) organizes the data (events, tasks, free-busy info, notes) in directories (collections), where multiple items (resources) reside. The resources and collections can be accessed by one or more users, using standard HTTP and DAV semantics to detect conflicting changes, or to provide locking.
For access control the concept of ACLs are used, so each operation (view, edit, delete etc.) can be denied or granted per user. Therefore, the specification requires that CalDAV servers must support "WebDAV Access Control Protocol" (RFC 3744).
The calendar resources must use iCalendar format, which allows the server to understand and process the data. Parsing the iCalendar items is necessary, because the server has to support a number of calendaring-specific operations such as doing free-busy time reports and expansion of recurring events.  With this functionality, a user may synchronize their own calendar to a CalDAV server, and share it among multiple devices or with other users.  The protocol also supports non-personal calendars, such as calendars for sites or organizations.


== See also ==
Exchange ActiveSync
Calendar
CardDAV
iCalendar
Scheduling OSID defines a software interface abstraction for calendaring protocols.
SyncML
vCalendar
WebDAV
JMAP


== References ==


== External links ==
CalConnect Document Registry
CalConnect, The Calendaring and Scheduling Consortium
WebDAV Resources
Open Calendar Sharing and Scheduling with CalDAV L. Dusseault, J. Whitehead, IEEE Internet Computing 9(2)
RFC 2616
RFC 3744
RFC 4791
RFC 4918
RFC 5545
RFC 5546

Links: Access control list, Apple Inc., Application layer, Calendar, CardDAV, Client (computing), Collaborative software, CommerceNet, Communication protocol, Exchange ActiveSync, HTTP, ICalendar, IETF, Internet Draft, Internet standard, JMAP, OSI model, Open standard, Oracle Corporation, Port (computer networking), RFC (identifier), Request for Comments, Scheduling OSID, Server (computing), SyncML, VCalendar, WebDAV

## Dolby TrueHD

Dolby TrueHD is a lossless, multi-channel audio codec developed by Dolby Laboratories for home video, used principally in Blu-ray Disc and compatible hardware. Dolby TrueHD, along with Dolby Digital Plus (E-AC-3) and Dolby AC-4, is one of the intended successors to the Dolby Digital (AC-3) lossy surround format. Dolby TrueHD competes with DTS's DTS-HD Master Audio (DTS-HD MA), another lossless surround sound codec. Dolby TrueHD was announced in 2005.
The Dolby TrueHD specification provides for up to 16 discrete audio channels, each with a sampling rate of up to 192 kHz and sample depth of up to 24 bits. Dolby's compression mechanism for TrueHD is Meridian Lossless Packing (MLP); prior to Dolby TrueHD, MLP was used for the DVD-Audio format, although the two formats' respective implementations of MLP are not mutually compatible. A Dolby TrueHD audio stream varies in bitrate, as does any other losslessly compressed audio format.
Like its predecessor, Dolby TrueHD's bitstream carries program metadata, or non-audio information that a decoder uses to modify its interpretation of the audio data. Dolby TrueHD metadata may include, for example, audio normalization or dynamic range compression. In addition, Dolby Atmos, a multi-dimensional surround format encoded using Dolby TrueHD, can embed more advanced metadata to spatially place sound objects in an Atmos-compatible speaker system.


== Blu-ray Disc ==
In the Blu-ray Disc specification, Dolby TrueHD tracks may carry up to 8 discrete audio channels (7.1 surround) of 24-bit audio at 96 kHz, or up to 6 channels (5.1 surround) at 192 kHz. The maximum bitrate of an audio stream including metadata is 18 Mbit/s (instantaneous, since it is variable bitrate), and a TrueHD frame is either 1/1200 seconds long (for 48000, 96000 or 192000 Hz) or 1/1102.5 seconds long (for 44100, 88200 or 176400 Hz). Any Blu-ray player or AV receiver that can decode TrueHD can also downmix a multi-channel TrueHD track into any smaller amount of channels for final playback (for example, a 7.1 track to a 5.1 output, or a 5.1 track to a stereo output) by merging discrete channels' signals (except the low-frequency effects channel, the ".1," in a stereo mixdown, which is discarded due to its sound not playing back well without a dedicated subwoofer). 
Dolby TrueHD is an optional codec, which means that Blu-ray hardware may decode it, but also may not (for example, inexpensive or early players, Blu-ray computer software, or pre–Blu-ray AV receivers). Consequently, all Blu-rays that include Dolby TrueHD audio also include a fail-safe track of Dolby Digital (AC-3), a mandatory codec. Unlike the competing DTS-HD Master Audio, which encodes its primary (optional) track in terms of differences from the companion mandatory track, a Dolby TrueHD-equipped Blu-ray's primary and companion tracks are redundant; the Dolby TrueHD bitstream has no data in common with the AC-3 bitstream. Similar to DTS-HD MA, however, Dolby TrueHD's dual tracks are opa

## Pulse-code modulation

Pulse-code modulation (PCM) is a method used to digitally represent analog signals. It is the standard form of digital audio in computers, compact discs, digital telephony and other digital audio applications. In a PCM stream, the amplitude of the analog signal is sampled at uniform intervals, and each sample is quantized to the nearest value within a range of digital steps. Claude Shannon, Bernard Oliver, and John Pierce were inducted into the National Inventors Hall of Fame for their PCM patent granted in 1952.
Linear pulse-code modulation (LPCM) is a specific type of PCM in which the quantization levels are linearly uniform. This is in contrast to PCM encodings in which quantization levels vary as a function of amplitude (as with the A-law algorithm or the μ-law algorithm). Though PCM is a more general term, it is often used to describe data encoded as LPCM.
A PCM stream has two basic properties that determine the stream's fidelity to the original analog signal: the sampling rate, which is the number of times per second that samples are taken; and the bit depth, which determines the number of possible digital values that can be used to represent each sample.


== History ==
Early electrical communications started to sample signals in order to multiplex samples from multiple telegraphy sources and to convey them over a single telegraph cable. The American inventor Moses G. Farmer conceived telegraph time-division multiplexing (TDM) as early as 1853. Electrical engineer W. M. Miner, in 1903, used an electro-mechanical commutator for time-division multiplexing multiple telegraph signals; he also applied this technology to telephony. He obtained intelligible speech from channels sampled at a rate above 3500–4300 Hz; lower rates proved unsatisfactory.
In 1920, the Bartlane cable picture transmission system used telegraph signaling of characters punched in paper tape to send samples of images quantized to 5 levels. In 1926, Paul M. Rainey of Western Electric patented a facsimile machine that transmitted its signal using 5-bit PCM, encoded by an opto-mechanical analog-to-digital converter. The machine did not go into production.
British engineer Alec Reeves, unaware of previous work, conceived the use of PCM for voice communication in 1937 while working for International Telephone and Telegraph in France. He described the theory and its advantages, but no practical application resulted. Reeves filed for a French patent in 1938, and his US patent was granted in 1943. By this time Reeves had started working at the Telecommunications Research Establishment.
The first transmission of speech by digital techniques, the SIGSALY encryption equipment, conveyed high-level Allied communications during World War II. In 1949, for the Canadian Navy's DATAR system, Ferranti Canada built a working PCM radio system that was able to transmit digitized radar data over long distances.
PCM in the late 1940s and early 1950s used a cathode-ray coding tube with a plate elec

## User interface

In the industrial design field of human–computer interaction, a user interface (UI) is the space where interactions between humans and machines occur. The goal of this interaction is to allow effective operation and control of the machine from the human end, while the machine simultaneously feeds back information that aids the operators' decision-making process. Examples of this broad concept of user interfaces include the interactive aspects of computer operating systems, hand tools, heavy machinery operator controls and process controls. The design considerations applicable when creating user interfaces are related to, or involve such disciplines as, ergonomics and psychology.
Generally, the goal of user interface design is to produce a user interface that makes it easy, efficient, and enjoyable (user-friendly) to operate a machine in the way which produces the desired result (i.e. maximum usability). This generally means that the operator needs to provide minimal input to achieve the desired output, and also that the machine minimizes undesired outputs to the user.
User interfaces are composed of one or more layers, including a human–machine interface (HMI) that typically interfaces machines with physical input hardware (such as keyboards, mice, or game pads) and output hardware (such as computer monitors, speakers, and printers). A device that implements an HMI is called a human interface device (HID). User interfaces that dispense with the physical movement of body parts as an intermediary step between the brain and the machine use no input or output devices except electrodes alone; they are called brain–computer interfaces (BCIs) or brain–machine interfaces (BMIs).
Other terms for human–machine interfaces are man–machine interface (MMI) and, when the machine in question is a computer, human–computer interface. Additional UI layers may interact with one or more human senses, including: tactile UI (touch), visual UI (sight), auditory UI (sound), olfactory UI (smell), equilibria UI (balance), and gustatory UI (taste).
Composite user interfaces (CUIs) are UIs that interact with two or more senses. The most common CUI is a graphical user interface (GUI), which is composed of a tactile UI and a visual UI capable of displaying graphics. When sound is added to a GUI, it becomes a multimedia user interface (MUI). There are three broad categories of CUI: standard, virtual and augmented. Standard CUI use standard human interface devices like keyboards, mice, and computer monitors. When the CUI blocks out the real world to create a virtual reality, the CUI is virtual and uses a virtual reality interface. When the CUI does not block out the real world and creates augmented reality, the CUI is augmented and uses an augmented reality interface. When a UI interacts with all human senses, it is called a qualia interface, named after the theory of qualia. CUI may also be classified by how many senses they interact with as either an X-sense virtual reality in

## Algebraic code-excited linear prediction

Algebraic code-excited linear prediction (ACELP) is a speech coding algorithm in which a limited set of pulses is distributed as excitation to a linear prediction filter. It is a linear predictive coding (LPC) algorithm that is based on the code-excited linear prediction (CELP) method and has an algebraic structure. ACELP was developed in 1989 by the researchers at the Université de Sherbrooke in Canada.
The ACELP method is widely employed in current speech coding standards such as AMR, EFR, AMR-WB (G.722.2), VMR-WB, EVRC, EVRC-B, SMV, TETRA, PCS 1900, MPEG-4 CELP and ITU-T G-series standards G.729, G.729.1 (first coding stage) and G.723.1. The ACELP algorithm is also used in the proprietary ACELP.net codec.  Audible Inc. use a modified version for their speaking books. It is also used in conference-calling software, speech compression tools and has become one of the 3GPP formats.
The ACELP patent expired in 2018 and is now royalty-free.


== Features ==
The main advantage of ACELP is that the algebraic codebook it uses can be made very large (> 50 bits) without running into storage (RAM/ROM) or complexity (CPU time) problems.


== Technology ==
The ACELP algorithm is based on that used in code-excited linear prediction (CELP), but ACELP codebooks have a specific algebraic structure imposed upon them.
A 16-bit algebraic codebook shall be used in the innovative codebook search, the aim of which is to find the best innovation and gain parameters. The innovation vector contains, at most, four non-zero pulses.
In ACELP, a block of N speech samples is synthesized by filtering an appropriate innovation sequence from a codebook, scaled by a gain factor g c, through two time-varying filters.
The long-term (pitch) synthesis filter is given by:

1B(z)=11−gpz−T
The short-term synthesis filter is given by: 

1A(z)=11+∑i=1Paiz−i


== References ==

Links: 3GPP, 842 (compression algorithm), A-law algorithm, AMR-WB, Adaptive Huffman coding, Adaptive Multi-Rate, Adaptive coding, Adaptive differential pulse-code modulation, Algebra, Arithmetic coding, Asymmetric numeral systems, Audible Inc., Audio codec, Average bitrate, Bit rate, Brotli, Burrows–Wheeler transform, Byte-pair encoding, Bzip2, CPU, Canada, Canonical Huffman code, Chain code, Chroma subsampling, Code-excited linear prediction, Coding tree unit, Color space, Companding, Compressed data structure, Compressed suffix array

## Apple Lossless Audio Codec

The Apple Lossless Audio Codec (ALAC, ), also known as Apple Lossless, or Apple Lossless Encoder (ALE), is an audio coding format, and its reference audio codec implementation, developed by Apple for lossless data compression of digital music. After initially keeping it proprietary from its inception in 2004, in late 2011 Apple made the codec available open source and royalty-free. Traditionally, Apple has referred to the codec as Apple Lossless, though more recently, ca. 2017, it has begun to use the abbreviated term ALAC when referring to the codec.
ALAC data is frequently stored within an MP4 container with the filename extension .m4a. This extension is also used by Apple for AAC (which is a lossy format) in an MP4 container (same container, different audio encoding). ALAC can also be used by the .CAF file type container, though this is much less common.


== Codec ==
ALAC supports up to 8 channels of audio at 16, 20, 24 and 32 bit depth with a maximum sample rate of 384 kHz.
ALAC also does not use any DRM scheme; but by the nature of the MP4 container, it is feasible that DRM could be applied to ALAC much in the same way it is applied to files in other QuickTime containers.
According to Apple, audio files compressed with its lossless codec will use up "about half the storage space" that the uncompressed data would require. Testers using a selection of music have found that compressed files are about 40% to 60% the size of the originals depending on the kind of music, which is similar to other lossless formats.
ALAC has been measured to require around four times as much CPU power to decode than FLAC does, with implications for battery life on limited-power devices. Still, the format has been recommended for older iPod devices based on claims of lower power usage.
Partly because of the use of an MP4 container, ALAC does not contain integrated error checking.
ALAC is not a variant of AAC (which is a lossy format), but rather an unrelated lossless format that uses linear prediction (similar to other lossless codecs).


== History ==
The data compression software for encoding into ALAC files, Apple Lossless Encoder, was introduced into the Mac OS X Core Audio framework on April 28, 2004, together with the QuickTime 6.5.1 update, thus making it available in iTunes since version 4.5 and above, and its replacement, the Music application. The codec is also used in the AirPort and AirPlay implementation.
David Hammerton and Serafina Brocious analyzed and reverse engineered the codec without any documents on the format. On March 5, 2005, Hammerton published a simple open source decoder written in the C programming language on the basis of the work.
The Apple Lossless Encoder (and decoder) were released as open source software under the Apache License version 2.0 on October 27, 2011.
On May 17, 2021, Apple announced that they would begin offering lossless audio in Apple Music in June 2021, with all lossless music being encoded using ALAC.


== Software =

## Asao (codec)

Asao (also known as Nellymoser audio codec) is a proprietary single-channel (mono) codec and compression format optimized for low-bitrate transmission of audio, developed by Nellymoser Inc.


== Technical details ==
Sound data is grouped into frames of 256 samples. Each frame is converted into the frequency domain and the most significant (highest-amplitude) frequencies are identified. A number of frequency bands are selected for encoding; the rest are discarded. The bitstream for each frame then encodes which frequency bands are in use and what their amplitudes are. This codec does not take into consideration actual sample rate, and has fixed ratio between input samples amount and output packet size (2 bits per input sample).


== Use in Flash technology ==
On March 4, 2002 Nellymoser Inc. announced that Macromedia licensed Nellymoser's Asao speech and audio compression software to be part of FlashMX and Macromedia Flash Player 6. (Macromedia is now Adobe Systems.) The Nellymoser Asao codec is an integral part of the Flash-plugin since Flash version 6, released in 2003. The codec is optimized for real-time and low-latency encoding of audio. Flash Player clients, when recording audio from a user's microphone, can use the Nellymoser Asao codec. (Flash Player 10 released in 2008 also supports the open source Speex codec.) The sampling rate of the audio capture can be controlled by the Flash programmer to increase and decrease encoding bitrate and quality. Encoding is done on the client host, and compressed data is then sent using Adobe's RTMP protocol to an RTMP server (Flash Media Server, Wowza Media Server).


== Use in other technology ==
At the time of the release of Flash Player 6 in 2003, there was no free or open source software for encoding and decoding Nellymoser audio. Nellymoser Inc. sold a decoder for thousands of US dollars.
In March 2006, Adobe Systems' people posted to Flash Server development newsgroup information about an on-coming new tool for FLV audio (including Nellymoser audio) conversion to MP3/WAV. In July 2006, they announced that they have not been able to release the FLV/MP3 converter due to restrictions in their license agreement with Nellymoser. They found that they could only distribute this tool to be used with licensed copies of Flash Media Server.
In 2007, a project called "nelly2pcm" was created. In 2008, this project was removed from Google Code in response to a complaint under the U.S. Digital Millennium Copyright Act. There were also some other attempts for creating free Nellymoser decoder. Some apparently use a "wrapper" to force the flash ocx to play audio faster (e.g. 1:4 ratio), which redirects and grabs the audio output (wave) and then encodes it to MP3. This method does not use a licensed Nellymoser codec.
In September 2007, a patch based on "nelly2pcm" was sent to open-source codec development mailinglist. In October 2007, a patch for decoding Nellymoser audio was added to reference decoder source. As of Dece

## Adaptive Transform Acoustic Coding

Adaptive Transform Acoustic Coding (ATRAC) is a family of proprietary audio compression algorithms developed by Sony. MiniDisc was the first commercial product to incorporate ATRAC, in 1992. ATRAC allowed a relatively small disc like MiniDisc to have the same running time as a CD while storing audio information with minimal perceptible loss in quality. Improvements to the codec in the form of ATRAC3, ATRAC3plus, and ATRAC Advanced Lossless followed in 1999, 2002, and 2006 respectively.
Files in ATRAC3 format originally had the .aa3 extension; however, in most cases, the files would be stored in an OpenMG Audio container using the extension .oma. Previously, files that were encrypted with OpenMG had the .omg extension, which was replaced by .oma starting in SonicStage v2.1. Encryption is no longer compulsory as of v3.2.
Other MiniDisc manufacturers such as Sharp and Panasonic also implemented their own versions of the ATRAC codec.


== History ==
ATRAC was developed for Sony's MiniDisc format. ATRAC was updated with version 2, then version 3, version 4, version 4.5, and Type R and Type S.
The first major update was ATRAC3 (not to be confused with version 3 of original ATRAC) in 1999. ATRAC3 was used on MiniDisc as well as the Network Walkman and Vaio Music Clip. ATRAC3plus was launched in 2003 for Hi-MD, but was also compatible with some PlayStation, VAIO and Xplod devices.
On 31 March 2008 Sony all but dropped the ATRAC-related codecs in the United States and Europe, and in their SonicStage powered Connect Music Store (Sony's equivalent of iTunes and iTunes Music Store). This was partly due to low adoption of the format, with a source claiming that 90% of European Walkman users did not use ATRAC. Walkman digital players outside Japan no longer worked with ATRAC after September 2007.
Until 1 October 2012, ATRAC was the only codec available to download music from mora until they transitioned to a DRM free model and began offering FLAC files the next year.
ATRAC9 was designed for PlayStation audio and debuted with the PlayStation Vita.
As of VLC Media Player version 3.0.24, ATRAC decoding has been added.


== Bitrate quality ==
ATRAC's 292 kbit/s bitrate used on the original MiniDiscs was designed to be near to CD audio quality. Years later ATRAC was improved over earlier versions at similar bitrates. For comparison, CDs are encoded at 1411.2 kbit/s, and lossless encoders can encode most CDs below 1000 kbit/s, with further bitrate reduction for easier-to-encode content such as voice.


== Performance ==
ATRAC algorithms were developed in close cooperation with LSI integrated circuit development engineers within Sony in order to deliver a product that could encode at high speeds and with minimal power consumption. This contrasts with other codecs developed on computers without regard for the constraints of portable hardware. This is reflected in the design of the ATRAC codecs, which emphasize processing smaller groups of samples at a time to save mem

## CELT

Constrained Energy Lapped Transform (CELT) is an open, royalty-free lossy audio compression format and a free software codec with especially low algorithmic delay for use in low-latency audio communication. The algorithms are openly documented and may be used free of software patent restrictions. Development of the format was maintained by the Xiph.Org Foundation (as part of the Ogg codec family) and later coordinated by the Opus working group of the Internet Engineering Task Force (IETF).
CELT was meant to bridge the gap between Vorbis and Speex for applications where both high quality audio and low delay are desired. It is suitable for both speech and music. It borrows ideas from the CELP algorithm, but avoids some of its limitations by operating in the frequency domain exclusively.
The original stand-alone CELT has been merged into Opus.
Therefore, CELT as stand-alone format is now abandoned and obsolete. Development is going on only for its hybridised form as a layer of Opus, integrated with SILK.
This article covers the historic, stand-alone format; for the integrated form and its evolution since the integration into Opus see the article on Opus.


== Properties ==
CELT's central feature is low algorithmic delay. It allows for latencies of typically 3 to 9 ms but is configurable to below 2 ms at the price of more bitrate to reach a similar audio quality. CELT supports mono and stereo audio and is applicable to both speech and music. It can use a sampling rate from 32 kHz to 48 kHz and above and an adaptive bitrate from 24 kbit/s to 128 kbit/s per channel and above.
There are no known intellectual property issues pertaining to the CELT algorithm, and its reference implementation is published under a permissive open-source license (the 2-clause BSD).
Like Vorbis, CELT is a fullband (entire human hearing range) general-purpose codec, i.e. not specialized for special types of audio signals and therefore different from its sibling project Speex. The format enables for transparent results at high bitrates, as well as very decent quality at lower bitrates. All in all, the compression capabilities are said to be significantly superior to those of MP3, and as another useful feature for realtime applications like telephony, CELT's audio quality at lower bitrates are even on par with HE-AACv1, thanks to the band folding. In comparative double-blind listening tests it proved to be noticeably superior to HE-AACv1 at ~64 kbit/s.
It has a comparably low computational complexity that resembles that of the low-delay variant of AAC (AAC-LD) and stays significantly below the complexity of Vorbis.
It enables for constant and variable bitrate. If the signal disappears into the noise floor in speech pauses and similar cases, the transmission can be limited to signal the output of comfort noise to the decoder. Most settings of the naturally streaming-enabled format can be changed on the fly without interrupting transmission.
The format is robust to transmission er

## Codec 2

Codec 2 is a low-bitrate speech audio codec (speech coding) that is patent free and open source. Codec 2 compresses speech using sinusoidal coding, a method specialized for human speech. Bit rates of 3200 to 450 bit/s have been successfully created. Codec 2 was designed to be used for amateur radio and other high compression voice applications.


== Overview ==
The codec was developed by David Grant Rowe, with support and cooperation of other researchers (e.g., Jean-Marc Valin from Opus).
Codec 2 consists of 3200, 2400, 1600, 1400, 1300, 1200, 700 and 450 bit/s codec modes. It outperforms most other low-bitrate speech codecs. For example, it uses half the bandwidth of Advanced Multi-Band Excitation to encode speech with similar quality. The speech codec uses 16-bit PCM sampled audio, and outputs packed digital bytes. When sent packed digital bytes, it outputs PCM sampled audio. The audio sample rate is fixed at 8 kHz.
The reference implementation is open source and is freely available in a GitHub repository. The source code is released under the terms of version 2.1 of the GNU Lesser General Public License (LGPL). It is programmed in C and current source code requires floating-point arithmetic, although the algorithm itself does not require this. The reference software package also includes a frequency-division multiplex digital voice software modem and a graphical user interface based on WxWidgets. The software is developed on Linux and a port for Microsoft Windows created with Cygwin is offered in addition to an Apple MacOS version.
The codec has been presented in various conferences and has received the 2012 ARRL Technical Innovation Award, and the Linux Australia Conference's Best Presentation Award.


== Technology ==
Internally, parametric audio coding algorithms operate on 10 ms PCM frames using a model of the human voice. Each of these audio segments is declared voiced (vowel) or unvoiced (consonant).
Codec 2 uses sinusoidal coding to model speech, which is closely related to that of multi-band excitation codecs. Sinusoidal coding is based on regularities (periodicity) in the pattern of overtone frequencies and layers harmonic sinusoids. Spoken audio is recreated by modelling speech as a sum of harmonically related sine waves with independent amplitudes called line spectral pairs, or LSP, on top of a determined fundamental frequency of the speaker's voice (pitch). The (quantised) pitch and the amplitude (energy) of the harmonics are encoded, and with the LSP's are exchanged across a channel in a digital format. The LSP coefficients represent the Linear Predictive Coding (LPC) model in the frequency domain, and lend themselves to a robust and efficient quantisation of the LPC parameters.
The digital bytes are in a bit-field format that have been packed together into bytes. These bit fields are also optionally gray coded before being grouped together. The gray coding may be useful if sending raw, but normally an application will just burst 

Links: .m2ts, 3GPP, 3GP and 3G2, 7-Zip, A-law algorithm, AAC-LD, ALZip, AMV video format, APNG, ARC (file format), ARJ, AV1, AV2, AVIF, Adaptive Multi-Rate Wideband, Adaptive Multi-Rate audio codec, Adaptive Transform Acoustic Coding, Adaptive differential pulse-code modulation, Advanced Audio Coding, Advanced Multi-Band Excitation, Advanced Systems Format, Advanced Video Coding, Algebraic code-excited linear prediction, Alliance for Open Media, Amateur radio, Amateur radio operator, American Radio Relay League, Apple Lossless Audio Codec, Apple ProRes, Apple Video

## Internet Speech Audio Codec

internet Speech Audio Codec (iSAC) is a wideband speech codec, developed by Global IP Solutions (GIPS) (acquired by Google Inc in 2011). It is suitable for VoIP applications and streaming audio. The encoded blocks have to be encapsulated in a suitable protocol for transport, e.g. RTP.
It is one of the codecs used by AIM Triton, the Gizmo5, QQ, and Google Talk. It was formerly a proprietary codec licensed by Global IP Solutions. As of June 2011, it is part of open source WebRTC project, which includes a royalty-free license for iSAC when using the WebRTC codebase.


== Parameters and features ==
Sampling frequency of 16 kHz (wideband) or 32 kHz (superwideband)
Adaptive and variable bit rate of 10 kbit/s to 32 kbit/s (wideband) or 10 kbit/s to 52 kbit/s (superwideband)
Adaptive packet size 30 to 60 ms
Complexity comparable to G.722.2 at comparable bit-rates
Algorithmic delay of frame size plus 3 ms


== See also ==
iLBC
Opus (audio codec)
SILK
G.722
Speex
List of codecs


== References ==


== External links ==
WebRTC codecs - GIT- source code for iSAC and other codecs

## Lyra (codec)

Lyra is a lossy audio codec developed by Google that is designed for compressing speech at very low bitrates. Unlike most other audio formats, it compresses data using a machine learning-based algorithm.


== Features ==
The Lyra codec is designed to transmit speech in real-time when bandwidth is severely restricted, such as over slow or unreliable network connections. It runs at fixed bitrates of 3.2, 6, and 9 kbit/s and it is intended to provide better quality than codecs that use traditional waveform-based algorithms at similar bitrates. Instead, compression is achieved via a machine learning algorithm that encodes the input with feature extraction, and then reconstructs an approximation of the original using a generative model. This model was trained on thousands of hours of speech recorded in over 70 languages to function with various speakers. Because generative models are more computationally complex than traditional codecs, a simple model that processes different frequency ranges in parallel is used to obtain acceptable performance. Lyra imposes 20 ms of latency due to its frame size. Google's reference implementation is available for Android and Linux.


=== Quality ===
Lyra's initial version performed significantly better than traditional codecs at similar bitrates. Ian Buckley at MakeUseOf said, "It succeeds in creating almost eerie levels of audio reproduction with bitrates as low as 3 kbps." Google claims that it reproduces natural-sounding speech, and that Lyra at 3 kbit/s beats Opus at 8 kbit/s. Tsahi Levent-Levi writes that Satin, Microsoft's AI-based codec, outperforms it at higher bitrates.


== History ==
In December 2017, Google researchers published a preprint paper on replacing the Codec 2 decoder with a WaveNet neural network. They found that a neural network is able to extrapolate features of the voice not described in the Codec 2 bitstream and give better audio quality, and that the use of conventional features makes the neural network calculation simpler compared to a purely waveform-based network. Lyra version 1 would reuse this overall framework of feature extraction, quantization, and neural synthesis.
Lyra was first announced in February 2021, and in April, Google released the source code of their reference implementation. The initial version had a fixed bitrate of 3 kbit/s and around 90 ms latency. The encoder calculates a log mel spectrogram and performs vector quantization to store the spectrogram in a data stream. The decoder is a WaveNet neural network that takes the spectrogram and reconstructs the input audio.
A second version (v2/1.2.0), released in September 2022, improved sound quality, latency, and performance, and permitted multiple bitrates. V2 uses a "SoundStream" structure where both the encoder and decoder are neural networks, a kind of autoencoder. A residual vector quantizer is used to turn the feature values into transferrable data.


== Support ==


=== Implementations ===
Google's implementation 

## Musepack

Musepack or MPC is an open source lossy audio codec, specifically optimized for transparent compression of stereo audio at bitrates of 160–180 (manual set allows bitrates up to 320) kbit/s. It was formerly known as MPEGplus, MPEG+ or MP+.
Development of MPC was initiated in 1997 by Andree Buschmann and later assumed by Frank Klemm, and as of 2004 is maintained by the Musepack Development Team (MDT) with assistance from Buschmann and Klemm. Encoders and decoders are available for Linux, macOS, and Windows; and plugins for several third-party media players are available from the Musepack website, licensed under the GNU Lesser General Public License (LGPL) or BSD licenses, and an extensive list of programs supporting the format.


== Technical details ==
Musepack was developed using the MP2 codec as a starting point, but many features have since been added, including:

subband selectable M/S encoding (as in AAC)
Huffman coding (as in MP3 and AAC, but more efficient). Since SV8 the bitstream is compressed by highly optimized canonical huffman tables that yields 2% smaller files and faster decoding
noise substitution techniques (as in ATSC A-52 and MPEG-4 AAC V2)
pure variable bitrate between 0 and 1300 kbit/s (when needed)
The psychoacoustic model of MPC is based on MPEG ISO model 2, but is extended by CVD (clear voice detection). The quantization algorithm of the MPC encoder performs spectral shaping of the noise, called adaptive noise shaping (ANS), in order to overcome the low frequency resolution of the polyphase quadrature filter bands.
MPC uses the APEv2 tag metadata container.
Musepack is mainly optimized for transparent encoding at the "--standard" preset (175-185 kbit/s). Very few optimizations have been made at lower bitrates (like 128 kbit/s). Nevertheless, various listening tests have been conducted in which Musepack has performed well at both lower and higher bitrates.


== Features ==
Container-independent format. An SV8 MPC is a container file for a Musepack stream. Raw stream encoding is possible.
Packetized stream allows muxing into audio and video containers (e.g. MKA/MKV, NUT).
Sample-accurate, fast seeking independent of file length.
Sample-accurate cutting. Application included in download package (mpccut) allows losslessly cutting stream segments based on selected start/end samples.
Chapters. Chapter editor (mpcchap) included, for embedding chapters into MPC files.
No internal clipping.
Streamable.


== Test results ==

Despite being optimized for 100% transparency at moderately high bitrates, MPC has also scored highly on many 128 kbit/s tests. In May 2004, a series of double-blind listening tests (as reported on Slashdot) suggested that Musepack and Ogg Vorbis (which was the 1.1 "aoTuV" fork at the time) were the two best available codecs for high-quality audio compression at bitrates around 128 kbit/s, beating MP3, AAC, WMA, and ATRAC.
Listening tests of MPC:

2005 – 180 kbit/s blind listening comparison between AAC, MP3, Mus

## OptimFROG

OptimFROG is a proprietary, lossless audio codec developed by Florin Ghido. OptimFROG is optimized for high compression (small file sizes) at the expense of encoding and decoding speed, and consistently measures among the highest compressing lossless codecs. OptimFROG comes with three compressors: a lossless codec for integer LPCM format in WAV files, one for IEEE 754 floating-point WAV files, and third codec called DualStream.
OptimFROG DualStream is lossy, but fills the gap between perceptual coding and lossless coding by producing a correction file. In combination with the main, lossy-encoded file, the correction file provides for lossless decoding. The lossless decoding is computationally intense and cannot be done in real time on contemporary hardware. The rival audio codecs WavPack, MPEG-4 SLS, and DTS-HD Master Audio also offer correction file generation.
The OptimFROG file formats use APEv2 tags to store the metadata.  ID3 is also possible.


== References ==


== External links ==
Official website 
OptimFROG at Hydrogenaudio Wiki.
OptimFROG at the Multimedia Wiki.

## Qualcomm code-excited linear prediction

Qualcomm code-excited linear prediction (QCELP), also known as Qualcomm PureVoice, is a speech codec developed in 1994 by Qualcomm to increase the speech quality of the IS-96A codec earlier used in CDMA networks. It was later replaced with EVRC to achieve better speech quality with fewer bits. The two versions, QCELP8 and QCELP13, operate at 8 and 13 kilobits per second (Kbit/s) respectively.
In CDMA systems, a QCELP vocoder converts a sound signal into a signal transmissible within a circuit. In wired systems, voice signals are generally sampled at 8 kHz (that is, 8,000 sample values per second) and then encoded by 8-bit quantization for each sample value. Such a system transmits at 64 kbit/s, an expensive rate in a wireless system. A QCELP vocoder with variable rates can reduce the rate enough to fit a wireless system by coding the information more efficiently. In particular, it can change its own coding rates based on the speaker's volume or pitch; a louder or higher-pitched voice requires a higher rate.


== References ==
https://web.archive.org/web/20130129041829/http://www.rfdh.com/ez/system/db/lib_jnl/upload/2489/[CSD9904]_QCELP_Vocoders_in_CDMA_Systems_Design.pdf
Archived PureVoice encoder and player downloads

## Master Quality Authenticated

Master Quality Authenticated (MQA) is a proprietary system for delivering high-quality digital audio. The system includes audio signal processing, lossy audio compression and authentication. MQA requires licensing fees to use. The system was launched in 2014 by Meridian Audio, and is owned by Lenbrook since autumn 2023.
The MQA system is a three-part process applied to digital audio music recordings comprising:

modifying and controlling the end-to-end digital filter response;
preparing the audio for transfer to a smartphone or audio device using a lossy audio compression format with authentication; and
decompressing the recording for playback.
There has been controversy regarding several aspects of MQA. These aspects include but are not limited to whether the audio signal processing improves or degrades the sound quality, whether the lossy audio compression degrades the sound quality, the utility of the authentication function, and the effect of licensing fees on music recording and playback businesses.


== History ==
The press launch of MQA was held in December 2014 in London, followed by the company hosting a demonstration room at the Consumer Electronics Show in Las Vegas in January 2015. The initial hardware manufacturers which offered MQA decoding were Pioneer, Onkyo, and Mytek. In May 2016, Warner Music Group signed a long-term licensing deal with MQA.
The RIAA announced in May 2016 that MPEG-4 SLS and MQA were eligible to use the Hi-Res MUSIC logo on their products; the latter despite the logo being intended for lossless audio recordings. By 2017, music distribution companies Warner Music Group, Universal Music Group, Sony Music and Merlin Network had agreed to make some of their recordings in MQA format. Xiami Music began offering MQA streaming via its SVIP pricing tier in July 2019; however, the music service was discontinued in February 2021.
In March 2018, an MQA Live encoder box was released, which is intended for live music concerts to be streamed using the MQA compression algorithm.
In April 2021, internet radio station Radio Paradise began offering MQA on its channels.
In May 2021, the Apple Music streaming service announced a Lossless Audio pricing tier, which was described as a "death knell" for MQA.
In September 2022, online mastering service Masterchannel added MQA encoding to its suite of tools. The automated mastering is based on machine learning, and the MQA encoding process is applied after mastering. In the same month, Alpine Alps became the first aftermarket car audio company with full TIDAL integration. Head units are capable of MQA Core decoding when playing TIDAL Masters.

On November 9, 2022, MQA announced a new product called MQair, which is a hi-res wireless audio codec. Coinciding with the announcement, the Japan Audio Society (JAS) also released a statement certifying MQair with the "Hi-Res AUDIO WIRELESS" logo. MQair is the fourth codec to receive this, alongside LC3plus, LHDC and LDAC. MQAir is also known by t

Links: .m2ts, 3GPP, 3GP and 3G2, A-law algorithm, AAC-LD, ADPCM, AIX Records, AMV video format, APNG, AV1, AV2, AVIF, Adaptive Multi-Rate Wideband, Adaptive Multi-Rate audio codec, Adaptive Transform Acoustic Coding, Adaptive differential pulse-code modulation, Administration (law), Advanced Audio Coding, Advanced Systems Format, Advanced Video Coding, Algebraic code-excited linear prediction, Alliance for Open Media, Analog-to-digital converter, Apodization filter, Apple Lossless, Apple Lossless Audio Codec, Apple Music, Apple ProRes, Apple Video, AptX

## AptX

aptX (apt stands for audio processing technology) is a family of proprietary audio codec compression algorithms owned by Qualcomm, with a heavy emphasis on wireless audio applications.


== History ==
The original compression algorithm was developed in the 1980s by Dr. Stephen Smyth as part of his Ph.D. research at Queen's University Belfast School of Electronics, Electrical Engineering and Computer Science. Its design is based on time domain ADPCM principles without psychoacoustic auditory masking techniques.
The algorithm was then commercialized under the name aptX and first introduced to the commercial market as a semiconductor product, a custom programmed DSP integrated circuit with part name APTX100ED, which was initially adopted by broadcast automation equipment manufacturers who required a means to store CD-quality audio on a computer hard disk drive for automatic playout during a radio show, for example, hence replacing the task of the disc jockey.
The company was bought by Solid State Logic ca. 1988, and became part of Carlton Communications plc. in 1989. In the early 1990s, APT's codecs were used to transfer audio via ISDN lines by companies such as Disney to check dubbing done in Europe. On 23 December 1999, Carlton Communications sold Solid State Logic to 3i. Then in 2005, Solid State Logic sold APT in a management buyout. On 1 March 2005 APT Licensing Ltd. was incorporated in Belfast (until 18 December 2008 named Audio Processing Technology Holdings Limited).
The range of aptX algorithms for real-time audio data compression expanded with intellectual property becoming available in the form of software, firmware and programmable hardware for professional audio, television and radio broadcast, and consumer electronics, especially applications in wireless audio, low latency wireless audio for gaming and video, and audio over IP. In addition, the aptX codec was introduced as an alternative to SBC, the sub-band coding scheme for lossy stereo/mono audio streaming mandated by the Bluetooth SIG for the Advanced Audio Distribution Profile (A2DP) of Bluetooth, the short-range wireless personal area network standard. aptX is supported in high-performance Bluetooth peripherals.
Today, standard aptX and Enhanced aptX (E-aptX) are used in both ISDN and IP audio codec hardware from numerous broadcast equipment makers. An addition to the aptX family in the form of aptX Live, offering up to 8:1 compression, was introduced in 2007; and aptX HD, a lossy, but scalable, adaptive, "near-lossless" quality audio codec was announced in April 2009.
The company split in 2009; the broadcast hardware business was acquired by Audemat and became part of what is now WorldCast Systems, and the licensing business became APT Licensing and was acquired by CSR plc in 2010. aptX was previously styled apt-X until acquired by CSR in 2010. CSR was subsequently acquired by Qualcomm in August 2015.


== Variants ==


=== aptX ===
The aptX audio codec is used for consumer and 

Links: .m2ts, 3GPP, 3GP and 3G2, 3i, A-law algorithm, A2DP, AAC-LD, AMV video format, APNG, AV1, AV2, AVIF, Adaptive DPCM, Adaptive Multi-Rate Wideband, Adaptive Multi-Rate audio codec, Adaptive Transform Acoustic Coding, Adaptive differential pulse-code modulation, Advanced Audio Coding, Advanced Systems Format, Advanced Video Coding, Algebraic code-excited linear prediction, Alliance for Open Media, Android Open Source Project, Apple Lossless Audio Codec, Apple ProRes, Apple Video, Archive.today, Arithmetic coding, Asao (codec), Au file format

## LHDC (codec)

Low Latency High-Definition Audio Codec (LHDC) is an audio codec technology developed by Savitech. LHDC allows high-resolution audio streaming over Bluetooth. It is a high-quality Bluetooth codec based on the A2DP Bluetooth protocol and allows a bit-rate of up to 1000 kbps compared to SBC's bit rate of 345 kbps.
LHDC is an alternative to Bluetooth SIG's SBC and LC3 codecs. Its main competitors are Qualcomm's aptX HD/aptX Adaptive, Huawei 
's L2HC and Sony's LDAC codec.
Starting from Android 10, enumeration constant symbols for LHDC and LLAC are part of the Android Open Source Project, enabling every OEM to integrate this standard into their own Android devices freely. Older versions of Android require LHDC/LLAC enumeration constant symbols to be implemented by the smartphone manufacturers or Android app. Android apps with this type of LHDC support include Savitech's Hi-Res BT Player, FiiO Music, HIFIMAN Music and DA&T Audio. Android 17 added native support for LHDC v5.


== LHDC ==
LHDC supports bitrates of 160–1000 kbps, bit-depth of up to 24 bit and sample rate of up to 192 kHz.
The first smartphone to support LHDC was the Huawei Mate 10.
On 17 September 2019, the Japan Audio Society (JAS) certified LHDC with their Hi-Res Audio Wireless certification. As of June 2024, the codecs certified by the JAS to bear the Hi-Res Audio Wireless logo are LHDC, LDAC, SCL6, LC3plus, SHDC, and aptX Adaptive.


== LLAC ==
Low Latency Audio Codec (LLAC) is also called LHDC LL. It is based on the high definition wireless audio technology from LHDC, but designed for low latency and features an auto-detect gaming mode. Savitech claims LLAC has end-to-end latency of around ~30 ms. LLAC supports bitrates of 400/600 kbit/s, bit-depth of up to 24 bit and sample rate of up to 48 kHz. LLAC has no hardware requirement for the transmitter.
The first smartphone to support LLAC was the Huawei P30.


== LHDC versioning ==
LHDC codec have separated in multiples' versions, each version uses a "v" suffix to indicate it version, LHDC's latest version is LHDCv5, this version has included support to 1MB/s max transmission rate, and brings first support to 24/192khz Hi-Res quality.


== Hi-Res Wireless Audio (HWA) Union ==
On 2 September 2018 the Hi-Res Wireless Audio (HWA) Union was formed to promote LHDC adoption. Also known as the HWA Alliance. The HWA Union Board of Directors includes:

Other HWA Union members include:


== HWA Certification ==
On March 27, 2018, Huawei and Savitech announced the Hi-Res Wireless Audio (HWA) Certification. Platinum HWA Certification requires frequency response over 40 kHz, THD+N<-90 dB, SNR>110 dB, and playback of at least 24-bit/96 kHz. Gold HWA Certification requires frequency response over 20 kHz, THD+N<-80 dB, SNR>100 dB, and playback of at least 24-bit/48 kHz.


== See also ==
List of codecs
Lossy data compression


== References ==


== External links ==
Official website

Links: AKM Semiconductor, Inc., Ams AG, Android 10, Android Open Source Project, AptX Adaptive, AptX HD, Astell & Kern, Audio-Technica, Audio codec, Bluetooth, Bluetooth SIG, Cirrus Logic, Edifier, FiiO Electronics Technology, Fostex, Hi-Res, HiFiMAN Electronics, High-resolution audio, Huawei, Huawei Mate 10, Huawei P30, LC3 (codec), LC3plus, LDAC (codec), List of codecs, Lossy data compression, Onkyo, Pioneer Corporation, SBC (codec), SCL6

## Wayback Machine

The Wayback Machine is a digital archive of the World Wide Web founded by the Internet Archive, an American nonprofit organization based in San Francisco, California. Launched for public access on October 25, 2001, the service allows users to go "back in time" to see how its catalogued websites looked in the past.
Founders Brewster Kahle and Bruce Gilliat developed the Wayback Machine to provide "universal access to all knowledge" by preserving archived copies of defunct web pages. The name is a reference to the fictional time-traveling device of the same name from the animated cartoon The Adventures of Rocky and Bullwinkle and Friends, which ran from 1959 to 1964. In a segment of the cartoon titled "Peabody's Improbable History", the characters Mr. Peabody and Sherman use the "Wayback Machine" to travel back in time to witness and participate in famous historical events.
The Wayback Machine's earliest archives go back at least to 1995; by the end of 2009, more than 38.2 billion web pages had been saved. As of October 2025, the Wayback Machine has archived more than 1 trillion web pages and well over 99 petabytes of data.


== History ==
The Internet Archive has been archiving cached web pages since at least 1995. The earliest known page (a landing page for the BBC) was archived by the Wayback Machine on March 1, 1995.
Internet Archive founders Brewster Kahle and Bruce Gilliat launched the Wayback Machine in San Francisco, California, in October 2001, primarily to address the problem of web content vanishing whenever it gets changed or when a website is shut down. The service enables users to see archived versions of web pages across time, which the archive calls a "three-dimensional index". Kahle and Gilliat created the machine hoping to archive the entire Internet and provide "universal access to all knowledge".
From 1996 to 2001, the information was kept on digital tape, with Kahle occasionally allowing researchers and scientists to tap into the "clunky" database. When the archive reached its fifth anniversary in 2001, it was unveiled and opened to the public in a ceremony at the University of California, Berkeley. By the time the Wayback Machine launched, it already contained over 10 billion archived pages. The data is stored on the Internet Archive's large cluster of Linux nodes. It revisits and archives new versions of websites on occasion (see technical details below). Sites can also be captured manually by entering a website's URL into the search box, provided that the website allows the Wayback Machine to "crawl" it and save the data.
The Internet Archive migrated its customized storage architecture to Sun Open Storage in 2009, and hosts a new data centre in a Sun Modular Datacenter on Sun Microsystems' California campus.
A new, improved version of the Wayback Machine, with an updated interface and a fresher index of archived content, was made available for public testing in 2011. In this upgrade, captures appear in a calendar layout wit

Links: Wayback Machine (Peabody's Improbable History), Internet as a source of prior art, Scientology and the Internet, Anna's Archive, Archive.today, Heritrix, Library Genesis, Link rot, Time capsule, Z-Library, 501(c)(3) organization, AI, Ad server, Alexa Internet, Alfred P. Sloan Foundation, Alison Macrina, Archive Team, Arctic World Archive, Ars Technica, BBC, Bibliotheca Alexandrina, Billion, Biodiversity Heritage Library, Breach of contract, Brewster Kahle, Bruce Gilliat, CSS, Cache (computing), CanLII, Canadian Libraries (collection)


# Wave 2 — rendering/color/vision/wifi (2026-11-29)

## Rendering (computer graphics)

Rendering is the process of generating an image from input data such as 3D models. The word "rendering" (in one of its senses) originally meant the task performed by an artist when depicting a real or imaginary thing (the finished artwork is also called a "rendering"). Today, to "render" commonly means to use a computer to generate an image from a precise specification, often created by an artist (or multiple artists) via interactive 3D modeling software. Types of images rendered include both still images and frames for films and video games.
In a computer graphics context, in standard usage, the word "rendering" by itself means rendering 3D scenes, but it is sometimes used with a broader meaning. A modifier such as "2D" or "3D" is used when there is potential ambiguity (e.g. 3D rendering).
A software application or component that performs rendering is called a rendering engine, render engine, rendering system, graphics engine, or simply a renderer.
A distinction is made between real-time rendering, in which images are generated and displayed immediately (ideally fast enough to give the impression of motion or animation), and offline rendering (sometimes called pre-rendering) in which images or film frames, are generated for later viewing. Offline rendering can use a slower and higher-quality renderer. Interactive applications such as games must primarily use real-time rendering, although they may incorporate pre-rendered content.
Rendering produces images of scenes or objects defined using coordinates in 3D space, seen from a particular viewpoint. It uses knowledge and ideas from optics, the study of visual perception, mathematics, and software engineering, and it has applications such as video games, simulators, visual effects for films and television, design visualization, and medical diagnosis. Realistic rendering requires modeling the propagation of light in an environment, e.g. by applying the rendering equation.
Real-time rendering uses high-performance rasterization algorithms that process a list of shapes and determine which pixels are covered by each shape. When more realism is required (e.g. for architectural visualization or visual effects) slower pixel-by-pixel algorithms such as ray tracing are used instead. (Ray tracing can also be used selectively during rasterized rendering to improve the realism of lighting and reflections.) A type of ray tracing called path tracing is currently the most common technique for photorealistic rendering. Path tracing is also popular for generating high-quality non-photorealistic images, such as frames for 3D animated films. Both rasterization and ray tracing can be sped up ("accelerated") by specially designed microprocessors called GPUs.
Rasterization algorithms are also used to produce images containing only 2D shapes such as polygons and text. This type of rendering is sometimes called 2D rendering, and its applications include digital illustration, graphic design, 2D animation, desktop publishin

Links: Renders (surname), Text-to-image model, Browser engine, Rasterization, Ray tracing (graphics), Path tracing, Vector graphics, Compositing, Ray casting, Radiosity (computer graphics), Graphics processing unit, 3D rendering, 2.5D, 2D computer graphics, 3D computer graphics, 3D model, 3D modeling, 3D projection, A-buffer, ACM Computing Classification System, API, Aaron Koblin, Absorption cross section, Ade Olufeko, Adolphe Quetelet

## Lists of colors

The following are lists of colors;

List of colors: A–F
List of colors: G–M
List of colors: N–Z
List of colors (alphabetical)
List of colors by shade
List of color palettes
List of Crayola crayon colors
List of RAL colours
List of X11 color names


== See also ==
Index of color-related articles
List of dyes
Web colors

Links: Shades of red, Shades of yellow, Shades of green, Shades of cyan, Shades of blue, Shades of magenta, Shades of orange, Shades of chartreuse, Spring green, Shades of azure, Shades of violet, Shades of rose, Shades of brown, Shades of purple, Shades of pink, Shades of white, Shades of gray, Shades of black, Achromatopsia, Additive color, Afterimage, Analogous colors, Animal coloration, Black, Black-and-white dualism

## Color

Color (or colour in Commonwealth English) is the visual perception produced by the activation of the different types of cone cells in the eye caused by light. Though color is not an inherent property of matter, color perception is related to an object's light absorption, emission, reflection and transmission. For most humans, visible wavelengths of light are the ones perceived in the visible light spectrum, with three types of cone cells (trichromacy). Other animals may have a different number of cone cell types or have eyes sensitive to different wavelengths, such as bees that can distinguish ultraviolet, and thus have a different color sensitivity range. Animal perception of color originates from different light wavelength or spectral sensitivity in cone cell types, which is then processed by the brain.
Colors have perceived properties such as hue, colorfulness, and lightness. Colors can also be additively mixed (mixing light) or subtractively mixed (mixing pigments). If one color is mixed in the right proportions, because of metamerism, they may look the same as another stimulus with a different reflection or emission spectrum. For convenience, colors can be organized in a color space, which when being abstracted as a mathematical color model can assign each region of color with a corresponding set of numbers. Thus, color spaces are an essential tool for color reproduction in print, photography, computer monitors, and television. Some of the most well-known color models and color spaces are RGB, CMYK, HSL/HSV, CIE Lab, and YCbCr/YUV.
Because the perception of color is an important aspect of human life, different colors have been associated with emotions, activity, and nationality. Names of color regions in different cultures can have different, sometimes overlapping areas. In visual arts, color theory is used to govern the use of colors in an aesthetically pleasing and harmonious way. The theory of color includes the color complements; color balance; and classification of primary colors, secondary colors, and tertiary colors. The study of colors in general is called color science.


== Physical properties ==

Electromagnetic radiation is characterized by its wavelength (or frequency) and its intensity. When the wavelength is within the visible spectrum (the range of wavelengths humans can perceive, approximately from 390 nm to 700 nm), it is known as "visible light".
Most light sources emit light at many different wavelengths; a source's spectrum is a distribution giving its intensity at each wavelength. Although the spectrum of light arriving at the eye from a given direction determines the color sensation in that direction, there are many more possible spectral combinations than color sensations. In fact, one may formally define a color as a class of spectra that give rise to the same color sensation, although such classes would vary widely among different animal species, and to a lesser extent among individuals within the same species. In e

Links: Shades of red, Shades of yellow, Shades of green, Shades of cyan, Shades of blue, Shades of magenta, Shades of orange, Shades of chartreuse, Spring green, Shades of azure, Shades of violet, Shades of rose, Shades of brown, Shades of purple, Shades of pink, Shades of white, Shades of gray, Shades of black, Color (disambiguation), Colorful (disambiguation), Color reproduction, Color term, Color theory, Spectral color, Color vision

## ICC profile

In color management, an ICC profile is a set of data that characterizes a color input or output device, or a color space, according to standards promulgated by the International Color Consortium (ICC). Profiles describe the color attributes of a particular device or viewing requirement by defining a mapping between the device source or target color space and a profile connection space (PCS). This PCS is either CIELAB (L*a*b*) or CIEXYZ. Mappings may be specified using tables, to which interpolation is applied, or through a series of parameters for transformations.
Every device that captures or displays color can be profiled. Some manufacturers provide profiles for their products, and there are several products that allow an end-user to generate their own color profiles, typically through the use of a tristimulus colorimeter or a spectrophotometer (sometimes called a spectrocolorimeter).
The ICC defines the format precisely but does not define algorithms or processing details. This means there is room for variation between different applications and systems that work with ICC profiles. Two main generations are used: the legacy ICCv2 and the December 2001 ICCv4. The current version of the format specification (ICC.1) is 4.4.
ICC has also published a preliminary specification for iccMAX (ICC.2) or ICCv5, a next-generation color management architecture with significantly expanded functionality and a choice of colorimetric, spectral or material connection space.


== Details ==

To see how this works in practice, suppose we have a particular RGB and CMYK color space, and want to convert from this RGB to that CMYK. The first step is to obtain the two ICC profiles concerned. To perform the conversion, each RGB triplet is first converted to the Profile connection space (PCS) using the RGB profile. If necessary the PCS is converted between CIELAB and CIEXYZ, a well defined transformation. Then the PCS is converted to the four values of C, M, Y, K required using the second profile.
So a profile is essentially a pair of mappings; one from a color space to the PCS and a second from the PCS to the color space. A mapping might be implemented using tables of color values to be interpolated or be implemented using a series of mathematical formulae.
A profile might define several mappings, according to rendering intent. These mappings allow a choice between closest possible color matching, and remapping the entire color range to allow for different gamuts.
The reference illuminant of the Profile connection space (PCS) is a 16-bit fractional approximation of D50; its white point is XYZ=(0.9642, 1.000, 0.8249). Different source/destination white points are adapted using the Bradford transformation.
Another kind of profile is the device link profile. Instead of mapping between a device color space and a PCS, it maps between two specific device spaces. While this is less flexible, it allows for a more accurate or purposeful conversion of color between devices. For ex

Links: International Color Consortium, Color management, Color space, Lab color space, CIE 1931 color space, Tristimulus colorimeter, RGB, CMYK, Gamut, Standard illuminant, White point, Chromatic adaptation, LMS color space, JPEG, TIFF, PDF, Specifications for Web Offset Publications, CMYK color model, List of color spaces and their uses, Color model, Color appearance model, CIECAM02, ICAM (color appearance model), CAM16, CIECAM16

## List of dyes

This is a list of dyes with Colour Index International generic names and numbers and CAS Registry numbers.


== List ==

Note

Synonyms should be treated with caution because they are often used inconsistently, see discussion page and external link [1]


== See also ==
Glossary of dyeing terms


== Sources ==
BDH laboratory chemicals & biochemicals catalogue 1983
Important Early Synthetic Dyes 1991 Smithsonian Institution


== External links ==
Stainsfile dye index
World Dye Variety
Hazardous substances used in textile dyeing

Links: 1,2,4-Trihydroxyanthraquinone, 1,3-Dihydroxyanthraquinone, 1,4-Diamino-2,3-dihydroanthraquinone, 1,4-Dihydroxyanthraquinone, 2-Naphthol, 4,4'-Thiodianiline, 6-Carboxyfluorescein, Acid Blue 25, Acid Orange 7, Acid Red 13, Acid dye, Acid fuchsin, Acid orange 19, Acid orange 20, Acid orange 5, Acid red 88, Acridine, Acridine orange, Acriflavine, Alcian Blue, Alcian yellow, Alizarin, Alizarin Red S, Alizarin yellow R, Alkannin

## Computer vision

Computer vision tasks include methods for acquiring, processing, analyzing, and understanding digital images, and extraction of high-dimensional data from the real world in order to produce numerical or symbolic information, e.g. in the form of decisions. "Understanding" in this context signifies the transformation of visual images into descriptions of the world that make sense to thought processes and can elicit appropriate action. This image understanding can be seen as the disentangling of symbolic information from image data using models constructed with the aid of geometry, physics, statistics, and learning theory.
The scientific discipline of computer vision is concerned with the theory behind artificial systems that extract information from images. Image data can take many forms, such as video sequences, views from multiple cameras, multi-dimensional data from a 3D scanner, 3D point clouds from LiDaR sensors, or medical scanning devices. The technological discipline of computer vision seeks to apply its theories and models to the construction of computer vision systems.
Subdisciplines of computer vision include scene reconstruction, object detection, event detection, activity recognition, video tracking, object recognition, 3D pose estimation, learning, indexing, motion estimation, visual servoing, 3D scene modeling, and image restoration.


== Definition ==
Computer vision is an interdisciplinary field that deals with how computers can be made to gain high-level understanding from digital images or videos. From the perspective of engineering, it seeks to automate tasks that the human visual system can do. "Computer vision is concerned with the automatic extraction, analysis, and understanding of useful information from a single image or a sequence of images. It involves the development of a theoretical and algorithmic basis to achieve automatic visual understanding." As a scientific discipline, computer vision is concerned with the theory behind artificial systems that extract information from images. The image data can take many forms, such as video sequences, views from multiple cameras, or multi-dimensional data from a medical scanner. As a technological discipline, computer vision seeks to apply its theories and models for the construction of computer vision systems. Machine vision refers to a systems engineering discipline, especially in the context of factory automation. In more recent times, the terms computer vision and machine vision have converged to a greater degree.


== History ==
In the late 1960s, computer vision began at universities that were pioneering artificial intelligence. It was meant to mimic the human visual system as a stepping stone to endowing robots with intelligent behavior. In 1966, it was believed that this could be achieved through an undergraduate summer project, by attaching a camera to a computer and having it "describe what it saw".
What distinguished computer vision from the prevalent field of digital

Links: Visual computing, 15.ai, 2026 cyberattacks by rogue OpenAI agents, 2D to 3D conversion, 3D model, 3D modeling, 3D object recognition, 3D pose estimation, 3D reconstruction, 3D reconstruction from multiple images, 3D scanning, 4D reconstruction, ACT-R, AI-assisted software development, AI-generated violent extremist content, AI-induced psychosis, AI agent, AI alignment, AI anthropomorphism, AI art, AI boom, AI bubble, AI build-out financing, AI data center, AI effect

## Noise reduction

Noise reduction is the process of removing noise from a signal. Noise reduction techniques exist for audio and images. Noise reduction algorithms may distort the signal to some degree. Noise rejection is the ability of a circuit to isolate an undesired signal component from the desired signal component, as with common-mode rejection ratio.
All signal processing devices, both analog and digital, have traits that make them susceptible to noise. Noise can be random with an even frequency distribution (white noise), or frequency-dependent noise introduced by a device's mechanism or signal processing algorithms.
In electronic systems, a major type of noise is hiss created by random electron motion due to thermal agitation. These agitated electrons rapidly add and subtract from the output signal and thus create detectable noise.
In the case of photographic film and magnetic tape, noise (both visible and audible) is introduced due to the grain structure of the medium. In photographic film, the size of the grains in the film determines the film's sensitivity; more sensitive film has larger-sized grains. In magnetic tape, the larger the grains of the magnetic particles (usually ferric oxide or magnetite), the more prone the medium is to noise. To compensate for this, larger areas of film or magnetic tape may be used to lower the noise to an acceptable level.


== In general ==
Noise reduction algorithms tend to alter signals to a greater or lesser degree. The local signal-and-noise orthogonalization algorithm can be used to avoid changes to the signals.


== In seismic exploration ==
Boosting signals in seismic data is especially crucial for seismic imaging, inversion, and interpretation, thereby improving the accuracy in oil& gas, mineral, and other resources exploration. The useful signal that is smeared in the ambient noise (often characterized by random noise and coherent noise) is often neglected and thus may cause fake discontinuity of seismic events and artifacts in the final migrated image. Enhancing the useful signal while preserving edge properties of the seismic profiles by attenuating random noise can help reduce interpretation difficulties and misleading risks for resources exploration.


== In audio ==

Tape hiss is a performance-limiting issue in analog tape recording. This is related to the particle size and texture used in the magnetic emulsion that is sprayed on the recording media, and also to the relative tape velocity across the tape heads.
Four types of noise reduction exist: single-ended pre-recording, single-ended hiss reduction, single-ended surface noise reduction, and codec or dual-ended systems. Single-ended pre-recording systems (such as Dolby HX Pro) work to affect the recording medium at the time of recording. Single-ended hiss reduction systems (such as DNL or DNR) work to reduce noise as it occurs, including both before and after the recording process, as well as for live broadcast applications. Single-ended surface noise 

Links: Soundproofing, Noise control, Telcom c4, Non-local means, Block-matching and 3D filtering, Shrinkage Fields (image restoration), AEG-Telefunken, Academic Press, Acoustic quieting, Acoustics, Active noise control, Additive white Gaussian noise, Algorithm, Analog electronics, Analog tape recording, Anisotropic diffusion, ArXiv (identifier), Architectural acoustics, Atmospheric noise, Audacity (audio editor), Audio (magazine), Audio editing software, Autoencoder, Automatic Noise Reduction System, Background noise

## Medical image computing

Medical image computing (MIC) is the use of computational and mathematical methods for solving problems pertaining to medical images and their use for biomedical research and clinical care. It is an interdisciplinary field at the intersection of computer science, information engineering, electrical engineering, physics, mathematics and medicine.
The main goal of MIC is to extract clinically relevant information or knowledge from medical images. While closely related to the field of medical imaging, MIC focuses on the computational analysis of the images, not their acquisition. The methods can be grouped into several broad categories: image segmentation, image registration, image-based physiological modeling, and others.


== Data forms ==
Medical image computing typically operates on uniformly sampled data with regular x-y-z spatial spacing (images in 2D and volumes in 3D, generically referred to as images). At each sample point, data is commonly represented in integral form such as signed and unsigned short (16-bit), although forms from unsigned char (8-bit) to 32-bit float are not uncommon. The particular meaning of the data at the sample point depends on modality: for example a CT acquisition collects radiodensity values, while an MRI acquisition may collect T1 or T2-weighted images. Longitudinal, time-varying acquisitions may or may not acquire images with regular time steps. Fan-like images due to modalities such as curved-array ultrasound are also common and require different representational and algorithmic techniques to process. Other data forms include sheared images due to gantry tilt during acquisition; and unstructured meshes, such as hexahedral and tetrahedral forms, which are used in advanced biomechanical analysis (e.g., tissue deformation, vascular transport, bone implants).


== Segmentation ==

Segmentation is the process of partitioning an image into different meaningful segments. In medical imaging, these segments often correspond to different tissue classes, organs, pathologies, or other biologically relevant structures. Medical image segmentation is made difficult by low contrast, noise, and other imaging ambiguities. Although there are many computer vision techniques for image segmentation, some have been adapted specifically for medical image computing. Below is a sampling of techniques within this field; the implementation relies on the expertise that clinicians can provide.

Atlas-based segmentation: For many applications, a clinical expert can manually label several images; segmenting unseen images is a matter of extrapolating from these manually labeled training images. Methods of this style are typically referred to as atlas-based segmentation methods. Parametric atlas methods typically combine these training images into a single atlas image, while nonparametric atlas methods typically use all of the training images separately. Atlas-based methods usually require the use of image registration in order to align the atl

## Wireless network

A wireless network is a computer network that uses wireless data connections between network nodes. Wireless networking allows homes, telecommunications networks, and business installations to avoid the costly process of introducing cables into a building, or as a connection between various equipment locations. This data is also invisible to the human eye. Admin telecommunications networks are generally implemented and administered using radio communication. This implementation takes place at the physical level (layer) of the OSI model network structure.
Examples of wireless networks include cell phone networks, wireless local area networks (WLANs), wireless sensor networks, satellite communication networks, Bluetooth, and terrestrial microwave networks.


== History ==


=== Wireless networks ===
The first professional wireless network was developed under the brand ALOHAnet in 1969 at the University of Hawaii and became operational in June 1971. The first commercial wireless network was the WaveLAN product family, developed by NCR in 1986.

1973 – Ethernet 802.3
1991 – 2G cell phone network
June 1997 – 802.11 "Wi-Fi" protocol first release
1999 – 803.11 VoIP integration


=== Underlying technology ===

Advances in MOSFET (MOS transistor) wireless technology enabled the development of digital wireless networks. The wide adoption of RF CMOS (radio frequency CMOS), power MOSFET and LDMOS (lateral diffused MOS) devices led to the development and proliferation of digital wireless networks by the 1990s, with further advances in MOSFET technology leading to increasing bandwidth in the 2000s (Edholm's law). Most of the essential elements of wireless networks are built from MOSFETs, including the mobile transceivers, base station modules, routers, RF power amplifiers, telecommunication circuits, RF circuits, and radio transceivers, in networks such as 2G, 3G, and 4G.


== Wireless links ==

Terrestrial microwave – Terrestrial microwave communication uses Earth-based transmitters and receivers resembling satellite dishes. Terrestrial microwaves are in the low gigahertz range, which limits all communications to line-of-sight. Relay stations are spaced approximately 48 km (30 mi) apart.
Communications satellites – Satellites communicate via microwave radio waves, which are not deflected by the Earth's atmosphere. The satellites are stationed in space, typically in geosynchronous orbit 35,400 km (22,000 mi) above the equator. These Earth-orbiting systems are capable of receiving and relaying voice, data, and TV signals.
Cellular and PCS systems use several radio communications technologies. The systems divide the region covered into multiple geographic areas. Each area has a low-power transmitter or radio relay antenna device to relay calls from one area to the next area.
Radio and spread spectrum technologies – Wireless local area networks use a high-frequency radio technology similar to digital cellular and a low-frequency radio technology. Wireless LANs u

Links: Radio network, Wireless revolution, Cellular network, Channel capacity, Wireless electronic devices and health, 2G, 3G, 4G, 5G, 802.11, ALOHAnet, ARPANET, Absorption (electromagnetic radiation), Alexander Graham Bell, Alexander Stepanovich Popov, Alfred Vail, Almon Brown Strowger, Amos Dolbear, Antonio Meucci, Associativity-Based Routing, Atmosphere, Audio coding format, B. Jayant Baliga, BITNET, Backhaul (telecommunications)

## Wi-Fi 8

IEEE 802.11bn, dubbed Ultra High Reliability (UHR), is an upcoming IEEE 802.11 wireless networking standard. It is also designated Wi-Fi 8 by the Wi-Fi Alliance. As its designation suggests, 802.11bn aims to improve the reliability of wireless communications rather than primarily increasing data rates. The standard is projected to be finalized in May 2028.


== Background ==
The IEEE 802.11bn Ultra High Reliability study group was established in 2021 to address the need for more reliable wireless communications in increasingly dense and interference-prone environments. Unlike previous Wi-Fi generations that focused primarily on increasing peak data rates, Wi-Fi 8 represents a shift toward improving effective throughput and reducing latency in real-world conditions.
The development recognizes that while theoretical peak throughput of modern Wi-Fi often exceeds application requirements, users frequently experience intermittent connectivity issues due to environmental factors, interference, and protocol overhead in dense deployment scenarios.


== Technical specifications ==
802.11bn maintains the same frequency bands as Wi-Fi 7: 2.4 GHz, 5 GHz, and 6 GHz. The maximum channel bandwidth remains at 320 MHz, and it continues to support 4096-QAM modulation and up to 8 spatial streams. The theoretical maximum data rate is expected to remain at approximately 23 Gbps, the same as Wi-Fi 7.


=== Wi-Fi 8 requirements ===
The 802.11bn standard (Wi-Fi 8) defines ultra-high reliability capability for both isolated basic service sets (BSSs) and overlapping BSSs.
Specifically, compared to Wi-Fi 7, Wi-Fi 8 targets to:

increase throughput by 25% at a given signal-to-interference-and-noise ratio compared to Wi-Fi 7
reduce latency by 25% for the 95th percentile of the latency distribution
decrease MAC protocol data unit (MPDU) loss by 25%, especially for transitions between BSSs
Additionally, the 802.11bn standard aims to enhance power save for access points (including mobile ones) and improve peer-to-peer operation.


== Rate Sets ==


== Key features ==


=== Multi-AP coordination ===
Wi-Fi 8 introduces enhanced coordination between multiple access points (i.e., BSSs).
Many Multi-AP schemes have been discussed during the development of 802.11be but were postponed due to specification complexity, so 802.11bn continues this direction. In short, Multi-AP leverages the classical Wi-Fi mechanisms, e.g., Restricted Target Wake Time, Spatial Reuse, Beamforming, and others, by strengthening them thanks to enabling their cooperative work across multiple BSSs. Correspondingly, 802.11bn introduces multiple schemes, each varying with targets, efficiency, complexity, and overhead:

Coordinated R-TWT (Co-RTWT)
Coordinated Spatial Reuse (Co-SR)
Coordinated Beamforming (Co-BF)
Coordinated Time Division Multiple Access (Co-TDMA)
Coordinated Channel Recommendation (Co-CR)
These Multi-AP schemes allow access points to manage interference more effectively while sharing spectrum resou

## Natural Color System

The Natural Colour System (NCS) is a proprietary perceptual color model. It is based on the color opponency hypothesis of color vision, first proposed by German physiologist Ewald Hering. The current version of the NCS was developed by the Swedish Colour Centre Foundation, from 1964 onwards. The research team consisted of Anders Hård, Lars Sivik and Gunnar Tonnquist, who in 1997 received the AIC Judd award for their work. The system is based entirely on the phenomenology of human perception as opposed to color mixing. It is illustrated by a color atlas, marketed by NCS Colour AB in Stockholm.


== Definition ==
The NCS states that there are six elementary color percepts of human vision—which might coincide with the psychological primaries—as proposed by the hypothesis of color opponency: white, black, red, yellow, green, and blue. The last four are also called unique hues. In the NCS all six are defined as elementary colors, irreducible qualia, each of which would be impossible to define in terms of the other elementary colors. All other experienced colors are considered composite perceptions, i.e. experiences that can be defined in terms of similarity to the six elementary colors. E.g., a saturated pink would be fully defined by its visual similarity to red, blue, black and white.
Colors in the NCS are defined by three values, expressed in percentages, specifying the degree of blackness (s, = relative visual similarity to the black elementary color), chromaticness (c, = relative visual similarity to the "strongest", most saturated, color in that hue triangle), and hue (Φ, = relative similarity to one or two of the chromatic elementary colors red, yellow, green and blue, expressed in at most two percentages). This means that a color can be expressed as either Y (yellow), YR (yellow with a red component), R (red), RB (red with a blue component), B (blue), etc. No hue is considered to have visual similarity to both hues of an opponent pair; i.e., there is no "redgreen" or "yellowblue". The blackness and the chromaticness together add up to less than or equal to 100%. The remainder from 100%, if any, gives the amount of whiteness (w). Achromatic colors, i.e., colors that lack chromatic contents (ranging from black, to grey and finally white), have their hue component replaced with a capital "N"; for example,   "NCS S 9000-N" (a more or less complete black). NCS color notations are sometimes prepended by a capital "S", which denotes that the current version of the NCS color standard was used to specify the color.
In summary, the NCS color notation for   S 2030-Y90R (light, pinkish red) is described as follows.

S||NCS 1950Standard20||s 30||c⏟nuanceiY 90||ϕ R⏟hue
with

w=100−c−s=100−30−20=50


=== Saturation and lightness ===
In addition to the above values s (blackness), w (whiteness), c (chromaticness) and Φ (hue), the NCS system can also describe the two perceptual quantities saturation and lightness. NCS saturation (m) refers to a color's relation

Links: Academy Color Encoding System, Achromatic colors, Additive color, Adobe RGB color space, Bipolar cell, Black, Blue, Brain, CAM16, CIECAM02, CIECAM16, CIELAB color space, CIELUV, CIE 1931 color space, CIE 1960 color space, CIE 1964 color space, CMYK color model, CcMmYK color model, Chromaticity, Color, ColorADD, Color appearance model, Color chart, Color circle, Color mixing

## Ostwald color system

In colorimetry, the Ostwald color system is a color space that was invented by the Baltic German chemist Wilhelm Ostwald. Associated with The Color Harmony Manual, it comprises a set of paint chips representing the Ostwald color space. There are four different editions of the Color Harmony Manual. Each manual is made up of charts, with each chart being a different color space.


== Ostwald ==
Ostwald recommended a systematic arrangement of colors and a standardization of colors used. Ostwald believed colors should only be used and selected from a finite collection. He acknowledged that his system left out some intermediate colors between the ones he selected, but he did not work to include them in his color space.
Ostwald's system provides a single, midpoint interpolation between adjacent colors. It does not have an easy way of recording millions of colors.


== The charts ==
The Color Harmony Manual is made up of charts of colored chips representing a color space. Ostwald proposed his theory in a 3-dimensional double cone shape. This spinning top solid shape comprised 24 triangles or charts (up to the manual's first two editions). The overall shape of a chart is an equilateral triangle array made up of 28 samples. Each chart is made up of samples of approximately the same hue. Each chart has one sample with the greatest purity. This sample is the far point of the triangle. A series of five samples with increasing reflectance and decreasing purity are on the upper edge of the triangle. It ends with an almost-gray modification of the original pure hue. A series of five samples with decreasing reflectance and decreasing purity are on the lower edge of the triangle. It ends with an almost-black modification of the original hue. Between these light and dark series are other samples of intermediate reflectance and purity.
Ostwald's colour theory categorized colours into three groups: neutral colours (combinations of black and white), pure “full colours” (containing no black or white) and mixed colours (combinations of colours with black and/or white). Hence, each triangle or chart (representing a particular hue) contained 28 monochromatic colour samples arranged in a pattern of neutral, full, and mixed colours.
All color samples on the same chart have almost the same dominant wavelength. All color samples in the same vertical row have almost the same dominant wavelength and purity, making the only difference the reflectances.
Color samples were made from clear cellulose acetate sheets with one side coated with an opaque colored lacquer. This ensured that both sides are the same color while one side is glossy and the other is matte.


== History of editions ==
The Color Harmony Manuals were published beginning in 1942, and have been out of print since 1972.
Ostwald's first Color Harmony Manual was a set of 12 handbooks showing complementary hues. The first edition was published in 1942. It contained 680 color chips. Each color chip was a 5/8 inch squar

Links: Shades of red, Shades of yellow, Shades of green, Shades of cyan, Shades of blue, Shades of magenta, Shades of orange, Shades of chartreuse, Spring green, Shades of azure, Shades of violet, Shades of rose, Shades of brown, Shades of purple, Shades of pink, Shades of white, Shades of gray, Shades of black, Academy Color Encoding System, Adobe RGB color space, Baltic Germans, CAM16, CIECAM02, CIECAM16, CIELAB color space

## Pantone

Pantone LLC (stylized as PANTONE) is an American limited liability company headquartered in Carlstadt, New Jersey, and best known for its Pantone Matching System (PMS), a proprietary color naming system used in a variety of industries, notably graphic design, fashion design, product design, textile industry, printing, as well as manufacturing and supporting the management of color from design to production, in physical and digital formats, across coated paper and uncoated paper stocks, as well as cotton, polyester, nylon and plastics.
The company is a subsidiary of X-Rite, which is a subsidiary of Veralto.


== History ==
Pantone began in New Jersey in the 1950s as the commercial printing company of brothers Mervin and Jesse Levine, M & J Levine Advertising. In 1956, its founders, both advertising executives, hired recent Hofstra University graduate Lawrence Herbert as a color matching specialist after passing their color sorting test. Herbert used his chemistry knowledge to systematize and simplify the company's stock of pigments and production of colored inks. By 1962, Herbert was running the ink and printing division at a profit, while the commercial-display division was US$50,000 in debt; he subsequently purchased the company's technological assets from the Levine Brothers for US$50,000 (equivalent to $530,000 in 2025).

The company's primary products include the Pantone Guides, which consist of a large number of small (approximately 6×2 inches or 15×5 cm) thin cardboard or plastic sheets, printed on one side with a series of related color swatches and then bound into a small "fan deck". For instance, a particular "page" might contain several yellows of varying tints.
The idea behind the PMS is to allow designers to "color match" specific colors when a design enters production stage, regardless of the equipment used to produce the color. This system has been widely adopted by graphic designers and reproduction and printing houses. Pantone recommends that PMS Color Guides be purchased annually, as their inks become yellowish over time. Color variance also occurs within editions based on the paper stock used (coated, matte or uncoated), while interedition color variance occurs when there are changes to the specific paper stock used.
X-Rite, a supplier of color measurement instruments and software, purchased Pantone for US$180 million in October 2007. X-Rite was acquired by Danaher Corporation in 2012. In September 2023, Danaher completed the corporate spin-off of its Environmental and Applied Solutions segment (which included Pantone) as Veralto.


=== Adobe dispute ===
In 2022, a dispute between Pantone and Adobe resulted in the removal of Pantone color coordinates from Photoshop and Adobe's other design software, causing colors in graphic artists' digital documents to be replaced with black unless artists paid Pantone a separate $15 monthly subscription fee. Artists accused Pantone and Adobe of holding their work hostage.


== Pantone Color M

Links: Shades of red, Shades of yellow, Shades of green, Shades of cyan, Shades of blue, Shades of magenta, Shades of orange, Shades of chartreuse, Spring green, Shades of azure, Shades of violet, Shades of rose, Shades of brown, Shades of purple, Shades of pink, Shades of white, Shades of gray, Shades of black, Pantone (disambiguation), Aaron Perzanowski, Abcam, Academy Color Encoding System, Achromatopsia, Additive color, Adobe Creative Cloud

## RAL colour standard

RAL is a colour management system used in Europe that is created and administered by the German RAL gGmbH (RAL non-profit LLC), which is a subsidiary of the German RAL Institute. In colloquial speech, RAL refers to the RAL Classic system, mainly used for varnish and powder coating, but now plastics as well. Approved RAL products are provided with a hologram to make unauthorised versions difficult to produce. Imitations may show different hue and colour when observed under various light sources.


== RAL colour space system ==


=== RAL Classic ===
In 1927, the German group Reichs-Ausschuß für Lieferbedingungen und Gütesicherung (Imperial Committee for Delivery and Quality Assurance) invented a collection of forty colours under the name of "RAL 840". Prior to that date, manufacturers and customers had to exchange samples to describe a tint, whereas from then on they would rely on numbers.
In the 1930s, the numbers were changed uniformly to four digits and the collection was renamed to "RAL 840 R" (R for revised).
Around 1940, the RAL colours were changed to the four-digit system, as is customary. Army camouflage colours were always recognised by a "7" or "8" in the first place until 1944. 
With tints constantly added to the collection, it was revised again in 1961 and changed to "RAL 840-HR", which consists of 210 colours and is in use to this day. In the 1960s, the colours were given supplemental names to avoid confusion in case of transposed digits. At the international furnishing fair imm Cologne, 13-19 January 2020, two new colours were presented in the Classic Collection:   RAL 2017 RAL orange and   RAL 9012 Cleanroom White.
"RAL 840-HR" covered only matte paint, so the 1980s saw the invention of "RAL 841-GL" for glossy surfaces, limited to 193 colours. A main criterion for colours in the RAL Classic collection is to be of "paramount interest". Therefore, most of the colours in it are used on warning and traffic signs or are dedicated to government agencies and public services (for example:   RAL 1004 - Swiss Postal Service,   RAL 1021 - Austrian Postal Service,   RAL 1032 - German Postal Service). The first digit relates to the shade of the colour:


=== RAL F9 ===
This collection, which follows the naming of RAL Classic, was invented in 1984. It is now made up of ten colours (  RAL 1039-F9 Sand beige,   RAL 1040-F9 Clay beige,   RAL 6031-F9 Bronze green,   RAL 6040-F9 Light olive,   RAL 7050-F9 Camouflage grey,   RAL 8027-F9 Leather brown,   RAL 8031-F9 Sand brown,   RAL 9021-F9 Tar black and   RAL 6031-F9 HR Bronze green semi-matt) used by the Bundeswehr for military camouflage coating.


=== RAL Design ===
In 1993 a new colour matching system was introduced, tailored to the needs of architects, designers and advertisers. It started with 1,688 colours and was revised to 1,625 colours and again to 1,825 colours. The colours of RAL Classic and RAL Design do not intersect.
Contrary to the preceding systems, RAL Design features no names and it

Links: List of RAL colours, Academy Color Encoding System, Achromatopsia, Additive color, Adobe RGB color space, Advertising, Afterimage, Analogous colours, Animal colouration, Architect, Black, Black-and-white dualism, Black and white, Blue, Blue in culture, Blue–green distinction in language, Brightness, Brown, Bundeswehr, CAM16, CIECAM02, CIECAM16, CIELAB color space, CIELUV, CIE 1931 color space

## PAL

PAL (an acronym for Phase Alternating Line) is a colour encoding system for analogue television. It was one of the three major analogue colour television standards, the others being NTSC and SECAM. In most countries it was broadcast at 625 lines, 50 fields (25 frames) per second, and associated with CCIR analogue broadcast television systems B, D, G, H, I and K. The articles on analogue broadcast television systems further describe frame rates, image resolution, and audio modulation.
PAL was developed by Walter Bruch at Telefunken in Hanover, West Germany, with important input from Gerhard Mahler. The format was patented by Telefunken in December 1962, citing Bruch as inventor, and unveiled to members of the European Broadcasting Union (EBU) on 3 January 1963. When asked why the system was named "PAL" and not "Bruch", the inventor answered that a "Bruch system" would probably not have sold very well ("Bruch" is the German word for "breakage").


== Geographic reach ==
PAL was adopted by most European countries, by some South American countries (Argentina, Brazil, Paraguay, Uruguay), by several African countries, including South Africa, and by most of Asia-Pacific (including the Middle East and South Asia). Countries in those regions that did not adopt PAL were France, Francophone Africa, several ex-Soviet states, Japan, South Korea, Liberia, Myanmar, the Philippines, and Taiwan.
With the introduction of home video releases and later digital sources (e.g., DVD-Video), the name "PAL" might be used to refer to digital formats, even though they use completely different colour encoding systems. For instance, 576i (576 interlaced lines) digital video with colour encoded as YCbCr, intended to be backward compatible and easily displayed on legacy PAL devices, is usually mentioned as "PAL" (e.g., "PAL DVD"). Likewise, video game consoles outputting a 50 Hz signal might be labeled as "PAL", as opposed to 60 Hz on NTSC machines. These designations should not be confused with the analogue colour system itself.


== History ==
In the 1950s, Western European countries began plans to introduce colour television and were faced with the fact that the NTSC standard demonstrated several weaknesses, including colour tone shifting under poor transmission conditions, which became a major issue considering Europe's geographical and weather-related particularities. To overcome NTSC's shortcomings, alternative standards were devised, resulting in the development of the PAL and SECAM standards. The goal was to provide a colour TV standard for the European picture frequency of 50 fields per second (50 hertz), and finding a way to eliminate the problems with NTSC.
PAL was developed by Walter Bruch at Telefunken in Hanover, West Germany, with important input from Gerhard Mahler. The format was patented by Telefunken in December 1962, citing Bruch as inventor, and unveiled to members of the European Broadcasting Union (EBU) on 3 January 1963. When asked why the system was nam

Links: 576i, PAL (disambiguation), PAL-M, DVB-T, 1080i, 1080p, 14:9 aspect ratio, 16:9 aspect ratio, 180-line television system, 1seg, 343-line television system, 375-line television system, 3:2 pull down, 405-line, 405-line television system, 441-line television system, 455-line television system, 480i, 480p, 4K resolution, 525-line, 525-line television system, 525 lines, 567-line television system, 576p

## NTSC

NTSC (an acronym of National Television System Committee) was the first American standard for analog television, published and adopted in 1941. It was one of three major color formats for analog television; the others were PAL and SECAM. NTSC color was usually associated with System M, and this combination was sometimes called NTSC II. A second NTSC standard was adopted in 1953, which allowed color television compatible with the existing stock of black-and-white sets. The EIA defined NTSC performance standards in EIS-170 (also known as RS-170) in 1957. 
The term "NTSC" has referred to digital formats with 480 active lines and a 30 or 29.97 FPS frame rate since the introduction of digital sources such as DVDs, and is a digital shorthand for System M. The NTSC-film standard has a digital resolution of 720 × 480 pixels for DVD-Videos, 480 × 480 pixels for Super Video CDs (SVCD, aspect ratio 4:3) and 352 × 240 pixels for Video CDs (VCD). The digital video (DV)-camcorder format equivalent of NTSC is 720 × 480 pixels. The digital television (DTV) equivalent is 704 × 480 pixels.


== History ==

The NTSC was established in 1940 by the United States Federal Communications Commission (FCC) to resolve conflicts between companies about the introduction of a nationwide analog television system. In March 1941, the committee issued a technical standard for black-and-white television based on a 1936 recommendation by the Radio Manufacturers Association (RMA). Technical advancements of the vestigial sideband technique provided an opportunity to increase image resolution. The NTSC selected 525 scan lines as a compromise between RCA's 441-scan line standard (used by RCA's NBC TV network) and Philco and DuMont's desire to increase the number of scan lines to between 605 and 800. The standard recommended a frame rate of 30 FPS, consisting of two interlaced fields per frame at 262.5 lines per field and 60 fields per second. Other standards in the final recommendation were an aspect ratio of 4:3 and frequency modulation (FM) of the sound signal.
In January 1950, the committee was reconstituted to standardize color television. The FCC had briefly approved a 405-line field-sequential color TV standard, developed by CBS, in October 1950. The CBS system was incompatible with existing black-and-white sets. It used a rotating color wheel, reduced the number of scan lines from 525 to 405, and increased the field rate from 60 to 144 with an effective frame rate of 24 fps. Legal action by rival RCA kept commercial use of the system off the air until June 1951, and regular broadcasts only lasted a few months before the manufacture of all color sets was banned by the Office of Defense Mobilization in October (ostensibly due to the Korean War). A variant of the CBS system was later used by NASA to broadcast pictures of astronauts in space. CBS rescinded its system in March 1953, and the FCC replaced it on December 17 of that year with an NTSC color standard developed by several c

Links: Regional lockout, National Transportation Safety Committee, National Time Service Center, 480i, History of television, Color space, YIQ, Telecine, Digital television transition in the United States, 1080i, 1080p, 14:9 aspect ratio, 180-line television system, 1seg, 2011 Tōhoku earthquake and tsunami, 343-line television system, 375-line television system, 3:2 pulldown, 405-line television system, 441-line television system, 455-line television system, 480p, 4K resolution, 525-line television system, 525 lines

## SECAM

SECAM, also written SÉCAM (French pronunciation: [sekam], Séquentiel couleur à mémoire, French for sequential colour system with memory), is an analogue colour television system that was used in France, Russia, and some other countries or territories of Europe and Africa. It was one of three major analog colour television standards, the others being PAL and NTSC. Similar to PAL, a SECAM picture is made up of 625 interlaced lines and displayed at a rate of 25 frames per second (except SECAM-M). However, because of how SECAM processes colour information, it is not compatible with the PAL video format standard. SECAM video is composite video; the luminance (luma, monochrome image) and chrominance (chroma, colour applied to the monochrome image) are transmitted together as one signal.
All the countries using SECAM have either converted to Digital Video Broadcasting (DVB), the new pan-European standard for digital television, or are currently in the process of conversion. SECAM remained a major standard into the 2000s.


== History ==


=== Invention ===
Development of SECAM predates PAL, and began in 1956 by a team led by Henri de France working at Compagnie Française de Télévision (later bought by Thomson, now Technicolor). NTSC was considered undesirable in Europe because of its tint problem, requiring an additional control, which SECAM (and PAL) solved.
Some have argued that the primary motivation for the development of SECAM in France was to protect French television equipment manufacturers. However, incompatibility had started with the earlier unusual decision to adopt positive video modulation for 819-line French broadcast signals (only the UK's 405-line was similar; widely adopted 525- and 625-line systems used negative video).
The first proposed system was called SECAM I in 1961, followed by other studies to improve compatibility and image quality, but it was too soon for a wide introduction. A version of SECAM for the French 819-line television standard was devised and tested, but never introduced.
Following a pan-European agreement to introduce colour TV only on 625-line broadcasts, France had to switch to that system, which happened in 1963 with the introduction of "la deuxième chaîne ORTF" France 2, the second national TV network.
Further improvements during 1963 and 1964 to the standard were called SECAM II and SECAM III, with the latter being presented at the 1965 CCIR General Assembly in Vienna, and adopted by France and the Soviet Union.
Soviet technicians were involved in a separate development of the standard, creating an incompatible variant called NIIR or SECAM IV, which was not deployed. The team was working in Moscow's Telecentrum. The NIIR designation comes from the name of the Nautchno-Issledovatelskiy Institut Radio (NIIR, rus. Научно-Исследовательский Институт Радио), a Soviet research institute involved in the studies. Two standards were developed: Non-linear NIIR, in which a process analogous to gamma correction is used, a


# Wave 3 — GPU/PCIe/CPU/ML (2026-11-29)

## Graphics card

A graphics card, also known as a video card or display card, is a computer expansion card that generates a feed of graphics output to a display device such as a monitor. Graphics cards are sometimes called discrete or dedicated graphics cards to emphasize their distinction from an integrated graphics processor on the motherboard or the central processing unit (CPU). A graphics processing unit (GPU) that performs the necessary computations is the main component on a graphics card, but the acronym "GPU" is often used in common parlance to refer to the graphics card as a whole.
Most graphics cards are not limited to simple display output. The graphics processing unit can be used for additional processing, which reduces the load from the CPU. Additionally, computing platforms such as DirectCompute, OpenCL and CUDA allow using graphics cards for general-purpose computing. Applications of general-purpose computing on graphics cards include AI training, cryptocurrency mining, and molecular simulation.
Usually, a graphics card comes in the form of a printed circuit board (expansion board) which is to be inserted into an expansion slot. Others may have dedicated enclosures, and they are connected to the computer via a docking station or a cable. These are known as external GPUs (eGPUs).
Graphics cards are often preferred over integrated graphics for increased performance. A more powerful graphics card will be able to render more frames per second.


== History ==
Graphics cards have historically evolved alongside computer display standards to accommodate advancing technologies and user demands. In the realm of IBM PC compatibles, the early standards included Monochrome Display Adapter (MDA), Color Graphics Adapter (CGA), Hercules Graphics Card, Enhanced Graphics Adapter (EGA), and Video Graphics Array (VGA). Each of these standards represented a step forward in the ability of computers to display more colors, higher resolutions, and richer graphical interfaces, laying the foundation for the development of modern graphical capabilities.
In the late 1980s, advancements in personal computing led companies like Radius to develop specialized graphics cards for the Apple Macintosh II. These cards were unique in that they incorporated discrete 2D QuickDraw capabilities, enhancing the graphical output of Macintosh computers by accelerating 2D graphics rendering. QuickDraw, a core part of the Macintosh graphical user interface, allowed for the rapid rendering of bitmapped graphics, fonts, and shapes, and the introduction of such hardware-based enhancements signaled an era of specialized graphics processing in consumer machines.
The evolution of graphics processing took a major leap forward in the mid-1990s with 3dfx Interactive's introduction of the Voodoo series, one of the earliest consumer-facing GPUs that supported 3D acceleration. The Voodoo's architecture marked a major shift in graphical computing by offloading the demanding task of 3D rendering from the CP

## PCI Express

PCI Express (Peripheral Component Interconnect Express), officially abbreviated as PCIe, is a high-speed standard used to connect hardware components inside computers. It is designed to replace older expansion bus standards such as PCI, PCI-X and AGP. Developed and maintained by the PCI-SIG (PCI Special Interest Group), PCIe is commonly used to connect graphics cards, sound cards, Wi-Fi and Ethernet adapters, and storage devices such as solid-state drives and hard disk drives.
Compared to earlier standards, PCIe supports faster data transfer, uses fewer pins, takes up less space, and allows devices to be added or removed while the computer is running (hot swapping). It also includes better error detection and supports newer features like I/O virtualization for advanced computing needs.
PCIe connections are made through lanes, which are pairs of conductors that send and receive data. Devices can use one or more lanes depending on how much data they need to transfer. PCIe technology is also used in laptop expansion cards (like ExpressCard) and in storage connectors such as M.2, U.2, and SATA Express.


== Architecture ==

Conceptually, the PCI Express bus is a high-speed serial replacement of the older PCI/PCI-X bus. One of the key differences between the PCI Express bus and the older PCI is the bus topology; PCI uses a shared parallel bus architecture, in which the PCI host and all devices share a common set of address, data, and control lines. In contrast, PCI Express is based on point-to-point topology, with separate serial links connecting every device to the root complex (host). Because of its shared bus topology, access to the older PCI bus is arbitrated (in the case of multiple masters), and limited to one master at a time, in a single direction. Furthermore, the older PCI clocking scheme limits the bus clock to the slowest peripheral on the bus (regardless of the devices involved in the bus transaction). In contrast, a PCI Express bus link supports full-duplex communication between any two endpoints, with no inherent limitation on concurrent access across multiple endpoints.
In terms of bus protocol, PCI Express communication is encapsulated in packets. The work of packetizing and de-packetizing data and status-message traffic is handled by the transaction layer of the PCI Express port (described later). Radical differences in electrical signaling and bus protocol require the use of a different mechanical form factor and expansion connectors (and thus, new motherboards and new adapter boards); PCI slots and PCI Express slots are not interchangeable. At the software level, PCI Express preserves backward compatibility with PCI; legacy PCI system software can detect and configure newer PCI Express devices without explicit support for the PCI Express standard, though new PCI Express features are inaccessible.
The PCI Express link between two devices can vary in size from one to 16 lanes. In a multi-lane link, the packet data is striped across l

## Central processing unit

A central processing unit (CPU), also known as a central processor, main processor, or simply processor, is the primary processor in a computer. Its electronic circuitry executes instructions of a computer program, such as arithmetic, logic, controlling, and input/output (I/O) operations. This role contrasts with that of external components, such as main memory and I/O circuitry, and specialized coprocessors such as graphics processing units (GPUs).
The form, design, and implementation of CPUs have changed over time, but their fundamental operation remains almost unchanged. Principal components of a CPU include the arithmetic–logic unit (ALU) that performs arithmetic and logic operations, processor registers that supply operands to the ALU and store the results of ALU operations, and a control unit that orchestrates the fetching (from memory), decoding and execution (of instructions) by directing the coordinated operations of the ALU, registers, and other components. Modern CPUs devote a lot of semiconductor area to caches and instruction-level parallelism to increase performance and to CPU modes to support operating systems and virtualization.
Most modern CPUs are implemented on integrated circuit (IC) microprocessors, with one or more CPUs on a single IC chip. Microprocessor chips with multiple CPUs are called multi-core processors (MCPs). The individual physical CPUs, called processor cores, can also be multithreaded to support CPU-level multithreading.
An IC that contains a CPU may also contain memory, peripheral interfaces, and other components of a computer; such integrated devices are variously called microcontrollers or systems on chip (SoCs).


== History ==

Early computers such as the ENIAC had to be physically rewired to perform different tasks, which caused these machines to be called "fixed-program computers". The "central processing unit" term has been in use since as early as 1955. Since the term "CPU" is generally defined as a device for software (computer program) execution, the earliest devices that could rightly be called CPUs came with the advent of the stored-program computer.
The idea of a stored-program computer had already been present in the design of John Presper Eckert and John William Mauchly's ENIAC, but was initially omitted so that it could be finished sooner. On June 30, 1945, before ENIAC was made, mathematician John von Neumann distributed a paper entitled First Draft of a Report on the EDVAC. It was the outline of a stored-program computer that would eventually be completed in August 1949. EDVAC was designed to perform a certain number of instructions (or operations) of various types. Significantly, the programs written for EDVAC were to be stored in high-speed computer memory rather than specified by the physical wiring of the computer. This overcame a severe limitation of ENIAC, which was the considerable time and effort required to reconfigure the computer to perform a new task. With von Neumann's design, th

## Processor (computing)

In computing and computer science, a processor or processing unit is an electrical component (digital circuit) that performs operations on an external data source, usually memory or some other data stream. The term is frequently used to refer to the central processing unit (CPU), the main processor in a system. It can also refer to other specialized processors such as graphics processing units (GPU), quantum processing units (QPU), and digital signal processors (DSP). The design and development of a processor is intricate and time-consuming because it requires defining both its functional requirements (operations it must perform) and its non-functional requirements (the physical and performance constraints). It is typically built to operate on digital data, as an integrated circuit using semiconducting material, containing transistors organized into logic gates, further organized into sections such as IP blocks or cores, that can be connected together.


== History ==
The word "processor" has been applied to computers since at least the early 1950s. Early computers utilized complex arrays of vacuum tubes. These early computers were large, expensive, and power-intensive, limiting their use to large organizations. The Manchester Mark 1 represents one of the earliest processors in the modern sense, as the first general-purpose computer capable of storing programs.
The invention of the transistor brought about rapid innovation in the computer industry. Transistors enabled computer processors to be denser and more power efficient, reducing the size of computers from rooms to something that could fit on a desk. Processors began to increase in processing power by a factor of two every year as transistors shrunk in size and more could be incorporated in a single computer, an observation known as Moore's law. The first transistors used in computing were millimeters across, now modern transistors can be produced at less than 5nm.
Transistors eventually shrunk to the point where an entire processor could be implemented on a few monolithic integrated circuits (chips); those processors were called microprocessors. The first generally-available single-chip microprocessor was the Intel 4004, which combined all of the logic circuits required by a computer into a single integrated circuit chip. It brought computing power to consumer devices such as digital calculators and pinball machines. The Intel 8008 was the first single-chip microprocessor used as a general-purpose processor. Modern processors have followed that format, utilizing discretely packaged single-chip microprocessors with external memory and I/O.


== Design ==
When designing a processor, the non-functional and functional requirements must be established before the design can be applied to hardware or software systems. Many functional requirements are selected from a set of basic instructions or common algorithms used within processing chips. Although a variety of tools are employed to aid processo

## Machine learning

Machine learning (ML) is a process in the field of artificial intelligence where a computer system uses statistical algorithms, often neural networks, to encode underlying patterns from data and be able to generalize to unseen data, thus being able to perform tasks without explicit programming or instructions.
Statistics and mathematical optimisation methods compose the foundations of machine learning. Data mining is a related field of study, focusing on exploratory data analysis (EDA) through unsupervised learning.
From a theoretical viewpoint, probably approximately correct learning provides a mathematical and statistical framework for describing machine learning. Most traditional machine learning and deep learning algorithms can be described as empirical risk minimisation under this framework.
Advances in the field of deep learning have allowed neural networks, a class of statistical algorithms, to surpass many previous machine learning approaches in performance. The resulting dominance of machine learning within the field of AI from the late 2000s and early 2010s onwards was such that the terms "machine learning" and "artificial intelligence" are now often used interchangeably, even though they are not synonymous.


== History ==

The term machine learning was coined in 1959 by Arthur Samuel, an IBM employee and pioneer in the field of computer gaming and artificial intelligence. The synonym self-teaching computers was also used during this time period.
The earliest machine learning program was introduced in the 1950s, when Samuel invented a computer program that calculated the chance of winning in checkers for each side, but the history of machine learning is rooted in decades of efforts to study human cognitive processes. In 1949, Canadian psychologist Donald Hebb published the book The Organization of Behavior, in which he introduced a theoretical neural structure formed by certain interactions among nerve cells. The Hebbian theory of neuron interaction set the groundwork for how many machine learning algorithms work, with connected artificial neurons changing the strength of their connections based on data. Other researchers who have studied human cognitive systems contributed to the modern machine learning technologies as well, including  Walter Pitts and Warren McCulloch, who proposed the first mathematical model of neural networks including algorithms that mirror human thought processes.
By the early 1960s, an experimental "learning machine" with punched tape memory, called Cybertron, had been developed by Raytheon Company to analyse sonar signals, electrocardiograms, and speech patterns using rudimentary reinforcement learning. It was repetitively "trained" by a human operator/teacher to recognise patterns and equipped with a "goof" button to cause it to reevaluate incorrect decisions. A representative book on research into machine learning during the 1960s was Nils Nilsson's book "Learning Machines", dealing mostly with machine learn

## Tensor Processing Unit

The Tensor Processing Unit (TPU) is a neural processing unit (NPU) application-specific integrated circuit (ASIC) developed by Google for neural network machine learning. Tensorflow, Jax, and PyTorch are supported frameworks for TPU. Google began using TPUs internally in 2015, and in 2018 made them available for third-party use, both as part of its cloud infrastructure and by offering a smaller version of the chip for sale. Currently, Google Cloud generates product revenues primarily from the sale of TPU systems.


== Comparison of TPUs and GPUs ==
Compared to a graphics processing unit, TPUs are designed for a high volume of low precision computation (e.g. as little as 8-bit precision) with more input/output operations per joule, without hardware for rasterisation or texture mapping. The TPU ASICs are mounted in a heatsink assembly, which can fit in a hard drive slot within a data center rack, according to Norman Jouppi.
Different types of processors are suited for different types of machine learning models. TPUs are well suited for convolutional neural networks (CNNs), while GPUs have benefits for some fully connected neural networks, and CPUs can have advantages for recurrent neural networks (RNNs). In workflows using transformer-based neural networks for LLMs, TPUs are often used for inference and GPUs for training.


== History ==
In 2013, Google recruited Amir Salek to establish custom silicon development capabilities for the company's datacenters. As founder and head of Custom Silicon for Google Technical Infrastructure and Google Cloud, Salek led the development of the original TPU (Google's first production chip), TPUv2 (the industry's first production deep-learning training chip), TPUv3, TPUv4, Edge-TPU, and additional silicon products including the VCU, IPU, and OpenTitan.
According to Jonathan Ross, one of the original TPU engineers, and later the founder of Groq, three separate groups at Google were developing AI accelerators, with the TPU, a systolic array, being the design that was ultimately selected. The TPU shares a genealogy with systolic array systems including the WARP.
Norman P. Jouppi served as the tech lead and principal architect for Google's Tensor Processing Unit development, leading the rapid design, verification, and deployment of the first TPU to production in just 15 months. As lead author of the seminal 2017 paper "In-Datacenter Performance Analysis of a Tensor Processing Unit," presented at the 44th International Symposium on Computer Architecture (ISCA 2017), Jouppi demonstrated that the TPU achieved 15–30× higher performance and 30–80× higher performance-per-watt than contemporary CPUs and GPUs, establishing the TPU as a foundational platform for neural network inference at scale across Google's production services.
The tensor processing unit was announced in May 2016 at the Google I/O conference, when the company said that the TPU had been used inside their data centers for over a year. Google's 2017 paper desc

