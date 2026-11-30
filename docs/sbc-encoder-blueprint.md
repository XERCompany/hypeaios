# SBC encoder implementation blueprint (execution-ready)

Reference material in repo: docs/research-sbc-spec-tables.h.txt
(spec constant tables: proto coefficients, cosine matrix values,
bit-allocation offsets — constants from A2DP spec Appendix B).

## Analysis filterbank (A2DP B.7.1) — exact structure

For S subbands (4 or 8), prototype length L2 = 10*S (40 or 80):

1. Ring buffer X[2*L2] of past input samples per channel. Each block:
   shift in S new PCM samples (16-bit signed, scaled to fixed point).
2. Windowing: Z[i] = X[i] * C[i], i = 0..L2-1, where C = proto table
   (_sbc_proto_fixed4[40] / _sbc_proto_fixed8[80] in the reference —
   decimal float constants of the spec, premultiplied x2 in the int
   version).
3. Matrixing: subband sample sb[k] = sum over i of Z-folded cosines:
   cos matrix b(i,j) = cos((i + 0.5) * (j - 2) * pi/4) for 8 subbands
   (for 4: cos((i+0.5)*(j-2)*pi/2)) — formula confirmed in the table
   file comments (Octave generation snippet).
   Implementation: fold Z into 2*S partial sums first (polyphase
   symmetry), then 2S x S matrix multiply.
4. Downsample: filterbank is critically sampled — one block of S input
   samples yields one vector of S subband samples.

## Scale factors + bit allocation (B.7.2/B.7.3)

- scalefactor sf[k] = position of highest set bit of max|sb_block[k]|
- loudness allocation: bits[k] from scalefactors + offset tables
  sbc_offset4/sbc_offset8 (in reference, per sampling freq row)
- bitpool distributes remaining bits by smallest scalefactor-first loop
- SNR allocation method: alternative formula in spec B.7.3.2

## Quantization + bitstream (B.7.4, B.5)

- levels = (1 << bits[k]) - 1; quantized = (sb/2^sf + 1) * levels/2
- bit packing MSB-first per spec B.6 frame layout; CRC8 poly 0x07
  already implemented in kernel/bt/sbc.cc
- joint stereo: MS stereo sum/difference transform per channel pair

## Execution steps

1. kernel/bt/sbc_filter.cc: fixed-point filterbank (Q4.28 proto,
   Q2.30 cos matrix generated at init with float math — no float in
   kernel hot path after init)
2. sbc_alloc.cc: scalefactor+bit allocation with offset tables
3. integrate into existing sbc_encode_frame, replace silence output
4. verify: encode silence→zeros, sine wave→nonzero bitstream; decode
   with host-side the spec dequant comparison (test vector in repo)
