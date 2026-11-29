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
In September 2007, a patch based on "nelly2pcm" was sent to FFmpeg multimedia framework development mailinglist. In October 2007, a patch for decoding Nellymoser audio was added to FFmpeg SVN. As of Dece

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

